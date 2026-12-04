// CompileFlags: /O1giy /Ob2 /GF /Gy
// LinkBefore: XDK/CRT/closeall.c
/* _vsnprintf, stdio/vsnprint.c (vsprintf.c compiled with _COUNT_): libcmt's vsnprint.obj. The image keeps none of it: unused, dropped by /OPT:REF. */
#include "fold_vsnprint.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct _iobuf {
    char *_ptr;
    int _cnt;
    char *_base;
    int _flag;
    int _file;
    int _charbuf;
    int _bufsiz;
    char *_tmpfname;
} FILE;
typedef char *va_list;
typedef unsigned int size_t;
#define NULL 0
#define _IOWRT 0x0002
#define _IOSTRG 0x0040
#define _putc_lk(_c, _stream) (--(_stream)->_cnt >= 0 ? 0xff & (*(_stream)->_ptr++ = (char)(_c)) : _flsbuf((_c), (_stream)))
int __cdecl _flsbuf(int, FILE *);
int __cdecl _output(FILE *, const char *, va_list);

// Not in the image: unused, dropped by /OPT:REF (in libcmt's vsnprint.obj).
int __cdecl _vsnprintf(char *string, size_t count, const char *format, va_list ap) {
    FILE str;
    FILE *outfile = &str;
    int retval;

    outfile->_cnt = (int)count;
    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = string;
    retval = _output(outfile, format, ap);
    if (string != NULL)
        _putc_lk('\0', outfile);
    return retval;
}
