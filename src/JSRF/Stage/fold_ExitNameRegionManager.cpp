// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Stage/ExitNameRegionManager.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of ExitNameRegionManager.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(30) NOP4 NOP2 END
UNUSED(31) NOP8 END
UNUSED(32) END
UNUSED(33) NOP16 NOP8 NOP2 NOP1 END
RAW(34) BYTE(0xF1) BYTE(0x01) BYTE(0x00) STOP
RAW(35) BYTE(0x01) STOP
UNUSED(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) REL(36) NOP256 NOP64 NOP32 NOP8 NOP4 NOP2 END
UNUSED(37) NOP512 NOP64 NOP32 NOP4 NOP2 END
UNUSED(38) NOP8 NOP1 END
