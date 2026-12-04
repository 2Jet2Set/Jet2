// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _mtinitlocks, _mtdeletelocks, _unlock, _lockerr_exit, _mtinitlocknum and _lock.
   startup/mlock.c (_XBOX build); _mtdeletelocks and
   _lockerr_exit are not part of this program (unused functions of libcmt's mlock.obj). */
#define NULL 0
#define TRUE 1
#define FALSE 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define ENOMEM 12
#define _RT_LOCK 17
#define _LOCKTAB_LOCK 10
#define _CRT_SPINCOUNT 4000
#define _TOTAL_LOCKS 36
#define NUM_PREALLOC_LOCKS 14
typedef struct _RTL_CRITICAL_SECTION {
    void *DebugInfo;
    long LockCount;
    long RecursionCount;
    void *OwningThread;
    void *LockSemaphore;
    unsigned long Reserved;
    char pad_0x18[4];
} CRITICAL_SECTION, *PCRITICAL_SECTION;
typedef unsigned int size_t;

void *__cdecl malloc(size_t);
void __cdecl free(void *);
int *__cdecl _errno(void);
#define errno (*_errno())
int __cdecl _crtInitCritSecAndSpinCount(void *, unsigned long);
#define __crtInitCritSecAndSpinCount _crtInitCritSecAndSpinCount
__declspec(dllimport) void __stdcall RtlEnterCriticalSection(PCRITICAL_SECTION);
__declspec(dllimport) void __stdcall RtlLeaveCriticalSection(PCRITICAL_SECTION);
void __stdcall OutputDebugStringA(const char *);
__declspec(noreturn) void __cdecl _exit(int);
#define EnterCriticalSection RtlEnterCriticalSection
#define LeaveCriticalSection RtlLeaveCriticalSection
#define DeleteCriticalSection(pcs) /* nothing to delete on the Xbox */
#define _malloc_crt malloc
#define _free_crt free
#define _mlock _lock
#define _munlock _unlock
void __cdecl _lock(int);
void __cdecl _amsg_exit(int);
void __cdecl _unlock(int);
int __cdecl _mtinitlocknum(int);

static CRITICAL_SECTION lclcritsects[NUM_PREALLOC_LOCKS];

static struct {
    PCRITICAL_SECTION lock;
    enum { lkNormal = 0, lkPrealloc, lkDeleted } kind;
} _locktable[_TOTAL_LOCKS] = {
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkNormal},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkNormal},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkNormal},
    {NULL, lkPrealloc},
    {NULL, lkNormal},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkNormal},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
    {NULL, lkPrealloc},
};

// Address: 0x0017f1d7
// Status: matching
int __cdecl _mtinitlocks(void) {
    int locknum;
    int idxPrealloc = 0;

    for (locknum = 0; locknum < _TOTAL_LOCKS; locknum++) {
        if (_locktable[locknum].kind == lkPrealloc) {
            _locktable[locknum].lock = &lclcritsects[idxPrealloc++];
            if (!__crtInitCritSecAndSpinCount(_locktable[locknum].lock, _CRT_SPINCOUNT))
                return FALSE;
        }
    }
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's mlock.obj).
void __cdecl _mtdeletelocks(void) {
    int locknum;

    for (locknum = 0; locknum < _TOTAL_LOCKS; locknum++) {
        if (_locktable[locknum].lock != NULL && _locktable[locknum].kind != lkPrealloc) {
            PCRITICAL_SECTION pcs = _locktable[locknum].lock;

            DeleteCriticalSection(pcs);
            _free_crt(pcs);
            _locktable[locknum].lock = NULL;
        }
    }
    for (locknum = 0; locknum < _TOTAL_LOCKS; locknum++) {
        if (_locktable[locknum].lock != NULL && _locktable[locknum].kind == lkPrealloc) {
            PCRITICAL_SECTION pcs = _locktable[locknum].lock;

            DeleteCriticalSection(pcs);
        }
    }
}

// Address: 0x0017f215
// Status: matching
void __cdecl _unlock(int locknum) {
    LeaveCriticalSection(_locktable[locknum].lock);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's mlock.obj).
void __cdecl _lockerr_exit(char *msg) {
    OutputDebugStringA(msg);
    _exit(255);
}

// Address: 0x0017f227
// Status: matching
int __cdecl _mtinitlocknum(int locknum) {
    PCRITICAL_SECTION pcs;

    if (_locktable[locknum].lock != NULL)
        return TRUE;
    if ((pcs = (PCRITICAL_SECTION)_malloc_crt(sizeof(CRITICAL_SECTION))) == NULL) {
        errno = ENOMEM;
        return FALSE;
    }
    _mlock(_LOCKTAB_LOCK);
    if (_locktable[locknum].lock == NULL) {
        if (!__crtInitCritSecAndSpinCount(pcs, _CRT_SPINCOUNT)) {
            _free_crt(pcs);
            _munlock(_LOCKTAB_LOCK);
            errno = ENOMEM;
            return FALSE;
        }
        _locktable[locknum].lock = pcs;
    } else {
        _free_crt(pcs);
    }
    _munlock(_LOCKTAB_LOCK);
    return TRUE;
}

// Address: 0x0017f2a3
// Status: matching
// Symbol: __lock
void __cdecl _lock(int locknum) {
    if (_locktable[locknum].lock == NULL) {
        if (!_mtinitlocknum(locknum))
            _amsg_exit(_RT_LOCK);
    }
    EnterCriticalSection(_locktable[locknum].lock);
}
