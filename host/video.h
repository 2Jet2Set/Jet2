#pragma once
#include <windows.h>

struct SDL_Window;

struct HostOptions {
	int width = 0, height = 0;  // 0: the desktop's
	bool widescreen = true;
	bool fullscreen = true;
	int logic = 240;            // game ticks a second: 60 (as on the Xbox), 120, 240 or 480
	bool freeLook = true;       // the right stick turns the camera
	int mouseLook = 1;          // the mouse turns the camera too (needs freeLook)
	int mouseSens = 100;        // percent
	bool bars = true;           // black bars in event scenes and talks
	bool cameraRecenter = true; // the camera returns to the game's own view when left alone
	bool stickInvert = false;   // swaps up and down
	int stickSens = 100;        // percent of the game's rate
	int stickDead = 20;         // dead zone of both sticks, percent of travel
	int drawDistance = 10000;   // far plane: 5000 (as on the Xbox) to 10000
	int objectDistance = 500;   // 500 (as on the Xbox) to 10000
	bool noFog = false;
	int snow = 1;               // on every stage: 0 off, 1 low, 2 high (host/snow.cpp)
	int anisotropy = 16;        // 1 (off, as on the Xbox), 2, 4, 8 or 16
	int msaa = 4;               // samples per pixel: 1 (off, as on the Xbox), 2, 4 or 8
	int renderScale = 100;      // percent of the resolution to draw at, 33 to 400
	bool originalBoost = false; // the Xbox's boost effect: updated every other frame, over a coarse ghost (boost=1)
	int fpsLimit = 0;           // 0 shows every tick, else 60 to 480 (HostSkipDraw)
	bool vsync = false;
	bool hdr = false;           // light brighter than white stays so (host/device.cpp, HdrPicture)
	int paperWhite = 200;       // brightness of the game's white with HDR, 50 to 500 nits
	int hdrPeak = 0;            // the display's peak in nits: 0 as it reports, else 400 to 10000
	int hdrUiWhite = 0;         // HUD and menu white in nits: 0 as paperWhite, else 80 to 500
	bool speedNumber = true;    // the speed in digits beside the gauge (src/JSRF/Hud/SpeedGauge.cpp)
	int icons = 0;              // button icons: 0 the pad's own, 1 Xbox, 2 PlayStation
	int dx11 = 0;               // Windows: DirectX 11 even where there is Vulkan
	int hudWidth = 100, hudHeight = 100;   // percent of the way out to the window's edges (HostHudX, HostHudY)
	int language = -1;          // -1 not set (English), 0 Japanese, 1 English, 2 French, 3 German, 4 Spanish, 5 Italian
	// Sound output (host/sound.cpp): 0 auto, 1 headphones, 2 stereo, 3 5.1, 4 7.1. jsrf.ini has it as a word.
	int speakers = 0;
	// 1 uses the console's own path for 3D sounds (host/sound.cpp)
	int xboxDsp = 0;
	// The game's sound settings, also in its save. Kept here for the launcher. -1 uses the save's (HostSoundSetting).
	int musicVolume = -1, effectVolume = -1;   // percent
	int musicShuffle = -1;                     // 0 normal, 1 shuffles the chapter's songs, 2 all songs
	int customMusic = 1;        // songs in mods/music (host/music.cpp): 0 off, 1 mixed with the game's, 2 only them
	int start = 0, startList = 1;  // the launcher's Start In (host/start.cpp's StartAsked)
	int startChapter = -1, startMission = 0, character = 0;
	char server[160] = "";         // the online server, address[:port]. Empty for the default.
	char serverKey[80] = "";       // that server's public key, to verify it
	char name[24] = "";            // the player's name online
	bool sync = true;              // 0 keeps the story's save on this device only (host/sync.cpp)
};
extern HostOptions g_options;
float HostFarScale();   // draw distance as a factor of the original's 5000 (host/window.cpp)
extern SDL_Window * g_window;
// Whether the window has the keyboard, mouse and pads. Never in background mode (JSRF_BACKGROUND=1, for tests).
bool HostWindowFront();
bool HostBackground();
extern volatile bool g_dumpRequested;   // F12: a report (see ReportFrameEnd)
void HostReport();                      // the same without the settings in it, then shown to the player
void HostReportText(char * text, int size);   // the last one's name
void HostShowReport(const wchar_t * path);    // host/sdlwindow.cpp
extern volatile bool g_burstRequested;  // F10: the next frames as a burst (see Burst)

// For the game's thread only (host/sdlwindow.cpp). Keys are Windows key codes, mouse buttons too, and only down while
// the window has focus.
void HostPumpMessages();
void HostWindowTitle(const char * text);
void HostErrorBox(const char * text);                // shows a fatal error
bool HostKeyDown(int key);
bool HostKeyName(int key, char * name, int size);    // name in the keyboard's layout, false if it has none
bool HostPointerInWindow();                          // the pointer is over the picture
void HostMouseHold(bool hold);                       // hides the pointer and keeps it in the window
extern "C" void HostApplyDisplaySettings(int width, int height, bool fullscreen);
extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();

// The Sound Output setting (host/sound.cpp)
int HostSoundOutputs();
const char * HostSoundOutputWord(int output);
int HostSoundOutputOf(const char * word);
void HostSoundOutputText(char * text, int size);
void HostSoundOutputChanged();
