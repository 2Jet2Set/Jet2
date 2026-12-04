// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _gcvt. convert/gcvt.c (multithread
   build: _fltout2 with caller-supplied buffers). */
#include "fold_gcvt.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef struct _strflt {
    int sign;
    int decpt;
    int flag;
    char *mantissa;
} *STRFLT;
typedef struct {
    unsigned long lo;
    unsigned long hi;
} DOUBLE;
extern char __decimal_point[2];
STRFLT __cdecl _fltout2(DOUBLE value, STRFLT flt, char *resultstr);
char *__cdecl _cftoe(double *pvalue, char *buf, int ndec, int caps);
char *__cdecl _cftof(double *pvalue, char *buf, int ndec);

// Address: 0x0017d561
// Status: matching
char *__cdecl _gcvt(double value, int ndec, char *buf) {
    struct _strflt strfltstruct;
    char resultstring[21];
    STRFLT string;
    int magnitude;
    char *rc;
    char *str;
    char *stop;
    DOUBLE *pdvalue = (DOUBLE *)&value;

    string = _fltout2(*pdvalue, &strfltstruct, resultstring);
    magnitude = string->decpt - 1;
    if (magnitude < -1 || magnitude > ndec - 1)
        rc = str = _cftoe(&value, buf, ndec - 1, 0);
    else
        rc = str = _cftof(&value, buf, ndec - string->decpt);
    while (*str && *str != *__decimal_point)
        str++;
    if (*str++) {
        while (*str && *str != 'e')
            str++;
        stop = str--;
        while (*str == '0')
            str--;
        while (*++str = *stop++)
            ;
    }
    return (rc);
}
