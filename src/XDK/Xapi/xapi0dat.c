// CompileFlags: /O1giy /Gy
/* XAPI xapi0dat.c: CRT initializer tables and the _cinit/_rtinit drivers.
   xapi0dat.c.
   The 4134 build has no RIP on a failed initializer: _initterm_e ignores the
   return value. */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
#define NULL 0

typedef void (__cdecl *PVFV)(void);
typedef int (__cdecl *PIFV)(void);

#pragma data_seg(".CRT$XCA")
PVFV __xc_a[] = { NULL };

#pragma data_seg(".CRT$XCZ")
PVFV __xc_z[] = { NULL };

#pragma data_seg(".CRT$XIA")
PIFV __xi_a[] = { NULL };

#pragma data_seg(".CRT$XIZ")
PIFV __xi_z[] = { NULL };

#pragma data_seg(".CRT$RIA")
PIFV __xri_a[] = { NULL };

#pragma data_seg(".CRT$RIZ")
PIFV __xri_z[] = { NULL };

#pragma data_seg()

PVFV _FPinit;

#pragma comment(linker, "/merge:.CRT=.data")

static void _initterm(PVFV *a, PVFV *z)
{
	for(; a < z; ++a)
		if(*a != NULL && *a != (PVFV)-1)
			(**a)();
}

static void _initterm_e(PIFV *a, PIFV *z)
{
	for(; a < z; ++a) {
		if(*a != NULL && *a != (PIFV)-1)
			(**a)();
	}
}

// Address: 0x0014B4B5
// Status: matching
void _cinit(void)
{
	/* Init floating point */
	if(_FPinit)
		(*_FPinit)();

	/* Do the initializers */
	_initterm_e(__xi_a, __xi_z);

	/* Now do the constructors */
	_initterm(__xc_a, __xc_z);
}

// Address: 0x0014B50D
// Status: matching
void _rtinit(void)
{
	/* Do the CRT initializers */
	_initterm_e(__xri_a, __xri_z);
}
