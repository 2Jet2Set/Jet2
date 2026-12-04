// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _getbuf: allocate a stream's buffer, falling back to the one-character
   buffer. stdio/_getbuf.c (malloc
   is the operator new wrapper in this CRT build). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
struct FILE {
    char *_ptr;
    int _cnt;
    char *_base;
    int _flag;
    int _file;
    int _charbuf;
    int _bufsiz;
    char *_tmpfname;
};
#define _IONBF 0x0004
#define _IOMYBUF 0x0008
#define _INTERNAL_BUFSIZ 4096
extern "C" int _cflush;
extern "C" void *__cdecl malloc(unsigned int);
#define _malloc_crt malloc

// Address: 0x001814ad
// Status: matching
// Layout: stand-in (a C source of the runtime compiled as C++, its definition wrapped in extern "C")
extern "C" void __cdecl _getbuf(FILE *str) {
    FILE *stream;
    _cflush++;
    stream = str;
    if (stream->_base = (char *)_malloc_crt(_INTERNAL_BUFSIZ)) {
        stream->_flag |= _IOMYBUF;
        stream->_bufsiz = _INTERNAL_BUFSIZ;
    } else {
        stream->_flag |= _IONBF;
        stream->_base = (char *)&(stream->_charbuf);
        stream->_bufsiz = 2;
    }
    stream->_ptr = stream->_base;
    stream->_cnt = 0;
}
