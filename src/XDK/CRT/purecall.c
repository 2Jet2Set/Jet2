// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _purecall. misc/purecall.c: the
   handler a pure virtual call reaches; it ends the program with the pure
   virtual function call runtime error. */
#define _RT_PUREVIRT 25
void __cdecl _amsg_exit(int);

// Address: 0x0017cac0
// Status: matching
void __cdecl _purecall(void) {
    _amsg_exit(_RT_PUREVIRT);
}
