#ifndef MAC_NETINET_IN_H
#define MAC_NETINET_IN_H

#include <sys/socket.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long in_addr_t;
typedef unsigned short in_port_t;

struct in_addr {
    in_addr_t s_addr;
};

struct sockaddr_in {
    sa_family_t sin_family;
    in_port_t sin_port;
    struct in_addr sin_addr;
    char sin_zero[8];
};

#define IPPROTO_IP 0
#define IPPROTO_ICMP 1
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#define IPPROTO_RAW 255

#define INADDR_ANY ((in_addr_t)0x00000000UL)
#define INADDR_LOOPBACK ((in_addr_t)0x7f000001UL)
#define INADDR_BROADCAST ((in_addr_t)0xffffffffUL)
#define INADDR_NONE ((in_addr_t)0xffffffffUL)

#define IPPORT_RESERVED 1024
#define IPPORT_USERRESERVED 5000

/* The 68k is big-endian, so network byte order is the host byte order. */
#define htons(x) ((unsigned short)(x))
#define ntohs(x) ((unsigned short)(x))
#define htonl(x) ((unsigned long)(x))
#define ntohl(x) ((unsigned long)(x))

#ifdef __cplusplus
}
#endif

#endif
