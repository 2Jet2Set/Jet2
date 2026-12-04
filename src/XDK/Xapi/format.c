// CompileFlags: /O1giy /Gz /Gy
/* XAPI format.c: FAT volume formatting.
   format.c and
   fatx/fat.h. The XDK 4134 build has only XapiFormatFATVolume, with the
   16384-byte cluster size built in (no XapiFormatFATVolumeEx), and one
   reserved FAT entry. */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned char UCHAR, BOOLEAN;
typedef unsigned short USHORT, WCHAR;
typedef unsigned long ULONG, DWORD;
typedef long NTSTATUS;
typedef int BOOL;
typedef void *HANDLE, *PVOID;
typedef unsigned __int64 ULONGLONG;
typedef __int64 LONGLONG;
typedef UCHAR *PUCHAR;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define NTAPI __stdcall
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)

typedef struct _OBJECT_STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } OBJECT_STRING, *POBJECT_STRING;
typedef struct _OBJECT_ATTRIBUTES { HANDLE RootDirectory; POBJECT_STRING ObjectName; ULONG Attributes; } OBJECT_ATTRIBUTES;
typedef struct _IO_STATUS_BLOCK { NTSTATUS Status; ULONG Information; } IO_STATUS_BLOCK;
typedef union _LARGE_INTEGER { struct { ULONG LowPart; long HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _DISK_GEOMETRY {
    LARGE_INTEGER Cylinders;
    ULONG MediaType, TracksPerCylinder, SectorsPerTrack, BytesPerSector;
} DISK_GEOMETRY;
typedef struct _PARTITION_INFORMATION {
    LARGE_INTEGER StartingOffset;
    LARGE_INTEGER PartitionLength;
    ULONG HiddenSectors;
    ULONG PartitionNumber;
    UCHAR PartitionType;
    BOOLEAN BootIndicator;
    BOOLEAN RecognizedPartition;
    BOOLEAN RewritePartition;
} PARTITION_INFORMATION;

// fatx/fat.h
typedef struct _FAT_VOLUME_METADATA {
    ULONG Signature;
    ULONG SerialNumber;
    ULONG SectorsPerCluster;
    ULONG RootDirFirstCluster;
    WCHAR VolumeName[32];
} FAT_VOLUME_METADATA, *PFAT_VOLUME_METADATA;
#define FAT_VOLUME_SIGNATURE 0x58544146
#define FAT_RESERVED_FAT_ENTRIES 1
#define FAT_CLUSTER16_RESERVED 0xfff0
#define FAT_CLUSTER16_MEDIA 0xfff8
#define FAT_CLUSTER16_LAST 0xffff
#define FAT_CLUSTER_MEDIA 0xfffffff8
#define FAT_CLUSTER_LAST 0xffffffff
#define FAT_DIRENT_NEVER_USED2 0xff

#define OBJ_CASE_INSENSITIVE 0x40
#define SYNCHRONIZE 0x100000
#define FILE_READ_DATA 1
#define FILE_WRITE_DATA 2
#define FILE_SYNCHRONOUS_IO_ALERT 0x10
#define FILE_NO_INTERMEDIATE_BUFFERING 8
#define IOCTL_DISK_GET_DRIVE_GEOMETRY 0x70000
#define IOCTL_DISK_GET_PARTITION_INFO 0x74004
#define FSCTL_DISMOUNT_VOLUME 0x90020
#define ERROR_DISK_FULL 112
#define STATUS_INSUFFICIENT_RESOURCES ((NTSTATUS)0xC000009A)
#define PAGE_SIZE 0x1000
#define ROUND_TO_PAGES(Size) (((ULONG)(Size) + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1))
#define InitializeObjectAttributes(p, n, a, r, s) { \
    (p)->RootDirectory = r; (p)->Attributes = a; (p)->ObjectName = n; }

__declspec(dllimport) NTSTATUS NTAPI NtOpenFile(HANDLE *, ULONG, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtClose(HANDLE);
__declspec(dllimport) NTSTATUS NTAPI NtDeviceIoControlFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, ULONG, PVOID, ULONG, PVOID, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtFsControlFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, ULONG, PVOID, ULONG, PVOID, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtWriteFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, PVOID, ULONG, LARGE_INTEGER *);
__declspec(dllimport) void NTAPI KeQuerySystemTime(LARGE_INTEGER *);
UCHAR __fastcall RtlFindFirstSetRightMember(ULONG);
void NTAPI XapiSetLastNTError(NTSTATUS);
void NTAPI SetLastError(DWORD);
PVOID NTAPI GlobalAlloc(ULONG, ULONG);
PVOID NTAPI LocalFree(PVOID);
#define LocalAlloc GlobalAlloc
#define LMEM_FIXED 0

void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
#define RtlFillMemory(p, n, f) memset((p), (f), (n))
#define RtlZeroMemory(p, n) memset((p), 0, (n))

typedef unsigned short *PUSHORT;
typedef unsigned long *PULONG;


// Address: 0x0014AF17
// Status: matching
BOOL NTAPI XapiFormatFATVolume(POBJECT_STRING VolumePath)
{
    ULONG BytesPerCluster;
    NTSTATUS status;
    OBJECT_ATTRIBUTES ObjectAttributes;
    IO_STATUS_BLOCK IoStatusBlock;
    HANDLE VolumeHandle;
    DISK_GEOMETRY DiskGeometry;
    ULONG SectorShift;
    PARTITION_INFORMATION PartitionInformation;
    ULONG StructureAlignment;
    ULONG NumberOfReservedBytes;
    ULONG NumberOfClustersLimit;
    ULONG NumberOfBytesPerFat;
    BOOLEAN Fat16X;
    ULONGLONG NumberOfUnreservedBytes;
    ULONGLONG NumberOfFileAreaBytes;
    PUCHAR Buffer;
    PFAT_VOLUME_METADATA VolumeMetadata;
    LARGE_INTEGER SystemTime;
    LARGE_INTEGER ByteOffset;
    ULONG BytesRemaining;

    InitializeObjectAttributes(&ObjectAttributes, VolumePath,
        OBJ_CASE_INSENSITIVE, NULL, NULL);

    status = NtOpenFile(&VolumeHandle, SYNCHRONIZE | FILE_READ_DATA |
        FILE_WRITE_DATA, &ObjectAttributes, &IoStatusBlock, 0,
        FILE_SYNCHRONOUS_IO_ALERT | FILE_NO_INTERMEDIATE_BUFFERING);

    if (!NT_SUCCESS(status)) {
        XapiSetLastNTError(status);
        return FALSE;
    }

    status = NtDeviceIoControlFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
        IOCTL_DISK_GET_DRIVE_GEOMETRY, NULL, 0, &DiskGeometry,
        sizeof(DiskGeometry));

    if (!NT_SUCCESS(status)) {
        NtClose(VolumeHandle);
        XapiSetLastNTError(status);
        return FALSE;
    }

    SectorShift = RtlFindFirstSetRightMember(DiskGeometry.BytesPerSector);

    status = NtDeviceIoControlFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
        IOCTL_DISK_GET_PARTITION_INFO, NULL, 0, &PartitionInformation,
        sizeof(PartitionInformation));

    if (!NT_SUCCESS(status)) {
        NtClose(VolumeHandle);
        XapiSetLastNTError(status);
        return FALSE;
    }

    StructureAlignment = ROUND_TO_PAGES(DiskGeometry.BytesPerSector);

    BytesPerCluster = 16384;

    if (BytesPerCluster < StructureAlignment) {
        BytesPerCluster = StructureAlignment;
    }

    NumberOfReservedBytes = PAGE_SIZE;

    if (NumberOfReservedBytes < StructureAlignment) {
        NumberOfReservedBytes = StructureAlignment;
    }

    if ((ULONGLONG)NumberOfReservedBytes >=
        (ULONGLONG)PartitionInformation.PartitionLength.QuadPart) {
        NtClose(VolumeHandle);
        SetLastError(ERROR_DISK_FULL);
        return FALSE;
    }

    NumberOfClustersLimit =
        (ULONG)(PartitionInformation.PartitionLength.QuadPart /
        BytesPerCluster) + FAT_RESERVED_FAT_ENTRIES;

    if (NumberOfClustersLimit < FAT_CLUSTER16_RESERVED) {
        NumberOfBytesPerFat = NumberOfClustersLimit * sizeof(USHORT);
        Fat16X = TRUE;
    } else {
        NumberOfBytesPerFat = NumberOfClustersLimit * sizeof(ULONG);
        Fat16X = FALSE;
    }

    NumberOfBytesPerFat = (NumberOfBytesPerFat + (StructureAlignment - 1)) &
        ~(StructureAlignment - 1);

    NumberOfUnreservedBytes =
        (ULONGLONG)PartitionInformation.PartitionLength.QuadPart -
        NumberOfReservedBytes;

    if ((ULONGLONG)NumberOfBytesPerFat > NumberOfUnreservedBytes) {
        NtClose(VolumeHandle);
        SetLastError(ERROR_DISK_FULL);
        return FALSE;
    }

    NumberOfFileAreaBytes = NumberOfUnreservedBytes - NumberOfBytesPerFat;

    if (BytesPerCluster > NumberOfFileAreaBytes) {
        NtClose(VolumeHandle);
        SetLastError(ERROR_DISK_FULL);
        return FALSE;
    }

    Buffer = (PUCHAR) LocalAlloc(LMEM_FIXED, StructureAlignment);

    if (Buffer == NULL) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        NtClose(VolumeHandle);
        XapiSetLastNTError(status);
        return FALSE;
    }

    RtlFillMemory(Buffer, StructureAlignment, 0xFF);

    VolumeMetadata = (PFAT_VOLUME_METADATA)Buffer;

    VolumeMetadata->Signature = FAT_VOLUME_SIGNATURE;
    VolumeMetadata->SectorsPerCluster = (UCHAR)(BytesPerCluster >> SectorShift);
    VolumeMetadata->RootDirFirstCluster = 1;
    VolumeMetadata->VolumeName[0] = L'\0';

    KeQuerySystemTime(&SystemTime);
    VolumeMetadata->SerialNumber = SystemTime.u.LowPart;

    ByteOffset.QuadPart = 0;
    BytesRemaining = NumberOfReservedBytes;

    do {

        status = NtWriteFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
            Buffer, StructureAlignment, &ByteOffset);

        if (!NT_SUCCESS(status)) {
            LocalFree(Buffer);
            goto DismountAndExit;
        }

        RtlZeroMemory(Buffer, StructureAlignment);

        ByteOffset.QuadPart += StructureAlignment;
        BytesRemaining -= StructureAlignment;

    } while (BytesRemaining > 0);

    RtlZeroMemory(Buffer, StructureAlignment);

    ByteOffset.QuadPart = NumberOfReservedBytes;
    BytesRemaining = NumberOfBytesPerFat;

    if (Fat16X) {
        ((PUSHORT)Buffer)[0] = FAT_CLUSTER16_MEDIA;
        ((PUSHORT)Buffer)[1] = FAT_CLUSTER16_LAST;
    } else {
        ((PULONG)Buffer)[0] = FAT_CLUSTER_MEDIA;
        ((PULONG)Buffer)[1] = FAT_CLUSTER_LAST;
    }

    do {

        status = NtWriteFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
            Buffer, StructureAlignment, &ByteOffset);

        if (!NT_SUCCESS(status)) {
            LocalFree(Buffer);
            goto DismountAndExit;
        }

        RtlZeroMemory(Buffer, sizeof(ULONG) * (FAT_RESERVED_FAT_ENTRIES + 1));

        ByteOffset.QuadPart += StructureAlignment;
        BytesRemaining -= StructureAlignment;

    } while (BytesRemaining > 0);

    RtlFillMemory(Buffer, StructureAlignment, FAT_DIRENT_NEVER_USED2);

    BytesRemaining = BytesPerCluster;

    do {

        status = NtWriteFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
            Buffer, StructureAlignment, &ByteOffset);

        if (!NT_SUCCESS(status)) {
            LocalFree(Buffer);
            goto DismountAndExit;
        }

        ByteOffset.QuadPart += StructureAlignment;
        BytesRemaining -= StructureAlignment;

    } while (BytesRemaining > 0);

    LocalFree(Buffer);

DismountAndExit:
    NtFsControlFile(VolumeHandle, NULL, NULL, NULL, &IoStatusBlock,
        FSCTL_DISMOUNT_VOLUME, NULL, 0, NULL, 0);

    NtClose(VolumeHandle);

    if (NT_SUCCESS(status)) {
        return TRUE;
    } else {
        XapiSetLastNTError(status);
        return FALSE;
    }
}
