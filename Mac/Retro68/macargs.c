/* Argument converters and error helpers for the macfs module in the Retro68
   build. These are the functions from Mac/Python/macglue.c that macfs needs,
   without that file's dependencies on SIOUX, GUSI and the event loop.
   The two dialog functions are not supported: they report "cancelled". */

#include "Python.h"
#include "macglue.h"

/* The folder that contains fss, as an FSSpec. */
static OSErr
get_folder_parent(FSSpec *fss, FSSpec *parent)
{
	CInfoPBRec rec;
	OSErr err;

	*parent = *fss;
	rec.hFileInfo.ioNamePtr = parent->name;
	rec.hFileInfo.ioVRefNum = parent->vRefNum;
	rec.hFileInfo.ioDirID = parent->parID;
	rec.hFileInfo.ioFDirIndex = -1;
	rec.hFileInfo.ioFVersNum = 0;
	err = PBGetCatInfoSync(&rec);
	if (err)
		return err;
	parent->parID = rec.dirInfo.ioDrParID;
	return 0;
}

/* Write the full, colon-separated pathname of fss into buf. */
OSErr
PyMac_GetFullPath(FSSpec *fss, char *buf)
{
	OSErr err;
	FSSpec fss_parent, fss_current;
	char tmpbuf[256];
	int plen;

	fss_current = *fss;
	plen = fss_current.name[0];
	memcpy(buf, &fss_current.name[1], plen);
	buf[plen] = 0;
	/* Special case for disk names */
	if (fss_current.parID <= 1) {
		buf[plen++] = ':';
		buf[plen] = 0;
		return 0;
	}
	while (fss_current.parID > 1) {
		if ((err = get_folder_parent(&fss_current, &fss_parent)))
			return err;
		fss_current = fss_parent;
		plen = fss_current.name[0];
		if (strlen(buf) + plen + 1 > 256) {
			*buf = 0;
			return -1;
		}
		memcpy(tmpbuf, &fss_current.name[1], plen);
		tmpbuf[plen] = ':';
		strcpy(&tmpbuf[plen + 1], buf);
		strcpy(buf, tmpbuf);
	}
	return 0;
}

PyObject *PyMac_OSErrException = NULL;

PyObject *
PyMac_GetOSErrException(void)
{
	if (PyMac_OSErrException == NULL)
		PyMac_OSErrException = PyString_FromString("Mac OS Error");
	return PyMac_OSErrException;
}

/* Set a Mac-specific error from err and return NULL; return None if err is 0. */
PyObject *
PyErr_Mac(PyObject *eobj, int err)
{
	char *msg;
	PyObject *v;

	if (err == 0 && !PyErr_Occurred()) {
		Py_INCREF(Py_None);
		return Py_None;
	}
	if (err == -1 && PyErr_Occurred())
		return NULL;
	msg = PyMac_StrError(err);
	v = Py_BuildValue("(is)", err, msg);
	PyErr_SetObject(eobj, v);
	Py_DECREF(v);
	return NULL;
}

PyObject *
PyMac_Error(OSErr err)
{
	return PyErr_Mac(PyMac_GetOSErrException(), err);
}

int
PyMac_GetOSType(PyObject *v, OSType *pr)
{
	if (!PyString_Check(v) || PyString_Size(v) != 4) {
		PyErr_SetString(PyExc_TypeError,
			"OSType arg must be string of 4 chars");
		return 0;
	}
	memcpy((char *)pr, PyString_AsString(v), 4);
	return 1;
}

PyObject *
PyMac_BuildOSType(OSType t)
{
	return PyString_FromStringAndSize((char *)&t, 4);
}

int
PyMac_GetStr255(PyObject *v, Str255 pbuf)
{
	int len;
	if (!PyString_Check(v) || (len = PyString_Size(v)) > 255) {
		PyErr_SetString(PyExc_TypeError,
			"Str255 arg must be string of at most 255 chars");
		return 0;
	}
	pbuf[0] = len;
	memcpy((char *)(pbuf + 1), PyString_AsString(v), len);
	return 1;
}

PyObject *
PyMac_BuildStr255(Str255 s)
{
	return PyString_FromStringAndSize((char *)&s[1], (int)s[0]);
}

/* A full pathname, or a (vrefnum, dirid, path) triple, to an FSSpec.
   An existing FSSpec object is also accepted (see macfsmodule.c). */
FSSpec *mfs_GetFSSpecFSSpec(PyObject *self);

int
PyMac_GetFSSpec(PyObject *v, FSSpec *fs)
{
	Str255 path;
	short refnum;
	long parid;
	OSErr err;
	FSSpec *fs2;

	fs2 = mfs_GetFSSpecFSSpec(v);
	if (fs2) {
		(void)FSMakeFSSpec(fs2->vRefNum, fs2->parID, fs2->name, fs);
		return 1;
	}
	if (PyString_Check(v)) {
		if (!PyArg_Parse(v, "O&", PyMac_GetStr255, &path))
			return 0;
		refnum = 0;
		parid = 0;
	} else {
		if (!PyArg_Parse(v, "(hlO&); FSSpec should be fullpath or (vrefnum,dirid,path)",
				 &refnum, &parid, PyMac_GetStr255, &path))
			return 0;
	}
	err = FSMakeFSSpec(refnum, parid, path, fs);
	if (err && err != fnfErr) {
		PyErr_Mac(PyExc_ValueError, err);
		return 0;
	}
	return 1;
}

int
PyMac_GetPoint(PyObject *v, Point *p)
{
	return PyArg_Parse(v, "(hh)", &p->h, &p->v);
}

PyObject *
PyMac_BuildPoint(Point p)
{
	return Py_BuildValue("(hh)", p.h, p.v);
}

/* Directory selection needs the Standard File dialog, which this build does
   not include. Returns 0 (no directory chosen). */
int
PyMac_GetDirectory(FSSpec *dirfss, char *prompt)
{
	return 0;
}

/* File selection needs the Standard File dialog, which this build does not
   include. Reports the user cancelled. */
void
PyMac_PromptGetFile(short numTypes, ConstSFTypeListPtr typeList,
		    StandardFileReply *reply, char *prompt)
{
	reply->sfGood = 0;
}


/* Argument converters for the QuickDraw and Event Manager modules. */
int
PyMac_GetRect(PyObject *v, Rect *r)
{
	return PyArg_Parse(v, "(hhhh)", &r->left, &r->top, &r->right, &r->bottom);
}

PyObject *
PyMac_BuildRect(Rect *r)
{
	return Py_BuildValue("(hhhh)", r->left, r->top, r->right, r->bottom);
}

int
PyMac_GetFixed(PyObject *v, Fixed *f)
{
	double d;

	if (!PyArg_Parse(v, "d", &d))
		return 0;
	*f = (Fixed)(d * 0x10000);
	return 1;
}

PyObject *
PyMac_BuildFixed(Fixed f)
{
	double d;

	d = f;
	d = d / 0x10000;
	return Py_BuildValue("d", d);
}

int
PyMac_GetEventRecord(PyObject *v, EventRecord *e)
{
	return PyArg_Parse(v, "(hll(hh)h)",
			   &e->what,
			   &e->message,
			   &e->when,
			   &e->where.h,
			   &e->where.v,
			   &e->modifiers);
}

PyObject *
PyMac_BuildEventRecord(EventRecord *e)
{
	return Py_BuildValue("(hll(hh)h)",
			     e->what,
			     e->message,
			     e->when,
			     e->where.h,
			     e->where.v,
			     e->modifiers);
}

/* Scheduler parameters and the Python event handler. The event loop that
   acts on them is not part of this build, so they are stored and returned
   as set. */
static PyMacSchedParams schedparams_store;
static PyObject *python_event_handler = NULL;

void
PyMac_GetSchedParams(PyMacSchedParams *sp)
{
	*sp = schedparams_store;
}

void
PyMac_SetSchedParams(PyMacSchedParams *sp)
{
	schedparams_store = *sp;
}

int
PyMac_SetEventHandler(PyObject *evh)
{
	if (evh && python_event_handler) {
		PyErr_SetString(PyExc_RuntimeError, "Python event handler already set");
		return 0;
	}
	if (python_event_handler)
		Py_DECREF(python_event_handler);
	if (evh)
		Py_INCREF(evh);
	python_event_handler = evh;
	return 1;
}

/* Handle one event internally: only a click in a system window is acted on. */
void
PyMac_HandleEventIntern(EventRecord *evp)
{
	if (evp->what == mouseDown) {
		WindowPtr wp;

		if (FindWindow(evp->where, &wp) == inSysWindow)
			SystemClick(evp, wp);
	}
}
