// CompileFlags: /O1giy /Ob0 /GF /GX /Gy
/* Copyright (c) 1993-2001 Microsoft Corporation. All rights reserved.
   Pointer validation for the C++ exception-handling data structures, checked against the
   4134 XBE (the dprintf diagnostics are debug-only). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
extern "C" int __stdcall IsBadReadPtr(const void *, unsigned);
extern "C" int __stdcall IsBadWritePtr(void *, unsigned);
extern "C" int __stdcall IsBadCodePtr(int (__stdcall *)());

// Address: 0x00180cec
// Status: matching
int __cdecl _ValidateRead(const void *data, unsigned size) {
    int bValid = 1;
    if (IsBadReadPtr(data, size)) bValid = 0;
    return bValid;
}

// Address: 0x00180d07
// Status: matching
int __cdecl _ValidateWrite(void *data, unsigned size) {
    int bValid = 1;
    if (IsBadWritePtr(data, size)) bValid = 0;
    return bValid;
}

// Address: 0x00180d22
// Status: matching
extern "C" int __cdecl _ValidateExecute(int (__stdcall *pfn)()) {
    int bValid = 1;
    if (IsBadCodePtr(pfn)) bValid = 0;
    return bValid;
}
