// CompileFlags: /O2 /Gy
/* CRI ADX audio renderer front end (ADXRNA): adx_rnas.obj of the CRI ADX
   library. Every function is a tail call into the mwRna implementation, so
   the arguments are forwarded untouched (declared without prototypes).
   Written from the disassembly. */
#include "cri_ext.h"

extern void mwRnaInit();
extern void mwRnaFinish();
extern void mwRnaCreate();
// Layout: stand-in (the mwRna functions are declared without prototypes and the forwarders take no parameters, so that each forward compiles to a bare jump; the real signatures are not written)
extern void mwRnaStop();
extern void mwRnaSetTransSw();
extern void mwRnaSetPlaySw();
extern void mwRnaGetTime();
extern void mwRnaGetNumData();
extern void mwRnaExecServer();
extern void mwRnaSetNumChan();
extern void mwRnaSetSfreq();
extern void mwRnaSetOutVol();
extern void mwRnaSetOutPan();
extern void mwRnaSetBitPerSmpl();
extern void mwRnaDestroy(ADXRNA rna);
extern void mwRnaSetStmHdInfo(ADXRNA rna, Sint32 b, Sint32 *out);

// Address: 0x0013C490
// Status: matching
void ADXRNA_Init(void)
{
	mwRnaInit();
}

// Address: 0x0013C4A0
// Status: matching
void ADXRNA_Finish(void)
{
	mwRnaFinish();
}

// Address: 0x0013C4B0
// Status: matching
void ADXRNA_Create()
{
	mwRnaCreate();
}

// Address: 0x0013C4C0
// Status: matching
void ADXRNA_Destroy(ADXRNA rna)
{
	mwRnaStop(rna);
	mwRnaDestroy(rna);
}

// Address: 0x0013C4E0
// Status: matching
void ADXRNA_Stop()
{
	mwRnaStop();
}

// Address: 0x0013C4F0
// Status: matching
void ADXRNA_SetTransSw()
{
	mwRnaSetTransSw();
}

// Address: 0x0013C500
// Status: matching
void ADXRNA_SetPlaySw()
{
	mwRnaSetPlaySw();
}

// Address: 0x0013C510
// Status: matching
void ADXRNA_GetTime()
{
	mwRnaGetTime();
}

// Address: 0x0013C520
// Status: matching
void ADXRNA_GetNumData()
{
	mwRnaGetNumData();
}

// Address: 0x0013C530
// Status: matching
Sint32 ADXRNA_GetNumRoom(void)
{
	return 0x7fffffff;
}

// Address: 0x0013C540
// Status: matching
void ADXRNA_ExecServer()
{
	mwRnaExecServer();
}

// Address: 0x0013C550
// Status: matching
void ADXRNA_SetNumChan()
{
	mwRnaSetNumChan();
}

// Address: 0x0013C560
// Status: matching
void ADXRNA_SetSfreq()
{
	mwRnaSetSfreq();
}

// Address: 0x0013C570
// Status: matching
void ADXRNA_SetOutVol()
{
	mwRnaSetOutVol();
}

// Address: 0x0013C580
// Status: matching
void ADXRNA_SetOutPan()
{
	mwRnaSetOutPan();
}

// Address: 0x0013C590
// Status: matching
void ADXRNA_SetBitPerSmpl()
{
	mwRnaSetBitPerSmpl();
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_ClearBuf()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetPcmType()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetTotalNumSmpl()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetWavFname()
{
}

// Address: 0x0013C5A0
// Status: matching
Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, Sint32 b)
{
	Sint32 r;
	mwRnaSetStmHdInfo(rna, b, &r);
	return r;
}
