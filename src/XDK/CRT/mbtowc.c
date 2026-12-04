// CompileFlags: /O1giy /Ob2 /GF /Gy
/* mbtowc: single-byte character to wide character, Xbox build (no locale
   tables). convert/mbtowc.c. */
#include "fold_mbtowc.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
typedef unsigned int size_t;

// Address: 0x0018180a
// Status: matching
int __cdecl mbtowc(wchar_t *pwc, const char *s, size_t n) {
    if (!s || n == 0)
        return 0;
    if (!*s) {
        if (pwc)
            *pwc = 0;
        return 0;
    }
    if (pwc)
        *pwc = (wchar_t)(unsigned char)*s;
    return sizeof(char);
}
