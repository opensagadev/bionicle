// from matohero src/nu2api/nucore/nulang.c
#include "nu2api/nucore/nulang.h"

/* Current language. Names from the PS2 prototype. */

static int nuapi_language = 1;

int NuLanguageGet(void) {
    return nuapi_language;
}

void NuLanguageSet(int language) {
    nuapi_language = language;
}
