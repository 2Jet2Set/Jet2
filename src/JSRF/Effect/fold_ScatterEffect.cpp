// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Effect/ScatterEffect.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of ScatterEffect.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(360) REL(360) REL(360) NOP64 END
UNUSED(361) REL(361) REL(361) NOP256 NOP32 NOP4 NOP2 END
UNUSED(362) REL(362) REL(362) REL(362) REL(362) REL(362) NOP64 NOP16 END
UNUSED(363) NOP256 NOP128 NOP32 NOP16 NOP1 END
