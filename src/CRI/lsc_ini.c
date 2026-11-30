// CompileFlags: /O2 /Ob0 /Gy
/* The initialization of the LSC library: its version string, read so that the linker keeps it, and the reference count. */
#include "cri_ext.h"


typedef struct {
	Sint32 stmId;
	char name[0x28];
	Sint32 openMode_MAYBE;
	Sint32 rangeOfst_MAYBE;
	Sint32 rangeSct_MAYBE;
	Sint32 stmStat;
	Sint32 rdSct;
} LSC_ENT;

typedef struct {
	Sint8 used;
	Sint8 stat;
	Sint8 busy;
	Sint8 lpFlg;
	Sint32 pauseFlg;
	SJ sj;
	Sint32 unused_0x0c;
	Sint32 unused_0x10;
	Sint32 reloadSct;
	Sint32 ibufSize;
	Sint32 appendIdx;
	Sint32 curIdx;
	Sint32 nstm;
	void *stm;
	Sint32 nsct;
	Sint32 unused_0x30;
	Sint32 lpCnt_MAYBE;
	LSC_ENT ent[16];
} LSC;

extern LSC lsc_obj[16];
extern void (*lsc_stat_func)(void *obj, void *msg);
extern void *lsc_stat_obj1;
extern void *lsc_stat_obj2;

extern void LSC_CallErrFunc(const char *msg, ...);
extern char *strncpy(char *, const char *, unsigned int);
extern void LSC_LockCrs(void *p);
extern void LSC_UnlockCrs(void *p);
extern void ADXSTM_Stop(void *stm);
extern void lsc_ExecHndl(LSC *lsc);
extern void LSC_Stop(LSC *lsc);


extern Sint32 lsc_init_cnt;

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc_ini.obj).
void lsc_EntrySvrInt(void)
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc_ini.obj).
void lsc_DeleteSvrInt(void)
{
}

extern char * const volatile lsc_build;
// Address: 0x001DFF50
char * const volatile lsc_build = "\nLSC Ver 2.04 Build:Dec 10 2001 17:51:35\n";

// Address: 0x00141F40
// Status: matching
void LSC_Init(void)
{
	Sint32 lock;
	(void)lsc_build;
	LSC_LockCrs(&lock);
	if (lsc_init_cnt == 0) {
		memset(lsc_obj, 0, sizeof(lsc_obj));
		LSC_EntryErrFunc(0, 0);
	}
	lsc_init_cnt++;
	LSC_UnlockCrs(&lock);
}

// Address: 0x00141F90
// Status: matching
void LSC_Finish(void)
{
	Sint32 i;
	lsc_init_cnt--;
	if (lsc_init_cnt == 0) {
		for (i = 0; i < 16; i++) {
			if (lsc_obj[i].used == 1)
				LSC_Destroy(&lsc_obj[i]);
		}
		memset(lsc_obj, 0, sizeof(lsc_obj));
		LSC_EntryErrFunc(0, 0);
	}
}

// Address: 0x00261740
Sint32 lsc_init_cnt = {0};
