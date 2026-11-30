// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Actor/CFlock.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CFlock.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(390) REL(390) NOP16 NOP8 NOP4 END
UNUSED(391) NOP32 NOP16 NOP8 NOP4 NOP2 NOP1 END
UNUSED(392) REL(392) REL(392) NOP256 NOP128 NOP32 NOP4 NOP2 NOP1 END
UNUSED(393) REL(393) NOP8 NOP4 NOP2 NOP1 END
UNUSED(394) NOP256 NOP32 NOP8 NOP4 END
