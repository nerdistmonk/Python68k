/* config.h for Retro68 (GCC, 68k Classic Mac OS), static build without
   GUSI, MSL, Tk or other optional packages. */

#ifndef PY_RETRO68_CONFIG_H
#define PY_RETRO68_CONFIG_H

#define SIZEOF_INT 4
#define SIZEOF_LONG 4
#define SIZEOF_VOID_P 4
#define HAVE_LONG_LONG 1

#define STDC_HEADERS 1
#define HAVE_STDLIB_H 1
#define HAVE_UNISTD_H 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_SIGNAL_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_SYS_TIMES_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_UTIME_H 1
#define HAVE_PROTOTYPES 1
#define HAVE_STDARG_PROTOTYPES 1
#define HAVE_STRERROR 1
#define HAVE_STRDUP 1
#define HAVE_STRFTIME 1
#define HAVE_CLOCK 1
#define HAVE_MKTIME 1
#define CHECK_IMPORT_CASE 1

/* The Mac module is "mac", so os.py selects macpath (colon paths). */
#define MAC_POSIX_MODULE_NAME "mac"
#define NO_DYNAMIC_LINK 1

/* Classic Mac hooks provided by macsupport.c */
extern long getfiletype(char *path);
extern void PyMac_Exit(int status);
extern int guesstabsize(char *path);

#endif
