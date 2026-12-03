// CompileFlags: /O1 /Gy
// LinkBefore: JSRF/Files/FileTypeReaders.cpp
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of FileTypeReaders.cpp; docs/layout.md, "The fold")
#include "../../fold.h"

UNUSED(99) NOP256 NOP64 NOP16 END
UNUSED(100) NOP16 NOP1 END
UNUSED(101) REL(101) REL(101) REL(101) REL(101) REL(101) REL(101) NOP8 NOP4 END
UNUSED(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) REL(102) NOP256 NOP32 NOP2 NOP1 END
UNUSED(103) NOP16 END
UNUSED(104) NOP8 NOP2 END
