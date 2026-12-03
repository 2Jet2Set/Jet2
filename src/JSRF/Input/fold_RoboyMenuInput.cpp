// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Input/RoboyMenuInput.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of RoboyMenuInput.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(191) NOP32 NOP1 END
UNUSED(192) NOP32 NOP16 NOP4 NOP2 END
UNUSED(193) NOP8 NOP4 NOP1 END
RAW(194) BYTE(0xF1) BYTE(0x08) STOP
UNUSED(195) NOP128 NOP64 NOP32 NOP8 NOP4 NOP2 NOP1 END
RAW(196) BYTE(0xF1) BYTE(0x06) BYTE(0x00) STOP
UNUSED(197) NOP8 NOP2 END
