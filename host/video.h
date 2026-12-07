#pragma once
#include <windows.h>

struct HostOptions {
	int width = 1920, height = 1080;
	bool widescreen = true;
	bool fullscreen = false;
	int logic = 60;             // ticks of the game's logic a second: 60 as on the Xbox, 120 or 240 (JSRF/Core/TickRate)
	bool freeLook = true;       // the right stick turns the camera about the player (JSRF/Event/PlayerCameraModes)
	int drawDistance = 5000;    // the far plane, past which nothing is drawn: 5000 as on the Xbox, up to 22000 (HostFarScale)
	int objectDistance = 500;   // the distance objects are drawn to: 500 as on the Xbox, up to 22000 (HostDrawDistance)
	bool visibilityList = true; // the stage's lists of what can be seen from where decide which of it is drawn
	bool noFog = false;         // no fog
	int anisotropy = 16;        // anisotropic filtering of every smoothed texture: 1 (off, as on the Xbox), 2, 4, 8 or 16
	bool vulkan = false;        // use Vulkan when available; otherwise use D3D11
	// Authentic mode (jsrf.ini "authentic=1", the launcher's Authentic, jsrf_x86.exe): the game as the Xbox ran it, to
	// play it so and to tell what the port changes. The picture is drawn at 640x480 and 4:3, the logic runs at 60 Hz,
	// without freelook, with no picture of the scene smoothed and no frame left out: a frame the GPU is late with slows
	// the game down, as on the Xbox. Fullscreen stays the player's choice (the 640x480 picture scaled to the screen).
	bool authentic = false;
};
extern HostOptions g_options;
float HostFarScale();   // the far plane's factor of the original's 5000: the draw distance (host/window.cpp)
extern HWND g_window;
extern volatile bool g_dumpRequested;   // F12: a report of the next frame (see ReportFrameEnd)

void HostPumpMessages();
extern "C" void HostApplyDisplaySettings(int width, int height, bool fullscreen);
extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();
