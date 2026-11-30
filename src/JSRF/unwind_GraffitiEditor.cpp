// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Graffiti/GraffitiEditor.cpp
// Layout: stand-in (unused unwind blocks the linker's sort of identical blocks counts ahead of GraffitiEditor.cpp; docs/layout.md, "The fold")
#include "../fold.h"

#pragma code_seg(".text$x")
UNUSED(5005) REL(5005) REL(5005) REL(5005) NOP4 END
