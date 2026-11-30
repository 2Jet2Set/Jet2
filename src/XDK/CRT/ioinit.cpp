// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _ioinit: allocate the first block of the file handle table and open the three
   standard handles as character devices. lowio/ioinit.c (Xbox build). _ioterm is not in the executable (an unused function of libcmt's ioinit.obj). */
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
#define FOPEN 0x01
#define FDEV 0x40
#define FTEXT 0x80
#define IOINFO_ARRAY_ELTS 32
#define INVALID_HANDLE_VALUE ((void *)-1)
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
extern "C" ioinfo *__pioinfo[];
extern "C" unsigned int _nhandle;
extern "C" void *__cdecl malloc(unsigned int);
#define _malloc_crt malloc
extern "C" void __cdecl free(void *);
#define _free_crt free
#define IOINFO_ARRAYS 221
extern "C" int __cdecl _ioinit(void);
typedef int (__cdecl *_PIFV)(void);

#pragma data_seg(".CRT$RII20")
static _PIFV __pioinit = _ioinit;
#pragma data_seg()

/* The ioinfo of the _pioinfo_safe macros for a FILE with -1 in _file (text mode). */
// Address: 0x0022F3E8
extern "C" ioinfo __badioinfo = { -1, (char)FTEXT, 10, 0, "" };

// Address: 0x00181212
// Status: matching
extern "C" int __cdecl _ioinit(void) {
    int fh;
    ioinfo *pio;

    if ((pio = (ioinfo *)_malloc_crt(IOINFO_ARRAY_ELTS * sizeof(ioinfo))) == 0) {
        return -1;
    }
    __pioinfo[0] = pio;
    _nhandle = IOINFO_ARRAY_ELTS;
    for (; pio < __pioinfo[0] + IOINFO_ARRAY_ELTS; pio++) {
        pio->osfile = 0;
        pio->osfhnd = (int)INVALID_HANDLE_VALUE;
        pio->pipech = 10;
        pio->lockinitflag = 0;
    }
    for (fh = 0; fh < 3; fh++) {
        pio = __pioinfo[0] + fh;
        pio->osfile = (char)(FOPEN | FTEXT);
        pio->osfile |= FDEV;
    }
    return 0;
}

extern unsigned int _nhandle;

extern ioinfo * __pioinfo[221];

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ioinit.obj). There is no lock to delete
// on the Xbox, so only the arrays are freed.
extern "C" void __cdecl _ioterm(void) {
    int i;

    for (i = 0; i < IOINFO_ARRAYS; i++) {
        if (__pioinfo[i] != 0) {
            _free_crt(__pioinfo[i]);
            __pioinfo[i] = 0;
        }
    }
}
