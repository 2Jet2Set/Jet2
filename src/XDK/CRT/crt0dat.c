// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _lockexit, _unlockexit, doexit, exit, _exit, _cexit and _c_exit. startup/crt0dat.c (_XBOX, multithread build); exit, _cexit and _c_exit are not
   part of this program (unused functions of libcmt's crt0dat.obj, dropped by /OPT:REF).
   doexit is static and keeps its retcaller argument in ebx. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define NULL 0
#define TRUE 1
#define _EXIT_LOCK1 8
typedef void (__cdecl *_PVFV)(void);
/* The floating point initializer, set when the floating point package is linked in. */
_PVFV _FPinit;
/* Set once the multibyte character type table is initialized. */
int __mbctype_initialized;
/* The table of functions _onexit and atexit register. */
_PVFV *__onexitbegin;
_PVFV *__onexitend;
int __env_initialized;
extern _PVFV __xp_a[], __xp_z[], __xt_a[], __xt_z[];
extern int _C_Termination_Done;
extern char _exitflag;
__declspec(dllimport) void __stdcall KeBugCheck(unsigned long);
void __cdecl _lock(int);
void __cdecl _unlock(int);
#define _mlock _lock
#define _munlock _unlock

// Address: 0x0017e739
// Status: matching
void __cdecl _lockexit(void) {
    _mlock(_EXIT_LOCK1);
}

// Address: 0x0017e742
// Status: matching
void __cdecl _unlockexit(void) {
    _munlock(_EXIT_LOCK1);
}

static void __cdecl doexit(int code, int quick, int retcaller);

static void __cdecl _initterm(_PVFV *pfbegin, _PVFV *pfend) {
    while (pfbegin < pfend) {
        if (*pfbegin != NULL)
            (**pfbegin)();
        ++pfbegin;
    }
}

// Address: 0x0017e74b
// Status: matching
static void __cdecl doexit(int code, int quick, int retcaller) {
    _lockexit();
    _C_Termination_Done = TRUE;
    _exitflag = (char)retcaller;
    if (!quick) {
        if (__onexitbegin) {
            while (--__onexitend >= __onexitbegin)
                if (*__onexitend != NULL)
                    (**__onexitend)();
        }
        _initterm(__xp_a, __xp_z);
    }
    _initterm(__xt_a, __xt_z);
    if (retcaller) {
        _unlockexit();
        return;
    }
    KeBugCheck(0);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's crt0dat.obj).
void __cdecl exit(int code) {
    doexit(code, 0, 0);
}

// Address: 0x0017e7f5
// Status: matching
void __cdecl _exit(int code) {
    doexit(code, 1, 0);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's crt0dat.obj).
void __cdecl _cexit(void) {
    doexit(0, 0, 1);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's crt0dat.obj).
void __cdecl _c_exit(void) {
    doexit(0, 1, 1);
}

// Address: 0x002651F0
int _umaskval = 0;

// Address: 0x002651F4
char _exitflag = {0};

// Address: 0x002651F8
int _C_Termination_Done = {0};

// Address: 0x002651FC
int _C_Exit_Done = 0;
