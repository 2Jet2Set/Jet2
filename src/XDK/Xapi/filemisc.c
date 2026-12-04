// CompileFlags: /O1giy /Gz /Gy
/* XAPI filemisc.c: SetFileAttributes and DeleteFile.
   filemisc.c. */
#include "fold_filemisc.h"
#include "xapip.h"

extern void *__cdecl memset(void *, int, unsigned int);

/* for the functions of the member that are not in the image */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef char OCHAR;
typedef ULONG PFN_COUNT;
typedef enum _GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard, GetFileExMaxInfoLevel } GET_FILEEX_INFO_LEVELS;
typedef struct _WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
} WIN32_FILE_ATTRIBUTE_DATA, *LPWIN32_FILE_ATTRIBUTE_DATA;
typedef struct _FILE_RENAME_INFORMATION {
    BOOLEAN ReplaceIfExists;
    HANDLE RootDirectory;
    OBJECT_STRING FileName;
} FILE_RENAME_INFORMATION;
typedef struct _DIRENT {            /* fatx/fat.h: a FATX directory entry */
    UCHAR FileNameLength;
    UCHAR FileAttributes;
    UCHAR FileName[42];
    ULONG FirstCluster;
    ULONG FileSize;
    ULONG CreationTime;
    ULONG LastWriteTime;
    ULONG LastAccessTime;
} DIRENT;
#define OBJECT_NULL 0
#define FileRenameInformation 10
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_COPY_ALLOWED 2
#define COPY_FILE_OPEN_SOURCE_FOR_WRITE 4
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#define STATUS_NO_MORE_FILES ((NTSTATUS)0x80000006L)
#define STATUS_NO_SUCH_FILE ((NTSTATUS)0xC000000FL)
#define STATUS_NOT_SAME_DEVICE ((NTSTATUS)0xC00000D4L)
#define PAGE_SIZE 4096
#define BYTE_OFFSET(Va) ((ULONG)((ULONG)(Va) & (PAGE_SIZE - 1)))
#define MAX_DISPLAY_BLOCKS 50001
#define RIP_ON_NOT_TRUE(ApiName, Expression)
NTKERNELAPI NTSTATUS NTAPI NtQueryFullAttributesFile(POBJECT_ATTRIBUTES, FILE_NETWORK_OPEN_INFORMATION *);
NTKERNELAPI NTSTATUS NTAPI FscSetCacheSize(PFN_COUNT);
NTKERNELAPI PFN_COUNT NTAPI FscGetCacheSize(VOID);
BOOL APIENTRY CopyFileExA(PCOSTR, PCOSTR, LPPROGRESS_ROUTINE, LPVOID, LPBOOL, DWORD);
BOOL APIENTRY DeleteFileA(PCOSTR);
BOOL APIENTRY SetFileAttributesA(PCOSTR, DWORD);

// Address: 0x00145CDE
// Status: matching
BOOL APIENTRY SetFileAttributesA(
    PCOSTR lpFileName,
    DWORD dwFileAttributes)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    OBJECT_STRING FileName;
    IO_STATUS_BLOCK IoStatusBlock;
    FILE_BASIC_INFORMATION BasicInfo;

    RtlInitObjectString(&FileName, lpFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtOpenFile(
                &Handle,
                (ACCESS_MASK)FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
                &Obja,
                &IoStatusBlock,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
                );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
        }

    memset(&BasicInfo,0,sizeof(BasicInfo));
    BasicInfo.FileAttributes = (dwFileAttributes & FILE_ATTRIBUTE_VALID_SET_FLAGS) | FILE_ATTRIBUTE_NORMAL;

    Status = NtSetInformationFile(
                Handle,
                &IoStatusBlock,
                &BasicInfo,
                sizeof(BasicInfo),
                FileBasicInformation
                );

    NtClose(Handle);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
DWORD APIENTRY GetFileAttributesA(
    PCOSTR lpFileName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING FileName;
    FILE_NETWORK_OPEN_INFORMATION NetworkInfo;

    RtlInitObjectString(&FileName, lpFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtQueryFullAttributesFile( &Obja, &NetworkInfo );
    if ( NT_SUCCESS(Status) ) {
        return NetworkInfo.FileAttributes;
        }
    else {
        XapiSetLastNTError(Status);
        return (DWORD)-1;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
BOOL APIENTRY GetFileAttributesExA(
    PCOSTR lpFileName,
    GET_FILEEX_INFO_LEVELS fInfoLevelId,
    LPVOID lpFileInformation)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    OBJECT_STRING FileName;
    FILE_NETWORK_OPEN_INFORMATION NetworkInfo;
    LPWIN32_FILE_ATTRIBUTE_DATA AttributeData;

    RIP_ON_NOT_TRUE("GetFileAttributesEx()",
                    (fInfoLevelId < GetFileExMaxInfoLevel && fInfoLevelId >= GetFileExInfoStandard));

    RtlInitObjectString(&FileName, lpFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtQueryFullAttributesFile( &Obja, &NetworkInfo );
    if ( NT_SUCCESS(Status) ) {
        AttributeData = (LPWIN32_FILE_ATTRIBUTE_DATA)lpFileInformation;
        AttributeData->dwFileAttributes = NetworkInfo.FileAttributes;
        AttributeData->ftCreationTime = *(PFILETIME)&NetworkInfo.CreationTime;
        AttributeData->ftLastAccessTime = *(PFILETIME)&NetworkInfo.LastAccessTime;
        AttributeData->ftLastWriteTime = *(PFILETIME)&NetworkInfo.LastWriteTime;
        AttributeData->nFileSizeHigh = NetworkInfo.EndOfFile.HighPart;
        AttributeData->nFileSizeLow = (DWORD)NetworkInfo.EndOfFile.LowPart;
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
BOOL APIENTRY MoveFileA(
    PCOSTR lpExistingFileName,
    PCOSTR lpNewFileName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    OBJECT_STRING FileName;
    IO_STATUS_BLOCK IoStatusBlock;
    FILE_RENAME_INFORMATION RenameInfo;

    RtlInitObjectString(&FileName, lpExistingFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtOpenFile( &Handle,
                         DELETE | SYNCHRONIZE,
                         &Obja,
                         &IoStatusBlock,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
                         );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
        }

    RenameInfo.ReplaceIfExists = FALSE;
    RenameInfo.RootDirectory = ObDosDevicesDirectory();
    RtlInitObjectString(&RenameInfo.FileName, lpNewFileName);

    Status = NtSetInformationFile(
                 Handle,
                 &IoStatusBlock,
                 &RenameInfo,
                 sizeof(RenameInfo),
                 FileRenameInformation
                 );

    NtClose(Handle);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Address: 0x00145D84
// Status: matching
BOOL APIENTRY DeleteFileA(PCOSTR lpFileName)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    OBJECT_STRING FileName;
    IO_STATUS_BLOCK IoStatusBlock;
    FILE_DISPOSITION_INFORMATION Disposition;

    RtlInitObjectString(&FileName, lpFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtOpenFile(
                 &Handle,
                 (ACCESS_MASK)DELETE,
                 &Obja,
                 &IoStatusBlock,
                 FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE,
                 FILE_NON_DIRECTORY_FILE | FILE_OPEN_FOR_BACKUP_INTENT
                 );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
        }

    Disposition.DeleteFile = TRUE;

    Status = NtSetInformationFile(
                 Handle,
                 &IoStatusBlock,
                 &Disposition,
                 sizeof(Disposition),
                 FileDispositionInformation
                 );

    NtClose(Handle);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
        }
    else {
        XapiSetLastNTError(Status);
        return FALSE;
        }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
BOOL WINAPI XSetFileCacheSize(
    SIZE_T dwCacheSize)
{
    NTSTATUS status;
    PFN_COUNT NumberOfCachePages;

    NumberOfCachePages = dwCacheSize >> PAGE_SHIFT;
    if (BYTE_OFFSET(dwCacheSize) != 0) {
        NumberOfCachePages++;
    }

    status = FscSetCacheSize(NumberOfCachePages);
    if (NT_SUCCESS(status)) {
        return TRUE;
    } else {
        XapiSetLastNTError(status);
        return FALSE;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
SIZE_T WINAPI XGetFileCacheSize(VOID)
{
    return FscGetCacheSize() << PAGE_SHIFT;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
NTSTATUS XapiGetDirectoryDisplayBlocks(
        HANDLE                      DirHandle,
        DWORD                       *TotalBlocks,
        PFILE_DIRECTORY_INFORMATION DirectoryInfo)
{
    NTSTATUS          status;
    IO_STATUS_BLOCK   ioStatusBlock;
    BOOLEAN           fFindFirst = TRUE;
    DWORD             fileCount = 0;
    HANDLE            subdirHandle;
    OBJECT_STRING     subdirName;
    OBJECT_ATTRIBUTES objectAttributes;
    DWORD             directorySize;

    do
    {
       status = NtQueryDirectoryFile(
                        DirHandle,
                        NULL,
                        NULL,
                        NULL,
                        &ioStatusBlock,
                        DirectoryInfo,
                        sizeof(FILE_DIRECTORY_INFORMATION)+sizeof(OCHAR)*254,
                        FileDirectoryInformation,
                        NULL,
                        fFindFirst
                        );

        fFindFirst = FALSE;

        if (NT_SUCCESS(status))
        {
            fileCount++;

            if(FILE_ATTRIBUTE_DIRECTORY&DirectoryInfo->FileAttributes)
            {
                DirectoryInfo->FileName[DirectoryInfo->FileNameLength/sizeof(OCHAR)] = OBJECT_NULL;

                RtlInitObjectString(&subdirName, DirectoryInfo->FileName);

                InitializeObjectAttributes(
                    &objectAttributes,
                    &subdirName,
                    OBJ_CASE_INSENSITIVE,
                    DirHandle,
                    NULL
                    );

                status = NtOpenFile(
                            &subdirHandle,
                            FILE_LIST_DIRECTORY | SYNCHRONIZE,
                            &objectAttributes,
                            &ioStatusBlock,
                            FILE_SHARE_READ | FILE_SHARE_WRITE,
                            FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
                            );

                if(NT_SUCCESS(status))
                {
                    status = XapiGetDirectoryDisplayBlocks(subdirHandle, TotalBlocks, DirectoryInfo);
                    NtClose(subdirHandle);
                }
            } else
            {
                 if(DirectoryInfo->EndOfFile.HighPart)
                 {
                    *TotalBlocks = MAX_DISPLAY_BLOCKS;
                    break;
                 } else
                 {
                    DWORD fileBytes, fileBlocks;

                    fileBytes = DirectoryInfo->EndOfFile.LowPart;
                    fileBlocks = (fileBytes/0x4000) + ((fileBytes%0x4000) ? 1 : 0);
                    if(fileBlocks >= MAX_DISPLAY_BLOCKS)
                    {
                        fileBlocks = MAX_DISPLAY_BLOCKS;
                    } else
                    {
                        *TotalBlocks += fileBlocks;
                    }
                 }
            }

            if(*TotalBlocks >= MAX_DISPLAY_BLOCKS)
            {
                *TotalBlocks = MAX_DISPLAY_BLOCKS;
                break;
            }
        }
    } while(NT_SUCCESS(status));

    directorySize = fileCount*sizeof(DIRENT);
    *TotalBlocks += (directorySize/0x4000);
    *TotalBlocks += (directorySize%0x4000) ? 1 : 0;

    if(*TotalBlocks >= MAX_DISPLAY_BLOCKS)
    {
       *TotalBlocks = MAX_DISPLAY_BLOCKS;
    }

    if(
        (status == STATUS_NO_MORE_FILES) ||
        (status == STATUS_NO_SUCH_FILE)
    ){
        status = STATUS_SUCCESS;
    }

    return status;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
DWORD WINAPI XGetDisplayBlocks(
    PCOSTR lpPathName)
{
    OBJECT_STRING                 objectName;
    OBJECT_ATTRIBUTES             objectAttributes;
    FILE_NETWORK_OPEN_INFORMATION networkInfo;
    HANDLE                        dirHandle;
    IO_STATUS_BLOCK               ioStatusBlock;
    NTSTATUS                      status;
    DWORD                         totalBlocks;

    RtlInitObjectString(&objectName, lpPathName);
    InitializeObjectAttributes(&objectAttributes,
                               &objectName,
                               OBJ_CASE_INSENSITIVE,
                               ObDosDevicesDirectory(),
                               NULL
                               );

    status = NtQueryFullAttributesFile(&objectAttributes, &networkInfo);
    if(NT_SUCCESS(status))
    {
        if(networkInfo.FileAttributes&FILE_ATTRIBUTE_DIRECTORY)
        {
            totalBlocks = 0;

            status = NtOpenFile(
                &dirHandle,
                FILE_LIST_DIRECTORY | SYNCHRONIZE,
                &objectAttributes,
                &ioStatusBlock,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
                );

             if(NT_SUCCESS(status))
             {
                struct {FILE_DIRECTORY_INFORMATION DirInfo;OCHAR Names[255];} buffer;
                PFILE_DIRECTORY_INFORMATION directoryInfo = &buffer.DirInfo;

                status = XapiGetDirectoryDisplayBlocks(dirHandle, &totalBlocks, directoryInfo);
                NtClose(dirHandle);
             }
        } else
        {
            if(networkInfo.EndOfFile.HighPart)
            {
                totalBlocks = MAX_DISPLAY_BLOCKS;
            } else
            {
                DWORD fileBytes;

                fileBytes = networkInfo.EndOfFile.LowPart;
                totalBlocks = (fileBytes/0x4000) + ((fileBytes%0x4000) ? 1 : 0);
                if(totalBlocks > MAX_DISPLAY_BLOCKS) totalBlocks = MAX_DISPLAY_BLOCKS;
            }
        }
    }

    if(!NT_SUCCESS(status))
    {
        XapiSetLastNTError(status);
        return 0;
    }

    return totalBlocks;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
BOOL APIENTRY MoveFileWithProgressA(
    PCOSTR lpExistingFileName,
    PCOSTR lpNewFileName,
    LPPROGRESS_ROUTINE lpProgressRoutine OPTIONAL,
    LPVOID lpData OPTIONAL,
    DWORD dwFlags)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    OBJECT_STRING FileName;
    IO_STATUS_BLOCK IoStatusBlock;
    FILE_RENAME_INFORMATION RenameInfo;
    BOOL b;

    RtlInitObjectString(&FileName, lpExistingFileName);

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    Status = NtOpenFile( &Handle,
                         DELETE | SYNCHRONIZE,
                         &Obja,
                         &IoStatusBlock,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT
                         );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        return FALSE;
    }

    RenameInfo.ReplaceIfExists = ((dwFlags & MOVEFILE_REPLACE_EXISTING) != 0);
    RenameInfo.RootDirectory = ObDosDevicesDirectory();
    RtlInitObjectString(&RenameInfo.FileName, lpNewFileName);

    Status = NtSetInformationFile(
                 Handle,
                 &IoStatusBlock,
                 &RenameInfo,
                 sizeof(RenameInfo),
                 FileRenameInformation
                 );

    NtClose(Handle);
    if ( NT_SUCCESS(Status) ) {
        return TRUE;
    }
    else {
        if ((Status == STATUS_NOT_SAME_DEVICE) &&
            ((dwFlags & MOVEFILE_COPY_ALLOWED) != 0)) {

            b = CopyFileExA(lpExistingFileName,
                            lpNewFileName,
                            lpProgressRoutine,
                            lpData,
                            NULL,
                            (RenameInfo.ReplaceIfExists ? 0 : COPY_FILE_FAIL_IF_EXISTS) |
                                COPY_FILE_OPEN_SOURCE_FOR_WRITE
                            );

            if (b && !DeleteFileA( lpExistingFileName ) ) {
                SetFileAttributesA(lpExistingFileName,FILE_ATTRIBUTE_NORMAL);
                DeleteFileA( lpExistingFileName );
            }

            return b;
        }

        XapiSetLastNTError(Status);
        return FALSE;
    }
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's filemisc.obj).
BOOL APIENTRY MoveFileExA(
    PCOSTR lpExistingFileName,
    PCOSTR lpNewFileName,
    DWORD dwFlags)
{
    return MoveFileWithProgressA(  lpExistingFileName,
                                   lpNewFileName,
                                   (LPPROGRESS_ROUTINE)NULL,
                                   NULL,
                                   dwFlags );
}
