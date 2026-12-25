# Retro68 conversion plan

Only what is left to do, and how to work on it. Finished work is in
[`completed.md`](completed.md); move items there when they are done.

Goal: a classic Mac OS (68k) build of Python 1.5.2 that matches the functionality of the
original MacPython 1.5.2 release binary (`MacPython152.bin`).

Scope rule: static built-in modules first. The reference's extensions (Tkinter with
Tcl/Tk 8.0, PIL, img, NumPy) need dynamic loading or static linking, and are decided
after the built-ins, which are now all present. zlib is not in the reference and is not
required.

Paused while the owner works on `nerdistmonk/ArLeeTermy` (a terminal window project,
starting from ssheven). Resume with the shutdown problem below.

## Known problems

Seen on the emulator:

- Python does not quit when the Mac shuts down ("the application PythonR68 could not
  quit"), so the shut down is cancelled. Reproduced again on 2026-12-25, with Python
  idle at its prompt.

  Cause (from the source, fix not yet tried): `Python.r` says `notHighLevelEventAware`,
  and Retro68's console (`Console/retro/ConsoleWindow.cc`) has no menu and ignores
  high-level events, so the quit request never arrives.

  Proposed fix, without changing Retro68 (not yet approved by the owner): set
  `isHighLevelEventAware`; install a `kAEQuitApplication` handler that leads to
  `Py_Exit(0)`; link with `-Wl,--wrap=_ZN5retro7Console4IdleEv` and, in the wrapper,
  handle high-level events until some other event is pending (`EventAvail`), so the
  console's own `WaitNextEvent` cannot swallow them. This depends on a Retro68 internal
  name; if it changes, the fix may silently stop working. It would only work while Python
  waits for typing, not while a script is busy. The alternative is replacing the console
  (perhaps with ArLeeTermy later).

Found by reading the code, not yet reproduced:

- `recv`, `send`, `connect` and UDP reads are synchronous driver calls with no time limit,
  so the whole Mac can freeze while waiting. The comment at the top of `macsocket.c` says
  they yield.
- Nothing releases MacTCP streams on exit, which risks a crash after quitting with a
  connection open.
- The recursion limit is 10000 and `USE_STACKCHECK` (used by the CodeWarrior build) is
  not set, so runaway recursion will likely crash instead of raising an error.

Limits of the socket layer: `gethostbyaddr` returns not-found; connect is always
blocking; select does not report non-socket descriptors; a UDP socket becomes readable
only on datagram arrival, so a datagram that was queued before the last read may not wake
select; a connection arriving between accept and the next listen is not queued.

`test_socket` fails because the Mac cannot look up its own name (`gethostbyaddr`).

## Not yet tested

- `Mac/Retro68/tests/sockt_tcp_udp.py` and `sockt_listen.py` have not been rerun since
  the `socket.py` wrapper was added, so UDP is untested with it.
- NetColosseum's `forum68k.py` (only `pyserv68k.py` has been run).
- The owner has not yet tried the `makefile()` fix on their own machine.

## Extensions (to be decided)

- `Extensions:Tk`: Tkinter with Tcl/Tk 8.0.
- `Extensions:Imaging`: PIL 1.0b1.
- `Extensions:img`: img modules.
- `Extensions:Numerical`: NumPy 11.

The reference loads these as CFM-68K shared libraries. The port is static and has no
dynamic loading, so each needs a decision. The owner also has a classic Mac `tclkit`
binary that may help with Tk; it has not been examined.

## Demos and scripts

`Mac/Demo` and `Mac/scripts` have not been run. From their `import` lines only:

| Folder | Scripts | Ready as deployed | Also need `Mac/Lib` | Need modules not built |
|---|---|---|---|---|
| `Mac/Demo` | 30 | 2 | 8 | 20 |
| `Mac/scripts` | 22 | 10 | 9 | 3 |

Modules most often missing: `Scrap`, `List`, `Fm`, `waste`.

## Housekeeping

- Enable the warning flags in `CLAUDE.md` (at least `-Wall -Wextra`) for the Retro68
  build and fix what they report. None are enabled yet.
- Measure memory use and speed on the emulated Quadra 650 (cpulimit matches the
  hardware).
- Add a README section in `Mac/Retro68/` on building and deploying.
- The "Building" section of the top `README.md` still describes CodeWarrior only.
- Decide whether the in-tree edits to `Parser/grammar.c`, `Python/thread.c`, and
  `Modules/posixmodule.c` stay, or move behind a configuration switch.

## Open questions

1. Should the deployed `Lib` stay LF, or should the core accept CR?
2. Does parity include the Tk/PIL/img/NumPy extensions?

## Build and deploy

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

Deploy helpers are in `Mac/Retro68/tools/` (`mkshared.py`, `stage_inside.py`,
`crlf2lf.py`, `stage_dnr.py` for a single app, `macbinary.py`, `ab.py` and `snap.py` for
the AppleBridge client). `stage_dnr.py` takes `<app.bin> <folder> <name>`.

## Testing on the emulator

Never kill the emulator; that corrupts the guest's disk. Shut down from inside Mac OS
and wait for the emulator to exit.

### Unattended, without AppleBridge

- Put the app and `Lib` in `System Folder:Startup Items`, and the test in
  `Lib/sitecustomize.py`; it runs at boot. Write results to the `Unix:` volume (set
  `extfs` in the emulator prefs to a dedicated folder).
- `sys.argv` is not set yet at that point, so `test_grammar` fails to import and is
  reported as skipped. `sys.exit` there does not quit the application; type
  `raise SystemExit` at the prompt, then Return.
- To let the host reach a server on the guest, add `redir tcp:8080::8080` to the prefs.
- The emulator takes the first mouse click to grab the mouse. After that click, closing
  its window (`wmctrl -c Basilisk68k`) presses the Mac's power key, and Return confirms.

### With AppleBridge

- Start Basilisk68k with the Quadra 650 config (`/root/work/vm/prefs`), then start the
  AppleBridge host server. Shut the guest down through the bridge `SHUTDOWN` verb or
  Special > Shut Down.
- Bridge verbs use `VERB:path` form, for example `LISTDIR:Unix:Python152:`,
  `LAUNCH:Unix:Python152:PythonR68`, `READFILE:Unix:Python152:file`. Results come back
  MacBinary-encoded and base64; decode with `Mac/Retro68/tools/macbinary.py`.
- Console input: `KEY:` takes an ASCII code, so Return is `KEY:13` (not 36 or 76).
  `TYPE:` drops characters on long strings. Send one character per `TYPE:` call with a
  short pause, then `KEY:13`. Keep commands short, for example put a test in
  `Python152:Lib` and run `import sockt_tcp_udp`.

### Tests

- Sockets: run `Mac/Retro68/tests/host_echo.py` on the host (TCP 7777, UDP 7778; the
  guest reaches it at 10.0.2.2). Copy `sockt_tcp_udp.py` and `sockt_listen.py` from the
  same folder into `Lib`, then import them. Results are written to
  `Unix:Python152:sock_out*.txt`.
- Regression: use `Lib/test/regrtest.py`, which compares output with `Lib/test/output`.
  `Mac/Retro68/tests/runtests2.py` only checks that each module imports without error.
- Real-world servers and clients: `nerdistmonk/NetColosseum`.
- The guest DNS server is 10.0.2.3 via DHCP. Lookups of public names fail in this sandbox
  because the host cannot resolve them either; numeric addresses work.
