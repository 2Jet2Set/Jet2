// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Player/PlayerHalfpipe.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of PlayerHalfpipe.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(246) NOP256 NOP128 NOP16 NOP8 NOP2 NOP1 END
UNUSED(247) REL(247) NOP16 NOP4 NOP2 END
UNUSED(248) REL(248) REL(248) NOP256 NOP64 NOP32 NOP2 NOP1 END
UNUSED(249) NOP16 NOP8 NOP4 END
