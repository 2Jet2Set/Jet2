// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Stage/CPlacedModel.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CPlacedModel.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(456) NOP16 NOP8 NOP2 END
UNUSED(457) REL(457) NOP16 NOP8 NOP4 END
