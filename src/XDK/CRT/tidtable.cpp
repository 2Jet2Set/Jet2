// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _mtinit, _getptd and _freeptd. startup/tidtable.c (_XBOX build): the per-thread data pointer lives in a
   __declspec(thread) variable, or in a global before the thread has a TLS block.
   The ordering of the original object is _getptd, _freeptd, _mtinit. */
#include "mtdll.h"

#define NULL 0
typedef unsigned int size_t;
typedef int BOOL;
typedef unsigned long DWORD;
#define TRUE 1
#define DISPATCH_LEVEL 2
#define IRQL_NOT_LESS_OR_EQUAL 0x0A
#define _RT_THREAD 16
#define _MB_CP_LOCK 0x0d
/* Exception-action table defined in winxfltr.c. */
struct _XCPT_ACTION;
extern "C" struct _XCPT_ACTION _XcptActTab[];

struct XTHREAD_NOTIFICATION {
    void *list[2];
    void(__stdcall *pfnNotifyRoutine)(BOOL fCreate);
};

extern "C" {
extern unsigned long _tls_index;
extern pthreadmbcinfo __ptmbcinfo;
void *__cdecl calloc(size_t, size_t);
void __cdecl free(void *);
void __cdecl _lock(int);
void __cdecl _unlock(int);
int __cdecl _mtinitlocks(void);
void __cdecl _mtdeletelocks(void);
void __cdecl _amsg_exit(int);
void __stdcall _KeBugCheck(unsigned long);
}
extern "C" DWORD __stdcall GetCurrentThreadId(void);
#define GetCurrentThread() ((void *)-1)
extern "C" void __stdcall XRegisterThreadNotifyRoutine(XTHREAD_NOTIFICATION *, BOOL);
extern "C" void __stdcall _mtxthreadnotification(BOOL fCreate);

extern "C" { __declspec(thread) _ptiddata __ptd_cur; }
extern "C" _ptiddata __ptd_glob;
extern "C" XTHREAD_NOTIFICATION g_XThreadNotification;
XTHREAD_NOTIFICATION g_XThreadNotification;

#define _calloc_crt calloc
#define _free_crt free
#define _mlock _lock
#define _munlock _unlock

struct KTHREAD_view { char pad_0x00[0x28]; void *TlsData; };
extern "C" __declspec(dllimport) void __stdcall KeBugCheck(unsigned long);
extern "C" {
static __inline unsigned char KeGetCurrentIrql(void) {
    __asm movzx eax, byte ptr fs:[0x24]
}
static __inline KTHREAD_view *KeGetCurrentThread(void) {
    __asm mov eax, fs:[0x28]
}
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's tidtable.obj).
extern "C" void __cdecl _mtterm(void) {
    _mtdeletelocks();
}

// Not in the image: inlined into its callers, and dropped by /OPT:REF (in libcmt's tidtable.obj).
extern "C" void __cdecl _initptd(_ptiddata ptd) {
    ptd->_pxcptacttab = (void *)_XcptActTab;
    ptd->_holdrand = 1L;
}

// Address: 0x0017e3f8
// Status: matching
extern "C" _ptiddata __cdecl _getptd(void) {
    _ptiddata ptd;
    _ptiddata *pptd;

    if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
        KeBugCheck(IRQL_NOT_LESS_OR_EQUAL);
    pptd = KeGetCurrentThread()->TlsData ? &__ptd_cur : &__ptd_glob;
    if ((ptd = *pptd) == NULL) {
        if ((ptd = (_ptiddata)_calloc_crt(1, sizeof(struct _tiddata))) != NULL) {
            *pptd = ptd;
            _initptd(ptd);
            ptd->_tid = GetCurrentThreadId();
            ptd->_thandle = (unsigned long)(-1);
        } else
            _amsg_exit(_RT_THREAD);
    }
    return ptd;
}

// Address: 0x0017e47a
// Status: matching
extern "C" void __cdecl _freeptd(_ptiddata ptd) {
    pthreadmbcinfo ptmbci;
    _ptiddata *pptd;

    if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
        KeBugCheck(IRQL_NOT_LESS_OR_EQUAL);
    pptd = KeGetCurrentThread()->TlsData ? &__ptd_cur : &__ptd_glob;
    if (!ptd)
        ptd = *pptd;
    if (ptd) {
        if (ptd->_errmsg)
            _free_crt((void *)ptd->_errmsg);
        if (ptd->_namebuf0)
            _free_crt((void *)ptd->_namebuf0);
        if (ptd->_namebuf1)
            _free_crt((void *)ptd->_namebuf1);
        if (ptd->_asctimebuf)
            _free_crt((void *)ptd->_asctimebuf);
        if (ptd->_gmtimebuf)
            _free_crt((void *)ptd->_gmtimebuf);
        if (ptd->_cvtbuf)
            _free_crt((void *)ptd->_cvtbuf);
        if (ptd->_pxcptacttab != _XcptActTab)
            _free_crt((void *)ptd->_pxcptacttab);
        _mlock(_MB_CP_LOCK);
        __try {
            if (((ptmbci = ptd->ptmbcinfo) != NULL) && (--(ptmbci->refcount) == 0) && (ptmbci != __ptmbcinfo))
                _free_crt(ptmbci);
        } __finally {
            _munlock(_MB_CP_LOCK);
        }
        _free_crt((void *)ptd);
    }
    *pptd = NULL;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's tidtable.obj).
extern "C" unsigned long __cdecl __threadid(void) {
    return GetCurrentThreadId();
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's tidtable.obj).
extern "C" uintptr_t __cdecl __threadhandle(void) {
    return (uintptr_t)GetCurrentThread();
}

// Address: 0x0017e58f
// Status: matching
extern "C" int __cdecl _mtinit(void) {
    _ptiddata ptd;

    if (!_mtinitlocks())
        return 0;
    if (((__ptd_cur = ptd = (_ptiddata)_calloc_crt(1, sizeof(struct _tiddata))) == NULL))
        return 0;
    _initptd(ptd);
    ptd->_tid = GetCurrentThreadId();
    ptd->_thandle = (unsigned long)(-1);
    g_XThreadNotification.pfnNotifyRoutine = _mtxthreadnotification;
    XRegisterThreadNotifyRoutine(&g_XThreadNotification, TRUE);
    return 0;
}

typedef int (__cdecl *_PIFV)(void);

#pragma data_seg(".CRT$RII10")
_PIFV __pmtinit = _mtinit;
#pragma data_seg()
