// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Event/ActMan.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of ActMan.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(1) NOP8 NOP1 END
UNUSED(2) NOP4 NOP2 END
UNUSED(3) NOP8 NOP1 END
UNUSED(4) NOP4 NOP2 NOP1 END
