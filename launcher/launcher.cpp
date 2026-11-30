// launcher.exe: picks the resolution, widescreen, fullscreen and smooth motion, writes them to jsrf.ini and starts
// jsrf.exe beside it, at the title or straight in a stage (JSRF_START, see host/start.cpp).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' " \
                        "processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

enum { ID_RESOLUTION = 1, ID_WIDESCREEN, ID_FULLSCREEN, ID_INTERPOLATE, ID_FPS, ID_START, ID_CHARACTER, ID_NOINTRO, ID_PLAY };

// Where to start: the title, or the first mission (chapter, mission) set in each stage, the stages in the order of the
// game's own table of their names; mission N of chapter C is Media\Mission\mssnCCNN.bin, whose first word is the stage.
struct Start { const wchar_t * name; int chapter, mission; };
static const Start s_starts[] = {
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

// the frame limits offered for smooth motion, 0 for none
static const int s_limits[] = { 0, 60, 120, 144, 165, 240 };

struct Options {
	int width = 0, height = 0;
	bool widescreen = true, fullscreen = false, interpolate = false;
	int fps = 0, start = 0, character = 0;
	bool noIntro = false;
};

static std::wstring s_folder;
static std::vector<std::pair<int, int>> s_modes;
static HWND s_resolution, s_widescreen, s_fullscreen, s_interpolate, s_fps, s_start, s_character, s_noIntro;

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
	while (fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) o.width = value;
		else if (!strcmp(line, "height")) o.height = value;
		else if (!strcmp(line, "widescreen")) o.widescreen = value != 0;
		else if (!strcmp(line, "fullscreen")) o.fullscreen = value != 0;
		else if (!strcmp(line, "interpolate")) o.interpolate = value != 0;
		else if (!strcmp(line, "fps")) o.fps = value;
		else if (!strcmp(line, "start")) o.start = value;
		else if (!strcmp(line, "character")) o.character = value;
		else if (!strcmp(line, "nointro")) o.noIntro = value != 0;
	}
	fclose(file);
	return o;
}

static bool Write(const Options & o) {
	FILE * file = _wfopen((s_folder + L"jsrf.ini").c_str(), L"w");
	if (!file) return false;
	fprintf(file, "width=%d\nheight=%d\nwidescreen=%d\nfullscreen=%d\ninterpolate=%d\nfps=%d\nstart=%d\ncharacter=%d\n"
	              "nointro=%d\n", o.width, o.height, o.widescreen, o.fullscreen, o.interpolate, o.fps, o.start, o.character,
	        o.noIntro);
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

static void Play(HWND window) {
	Options o;
	int pick = (int)SendMessageW(s_resolution, CB_GETCURSEL, 0, 0);
	o.width = s_modes[pick].first;
	o.height = s_modes[pick].second;
	o.widescreen = SendMessageW(s_widescreen, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.fullscreen = SendMessageW(s_fullscreen, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.interpolate = SendMessageW(s_interpolate, BM_GETCHECK, 0, 0) == BST_CHECKED;
	o.fps = s_limits[SendMessageW(s_fps, CB_GETCURSEL, 0, 0)];
	o.start = (int)SendMessageW(s_start, CB_GETCURSEL, 0, 0);
	o.character = (int)SendMessageW(s_character, CB_GETCURSEL, 0, 0);
	o.noIntro = SendMessageW(s_noIntro, BM_GETCHECK, 0, 0) == BST_CHECKED;
	if (!Write(o)) {
		MessageBoxW(window, L"Could not write jsrf.ini.", L"Jet Set Radio Future", MB_ICONERROR);
		return;
	}
	if (o.start > 0) {
		wchar_t value[32];
		swprintf(value, 32, L"%d,%d,%d", s_starts[o.start].chapter, s_starts[o.start].mission, o.character);
		SetEnvironmentVariableW(L"JSRF_START", value);
	} else {
		SetEnvironmentVariableW(L"JSRF_START", nullptr);
	}
	SetEnvironmentVariableW(L"JSRF_NOINTRO", o.noIntro ? L"1" : nullptr);
	std::wstring exe = s_folder + L"jsrf.exe";
	STARTUPINFOW si = { sizeof si };
	PROCESS_INFORMATION pi;
	if (!CreateProcessW(exe.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr, s_folder.c_str(), &si, &pi)) {
		MessageBoxW(window, L"Could not start jsrf.exe.", L"Jet Set Radio Future", MB_ICONERROR);
		return;
	}
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	DestroyWindow(window);
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
	switch (message) {
	case WM_COMMAND:
		if (LOWORD(wparam) == ID_PLAY || LOWORD(wparam) == IDOK) Play(window);
		else if (LOWORD(wparam) == IDCANCEL) DestroyWindow(window);
		else if (LOWORD(wparam) == ID_FULLSCREEN)
			// fullscreen covers the whole display at its own size
			EnableWindow(s_resolution, SendMessageW(s_fullscreen, BM_GETCHECK, 0, 0) != BST_CHECKED);
		else if (LOWORD(wparam) == ID_INTERPOLATE)
			EnableWindow(s_fps, SendMessageW(s_interpolate, BM_GETCHECK, 0, 0) == BST_CHECKED);
		else if (LOWORD(wparam) == ID_START && HIWORD(wparam) == CBN_SELCHANGE)
			EnableWindow(s_character, SendMessageW(s_start, CB_GETCURSEL, 0, 0) > 0);
		return 0;
	case WM_CTLCOLORSTATIC:
		return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t *, int show) {
	SetProcessDPIAware();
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
	RECT rect = { 0, 0, px(360), px(294) };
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
	control(L"STATIC", L"Resolution", 0, 16, 19, 80, 20, 0);
	s_resolution = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 100, 16, 244, 300, ID_RESOLUTION);
	s_widescreen = control(L"BUTTON", L"Widescreen", BS_AUTOCHECKBOX | WS_TABSTOP, 100, 50, 244, 20, ID_WIDESCREEN);
	s_fullscreen = control(L"BUTTON", L"Fullscreen", BS_AUTOCHECKBOX | WS_TABSTOP, 100, 74, 244, 20, ID_FULLSCREEN);
	s_interpolate = control(L"BUTTON", L"Smooth motion", BS_AUTOCHECKBOX | WS_TABSTOP, 100, 98, 244, 20, ID_INTERPOLATE);
	control(L"STATIC", L"Frame limit", 0, 16, 129, 80, 20, 0);
	s_fps = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 100, 126, 244, 300, ID_FPS);
	control(L"STATIC", L"Start in", 0, 16, 163, 80, 20, 0);
	s_start = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 100, 160, 244, 400, ID_START);
	control(L"STATIC", L"Character", 0, 16, 197, 80, 20, 0);
	s_character = control(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 100, 194, 244, 300, ID_CHARACTER);
	s_noIntro = control(L"BUTTON", L"Skip intro", BS_AUTOCHECKBOX | WS_TABSTOP, 100, 226, 244, 20, ID_NOINTRO);
	control(L"BUTTON", L"Play", BS_DEFPUSHBUTTON | WS_TABSTOP, 264, 256, 80, 26, ID_PLAY);

	// the saved size, else the largest that fits in it
	int pick = 0;
	for (size_t i = 0; i < s_modes.size(); i++) {
		wchar_t text[32];
		swprintf(text, 32, L"%d x %d", s_modes[i].first, s_modes[i].second);
		SendMessageW(s_resolution, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_modes[i].first <= o.width && s_modes[i].second <= o.height) pick = (int)i;
	}
	SendMessageW(s_resolution, CB_SETCURSEL, pick, 0);
	SendMessageW(s_widescreen, BM_SETCHECK, o.widescreen ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessageW(s_fullscreen, BM_SETCHECK, o.fullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
	EnableWindow(s_resolution, !o.fullscreen);
	int limit = 0;
	for (int i = 0; i < (int)(sizeof s_limits / sizeof *s_limits); i++) {
		wchar_t text[32];
		if (s_limits[i]) swprintf(text, 32, L"%d fps", s_limits[i]);
		else wcscpy(text, L"None");
		SendMessageW(s_fps, CB_ADDSTRING, 0, (LPARAM)text);
		if (s_limits[i] == o.fps) limit = i;
	}
	SendMessageW(s_fps, CB_SETCURSEL, limit, 0);
	SendMessageW(s_interpolate, BM_SETCHECK, o.interpolate ? BST_CHECKED : BST_UNCHECKED, 0);
	EnableWindow(s_fps, o.interpolate);
	for (const Start & start : s_starts) SendMessageW(s_start, CB_ADDSTRING, 0, (LPARAM)start.name);
	for (const wchar_t * name : s_characters) SendMessageW(s_character, CB_ADDSTRING, 0, (LPARAM)name);
	int starts = (int)(sizeof s_starts / sizeof *s_starts), characters = (int)(sizeof s_characters / sizeof *s_characters);
	SendMessageW(s_start, CB_SETCURSEL, o.start >= 0 && o.start < starts ? o.start : 0, 0);
	SendMessageW(s_character, CB_SETCURSEL, o.character >= 0 && o.character < characters ? o.character : 0, 0);
	EnableWindow(s_character, o.start > 0);
	SendMessageW(s_noIntro, BM_SETCHECK, o.noIntro ? BST_CHECKED : BST_UNCHECKED, 0);

	ShowWindow(window, show);
	MSG message;
	while (GetMessageW(&message, nullptr, 0, 0)) {
		if (IsDialogMessageW(window, &message)) continue;
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
	return 0;
}
