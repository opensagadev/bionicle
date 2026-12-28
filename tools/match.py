#!/usr/bin/env python3
"""Compile src/ and compare each function's bytes with the original.

    tools/match.py [-v] [ADDR|NAME ...] [src/path/file.cpp ...]
    (a diff's listing cuts long runs of identical instructions; -v prints all)
    (ADDR with or without 0x; NAME = function name. Colour unless piped or NO_COLOR.)

config/symbols.csv says which address each function in src/**/*.c, *.cpp has. The ones that
matching.json calls `different` are left out. Each TU is compiled with the flag set (cflags() below) under wibo into
build/, on all cores, and reused until something it was built from changes
(compile_tu). The function is located in the .obj by its linker name, its bytes
are compared against the original at its address, with the 4
bytes at every relocation masked (the .obj does not know final addresses). What the
mask hides is then checked for each function whose bytes match
(tools/reloccheck.py): a wrong global or callee is a DIFF too. That needs the
object of every file, so it is left out, and said so, until a full run built them.
Exit code is the number of mismatching functions.
"""
import os
import sys
from pathlib import Path

import pefile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import progress  # noqa: E402  (puts wibo and the shared tools on their paths)
import settings  # noqa: E402
from vc8 import compilers  # noqa: E402

ROOT = HERE.parent
EXE = progress.EXE
SRC = ROOT / "src"
BUILD = ROOT / "build"
COMPILER = compilers.get(settings.COMPILER)
VC8 = Path(os.environ.get("VC8", ROOT / progress.TOOLCHAIN / COMPILER.folder))
WINSDK6 = Path(os.environ.get("WINSDK6", ROOT / progress.TOOLCHAIN / COMPILER.sdk))
DXSDK = Path(os.environ.get("DXSDK", ROOT / progress.TOOLCHAIN / "dxsdk"))
MODULE = settings.NAME
VERSION = "original"  # the build res/orig/ holds; a game with a second one gives it another name
FUNCTIONS, ENDS = ROOT / "config/functions.tsv", ROOT / "config/retail-hashes.csv"
COMPLETE = False  # most functions are not written yet
LABEL = ""

# The flags of most games of the time; /Gy only changes packaging: one COMDAT section per function, so each function's
# size is exact. docs/setup.md#flags says how to tell which flags the original had.
CFLAGS = ["/nologo", "/c", "/O2", "/Oy", "/GS", "/EHsc", settings.CRT, "/Gd", "/Gy", "/Z7"]

# Files and folders of src/ that need other flags, proven by matching: {"lib/libvorbis/lib": {"/GS": "/GS-"}} replaces
# one, "" drops it, and {"/O2": "/O2 /Op"} adds one.
EXCEPTIONS = {
    "gameapi": {"/O2": "/O2 /Op"},
    "gameapi/DynoSDK": {"/Op": ""},
    # These hold functions from more than one file of the original, or miss callers that were in theirs: the plain /O2 of
    # the other files would expand small functions which the game calls.
    "game/GenWeapon.cpp": {"/O2": "/O2 /Ob1"},
    "game/debug.cpp": {"/O2": "/O2 /Ob1"},
    "game/jiggy.cpp": {"/O2": "/O2 /Ob1"},
    "game/player.cpp": {"/O2": "/O2 /Ob1"},
    "game/target.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/DynoSDK/Engine/DynoScene.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/DynoSDK/Engine/RigidMass.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/gui/guimaker/GuiMaker.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/rtl/rtl.c": {"/O2": "/O2 /Ob1"},
    "nu2api/nu3d/pc/numtl.c": {"/O2": "/O2 /Ob1"},
    "nu2api/nu3d/pc/nutex.c": {"/O2": "/O2 /Ob1"},
    "nu2api/nu3d/pc/shader_parser.cpp": {"/O2": "/O2 /Ob1"},
    "nu2api/nucore/nudbgprint.c": {"/O2": "/O2 /Ob1"},
    "nu2api/nucore/nustring.c": {"/O2": "/O2 /Ob1"},
    "nu2api/nufmv/pc/Bink": {"/O2": "/O2 /Ob1"},
    "nu2api/nusound3/pc": {"/O2": "/O2 /Ob1"},
    # The PC layer is built without optimization, with frame pointers, and with one copy of each string.
    "nu2api/nuwin32": {"/O2": "/Od /GF", "/Oy": ""},
}


def vc8_bin(src):
    return VC8 / "bin"


def cflags(src):
    """The flag set for one TU (C has no /EHsc; see EXCEPTIONS), and the include folders."""
    src = Path(src).resolve()
    flags = [x for x in CFLAGS if not (src.suffix == ".c" and x == "/EHsc")]
    for place, other in EXCEPTIONS.items():
        if src.is_relative_to((SRC / place).resolve()):
            flags = [new for x in flags for new in other.get(x, x).split()]
    return flags + [f"/IZ:{d}" for d in (SRC, VC8 / "include", DXSDK / "Include", WINSDK6 / "Include")]


def open_exe():
    return pefile.PE(str(EXE), fast_load=True)  # a full parse counts every byte of the exe


def game_names():
    """{address: name} of the functions whose name something in config/ knows"""
    return progress.read_names()


def corrected(sizes):
    pass


def also_wrong(pe, addr, code, relocs):
    return []


sys.modules.setdefault("match", sys.modules[__name__])  # one copy for both, also as a command
from annotated.matching import *  # noqa: E402,F403

if __name__ == "__main__":
    run()  # noqa: F405
