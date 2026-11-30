#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"

HostOptions g_options;
HWND g_window;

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
	}
	return DefWindowProcA(window, message, wparam, lparam);
}

// jsrf.ini beside the executable: width, height, widescreen, fullscreen, one "name=value" a line.
static void ReadOptions() {
	char path[MAX_PATH];
	GetModuleFileNameA(nullptr, path, MAX_PATH);
	strcpy(strrchr(path, '\\') + 1, "jsrf.ini");
	FILE * file = fopen(path, "r");
	if (!file) return;
	char line[128];
	while (fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) g_options.width = value;
		else if (!strcmp(line, "height")) g_options.height = value;
		else if (!strcmp(line, "widescreen")) g_options.widescreen = value != 0;
		else if (!strcmp(line, "fullscreen")) g_options.fullscreen = value != 0;
	}
	fclose(file);
}

void HostCreateWindow() {
	SetProcessDPIAware();
	ReadOptions();
	WNDCLASSA wc = {};
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandleA(nullptr);
	wc.lpszClassName = "jsrf";
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassA(&wc);
	DWORD style = WS_OVERLAPPEDWINDOW;
	int x = CW_USEDEFAULT, y = CW_USEDEFAULT;
	if (g_options.fullscreen) {
		style = WS_POPUP;
		x = y = 0;
		g_options.width = GetSystemMetrics(SM_CXSCREEN);
		g_options.height = GetSystemMetrics(SM_CYSCREEN);
	}
	RECT rect = { 0, 0, g_options.width, g_options.height };
	AdjustWindowRect(&rect, style, FALSE);
	g_window = CreateWindowA("jsrf", "Jet Set Radio Future", style | WS_VISIBLE, x, y, rect.right - rect.left,
	                         rect.bottom - rect.top, nullptr, nullptr, wc.hInstance, nullptr);
}

void HostPumpMessages() {
	MSG message;
	while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessageA(&message);
	}
}
