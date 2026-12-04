// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _putwc_lk: store one wide character in a stream, translating to multibyte
   for text-mode files. stdio/fputwc.c
   (multithread build; fputwc and putwc are not present in the 4134 XBE). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
typedef unsigned short wint_t;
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
typedef struct { int osfhnd; char osfile; char pipech; int lockinitflag; char lock[28]; } ioinfo;
extern ioinfo *__pioinfo[];
extern ioinfo __badioinfo;
#define EOF (-1)
#define WEOF ((wint_t)(0xFFFF))
#define EILSEQ 42
#define MB_LEN_MAX 5
#define _IOSTRG 0x0040
#define FTEXT 0x80
#define errno (*_errno())
#define _fileno(s) ((s)->_file)
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
#define _osfile_safe(i) (((i) != -1 ? _pioinfo(i) : &__badioinfo)->osfile)
#define _lock_str(s) _lock_file(s)
#define _unlock_str(s) _unlock_file(s)
#define _putc_lk(_c, _stream) (--(_stream)->_cnt >= 0 ? 0xff & (*(_stream)->_ptr++ = (char)(_c)) : _flsbuf((_c), (_stream)))
int *__cdecl _errno(void);
int __cdecl wctomb(char *, wchar_t);
int __cdecl _flsbuf(int, FILE *);
int __cdecl _flswbuf(int, FILE *);
void __cdecl _lock_file(void *);
void __cdecl _unlock_file(void *);
wint_t __cdecl _putwc_lk(wchar_t, FILE *);

// Address: 0x00181745
// Status: matching
wint_t __cdecl _putwc_lk(wchar_t ch, FILE *str) {
    if (!(str->_flag & _IOSTRG) && (_osfile_safe(_fileno(str)) & FTEXT)) {
        int size, i;
        char mbc[MB_LEN_MAX];

        if ((size = wctomb(mbc, ch)) == -1) {
            errno = EILSEQ;
            return WEOF;
        }
        for (i = 0; i < size; i++) {
            if (_putc_lk(mbc[i], str) == EOF)
                return WEOF;
        }
        return (wint_t)(0xffff & ch);
    }
    if ((str->_cnt -= sizeof(wchar_t)) >= 0)
        return (wint_t)(0xffff & (*((wchar_t *)(str->_ptr))++ = (wchar_t)ch));
    else
        return (wint_t)_flswbuf(ch, str);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's fputwc.obj).
wint_t __cdecl fputwc(wchar_t ch, FILE *str) {
    FILE *stream;
    wint_t retval;

    /* Init stream pointer */
    stream = str;

    _lock_str(stream);
    __try {
        retval = _putwc_lk(ch, stream);
    } __finally {
        _unlock_str(stream);
    }

    return (retval);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's fputwc.obj).
wint_t __cdecl putwc(wchar_t ch, FILE *str) {
    return fputwc(ch, str);
}
