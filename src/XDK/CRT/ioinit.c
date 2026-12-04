// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _ioinit: allocate the first block of the file handle table and open the three
   standard handles as character devices. lowio/ioinit.c (Xbox build). _ioterm is not in the executable (an unused function of libcmt's ioinit.obj). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
#define FOPEN 0x01
#define FDEV 0x40
#define FTEXT 0x80
#define IOINFO_ARRAY_ELTS 32
#define INVALID_HANDLE_VALUE ((void *)-1)
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
void *__cdecl malloc(unsigned int);
#define _malloc_crt malloc
void __cdecl free(void *);
#define _free_crt free
#define IOINFO_ARRAYS 64

ioinfo *__pioinfo[IOINFO_ARRAYS];
int _nhandle;
int __cdecl _ioinit(void);
typedef int (__cdecl *_PIFV)(void);

#pragma data_seg(".CRT$RII20")
static _PIFV __pioinit = _ioinit;
#pragma data_seg()

/* The ioinfo of the _pioinfo_safe macros for a FILE with -1 in _file (text mode). */
// Address: 0x0022F3E8
ioinfo __badioinfo = { -1, (char)FTEXT, 10, 0, "" };

// Address: 0x00181212
// Status: matching
int __cdecl _ioinit(void) {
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

// Not in the image: unused, dropped by /OPT:REF (in libcmt's ioinit.obj). There is no lock to delete
// on the Xbox, so only the arrays are freed.
void __cdecl _ioterm(void) {
    int i;

    for (i = 0; i < IOINFO_ARRAYS; i++) {
        if (__pioinfo[i] != 0) {
            _free_crt(__pioinfo[i]);
            __pioinfo[i] = 0;
        }
    }
}
