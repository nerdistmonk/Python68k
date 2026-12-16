# Retro68 conversion plan

Goal: a classic Mac OS (68k) build of Python 1.5.2 using the Retro68 GCC toolchain,
built with CMake from this directory. Optional packages (GUSI, Tk, gdbm, zlib, JPEG,
and so on) are out of scope until the core is complete.

## Status

Done (committed in `b3443e6`):

- `CMakeLists.txt` builds the core interpreter (Objects, Parser, Python) as one
  application with `CONSOLE`, `-fwrapv`, `libm`, C17 with GNU extensions, and C++ for
  the console link.
- `config.h` is a standalone configuration (no MSL, GUSI, or Tk). It sets
  `NO_DYNAMIC_LINK` and declares the Mac hooks.
- `macsupport.c` implements `getfiletype`, `setfiletype`, `PyMac_Exit`,
  `PyMac_FindModuleExtension`, and `Pstring`. It also has stubs for the resource-fork
  and code-resource modules, interrupts, and `Py_GetPath` and related functions.
- `thread_none.h` plus a `NO_THREADS` branch in `Python/thread.c`.
- K&R parameter fixes in `Parser/grammar.c` (`addarc`).
- `Python.r` sets the application SIZE to 4 MB preferred and 2 MB minimum.
- `main.c` calls `Py_Initialize` and then `Py_Main`.
- Verified on the emulated Quadra 650 under System 7.6.1: the REPL starts, arithmetic,
  floats, strings, lists, dicts, classes, exceptions, and file reads from `Lib` work.

Verified facts that the plan depends on:

- Retro68's compiler predefines `macintosh`, so the Mac code paths in the core are active.
  The Mac hooks are therefore required, not optional.
- Python 1.5.2 rejects CR line endings in source files. Retro68's C library reads LF.
  The repo keeps the original CR endings; the deployed copy of `Lib` is converted to LF.
- Integer overflow raising `OverflowError` (`2**40`, `sys.maxint + 1`) is correct 1.5.2
  behavior, not a bug.
- Resource-fork length must be even (the `-192` concern). Verified on the emulator that
  an odd length launched in this test, so this is still unconfirmed; keep emitting
  even lengths.

## Remaining work

### 1. The `os` module (blocks `site`)

- `import site` fails because `site` imports `os`, and `os` needs `posix`, which is not
  built.
- Decide: port `Modules/posixmodule.c` against Retro68's libc, or write a smaller Mac
  `os` module covering the functions `site`, `os.path`, and the tests need.
- Acceptance: `import site` and `import os` succeed with no startup message.

### 2. Path and startup configuration

- Done: `Py_GetPath` returns `Lib:` inside the folder that holds the application
  (found through the Process Manager). `PY_MAC_LIBDIR` is only a fallback. Deploy the
  app next to `Lib`, for example `Unix:Python152:PythonR68` beside `Unix:Python152:Lib:`.
- `Py_GetPrefix`, `Py_GetExecPrefix`, and `Py_GetProgramFullPath` return placeholders.
  Replace them if any module needs them.
- Decide where the CR-to-LF conversion of `Lib` happens (deployment script versus a
  change to the tokenizer or importer). The deployment script exists only in the session
  workspace; add it to the repo if kept.

### 3. Built-in modules

Enable only modules that need nothing beyond the core and Retro68's libc/libm. Candidates
in order:

- Built so far (all tested on the emulator): `posix`, `time`, `strop`, `struct`, `math`,
  `binascii`, `operator`, `md5`, `array`, `cmath`, `cStringIO` (smoke test only; no 1.5.2 test file),
  `regex`, `rotor`, `cPickle`, and `marshal`.
- `gc` does not exist in Python 1.5.2, so it is not a candidate.
- Exclude GUSI, Tk, gdbm, zlib, JPEG, and the QuickDraw/Toolbox modules for now.

Each module: add to `builtins.c`'s table, add its source to `CMakeLists.txt`, build with
zero warnings, and check it in the emulator.

### 4. Remaining stubs

Replace each stub with a real implementation, or document why it stays a stub:

- `PyErr_CheckSignals`, `PyOS_InterruptOccurred`, `PyOS_InitInterrupts`,
  `PyOS_FiniInterrupts`: no signals on Mac; the stubs are probably final.
- `PyMac_StrError`: returns a generic message. Map common OSErr codes.
- `PyMac_FindResourceModule`, `PyMac_FindCodeResourceModule`,
  `PyMac_LoadResourceModule`, `PyMac_LoadCodeResourceModule`: decide whether to support
  resource-stored modules (probably not for the first release).
- `guesstabsize`: returns 0 (default tab size). Keep unless an editor feature needs it.

### 5. Console and I/O

- Confirm `stdin` line editing, `print`, and error output in the Retro68 console are
  adequate for REPL use.
- Confirm `open`, `read`, `write`, and `close` on Mac paths, including writing files
  to the shared folder.

### 6. Tests and verification

- Run `Lib/test` regression tests for the enabled modules. Note: Python 1.5.2 has no
  `test_string`, `test_int` or `test_float`; use `test_strop` and `test_struct` instead.
- Results (2026-12-16, emulated Quadra 650, System 7.6.1):
  - `test_types`: PASS
  - `test_exceptions`: PASS
  - `test_long`: PASS (after building `time`, which needed `<OSUtils.h>` for the Mac timezone code)
  - `test_strop`: PASS (after building `strop`)
  - `test_struct`: PASS (after building `struct`)
  - `test_math`, `test_binascii`, `test_operator`, `test_md5`: PASS (after building those modules)
  - `test_array`, `test_cmath`: PASS
  - `test_regex`, `test_rotor`, `test_cpickle`: PASS
  - `test_pickle`: PASS (after registering `marshal`, which the core already provides)
- Keep a short log of each test result in this file.
- Measure memory use and speed on the emulated Quadra 650 (cpulimit matches the
  hardware).

### 7. Build and packaging

- Make the build reproducible from a clean checkout: document the Retro68 toolchain
  location, the `RETRO68_ROOT` setting, and the Universal Interfaces install step from
  `GCC-Lite/retro68.md`.
- Keep the build warning-free. `-Wall` is not yet enabled; enable it and fix the
  resulting warnings in the Retro68 sources.
- Add a short `README` section in `Mac/Retro68/` on building and deploying (copy the
  application and `Lib`, convert line endings, set `PY_MAC_LIBDIR`).

### 8. Repository hygiene

- Decide whether `Parser/grammar.c` and `Python/thread.c` changes stay as in-tree edits
  or move behind a configuration switch.
- Keep the original `Mac/` CodeWarrior and MPW projects unchanged.

## Open questions

1. Should the deployed `Lib` be LF (current approach) or should the core accept CR?
2. Should the `os` module be a full `posixmodule.c` port or a smaller Mac-specific module?
3. Which modules count as "core" for the first release?

## Build and test recipe (current)

    R=/root/work/retro68/toolchain
    cmake -S Mac/Retro68 -B /root/work/python-build \
      -DCMAKE_TOOLCHAIN_FILE=$R/m68k-apple-macos/cmake/retro68.toolchain.cmake \
      -DRETRO68_ROOT=$R
    cmake --build /root/work/python-build -j2

Deploy: copy `python.bin` through `mkshared.py` (even-length resource fork, metadata in
`.macos/meta/.rsrc/`) into the shared folder, copy `Lib` with CR converted to LF, then
`LAUNCH:Unix:<name>` through AppleBridge. The app must sit beside `Lib`, because it finds
`Lib` from its own folder (store its metadata under `.macos/meta/<folder>/`).
