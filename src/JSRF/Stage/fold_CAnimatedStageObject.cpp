// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Stage/CAnimatedStageObject.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CAnimatedStageObject.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(299) NOP64 NOP32 NOP16 NOP8 NOP2 NOP1 END
UNUSED(300) NOP64 NOP32 NOP8 NOP2 NOP1 END
UNUSED(301) NOP32 NOP2 NOP1 END
UNUSED(302) NOP128 NOP64 NOP32 NOP8 NOP2 NOP1 END
UNUSED(303) REL(303) NOP16 NOP8 NOP4 NOP2 NOP1 END
UNUSED(304) REL(304) REL(304) REL(304) REL(304) REL(304) REL(304) NOP512 NOP256 NOP128 NOP16 NOP8 NOP4 END
UNUSED(305) NOP8 END
