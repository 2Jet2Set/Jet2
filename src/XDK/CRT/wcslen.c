// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* wcslen. string/wcslen.c. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
typedef unsigned short wchar_t;

// Address: 0x0017d3d0
// Status: matching
size_t __cdecl wcslen(const wchar_t *wcs) {
    const wchar_t *eos = wcs;

    while (*eos++)
        ;
    return (size_t)(eos - wcs - 1);
}
