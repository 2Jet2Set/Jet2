// CompileFlags: /O1giy /Gz /Gy
/* XAPI launch.c: XLaunchNewImage and the launch data page it writes before rebooting.
   launch.c.
   The reboot notification to the debug monitor (DmTell(DMTELL_REBOOT, NULL)) is the
   call through the monitor data at Prcb+0x250, slot +0x14. */
#include "fold_launch.h"
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern unsigned int __cdecl strlen(const char *);
extern void *__cdecl memset(void *, int, unsigned int);
extern void *__cdecl memcpy(void *, const void *, unsigned int);
extern char *__cdecl strcpy(char *, const char *);
#pragma intrinsic(memset, memcpy, strlen, strcpy)
#define RtlZeroMemory(p, n) memset((p), 0, (n))

#define CONSTANT_OBJECT_STRING(s)   { sizeof( s ) - sizeof( char ), sizeof( s ), s }
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#define min(a, b) (((a) < (b)) ? (a) : (b))

#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#define STATUS_NO_MEMORY ((NTSTATUS)0xC0000017L)
#define PAGE_SIZE 0x1000
#define MAX_PATH 260
#define MAX_LAUNCH_PATH 520
#define MAX_LAUNCH_DATA_SIZE 3072
#define LDT_NONE (-1)
#define LDT_TITLE 0
#define LDT_LAUNCH_DASHBOARD 1
#define TITLE_PATH_DELIMITER ';'
#define HalQuickRebootRoutine 2
#define DMTELL_REBOOT 2
#define LDT_FROM_DASHBOARD 2
#define LDT_FROM_DEBUGGER_CMDLINE 3
#define ERROR_SUCCESS 0
#define ERROR_NOT_FOUND 1168

typedef struct _LAUNCH_DATA { BYTE Data[MAX_LAUNCH_DATA_SIZE]; } LAUNCH_DATA, *PLAUNCH_DATA;
typedef struct _LAUNCH_DATA_HEADER {
    DWORD dwLaunchDataType;
    DWORD dwTitleId;
    CHAR  szLaunchPath[MAX_LAUNCH_PATH];
    DWORD dwFlags;
} LAUNCH_DATA_HEADER;
typedef struct _LAUNCH_DATA_PAGE {
    LAUNCH_DATA_HEADER Header;
    BYTE Pad[PAGE_SIZE - sizeof(LAUNCH_DATA_HEADER) - MAX_LAUNCH_DATA_SIZE];
    LAUNCH_DATA LaunchData;
} LAUNCH_DATA_PAGE, *PLAUNCH_DATA_PAGE;

typedef struct _XBE_CERT_HEAD { DWORD SizeOfCertificate; DWORD TimeDateStamp; DWORD TitleID; } XBE_CERT_HEAD;
#define XeCertificate() (*(XBE_CERT_HEAD **)0x10118)

/* Debug monitor data: PCR->Prcb (fs:[20h]) +0x250 */
// Layout: stand-in (padded views of the debug monitor's data and the processor block, read at the raw offsets 0x14 and 0x250 through forced-inline helpers made up for them)
typedef struct _DM_DATA { char pad_0x00[0x14]; ULONG (NTAPI *TellRoutine)(ULONG, PVOID); } DM_DATA, *PDMINIT;
typedef struct _KPRCB { char pad_0x00[0x250]; PVOID DebugMonitorData; } KPRCB, *PKPRCB;

__declspec(dllimport) PVOID NTAPI MmAllocateContiguousMemory(ULONG);
__declspec(dllimport) void NTAPI MmPersistContiguousMemory(PVOID, ULONG, BOOLEAN);
__declspec(dllimport) void NTAPI MmFreeContiguousMemory(PVOID);
__declspec(dllimport) NTSTATUS NTAPI NtOpenSymbolicLinkObject(HANDLE *, POBJECT_ATTRIBUTES);
__declspec(dllimport) NTSTATUS NTAPI NtQuerySymbolicLinkObject(HANDLE, POBJECT_STRING, PULONG);
__declspec(dllimport) __declspec(noreturn) void NTAPI HalReturnToFirmware(ULONG);
__declspec(dllimport) NTSTATUS NTAPI RtlNtStatusToDosError(NTSTATUS);
char * NTAPI lstrcpynA(char *, const char *, int);
extern PLAUNCH_DATA_PAGE *LaunchDataPage;

static const OBJECT_STRING g_DDosDevicePrefix =  CONSTANT_OBJECT_STRING("\\??\\D:");
static const CHAR g_szDVDDevicePrefix[] =        "\\Device\\Cdrom0";
static const int  g_cchDVDDevicePrefix =         ARRAYSIZE(g_szDVDDevicePrefix) - 1;

NTSTATUS WINAPI XWriteTitleInfoNoReboot(PCOSTR, PCOSTR, DWORD, DWORD, PLAUNCH_DATA);
DWORD WINAPI XWriteTitleInfoAndRebootA(LPCSTR, LPCSTR, DWORD, DWORD, PLAUNCH_DATA);

// Address: 0x00147413
// Status: matching
NTSTATUS WINAPI XWriteTitleInfoNoReboot(
    PCOSTR pszLaunchPath,
    PCOSTR pszDDrivePath,
    DWORD dwLaunchDataType,
    DWORD dwTitleId,
    PLAUNCH_DATA pLaunchData)
{
    PSTR pszOutput;
    int cch;

    if (NULL == *LaunchDataPage)
    {
        *LaunchDataPage = MmAllocateContiguousMemory(PAGE_SIZE);
    }

    if (NULL == *LaunchDataPage)
    {
        return STATUS_NO_MEMORY;
    }

    MmPersistContiguousMemory(*LaunchDataPage, PAGE_SIZE, TRUE);

    if (NULL == pszDDrivePath)
    {
        pszDDrivePath = g_szDVDDevicePrefix;
    }

    pszOutput = ((PLAUNCH_DATA_PAGE) *LaunchDataPage)->Header.szLaunchPath;

    RtlZeroMemory(*LaunchDataPage, PAGE_SIZE);

    ((PLAUNCH_DATA_PAGE) *LaunchDataPage)->Header.dwLaunchDataType = dwLaunchDataType;
    ((PLAUNCH_DATA_PAGE) *LaunchDataPage)->Header.dwTitleId = dwTitleId;

    if (dwLaunchDataType != LDT_NONE)
    {
        memcpy(((PLAUNCH_DATA_PAGE) *LaunchDataPage)->LaunchData.Data,
               pLaunchData,
               sizeof(((PLAUNCH_DATA_PAGE) *LaunchDataPage)->LaunchData));
    }

    if (NULL != pszLaunchPath)
    {
        lstrcpynA(pszOutput,
                  pszDDrivePath,
                  ARRAYSIZE(((PLAUNCH_DATA_PAGE) *LaunchDataPage)->Header.szLaunchPath) - 1);
        cch = strlen(pszOutput);
        pszOutput[cch++] = TITLE_PATH_DELIMITER;

        lstrcpynA(&(pszOutput[cch]),
                  pszLaunchPath,
                  ARRAYSIZE(((PLAUNCH_DATA_PAGE) *LaunchDataPage)->Header.szLaunchPath) - (cch));
    }

    return STATUS_SUCCESS;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's launch.obj).
DWORD WINAPI XGetLaunchInfo(
    OUT PDWORD pdwLaunchDataType,
    OUT PLAUNCH_DATA pLaunchData)
{
    if ((*LaunchDataPage) &&
        (((*LaunchDataPage)->Header.dwLaunchDataType == LDT_FROM_DASHBOARD) ||
         ((*LaunchDataPage)->Header.dwLaunchDataType == LDT_FROM_DEBUGGER_CMDLINE) ||
         ((*LaunchDataPage)->Header.dwTitleId == XeCertificate()->TitleID)))
    {
        PLAUNCH_DATA_PAGE pTemp;

        *pdwLaunchDataType = (*LaunchDataPage)->Header.dwLaunchDataType;
        memcpy(pLaunchData, (*LaunchDataPage)->LaunchData.Data, sizeof(LAUNCH_DATA));

        pTemp = *LaunchDataPage;
        *LaunchDataPage = NULL;
        MmFreeContiguousMemory(pTemp);

        return ERROR_SUCCESS;
    }
    else
    {
        return ERROR_NOT_FOUND;
    }
}

/* The out-of-line copies of these inline functions (i386.h, dm.h) come out where they are defined, and
   xapilib's launch.obj has them behind XGetLaunchInfo, ahead of XWriteTitleInfoAndRebootA. */
__forceinline PKPRCB KeGetCurrentPrcb(void)
{
    __asm mov eax, fs:[20h]
}
#define DmGetCurrentDmi() ((PDMINIT)KeGetCurrentPrcb()->DebugMonitorData)
__forceinline ULONG DmTell(ULONG ulCode, PVOID pvData)
{
    PDMINIT pdmi = DmGetCurrentDmi();
    if (pdmi)
        return pdmi->TellRoutine(ulCode, pvData);
    else
        return 0;
}

// Address: 0x001474ED
// Status: matching
DWORD WINAPI XWriteTitleInfoAndRebootA(
    LPCSTR pszLaunchPath,
    LPCSTR pszDDrivePath,
    DWORD dwLaunchDataType,
    DWORD dwTitleId,
    PLAUNCH_DATA pLaunchData)
{
    NTSTATUS Status = XWriteTitleInfoNoReboot(pszLaunchPath,
                                              pszDDrivePath,
                                              dwLaunchDataType,
                                              dwTitleId,
                                              pLaunchData);

    if (NT_SUCCESS(Status))
    {
        DmTell(DMTELL_REBOOT, NULL);

        HalReturnToFirmware(HalQuickRebootRoutine);
    }

    return RtlNtStatusToDosError(Status);
}

// Address: 0x00147532
// Status: matching
DWORD WINAPI XLaunchNewImageA(
    LPCSTR lpTitlePath,
    PLAUNCH_DATA pLaunchData)
{
    if ((NULL != lpTitlePath) &&
        ((('D' != lpTitlePath[0]) && ('d' != lpTitlePath[0])) ||
         (':' != lpTitlePath[1]) ||
         ('\\' != lpTitlePath[2])))
    {
        return ERROR_INVALID_PARAMETER;
    }

    if (NULL == lpTitlePath)
    {
        return XWriteTitleInfoAndRebootA(NULL,
                                         NULL,
                                         (NULL != pLaunchData) ? LDT_LAUNCH_DASHBOARD : LDT_NONE,
                                         XeCertificate()->TitleID,
                                         pLaunchData);
    }
    else
    {
        NTSTATUS Status;
        OBJECT_ATTRIBUTES Obja;
        HANDLE LinkHandle;
        CHAR szLinkTarget[MAX_PATH * 2];
        CHAR szDDrivePath[360];
        OBJECT_STRING LinkTarget;

        szDDrivePath[0] = '\0';

        InitializeObjectAttributes(&Obja,
                                   (POBJECT_STRING) &g_DDosDevicePrefix,
                                   OBJ_CASE_INSENSITIVE,
                                   NULL,
                                   NULL);

        Status = NtOpenSymbolicLinkObject(&LinkHandle, &Obja);

        if (NT_SUCCESS(Status))
        {
            LinkTarget.Buffer = szLinkTarget;
            LinkTarget.Length = 0;
            LinkTarget.MaximumLength = sizeof(szLinkTarget);

            Status = NtQuerySymbolicLinkObject(LinkHandle, &LinkTarget, NULL);

            NtClose(LinkHandle);
        }

        if (NT_SUCCESS(Status))
        {
            lstrcpynA(szDDrivePath,
                      szLinkTarget,
                      min(ARRAYSIZE(szDDrivePath), (LinkTarget.Length / sizeof(CHAR)) + 1));
        }
        else
        {
            strcpy(szDDrivePath, g_szDVDDevicePrefix);
        }

        return XWriteTitleInfoAndRebootA(&(lpTitlePath[3]),
                                         szDDrivePath,
                                         (NULL != pLaunchData) ? LDT_TITLE : LDT_NONE,
                                         XeCertificate()->TitleID,
                                         pLaunchData);
    }
}
