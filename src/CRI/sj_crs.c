// CompileFlags: /O2 /Gy
/* CRI SJ critical section (sj_crs): the lock nesting counter shared by the
   SJ chunk objects (SJRBF, SJMEM, SJUNI call Lock/Unlock around list
   updates). Only the nesting counter at 0x261784 is kept; the XBE build has
   no thread lock behind it. The counter is volatile: Lock returns the old
   value (the original loads it into eax before the increment), Unlock reads
   the counter back after the store and discards it. Written from the
   disassembly. */
#include "cri_ext.h"

extern volatile Sint32 sjcrs_lvl;

// Address: 0x001434D0
// Status: matching
Sint32 SJCRS_Lock(void)
{
	return sjcrs_lvl++;
}

// Address: 0x001434F0
// Status: matching
// Quality: stand-in (a bare expression statement reads the volatile counter back after the decrement; what tested it there is not known)
// The bare read of the volatile counter is the discarded read-back.
void SJCRS_Unlock(void)
{
	--sjcrs_lvl;
	sjcrs_lvl;
}

// Address: 0x00261784
volatile Sint32 sjcrs_lvl = {0};

// Address: 0x00261788
Sint32 sjcrs_msk = {0};
