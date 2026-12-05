#pragma once
#include <windows.h>

struct HostOptions {
	int width = 1920, height = 1080;
	bool widescreen = true;
	bool fullscreen = false;
	int logic = 60;             // ticks of the game's logic a second: 60 as on the Xbox, 120, 180 or 240 (JSRF/Core/TickRate)
	bool freeLook = true;       // the right stick turns the camera about the player (JSRF/Event/PlayerCameraModes)
};
extern HostOptions g_options;
extern HWND g_window;
extern volatile bool g_dumpRequested;   // F12: a report of the next frame (see ReportFrameEnd)

void HostPumpMessages();
extern "C" void HostApplyDisplaySettings(int width, int height, bool fullscreen);
extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();
