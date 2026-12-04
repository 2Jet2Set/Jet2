// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _ismbcspace. mbstring/ismbspc.c (_XBOX):
   no multibyte code page path, a character above 0xFF is never a space. isspace is
   the ctype.h macro. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define _SPACE 0x8
extern int __mb_cur_max;
extern unsigned short *_pctype;
int __cdecl _isctype(int, int);
#define isspace(_c) (__mb_cur_max > 1 ? _isctype(_c, _SPACE) : _pctype[_c] & _SPACE)

// Address: 0x0017f0b7
// Status: matching
int __cdecl _ismbcspace(unsigned int c) {
    if (c > 0x00FF)
        return 0;
    return isspace(c);
}
