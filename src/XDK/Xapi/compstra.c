/* XAPI compstra.c + compstr.c (COMPSTRA): Xbox locale-free CompareStringA.
   compstra.c and
   compstr.c. The character-class table g_rgdwLoc is the 256-entry
   ASCII/Latin-1 table of compstra.c (including its duplicated entries 45, 145
   and 245). */
// Layout: stand-in (the file's own typedefs, constants and prototypes stand for the SDK headers it included)
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef int BOOL;
typedef const char *LPCSTR;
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

// Address: 0x0022E020
DWORD g_rgdwLoc[256] = {
    COMP_INVALID |   0, COMP_INVALID |   1, COMP_INVALID |   2, COMP_INVALID |   3,
    COMP_INVALID |   4, COMP_INVALID |   5, COMP_INVALID |   6, COMP_INVALID |   7,
    COMP_INVALID |   8, COMP_INVALID |   9, COMP_INVALID |  10, COMP_INVALID |  11,
    COMP_INVALID |  12, COMP_INVALID |  13, COMP_INVALID |  14, COMP_INVALID |  15,
    COMP_INVALID |  16, COMP_INVALID |  17, COMP_INVALID |  18, COMP_INVALID |  19,
    COMP_INVALID |  20, COMP_INVALID |  21, COMP_INVALID |  22, COMP_INVALID |  23,
    COMP_INVALID |  24, COMP_INVALID |  25, COMP_INVALID |  26, COMP_INVALID |  27,
    COMP_INVALID |  28, COMP_INVALID |  29, COMP_INVALID |  30, COMP_INVALID |  31,
    COMP_SYMBOL  |  32, COMP_SYMBOL  |  33, COMP_SYMBOL  |  34, COMP_SYMBOL  |  35,
    COMP_SYMBOL  |  36, COMP_SYMBOL  |  37, COMP_SYMBOL  |  38, COMP_SYMBOL  |  39,
    COMP_SYMBOL  |  40, COMP_SYMBOL  |  41, COMP_SYMBOL  |  42, COMP_SYMBOL  |  43,
    COMP_SYMBOL  |  44, COMP_SYMBOL  |  45, COMP_SYMBOL  |  45, COMP_SYMBOL  |  47,
    COMP_NUMBER  |  48, COMP_NUMBER  |  49, COMP_NUMBER  |  50, COMP_NUMBER  |  51,
    COMP_NUMBER  |  52, COMP_NUMBER  |  53, COMP_NUMBER  |  54, COMP_NUMBER  |  55,
    COMP_NUMBER  |  56, COMP_NUMBER  |  57, COMP_SYMBOL  |  58, COMP_SYMBOL  |  59,
    COMP_SYMBOL  |  60, COMP_SYMBOL  |  61, COMP_SYMBOL  |  62, COMP_SYMBOL  |  63,
    COMP_SYMBOL  |  64, COMP_ULETTER |  65, COMP_ULETTER |  66, COMP_ULETTER |  67,
    COMP_ULETTER |  68, COMP_ULETTER |  69, COMP_ULETTER |  70, COMP_ULETTER |  71,
    COMP_ULETTER |  72, COMP_ULETTER |  73, COMP_ULETTER |  74, COMP_ULETTER |  75,
    COMP_ULETTER |  76, COMP_ULETTER |  77, COMP_ULETTER |  78, COMP_ULETTER |  79,
    COMP_ULETTER |  80, COMP_ULETTER |  81, COMP_ULETTER |  82, COMP_ULETTER |  83,
    COMP_ULETTER |  84, COMP_ULETTER |  85, COMP_ULETTER |  86, COMP_ULETTER |  87,
    COMP_ULETTER |  88, COMP_ULETTER |  89, COMP_ULETTER |  90, COMP_SYMBOL  |  91,
    COMP_SYMBOL  |  92, COMP_SYMBOL  |  93, COMP_SYMBOL  |  94, COMP_SYMBOL  |  95,
    COMP_SYMBOL  |  96, COMP_LLETTER |  97, COMP_LLETTER |  98, COMP_LLETTER |  99,
    COMP_LLETTER | 100, COMP_LLETTER | 101, COMP_LLETTER | 102, COMP_LLETTER | 103,
    COMP_LLETTER | 104, COMP_LLETTER | 105, COMP_LLETTER | 106, COMP_LLETTER | 107,
    COMP_LLETTER | 108, COMP_LLETTER | 109, COMP_LLETTER | 110, COMP_LLETTER | 111,
    COMP_LLETTER | 112, COMP_LLETTER | 113, COMP_LLETTER | 114, COMP_LLETTER | 115,
    COMP_LLETTER | 116, COMP_LLETTER | 117, COMP_LLETTER | 118, COMP_LLETTER | 119,
    COMP_LLETTER | 120, COMP_LLETTER | 121, COMP_LLETTER | 122, COMP_SYMBOL  | 123,
    COMP_SYMBOL  | 124, COMP_SYMBOL  | 125, COMP_SYMBOL  | 126, COMP_INVALID | 127,
    COMP_INVALID | 128, COMP_INVALID | 129, COMP_INVALID | 130, COMP_INVALID | 131,
    COMP_INVALID | 132, COMP_INVALID | 133, COMP_INVALID | 134, COMP_INVALID | 135,
    COMP_INVALID | 136, COMP_INVALID | 137, COMP_INVALID | 138, COMP_INVALID | 139,
    COMP_INVALID | 140, COMP_INVALID | 141, COMP_INVALID | 142, COMP_INVALID | 143,
    COMP_INVALID | 144, COMP_INVALID | 145, COMP_INVALID | 145, COMP_INVALID | 147,
    COMP_INVALID | 148, COMP_INVALID | 149, COMP_INVALID | 150, COMP_INVALID | 151,
    COMP_INVALID | 152, COMP_INVALID | 153, COMP_INVALID | 154, COMP_INVALID | 155,
    COMP_INVALID | 156, COMP_INVALID | 157, COMP_INVALID | 158, COMP_INVALID | 159,
    COMP_INVALID | 160, COMP_SYMBOL  | 161, COMP_SYMBOL  | 162, COMP_SYMBOL  | 163,
    COMP_SYMBOL  | 164, COMP_SYMBOL  | 165, COMP_SYMBOL  | 166, COMP_SYMBOL  | 167,
    COMP_SYMBOL  | 168, COMP_SYMBOL  | 169, COMP_SYMBOL  | 170, COMP_SYMBOL  | 171,
    COMP_SYMBOL  | 172, COMP_SYMBOL  | 173, COMP_SYMBOL  | 174, COMP_SYMBOL  | 175,
    COMP_SYMBOL  | 176, COMP_SYMBOL  | 177, COMP_SYMBOL  | 178, COMP_SYMBOL  | 179,
    COMP_SYMBOL  | 180, COMP_SYMBOL  | 181, COMP_SYMBOL  | 182, COMP_SYMBOL  | 183,
    COMP_SYMBOL  | 184, COMP_SYMBOL  | 185, COMP_SYMBOL  | 186, COMP_SYMBOL  | 187,
    COMP_SYMBOL  | 188, COMP_SYMBOL  | 189, COMP_SYMBOL  | 190, COMP_SYMBOL  | 191,
    COMP_ULETTER | 192, COMP_ULETTER | 193, COMP_ULETTER | 194, COMP_ULETTER | 195,
    COMP_ULETTER | 196, COMP_ULETTER | 197, COMP_ULETTER | 198, COMP_ULETTER | 199,
    COMP_ULETTER | 200, COMP_ULETTER | 201, COMP_ULETTER | 202, COMP_ULETTER | 203,
    COMP_ULETTER | 204, COMP_ULETTER | 205, COMP_ULETTER | 206, COMP_ULETTER | 207,
    COMP_ULETTER | 208, COMP_ULETTER | 209, COMP_ULETTER | 210, COMP_ULETTER | 211,
    COMP_ULETTER | 212, COMP_ULETTER | 213, COMP_ULETTER | 214, COMP_SYMBOL  | 215,
    COMP_ULETTER | 216, COMP_ULETTER | 217, COMP_ULETTER | 218, COMP_ULETTER | 219,
    COMP_ULETTER | 220, COMP_ULETTER | 221, COMP_ULETTER | 222, COMP_ULETTER | 223,
    COMP_LLETTER | 224, COMP_LLETTER | 225, COMP_LLETTER | 226, COMP_LLETTER | 227,
    COMP_LLETTER | 228, COMP_LLETTER | 229, COMP_LLETTER | 230, COMP_LLETTER | 231,
    COMP_LLETTER | 232, COMP_LLETTER | 233, COMP_LLETTER | 234, COMP_LLETTER | 235,
    COMP_LLETTER | 236, COMP_LLETTER | 237, COMP_LLETTER | 238, COMP_LLETTER | 239,
    COMP_LLETTER | 240, COMP_LLETTER | 241, COMP_LLETTER | 242, COMP_LLETTER | 243,
    COMP_LLETTER | 244, COMP_LLETTER | 245, COMP_LLETTER | 245, COMP_SYMBOL  | 247,
    COMP_LLETTER | 248, COMP_LLETTER | 249, COMP_LLETTER | 250, COMP_LLETTER | 251,
    COMP_LLETTER | 252, COMP_LLETTER | 253, COMP_LLETTER | 254, COMP_LLETTER | 255,
};

#define NEXTCHAR(x) {  pstr##x++; cch##x--;  }

#define SYM_NONE   0
#define SYM_1      1
#define SYM_2      2
#define SYM_BOTH   SYM_1 | SYM_2
#define SYM_1FIRST 4
#define SYM_2FIRST 8

// Address: 0x0014B536
// Status: matching
int __stdcall xCompareStringA(DWORD dwCmpFlags, LPCSTR pstr1, int cch1, LPCSTR pstr2, int cch2)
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

