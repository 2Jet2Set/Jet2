// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* atol and atoi. convert/atox.c (_XBOX,
   so the plain single-thread whitespace test _ismbcspace is used). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define _tchartodigit(c) ((c) >= '0' && (c) <= '9' ? (c) - '0' : -1)
int __cdecl _ismbcspace(unsigned int);
#define _istspace(c) _ismbcspace(c)

// Address: 0x0017c6eb
// Status: matching
long __cdecl atol(const char *nptr) {
    int c;
    long total;
    int sign;

    while (_istspace((int)(unsigned char)*nptr))
        ++nptr;
    c = (int)(unsigned char)*nptr++;
    sign = c;
    if (c == '-' || c == '+')
        c = (int)(unsigned char)*nptr++;
    total = 0;
    while ((c = _tchartodigit(c)) != -1) {
        total = 10 * total + c;
        c = (unsigned char)*nptr++;
    }
    if (sign == '-')
        return -total;
    else
        return total;
}

// Address: 0x0017c743
// Status: matching
int __cdecl atoi(const char *nptr) {
    return (int)atol(nptr);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's atox.obj).
__int64 __cdecl _atoi64(const char *nptr) {
    int c;
    __int64 total;
    int sign;

    while (_istspace((int)(unsigned char)*nptr))
        ++nptr;
    c = (int)(unsigned char)*nptr++;
    sign = c;
    if (c == '-' || c == '+')
        c = (int)(unsigned char)*nptr++;
    total = 0;
    while ((c = _tchartodigit(c)) != -1) {
        total = 10 * total + c;
        c = (unsigned char)*nptr++;
    }
    if (sign == '-')
        return -total;
    else
        return total;
}
