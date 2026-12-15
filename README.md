# Python 1.5.2c1 for Classic Mac OS

This tree is the Python 1.5.2c1 source distribution (released April 8, 1999),
targeting **classic Mac OS**. It does not include the Unix autoconf build
system (`configure`, `Makefile.in`) or the Windows/PC port.

## Building

Classic Mac builds use MetroWerks CodeWarrior. The project files and
related support files live under `Mac/`:

- `Mac/Build/` holds the CodeWarrior projects. `PythonCore.prj` builds the
  interpreter core, and `PythonInterpreter.prj` and `PythonStandalone.prj`
  build the executables.
- `Mac/mwerks/` holds the CodeWarrior configuration headers
  (`mwerks_*_config.h`) and platform support code.
- `Mac/Include/` and `Mac/Python/` hold the Mac-specific headers and
  runtime glue.
- `Mac/scripts/` holds the Python scripts used to build and configure
  applets and applications.

`Mac/Demo/building.html` is the detailed build guide. It covers the
third-party packages the projects expect, including GUSI, Tcl/Tk, Waste,
gdbm, JPEG, and netpbm/zlib/PNG. Projects for optional modules can be
removed from the build if those packages are not available.

Building requires a working knowledge of CodeWarrior. The guide was
written for CodeWarrior Pro 4.

## Layout

    Demo/        Demonstration scripts, modules and programs
    Grammar/     Input for the parser generator
    Include/     Public header files
    Lib/         Python library modules
    Mac/         Classic Mac OS port: projects, headers, glue, scripts
    Misc/        Miscellaneous files, including NEWS and the Emacs mode
    Modules/     Implementation of most built-in modules
    Objects/     Implementation of most built-in object types
    Parser/      The parser and tokenizer
    Python/      The interpreter core
    Tools/       Utility programs written in Python

Release notes are in `Misc/NEWS` and `Relnotes`.

## Documentation

The LaTeX documentation sources (`Doc/`) are not part of this tree. The
Mac-specific guides are in `Mac/Demo/`, starting with `building.html`. The
Emacs editing mode is in `Misc/python-mode.el`.

## License

Python is copyrighted, but may be used and copied freely as long as the
copyright notice is kept. The full notice is in [`LICENSE`](LICENSE).
Python does not depend on the GNU GPL. Interfaces to some GNU code exist
but are optional, and no GNU code is distributed with Python.

## Mailing lists and community

- PythonMac Special Interest Group: http://www.python.org/sigs/pythonmac-sig/
- comp.lang.python newsgroup and mailing list: see http://www.python.org/psa/MailingLists.html
- Python web site: http://www.python.org/
