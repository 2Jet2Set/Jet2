// CompileFlags: /O1 /Gy
// LinkBefore: MUSASHI/MemStreamEntryPoints.cpp
// Layout: stand-in (unused unwind blocks the linker's sort of identical blocks counts ahead of MemStreamEntryPoints.cpp; docs/layout.md, "The fold")
#include "../fold.h"

#pragma code_seg(".text$x")
UNUSED(5006) REL(5006) REL(5006) REL(5006) NOP4 END
