#!/usr/bin/env python3
"""Check matches without the exe (CI, or anyone without one).

    tools/manifest.py verify [-s] [file...] compile src/ and compare every function and
                                            variable with config/retail-hashes.csv
                                            (needs the compiler, not the exe); -s also reports
                                            the inexact ones. Exit code = number of
                                            problems.
    tools/manifest.py generate              the same as tools/decomp.py retail: write
                                            that file (needs the exe and the compiler)
    tools/manifest.py allow                 rewrite config/unchecked.tsv: a
                                            maintainer's word for what src/ compiles
                                            unchecked

A function passes when it has the hash of the original's bytes with every
address filled in from config/symbols.csv (tools/decomp-tools/annotated/retail.py).
docs/manifest.md says what that proves and what the file publishes.

A full verify also checks that no address has two functions
(duplicate_addresses), that no two files' matched address ranges interleave
(verify_layout), and that src/ compiles nothing that escapes all of this
(tools/decomp-tools/annotated/surface.py).

MANIFEST and CONSTS are written from the exe for the tools that search for a
match. They say where each operand of the original points.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.modules.setdefault("manifest", sys.modules[__name__])  # one copy for both, also as a command
import match  # noqa: E402

ROOT = match.ROOT
HASHES = ROOT / "config/retail-hashes.csv"
MANIFEST = ROOT / "build/manifest.tsv"
CONSTS = ROOT / "build/consts.tsv"
DATA = (match.VERSION,)
STARTS = ROOT / "config/starts.txt"
UNCHECKED = ROOT / "config/unchecked.tsv"
NOTES = ONLY_NOTES = ROOT / "docs/functions"
PRAGMAS = set()
SWITCH = None
# Third-party code the game really was built from, asm and all, and its license: {path: sha256 of the file}. Pinned by
# content: an edit to one of these files is checked like any other file.
ALLOWED = {
    # The inline function VuVecMagnitude: SSE in a game compiled for plain x87 code, where the PS2 version has VU0
    # instructions. ASM below pins only what a .c or .cpp file has.
    "src/gameapi/DynoSDK/VuVecMagnitude.h": "178724355d1ad926d953e5c4c9eed61b3a5f0204988fe388d36b9f553a3f44a6",
}
# The game's own functions that were asm in its source. Each entry pins one
# function, from its first line to the closing brace, so asm can neither
# grow nor sit in an inexact function, and adding one needs the maintainer. What an entry needs: docs/manifest.md, "Asm".
# {address: the digest of its pinned text}
ASM = {
    # NuVecMtxTransformOutcodePC: saves every register it uses itself, inside the frame the compiler made.
    0x0053d8b0: "3db5b18c1a1d0f93d7b2a7859bea02457e5779c5b17c42f504677733d53b62ee",
    # CpuDetectFeatures: pushfd, popfd and cpuid, which the compiler never generates from C; the source is saga-pc's.
    0x005840e0: "2f1a1d04c1366653311a53085f63a502f6a7970ce37daa0c523cbd982e9a256f",
}

# Files whose matched functions are not one contiguous run of the exe, though
# the linker lays a translation unit out contiguously: {file: why}. Inlines and
# templates the linker folded away can land elsewhere, and are listed here with
# what they are. Any other entry is debt: split the file, delete the entry (one
# that no longer interleaves with a file outside this table is an error, so the
# table only shrinks). These came with the import: matohero has the functions in other files than the exe's order says.
LAYOUT_EXEMPT = {
    "src/game/GameMgr.cpp": "1 function at 0x402990 belongs near camera.cpp",
    "src/game/GenWeapon.cpp": "2 functions at 0x414140 to 0x42b980 belong near creature_lerahk.cpp and creature_sidorak.cpp and download.cpp and editor.cpp",
    "src/game/GuiGame.cpp": "6 functions at 0x401090 to 0x49f4d0 belong near AmbSounds.cpp and VuVec.cpp and radar.cpp",
    "src/game/creaturemgr.cpp": "2 functions at 0x405710 to 0x405840 belong near creature.cpp",
    "src/game/levelmgr.cpp": "2 functions at 0x4055f0 and 0x419ad0 (an inline of WeaponManager.h) belong near creature.cpp and creaturemgr.cpp",
    "src/gameapi/DynoSDK/Engine/EndPointList.cpp": "5 functions at 0x5a26e0 to 0x5a2930 belong near BroadPhase.cpp and DynoTri.cpp",
    "src/gameapi/DynoSDK/VuVec.cpp": "1 function at 0x4055d0 belongs near creature.cpp",
    "src/gameapi/edlevel/edclass.cpp": "1 function at 0x5292f0 belongs near edspline.cpp and unk_005292e0.cpp",
    "src/gameapi/edlevel/eddraw.cpp": "4 functions at 0x502970 to 0x502b60 belong near edspecial.cpp",
    "src/gameapi/edlevel/edlevel.cpp": "1 function at 0x52d860 belongs near vfx_ed.c",
    "src/gameapi/edlevel/edpropertytool.cpp": "3 functions at 0x5292d0 to 0x5366b0 belong near edbase.cpp and edcursortool.cpp and edsplinetool.cpp and partterr.cpp and unk_005292e0.cpp",
    "src/gameapi/edlevel/edregistary.cpp": "2 functions at 0x5031a0 to 0x5031d0 belong near edspecial.cpp",
    "src/gameapi/edlevel/edspline.cpp": "3 functions at 0x401040 to 0x536400 belong near AmbSounds.cpp and VuVec.cpp and edbase.cpp and edclass.cpp",
    "src/nu2api/gamelib/pc/debris_d3d.cpp": "2 functions at 0x534050 to 0x5340b0 belong near debris_pc.c",
    "src/nu2api/nu3d/pc/nudlist_pc.c": "3 functions at 0x5560c0 to 0x556190 belong near nudlist.c and nurndrstencil.cpp",
    "src/nu2api/nu3d/pc/nugobj.c": "5 functions at 0x558570 to 0x5587b0 belong near nurndrstencil.cpp",
    "src/nu2api/nu3d/pc/nurndrshadow.c": "10 functions at 0x558090 to 0x558510 belong near nurndrstencil.cpp",
    "src/nu2api/nu3d/pc/shaderSemantics.cpp": "1 function at 0x58cd20 belongs near nushaderkey.cpp and nushaderobject_pc.cpp",
    "src/nu2api/nu3d/pc/shader_buffer_allocator.cpp": "5 functions at 0x58d550 to 0x58d5e0 belong near nushaderkey.cpp and nushadermanager.cpp",
    "src/nu2api/nucore/pc/folded_pc.c": "the linker folded functions with the same code into one",
    "src/unplaced/unk_0049ef90.cpp": "the linker folded functions with the same code into one",
    "src/unplaced/unk_0055baa0.c": "the linker folded functions with the same code into one",
    "src/unplaced/unk_03543174.cpp": "2 functions at 0x59eaa0 to 0x59eac0 belong near DynoEditor.cpp",
}

from annotated.verifying import *  # noqa: E402,F403

if __name__ == "__main__":
    run()  # noqa: F405
