// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* setSBCS, _setmbcp_lk, _setmbcp and __initmbctable. mbstring/mbctype.c (_XBOX, multithread build): this build has no
   operating-system code page support, so only the five built-in code pages (and
   the single-byte one) are accepted; the case map is never filled in, so
   setSBUpLow is empty. getSystemCP and CPtoLCID are inlined. */
#include "fold_mbctype.h"
#include "mtdll.h"

#define NULL 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define _MB_CP_SBCS 0
#define _MB_CP_ANSI -3
#define _MB_CP_LOCALE -4
#define NUM_CHARS 257
#define NUM_CTYPES 4
#define MAX_RANGES 8
#define NUM_ULINFO 12
#define _MS 0x01
#define _MP 0x02
#define _M1 0x04
#define _M2 0x08
#define _KANJI_CP 932
#define _CHINESE_SIMP_CP 936
#define _KOREAN_WANGSUNG_CP 949
#define _CHINESE_TRAD_CP 950
#define _KOREAN_JOHAB_CP 1361
#define _MB_CP_LOCK 13
typedef unsigned int size_t;

typedef struct {
    int code_page;
    unsigned short mbulinfo[NUM_ULINFO];
    unsigned char rgrange[NUM_CTYPES][MAX_RANGES];
} code_page_info;

void *__cdecl malloc(size_t);
void __cdecl free(void *);
void __cdecl _lock(int);
void __cdecl _unlock(int);
#define _malloc_crt malloc
#define _free_crt free
#define _mlock _lock
#define _munlock _unlock
extern unsigned int __lc_codepage;

unsigned char _mbctype[NUM_CHARS];
unsigned char _mbcasemap[256];
int __mbcodepage;
int __ismbcodepage;
int __mblcid;
unsigned short __mbulinfo[NUM_ULINFO];
pthreadmbcinfo __ptmbcinfo;
extern int __mbctype_initialized;

int __cdecl __initmbctable(void);
typedef int (__cdecl *_PIFV)(void);

#pragma data_seg(".CRT$XIC")
static _PIFV pinit = __initmbctable;
#pragma data_seg()

static int fSystemSet;
static char __rgctypeflag[NUM_CTYPES] = {_MS, _MP, _M1, _M2};

static code_page_info __rgcode_page_info[] = {
    {_KANJI_CP,
     {0x8260, 0x8279, 0x8281 - 0x8260, 0x0000, 0x0000, 0x0000},
     {
         {0xA6, 0xDF, 0, 0, 0, 0, 0, 0},
         {0xA1, 0xA5, 0, 0, 0, 0, 0, 0},
         {0x81, 0x9F, 0xE0, 0xFC, 0, 0, 0, 0},
         {0x40, 0x7E, 0x80, 0xFC, 0, 0, 0, 0},
     }},
    {_CHINESE_SIMP_CP,
     {0xA3C1, 0xA3DA, 0xA3E1 - 0xA3C1, 0x0000, 0x0000, 0x0000},
     {
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0x81, 0xFE, 0, 0, 0, 0, 0, 0},
         {0x40, 0xFE, 0, 0, 0, 0, 0, 0},
     }},
    {_KOREAN_WANGSUNG_CP,
     {0xA3C1, 0xA3DA, 0xA3E1 - 0xA3C1, 0x0000, 0x0000, 0x0000},
     {
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0x81, 0xFE, 0, 0, 0, 0, 0, 0},
         {0x41, 0xFE, 0, 0, 0, 0, 0, 0},
     }},
    {_CHINESE_TRAD_CP,
     {0xA2CF, 0xA2E4, 0xA2E9 - 0xA2CF, 0xA2E5, 0xA2E8, 0xA340 - 0XA2E5},
     {
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0x81, 0xFE, 0, 0, 0, 0, 0, 0},
         {0x40, 0x7E, 0xA1, 0xFE, 0, 0, 0, 0},
     }},
    {_KOREAN_JOHAB_CP,
     {0xDA51, 0xDA5E, 0xDA71 - 0xDA51, 0xDA5F, 0xDA6A, 0xDA91 - 0xDA5F},
     {
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0, 0, 0, 0, 0, 0, 0, 0},
         {0x81, 0xD3, 0xD8, 0xDE, 0xE0, 0xF9, 0, 0},
         {0x31, 0x7E, 0x81, 0xFE, 0, 0, 0, 0},
     }}};

static int __cdecl _setmbcp_lk(int);

static int getSystemCP(int codepage) {
    fSystemSet = 0;
    if (codepage == _MB_CP_LOCALE) {
        fSystemSet = 1;
        return __lc_codepage;
    }
    return codepage;
}

// Inlined into _setmbcp_lk; its own copy is not in the image (in libcmt's mbctype.obj).
static int CPtoLCID(int codepage) {
    switch (codepage) {
    case 932:
        return 0x411;
    case 936:
        return 0x804;
    case 949:
        return 0x412;
    case 950:
        return 0x404;
    }
    return 0;
}

// Address: 0x00180d86
// Status: matching
static void setSBCS(void) {
    int i;

    for (i = 0; i < NUM_CHARS; i++)
        _mbctype[i] = 0;
    __mbcodepage = 0;
    __ismbcodepage = 0;
    __mblcid = 0;
    for (i = 0; i < NUM_ULINFO; i++)
        __mbulinfo[i] = 0;
}

// Inlined into _setmbcp_lk, empty here: no operating-system case tables; its own copy is not in the image (in libcmt's mbctype.obj).
static void setSBUpLow(void) {
    return;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's mbctype.obj).
pthreadmbcinfo __cdecl __updatetmbcinfo(void) {
    pthreadmbcinfo ptmbci;

    _mlock(_MB_CP_LOCK);

    __try {
        _ptiddata ptd = _getptd();

        if ((ptmbci = ptd->ptmbcinfo) != __ptmbcinfo) {
            if ((ptmbci != NULL) && (--(ptmbci->refcount) == 0)) {
                _free_crt(ptmbci);
            }
            ptmbci = ptd->ptmbcinfo = __ptmbcinfo;
            ptmbci->refcount++;
        }
    } __finally {
        _munlock(_MB_CP_LOCK);
    }

    return ptmbci;
}

// Address: 0x00180db1
// Status: matching
static int __cdecl _setmbcp_lk(int codepage) {
    unsigned int icp;
    unsigned int irg;
    unsigned int ich;
    unsigned char *rgptr;

    if (codepage == _MB_CP_SBCS) {
        setSBCS();
        setSBUpLow();
        return 0;
    }
    for (icp = 0; icp < (sizeof(__rgcode_page_info) / sizeof(code_page_info)); icp++) {
        if (__rgcode_page_info[icp].code_page == codepage) {
            for (ich = 0; ich < NUM_CHARS; ich++)
                _mbctype[ich] = 0;
            for (irg = 0; irg < NUM_CTYPES; irg++) {
                for (rgptr = (unsigned char *)__rgcode_page_info[icp].rgrange[irg]; rgptr[0] && rgptr[1]; rgptr += 2) {
                    for (ich = rgptr[0]; ich <= rgptr[1]; ich++)
                        _mbctype[ich + 1] |= __rgctypeflag[irg];
                }
            }
            __mbcodepage = codepage;
            __ismbcodepage = 1;
            __mblcid = CPtoLCID(__mbcodepage);
            for (irg = 0; irg < NUM_ULINFO; irg++)
                __mbulinfo[irg] = __rgcode_page_info[icp].mbulinfo[irg];
            setSBUpLow();
            return 0;
        }
    }
    if (fSystemSet) {
        setSBCS();
        setSBUpLow();
        return 0;
    }
    return -1;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's mbctype.obj).
int __cdecl _getmbcp(void) {
    if (__ismbcodepage)
        return __mbcodepage;
    else
        return 0;
}

// Address: 0x00180ec0
// Symbol: __setmbcp
// Status: matching
int __cdecl _setmbcp(int codepage) {
    int retcode = -1;
    pthreadmbcinfo ptmbci;
    int i;

    _mlock(_MB_CP_LOCK);
    __try {
        codepage = getSystemCP(codepage);
        if (codepage != __mbcodepage) {
            if (((ptmbci = __ptmbcinfo) == NULL) || (ptmbci->refcount != 0)) {
                ptmbci = (pthreadmbcinfo)_malloc_crt(sizeof(threadmbcinfo));
            }
            if ((ptmbci != NULL) && ((retcode = _setmbcp_lk(codepage)) == 0)) {
                ptmbci->refcount = 0;
                ptmbci->mbcodepage = __mbcodepage;
                ptmbci->ismbcodepage = __ismbcodepage;
                ptmbci->mblcid = __mblcid;
                for (i = 0; i < 5; i++)
                    ptmbci->mbulinfo[i] = __mbulinfo[i];
                for (i = 0; i < 257; i++)
                    ptmbci->mbctype[i] = _mbctype[i];
                for (i = 0; i < 256; i++)
                    ptmbci->mbcasemap[i] = _mbcasemap[i];
                __ptmbcinfo = ptmbci;
            }
            if ((retcode == -1) && (ptmbci != __ptmbcinfo))
                _free_crt(ptmbci);
        } else
            retcode = 0;
    } __finally {
        _munlock(_MB_CP_LOCK);
    }
    return retcode;
}

// Address: 0x00180fe1
// Status: matching
int __cdecl __initmbctable(void) {
    if (__mbctype_initialized == 0) {
        __mbcodepage = _MB_CP_ANSI;
        _setmbcp(_MB_CP_SBCS);
        __mbctype_initialized = 1;
    }
    return 0;
}
