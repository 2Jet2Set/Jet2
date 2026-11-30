// CompileFlags: /O1giy /Gz /Gy
/* XAPI perfctr.c: performance counter (rdtsc) and its fixed frequency.
   perfctr.c. */
#include "xapip.h"

// Address: 0x00145560
// Status: matching
__declspec(naked) BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *lpPerformanceCount)
{
    __asm {
        mov     ecx, DWORD PTR [esp+4]  // ecx = lpPerformanceCount
        rdtsc
        mov     DWORD PTR [ecx], eax
        mov     DWORD PTR [ecx+4], edx
        xor     eax, eax
        inc     eax                     // return TRUE;
        ret     4
    }
}

// Address: 0x00145571
// Status: matching
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *lpFrequency)
{
    lpFrequency->QuadPart = 733333333i64;

    return TRUE;
}
