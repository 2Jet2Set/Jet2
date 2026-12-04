// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _flswbuf: flush a stdio buffer and store one wide character. stdio/_flswbuf.c, wide build. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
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
extern FILE _iob[];
extern ioinfo *__pioinfo[];
extern ioinfo __badioinfo;
#define stdout (&_iob[1])
#define stderr (&_iob[2])
#define _IOREAD 0x0001
#define _IOWRT 0x0002
#define _IONBF 0x0004
#define _IOMYBUF 0x0008
#define _IOEOF 0x0010
#define _IOERR 0x0020
#define _IOSTRG 0x0040
#define _IORW 0x0080
#define _IOYOURBUF 0x0100
#define FAPPEND 0x20
#define _TEOF ((wchar_t)0xFFFF)
#define anybuf(s) ((s)->_flag & (_IOMYBUF | _IONBF | _IOYOURBUF))
#define bigbuf(s) ((s)->_flag & (_IOMYBUF | _IOYOURBUF))
#define _pioinfo(i) (__pioinfo[(i) >> 5] + ((i) & 0x1f))
#define _osfile_safe(i) (((i) != -1 ? _pioinfo(i) : &__badioinfo)->osfile)
#define _fileno(s) ((s)->_file)
#define SEEK_END 2
int __cdecl _isatty(int);
void __cdecl _getbuf(FILE *);
int __cdecl _write(int, const void *, unsigned int);
long __cdecl _lseek(int, long, int);

// Address: 0x00182464
// Status: matching
int __cdecl _flswbuf(int ch, FILE *str) {
    FILE *stream;
    int charcount;
    int written;
    int fh;

    stream = str;
    fh = _fileno(stream);
    if (!(stream->_flag & (_IOWRT | _IORW)) || (stream->_flag & _IOSTRG)) {
        stream->_flag |= _IOERR;
        return _TEOF;
    }
    if (stream->_flag & _IOREAD) {
        stream->_cnt = 0;
        if (stream->_flag & _IOEOF) {
            stream->_ptr = stream->_base;
            stream->_flag &= ~_IOREAD;
        } else {
            stream->_flag |= _IOERR;
            return _TEOF;
        }
    }
    stream->_flag |= _IOWRT;
    stream->_flag &= ~_IOEOF;
    written = charcount = stream->_cnt = 0;
    if (!anybuf(stream)) {
        if (!(((stream == stdout) || (stream == stderr)) && (_isatty(fh))))
            _getbuf(stream);
    }
    if (bigbuf(stream)) {
        charcount = (int)(stream->_ptr - stream->_base);
        stream->_ptr = stream->_base + sizeof(wchar_t);
        stream->_cnt = stream->_bufsiz - (int)sizeof(wchar_t);
        if (charcount > 0)
            written = _write(fh, stream->_base, charcount);
        else if (_osfile_safe(fh) & FAPPEND)
            _lseek(fh, 0L, SEEK_END);
        *(wchar_t *)(stream->_base) = (wchar_t)(ch & 0xffff);
    } else {
        charcount = sizeof(wchar_t);
        {
            char mbc[4];
            *(wchar_t *)mbc = (wchar_t)(ch & 0xffff);
            written = _write(fh, mbc, charcount);
        }
    }
    if (written != charcount) {
        stream->_flag |= _IOERR;
        return _TEOF;
    }
    return ch & 0xffff;
}
