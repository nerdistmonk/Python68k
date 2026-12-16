/* POSIX file calls for the Retro68 build, implemented on the classic Mac
   file system. Paths are Mac paths (colon separated). */

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <Files.h>
#include <Processes.h>
#include <sys/stat.h>
#include "Python.h"
#include "utime.h"
#include "dirent.h"

#define MAXNAMLEN 255

/* Seconds from 1904-01-01 (Mac) to 1970-01-01 (Unix). */
#define MAC_UNIX_EPOCH_OFFSET 2082844800UL

#define MAC_ATTR_DIRECTORY 0x10
#define MAC_ATTR_LOCKED 0x01

unsigned char *Pstring(char *s);

/* Look up the item at path and return its catalog record in *pb and its
   location in *spec. Returns 0 on success, or -1 with errno set. */
static int mac_lookup(const char *path, FSSpec *spec, CInfoPBRec *pb)
{
	if (FSMakeFSSpec(0, 0, Pstring((char *)path), spec) != noErr) {
		errno = ENOENT;
		return -1;
	}
	memset(pb, 0, sizeof(*pb));
	pb->dirInfo.ioNamePtr = spec->name;
	pb->dirInfo.ioVRefNum = spec->vRefNum;
	pb->dirInfo.ioDrDirID = spec->parID;
	pb->dirInfo.ioFDirIndex = 0;
	if (PBGetCatInfoSync(pb) != noErr) {
		errno = ENOENT;
		return -1;
	}
	return 0;
}

static unsigned long mac_to_unix_time(unsigned long mac)
{
	return mac - MAC_UNIX_EPOCH_OFFSET;
}

int stat(const char *path, struct stat *buf)
{
	FSSpec spec;
	CInfoPBRec pb;
	int isdir;

	if (mac_lookup(path, &spec, &pb) != 0)
		return -1;
	memset(buf, 0, sizeof(*buf));
	isdir = (pb.dirInfo.ioFlAttrib & MAC_ATTR_DIRECTORY) != 0;
	buf->st_dev = spec.vRefNum;
	buf->st_nlink = 1;
	if (isdir) {
		buf->st_ino = pb.dirInfo.ioDrDirID;
		buf->st_mode = S_IFDIR | 0777;
		buf->st_mtime = mac_to_unix_time(pb.dirInfo.ioDrMdDat);
		buf->st_ctime = mac_to_unix_time(pb.dirInfo.ioDrCrDat);
	} else {
		buf->st_ino = pb.hFileInfo.ioDirID;
		buf->st_mode = S_IFREG | 0666;
		buf->st_size = pb.hFileInfo.ioFlLgLen;
		buf->st_mtime = mac_to_unix_time(pb.hFileInfo.ioFlMdDat);
		buf->st_ctime = mac_to_unix_time(pb.hFileInfo.ioFlCrDat);
	}
	if (pb.dirInfo.ioFlAttrib & MAC_ATTR_LOCKED)
		buf->st_mode &= ~0222;
	buf->st_atime = buf->st_mtime;
	return 0;
}

struct _mac_dir {
	short vRefNum;
	long dirID;
	short index;
	struct dirent entry;
};

/* Directory entries are read by catalog index. Mac/Compat's opendir uses
   Working Directory refnums and reports end-of-directory as an error, so
   it is not used here. */
DIR *opendir(const char *path)
{
	FSSpec spec;
	CInfoPBRec pb;
	DIR *dir;

	if (mac_lookup(path, &spec, &pb) != 0)
		return NULL;
	if (!(pb.dirInfo.ioFlAttrib & MAC_ATTR_DIRECTORY)) {
		errno = ENOTDIR;
		return NULL;
	}
	dir = (DIR *)malloc(sizeof(DIR));
	if (dir == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	dir->vRefNum = spec.vRefNum;
	dir->dirID = pb.dirInfo.ioDrDirID;
	dir->index = 1;
	return dir;
}

struct dirent *readdir(DIR *dir)
{
	CInfoPBRec pb;
	Str255 name;
	int len;

	if (dir == NULL)
		return NULL;
	memset(&pb, 0, sizeof(pb));
	pb.dirInfo.ioNamePtr = name;
	pb.dirInfo.ioVRefNum = dir->vRefNum;
	pb.dirInfo.ioDrDirID = dir->dirID;
	pb.dirInfo.ioFDirIndex = dir->index;
	if (PBGetCatInfoSync(&pb) != noErr)
		return NULL;	/* end of directory */
	dir->index++;
	len = name[0];
	memcpy(dir->entry.d_name, name + 1, len);
	dir->entry.d_name[len] = '\0';
	return &dir->entry;
}

int closedir(DIR *dir)
{
	free(dir);
	return 0;
}

/* Write the Mac path of a folder, "Volume:Folder:Subfolder:", into buf. */
static char *mac_dir_path(short vref, long dirid, char *buf, size_t size)
{
	VolumeParam vp;
	Str255 vname;
	char parts[64][MAXNAMLEN + 1];
	int n = 0, i;
	size_t len;

	memset(&vp, 0, sizeof(vp));
	vp.ioNamePtr = vname;
	vp.ioVRefNum = vref;
	vp.ioVolIndex = -1;
	if (PBGetVInfoSync((ParmBlkPtr)&vp) != noErr) {
		errno = ENOENT;
		return NULL;
	}

	while (dirid != fsRtDirID && n < 64) {
		CInfoPBRec pb;
		Str255 nm;

		memset(&pb, 0, sizeof(pb));
		pb.dirInfo.ioNamePtr = nm;
		pb.dirInfo.ioVRefNum = vref;
		pb.dirInfo.ioDrDirID = dirid;
		pb.dirInfo.ioFDirIndex = -1;
		if (PBGetCatInfoSync(&pb) != noErr) {
			errno = ENOENT;
			return NULL;
		}
		memcpy(parts[n], nm + 1, nm[0]);
		parts[n][nm[0]] = '\0';
		dirid = pb.dirInfo.ioDrParID;
		n++;
	}

	len = vname[0] + 1;
	for (i = 0; i < n; i++)
		len += strlen(parts[i]) + 1;
	if (len + 1 > size) {
		errno = ERANGE;
		return NULL;
	}
	memcpy(buf, vname + 1, vname[0]);
	buf[vname[0]] = ':';
	len = vname[0] + 1;
	for (i = n - 1; i >= 0; i--) {
		size_t l = strlen(parts[i]);
		memcpy(buf + len, parts[i], l);
		len += l;
		buf[len++] = ':';
	}
	buf[len] = '\0';
	return buf;
}

/* The current directory as a Mac path. */
char *getcwd(char *buf, size_t size)
{
	WDPBRec wd;

	memset(&wd, 0, sizeof(wd));
	if (PBHGetVolSync(&wd) != noErr) {
		errno = ENOENT;
		return NULL;
	}
	return mac_dir_path(wd.ioWDVRefNum, wd.ioWDDirID, buf, size);
}

/* Python's library directory: "Lib:" inside the folder that holds the
   application. Falls back to PY_MAC_LIBDIR if the application is unknown. */
char *Py_GetPath(void)
{
	static char path[256];
	ProcessSerialNumber psn;
	ProcessInfoRec info;
	FSSpec app;

	GetCurrentProcess(&psn);
	memset(&info, 0, sizeof(info));
	info.processInfoLength = sizeof(info);
	info.processAppSpec = &app;
	if (GetProcessInformation(&psn, &info) != noErr)
		return PY_MAC_LIBDIR;
	if (mac_dir_path(app.vRefNum, app.parID, path, sizeof(path) - 4) == NULL)
		return PY_MAC_LIBDIR;
	strcat(path, "Lib:");
	return path;
}

int lstat(const char *path, struct stat *buf)
{
	return stat(path, buf);
}

/* Read-only files are the locked ones. */
int access(const char *path, int mode)
{
	FSSpec spec;
	CInfoPBRec pb;

	if (mac_lookup(path, &spec, &pb) != 0)
		return -1;
	if ((mode & 2) && (pb.dirInfo.ioFlAttrib & MAC_ATTR_LOCKED)) {
		errno = EACCES;
		return -1;
	}
	return 0;
}

/* Only the owner-write bit has an effect: it sets or clears the lock. */
int chmod(const char *path, mode_t mode)
{
	FSSpec spec;
	CInfoPBRec pb;
	OSErr err;

	if (mac_lookup(path, &spec, &pb) != 0)
		return -1;
	if (pb.dirInfo.ioFlAttrib & MAC_ATTR_DIRECTORY)
		return 0;
	if (mode & 0200)
		err = HRstFLock(0, 0, Pstring((char *)path));
	else
		err = HSetFLock(0, 0, Pstring((char *)path));
	if (err != noErr) {
		errno = EACCES;
		return -1;
	}
	return 0;
}

/* Set the modification time of a file or directory. */
int utime(const char *path, const struct utimbuf *times)
{
	FSSpec spec;
	CInfoPBRec pb;
	unsigned long when;

	if (mac_lookup(path, &spec, &pb) != 0)
		return -1;
	if (times == NULL)
		when = (unsigned long)time(NULL) + MAC_UNIX_EPOCH_OFFSET;
	else
		when = (unsigned long)times->modtime + MAC_UNIX_EPOCH_OFFSET;

	if (pb.dirInfo.ioFlAttrib & MAC_ATTR_DIRECTORY)
		pb.dirInfo.ioDrMdDat = when;
	else {
		pb.hFileInfo.ioFlMdDat = when;
		pb.hFileInfo.ioDirID = spec.parID;
	}
	if (PBSetCatInfoSync(&pb) != noErr) {
		errno = EACCES;
		return -1;
	}
	return 0;
}

/* Delete a file. Directories are removed with rmdir. */
int unlink(const char *path)
{
	FSSpec spec;
	HParamBlockRec pb;

	if (FSMakeFSSpec(0, 0, Pstring((char *)path), &spec) != noErr) {
		errno = ENOENT;
		return -1;
	}
	memset(&pb, 0, sizeof(pb));
	pb.fileParam.ioNamePtr = spec.name;
	pb.fileParam.ioVRefNum = spec.vRefNum;
	pb.fileParam.ioDirID = spec.parID;
	if (PBHDeleteSync(&pb) != noErr) {
		errno = EACCES;
		return -1;
	}
	return 0;
}

int remove(const char *path)
{
	return unlink(path);
}

/* Rename within one folder. The Mac file system cannot move an item to
   another folder with this call, and it does not replace an existing
   item, so both cases fail (EXDEV and EEXIST). */
int rename(const char *from, const char *to)
{
	FSSpec src, dst;
	HParamBlockRec pb;

	if (FSMakeFSSpec(0, 0, Pstring((char *)from), &src) != noErr) {
		errno = ENOENT;
		return -1;
	}
	if (FSMakeFSSpec(0, 0, Pstring((char *)to), &dst) == noErr) {
		errno = EEXIST;
		return -1;
	}
	if (dst.parID != src.parID || dst.vRefNum != src.vRefNum) {
		errno = EXDEV;
		return -1;
	}
	memset(&pb, 0, sizeof(pb));
	pb.fileParam.ioNamePtr = src.name;
	pb.fileParam.ioVRefNum = src.vRefNum;
	pb.fileParam.ioDirID = src.parID;
	pb.ioParam.ioMisc = (Ptr)dst.name;
	if (PBHRenameSync(&pb) != noErr) {
		errno = EACCES;
		return -1;
	}
	return 0;
}
