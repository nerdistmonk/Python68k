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

struct _inittab _PyImport_Inittab[] = {
	{"posix", initposix},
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
	{0, 0}
};
