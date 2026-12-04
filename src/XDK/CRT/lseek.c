// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _lseek and _lseek_lk. lowio/lseek.c
   (Xbox, multithread build). */
#include "fold_lseek.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
#define EBADF 9
#define FOPEN 0x01
#define FEOFLAG 0x02
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
#define _osfile(i) (_pioinfo(i)->osfile)
#define errno (*_errno())
#define _doserrno (*__doserrno())
extern ioinfo *__pioinfo[];
extern unsigned int _nhandle;
int *__cdecl _errno(void);
int *__cdecl __doserrno(void);
int __cdecl _get_osfhandle(int);
int __cdecl _lock_fhandle(int);
void __cdecl _unlock_fhandle(int);
void __cdecl _dosmaperr(unsigned long);
unsigned long __stdcall SetFilePointer(void *, long, long *, unsigned long);
unsigned long __stdcall GetLastError(void);
long __cdecl _lseek_lk(int, long, int);

// Address: 0x001810f5
// Status: matching
long __cdecl _lseek_lk(int fh, long pos, int mthd) {
    unsigned long newpos;
    unsigned long dosretval;
    void *osHandle;

    if ((osHandle = (void *)_get_osfhandle(fh)) == (void *)-1) {
        errno = EBADF;
        return -1;
    }
    if ((newpos = SetFilePointer(osHandle, pos, 0, mthd)) == -1)
        dosretval = GetLastError();
    else
        dosretval = 0;
    if (dosretval) {
        _dosmaperr(dosretval);
        return -1;
    }
    _osfile(fh) &= ~FEOFLAG;
    return newpos;
}

// Address: 0x00181167
// Symbol: __lseek
// Status: matching
long __cdecl _lseek(int fh, long pos, int mthd) {
    int r;

    if (((unsigned)fh >= (unsigned)_nhandle) || !(_osfile(fh) & FOPEN)) {
        errno = EBADF;
        _doserrno = 0;
        return -1;
    }
    _lock_fhandle(fh);
    __try {
        if (_osfile(fh) & FOPEN)
            r = _lseek_lk(fh, pos, mthd);
        else {
            errno = EBADF;
            _doserrno = 0;
            r = -1;
        }
    } __finally {
        _unlock_fhandle(fh);
    }
    return r;
}

