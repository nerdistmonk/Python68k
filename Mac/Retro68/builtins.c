/* Built-in module table for the static Retro68 build. */

#include "Python.h"

extern void initposix(void);

struct _inittab _PyImport_Inittab[] = {
	{"posix", initposix},
	{0, 0}
};
