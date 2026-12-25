# Finished work

What is left to do is in [`plan.md`](plan.md).

## Static Retro68 build

Built into the application (`Mac/Retro68/CMakeLists.txt`), with no warnings at the
compiler's default settings:

- Core: Objects, Parser, Python, with `CONSOLE`, `-fwrapv`, C17 with GNU extensions,
  `NO_DYNAMIC_LINK`, `NO_THREADS`, and `MAC_POSIX_MODULE_NAME "mac"`.
- Built-in modules (registered in `builtins.c`): `mac` (POSIX module, Mac file-system
  calls in `macposix.c` and `macstubs.c`), `macfs`, `MacOS` (the real
  `Mac/Modules/macosmodule.c`, including `openrf` and the resource-fork type), `time`,
  `strop`, `struct`, `math`, `binascii`, `operator`, `md5`, `sha`, `array`, `cmath`,
  `cStringIO`, `regex`, `rotor`, `cPickle`, `marshal`, `pcre`, `errno`, `new`,
  `timing`, `imp`, `parser`, `gestalt`, `soundex`, `audioop`, `imageop`, `rgbimg`,
  `_socket`, `select`, and the Toolbox modules `Qd`, `Win`, `Menu`, `Dlg`, `Ctl`, `Res`
  (generated sources from `Mac/Modules/*`, with small edits for Retro68's headers).
- Mac glue: `macsupport.c` (file type, hooks, `PyMac_StrError`), `macargs.c` (argument
  converters for macfs, Toolbox, and Event Manager types; `PyMac_GetFullPath`; the
  scheduler and event-handler hooks, stored as set; dialog stubs that report cancel),
  and `Mac/Python/getapplbycreator.c`.
- `Py_GetPath` returns `Lib:` in the folder that holds the application (Process Manager).
- Application partition: 8 MB preferred, 2 MB minimum (`Python.r`).
- `thread_none.h` and a `NO_THREADS` branch in `Python/thread.c`.
- In-tree fixes: K&R parameter types in `Parser/grammar.c`, `<unistd.h>` in
  `Python/dup2.c`, the `MAC_POSIX_MODULE_NAME` macro and `posix_close_fd` rename in
  `Modules/posixmodule.c`.

## Parity with the reference's built-ins

All 15 built-ins that were missing compared with the reference's
`sys.builtin_module_names` are done: `Ctl`, `Dlg`, `Menu`, `Qd`, `Res`, `Win`,
`gestalt`, `socket`, `select` (GUSI in the reference), `imp`, `parser`, `audioop`,
`imageop`, `rgbimg`, `soundex`. Each was smoke-tested on the Mac.

## Sockets

`socket` and `select` are built on MacTCP. The OpenTransport route was dropped because
its archives need CodeWarrior runtime symbols Retro68 lacks.

- `Mac/Retro68/socket/macsocket.c` provides the BSD calls over the MacTCP `.IPP` driver
  (TCP via TCPActiveOpen/TCPSend/TCPRcv, listeners via an async TCPPassiveOpen, UDP via
  UDPCreate/UDPWrite/UDPRead). Name lookups go through the installed domain name resolver
  (`MacTCP DNR`, StrToAddr).
- `Mac/Retro68/socket/include` holds the BSD header shims. `macsocket_compat.h` is
  force-included into the socket and select modules only.
- Smoke-tested on the emulated Quadra: TCP client, UDP sendto/recvfrom, select on sockets,
  listen/accept on loopback, and gethostbyname (numeric and DNR lookups).

## `socket.makefile()`

`makefile()` failed with error 88 (not supported), which broke `urllib`, `httplib` and
the server modules. MacTCP sockets are not file descriptors, so `socketmodule.c` is now
built as `_socket` (`socket/_socketmodule.c`) with a `socket.py` wrapper
(`Mac/Retro68/Lib/`), adapted from `Lib/plat-win/socket.py`.

Checked on the emulator: `urllib` and `httplib` fetched from the host, a 300,000-byte
file arrived intact, 40 fetches in a row did not run out of sockets, and NetColosseum's
`pyserv68k.py` served files to the host.

## Regression results (emulated Quadra 650, System 7.6.1)

Full `regrtest` run of 63 tests, comparing output, after the `makefile()` fix:

- 40 passed.
- 3 failed: `test_popen2` and `test_select` use pipes, which classic Mac OS lacks;
  `test_socket` looks up the Mac's own name, which is not supported.
- 20 skipped. 19 are for modules this build does not have. `test_grammar` was skipped
  because of how the run was started (see Testing in `plan.md`).

## ArLeeTermy

When `nerdistmonk/ArLeeTermy` is running, Python uses a window there instead of
Retro68's console. `Mac/Retro68/termy/` is a copy of its `addon/` folder; change
it there first. `PyErr_CheckSignals` in `macsupport.c` calls `termy_idle()`, and
Control-C raises `KeyboardInterrupt`.
Tested on the emulated Quadra: the prompt, indented blocks, `time.sleep`,
`raise SystemExit`, closing the window of an endless loop, and Shut Down while
printing.

## Facts verified

- Retro68 predefines `macintosh`, so the Mac code paths in the core are active.
- Python 1.5.2 rejects CR line endings; Retro68's libc reads LF. The repo keeps CR; the
  deployed copy of `Lib` is converted to LF.
- `OverflowError` on `2**40` and `sys.maxint + 1` is correct 1.5.2 behaviour.
- The reference names its POSIX module `mac`, so `os.py` selects `macpath` (colon
  paths). Our build matches.
- The reference's interpreter reports `CW CFM68K w/GUSI w/MSL`, `Apr 12 1999`.
