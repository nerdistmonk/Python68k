/* Built-in module table. Empty for the first static build: the core
   modules (sys, __builtin__) are created by the interpreter itself. */

#include "Python.h"

struct _inittab _PyImport_Inittab[] = {
	{0, 0}
};
