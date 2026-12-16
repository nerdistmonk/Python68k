/*
 * Force-included into socketmodule.c and selectmodule.c only. Socket
 * descriptors are not libc descriptors, so close, fcntl and ioctl are
 * routed through macsocket.c, which forwards ordinary descriptors to libc.
 */
#ifndef MAC_SOCKET_COMPAT_H
#define MAC_SOCKET_COMPAT_H

int sock_close(int fd);
int sock_fcntl(int fd, int cmd, ...);
int sock_ioctl(int fd, unsigned long request, ...);

#define close(fd) sock_close(fd)
#define fcntl sock_fcntl
#define ioctl sock_ioctl

#endif
