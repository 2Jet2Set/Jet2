#pragma once
#include <windows.h>

struct HostOptions {
	int width = 1920, height = 1080;
	bool widescreen = true;
	bool fullscreen = false;
	bool interpolate = false;   // draw between the game's frames at the display's own rate
	int fps = 0;                // the most frames drawn a second when interpolating, 0 for no limit
	int logic = 60;             // ticks of the game's logic a second: 60 as on the Xbox, 120, 180 or 240 (JSRF/Core/TickRate)
};
extern HostOptions g_options;
extern HWND g_window;
extern volatile bool g_dumpRequested;   // F12: the next frame's draws go to the log (see DumpDraw)

void HostPumpMessages();
