// CompileFlags: /O1giy /Gz /Gy
/* XAPI support.c: object attribute and timeout helpers.
   support.c. */
#include "fold_support.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned short USHORT;
typedef unsigned long ULONG, DWORD;
typedef long LONG;
typedef void *HANDLE;
typedef const char *PCOSTR;
typedef unsigned __int64 ULONGLONG;
typedef __int64 LONGLONG;
#define NULL 0
#define NTAPI __stdcall
#define OBJ_OPENIF 0x80

typedef struct _OBJECT_STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } OBJECT_STRING, *POBJECT_STRING;
typedef struct _OBJECT_ATTRIBUTES { HANDLE RootDirectory; POBJECT_STRING ObjectName; ULONG Attributes; } OBJECT_ATTRIBUTES, *POBJECT_ATTRIBUTES;
typedef union _LARGE_INTEGER { struct { ULONG LowPart; LONG HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER, *PLARGE_INTEGER;
#define InitializeObjectAttributes(p, n, a, r, s) { \
    (p)->RootDirectory = r; (p)->Attributes = a; (p)->ObjectName = n; }
#define ObWin32NamedObjectsDirectory() ((HANDLE)-4)
#define UInt32x32To64(a, b) ((ULONGLONG)(ULONG)(a) * (ULONG)(b))

__declspec(dllimport) void NTAPI RtlInitAnsiString(POBJECT_STRING, PCOSTR);
#define RtlInitObjectString RtlInitAnsiString

// Address: 0x0014A879
// Status: matching
POBJECT_ATTRIBUTES NTAPI XapiFormatObjectAttributes(
    POBJECT_ATTRIBUTES ObjectAttributes,
    POBJECT_STRING ObjectName,
    PCOSTR lpName)
{
    RtlInitObjectString(ObjectName, lpName);
    InitializeObjectAttributes(
        ObjectAttributes,
        ObjectName,
        OBJ_OPENIF,
        ObWin32NamedObjectsDirectory(),
        NULL
        );
    return ObjectAttributes;
}

// Address: 0x0014A8A1
// Status: matching
PLARGE_INTEGER NTAPI XapiFormatTimeOut(PLARGE_INTEGER TimeOut, DWORD Milliseconds)
{
    if ( (LONG) Milliseconds == -1 ) {
        return( NULL );
        }
    TimeOut->QuadPart = UInt32x32To64( Milliseconds, 10000 );
    TimeOut->QuadPart *= -1;
    return TimeOut;
}
