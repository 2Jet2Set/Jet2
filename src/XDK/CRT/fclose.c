// CompileFlags: /O1giy /Ob2 /GF /Gy
/* fclose and _fclose_lk. stdio/fclose.c
   (multithread build). */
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
#define _IOSTRG 0x0040
#define _IORW 0x0080
#define inuse(s) ((s)->_flag & (_IOREAD | _IOWRT | _IORW))
#define _fileno(s) ((s)->_file)
void __cdecl _lock_file(void *);
void __cdecl _unlock_file(void *);
int __cdecl _flush(FILE *);
void __cdecl _freebuf(FILE *);
int __cdecl _close(int);
void __cdecl free(void *);
int __cdecl _fclose_lk(FILE *);

// Address: 0x00182824
// Status: matching
int __cdecl _fclose_lk(FILE *str) {
    FILE *stream;
    int result = EOF;

    stream = str;
    if (inuse(stream)) {
        result = _flush(stream);
        _freebuf(stream);
        if (_close(_fileno(stream)) < 0)
            result = EOF;
        else if (stream->_tmpfname != NULL) {
            free(stream->_tmpfname);
            stream->_tmpfname = NULL;
        }
    }
    stream->_flag = 0;
    return result;
}

// Address: 0x00182870
// Status: matching
int __cdecl fclose(FILE *stream) {
    int result = EOF;

    if (stream->_flag & _IOSTRG)
        stream->_flag = 0;
    else {
        _lock_file(stream);
        __try {
            result = _fclose_lk(stream);
        } __finally {
            _unlock_file(stream);
        }
    }
    return result;
}
