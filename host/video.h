#pragma once
#include <windows.h>

struct HostOptions {
	int width = 1920, height = 1080;
	bool widescreen = true;
	bool fullscreen = false;
};
extern HostOptions g_options;
extern HWND g_window;

void HostPumpMessages();
