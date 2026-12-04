// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* __dtold and _fltout2. fpw32/conv/cfout.c
   (multithread build). The decimal conversion $I10_OUTPUT is another object. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef short s_short;
typedef unsigned long u_long;
typedef struct {
    u_char ld[10];
} _LDOUBLE;
typedef struct {
    u_long lo;
    u_long hi;
} DOUBLE;
#define MAX_MAN_DIGITS 21
typedef struct _FloatOutStruct {
    short exp;
    char sign;
    char ManLen;
    char man[MAX_MAN_DIGITS + 1];
} FOS;
typedef struct _strflt {
    int sign;
    int decpt;
    int flag;
    char *mantissa;
} *STRFLT;

#define NDIGITS 17
#define MSB_ULONG ((u_long)0x80000000)
#define LD_BIAS 0x3fff
#define LD_MAXEXP 0x7fff
#define D_BIAS 0x3ff
#define D_MAXEXP 0x7ff
#define PTR_LD(p) ((unsigned char *)(p)->ld)
#define U_EXP_LD(p) ((u_short *)(PTR_LD(p) + 8))
#define UL_MANHI_LD(p) ((u_long *)(PTR_LD(p) + 4))
#define UL_MANLO_LD(p) ((u_long *)PTR_LD(p))
#define U_SHORT4_D(p) ((u_short *)(p) + 3)
#define UL_HI_D(p) ((u_long *)(p) + 1)
#define UL_LO_D(p) ((u_long *)(p))

void __cdecl __dtold(_LDOUBLE *pld, double *px);
int __cdecl $I10_OUTPUT(_LDOUBLE ld, int ndigits, unsigned output_flags, FOS *fos);
char *__cdecl strcpy(char *, const char *);
#pragma intrinsic(strcpy)

// Address: 0x001805fa
// Status: matching
void __cdecl __dtold(_LDOUBLE *pld, double *px) {
    u_short exp;
    u_short sign;
    u_long manhi, manlo;
    u_long msb = MSB_ULONG;
    u_short ldexp = 0;

    exp = (*U_SHORT4_D(px) & (u_short)0x7ff0) >> 4;
    sign = *U_SHORT4_D(px) & (u_short)0x8000;
    manhi = *UL_HI_D(px) & 0xfffff;
    manlo = *UL_LO_D(px);
    switch (exp) {
    case D_MAXEXP:
        ldexp = LD_MAXEXP;
        break;
    case 0:
        if (manhi == 0 && manlo == 0) {
            *UL_MANHI_LD(pld) = 0;
            *UL_MANLO_LD(pld) = 0;
            *U_EXP_LD(pld) = 0;
            return;
        }
        ldexp = (u_short)((s_short)exp - D_BIAS + LD_BIAS + 1);
        msb = 0;
        break;
    default:
        exp -= D_BIAS;
        ldexp = (u_short)((s_short)exp + LD_BIAS);
        break;
    }
    *UL_MANHI_LD(pld) = msb | manhi << 11 | manlo >> 21;
    *UL_MANLO_LD(pld) = manlo << 11;
    while ((*UL_MANHI_LD(pld) & MSB_ULONG) == 0) {
        *UL_MANHI_LD(pld) = *UL_MANHI_LD(pld) << 1 | (MSB_ULONG & *UL_MANLO_LD(pld) ? 1 : 0);
        (*UL_MANLO_LD(pld)) <<= 1;
        ldexp--;
    }
    *U_EXP_LD(pld) = sign | ldexp;
}

// Address: 0x001806b4
// Status: matching
STRFLT __cdecl _fltout2(DOUBLE x, STRFLT flt, char *resultstr) {
    _LDOUBLE ld;
    FOS autofos;

    __dtold(&ld, (double *)&x);
    flt->flag = $I10_OUTPUT(ld, NDIGITS, 0, &autofos);
    flt->sign = autofos.sign;
    flt->decpt = autofos.exp;
    strcpy(resultstr, autofos.man);
    flt->mantissa = resultstr;
    return flt;
}
