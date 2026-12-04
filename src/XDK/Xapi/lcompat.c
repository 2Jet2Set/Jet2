// CompileFlags: /O1giy /Gz /Gy
// LinkBefore: XDK/DSound/mcpapu.cpp
/* XAPI lcompat.c, the wide-character build: xapilib's lcompat.obj, the lstr*W compatibility functions.
   lcompat.c. The image keeps none of it: unused,
   dropped by /OPT:REF. The ANSI build is lcompata.c. */
#include "fold_lcompat.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned short wchar_t;
typedef wchar_t WCHAR;
typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
typedef unsigned long DWORD;
#define APIENTRY __stdcall
#define NULL 0
#define EXCEPTION_EXECUTE_HANDLER 1
#define NORM_IGNORECASE 1

extern int __stdcall xCompareStringW(DWORD dwCmpFlags, LPCWSTR psz1, int cch1, LPCWSTR psz2, int cch2);
int __cdecl wcscmp(const wchar_t *, const wchar_t *);
int __cdecl _wcsicmp(const wchar_t *, const wchar_t *);
wchar_t * __cdecl wcscpy(wchar_t *, const wchar_t *);
wchar_t * __cdecl wcscat(wchar_t *, const wchar_t *);
unsigned int __cdecl wcslen(const wchar_t *);

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
int APIENTRY lstrcmpW(LPCWSTR lpString1, LPCWSTR lpString2)
{
    int retval;

    retval = xCompareStringW(0, lpString1, -1, lpString2, -1);
    if (retval == 0)
    {
        if (lpString1 && lpString2)
        {
            return ( wcscmp(lpString1, lpString2) );
        }
        else if (lpString1)
        {
            return (1);
        }
        else if (lpString2)
        {
            return (-1);
        }
        else
        {
            return (0);
        }
    }

    return (retval - 2);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
int APIENTRY lstrcmpiW(LPCWSTR lpString1, LPCWSTR lpString2)
{
    int retval;

    retval = xCompareStringW(NORM_IGNORECASE, lpString1, -1, lpString2, -1);
    if (retval == 0)
    {
        if (lpString1 && lpString2)
        {
            return ( _wcsicmp(lpString1, lpString2) );
        }
        else if (lpString1)
        {
            return (1);
        }
        else if (lpString2)
        {
            return (-1);
        }
        else
        {
            return (0);
        }
    }

    return (retval - 2);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
LPWSTR APIENTRY lstrcpyW(LPWSTR lpString1, LPCWSTR lpString2)
{
    __try {
        return wcscpy(lpString1, lpString2);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
LPWSTR APIENTRY lstrcpynW(LPWSTR lpString1, LPCWSTR lpString2, int iMaxLength)
{
    LPWSTR src,dst;

    __try {
        src = (LPWSTR)lpString2;
        dst = lpString1;

        if ( iMaxLength ) {
            while(iMaxLength && *src){
                *dst++ = *src++;
                iMaxLength--;
                }
            if ( iMaxLength ) {
                *dst = L'\0';
                }
            else {
                dst--;
                *dst = L'\0';
                }
            }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }

    return lpString1;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
LPWSTR APIENTRY lstrcatW(LPWSTR lpString1, LPCWSTR lpString2)
{
    __try {
        return wcscat(lpString1, lpString2);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's lcompat.obj).
int APIENTRY lstrlenW(LPCWSTR lpString)
{
    if (!lpString)
        return 0;
    __try {
        return wcslen(lpString);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
