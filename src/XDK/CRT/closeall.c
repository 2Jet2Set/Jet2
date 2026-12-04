// CompileFlags: /O1giy /Ob2 /GF /Gy
/* _fcloseall: close every open stream except stdin/stdout/stderr. stdio/closeall.c. */
#include "fold_closeall.h"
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
#define _IORW 0x0080
#define _IOB_ENTRIES 20
#define _IOB_SCAN_LOCK 1
#define inuse(s) ((s)->_flag & (_IOREAD | _IOWRT | _IORW))
extern void **__piob;
extern int _nstream;
void __cdecl _lock(int);
void __cdecl _unlock(int);
int __cdecl fclose(FILE *);
void __cdecl free(void *);

// Address: 0x00182277
// Status: matching
int __cdecl _fcloseall(void) {
    int count = 0;
    int i;
    _lock(_IOB_SCAN_LOCK);
    __try {
        for (i = 3; i < _nstream; i++) {
            if (__piob[i] != NULL) {
                if (inuse((FILE *)__piob[i]) && (fclose(__piob[i]) != EOF))
                    count++;
                if (i >= _IOB_ENTRIES) {
                    free(__piob[i]);
                    __piob[i] = NULL;
                }
            }
        }
    } __finally {
        _unlock(_IOB_SCAN_LOCK);
    }
    return count;
}
