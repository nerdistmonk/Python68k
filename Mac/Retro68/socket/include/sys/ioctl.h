#ifndef MAC_SYS_IOCTL_H
#define MAC_SYS_IOCTL_H

#define FIONBIO 0x8004667eUL
#define FIONREAD 0x4004667fUL

#ifdef __cplusplus
extern "C" {
#endif

int sock_ioctl(int fd, unsigned long request, ...);

#ifdef __cplusplus
}
#endif

#endif
