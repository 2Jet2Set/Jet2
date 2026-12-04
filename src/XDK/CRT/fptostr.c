// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _fptostr. convert/_fptostr.c: turns the
   digit string of a STRFLT into a buffer of the requested digit count with
   rounding. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
typedef struct _strflt {
    int sign;
    int decpt;
    int flag;
    char *mantissa;
} *STRFLT;
void *__cdecl memmove(void *, const void *, size_t);
size_t __cdecl strlen(const char *);

// Address: 0x00180afc
// Status: matching
void __cdecl _fptostr(char *buf, int digits, STRFLT pflt) {
    char *pbuf = buf;
    char *mantissa = pflt->mantissa;

    /* The first digit is '0' and takes the carry of a rounding overflow. */
    *pbuf++ = '0';

    while (digits > 0) {
        *pbuf++ = (*mantissa) ? *mantissa++ : (char)'0';
        digits--;
    }
    *pbuf = '\0';

    /* Round only if the rounding digit is part of the output. */
    if (digits >= 0 && *mantissa >= '5') {
        pbuf--;
        while (*pbuf == '9')
            *pbuf-- = '0';
        *pbuf += 1;
    }

    if (*buf == '1') {
        /* Rounding overflowed into the leading digit. */
        pflt->decpt++;
    } else {
        /* Drop the unused overflow digit. */
        memmove(buf, buf + 1, strlen(buf + 1) + 1);
    }
}
