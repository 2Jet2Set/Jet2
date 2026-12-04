// CompileFlags: /O1giy /Gy
/* Copyright (c) 1991-2001 Microsoft Corporation. All rights reserved.
   Decimal mantissa conversion, mantold.c
   and include/cv.h. Size optimization reproduces the pinned library object. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_long;
typedef struct { u_char ld12[12]; } _LDBL12;
#define _CALLTYPE5 __cdecl
#define PTR_12(p) ((u_char *)(p))
#define UL_LO_12(p) ((u_long *)PTR_12(p))
#define UL_MED_12(p) ((u_long *)(PTR_12(p)+4))
#define UL_HI_12(p) ((u_long *)(PTR_12(p)+8))
#define U_EXP_12(p) ((u_short *)(PTR_12(p)+10))
#define MSB_ULONG ((u_long)0x80000000)
#define LD_BIASM1 0x3ffe
// Address: 0x00181ab8
// Status: matching
int _CALLTYPE5 __addl(u_long x, u_long y, u_long *sum)
{
    u_long r;
    int carry=0;
    r = x+y;
    if (r < x || r < y)
    carry++;
    *sum = r;
    return carry;
}

// Address: 0x00181ad9
// Status: matching
void _CALLTYPE5 __add_12(_LDBL12 *x, _LDBL12 *y)
{
    int c0,c1,c2;
    c0 = __addl(*UL_LO_12(x),*UL_LO_12(y),UL_LO_12(x));
    if (c0) {
    c1 = __addl(*UL_MED_12(x),(u_long)1,UL_MED_12(x));
    if (c1) {
        (*UL_HI_12(x))++;
    }
    }
    c2 = __addl(*UL_MED_12(x),*UL_MED_12(y),UL_MED_12(x));
    if (c2) {
    (*UL_HI_12(x))++;
    }

    (void) __addl(*UL_HI_12(x),*UL_HI_12(y),UL_HI_12(x));
}

// Address: 0x00181b37
// Status: matching
void _CALLTYPE5 __shl_12(_LDBL12 *p)
{
    u_long c0,c1;

    c0 = *UL_LO_12(p) & MSB_ULONG ? 1: 0;
    c1 = *UL_MED_12(p) & MSB_ULONG ? 1: 0;
    *UL_LO_12(p) <<= 1;
    *UL_MED_12(p) = *UL_MED_12(p)<<1 | c0;
    *UL_HI_12(p) = *UL_HI_12(p)<<1 | c1;
}

// Address: 0x00181b65
// Status: matching
void _CALLTYPE5 __shr_12(_LDBL12 *p)
{
    u_long c2,c1;
    c2 = *UL_HI_12(p) & 0x1 ? MSB_ULONG: 0;
    c1 = *UL_MED_12(p) & 0x1 ? MSB_ULONG: 0;
    *UL_HI_12(p) >>= 1;
    *UL_MED_12(p) = *UL_MED_12(p)>>1 | c2;
    *UL_LO_12(p) = *UL_LO_12(p)>>1 | c1;
}

// Normalize a nonzero decimal mantissa. As in the original, an all-zero input
// never exits the word-normalization loop; callers must handle zero separately.
// Address: 0x00181b92
// Status: matching
void _CALLTYPE5 __mtold12(char *manptr,
             unsigned manlen,
             _LDBL12 *ld12)
{
    _LDBL12 tmp;
    u_short expn = LD_BIASM1+80;

    *UL_LO_12(ld12) = 0;
    *UL_MED_12(ld12) = 0;
    *UL_HI_12(ld12) = 0;
    for (;manlen>0;manlen--,manptr++){
    tmp = *ld12;
    __shl_12(ld12);
    __shl_12(ld12);
    __add_12(ld12,&tmp);
    __shl_12(ld12);
    *UL_LO_12(&tmp) = (u_long)*manptr;
    *UL_MED_12(&tmp) = 0;
    *UL_HI_12(&tmp) = 0;
    __add_12(ld12,&tmp);
    }

    while (*UL_HI_12(ld12) == 0) {
    *UL_HI_12(ld12) = *UL_MED_12(ld12) >> 16;
    *UL_MED_12(ld12) = *UL_MED_12(ld12) << 16 | *UL_LO_12(ld12) >> 16;
    (*UL_LO_12(ld12)) <<= 16;
    expn -= 16;
    }
    while ((*UL_HI_12(ld12) & 0x8000) == 0) {
    __shl_12(ld12);
    expn--;
    }
    *U_EXP_12(ld12) = expn;
}
