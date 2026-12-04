// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
// LinkBefore: XDK/CRT/unhandld.cpp
/* towlower. convert/towlower.c (_XBOX, single-thread: the C locale handle selects
   the ASCII fold, a wide character below 256 is tested with iswupper, the locale API paths are absent). libcmt's
   towlower.obj; the image keeps none of it: unused, dropped by /OPT:REF. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
typedef wchar_t wint_t;
extern unsigned int __lc_handle[6];
#define LC_CTYPE 2
#define _CLOCALEHANDLE 0
#define WEOF ((wint_t)(0xFFFF))
#define _UPPER 0x1
#define __ascii_towlower(c)     ( (((c) >= L'A') && ((c) <= L'Z')) ? ((c) - L'A' + L'a') : (c) )
int __cdecl iswctype(wint_t, wchar_t);
#define iswupper(_c) (iswctype(_c, _UPPER))

// Not in the image: unused, dropped by /OPT:REF (in libcmt's towlower.obj).
wchar_t __cdecl towlower(wchar_t c) {
    if (c == WEOF)
        return c;

    if (__lc_handle[LC_CTYPE] == _CLOCALEHANDLE)
        return __ascii_towlower(c);

    if (c < 256) {
        if (!iswupper(c)) {
            return c;
        }
    }

    return c;
}
