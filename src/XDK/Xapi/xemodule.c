// CompileFlags: /O1giy /Gz /Gy
/* XAPI xemodule.c: XBE section access.
   xemodule.c.
   Retail: RIP_ON_NOT_TRUE compiles to nothing. XLoadSectionA and XFreeSectionA
   are not linked into the title. */
#include "fold_xemodule.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned char UCHAR, BOOLEAN;
typedef unsigned short USHORT;
typedef unsigned long ULONG, DWORD;
typedef long NTSTATUS;
typedef int BOOL;
typedef void *HANDLE, *PVOID, *LPVOID;
typedef const char *LPCSTR;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define NTAPI __stdcall
#define WINAPI __stdcall
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
#define ERROR_NOT_FOUND 1168
/* The ANSI names of the XDK headers (xapilib exports XLoadSectionA and XFreeSectionA; the image
   has XGetSectionHandle without the A, so the source keeps XGetSectionHandle). */
#define XLoadSection XLoadSectionA
#define XFreeSection XFreeSectionA

typedef struct _STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } STRING;
typedef struct _XBEIMAGE_SECTION {
    ULONG Flags;
    ULONG VirtualAddress;
    ULONG VirtualSize;
    ULONG FileAddress;
    ULONG FileSize;
    const char *SectionName;
    long *SectionReferenceCount;
    UCHAR *HeadSharedPageReferenceCount;
    UCHAR *TailSharedPageReferenceCount;
    UCHAR SectionDigest[20];
} XBEIMAGE_SECTION, *PXBEIMAGE_SECTION;
typedef struct _XBEIMAGE_HEADER {
    ULONG Magic;
    UCHAR Signature[256];
    ULONG BaseAddress, SizeOfHeaders, SizeOfImage, SizeOfImageHeader, TimeDateStamp;
    void *Certificate;
    ULONG NumberOfSections;
    PXBEIMAGE_SECTION SectionHeaders;
} XBEIMAGE_HEADER;
#define XeImageHeader() ((XBEIMAGE_HEADER *)0x10000)

__declspec(dllimport) void NTAPI RtlInitAnsiString(STRING *, const char *);
__declspec(dllimport) BOOLEAN NTAPI RtlEqualString(STRING *, STRING *, BOOLEAN);
__declspec(dllimport) NTSTATUS NTAPI XeLoadSection(PXBEIMAGE_SECTION);
__declspec(dllimport) NTSTATUS NTAPI XeUnloadSection(PXBEIMAGE_SECTION);
void NTAPI SetLastError(DWORD);
void NTAPI XapiSetLastNTError(NTSTATUS);

// Address: 0x0014B6C4
// Status: matching
HANDLE WINAPI XGetSectionHandle(LPCSTR lpSectionName)
{
    STRING SearchString;
    PXBEIMAGE_SECTION Section;
    PXBEIMAGE_SECTION EndingSection;
    STRING SectionName;

    RtlInitAnsiString(&SearchString, lpSectionName);

    Section = XeImageHeader()->SectionHeaders;
    EndingSection = Section + XeImageHeader()->NumberOfSections;

    while (Section < EndingSection) {

        RtlInitAnsiString(&SectionName, Section->SectionName);

        if (RtlEqualString(&SearchString, &SectionName, TRUE)) {
            return (HANDLE)Section;
        }

        Section++;
    }

    SetLastError(ERROR_NOT_FOUND);

    return INVALID_HANDLE_VALUE;
}

// Address: 0x0014B72B
// Status: matching
LPVOID WINAPI XLoadSectionByHandle(HANDLE hSection)
{
    NTSTATUS status;
    PXBEIMAGE_SECTION Section;

    Section = (PXBEIMAGE_SECTION)hSection;

    status = XeLoadSection(Section);

    if (!NT_SUCCESS(status)) {
        XapiSetLastNTError(status);
        return NULL;
    }

    return (LPVOID)Section->VirtualAddress;
}

// Address: 0x0014B74C
// Status: matching
BOOL WINAPI XFreeSectionByHandle(HANDLE hSection)
{
    NTSTATUS status;
    PXBEIMAGE_SECTION Section;

    Section = (PXBEIMAGE_SECTION)hSection;

    status = XeUnloadSection(Section);

    if (!NT_SUCCESS(status)) {
        XapiSetLastNTError(status);
        return FALSE;
    }

    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xemodule.obj).
LPVOID WINAPI XLoadSection(LPCSTR lpSectionName)
{
    HANDLE hSection;

    hSection = XGetSectionHandle(lpSectionName);

    if (hSection != INVALID_HANDLE_VALUE) {
        return XLoadSectionByHandle(hSection);
    } else {
        return NULL;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xemodule.obj).
BOOL WINAPI XFreeSection(LPCSTR lpSectionName)
{
    HANDLE hSection;

    hSection = XGetSectionHandle(lpSectionName);

    if (hSection != INVALID_HANDLE_VALUE) {
        return XFreeSectionByHandle(hSection);
    } else {
        return FALSE;
    }
}

// Address: 0x0014B76A
// Status: matching
DWORD WINAPI XGetSectionSize(HANDLE hSection)
{
    return ((PXBEIMAGE_SECTION)hSection)->VirtualSize;
}
