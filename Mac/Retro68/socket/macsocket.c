/*
 * BSD socket layer on MacTCP for the classic Mac OS build.
 *
 * TCP and UDP go through the MacTCP driver (.IPP) using Device Manager
 * control calls. Socket descriptors start at SOCK_FD_BASE; every other
 * descriptor belongs to libc. Blocking calls poll the driver and yield
 * to the Mac OS between polls.
 */

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <Types.h>
#include <Memory.h>
#include <Events.h>
#include <Files.h>
#include <Devices.h>
#include <Folders.h>
#include <Resources.h>
#include <MacTCP.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#define SOCK_FD_BASE 40
#define MAX_SOCKS 20
#define TCP_BUF_SIZE 8192
#define UDP_BUF_SIZE 16384
#define TCP_CHUNK 8192

/* TCP connection states from the MacTCP Programmer's Guide, TCPStatus. */
#define TCP_STATE_ESTABLISHED 8
#define TCP_STATE_CLOSE_WAIT 14

struct dnr_hostinfo {
    int rtnCode;
    char cname[255];
    unsigned long addr[4];
};

typedef long (*dnr_entry)(long selector, void *a1, void *a2, void *a3, void *a4);

/* A one-buffer WDS (write data structure), per the guide. */
struct wds_entry {
    unsigned short length;
    Ptr ptr;
    unsigned short term;
};

struct sockent {
    int inuse;
    int type;
    int nonblock;
    int bound;
    int listening;
    int connected;
    int eof;
    unsigned long lhost;
    unsigned short lport;
    unsigned long rhost;
    unsigned short rport;
    Ptr rcvbuf;
    StreamPtr stream;
    volatile int udp_ready;
    TCPiopb cpb;     /* synchronous TCP control block */
    TCPiopb tpb;     /* asynchronous passive open for listeners */
    UDPiopb upb;     /* UDP control block */
};

static struct sockent socks[MAX_SOCKS];
static short ipRef;
static dnr_entry dnr_proc;
static volatile int dnr_done;
static int dnr_rtn;
static unsigned long dnr_addr;

int h_errno;

static void sock_yield(void)
{
    EventRecord ev;

    WaitNextEvent(0, &ev, 1, NULL);
}

static int ip_open(void)
{
    if (ipRef != 0)
        return 0;
    return OpenDriver("\p.IPP", &ipRef) == noErr ? 0 : -1;
}

static int mac_errno(OSErr err)
{
    switch (err) {
    case noErr:
        return 0;
    case commandTimeout:
        return ETIMEDOUT;
    case connectionTerminated:
        return ECONNRESET;
    case connectionDoesntExist:
        return ENOTCONN;
    case connectionExists:
        return EISCONN;
    case connectionClosing:
        return EPIPE;
    case invalidStreamPtr:
        return EBADF;
    case openFailed:
        return ECONNREFUSED;
    case duplicateSocket:
        return EADDRINUSE;
    case insufficientResources:
    case ipNoFragMemErr:
        return ENOBUFS;
    case ipRouteErr:
        return ENETUNREACH;
    case ipDestDeadErr:
        return EHOSTUNREACH;
    case invalidLength:
    case invalidWDS:
    case invalidBufPtr:
        return EINVAL;
    default:
        return EIO;
    }
}

static int fail(OSErr err)
{
    errno = mac_errno(err);
    return -1;
}

static int is_sock(int fd)
{
    return fd >= SOCK_FD_BASE && fd < SOCK_FD_BASE + MAX_SOCKS
        && socks[fd - SOCK_FD_BASE].inuse;
}

static struct sockent *get_sock(int fd)
{
    if (!is_sock(fd)) {
        errno = EBADF;
        return NULL;
    }
    return &socks[fd - SOCK_FD_BASE];
}

static int new_sock(int type, struct sockent **out)
{
    int i;

    for (i = 0; i < MAX_SOCKS; i++) {
        if (!socks[i].inuse) {
            memset(&socks[i], 0, sizeof socks[i]);
            socks[i].inuse = 1;
            socks[i].type = type;
            *out = &socks[i];
            return i + SOCK_FD_BASE;
        }
    }
    errno = EMFILE;
    return -1;
}

static OSErr tcp_do(struct sockent *s, short csCode)
{
    s->cpb.ioCompletion = NULL;
    s->cpb.ioCRefNum = ipRef;
    s->cpb.csCode = csCode;
    s->cpb.tcpStream = s->stream;
    return PBControlSync((ParmBlkPtr)&s->cpb);
}

static OSErr udp_do(struct sockent *s, short csCode)
{
    s->upb.ioCompletion = NULL;
    s->upb.ioCRefNum = ipRef;
    s->upb.csCode = csCode;
    s->upb.udpStream = s->stream;
    return PBControlSync((ParmBlkPtr)&s->upb);
}

/* Creates the TCP stream and its receive buffer. */
static int tcp_create(struct sockent *s)
{
    OSErr err;

    s->rcvbuf = NewPtr(TCP_BUF_SIZE);
    if (s->rcvbuf == NULL) {
        errno = ENOBUFS;
        return -1;
    }
    memset(&s->cpb.csParam, 0, sizeof s->cpb.csParam);
    s->cpb.csParam.create.rcvBuff = s->rcvbuf;
    s->cpb.csParam.create.rcvBuffLen = TCP_BUF_SIZE;
    s->cpb.csParam.create.notifyProc = NULL;
    s->cpb.csParam.create.userDataPtr = NULL;
    err = tcp_do(s, TCPCreate);
    if (err != noErr) {
        DisposePtr(s->rcvbuf);
        s->rcvbuf = NULL;
        return fail(err);
    }
    s->stream = s->cpb.tcpStream;
    return 0;
}

static void tcp_release(struct sockent *s)
{
    if (s->stream != 0) {
        tcp_do(s, TCPRelease);
        s->stream = 0;
    }
    if (s->rcvbuf != NULL) {
        DisposePtr(s->rcvbuf);
        s->rcvbuf = NULL;
    }
}

/* Reads the connection state and unread byte count via TCPStatus. */
static int tcp_status(struct sockent *s, int *state, int *unread)
{
    OSErr err;

    if (s->stream == 0)
        return -1;
    err = tcp_do(s, TCPStatus);
    if (err != noErr)
        return -1;
    *state = s->cpb.csParam.status.connectionState;
    *unread = s->cpb.csParam.status.amtUnreadData;
    return 0;
}

static int tcp_readable(struct sockent *s)
{
    int state, unread;

    if (s->eof)
        return 1;
    if (tcp_status(s, &state, &unread) != 0)
        return 0;
    if (unread > 0)
        return 1;
    return state == 0 || state >= TCP_STATE_CLOSE_WAIT;
}

static int tcp_writable(struct sockent *s)
{
    int state, unread;

    if (tcp_status(s, &state, &unread) != 0)
        return 0;
    return state == TCP_STATE_ESTABLISHED || state == TCP_STATE_CLOSE_WAIT;
}

/* Starts an asynchronous passive open; accept() collects the result. */
static int listen_arm(struct sockent *s)
{
    TCPiopb *pb = &s->tpb;

    memset(&pb->csParam, 0, sizeof pb->csParam);
    pb->csParam.open.localPort = s->lport;
    pb->csParam.open.commandTimeoutValue = 0;
    pb->ioCompletion = NULL;
    pb->ioCRefNum = ipRef;
    pb->csCode = TCPPassiveOpen;
    pb->tcpStream = s->stream;
    pb->ioResult = inProgress;
    return PBControlAsync((ParmBlkPtr)pb) == noErr ? 0 : -1;
}

static int listener_pending(struct sockent *s)
{
    return s->tpb.ioResult == inProgress;
}

static void fill_addr(struct sockaddr *sa, socklen_t *len,
                      unsigned long host, unsigned short port)
{
    struct sockaddr_in sin;

    if (sa == NULL || len == NULL)
        return;
    memset(&sin, 0, sizeof sin);
    sin.sin_family = AF_INET;
    sin.sin_port = htons(port);
    sin.sin_addr.s_addr = htonl(host);
    if (*len > (socklen_t)sizeof sin)
        *len = sizeof sin;
    memcpy(sa, &sin, *len);
}

static int parse_addr(const struct sockaddr *sa, socklen_t len,
                      unsigned long *host, unsigned short *port)
{
    const struct sockaddr_in *sin = (const struct sockaddr_in *)sa;

    if (len < (socklen_t)sizeof *sin || sa->sa_family != AF_INET) {
        errno = EAFNOSUPPORT;
        return -1;
    }
    *host = ntohl(sin->sin_addr.s_addr);
    *port = ntohs(sin->sin_port);
    return 0;
}

static pascal void udp_arrival(StreamPtr stream, unsigned short event,
                               Ptr userData, ICMPReport *icmp)
{
    struct sockent *s = (struct sockent *)userData;

    if (event == UDPDataArrival)
        s->udp_ready = 1;
}

static int udp_create(struct sockent *s)
{
    OSErr err;

    s->rcvbuf = NewPtr(UDP_BUF_SIZE);
    if (s->rcvbuf == NULL) {
        errno = ENOBUFS;
        return -1;
    }
    memset(&s->upb.csParam, 0, sizeof s->upb.csParam);
    s->upb.csParam.create.rcvBuff = s->rcvbuf;
    s->upb.csParam.create.rcvBuffLen = UDP_BUF_SIZE;
    s->upb.csParam.create.notifyProc = (UDPNotifyUPP)udp_arrival;
    s->upb.csParam.create.localPort = s->lport;
    s->upb.csParam.create.userDataPtr = (Ptr)s;
    err = udp_do(s, UDPCreate);
    if (err != noErr) {
        DisposePtr(s->rcvbuf);
        s->rcvbuf = NULL;
        return fail(err);
    }
    s->stream = s->upb.udpStream;
    s->lport = s->upb.csParam.create.localPort;
    s->bound = 1;
    return 0;
}

int socket(int family, int type, int protocol)
{
    struct sockent *s;

    if (family != AF_INET) {
        errno = EAFNOSUPPORT;
        return -1;
    }
    if (type != SOCK_STREAM && type != SOCK_DGRAM) {
        errno = EPROTONOSUPPORT;
        return -1;
    }
    if (ip_open() != 0) {
        errno = ENETDOWN;
        return -1;
    }
    return new_sock(type, &s);
}

int bind(int fd, const struct sockaddr *addr, socklen_t len)
{
    struct sockent *s = get_sock(fd);
    unsigned long host;
    unsigned short port;

    if (s == NULL)
        return -1;
    if (parse_addr(addr, len, &host, &port) != 0)
        return -1;
    s->lhost = host;
    s->lport = port;
    s->bound = 1;
    if (s->type == SOCK_DGRAM)
        return udp_create(s) == 0 ? 0 : -1;
    return 0;
}

int listen(int fd, int backlog)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    if (s->type != SOCK_STREAM) {
        errno = EOPNOTSUPP;
        return -1;
    }
    if (s->listening)
        return 0;
    if (s->stream == 0 && tcp_create(s) != 0)
        return -1;
    s->listening = 1;
    return listen_arm(s) == 0 ? 0 : -1;
}

int accept(int fd, struct sockaddr *addr, socklen_t *len)
{
    struct sockent *s = get_sock(fd);
    struct sockent *ns;
    OSErr err;
    int nfd;

    if (s == NULL)
        return -1;
    if (!s->listening) {
        errno = EINVAL;
        return -1;
    }
    while (listener_pending(s)) {
        if (s->nonblock) {
            errno = EWOULDBLOCK;
            return -1;
        }
        sock_yield();
    }
    err = s->tpb.ioResult;
    if (err != noErr) {
        /* The listener is dead; rearm it so later accepts still work. */
        s->stream = 0;
        s->rcvbuf = NULL;
        if (tcp_create(s) == 0)
            listen_arm(s);
        return fail(err);
    }
    nfd = new_sock(SOCK_STREAM, &ns);
    if (nfd < 0)
        return -1;
    ns->stream = s->stream;
    ns->rcvbuf = s->rcvbuf;
    ns->lhost = s->tpb.csParam.open.localHost;
    ns->lport = s->tpb.csParam.open.localPort;
    ns->rhost = s->tpb.csParam.open.remoteHost;
    ns->rport = s->tpb.csParam.open.remotePort;
    ns->connected = 1;
    ns->bound = 1;
    fill_addr(addr, len, ns->rhost, ns->rport);

    s->stream = 0;
    s->rcvbuf = NULL;
    if (tcp_create(s) == 0)
        listen_arm(s);
    return nfd;
}

int connect(int fd, const struct sockaddr *addr, socklen_t len)
{
    struct sockent *s = get_sock(fd);
    unsigned long host;
    unsigned short port;
    OSErr err;

    if (s == NULL)
        return -1;
    if (parse_addr(addr, len, &host, &port) != 0)
        return -1;
    if (s->type == SOCK_DGRAM) {
        s->rhost = host;
        s->rport = port;
        s->connected = 1;
        return 0;
    }
    if (s->connected) {
        errno = EISCONN;
        return -1;
    }
    if (s->stream == 0 && tcp_create(s) != 0)
        return -1;
    memset(&s->cpb.csParam, 0, sizeof s->cpb.csParam);
    s->cpb.csParam.open.remoteHost = host;
    s->cpb.csParam.open.remotePort = port;
    s->cpb.csParam.open.localPort = s->lport;
    err = tcp_do(s, TCPActiveOpen);
    if (err != noErr)
        return fail(err);
    s->lhost = s->cpb.csParam.open.localHost;
    s->lport = s->cpb.csParam.open.localPort;
    s->rhost = host;
    s->rport = port;
    s->connected = 1;
    return 0;
}

int getsockname(int fd, struct sockaddr *addr, socklen_t *len)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    fill_addr(addr, len, s->lhost, s->lport);
    return 0;
}

int getpeername(int fd, struct sockaddr *addr, socklen_t *len)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    if (!s->connected) {
        errno = ENOTCONN;
        return -1;
    }
    fill_addr(addr, len, s->rhost, s->rport);
    return 0;
}

static ssize_t tcp_send(struct sockent *s, const void *buf, size_t n)
{
    size_t total = 0;
    struct wds_entry wds;
    OSErr err;

    while (total < n) {
        size_t chunk = n - total;

        if (chunk > TCP_CHUNK)
            chunk = TCP_CHUNK;
        wds.length = (unsigned short)chunk;
        wds.ptr = (Ptr)((const char *)buf + total);
        wds.term = 0;
        memset(&s->cpb.csParam, 0, sizeof s->cpb.csParam);
        s->cpb.csParam.send.pushFlag = 1;
        s->cpb.csParam.send.wdsPtr = (Ptr)&wds;
        err = tcp_do(s, TCPSend);
        if (err != noErr) {
            if (total > 0)
                return total;
            fail(err);
            return -1;
        }
        total += chunk;
    }
    return total;
}

static ssize_t tcp_recv(struct sockent *s, void *buf, size_t n)
{
    OSErr err;

    if (s->eof || n == 0)
        return 0;
    if (s->nonblock && !tcp_readable(s)) {
        errno = EWOULDBLOCK;
        return -1;
    }
    if (n > 65535)
        n = 65535;
    memset(&s->cpb.csParam, 0, sizeof s->cpb.csParam);
    s->cpb.csParam.receive.commandTimeoutValue = 0;
    s->cpb.csParam.receive.rcvBuff = (Ptr)buf;
    s->cpb.csParam.receive.rcvBuffLen = (unsigned short)n;
    err = tcp_do(s, TCPRcv);
    if (err == connectionClosing) {
        s->eof = 1;
        return 0;
    }
    if (err != noErr) {
        fail(err);
        return -1;
    }
    return s->cpb.csParam.receive.rcvBuffLen;
}

static ssize_t udp_sendto(struct sockent *s, const void *buf, size_t n,
                          unsigned long host, unsigned short port)
{
    struct wds_entry wds;
    OSErr err;

    if (s->stream == 0 && udp_create(s) != 0)
        return -1;
    if (n > 8192) {
        errno = EMSGSIZE;
        return -1;
    }
    wds.length = (unsigned short)n;
    wds.ptr = (Ptr)buf;
    wds.term = 0;
    memset(&s->upb.csParam, 0, sizeof s->upb.csParam);
    s->upb.csParam.send.remoteHost = host;
    s->upb.csParam.send.remotePort = port;
    s->upb.csParam.send.wdsPtr = (Ptr)&wds;
    s->upb.csParam.send.checkSum = 0;
    s->upb.csParam.send.sendLength = (unsigned short)n;
    s->upb.csParam.send.localPort = s->lport;
    err = udp_do(s, UDPWrite);
    if (err != noErr)
        return fail(err);
    return n;
}

static ssize_t udp_recvfrom(struct sockent *s, void *buf, size_t n,
                            unsigned long *host, unsigned short *port)
{
    OSErr err;
    size_t got;

    if (s->stream == 0 && udp_create(s) != 0)
        return -1;
    if (s->nonblock && !s->udp_ready) {
        errno = EWOULDBLOCK;
        return -1;
    }
    memset(&s->upb.csParam, 0, sizeof s->upb.csParam);
    s->upb.csParam.receive.timeOut = 0;
    err = udp_do(s, UDPRead);
    s->udp_ready = 0;
    if (err != noErr)
        return fail(err);
    got = s->upb.csParam.receive.rcvBuffLen;
    if (got > n)
        got = n;
    memcpy(buf, s->upb.csParam.receive.rcvBuff, got);
    if (host != NULL)
        *host = s->upb.csParam.receive.remoteHost;
    if (port != NULL)
        *port = s->upb.csParam.receive.remotePort;
    /* Hand the datagram buffer back to MacTCP. */
    s->upb.csParam.receive.rcvBuffLen = 0;
    udp_do(s, UDPBfrReturn);
    return got;
}

ssize_t send(int fd, const void *buf, size_t n, int flags)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    if (s->type == SOCK_DGRAM) {
        if (!s->connected) {
            errno = EDESTADDRREQ;
            return -1;
        }
        return udp_sendto(s, buf, n, s->rhost, s->rport);
    }
    if (!s->connected) {
        errno = ENOTCONN;
        return -1;
    }
    return tcp_send(s, buf, n);
}

ssize_t sendto(int fd, const void *buf, size_t n, int flags,
               const struct sockaddr *addr, socklen_t len)
{
    struct sockent *s = get_sock(fd);
    unsigned long host;
    unsigned short port;

    if (s == NULL)
        return -1;
    if (addr == NULL)
        return send(fd, buf, n, flags);
    if (parse_addr(addr, len, &host, &port) != 0)
        return -1;
    if (s->type != SOCK_DGRAM) {
        errno = EISCONN;
        return -1;
    }
    return udp_sendto(s, buf, n, host, port);
}

ssize_t recv(int fd, void *buf, size_t n, int flags)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    if (s->type == SOCK_DGRAM)
        return udp_recvfrom(s, buf, n, NULL, NULL);
    if (!s->connected) {
        errno = ENOTCONN;
        return -1;
    }
    return tcp_recv(s, buf, n);
}

ssize_t recvfrom(int fd, void *buf, size_t n, int flags,
                 struct sockaddr *addr, socklen_t *len)
{
    struct sockent *s = get_sock(fd);
    unsigned long host = 0;
    unsigned short port = 0;
    ssize_t got;

    if (s == NULL)
        return -1;
    if (s->type != SOCK_DGRAM)
        return recv(fd, buf, n, flags);
    got = udp_recvfrom(s, buf, n, &host, &port);
    if (got >= 0 && addr != NULL && len != NULL)
        fill_addr(addr, len, host, port);
    return got;
}

int getsockopt(int fd, int level, int option, void *value, socklen_t *len)
{
    struct sockent *s = get_sock(fd);
    int v = 0;

    if (s == NULL)
        return -1;
    if (option == SO_TYPE)
        v = s->type;
    if (value != NULL && len != NULL && *len >= (socklen_t)sizeof v) {
        memcpy(value, &v, sizeof v);
        *len = sizeof v;
    }
    return 0;
}

int setsockopt(int fd, int level, int option, const void *value, socklen_t len)
{
    return get_sock(fd) == NULL ? -1 : 0;
}

int shutdown(int fd, int how)
{
    struct sockent *s = get_sock(fd);

    if (s == NULL)
        return -1;
    if (s->type == SOCK_STREAM && s->connected && how != SHUT_RD)
        tcp_do(s, TCPClose);
    return 0;
}

int sock_close(int fd)
{
    struct sockent *s = get_sock(fd);
    int i;

    if (s == NULL) {
        if (fd >= 0 && fd < SOCK_FD_BASE)
            return close(fd);
        return -1;
    }
    if (s->type == SOCK_DGRAM) {
        if (s->stream != 0)
            udp_do(s, UDPRelease);
        s->stream = 0;
        if (s->rcvbuf != NULL) {
            DisposePtr(s->rcvbuf);
            s->rcvbuf = NULL;
        }
    } else if (s->listening) {
        if (listener_pending(s)) {
            tcp_do(s, TCPAbort);
            for (i = 0; listener_pending(s) && i < 120; i++)
                sock_yield();
        }
        tcp_release(s);
    } else {
        if (s->connected && !s->eof)
            tcp_do(s, TCPClose);
        tcp_release(s);
    }
    s->inuse = 0;
    return 0;
}

int sock_fcntl(int fd, int cmd, ...)
{
    struct sockent *s;
    va_list ap;
    int arg;

    va_start(ap, cmd);
    arg = va_arg(ap, int);
    va_end(ap);
    if (!is_sock(fd))
        return fcntl(fd, cmd, arg);
    s = get_sock(fd);
    switch (cmd) {
    case F_GETFL:
        return s->nonblock ? O_NONBLOCK : 0;
    case F_SETFL:
        s->nonblock = (arg & O_NONBLOCK) != 0;
        return 0;
    case F_GETFD:
    case F_SETFD:
        return 0;
    default:
        errno = EINVAL;
        return -1;
    }
}

int sock_ioctl(int fd, unsigned long request, ...)
{
    struct sockent *s;
    va_list ap;
    int *ip;
    int state, unread;

    va_start(ap, request);
    ip = va_arg(ap, int *);
    va_end(ap);
    if (!is_sock(fd)) {
        errno = ENOTTY;
        return -1;
    }
    s = get_sock(fd);
    if (request == FIONBIO) {
        s->nonblock = *ip != 0;
        return 0;
    }
    if (request == FIONREAD) {
        *ip = 0;
        if (s->type == SOCK_STREAM && tcp_status(s, &state, &unread) == 0)
            *ip = unread;
        return 0;
    }
    errno = ENOTTY;
    return -1;
}

static int parse_dotted(const char *cp, unsigned long *out)
{
    unsigned long v = 0;
    int parts;

    for (parts = 0; parts < 4; parts++) {
        unsigned long part = 0;
        int digits = 0;

        while (*cp >= '0' && *cp <= '9') {
            part = part * 10 + (*cp - '0');
            cp++;
            digits++;
        }
        if (digits == 0 || part > 255)
            return -1;
        v = (v << 8) | part;
        if (parts < 3) {
            if (*cp != '.')
                return -1;
            cp++;
        }
    }
    if (*cp != '\0')
        return -1;
    *out = v;
    return 0;
}

in_addr_t inet_addr(const char *cp)
{
    unsigned long v;

    if (parse_dotted(cp, &v) != 0)
        return INADDR_NONE;
    return htonl(v);
}

char *inet_ntoa(struct in_addr in)
{
    static char buf[16];
    unsigned long v = ntohl(in.s_addr);

    sprintf(buf, "%lu.%lu.%lu.%lu", (v >> 24) & 255, (v >> 16) & 255,
            (v >> 8) & 255, v & 255);
    return buf;
}

static unsigned long my_ip(void)
{
    GetAddrParamBlock pb;

    if (ip_open() != 0)
        return 0;
    memset(&pb, 0, sizeof pb);
    pb.ioCRefNum = ipRef;
    pb.csCode = ipctlGetAddr;
    if (PBControlSync((ParmBlkPtr)&pb) != noErr)
        return 0;
    return pb.ourAddress;
}

/* Opens the MacTCP DNR resource and resolver; the DNR file stays open. */
static int dnr_ensure(void)
{
    Handle h;
    FSSpec spec;
    short vref;
    long dirid;

    if (dnr_proc != NULL)
        return 0;
    if (FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder,
                   &vref, &dirid) != noErr)
        return -1;
    if (FSMakeFSSpec(vref, dirid, "\pMacTCP DNR", &spec) != noErr)
        return -1;
    if (FSpOpenResFile(&spec, fsRdPerm) == -1)
        return -1;
    h = GetResource('dnrp', 0);
    if (h == NULL)
        return -1;
    DetachResource(h);
    HLock(h);
    dnr_proc = (dnr_entry)*h;
    dnr_proc(1, NULL, NULL, NULL, NULL);
    return 0;
}

/* Result procedure for StrToAddr when the name is not in the cache. */
static pascal void dnr_result(struct dnr_hostinfo *hi, char *userData)
{
    dnr_rtn = hi->rtnCode;
    dnr_addr = hi->addr[0];
    dnr_done = 1;
}

static int dnr_lookup(const char *name, unsigned long *addr)
{
    static struct dnr_hostinfo hi;
    long r;
    long t0;

    if (dnr_ensure() != 0)
        return -1;
    memset(&hi, 0, sizeof hi);
    dnr_done = 0;
    r = dnr_proc(3, (void *)name, &hi, (void *)dnr_result, NULL);
    if (r == 0) {
        if (hi.rtnCode != 0)
            return -1;
        *addr = hi.addr[0];
        return 0;
    }
    if (r != -23042)
        return -1;
    t0 = TickCount();
    while (!dnr_done && TickCount() - t0 < 60 * 30)
        sock_yield();
    if (!dnr_done || dnr_rtn != 0)
        return -1;
    *addr = dnr_addr;
    return 0;
}

static struct hostent he;
static char *he_addrs[2];
static char he_addr_bytes[4];
static char he_name[256];
static char *he_aliases[1] = { NULL };

static struct hostent *fill_hostent(const char *name, unsigned long addr)
{
    strncpy(he_name, name, sizeof he_name - 1);
    he_name[sizeof he_name - 1] = '\0';
    he_addr_bytes[0] = (char)(addr >> 24);
    he_addr_bytes[1] = (char)(addr >> 16);
    he_addr_bytes[2] = (char)(addr >> 8);
    he_addr_bytes[3] = (char)addr;
    he_addrs[0] = he_addr_bytes;
    he_addrs[1] = NULL;
    he.h_name = he_name;
    he.h_aliases = he_aliases;
    he.h_addrtype = AF_INET;
    he.h_length = 4;
    he.h_addr_list = he_addrs;
    return &he;
}

struct hostent *gethostbyname(const char *name)
{
    unsigned long addr;

    if (parse_dotted(name, &addr) == 0)
        return fill_hostent(name, addr);
    if (dnr_lookup(name, &addr) != 0) {
        h_errno = HOST_NOT_FOUND;
        return NULL;
    }
    return fill_hostent(name, addr);
}

struct hostent *gethostbyaddr(const char *addr, int len, int type)
{
    h_errno = HOST_NOT_FOUND;
    return NULL;
}

int gethostname(char *name, size_t len)
{
    unsigned long v = my_ip();

    sprintf(name, "%lu.%lu.%lu.%lu", (v >> 24) & 255, (v >> 16) & 255,
            (v >> 8) & 255, v & 255);
    return 0;
}

static const struct {
    const char *name;
    int port;
} services[] = {
    { "ftp", 21 }, { "ssh", 22 }, { "telnet", 23 }, { "smtp", 25 },
    { "domain", 53 }, { "http", 80 }, { "pop3", 110 }, { "nntp", 119 },
    { "ntp", 123 }, { "imap", 143 }, { "https", 443 }, { NULL, 0 }
};

static struct servent se;
static char se_name[32];
static char se_proto[8];

struct servent *getservbyname(const char *name, const char *proto)
{
    int i;

    for (i = 0; services[i].name != NULL; i++) {
        if (strcmp(services[i].name, name) == 0) {
            strncpy(se_name, name, sizeof se_name - 1);
            se_name[sizeof se_name - 1] = '\0';
            strncpy(se_proto, proto != NULL ? proto : "tcp",
                    sizeof se_proto - 1);
            se_proto[sizeof se_proto - 1] = '\0';
            se.s_name = se_name;
            se.s_aliases = he_aliases;
            se.s_port = htons(services[i].port);
            se.s_proto = se_proto;
            return &se;
        }
    }
    return NULL;
}

static struct protoent pe;
static char pe_name[8];

struct protoent *getprotobyname(const char *name)
{
    int num;

    if (strcmp(name, "tcp") == 0)
        num = IPPROTO_TCP;
    else if (strcmp(name, "udp") == 0)
        num = IPPROTO_UDP;
    else if (strcmp(name, "icmp") == 0)
        num = IPPROTO_ICMP;
    else
        return NULL;
    strncpy(pe_name, name, sizeof pe_name - 1);
    pe_name[sizeof pe_name - 1] = '\0';
    pe.p_name = pe_name;
    pe.p_aliases = he_aliases;
    pe.p_proto = num;
    return &pe;
}

static int sock_read_ready(struct sockent *s)
{
    if (s->listening)
        return !listener_pending(s);
    if (s->type == SOCK_DGRAM)
        return s->udp_ready;
    return tcp_readable(s);
}

static int sock_write_ready(struct sockent *s)
{
    if (s->type == SOCK_DGRAM)
        return 1;
    if (s->listening)
        return 0;
    return tcp_writable(s);
}

int select(int nfds, fd_set *rfds, fd_set *wfds, fd_set *efds,
           struct timeval *tv)
{
    fd_set rin, win, rout, wout;
    long limit = 0;
    long t0 = TickCount();
    int fd, count;

    if (nfds > SOCK_FD_BASE + MAX_SOCKS)
        nfds = SOCK_FD_BASE + MAX_SOCKS;
    FD_ZERO(&rin);
    FD_ZERO(&win);
    if (rfds != NULL)
        rin = *rfds;
    if (wfds != NULL)
        win = *wfds;
    if (tv != NULL)
        limit = tv->tv_sec * 60 + (tv->tv_usec * 60) / 1000000;

    for (;;) {
        count = 0;
        FD_ZERO(&rout);
        FD_ZERO(&wout);
        for (fd = SOCK_FD_BASE; fd < nfds; fd++) {
            struct sockent *s;

            if (!is_sock(fd))
                continue;
            s = &socks[fd - SOCK_FD_BASE];
            if (rfds != NULL && FD_ISSET(fd, &rin) && sock_read_ready(s)) {
                FD_SET(fd, &rout);
                count++;
            }
            if (wfds != NULL && FD_ISSET(fd, &win) && sock_write_ready(s)) {
                FD_SET(fd, &wout);
                count++;
            }
        }
        if (count > 0 || (tv != NULL && TickCount() - t0 >= limit))
            break;
        sock_yield();
    }
    if (rfds != NULL)
        *rfds = rout;
    if (wfds != NULL)
        *wfds = wout;
    if (efds != NULL)
        FD_ZERO(efds);
    return count;
}
