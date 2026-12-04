// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _stricmp. string/stricmp.c (_XBOX,
   single-thread locale test: the C locale handle selects __ascii_stricmp). */
extern unsigned int __lc_handle[6];
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define LC_CTYPE 2
#define _CLOCALEHANDLE 0
int __cdecl __ascii_stricmp(const char *, const char *);
int __cdecl tolower(int);

// Address: 0x0017d488
// Status: matching
int __cdecl _stricmp(const char *dst, const char *src) {
    int f, l;

    if (__lc_handle[LC_CTYPE] == _CLOCALEHANDLE) {
        return __ascii_stricmp(dst, src);
    } else {
        do {
            f = tolower((unsigned char)(*(dst++)));
            l = tolower((unsigned char)(*(src++)));
        } while (f && (f == l));
    }
    return (f - l);
}
