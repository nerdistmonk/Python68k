/* <dirent.h> for Retro68, whose libc does not provide one. Directory
   entries are read from the classic Mac file system (see macposix.c). */

#ifndef PY_RETRO68_DIRENT_H
#define PY_RETRO68_DIRENT_H

#define MAXNAMLEN 255

struct dirent {
	char d_name[MAXNAMLEN + 1];
};

typedef struct _mac_dir DIR;

DIR *opendir(const char *name);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);

#endif
