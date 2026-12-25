# Retro68 conversion plan

Goal: a classic Mac OS (68k) build of Python 1.5.2 that matches the functionality of the
original MacPython 1.5.2 release binary (`MacPython152.bin`).

Scope rule: static built-in modules first. The reference's extensions (Tkinter with
Tcl/Tk 8.0, PIL, img, NumPy) need dynamic loading or static linking, and are decided
after the built-ins. zlib is not in the reference and is not required.

## Status

Built into the application (warning-free, `Mac/Retro68/CMakeLists.txt`):

- Core: Objects, Parser, Python, with `CONSOLE`, `-fwrapv`, C17 with GNU extensions,
  `NO_DYNAMIC_LINK`, `NO_THREADS`, and `MAC_POSIX_MODULE_NAME "mac"`.
- Built-in modules (registered in `builtins.c`): `mac` (POSIX module, Mac file-system
  calls in `macposix.c` and `macstubs.c`), `macfs`, `MacOS` (the real
  `Mac/Modules/macosmodule.c`, including `openrf` and the resource-fork type), `time`,
  `strop`, `struct`, `math`, `binascii`, `operator`, `md5`, `sha`, `array`, `cmath`,
  `cStringIO`, `regex`, `rotor`, `cPickle`, `marshal`, `pcre`, `errno`, `new`,
  `timing`, `imp`, `parser`, `gestalt`, `soundex`, `audioop`, `imageop`, `rgbimg`,
  and the Toolbox modules `Qd`, `Win`, `Menu`, `Dlg`, `Ctl`, `Res` (generated sources
  from `Mac/Modules/*`, with small edits for Retro68's headers).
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

Verified facts:

- Retro68 predefines `macintosh`, so the Mac code paths in the core are active.
- Python 1.5.2 rejects CR line endings; Retro68's libc reads LF. The repo keeps CR; the
  deployed copy of `Lib` is converted to LF.
- `OverflowError` on `2**40` and `sys.maxint + 1` is correct 1.5.2 behaviour.
- The reference names its POSIX module `mac`, so `os.py` selects `macpath` (colon
  paths). Our build matches.
- The reference's interpreter reports `CW CFM68K w/GUSI w/MSL`, `Apr 12 1999`.

## Regression results (emulated Quadra 650, System 7.6.1)

Full run, one import per module, real exceptions recorded (`runtests2.py` on the Mac):

- Current build: 35 of 36 PASS. The one failure is `test_gzip` (needs zlib, which is not
  in the reference binary).
- `test_binascii` passes since `MacOS.openrf` was implemented from the real module
  (the earlier failure came from the empty stub, where `binhex` fell back to `open`).

Other notes:

- `test_tokenize` needs its data file found from `Lib:test:`; the driver changes
  directory for that test only. This is a driver fix, not a port fix.
- `chmod`, `popen`, `system` are stubbed to fail with ENOSYS; untested.

## Parity target: 15 built-ins missing from the reference

Compared with the reference's `sys.builtin_module_names`:

- Toolbox: `Ctl`, `Dlg`, `Menu`, `Qd`, `Res`, `Win`, `gestalt`
- Sockets (GUSI in the reference): `socket`, `select`
- Core: `imp`, `parser`
- Audio/image: `audioop`, `imageop`, `rgbimg`, `soundex`

Done (13 of 15): `imp`, `parser`, `gestalt`, `soundex`, `audioop`, `imageop`, `rgbimg`,
`Qd`, `Win`, `Menu`, `Dlg`, `Ctl`, `Res`. Each builds warning-free and was smoke-tested
on the Mac.

Done (15 of 15 with sockets): `socket` and `select` are built on MacTCP. The OpenTransport
route was dropped because its archives need CodeWarrior runtime symbols Retro68 lacks.

- `Mac/Retro68/socket/macsocket.c` provides the BSD calls over the MacTCP `.IPP` driver
  (TCP via TCPActiveOpen/TCPSend/TCPRcv, listeners via an async TCPPassiveOpen, UDP via
  UDPCreate/UDPWrite/UDPRead). Name lookups go through the installed domain name resolver
  (`MacTCP DNR`, StrToAddr).
- `Mac/Retro68/socket/include` holds the BSD header shims. `macsocket_compat.h` is
  force-included into `socketmodule.c` and `selectmodule.c` only.
- Smoke-tested on the emulated Quadra: TCP client, UDP sendto/recvfrom, select on sockets,
  listen/accept on loopback, and gethostbyname (numeric and DNR lookups).

Known limits: `gethostbyaddr` returns not-found; connect is always blocking; select does not
report non-socket descriptors; a UDP socket becomes readable only on datagram arrival, so a
datagram that was queued before the last read may not wake select; a connection arriving
between accept and the next listen is not queued.

## Not built-ins (extensions, decided after the built-ins)

- `Extensions:Tk`: Tkinter with Tcl/Tk 8.0.
- `Extensions:Imaging`: PIL 1.0b1.
- `Extensions:img`: img modules.
- `Extensions:Numerical`: NumPy 11.

The reference loads these as CFM-68K shared libraries. The port is static and has no
dynamic loading, so each needs a decision.

## Deployment (current)

Build:

    R=/root/work/retro68/toolchain
    cmake -S Mac/Retro68 -B /root/work/python-build \
      -DCMAKE_TOOLCHAIN_FILE=$R/m68k-apple-macos/cmake/retro68.toolchain.cmake \
      -DRETRO68_ROOT=$R
    cmake --build /root/work/python-build -j2

Deploy to the shared folder:

1. Copy `python.bin` as an application with an even-length resource fork (metadata
   under `.macos/meta/<folder>/.rsrc/` and `.finf/`). The app must sit beside `Lib`,
   because it finds `Lib` from its own folder.
2. Copy `Lib` with CR converted to LF.
3. Copy `Mac/Lib/MACFS.py` into `Lib` (LF). Needed by `tempfile`, `py_compile`, `binhex`.
4. Copy `Mac/Retro68/Lib/socket.py` into `Lib`. The built-in module is `_socket`; this
   wrapper is `socket`, and provides `makefile()` and `dup()`, which MacTCP sockets
   cannot do in C.
5. Launch through AppleBridge: `LAUNCH:Unix:Python152:PythonR68`.

Deploy helpers are in `tools/` (`mkshared.py`, `stage_inside.py`, `crlf2lf.py`,
`stage_dnr.py` for a single app, `macbinary.py`, `ab.py` and `snap.py` for the
AppleBridge client). `stage_dnr.py` takes `<app.bin> <folder> <name>`.

## Testing on the emulator

- Start Basilisk68k with the Quadra 650 config (`/root/work/vm/prefs`), then start the
  AppleBridge host server. Shut the guest down through the bridge `SHUTDOWN` verb or
  Special > Shut Down, never by killing the emulator.
- Bridge verbs use `VERB:path` form, for example `LISTDIR:Unix:Python152:`,
  `LAUNCH:Unix:Python152:PythonR68`, `READFILE:Unix:Python152:file`. Results come back
  MacBinary-encoded and base64; decode with `tools/macbinary.py`.
- Console input: `KEY:` takes an ASCII code, so Return is `KEY:13` (not 36 or 76).
  `TYPE:` drops characters on long strings. Send one character per `TYPE:` call with a
  short pause, then `KEY:13`. Keep commands short, for example put a test in
  `Python152:Lib` and run `import sockt_tcp_udp`.
- Socket tests: run `tests/host_echo.py` on the host (TCP 7777, UDP 7778; the guest
  reaches it at 10.0.2.2). Copy `tests/sockt_tcp_udp.py` and `tests/sockt_listen.py` into
  `Lib`, then import them. Results are written to `Unix:Python152:sock_out*.txt`.
- Regression: `tests/runtests2.py` runs each `Lib/test` module (35 of 36 pass; `test_gzip`
  needs zlib and is not in the reference).
- The guest DNS server is 10.0.2.3 via DHCP. Lookups of public names fail in this sandbox
  because the host cannot resolve them either; numeric addresses work.

## Housekeeping

- Measure memory use and speed on the emulated Quadra 650 (cpulimit matches the
  hardware).
- Enable `-Wall` for the Retro68 sources and fix what it reports.
- Add a README section in `Mac/Retro68/` on building and deploying.
- Replace the `MacOS` stub if resource-fork support is needed for parity. The stub has
  no `openrf`, so `binhex` cannot read resource forks.
- Decide whether the in-tree edits to `Parser/grammar.c`, `Python/thread.c`, and
  `Modules/posixmodule.c` stay, or move behind a configuration switch.

## Open questions

1. Should the deployed `Lib` stay LF, or should the core accept CR?
2. Does parity include the Tk/PIL/img/NumPy extensions? (Decided after the built-ins.)
