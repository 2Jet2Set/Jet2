// CompileFlags: /O1giy /Gz /Gy
/* XAPI fileopcr.c: CreateFile, CopyFile and CopyFileEx.
   fileopcr.c. */
#include "xapip.h"

#define BASE_COPY_FILE_CHUNK (64*1024)

// Address: 0x001455A3
// Status: matching
HANDLE WINAPI CreateFileA(
    PCOSTR lpFileName,
    DWORD dwDesiredAccess,
    DWORD dwShareMode,
    LPSECURITY_ATTRIBUTES lpSecurityAttributes,
    DWORD dwCreationDisposition,
    DWORD dwFlagsAndAttributes,
    HANDLE hTemplateFile)
{
    NTSTATUS Status;
    OBJECT_ATTRIBUTES Obja;
    HANDLE Handle;
    OBJECT_STRING FileName;
    IO_STATUS_BLOCK IoStatusBlock;
    ULONG CreateDisposition;
    ULONG CreateFlags;
    BOOL EndsInSlash;

    switch ( dwCreationDisposition ) {
        case CREATE_NEW        :
            CreateDisposition = FILE_CREATE;
            break;
        case CREATE_ALWAYS     :
            CreateDisposition = FILE_OVERWRITE_IF;
            break;
        case OPEN_EXISTING     :
            CreateDisposition = FILE_OPEN;
            break;
        case OPEN_ALWAYS       :
            CreateDisposition = FILE_OPEN_IF;
            break;
        case TRUNCATE_EXISTING :
            CreateDisposition = FILE_OVERWRITE;
            if ( !(dwDesiredAccess & GENERIC_WRITE) ) {
                XapiSetLastNTError(STATUS_INVALID_PARAMETER);
                return INVALID_HANDLE_VALUE;
                }
            break;
        default :
            XapiSetLastNTError(STATUS_INVALID_PARAMETER);
            return INVALID_HANDLE_VALUE;
        }

    RtlInitObjectString(&FileName,lpFileName);

    if ( FileName.Length > 1 &&
         lpFileName[(FileName.Length / sizeof(char))-1] == (char)'\\' ) {
        EndsInSlash = TRUE;
        }
    else {
        EndsInSlash = FALSE;
        }

    InitializeObjectAttributes(
        &Obja,
        &FileName,
        OBJ_CASE_INSENSITIVE,
        ObDosDevicesDirectory(),
        NULL
        );

    CreateFlags = 0;
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_NO_BUFFERING ? FILE_NO_INTERMEDIATE_BUFFERING : 0 );
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_WRITE_THROUGH ? FILE_WRITE_THROUGH : 0 );
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_OVERLAPPED ? 0 : FILE_SYNCHRONOUS_IO_NONALERT );
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_SEQUENTIAL_SCAN ? FILE_SEQUENTIAL_ONLY : 0 );
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_RANDOM_ACCESS ? FILE_RANDOM_ACCESS : 0 );
    CreateFlags |= (dwFlagsAndAttributes & FILE_FLAG_BACKUP_SEMANTICS ? FILE_OPEN_FOR_BACKUP_INTENT : 0 );

    if ( dwFlagsAndAttributes & FILE_FLAG_DELETE_ON_CLOSE ) {
        CreateFlags |= FILE_DELETE_ON_CLOSE;
        dwDesiredAccess |= DELETE;
        }

    if ( !(dwFlagsAndAttributes & FILE_FLAG_BACKUP_SEMANTICS) ) {
        CreateFlags |= FILE_NON_DIRECTORY_FILE;
        }

    Status = NtCreateFile(
                &Handle,
                (ACCESS_MASK)dwDesiredAccess | SYNCHRONIZE | FILE_READ_ATTRIBUTES,
                &Obja,
                &IoStatusBlock,
                NULL,
                dwFlagsAndAttributes & (FILE_ATTRIBUTE_VALID_FLAGS & ~FILE_ATTRIBUTE_DIRECTORY),
                dwShareMode,
                CreateDisposition,
                CreateFlags
                );

    if ( !NT_SUCCESS(Status) ) {
        XapiSetLastNTError(Status);
        if ( Status == STATUS_OBJECT_NAME_COLLISION ) {
            SetLastError(ERROR_FILE_EXISTS);
            }
        else if ( Status == STATUS_FILE_IS_A_DIRECTORY ) {
            if ( EndsInSlash ) {
                SetLastError(ERROR_PATH_NOT_FOUND);
                }
            else {
                SetLastError(ERROR_ACCESS_DENIED);
                }
            }
        return INVALID_HANDLE_VALUE;
        }

    if ( (dwCreationDisposition == CREATE_ALWAYS && IoStatusBlock.Information == FILE_OVERWRITTEN) ||
         (dwCreationDisposition == OPEN_ALWAYS && IoStatusBlock.Information == FILE_OPENED) ){
        SetLastError(ERROR_ALREADY_EXISTS);
        }
    else {
        SetLastError(0);
        }

    return Handle;
}

// Address: 0x0014572E
// Status: matching
BOOL WINAPI CopyFileExA(
    PCOSTR lpExistingFileName,
    PCOSTR lpNewFileName,
    LPPROGRESS_ROUTINE lpProgressRoutine OPTIONAL,
    LPVOID lpData OPTIONAL,
    LPBOOL pbCancel OPTIONAL,
    DWORD dwCopyFlags)
{
    LPVOID CopyBuffer;
    NTSTATUS status;
    IO_STATUS_BLOCK IoStatusBlock;
    OBJECT_ATTRIBUTES ObjectAttributes;
    OBJECT_STRING PathName;
    HANDLE SourceHandle;
    FILE_NETWORK_OPEN_INFORMATION NetworkInfo;
    HANDLE DestinationHandle;
    LARGE_INTEGER ByteOffset;
    DWORD dwProgress;
    ULONG BytesThisPass;
    FILE_BASIC_INFORMATION BasicInfo;
    FILE_END_OF_FILE_INFORMATION EndOfFileInfo;
    FILE_DISPOSITION_INFORMATION DispositionInfo;

    InitializeObjectAttributes(&ObjectAttributes,
                               &PathName,
                               OBJ_CASE_INSENSITIVE,
                               ObDosDevicesDirectory(),
                               NULL
                               );

    CopyBuffer = MmAllocateSystemMemory(BASE_COPY_FILE_CHUNK, PAGE_READWRITE);
    if (CopyBuffer == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }

    RtlInitObjectString(&PathName, lpExistingFileName);
    status = NtOpenFile(&SourceHandle,
                        GENERIC_READ | SYNCHRONIZE,
                        &ObjectAttributes,
                        &IoStatusBlock,
                        FILE_SHARE_READ,
                        FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE
                        );
    if (!NT_SUCCESS(status)) {
        MmFreeSystemMemory(CopyBuffer, BASE_COPY_FILE_CHUNK);
        XapiSetLastNTError(status);
        return FALSE;
    }

    status = NtQueryInformationFile(SourceHandle,
                                    &IoStatusBlock,
                                    &NetworkInfo,
                                    sizeof(NetworkInfo),
                                    FileNetworkOpenInformation
                                    );
    if (!NT_SUCCESS(status)) {
        NtClose(SourceHandle);
        MmFreeSystemMemory(CopyBuffer, BASE_COPY_FILE_CHUNK);
        XapiSetLastNTError(status);
        return FALSE;
    }

    RtlInitObjectString(&PathName, lpNewFileName);
    status = NtCreateFile(&DestinationHandle,
                          GENERIC_WRITE | SYNCHRONIZE,
                          &ObjectAttributes,
                          &IoStatusBlock,
                          &NetworkInfo.EndOfFile,
                          FILE_ATTRIBUTE_NORMAL,
                          0,
                          (dwCopyFlags & COPY_FILE_FAIL_IF_EXISTS) ?
                              FILE_CREATE : FILE_OVERWRITE_IF,
                          FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE | FILE_SEQUENTIAL_ONLY
                          );
    if (!NT_SUCCESS(status)) {
        NtClose(SourceHandle);
        MmFreeSystemMemory(CopyBuffer, BASE_COPY_FILE_CHUNK);
        XapiSetLastNTError(status);
        return FALSE;
    }

    ByteOffset.QuadPart = 0;

    if (lpProgressRoutine != NULL) {
        dwProgress = lpProgressRoutine(NetworkInfo.EndOfFile,
                                       ByteOffset,
                                       NetworkInfo.EndOfFile,
                                       ByteOffset,
                                       1,
                                       CALLBACK_STREAM_SWITCH,
                                       SourceHandle,
                                       DestinationHandle,
                                       lpData
                                       );
        if (dwProgress == PROGRESS_QUIET) {
            lpProgressRoutine = NULL;
        } else if (dwProgress != PROGRESS_CONTINUE) {
            status = STATUS_REQUEST_ABORTED;
            goto CancelOperation;
        }
    }

    EndOfFileInfo.EndOfFile = NetworkInfo.EndOfFile;
    status = NtSetInformationFile(DestinationHandle,
                                  &IoStatusBlock,
                                  &EndOfFileInfo,
                                  sizeof(EndOfFileInfo),
                                  FileEndOfFileInformation
                                  );
    if (!NT_SUCCESS(status)) {
        goto CancelOperation;
    }

    while (ByteOffset.QuadPart < NetworkInfo.EndOfFile.QuadPart) {
        status = NtReadFile(SourceHandle,
                            NULL,
                            NULL,
                            NULL,
                            &IoStatusBlock,
                            CopyBuffer,
                            BASE_COPY_FILE_CHUNK,
                            &ByteOffset
                            );
        if (!NT_SUCCESS(status)) {
            break;
        }

        BytesThisPass = IoStatusBlock.Information;

        status = NtWriteFile(DestinationHandle,
                             NULL,
                             NULL,
                             NULL,
                             &IoStatusBlock,
                             CopyBuffer,
                             BytesThisPass,
                             &ByteOffset
                             );
        if (!NT_SUCCESS(status)) {
            break;
        }

        ByteOffset.QuadPart += BytesThisPass;

        if (lpProgressRoutine != NULL) {
            dwProgress = lpProgressRoutine(NetworkInfo.EndOfFile,
                                           ByteOffset,
                                           NetworkInfo.EndOfFile,
                                           ByteOffset,
                                           1,
                                           CALLBACK_CHUNK_FINISHED,
                                           SourceHandle,
                                           DestinationHandle,
                                           lpData
                                           );
            if (dwProgress == PROGRESS_QUIET) {
                lpProgressRoutine = NULL;
            } else if (dwProgress != PROGRESS_CONTINUE) {
                status = STATUS_REQUEST_ABORTED;
                break;
            }
        }
    }

    if (NT_SUCCESS(status)) {
        BasicInfo.CreationTime = NetworkInfo.CreationTime;
        BasicInfo.LastAccessTime = NetworkInfo.LastAccessTime;
        BasicInfo.LastWriteTime = NetworkInfo.LastWriteTime;
        BasicInfo.ChangeTime = NetworkInfo.ChangeTime;
        BasicInfo.FileAttributes = NetworkInfo.FileAttributes;
        status = NtSetInformationFile(DestinationHandle,
                                      &IoStatusBlock,
                                      &BasicInfo,
                                      sizeof(BasicInfo),
                                      FileBasicInformation
                                      );
    }

CancelOperation:
    MmFreeSystemMemory(CopyBuffer, BASE_COPY_FILE_CHUNK);
    NtClose(SourceHandle);

    if (!NT_SUCCESS(status)) {
        DispositionInfo.DeleteFile = TRUE;
        NtSetInformationFile(DestinationHandle,
                             &IoStatusBlock,
                             &DispositionInfo,
                             sizeof(DispositionInfo),
                             FileDispositionInformation
                             );
        XapiSetLastNTError(status);
        NtClose(DestinationHandle);
        return FALSE;
    }

    NtClose(DestinationHandle);
    return TRUE;
}

// Address: 0x00145A10
// Symbol: _CopyFileA@12
// Status: matching
BOOL WINAPI CopyFileA(
    PCOSTR lpExistingFileName,
    PCOSTR lpNewFileName,
    BOOL bFailIfExists)
{
    BOOL b;

    b = CopyFileExA(
            lpExistingFileName,
            lpNewFileName,
            (LPPROGRESS_ROUTINE)NULL,
            (LPVOID)NULL,
            (LPBOOL)NULL,
            bFailIfExists ? COPY_FILE_FAIL_IF_EXISTS : 0
            );
    return b;
}
