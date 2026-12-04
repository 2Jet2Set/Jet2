/* XAPI lcompat.c, compiled with LCOMPATA: ANSI lstr* compatibility functions.
   lcompat.c.
   lstrcmpiA is at 0x001480E1. */
#include "fold_lcompata.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned int size_t;
typedef char *LPSTR;
typedef const char *LPCSTR;
#define APIENTRY __stdcall
#define NULL 0
#define EXCEPTION_EXECUTE_HANDLER 1

extern int __stdcall xCompareStringA(unsigned long dwCmpFlags, LPCSTR psz1, int cch1, LPCSTR psz2, int cch2);
int __cdecl strcmp(const char *, const char *);
int __cdecl _stricmp(const char *, const char *);
char * __cdecl strcpy(char *, const char *);
char * __cdecl strcat(char *, const char *);
size_t __cdecl strlen(const char *);
#pragma intrinsic(strcmp, strcpy, strlen)
#define NORM_IGNORECASE 1

// Address: 0x0014807D
// Status: matching
int APIENTRY lstrcmpA(LPCSTR lpString1, LPCSTR lpString2)
{
    int retval;

    retval = xCompareStringA(0, lpString1, -1, lpString2, -1);
    if (retval == 0)
    {
        if (lpString1 && lpString2)
        {
            return ( strcmp(lpString1, lpString2) );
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

// Address: 0x001480E1
// Status: matching
int APIENTRY lstrcmpiA(LPCSTR lpString1, LPCSTR lpString2)
{
    int retval;

    retval = xCompareStringA(NORM_IGNORECASE, lpString1, -1, lpString2, -1);
    if (retval == 0)
    {
        if (lpString1 && lpString2)
        {
            return ( _stricmp(lpString1, lpString2) );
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

// Address: 0x00148126
// Status: matching
LPSTR APIENTRY lstrcpyA(LPSTR lpString1, LPCSTR lpString2)
{
    __try {
        return strcpy(lpString1, lpString2);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

// Address: 0x00148164
// Status: matching
LPSTR APIENTRY lstrcpynA(LPSTR lpString1, LPCSTR lpString2, int iMaxLength)
{
    LPSTR src,dst;

    __try {
        src = (LPSTR)lpString2;
        dst = lpString1;

        if ( iMaxLength ) {
            while(iMaxLength && *src){
                *dst++ = *src++;
                iMaxLength--;
                }
            if ( iMaxLength ) {
                *dst = '\0';
                }
            else {
                dst--;
                *dst = '\0';
                }
            }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }

    return lpString1;
}

// Address: 0x001481C9
// Status: matching
LPSTR APIENTRY lstrcatA(LPSTR lpString1, LPCSTR lpString2)
{
    __try {
        return strcat(lpString1, lpString2);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

// Address: 0x00148223
// Status: matching
int APIENTRY lstrlenA(LPCSTR lpString)
{
    if (!lpString)
        return 0;
    __try {
        return strlen(lpString);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
