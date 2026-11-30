// CompileFlags: /O2 /Gy
/* CRI stream joint utilities: SJ_SplitChunk, alone in the game's sj_utl.obj. The tag helpers that
   follow it in the SDK's object (SJ_MakeTag, SJ_SearchTag and the others) read two lookup tables
   in the object's .data, which no link drops and the image does not hold, so the game's object
   did not have them. Written from the disassembly. */
#include "cri_ext.h"

// Address: 0x0013F880
// Status: matching
void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2)
{
	*ck1 = *ck;
	ck2->len = ck1->len;
	if (ck1->len > nbyte)
		ck1->len = nbyte;
	ck2->len -= ck1->len;
	if (ck2->len == 0) {
		ck2->data = 0;
		return;
	}
	ck2->data = ck1->data + ck1->len;
}
