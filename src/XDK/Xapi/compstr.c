// CompileFlags: /O1giy /Gz /Gy
// LinkBefore: XDK/Xapi/bitmapa.asm
/* XAPI compstr.c, the wide-character build: xapilib's compstr.obj, Xbox locale-free CompareStringW.
   compstr.c. The image keeps none of its code: unused,
   dropped by /OPT:REF. The character-class table g_rgdwLoc is compstra.c's. The ANSI build is compstra.c.
   Its function's static symbol table (s_rgnSymLookup) is the image's 0x0022E450, right behind compstra.c's own copy:
   the object is linked right behind compstra's. */
// Layout: stand-in (the file's own typedefs, constants and prototypes stand for the SDK headers it included)
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned short WCHAR;
typedef int BOOL;
typedef const WCHAR *LPCWSTR;
#define NULL 0
#define ERROR_INVALID_PARAMETER 87
#define CSTR_LESS_THAN 1
#define CSTR_EQUAL 2
#define CSTR_GREATER_THAN 3
#define NORM_IGNORECASE 1
#define NORM_IGNORESYMBOLS 4
#define SORT_STRINGSORT 0x1000
void __stdcall SetLastError(DWORD);

#define COMP_INVALID    0x80000000
#define COMP_KANJI      0x00800000
#define COMP_HIRAGANA   0x00400000
#define COMP_KATAKANA   0x00200000
#define COMP_ULETTER    0x00100000
#define COMP_LLETTER    0x00080000
#define COMP_NUMBER     0x00040000
#define COMP_SYMBOL     0x00020000
#define COMP_WORDSORT   0x00010000

extern DWORD g_rgdwLoc[256];

#define NEXTCHAR(x) {  pstr##x++; cch##x--;  }

#define SYM_NONE   0
#define SYM_1      1
#define SYM_2      2
#define SYM_BOTH   SYM_1 | SYM_2
#define SYM_1FIRST 4
#define SYM_2FIRST 8

// Not in the image: unused, dropped by /OPT:REF (in xapilib's compstr.obj).
int __stdcall xCompareStringW(DWORD dwCmpFlags, LPCWSTR pstr1, int cch1, LPCWSTR pstr2, int cch2)
{
    WORD  w1, w2;
    DWORD dw1, dw2;
    int nSymFound = SYM_NONE;

    BOOL fWordSort      = !(dwCmpFlags & SORT_STRINGSORT);
    BOOL fIgnoreCase    = dwCmpFlags & NORM_IGNORECASE;
    BOOL fIgnoreSymbols = dwCmpFlags & NORM_IGNORESYMBOLS;

    static int s_rgnSymLookup[] = {CSTR_EQUAL, 0,0,0,0, CSTR_GREATER_THAN, 0, CSTR_LESS_THAN, 0,0,
                                   CSTR_LESS_THAN, CSTR_GREATER_THAN};

    if (pstr1 == NULL || pstr2 == NULL || cch1 < -1 || cch2 < -1) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }

    while (cch1 != 0 && cch2 != 0) {
        if (*pstr1 == '\0' && *pstr2 == '\0') return s_rgnSymLookup[nSymFound];
        if (*pstr1 == '\0')                   return CSTR_LESS_THAN;
        if (*pstr2 == '\0')                   return CSTR_GREATER_THAN;

        w1 = (WORD)((BYTE)*pstr1);
        w2 = (WORD)((BYTE)*pstr2);

        dw1 = g_rgdwLoc[w1];
        dw2 = g_rgdwLoc[w2];

        if (fWordSort) {
            if (dw1 & COMP_WORDSORT) {
                if (dw2 & COMP_WORDSORT) {
                    if (dw1 < dw2)      nSymFound = SYM_BOTH | SYM_1FIRST;
                    else if (dw1 > dw2) nSymFound = SYM_BOTH | SYM_2FIRST;
                    NEXTCHAR(1); NEXTCHAR(2);
                    continue;
                } else {
                    if (nSymFound == SYM_NONE) nSymFound = SYM_1FIRST;
                    nSymFound |= SYM_1;
                    NEXTCHAR(1);
                    continue;
                }
            }
            if (dw2 & COMP_WORDSORT) {
                if (nSymFound == SYM_NONE) nSymFound = SYM_2FIRST;
                nSymFound |= SYM_2;
                NEXTCHAR(2);
                continue;
            }
        }

        if (fIgnoreSymbols) {
            if (dw1 & COMP_SYMBOL) {
                NEXTCHAR(1);
                continue;
            }
            if (dw2 & COMP_SYMBOL) {
                NEXTCHAR(2);
                continue;
            }
        }

        if (fIgnoreCase) {
            if (dw1 & COMP_ULETTER)  dw1 = COMP_LLETTER | w1 + 32;
            if (dw2 & COMP_ULETTER)  dw2 = COMP_LLETTER | w2 + 32;
        }

        if (dw1 < dw2) return CSTR_LESS_THAN;
        if (dw1 > dw2) return CSTR_GREATER_THAN;

        NEXTCHAR(1); NEXTCHAR(2);
    }

    if (cch1 == 0 && cch2 == 0) {
        return s_rgnSymLookup[nSymFound];
    }

    return (cch1 == 0) ? CSTR_GREATER_THAN : CSTR_LESS_THAN;
}
