// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Effect/RibbonTrail.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of RibbonTrail.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(18) NOP4 NOP2 NOP1 END
UNUSED(19) NOP2 NOP1 END
UNUSED(20) NOP8 END
RAW(21) BYTE(0xF1) BYTE(0x02) STOP
