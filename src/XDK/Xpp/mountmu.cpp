// CompileFlags: /O1giy /GF /Gz /Gy
/* XAPI mountmu.c: Memory Unit mounting (ANSI entry points).
   mountmu.c,
   checked against the 4134 XBE. The 4134 release build has no critical section
   and no RIP checks; the drive letter is 'F' + 2 * port + slot and the mounted
   bitmap is indexed from 'F'. The already-mounted path writes *pchDrive without a
   NULL check (original defect, reproduced). */
#include "../Usb/segments.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long ULONG, DWORD;
typedef unsigned short USHORT;
typedef long NTSTATUS;
typedef void *PVOID, *HANDLE;
typedef char CHAR, *PCHAR, OCHAR, *POCHAR;
typedef unsigned short WCHAR;
typedef unsigned char BOOLEAN;
typedef int BOOL;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define NT_SUCCESS(s) ((NTSTATUS)(s) >= 0)

typedef struct _STRING { USHORT Length; USHORT MaximumLength; PCHAR Buffer; } STRING, ANSI_STRING, OBJECT_STRING, *PANSI_STRING, *POBJECT_STRING;
typedef struct _OBJECT_ATTRIBUTES { HANDLE RootDirectory; POBJECT_STRING ObjectName; ULONG Attributes; } OBJECT_ATTRIBUTES;
typedef struct _IO_STATUS_BLOCK { long Status; ULONG Information; } IO_STATUS_BLOCK;
typedef struct _XBEIMAGE_CERTIFICATE { ULONG SizeOfCertificate; ULONG TimeDateStamp; ULONG TitleID; WCHAR TitleName[40]; } XBEIMAGE_CERTIFICATE;
#define XeCertificate (*(XBEIMAGE_CERTIFICATE **)0x10118)

#define OBJ_CASE_INSENSITIVE 0x40
#define SYNCHRONIZE 0x100000
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_OPEN 1
#define FILE_SYNCHRONOUS_IO_NONALERT 0x20
#define FSCTL_DISMOUNT_VOLUME 0x90020
#define ERROR_ALREADY_ASSIGNED 85
#define ERROR_INVALID_DRIVE 15
#define HD_ALT_UDATA_DRIVE 'X'
#define MU_DRIVE_LETTER_FROM_PORT_SLOT(p, s) ((OCHAR)('F' + (p) * 2 + (s)))
#define MU_IS_MOUNTED(c) (g_XapiMountedMUs & (1 << ((c) - 'F')))
#define MU_SET_MOUNTED(c) (g_XapiMountedMUs |= (1 << ((c) - 'F')))
#define MU_CLEAR_MOUNTED(c) (g_XapiMountedMUs &= ~(1 << ((c) - 'F')))

extern "C" {
__declspec(dllimport) NTSTATUS __stdcall NtCreateFile(HANDLE *, ULONG, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, void *, ULONG, ULONG, ULONG, ULONG);
__declspec(dllimport) NTSTATUS __stdcall NtFsControlFile(HANDLE, HANDLE, void *, void *, IO_STATUS_BLOCK *, ULONG, void *, ULONG, void *, ULONG);
__declspec(dllimport) NTSTATUS __stdcall NtClose(HANDLE);
__declspec(dllimport) void __stdcall RtlInitAnsiString(PANSI_STRING, const char *);
__declspec(dllimport) ULONG __stdcall RtlNtStatusToDosError(NTSTATUS);
__declspec(dllimport) NTSTATUS __stdcall IoDeleteSymbolicLink(POBJECT_STRING);
__declspec(dllimport) NTSTATUS __stdcall IoDismountVolumeByName(POBJECT_STRING);
int __cdecl sprintf(char *, const char *, ...);
NTSTATUS __stdcall XapiMapLetterToDirectory(POBJECT_STRING Letter, PANSI_STRING Directory, char *, BOOL, WCHAR *titleName, BOOL);
NTSTATUS __stdcall MU_CreateDeviceObject(ULONG port, ULONG slot, PANSI_STRING name);
void __stdcall MU_CloseDeviceObject(ULONG port, ULONG slot);
}

extern "C" ULONG g_XapiMountedMUs;
extern "C" OCHAR g_XapiAltLett_MU;

extern "C" DWORD __stdcall XUnmountAlternateTitleA(CHAR chDrive);

// Address: 0x001BE7DE
// Status: matching
extern "C" DWORD __stdcall XMountMUA(DWORD dwPort, DWORD dwSlot, PCHAR pchDrive)
{
    NTSTATUS Status;
    OCHAR szTitleId[12];
    OCHAR szDeviceName[64];
    OCHAR szDosDevice[64];
    OCHAR chDrive;
    OBJECT_STRING DeviceName, DosDevice;

    if (NULL != pchDrive) {
        *pchDrive = 0;
    }

    chDrive = MU_DRIVE_LETTER_FROM_PORT_SLOT(dwPort, dwSlot);
    if (MU_IS_MOUNTED(chDrive)) {
        *pchDrive = chDrive;
        return ERROR_ALREADY_ASSIGNED;
    }

    DeviceName.Length = 0;
    DeviceName.MaximumLength = sizeof(szDeviceName) / sizeof(OCHAR) - 1;
    DeviceName.Buffer = szDeviceName;

    Status = MU_CreateDeviceObject(dwPort, dwSlot, &DeviceName);
    if (NT_SUCCESS(Status)) {
        sprintf(szDosDevice, "\\??\\%c:", chDrive);
        RtlInitAnsiString(&DosDevice, szDosDevice);
        sprintf(szTitleId, "%08lx", XeCertificate->TitleID);

        DeviceName.Buffer[DeviceName.Length++] = '\\';

        Status = XapiMapLetterToDirectory(&DosDevice, &DeviceName, szTitleId, TRUE, XeCertificate->TitleName, FALSE);
        if (NT_SUCCESS(Status)) {
            if (NULL != pchDrive) {
                *pchDrive = chDrive;
            }
            MU_SET_MOUNTED(chDrive);
        } else {
            IoDismountVolumeByName(&DeviceName);
            MU_CloseDeviceObject(dwPort, dwSlot);
        }
    }
    return RtlNtStatusToDosError(Status);
}

// Address: 0x001BE8ED
// Status: matching
extern "C" DWORD __stdcall XUnmountMU(DWORD dwPort, DWORD dwSlot)
{
    NTSTATUS Status;
    OCHAR szDosDevice[64];
    OBJECT_STRING DosDevice;
    OBJECT_ATTRIBUTES Obja;
    HANDLE VolHandle;
    IO_STATUS_BLOCK IoStatusBlock;
    OCHAR chDrive = MU_DRIVE_LETTER_FROM_PORT_SLOT(dwPort, dwSlot);

    if (!MU_IS_MOUNTED(chDrive)) {
        return ERROR_INVALID_DRIVE;
    }

    if (g_XapiAltLett_MU == chDrive) {
        XUnmountAlternateTitleA(HD_ALT_UDATA_DRIVE);
    }

    sprintf(szDosDevice, "\\??\\%c:", chDrive);
    RtlInitAnsiString(&DosDevice, szDosDevice);

    Obja.RootDirectory = NULL;
    Obja.ObjectName = &DosDevice;
    Obja.Attributes = OBJ_CASE_INSENSITIVE;

    Status = NtCreateFile(&VolHandle, SYNCHRONIZE, &Obja, &IoStatusBlock, NULL, FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT);
    if (NT_SUCCESS(Status)) {
        Status = NtFsControlFile(VolHandle, NULL, NULL, NULL, &IoStatusBlock, FSCTL_DISMOUNT_VOLUME, NULL, 0, NULL, 0);
        NtClose(VolHandle);
    }
    if (NT_SUCCESS(Status)) {
        Status = IoDeleteSymbolicLink(&DosDevice);
        MU_CloseDeviceObject(dwPort, dwSlot);
        MU_CLEAR_MOUNTED(chDrive);
    }
    return RtlNtStatusToDosError(Status);
}
