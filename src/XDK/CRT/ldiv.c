// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* ldiv. misc/ldiv.c. The result structure is
   returned in edx:eax. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct _ldiv_t {
    long quot;
    long rem;
} ldiv_t;

// Address: 0x0017cb21
// Status: matching
ldiv_t __cdecl ldiv(long numer, long denom) {
    ldiv_t result;

    result.quot = numer / denom;
    result.rem = numer % denom;
    if (numer < 0 && result.rem > 0) {
        ++result.quot;
        result.rem -= denom;
    }
    return result;
}
