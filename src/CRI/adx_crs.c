// CompileFlags: /O2 /Gy
/* CRI ADX critical section (ADXCRS): adx_crs.obj of the CRI ADX library.
   A nesting counter around the platform lock (SVM_Lock / SVM_Unlock).
   Written from the disassembly. */
#include "cri_ext.h"

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern Sint32 adxcrs_lvl;

// Address: 0x0013C450
// Status: matching
void ADXCRS_Init(void)
{
	adxcrs_lvl = 0;
}

// Address: 0x0013C460
// Status: modified
// Port: the platform lock is taken every time (it is a critical section the holder can take again, adx_mwin.c). Above,
// only the first level took it, and the level is shared by every thread: on several cores a second thread came in on
// the first's level without the lock, and its unlock released a lock it never held, which the first then kept for
// good and the game froze waiting for it.
void ADXCRS_Lock(void)
{
	SVM_Lock();
	adxcrs_lvl++;
}

// Address: 0x0013C480
// Status: modified
void ADXCRS_Unlock(void)
{
	adxcrs_lvl--;
	SVM_Unlock();
}

// Address: 0x0025EFEC
Sint32 adxcrs_lvl = {0};

// Address: 0x0025EFF0
Sint32 adxcrs_msk = {0};
