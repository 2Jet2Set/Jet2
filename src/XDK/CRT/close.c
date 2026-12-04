// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _close and _close_lk. lowio/close.c
   (multithread build). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
#define EBADF 9
#define FOPEN 0x01
#define INVALID_HANDLE_VALUE ((void *)-1)
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
#define _osfile(i) (_pioinfo(i)->osfile)
#define errno (*_errno())
#define _doserrno (*__doserrno())
extern ioinfo *__pioinfo[];
extern unsigned int _nhandle;
int *__cdecl _errno(void);
int *__cdecl __doserrno(void);
int __cdecl _get_osfhandle(int);
int __cdecl _free_osfhnd(int);
int __cdecl _lock_fhandle(int);
void __cdecl _unlock_fhandle(int);
void __cdecl _dosmaperr(unsigned long);
int __stdcall CloseHandle(void *);
unsigned long __stdcall GetLastError(void);
int __cdecl _close_lk(int);

// Address: 0x0018297b
// Status: matching
int __cdecl _close_lk(int fh) {
    unsigned long dosretval;

    if ((_get_osfhandle(fh) == (int)INVALID_HANDLE_VALUE) ||
        (((fh == 1) || (fh == 2)) && (_get_osfhandle(1) == _get_osfhandle(2))) ||
        CloseHandle((void *)_get_osfhandle(fh))) {
        dosretval = 0L;
    } else
        dosretval = GetLastError();
    _free_osfhnd(fh);
    _osfile(fh) = 0;
    if (dosretval) {
        _dosmaperr(dosretval);
        return -1;
    }
    return 0;
}

// Address: 0x001829fc
// Symbol: __close
// Status: matching
int __cdecl _close(int fh) {
    int r;

    if (((unsigned)fh >= (unsigned)_nhandle) || !(_osfile(fh) & FOPEN)) {
        errno = EBADF;
        _doserrno = 0;
        return -1;
    }
    _lock_fhandle(fh);
    __try {
        if (_osfile(fh) & FOPEN)
            r = _close_lk(fh);
        else {
            errno = EBADF;
            r = -1;
        }
    } __finally {
        _unlock_fhandle(fh);
    }
    return r;
}
