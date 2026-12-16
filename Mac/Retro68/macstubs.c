/* POSIX calls with no classic Mac OS equivalent. They fail with errno set
   (or return a neutral value), so the posix module raises OSError instead
   of misbehaving. Classic Mac OS has no processes, pipes, terminals, user
   IDs or file-descriptor duplication in the Unix sense. */

#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include "Python.h"

int dup(int fd)
{
	errno = ENOSYS;
	return -1;
}

int execv(const char *path, char *const argv[])
{
	errno = ENOSYS;
	return -1;
}

int pipe(int fds[2])
{
	errno = ENOSYS;
	return -1;
}

FILE *popen(const char *command, const char *mode)
{
	errno = ENOSYS;
	return NULL;
}

int pclose(FILE *stream)
{
	errno = ENOSYS;
	return -1;
}

char *ttyname(int fd)
{
	errno = ENOTTY;
	return NULL;
}

/* Single user: every process runs as user and group 0. */
uid_t getuid(void)
{
	return 0;
}

uid_t geteuid(void)
{
	return 0;
}

gid_t getgid(void)
{
	return 0;
}

gid_t getegid(void)
{
	return 0;
}

pid_t getppid(void)
{
	return 0;
}

/* Mac files have no permission masks, so the mask has no effect. */
mode_t umask(mode_t mask)
{
	return 0;
}
