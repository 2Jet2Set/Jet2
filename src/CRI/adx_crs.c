// CompileFlags: /O2 /Gy
/* CRI ADX critical section (ADXCRS): a nesting counter around SVM_Lock / SVM_Unlock */
#include "cri_ext.h"

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern Sint32 adxcrs_lvl;

// Address: 0x0013C450
void ADXCRS_Init(void)
{
	adxcrs_lvl = 0;
}

// Address: 0x0013C460
// Take the recursive platform lock at every level, not just the first. The level is shared by all threads, so a
// second thread could release a lock it never held and freeze the game.
void ADXCRS_Lock(void)
{
	SVM_Lock();
	adxcrs_lvl++;
}

// Address: 0x0013C480
void ADXCRS_Unlock(void)
{
	adxcrs_lvl--;
	SVM_Unlock();
}

// Address: 0x0025EFEC
Sint32 adxcrs_lvl = 0;

// Address: 0x0025EFF0
Sint32 adxcrs_msk = 0;
