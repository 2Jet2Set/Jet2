// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* tolower. convert/tolower.c (_XBOX): the
   locale API paths are absent, so the case test is the ctype.h isupper macro. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define _UPPER 0x1
extern int __mb_cur_max;
extern unsigned short *_pctype;
int __cdecl _isctype(int, int);
#define isupper(_c) (__mb_cur_max > 1 ? _isctype(_c, _UPPER) : _pctype[_c] & _UPPER)
#define mklower(c) ((c) - 'A' + 'a')

// Not in the image: unused, dropped by /OPT:REF (in libcmt's tolower.obj).
int __cdecl _tolower(int c) {
    return mklower(c);
}

// Address: 0x00180578
// Status: matching
int __cdecl tolower(int c) {
    return isupper(c) ? mklower(c) : c;
}
