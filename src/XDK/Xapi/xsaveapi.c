// CompileFlags: /O1giy /Gz /Gy
/* XAPI xsaveapi.c: save game directory API (XCreateSaveGame, XDeleteSaveGame)
   and the helpers behind it.
   xsaveapi.c.
   In this build HexDigitToChar is an out-of-line function. */
#include "fold_xsaveapi.h"
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned short WCHAR_T;
typedef unsigned __int64 DWORDLONG;
typedef WCHAR_T *PWSTR;
typedef const WCHAR_T *PCWSTR, *LPCWSTR;
typedef WCHAR_T *LPWSTR;
typedef unsigned char *PBYTE;
typedef char *PSTR;
typedef char OCHAR;
typedef char *POSTR;
#define UNICODE_NULL ((WCHAR_T)0)
#define OBJECT_NULL ((char)0)
#define OTEXT(s) s
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#define min(a, b) (((a) < (b)) ? (a) : (b))

#define ERROR_SUCCESS 0
#define ERROR_CANNOT_MAKE 82
#define ERROR_NO_MATCH 1169
#define XSAVEGAME_NOCOPY 1
#define MAX_GAMENAME 128
#define MAX_METADATA_LINE 141
#define FILE_ATTRIBUTE_SYSTEM 4
#define SAVE_DIR_HASH_M 0xFFFFFFFFFFC5
#define HASHED_SAVE_GAME_CHARACTERS 12
#define g_cchCRLF 2
#define g_cchNoCopyTrue 10

int __cdecl _snwprintf(WCHAR_T *, unsigned int, const WCHAR_T *, ...);
unsigned int __cdecl wcslen(const WCHAR_T *);
WCHAR_T *__cdecl wcsstr(const WCHAR_T *, const WCHAR_T *);
WCHAR_T *__cdecl wcsncpy(WCHAR_T *, const WCHAR_T *, unsigned int);
int __cdecl wcscmp(const WCHAR_T *, const WCHAR_T *);
void *__cdecl memmove(void *, const void *, unsigned int);
void *__cdecl memset(void *, int, unsigned int);
char *__cdecl strcpy(char *, const char *);
unsigned int __cdecl strlen(const char *);
#pragma intrinsic(memset, strcpy, strlen)
#define ocscpy strcpy
#define ocslen strlen
#define RtlZeroMemory(p, n) memset((p), 0, (n))

__declspec(dllimport) void NTAPI KeQuerySystemTime(LARGE_INTEGER *);
char * NTAPI lstrcpynA(char *, const char *, int);
#define lstrcpynO lstrcpynA
NTSTATUS NTAPI XapiNukeDirectory(char *);
HANDLE WINAPI CreateFile(PCOSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
BOOL WINAPI CloseHandle(HANDLE);
BOOL WINAPI ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL WINAPI WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
DWORD WINAPI SetFilePointer(HANDLE, LONG, PLONG, DWORD);
#define CreateDirectory CreateDirectoryA
#define RemoveDirectory RemoveDirectoryA
#define CreateFile CreateFileA
BOOL APIENTRY CreateDirectory(PCOSTR, LPSECURITY_ATTRIBUTES);
BOOL APIENTRY RemoveDirectory(PCOSTR);

/* For the functions of xapilib's xsaveapi.obj that are not in the image. */
#define ERROR_NO_MORE_FILES 18
#define MAX_GAMENAME_FIND 128
#define LMEM_FIXED 0
#define FH_SIG_SAVEGAME 0x53425645
#define FH_SIG_NICKNAME 0x4E49434B
#define FH_SIG_CONTENT 0x434F4E54
#define FH_SIG_SOUNDTRACK 0xBE4BEA00
#define LocalAlloc GlobalAlloc
#define PWIN32_FIND_DATA LPWIN32_FIND_DATA
typedef struct _XGAME_FIND_DATA {
    WIN32_FIND_DATA wfd;
    OCHAR szSaveGameDirectory[MAX_PATH];
    WCHAR_T szSaveGameName[MAX_GAMENAME];
} XGAME_FIND_DATA, *PXGAME_FIND_DATA;
typedef struct _FINDGAME_HANDLE {
    DWORD dwSignature;
    HANDLE hFindFile;
    int cchRootDir;
    OCHAR szRootDir[MAX_PATH];
} FINDGAME_HANDLE, *PFINDGAME_HANDLE;
typedef struct _FINDCONTENT_HANDLE {
    DWORD dwSignature;
    HANDLE hFindFile;
    DWORD dwFlagFilter;
    int cchRootDir;
    CHAR szRootDir[MAX_PATH];
} FINDCONTENT_HANDLE, *PFINDCONTENT_HANDLE;
typedef struct _SNDTRK_ENUMSTATE {
    DWORD Signature;
    UINT Index;
    UINT MaxIndex;
    HANDLE DbHandle;
} SNDTRK_ENUMSTATE, *PSNDTRK_ENUMSTATE;
HANDLE WINAPI GlobalAlloc(UINT, SIZE_T);
HANDLE WINAPI LocalFree(HANDLE);
HANDLE APIENTRY FindFirstFileA(PCOSTR, LPWIN32_FIND_DATA);
BOOL APIENTRY FindNextFileA(HANDLE, LPWIN32_FIND_DATA);
#define FindClose CloseHandle
#define FindFirstFile FindFirstFileA
#define FindNextFile FindNextFileA




// xmeta.h as included by this unit. The compiler keeps every static, so they
// occupy .rdata in this order (see the original layout at 0x001E0A48).
static const OCHAR g_cszSaveMetaFileName[] = "\\SaveMeta.xbx";
static const int   g_cchSaveMetaFileName   = ARRAYSIZE(g_cszSaveMetaFileName) - 1;
static const OCHAR g_cszTitleMetaFileName[] = "\\TitleMeta.xbx";
static const int   g_cchTitleMetaFileName   = ARRAYSIZE(g_cszTitleMetaFileName) - 1;
static const OCHAR g_cszTitleImageFileName[] = "\\TitleImage.xbx";
static const int   g_cchTitleImageFileName   = ARRAYSIZE(g_cszTitleImageFileName) - 1;
static const OCHAR g_cszSaveImageFileName[] = "\\SaveImage.xbx";
static const int   g_cchSaveImageFileName   = ARRAYSIZE(g_cszSaveImageFileName) - 1;
static const WCHAR_T g_cszNameTag[] = L"Name";
static const WCHAR_T g_cszTitleNameTag[] = L"TitleName";
static const OCHAR g_cszStar[] = "*";
static const int   g_cchStar   = ARRAYSIZE(g_cszStar) - 1;
static const WCHAR_T g_cszCRLF[] = L"\r\n";
static const WCHAR_T g_cszNoCopyTrue[] = L"NoCopy=1\r\n";
static const WCHAR_T g_chEqual = L'=';
static const WCHAR_T g_chUnicodeSignature = 0xfeff;

// Address: 0x00146C58
// Status: matching
CHAR HexDigitToChar(INT d)
{
    return (d <= 9) ? (d + '0') : (d - 0xA + 'A');
}

// Address: 0x00146C6C
// Status: matching
VOID XapiSaveGameHashEncode(
    PCWSTR pszSource,
    PSTR pszDestination,
    int cchDestination)
{
    int nChar = 0;
    DWORDLONG qwHashValue = 0;

    while (pszSource[nChar])
    {
        qwHashValue = ((qwHashValue << 16) + pszSource[nChar]) % SAVE_DIR_HASH_M;
        nChar++;
    }

    for (nChar = (HASHED_SAVE_GAME_CHARACTERS - 1); nChar >= 0; nChar--)
    {
        pszDestination[nChar] =
            HexDigitToChar(
                ((INT) (qwHashValue >> (4 * ((HASHED_SAVE_GAME_CHARACTERS - 1) - nChar)))) & 0xF);
    }

    pszDestination[HASHED_SAVE_GAME_CHARACTERS] = '\0';
}

// Address: 0x00146CFE
// Status: matching
BOOL XapiValidateAndSkipUnicodeSignature(HANDLE hMetaFile)
{
    WCHAR_T wchSig;
    DWORD dwRead;

    SetFilePointer(hMetaFile, 0, NULL, FILE_BEGIN);

    return (ReadFile(hMetaFile, &wchSig, sizeof(wchSig), &dwRead, NULL) &&
            (dwRead == sizeof(wchSig)) ||
            (wchSig == g_chUnicodeSignature));
}

// Address: 0x00146D42
// Status: matching
BOOL XapiFindValueInMetaFile(
    HANDLE hMetaFile,
    LPCWSTR pszTag,
    LPWSTR pszValue,
    int cchValue)
{
    BOOL  fRet = FALSE;
    DWORD dwBytesRead;
    WCHAR_T szBuffer[MAX_METADATA_LINE];
    PWSTR pszNextRead = szBuffer;
    UINT  cchRead = ARRAYSIZE(szBuffer) - 1;
    BOOL  fSkipThroughNextCRLF = FALSE;
    BOOL  fReuseBuffer = FALSE;
    int   nTagLength = wcslen(pszTag);

    szBuffer[cchRead] = UNICODE_NULL;

    while (fReuseBuffer ||
           (ReadFile(hMetaFile,
                     pszNextRead,
                     cchRead * sizeof(WCHAR_T),
                     &dwBytesRead,
                     NULL) &&
            (0 != dwBytesRead)))
    {
        DWORD dwBytesValid = dwBytesRead + ((pszNextRead - szBuffer) * sizeof(WCHAR_T));

        fReuseBuffer = FALSE;

        if (fSkipThroughNextCRLF)
        {
            PWSTR pszCRLF = wcsstr(szBuffer, g_cszCRLF);

            pszNextRead = szBuffer;
            cchRead = ARRAYSIZE(szBuffer) - 1;

            if (pszCRLF)
            {
                DWORD dwBytesSkip;

                pszCRLF += g_cchCRLF;
                dwBytesSkip = ((PBYTE) pszCRLF - (PBYTE) szBuffer);

                if (dwBytesSkip < dwBytesValid)
                {
                    DWORD dwBytesMove = dwBytesValid - dwBytesSkip;

                    memmove(szBuffer,
                            ((PBYTE) szBuffer) + dwBytesSkip,
                            dwBytesMove);

                    pszNextRead = (PWSTR) (((PBYTE) szBuffer) + dwBytesMove);
                    cchRead = ARRAYSIZE(szBuffer) - 1 - (dwBytesMove >> 1);
                }

                fSkipThroughNextCRLF = FALSE;
            }
        }
        else
        {
            PWSTR pszMatchTag = wcsstr(szBuffer, pszTag);

            if (pszMatchTag && (g_chEqual == pszMatchTag[nTagLength]))
            {
                PWSTR pszCRLF;

                pszMatchTag += (nTagLength + 1);

                pszCRLF = wcsstr(pszMatchTag, g_cszCRLF);

                if (pszCRLF)
                {
                    DWORD dwBytesUsed;
                    int cchCopy = min(cchValue - 1, (pszCRLF - pszMatchTag));

                    wcsncpy(pszValue, pszMatchTag, cchCopy);

                    pszValue[cchCopy] = UNICODE_NULL;

                    pszCRLF += g_cchCRLF;
                    dwBytesUsed = ((PBYTE) pszCRLF - (PBYTE) szBuffer);

                    if (dwBytesUsed < dwBytesValid)
                    {
                        SetFilePointer(hMetaFile,
                                       (dwBytesUsed - dwBytesValid),
                                       NULL,
                                       FILE_CURRENT);
                    }

                    fRet = TRUE;
                    break;
                }
                else
                {
                    fSkipThroughNextCRLF = TRUE;
                    pszNextRead = szBuffer;
                    cchRead = ARRAYSIZE(szBuffer) - 1;
                }
            }
            else
            {
                fSkipThroughNextCRLF = TRUE;
                fReuseBuffer = TRUE;
            }
        }
    }

    return fRet;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xsaveapi.obj).
BOOL XapiFillInSaveGameData(
    PXGAME_FIND_DATA pFindGameData,
    PCOSTR pszRootDir,
    int cchRootDir)
{
    int nNameLen;
    BOOL fRet = FALSE;

    if (0 == (pFindGameData->wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        return FALSE;
    }

    nNameLen = ocslen(pFindGameData->wfd.cFileName);

    ocscpy(pFindGameData->szSaveGameDirectory, pszRootDir);
    ocscpy(&(pFindGameData->szSaveGameDirectory[cchRootDir]),
           pFindGameData->wfd.cFileName);

    //
    // Append a backslash if there is room
    //

    if (cchRootDir + nNameLen < ARRAYSIZE(pFindGameData->szSaveGameDirectory) - 1)
    {
        pFindGameData->szSaveGameDirectory[cchRootDir + nNameLen] = OTEXT('\\');
        pFindGameData->szSaveGameDirectory[cchRootDir + nNameLen + 1] = OBJECT_NULL;
    }

    //
    // Attempt to open the metadata file
    //

    if (cchRootDir + nNameLen < (int) ARRAYSIZE(pFindGameData->szSaveGameDirectory) - g_cchSaveMetaFileName)
    {
        HANDLE hMetaFile;

        //
        // Borrow the output buffer temporarily to append the metadata filename
        //

        ocscpy(&(pFindGameData->szSaveGameDirectory[cchRootDir + nNameLen]), g_cszSaveMetaFileName);

        hMetaFile = CreateFile(pFindGameData->szSaveGameDirectory,
                               GENERIC_READ,
                               FILE_SHARE_READ,
                               NULL,
                               OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL,
                               NULL);

        if (INVALID_HANDLE_VALUE != hMetaFile)
        {
            fRet = XapiValidateAndSkipUnicodeSignature(hMetaFile);

            if (fRet)
            {
                fRet = XapiFindValueInMetaFile(hMetaFile,
                                               g_cszNameTag,
                                               pFindGameData->szSaveGameName,
                                               ARRAYSIZE(pFindGameData->szSaveGameName));
            }

            CloseHandle(hMetaFile);
        }

        //
        // Restore the buffer (truncate to remove the metadata filename)
        //

        pFindGameData->szSaveGameDirectory[cchRootDir + nNameLen + 1] = OBJECT_NULL;
    }

    return fRet;
}

// Address: 0x00146ECD
// Status: matching
DWORD XapiVerifyGameName(
    PCOSTR lpMetaFilePath,
    LPCWSTR lpSaveGameName)
{
    DWORD dwRet;
    HANDLE hMetaFile = CreateFile( lpMetaFilePath,
                                   SYNCHRONIZE | GENERIC_READ,
                                   0,
                                   NULL,
                                   OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_SYSTEM,
                                   NULL);

    if (INVALID_HANDLE_VALUE != hMetaFile)
    {
        WCHAR_T szName[MAX_GAMENAME];

        if (XapiValidateAndSkipUnicodeSignature(hMetaFile) &&
            XapiFindValueInMetaFile(hMetaFile, g_cszNameTag, szName, ARRAYSIZE(szName)) &&
            (0 == wcscmp(szName, lpSaveGameName)))
        {
            dwRet = 0;
        }
        else
        {
            dwRet = ERROR_NO_MATCH;
        }

        CloseHandle(hMetaFile);
    }
    else
    {
        dwRet = GetLastError();
    }

    return dwRet;
}

// Address: 0x00146F4B
// Status: matching
VOID XapiTouchDirectoryTimestamp(LPCSTR pcszDir)
{
    HANDLE hDir = CreateFile(pcszDir,
                             GENERIC_READ | GENERIC_WRITE,
                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                             NULL,
                             OPEN_EXISTING,
                             FILE_FLAG_BACKUP_SEMANTICS,
                             NULL);

    if (INVALID_HANDLE_VALUE != hDir)
    {
        FILE_BASIC_INFORMATION BasicInfo;
        IO_STATUS_BLOCK IoStatusBlock;

        RtlZeroMemory(&BasicInfo, sizeof(BasicInfo));

        KeQuerySystemTime(&BasicInfo.LastWriteTime);

        NtSetInformationFile(
                    hDir,
                    &IoStatusBlock,
                    &BasicInfo,
                    sizeof(BasicInfo),
                    FileBasicInformation
                    );

        CloseHandle(hDir);
    }
}

// Address: 0x00146FA7
// Status: matching
DWORD WINAPI XCreateSaveGame(
    IN PCOSTR lpRootPathName,
    IN LPCWSTR lpSaveGameName,
    IN DWORD dwCreationDisposition,
    IN DWORD dwCreateFlags,
    OUT POSTR lpPathBuffer,
    IN UINT uSize)
{
    OCHAR szDirName[MAX_PATH];
    int nPathLength;
    HANDLE hMetaFile;
    BOOL fNewCreation;
    DWORD dwNameVerifyResult;

    ocscpy(szDirName, lpRootPathName);
    nPathLength = ocslen(szDirName);

    XapiSaveGameHashEncode(lpSaveGameName,
                           &(szDirName[nPathLength]),
                           ARRAYSIZE(szDirName) - nPathLength - g_cchSaveMetaFileName);

    nPathLength = ocslen(szDirName);

    if (OPEN_EXISTING == dwCreationDisposition)
    {
        ocscpy(&(szDirName[nPathLength]), g_cszSaveMetaFileName);
        dwNameVerifyResult = XapiVerifyGameName(szDirName, lpSaveGameName);
        szDirName[nPathLength] = OBJECT_NULL;

        if (ERROR_SUCCESS == dwNameVerifyResult)
        {
            fNewCreation = FALSE;
        }
        else
        {
            return dwNameVerifyResult;
        }
    }
    else
    {
        if (CreateDirectory(szDirName, NULL))
        {
            fNewCreation = TRUE;
        }
        else
        {
            DWORD dwErr = GetLastError();

            dwNameVerifyResult = ERROR_NO_MATCH;

            if (ERROR_ALREADY_EXISTS == dwErr)
            {
                ocscpy(&(szDirName[nPathLength]), g_cszSaveMetaFileName);
                dwNameVerifyResult = XapiVerifyGameName(szDirName, lpSaveGameName);
                szDirName[nPathLength] = OBJECT_NULL;

                if (ERROR_SUCCESS == dwNameVerifyResult)
                {
                    XapiTouchDirectoryTimestamp(szDirName);
                }
                else
                {
                    return ERROR_CANNOT_MAKE;
                }
            }

            if ((CREATE_NEW != dwCreationDisposition) && (ERROR_SUCCESS == dwNameVerifyResult))
            {
                fNewCreation = FALSE;
            }
            else
            {
                return dwErr;
            }
        }
    }

    if (fNewCreation)
    {
        OBJECT_ATTRIBUTES objectAttributes;
        IO_STATUS_BLOCK   ioStatusBlock;
        LARGE_INTEGER     allocationSize;
        OBJECT_STRING     metaFilePathString;
        NTSTATUS          status;

        ocscpy(&(szDirName[nPathLength]), g_cszSaveMetaFileName);
        RtlInitObjectString(&metaFilePathString, szDirName);
        InitializeObjectAttributes(
            &objectAttributes,
            &metaFilePathString,
            OBJ_CASE_INSENSITIVE,
            ObDosDevicesDirectory(),
            NULL
            );

        allocationSize.QuadPart = 1;

        status = NtCreateFile(
                      &hMetaFile,
                      SYNCHRONIZE | GENERIC_READ | GENERIC_WRITE,
                      &objectAttributes,
                      &ioStatusBlock,
                      &allocationSize,
                      FILE_ATTRIBUTE_SYSTEM,
                      0,
                      FILE_OPEN_IF,
                      FILE_WRITE_THROUGH | FILE_SYNCHRONOUS_IO_NONALERT
                      );

        szDirName[nPathLength] = OBJECT_NULL;

        if(status < 0)
        {
            DWORD dwErr = RtlNtStatusToDosError(status);

            RemoveDirectory(szDirName);

            return dwErr;
        }
        else
        {
            DWORD dwBytesWritten = 0;
            DWORD dwSize;

            WCHAR_T szBuffer[1 + MAX_METADATA_LINE + g_cchNoCopyTrue];

            _snwprintf(szBuffer,
                       ARRAYSIZE(szBuffer),
                       (XSAVEGAME_NOCOPY & dwCreateFlags) ?
                           L"%lc%ls%lc%ls%ls%ls" :
                           L"%lc%ls%lc%ls%ls",
                       g_chUnicodeSignature,
                       g_cszNameTag,
                       g_chEqual,
                       lpSaveGameName,
                       g_cszCRLF,
                       g_cszNoCopyTrue);

            dwSize = sizeof(WCHAR_T) * wcslen(szBuffer);

            while (dwSize)
            {
                DWORD dwWrittenNow;

                if (!WriteFile(hMetaFile,
                               (PBYTE) szBuffer + dwBytesWritten,
                               dwSize,
                               &dwWrittenNow,
                               NULL))
                {
                    DWORD dwErr = GetLastError();

                    CloseHandle(hMetaFile);

                    RemoveDirectory(szDirName);

                    return dwErr;
                }

                dwSize -= dwWrittenNow;
            }

            CloseHandle(hMetaFile);
        }
    }

    if (NULL != lpPathBuffer)
    {
        lstrcpynO(lpPathBuffer, szDirName, uSize);

        if ((UINT) nPathLength < (uSize - 1))
        {
            lpPathBuffer[nPathLength] = OTEXT('\\');
            lpPathBuffer[nPathLength + 1] = OBJECT_NULL;
        }
    }

    return ERROR_SUCCESS;
}

// Address: 0x0014720A
// Status: matching
DWORD WINAPI XDeleteSaveGame(
    IN PCOSTR lpRootPathName,
    IN LPCWSTR lpSaveGameName)
{
    OCHAR szDirName[64 + MAX_PATH];
    int nPathLength;
    DWORD dwNameVerifyResult;
    int nPrefixLength;
    NTSTATUS Status;

    ocscpy(szDirName, OTEXT("\\??\\"));
    nPrefixLength = ocslen(szDirName);

    ocscpy(&(szDirName[nPrefixLength]), lpRootPathName);
    nPathLength = ocslen(szDirName);

    XapiSaveGameHashEncode(lpSaveGameName,
                           &(szDirName[nPathLength]),
                           ARRAYSIZE(szDirName) - nPathLength - g_cchSaveMetaFileName);

    nPathLength = ocslen(szDirName);

    ocscpy(&(szDirName[nPathLength]), g_cszSaveMetaFileName);
    dwNameVerifyResult = XapiVerifyGameName(&(szDirName[nPrefixLength]), lpSaveGameName);
    szDirName[nPathLength] = OBJECT_NULL;

    if (ERROR_SUCCESS != dwNameVerifyResult)
    {
        return dwNameVerifyResult;
    }

    szDirName[nPathLength] = OTEXT('\\');
    szDirName[nPathLength + 1] = OBJECT_NULL;

    Status = XapiNukeDirectory(szDirName);

    return RtlNtStatusToDosError(Status);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xsaveapi.obj).
HANDLE
WINAPI
XFindFirstSaveGame(
    IN PCOSTR lpRootPathName,
    OUT PXGAME_FIND_DATA pFindGameData)
{
    OCHAR szDirName[MAX_PATH];
    int cchRootDir;
    HANDLE hRet;

    //
    // Create <path>\<*.*> in our own buffer
    //

    ocscpy(szDirName, lpRootPathName);
    cchRootDir = ocslen(szDirName);

    ocscpy(&(szDirName[cchRootDir]), g_cszStar);

    hRet = FindFirstFile(szDirName, (PWIN32_FIND_DATA) pFindGameData);

    if (INVALID_HANDLE_VALUE != hRet)
    {
        if (!XapiFillInSaveGameData(pFindGameData, lpRootPathName, cchRootDir))
        {
            BOOL fFound;

            while (fFound = FindNextFile(hRet, (PWIN32_FIND_DATA) pFindGameData))
            {
                if (XapiFillInSaveGameData(pFindGameData, lpRootPathName, cchRootDir))
                {
                    break;
                }
            }

            if (!fFound)
            {
                //
                // We didn't find a save game directory
                //

                FindClose(hRet);
                hRet = INVALID_HANDLE_VALUE;
                SetLastError(ERROR_NO_MORE_FILES);
            }
        }
    }

    if (INVALID_HANDLE_VALUE != hRet)
    {
        PFINDGAME_HANDLE pFindGame = LocalAlloc(LMEM_FIXED, sizeof(FINDGAME_HANDLE));

        if (NULL != pFindGame)
        {
            pFindGame->dwSignature = FH_SIG_SAVEGAME;
            pFindGame->hFindFile = hRet;
            pFindGame->cchRootDir = cchRootDir;
            lstrcpynO(pFindGame->szRootDir, lpRootPathName, ARRAYSIZE(pFindGame->szRootDir));

            hRet = (HANDLE) pFindGame;
        }
        else
        {
            FindClose(hRet);
            hRet = INVALID_HANDLE_VALUE;
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        }
    }

    return hRet;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xsaveapi.obj).
BOOL
WINAPI
XFindNextSaveGame(
    IN HANDLE hFindGame,
    OUT PXGAME_FIND_DATA pFindGameData)
{
    BOOL bRet = FALSE;

    {
        PFINDGAME_HANDLE pFindGame = (PFINDGAME_HANDLE) hFindGame;

        while (bRet = FindNextFile(pFindGame->hFindFile, (PWIN32_FIND_DATA) pFindGameData))
        {
            if (XapiFillInSaveGameData(pFindGameData, pFindGame->szRootDir, pFindGame->cchRootDir))
            {
                break;
            }
        }
    }

    return bRet;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xsaveapi.obj).
BOOL
WINAPI
XFindClose(
    IN HANDLE hFindGame)
{
    BOOL fRet = FALSE;

    //
    // Note that all XFind handles begin with a DWORD signature that
    // identifies the type of XFind handle we're dealing with
    //

    switch (*((PDWORD) hFindGame))
    {
        case FH_SIG_SAVEGAME:
        {
            PFINDGAME_HANDLE pFindGame = (PFINDGAME_HANDLE) hFindGame;
            HANDLE hFindFile = pFindGame->hFindFile;

            LocalFree(pFindGame);
            fRet = FindClose(hFindFile);
            break;
        }

        case FH_SIG_CONTENT:
        {
            PFINDCONTENT_HANDLE pFindCont = (PFINDCONTENT_HANDLE) hFindGame;
            HANDLE hFindFile = pFindCont->hFindFile;

            LocalFree(pFindCont);

            fRet = FindClose(hFindFile);
            break;
        }

        case FH_SIG_SOUNDTRACK:
        {
            PSNDTRK_ENUMSTATE pst = (PSNDTRK_ENUMSTATE) hFindGame;
            HANDLE hFindFile = pst->DbHandle;

            LocalFree(pst);

            fRet = FindClose(hFindFile);
            break;
        }

        case FH_SIG_NICKNAME:
        {
            LocalFree(hFindGame);
            fRet = TRUE;
            break;
        }
    }

    return fRet;
}
