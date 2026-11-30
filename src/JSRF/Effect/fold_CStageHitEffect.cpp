// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Effect/CStageHitEffect.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CStageHitEffect.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(333) REL(333) NOP16 NOP8 NOP4 NOP1 END
UNUSED(334) REL(334) REL(334) REL(334) REL(334) NOP128 NOP32 NOP4 NOP2 END
UNUSED(335) NOP16 NOP4 NOP2 END
UNUSED(336) NOP32 NOP8 NOP2 END
