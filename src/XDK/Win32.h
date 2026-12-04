/* JSRF Decompilation: XDK/Win32.h
Definitions normally provided by Windows headers.
*/

// Layout: stand-in (a header of the repository's own that stands for the SDK's Windows headers)
#ifndef WIN32_H
#define WIN32_H


#ifdef __cplusplus
extern "C" {
#endif


// The famous Win32 typedefs
typedef unsigned char    UCHAR;
typedef unsigned short   USHORT;
typedef          short    SHORT;
typedef unsigned int     UINT;
typedef          int      INT;
typedef unsigned long    ULONG;
typedef          long     LONG;
typedef unsigned __int64 ULONGLONG;
typedef          __int64  LONGLONG;

typedef unsigned char  BYTE;
typedef unsigned short WORD;
typedef unsigned long  DWORD;

typedef void            VOID;
typedef void          *  PVOID;
typedef void          * LPVOID;
typedef unsigned long   SIZE_T;
typedef float           FLOAT;
typedef int             BOOL;

#define TRUE  1
#define FALSE 0

// 64-bit integer compatibility type
union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    } u;
    LONGLONG QuadPart;
};

typedef void * HANDLE;

// Return codes
typedef long HRESULT;

#define S_OK          0L
#define ERROR_SUCCESS 0L
#define E_OUTOFMEMORY 0x8007000EL

// Memory protection
#define PAGE_READWRITE             0x00000004
#define PAGE_WRITECOMBINE          0x00000400

#ifdef __cplusplus
}
#endif


struct IID {
	DWORD Data1;
	WORD  Data2;
	WORD  Data3;
	BYTE  Data4[8];
};

#endif
