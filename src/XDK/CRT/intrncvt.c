// CompileFlags: /O1giy /Gy
/* Copyright (c) 1992-2001 Microsoft Corporation. All rights reserved.
   fpw32/conv/intrncvt.c and include/cv.h; verified against the 4134 XBE. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_long;
typedef struct { u_char ld12[12]; } _LDBL12;
typedef struct { float f; } FLOAT;
#pragma pack(4)
typedef struct { u_char ld[10]; } _LDOUBLE;
#pragma pack()
typedef struct { double x; } DOUBLE;
typedef enum { INTRNCVT_OK, INTRNCVT_OVERFLOW, INTRNCVT_UNDERFLOW } INTRNCVT_STATUS;
typedef u_long *intrnman;
typedef struct { int max_exp, min_exp, precision, exp_width, format_width, bias; } FpFormatDescriptor;
#define INTRNMAN_LEN 3
/* The original three-word clear helper is inlined at its call sites. */
// Layout: stand-in (a made-up macro standing for the calls of _FillZeroMan)
#define FILL_ZERO_MAN(man) do { \
    int i; \
    for (i = 0; i < INTRNMAN_LEN; i++) (man)[i] = 0; \
} while (0)
#define MAX_ULONG ((u_long)0xffffffff)
#define PTR_12(p) ((u_char *)(p))
#define U_EXP_12(p) ((u_short *)(PTR_12(p)+10))
#define UL_MANHI_12(p) ((u_long *)(PTR_12(p)+6))
#define UL_MANLO_12(p) ((u_long *)(PTR_12(p)+2))
#define MSB_ULONG ((u_long)0x80000000)
#define PTR_LD(x) ((u_char *)(&(x)->ld))
#define U_EXP_LD(p) ((u_short *)(PTR_LD(p)+8))
#define UL_MANHI_LD(p) ((u_long *)(PTR_LD(p)+4))
#define UL_MANLO_LD(p) ((u_long *)PTR_LD(p))
#define U_XT_12(p) ((u_short *)PTR_12(p))
#define UL_HI_D(p) ((u_long *)(p)+1)
#define UL_LO_D(p) ((u_long *)(p))
extern int __cdecl __addl(u_long, u_long, u_long *);
extern unsigned __cdecl __strgtold12(_LDBL12 *, const char **, const char *, int, int, int, int);
// Address: 0x0022F164
static FpFormatDescriptor DoubleFormat = {1024, -1023, 53, 11, 64, 1023};
// Address: 0x0022F17C
static FpFormatDescriptor FloatFormat = {128, -127, 24, 8, 32, 127};

/* Check whether every bit after the specified round bit is zero. */
// Address: 0x0018077e
// Status: matching
int _ZeroTail (intrnman man, int nbit)
{
    int nl = nbit / 32;
    int nb = 31 - nbit % 32;

    u_long bitmask = ~(MAX_ULONG << nb);

    if (man[nl] & bitmask)
        return 0;

    nl++;

    for (;nl < INTRNMAN_LEN; nl++)
        if (man[nl])
            return 0;

    return 1;
}

/* Increment the retained part of the high-word-first mantissa, propagating carry. */
// Address: 0x001807b0
// Status: matching
int _IncMan (intrnman man, int nbit)
{
    int nl = nbit / 32;
    int nb = 31 - nbit % 32;

    u_long one = (u_long) 1 << nb;
    int carry;

    carry = __addl(man[nl], one, &man[nl]);

    nl--;

    for (; nl >= 0 && carry; nl--) {
        carry = (u_long) __addl(man[nl], (u_long) 1, &man[nl]);
    }

    return carry;
}

/* Round at the requested precision and clear lower bits. The original leaves
   exact halfway values rounded toward zero, regardless of the retained bit. */
// Address: 0x001807fd
// Status: matching
int _RoundMan (intrnman man, int precision)
{
    int i,rndbit,nl,nb;
    u_long rndmask;
    int nbit;
    int retval = 0;

    nbit = precision - 1;

    rndbit = nbit+1;

    nl = rndbit / 32;
    nb = 31 - rndbit % 32;

    rndmask = (u_long)1 << nb;

    if ((man[nl] & rndmask) &&
         !_ZeroTail(man, rndbit)) {
        retval = _IncMan(man, nbit);
    }

    man[nl] &= MAX_ULONG << nb;
    for(i=nl+1; i<INTRNMAN_LEN; i++) {
        man[i] = (u_long)0;
    }

    return retval;
}

/* Copy the three high-word-first mantissa words. */
// Address: 0x0018086f
// Status: matching
void _CopyMan (intrnman dest, intrnman src)
{
    u_long *p, *q;
    int i;

    p = src;
    q = dest;

    for (i=0; i < INTRNMAN_LEN; i++) {
        *q++ = *p++;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's intrncvt.obj). The
// callers above use the FILL_ZERO_MAN loop inline.
void _FillZeroMan(intrnman man)
{
    int i;
    for (i=0; i < INTRNMAN_LEN; i++)
        man[i] = (u_long)0;
}

/* Return whether all three mantissa words are zero. */
// Address: 0x0018088a
// Status: matching
int _IsZeroMan(intrnman man)
{
    int i;
    for (i=0; i < INTRNMAN_LEN; i++)
        if (man[i])
            return 0;

    return 1;
}

/* Shift the three-word mantissa right. The original uses a volatile carry
   temporary to preserve its compiler workaround. */
// Address: 0x001808a3
// Status: matching
void _ShrMan (intrnman man, int n)
{
    int i, n1, n2, mask;
    int carry_from_left;

    volatile int carry_to_right;

    n1 = n / 32;
    n2 = n % 32;

    mask = ~(MAX_ULONG << n2);

    carry_from_left = 0;
    for (i=0; i<INTRNMAN_LEN; i++) {
        carry_to_right = man[i] & mask;

        man[i] >>= n2;

        man[i] |= carry_from_left;

        carry_from_left = carry_to_right << (32 - n2);
    }

    for (i=INTRNMAN_LEN-1; i>=0; i--) {
        if (i >= n1) {
            man[i] = man[i-n1];
        }
        else {
            man[i] = 0;
        }
    }
}

/* Convert an extended mantissa to the requested IEEE format, handling
   underflow, denormals and overflow. Input extended denormals are flushed to zero. */
// Address: 0x0018091e
// Status: matching
INTRNCVT_STATUS _ld12cvt(_LDBL12 *pld12, void *d, FpFormatDescriptor *format)
{
    u_long man[INTRNMAN_LEN];
    u_long saved_man[INTRNMAN_LEN];
    u_long msw;
    unsigned int bexp;
    int exp_shift;
    int exponent, sign;
    INTRNCVT_STATUS retval;

    exponent = (*U_EXP_12(pld12) & 0x7fff) - 0x3fff;
    sign = *U_EXP_12(pld12) & 0x8000;

    man[0] = *UL_MANHI_12(pld12);
    man[1] = *UL_MANLO_12(pld12);
    man[2] = *U_XT_12(pld12) << 16;

    if (exponent == 0 - 0x3fff) {
        bexp = 0;

        if (_IsZeroMan(man)) {
            retval = INTRNCVT_OK;
        }
        else {
            FILL_ZERO_MAN(man);

            retval = INTRNCVT_UNDERFLOW;
        }
    }
    else {
        _CopyMan(saved_man, man);

        if (_RoundMan(man, format->precision)) {
            exponent ++;
        }

        if (exponent < format->min_exp - format->precision ) {
            FILL_ZERO_MAN(man);
            bexp = 0;
            retval = INTRNCVT_UNDERFLOW;
        }

        else if (exponent <= format->min_exp) {
            int shift = format->min_exp - exponent;

            _CopyMan(man,saved_man);

            _ShrMan(man, shift);
            _RoundMan(man, format->precision);

            _ShrMan(man, format->exp_width + 1);

            bexp = 0;
            retval = INTRNCVT_UNDERFLOW;
        }

        else if (exponent >= format->max_exp) {
            FILL_ZERO_MAN(man);
            man[0] |= (1 << 31);

            _ShrMan(man, (format->exp_width + 1) - 1);

            bexp = format->max_exp + format->bias;

            retval = INTRNCVT_OVERFLOW;
        }

        else {
            bexp = exponent + format->bias;

            man[0] &= (~( 1 << 31));

            _ShrMan(man, (format->exp_width + 1) - 1);

            retval = INTRNCVT_OK;
        }
    }

    exp_shift = 32 - (format->exp_width + 1);
    msw =  man[0] |
           (bexp << exp_shift) |
           (sign ? 1<<31 : 0);

    if (format->format_width == 64) {
        *UL_HI_D(d) = msw;
        *UL_LO_D(d) = man[1];
    }

    else if (format->format_width == 32) {
        *(u_long *)d = msw;
    }

    return retval;
}

/* Convert an extended value to IEEE double. */
// Address: 0x00180a76
// Status: matching
INTRNCVT_STATUS _ld12tod(_LDBL12 *pld12, DOUBLE *d)
{
    return _ld12cvt(pld12, d, &DoubleFormat);
}

/* Convert an extended value to IEEE single precision. */
// Address: 0x00180a8c
// Status: matching
INTRNCVT_STATUS _ld12tof(_LDBL12 *pld12, FLOAT *f)
{
    return _ld12cvt(pld12, f, &FloatFormat);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's intrncvt.obj).
INTRNCVT_STATUS _ld12told(_LDBL12 *pld12, _LDOUBLE *pld)
{
    /* The _LDBL12 format is identical to the long double and has 2 extra
       bytes of mantissa. */
    u_short exp, sign;
    u_long man[INTRNMAN_LEN];
    INTRNCVT_STATUS retval = 0;

    exp = *U_EXP_12(pld12) & (u_short)0x7fff;
    sign = *U_EXP_12(pld12) & (u_short)0x8000;

    man[0] = *UL_MANHI_12(pld12);
    man[1] = *UL_MANLO_12(pld12);
    man[2] = *U_XT_12(pld12) << 16;

    if (_RoundMan(man, 64)) {
        /* The MSB of the mantissa is explicit and should be 1; since we had
           a carry, the mantissa is now 0. */
        man[0] = MSB_ULONG;
        exp ++;
    }

    if (exp == 0x7fff)
        retval = INTRNCVT_OVERFLOW;

    *UL_MANHI_LD(pld) = man[0];
    *UL_MANLO_LD(pld) = man[1];
    *U_EXP_LD(pld) = sign | exp;

    return retval;
}

/* Parse a decimal string and convert the resulting extended value to double. */
// Address: 0x00180aa2
// Status: matching
void _atodbl(DOUBLE *d, char *str)
{
    const char *EndPtr;
    _LDBL12 ld12;

    __strgtold12(&ld12, &EndPtr, str, 0, 0, 0, 0 );
    _ld12tod(&ld12, d);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's intrncvt.obj).
void _atoldbl(_LDOUBLE *ld, char *str)
{
    const char *EndPtr;
    _LDBL12 ld12;

    __strgtold12(&ld12, &EndPtr, str, 1, 0, 0, 0 );
    _ld12told(&ld12, ld);
}

/* Parse a decimal string and convert the resulting extended value to float. */
// Address: 0x00180acf
// Status: matching
void _atoflt(FLOAT *f, char *str)
{
    const char *EndPtr;
    _LDBL12 ld12;

    __strgtold12(&ld12, &EndPtr, str, 0, 0, 0, 0 );
    _ld12tof(&ld12, f);
}

