// Maps the Xbox's drives to host folders. D: is the disc, U: and T: are save, Z: is cache. Saved graffiti go in
// mods\graffiti.
#include <windows.h>
#include <ctype.h>
#include <wctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include "host.h"
#include "net.h"
extern "C" void HostNetCancel(void);   // host/online.cpp
void HostFinishDrawing();               // host/device.cpp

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

// JSRF_DATA, else the launcher's game folder, else the executable's folder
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

std::wstring HostDataFolder() { return DataFolder(); }
void HostSyncGate();   // host/sync.cpp

std::wstring HostCustomMusicFile(int n);   // host/music.cpp

// Italian runs as the game's fifth language, Spanish. This swaps in the Italian files, which European discs have next
// to the Spanish ones. Paths are matched without the drive since the Z: cache uses the same ones.
extern "C" int HostLanguageChosen(void);   // host/window.cpp
static std::string ItalianFile(const char * rest) {
	static const char * const files[][2] = {
		{ "Media\\Mark\\List_spa.bin", "Media\\Mark\\List_ita.bin" }, { "Media\\Mark\\List_spa.dat", "Media\\Mark\\List_ita.dat" },
		{ "Media\\Mark\\tex_spa.dat", "Media\\Mark\\tex_ita.dat" }, { "Media\\Ending\\tex_Spa.dat", "Media\\Ending\\tex_Ita.dat" },
		{ "Media\\Disp\\SprNorm4.bin", "Media\\Disp\\SprNorm5.bin" }, { "Media\\Disp\\SprNorm4.dat", "Media\\Disp\\SprNorm5.dat" },
		{ "Media\\Garage\\Garage40.bin", "Media\\Garage\\Garage50.bin" }, { "Media\\Garage\\Garage40.dat", "Media\\Garage\\Garage50.dat" },
		{ "Media\\Garage\\Garage41.bin", "Media\\Garage\\Garage51.bin" }, { "Media\\Garage\\Garage41.dat", "Media\\Garage\\Garage51.dat" },
		{ "Media\\Title\\TitleS.bin", "Media\\Title\\TitleI.bin" }, { "Media\\Title\\TitleS.dat", "Media\\Title\\TitleI.dat" },
		{ "Media\\Title\\LogoS.dat", "Media\\Title\\LogoI.dat" },
	};
	if (HostLanguageChosen() == 5)
		for (const auto & file : files)
			if (!_stricmp(rest, file[0])) return file[1];
	return rest;
}

// JSRF_SAVE for tests, else save next to the executable
static const std::wstring & SaveFolder() {
	static std::wstring folder = [] {
		const char * own = getenv("JSRF_SAVE");
		std::wstring base = own ? Widen(own) : ExecutableFolder() + L"save";
		CreateDirectoryW(base.c_str(), nullptr);
		return base + L"\\";
	}();
	return folder;
}

std::wstring HostSaveFolder() { return SaveFolder(); }

// The game's cache of disc files, rebuilt when missing. Moved here from save\Z (before 0.9.11).
static const std::wstring & CacheFolder();
// Other players' models, downloaded (host/skins.cpp)
std::wstring HostNetFolder() {
	static std::wstring folder = [] {
		std::wstring f = CacheFolder() + L"net\\";
		CreateDirectoryW(f.c_str(), nullptr);
		return f;
	}();
	return folder;
}

static const std::wstring & CacheFolder() {
	static std::wstring folder = [] {
		std::wstring base = getenv("JSRF_SAVE") ? SaveFolder() + L"cache" : ExecutableFolder() + L"cache";
		std::wstring old = SaveFolder() + L"Z";
		if (GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES && GetFileAttributesW(base.c_str()) == INVALID_FILE_ATTRIBUTES)
			MoveFileExW(old.c_str(), base.c_str(), 0);
		CreateDirectoryW(base.c_str(), nullptr);
		return base + L"\\";
	}();
	return folder;
}

// Graffiti the player drew, one folder each. The game sees them as U:\$graffiti\.
static const std::wstring & GraffitiFolder() {
	static std::wstring folder = [] {
		std::wstring base = ExecutableFolder() + L"mods";
		if (getenv("JSRF_SAVE")) base = SaveFolder() + L"graffiti";
		else {
			CreateDirectoryW(base.c_str(), nullptr);
			base += L"\\graffiti";
		}
		CreateDirectoryW(base.c_str(), nullptr);
		return base + L"\\";
	}();
	return folder;
}

std::wstring HostGraffitiFolder() { return GraffitiFolder(); }

static const std::map<std::wstring, std::wstring> & ModFiles();
static std::wstring Translate(const char * name) {
	static bool ready = (ModFiles(), true);   // clear modded files from the cache before anything is read
	(void)ready;
	if (!_strnicmp(name, "U:\\$graffiti\\", 13)) return GraffitiFolder() + Widen(name + 13);
	// custom song N (host/music.cpp)
	if (!_strnicmp(name, "D:\\$custom\\", 11)) return HostCustomMusicFile(atoi(name + 11));
	// the disc's own file, whatever mods has: D:\$disc\Media\...
	if (!_strnicmp(name, "D:\\$disc\\", 9)) {
		// or its cached copy if it is missing (a ~ file marks an unfinished copy)
		std::wstring rest = Widen(name + 9), file = DataFolder() + rest, cached = CacheFolder() + rest;
		auto there = [](const std::wstring & path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; };
		return !there(file) && there(cached) && !there(cached + L"~") ? cached : file;
	}
	// another player's model (host/skins.cpp): D:\$net\<k>\<Name>.dat, or the disc's file if they sent none
	if (!_strnicmp(name, "D:\\$net\\", 8)) {
		const char * rest = name + 8, * slash = strchr(rest, '\\');
		unsigned k = (unsigned)atoi(rest);
		if (!slash || !k || k > 255 || strchr(slash + 1, '\\') || strstr(slash + 1, "..")) return L"";
		size_t length = strlen(slash + 1);
		bool bin = length > 4 && !_stricmp(slash + 1 + length - 4, ".bin");
		std::wstring file = HostNetFolder() + std::to_wstring(k) + (bin ? L"\\model.bin" : L"\\model.dat");
		if (GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) return file;
		return DataFolder() + L"Media\\Player\\" + Widen(slash + 1);
	}
	if (name[0] && name[1] == ':') {
		char drive = (char)toupper(name[0]);
		std::wstring base;
		if (drive == 'D') {
			base = DataFolder();
		} else if (drive == 'T' || drive == 'U') {
			base = SaveFolder();
		} else if (drive == 'Z') {
			base = CacheFolder();
		} else {
			return Widen(name);
		}
		const char * rest = name + 2;
		while (*rest == '\\' || *rest == '/') rest++;
		return base + Widen(ItalianFile(rest).c_str());
	}
	return Widen(name);
}

// Mods. Any file under mods (except music, graffiti, skins, textures) replaces the disc file with the same name, e.g.
// mods\characters\Cool Beat\Beat.dat. Names that are in several disc folders need the path from Media on. Z: caches
// disc files, so at startup delete the cached copies of modded files and of last run's (cache\mods.txt).
static std::wstring Lower(std::wstring s) {
	for (wchar_t & c : s) c = (wchar_t)towlower(c);
	return s;
}

static void ListFiles(const std::wstring & folder, const std::wstring & under, std::vector<std::wstring> & out, int depth = 0) {
	if (depth > 8) return;
	WIN32_FIND_DATAW found;
	HANDLE find = FindFirstFileW((folder + L"*").c_str(), &found);
	if (find == INVALID_HANDLE_VALUE) return;
	do {
		std::wstring name = found.cFileName;
		if (name == L"." || name == L".." || name[0] == L'.') continue;
		if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ListFiles(folder + name + L"\\", under + name + L"\\", out, depth + 1);
		else out.push_back(under + name);
	} while (FindNextFileW(find, &found));
	FindClose(find);
}

// Tests keep mods in their save folder
static const std::wstring & ModsFolder() {
	static std::wstring folder = getenv("JSRF_SAVE") ? SaveFolder() + L"mods\\" : ExecutableFolder() + L"mods\\";
	return folder;
}
std::wstring HostModsFolder() { return ModsFolder(); }   // host/skins.cpp, host/textures.cpp
void HostListFiles(const std::wstring & folder, std::vector<std::wstring> & out) { ListFiles(folder, L"", out); }

// Lower-case disc path (media\...) -> mod file
static const std::map<std::wstring, std::wstring> & ModFiles() {
	static std::map<std::wstring, std::wstring> found = [] {
		std::map<std::wstring, std::wstring> map;
		std::vector<std::wstring> disc, mods;
		ListFiles(DataFolder() + L"Media\\", L"media\\", disc);
		// every tail of every disc path (beat.dat, player\beat.dat, media\player\beat.dat); empty if not unique
		std::map<std::wstring, std::wstring> tails, names;
		auto add = [](std::map<std::wstring, std::wstring> & to, const std::wstring & key, const std::wstring & path) {
			auto it = to.find(key);
			if (it == to.end()) to[key] = path;
			else if (it->second != path) it->second.clear();
		};
		for (const std::wstring & path : disc) {
			std::wstring lower = Lower(path);
			for (size_t at = 0; at != std::wstring::npos; at = lower.find(L'\\', at + 1)) add(tails, lower.substr(at ? at + 1 : 0), lower);
			add(names, lower.substr(lower.find_last_of(L'\\') + 1), lower);
		}
		std::vector<std::pair<std::wstring, std::wstring>> lost;   // disc path, mod file that lost it
		ListFiles(ModsFolder(), L"", mods);
		std::sort(mods.begin(), mods.end());
		for (const std::wstring & rel : mods) {
			std::wstring lower = Lower(rel), top = lower.substr(0, lower.find(L'\\'));
			if (top == L"music" || top == L"graffiti" || top == L"skins" || top == L"textures" || lower.find(L"__macosx") != std::wstring::npos) continue;
			// the longest tail of the mod's path the disc has, so Media\Sounds\pv_rapid.dat still finds Sounds\SE's
			std::wstring disc;
			for (size_t at = 0; at != std::wstring::npos; at = lower.find(L'\\', at + 1)) {
				auto it = tails.find(lower.substr(at ? at + 1 : 0));
				if (it != tails.end()) { disc = it->second; break; }
			}
			// a renamed file (GOTHBis.dat, VENOMpv_p_jam.dat): the longest disc name it ends with
			std::wstring name = lower.substr(lower.find_last_of(L'\\') + 1);
			for (size_t at = 1; disc.empty() && at + 7 <= name.size(); at++) {
				auto it = names.find(name.substr(at));
				if (it != names.end()) disc = it->second;
			}
			if (disc.empty()) continue;
			if (map.count(disc)) {
				HostLog("mods: %ls is left out: %ls has that file already", rel.c_str(), map[disc].c_str());
				lost.push_back({ disc, rel });
				continue;
			}
			map[disc] = rel;
			HostLog("mods: %ls in place of the disc's %ls", rel.c_str(), disc.c_str());
		}
		// a model's .dat and .bin go together: when one of a mod's lost to another mod, its other half is left out too
		auto folder = [](const std::wstring & path) { return path.substr(0, path.find_last_of(L'\\') + 1); };
		for (auto & l : lost) {
			std::wstring other = l.first, ext = other.substr(other.size() - 4);
			if (ext != L".dat" && ext != L".bin") continue;
			other.replace(other.size() - 4, 4, ext == L".dat" ? L".bin" : L".dat");
			auto it = map.find(other);
			if (it == map.end() || folder(it->second) != folder(l.second)) continue;
			HostLog("mods: %ls is left out too", it->second.c_str());
			map.erase(it);
		}
		for (auto & m : map) m.second = ModsFolder() + m.second;
		std::wstring record = CacheFolder() + L"mods.txt";
		std::set<std::wstring> clear;
		if (FILE * file = _wfopen(record.c_str(), L"r")) {
			char line[1024];
			while (fgets(line, sizeof line, file)) {
				line[strcspn(line, "\r\n")] = 0;
				if (*line) clear.insert(Widen(line));
			}
			fclose(file);
		}
		for (auto & m : map) clear.insert(m.first);
		for (const std::wstring & path : clear)
			if (path.find(L"..") == std::wstring::npos) DeleteFileW((CacheFolder() + path).c_str());
		if (map.empty()) DeleteFileW(record.c_str());
		else if (FILE * file = _wfopen(record.c_str(), L"w")) {
			for (auto & m : map) {
				std::string narrow(m.first.begin(), m.first.end());
				fprintf(file, "%s\n", narrow.c_str());
			}
			fclose(file);
		}
		return map;
	}();
	return found;
}

// The mod file for a D: path, if any
static const std::wstring * ModFile(const char * name) {
	if (!name[0] || name[1] != ':' || toupper(name[0]) != 'D') return nullptr;
	const char * rest = name + 2;
	while (*rest == '\\' || *rest == '/') rest++;
	std::wstring key = Lower(Widen(ItalianFile(rest).c_str()));
	for (wchar_t & c : key) if (c == L'/') c = L'\\';
	auto it = ModFiles().find(key);
	return it == ModFiles().end() ? nullptr : &it->second;
}

static std::wstring TranslateRead(const char * name) {
	if (_strnicmp(name, "D:\\$net\\", 8))
		if (const std::wstring * mod = ModFile(name)) return *mod;
	return Translate(name);
}

// Whether a mod replaces this disc file (host/skins.cpp)
extern "C" int HostDiscFileModded(const char * name) { return ModFile(name) != nullptr; }

// Lets tests skip missions this disc does not have (host/start.cpp, JSRF_BLOCKING)
extern "C" int HostDiscFileExists(const char * name) {
	return GetFileAttributesW(TranslateRead(name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

static void * ReadWhole(const std::wstring & path, unsigned * size) {
	HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	if (file == INVALID_HANDLE_VALUE) return nullptr;
	DWORD bytes = GetFileSize(file, nullptr), done = 0;
	void * block = bytes && bytes != INVALID_FILE_SIZE ? malloc(bytes) : nullptr;
	if (block && (!ReadFile(file, block, bytes, &done, nullptr) || done != bytes)) { free(block); block = nullptr; }
	CloseHandle(file);
	if (block && size) *size = bytes;
	return block;
}

// Reads a whole disc file into malloc'd memory, NULL if missing
extern "C" void * HostDiscFileWhole(const char * name, unsigned * size) { return ReadWhole(TranslateRead(name), size); }
extern "C" void * HostDiscFileOriginal(const char * name, unsigned * size) { return ReadWhole(Translate(name), size); }

extern "C" void HostDiscFileFree(void * block) { free(block); }

// Length of an ADX stream in 60 Hz frames from its header, 0 if missing. Network sessions time the music with it.
extern "C" int HostStreamFrames(const char * name) {
	HANDLE file = CreateFileW(TranslateRead(name).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	if (file == INVALID_HANDLE_VALUE) return 0;
	unsigned char h[16] = {};
	DWORD done = 0;
	ReadFile(file, h, sizeof h, &done, nullptr);
	CloseHandle(file);
	unsigned rate = h[8] << 24 | h[9] << 16 | h[10] << 8 | h[11], samples = (unsigned)h[12] << 24 | h[13] << 16 | h[14] << 8 | h[15];
	if (done != sizeof h || h[0] != 0x80 || !rate) return 0;
	return (int)((double)samples * 60 / rate) + 1;
}

extern "C" {

HANDLE __stdcall HostCreateFile(const char * name, DWORD access, DWORD share, SECURITY_ATTRIBUTES * security,
                                DWORD disposition, DWORD flags, HANDLE model) {
	// unbuffered reads assume the sector sizes of the Xbox's drives
	flags &= ~FILE_FLAG_NO_BUFFERING;
	bool reading = !(access & GENERIC_WRITE) && disposition == OPEN_EXISTING;
	HANDLE file = CreateFileW((reading ? TranslateRead(name) : Translate(name)).c_str(), access, share | FILE_SHARE_READ, security, disposition, flags, model);
	if (getenv("JSRF_FILES")) HostLog("open %s%s", name, file == INVALID_HANDLE_VALUE ? " (missing)" : "");
	HostEvent("open %s%s", name, file == INVALID_HANDLE_VALUE ? " (missing)" : "");
	// the game probes T:, U: and Z: all the time, so only log misses elsewhere
	char drive = name[0] && name[1] == ':' ? (char)toupper(name[0]) : 0;
	if (file == INVALID_HANDLE_VALUE && drive != 'T' && drive != 'U' && drive != 'Z') {
		static int misses;
		if (misses++ < 40) HostLog("missing file: %s (%lu)", name, GetLastError());
	}
	return file;
}

HANDLE __stdcall HostFindFirstFile(const char * name, WIN32_FIND_DATAA * out) {
	WIN32_FIND_DATAW data;
	HANDLE find = FindFirstFileW(TranslateRead(name).c_str(), &data);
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

// In a network session the main thread's async reads finish before returning, so loads take the same number of ticks
// on every machine. Sound streams stay async.
BOOL __stdcall HostReadFile(HANDLE file, void * buffer, DWORD bytes, DWORD * done, OVERLAPPED * overlapped) {
	BOOL ok = ReadFile(file, buffer, bytes, done, overlapped);
	if (!ok && overlapped && GetLastError() == ERROR_IO_PENDING && net::Session() && net::MainThread()) {
		DWORD count;
		GetOverlappedResult(file, overlapped, &count, TRUE);
		SetLastError(ERROR_IO_PENDING);
	}
	return ok;
}

BOOL __stdcall HostWriteFile(HANDLE file, const void * buffer, DWORD bytes, DWORD * done, OVERLAPPED * overlapped) {
	BOOL ok = WriteFile(file, buffer, bytes, done, overlapped);
	if (!ok && overlapped && GetLastError() == ERROR_IO_PENDING && net::Session() && net::MainThread()) {
		DWORD count;
		GetOverlappedResult(file, overlapped, &count, TRUE);
		SetLastError(ERROR_IO_PENDING);
	}
	return ok;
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

// Versions up to 0.9.10 saved to save\U\HASH\, a hash of the save's title. Off Windows the hash read past the title
// (16-bit characters, 32-bit wchar_t), so every run made a new folder.
static std::wstring OldSaveFolder(const char16_t * title) {
	unsigned hash = 2166136261u;
	for (const char16_t * p = title; *p; p++) hash = (hash ^ *p) * 16777619u;
	wchar_t name[16];
	swprintf(name, 16, L"%08X", hash);
	return SaveFolder() + L"U\\" + name + L"\\";
}

// Moves an old save to save\JSRFDATA.SAV: from the title's folder, else the newest one
static void MoveOldSave(const std::wstring & old, const std::wstring & file) {
	const std::wstring name = L"JSRFDATA.SAV", drive = SaveFolder() + L"U\\";
	std::wstring from = old + name;
	if (GetFileAttributesW(from.c_str()) == INVALID_FILE_ATTRIBUTES) {
		from.clear();
		ULONGLONG newest = 0;
		WIN32_FIND_DATAW entry, found;
		HANDLE find = FindFirstFileW((drive + L"*").c_str(), &entry);
		if (find == INVALID_HANDLE_VALUE) return;
		do {
			if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || entry.cFileName[0] == L'.') continue;
			std::wstring candidate = drive + entry.cFileName + L"\\" + name;
			HANDLE one = FindFirstFileW(candidate.c_str(), &found);
			if (one == INVALID_HANDLE_VALUE) continue;
			FindClose(one);
			ULONGLONG time = ((ULONGLONG)found.ftLastWriteTime.dwHighDateTime << 32) | found.ftLastWriteTime.dwLowDateTime;
			if (found.nFileSizeLow > 20 && (from.empty() || time > newest)) { from = candidate; newest = time; }
		} while (FindNextFileW(find, &entry));
		FindClose(find);
		if (from.empty()) return;
	}
	if (!MoveFileExW(from.c_str(), file.c_str(), 0)) return;
	HostLog("save: moved an older version's save to save\\JSRFDATA.SAV");
	RemoveDirectoryW(from.substr(0, from.size() - name.size() - 1).c_str());   // only if empty
	RemoveDirectoryW(drive.c_str());
}

// Returns the folder for a save's title. The main save goes in the save folder, graffiti in mods\graffiti\TITLE\. A
// missing folder tells the game there is no save.
DWORD __stdcall XCreateSaveGame(const char * root, const char16_t * title, DWORD disposition, DWORD, char * path, UINT size) {
	static const char16_t game[] = u"JSRF Game Save Data";
	bool own = std::char_traits<char16_t>::length(title) == 19 && !memcmp(title, game, sizeof game);
	std::string folder = std::string(1, root[0]) + ":\\";
	std::wstring old = OldSaveFolder(title), where;
	bool exists;
	if (own) {
		where = SaveFolder();
		std::wstring file = where + L"JSRFDATA.SAV";
		if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES) MoveOldSave(old, file);
		HostSyncGate();   // fetch the save from a linked device first
		exists = GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES;
	} else {
		folder = "U:\\$graffiti\\";
		for (const char16_t * p = title; *p && folder.size() < 60; p++)
			folder += *p < 128 && (isalnum(*p) || *p == ' ' || *p == '-') ? (char)*p : '_';
		folder += "\\";
		where = Translate(folder.c_str());
		exists = GetFileAttributesW(where.c_str()) != INVALID_FILE_ATTRIBUTES;
		if (!exists && GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES) {
			exists = MoveFileExW(old.substr(0, old.size() - 1).c_str(), where.substr(0, where.size() - 1).c_str(), 0);
			RemoveDirectoryW((SaveFolder() + L"U").c_str());
		}
	}
	if (disposition == OPEN_EXISTING && !exists) return ERROR_FILE_NOT_FOUND;
	if (disposition == CREATE_NEW && exists) return ERROR_ALREADY_EXISTS;
	if (!own) CreateDirectoryW(where.c_str(), nullptr);
	snprintf(path, size, "%s", folder.c_str());
	return ERROR_SUCCESS;
}

DWORD __stdcall XDeleteSaveGame(const char *, const char16_t *) { return ERROR_SUCCESS; }

// We don't have the console's key, so saves get our own signature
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

// Replaces the game's signature memcmp (x64/edits.py HOOKS). Xbox and xemu saves are signed with the console's key,
// which we can't check, so accept them. Our own signature's five dwords all come from one hash, so a mismatch there
// still means a damaged save.
static bool HostSigned(const unsigned * s) {
	unsigned hash = s[0] * 0x359C449Bu;   // inverse of the FNV prime
	for (int i = 1; i < 5; i++)
		if ((hash ^ i) * 16777619u != s[i]) return false;
	return true;
}

int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes) {
	int r = memcmp(a, b, bytes);
	if (r == 0 || bytes != 20) return r;
	if (HostSigned((const unsigned *)a) && HostSigned((const unsigned *)b)) return r;
	// all zeros means a truncated file, not a console save
	static const unsigned char zeros[20] = { 0 };
	if (!memcmp(a, zeros, 20) || !memcmp(b, zeros, 20)) return r;
	static bool said;
	if (!said) {
		said = true;
		HostLog("loading a save signed by an Xbox or xemu");
	}
	return 0;
}

// Fits an event's dialogue (FileManager::readEvent) to the game's five languages. European discs have a sixth,
// Italian, in every table, which crashed the first subtitles. Layout: four words, lines per language, pages per line,
// text id, style, second box flag, wait, frames per page, then the text with "$r" after every page. Converts six to
// five in place, with Italian in Spanish's slot when it is the chosen language.
static bool DialogueFits(const unsigned char * s, size_t size, int languages, size_t * textAt) {
	if (size < (size_t)(4 + languages) * 4) return false;
	const unsigned * w = (const unsigned *)s;
	size_t lines = 0, pages = 0, at = 4 + languages;   // in words
	for (int i = 0; i < languages; i++) {
		if (w[4 + i] > 1024) return false;
		lines += w[4 + i];
	}
	if ((at + lines) * 4 > size) return false;
	for (size_t i = 0; i < lines; i++) {
		if (w[at + i] > 1024) return false;
		pages += w[at + i];
	}
	at += 5 * lines + pages;   // page counts, text ids, styles, second box flags, waits, page frames
	if (at * 4 > size) return false;
	size_t marks = 0;
	for (size_t i = at * 4; i + 1 < size; i++)
		if (s[i] == '$' && s[i + 1] == 'r') marks++, i++;
	*textAt = at * 4;
	return marks == pages;
}

// European dialogue counts a page's frames from when it begins (bit 2 of the fourth word), the game from when its
// text is fully written. Subtract the writing time so subtitles stay in sync with the voice.
static void DialoguePageHolds(unsigned char * s, size_t size, size_t textAt) {
	unsigned * w = (unsigned *)s;
	if (!(w[3] & 4)) return;
	w[3] &= ~4u;
	const unsigned delay = w[1];
	size_t lines = 0;
	for (int i = 0; i < 5; i++) lines += w[4 + i];
	const unsigned * pageCounts = w + 9;
	unsigned * frames = w + 9 + 5 * lines;
	size_t at = textAt, line = 0;
	for (int language = 0; language < 5; language++)
		for (unsigned j = 0; j < w[4 + language]; j++, line++)
			for (unsigned page = 0; page < pageCounts[line]; page++, frames++) {
				unsigned characters = 0;
				while (at + 1 < size && !(s[at] == '$' && s[at + 1] == 'r')) {
					if (s[at] == '$') at += 2;   // control code, not text
					else if (language == 0 && s[at] >= 0x81 && (s[at] <= 0x9F || s[at] >= 0xE0)) at += 2, characters++;   // Shift JIS
					else at++, characters++;
				}
				at += 2;
				unsigned writing = characters * delay;
				if (*frames) *frames = *frames > writing ? *frames - writing : 1;
			}
}

void __cdecl HostEventDialogue(void * section, unsigned size) {
	unsigned char * s = (unsigned char *)section;
	size_t text5, text6;
	if (DialogueFits(s, size, 5, &text5)) {
		DialoguePageHolds(s, size, text5);
		return;
	}
	if (!DialogueFits(s, size, 6, &text6)) return;
	const int kept[5] = { 0, 1, 2, 3, HostLanguageChosen() == 5 ? 5 : 4 };
	const unsigned * w = (const unsigned *)s;
	const unsigned * count = w + 4;
	size_t lines[6], first[6], pages[6], all = 0;   // lines per language, first line overall, pages
	for (int i = 0; i < 6; i++) first[i] = all, all += lines[i] = count[i];
	const unsigned * pageCounts = w + 10;
	for (int i = 0; i < 6; i++) {
		pages[i] = 0;
		for (size_t j = 0; j < lines[i]; j++) pages[i] += pageCounts[first[i] + j];
	}
	std::vector<unsigned> out(w, w + 4);
	auto append = [&out](const unsigned * from, size_t n) { out.insert(out.end(), from, from + n); };
	for (int i : kept) out.push_back(count[i]);
	const unsigned * table = w + 10;
	for (int t = 0; t < 5; t++, table += all)   // five tables with one value per line
		for (int i : kept) append(table + first[i], lines[i]);
	for (int i : kept)   // frames per page
		for (size_t j = 0; j < lines[i]; j++) {
			size_t skip = 0;
			for (size_t k = 0; k < first[i] + j; k++) skip += pageCounts[k];
			append(table + skip, pageCounts[first[i] + j]);
		}
	// each language's pages, with "$r" after each
	std::vector<unsigned char> text;
	size_t at = text6;
	for (int i = 0; i < 6; i++) {
		size_t from = at;
		for (size_t page = 0; page < pages[i]; page++) {
			while (!(s[at] == '$' && s[at + 1] == 'r')) at++;
			at += 2;
		}
		if (i < 4 || i == kept[4]) text.insert(text.end(), s + from, s + at);
	}
	text.insert(text.end(), s + at, s + size);   // what follows the last page
	size_t made = out.size() * 4;
	memcpy(s, out.data(), made);
	memcpy(s + made, text.data(), text.size());
	memset(s + made + text.size(), 0, size - made - text.size());
	DialoguePageHolds(s, size, made);
	static bool said;
	if (!said) {
		said = true;
		HostLog("event dialogue has six languages (European disc): converted to five%s", kept[4] == 5 ? ", Italian the fifth" : "");
	}
}

// Talks on USA and Japanese discs have no French, German or Spanish text, and the game crashed reading it. European
// discs have all languages in PTE000.bin, so use that if present.
extern "C" const char * HostTalkEventFile(const char * name) {
	static char own[64];
	char path[160];
	snprintf(path, sizeof path, "D:\\Media\\Event\\TalkEvent\\P%s", name);
	if (strlen(name) + 2 > sizeof own || !HostDiscFileExists(path)) return name;
	snprintf(own, sizeof own, "P%s", name);
	return own;
}

// The language to read a talk in, English if the file does not have the requested one. Converts six languages to five
// like events.
extern "C" int HostTalkEventLanguage(void * file, unsigned size, int language) {
	HostEventDialogue(file, size);
	const unsigned * count = (const unsigned *)file + 4;
	if (size < 9 * 4 || language < 0 || language > 4 || count[language] || !count[1]) return language;
	static bool said;
	if (!said) {
		said = true;
		HostLog("talk has no text for language %d: using English", language);
	}
	return 1;
}

DWORD __stdcall XGetVideoStandard() { return 1; }
DWORD __stdcall XGetVideoFlags() { return 0; }
DWORD __stdcall XGetAVPack() { return 0; }
DWORD __stdcall XGetAudioFlags() { return 0; }

DWORD __stdcall XLaunchNewImageA(const char * image, void *) {
	HostLog("XLaunchNewImage(%s): leaving", image ? image : "dashboard");
	HostNetCancel();
	HostFinishDrawing();
	HostLogEnded("the game left (XLaunchNewImage)");
	ExitProcess(0);
}

DWORD __stdcall XMountMUA(DWORD, DWORD, char *) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD __stdcall XUnmountMU(DWORD, DWORD) { return ERROR_SUCCESS; }

void __stdcall HostEnterCriticalSection(CRITICAL_SECTION * s) { EnterCriticalSection(s); }
void __stdcall HostInitializeCriticalSection(CRITICAL_SECTION * s) { InitializeCriticalSection(s); }
void __stdcall HostLeaveCriticalSection(CRITICAL_SECTION * s) { LeaveCriticalSection(s); }

}
