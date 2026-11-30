// CompileFlags: /O2 /Gy
/* CRI ADX talk: the start by file name and the file system setup, the second object of the talk
   functions (adx_tlk2.obj of the SDK holds the start functions). Its version pointer and string are its
   only data, so they open its read-only data, behind adx_tlk's constants and ahead of the start's
   message, as in the image. */
#include "cri_ext.h"

extern void ADXT_Stop(ADXT adxt);
extern void adxt_start_stm(ADXT adxt);
extern ADXSTM ADXSTM_OpenFnameEx(Char8 *fname, SJ sj);

static const char *const volatile adxt_build = "\nADXT/XB Ver.7.49 Build:Dec 10 2001 17:51:33\n";

// Address: 0x0013AEB0
// Status: matching
// Stops the talk, opens the file by name on the talk's input joint and, when that works,
// prepares the stream and clears the linked-playback flag. The version string pointer is read
// (and dropped) at entry, as in the other CRI objects.
void ADXT_StartFname(ADXT adxt, Char8 *fname)
{
	(void)adxt_build;
	ADXT_Stop(adxt);
	ADXCRS_Lock();
	adxt->stm = ADXSTM_OpenFnameEx(fname, adxt->sjf);
	if (adxt->stm == 0) {
		ADXCRS_Unlock();
		ADXERR_CallErrFunc2("E8101205 ADXT_StartFname: can't open ", fname);
		ADXCRS_Unlock();
		return;
	}
	adxt_start_stm(adxt);
	adxt->lnkflg = 0;
	ADXCRS_Unlock();
}

// Address: 0x0013AF10
// Status: matching
void cvfs_errfunc(void *obj, Char8 *msg)
{
	ADXERR_CallErrFunc1(msg);
}

// Address: 0x0013AF20
// Status: matching
void initAdxDevices(Sint32 *settings_MAYBE)
{
	cvFsEntryErrFunc(cvfs_errfunc, 0);
	cvFsAddDev("MFS", mfCiGetInterface, 0);
	cvFsAddDev("WX", wxCiGetInterface, 0);
	cvFsSetDefDev("WX");
	if (settings_MAYBE != 0)
		cvfssetbuf(*settings_MAYBE);
	else
		cvfssetbuf(0);
	wxFicSetup();
}

// Address: 0x0013AF90
// Status: matching
void FinishAdxDevices(void)
{
	wxFicTeardown();
	cvFsFinish();
}
