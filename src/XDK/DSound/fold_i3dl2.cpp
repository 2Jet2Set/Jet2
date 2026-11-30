// CompileFlags: /O1 /Gy
// LinkBefore: XDK/DSound/i3dl2.cpp
// Layout: stand-in (an unused function the linker's sort of DSOUND's identical functions counts ahead of i3dl2.cpp; docs/layout.md, "The fold")
#include "segments.h"
#include "../../fold.h"

UNUSED(9001) REL(9001) REL(9001) REL(9001) NOP32 NOP16 NOP8 NOP1 END
