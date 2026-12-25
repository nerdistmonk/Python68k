/* Builds Modules/socketmodule.c as the built-in module "_socket".
   MacTCP sockets are not libc descriptors, so makefile() and dup() cannot
   work in C. Mac/Retro68/Lib/socket.py wraps this module and provides them,
   as Lib/plat-win/socket.py does for Windows. */

#include "Python.h"

#undef Py_InitModule3
#define Py_InitModule3(name, methods, doc) \
	Py_InitModule4("_socket", methods, doc, (PyObject *)NULL, \
		       PYTHON_API_VERSION)
#define initsocket init_socket

#include "../../../Modules/socketmodule.c"
