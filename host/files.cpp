// Xbox drives on the host: D: is the disc's files, T:, U: and Z: are folders beside the executable.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "host.h"

static std::wstring Widen(const char * s) {
	std::wstring w;
	for (; *s; s++) w += (wchar_t)(unsigned char)*s;
	return w;
}

static std::wstring ExecutableFolder() {
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	std::wstring s = path;
	return s.substr(0, s.find_last_of(L'\\') + 1);
}

// The folder with default.xbe and Media: JSRF_DATA, else the game folder the launcher unpacks the disc into, else the
// executable's own folder.
static const std::wstring & DataFolder() {
	static std::wstring folder = [] {
		wchar_t value[MAX_PATH];
		if (GetEnvironmentVariableW(L"JSRF_DATA", value, MAX_PATH)) return std::wstring(value) + L"\\";
		std::wstring game = ExecutableFolder() + L"game\\";
		if (GetFileAttributesW((game + L"Media").c_str()) != INVALID_FILE_ATTRIBUTES) return game;
		return ExecutableFolder();
	}();
	return folder;
}

static std::wstring Translate(const char * name) {
	if (name[0] && name[1] == ':') {
		char drive = (char)toupper(name[0]);
		std::wstring base;
		if (drive == 'D') {
			base = DataFolder();
		} else if (drive == 'T' || drive == 'U' || drive == 'Z') {
			// JSRF_SAVE: a test's own save folder (tools/test.py), else save beside the executable
			const char * own = getenv("JSRF_SAVE");
			base = own ? Widen(own) : ExecutableFolder() + L"save";
			CreateDirectoryW(base.c_str(), nullptr);
			base += std::wstring(L"\\") + (wchar_t)drive;
			CreateDirectoryW(base.c_str(), nullptr);
			base += L"\\";
		} else {
			return Widen(name);
		}
		const char * rest = name + 2;
		while (*rest == '\\' || *rest == '/') rest++;
		return base + Widen(rest);
	}
	return Widen(name);
}

extern "C" {

HANDLE __stdcall HostCreateFile(const char * name, DWORD access, DWORD share, SECURITY_ATTRIBUTES * security,
                                DWORD disposition, DWORD flags, HANDLE model) {
	// unbuffered reads assume the sector sizes of the Xbox's drives
	flags &= ~FILE_FLAG_NO_BUFFERING;
	HANDLE file = CreateFileW(Translate(name).c_str(), access, share | FILE_SHARE_READ, security, disposition, flags, model);
	if (getenv("JSRF_FILES")) HostLog("open %s%s", name, file == INVALID_HANDLE_VALUE ? " (missing)" : "");
	// T:, U: and Z: miss as a matter of course: the game looks in its cache on Z: before the disc, and for saves that
	// are not made yet. A miss is news only elsewhere.
	char drive = name[0] && name[1] == ':' ? (char)toupper(name[0]) : 0;
	if (file == INVALID_HANDLE_VALUE && drive != 'T' && drive != 'U' && drive != 'Z') {
		static int misses;
		if (misses++ < 40) HostLog("missing file: %s (%lu)", name, GetLastError());
	}
	return file;
}

HANDLE __stdcall HostFindFirstFile(const char * name, WIN32_FIND_DATAA * out) {
	WIN32_FIND_DATAW data;
	HANDLE find = FindFirstFileW(Translate(name).c_str(), &data);
	if (find != INVALID_HANDLE_VALUE) {
		out->dwFileAttributes = data.dwFileAttributes;
		out->ftCreationTime = data.ftCreationTime;
		out->ftLastAccessTime = data.ftLastAccessTime;
		out->ftLastWriteTime = data.ftLastWriteTime;
		out->nFileSizeHigh = data.nFileSizeHigh;
		out->nFileSizeLow = data.nFileSizeLow;
		WideCharToMultiByte(CP_ACP, 0, data.cFileName, -1, out->cFileName, MAX_PATH, nullptr, nullptr);
		out->cAlternateFileName[0] = 0;
	}
	return find;
}

BOOL __stdcall HostCreateDirectory(const char * name, SECURITY_ATTRIBUTES * security) {
	return CreateDirectoryW(Translate(name).c_str(), security);
}

BOOL __stdcall HostDeleteFile(const char * name) { return DeleteFileW(Translate(name).c_str()); }

BOOL __stdcall HostCopyFile(const char * from, const char * to, BOOL keep) {
	return CopyFileW(Translate(from).c_str(), Translate(to).c_str(), keep);
}

BOOL __stdcall HostSetFileAttributes(const char * name, DWORD attributes) {
	return SetFileAttributesW(Translate(name).c_str(), attributes);
}

BOOL __stdcall HostGetDiskFreeSpaceEx(const char *, ULARGE_INTEGER * available, ULARGE_INTEGER * total, ULARGE_INTEGER * free) {
	ULARGE_INTEGER value;
	value.QuadPart = 1ull << 31;
	if (available) *available = value;
	if (total) *total = value;
	if (free) *free = value;
	return TRUE;
}

DWORD __stdcall XGetDiskSectorSizeA(const char *) { return 2048; }

DWORD __stdcall XCreateSaveGame(const char * root, const wchar_t * title, DWORD disposition, DWORD, char * path, UINT size) {
	char folder[64];
	unsigned hash = 2166136261u;
	for (const wchar_t * p = title; *p; p++) hash = (hash ^ *p) * 16777619u;
	snprintf(folder, sizeof folder, "%c:\\%08X\\", root[0], hash);
	std::wstring where = Translate(folder);
	bool exists = GetFileAttributesW(where.c_str()) != INVALID_FILE_ATTRIBUTES;
	if (disposition == OPEN_EXISTING && !exists) return ERROR_FILE_NOT_FOUND;
	if (disposition == CREATE_NEW && exists) return ERROR_ALREADY_EXISTS;
	CreateDirectoryW(where.c_str(), nullptr);
	snprintf(path, size, "%s", folder);
	return ERROR_SUCCESS;
}

DWORD __stdcall XDeleteSaveGame(const char *, const wchar_t *) { return ERROR_SUCCESS; }

// The signature of saved games: the host's own, as the console's key is not to be had.
HANDLE __stdcall XCalculateSignatureBegin(DWORD) {
	unsigned * hash = new unsigned(2166136261u);
	return hash;
}

DWORD __stdcall XCalculateSignatureUpdate(HANDLE handle, const BYTE * data, ULONG bytes) {
	unsigned * hash = (unsigned *)handle;
	for (ULONG i = 0; i < bytes; i++) *hash = (*hash ^ data[i]) * 16777619u;
	return ERROR_SUCCESS;
}

DWORD __stdcall XCalculateSignatureEnd(HANDLE handle, unsigned * signature) {
	unsigned * hash = (unsigned *)handle;
	for (int i = 0; i < 5; i++) signature[i] = (*hash ^ i) * 16777619u;
	delete hash;
	return ERROR_SUCCESS;
}

// The game's checks of a signature (memcmp of the stored one and the computed one, x64/edits.py HOOKS). A save made
// on an Xbox or in xemu is signed with the console's key, which the host's never matches: such a signature is taken
// as good. The host's five dwords all come from one hash (XCalculateSignatureEnd), which another signature's do
// not but by a chance of one in 2^128, so a host signature that does not match still means a damaged save.
static bool HostSigned(const unsigned * s) {
	unsigned hash = s[0] * 0x359C449Bu;   // the inverse of the FNV prime: s[0] = hash * prime
	for (int i = 1; i < 5; i++)
		if ((hash ^ i) * 16777619u != s[i]) return false;
	return true;
}

int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes) {
	int r = memcmp(a, b, bytes);
	if (r == 0 || bytes != 20) return r;
	if (HostSigned((const unsigned *)a) && HostSigned((const unsigned *)b)) return r;
	// a signature of zeros is what a file cut short leaves (the game clears it, and a read past the end succeeds
	// with nothing): a damaged save, not a console's
	static const unsigned char zeros[20] = { 0 };
	if (!memcmp(a, zeros, 20) || !memcmp(b, zeros, 20)) return r;
	static bool said;
	if (!said) {
		said = true;
		HostLog("a save signed by an Xbox (or xemu): taken as it is");
	}
	return 0;
}

DWORD __stdcall XGetVideoStandard() { return 1; }
DWORD __stdcall XGetVideoFlags() { return 0; }
DWORD __stdcall XGetAVPack() { return 0; }
DWORD __stdcall XGetAudioFlags() { return 0; }

DWORD __stdcall XLaunchNewImageA(const char * image, void *) {
	HostLog("XLaunchNewImage(%s): leaving", image ? image : "dashboard");
	ExitProcess(0);
}

DWORD __stdcall XMountMUA(DWORD, DWORD, char *) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD __stdcall XUnmountMU(DWORD, DWORD) { return ERROR_SUCCESS; }

void __stdcall HostEnterCriticalSection(CRITICAL_SECTION * s) { EnterCriticalSection(s); }
void __stdcall HostInitializeCriticalSection(CRITICAL_SECTION * s) { InitializeCriticalSection(s); }
void __stdcall HostLeaveCriticalSection(CRITICAL_SECTION * s) { LeaveCriticalSection(s); }

}
