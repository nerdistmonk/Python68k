cmake_minimum_required(VERSION 3.16)
project(python152 C CXX)

# Static classic-Mac Python 1.5.2 core, built with Retro68 (GCC).
# Optional packages (GUSI, Tk, gdbm, zlib, ...) are not built.

set(PY ${CMAKE_CURRENT_SOURCE_DIR}/../..)

# Where the interpreter finds its Lib directory, in Mac path syntax.
set(PY_MAC_LIBDIR "Unix:Python152:Lib" CACHE STRING "Mac path of the Python Lib directory")

set(PY_CORE_SOURCES
    ${PY}/Objects/abstract.c
    ${PY}/Objects/bufferobject.c
    ${PY}/Objects/classobject.c
    ${PY}/Objects/cobject.c
    ${PY}/Objects/complexobject.c
    ${PY}/Objects/dictobject.c
    ${PY}/Objects/fileobject.c
    ${PY}/Objects/floatobject.c
    ${PY}/Objects/frameobject.c
    ${PY}/Objects/funcobject.c
    ${PY}/Objects/intobject.c
    ${PY}/Objects/listobject.c
    ${PY}/Objects/longobject.c
    ${PY}/Objects/methodobject.c
    ${PY}/Objects/moduleobject.c
    ${PY}/Objects/object.c
    ${PY}/Objects/rangeobject.c
    ${PY}/Objects/sliceobject.c
    ${PY}/Objects/stringobject.c
    ${PY}/Objects/tupleobject.c
    ${PY}/Objects/typeobject.c
    ${PY}/Parser/acceler.c
    ${PY}/Parser/bitset.c
    ${PY}/Parser/grammar.c
    ${PY}/Parser/grammar1.c
    ${PY}/Parser/intrcheck.c
    ${PY}/Parser/listnode.c
    ${PY}/Parser/myreadline.c
    ${PY}/Parser/node.c
    ${PY}/Parser/parser.c
    ${PY}/Parser/parsetok.c
    ${PY}/Parser/tokenizer.c
    ${PY}/Python/bltinmodule.c
    ${PY}/Python/ceval.c
    ${PY}/Python/compile.c
    ${PY}/Python/errors.c
    ${PY}/Python/getargs.c
    ${PY}/Python/getcompiler.c
    ${PY}/Python/getcopyright.c
    ${PY}/Python/getmtime.c
    ${PY}/Python/getopt.c
    ${PY}/Python/getplatform.c
    ${PY}/Python/getversion.c
    ${PY}/Python/graminit.c
    ${PY}/Python/import.c
    ${PY}/Python/marshal.c
    ${PY}/Python/modsupport.c
    ${PY}/Python/mystrtoul.c
    ${PY}/Python/pystate.c
    ${PY}/Python/pythonrun.c
    ${PY}/Python/structmember.c
    ${PY}/Python/sysmodule.c
    ${PY}/Python/traceback.c
    ${PY}/Python/thread.c
    ${PY}/Python/importdl.c
    ${PY}/Python/frozen.c
    ${PY}/Modules/getbuildinfo.c
    ${PY}/Modules/posixmodule.c
    ${PY}/Modules/timemodule.c
    ${PY}/Modules/stropmodule.c
    ${PY}/Modules/structmodule.c
    ${PY}/Modules/mathmodule.c
    ${PY}/Modules/binascii.c
    ${PY}/Modules/operator.c
    ${PY}/Modules/md5module.c
    ${PY}/Modules/md5c.c
    ${PY}/Modules/arraymodule.c
    ${PY}/Modules/cStringIO.c
    ${PY}/Modules/cmathmodule.c
    ${PY}/Modules/regexmodule.c
    ${PY}/Modules/regexpr.c
    ${PY}/Modules/rotormodule.c
    ${PY}/Modules/cPickle.c
    ${PY}/Modules/pcremodule.c
    ${PY}/Modules/pypcre.c
    ${PY}/Modules/errnomodule.c
    ${PY}/Modules/newmodule.c
    ${PY}/Modules/shamodule.c
    ${PY}/Modules/timingmodule.c
    ${PY}/Modules/parsermodule.c
    ${PY}/Mac/Modules/gestaltmodule.c
    ${PY}/Mac/Modules/macosmodule.c
    ${PY}/Modules/soundex.c
    ${PY}/Modules/audioop.c
    ${PY}/Modules/imageop.c
    ${PY}/Modules/rgbimgmodule.c
    ${PY}/Mac/Modules/qd/Qdmodule.c
    ${PY}/Mac/Modules/win/Winmodule.c
    ${PY}/Mac/Modules/menu/Menumodule.c
    ${PY}/Mac/Modules/dlg/Dlgmodule.c
    ${PY}/Mac/Modules/ctl/Ctlmodule.c
    ${PY}/Mac/Modules/res/Resmodule.c
    ${PY}/Mac/Modules/macfsmodule.c
    ${PY}/Mac/Python/getapplbycreator.c
    ${CMAKE_CURRENT_SOURCE_DIR}/macargs.c
    ${PY}/Python/dup2.c
    ${PY}/Mac/Compat/chdir.c
    ${PY}/Mac/Compat/mkdir.c
    ${PY}/Mac/Compat/rmdir.c
    ${PY}/Modules/main.c
)

add_application(python CONSOLE ${PY_CORE_SOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/builtins.c ${CMAKE_CURRENT_SOURCE_DIR}/macsupport.c ${CMAKE_CURRENT_SOURCE_DIR}/macposix.c ${CMAKE_CURRENT_SOURCE_DIR}/macstubs.c ${CMAKE_CURRENT_SOURCE_DIR}/main.c ${CMAKE_CURRENT_SOURCE_DIR}/socket/macsocket.c ${CMAKE_CURRENT_SOURCE_DIR}/socket/_socketmodule.c ${PY}/Modules/selectmodule.c ${CMAKE_CURRENT_SOURCE_DIR}/termy/termy_client.c ${CMAKE_CURRENT_SOURCE_DIR}/termy/termy_console.c ${CMAKE_CURRENT_SOURCE_DIR}/termy/termy_line.c ${CMAKE_CURRENT_SOURCE_DIR}/Python.r)

# the ArLeeTermy add-on (copied from nerdistmonk/ArLeeTermy, addon/) takes over
# the console's input and output when ArLeeTermy is running
set_target_properties(python PROPERTIES LINK_FLAGS "-Wl,--wrap=_consolewrite -Wl,--wrap=_consoleread")

set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/socket/_socketmodule.c ${PY}/Modules/selectmodule.c PROPERTIES
    COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/socket/macsocket_compat.h")

target_include_directories(python PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/socket/include
    ${PY}/Include
    ${PY}/Python
    ${PY}/Mac/Include
)
target_compile_definitions(python PRIVATE
    PY_MAC_LIBDIR="${PY_MAC_LIBDIR}"
    NO_THREADS=1
)
target_link_libraries(python m)
# Python 1.5.2 detects integer overflow by wrap-around arithmetic, which
# GCC's optimizer would otherwise assume cannot happen.
target_compile_options(python PRIVATE -fwrapv)
set_target_properties(python PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS ON)
