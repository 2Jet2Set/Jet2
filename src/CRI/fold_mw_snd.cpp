// CompileFlags: /O1 /Gy
// LinkBefore: CRI/mw_snd.c
// Layout: stand-in (unused functions the linker's sort of identical functions counts ahead of mw_snd.c; docs/layout.md, "The fold")
#include "../fold.h"

UNUSED(790) NOP8 NOP1 END
UNUSED(791) REL(791) REL(791) NOP512 NOP64 NOP8 NOP1 END
UNUSED(792) REL(792) REL(792) REL(792) REL(792) NOP256 NOP32 NOP4 NOP2 END
UNUSED(793) REL(793) REL(793) NOP32 NOP16 NOP4 NOP1 END
