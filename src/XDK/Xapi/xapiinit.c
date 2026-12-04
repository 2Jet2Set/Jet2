// CompileFlags: /O1giy /Gz /Gy
/* XAPI xapiinit.c: process initialization, title drive letters and meta files.
   xapiinit.c
   and inc/xmeta.h. The XDK 4134 build is the ANSI (OCHAR = char) variant and
   predates XapiValidateDiskPartitionEx; XapiVerifyMediaInDrive is the unused one of 4361. Retail:
   ASSERT and XDBG* compile to nothing. */
#include "fold_xapiinit.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned char BYTE;
typedef unsigned short USHORT, WCHAR;
typedef unsigned long ULONG, DWORD;
typedef long NTSTATUS;
typedef int BOOL;
typedef void *HANDLE, *PVOID;
typedef const char *PCSTR, *PCOSTR, *LPCSTR;
typedef const WCHAR *LPCWSTR;
typedef char *PSTR, OCHAR;
typedef unsigned __int64 ULONGLONG;
typedef __int64 LONGLONG;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define NTAPI __stdcall
#define MAX_PATH 260
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
#define OBJECT_NULL '\0'

typedef struct _OBJECT_STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } OBJECT_STRING, *POBJECT_STRING;
typedef OBJECT_STRING COBJECT_STRING, *PCOBJECT_STRING;
typedef struct _OBJECT_ATTRIBUTES { HANDLE RootDirectory; POBJECT_STRING ObjectName; ULONG Attributes; } OBJECT_ATTRIBUTES;
typedef struct _IO_STATUS_BLOCK { NTSTATUS Status; ULONG Information; } IO_STATUS_BLOCK;
typedef union _LARGE_INTEGER { struct { ULONG LowPart; long HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _FILE_NETWORK_OPEN_INFORMATION {
    LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime, AllocationSize, EndOfFile;
    ULONG FileAttributes;
} FILE_NETWORK_OPEN_INFORMATION;
typedef struct _FILE_BASIC_INFORMATION {
    LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime;
    ULONG FileAttributes;
} FILE_BASIC_INFORMATION;
typedef struct _FILE_FS_SIZE_INFORMATION {
    LARGE_INTEGER TotalAllocationUnits, AvailableAllocationUnits;
    ULONG SectorsPerAllocationUnit, BytesPerSector;
} FILE_FS_SIZE_INFORMATION;

#define OBJ_CASE_INSENSITIVE 0x40
#define InitializeObjectAttributes(p, n, a, r, s) { \
    (p)->RootDirectory = r; (p)->Attributes = a; (p)->ObjectName = n; }

#define SYNCHRONIZE 0x100000
#define FILE_LIST_DIRECTORY 1
#define FILE_GENERIC_WRITE 0x120116
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_OPEN 1
#define FILE_OPEN_IF 3
#define FILE_DIRECTORY_FILE 1
#define FILE_WRITE_THROUGH 2
#define FILE_SYNCHRONOUS_IO_NONALERT 0x20
#define FILE_OPEN_FOR_BACKUP_INTENT 0x4000
#define FILE_OPEN_FOR_FREE_SPACE_QUERY 0x800000
#define FILE_ATTRIBUTE_SYSTEM 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FileBasicInformation 4
#define FileNetworkOpenInformation 34
#define FileFsSizeInformation 3
#define STATUS_SUCCESS 0
#define STATUS_NOT_A_DIRECTORY ((NTSTATUS)0xC0000103)
#define STATUS_OBJECT_NAME_COLLISION ((NTSTATUS)0xC0000035)
#define STATUS_DISK_FULL ((NTSTATUS)0xC000007F)

#define DASHBOARD_TITLE_ID 0xFFFE0000
#define XLD_LAUNCH_DASHBOARD_MAIN_MENU 0
#define XLD_LAUNCH_DASHBOARD_ERROR 1
#define XLD_LAUNCH_DASHBOARD_MEMORY 2
#define XLD_ERROR_INVALID_XBE 1
#define XLD_ERROR_INVALID_HARD_DISK 2
#define XLD_ERROR_XBE_PARENTAL_CONTROL 4
#define XINIT_MOUNT_UTILITY_DRIVE 1
#define XINIT_FORMAT_UTILITY_DRIVE 2
#define XINIT_NO_SETUP_HARD_DISK 8
#define HEAP_GROWABLE 2
#define HalFatalErrorRebootRoutine 4

typedef struct _XBEIMAGE_CERTIFICATE {
    DWORD SizeOfCertificate, TimeDateStamp, TitleID;
    WCHAR TitleName[40];
    DWORD AlternateTitleIDs[16], AllowedMediaTypes, GameRegion, GameRatings;
} XBEIMAGE_CERTIFICATE;
typedef struct _XBEIMAGE_HEADER {
    DWORD Magic[1], Signature[64], BaseAddress, SizeOfHeaders, SizeOfImage,
          SizeOfImageHeader, TimeDateStamp;
    XBEIMAGE_CERTIFICATE *Certificate;
    DWORD NumberOfSections;
    struct _XBEIMAGE_SECTION *SectionHeaders;
    DWORD InitFlags;
    DWORD EntryPoint, TlsAddress, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit;
} XBEIMAGE_HEADER;
#define XeImageHeader() ((XBEIMAGE_HEADER *)0x10000)

typedef struct _RTL_HEAP_PARAMETERS { ULONG Length; ULONG Reserved[11]; } RTL_HEAP_PARAMETERS;
typedef struct _LD_LAUNCH_DASHBOARD { DWORD dwReason, dwContext, dwParameter1, dwParameter2; BYTE Reserved[3056]; } LD_LAUNCH_DASHBOARD;

__declspec(dllimport) NTSTATUS NTAPI NtCreateFile(HANDLE *, ULONG, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, LARGE_INTEGER *, ULONG, ULONG, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtOpenFile(HANDLE *, ULONG, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtClose(HANDLE);
__declspec(dllimport) NTSTATUS NTAPI NtQueryInformationFile(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtSetInformationFile(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtQueryVolumeInformationFile(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtWriteFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, PVOID, ULONG, LARGE_INTEGER *);
__declspec(dllimport) void NTAPI RtlInitAnsiString(POBJECT_STRING, PCSTR);
__declspec(dllimport) void NTAPI KeQuerySystemTime(LARGE_INTEGER *);
__declspec(dllimport) NTSTATUS NTAPI IoCreateSymbolicLink(POBJECT_STRING, POBJECT_STRING);
__declspec(dllimport) void NTAPI HalReturnToFirmware(ULONG);
PVOID NTAPI RtlCreateHeap(ULONG, PVOID, ULONG, ULONG, PVOID, RTL_HEAP_PARAMETERS *);
#define RtlInitObjectString RtlInitAnsiString

// Types for XapiVerifyMediaInDrive (ntddscsi.h, scsi.h, idex/dvdx2.h).
#define GENERIC_READ 0x80000000
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001)
#define STATUS_UNRECOGNIZED_MEDIA ((NTSTATUS)0xC0000014)
#define IOCTL_SCSI_PASS_THROUGH_DIRECT 0x4D014
#define SCSI_IOCTL_DATA_IN 1
#define SCSIOP_MODE_SENSE10 0x5A
#define DVDX2_MODE_PAGE_AUTHENTICATION 0x3E
#define DVDX2_CDF_VALID 0x01
typedef unsigned char UCHAR;
typedef struct _SCSI_PASS_THROUGH_DIRECT {
    USHORT Length;
    UCHAR ScsiStatus;
    UCHAR PathId;
    UCHAR TargetId;
    UCHAR Lun;
    UCHAR CdbLength;
    UCHAR SenseInfoLength;
    UCHAR DataIn;
    ULONG DataTransferLength;
    ULONG TimeOutValue;
    PVOID DataBuffer;
    ULONG SenseInfoOffset;
    UCHAR Cdb[16];
} SCSI_PASS_THROUGH_DIRECT, *PSCSI_PASS_THROUGH_DIRECT;
typedef union _CDB {
    struct _MODE_SENSE10 {
        UCHAR OperationCode;
        UCHAR Reserved1 : 3;
        UCHAR Dbd : 1;
        UCHAR Reserved2 : 1;
        UCHAR LogicalUnitNumber : 3;
        UCHAR PageCode : 6;
        UCHAR Pc : 2;
        UCHAR Reserved3[4];
        UCHAR AllocationLength[2];
        UCHAR Control;
    } MODE_SENSE10;
    UCHAR CDB12GENERIC[12];
} CDB, *PCDB;
typedef struct _MODE_PARAMETER_HEADER10 {
    UCHAR ModeDataLength[2];
    UCHAR MediumType;
    UCHAR DeviceSpecificParameter;
    UCHAR Reserved[2];
    UCHAR BlockDescriptorLength[2];
} MODE_PARAMETER_HEADER10;
#pragma pack(push, 1)
typedef struct _DVDX2_AUTHENTICATION_PAGE {
    UCHAR PageCode : 6;
    UCHAR Reserved : 1;
    UCHAR PSBit : 1;
    UCHAR PageLength;
    UCHAR PartitionArea;
    UCHAR CDFValid;
    UCHAR Authentication;
    UCHAR DiscCategoryAndVersion;
    UCHAR DrivePhaseLevel;
    UCHAR ChallengeID;
    ULONG ChallengeValue;
    ULONG ResponseValue;
    ULONG Reserved2;
} DVDX2_AUTHENTICATION_PAGE;
typedef struct _DVDX2_AUTHENTICATION {
    MODE_PARAMETER_HEADER10 Header;
    DVDX2_AUTHENTICATION_PAGE AuthenticationPage;
} DVDX2_AUTHENTICATION;
#pragma pack(pop)
__declspec(dllimport) NTSTATUS NTAPI NtDeviceIoControlFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, ULONG, PVOID, ULONG, PVOID, ULONG);
#define XapiConstantUshortByteSwap(ushort) \
    ((((USHORT)ushort) >> 8) + ((((USHORT)ushort) & 0x00FF) << 8))

int __cdecl sprintf(char *, const char *, ...);
int __cdecl _snwprintf(WCHAR *, unsigned int, const WCHAR *, ...);
void *__cdecl memset(void *, int, unsigned int);
char *__cdecl strcpy(char *, const char *);
unsigned int __cdecl strlen(const char *);
#pragma intrinsic(memset, strcpy, strlen)
#define lstrlenA(s) strlen(s)
#define RtlZeroMemory(p, n) memset((p), 0, (n))
#define ZeroMemory RtlZeroMemory

char * NTAPI lstrcpynA(char *, const char *, int);
#define lstrcpynO lstrcpynA
HANDLE NTAPI XGetSectionHandle(const char *);
PVOID NTAPI XLoadSectionByHandle(HANDLE);
BOOL NTAPI XFreeSectionByHandle(HANDLE);
DWORD NTAPI XGetSectionSize(HANDLE);
void NTAPI XLaunchNewImageA(const char *, PVOID);
BOOL NTAPI XMountUtilityDrive(BOOL);
DWORD NTAPI XGetParentalControlSetting(void);
void XapiInitAutoPowerDown(void);

extern HANDLE XapiProcessHeap;

#define MAX_METADATA_LINE 141
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))

// xmeta.h as included by this unit. The compiler keeps every static, so they
// occupy .rdata in this order (see the original layout at 0x001E0CC8).
static const OCHAR g_cszSaveMetaFileName[] = "\\SaveMeta.xbx";
static const int   g_cchSaveMetaFileName   = ARRAYSIZE(g_cszSaveMetaFileName) - 1;
static const OCHAR g_cszTitleMetaFileName[] = "\\TitleMeta.xbx";
static const int   g_cchTitleMetaFileName   = ARRAYSIZE(g_cszTitleMetaFileName) - 1;
static const OCHAR g_cszTitleImageFileName[] = "\\TitleImage.xbx";
static const int   g_cchTitleImageFileName   = ARRAYSIZE(g_cszTitleImageFileName) - 1;
static const OCHAR g_cszSaveImageFileName[] = "\\SaveImage.xbx";
static const int   g_cchSaveImageFileName   = ARRAYSIZE(g_cszSaveImageFileName) - 1;
static const WCHAR g_cszNameTag[] = L"Name";
static const WCHAR g_cszTitleNameTag[] = L"TitleName";
static const OCHAR g_cszStar[] = "*";
static const int   g_cchStar   = ARRAYSIZE(g_cszStar) - 1;
static const WCHAR g_cszCRLF[] = L"\r\n";
static const WCHAR g_cszNoCopyTrue[] = L"NoCopy=1\r\n";
static const WCHAR g_chEqual = L'=';
static const WCHAR g_chUnicodeSignature = 0xfeff;

#define CONSTANT_OBJECT_STRING(s)   { sizeof( s ) - sizeof( OCHAR ), sizeof( s ), s }
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))

// Address: 0x0022DFE4
COBJECT_STRING DDrive      = CONSTANT_OBJECT_STRING( "\\??\\D:" );
// Address: 0x0022DFEC
COBJECT_STRING CdDevice    = CONSTANT_OBJECT_STRING( "\\Device\\CdRom0" );
// Address: 0x0022DFF4
COBJECT_STRING MainVol     = CONSTANT_OBJECT_STRING( "\\Device\\Harddisk0\\partition1\\" );
// Address: 0x0022DFFC
COBJECT_STRING TDrive      = CONSTANT_OBJECT_STRING( "\\??\\T:" );
// Address: 0x0022E004
COBJECT_STRING TitleData   = CONSTANT_OBJECT_STRING( "\\Device\\Harddisk0\\partition1\\TDATA" );
// Address: 0x0022E00C
COBJECT_STRING UDrive      = CONSTANT_OBJECT_STRING( "\\??\\U:" );
// Address: 0x0022E014
COBJECT_STRING UserData    = CONSTANT_OBJECT_STRING( "\\Device\\Harddisk0\\partition1\\UDATA" );

// Address: 0x0014A8D0
// Status: matching
NTSTATUS XapiValidateDiskPartition(POBJECT_STRING PartitionName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    IO_STATUS_BLOCK IoStatusBlock;
    FILE_FS_SIZE_INFORMATION SizeInfo;

    InitializeObjectAttributes(&Obja, PartitionName, OBJ_CASE_INSENSITIVE, NULL, NULL);

    Status = NtOpenFile(&Handle,
                        (ULONG)FILE_LIST_DIRECTORY | SYNCHRONIZE,
                        &Obja,
                        &IoStatusBlock,
                        FILE_SHARE_READ | FILE_SHARE_WRITE,
                        FILE_SYNCHRONOUS_IO_NONALERT | FILE_DIRECTORY_FILE | FILE_OPEN_FOR_FREE_SPACE_QUERY);

    if (NT_SUCCESS(Status))
    {
        Status = NtQueryVolumeInformationFile(Handle, &IoStatusBlock, &SizeInfo,
                                              sizeof(SizeInfo), FileFsSizeInformation);
        NtClose(Handle);
    }

    return Status;
}

// Address: 0x0014A933
// Status: matching
NTSTATUS XapiCopySectionToFile(HANDLE SectionHandle, PSTR pszPathBuffer, unsigned int cchPathBuffer, PCSTR pcszFileName)
{
    OBJECT_STRING MetaFilePathString;
    OBJECT_ATTRIBUTES Obja;
    IO_STATUS_BLOCK IoStatusBlock;
    NTSTATUS Status;
    HANDLE MetaHandle;
    int nPathLen;

    nPathLen = lstrlenA(pszPathBuffer);

    lstrcpynO(&(pszPathBuffer[nPathLen]), pcszFileName, cchPathBuffer - nPathLen);

    RtlInitObjectString(&MetaFilePathString, pszPathBuffer);

    InitializeObjectAttributes(&Obja, &MetaFilePathString, OBJ_CASE_INSENSITIVE, NULL, NULL);

    Status = NtCreateFile(&MetaHandle,
                          SYNCHRONIZE | GENERIC_WRITE,
                          &Obja,
                          &IoStatusBlock,
                          NULL,
                          FILE_ATTRIBUTE_SYSTEM,
                          FILE_SHARE_READ,
                          FILE_OPEN_IF,
                          FILE_WRITE_THROUGH | FILE_SYNCHRONOUS_IO_NONALERT);

    pszPathBuffer[nPathLen] = OBJECT_NULL;

    if (NT_SUCCESS(Status))
    {
        FILE_NETWORK_OPEN_INFORMATION NetworkInfo;

        Status = NtQueryInformationFile(MetaHandle, &IoStatusBlock, &NetworkInfo,
                                        sizeof(NetworkInfo), FileNetworkOpenInformation);

        if (NT_SUCCESS(Status))
        {
            if (0 == NetworkInfo.EndOfFile.QuadPart)
            {
                BYTE *pbSection;

                pbSection = XLoadSectionByHandle(SectionHandle);

                if (pbSection)
                {
                    Status = NtWriteFile(MetaHandle, NULL, NULL, NULL, &IoStatusBlock,
                                         pbSection, XGetSectionSize(SectionHandle), NULL);

                    XFreeSectionByHandle(SectionHandle);
                }
            }
        }

        NtClose(MetaHandle);
    }
    else if (STATUS_OBJECT_NAME_COLLISION == Status)
    {
        Status = STATUS_SUCCESS;
    }

    return Status;
}

// Address: 0x0014AA1A
// Status: matching
// The kernel imports must be __declspec(dllimport): the register allocation
// (zero constant in ebx, Status spilled into a dead argument slot) depends on
// the compiler treating the import calls as constant-address indirect calls.
NTSTATUS NTAPI XapiMapLetterToDirectory(
    PCOBJECT_STRING pcDriveString,
    PCOBJECT_STRING pcPathString,
    PCOSTR pcszTitleId,
    BOOL fCreateDirectory,
    LPCWSTR pcszTitleName,
    BOOL fUpdateTimestamp)
{
    NTSTATUS Status;
    OCHAR szPathTemp[MAX_PATH];
    OBJECT_ATTRIBUTES Obja;
    IO_STATUS_BLOCK IoStatusBlock;
    OBJECT_STRING PerTitlePathString;
    HANDLE DirHandle;

    InitializeObjectAttributes(&Obja, (POBJECT_STRING) pcPathString, OBJ_CASE_INSENSITIVE, NULL, NULL);

    Status = NtCreateFile(&DirHandle,
                          FILE_LIST_DIRECTORY | SYNCHRONIZE,
                          &Obja,
                          &IoStatusBlock,
                          NULL,
                          FILE_ATTRIBUTE_NORMAL,
                          FILE_SHARE_READ | FILE_SHARE_WRITE,
                          FILE_OPEN_IF,
                          FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);

    if (NT_SUCCESS(Status))
    {
        NtClose(DirHandle);
    }
    else if (STATUS_NOT_A_DIRECTORY == Status)
    {
        Status = STATUS_SUCCESS;
    }

    if (NT_SUCCESS(Status))
    {
        strcpy(szPathTemp, pcPathString->Buffer);
        if (szPathTemp[(pcPathString->Length / sizeof(OCHAR)) - 1] != '\\')
        {
            szPathTemp[pcPathString->Length / sizeof(OCHAR)] = '\\';
        } else
        {
            ((POBJECT_STRING)pcPathString)->Length--;
        }
        strcpy(&(szPathTemp[(pcPathString->Length + sizeof(OCHAR)) / sizeof(OCHAR)]), pcszTitleId);

        RtlInitObjectString(&PerTitlePathString, szPathTemp);

        InitializeObjectAttributes(&Obja, &PerTitlePathString, OBJ_CASE_INSENSITIVE, NULL, NULL);

        Status = NtCreateFile(&DirHandle,
                              FILE_LIST_DIRECTORY | SYNCHRONIZE | FILE_GENERIC_WRITE,
                              &Obja,
                              &IoStatusBlock,
                              NULL,
                              FILE_ATTRIBUTE_NORMAL,
                              FILE_SHARE_READ | FILE_SHARE_WRITE,
                              fCreateDirectory ? FILE_OPEN_IF : FILE_OPEN,
                              FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);

        if (NT_SUCCESS(Status))
        {
            if (fUpdateTimestamp)
            {
                FILE_BASIC_INFORMATION BasicInfo;

                RtlZeroMemory(&BasicInfo, sizeof(BasicInfo));

                KeQuerySystemTime(&BasicInfo.LastWriteTime);

                NtSetInformationFile(DirHandle, &IoStatusBlock, &BasicInfo,
                                     sizeof(BasicInfo), FileBasicInformation);
            }

            if (pcszTitleName)
            {
                HANDLE TitleInfoSection;
                HANDLE TitleImageSection;
                HANDLE SaveImageSection;

                TitleInfoSection = XGetSectionHandle("$$XTINFO");
                TitleImageSection = XGetSectionHandle("$$XTIMAGE");
                SaveImageSection = XGetSectionHandle("$$XSIMAGE");

                if ((INVALID_HANDLE_VALUE != TitleInfoSection) ||
                    (L'\0' != *pcszTitleName))
                {
                    OBJECT_STRING MetaFilePathString;
                    HANDLE MetaHandle;
                    int nPathLen = lstrlenA(szPathTemp);

                    lstrcpynO(&(szPathTemp[nPathLen]), g_cszTitleMetaFileName,
                              ARRAYSIZE(szPathTemp) - nPathLen);

                    RtlInitObjectString(&MetaFilePathString, szPathTemp);

                    InitializeObjectAttributes(&Obja, &MetaFilePathString, OBJ_CASE_INSENSITIVE, NULL, NULL);

                    Status = NtCreateFile(&MetaHandle,
                                          SYNCHRONIZE | GENERIC_WRITE,
                                          &Obja,
                                          &IoStatusBlock,
                                          NULL,
                                          FILE_ATTRIBUTE_SYSTEM,
                                          FILE_SHARE_READ,
                                          FILE_OPEN_IF,
                                          FILE_WRITE_THROUGH | FILE_SYNCHRONOUS_IO_NONALERT);

                    szPathTemp[nPathLen] = OBJECT_NULL;

                    if (NT_SUCCESS(Status))
                    {
                        FILE_NETWORK_OPEN_INFORMATION NetworkInfo;

                        Status = NtQueryInformationFile(MetaHandle, &IoStatusBlock, &NetworkInfo,
                                                        sizeof(NetworkInfo), FileNetworkOpenInformation);

                        if (NT_SUCCESS(Status))
                        {
                            if (0 == NetworkInfo.EndOfFile.QuadPart)
                            {
                                PVOID pvTitleInfo = NULL;

                                if (INVALID_HANDLE_VALUE != TitleInfoSection)
                                {
                                    pvTitleInfo = XLoadSectionByHandle(TitleInfoSection);
                                }

                                if (pvTitleInfo)
                                {
                                    Status = NtWriteFile(MetaHandle, NULL, NULL, NULL, &IoStatusBlock,
                                                         pvTitleInfo, XGetSectionSize(TitleInfoSection), NULL);

                                    XFreeSectionByHandle(TitleInfoSection);
                                }
                                else
                                {
                                    WCHAR szBuffer[1 + MAX_METADATA_LINE];
                                    DWORD dwSize;

                                    dwSize = _snwprintf(szBuffer,
                                                        ARRAYSIZE(szBuffer),
                                                        L"%lc%ls%lc%ls%ls",
                                                        g_chUnicodeSignature,
                                                        g_cszTitleNameTag,
                                                        g_chEqual,
                                                        pcszTitleName,
                                                        g_cszCRLF);
                                    dwSize *= sizeof(WCHAR);

                                    Status = NtWriteFile(MetaHandle, NULL, NULL, NULL, &IoStatusBlock,
                                                         szBuffer, dwSize, NULL);
                                }
                            }
                        }

                        NtClose(MetaHandle);
                    }
                    else if (STATUS_OBJECT_NAME_COLLISION == Status)
                    {
                        Status = STATUS_SUCCESS;
                    }
                }

                if (NT_SUCCESS(Status) && (INVALID_HANDLE_VALUE != TitleImageSection))
                {
                    Status = XapiCopySectionToFile(TitleImageSection,
                                                   szPathTemp,
                                                   ARRAYSIZE(szPathTemp),
                                                   g_cszTitleImageFileName);
                }

                if (NT_SUCCESS(Status) && (INVALID_HANDLE_VALUE != SaveImageSection))
                {
                    Status = XapiCopySectionToFile(SaveImageSection,
                                                   szPathTemp,
                                                   ARRAYSIZE(szPathTemp),
                                                   g_cszSaveImageFileName);
                }
            }

            NtClose(DirHandle);
        }
    }

    if (NT_SUCCESS(Status))
    {
        Status = IoCreateSymbolicLink((POBJECT_STRING) pcDriveString, &PerTitlePathString);
    }

    return Status;
}

// Address: 0x0014AD4E
// Status: matching
NTSTATUS XapiSetupPerTitleDriveLetters(DWORD dwTitleId, LPCWSTR pcszTitleName)
{
    NTSTATUS Status;
    OCHAR szTitleId[9];

    sprintf(szTitleId, "%08lx", dwTitleId);

    Status = XapiMapLetterToDirectory(&TDrive, &TitleData, szTitleId, TRUE, NULL, FALSE);

    if (NT_SUCCESS(Status))
    {
        Status = XapiMapLetterToDirectory(&UDrive, &UserData, szTitleId, TRUE, pcszTitleName, FALSE);
    }

    return Status;
}

// Address: 0x0014ADA3
// Status: matching
// HalReturnToFirmware does not return; the __assume(0) reproduces the code
// ending after the call (the following int3 is alignment padding).
void XapiBootToDash(DWORD dwReason, DWORD dwParameter1, DWORD dwParameter2)
{
    if (DASHBOARD_TITLE_ID != XeImageHeader()->Certificate->TitleID)
    {
        LD_LAUNCH_DASHBOARD LaunchDash;

        ZeroMemory(&LaunchDash, sizeof(LD_LAUNCH_DASHBOARD));

        LaunchDash.dwReason = dwReason;
        LaunchDash.dwContext = 0;
        LaunchDash.dwParameter1 = dwParameter1;
        LaunchDash.dwParameter2 = dwParameter2;

        XLaunchNewImageA(NULL, &LaunchDash);
    }
    else
    {
        HalReturnToFirmware(HalFatalErrorRebootRoutine);
        __assume(0);
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xapiinit.obj, 4361).
NTSTATUS XapiVerifyMediaInDrive(void)
{
    NTSTATUS status;
    SCSI_PASS_THROUGH_DIRECT PassThrough;
    PCDB Cdb = (PCDB)&PassThrough.Cdb;
    DVDX2_AUTHENTICATION Authentication;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    IO_STATUS_BLOCK IoStatusBlock;

    InitializeObjectAttributes(
        &Obja,
        (POBJECT_STRING) &CdDevice,
        OBJ_CASE_INSENSITIVE,
        NULL,
        NULL
        );

    status = NtOpenFile(
                &Handle,
                (ULONG) GENERIC_READ | SYNCHRONIZE,
                &Obja,
                &IoStatusBlock,
                FILE_SHARE_READ,
                FILE_SYNCHRONOUS_IO_NONALERT
                );

    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&PassThrough, sizeof(SCSI_PASS_THROUGH_DIRECT));

    PassThrough.Length = sizeof(SCSI_PASS_THROUGH_DIRECT);

    PassThrough.DataIn = SCSI_IOCTL_DATA_IN;
    PassThrough.DataBuffer = &Authentication;
    PassThrough.DataTransferLength = sizeof(DVDX2_AUTHENTICATION);

    RtlZeroMemory(Cdb, sizeof(CDB));

    Cdb->MODE_SENSE10.OperationCode = SCSIOP_MODE_SENSE10;
    Cdb->MODE_SENSE10.PageCode = DVDX2_MODE_PAGE_AUTHENTICATION;
    *((USHORT *)&Cdb->MODE_SENSE10.AllocationLength) =
        (USHORT)XapiConstantUshortByteSwap(sizeof(DVDX2_AUTHENTICATION));

    RtlZeroMemory(&Authentication, sizeof(DVDX2_AUTHENTICATION));

    status = NtDeviceIoControlFile(Handle,
                                   NULL,
                                   NULL,
                                   NULL,
                                   &IoStatusBlock,
                                   IOCTL_SCSI_PASS_THROUGH_DIRECT,
                                   &PassThrough,
                                   sizeof(SCSI_PASS_THROUGH_DIRECT),
                                   NULL,
                                   0);

    NtClose(Handle);

    if (!NT_SUCCESS(status)) {
        return status;
    }

    if (Authentication.AuthenticationPage.CDFValid != DVDX2_CDF_VALID) {
        return STATUS_UNRECOGNIZED_MEDIA;
    }

    if ((Authentication.AuthenticationPage.PartitionArea != 0) &&
        (Authentication.AuthenticationPage.Authentication != 0)) {
        return STATUS_SUCCESS;
    }

    return STATUS_UNSUCCESSFUL;
}

// Address: 0x0014AE08
// Status: matching
void XapiInitProcess(void)
{
    ULONG ProcessHeapFlags;
    RTL_HEAP_PARAMETERS HeapParameters;
    DWORD dwReason = XLD_LAUNCH_DASHBOARD_MAIN_MENU;
    DWORD dwParameter1;
    DWORD dwParameter2 = 0;
    NTSTATUS status;

    XapiInitAutoPowerDown();

    RtlZeroMemory(&HeapParameters, sizeof(HeapParameters));
    ProcessHeapFlags = HEAP_GROWABLE;
    HeapParameters.Length = sizeof(HeapParameters);

    XapiProcessHeap = RtlCreateHeap(ProcessHeapFlags,
                                    NULL,
                                    XeImageHeader()->SizeOfHeapReserve,
                                    XeImageHeader()->SizeOfHeapCommit,
                                    NULL,
                                    &HeapParameters);

    if (XapiProcessHeap == NULL)
    {
        dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
        dwParameter1 = XLD_ERROR_INVALID_XBE;
        goto handle_error;
    }

    if (!(XeImageHeader()->InitFlags & XINIT_NO_SETUP_HARD_DISK))
    {
        if (!NT_SUCCESS(XapiValidateDiskPartition((POBJECT_STRING) &MainVol)))
        {
            dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
            dwParameter1 = XLD_ERROR_INVALID_HARD_DISK;
            goto handle_error;
        }

        if (!NT_SUCCESS(status = IoCreateSymbolicLink((POBJECT_STRING) &DDrive,
                                                      (POBJECT_STRING) &CdDevice)))
        {
            if (STATUS_OBJECT_NAME_COLLISION != status)
            {
                dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
                dwParameter1 = XLD_ERROR_INVALID_XBE;
                goto handle_error;
            }
        }

        if (!NT_SUCCESS(status = XapiSetupPerTitleDriveLetters(
                XeImageHeader()->Certificate->TitleID,
                XeImageHeader()->Certificate->TitleName)))
        {
            if (STATUS_DISK_FULL == status)
            {
                dwReason = XLD_LAUNCH_DASHBOARD_MEMORY;
                dwParameter1 = (DWORD) 'T';
                dwParameter2 = 16;
            }
            else
            {
                dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
                dwParameter1 = XLD_ERROR_INVALID_HARD_DISK;
            }
            goto handle_error;
        }

        if (XeImageHeader()->InitFlags & XINIT_MOUNT_UTILITY_DRIVE)
        {
            if (!XMountUtilityDrive(XeImageHeader()->InitFlags & XINIT_FORMAT_UTILITY_DRIVE))
            {
                XapiBootToDash(XLD_LAUNCH_DASHBOARD_ERROR,
                               XLD_ERROR_INVALID_HARD_DISK,
                               0);
            }
        }
    }
    else
    {
        if (!NT_SUCCESS(status = IoCreateSymbolicLink((POBJECT_STRING) &DDrive,
                                                      (POBJECT_STRING) &CdDevice)))
        {
            if (STATUS_OBJECT_NAME_COLLISION != status)
            {
                dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
                dwParameter1 = XLD_ERROR_INVALID_XBE;
                goto handle_error;
            }
        }
    }

    if (XeImageHeader()->Certificate->GameRatings < XGetParentalControlSetting())
    {
        dwReason = XLD_LAUNCH_DASHBOARD_ERROR;
        dwParameter1 = XLD_ERROR_XBE_PARENTAL_CONTROL;
        dwParameter2 = XeImageHeader()->Certificate->GameRatings;
        goto handle_error;
    }

handle_error:
    if (XLD_LAUNCH_DASHBOARD_MAIN_MENU != dwReason)
    {
        XapiBootToDash(dwReason, dwParameter1, dwParameter2);
    }
}


