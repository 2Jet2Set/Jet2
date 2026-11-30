// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Menu/CMissionMenu.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of CMissionMenu.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

RAW(184) BYTE(0xF1) BYTE(0x04) BYTE(0x00) BYTE(0x00) STOP
UNUSED(185) NOP64 NOP32 NOP1 END
UNUSED(186) NOP256 NOP16 NOP4 NOP2 END
UNUSED(187) NOP8 NOP2 END
UNUSED(188) NOP8 NOP2 NOP1 END
RAW(189) BYTE(0x04) STOP
UNUSED(190) NOP8 NOP4 NOP2 END
