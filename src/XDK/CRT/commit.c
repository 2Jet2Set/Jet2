// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _commit: flush a file's OS buffers. lowio/commit.c (multithread build). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
#define EBADF 9
#define FOPEN 0x01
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
int __stdcall FlushFileBuffers(void *);
unsigned long __stdcall GetLastError(void);

// Address: 0x001828c1
// Status: matching
int __cdecl _commit(int filedes) {
    int retval;

    if (((unsigned)filedes >= (unsigned)_nhandle) || !(_osfile(filedes) & FOPEN)) {
        errno = EBADF;
        return -1;
    }
    _lock_fhandle(filedes);
    __try {
        if (_osfile(filedes) & FOPEN) {
            if (!FlushFileBuffers((void *)_get_osfhandle(filedes))) {
                retval = GetLastError();
            } else {
                retval = 0;
            }
            if (retval == 0)
                goto good;
            _doserrno = retval;
        }
        errno = EBADF;
        retval = -1;
    good:;
    } __finally {
        _unlock_fhandle(filedes);
    }
    return retval;
}
