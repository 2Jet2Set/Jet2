// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Player/CPlayer.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CPlayer.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(139) NOP16 NOP4 END
UNUSED(140) NOP16 NOP4 NOP1 END
UNUSED(141) NOP32 NOP16 NOP8 NOP4 NOP2 END
UNUSED(142) NOP32 NOP8 NOP1 END
UNUSED(143) NOP64 NOP32 NOP2 NOP1 END
UNUSED(144) NOP16 NOP8 NOP1 END
UNUSED(145) REL(145) NOP16 NOP8 NOP4 NOP1 END
UNUSED(146) REL(146) NOP16 NOP8 NOP4 END
