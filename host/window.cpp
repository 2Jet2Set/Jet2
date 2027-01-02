#include "net.h"
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <string>
#include "host.h"
#include "modes.h"

HostOptions g_options;
SDL_Window * g_window;
volatile bool g_dumpRequested;

// host/sdlwindow.cpp
void HostResizeWindow();
void HostMonitorSize(int & width, int & height);
bool HostWindowRoom(int & width, int & height);   // largest picture a window on the desktop can hold

static void FitWindowedResolution() {
	if (g_options.fullscreen) return;
	int maxWidth, maxHeight;
	if (!HostWindowRoom(maxWidth, maxHeight)) return;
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

// Mouse look: mouse counts since host/input.cpp last took them
static volatile LONG s_mouseX, s_mouseY;
bool HostMouseLook() { return g_options.mouseLook && g_options.freeLook; }
void HostMouseTake(long * x, long * y) {
	*x = InterlockedExchange(&s_mouseX, 0);
	*y = InterlockedExchange(&s_mouseY, 0);
}
void HostMouseMoved(int x, int y) {
	InterlockedExchangeAdd(&s_mouseX, x);
	InterlockedExchangeAdd(&s_mouseY, y);
}

// JSRF_BACKGROUND=1, for tests: the window opens behind the others, is never fullscreen or activated, and leaves the
// keyboard, mouse and pads alone. Only scripted input plays (JSRF_INPUT and the like).
bool HostBackground() {
	static const bool on = getenv("JSRF_BACKGROUND") && atoi(getenv("JSRF_BACKGROUND"));
	return on;
}
// jsrf.ini next to the executable, or the file JSRF_INI names
const char * HostIniPath();
static const char * IniPath() { return HostIniPath(); }
const char * HostIniPath() {
	static char path[MAX_PATH];
	if (!path[0]) {
		if (const char * own = getenv("JSRF_INI")) {
			snprintf(path, sizeof path, "%s", own);
		} else {
			GetModuleFileNameA(nullptr, path, MAX_PATH);
			strcpy(strrchr(path, '\\') + 1, "jsrf.ini");
			// fopen needs forward slashes
			for (char * p = path; *p; p++) if (*p == '\\') *p = '/';
		}
	}
	return path;
}

static const int HUD_LOW = 70, HUD_HIGH = 108;   // HUD Height: at 108 the Tag's line is at the window's top

// Reads jsrf.ini once, one name=value per line
static void ReadOptions() {
	static bool read;
	if (read) return;
	read = true;
	FILE * file = fopen(IniPath(), "r");
	char line[512];
	int percent = -1, snow = -1;
	while (file && fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) g_options.width = value;
		else if (!strcmp(line, "height")) g_options.height = value;
		else if (!strcmp(line, "fullscreen")) g_options.fullscreen = value != 0;
		else if (!strcmp(line, "logic")) g_options.logic = value == 120 || value == 240 || value == 480 ? value : 60;
		else if (!strcmp(line, "freelook")) g_options.freeLook = value != 0;
		else if (!strcmp(line, "mouselook")) g_options.mouseLook = value != 0;   // older files may have 2
		else if (!strcmp(line, "mousesens")) g_options.mouseSens = std::clamp(value, 1, 1000);
		else if (!strcmp(line, "camerarecenter")) g_options.cameraRecenter = value != 0;
		else if (!strcmp(line, "bars")) g_options.bars = value != 0;
		else if (!strcmp(line, "fpslimit")) g_options.fpsLimit = value <= 0 ? 0 : std::clamp(value, 60, 480);
		else if (!strcmp(line, "boost")) g_options.originalBoost = value != 0;
		else if (!strcmp(line, "xboxdsp")) g_options.xboxDsp = value != 0;
		else if (!strcmp(line, "sticksens")) g_options.stickSens = std::clamp(value, 10, 400);
		else if (!strcmp(line, "stickinvert")) g_options.stickInvert = value != 0;
		else if (!strcmp(line, "stickdead")) g_options.stickDead = std::clamp(value, 0, 60);
		else if (!strcmp(line, "speednumber")) g_options.speedNumber = value != 0;
		else if (!strcmp(line, "icons")) g_options.icons = std::clamp(value, 0, 2);
		else if (!strcmp(line, "dx11")) g_options.dx11 = value != 0;
		else if (!strcmp(line, "hudwidth")) g_options.hudWidth = value;
		else if (!strcmp(line, "hudheight")) g_options.hudHeight = std::clamp(value, HUD_LOW, HUD_HIGH);
		else if (!strcmp(line, "farplane")) g_options.drawDistance = value;
		else if (!strcmp(line, "objectdistance")) g_options.objectDistance = value;
		else if (!strcmp(line, "drawdistance")) percent = value;   // from v0.3: percent of the original, 0 unlimited
		else if (!strcmp(line, "msaa")) g_options.msaa = value;
		else if (!strcmp(line, "renderscale")) g_options.renderScale = value;
		else if (!strcmp(line, "vsync")) g_options.vsync = value != 0;
		else if (!strcmp(line, "speakers")) {
			char text[32];
			snprintf(text, sizeof text, "%s", equals + 1);
			text[strcspn(text, "\r\n")] = 0;
			g_options.speakers = HostSoundOutputOf(text);
		}
		else if (!strcmp(line, "custommusic")) g_options.customMusic = std::clamp(value, 0, 2);
		else if (!strcmp(line, "musicvolume")) g_options.musicVolume = std::clamp(value, 0, 100);
		else if (!strcmp(line, "effectvolume")) g_options.effectVolume = std::clamp(value, 0, 100);
		else if (!strcmp(line, "musicshuffle")) g_options.musicShuffle = std::clamp(value, 0, 2);
		else if (!strcmp(line, "language")) g_options.language = value;
		else if (!strcmp(line, "nofog")) g_options.noFog = value != 0;
		else if (!strcmp(line, "snow")) snow = std::clamp(value, 0, 2);
		else if (!strcmp(line, "snowauto")) g_options.snow = std::clamp(value, 0, 2);   // the launcher's, for who never chose
		else if (!strcmp(line, "anisotropy")) g_options.anisotropy = value;
		else if (!strcmp(line, "server") || !strcmp(line, "serverkey") || !strcmp(line, "name")) {
			char * to = line[0] == 'n' ? g_options.name : line[6] ? g_options.serverKey : g_options.server;
			size_t size = line[0] == 'n' ? sizeof g_options.name : line[6] ? sizeof g_options.serverKey : sizeof g_options.server;
			snprintf(to, size, "%s", equals + 1);
			to[strcspn(to, "\r\n")] = 0;
		}
		else if (!strcmp(line, "start")) g_options.start = value;
		else if (!strcmp(line, "startlist")) g_options.startList = value;
		else if (!strcmp(line, "character")) g_options.character = std::clamp(value, 0, 6);
		else if (!strcmp(line, "mission")) sscanf(equals + 1, "%d,%d", &g_options.startChapter, &g_options.startMission);
		else if (!strcmp(line, "sync")) g_options.sync = value != 0;
		else if (!strcmp(line, "hdr")) g_options.hdr = value != 0;
		else if (!strcmp(line, "paperwhite")) g_options.paperWhite = value;
		else if (!strcmp(line, "hdrpeak")) g_options.hdrPeak = value;
		else if (!strcmp(line, "hdruiwhite")) g_options.hdrUiWhite = value;
	}
	if (file) fclose(file);
	if (snow >= 0) g_options.snow = snow;
	net::Options();   // a network session has its own settings (host/net.cpp)
	if (percent >= 0 && !net::Session()) {   // v0.3 had one distance for both
		g_options.objectDistance = percent ? percent * 5 : 10000;
		g_options.drawDistance = percent ? percent * 50 : 10000;
	}
	g_options.drawDistance = std::clamp(g_options.drawDistance, 5000, 10000);
	g_options.objectDistance = std::clamp(g_options.objectDistance, 500, 10000);
	g_options.anisotropy = std::clamp(g_options.anisotropy, 1, 16);
	g_options.msaa = g_options.msaa >= 8 ? 8 : g_options.msaa >= 4 ? 4 : g_options.msaa >= 2 ? 2 : 1;
	g_options.renderScale = std::clamp(g_options.renderScale, 33, 400);
	if (g_options.renderScale > 100) g_options.renderScale -= g_options.renderScale % 100;   // older files may have 150
	if (g_options.language > 5) g_options.language = -1;
	g_options.paperWhite = std::clamp(g_options.paperWhite, 50, 500);
	if (g_options.hdrPeak != 0) g_options.hdrPeak = std::clamp(g_options.hdrPeak, 400, 10000);
	if (g_options.hdrUiWhite != 0) g_options.hdrUiWhite = std::clamp(g_options.hdrUiWhite, 80, 500);
	// so songs are ready for the first radio song (host/music.cpp)
	void HostCustomMusicStart();
	if (g_options.customMusic) HostCustomMusicStart();
}

extern "C" int HostCustomMusicSetting(void) {
	ReadOptions();
	return g_options.customMusic;
}

void HostReadOptions() { ReadOptions(); }
// Picks a size if the settings have none. The settings are read before SDL has the screen, so this comes later.
void HostSettleSize() {
	if (g_options.width <= 0 || g_options.height <= 0) {
		HostMonitorSize(g_options.width, g_options.height);
		if (g_options.width <= 0 || g_options.height <= 0) g_options.width = 640, g_options.height = 480;
	}
#ifdef __APPLE__
	// for a MacBook's full size, use what a fullscreen window gets, without the strip beside the notch
	{
		void HostMonitorPanel(int & width, int & height);
		int pw, ph;
		HostMonitorPanel(pw, ph);
		if (g_options.fullscreen && g_options.width == pw && g_options.height == ph) HostMonitorSize(g_options.width, g_options.height);
	}
#endif
}
void HostFitWindow() { FitWindowedResolution(); }

// Object draw distance for the game's culling, as a factor of the original's 500, up to 20
extern "C" float HostDrawDistance(void) {
	ReadOptions();
	static bool logged;
	if (!logged) {
		logged = true;
		HostLog("draw distance %d, objects %d, fog %d, anisotropy %d", g_options.drawDistance,
		        g_options.objectDistance, !g_options.noFog, g_options.anisotropy);
	}
	return g_options.objectDistance / 500.0f;
}

// Far plane as a factor of the original's 5000, up to 2, which covers every stage but Stg34 (11887 units)
float HostFarScale() {
	ReadOptions();
	return g_options.drawDistance / 5000.0f;
}

// The launcher's language, else English: 0 Japanese, 1 English, 2 French, 3 German, 4 Spanish, 5 Italian (needs a
// European disc)
extern "C" int HostDiscFileExists(const char * name);   // host/files.cpp
extern "C" int HostLanguageChosen(void) {
	ReadOptions();
	static int language = -1;
	if (language < 0) {
		language = g_options.language < 0 ? 1 : g_options.language;
		if (language == 5 && !HostDiscFileExists("D:\\Media\\Mark\\List_ita.bin")) language = 1;
	}
	return language;
}

// The language the game is told (JSRF/Files/Language.hpp). It has no Italian, so it gets Spanish, and everything it
// reads as Spanish is swapped: files (host/files.cpp, ItalianFile), dialogue (HostEventDialogue), mission texts
// (src/JSRF/Files/WideMission.cpp) and menus (src/JSRF/Files/Europe.cpp).
extern "C" int HostLanguage(void) {
	int language = HostLanguageChosen();
	return language > 4 ? 4 : language;
}

extern "C" int HostTickRate(void) {
	ReadOptions();
	return g_options.logic;
}

extern "C" int HostFreeLook(void) {
	ReadOptions();
	return g_options.freeLook;
}

// Whether scenes have black bars (src/JSRF/Menu/ScreenBars.cpp)
extern "C" int HostCutsceneBars(void) {
	ReadOptions();
	return g_options.bars;
}
extern "C" int HostSpeedNumber(void) {
	ReadOptions();
	return g_options.speedNumber;
}
extern "C" int HostOriginalBoost(void) {
	ReadOptions();
	return g_options.originalBoost;
}
extern "C" int HostCameraRecenter(void) {
	ReadOptions();
	return g_options.cameraRecenter;
}
extern "C" int HostStickSens(void) {
	ReadOptions();
	return g_options.stickSens;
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
	bool widthWritten = false, heightWritten = false, fullscreenWritten = false;
	for (int i = 0; i < count; i++) {
		if (!strncmp(lines[i], "width=", 6)) {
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
	int desktopWidth, desktopHeight;
	HostMonitorSize(desktopWidth, desktopHeight);
	std::vector<std::pair<int, int>> list = modes::List(desktopWidth, desktopHeight);
	int current = 0;
	for (int i = 0; i < (int)list.size(); i++) {
		if (list[i].first == g_options.width && list[i].second == g_options.height) current = i;
	}
	current = (current + (direction < 0 ? (int)list.size() - 1 : 1)) % (int)list.size();
	HostApplyDisplaySettings(list[current].first, list[current].second, g_options.fullscreen);
}

extern "C" void HostToggleFullscreen() {
	HostApplyDisplaySettings(g_options.width, g_options.height, !g_options.fullscreen);
}

extern "C" int HostDisplayWidth() { return g_options.width; }
extern "C" int HostDisplayHeight() { return g_options.height; }
extern "C" int HostIsFullscreen() { return g_options.fullscreen ? 1 : 0; }

// Sets one key of jsrf.ini
void HostSetIniText(const char * key, const char * value) {
	const char * path = IniPath();
	std::vector<std::string> lines;
	if (FILE * input = fopen(path, "r")) {
		char line[512];
		while (fgets(line, sizeof line, input)) lines.push_back(line);
		fclose(input);
	}
	char wanted[64], written[256];
	snprintf(wanted, sizeof wanted, "%s=", key);
	snprintf(written, sizeof written, "%s=%s\n", key, value);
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

static void SetIniValue(const char * key, int value) {
	char text[16];
	snprintf(text, sizeof text, "%d", value);
	HostSetIniText(key, text);
}

// 0 music volume, 1 effects volume (percent), 2 music shuffle. Also in jsrf.ini so the launcher can set them. -1 is
// unset, and the save's value counts (JSRF/Files/SaveData.cpp).
extern "C" int HostSoundSetting(int which) {
	return which == 0 ? g_options.musicVolume : which == 1 ? g_options.effectVolume : g_options.musicShuffle;
}
extern "C" void HostSoundSettingSet(int which, int value) {
	int & setting = which == 0 ? g_options.musicVolume : which == 1 ? g_options.effectVolume : g_options.musicShuffle;
	value = std::clamp(value, 0, which == 2 ? 2 : 100);
	if (setting == value) return;
	setting = value;
	SetIniValue(which == 0 ? "musicvolume" : which == 1 ? "effectvolume" : "musicshuffle", value);
}

// Items of the pause screen's settings (src/JSRF/Menu/PauseSettings.cpp). Each takes effect at once and is saved to
// jsrf.ini.
//     0 update rate, 1 draw distance, 2 object draw distance, 4 fog, 5 anisotropic filtering, 6 anti-aliasing,
//     7 render scale, 8 vsync, 9 HDR, 10 HDR white, 11 freelook, 13 mouse sensitivity, 14 sound output,
//     15 custom music, 16 HDR peak (0 auto), 17 HUD white (0 the game's), 21 right stick sensitivity,
//     22 dead zone, 23 right stick inverted, 24 boost effect, 25 frame rate limit, 26 HUD width, 27 HUD height
static const int s_anisotropies[] = { 1, 2, 4, 8, 16 };
static const int s_samples[] = { 1, 2, 4, 8 };
static const int s_scales[] = { 33, 50, 75, 100, 200, 300, 400 };   // fractions above 100 look soft
static const int s_limits[] = { 0, 60, 72, 75, 90, 100, 120, 144, 160, 165, 170, 175, 180, 200, 240, 280, 300, 360, 390, 480 };   // the launcher takes any number
static const int s_whites[] = { 80, 100, 120, 140, 160, 180, 200, 220, 240, 260, 280, 300, 350, 400, 450, 500 };
// The next multiple of size in that direction, from low to high
static int StepBy(int value, int size, int direction, int low, int high) {
	int at = direction > 0 ? (value / size + 1) * size : ((value + size - 1) / size - 1) * size;
	return std::clamp(at, low, high);
}
float HostHdrPeak();   // host/device.cpp: the peak in use, in nits
void HostHdrChanged();   // host/device.cpp
void HostHdrPeakChanged();   // shows the peak's test pattern for a while
bool HostHdrShown();   // host/device.cpp
void HostRemakeTargets();   // host/device.cpp
extern "C" int HostHudWidthLimit(int most);
void HostSetVSync(bool on);
int HostMaxSamples();
static const int s_draws[] = { 5000, 10000 };
static const int s_objects[] = { 500, 1000, 2500, 5000, 10000 };

template <size_t N> static int Step(const int (&list)[N], int value, int direction) {
	int at = 0;
	for (int i = 0; i < (int)N; i++) if (list[i] <= value) at = i;
	at = std::clamp(at + direction, 0, (int)N - 1);
	return list[at];
}

void HostSetTickRate(int rate);   // host/device.cpp
int HostPendingTickRate();

// The Freelook row sets two values: 0 Off (freelook=0), 1 On, 2 On without recentering (camerarecenter=0)
static const char * const CAMERA_NAMES[3] = { "Off", "On", "On (No Recentering)" };
static int CameraChoice() {
	if (!g_options.freeLook) return 0;
	return g_options.cameraRecenter ? 1 : 2;
}

extern "C" void HostGraphicsChange(int item, int direction) {
	ReadOptions();
	if (net::Session()) return;
	switch (item) {
	case 0: {
		static const int rates[] = { 60, 120, 240, 480 };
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
	case 4:
		g_options.noFog = !g_options.noFog;
		SetIniValue("nofog", g_options.noFog);
		break;
	case 3:
		g_options.snow = std::clamp(g_options.snow + direction, 0, 2);
		SetIniValue("snow", g_options.snow);
		break;
	case 5:
		g_options.anisotropy = Step(s_anisotropies, g_options.anisotropy, direction);
		SetIniValue("anisotropy", g_options.anisotropy);
		break;
	case 6:
		g_options.msaa = std::min(Step(s_samples, g_options.msaa, direction), HostMaxSamples());   // limited by the card
		SetIniValue("msaa", g_options.msaa);
		HostRemakeTargets();
		break;
	case 7:
		g_options.renderScale = Step(s_scales, g_options.renderScale, direction);
		SetIniValue("renderscale", g_options.renderScale);
		HostRemakeTargets();
		break;
	case 8:
		g_options.vsync = !g_options.vsync;
		SetIniValue("vsync", g_options.vsync);
		HostSetVSync(g_options.vsync);
		break;
	case 9:
		g_options.hdr = !g_options.hdr;
		SetIniValue("hdr", g_options.hdr);
		HostRemakeTargets();
		break;
	case 10:
		g_options.paperWhite = StepBy(g_options.paperWhite, 10, direction, 50, 500);
		SetIniValue("paperwhite", g_options.paperWhite);
		HostHdrChanged();
		break;
	case 11: {
		int camera = (CameraChoice() + direction + 3) % 3;
		g_options.freeLook = camera != 0;
		g_options.cameraRecenter = camera != 2;
		SetIniValue("freelook", g_options.freeLook);
		SetIniValue("camerarecenter", g_options.cameraRecenter);
		break;
	}
	case 13:
		if (!g_options.freeLook) break;
		g_options.mouseSens = std::clamp(g_options.mouseSens + direction, 1, 1000);   // repeats while held
		SetIniValue("mousesens", g_options.mouseSens);
		break;
	case 21:
		if (!g_options.freeLook) break;
		g_options.stickSens = std::clamp(g_options.stickSens + direction * 5, 10, 400);
		SetIniValue("sticksens", g_options.stickSens);
		break;
	case 23:   // applies without freelook too
		g_options.stickInvert = !g_options.stickInvert;
		SetIniValue("stickinvert", g_options.stickInvert);
		break;
	case 25: {
		const int * end = s_limits + std::size(s_limits), * at = std::lower_bound(s_limits, end, g_options.fpsLimit);
		if (direction > 0) at = std::min(std::upper_bound(s_limits, end, g_options.fpsLimit), end - 1);
		else if (at > s_limits) at--;
		g_options.fpsLimit = *at;
		SetIniValue("fpslimit", g_options.fpsLimit);
		break;
	}
	case 26:
		g_options.hudWidth = std::clamp(g_options.hudWidth + direction, HostHudWidthLimit(0), HostHudWidthLimit(1));
		SetIniValue("hudwidth", g_options.hudWidth);
		break;
	case 27:
		g_options.hudHeight = std::clamp(g_options.hudHeight + direction, HUD_LOW, HUD_HIGH);
		SetIniValue("hudheight", g_options.hudHeight);
		break;
	case 28:
		g_options.speedNumber = !g_options.speedNumber;
		SetIniValue("speednumber", g_options.speedNumber);
		break;
	case 30:
		g_options.icons = (g_options.icons + direction + 3) % 3;
		SetIniValue("icons", g_options.icons);
		break;
	case 24:
		g_options.originalBoost = !g_options.originalBoost;
		SetIniValue("boost", g_options.originalBoost);
		HostRemakeTargets();   // its ghost has another size
		break;
	case 22:   // applies without freelook too
		g_options.stickDead = std::clamp(g_options.stickDead + direction, 0, 60);
		SetIniValue("stickdead", g_options.stickDead);
		break;
	case 14:
		g_options.speakers = (g_options.speakers + direction + HostSoundOutputs()) % HostSoundOutputs();
		HostSetIniText("speakers", HostSoundOutputWord(g_options.speakers));
		HostSoundOutputChanged();
		break;
	case 15:
		g_options.customMusic = (g_options.customMusic + direction + 3) % 3;
		SetIniValue("custommusic", g_options.customMusic);
		break;
	case 16:
		// 0 is auto, then 400 to 10000 nits by 100
		if (g_options.hdrPeak == 0) g_options.hdrPeak = direction > 0 ? 400 : 0;
		else if (g_options.hdrPeak <= 400 && direction < 0) g_options.hdrPeak = 0;
		else g_options.hdrPeak = StepBy(g_options.hdrPeak, 100, direction, 400, 10000);
		SetIniValue("hdrpeak", g_options.hdrPeak);
		HostHdrChanged();
		HostHdrPeakChanged();
		break;
	case 17: {   // HUD white: the game's or one of s_whites
		int at = g_options.hdrUiWhite == 0 ? -1 : (int)(std::lower_bound(s_whites, s_whites + 16, g_options.hdrUiWhite) - s_whites);
		at = std::clamp(at + direction, -1, 15);
		g_options.hdrUiWhite = at < 0 ? 0 : s_whites[at];
		SetIniValue("hdruiwhite", g_options.hdrUiWhite);
		HostHdrChanged();
		break;
	}
	case 29: HostReport(); break;
	}
}

// Hides the HDR settings while HDR is off
extern "C" int HostGraphicsHidden(int item) {
	ReadOptions();
	return (item == 10 || item == 16 || item == 17) && !g_options.hdr;
}

// Whether a setting can't be changed now and is drawn faint: mouse and right stick sensitivity with freelook off
extern "C" int HostGraphicsLocked(int item) {
	ReadOptions();
	return (item == 13 || item == 21) && !g_options.freeLook;
}

extern "C" void HostGraphicsText(int item, char * text, int size) {
	ReadOptions();
	switch (item) {
	case 0: snprintf(text, size, "%d Hz", HostPendingTickRate()); break;
	case 1: snprintf(text, size, g_options.drawDistance == 5000 ? "%d (original)" : "%d", g_options.drawDistance); break;
	case 2: snprintf(text, size, g_options.objectDistance == 500 ? "%d (original)" : "%d", g_options.objectDistance); break;
	case 4: snprintf(text, size, g_options.noFog ? "Off" : "On"); break;
	case 3: snprintf(text, size, "%s", g_options.snow == 2 ? "High" : g_options.snow ? "Low" : "Off"); break;
	case 5: snprintf(text, size, g_options.anisotropy > 1 ? "%dx" : "Off", g_options.anisotropy); break;
	case 6:
		snprintf(text, size, g_options.msaa > 1 ? "%dx MSAA" : "Off", g_options.msaa);
		break;
	case 7: snprintf(text, size, g_options.renderScale != 100 ? "%d%%" : "%d%% (native)", g_options.renderScale); break;
	case 8: snprintf(text, size, g_options.vsync ? "On" : "Off"); break;
	case 9: snprintf(text, size, !g_options.hdr ? "Off" : HostHdrShown() ? "On" : "On (the display's HDR is off)"); break;
	case 10: snprintf(text, size, "%d nits", g_options.paperWhite); break;
	case 11: {
		snprintf(text, size, "%s", CAMERA_NAMES[CameraChoice()]);
		break;
	}
	case 13: snprintf(text, size, "%d%%", g_options.mouseSens); break;
	case 21: snprintf(text, size, "%d%%", g_options.stickSens); break;
	case 22: snprintf(text, size, "%d%%", g_options.stickDead); break;
	case 23: snprintf(text, size, g_options.stickInvert ? "On" : "Off"); break;
	case 25: snprintf(text, size, g_options.fpsLimit ? "%d FPS" : "Off", g_options.fpsLimit); break;
	case 26: snprintf(text, size, "%d%%", g_options.hudWidth); break;
	case 27: snprintf(text, size, "%d%%", g_options.hudHeight); break;
	case 28: snprintf(text, size, g_options.speedNumber ? "On" : "Off"); break;
	case 30: snprintf(text, size, g_options.icons == 2 ? "PlayStation" : g_options.icons ? "Xbox" : "Auto"); break;
	case 24: snprintf(text, size, g_options.originalBoost ? "Original (Half FPS)" : "Smooth"); break;
	case 14: HostSoundOutputText(text, size); break;
	case 15: snprintf(text, size, g_options.customMusic == 2 ? "Only" : g_options.customMusic == 1 ? "Mixed" : "Off"); break;
	case 16:
		if (g_options.hdrPeak) snprintf(text, size, "%d nits", g_options.hdrPeak);
		else snprintf(text, size, "Auto (%.0f nits)", HostHdrPeak());
		break;
	case 17:
		if (g_options.hdrUiWhite) snprintf(text, size, "%d nits", g_options.hdrUiWhite);
		else snprintf(text, size, "Same as white");
		break;
	case 29: HostReportText(text, size); break;
	default: text[0] = 0;
	}
}
