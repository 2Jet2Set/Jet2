// CompileFlags: /O1giy /Ob2 /GF /Gy
/* __crtInitCritSecAndSpinCount: initialize a critical section, tolerating
   out-of-memory. misc/initcrit.c
   (Xbox: the kernel has no spin-count variant, so the no-spin-count wrapper is
   always used). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef int (__stdcall *PFN_INIT_CRITSEC_AND_SPIN_COUNT)(void *, unsigned long);
__declspec(dllimport) void __stdcall RtlInitializeCriticalSection(void *);
void __stdcall SetLastError(unsigned long);
#define STATUS_NO_MEMORY 0xC0000017L
#define ERROR_NOT_ENOUGH_MEMORY 8L
#define InitializeCriticalSection RtlInitializeCriticalSection

// Address: 0x00181036
// Status: matching
static int __stdcall __crtInitCritSecNoSpinCount(void *lpCriticalSection, unsigned long dwSpinCount) {
    InitializeCriticalSection(lpCriticalSection);
    return 1;
}

// Address: 0x00181046
// Status: matching
int __cdecl _crtInitCritSecAndSpinCount(void *lpCriticalSection, unsigned long dwSpinCount) {
    static PFN_INIT_CRITSEC_AND_SPIN_COUNT __crtInitCritSecAndSpinCount = 0;
    int ret;

    if (__crtInitCritSecAndSpinCount == 0) {
        __crtInitCritSecAndSpinCount = __crtInitCritSecNoSpinCount;
    }
    __try {
        ret = __crtInitCritSecAndSpinCount(lpCriticalSection, dwSpinCount);
    } __except (1) {
        if (_exception_code() == STATUS_NO_MEMORY) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        }
        ret = 0;
    }
    return ret;
}
