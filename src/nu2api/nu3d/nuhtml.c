// from matohero src/nu2api/nu3d/nuhtml.c
#include "nu2api/nu3d/nuhtml.h"

#include "nu2api/nucore/nustring.h"

#include <stdarg.h>
#include <stdio.h>

/* HTML debug dumps (PS2: nu3d/nuhtml.c): text collects in a buffer that is written out
 * once it passes 3 KB. Names from the PS2 prototype (buffer, txt and flush are globals
 * there; static here, as the names are generic). The PS2's graphs, bitmaps and other
 * headings aren't in the PC exe. In PC order. */

char unknown[8] = "unknown";
static char *vgheader3[2] = {"<TR><TD></TD></TR><CENTER>\r\n", "\r\n"};

NUFILE hfh;

static char buffer[4096];

static char *txt;

static char *flush;

/* Inlined everywhere, so the linker dropped it from the PC exe. */
__inline void NuHtmlFlush(int force) {
    if ((txt > flush) | force) {
        NuFileWriteString(hfh, buffer);
        txt = buffer;
        flush = buffer + 3072;
    }
}

void NuHtmlBegin(NUFILE fh) {
    hfh = fh;
    txt = buffer;
    flush = buffer + 3072;
}

void NuHtmlWrite(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);
    NuHtmlFlush(0);
}

void NuHtmlHeading1(char *msg, ...) {
    va_list args;

    if (msg == NULL || *msg == '\0') {
        msg = unknown;
    }
    NuHtmlWrite("<table width=100%c bgcolor=#CFCFE5><tr><td><font face=arial size=+3> ", '%');
    va_start(args, msg);
    vsprintf(txt, msg, args);
    txt += NuStrLen(txt);
    va_end(args);
    NuHtmlWrite("</font></table>\n");
}

void NuHtmlBanner(void) {
    NuHtmlWrite("<table   width=100%c height=20 bgcolor=#FF0000><tr><td><font face=arial size=+2></font></table>", '%');
}

void NuHtmlEnd(void) {
    NuHtmlFlush(1);
    hfh = 0;
}
