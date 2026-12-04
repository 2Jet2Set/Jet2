// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _amsg_exit and the pointer it leaves through. startup/crt0.c; _amsg_exit is
   the only function of its object in the executable. The object's data is the pointer alone: the four zero bytes
   behind it are the padding ahead of dosmap's table, whose data is aligned to eight. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
void __cdecl _exit(int);
void __cdecl _FF_MSGBANNER(void);
void __cdecl _NMSG_WRITE(int);

// Address: 0x0022EFD8
void (__cdecl * _aexit_rtn)(int) = _exit;   /* RT message return procedure */

// Address: 0x0017f2d1
// Status: matching
void __cdecl _amsg_exit(int rterrnum) {
    _FF_MSGBANNER();
    _NMSG_WRITE(rterrnum);
    _aexit_rtn(255);
}
