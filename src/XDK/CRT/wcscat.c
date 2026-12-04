// CompileFlags: /O1giy /Ob2 /GF /Gy
// LinkBefore: XDK/CRT/matherr.c
/* wcscat and wcscpy. string/wcscat.c: libcmt's wcscat.obj (it
   defines wcscpy too). The image keeps none of it: unused, dropped by /OPT:REF. */
#include "fold_wcscat.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;

// Not in the image: unused, dropped by /OPT:REF (in libcmt's wcscat.obj).
wchar_t * __cdecl wcscat(wchar_t * dst, const wchar_t * src)
{
    wchar_t * cp = dst;

    while( *cp )
        cp++;

    while( *cp++ = *src++ ) ;

    return( dst );
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's wcscat.obj).
wchar_t * __cdecl wcscpy(wchar_t * dst, const wchar_t * src)
{
    wchar_t * cp = dst;

    while( *cp++ = *src++ )
        ;

    return( dst );
}
