// CompileFlags: /O1giy /Gz /Gy
/* XAPI debug.c: OutputDebugStringA (the XDebugPrint family is debug-build only).
   debug.c. */
#include "fold_debug.h"
#include "xapip.h"

// Layout: stand-in (a hand declaration and an intrinsic pragma stand for string.h under the compiler's intrinsics option)
extern unsigned int __cdecl strlen(const char *);
#pragma intrinsic(strlen)

#define BREAKPOINT_PRINT 1

// Address: 0x001473E1
// Status: matching
VOID APIENTRY OutputDebugStringA(IN LPCSTR lpOutputString)
{
    ANSI_STRING ast;

    ast.Buffer = (LPSTR)lpOutputString;
    ast.Length = (USHORT)strlen(ast.Buffer);
    ast.MaximumLength = ast.Length+1;

    _asm {
        lea ecx, ast
        mov eax, BREAKPOINT_PRINT
        int 2dh
        int 3
    }
}

// Layout: stand-in (the file's own typedefs, constants and prototypes stand for the SDK headers it included)
typedef struct _UNICODE_STRING { USHORT Length; USHORT MaximumLength; WCHAR *Buffer; } UNICODE_STRING, *PUNICODE_STRING;
typedef const WCHAR *LPCWSTR;
NTKERNELAPI VOID NTAPI RtlInitUnicodeString(PUNICODE_STRING, LPCWSTR);
NTKERNELAPI NTSTATUS NTAPI RtlUnicodeStringToAnsiString(PSTRING, PUNICODE_STRING, BOOLEAN);
NTKERNELAPI VOID NTAPI RtlFreeAnsiString(PSTRING);

// Not in the image: unused, dropped by /OPT:REF (in xapilib's debug.obj).
VOID
APIENTRY
OutputDebugStringW(
    LPCWSTR lpOutputString
    )
{
    UNICODE_STRING UnicodeString;
    ANSI_STRING AnsiString;
    NTSTATUS Status;

    RtlInitUnicodeString(&UnicodeString,lpOutputString);
    Status = RtlUnicodeStringToAnsiString(&AnsiString,&UnicodeString,TRUE);
    if ( !NT_SUCCESS(Status) ) {
        AnsiString.Buffer = "";
        }
    OutputDebugStringA(AnsiString.Buffer);
    if ( NT_SUCCESS(Status) ) {
        RtlFreeAnsiString(&AnsiString);
        }
}
