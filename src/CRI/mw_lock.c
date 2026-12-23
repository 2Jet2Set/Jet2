// CompileFlags: /O2 /Gy
/* Lock helpers for wxCi (wxci.c) and mwRna (mw_rna.c): the server manager's lock and unlock, and two functions that
drop and retake every lock the current thread holds */
#include "cri_ext.h"

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern int __stdcall GetThreadPriority(void *thread);
static void *GetCurrentThread(void)
{
	return (void *)-2;
}

// Address: 0x00143790
void wxCrsLock(void)
{
	SVM_Lock();
}

// Address: 0x001437A0
void wxCrsUnlock(void)
{
	SVM_Unlock();
}

// Address: 0x001437B0
// Releases the lock until the thread's priority leaves 15, or it no longer holds the ADX lock (or this could loop
// forever). Returns the number of unlocks, for wxCrsRestoreLock.
extern Sint32 adxm_lock_level;
extern volatile unsigned int adxm_lock_owner;
extern unsigned int __stdcall GetCurrentThreadId(void);
Sint32 wxCrsForceUnlock(void)
{
	Sint32 n;
	for (n = 0; adxm_lock_level > 0 && adxm_lock_owner == GetCurrentThreadId(); n++) {
		if (GetThreadPriority(GetCurrentThread()) != 15)
			break;
		SVM_Unlock();
	}
	return n;
}

// Address: 0x001437D0
void wxCrsRestoreLock(Sint32 n)
{
	while (n > 0) {
		SVM_Lock();
		n--;
	}
}
