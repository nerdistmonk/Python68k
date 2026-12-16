/* <utime.h> for Retro68: the libc header does not include <time.h> for
   time_t, so provide the struct here. */

#ifndef PY_RETRO68_UTIME_H
#define PY_RETRO68_UTIME_H

#include <time.h>

struct utimbuf {
	time_t actime;
	time_t modtime;
};

int utime(const char *path, const struct utimbuf *times);

#endif
