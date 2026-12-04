// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* The floating point markers and init pointers, _fpclear, _cfltcvt_init and _fpmath. fpw32/conv/fpinit.c (the NT_BUILD variant: no divide-bug test; the long-double entry maps to the double
   converter). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef void (*PFV)(void);
extern PFV _cfltcvt_tab[6];
void __cdecl _cfltcvt(void);
void __cdecl _cropzeros(void);
void __cdecl _fassign(void);
void __cdecl _forcdecpt(void);
void __cdecl _positive(void);
void __cdecl _cfltcvt_init(void);
void __cdecl _fpmath(void);
void __cdecl _fpclear(void);
void __cdecl _setdefaultprecision(void);

// Address: 0x0022ED24
int _fltused = 0x9875;

// Address: 0x0022ED28
int _ldused = 0x9873;

int __fastflag = 0;

int _adjust_fdiv = 0;

// Address: 0x0022ED2C
void (*_FPinit)(void) = _fpmath;

// Address: 0x0022ED30
void (*_FPmtinit)(void) = _fpclear;

// Address: 0x0022ED34
void (*_FPmtterm)(void) = _fpclear;

// Address: 0x0017bf40
// Status: matching
void __cdecl _fpclear(void) {
    return;
}

// Address: 0x0017bf41
// Status: matching
void __cdecl _cfltcvt_init(void) {
    _cfltcvt_tab[0] = (PFV)_cfltcvt;
    _cfltcvt_tab[1] = (PFV)_cropzeros;
    _cfltcvt_tab[2] = (PFV)_fassign;
    _cfltcvt_tab[3] = (PFV)_forcdecpt;
    _cfltcvt_tab[4] = (PFV)_positive;
    _cfltcvt_tab[5] = (PFV)_cfltcvt;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's fpinit.obj).
int __setfflag(int new_) {
    int old = __fastflag;
    __fastflag = new_;
    return old;
}

// Address: 0x0017bf79
// Status: matching
void __cdecl _fpmath(void) {
    _cfltcvt_init();
    _setdefaultprecision();
    __asm {
        fnclex
    }
    return;
}
