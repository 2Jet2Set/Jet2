// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _isatty: is the descriptor a character device? lowio/isatty.c. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
extern ioinfo *__pioinfo[];
extern unsigned int _nhandle;
#define FDEV 0x40
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
#define _osfile(i) (_pioinfo(i)->osfile)

// Address: 0x001814f1
// Status: matching
int __cdecl _isatty(int fh) {
    if ((unsigned)fh >= _nhandle)
        return 0;
    return (int)(_osfile(fh) & FDEV);
}
