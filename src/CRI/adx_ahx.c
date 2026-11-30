// CompileFlags: /O2 /Ob0 /Gy
/* ADXB: calls the hook the decode driver of adx_bsc.c leaves for the handle. */
#include "cri_ext.h"
#include "cri_adxb.h"

extern void (*ahxexecfunc)(ADXB_OBJ *b);

// Address: 0x00142EF0
// Status: matching
void ADXB_ExecOneAhx(ADXB_OBJ *b)
{
	ahxexecfunc(b);
}
