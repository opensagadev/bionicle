// from matohero src/nu2api/nucore/nudbgprint.c
#include <stdarg.h>
#include <stdio.h>

#include "nu2api/nucore/nustring.h"

/* The debug-print hooks: DbgFileLine(file, line)(format, ...) records where the message comes
 * from and returns the printer that formats it ("NuError - file(line) : ", the text, a
 * newline, then the message callback and the warning box). Optimized code past the engine in
 * the exe (file name ours). */

/* The file and line of the message being printed (names ours). */
const char *pc_dbg_file;

int pc_dbg_line;

/* The message being built and the formatted text (names ours; sizes are the gaps to the next
 * globals), and the callbacks that see each error and warning message. */
char pc_dbg_message[0x400];

char pc_dbg_text[0x400];

void (*pc_error_callback)(char *);

void (*pc_warning_callback)(char *);

struct PC_NATIVE_DEBUG_STATE;
extern struct PC_NATIVE_DEBUG_STATE PCNativeWarningDebugState;
void PCNativeErrorPrint(struct PC_NATIVE_DEBUG_STATE *state, const char *format, ...);
void PCNativeWarningPrint(struct PC_NATIVE_DEBUG_STATE *state, const char *format, ...);

/* Show a message in the error and warning boxes (names ours). */
void NuErrorBox(char *message);
void NuWarningBox(char *message);

/* Formats "NuError - file(line) : ", the text and a newline into pc_dbg_message, gives it to
 * the error callback if there is one, then shows it. */
void NuErrorPrint(const char *fmt, ...) {
    va_list args;

    sprintf(pc_dbg_message, "NuError - %s(%d) : ", pc_dbg_file, pc_dbg_line);
    va_start(args, fmt);
    vsprintf(pc_dbg_text, fmt, args);
    NuStrCat(pc_dbg_message, pc_dbg_text);
    NuStrCat(pc_dbg_message, "\n");
    if (pc_error_callback != NULL) {
        pc_error_callback(pc_dbg_message);
    }
    NuErrorBox(pc_dbg_message);
}

/* Twin of DbgFileLine; returns the error printer (used for the "Jobs Fucked" report). */
void (*DbgFileLine2(const char *file, int line))(const char *, ...) {
    pc_dbg_file = file;
    pc_dbg_line = line;
    return NuErrorPrint;
}

/* As NuErrorPrint, for warnings. */
void NuWarningPrint(const char *fmt, ...) {
    va_list args;

    sprintf(pc_dbg_message, "NuWarning - %s(%d) : ", pc_dbg_file, pc_dbg_line);
    va_start(args, fmt);
    vsprintf(pc_dbg_text, fmt, args);
    NuStrCat(pc_dbg_message, pc_dbg_text);
    NuStrCat(pc_dbg_message, "\n");
    if (pc_warning_callback != NULL) {
        pc_warning_callback(pc_dbg_message);
    }
    NuWarningBox(pc_dbg_message);
}

/* Returns the warning printer. */
void (*DbgFileLine(const char *file, int line))(const char *, ...) {
    pc_dbg_file = file;
    pc_dbg_line = line;
    return NuWarningPrint;
}

void NuErrorBox(char *message) {
    PCNativeErrorPrint(&PCNativeWarningDebugState, "%s", message);
}

void NuWarningBox(char *message) {
    PCNativeWarningPrint(&PCNativeWarningDebugState, "%s", message);
}
