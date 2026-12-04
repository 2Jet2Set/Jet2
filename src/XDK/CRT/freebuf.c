// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _freebuf: release a stream's allocated buffer. stdio/_freebuf.c. */
#include "fold_freebuf.h"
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
#define _IOREAD 0x0001
#define _IOWRT 0x0002
#define _IOMYBUF 0x0008
#define _IORW 0x0080
#define _IOSETVBUF 0x0400
#define inuse(s) ((s)->_flag & (_IOREAD | _IOWRT | _IORW))
#define mbuf(s) ((s)->_flag & _IOMYBUF)
void __cdecl free(void *);

// Address: 0x00182a97
// Status: matching
void __cdecl _freebuf(FILE *stream) {
    if (inuse(stream) && mbuf(stream)) {
        free(stream->_base);
        stream->_flag &= ~(_IOMYBUF | _IOSETVBUF);
        stream->_base = stream->_ptr = NULL;
        stream->_cnt = 0;
    }
}
