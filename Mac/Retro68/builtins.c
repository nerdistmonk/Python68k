/* Built-in module table for the static Retro68 build. */

#include "Python.h"

extern void initposix(void);
extern void inittime(void);
extern void initstrop(void);
extern void initstruct(void);
extern void initmath(void);
extern void initbinascii(void);
extern void initoperator(void);
extern void initmd5(void);
extern void initarray(void);
extern void initcStringIO(void);
extern void initcmath(void);
extern void initregex(void);
extern void initrotor(void);
extern void initcPickle(void);
extern void PyMarshal_Init(void);
extern void initmacfs(void);
extern void initMacOS(void);
extern void initimp(void);
extern void initparser(void);
extern void initgestalt(void);
extern void initsoundex(void);
extern void initaudioop(void);
extern void initimageop(void);
extern void initrgbimg(void);
extern void initQd(void);
extern void initWin(void);
extern void initMenu(void);
extern void initDlg(void);
extern void initCtl(void);
extern void initRes(void);
extern void initpcre(void);
extern void init_socket(void);
extern void initselect(void);
extern void initerrno(void);
extern void initnew(void);
extern void initsha(void);
extern void inittiming(void);

struct _inittab _PyImport_Inittab[] = {
	{"mac", initposix},
	{"time", inittime},
	{"strop", initstrop},
	{"struct", initstruct},
	{"math", initmath},
	{"binascii", initbinascii},
	{"operator", initoperator},
	{"md5", initmd5},
	{"array", initarray},
	{"cStringIO", initcStringIO},
	{"cmath", initcmath},
	{"regex", initregex},
	{"rotor", initrotor},
	{"cPickle", initcPickle},
	{"marshal", PyMarshal_Init},
	{"macfs", initmacfs},
	{"MacOS", initMacOS},
	{"imp", initimp},
	{"parser", initparser},
	{"gestalt", initgestalt},
	{"soundex", initsoundex},
	{"audioop", initaudioop},
	{"imageop", initimageop},
	{"rgbimg", initrgbimg},
	{"Qd", initQd},
	{"Win", initWin},
	{"Menu", initMenu},
	{"Dlg", initDlg},
	{"Ctl", initCtl},
	{"Res", initRes},
	{"pcre", initpcre},
	{"_socket", init_socket},
	{"select", initselect},
	{"errno", initerrno},
	{"new", initnew},
	{"sha", initsha},
	{"timing", inittiming},
	{0, 0}
};
