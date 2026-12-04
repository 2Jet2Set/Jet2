// CompileFlags: /O1giy /Ob2 /GF /Gy
/* wctomb: wide character to single-byte character, Xbox build (no locale
   tables). convert/wctomb.c. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
#define EILSEQ 42
#define errno (*_errno())
int *__cdecl _errno(void);

// Address: 0x0018167c
// Status: matching
int __cdecl wctomb(char *s, wchar_t wchar) {
    if (!s)
        return 0;
    if (wchar > 255) {
        errno = EILSEQ;
        return -1;
    }
    *s = (char)wchar;
    return sizeof(char);
}
