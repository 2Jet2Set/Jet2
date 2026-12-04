// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* strtoxl and strtoul. convert/strtol.c
   (_XBOX, so no locale handling: the ctype tests are the plain table macros). strtol
   itself is unused in this program (dropped by /OPT:REF). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
#define ULONG_MAX 0xffffffffUL
#define LONG_MAX 2147483647L
#define LONG_MIN (-2147483647L - 1)
#define ERANGE 34
#define _UPPER 0x1
#define _LOWER 0x2
#define _DIGIT 0x4
#define _SPACE 0x8
#define _ALPHA 0x100
#define FL_UNSIGNED 1
#define FL_NEG 2
#define FL_OVERFLOW 4
#define FL_READDIGIT 8
extern int __mb_cur_max;
extern unsigned short *_pctype;
int __cdecl _isctype(int, int);
int *__cdecl _errno(void);
#define errno (*_errno())
#define isspace(_c) (__mb_cur_max > 1 ? _isctype(_c, _SPACE) : _pctype[_c] & _SPACE)
#define __ascii_isdigit(_c) (_pctype[_c] & _DIGIT)
#define __ascii_isalpha(_c) (_pctype[_c] & (_UPPER | _LOWER | _ALPHA))
#define __ascii_toupper(_c) (((_c) >= 'a' && (_c) <= 'z') ? ((_c) - ('a' - 'A')) : (_c))

// Address: 0x0017cca8
// Status: matching
static unsigned long __cdecl strtoxl(const char *nptr, const char **endptr, int ibase, int flags) {
    const char *p;
    char c;
    unsigned long number;
    unsigned digval;
    unsigned long maxval;

    p = nptr;
    number = 0;
    c = *p++;
    while (isspace((int)(unsigned char)c))
        c = *p++;
    if (c == '-') {
        flags |= FL_NEG;
        c = *p++;
    } else if (c == '+')
        c = *p++;
    if (ibase < 0 || ibase == 1 || ibase > 36) {
        if (endptr)
            *endptr = nptr;
        return 0L;
    } else if (ibase == 0) {
        if (c != '0')
            ibase = 10;
        else if (*p == 'x' || *p == 'X')
            ibase = 16;
        else
            ibase = 8;
    }
    if (ibase == 16) {
        if (c == '0' && (*p == 'x' || *p == 'X')) {
            ++p;
            c = *p++;
        }
    }
    maxval = ULONG_MAX / ibase;
    for (;;) {
        if (__ascii_isdigit((int)(unsigned char)c))
            digval = c - '0';
        else if (__ascii_isalpha((int)(unsigned char)c))
            digval = __ascii_toupper(c) - 'A' + 10;
        else
            break;
        if (digval >= (unsigned)ibase)
            break;
        flags |= FL_READDIGIT;
        if (number < maxval || (number == maxval && (unsigned long)digval <= ULONG_MAX % ibase)) {
            number = number * ibase + digval;
        } else {
            flags |= FL_OVERFLOW;
        }
        c = *p++;
    }
    --p;
    if (!(flags & FL_READDIGIT)) {
        if (endptr)
            p = nptr;
        number = 0L;
    } else if ((flags & FL_OVERFLOW) || (!(flags & FL_UNSIGNED) && (((flags & FL_NEG) && (number > -LONG_MIN)) || (!(flags & FL_NEG) && (number > LONG_MAX))))) {
        errno = ERANGE;
        if (flags & FL_UNSIGNED)
            number = ULONG_MAX;
        else if (flags & FL_NEG)
            number = (unsigned long)(-LONG_MIN);
        else
            number = LONG_MAX;
    }
    if (endptr != NULL)
        *endptr = p;
    if (flags & FL_NEG)
        number = (unsigned long)(-(long)number);
    return number;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's strtol.obj).
long __cdecl strtol(const char *nptr, char **endptr, int ibase) {
    return (long)strtoxl(nptr, (const char **)endptr, ibase, 0);
}

// Address: 0x0017ce51
// Status: matching
unsigned long __cdecl strtoul(const char *nptr, char **endptr, int ibase) {
    return strtoxl(nptr, (const char **)endptr, ibase, FL_UNSIGNED);
}
