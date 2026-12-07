#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <string>
#include "host.h"

HostOptions g_options;
HWND g_window;
volatile bool g_dumpRequested;

void HostResizeWindow();

// The monitor the game's window is on (the primary one before there is a window).
static RECT MonitorRect() {
	POINT point = { 0, 0 };
	HMONITOR monitor = g_window ? MonitorFromWindow(g_window, MONITOR_DEFAULTTONEAREST)
	                            : MonitorFromPoint(point, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO info = { sizeof info };
	if (!GetMonitorInfoA(monitor, &info))
		return { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
	return info.rcMonitor;
}

void HostMonitorSize(int & width, int & height) {
	RECT r = MonitorRect();
	width = r.right - r.left;
	height = r.bottom - r.top;
}

static void FitWindowedResolution() {
	if (g_options.fullscreen) return;
	POINT point = { 0, 0 };
	HMONITOR monitor = g_window ? MonitorFromWindow(g_window, MONITOR_DEFAULTTONEAREST)
	                            : MonitorFromPoint(point, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO info = { sizeof info };
	if (!GetMonitorInfoA(monitor, &info)) return;
	RECT work = info.rcWork;
	RECT frame = { 0, 0, 0, 0 };
	AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, FALSE);
	int maxWidth = work.right - work.left - (frame.right - frame.left);
	int maxHeight = work.bottom - work.top - (frame.bottom - frame.top);
	if (maxWidth < 640 || maxHeight < 480) return;
	float scale = 1.0f;
	if (g_options.width > maxWidth) scale = (float)maxWidth / g_options.width;
	if (g_options.height > maxHeight && (float)maxHeight / g_options.height < scale)
		scale = (float)maxHeight / g_options.height;
	if (scale < 1.0f) {
		g_options.width = std::max(640, (int)(g_options.width * scale));
		g_options.height = std::max(480, (int)(g_options.height * scale));
	}
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
	switch (message) {
	case WM_CLOSE:
	case WM_DESTROY:
		ExitProcess(0);
	case WM_SETCURSOR:
		if (g_options.fullscreen && LOWORD(lparam) == HTCLIENT) {
			SetCursor(nullptr);
			return TRUE;
		}
		break;
	case WM_SYSKEYDOWN:
		if (wparam == VK_F4) ExitProcess(0);
		return 0;
	case WM_KEYDOWN:
		if (wparam == VK_F12) g_dumpRequested = true;
		break;
	}
	return DefWindowProcA(window, message, wparam, lparam);
}

// jsrf.ini beside the executable, or the file JSRF_INI names (a test's own settings, tools/test.py).
static const char * IniPath() {
	static char path[MAX_PATH];
	if (!path[0]) {
		if (const char * own = getenv("JSRF_INI")) {
			snprintf(path, sizeof path, "%s", own);
		} else {
			GetModuleFileNameA(nullptr, path, MAX_PATH);
			strcpy(strrchr(path, '\\') + 1, "jsrf.ini");
		}
	}
	return path;
}

// The settings: width, height, fullscreen, logic, freelook, one "name=value" a line (IniPath). Read once, by
// whichever needs it first.
static void ReadOptions() {
	static bool read;
	if (read) return;
	read = true;
	FILE * file = fopen(IniPath(), "r");
	char line[128];
	int percent = -1;
	while (file && fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) g_options.width = value;
		else if (!strcmp(line, "height")) g_options.height = value;
		else if (!strcmp(line, "fullscreen")) g_options.fullscreen = value != 0;
		else if (!strcmp(line, "logic")) g_options.logic = value == 120 || value == 240 ? value : 60;
		else if (!strcmp(line, "freelook")) g_options.freeLook = value != 0;
		else if (!strcmp(line, "farplane")) g_options.drawDistance = value;
		else if (!strcmp(line, "objectdistance")) g_options.objectDistance = value;
		else if (!strcmp(line, "visibilitylist")) g_options.visibilityList = value != 0;
		else if (!strcmp(line, "drawdistance")) percent = value;   // v0.3's: percent of the original, 0 unlimited
		else if (!strcmp(line, "authentic")) g_options.authentic = value != 0;
		else if (!strcmp(line, "nofog")) g_options.noFog = value != 0;
		else if (!strcmp(line, "anisotropy")) g_options.anisotropy = value;
		else if (!strcmp(line, "renderer")) g_options.vulkan = !strncmp(equals + 1, "vulkan", 6);
	}
	if (file) fclose(file);
	if (percent >= 0) {   // v0.3's one distance: the objects' and the far plane's
		g_options.objectDistance = percent ? percent * 5 : 22000;
		g_options.drawDistance = percent ? percent * 50 : 22000;
	}
	g_options.drawDistance = std::clamp(g_options.drawDistance, 5000, 22000);
	g_options.objectDistance = std::clamp(g_options.objectDistance, 500, 22000);
	g_options.anisotropy = std::clamp(g_options.anisotropy, 1, 16);
#ifndef _WIN64
	// jsrf_x86.exe is the Authentic mode whatever the file says: Jet2's code has no tick rate of its own, so at 240 it
	// would run four times as fast
	g_options.authentic = true;
#endif
	if (g_options.authentic) {
		g_options.width = 640;
		g_options.height = 480;
		g_options.widescreen = false;
		g_options.logic = 60;
		g_options.freeLook = false;
		g_options.drawDistance = 5000;
		g_options.objectDistance = 500;
		g_options.visibilityList = true;
		g_options.noFog = false;
		g_options.anisotropy = 1;
	}
#ifndef _WIN64
	// Authentic mode remains on D3D11, so it does not depend on the 64-bit Vulkan compiler runtime.
	g_options.vulkan = false;
#endif
}

// The object draw distance, for the game's culling: the factor its distances are multiplied by, the units over the
// original's 500 (where the stage's objects are gone), 1 as on the Xbox, up to 44.
extern "C" float HostDrawDistance(void) {
	ReadOptions();
	static bool logged;
	if (!logged) {
		logged = true;
		HostLog("draw distance %d, objects %d, visibility list %d, fog %d, anisotropy %d", g_options.drawDistance,
		        g_options.objectDistance, g_options.visibilityList, !g_options.noFog, g_options.anisotropy);
	}
	return g_options.objectDistance / 500.0f;
}

// The draw distance, the far plane's factor of the original's 5000: up to 22000, past the largest stage (21427 units
// across, an event stage; 16432 the largest one played)
float HostFarScale() {
	ReadOptions();
	return g_options.drawDistance / 5000.0f;
}

// Whether the stage's visibility lists decide which of it is drawn (JSRF/Core/DrawDistance.hpp, DrawAll)
extern "C" int HostVisibilityList(void) {
	ReadOptions();
	return g_options.visibilityList;
}

// The tick rate of the game's logic, for JSRF/Core/TickRate.cpp.
extern "C" int HostTickRate(void) {
	ReadOptions();
	return g_options.logic;
}

// Whether the right stick turns the camera in play, for JSRF/Event/PlayerCameraModes.cpp.
extern "C" int HostFreeLook(void) {
	ReadOptions();
	return g_options.freeLook;
}

void HostCreateWindow() {
	SetProcessDPIAware();
	ReadOptions();
	FitWindowedResolution();
	WNDCLASSA wc = {};
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandleA(nullptr);
	wc.lpszClassName = "jsrf";
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassA(&wc);
	g_window = CreateWindowA("jsrf", "Jet2", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
	                         nullptr, nullptr, wc.hInstance, nullptr);
	HostResizeWindow();
	ShowWindow(g_window, SW_SHOW);
}

// The window for the options: in fullscreen a borderless one over the whole monitor (host/device.cpp scales the picture
// into it), else one of the resolution chosen, in the middle of the monitor.
void HostResizeWindow() {
	FitWindowedResolution();
	DWORD style = g_options.fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW;
	SetWindowLongPtrA(g_window, GWL_STYLE, style | (IsWindowVisible(g_window) ? WS_VISIBLE : 0));
	RECT monitor = MonitorRect();
	RECT rect = monitor;
	if (!g_options.fullscreen) {
		rect = { 0, 0, g_options.width, g_options.height };
		AdjustWindowRect(&rect, style, FALSE);
		int w = rect.right - rect.left, h = rect.bottom - rect.top;
		rect.left = monitor.left + (monitor.right - monitor.left - w) / 2;
		rect.top = std::max(monitor.top, monitor.top + (monitor.bottom - monitor.top - h) / 2);
		rect.right = rect.left + w;
		rect.bottom = rect.top + h;
	}
	SetWindowPos(g_window, g_options.fullscreen ? HWND_TOP : nullptr, rect.left, rect.top, rect.right - rect.left,
	             rect.bottom - rect.top, SWP_FRAMECHANGED | SWP_NOACTIVATE | (g_options.fullscreen ? 0 : SWP_NOZORDER));
}

void HostSaveDisplayOptions() {
	const char * path = IniPath();
	FILE * input = fopen(path, "r");
	char lines[64][128];
	int count = 0;
	if (input) {
		while (count < 64 && fgets(lines[count], sizeof lines[count], input)) count++;
		fclose(input);
	}
	FILE * output = fopen(path, "w");
	if (!output) return;
	// Authentic's 640x480 is its own: the resolution chosen for the rest stays in the file
	bool widthWritten = g_options.authentic, heightWritten = g_options.authentic, fullscreenWritten = false;
	for (int i = 0; i < count; i++) {
		if (g_options.authentic && (!strncmp(lines[i], "width=", 6) || !strncmp(lines[i], "height=", 7))) {
			fputs(lines[i], output);
		} else if (!strncmp(lines[i], "width=", 6)) {
			fprintf(output, "width=%d\n", g_options.width);
			widthWritten = true;
		} else if (!strncmp(lines[i], "height=", 7)) {
			fprintf(output, "height=%d\n", g_options.height);
			heightWritten = true;
		} else if (!strncmp(lines[i], "fullscreen=", 11)) {
			fprintf(output, "fullscreen=%d\n", g_options.fullscreen ? 1 : 0);
			fullscreenWritten = true;
		} else {
			fputs(lines[i], output);
		}
	}
	if (!widthWritten) fprintf(output, "width=%d\n", g_options.width);
	if (!heightWritten) fprintf(output, "height=%d\n", g_options.height);
	if (!fullscreenWritten) fprintf(output, "fullscreen=%d\n", g_options.fullscreen ? 1 : 0);
	fclose(output);
}

extern "C" void HostCycleResolution(int direction) {
	std::vector<std::pair<int, int>> modes;
	DEVMODEA mode = { sizeof mode };
	for (DWORD i = 0; EnumDisplaySettingsA(nullptr, i, &mode); i++) {
		if (mode.dmPelsWidth >= 640 && mode.dmPelsHeight >= 480)
			modes.push_back({ (int)mode.dmPelsWidth, (int)mode.dmPelsHeight });
	}
	if (modes.empty()) return;
	std::sort(modes.begin(), modes.end());
	modes.erase(std::unique(modes.begin(), modes.end()), modes.end());
	int current = 0;
	for (int i = 0; i < (int)modes.size(); i++) {
		if (modes[i].first == g_options.width && modes[i].second == g_options.height) current = i;
	}
	current = (current + (direction < 0 ? (int)modes.size() - 1 : 1)) % (int)modes.size();
	HostApplyDisplaySettings(modes[current].first, modes[current].second, g_options.fullscreen);
}

extern "C" void HostToggleFullscreen() {
	HostApplyDisplaySettings(g_options.width, g_options.height, !g_options.fullscreen);
}

extern "C" int HostDisplayWidth() { return g_options.width; }
extern "C" int HostDisplayHeight() { return g_options.height; }
extern "C" int HostIsFullscreen() { return g_options.fullscreen ? 1 : 0; }

// One "key=value" of jsrf.ini set, the other lines kept as they are.
static void SetIniValue(const char * key, int value) {
	const char * path = IniPath();
	std::vector<std::string> lines;
	if (FILE * input = fopen(path, "r")) {
		char line[256];
		while (fgets(line, sizeof line, input)) lines.push_back(line);
		fclose(input);
	}
	char wanted[64], written[64];
	snprintf(wanted, sizeof wanted, "%s=", key);
	snprintf(written, sizeof written, "%s=%d\n", key, value);
	bool found = false;
	for (std::string & line : lines) {
		if (!line.compare(0, strlen(wanted), wanted)) line = written, found = true;
	}
	if (!found) {
		if (!lines.empty() && lines.back().back() != '\n') lines.back() += '\n';
		lines.push_back(written);
	}
	if (FILE * output = fopen(path, "w")) {
		for (const std::string & line : lines) fputs(line.c_str(), output);
		fclose(output);
	}
}

// The graphics settings on the pause screen's settings (src/JSRF/Menu/PauseSettings.cpp), as the launcher offers them:
// 0 update rate, 1 draw distance, 2 object draw distance, 3 visibility list, 4 fog, 5 anisotropic filtering. Each takes effect at once
// and is written to jsrf.ini. Authentic fixes them all.
static const int s_draws[] = { 5000, 10000, 15000, 22000 };
static const int s_objects[] = { 500, 1000, 2500, 5000, 10000, 22000 };

template <size_t N> static int Step(const int (&list)[N], int value, int direction) {
	int at = 0;
	for (int i = 0; i < (int)N; i++) if (list[i] <= value) at = i;
	at = std::clamp(at + direction, 0, (int)N - 1);
	return list[at];
}

void HostSetTickRate(int rate);   // host/device.cpp
int HostPendingTickRate();

extern "C" void HostGraphicsChange(int item, int direction) {
	ReadOptions();
	if (g_options.authentic) return;
	switch (item) {
	case 0: {
		static const int rates[] = { 60, 120, 240 };
		int rate = Step(rates, g_options.logic, direction);
		HostSetTickRate(rate);
		SetIniValue("logic", rate);
		break;
	}
	case 1:
		g_options.drawDistance = Step(s_draws, g_options.drawDistance, direction);
		SetIniValue("farplane", g_options.drawDistance);
		break;
	case 2:
		g_options.objectDistance = Step(s_objects, g_options.objectDistance, direction);
		SetIniValue("objectdistance", g_options.objectDistance);
		break;
	case 3:
		g_options.visibilityList = !g_options.visibilityList;
		SetIniValue("visibilitylist", g_options.visibilityList);
		break;
	case 4:
		g_options.noFog = !g_options.noFog;
		SetIniValue("nofog", g_options.noFog);
		break;
	case 5:
		g_options.anisotropy = g_options.anisotropy > 1 ? 1 : 16;
		SetIniValue("anisotropy", g_options.anisotropy);
		break;
	}
}

extern "C" void HostGraphicsText(int item, char * text, int size) {
	ReadOptions();
	if (g_options.authentic) {
		snprintf(text, size, "Authentic");
		return;
	}
	switch (item) {
	case 0: snprintf(text, size, "%d Hz", HostPendingTickRate()); break;
	case 1: snprintf(text, size, g_options.drawDistance == 5000 ? "%d (original)" : "%d", g_options.drawDistance); break;
	case 2: snprintf(text, size, g_options.objectDistance == 500 ? "%d (original)" : "%d", g_options.objectDistance); break;
	case 3: snprintf(text, size, g_options.visibilityList ? "On" : "Off"); break;
	case 4: snprintf(text, size, g_options.noFog ? "Off" : "On"); break;
	case 5: snprintf(text, size, g_options.anisotropy > 1 ? "16x" : "Off"); break;
	default: text[0] = 0;
	}
}

void HostPumpMessages() {
	MSG message;
	while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessageA(&message);
	}
}
