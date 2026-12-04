// CompileFlags: /O1giy /Ob2 /GF /Gy
/* Stream flushing: _flush, _fflush_lk, _flushall (stdio/fflush.c, multithread build). */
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
#define NULL 0
#define EOF (-1)
#define _IOREAD 0x0001
#define _IOWRT 0x0002
#define _IONBF 0x0004
#define _IOMYBUF 0x0008
#define _IOERR 0x0020
#define _IORW 0x0080
#define _IOYOURBUF 0x0100
#define _IOCOMMIT 0x4000
#define FLUSHALL 1
#define FFLUSHNULL 0
#define _IOB_SCAN_LOCK 1
#define inuse(s) ((s)->_flag & (_IOREAD | _IOWRT | _IORW))
#define bigbuf(s) ((s)->_flag & (_IOMYBUF | _IOYOURBUF))
#define _fileno(s) ((s)->_file)
extern void **__piob;
extern int _nstream;
void __cdecl _lock(int);
void __cdecl _unlock(int);
void __cdecl _lock_file(void *);
void __cdecl _unlock_file(void *);
void __cdecl _lock_file2(int, void *);
void __cdecl _unlock_file2(int, void *);
int __cdecl _write(int, const void *, unsigned int);
int __cdecl _commit(int);
int __cdecl _fflush_lk(FILE *);
static int __cdecl flsall(int);

// Address: 0x001822fb
// Symbol: __flush
// Status: matching
int __cdecl _flush(FILE *str) {
    FILE *stream;
    int rc = 0;
    int nchar;

    stream = str;
    if ((stream->_flag & (_IOREAD | _IOWRT)) == _IOWRT && bigbuf(stream)
        && (nchar = (int)(stream->_ptr - stream->_base)) > 0) {
        if (_write(_fileno(stream), stream->_base, nchar) == nchar) {
            if (_IORW & stream->_flag)
                stream->_flag &= ~_IOWRT;
        } else {
            stream->_flag |= _IOERR;
            rc = EOF;
        }
    }
    stream->_ptr = stream->_base;
    stream->_cnt = 0;
    return rc;
}

// Address: 0x00182358
// Status: matching
int __cdecl _fflush_lk(FILE *str) {
    if (_flush(str) != 0) {
        return EOF;
    }
    if (str->_flag & _IOCOMMIT) {
        return (_commit(_fileno(str)) ? EOF : 0);
    }
    return 0;
}

// Address: 0x00182386
// Status: matching
static int __cdecl flsall(int flushflag) {
    int i;
    int count = 0;
    int errcode = 0;

    _lock(_IOB_SCAN_LOCK);
    __try {
        for (i = 0; i < _nstream; i++) {
            if ((__piob[i] != NULL) && (inuse((FILE *)__piob[i]))) {
                _lock_file2(i, __piob[i]);
                __try {
                    if (inuse((FILE *)__piob[i])) {
                        if (flushflag == FLUSHALL) {
                            if (_fflush_lk(__piob[i]) != EOF)
                                count++;
                        } else if ((flushflag == FFLUSHNULL) && (((FILE *)__piob[i])->_flag & _IOWRT)) {
                            if (_fflush_lk(__piob[i]) == EOF)
                                errcode = EOF;
                        }
                    }
                } __finally {
                    _unlock_file2(i, __piob[i]);
                }
            }
        }
    } __finally {
        _unlock(_IOB_SCAN_LOCK);
    }
    if (flushflag == FLUSHALL)
        return count;
    else
        return errcode;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's fflush.obj).
int __cdecl fflush(FILE *stream) {
    int rc;

    /* if stream is NULL, flush all streams */
    if (stream == NULL)
        return (flsall(FFLUSHNULL));

    _lock_file(stream);
    __try {
        rc = _fflush_lk(stream);
    } __finally {
        _unlock_file(stream);
    }
    return (rc);
}

// Address: 0x0018245b
// Status: matching
int __cdecl _flushall(void) {
    return flsall(FLUSHALL);
}
