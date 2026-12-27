// from matohero src/stubs/0x49bb00.cpp
#include "game/profile.h"

extern "C" void PCWriteNuConfig(void);

void Profile::WriteNuConfig() {
    PCWriteNuConfig();
}
