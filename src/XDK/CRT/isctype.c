// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _isctype. convert/isctype.c (_XBOX
   build, _MT undefined): characters outside -1..255 are never of a class,
   as no GetStringType path exists on this platform. */
extern unsigned short *_pctype;

// Not in the image: unused, dropped by /OPT:REF (in libcmt's isctype.obj).
int __cdecl _chvalidator(int c, int mask) {
    return _pctype[c] & mask;
}

// Address: 0x0017fc64
// Status: matching
int __cdecl _isctype(int c, int mask) {
    if (((unsigned)(c + 1)) <= 256)
        return _pctype[c] & mask;
    return 0;
}
