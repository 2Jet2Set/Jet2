// CompileFlags: /O1giy /Gz /Gy
/* XAPI kthunks.c: wsprintf/wvsprintf wrappers over the CRT vsprintf.
   kthunks.c.
   The ANSI pair is the part linked into the title; the other thunks of the member (DebugBreak,
   GetSystemTimeAsFileTime, the wide pair, DebugPrint) are unused and dropped by /OPT:REF. wvsprintfA
   needs a wrapper (rather than a forwarder to the kernel) because the calling convention differs from
   vsprintf. */
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef char *va_list;
#define _INTSIZEOF(n) ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_start(ap, v) (ap = (va_list)&v + _INTSIZEOF(v))
#define va_end(ap) (ap = (va_list)0)
extern int __cdecl vsprintf(char *, const char *, va_list);
extern int __cdecl vswprintf(WCHAR *, const WCHAR *, va_list);
extern int __cdecl _vsnprintf(char *, unsigned int, const char *, va_list);

typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
VOID NTAPI DbgBreakPoint(VOID);
NTKERNELAPI VOID NTAPI KeQuerySystemTime(PLARGE_INTEGER);
VOID APIENTRY OutputDebugStringA(LPCSTR);

int WINAPI wvsprintfW(LPWSTR lpOut, LPCWSTR lpFmt, va_list arglist);
int WINAPI wvsprintfA(LPSTR lpOut, LPCSTR lpFmt, va_list arglist);

// Not in the image: unused, dropped by /OPT:REF (in xapilib's kthunks.obj).
VOID WINAPI DebugBreak()
{
    DbgBreakPoint();
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's kthunks.obj).
VOID WINAPI GetSystemTimeAsFileTime(LPFILETIME lpSystemTimeAsFileTime)
{
    KeQuerySystemTime((PLARGE_INTEGER) lpSystemTimeAsFileTime);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's kthunks.obj).
int WINAPI wvsprintfW(
    OUT LPWSTR lpOut,
    IN LPCWSTR lpFmt,
    IN va_list arglist)
{
    return vswprintf(lpOut, lpFmt, arglist);
}

// Address: 0x00145CB4
// Status: matching
int WINAPI wvsprintfA(
    OUT LPSTR lpOut,
    IN LPCSTR lpFmt,
    IN va_list arglist)
{
    return vsprintf(lpOut, lpFmt, arglist);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's kthunks.obj).
ULONG WINAPIV DebugPrint(PCHAR Format, ...)
{
    va_list arglist;
    CHAR string[MAX_PATH];
    ULONG ret;

    va_start(arglist, Format);
    ret = _vsnprintf(string, sizeof(string), Format, arglist);
    OutputDebugStringA(string);

    va_end(arglist);
    return ret;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's kthunks.obj).
int WINAPIV wsprintfW(LPWSTR lpOut, LPCWSTR lpFmt, ...)
{
    va_list arglist;
    int ret;

    va_start(arglist, lpFmt);
    ret = wvsprintfW(lpOut, lpFmt, arglist);

    va_end(arglist);
    return ret;
}

// Address: 0x00145CCB
// Status: matching
int WINAPIV wsprintfA(LPSTR lpOut, LPCSTR lpFmt, ...)
{
    va_list arglist;
    int ret;

    va_start(arglist, lpFmt);
    ret = wvsprintfA(lpOut, lpFmt, arglist);

    va_end(arglist);
    return ret;
}
