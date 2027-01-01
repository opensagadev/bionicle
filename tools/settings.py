"""What the tools have to know about this game. `make init` of the template finds it in the exe, except for the sources
among LIBRARIES. After a correction, run `make refresh`; after another COMPILER or library, `make vc8` first.
"""

# the short name of the project; also what `// TODO NAME 0x...` comments start with
NAME = "BIONICLE"

# the game's full name
TITLE = "BIONICLE Heroes"

# the file name of the original in res/orig/
EXE = "Bionicle.exe"

# owner/name on GitHub, or empty
REPOSITORY = "opensagadev/bionicle"

# what built the original: a name in tools/decomp-tools/vc8/compilers.py
COMPILER = "vc71-sp1"

# what it was built with: names in tools/decomp-tools/vc8/toolchain.json. The ones we compile go into src/lib/.
# It loads d3dx9_30.dll and XINPUT1_1.dll, which are those of the April 2006 SDK
LIBRARIES = ["dxsdk-apr2006"]

# the address ranges of the game's own code. What lies outside is not counted
CODE = [(0x00401000, 0x005b4a34), (0x005c4fd8, 0x005c6d1a)]

# addresses of library functions in CODE that have no name in config/functions.tsv.
# The linker's import stubs (`jmp [table]`) for Direct3D, DirectInput, XInput and RtlUnwind, one run each
LIBRARY_FUNCTIONS = (0x587dc2, 0x587de0, 0x5898b0, 0x58b45c, 0x5b4a22, 0x5c51d8, 0x5c66db, 0x5c6d1a)

# the exe's incremental-link jmp thunks: the first address, and the one behind the last. Both 0: it has none
THUNKS = (0x00000000, 0x00000000)

# where the data starts: past the end of .text
DATA = 0x005c7000

# the folder the original was built in, as its __FILE__ strings start
BUILT_AT = ""

# /MT or /MD: how the original was linked with the C runtime
CRT = "/MT"

# its compiler flags. /Gy only changes packaging: one COMDAT section per function, so each function's size is exact.
# tools/decomp-tools/docs/setup.md#flags says how to tell which flags the original had. C files get no /EHsc
CFLAGS = ["/nologo", "/c", "/O2", "/Oy", "/GS", "/EHsc", CRT, "/Gd", "/Gy", "/Z7"]

# files and folders of src/ that need other flags, proven by matching: {"lib/libvorbis/lib": {"/GS": "/GS-"}} replaces
# one, "" drops it, and {"/O2": "/O2 /Op"} adds one
EXCEPTIONS = {
    "gameapi": {"/O2": "/O2 /Op"},
    "gameapi/DynoSDK": {"/Op": ""},
    # These hold functions from more than one file of the original, or miss callers that were in theirs: the plain /O2 of
    # the other files would expand small functions which the game calls.
    "game/GenWeapon.cpp": {"/O2": "/O2 /Ob1"},
    "game/debug.cpp": {"/O2": "/O2 /Ob1"},
    "game/jiggy.cpp": {"/O2": "/O2 /Ob1"},
    "game/target.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/DynoSDK/Engine/DynoScene.cpp": {"/O2": "/O2 /Ob1"},
    "gameapi/DynoSDK/Engine/RigidMass.cpp": {"/O2": "/O2 /Ob1"},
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

# whether it was linked with /opt:ref and /opt:icf: without what nothing uses, equal functions once
FOLDS = True

# windows, or console for a program that starts at main
SUBSYSTEM = "windows"

# functions of the C runtime that the compiler calls on its own
HELPERS = {
    0x005b4d0c: "__ftol2",
    0x005b4c97: "@__security_check_cookie@4",
    0x005b7010: "_memset",
    0x005b4d90: "__allshl",
    0x005b6930: "__allmul",
    0x005b6f60: "__alldiv",
    0x005b68c0: "__aulldiv",
    0x005c0b80: "__aulldvrm",
}

# .def files for DLLs that the toolchain has no import library for
IMPORTS = ["tools/imports/binkw32.def"]

# the folder in src/ for a function that nothing places
GAME_FOLDER = "game"

# the game's own functions that were asm in its source: {address: the digest of its text}. Each entry pins one function, from
# its first line to the closing brace, so asm can neither grow nor sit in an inexact function. Adding one needs the
# maintainer; what it needs: tools/decomp-tools/docs/manifest.md, "Asm"
ASM = {
    # NuVecMtxTransformOutcodePC: saves every register it uses itself, inside the frame the compiler made.
    0x0053d8b0: "3db5b18c1a1d0f93d7b2a7859bea02457e5779c5b17c42f504677733d53b62ee",
    # CpuDetectFeatures: pushfd, popfd and cpuid, which the compiler never generates from C; the source is saga-pc's.
    0x005840e0: "2f1a1d04c1366653311a53085f63a502f6a7970ce37daa0c523cbd982e9a256f",
}

# headers whose macros are asm of the game's own source: {file: sha256}. Only the functions in ASM may use them
ASM_MACROS = {}

# third-party code the game really was built from, asm and all, and its license: {path: sha256 of the file}. An edit to one
# of these files is checked like any other file
ALLOWED = {
    # The inline function VuVecMagnitude: SSE in a game compiled for plain x87 code, where the PS2 version has VU0
    # instructions. ASM below pins only what a .c or .cpp file has.
    "src/gameapi/DynoSDK/VuVecMagnitude.h": "178724355d1ad926d953e5c4c9eed61b3a5f0204988fe388d36b9f553a3f44a6",
}

# files whose matched functions are not one contiguous run of the exe, though the linker lays a translation unit out
# contiguously: {file: why}. Inlines and templates the linker folded away can land elsewhere, and are listed here with what
# they are. Any other entry is debt: split the file, delete the entry (one that no longer interleaves with a file outside
# this table is an error, so the table only shrinks).
# These came with the import: matohero has the functions in other files than the exe's order says.
LAYOUT_EXEMPT = {
    "src/game/GameMgr.cpp": "1 function at 0x402990 belongs near camera.cpp",
    "src/game/GenWeapon.cpp": "2 functions at 0x414140 to 0x42b980 belong near creature_lerahk.cpp and creature_sidorak.cpp and download.cpp and editor.cpp",
    "src/game/GuiGame.cpp": "6 functions at 0x401090 to 0x49f4d0 belong near AmbSounds.cpp and VuVec.cpp and radar.cpp",
    "src/game/creaturemgr.cpp": "2 functions at 0x405710 to 0x405840 belong near creature.cpp",
    "src/game/levelmgr.cpp": "2 functions at 0x4055f0 and 0x419ad0 (an inline of WeaponManager.h) belong near creature.cpp and creaturemgr.cpp",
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
