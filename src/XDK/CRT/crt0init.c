/* The ends of the pre-terminator and terminator tables. startup/crt0init.c; the
   Xbox build leaves the initializer and constructor tables to xapi0dat.c. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define NULL 0

typedef void (__cdecl *_PVFV)(void);

#pragma data_seg(".CRT$XPA")
_PVFV __xp_a[] = { NULL };


#pragma data_seg(".CRT$XPZ")
_PVFV __xp_z[] = { NULL };


#pragma data_seg(".CRT$XTA")
_PVFV __xt_a[] = { NULL };


#pragma data_seg(".CRT$XTZ")
_PVFV __xt_z[] = { NULL };

#pragma data_seg()  /* reset */
