// CompileFlags: /O1giy /Ob2 /GF /Gy
// LinkBefore: XDK/CRT/osfinfo.c
/* vswprintf and _vscwprintf, stdio/vswprint.c: libcmt's
   vswprint.obj. The image keeps none of it: unused, dropped by /OPT:REF. */
#include "fold_vswprint.h"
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
typedef unsigned short wchar_t;
#define NULL 0
#define MAXSTR 2147483647
#define _IOWRT 0x0002
#define _IOSTRG 0x0040
#define _putc_lk(_c, _stream) (--(_stream)->_cnt >= 0 ? 0xff & (*(_stream)->_ptr++ = (char)(_c)) : _flsbuf((_c), (_stream)))
int __cdecl _flsbuf(int, FILE *);
int __cdecl _woutput(FILE *, const wchar_t *, va_list);

// Not in the image: unused, dropped by /OPT:REF (in libcmt's vswprint.obj).
int __cdecl vswprintf(wchar_t *string, const wchar_t *format, va_list ap) {
    FILE str;
    FILE *outfile = &str;
    int retval;

    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = (char *)string;
    outfile->_cnt = MAXSTR;
    retval = _woutput(outfile, format, ap);
    _putc_lk('\0', outfile);
    _putc_lk('\0', outfile);
    return retval;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's vswprint.obj).
int __cdecl _vscwprintf(const wchar_t *format, va_list ap) {
    FILE str;
    FILE *outfile = &str;
    int retval;

    outfile->_cnt = MAXSTR;
    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = NULL;
    retval = _woutput(outfile, format, ap);
    return retval;
}
