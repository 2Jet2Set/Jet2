// CompileFlags: /O1giy /Gy
/* Copyright (c) 1991-2001 Microsoft Corporation. All rights reserved.
   Floating-point utilities
   sdktools/crt/fpw32/tran/util.c and fpw32/include/trans.h.
   Little-endian x86 macros and size optimization reproduce the XBE. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define D_EXP(x) ((unsigned short *)&(x)+3)
#define D_HI(x) ((unsigned long *)&(x)+1)
#define D_LO(x) ((unsigned long *)&(x))
#define D_BIASM1 0x3fe
#define INTEXP(x) ((signed short)((*D_EXP(x) & 0x7ff0) >> 4) - D_BIASM1)
#define IS_D_INF(x) (*D_HI(x) == 0x7ff00000 && *D_LO(x) == 0)
#define IS_D_MINF(x) (*D_HI(x) == 0xfff00000 && *D_LO(x) == 0)
#define IS_D_QNAN(x) ((*D_EXP(x) & 0x7ff8) == 0x7ff8)
#define IS_D_SNAN(x) ((*D_EXP(x) & 0x7ff8) == 0x7ff0 && \
                     (*D_HI(x) << 13 || *D_LO(x)))
#define IS_D_DENORM(x) ((*D_EXP(x) & 0x7ff0) == 0 && \
                       (*D_HI(x) << 12 || *D_LO(x)))
#define T_PINF 1
#define T_NINF 2
#define T_QNAN 3
#define T_SNAN 4

// The original does not validate the requested exponent.
// Address: 0x0017EEE8
// Status: matching
double _set_exp(double x, int exp)
{
    double retval;
    int biased_exp;
    retval = x;
    biased_exp = exp + D_BIASM1;
    *D_EXP(retval) = (unsigned short)(*D_EXP(x) & 0x800f | (biased_exp << 4));
    return retval;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's util.obj).
int _get_exp(double x)
{
    signed short exp;
    exp = (signed short)((*D_EXP(x) & 0x7ff0) >> 4);
    exp -= D_BIASM1;
    return (int)exp;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's util.obj).
double _add_exp(double x, int exp)
{
    return _set_exp(x, INTEXP(x)+exp);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's util.obj).
// The original does not validate the requested biased exponent.
double _set_bexp(double x, int bexp)
{
    double retval;
    retval = x;
    *D_EXP(retval) = (unsigned short)(*D_EXP(x) & 0x800f | (bexp << 4));
    return retval;
}

// Address: 0x0017EF12
// Status: matching
int _sptype(double x)
{
    if (IS_D_INF(x))
        return T_PINF;
    if (IS_D_MINF(x))
        return T_NINF;
    if (IS_D_QNAN(x))
        return T_QNAN;
    if (IS_D_SNAN(x))
        return T_SNAN;
    return 0;
}

// Address: 0x0017EF6D
// Status: matching
double _decomp(double x, int *pexp)
{
    int exp;
    double man;
    if (x == 0) {
        man = 0;
        exp = 0;
    } else if (IS_D_DENORM(x)) {
        int neg;
        exp = 1-D_BIASM1;
        neg = x < 0.0;
        while ((*D_EXP(x) & 0x0010) == 0) {
            (*D_HI(x)) <<= 1;
            if (*D_LO(x) & 0x80000000)
                (*D_HI(x)) |= 0x1;
            (*D_LO(x)) <<= 1;
            exp--;
        }
        (*D_EXP(x)) &= 0xffef;
        if (neg)
            (*D_EXP(x)) |= 0x8000;
        man = _set_exp(x, 0);
    } else {
        man = _set_exp(x, 0);
        exp = INTEXP(x);
    }
    *pexp = exp;
    return man;
}

typedef union {
    long lng[2];
    double dbl;
} _dbl;

#define SET_DBL(msw, lsw) lsw, msw
#define D_IND_HI 0xfff80000
#define D_IND_LO 0x0

// Address: 0x0022EE68
_dbl _d_inf = {SET_DBL (0x7ff00000, 0x0) };       //positive infinity
// Address: 0x0022EE70
_dbl _d_ind = {SET_DBL (D_IND_HI, D_IND_LO)};     //real indefinite
// Address: 0x0022EE78
_dbl _d_max = {SET_DBL (0x7fefffff, 0xffffffff)}; //max double
// Address: 0x0022EE80
_dbl _d_min = {SET_DBL (0x00100000, 0x00000000)}; //min normalized double
// Address: 0x0022EE88
_dbl _d_mzero = {SET_DBL (0x80000000, 0x00000000)}; //negative zero
