// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Sound/PlayerSounds.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of PlayerSounds.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

RAW(271) BYTE(0x05) STOP
UNUSED(272) NOP32 NOP4 NOP2 NOP1 END
UNUSED(273) REL(273) NOP4 NOP2 END
UNUSED(274) REL(274) NOP4 NOP1 END
