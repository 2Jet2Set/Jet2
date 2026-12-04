// CompileFlags: /O1giy /Ob2 /GF /Gy
/* Formatted output engine (_output), stdio/output.c, narrow build. */
/* Minimal CRT declarations used by the formatted-output engine. */
#include "fold_output.h"
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned short wchar_t;
typedef char *va_list;
#define _INTSIZEOF(n) ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_arg(ap, t) (*(t *)((ap += _INTSIZEOF(t)) - _INTSIZEOF(t)))
typedef int intptr_t;
#define NULL 0
#define INT_MAX 2147483647
#define MB_LEN_MAX 5
#define EOF (-1)
#define WEOF ((wchar_t)(0xFFFF))
#define _IOSTRG 0x0040
#define _LEADBYTE 0x8000
typedef struct _iobuf {
    char *_ptr;
    int _cnt;
    char *_base;
    int _flag;
    int _file;
    int _charbuf;
    int _bufsiz;
    char *_tmpfname;
} FILE;
typedef struct { double x; } DOUBLE;
typedef struct { unsigned char b[10]; } LONGDOUBLE;
extern int __mb_cur_max;
extern const unsigned short *_pctype;
#define MB_CUR_MAX __mb_cur_max
#define isleadbyte(_c) (_pctype[(unsigned char)(_c)] & _LEADBYTE)
unsigned int __cdecl strlen(const char *);
#pragma intrinsic(strlen)
int __cdecl wctomb(char *, wchar_t);
int __cdecl mbtowc(wchar_t *, const char *, unsigned int);
int __cdecl _flsbuf(int, FILE *);
int __cdecl _putwc_lk_fn(wchar_t, FILE *);
typedef void (*PFV)(void);
extern PFV _cfltcvt_tab[6];
typedef void (*PF0)(DOUBLE *, char *, int, int, int);
typedef void (*PF1)(char *);
typedef void (*PF3)(char *);
#define _cfltcvt(a, b, c, d, e) (*((PF0)_cfltcvt_tab[0]))(a, b, c, d, e)
#define _cropzeros(a) (*((PF1)_cfltcvt_tab[1]))(a)
#define _forcdecpt(a) (*((PF3)_cfltcvt_tab[3]))(a)
#define _putc_lk(_c, _stream) (--(_stream)->_cnt >= 0 ? 0xff & (*(_stream)->_ptr++ = (char)(_c)) : _flsbuf((_c), (_stream)))
#pragma data_seg(push)
// Layout: stand-in (the null strings are put in .rdata by a data_seg pragma around their definitions, only for where they are placed)
#pragma data_seg(".rdata")
// Address: 0x001E4474
char __nullstring[] = "(null)";
// Address: 0x001E447C
wchar_t __wnullstring[] = L"(null)";
#pragma data_seg(pop)

// Address: 0x001E4418
const char __lookuptable[] = {
    0x06, 0x00, 0x00, 0x06, 0x00, 0x01, 0x00, 0x00,
    0x10, 0x00, 0x03, 0x06, 0x00, 0x06, 0x02, 0x10,
    0x04, 0x45, 0x45, 0x45, 0x05, 0x05, 0x05, 0x05,
    0x05, 0x35, 0x30, 0x00, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x20, 0x28, 0x38, 0x50, 0x58, 0x07, 0x08,
    0x00, 0x37, 0x30, 0x30, 0x57, 0x50, 0x07, 0x00,
    0x00, 0x20, 0x20, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x08, 0x60,
    0x68, /* 'Z': counted-string extension */
    0x60, 0x60, 0x60, 0x60, 0x00,
    0x00, 0x70, 0x70, 0x78, 0x78, 0x78, 0x78, 0x08,
    0x07, 0x08, 0x00, 0x00, 0x07, 0x00, 0x08, 0x08,
    0x08, 0x00, 0x00, 0x08, 0x00, 0x08, 0x00,
    0x07, /* 'w': wide-character size modifier */
    0x08
};

#define _T(x) x
typedef char TCHAR;
typedef char _TCHAR;
#define LOCAL(x) static x __cdecl

#define LONG_IS_INT      1
#define SHORT_IS_INT     0
#define LONGDOUBLE_IS_DOUBLE 1
#define PTR_IS_INT       1
#define PTR_IS_LONG      1
#define PTR_IS_INT64     0

    #define get_long_arg(x) (long)get_int_arg(x)

    #define get_ptr_arg(x) (void *)(intptr_t)get_int_arg(x)

#define BUFFERSIZE    512

#define FL_SIGN       0x00001
#define FL_SIGNSP     0x00002
#define FL_LEFT       0x00004
#define FL_LEADZERO   0x00008
#define FL_LONG       0x00010
#define FL_SHORT      0x00020
#define FL_SIGNED     0x00040
#define FL_ALTERNATE  0x00080
#define FL_NEGATIVE   0x00100
#define FL_FORCEOCTAL 0x00200
#define FL_LONGDOUBLE 0x00400
#define FL_WIDECHAR   0x00800
#define FL_I64        0x08000

enum STATE {
    ST_NORMAL,
    ST_PERCENT,
    ST_FLAG,
    ST_WIDTH,
    ST_DOT,
    ST_PRECIS,
    ST_SIZE,
    ST_TYPE
};
#define NUMSTATES (ST_TYPE + 1)

enum CHARTYPE {
    CH_OTHER,
    CH_PERCENT,
    CH_DOT,
    CH_STAR,
    CH_ZERO,
    CH_DIGIT,
    CH_FLAG,
    CH_SIZE,
    CH_TYPE
};

#define find_char_class(c)      \
        ((c) < _T(' ') || (c) > _T('x') ? \
            CH_OTHER            \
            :               \
        __lookuptable[(c)-_T(' ')] & 0xF)

#define find_next_state(class, state)   \
        (__lookuptable[(class) * NUMSTATES + (state)] >> 4)

#define WRITE_CHAR(ch, pnw)         write_char(ch, stream, pnw)
#define WRITE_MULTI_CHAR(ch, num, pnw)  write_multi_char(ch, num, stream, pnw)
#define WRITE_STRING(s, len, pnw)   write_string(s, len, stream, pnw)
#define WRITE_WSTRING(s, len, pnw)  write_wstring(s, len, stream, pnw)

LOCAL(void) write_char(_TCHAR ch, FILE *f, int *pnumwritten);
LOCAL(void) write_multi_char(_TCHAR ch, int num, FILE *f, int *pnumwritten);
LOCAL(void) write_string(_TCHAR *string, int len, FILE *f, int *numwritten);
LOCAL(void) write_wstring(wchar_t *string, int len, FILE *f, int *numwritten);

static int __cdecl get_int_arg(va_list *pargptr);

static short __cdecl get_short_arg(va_list *pargptr);

static __int64 __cdecl get_int64_arg(va_list *pargptr);

// Address: 0x0017f494
// Status: matching
int __cdecl _output (
    FILE *stream,

    const _TCHAR *format,
    va_list argptr
    )
{
    int hexadd;
    TCHAR ch;
    int flags;
    enum STATE state;
    enum CHARTYPE chclass;
    int radix;
    int charsout;
    int fldwidth;
    int precision;
    TCHAR prefix[2];
    int prefixlen;
    int capexp;
    int no_output;
    union {
        char *sz;
        wchar_t *wz;
        } text;

    int textlen;
    union {
        char sz[BUFFERSIZE];
        } buffer;
    wchar_t wchar;
    int bufferiswide;

    textlen = 0;
    charsout = 0;
    state = ST_NORMAL;

    while ((ch = *format++) != _T('\0') && charsout >= 0) {
        chclass = find_char_class(ch);
        state = find_next_state(chclass, state);

        switch (state) {

        case ST_NORMAL:

        NORMAL_STATE:

            bufferiswide = 0;
            if (isleadbyte((int)(unsigned char)ch)) {
                WRITE_CHAR(ch, &charsout);
                ch = *format++;
            }
            WRITE_CHAR(ch, &charsout);
            break;

        case ST_PERCENT:

            prefixlen = fldwidth = no_output = capexp = 0;
            flags = 0;
            precision = -1;
            bufferiswide = 0;
            break;

        case ST_FLAG:

            switch (ch) {
            case _T('-'):
                flags |= FL_LEFT;
                break;
            case _T('+'):
                flags |= FL_SIGN;
                break;
            case _T(' '):
                flags |= FL_SIGNSP;
                break;
            case _T('#'):
                flags |= FL_ALTERNATE;
                break;
            case _T('0'):
                flags |= FL_LEADZERO;
                break;
            }
            break;

        case ST_WIDTH:

            if (ch == _T('*')) {

                fldwidth = get_int_arg(&argptr);
                if (fldwidth < 0) {

                    flags |= FL_LEFT;
                    fldwidth = -fldwidth;
                }
            }
            else {

                fldwidth = fldwidth * 10 + (ch - _T('0'));
            }
            break;

        case ST_DOT:

            precision = 0;
            break;

        case ST_PRECIS:

            if (ch == _T('*')) {

                precision = get_int_arg(&argptr);
                if (precision < 0)
                    precision = -1;
            }
            else {

                precision = precision * 10 + (ch - _T('0'));
            }
            break;

        case ST_SIZE:

            switch (ch) {
            case _T('l'):
                flags |= FL_LONG;
                break;

            case _T('I'):

                if ( (*format == _T('6')) && (*(format + 1) == _T('4')) )
                {
                    format += 2;
                    flags |= FL_I64;
                }
                else if ( (*format == _T('3')) && (*(format + 1) == _T('2')) )
                {
                    format += 2;
                    flags &= ~FL_I64;
                }
                else if ( (*format == _T('d')) ||
                          (*format == _T('i')) ||
                          (*format == _T('o')) ||
                          (*format == _T('u')) ||
                          (*format == _T('x')) ||
                          (*format == _T('X')) )
                {

                }
                else {
                    state = ST_NORMAL;
                    goto NORMAL_STATE;
                }
                break;

            case _T('h'):
                flags |= FL_SHORT;
                break;

            case _T('w'):
                flags |= FL_WIDECHAR;
                break;

            }
            break;

        case ST_TYPE:

            switch (ch) {

            case _T('C'):
                if (!(flags & (FL_SHORT|FL_LONG|FL_WIDECHAR)))
                    flags |= FL_WIDECHAR;

            case _T('c'): {

                if (flags & (FL_LONG|FL_WIDECHAR)) {
                    wchar = (wchar_t) get_short_arg(&argptr);

                    textlen = wctomb(buffer.sz, wchar);

                    if (textlen < 0)
                        no_output = 1;
                } else {

                    unsigned short temp;
                    temp = (unsigned short) get_int_arg(&argptr);
                    {
                        buffer.sz[0] = (char) temp;
                        textlen = 1;
                    }
                }
                text.sz = buffer.sz;
            }
            break;

            case _T('Z'): {

                struct _count_string {
                    short Length;
                    short MaximumLength;
                    char *Buffer;
                } *pstr;

                pstr = get_ptr_arg(&argptr);
                if (pstr == NULL || pstr->Buffer == NULL) {

                    text.sz = __nullstring;
                    textlen = (int)strlen(text.sz);
                } else {
                    if (flags & FL_WIDECHAR) {
                        text.wz = (wchar_t *)pstr->Buffer;
                        textlen = pstr->Length / (int)sizeof(wchar_t);
                        bufferiswide = 1;
                    } else {
                        bufferiswide = 0;
                        text.sz = pstr->Buffer;
                        textlen = pstr->Length;
                    }
                }
            }
            break;

            case _T('S'):
                if (!(flags & (FL_SHORT|FL_LONG|FL_WIDECHAR)))
                    flags |= FL_WIDECHAR;

            case _T('s'): {

                int i;
                char *p;
                wchar_t *pwch;

                i = (precision == -1) ? INT_MAX : precision;
                text.sz = get_ptr_arg(&argptr);

                if (flags & (FL_LONG|FL_WIDECHAR)) {
                    if (text.wz == NULL)
                        text.wz = __wnullstring;
                    bufferiswide = 1;
                    pwch = text.wz;
                    while ( i-- && *pwch )
                        ++pwch;
                    textlen = (int)(pwch - text.wz);

                } else {
                    if (text.sz == NULL)
                        text.sz = __nullstring;
                    p = text.sz;
                    while (i-- && *p)
                        ++p;
                    textlen = (int)(p - text.sz);
                }

            }
            break;

            case _T('n'): {

                void *p;

                p = get_ptr_arg(&argptr);

                if (flags & FL_SHORT)
                    *(short *)p = (short) charsout;
                else
                    *(int *)p = charsout;

                no_output = 1;
            }
            break;

            case _T('E'):
            case _T('G'):
                capexp = 1;
                ch += _T('a') - _T('A');

            case _T('e'):
            case _T('f'):
            case _T('g'): {

                flags |= FL_SIGNED;
                text.sz = buffer.sz;

                if (precision < 0)
                    precision = 6;
                else if (precision == 0 && ch == _T('g'))
                    precision = 1;

                {
                    DOUBLE tmp;
                    tmp=va_arg(argptr, DOUBLE);

                    _cfltcvt(&tmp,text.sz, (char)ch, precision, capexp);
                }

                if ((flags & FL_ALTERNATE) && precision == 0)
                    _forcdecpt(text.sz);

                if (ch == _T('g') && !(flags & FL_ALTERNATE))
                    _cropzeros(text.sz);

                if (*text.sz == '-') {
                    flags |= FL_NEGATIVE;
                    ++text.sz;
                }

                textlen = (int)strlen(text.sz);
            }
            break;

            case _T('d'):
            case _T('i'):

                flags |= FL_SIGNED;
                radix = 10;
                goto COMMON_INT;

            case _T('u'):
                radix = 10;
                goto COMMON_INT;

            case _T('p'):

                precision = 2 * sizeof(void *);

            case _T('X'):

                hexadd = _T('A') - _T('9') - 1;
                goto COMMON_HEX;

            case _T('x'):

                hexadd = _T('a') - _T('9') - 1;

            COMMON_HEX:
                radix = 16;
                if (flags & FL_ALTERNATE) {

                    prefix[0] = _T('0');
                    prefix[1] = (TCHAR)(_T('x') - _T('a') + _T('9') + 1 + hexadd);
                    prefixlen = 2;
                }
                goto COMMON_INT;

            case _T('o'):

                radix = 8;
                if (flags & FL_ALTERNATE) {

                    flags |= FL_FORCEOCTAL;
                }

            COMMON_INT: {

                unsigned __int64 number;
                int digit;
                __int64 l;

                if (flags & FL_I64)
                    l = get_int64_arg(&argptr);
                else

                if (flags & FL_SHORT) {
                    if (flags & FL_SIGNED)
                        l = (short) get_int_arg(&argptr);
                    else
                        l = (unsigned short) get_int_arg(&argptr);
                } else
                {
                    if (flags & FL_SIGNED)
                        l = get_int_arg(&argptr);
                    else
                        l = (unsigned int) get_int_arg(&argptr);
                }

                if ( (flags & FL_SIGNED) && l < 0) {
                    number = -l;
                    flags |= FL_NEGATIVE;
                } else {
                    number = l;
                }

                if ( (flags & FL_I64) == 0 ) {

                    number &= 0xffffffff;
                }

                if (precision < 0)
                    precision = 1;
                else
                    flags &= ~FL_LEADZERO;

                if (number == 0)
                    prefixlen = 0;

                text.sz = &buffer.sz[BUFFERSIZE-1];

                while (precision-- > 0 || number != 0) {
                    digit = (int)(number % radix) + '0';
                    number /= radix;
                    if (digit > '9') {

                        digit += hexadd;
                    }
                    *text.sz-- = (char)digit;
                }

                textlen = (int)((char *)&buffer.sz[BUFFERSIZE-1] - text.sz);
                ++text.sz;

                if ((flags & FL_FORCEOCTAL) && (text.sz[0] != '0' || textlen == 0)) {
                    *--text.sz = '0';
                    ++textlen;
                }
            }
            break;
            }

            if (!no_output) {
                int padding;

                if (flags & FL_SIGNED) {
                    if (flags & FL_NEGATIVE) {

                        prefix[0] = _T('-');
                        prefixlen = 1;
                    }
                    else if (flags & FL_SIGN) {

                        prefix[0] = _T('+');
                        prefixlen = 1;
                    }
                    else if (flags & FL_SIGNSP) {

                        prefix[0] = _T(' ');
                        prefixlen = 1;
                    }
                }

                padding = fldwidth - textlen - prefixlen;

                if (!(flags & (FL_LEFT | FL_LEADZERO))) {

                    WRITE_MULTI_CHAR(_T(' '), padding, &charsout);
                }

                WRITE_STRING(prefix, prefixlen, &charsout);

                if ((flags & FL_LEADZERO) && !(flags & FL_LEFT)) {

                    WRITE_MULTI_CHAR(_T('0'), padding, &charsout);
                }

                if (bufferiswide && (textlen > 0)) {
                    wchar_t *p;
                    int retval, count;
                    char buffer[MB_LEN_MAX+1];

                    p = text.wz;
                    count = textlen;
                    while (count--) {
                        retval = wctomb(buffer, *p++);
                        if (retval <= 0)
                            break;
                        WRITE_STRING(buffer, retval, &charsout);
                    }
                } else {
                    WRITE_STRING(text.sz, textlen, &charsout);
                }

                if (flags & FL_LEFT) {

                    WRITE_MULTI_CHAR(_T(' '), padding, &charsout);
                }

            }
            break;
        }
    }

    return charsout;
}

// Address: 0x0017f406
// Status: matching
LOCAL(void) write_char (
    _TCHAR ch,
    FILE *f,
    int *pnumwritten
    )
{
    if ( (f->_flag & _IOSTRG) && f->_base == NULL)
    {
        ++(*pnumwritten);
        return;
    }
    if (_putc_lk(ch, f) == EOF)
        *pnumwritten = -1;
    else
        ++(*pnumwritten);
}

// Address: 0x0017f439
// Status: matching
LOCAL(void) write_multi_char (
    _TCHAR ch,
    int num,
    FILE *f,
    int *pnumwritten
    )
{
    while (num-- > 0) {
        write_char(ch, f, pnumwritten);
        if (*pnumwritten == -1)
            break;
    }
}

// Address: 0x0017f45d
// Status: matching
LOCAL(void) write_string (
    _TCHAR *string,
    int len,
    FILE *f,
    int *pnumwritten
    )
{
    if ( (f->_flag & _IOSTRG) && f->_base == NULL)
    {
        (*pnumwritten) += len;
        return;
    }
    while (len-- > 0) {
        write_char(*string++, f, pnumwritten);
        if (*pnumwritten == -1)
            break;
    }
}

static int __cdecl get_int_arg (
    va_list *pargptr
    )
{
    return va_arg(*pargptr, int);
}

static __int64 __cdecl get_int64_arg (
    va_list *pargptr
    )
{
    return va_arg(*pargptr, __int64);
}


static short __cdecl get_short_arg (
    va_list *pargptr
    )
{
    return va_arg(*pargptr, short);
}
