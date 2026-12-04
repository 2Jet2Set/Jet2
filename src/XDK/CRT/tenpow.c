// CompileFlags: /O1giy /Gy
/* Copyright (c) 1991-2001 Microsoft Corporation. All rights reserved.
   fpw32/conv/tenpow.c and fpw32/include/cv.h.
   Little-endian x86 accesses and size optimization reproduce this object. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef short s_short;
typedef unsigned int u_long;
typedef struct { u_char ld12[12]; } _LDBL12;
#define _CALLTYPE5 __cdecl
#define PTR_12(p) ((u_char *)(p))
#define U_EXP_12(p) ((u_short *)(PTR_12(p)+10))
#define UL_MANHI_12(p) ((u_long *)(PTR_12(p)+6))
#define UL_MANLO_12(p) ((u_long *)(PTR_12(p)+2))
#define U_XT_12(p) ((u_short *)PTR_12(p))
#define UL_LO_12(p) ((u_long *)PTR_12(p))
#define UL_MED_12(p) ((u_long *)(PTR_12(p)+4))
#define UL_HI_12(p) ((u_long *)(PTR_12(p)+8))
#define USHORT_12(p,i) ((u_short *)(PTR_12(p)+(i)))
#define ULONG_12(p,i) ((u_long *)(PTR_12(p)+(i)))
#define PUT_INF_12(p,sign) *UL_HI_12(p)=(sign)?0xffff8000:0x7fff8000; *UL_MED_12(p)=0; *UL_LO_12(p)=0;
#define PUT_ZERO_12(p) *UL_HI_12(p)=0; *UL_MED_12(p)=0; *UL_LO_12(p)=0;
#define ISZERO_12(p) ((*UL_HI_12(p)&0x7fffffff)==0 && *UL_MED_12(p)==0 && *UL_LO_12(p)==0)
#define LD_MAXEXP 0x7fff
#define LD_BIASM1 0x3ffe
#define MSB_ULONG ((u_long)0x80000000)
#define MSB_USHORT ((u_short)0x8000)
#define MAX_ULONG ((u_long)0xffffffff)
#define MAX_USHORT ((u_short)0xffff)
int __cdecl __addl(u_long, u_long, u_long *);
void __cdecl __shl_12(_LDBL12 *);
void __cdecl __shr_12(_LDBL12 *);
extern _LDBL12 _pow10pos[];
extern _LDBL12 _pow10neg[];

// Address: 0x0018258C
// Status: matching
void _CALLTYPE5 __ld12mul(_LDBL12 *px, _LDBL12 *py)
{
    u_short sign = 0;
    _LDBL12 tempman;
    int i;
    u_short expx, expy, expsum;
    int roffs,poffs,qoffs;
    int sticky = 0;

    *UL_LO_12(&tempman) = 0;
    *UL_MED_12(&tempman) = 0;
    *UL_HI_12(&tempman) = 0;

    expx = *U_EXP_12(px);
    expy = *U_EXP_12(py);

    sign = (expx ^ expy) & (u_short)0x8000;
    expx &= 0x7fff;
    expy &= 0x7fff;
    expsum = expx+expy;
    if (expx >= LD_MAXEXP
        || expy >= LD_MAXEXP
        || expsum > LD_MAXEXP+ LD_BIASM1){

        PUT_INF_12(px,sign);
        return;
    }
    if (expsum <= LD_BIASM1-63) {

        PUT_ZERO_12(px);
        return;
    }
    if (expx == 0) {

        expsum++;
        if (ISZERO_12(px)) {

            *U_EXP_12(px) = 0;
            return;
        }
    }
    if (expy == 0) {
        expsum++;
        if (ISZERO_12(py)) {
            PUT_ZERO_12(px);
            return;
        }
    }

    roffs = 0;
    for (i=0;i<5;i++) {
        int j;
        poffs = i<<1;
        qoffs = 8;
        for (j=5-i;j>0;j--) {
        u_long prod;
#if     defined(_M_MRX000) || defined(_M_ALPHA) || defined(_M_PPC) || defined(_M_IA64)

            u_long sum;
#endif
            int carry;
            u_short *p, *q;
            u_long *r;
            p = USHORT_12(px,poffs);
            q = USHORT_12(py,qoffs);
            r = ULONG_12(&tempman,roffs);
            prod = (u_long)*p * (u_long)*q;
#if     defined(_M_MRX000) || defined(_M_ALPHA) || defined(_M_PPC) || defined(_M_IA64)

            if (i&0x1){
                carry = __addl(*ALIGN(r), prod, &sum);
                *ALIGN(r) =  sum;
            }
            else
                carry = __addl(*r, prod, r);
#else
            carry = __addl(*r,prod,r);
#endif
            if (carry) {

                (*USHORT_12(&tempman,roffs+4))++;
            }
            poffs+=2;
            qoffs-=2;
        }
        roffs+=2;
    }

    expsum -= LD_BIASM1;

    while ((s_short)expsum > 0 &&
           ((*UL_HI_12(&tempman) & MSB_ULONG) == 0)) {
         __shl_12(&tempman);
         expsum--;
    }

    if ((s_short)expsum <= 0) {
        expsum--;
        while ((s_short)expsum < 0) {
            if (*U_XT_12(&tempman) & 0x1)
                sticky++;
            __shr_12(&tempman);
            expsum++;
        }
        if (sticky)
            *U_XT_12(&tempman) |= 0x1;
    }

    if (*U_XT_12(&tempman) > 0x8000 ||
         ((*UL_LO_12(&tempman) & 0x1ffff) == 0x18000)) {

        if (*UL_MANLO_12(&tempman) == MAX_ULONG) {
            *UL_MANLO_12(&tempman) = 0;
            if (*UL_MANHI_12(&tempman) == MAX_ULONG) {
                *UL_MANHI_12(&tempman) = 0;
                if (*U_EXP_12(&tempman) == MAX_USHORT) {

                    *U_EXP_12(&tempman) = MSB_USHORT;
                    expsum++;
                }
                else
                    (*U_EXP_12(&tempman))++;
            }
            else
                (*UL_MANHI_12(&tempman))++;
        }
        else
            (*UL_MANLO_12(&tempman))++;
    }

    if (expsum >= 0x7fff){
        PUT_INF_12(px, sign);
        return;
    }

    *U_XT_12(px) = *USHORT_12(&tempman,2);
    *UL_MANLO_12(px) = *UL_MED_12(&tempman);
    *UL_MANHI_12(px) = *UL_HI_12(&tempman);
    *U_EXP_12(px) = expsum | sign;
}

// The original cursor starts eight elements before the table and advances
// seven entries before adding each nonzero base-eight digit of the exponent.
// Address: 0x001827AE
// Status: matching
void _CALLTYPE5
__multtenpow12(_LDBL12 *pld12, int pow, unsigned mult12)
{
    _LDBL12 *pow_10p = _pow10pos-8;
    if (pow == 0)
        return;
    if (pow < 0) {
        pow = -pow;
        pow_10p = _pow10neg-8;
    }

    if (!mult12)
        *U_XT_12(pld12) = 0;

    while (pow) {
        int last3;
        _LDBL12 unround;
        _LDBL12 *py;

        pow_10p += 7;
        last3 = pow & 0x7;
        pow >>= 3;
        if (last3 == 0)
            continue;
        py = pow_10p + last3;

#ifdef _LDSUPPORT
        if (mult12) {
#endif

            if (*U_XT_12(py) >= 0x8000) {

                unround = *py;

                (*UL_MANLO_12(&unround))--;

                py = &unround;
            }
            __ld12mul(pld12,py);
#ifdef _LDSUPPORT
        }
        else {

            py = (_LDBL12 *)TEN_BYTE_PART(py);
            *(long double *)TEN_BYTE_PART(pld12) *=
                *(long double *)py;
        }
#endif
    }
}



