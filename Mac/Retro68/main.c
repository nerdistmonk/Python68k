/* Entry point for the classic Mac build. Runs the interpreter with the
   standard I/O provided by Retro68's console library. */

#include "Python.h"

extern int Py_Main(int, char **);

int main(int argc, char **argv)
{
	printf("Python 1.5.2c1 (Retro68 static build) starting\n");
	Py_Initialize();
	printf("Py_Initialize done\n");
	return Py_Main(argc, argv);
}
