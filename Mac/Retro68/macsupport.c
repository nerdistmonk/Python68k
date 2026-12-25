/* Classic Mac OS hooks used by the core interpreter (pythonrun.c,
   parsetok.c) in this static Retro68 build. */

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <Files.h>
#include "Python.h"
#include "importdl.h"
#include "termy/termy_client.h"

long getfiletype(char *path)
{
	Str255 name;
	FSSpec spec;
	FInfo info;

	name[0] = (unsigned char)strlen(path);
	memcpy(name + 1, path, name[0]);
	if (FSMakeFSSpec(0, 0, name, &spec) != noErr)
		return 0;
	if (FSpGetFInfo(&spec, &info) != noErr)
		return 0;
	return (long)info.fdType;
}

void PyMac_Exit(int status)
{
	exit(status);
}

/* Tab size from the 'ETAB' resource of an editor document; the
   interpreter never needs it, so the default is always used. */
int guesstabsize(char *path)
{
	return 0;
}

/* In an ArLeeTermy window, Control-C interrupts. The old console has no such
   key, and nothing else signals in this single-threaded build. */
void PyOS_InitInterrupts(void)
{
}

void PyOS_FiniInterrupts(void)
{
}

int PyOS_InterruptOccurred(void)
{
	return termy_interrupted();
}

/* The interpreter calls this often while it runs, so ArLeeTermy gets its turn
   here. It does nothing when Python is not using an ArLeeTermy window. */
int PyErr_CheckSignals(void)
{
	termy_idle();
	if (termy_interrupted())
	{
		PyErr_SetNone(PyExc_KeyboardInterrupt);
		return -1;
	}
	return 0;
}

char *PyMac_StrError(int err)
{
	static char buf[32];

	sprintf(buf, "Mac OS error %d", err);
	return buf;
}

/* Library location: set by the build (see CMakeLists.txt). */
#ifndef PY_MAC_LIBDIR
#define PY_MAC_LIBDIR ":Lib"
#endif


char *Py_GetPrefix(void)
{
	return ":";
}

char *Py_GetExecPrefix(void)
{
	return ":";
}

char *Py_GetProgramFullPath(void)
{
	return "";
}

/* Resource-fork and code-resource modules are not used by this build. */
int PyMac_FindResourceModule(PyStringObject *v, char *name, char *buf)
{
	return 0;
}

int PyMac_FindCodeResourceModule(PyStringObject *v, char *name, char *buf)
{
	return 0;
}

unsigned char *Pstring(char *s);

/* Try each source and bytecode suffix in turn; return the first one whose
   file exists. buf already holds the module path without a suffix. */
struct filedescr *PyMac_FindModuleExtension(char *buf, int *len, char *name)
{
	struct filedescr *fdp;
	FSSpec spec;

	for (fdp = _PyImport_Filetab; fdp->suffix != NULL; fdp++) {
		if (fdp->type != PY_SOURCE && fdp->type != PY_COMPILED)
			continue;
		strcpy(buf + *len, fdp->suffix);
		if (FSMakeFSSpec(0, 0, Pstring(buf), &spec) == noErr)
			return fdp;
	}
	return NULL;
}

PyObject *PyMac_LoadResourceModule(char *name, char *pathname)
{
	return NULL;
}

PyObject *PyMac_LoadCodeResourceModule(char *name, char *pathname)
{
	return NULL;
}

/* Pascal string copy for the File Manager calls in import.c. */
unsigned char *Pstring(char *s)
{
	static unsigned char buf[256];

	buf[0] = (unsigned char)strlen(s);
	memcpy(buf + 1, s, buf[0]);
	return buf;
}

void setfiletype(char *name, long creator, long type)
{
	FSSpec spec;
	FInfo info;

	if (FSMakeFSSpec(0, 0, Pstring(name), &spec) != noErr)
		return;
	if (FSpGetFInfo(&spec, &info) != noErr)
		return;
	info.fdCreator = (OSType)creator;
	info.fdType = (OSType)type;
	FSpSetFInfo(&spec, &info);
}
