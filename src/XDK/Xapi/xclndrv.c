// CompileFlags: /O1giy /Gz /Gy
/* XAPI xclndrv.c: recursive directory deletion (the !XAPILIBP part).
   xclndrv.c.
   Retail: ASSERT compiles to nothing. */
#include "fold_xclndrv.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned char UCHAR, BOOLEAN;
typedef unsigned short USHORT;
typedef unsigned long ULONG, DWORD, ACCESS_MASK;
typedef long NTSTATUS;
typedef void *HANDLE, *PVOID;
typedef const char *PCOSTR;
typedef __int64 LONGLONG;
#define NULL 0
#define TRUE 1
#define FALSE 0
#define NTAPI __stdcall
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#define OBJECT_NULL '\0'

typedef struct _OBJECT_STRING { USHORT Length; USHORT MaximumLength; char *Buffer; } OBJECT_STRING;
typedef struct _OBJECT_ATTRIBUTES { HANDLE RootDirectory; OBJECT_STRING *ObjectName; ULONG Attributes; } OBJECT_ATTRIBUTES;
typedef struct _IO_STATUS_BLOCK { NTSTATUS Status; ULONG Information; } IO_STATUS_BLOCK;
typedef union _LARGE_INTEGER { struct { ULONG LowPart; long HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _FILE_DIRECTORY_INFORMATION {
    ULONG NextEntryOffset;
    ULONG FileIndex;
    LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime, EndOfFile, AllocationSize;
    ULONG FileAttributes;
    ULONG FileNameLength;
    char FileName[1];
} FILE_DIRECTORY_INFORMATION, *PFILE_DIRECTORY_INFORMATION;
typedef struct _FILE_BASIC_INFORMATION {
    LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime;
    ULONG FileAttributes;
} FILE_BASIC_INFORMATION;
typedef struct _FILE_DISPOSITION_INFORMATION { BOOLEAN DeleteFile; } FILE_DISPOSITION_INFORMATION;

#define OBJ_CASE_INSENSITIVE 0x40
#define InitializeObjectAttributes(p, n, a, r, s) { \
    (p)->RootDirectory = r; (p)->Attributes = a; (p)->ObjectName = n; }
#define DELETE 0x10000
#define SYNCHRONIZE 0x100000
#define FILE_LIST_DIRECTORY 1
#define FILE_WRITE_ATTRIBUTES 0x100
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_SHARE_DELETE 4
#define FILE_DIRECTORY_FILE 1
#define FILE_NON_DIRECTORY_FILE 0x40
#define FILE_SYNCHRONOUS_IO_NONALERT 0x20
#define FILE_OPEN_FOR_BACKUP_INTENT 0x4000
#define FILE_ATTRIBUTE_READONLY 1
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_ATTRIBUTE_VALID_SET_FLAGS 0x3126
#define FileDirectoryInformation 1
#define FileBasicInformation 4
#define FileDispositionInformation 13
#define STATUS_NO_MORE_FILES ((NTSTATUS)0x80000006)
#define STATUS_NO_SUCH_FILE ((NTSTATUS)0xC000000F)

__declspec(dllimport) NTSTATUS NTAPI NtOpenFile(HANDLE *, ULONG, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtClose(HANDLE);
__declspec(dllimport) NTSTATUS NTAPI NtSetInformationFile(HANDLE, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtQueryDirectoryFile(HANDLE, HANDLE, PVOID, PVOID, IO_STATUS_BLOCK *, PVOID, ULONG, ULONG, OBJECT_STRING *, BOOLEAN);
__declspec(dllimport) void NTAPI RtlInitAnsiString(OBJECT_STRING *, const char *);
#define RtlInitObjectString RtlInitAnsiString
void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memset)
#define RtlZeroMemory(p, n) memset((p), 0, (n))

// Address: 0x0014B234
// Status: matching
NTSTATUS NTAPI XapiNukeDirectoryFromHandle(
    HANDLE                      hDirectory,
    PFILE_DIRECTORY_INFORMATION DirectoryInfo)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    IO_STATUS_BLOCK IoStatusBlock;
    OBJECT_STRING FileName;
    HANDLE hFile;
    BOOLEAN fFindFirst = TRUE;
    FILE_BASIC_INFORMATION BasicInfo;
    FILE_DISPOSITION_INFORMATION Disposition;

    do
    {
        Status = NtQueryDirectoryFile(
                    hDirectory,
                    NULL,
                    NULL,
                    NULL,
                    &IoStatusBlock,
                    DirectoryInfo,
                    sizeof(FILE_DIRECTORY_INFORMATION)+sizeof(char)*254,
                    FileDirectoryInformation,
                    NULL,
                    fFindFirst
                    );
        fFindFirst = FALSE;
        if (NT_SUCCESS(Status))
        {
            BOOLEAN fIsDirectory = (FILE_ATTRIBUTE_DIRECTORY&DirectoryInfo->FileAttributes) ? TRUE : FALSE;
            ACCESS_MASK accessMask = FILE_WRITE_ATTRIBUTES | DELETE | SYNCHRONIZE | (fIsDirectory ? FILE_LIST_DIRECTORY : 0);
            ULONG OpenOptions = FILE_OPEN_FOR_BACKUP_INTENT | (fIsDirectory ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE);

            DirectoryInfo->FileName[DirectoryInfo->FileNameLength/sizeof(char)] = OBJECT_NULL;

            RtlInitObjectString(&FileName, DirectoryInfo->FileName);

            InitializeObjectAttributes(
                &Obja,
                &FileName,
                OBJ_CASE_INSENSITIVE,
                hDirectory,
                NULL
                );

            Status = NtOpenFile(
                        &hFile,
                        accessMask,
                        &Obja,
                        &IoStatusBlock,
                        FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE,
                        OpenOptions
                        );

            if(NT_SUCCESS(Status))
            {
                if(fIsDirectory)
                {
                    XapiNukeDirectoryFromHandle(hFile, DirectoryInfo);
                } else
                {
                    if(DirectoryInfo->FileAttributes&FILE_ATTRIBUTE_READONLY)
                    {
                        RtlZeroMemory(&BasicInfo,sizeof(BasicInfo));
                        BasicInfo.FileAttributes =
                            (DirectoryInfo->FileAttributes&FILE_ATTRIBUTE_VALID_SET_FLAGS)&
                            ~FILE_ATTRIBUTE_READONLY;
                        BasicInfo.FileAttributes |= FILE_ATTRIBUTE_NORMAL;

                        Status = NtSetInformationFile(
                                    hFile,
                                    &IoStatusBlock,
                                    &BasicInfo,
                                    sizeof(BasicInfo),
                                    FileBasicInformation
                                    );
                    }

                    if(NT_SUCCESS(Status))
                    {
                        Disposition.DeleteFile = TRUE;
                        Status = NtSetInformationFile(
                                    hFile,
                                    &IoStatusBlock,
                                    &Disposition,
                                    sizeof(Disposition),
                                    FileDispositionInformation
                                    );
                    }
                }
                NtClose(hFile);
            }
        }
    }while(NT_SUCCESS(Status));

    if(
        (STATUS_NO_MORE_FILES == Status) ||
        (STATUS_NO_SUCH_FILE == Status)
    )
    {
        RtlZeroMemory(&BasicInfo,sizeof(BasicInfo));
        BasicInfo.FileAttributes =
            (DirectoryInfo->FileAttributes&FILE_ATTRIBUTE_VALID_SET_FLAGS)&
            ~FILE_ATTRIBUTE_READONLY;
            BasicInfo.FileAttributes |= FILE_ATTRIBUTE_NORMAL;
        NtSetInformationFile(
            hDirectory,
            &IoStatusBlock,
            &BasicInfo,
            sizeof(BasicInfo),
            FileBasicInformation
            );

        Disposition.DeleteFile = TRUE;
        Status = NtSetInformationFile(
                        hDirectory,
                        &IoStatusBlock,
                        &Disposition,
                        sizeof(Disposition),
                        FileDispositionInformation
                        );
    }
    return Status;
}

// Address: 0x0014B3B1
// Symbol: _XapiNukeDirectory@4
// Status: matching
NTSTATUS NTAPI XapiNukeDirectory(PCOSTR pszPath)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    IO_STATUS_BLOCK IoStatusBlock;
    OBJECT_STRING DirectoryName;
    HANDLE hDirectory;

    RtlInitObjectString(&DirectoryName, pszPath);
    InitializeObjectAttributes(
        &Obja,
        &DirectoryName,
        OBJ_CASE_INSENSITIVE,
        NULL,
        NULL
        );

    Status = NtOpenFile(
            &hDirectory,
            FILE_LIST_DIRECTORY | DELETE | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
            &Obja,
            &IoStatusBlock,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
            );

    if(NT_SUCCESS(Status))
    {
        struct {FILE_DIRECTORY_INFORMATION DirInfo;char Names[255];} Buffer;
        PFILE_DIRECTORY_INFORMATION DirectoryInfo = &Buffer.DirInfo;

        Status = XapiNukeDirectoryFromHandle(hDirectory, DirectoryInfo);

        NtClose(hDirectory);
    }
    return Status;
}
