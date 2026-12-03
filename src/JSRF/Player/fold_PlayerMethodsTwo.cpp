// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Player/PlayerMethodsTwo.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of PlayerMethodsTwo.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(225) NOP8 NOP2 NOP1 END
UNUSED(226) NOP64 NOP32 NOP4 NOP1 END
UNUSED(227) NOP256 NOP128 NOP32 NOP16 NOP8 NOP1 END
UNUSED(228) NOP4 NOP2 END
UNUSED(229) REL(229) NOP128 NOP16 NOP8 NOP1 END
UNUSED(230) NOP8 NOP4 NOP1 END
UNUSED(231) REL(231) REL(231) REL(231) NOP128 NOP64 NOP16 NOP8 NOP4 NOP1 END
