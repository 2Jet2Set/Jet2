// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _fptrap. Reached through the floating point conversion table of cmiscdat.c when
   the program has no floating point support linked in. */
#define _RT_FLOAT 2
void __cdecl _amsg_exit(int);

// Address: 0x00180b7b
// Status: matching
void __cdecl _fptrap(void) {
    _amsg_exit(_RT_FLOAT);
}
