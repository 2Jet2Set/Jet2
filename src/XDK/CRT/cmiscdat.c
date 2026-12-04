/* The floating point conversion table. misc/cmiscdat.c: six copies of _fptrap,
   which _cfltcvt_init of fpinit.c replaces with the converters when floating point is linked in. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef void (*PFV)(void);
void __cdecl _fptrap(void);

// Address: 0x0022ED54
PFV _cfltcvt_tab[6] = {
	_fptrap, _fptrap, _fptrap, _fptrap, _fptrap, _fptrap
};
