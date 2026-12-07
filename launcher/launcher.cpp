// launcher.exe: picks the resolution, freelook, fullscreen and update rate, writes them to jsrf.ini and starts
// jsrf.exe beside it (or jsrf_x86.exe, the Authentic mode), at the title or straight in a stage (JSRF_START, see host/start.cpp). The first time, it unpacks
// the player's disc image into the game folder beside it, which host/files.cpp reads as the disc.
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' " \
                        "processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "urlmon.lib")
#include <urlmon.h>
#include <wininet.h>

// from 100: 1 and 2 are IDOK and IDCANCEL, which the window proc takes as Play and close
enum { ID_RESOLUTION = 100, ID_FULLSCREEN, ID_LOGIC, ID_START, ID_CHARACTER, ID_FREELOOK,
       ID_PLAY, ID_AUTHENTIC, ID_MODERN, ID_DRAW, ID_NOFOG, ID_OBJECTS, ID_VISIBILITY, ID_ANISOTROPY, ID_RENDERER, ID_INPUTLOG };
// from the unpacking thread: progress in tenths of a percent, then the end with an error message or none
enum { WM_UNPACK_PROGRESS = WM_APP, WM_UNPACK_DONE };

// Where to start: the intros (the whole boot, as the Xbox's), the title screen, or the first mission (chapter, mission)
// set in each stage, the stages in the order of the game's own table of their names; mission N of chapter C is
// Media\Mission\mssnCCNN.bin, whose first word is the stage.
struct Start { const wchar_t * name; int chapter, mission; };
enum { START_INTROS, START_TITLE, START_STAGES };
static const Start s_starts[] = {
	{ L"Intros", 0, 0 },
	{ L"Title screen", 0, 0 },
	{ L"Garage", 1, 0 },
	{ L"Shibuya Terminal", 1, 20 },
	{ L"Chuo Street", 2, 30 },
	{ L"Dogenzaka Hill", 1, 10 },
	{ L"Hikage Street", 4, 50 },
	{ L"Rokkaku-dai Heights", 2, 40 },
	{ L"Tokyo Underground Sewage Facility", 3, 60 },
	{ L"Kibogaoka Hill", 4, 60 },
	{ L"The bottom point of Sewage Facility", 3, 70 },
	{ L"The fortified residential zone", 7, 50 },
	{ L"99th Street", 2, 50 },
	{ L"Sky Dinosaurian Square", 6, 60 },
	{ L"The future site of Rokkaku Expo Stadium", 5, 10 },
	{ L"Highway Zero", 4, 80 },
	{ L"The skyscraper district and Pharaoh Park", 4, 70 },
};
static const wchar_t * s_characters[] = { L"Beat", L"Corn", L"Gum", L"Combo", L"Rhyth", L"Soda", L"Yoyo" };

// the game logic update rates offered, a second; the Xbox's is 60, and the game runs at the same speed at every one
static const int s_logics[] = { 60, 120, 240 };

// the distances offered, in units, the original's first: the draw distance (the far plane, past which nothing is drawn) and
// the object draw distance
static const int s_draws[] = { 5000, 10000, 15000, 22000 };
static const int s_objects[] = { 500, 1000, 2500, 5000, 10000, 22000 };
static const int DRAWS = (int)(sizeof s_draws / sizeof *s_draws), OBJECTS = (int)(sizeof s_objects / sizeof *s_objects);
// the anisotropic filtering offered: off, the original's, or 16x
static const int s_anisotropies[] = { 1, 16 };
static const int ANISOTROPIES = (int)(sizeof s_anisotropies / sizeof *s_anisotropies);

struct Options {
	int width = 0, height = 0;
	bool fullscreen = false, freeLook = true, noFog = false, visibilityList = true, vulkan = false;
	int logic = 60, start = START_INTROS, character = 0, draw = 5000, objects = 500, anisotropy = 16;
	bool inputLog = false;    // logs\*.jsrfinput: the session's input, to play it again (host/inputlog.cpp)
	bool authentic = false;   // the game as the Xbox ran it: jsrf_x86.exe, 640x480, 4:3, 60 Hz (host/video.h)
	std::vector<std::string> others;   // the lines of jsrf.ini the launcher does not set (freelook, ...), kept as they are
};

static std::wstring s_folder;
static std::vector<std::pair<int, int>> s_modes;

// The settings Authentic fixes, as the controls have them (indices into s_modes, s_logics, s_draws and s_objects)
struct ModernSettings {
	int resolution = 0, logic = 0, draw = 0, objects = 0, anisotropy = 0;
	bool freeLook = false, noFog = false, visibilityList = true;
};
static ModernSettings s_modernSettings;   // Modern's, kept while Authentic is chosen
static ModernSettings ShownSettings();
static HWND s_resolution, s_fullscreen, s_renderer, s_logic, s_start, s_character, s_freeLook, s_authentic, s_modern, s_modeText, s_draw, s_drawText, s_noFog, s_objectSlider, s_objectsText, s_visibility, s_anisotropy, s_inputLog;
static HWND s_play, s_status, s_progress;
static bool s_unpacking, s_playWhenUnpacked;

static std::wstring Folder() {
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	std::wstring s = path;
	return s.substr(0, s.find_last_of(L'\\') + 1);
}

static Options Read() {
	Options o;
	FILE * file = _wfopen((s_folder + L"jsrf.ini").c_str(), L"r");
	if (!file) return o;
	char line[128];
	int percent = -1;
	int noIntro = -1;   // an older launcher's "Skip intro" (its start had the title first, and no intros entry)
	while (fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		std::string whole = line;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) o.width = value;
		else if (!strcmp(line, "height")) o.height = value;
		else if (!strcmp(line, "widescreen")) { /* old setting; the picture now follows the selected resolution */ }
		else if (!strcmp(line, "fullscreen")) o.fullscreen = value != 0;
		else if (!strcmp(line, "interpolate") || !strcmp(line, "fps")) { /* smooth motion, removed */ }
		else if (!strcmp(line, "logic")) o.logic = value;
		else if (!strcmp(line, "farplane")) o.draw = value;
		else if (!strcmp(line, "objectdistance")) o.objects = value;
		else if (!strcmp(line, "visibilitylist")) o.visibilityList = value != 0;
		else if (!strcmp(line, "drawdistance")) percent = value;   // v0.3's: percent of the original, 0 unlimited
		else if (!strcmp(line, "start")) o.start = value;
		else if (!strcmp(line, "character")) o.character = value;
		else if (!strcmp(line, "nointro")) noIntro = value != 0;
		else if (!strcmp(line, "freelook")) o.freeLook = value != 0;
		else if (!strcmp(line, "nofog")) o.noFog = value != 0;
		else if (!strcmp(line, "anisotropy")) o.anisotropy = value;
		else if (!strcmp(line, "authentic")) o.authentic = value != 0;
		else if (!strcmp(line, "inputlog")) o.inputLog = value != 0;
		else if (!strcmp(line, "renderer")) o.vulkan = !strncmp(equals + 1, "vulkan", 6);
		else {
			if (whole.empty() || whole.back() != '\n') whole += '\n';
			o.others.push_back(whole);
		}
	}
	fclose(file);
	if (percent >= 0) {   // v0.3's one distance: the objects' and the far plane's
		o.objects = percent ? percent * 5 : 22000;
		o.draw = percent ? percent * 50 : 22000;
	}
	// a distance between those offered takes the one below it
	int draw = o.draw, objects = o.objects == 2000 ? 2500 : o.objects;   // 2000 was offered before 2500
	o.draw = s_draws[0];
	for (int d : s_draws) if (d <= draw) o.draw = d;
	o.objects = s_objects[0];
	for (int d : s_objects) if (d <= objects) o.objects = d;
	if (noIntro >= 0) o.start = o.start > 0 ? o.start + 1 : noIntro ? START_TITLE : START_INTROS;
	return o;
}

static bool Write(const Options & o) {
	FILE * file = _wfopen((s_folder + L"jsrf.ini").c_str(), L"w");
	if (!file) return false;
	fprintf(file, "width=%d\nheight=%d\nfullscreen=%d\nlogic=%d\nfarplane=%d\nobjectdistance=%d\nvisibilitylist=%d\nstart=%d\n"
	              "character=%d\nfreelook=%d\nnofog=%d\nanisotropy=%d\nauthentic=%d\nrenderer=%s\ninputlog=%d\n", o.width, o.height, o.fullscreen,
	        o.logic, o.draw, o.objects, o.visibilityList, o.start, o.character, o.freeLook, o.noFog, o.anisotropy, o.authentic,
	        o.vulkan ? "vulkan" : "d3d11", o.inputLog);
	for (const std::string & line : o.others) fputs(line.c_str(), file);
	fclose(file);
	return true;
}

// The display's modes, smallest first, from 640x480 up; the desktop's own size is always among them.
static void FindModes() {
	DEVMODEW mode = { sizeof mode };
	for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &mode); i++)
		if (mode.dmPelsWidth >= 640 && mode.dmPelsHeight >= 480)
			s_modes.push_back({ (int)mode.dmPelsWidth, (int)mode.dmPelsHeight });
	s_modes.push_back({ GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) });
	s_modes.push_back({ 640, 480 });   // Authentic's
	std::sort(s_modes.begin(), s_modes.end());
	s_modes.erase(std::unique(s_modes.begin(), s_modes.end()), s_modes.end());
}

static bool IsFolder(const std::wstring & path) {
	DWORD attributes = GetFileAttributesW(path.c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// The game's files are where host/files.cpp looks for them: JSRF_DATA or the game folder.
static bool HaveGame() {
	return GetEnvironmentVariableW(L"JSRF_DATA", nullptr, 0) || IsFolder(s_folder + L"game\\Media");
}

// A disc image left beside the launcher, else none.
static std::wstring FindDisc() {
	WIN32_FIND_DATAW found;
	HANDLE search = FindFirstFileW((s_folder + L"*.iso").c_str(), &found);
	if (search == INVALID_HANDLE_VALUE) return L"";
	FindClose(search);
	return s_folder + found.cFileName;
}

static std::wstring ChooseDisc(HWND window) {
	wchar_t path[MAX_PATH] = L"";
	OPENFILENAMEW dialog = { sizeof dialog };
	dialog.hwndOwner = window;
	dialog.lpstrFilter = L"Disc images (*.iso)\0*.iso\0All files\0*.*\0";
	dialog.lpstrFile = path;
	dialog.nMaxFile = MAX_PATH;
	dialog.lpstrTitle = L"Choose your Jet Set Radio Future disc image";
	dialog.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
	return GetOpenFileNameW(&dialog) ? path : L"";
}

// An Xbox disc image (XDVDFS), read and never written. The file system starts at one of a few offsets: 0 in an image of
// the game partition alone, further in for an image of the whole disc.
struct DiscFile { std::wstring path; unsigned long long offset; DWORD size; };
static const unsigned SECTOR = 2048;

static bool ReadAt(HANDLE file, unsigned long long offset, void * buffer, DWORD size) {
	OVERLAPPED at = {};
	at.Offset = (DWORD)offset;
	at.OffsetHigh = (DWORD)(offset >> 32);
	DWORD read;
	return ReadFile(file, buffer, size, &read, &at) && read == size;
}

// A directory is a binary tree of entries: left and right child (in dwords), sector, size, attributes, name length, name.
static bool ReadDirectory(HANDLE file, unsigned long long base, DWORD sector, DWORD size, const std::wstring & prefix,
                          std::vector<DiscFile> & files, int depth) {
	if (!size) return true;
	if (depth > 32 || size > 16 << 20) return false;
	std::vector<unsigned char> table(size);
	if (!ReadAt(file, base + (unsigned long long)sector * SECTOR, table.data(), size)) return false;
	if (table[0] == 0xFF && table[1] == 0xFF) return true;  // an empty directory's sector of padding
	std::vector<size_t> pending = { 0 };
	std::vector<bool> seen(size / 4 + 1);
	while (!pending.empty()) {
		size_t at = pending.back();
		pending.pop_back();
		if (at + 14 > size || seen[at / 4]) return false;
		seen[at / 4] = true;
		unsigned short left, right;
		DWORD extent, length;
		memcpy(&left, &table[at], 2);
		memcpy(&right, &table[at + 2], 2);
		memcpy(&extent, &table[at + 4], 4);
		memcpy(&length, &table[at + 8], 4);
		unsigned char attributes = table[at + 12], nameLength = table[at + 13];
		if (!nameLength || at + 14 + nameLength > size) return false;
		std::wstring name;
		for (int i = 0; i < nameLength; i++) {
			char c = (char)table[at + 14 + i];
			if (c < 32 || c > 126 || strchr("\\/:*?\"<>|", c)) return false;
			name += (wchar_t)c;
		}
		if (name == L"." || name == L"..") return false;
		if (attributes & 0x10) {
			if (!ReadDirectory(file, base, extent, length, prefix + name + L"\\", files, depth + 1)) return false;
		} else {
			files.push_back({ prefix + name, base + (unsigned long long)extent * SECTOR, length });
		}
		if (right) pending.push_back(right * 4u);
		if (left) pending.push_back(left * 4u);
	}
	return true;
}

static bool ReadDisc(HANDLE file, std::vector<DiscFile> & files) {
	static const char magic[] = "MICROSOFT*XBOX*MEDIA";
	static const unsigned long long bases[] = { 0, 0x18300000, 0x0FD90000, 0x02080000 };
	for (unsigned long long base : bases) {
		unsigned char volume[SECTOR];
		if (!ReadAt(file, base + 32 * SECTOR, volume, SECTOR)) continue;
		if (memcmp(volume, magic, 20) || memcmp(volume + SECTOR - 20, magic, 20)) continue;
		DWORD sector, size;
		memcpy(&sector, volume + 20, 4);
		memcpy(&size, volume + 24, 4);
		return ReadDirectory(file, base, sector, size, L"", files, 0);
	}
	return false;
}

static bool MakeFolders(const std::wstring & path) {
	for (size_t slash = path.find(L'\\', 3); slash != std::wstring::npos; slash = path.find(L'\\', slash + 1)) {
		std::wstring folder = path.substr(0, slash);
		if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
	}
	return true;
}

// Copies every file of the disc into game.partial, which becomes game only once all of them are out, so an unpack cut
// short starts again. Returns why it failed, or null.
static const wchar_t * Unpack(const std::wstring & disc, HWND window) {
	HANDLE file = CreateFileW(disc.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN,
	                          nullptr);
	if (file == INVALID_HANDLE_VALUE) return L"Could not open the disc image.";
	std::vector<DiscFile> files;
	bool read = ReadDisc(file, files), xbe = false, media = false;
	unsigned long long total = 0, done = 0;
	for (const DiscFile & f : files) {
		xbe |= !_wcsicmp(f.path.c_str(), L"default.xbe");
		media |= !_wcsnicmp(f.path.c_str(), L"Media\\", 6);
		total += f.size;
	}
	const wchar_t * error = nullptr;
	ULARGE_INTEGER space;
	std::wstring partial = s_folder + L"game.partial\\";
	if (!read || !xbe || !media)
		error = L"That file is not a disc image of Jet Set Radio Future. It needs to be an Xbox ISO of the game.";
	else if (GetDiskFreeSpaceExW(s_folder.c_str(), &space, nullptr, nullptr) && space.QuadPart < total)
		error = L"There is not enough free disk space here to unpack the game.";
	std::vector<char> buffer(1 << 20);
	int shown = -1;
	for (size_t i = 0; !error && i < files.size(); i++) {
		std::wstring to = partial + files[i].path;
		HANDLE out = MakeFolders(to) ? CreateFileW(to.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr)
		                             : INVALID_HANDLE_VALUE;
		if (out == INVALID_HANDLE_VALUE) {
			error = L"Could not write the game's files. Move this folder somewhere you can write to, such as Documents.";
			break;
		}
		unsigned long long offset = files[i].offset;
		for (DWORD left = files[i].size; left;) {
			DWORD chunk = std::min<DWORD>(left, (DWORD)buffer.size()), written;
			if (!ReadAt(file, offset, buffer.data(), chunk)) {
				error = L"The disc image ends early. It may be incomplete; try copying it again.";
				break;
			}
			if (!WriteFile(out, buffer.data(), chunk, &written, nullptr) || written != chunk) {
				error = L"Could not write the game's files. The disk may be full.";
				break;
			}
			offset += chunk;
			left -= chunk;
			done += chunk;
			int now = (int)(done * 1000 / total);
			if (now != shown) PostMessageW(window, WM_UNPACK_PROGRESS, shown = now, 0);
		}
		CloseHandle(out);
	}
	CloseHandle(file);
	if (!error && !MoveFileW(partial.c_str(), (s_folder + L"game").c_str()))
		error = L"Could not finish unpacking. Rename the folder game.partial to game, or delete it and try again.";
	return error;
}

struct UnpackJob { std::wstring disc; HWND window; };

static DWORD WINAPI UnpackThread(void * parameter) {
	UnpackJob * job = (UnpackJob *)parameter;
	PostMessageW(job->window, WM_UNPACK_DONE, 0, (LPARAM)Unpack(job->disc, job->window));
	delete job;
	return 0;
}

static void ShowReady() {
	SetWindowTextW(s_status, HaveGame() ? L""
	                                    : L"Put your Jet Set Radio Future ISO in this folder, or drop it on this window.");
}

static void StartUnpack(HWND window, const std::wstring & disc, bool play) {
	if (s_unpacking) return;
	s_unpacking = true;
	s_playWhenUnpacked = play;
	EnableWindow(s_play, FALSE);
	ShowWindow(s_status, SW_HIDE);
	SendMessageW(s_progress, PBM_SETPOS, 0, 0);
	ShowWindow(s_progress, SW_SHOW);
	SetWindowTextW(window, L"Unpacking your disc image...");
	HANDLE thread = CreateThread(nullptr, 0, UnpackThread, new UnpackJob{ disc, window }, 0, nullptr);
	if (thread) CloseHandle(thread);
}

static ModernSettings ShownSettings() {
	ModernSettings m;
	m.resolution = (int)SendMessageW(s_resolution, CB_GETCURSEL, 0, 0);
	m.logic = (int)SendMessageW(s_logic, CB_GETCURSEL, 0, 0);
	m.draw = (int)SendMessageW(s_draw, TBM_GETPOS, 0, 0);
	m.objects = (int)SendMessageW(s_objectSlider, TBM_GETPOS, 0, 0);
	m.freeLook = SendMessageW(s_freeLook, BM_GETCHECK, 0, 0) == BST_CHECKED;
	m.noFog = SendMessageW(s_noFog, BM_GETCHECK, 0, 0) == BST_CHECKED;
	m.visibilityList = SendMessageW(s_visibility, BM_GETCHECK, 0, 0) == BST_CHECKED;
	m.anisotropy = (int)SendMessageW(s_anisotropy, CB_GETCURSEL, 0, 0);
	return m;
}

static void Play(HWND window) {
	if (!HaveGame()) {
		std::wstring disc = FindDisc();
		if (disc.empty()) disc = ChooseDisc(window);
		if (!disc.empty()) StartUnpack(window, disc, true);
		return;
	}
	Options o = Read();
	o.authentic = SendMessageW(s_authentic, BM_GETCHECK, 0, 0) == BST_CHECKED;
	ModernSettings m = o.authentic ? s_modernSettings : ShownSettings();
	o.width = s_modes[m.resolution].first;
	o.height = s_modes[m.resolution].second;
	o.logic = s_logics[m.logic];
	o.draw = s_draws[m.draw];
	o.objects = s_objects[m.objects];
	o.freeLook = m.freeLook;
	o.noFog = m.noFog;
	o.visibilityList = m.visibilityList;
	o.anisotropy = s_anisotropies[m.anisotropy];
	o.vulkan = SendMessageW(s_renderer, CB_GETCURSEL, 0, 0) == 1;
	o.fullscreen = SendMessageW(s_fullscreen, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.inputLog = SendMessageW(s_inputLog, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.start = (int)SendMessageW(s_start, CB_GETCURSEL, 0, 0);
	o.character = (int)SendMessageW(s_character, CB_GETCURSEL, 0, 0);
	if (!Write(o)) {
		MessageBoxW(window, L"Could not write jsrf.ini.", L"Jet Set Radio Future", MB_ICONERROR);
		return;
	}
	if (o.start >= START_STAGES) {
		wchar_t value[32];
		swprintf(value, 32, L"%d,%d,%d", s_starts[o.start].chapter, s_starts[o.start].mission, o.character);
		SetEnvironmentVariableW(L"JSRF_START", value);
	} else {
		SetEnvironmentVariableW(L"JSRF_START", o.start == START_TITLE ? L"title" : nullptr);
	}
	std::wstring name = o.authentic ? L"jsrf_x86.exe" : L"jsrf.exe";
	std::wstring exe = s_folder + name;
	STARTUPINFOW si = { sizeof si };
	PROCESS_INFORMATION pi;
	if (!CreateProcessW(exe.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr, s_folder.c_str(), &si, &pi)) {
		MessageBoxW(window, (L"Could not start " + name + L".").c_str(), L"Jet Set Radio Future", MB_ICONERROR);
		return;
	}
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	DestroyWindow(window);
}

// The mode's description; Authentic fixes the resolution, the update rate, the camera, the distances, the fog and the
// visibility list: their controls show the original's, greyed, while it is chosen, and choosing Modern again brings back
// what they were
static void ShowDraw();

static void SetSettings(const ModernSettings & m) {
	SendMessageW(s_resolution, CB_SETCURSEL, m.resolution, 0);
	SendMessageW(s_logic, CB_SETCURSEL, m.logic, 0);
	SendMessageW(s_draw, TBM_SETPOS, TRUE, m.draw);
	SendMessageW(s_objectSlider, TBM_SETPOS, TRUE, m.objects);
	SendMessageW(s_freeLook, BM_SETCHECK, m.freeLook ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_noFog, BM_SETCHECK, m.noFog ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_visibility, BM_SETCHECK, m.visibilityList ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_anisotropy, CB_SETCURSEL, m.anisotropy, 0);
	ShowDraw();
}

static void ShowAuthentic() {
	static bool showing;   // the controls show Authentic's settings
	bool authentic = SendMessageW(s_authentic, BM_GETCHECK, 0, 0) == BST_CHECKED;
	if (authentic && !showing) {
		s_modernSettings = ShownSettings();
		ModernSettings original = {};
		for (size_t i = 0; i < s_modes.size(); i++)
			if (s_modes[i].first == 640 && s_modes[i].second == 480) original.resolution = (int)i;
		original.visibilityList = true;
		SetSettings(original);
	} else if (!authentic && showing) {
		SetSettings(s_modernSettings);
	}
	showing = authentic;
	SetWindowTextW(s_modeText, !authentic
		? L"x64 port: any resolution, up to 240 Hz, freelook."
		: L"Original x86 code: 640x480, logic tied to framerate (60 Hz cap).");
	for (HWND c : { s_resolution, s_freeLook, s_renderer, s_logic, s_draw, s_objectSlider, s_noFog, s_visibility, s_anisotropy })
		EnableWindow(c, !authentic);
}

// The draw distance's slider position as text
static void ShowDraw() {
	wchar_t text[32];
	int draw = s_draws[SendMessageW(s_draw, TBM_GETPOS, 0, 0)];
	swprintf(text, 32, draw == s_draws[0] ? L"%d (original)" : L"%d", draw);
	SetWindowTextW(s_drawText, text);
	int objects = s_objects[SendMessageW(s_objectSlider, TBM_GETPOS, 0, 0)];
	swprintf(text, 32, objects == s_objects[0] ? L"%d (original)" : L"%d", objects);
	SetWindowTextW(s_objectsText, text);
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
	switch (message) {
	case WM_COMMAND:
		if (LOWORD(wparam) == ID_PLAY || LOWORD(wparam) == IDOK) Play(window);
		else if (LOWORD(wparam) == IDCANCEL) DestroyWindow(window);
		else if (LOWORD(wparam) == ID_START && HIWORD(wparam) == CBN_SELCHANGE)
			EnableWindow(s_character, SendMessageW(s_start, CB_GETCURSEL, 0, 0) >= START_STAGES);
		else if (LOWORD(wparam) == ID_AUTHENTIC || LOWORD(wparam) == ID_MODERN) ShowAuthentic();
		return 0;
	case WM_HSCROLL:
		if ((HWND)lparam == s_draw || (HWND)lparam == s_objectSlider) ShowDraw();
		return 0;
	case WM_DROPFILES: {
		wchar_t path[MAX_PATH];
		if (DragQueryFileW((HDROP)wparam, 0, path, MAX_PATH)) {
			if (HaveGame()) MessageBoxW(window, L"The game is already unpacked. Press Play.", L"Jet Set Radio Future", MB_OK);
			else StartUnpack(window, path, false);
		}
		DragFinish((HDROP)wparam);
		return 0;
	}
	case WM_UNPACK_PROGRESS:
		SendMessageW(s_progress, PBM_SETPOS, wparam, 0);
		return 0;
	case WM_UNPACK_DONE:
		s_unpacking = false;
		SetWindowTextW(window, L"Jet Set Radio Future");
		ShowWindow(s_progress, SW_HIDE);
		ShowWindow(s_status, SW_SHOW);
		EnableWindow(s_play, TRUE);
		ShowReady();
		if (lparam) MessageBoxW(window, (const wchar_t *)lparam, L"Jet Set Radio Future", MB_ICONERROR);
		else if (s_playWhenUnpacked) Play(window);
		return 0;
	case WM_CTLCOLORSTATIC:
		return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
	case WM_CLOSE:
		if (s_unpacking) return 0;  // the unpack finishes first, or game.partial is left half written
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

// Updates: at start the launcher asks GitHub for the latest release; if its tag is newer than JET2PC_VERSION (the VERSION
// file, passed by build.py) it downloads the release zip and unpacks it over this folder with Windows' tar, then starts
// the new launcher. A running exe can't be overwritten but can be renamed, so launcher.exe goes to launcher.exe.old first
// (deleted at the next start). Skipped quietly when offline, when the game is running, or for a dev build (no version).
#ifndef JET2PC_VERSION
#define JET2PC_VERSION ""
#endif
#define JET2PC_W2(x) L##x
#define JET2PC_W(x) JET2PC_W2(x)
#define JET2PC_WVERSION JET2PC_W(JET2PC_VERSION)

static bool ParseVersion(const std::string & s, int v[3]) {
	size_t i = s.find_first_of("0123456789");
	return i != std::string::npos && sscanf(s.c_str() + i, "%d.%d.%d", &v[0], &v[1], &v[2]) == 3;
}

static std::string JsonString(const std::string & json, const char * key, size_t from = 0) {
	size_t i = json.find(std::string("\"") + key + "\"", from);
	if (i == std::string::npos) return {};
	i = json.find('"', json.find(':', i) + 1);
	size_t j = json.find('"', i + 1);
	return i == std::string::npos || j == std::string::npos ? std::string() : json.substr(i + 1, j - i - 1);
}

static bool Writable(const std::wstring & path) {
	HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
	if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;
	CloseHandle(h);
	return true;
}

static int RunAndWait(std::wstring command) {
	STARTUPINFOW si = { sizeof si };
	PROCESS_INFORMATION pi;
	if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, s_folder.c_str(), &si, &pi))
		return -1;
	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD code = 1;
	GetExitCodeProcess(pi.hProcess, &code);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return (int)code;
}

// true when an update was installed and the new launcher started (this one should exit)
static bool Update() {
	std::wstring self = s_folder + L"launcher.exe";
	DeleteFileW((self + L".old").c_str());
	int have[3];
	if (!ParseVersion(JET2PC_VERSION, have)) return false;
	wchar_t temp[MAX_PATH];
	GetTempPathW(MAX_PATH, temp);
	std::wstring json = std::wstring(temp) + L"jet2pc_latest.json", zip = std::wstring(temp) + L"jet2pc_update.zip";
	DeleteUrlCacheEntryW(L"https://api.github.com/repos/2Jet2Set/Jet2PC/releases/latest");
	if (URLDownloadToFileW(nullptr, L"https://api.github.com/repos/2Jet2Set/Jet2PC/releases/latest", json.c_str(), 0, nullptr) != S_OK)
		return false;
	std::string text;
	if (FILE * f = _wfopen(json.c_str(), L"rb")) {
		char buffer[4096];
		size_t n;
		while ((n = fread(buffer, 1, sizeof buffer, f))) text.append(buffer, n);
		fclose(f);
	}
	DeleteFileW(json.c_str());
	std::string tag = JsonString(text, "tag_name");
	int latest[3];
	if (!ParseVersion(tag, latest) || !std::lexicographical_compare(have, have + 3, latest, latest + 3)) return false;
	std::string url;
	for (size_t i = 0; (i = text.find("\"browser_download_url\"", i)) != std::string::npos; i++) {
		std::string u = JsonString(text, "browser_download_url", i);
		if (u.size() > 4 && u.substr(u.size() - 4) == ".zip") { url = u; break; }
	}
	if (url.empty()) return false;
	// the game holds its exes open while it runs
	for (const wchar_t * exe : { L"jsrf.exe", L"jsrf_x86.exe" })
		if (!Writable(s_folder + exe)) return false;

	std::wstring wtag(tag.begin(), tag.end());
	if (MessageBoxW(nullptr, (L"Jet2PC " + wtag + L" is out (you have v" JET2PC_WVERSION L").\n\nInstall it now? Your saves and settings are kept.").c_str(),
	                L"New update!", MB_YESNO | MB_ICONINFORMATION) != IDYES)
		return false;
	HWND note = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", (L"Updating Jet2PC to " + std::wstring(tag.begin(), tag.end()) + L"...").c_str(),
	                            WS_POPUP | WS_BORDER | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, GetSystemMetrics(SM_CXSCREEN) / 2 - 160,
	                            GetSystemMetrics(SM_CYSCREEN) / 2 - 30, 320, 60, nullptr, nullptr, nullptr, nullptr);
	UpdateWindow(note);
	bool ok = URLDownloadToFileW(nullptr, std::wstring(url.begin(), url.end()).c_str(), zip.c_str(), 0, nullptr) == S_OK;
	if (ok) {
		ok = MoveFileExW(self.c_str(), (self + L".old").c_str(), MOVEFILE_REPLACE_EXISTING);
		if (ok && RunAndWait(L"tar.exe -xf \"" + zip + L"\" -C \"" + s_folder.substr(0, s_folder.size() - 1) + L"\"") != 0) {
			ok = false;
		}
		if (!ok && GetFileAttributesW(self.c_str()) == INVALID_FILE_ATTRIBUTES)
			MoveFileExW((self + L".old").c_str(), self.c_str(), 0);
	}
	DeleteFileW(zip.c_str());
	DestroyWindow(note);
	if (!ok) {
		MessageBoxW(nullptr, L"The update could not be installed; starting this version.", L"Jet2PC", MB_ICONWARNING);
		return false;
	}
	STARTUPINFOW si = { sizeof si };
	PROCESS_INFORMATION pi;
	std::wstring command = L"\"" + self + L"\"";
	if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, s_folder.c_str(), &si, &pi)) return false;
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return true;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t *, int show) {
	SetProcessDPIAware();
	INITCOMMONCONTROLSEX controls = { sizeof controls, ICC_PROGRESS_CLASS };
	InitCommonControlsEx(&controls);
	s_folder = Folder();
	if (Update()) return 0;
	FindModes();
	Options o = Read();
	if (!o.width) {
		o.width = GetSystemMetrics(SM_CXSCREEN);
		o.height = GetSystemMetrics(SM_CYSCREEN);
	}

	HDC screen = GetDC(nullptr);
	int dpi = GetDeviceCaps(screen, LOGPIXELSY);
	ReleaseDC(nullptr, screen);
	auto px = [dpi](int n) { return MulDiv(n, dpi, 96); };
	NONCLIENTMETRICSW metrics = { sizeof metrics };
	SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
	HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);

	WNDCLASSW wc = {};
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = instance;
	wc.lpszClassName = L"jsrf launcher";
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
	wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
	RegisterClassW(&wc);
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	RECT rect = { 0, 0, px(360), px(470) };
	AdjustWindowRect(&rect, style, FALSE);
	int w = rect.right - rect.left, h = rect.bottom - rect.top;
	HWND window = CreateWindowW(wc.lpszClassName, L"Jet Set Radio Future", style, (GetSystemMetrics(SM_CXSCREEN) - w) / 2,
	                            (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, nullptr, nullptr, instance, nullptr);

	auto control = [&](const wchar_t * cls, const wchar_t * text, DWORD more, int x, int y, int cx, int cy, int id) {
		HWND c = CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | more, px(x), px(y), px(cx), px(cy), window,
		                       (HMENU)(INT_PTR)id, instance, nullptr);
		SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
		return c;
	};
	control(L"STATIC", L"Mode", 0, 16, 17, 100, 20, 0);
	s_modern = control(L"BUTTON", L"Modern", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 120, 14, 100, 20, ID_MODERN);
	s_authentic = control(L"BUTTON", L"Authentic", BS_AUTORADIOBUTTON, 224, 14, 120, 20, ID_AUTHENTIC);
	s_modeText = control(L"STATIC", nullptr, 0, 120, 36, 224, 32, 0);
	control(L"STATIC", L"Resolution", 0, 16, 75, 100, 20, 0);
	s_resolution = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 72, 224, 300, ID_RESOLUTION);
	s_freeLook = control(L"BUTTON", L"Freelook (right stick camera)", BS_AUTOCHECKBOX | WS_TABSTOP, 120, 106, 224, 20, ID_FREELOOK);
	control(L"STATIC", L"Renderer", 0, 16, 133, 100, 20, 0);
	s_renderer = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 130, 132, 180, ID_RENDERER);
	s_fullscreen = control(L"BUTTON", L"Fullscreen", BS_AUTOCHECKBOX | WS_TABSTOP, 262, 133, 82, 20, ID_FULLSCREEN);
	control(L"STATIC", L"Update rate", 0, 16, 167, 100, 20, 0);
	s_logic = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 164, 224, 300, ID_LOGIC);
	control(L"STATIC", L"Logic ticks per second, one frame each. Game speed is unchanged.", 0,
	        120, 192, 224, 34, 0);
	control(L"STATIC", L"Draw distance", 0, 16, 239, 100, 20, 0);
	s_draw = control(TRACKBAR_CLASSW, nullptr, TBS_AUTOTICKS | WS_TABSTOP, 114, 236, 140, 26, ID_DRAW);
	s_drawText = control(L"STATIC", nullptr, 0, 258, 239, 86, 20, 0);
	control(L"STATIC", L"Object draw distance", 0, 16, 267, 100, 30, 0);
	s_objectSlider = control(TRACKBAR_CLASSW, nullptr, TBS_AUTOTICKS | WS_TABSTOP, 114, 270, 140, 26, ID_OBJECTS);
	s_objectsText = control(L"STATIC", nullptr, 0, 258, 273, 86, 20, 0);
	s_noFog = control(L"BUTTON", L"No fog", BS_AUTOCHECKBOX | WS_TABSTOP, 120, 302, 84, 20, ID_NOFOG);
	s_visibility = control(L"BUTTON", L"Use visibility list", BS_AUTOCHECKBOX | WS_TABSTOP, 208, 302, 136, 20, ID_VISIBILITY);
	s_inputLog = control(L"BUTTON", L"Input logging", BS_AUTOCHECKBOX | WS_TABSTOP, 16, 302, 100, 20, ID_INPUTLOG);
	control(L"STATIC", L"Anisotropic filtering", 0, 16, 327, 100, 30, 0);
	s_anisotropy = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 330, 224, 300, ID_ANISOTROPY);
	control(L"STATIC", L"Start in", 0, 16, 367, 100, 20, 0);
	s_start = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 364, 224, 400, ID_START);
	control(L"STATIC", L"Character", 0, 16, 401, 100, 20, 0);
	s_character = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 398, 224, 300, ID_CHARACTER);
	s_status = control(L"STATIC", nullptr, 0, 16, 430, 236, 36, 0);
	s_progress = control(PROGRESS_CLASSW, nullptr, 0, 16, 435, 236, 20, 0);
	ShowWindow(s_progress, SW_HIDE);
	SendMessageW(s_progress, PBM_SETRANGE32, 0, 1000);
	s_play = control(L"BUTTON", L"Play", BS_DEFPUSHBUTTON | WS_TABSTOP, 264, 432, 80, 26, ID_PLAY);
	DragAcceptFiles(window, TRUE);
	ShowReady();

	// the saved size, else the largest that fits in it
	int pick = 0;
	for (size_t i = 0; i < s_modes.size(); i++) {
		wchar_t text[32];
		swprintf(text, 32, L"%d x %d", s_modes[i].first, s_modes[i].second);
		SendMessageW(s_resolution, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_modes[i].first <= o.width && s_modes[i].second <= o.height) pick = (int)i;
	}
	SendMessageW(s_resolution, CB_SETCURSEL, pick, 0);
	SendMessageW(s_fullscreen, BM_SETCHECK, o.fullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_renderer, CB_ADDSTRING, 0, (LPARAM)L"D3D11");
	SendMessageW(s_renderer, CB_ADDSTRING, 0, (LPARAM)L"Vulkan");
	SendMessageW(s_renderer, CB_SETCURSEL, o.vulkan ? 1 : 0, 0);
	SendMessageW(s_freeLook, BM_SETCHECK, o.freeLook ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_noFog, BM_SETCHECK, o.noFog ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_visibility, BM_SETCHECK, o.visibilityList ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_inputLog, BM_SETCHECK, o.inputLog ? BST_CHECKED : BST_UNCHECKED, 0);
	int logic = 0;
	for (int i = 0; i < (int)(sizeof s_logics / sizeof *s_logics); i++) {
		wchar_t text[32];
		swprintf(text, 32, s_logics[i] == 60 ? L"%d Hz (original)" : L"%d Hz", s_logics[i]);
		SendMessageW(s_logic, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_logics[i] == o.logic) logic = i;
	}
	SendMessageW(s_logic, CB_SETCURSEL, logic, 0);
	int draw = 0;
	for (int i = 0; i < DRAWS; i++) if (s_draws[i] == o.draw) draw = i;
	SendMessageW(s_draw, TBM_SETRANGE, TRUE, MAKELPARAM(0, DRAWS - 1));
	SendMessageW(s_draw, TBM_SETPOS, TRUE, draw);
	int objects = 0;
	for (int i = 0; i < OBJECTS; i++) if (s_objects[i] == o.objects) objects = i;
	SendMessageW(s_objectSlider, TBM_SETRANGE, TRUE, MAKELPARAM(0, OBJECTS - 1));
	SendMessageW(s_objectSlider, TBM_SETPOS, TRUE, objects);
	int anisotropy = 0;
	for (int i = 0; i < ANISOTROPIES; i++) {
		wchar_t text[32];
		swprintf(text, 32, s_anisotropies[i] == 1 ? L"Off (original)" : L"%dx", s_anisotropies[i]);
		SendMessageW(s_anisotropy, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_anisotropies[i] <= o.anisotropy) anisotropy = i;
	}
	SendMessageW(s_anisotropy, CB_SETCURSEL, anisotropy, 0);
	ShowDraw();
	for (const Start & start : s_starts) SendMessageW(s_start, CB_ADDSTRING, 0, (LPARAM)start.name);
	for (const wchar_t * name : s_characters) SendMessageW(s_character, CB_ADDSTRING, 0, (LPARAM)name);
	int starts = (int)(sizeof s_starts / sizeof *s_starts), characters = (int)(sizeof s_characters / sizeof *s_characters);
	SendMessageW(s_start, CB_SETCURSEL, o.start >= 0 && o.start < starts ? o.start : 0, 0);
	SendMessageW(s_character, CB_SETCURSEL, o.character >= 0 && o.character < characters ? o.character : 0, 0);
	EnableWindow(s_character, o.start >= START_STAGES);
	SendMessageW(o.authentic ? s_authentic : s_modern, BM_SETCHECK, BST_CHECKED, 0);
	ShowAuthentic();

	ShowWindow(window, show);
	MSG message;
	while (GetMessageW(&message, nullptr, 0, 0)) {
		if (IsDialogMessageW(window, &message)) continue;
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
	return 0;
}
