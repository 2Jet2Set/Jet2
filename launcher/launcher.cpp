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

// from 100: 1 and 2 are IDOK and IDCANCEL, which the window proc takes as Play and close
enum { ID_RESOLUTION = 100, ID_FULLSCREEN, ID_LOGIC, ID_START, ID_CHARACTER, ID_FREELOOK,
       ID_PLAY, ID_AUTHENTIC, ID_MODERN, ID_DRAW };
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

// the draw distances offered, in percent of the original's; 0 is unlimited: nothing on the map is left out for being far
static const int s_draws[] = { 100, 150, 200, 300, 500, 1000, 0 };

struct Options {
	int width = 0, height = 0;
	bool fullscreen = false, freeLook = true;
	int logic = 60, start = START_INTROS, character = 0, draw = 100;
	bool authentic = false;   // the game as the Xbox ran it: jsrf_x86.exe, 640x480, 4:3, 60 Hz (host/video.h)
	std::vector<std::string> others;   // the lines of jsrf.ini the launcher does not set (freelook, ...), kept as they are
};

static std::wstring s_folder;
static std::vector<std::pair<int, int>> s_modes;
static HWND s_resolution, s_fullscreen, s_logic, s_start, s_character, s_freeLook, s_authentic, s_modern, s_modeText, s_draw, s_drawText;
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
		else if (!strcmp(line, "drawdistance")) o.draw = value;
		else if (!strcmp(line, "start")) o.start = value;
		else if (!strcmp(line, "character")) o.character = value;
		else if (!strcmp(line, "nointro")) noIntro = value != 0;
		else if (!strcmp(line, "freelook")) o.freeLook = value != 0;
		else if (!strcmp(line, "authentic")) o.authentic = value != 0;
		else {
			if (whole.empty() || whole.back() != '\n') whole += '\n';
			o.others.push_back(whole);
		}
	}
	fclose(file);
	if (noIntro >= 0) o.start = o.start > 0 ? o.start + 1 : noIntro ? START_TITLE : START_INTROS;
	return o;
}

static bool Write(const Options & o) {
	FILE * file = _wfopen((s_folder + L"jsrf.ini").c_str(), L"w");
	if (!file) return false;
	fprintf(file, "width=%d\nheight=%d\nfullscreen=%d\nlogic=%d\ndrawdistance=%d\nstart=%d\n"
	              "character=%d\nfreelook=%d\nauthentic=%d\n", o.width, o.height, o.fullscreen, o.logic,
	        o.draw, o.start, o.character, o.freeLook, o.authentic);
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

static void Play(HWND window) {
	if (!HaveGame()) {
		std::wstring disc = FindDisc();
		if (disc.empty()) disc = ChooseDisc(window);
		if (!disc.empty()) StartUnpack(window, disc, true);
		return;
	}
	Options o = Read();
	int pick = (int)SendMessageW(s_resolution, CB_GETCURSEL, 0, 0);
	o.width = s_modes[pick].first;
	o.height = s_modes[pick].second;
	o.fullscreen = SendMessageW(s_fullscreen, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.logic = s_logics[SendMessageW(s_logic, CB_GETCURSEL, 0, 0)];
	o.draw = s_draws[SendMessageW(s_draw, TBM_GETPOS, 0, 0)];
	o.start = (int)SendMessageW(s_start, CB_GETCURSEL, 0, 0);
	o.character = (int)SendMessageW(s_character, CB_GETCURSEL, 0, 0);
	o.freeLook = SendMessageW(s_freeLook, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.authentic = SendMessageW(s_authentic, BM_GETCHECK, 0, 0) == BST_CHECKED;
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

// The mode's description; Authentic fixes the resolution, the update rate, the camera and the intro: their controls are
// greyed while it is chosen
static void ShowAuthentic() {
	BOOL modern = SendMessageW(s_authentic, BM_GETCHECK, 0, 0) != BST_CHECKED;
	SetWindowTextW(s_modeText, modern
		? L"x64 port: any resolution, up to 240 Hz, freelook."
		: L"Original x86 code: 640x480, logic tied to framerate (60 Hz cap).");
	for (HWND c : { s_resolution, s_freeLook, s_logic, s_draw }) EnableWindow(c, modern);
}

// The draw distance's slider position as text
static void ShowDraw() {
	int draw = s_draws[SendMessageW(s_draw, TBM_GETPOS, 0, 0)];
	wchar_t text[32];
	if (draw == 0) wcscpy(text, L"Unlimited");
	else if (draw == 100) wcscpy(text, L"1x (original)");
	else swprintf(text, 32, L"%gx", draw / 100.0);
	SetWindowTextW(s_drawText, text);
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
		if ((HWND)lparam == s_draw) ShowDraw();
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

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t *, int show) {
	SetProcessDPIAware();
	INITCOMMONCONTROLSEX controls = { sizeof controls, ICC_PROGRESS_CLASS };
	InitCommonControlsEx(&controls);
	s_folder = Folder();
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
	RECT rect = { 0, 0, px(360), px(376) };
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
	s_fullscreen = control(L"BUTTON", L"Fullscreen", BS_AUTOCHECKBOX | WS_TABSTOP, 120, 130, 224, 20, ID_FULLSCREEN);
	control(L"STATIC", L"Update rate", 0, 16, 167, 100, 20, 0);
	s_logic = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 164, 224, 300, ID_LOGIC);
	control(L"STATIC", L"Logic ticks per second, one frame each. Game speed is unchanged.", 0,
	        120, 192, 224, 34, 0);
	control(L"STATIC", L"Draw distance", 0, 16, 239, 100, 20, 0);
	s_draw = control(TRACKBAR_CLASSW, nullptr, TBS_AUTOTICKS | WS_TABSTOP, 114, 236, 140, 26, ID_DRAW);
	s_drawText = control(L"STATIC", nullptr, 0, 258, 239, 86, 20, 0);
	control(L"STATIC", L"Start in", 0, 16, 273, 100, 20, 0);
	s_start = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 270, 224, 400, ID_START);
	control(L"STATIC", L"Character", 0, 16, 307, 100, 20, 0);
	s_character = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 120, 304, 224, 300, ID_CHARACTER);
	s_status = control(L"STATIC", nullptr, 0, 16, 336, 236, 36, 0);
	s_progress = control(PROGRESS_CLASSW, nullptr, 0, 16, 341, 236, 20, 0);
	ShowWindow(s_progress, SW_HIDE);
	SendMessageW(s_progress, PBM_SETRANGE32, 0, 1000);
	s_play = control(L"BUTTON", L"Play", BS_DEFPUSHBUTTON | WS_TABSTOP, 264, 338, 80, 26, ID_PLAY);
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
	SendMessageW(s_freeLook, BM_SETCHECK, o.freeLook ? BST_CHECKED : BST_UNCHECKED, 0);
	int logic = 0;
	for (int i = 0; i < (int)(sizeof s_logics / sizeof *s_logics); i++) {
		wchar_t text[32];
		swprintf(text, 32, s_logics[i] == 60 ? L"%d Hz (original)" : L"%d Hz", s_logics[i]);
		SendMessageW(s_logic, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_logics[i] == o.logic) logic = i;
	}
	SendMessageW(s_logic, CB_SETCURSEL, logic, 0);
	int draws = (int)(sizeof s_draws / sizeof *s_draws), draw = 0;
	for (int i = 0; i < draws; i++) if (s_draws[i] == o.draw) draw = i;
	SendMessageW(s_draw, TBM_SETRANGE, TRUE, MAKELPARAM(0, draws - 1));
	SendMessageW(s_draw, TBM_SETPOS, TRUE, draw);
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
