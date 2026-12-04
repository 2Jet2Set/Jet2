// CompileFlags: /O1giy /Ob2 /GF /Gy
/* vsprintf, stdio/vsprintf.c. */
#include "fold_vsprintf.h"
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
typedef unsigned short wchar_t;
#define NULL 0
#define MAXSTR 2147483647
#define _IOWRT 0x0002
#define _IOSTRG 0x0040
#define _INTSIZEOF(n) ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_start(ap, v) (ap = (va_list)&v + _INTSIZEOF(v))
#define va_end(ap) (ap = (va_list)0)
#define _putc_lk(_c, _stream) (--(_stream)->_cnt >= 0 ? 0xff & (*(_stream)->_ptr++ = (char)(_c)) : _flsbuf((_c), (_stream)))
int __cdecl _flsbuf(int, FILE *);
int __cdecl _output(FILE *, const char *, va_list);

// Address: 0x0017ce68
// Status: matching
int __cdecl vsprintf(char *string, const char *format, va_list ap) {
    FILE str;
    FILE *outfile = &str;
    int retval;

    outfile->_cnt = MAXSTR;
    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = string;
    retval = _output(outfile, format, ap);
    if (string != NULL)
        _putc_lk('\0', outfile);
    return retval;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's vsprintf.obj).
int __cdecl _vscprintf(const char *format, va_list ap) {
    FILE str;
    FILE *outfile = &str;
    int retval;

    outfile->_cnt = MAXSTR;
    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = NULL;
    retval = _output(outfile, format, ap);
    return retval;
}
