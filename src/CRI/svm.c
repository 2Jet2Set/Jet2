// CompileFlags: /O2 /Gy
/* CRI server manager (SVM): svm.obj of the CRI ADX library. Server
   callbacks are registered per server id (four slots each) and run by the
   SVM_ExecSvrFunc dispatcher; a lock/unlock callback pair brackets table
   changes. Written from the disassembly. */
#include "fold_svm.h"
#include "cri.h"

extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern char *strncpy(char *, const char *, unsigned int);
extern int __cdecl vsprintf(char *, const char *, char *);

typedef struct {
	void (*func)(void *obj);
	void *obj;
} SVM_CB;

typedef struct {
	Sint32 (*func)(void *obj);
	void *obj;
} SVM_SVR;

// Address: 0x002615E8
static void (*svm_lock_func)(void *obj) = 0;

// Address: 0x002615EC
static void *svm_lock_obj = 0;

// Address: 0x002615F0
static void (*svm_unlock_func)(void *obj) = 0;

// Address: 0x002615F4
static void *svm_unlock_obj = 0;

// Address: 0x002615F8
static SVM_SVR svm_svr_ftbl[7][4] = {0};

// Address: 0x002616D8
static void (*svm_err_func)(void *obj, char *msg) = 0;

// Address: 0x002616DC
static void *svm_err_obj = 0;

// Address: 0x002616E0
static SVM_CB svm_goto_border_func[7] = {0};

// Layout: stand-in (the buffer of SVM_ItoA, which nothing writes; that function is unused and dropped by the link,
// but written here it adds an entry to the linker's sort of identical functions that moves the kept copies)
// Address: 0x00261718
static char svm_itoa_buf[32] = {0};

// Address: 0x00261738
Sint32 sfa_init_cnt = 0;

extern volatile Sint32 svm_svr_exec_flag[7];
extern char svmerr_msg[256];
extern volatile Sint32 svm_exec_cnt[4];

#define SVM_LOCK() do { if (svm_lock_func != 0) svm_lock_func(svm_lock_obj); } while (0)
#define SVM_UNLOCK() do { if (svm_unlock_func != 0) svm_unlock_func(svm_unlock_obj); } while (0)

// Address: 0x00141B60
// Status: matching
void SVM_Lock(void)
{
	if (svm_lock_func != 0)
		svm_lock_func(svm_lock_obj);
}

// Address: 0x00141B80
// Status: matching
void SVM_Unlock(void)
{
	if (svm_unlock_func != 0)
		svm_unlock_func(svm_unlock_obj);
}

// Address: 0x00141BA0
// Status: matching
// Quality: stand-in (the argument list is reached by the hand-expanded va_start address of the format, without va_list)
// Symbol: _SVM_CallErr
void SVM_CallErr(const char *fmt, ...)
{
	memset(svmerr_msg, 0, sizeof(svmerr_msg));
	vsprintf(svmerr_msg, fmt, (char *)&fmt + sizeof(fmt));
	if (svm_err_func != 0)
		svm_err_func(svm_err_obj, svmerr_msg);
}

// Address: 0x00141BF0
// Status: matching
void SVM_CallErr1(const char *msg)
{
	strncpy(svmerr_msg, msg, 255);
	if (svm_err_func != 0)
		svm_err_func(svm_err_obj, svmerr_msg);
}

// Address: 0x00141C30
// Status: matching
Sint32 SVM_SetCbSvr(Sint32 id, Sint32 (*func)(void *obj), void *obj)
{
	Sint32 i;
	SVM_SVR *p;
	SVM_LOCK();
	i = 0;
	p = svm_svr_ftbl[id];
	for (; i < 4; i++, p++) {
		if (p->func == 0) {
			p->func = func;
			p->obj = obj;
			break;
		}
	}
	if (i == 4)
		SVM_CallErr1("1051001:SVM_SetCbSvr:too many server function");
	SVM_UNLOCK();
	if (i == 4)
		return -1;
	return i;
}

// Address: 0x00141CD0
// Status: matching
void SVM_DelCbSvr(Sint32 id, Sint32 handle)
{
	if (handle < 0 || handle >= 4)
		SVM_CallErr1("1051002:SVM_DelCbSvr:illegal id");
	SVM_LOCK();
	svm_svr_ftbl[id][handle].func = 0;
	svm_svr_ftbl[id][handle].obj = 0;
	SVM_UNLOCK();
}

// Address: 0x00141D60
// Status: matching
void SVM_SetCbBdr(Sint32 id, void (*func)(void *obj), void *obj)
{
	SVM_LOCK();
	svm_goto_border_func[id].func = func;
	svm_goto_border_func[id].obj = obj;
	SVM_UNLOCK();
}

// Address: 0x00141DB0
// Status: matching
void SVM_SetCbLock(void (*func)(void *obj), void *obj)
{
	svm_lock_func = func;
	svm_lock_obj = obj;
}

// Address: 0x00141DD0
// Status: matching
void SVM_SetCbUnlock(void (*func)(void *obj), void *obj)
{
	svm_unlock_func = func;
	svm_unlock_obj = obj;
}

// Address: 0x00141DF0
// Status: matching
// Quality: stand-in (the running flags and the exec counters are declared volatile only for the order of the stores)
// The running flags and exec counters are volatile: the flag store stays ahead of the argument push.
Sint32 SVM_ExecSvrFunc(Sint32 id)
{
	Sint32 i;
	Sint32 r = 0;
	for (i = 0; i < 4; i++) {
		if (svm_svr_ftbl[id][i].func != 0) {
			svm_svr_exec_flag[id] = 1;
			r |= svm_svr_ftbl[id][i].func(svm_svr_ftbl[id][i].obj);
			svm_svr_exec_flag[id] = 0;
		}
	}
	svm_exec_cnt[id]++;
	return r;
}

// Address: 0x00141E50
// Status: matching
Sint32 SVM_ExecSvrVsync0(void)
{
	Sint32 r = 0;
	if (svm_svr_ftbl[2][0].func != 0)
		r = svm_svr_ftbl[2][0].func(svm_svr_ftbl[2][0].obj);
	return r;
}

// Address: 0x00141E70
// Status: matching
Sint32 SVM_ExecSvrVsync1(void)
{
	Sint32 r = 0;
	if (svm_svr_ftbl[2][1].func != 0)
		r = svm_svr_ftbl[2][1].func(svm_svr_ftbl[2][1].obj);
	return r;
}

// Address: 0x00141E90
// Status: matching
Sint32 SVM_ExecSvrMwIdle(void)
{
	return SVM_ExecSvrFunc(5);
}

// Address: 0x00141EA0
// Status: matching
// Quality: stand-in (each function and object pair is cleared by a memset of the number 8 across two separate variables)
// The two function and object pairs are cleared by a memset of 8 bytes each: fewer zero uses, so no
// hoisted zero register, and the stores take the zeros that memset leaves.
void svm_reset_variable(void)
{
	Sint32 i;
	if (sfa_init_cnt == 0) {
		memset((void *)svm_svr_exec_flag, 0, sizeof(svm_svr_exec_flag));
		memset(&svm_lock_func, 0, 8);
		memset(&svm_unlock_func, 0, 8);
		for (i = 0; i < 4; i++)
			svm_exec_cnt[i] = 0;
	}
	sfa_init_cnt++;
}

// Address: 0x00141F00
// Status: matching
void SFA_Finish(void)
{
	sfa_init_cnt--;
}

// Address: 0x0026173C
Sint32 adxxb_exec_svr = 0;

extern void ADXT_ExecServer(void);

// Address: 0x00141F10
// Status: matching
// Server callback (SVM id 2) that runs the ADXT server, guarded against re-entry.
Sint32 ADXXB_ExecServerEx(void *obj)
{
	if (adxxb_exec_svr == 0) {
		adxxb_exec_svr = 1;
		ADXT_ExecServer();
		adxxb_exec_svr = 0;
	}
	return 0;
}







extern char * const volatile svm_build;
// Address: 0x001DFECC
char * const volatile svm_build = "\nSVM/XB Ver.1.06 Build:Dec 10 2001 17:51:36\n";

