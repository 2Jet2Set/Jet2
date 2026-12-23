// CompileFlags: /O2 /Gy
/* CRI ADX middleware threads (ADXM_*): four workers (safe, vsync x2, middleware idle) and the lock level that raises
the calling thread's priority */
#include <xtl.h>
#include "fold_adx_mwin.h"
#include "cri_ext.h"

typedef struct { int prio_lock, prio_safe, prio_vsync, prio_main, prio_mwidle; } ADXM_TPRM;

static CRITICAL_SECTION adxm_lock_section;
volatile unsigned int adxm_lock_owner;   // the thread holding the lock, for wxCrsForceUnlock
extern void HostLogLine(const char *line);   // host/log.cpp

extern void SVM_CallErr1(const char *msg);
extern void SVM_ExecSvrVsync0(void);
extern void SVM_ExecSvrVsync1(void);
extern Sint32 SVM_ExecSvrMwIdle(void);
extern void svm_reset_variable(void);
extern void SVM_SetCbLock(void (*func)(void), void *obj);
extern void SVM_SetCbUnlock(void (*func)(void), void *obj);
extern void SVM_SetCbBdr(Sint32 id, void (*func)(void), void *obj);

extern Sint32 adxm_init_level;
extern ADXM_TPRM adxm_save_tprm;
extern Sint32 adxm_lock_level;
extern volatile Sint32 adxm_goto_border_flag;
extern volatile Sint32 adxm_safe_cnt;
extern volatile Sint32 adxm_vsync_cnt;
extern volatile Sint32 adxm_mwidle_cnt;
extern void (*adxm_mwidle_sleep_cb)(void *obj);
extern void *adxm_mwidle_sleep_obj;
extern volatile Sint32 adxm_safe_loop;
extern volatile Sint32 adxm_safe_exit;
extern volatile Sint32 adxm_vsync_loop;
extern volatile Sint32 adxm_vsync_exit;
extern volatile Sint32 adxm_vsync_loop2_MAYBE;
extern volatile Sint32 adxm_vsync_exit2_MAYBE;
extern volatile Sint32 adxm_mwidle_loop;
extern volatile Sint32 adxm_mwidle_exit;
extern HANDLE adxm_safe_thrdhn;
extern DWORD adxm_safe_tid;
extern HANDLE adxm_mwidle_thrdhn;
extern DWORD adxm_vsync_tid;
extern HANDLE adxm_main_thrdhn;
extern DWORD adxm_mwidle_tid;
extern int adxm_cur_prio;
extern HANDLE adxm_vsync_thrdhn;
extern DWORD adxm_vsync_tid2_MAYBE;
extern HANDLE adxm_vsync_thrdhn2_MAYBE;

void __stdcall adxm_safe_proc(void);
void __stdcall AdxmVsyncProc(void);
void __stdcall AdxmVsyncProc2_MAYBE(void);
void __stdcall adxm_mwidle_proc(void);
void adxm_goto_mwidle_border(void);
void adxm_lock(void);
void adxm_unlock(void);

// Address: 0x0013B0A0
// Raising the priority to prio_lock only keeps other threads out on the Xbox's single core. On several cores the lock
// also needs a critical section, or the vsync threads corrupt the shared level and saved priority.
void adxm_lock(void)
{
	int prio;
	EnterCriticalSection(&adxm_lock_section);
	if (adxm_lock_level == 0) {
		prio = GetThreadPriority((HANDLE)-2);
		SetThreadPriority((HANDLE)-2, adxm_save_tprm.prio_lock);
		adxm_cur_prio = prio;
		ResumeThread(adxm_safe_thrdhn);
		adxm_lock_owner = GetCurrentThreadId();
	}
	adxm_lock_level++;
}

// Address: 0x0013B0E0
void adxm_unlock(void)
{
	// ignore an unlock from a thread that doesn't hold the lock (it would release another thread's), log it once
	static int said;
	if (adxm_lock_owner != GetCurrentThreadId()) {
		if (!said) {
			said = 1;
			HostLogLine("ADX unlocked by a thread that does not hold the lock (ignored)");
		}
		return;
	}
	if (--adxm_lock_level == 0) {
		adxm_lock_owner = 0;
		SuspendThread(adxm_safe_thrdhn);
		SetThreadPriority((HANDLE)-2, adxm_cur_prio);
	}
	LeaveCriticalSection(&adxm_lock_section);
}

// Address: 0x0013B110
void adxm_goto_mwidle_border(void)
{
	Sint32 i;
	adxm_goto_border_flag = 1;
	i = 0;
	do {
		SetThreadPriority(adxm_mwidle_thrdhn, adxm_save_tprm.prio_lock);
		ResumeThread(adxm_mwidle_thrdhn);
		if (adxm_goto_border_flag == 0)
			break;
		i++;
	} while (i < 200000000);
	if (i == 200000000)
		SVM_CallErr1("1060102: Internal Error: adxm_goto_mwidle_border");
	SetThreadPriority(adxm_mwidle_thrdhn, adxm_save_tprm.prio_mwidle);
}

// Address: 0x0013B180
void __stdcall adxm_safe_proc(void)
{
	while (adxm_safe_loop == 0)
		adxm_safe_cnt++;
	adxm_safe_exit = 1;
	ExitThread(0xf0000001);
}

// Address: 0x0013B1C0
// The servers run inside the lock. On the Xbox's single core they never overlapped the game's thread, on several
// cores ADXSJD_ExecServer could read a decoder that ADXSJD_Destroy had just cleared, and crash.
void __stdcall AdxmVsyncProc(void)
{
	while (adxm_vsync_loop == 0) {
		D3DDevice_BlockUntilVerticalBlank();
		adxm_vsync_cnt++;
		EnterCriticalSection(&adxm_lock_section);   // see AdxmVsyncProc
		SVM_ExecSvrVsync0();
		LeaveCriticalSection(&adxm_lock_section);
		ResumeThread(adxm_mwidle_thrdhn);
		if (adxm_mwidle_sleep_cb != 0)
			adxm_mwidle_sleep_cb(adxm_mwidle_sleep_obj);
	}
	adxm_vsync_exit = 1;
	ExitThread(0xf0000001);
}

// Address: 0x0013B230
void __stdcall AdxmVsyncProc2_MAYBE(void)
{
	while (adxm_vsync_loop2_MAYBE == 0) {
		D3DDevice_BlockUntilVerticalBlank();
		adxm_vsync_cnt++;
		EnterCriticalSection(&adxm_lock_section);   // see AdxmVsyncProc
		SVM_ExecSvrVsync1();
		LeaveCriticalSection(&adxm_lock_section);
		ResumeThread(adxm_mwidle_thrdhn);
		if (adxm_mwidle_sleep_cb != 0)
			adxm_mwidle_sleep_cb(adxm_mwidle_sleep_obj);
	}
	adxm_vsync_exit2_MAYBE = 1;
	ExitThread(0xf0000001);
}

// Address: 0x0013B2A0
void __stdcall adxm_mwidle_proc(void)
{
	while (adxm_mwidle_loop == 0) {
		adxm_mwidle_cnt++;
		if (SVM_ExecSvrMwIdle() == 0 || adxm_goto_border_flag == 1) {
			if (adxm_goto_border_flag == 1) {
				adxm_goto_border_flag = 0;
				SetThreadPriority(adxm_mwidle_thrdhn, adxm_save_tprm.prio_mwidle);
			}
			if (adxm_mwidle_sleep_cb != 0)
				adxm_mwidle_sleep_cb(adxm_mwidle_sleep_obj);
			SuspendThread(adxm_mwidle_thrdhn);
		}
	}
	adxm_mwidle_exit = 1;
	ExitThread(0xf0000001);
}

// Address: 0x0013B330
void ADXM_SetupThrd_MAYBE(ADXM_TPRM *tprm)
{
	if (adxm_init_level == 0) {
		adxm_safe_loop = 0;
		adxm_safe_exit = 0;
		adxm_vsync_loop = 0;
		adxm_vsync_exit = 0;
		adxm_vsync_loop2_MAYBE = 0;
		adxm_vsync_exit2_MAYBE = 0;
		adxm_mwidle_loop = 0;
		adxm_mwidle_exit = 0;
		svm_reset_variable();
		InitializeCriticalSection(&adxm_lock_section);
		SVM_SetCbLock(adxm_lock, 0);
		SVM_SetCbUnlock(adxm_unlock, 0);
		if (tprm == 0) {
			adxm_save_tprm.prio_main = 0;
			adxm_save_tprm.prio_lock = 15;
			adxm_save_tprm.prio_safe = 2;
			adxm_save_tprm.prio_vsync = 1;
			adxm_save_tprm.prio_mwidle = -15;
		} else {
			adxm_save_tprm = *tprm;
		}
		adxm_safe_thrdhn = CreateThread(0, 0, (void *)adxm_safe_proc, 0, 4, &adxm_safe_tid);
		SetThreadPriority(adxm_safe_thrdhn, adxm_save_tprm.prio_safe);
		SetThreadPriorityBoost(adxm_safe_thrdhn, 1);
		adxm_vsync_thrdhn = CreateThread(0, 0, (void *)AdxmVsyncProc, 0, 4, &adxm_vsync_tid);
		SetThreadPriority(adxm_vsync_thrdhn, adxm_save_tprm.prio_vsync);
		SetThreadPriorityBoost(adxm_vsync_thrdhn, 1);
		adxm_vsync_thrdhn2_MAYBE = CreateThread(0, 0, (void *)AdxmVsyncProc2_MAYBE, 0, 4, &adxm_vsync_tid2_MAYBE);
		SetThreadPriority(adxm_vsync_thrdhn2_MAYBE, adxm_save_tprm.prio_vsync);
		SetThreadPriorityBoost(adxm_vsync_thrdhn2_MAYBE, 1);
		adxm_mwidle_thrdhn = CreateThread(0, 0, (void *)adxm_mwidle_proc, 0, 4, &adxm_mwidle_tid);
		SetThreadPriority(adxm_mwidle_thrdhn, adxm_save_tprm.prio_mwidle);
		SetThreadPriorityBoost(adxm_mwidle_thrdhn, 1);
		adxm_main_thrdhn = (HANDLE)-2;
		ResumeThread(adxm_vsync_thrdhn);
		ResumeThread(adxm_vsync_thrdhn2_MAYBE);
		ResumeThread(adxm_mwidle_thrdhn);
		SetThreadPriorityBoost((HANDLE)-2, 1);
		SVM_SetCbBdr(5, adxm_goto_mwidle_border, 0);
	}
	adxm_init_level++;
}

// Address: 0x0025EF88
Sint32 adxm_init_level = 0;

// Address: 0x0025EF8C
ADXM_TPRM adxm_save_tprm = {0};

// Address: 0x0025EFA0
Sint32 adxm_lock_level = 0;

// Address: 0x0025EFA4
volatile Sint32 adxm_goto_border_flag = 0;

// Address: 0x0025EFA8
volatile Sint32 adxm_safe_cnt = 0;

// Address: 0x0025EFAC
volatile Sint32 adxm_vsync_cnt = 0;

// Address: 0x0025EFB0
volatile Sint32 adxm_mwidle_cnt = 0;

// Address: 0x0025EFB4
Sint32 adxm_mwidle_exec_flag_MAYBE = 0;

// Address: 0x0025EFB8
void (*adxm_mwidle_sleep_cb)(void *obj) = 0;


// Address: 0x0025EFBC
void * adxm_mwidle_sleep_obj = 0;

// Address: 0x0025EFC0
volatile Sint32 adxm_safe_loop = 0;

// Address: 0x0025EFC4
volatile Sint32 adxm_safe_exit = 0;

// Address: 0x0025EFC8
volatile Sint32 adxm_vsync_loop = 0;

// Address: 0x0025EFCC
volatile Sint32 adxm_vsync_exit = 0;

// Address: 0x0025EFD0
volatile Sint32 adxm_vsync_loop2_MAYBE = 0;

// Address: 0x0025EFD4
volatile Sint32 adxm_vsync_exit2_MAYBE = 0;

// Address: 0x0025EFD8
volatile Sint32 adxm_mwidle_loop = 0;

// Address: 0x0025EFDC
volatile Sint32 adxm_mwidle_exit = 0;










