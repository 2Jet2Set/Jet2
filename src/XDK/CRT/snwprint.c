// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _snwprintf, stdio/snwprint.c (swprintf.c compiled with _COUNT_). */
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
int __cdecl _woutput(FILE *, const wchar_t *, va_list);

// Address: 0x0017d418
// Status: matching
int __cdecl _snwprintf(wchar_t *string, size_t count, const wchar_t *format, ...) {
    FILE str;
    FILE *outfile = &str;
    va_list arglist;
    int retval;

    va_start(arglist, format);
    outfile->_flag = _IOWRT | _IOSTRG;
    outfile->_ptr = outfile->_base = (char *)string;
    outfile->_cnt = (int)count * sizeof(wchar_t);
    retval = _woutput(outfile, format, arglist);
    _putc_lk('\0', outfile);
    _putc_lk('\0', outfile);
    return retval;
}
