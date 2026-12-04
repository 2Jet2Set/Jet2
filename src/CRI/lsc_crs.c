// CompileFlags: /O2 /Ob0 /Gy
/* CRI linked stream control (LSC): the lock and unlock of its critical section, forwarding to SJCRS's
   (lsc_crs.obj of the SDK). Written from the disassembly. */
#include "fold_lsc_crs.h"
#include "cri_lsc.h"

extern void SJCRS_Lock(void);
extern void SJCRS_Unlock(void);

// Address: 0x00142F00
// Status: matching
// Forwards to the SJCRS critical section lock (LSC lock).
void LSC_LockCrs(Sint32 *lock)
{
	SJCRS_Lock();
}

// Address: 0x00142F10
// Status: matching
// Forwards to the SJCRS critical section unlock (LSC unlock).
void LSC_UnlockCrs(Sint32 *lock)
{
	SJCRS_Unlock();
}
