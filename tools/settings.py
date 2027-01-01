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

# the exe's incremental-link jmp thunks: the first address, and the one behind the last. Both 0: it has none
THUNKS = (0x00000000, 0x00000000)

# where the data starts: past the end of .text
DATA = 0x005c7000

# the folder the original was built in, as its __FILE__ strings start
BUILT_AT = ""

# /MT or /MD: how the original was linked with the C runtime
CRT = "/MT"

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
