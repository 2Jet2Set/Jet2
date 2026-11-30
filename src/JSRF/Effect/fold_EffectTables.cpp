// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Effect/EffectTables.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of EffectTables.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

RAW(121) BYTE(0xF1) BYTE(0x06) STOP
UNUSED(122) NOP16 NOP8 NOP4 END
UNUSED(123) NOP32 NOP8 END
UNUSED(124) NOP16 NOP8 NOP4 END
UNUSED(125) NOP64 NOP32 NOP4 END
