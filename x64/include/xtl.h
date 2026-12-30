// The parts of <xtl.h> the game uses. The host defines the functions, and host/xd3d.h and host/posix/windows.h are
// its side. Structures are packed by 4 unless noted.
#pragma once
#include <intrin.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// types

#define FALSE 0
#define TRUE 1
#define VOID void
#define CONST const
#define WINAPI
#define CALLBACK
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

typedef unsigned char BYTE, UCHAR;
typedef unsigned short WORD, USHORT, WCHAR;
typedef unsigned int DWORD, UINT, ULONG;
typedef int BOOL, INT, LONG, HRESULT;
typedef short SHORT;
typedef char CHAR;
typedef float FLOAT;
typedef __int64 LONGLONG, INT64, LONG_PTR, INT_PTR;
typedef unsigned __int64 ULONGLONG, UINT64, ULONG_PTR, DWORD_PTR, UINT_PTR, SIZE_T;
typedef void * PVOID, * LPVOID, * HANDLE;
typedef struct HWND__ * HWND;
typedef void * HINSTANCE;
#define MAX_PATH 260
#define LOWORD(value) ((WORD)(value))
#define LOBYTE(value) ((BYTE)(value))
#define HIBYTE(value) ((BYTE)((value) >> 8))
#define MAKEWORD(low, high) ((WORD)((BYTE)(low) | (BYTE)(high) << 8))
#define UInt32x32To64(a, b) ((ULONGLONG)(DWORD)(a) * (DWORD)(b))
#define FIELD_OFFSET(type, field) ((LONG)offsetof(type, field))
#define MAKEFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
typedef const void * LPCVOID;
typedef char * LPSTR;
typedef const char * LPCSTR;
typedef const WCHAR * LPCWSTR;
typedef BYTE * LPBYTE;
typedef DWORD * LPDWORD;

typedef union _LARGE_INTEGER {
	struct { DWORD LowPart; LONG HighPart; };
	struct { DWORD LowPart; LONG HighPart; } u;
	LONGLONG QuadPart;
} LARGE_INTEGER;
typedef union _ULARGE_INTEGER {
	struct { DWORD LowPart, HighPart; };
	struct { DWORD LowPart, HighPart; } u;
	ULONGLONG QuadPart;
} ULARGE_INTEGER;

typedef struct tagRECT { LONG left, top, right, bottom; } RECT, * LPRECT;
typedef struct tagPOINT { LONG x, y; } POINT;

typedef struct _GUID {
	DWORD Data1;
	WORD Data2, Data3;
	BYTE Data4[8];
} GUID;
typedef GUID IID, CLSID;
#ifdef __cplusplus
#define REFGUID const GUID &
#define REFIID const IID &
#define REFCLSID const CLSID &
static inline BOOL IsEqualGUID(REFGUID a, REFGUID b) { return memcmp(&a, &b, sizeof a) == 0; }
#define IsEqualIID IsEqualGUID
#endif

// results and errors

#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_NOTIMPL ((HRESULT)0x80004001)
#define E_NOINTERFACE ((HRESULT)0x80004002)
#define E_FAIL ((HRESULT)0x80004005)
#define E_UNEXPECTED ((HRESULT)0x8000FFFF)
#define E_PENDING ((HRESULT)0x8000000A)
#define E_OUTOFMEMORY ((HRESULT)0x8007000E)
#define E_INVALIDARG ((HRESULT)0x80070057)
#define TYPE_E_BUFFERTOOSMALL ((HRESULT)0x80028016)
#define CLASS_E_CLASSNOTAVAILABLE ((HRESULT)0x80040111)
#define CO_E_NOTINITIALIZED ((HRESULT)0x800401F0)
#define CO_E_ALREADYINITIALIZED ((HRESULT)0x800401F1)
#define SUCCEEDED(result) ((HRESULT)(result) >= 0)
#define FAILED(result) ((HRESULT)(result) < 0)
#define ERROR_SUCCESS 0
#define ERROR_BAD_FORMAT 11
#define ERROR_HANDLE_EOF 38
#define ERROR_IO_PENDING 997
#define ERROR_MAPPED_ALIGNMENT 1132
#define ERROR_DEVICE_NOT_CONNECTED 1167
#define HRESULT_FROM_WIN32(error) ((HRESULT)(error) <= 0 ? (HRESULT)(error) : (HRESULT)(((error) & 0xFFFF) | 0x70000 | 0x80000000))

// threads, waits, memory, files

#define INFINITE 0xFFFFFFFF
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define WAIT_OBJECT_0 0
#define WAIT_ABANDONED_0 0x80u
#define WAIT_IO_COMPLETION 0xC0u
#define WAIT_TIMEOUT 258
#define INVALID_HANDLE_VALUE ((HANDLE)-1)

#define GPTR 0x40
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define MEM_RELEASE 0x8000
#define PAGE_READONLY 2
#define PAGE_READWRITE 4

#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_FLAG_NO_BUFFERING 0x20000000
#define FILE_FLAG_RANDOM_ACCESS 0x10000000
#define FILE_FLAG_OVERLAPPED 0x40000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_SIZE ((DWORD)-1)
#define INVALID_SET_FILE_POINTER ((DWORD)-1)

typedef struct _SYSTEMTIME {
	WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME;
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;

typedef struct _OVERLAPPED {
	ULONG_PTR Internal, InternalHigh;
	DWORD Offset, OffsetHigh;
	HANDLE hEvent;
} OVERLAPPED;

#define HasOverlappedIoCompleted(overlapped) ((DWORD)(overlapped)->Internal != 0x103)

typedef struct _WIN32_FIND_DATAA {
	DWORD dwFileAttributes;
	FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD nFileSizeHigh, nFileSizeLow;
	DWORD dwReserved0, dwReserved1;
	CHAR cFileName[260];
	CHAR cAlternateFileName[14];
} WIN32_FIND_DATA;

// the host keeps its lock in the first word
typedef struct _RTL_CRITICAL_SECTION {
	ULONG_PTR lock[4];
	LONG LockCount, RecursionCount;
	HANDLE OwningThread;
} CRITICAL_SECTION;

typedef DWORD (* LPTHREAD_START_ROUTINE)(void * parameter);
typedef void (* LPOVERLAPPED_COMPLETION_ROUTINE)(DWORD error, DWORD bytes, OVERLAPPED * overlapped);

#ifdef __cplusplus
extern "C" {
#endif

DWORD GetLastError();
BOOL CloseHandle(HANDLE handle);

HANDLE CreateThread(void * security, DWORD stack, LPTHREAD_START_ROUTINE routine, void * parameter, DWORD flags, DWORD * id);
__declspec(noreturn) void ExitThread(DWORD code);
DWORD SuspendThread(HANDLE thread);
DWORD ResumeThread(HANDLE thread);
BOOL SetThreadPriority(HANDLE thread, int priority);
int GetThreadPriority(HANDLE thread);
BOOL SetThreadPriorityBoost(HANDLE thread, BOOL disable);
DWORD GetCurrentThreadId();
#define GetCurrentThread() ((HANDLE)-2)
void Sleep(DWORD milliseconds);
DWORD SleepEx(DWORD milliseconds, BOOL alertable);

HANDLE CreateEventA(void * security, BOOL manual, BOOL signaled, const char * name);
BOOL SetEvent(HANDLE event);
BOOL ResetEvent(HANDLE event);
DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds);
DWORD WaitForSingleObjectEx(HANDLE handle, DWORD milliseconds, BOOL alertable);
DWORD WaitForMultipleObjects(DWORD count, const HANDLE * handles, BOOL all, DWORD milliseconds);
DWORD WaitForMultipleObjectsEx(DWORD count, const HANDLE * handles, BOOL all, DWORD milliseconds, BOOL alertable);

void RtlInitializeCriticalSection(CRITICAL_SECTION * section);
void RtlEnterCriticalSection(CRITICAL_SECTION * section);
void RtlLeaveCriticalSection(CRITICAL_SECTION * section);
#define InitializeCriticalSection RtlInitializeCriticalSection
#define EnterCriticalSection RtlEnterCriticalSection
#define LeaveCriticalSection RtlLeaveCriticalSection
#define InterlockedExchange _InterlockedExchange

HANDLE GlobalAlloc(UINT flags, SIZE_T bytes);
HANDLE LocalFree(HANDLE block);
#define GlobalFree LocalFree
void * VirtualAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect);
BOOL VirtualFree(void * address, SIZE_T bytes, DWORD type);
BOOL VirtualProtect(void * address, SIZE_T bytes, DWORD protect, DWORD * old);
HANDLE GetProcessHeap();
void * RtlAllocateHeap(HANDLE heap, DWORD flags, SIZE_T bytes);
#define HeapAlloc RtlAllocateHeap
BOOL HeapFree(HANDLE heap, DWORD flags, void * block);
BOOL HeapDestroy(HANDLE heap);

HANDLE CreateFileA(const char * name, DWORD access, DWORD share, void * security, DWORD disposition, DWORD flags, HANDLE model);
BOOL ReadFile(HANDLE file, void * buffer, DWORD bytes, DWORD * done, OVERLAPPED * overlapped);
BOOL ReadFileEx(HANDLE file, void * buffer, DWORD bytes, OVERLAPPED * overlapped, LPOVERLAPPED_COMPLETION_ROUTINE routine);
BOOL WriteFile(HANDLE file, const void * buffer, DWORD bytes, DWORD * done, OVERLAPPED * overlapped);
BOOL FlushFileBuffers(HANDLE file);
DWORD GetFileSize(HANDLE file, DWORD * high);
DWORD SetFilePointer(HANDLE file, LONG distance, LONG * high, DWORD method);
BOOL SetFilePointerEx(HANDLE file, LARGE_INTEGER distance, LARGE_INTEGER * now, DWORD method);
BOOL SetFileAttributesA(const char * name, DWORD attributes);
BOOL DeleteFileA(const char * name);
BOOL CopyFileA(const char * from, const char * to, BOOL failIfExists);
BOOL CreateDirectoryA(const char * name, void * security);
HANDLE FindFirstFileA(const char * pattern, WIN32_FIND_DATA * data);
BOOL GetDiskFreeSpaceExA(const char * folder, ULARGE_INTEGER * mine, ULARGE_INTEGER * total, ULARGE_INTEGER * free);
#define CreateFile CreateFileA
#define SetFileAttributes SetFileAttributesA
#define DeleteFile DeleteFileA
#define CopyFile CopyFileA
#define CreateDirectory CreateDirectoryA
#define FindFirstFile FindFirstFileA
#define GetDiskFreeSpaceEx GetDiskFreeSpaceExA

DWORD GetTickCount();
BOOL QueryPerformanceCounter(LARGE_INTEGER * count);
BOOL QueryPerformanceFrequency(LARGE_INTEGER * frequency);
void GetLocalTime(SYSTEMTIME * time);

void OutputDebugStringA(const char * text);
int lstrlenA(const char * text);
int lstrcmpA(const char * a, const char * b);
int lstrcmpiA(const char * a, const char * b);
char * lstrcpyA(char * to, const char * from);
char * lstrcatA(char * to, const char * from);
int wsprintfA(char * out, const char * format, ...);
int wvsprintfA(char * out, const char * format, va_list arguments);
#define wsprintf wsprintfA
BOOL SetRect(RECT * rect, int left, int top, int right, int bottom);
BOOL CopyRect(RECT * to, const RECT * from);

// saves, pads, the dashboard

#define XC_AV_PACK_HDTV 1
#define XC_VIDEO_STANDARD_NTSC_M 1
#define XC_VIDEO_STANDARD_NTSC_J 2
#define XC_VIDEO_STANDARD_PAL_I 3
#define XC_VIDEO_FLAGS_HDTV_720p 2
#define XC_VIDEO_FLAGS_HDTV_1080i 4
#define XC_VIDEO_FLAGS_HDTV_480p 8
#define XC_VIDEO_FLAGS_PAL_60Hz 0x40
#define XLD_LAUNCH_DASHBOARD_MEMORY 2
#define XDEVICE_PORT0_MASK 1
#define XDEVICE_PORT1_MASK 2
#define XDEVICE_PORT2_MASK 4
#define XDEVICE_PORT3_MASK 8
#define XINPUT_GAMEPAD_DPAD_UP 0x1
#define XINPUT_GAMEPAD_DPAD_DOWN 0x2
#define XINPUT_GAMEPAD_DPAD_LEFT 0x4
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x8
#define XINPUT_GAMEPAD_START 0x10
#define XINPUT_GAMEPAD_BACK 0x20
#define XINPUT_GAMEPAD_LEFT_THUMB 0x40
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x80
#define XINPUT_GAMEPAD_MAX_CROSSTALK 30
#define XINPUT_DEVSUBTYPE_GC_GAMEPAD 0x1
#define XINPUT_DEVSUBTYPE_GC_GAMEPAD_ALT 0x2
#define XINPUT_DEVSUBTYPE_GC_WHEEL 0x10
#define XINPUT_DEVSUBTYPE_GC_ARCADE_STICK 0x20
#define XINPUT_DEVSUBTYPE_GC_DIGITAL_ARCADE_STICK 0x21
#define XINPUT_DEVSUBTYPE_GC_FLIGHT_STICK 0x30
#define XINPUT_DEVSUBTYPE_GC_SNOWBOARD 0x40

DWORD XCreateSaveGame(const char * drive, const WCHAR * name, DWORD disposition, DWORD flags, char * path, UINT size);
DWORD XDeleteSaveGame(const char * drive, const WCHAR * name);
DWORD XMountMUA(DWORD port, DWORD slot, char * drive);
DWORD XUnmountMU(DWORD port, DWORD slot);
DWORD XGetDiskSectorSizeA(const char * drive);
#define XGetDiskSectorSize XGetDiskSectorSizeA
DWORD XGetAVPack();
DWORD XGetVideoStandard();
DWORD XGetVideoFlags();
DWORD XGetAudioFlags();

typedef struct _XCALCSIG_SIGNATURE { BYTE Signature[20]; } XCALCSIG_SIGNATURE;
HANDLE XCalculateSignatureBegin(DWORD flags);
DWORD XCalculateSignatureUpdate(HANDLE signature, const BYTE * data, ULONG bytes);
DWORD XCalculateSignatureEnd(HANDLE signature, XCALCSIG_SIGNATURE * out);

typedef struct _LAUNCH_DATA { BYTE Data[3072]; } LAUNCH_DATA;
typedef struct _LD_LAUNCH_DASHBOARD {
	DWORD dwReason, dwContext, dwParameter1, dwParameter2;
	BYTE Reserved[3072 - 16];
} LD_LAUNCH_DASHBOARD;
#define LAUNCH_DATA_SIZE 3072
DWORD XLaunchNewImageA(const char * path, LAUNCH_DATA * data);
#define XLaunchNewImage XLaunchNewImageA

typedef struct _XPP_DEVICE_TYPE { ULONG Reserved[3]; } XPP_DEVICE_TYPE;
typedef struct _XDEVICE_PREALLOC_TYPE { XPP_DEVICE_TYPE * DeviceType; DWORD dwPreallocCount; } XDEVICE_PREALLOC_TYPE;
extern XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE, XDEVICE_TYPE_MEMORY_UNIT_TABLE;
#define XDEVICE_TYPE_GAMEPAD (&XDEVICE_TYPE_GAMEPAD_TABLE)

// pad data is packed by 1
#pragma pack(push, 1)
typedef struct _XINPUT_GAMEPAD {
	WORD wButtons;
	BYTE bAnalogButtons[8];
	SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
} XINPUT_GAMEPAD;
typedef struct _XINPUT_RUMBLE { WORD wLeftMotorSpeed, wRightMotorSpeed; } XINPUT_RUMBLE;
typedef struct _XINPUT_STATE { DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad; } XINPUT_STATE;
typedef struct _XINPUT_FEEDBACK_HEADER { DWORD dwStatus; HANDLE hEvent; BYTE Reserved[58]; } XINPUT_FEEDBACK_HEADER;
typedef struct _XINPUT_FEEDBACK { XINPUT_FEEDBACK_HEADER Header; XINPUT_RUMBLE Rumble; } XINPUT_FEEDBACK;
typedef struct _XINPUT_CAPABILITIES {
	BYTE SubType;
	WORD Reserved;
	struct { XINPUT_GAMEPAD Gamepad; } In;
	struct { XINPUT_RUMBLE Rumble; } Out;
} XINPUT_CAPABILITIES;
typedef struct _XINPUT_POLLING_PARAMETERS {
	BYTE fAutoPoll : 1, fInterruptOut : 1, ReservedMBZ1 : 6;
	BYTE bInputInterval, bOutputInterval, ReservedMBZ2;
} XINPUT_POLLING_PARAMETERS;
#pragma pack(pop)

void XInitDevices(DWORD count, XDEVICE_PREALLOC_TYPE * types);
DWORD XGetDevices(XPP_DEVICE_TYPE * type);
BOOL XGetDeviceChanges(XPP_DEVICE_TYPE * type, DWORD * insertions, DWORD * removals);
HANDLE XInputOpen(XPP_DEVICE_TYPE * type, DWORD port, DWORD slot, XINPUT_POLLING_PARAMETERS * polling);
void XInputClose(HANDLE pad);
DWORD XInputPoll(HANDLE pad);
DWORD XInputGetState(HANDLE pad, XINPUT_STATE * state);
DWORD XInputSetState(HANDLE pad, XINPUT_FEEDBACK * feedback);
DWORD XInputGetCapabilities(HANDLE pad, XINPUT_CAPABILITIES * capabilities);

#ifdef __cplusplus
}
#endif

// COM

#ifdef __cplusplus
struct IUnknown {
	virtual HRESULT QueryInterface(const IID & id, void ** object) = 0;
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;
};
struct IClassFactory : IUnknown {
	virtual HRESULT CreateInstance(IUnknown * outer, const IID & id, void ** object) = 0;
	virtual HRESULT LockServer(BOOL lock) = 0;
};
extern "C" const IID IID_IUnknown;
extern "C" const IID IID_IClassFactory;
extern "C" const GUID GUID_NULL;
#else
typedef struct IUnknown IUnknown;
#endif

#include <xtl_d3d8.h>
#include <xtl_dsound.h>
