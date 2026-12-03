// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Actor/Ball.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of Ball.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(220) NOP256 NOP64 NOP32 NOP16 NOP8 NOP4 END
UNUSED(221) NOP32 NOP8 NOP1 END
UNUSED(222) NOP8 NOP1 END
UNUSED(223) NOP8 NOP2 END
UNUSED(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) REL(224) NOP512 NOP128 NOP64 NOP32 NOP16 NOP8 NOP2 NOP1 END
