/* Built-in module table for the static Retro68 build. */

#include "Python.h"

extern void initposix(void);
extern void inittime(void);
extern void initstrop(void);
extern void initstruct(void);

struct _inittab _PyImport_Inittab[] = {
	{"posix", initposix},
	{"time", inittime},
	{"strop", initstrop},
	{"struct", initstruct},
	{0, 0}
};
