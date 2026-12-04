// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* $I10_OUTPUT. fpw32/conv/x10fout.c:
   fill in a FOS structure (decimal digit string and exponent) for a 10-byte
   long double. The derivation of the power-of-ten estimate is. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef short s_short;
typedef unsigned long u_long;
typedef long s_long;
typedef struct {
    u_char ld[10];
} _LDOUBLE;
typedef struct {
    u_char ld12[12];
} _LDBL12;
#define MAX_MAN_DIGITS 21
typedef struct _FloatOutStruct {
    short exp;
    char sign;
    char ManLen;
    char man[MAX_MAN_DIGITS + 1];
} FOS;
#define _CALLTYPE5 __cdecl
#define SO_FFORMAT 1
#define MSB_USHORT ((u_short)0x8000)
#define MSB_ULONG ((u_long)0x80000000)
#define NAN_BIT (1 << 30)
#define PTR_LD(p) ((unsigned char *)(p)->ld)
#define U_EXP_LD(p) ((u_short *)(PTR_LD(p) + 8))
#define UL_MANHI_LD(p) ((u_long *)(PTR_LD(p) + 4))
#define UL_MANLO_LD(p) ((u_long *)PTR_LD(p))
#define PTR_12(p) ((u_char *)(p))
#define U_EXP_12(p) ((u_short *)(PTR_12(p) + 10))
#define UL_MANHI_12(p) ((u_long *)(PTR_12(p) + 6))
#define UL_MANLO_12(p) ((u_long *)(PTR_12(p) + 2))
#define U_XT_12(p) ((u_short *)PTR_12(p))
#define UCHAR_12(p, i) ((u_char *)(PTR_12(p) + (i)))

#define _IS_MAN_INF(signbit, manhi, manlo) ((manhi) == MSB_ULONG && (manlo) == 0x0)
#define _IS_MAN_IND(signbit, manhi, manlo) ((signbit) && (manhi) == 0xc0000000 && (manlo) == 0)
#define _IS_MAN_QNAN(signbit, manhi, manlo) ((manhi)&NAN_BIT)
#define _IS_MAN_SNAN(signbit, manhi, manlo) \
    (!(_IS_MAN_INF(signbit, manhi, manlo) || _IS_MAN_QNAN(signbit, manhi, manlo)))

#define STRCPY strcpy
#define PUT_ZERO_FOS(fos) \
    fos->exp = 0, fos->sign = ' ', fos->ManLen = 1, fos->man[0] = '0', fos->man[1] = 0;
#define SNAN_STR "1#SNAN"
#define SNAN_STR_LEN 6
#define QNAN_STR "1#QNAN"
#define QNAN_STR_LEN 6
#define INF_STR "1#INF"
#define INF_STR_LEN 5
#define IND_STR "1#IND"
#define IND_STR_LEN 5

char *__cdecl strcpy(char *, const char *);
#pragma intrinsic(strcpy)
void _CALLTYPE5 __shl_12(_LDBL12 *ld12);
void _CALLTYPE5 __shr_12(_LDBL12 *ld12);
void _CALLTYPE5 __add_12(_LDBL12 *x, _LDBL12 *y);
void _CALLTYPE5 __multtenpow12(_LDBL12 *pld12, int pow, unsigned mult12);
void _CALLTYPE5 __ld12mul(_LDBL12 *px, _LDBL12 *py);

// Address: 0x00181841
// Status: matching
int __cdecl $I10_OUTPUT(_LDOUBLE ld, int ndigits, unsigned output_flags, FOS *fos) {
    u_short expn;
    u_long manhi, manlo;
    u_short sign;

    /* useful constants for the estimate of 1 + log10(x) */
    u_short const log2hi = 0x4d10;
    u_short const log2lo = 0x4d;
    u_short const log4hi = 0x9a;
    u_long const c = 0x134312f4;

    _LDBL12 ld12_one_tenth = {{0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xfb, 0x3f}};

    _LDBL12 ld12;
    _LDBL12 tmp12;
    u_short hh, ll;
    u_short mm;
    s_long r;
    s_short ir;
    int retval = 1;
    char round;
    char *p;
    int i;
    int ub_exp;
    int digcount;

    /* grab the components of the long double */
    expn = *U_EXP_LD(&ld);
    manhi = *UL_MANHI_LD(&ld);
    manlo = *UL_MANLO_LD(&ld);

    sign = expn & MSB_USHORT;
    expn &= 0x7fff;
    if (sign)
        fos->sign = '-';
    else
        fos->sign = ' ';

    if (expn == 0 && manhi == 0 && manlo == 0) {
        PUT_ZERO_FOS(fos);
        return 1;
    }

    if (expn == 0x7fff) {
        fos->exp = 1; /* positive exponent for proper output */

        if (_IS_MAN_SNAN(sign, manhi, manlo)) {
            STRCPY(fos->man, SNAN_STR);
            fos->ManLen = SNAN_STR_LEN;
            retval = 0;
        } else if (_IS_MAN_IND(sign, manhi, manlo)) {
            STRCPY(fos->man, IND_STR);
            fos->ManLen = IND_STR_LEN;
            retval = 0;
        } else if (_IS_MAN_INF(sign, manhi, manlo)) {
            STRCPY(fos->man, INF_STR);
            fos->ManLen = INF_STR_LEN;
            retval = 0;
        } else {
            STRCPY(fos->man, QNAN_STR);
            fos->ManLen = QNAN_STR_LEN;
            retval = 0;
        }
    } else {
        /* r is a low estimate of 1 + log10(x) as a 16.16 fixed point number */
        hh = expn >> 8;
        ll = expn & (u_short)0xff;
        mm = (u_short)(manhi >> 24);
        r = (s_long)log2hi * (s_long)expn + log2lo * hh + log4hi * mm - c;
        ir = (s_short)(r >> 16);

        /* convert _LDOUBLE to _LDBL12 */
        *U_EXP_12(&ld12) = expn;
        *UL_MANHI_12(&ld12) = manhi;
        *UL_MANLO_12(&ld12) = manlo;
        *U_XT_12(&ld12) = 0;

        /* multiply by 10^(-ir) */
        __multtenpow12(&ld12, -ir, 1);

        /* if ld12 >= 1.0 then divide by 10.0 */
        if (*U_EXP_12(&ld12) >= 0x3fff) {
            ir++;
            __ld12mul(&ld12, &ld12_one_tenth);
        }

        fos->exp = ir;

        if (output_flags & SO_FFORMAT) {
            /* 'f' format, add exponent to ndigits */
            ndigits += ir;
            if (ndigits <= 0) {
                PUT_ZERO_FOS(fos);
                return 1;
            }
        }

        if (ndigits > MAX_MAN_DIGITS)
            ndigits = MAX_MAN_DIGITS;

        ub_exp = *U_EXP_12(&ld12) - 0x3ffe; /* unbias exponent */
        *U_EXP_12(&ld12) = 0;

        /* Convert the mantissa to fixed point; the MSB of ld12 then
           generates the decimal digits. */
        for (i = 0; i < 8; i++)
            __shl_12(&ld12);
        if (ub_exp < 0) {
            int shift_count = (-ub_exp) & 0xff;
            for (; shift_count > 0; shift_count--)
                __shr_12(&ld12);
        }

        p = fos->man;
        for (digcount = ndigits + 1; digcount > 0; digcount--) {
            tmp12 = ld12;
            __shl_12(&ld12);
            __shl_12(&ld12);
            __add_12(&ld12, &tmp12);
            __shl_12(&ld12); /* ld12 *= 10 */

            /* The first decimal digit is now in the msbyte of the exponent. */
            *p++ = (char)(*UCHAR_12(&ld12, 11) + '0');
            *UCHAR_12(&ld12, 11) = 0;
        }

        round = *(--p);
        p--; /* last character of the string excluding the rounding digit */

        if (round >= '5') {
            /* look for a non-9 digit starting from the end of the string */
            for (; p >= fos->man && *p == '9'; p--) {
                *p = '0';
            }
            if (p < fos->man) {
                p++;
                fos->exp++;
            }
            (*p)++;
        } else {
            /* remove zeros */
            for (; p >= fos->man && *p == '0'; p--)
                ;
            if (p < fos->man) {
                PUT_ZERO_FOS(fos);
                return 1;
            }
        }

        fos->ManLen = (char)(p - fos->man + 1);
        fos->man[fos->ManLen] = '\0';
    }
    return retval;
}
