// CompileFlags: /O2 /Gy
/* The initialization of the ADXF library: its version string, read so that the linker keeps it, and the reference count. */
#include "fold_adxf_ini.h"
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
extern Sint32 adxf_ptinfo[256];
extern Sint32 adxf_flno;
extern void ADXF_CloseAll(void);
extern Sint32 adxf_init_cnt;
extern char * const volatile adxf_build;

// Address: 0x00141FE0
// Status: matching
// Quality: stand-in (the command counts are cleared with the number 32 and two words past it are written at word indexes through a cast over the Uint16 array)
void ADXF_Init_MAYBE(void)
{
	(void)adxf_build;
	if (adxf_init_cnt == 0) {
		memset(adxf_obj, 0, sizeof(adxf_obj));
		memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
		memset(adxf_cmd_hstry, 0xff, sizeof(adxf_cmd_hstry));
		memset(adxf_cmd_ncall, 0, 32);
		adxf_hstry_no = 0;
		adxf_ocbi_fg = 0;
		((Sint32 *)adxf_cmd_ncall)[9] = 0;
		((Sint32 *)adxf_cmd_ncall)[8] = 0;
		adxf_flno = -1;
	}
	adxf_init_cnt++;
}

// Address: 0x00142060
// Status: matching
// Quality: stand-in (the command counts are cleared with the number 32 and two words past it are written at word indexes through a cast over the Uint16 array)
void ADXF_Finish_MAYBE(void)
{
	adxf_init_cnt--;
	if (adxf_init_cnt == 0) {
		ADXF_CloseAll();
		memset(adxf_cmd_ncall, 0, 32);
		((Sint32 *)adxf_cmd_ncall)[8] = 0;
		((Sint32 *)adxf_cmd_ncall)[9] = 0;
		adxf_ocbi_fg = 0;
		adxf_hstry_no = 0;
		memset(adxf_cmd_hstry, 0xff, sizeof(adxf_cmd_hstry));
		memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
		memset(adxf_obj, 0, sizeof(adxf_obj));
		adxf_flno = -1;
	}
}

// Address: 0x001DFF80
char * const volatile adxf_build = "\nADXF/XB Ver.6.21 Build:Dec 10 2001 17:51:30\n";

// Address: 0x00261744
Sint32 adxf_init_cnt = {0};
