// CompileFlags: /O2 /Gy
/* CRI ADX for Xbox: the sound setup, the library's initialization and finish and their counters (adx_xb.obj
   and adx_inis.obj of the SDK). The version string of its .data pointer comes out behind adx_tlk2's
   messages, as in the image. */
#include "cri_ext.h"

extern void ADXSTM_Init(void);
extern void ADXSTM_Finish(void);

extern ADX_TALK adxt_obj[16];
extern Uint32 adxt_vsync_cnt;

// Address: 0x0013AFA0
// Status: matching
void ADXXB_SetupSound(Sint32 directSound_MAYBE)
{
	mwRnaSetupSnd(0, directSound_MAYBE);
}

// Address: 0x0013AFB0
// Status: matching
void AdxxbSetupThrd(void)
{
	if (adxxb_init_cnt == 0) {
		ADXCRS_Init();
		ADXCRS_Lock();
		SJUNI_Init();
		SJRBF_Init();
		SJMEM_Init();
		ADXERR_Init();
		ADXSTM_Init();
		ADXSJD_Init();
		ADXF_Init_MAYBE();
		ADXRNA_Init();
		memset(adxt_obj, 0, sizeof(adxt_obj));
		LSC_Init();
		if (adxxb_svr_enable_MAYBE == 1)
			adxxb_svr_handle = SVM_SetCbSvr(2, (void (*)(void *))ADXXB_ExecServerEx, 0);
		adxt_vsync_cnt = 0;
		ADXCRS_Unlock();
	}
	adxxb_init_cnt++;
}

// Address: 0x0013B040
// Status: matching
void AdxxbShutdownThread(void)
{
	if (--adxxb_init_cnt == 0) {
		ADXRNA_Finish();
		ADXF_Finish_MAYBE();
		ADXSTM_Finish();
		LSC_Finish();
		ADXCRS_Lock();
		SVM_DelCbSvr(2, adxxb_svr_handle);
		SFA_Finish();
		ADXCRS_Unlock();
		ADXCRS_Lock();
		ADXSJD_Finish();
		ADXERR_Init();
		SJMEM_Finish();
		SJRBF_Finish();
		SJUNI_Finish();
		ADXCRS_Unlock();
	}
}

// Address: 0x0022DB20
Sint32 adxxb_svr_enable_MAYBE = 1;

// Address: 0x0022DB24
// Layout: stand-in (the version string's pointer is held as a one-word unsigned long array where a Char8 pointer belongs)
unsigned long adxxb_build[1] = {
	(unsigned long)"\nADXXB Ver.1.14 Build:Dec 10 2001 17:51:30\n"
};

// Address: 0x0025EE58
Sint32 adxxb_init_cnt = {0};

// Address: 0x0025EE5C
Sint32 adxxb_svr_handle = {0};

// Address: 0x0025EE60
Uint32 adxt_vsync_cnt = {0};

// Address: 0x0025EE64
Sint32 adxxb_rd_mode_MAYBE = {0};

// Layout: stand-in (one array for the .bss up to adxm_init_level that no code in the image reads; the variables it covers are not known)
// Address: 0x0025EE68
unsigned char adxxb_fs_work_MAYBE[0x120] = {0};
