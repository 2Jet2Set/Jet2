// CompileFlags: /O2 /Gy
/* CRI ADX file system layer (ADXF): adx_fs.obj of the CRI ADX library. Only
   the command history recorder and the ADXF stop/close paths are recovered here. The history is a ring of
   256 sixteen byte entries (0x26BC40) indexed by
   adxf_hstry_no; adxf_cmd_ncall counts the calls of each command. Written
   from the disassembly; the name is the SDK symbol adxf_SetCmdHstry. */
#include "cri_ext.h"

typedef struct {
	Uint8 cmd;
	Sint8 phase;
	Uint16 no;
	Sint32 a;
	Sint32 b;
	Sint32 c;
} ADXF_HSTRY;

extern ADXF_HSTRY adxf_cmd_hstry[256];
extern Sint32 adxf_hstry_no;
extern Uint16 adxf_cmd_ncall[];

// Address: 0x0013D4E0
// Status: matching
void adxf_SetCmdHstry(Sint32 cmd, Sint32 phase, Sint32 a, Sint32 b, Sint32 c)
{
	Sint32 idx = adxf_hstry_no % 256;
	ADXF_HSTRY *e = &adxf_cmd_hstry[idx];
	if (phase == 0)
		adxf_cmd_ncall[cmd]++;
	e->cmd = cmd;
	e->phase = phase;
	e->no = adxf_cmd_ncall[cmd];
	e->a = a;
	e->b = b;
	e->c = c;
	adxf_hstry_no = idx + 1;
}

typedef struct {
	Uint8 used;
	Sint8 stat;
	Sint8 sjKeep_MAYBE;
	Sint8 pad_0x03;
	ADXSTM stm;
	SJ sj;
	Sint32 unused_0x0c;
	Sint32 unused_0x10;
	Sint32 readBytes;
	Sint32 unused_0x18;
	Sint32 unused_0x1c;
	Sint32 curOfst;
	Sint32 ocbiArg1_MAYBE;
	Sint32 ocbiArg2_MAYBE;
	Sint32 unused_0x2c[0x4e - 0xb];
} ADXF;

extern ADXF adxf_obj[16];
extern Sint32 adxf_ocbi_fg;
extern void NoOp(Sint32 a, Sint32 b);
extern void ADXERR_CallErrFunc1(const char *msg);
extern void ADXCRS_Lock(void);
extern void ADXCRS_Unlock(void);
extern Sint32 ADXT_GetStat(void *obj);
extern void ADXSTM_Stop(ADXSTM stm);
extern void ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *nbyte);
extern void ADXSTM_Close(ADXSTM stm);

// Address: 0x0013D550
// Status: matching
void adxf_CloseSjStm(ADXF *adxf)
{
	if (adxf->sj != 0 && adxf->sjKeep_MAYBE == 0) {
		if (adxf_ocbi_fg == 1)
			NoOp(adxf->ocbiArg1_MAYBE, adxf->ocbiArg2_MAYBE);
		adxf->sj->vtbl->Destroy(adxf->sj);
		adxf->sj = 0;
	}
}

// Address: 0x0013D5A0
// Status: matching
Sint32 ADXF_Stop(ADXF *adxf)
{
	Sint32 nbyte;
	adxf_SetCmdHstry(5, 0, (Sint32)adxf, -1, -1);
	if (adxf == 0) {
		ADXERR_CallErrFunc1("E9040822:'adxf' is NULL.(ADXF_Stop)");
		return -3;
	}
	if (adxf->stat == 1)
		return adxf->readBytes;
	if (adxf->stat == 3) {
		adxf->stat = 1;
		return adxf->readBytes;
	}
	if (adxf->stm == 0) {
		ADXERR_CallErrFunc1("E9040823:'adxf->stm' is NULL.(ADXF_Stop)");
		return -1;
	}
	ADXSTM_Stop(adxf->stm);
	ADXCRS_Lock();
	ADXSTM_GetCurOfst(adxf->stm, &nbyte);
	adxf->curOfst = nbyte;
	adxf_CloseSjStm(adxf);
	adxf->stat = 1;
	ADXCRS_Unlock();
	adxf_SetCmdHstry(5, 1, (Sint32)adxf, -1, -1);
	return adxf->readBytes;
}

// Address: 0x0013D690
// Status: matching
void adxf_ExecOne_MAYBE(void)
{
	Sint32 i, nbyte;
	ADXCRS_Lock();
	for (i = 0; i < 16; i++) {
		ADXF *adxf = &adxf_obj[i];
		if (adxf->used != 1 || adxf->stat != 2)
			continue;
		adxf->stat = ADXT_GetStat(adxf->stm);
		ADXSTM_GetCurOfst(adxf->stm, &nbyte);
		adxf->curOfst = nbyte;
		if (adxf->stat == 3 || adxf->stat == 4) {
			adxf->readBytes += nbyte;
			adxf_CloseSjStm(adxf);
		}
	}
	ADXCRS_Unlock();
}

// Address: 0x0013D740
// Status: matching
void ADXF_Close_MAYBE(ADXF *adxf)
{
	adxf_SetCmdHstry(3, 0, (Sint32)adxf, -1, -1);
	if (adxf == 0)
		return;
	if (adxf->stat == 2)
		ADXF_Stop(adxf);
	if (adxf->stm != 0)
		ADXSTM_Close(adxf->stm);
	memset(adxf, 0, sizeof(ADXF));
	adxf_SetCmdHstry(3, 1, (Sint32)adxf, -1, -1);
}

// Address: 0x0013D810
// Status: matching
void ADXF_CloseAll(void)
{
	Sint32 i;
	for (i = 0; i < 16; i++) {
		if (adxf_obj[i].used == 1)
			ADXF_Close_MAYBE(&adxf_obj[i]);
	}
}

extern Sint32 adxf_init_cnt;
extern Sint32 adxf_ptinfo[256];
extern Sint32 adxf_flno;






extern Uint16 adxf_cmd_ncall[32];



