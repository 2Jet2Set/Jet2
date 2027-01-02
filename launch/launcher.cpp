// The launcher: the game's settings (jsrf.ini) in a window that looks like the game's own Settings screen, and Play.
// It unpacks the player's disc image into the game folder the first time, and encodes the songs of mods/music in the
// background (host/musiccache.h), because the game only plays encoded songs.
#define NOMINMAX
#include <winsock2.h>   // before windows.h, which would include the older one (for host/vault.h)
#include <ws2tcpip.h>
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include "../host/pads.h"
#include "../host/modes.h"
#define MUSICCACHE_ENCODER
#include "../host/musiccache.h"
#include <thread>
#include <atomic>
#include <map>
#include "../host/native.h"
#include "../host/png.h"
#define SHEETS_FONT_ONLY
#include "../host/sheets.h"
#include "apk.h"
#include "../host/posix/sys.h"
#include "../host/vault.h"
#include "../host/sdlkeys.h"
#include "../host/icon.h"
#include "../host/skin.h"
namespace fs = std::filesystem;
// The official server's address and public key, set by build.py from .local/online.txt (see host/online.cpp).
// jsrf.ini's server= and serverkey= name another.
#ifndef MOTHER_SERVER
#define MOTHER_SERVER ""
#define MOTHER_KEY ""
#endif

#ifdef __APPLE__
#include <dlfcn.h>
#include <sys/xattr.h>
#include <CoreFoundation/CoreFoundation.h>
#endif
#ifdef __ANDROID__
#include <jni.h>
#include <archive.h>
#include <archive_entry.h>
#endif

static SDL_Window * s_window;
static bool s_closed;    // the window is closed, so leave the loop

// Don't pass the terminating zero: Android's iconv loops on it until memory runs out (SDL_iconv_string adds its own)
static std::string Utf8(const std::wstring & text) {
	char * out = SDL_iconv_string("UTF-8", "WCHAR_T", (const char *)text.c_str(), text.size() * sizeof(wchar_t));
	std::string copy = out ? out : "";
	SDL_free(out);
	return copy;
}
static std::wstring Wide(const std::string & text) {
	wchar_t * out = (wchar_t *)SDL_iconv_string("WCHAR_T", "UTF-8", text.c_str(), text.size());
	std::wstring copy = out ? out : L"";
	SDL_free(out);
	return copy;
}
static fs::path PathOf(const std::wstring & path) {   // with the system's own slashes
	std::string text = HostNativePath(path.c_str());
	return fs::path(std::u8string(text.begin(), text.end()));
}
static std::string TextOf(const fs::path & path) {
	std::u8string text = path.u8string();
	return std::string(text.begin(), text.end());
}

static void Say(const std::wstring & text, SDL_MessageBoxFlags kind, const char * title = "Jet Set Radio Future") {
	SDL_ShowSimpleMessageBox(kind, title, Utf8(text).c_str(), s_window);
}

// Messages from threads, handled by Posted on the window's thread. Progress is in tenths of a percent, a result is an
// error's text or none.
enum Message { POST_CLOSE, POST_DISC_CHOSEN, POST_UNPACK_PROGRESS, POST_UNPACK_DONE, POST_MUSIC_PROGRESS, POST_MUSIC_DONE,
               POST_LINK_DONE, POST_MODS_PICKED, POST_MODS_ADDED, POST_SPECS_PROGRESS, POST_SPECS_DONE };
static Uint32 s_posted;  // SDL's event type for them
static void Post(Message message, intptr_t a = 0, const void * b = nullptr) {
	SDL_Event event = {};
	event.type = s_posted;
	event.user.code = message;
	event.user.data1 = (void *)a;
	event.user.data2 = (void *)b;
	SDL_PushEvent(&event);
}

#ifdef __APPLE__
// Height of the strip beside a MacBook's notch that a fullscreen window doesn't get, in desktop units (as in
// host/sdlwindow.cpp)
extern "C" void * sel_registerName(const char * name);
extern "C" void * objc_getClass(const char * name);
extern "C" void objc_msgSend(void);
static double NotchStrip(int w, int h) {
	struct Rect { double x, y, w, h; };
	struct Insets { double top, left, bottom, right; };
	void * screens = ((void * (*)(void *, void *))objc_msgSend)(objc_getClass("NSScreen"), sel_registerName("screens"));
	unsigned long count = screens ? ((unsigned long (*)(void *, void *))objc_msgSend)(screens, sel_registerName("count")) : 0;
	for (unsigned long i = 0; i < count; i++) {
		void * screen = ((void * (*)(void *, void *, unsigned long))objc_msgSend)(screens, sel_registerName("objectAtIndex:"), i);
		Rect frame = ((Rect (*)(void *, void *))objc_msgSend)(screen, sel_registerName("frame"));
		if ((int)(frame.w + 0.5) != w || (int)(frame.h + 0.5) != h) continue;
		Insets safe = ((Insets (*)(void *, void *))objc_msgSend)(screen, sel_registerName("safeAreaInsets"));
		if (safe.top <= 0) return 0;
		Rect visible = ((Rect (*)(void *, void *))objc_msgSend)(screen, sel_registerName("visibleFrame"));
		double bar = frame.y + frame.h - (visible.y + visible.h);
		return bar > safe.top ? bar : safe.top;
	}
	return 0;
}
#endif
// In pixels, as a fullscreen window gets it
static void DesktopSize(int & width, int & height) {
	const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	float density = mode && mode->pixel_density > 0 ? mode->pixel_density : 1.0f;
	double w = mode ? mode->w : 1280, h = mode ? mode->h : 720;
#ifdef __APPLE__
	if (mode) h -= NotchStrip(mode->w, mode->h);
#endif
	width = (int)(w * density + 0.5f), height = (int)(h * density + 0.5f);
}

// For the host files used here (host/pads.cpp, host/png.cpp)
void HostLog(const char * format, ...) {
	va_list args;
	va_start(args, format);
	SDL_LogMessageV(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_INFO, format, args);
	va_end(args);
}
// host/posix/kernel.cpp needs these from the game's host
extern "C" void * HostLowAlloc(void *, SIZE_T bytes, DWORD, DWORD) { return calloc(1, bytes); }
BOOL KernelVirtualFree(void * address, SIZE_T, DWORD) { free(address); return TRUE; }
void * KernelHeapAlloc(HANDLE, DWORD, SIZE_T bytes) { return calloc(1, bytes ? bytes : 1); }
BOOL KernelHeapFree(HANDLE, DWORD, void * block) { free(block); return TRUE; }
[[noreturn]] void HostFatal(const char * format, ...) {
	va_list args;
	va_start(args, format);
	SDL_LogMessageV(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_CRITICAL, format, args);
	va_end(args);
	exit(1);
}

#ifdef __ANDROID__
// Calls to the launcher's activity (LauncherActivity.java), from any thread
static void StartGame(const char * settings = nullptr) {
	JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	jobject activity = (jobject)SDL_GetAndroidActivity();
	jclass type = env->GetObjectClass(activity);
	jstring text = settings ? env->NewStringUTF(settings) : nullptr;
	env->CallVoidMethod(activity, env->GetMethodID(type, "startGame", "(Ljava/lang/String;)V"), text);
	env->DeleteLocalRef(text);
	env->DeleteLocalRef(type);
	env->DeleteLocalRef(activity);
}
static bool GameRunning() {
	JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	jobject activity = (jobject)SDL_GetAndroidActivity();
	jclass type = env->GetObjectClass(activity);
	bool running = env->CallBooleanMethod(activity, env->GetMethodID(type, "gameRunning", "()Z"));
	env->DeleteLocalRef(type);
	env->DeleteLocalRef(activity);
	return running;
}
// Opens a picked file, which the system names by a content:// address
extern "C" HANDLE HostHandleOfFd(int fd);   // host/posix/kernel.cpp
static HANDLE OpenPicked(const std::string & address) {
	JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	jobject activity = (jobject)SDL_GetAndroidActivity();
	jclass type = env->GetObjectClass(activity);
	jstring text = env->NewStringUTF(address.c_str());
	int fd = env->CallIntMethod(activity, env->GetMethodID(type, "openPicked", "(Ljava/lang/String;)I"), text);
	env->DeleteLocalRef(text);
	env->DeleteLocalRef(type);
	env->DeleteLocalRef(activity);
	return fd < 0 ? INVALID_HANDLE_VALUE : HostHandleOfFd(fd);
}
#endif

// The first mission set in each stage, in the order of the game's table of stage names. Mission N of chapter C is
// Media\Mission\mssnCCNN.bin, whose first word is the stage.
struct Start { const wchar_t * name; int chapter, mission; };
enum { START_INTROS, START_TITLE, START_ONLINE, START_STAGES };   // STARTLIST: version of this list, saved in jsrf.ini
static const int STARTLIST = 2;
static const Start s_starts[] = {
	{ L"Intros", 0, 0 },
	{ L"Title screen", 0, 0 },
	{ L"Online", 0, 0 },   // straight into the online world, as the player and character last played there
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
static const int STARTS = (int)(sizeof s_starts / sizeof *s_starts);
// Stage names by the first word of a mission's file, for the list of every mission
static const struct { unsigned id; const wchar_t * name; } s_stages[] = {
	{ 0x00000, L"Garage" }, { 0x10000, L"Shibuya Terminal" }, { 0x10001, L"Chuo Street" }, { 0x10002, L"Dogenzaka Hill" },
	{ 0x10003, L"Hikage Street" }, { 0x20000, L"Rokkaku-dai Heights" }, { 0x20001, L"Sewage Facility" },
	{ 0x20002, L"Kibogaoka Hill" }, { 0x20003, L"Bottom point of Sewage Facility" }, { 0x20004, L"Fortified residential zone" },
	{ 0x30000, L"99th Street" }, { 0x30001, L"Sky Dinosaurian Square" }, { 0x30002, L"Rokkaku Expo Stadium" },
	{ 0x30003, L"Highway Zero" }, { 0x30004, L"Skyscraper district" },
};
// Every mission of the unpacked disc, without 94 to 99 (the screens between stages), with its stage and its first
// message
struct Mission { int chapter, mission; std::wstring name; };
static std::vector<Mission> s_missions;
// jsrf.ini language=, and the file a disc has if it has that language
static const struct { const wchar_t * name; const wchar_t * file; } s_languages[] = {
	{ L"Japanese", L"List_jpn.bin" }, { L"English", L"List_eng.bin" }, { L"French", L"List_frn.bin" },
	{ L"German", L"List_ger.bin" }, { L"Spanish", L"List_spa.bin" }, { L"Italian", L"List_ita.bin" } };
static std::vector<int> s_languagesHere;   // those on the unpacked disc
// European discs have all six languages in full. Others have no Italian and only parts of French, German and Spanish,
// so the list says "(partial)".
static bool s_european;
static const wchar_t * s_characters[] = { L"Beat", L"Corn", L"Gum", L"Combo", L"Rhyth", L"Soda", L"Yoyo" };

// logic updates per second. The Xbox's is 60, and the game's speed is the same at all of them.
static const int s_logics[] = { 60, 120, 240, 480 };

// draw distance and object draw distance, in units, the original's first
static const int s_draws[] = { 5000, 10000 };
static const int s_objects[] = { 500, 1000, 2500, 5000, 10000 };
static const int DRAWS = (int)(sizeof s_draws / sizeof *s_draws), OBJECTS = (int)(sizeof s_objects / sizeof *s_objects);
// anisotropic filtering, from off (the original's) to 16x
static const int s_anisotropies[] = { 1, 2, 4, 8, 16 };
// MSAA samples (the game uses the card's most if that's fewer), and render scale in percent
static const int s_samples[] = { 1, 2, 4, 8 };
static const int s_scales[] = { 33, 50, 75, 100, 200, 300, 400 };   // over 100 only whole scales, because others look soft
static const int FPS_LEAST = 60, FPS_MOST = 480;   // frame rate limit, any number between these (host/window.cpp)
static const int SENS_MOST = 1000;   // mouse sensitivity in percent, 1 to this
static const int ANISOTROPIES = (int)(sizeof s_anisotropies / sizeof *s_anisotropies);

struct Options {
	// a new player's settings (as in host/video.h)
	int width = 0, height = 0;
	bool fullscreen = true, freeLook = true, noFog = false;
	int mouseLook = 1;        // whether the mouse turns the camera with Freelook
	int logic = 240, start = START_INTROS, character = 0, draw = 10000, objects = 500, anisotropy = 16;
	int msaa = 4, scale = 100, language = 1, mouseSens = 100;
	bool vsync = false, hdr = false;
	int snow = 1, snowAuto = 1;   // 0 off, 1 low, 2 high; auto: what the computer can hold, until the player chooses
	int specs = -2;       // 1: the display settings are this computer's (RunSpecs), below 0: tries left
	std::string shaders;  // the version whose shaders are compiled
	bool boost = false;  // the Xbox's boost picture (Original in PlayerCameraModes.cpp)
	int fps = 0;         // frame rate limit: 0 none, else FPS_LEAST to FPS_MOST
	int xboxDsp = 0;     // 3D sound the way the console did it (host/sound.cpp's XboxDsp)
	bool speedNumber = true;   // the speed in digits beside the gauge
	int icons = 0;             // button icons: 0 the pad's own, 1 Xbox, 2 PlayStation
	bool dx11 = false;         // Windows: DirectX 11 instead of Vulkan
	bool bars = true;    // the black bars in cutscenes (host/window.cpp's HostCutsceneBars)
	bool touch = true;   // Android: a touch brings the touch controls back while a gamepad is connected (TouchPad.java)
	bool cameraRecenter = true;   // freelook gives the camera back to the game once it's left alone (PlayerCameraModes)
	int stickSens = 100, stickDead = 20;   // the right stick's turn rate and both sticks' dead zone, in percent
	bool stickInvert = false;   // swaps the right stick's up and down
	// host/sound.cpp's Output: jsrf.ini's speakers=, a word of s_outputs
	std::string speakers = "auto";
	int customMusic = 1;      // songs in mods/music (host/music.cpp): 0 off, 1 mixed with the game's, 2 only them
	// the game's own sound settings, also in the save (host/window.cpp's HostSoundSetting): percent, percent, and 0
	// normal, 1 the chapter's songs, 2 all of them
	int musicVolume = 85, effectVolume = 100, musicShuffle = 0;
	int missionChapter = -1, missionNumber = 0;   // mission chosen from the list of all of them (start = STARTS)
	std::string pad, keys;    // the Controls page's (host/input.cpp), empty for the defaults
	std::vector<std::string> others;   // lines of jsrf.ini the launcher doesn't set, kept as they are
};

static std::wstring s_folder;
static std::vector<std::pair<int, int>> s_modes;

static std::wstring Folder() {
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	std::wstring s = path;
	s = s.substr(0, s.find_last_of(L"\\/") + 1);
#ifdef __APPLE__
	// inside Jet2.app, GetModuleFileName gives a path next to Jet2.app (host/posix/kernel.cpp), where the disc and
	// settings are
#endif
	return s;
}

static std::wstring Ini() { return s_folder + L"jsrf.ini"; }

static Options Read(const std::wstring & path = Ini()) {
	Options o;
	FILE * file = _wfopen(path.c_str(), L"r");
	if (!file) return o;
	char line[512];
	int percent = -1;
	int noIntro = -1;   // an older launcher's "Skip intro", from when start began with the title
	bool snow = false;
	int startList = 1;  // 1: from before Online was third in the list
	while (fgets(line, sizeof line, file)) {
		char * equals = strchr(line, '=');
		if (!equals) continue;
		std::string whole = line;
		*equals = 0;
		int value = atoi(equals + 1);
		if (!strcmp(line, "width")) o.width = value;
		else if (!strcmp(line, "height")) o.height = value;
		else if (!strcmp(line, "widescreen")) { /* old setting */ }
		else if (!strcmp(line, "fullscreen")) o.fullscreen = value != 0;
		else if (!strcmp(line, "interpolate") || !strcmp(line, "fps") || !strcmp(line, "dlaa")) { /* removed */ }
		else if (!strcmp(line, "logic")) o.logic = value;
		else if (!strcmp(line, "farplane")) o.draw = value;
		else if (!strcmp(line, "objectdistance")) o.objects = value;
		else if (!strcmp(line, "drawdistance")) percent = value;   // v0.3's: percent of the original, 0 unlimited
		else if (!strcmp(line, "start")) o.start = value;
		else if (!strcmp(line, "startlist")) startList = value;
		else if (!strcmp(line, "character")) o.character = value;
		else if (!strcmp(line, "nointro")) noIntro = value != 0;
		else if (!strcmp(line, "freelook")) o.freeLook = value != 0;
		else if (!strcmp(line, "mouselook")) o.mouseLook = value != 0;   // 2 was Locked, which was removed
		else if (!strcmp(line, "mousesens")) o.mouseSens = value;
		else if (!strcmp(line, "camerarecenter")) o.cameraRecenter = value != 0;
		else if (!strcmp(line, "bars")) o.bars = value != 0;
		else if (!strcmp(line, "speednumber")) o.speedNumber = value != 0;
		else if (!strcmp(line, "icons")) o.icons = std::clamp(value, 0, 2);
		else if (!strcmp(line, "dx11")) o.dx11 = value != 0;
		else if (!strcmp(line, "boost")) o.boost = value != 0;
		else if (!strcmp(line, "snow")) o.snow = std::clamp(value, 0, 2), snow = true;
		else if (!strcmp(line, "snowauto")) o.snowAuto = std::clamp(value, 0, 2);
		else if (!strcmp(line, "specs")) o.specs = value;
		else if (!strcmp(line, "shaders")) o.shaders = std::string(equals + 1, strcspn(equals + 1, "\r\n"));
		else if (!strcmp(line, "fpslimit")) o.fps = value;
		else if (!strcmp(line, "xboxdsp")) o.xboxDsp = value != 0;
		else if (!strcmp(line, "touch")) o.touch = value != 0;
		else if (!strcmp(line, "sticksens")) o.stickSens = value < 10 ? 10 : value > 400 ? 400 : value;
		else if (!strcmp(line, "stickinvert")) o.stickInvert = value != 0;
		else if (!strcmp(line, "stickdead")) o.stickDead = value < 0 ? 0 : value > 60 ? 60 : value;
		else if (!strcmp(line, "nofog")) o.noFog = value != 0;
		else if (!strcmp(line, "anisotropy")) o.anisotropy = value;
		else if (!strcmp(line, "msaa")) o.msaa = value;
		else if (!strcmp(line, "renderscale")) o.scale = value;
		else if (!strcmp(line, "vsync")) o.vsync = value != 0;
		else if (!strcmp(line, "speakers")) {
			o.speakers = equals + 1;
			while (!o.speakers.empty() && (o.speakers.back() == '\n' || o.speakers.back() == '\r')) o.speakers.pop_back();
		}
		else if (!strcmp(line, "custommusic")) o.customMusic = value < 0 ? 0 : value > 2 ? 2 : value;
		else if (!strcmp(line, "musicvolume")) o.musicVolume = value < 0 ? 0 : value > 100 ? 100 : value;
		else if (!strcmp(line, "effectvolume")) o.effectVolume = value < 0 ? 0 : value > 100 ? 100 : value;
		else if (!strcmp(line, "musicshuffle")) o.musicShuffle = value < 0 ? 0 : value > 2 ? 2 : value;
		else if (!strcmp(line, "hdr")) o.hdr = value != 0;
		else if (!strcmp(line, "language")) o.language = value;
		else if (!strcmp(line, "mission")) sscanf(equals + 1, "%d,%d", &o.missionChapter, &o.missionNumber);
		else if (!strcmp(line, "pad") || !strcmp(line, "keys")) {
			std::string text = equals + 1;
			while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.pop_back();
			(line[0] == 'p' ? o.pad : o.keys) = text;
		}
		else if (!strcmp(line, "renderer") || !strcmp(line, "visibilitylist") || !strcmp(line, "hrtf")) {}   // removed settings, not kept
		else {
			if (whole.empty() || whole.back() != '\n') whole += '\n';
			o.others.push_back(whole);
		}
	}
	fclose(file);
	if (!snow) o.snow = o.snowAuto;
	if (percent >= 0) {   // v0.3 had one distance for objects and the far plane
		o.objects = percent ? percent * 5 : 10000;
		o.draw = percent ? percent * 50 : 10000;
	}
	// round down to a distance that's offered
	int draw = o.draw, objects = o.objects == 2000 ? 2500 : o.objects;   // 2000 was offered before 2500
	o.draw = s_draws[0];
	for (int d : s_draws) if (d <= draw) o.draw = d;
	o.objects = s_objects[0];
	for (int d : s_objects) if (d <= objects) o.objects = d;
	if (noIntro >= 0) o.start = o.start > 0 ? o.start + 1 : noIntro ? START_TITLE : START_INTROS;
	if (startList < STARTLIST && o.start >= START_ONLINE) o.start++;
	return o;
}

static bool Write(const Options & o, const std::wstring & path = Ini()) {
	FILE * file = _wfopen(path.c_str(), L"w");
	if (!file) return false;
	fprintf(file, "width=%d\nheight=%d\nfullscreen=%d\nlogic=%d\nfarplane=%d\nobjectdistance=%d\nstart=%d\nstartlist=%d\n"
	              "character=%d\nfreelook=%d\nnofog=%d\nanisotropy=%d\n"
	              "msaa=%d\nrenderscale=%d\nvsync=%d\nhdr=%d\nlanguage=%d\nmouselook=%d\nmousesens=%d\nspeakers=%s\ncustommusic=%d\ncamerarecenter=%d\nsticksens=%d\nstickdead=%d\n"
	              "musicvolume=%d\neffectvolume=%d\nmusicshuffle=%d\nbars=%d\ntouch=%d\nxboxdsp=%d\nstickinvert=%d\nboost=%d\nfpslimit=%d\nspeednumber=%d\nicons=%d\n", o.width, o.height, o.fullscreen,
	        o.logic, o.draw, o.objects, o.start, STARTLIST, o.character, o.freeLook, o.noFog, o.anisotropy,
	        o.msaa, o.scale, o.vsync, o.hdr, o.language, o.mouseLook, o.mouseSens, o.speakers.c_str(), o.customMusic, o.cameraRecenter, o.stickSens, o.stickDead,
	        o.musicVolume, o.effectVolume, o.musicShuffle, o.bars, o.touch, o.xboxDsp, o.stickInvert, o.boost, o.fps, o.speedNumber, o.icons);
	// only a choice is kept, so a new default reaches everyone else
	if (o.snow != o.snowAuto) fprintf(file, "snow=%d\n", o.snow);
	if (o.snowAuto != Options().snow) fprintf(file, "snowauto=%d\n", o.snowAuto);
	if (o.specs != Options().specs) fprintf(file, "specs=%d\n", o.specs);
	if (o.dx11) fprintf(file, "dx11=1\n");
	if (!o.shaders.empty()) fprintf(file, "shaders=%s\n", o.shaders.c_str());
	if (o.missionChapter >= 0) fprintf(file, "mission=%d,%d\n", o.missionChapter, o.missionNumber);
	if (!o.pad.empty()) fprintf(file, "pad=%s\n", o.pad.c_str());
	if (!o.keys.empty()) fprintf(file, "keys=%s\n", o.keys.c_str());
	for (const std::string & line : o.others) fputs(line.c_str(), file);
	fclose(file);
	return true;
}

static bool IsFolder(const std::wstring & path) {
	DWORD attributes = GetFileAttributesW(path.c_str());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// Whether the game's files are where host/files.cpp looks: JSRF_DATA or the game folder
static bool HaveGame() {
	return GetEnvironmentVariableW(L"JSRF_DATA", nullptr, 0) || IsFolder(s_folder + L"game\\Media");
}

// Returns a disc image next to the launcher, or nothing
static std::wstring FindDisc() {
	WIN32_FIND_DATAW found;
	HANDLE search = FindFirstFileW((s_folder + L"*.iso").c_str(), &found);
	if (search == INVALID_HANDLE_VALUE) return L"";
	FindClose(search);
	return s_folder + found.cFileName;
}

static void ChooseDisc(bool play) {
#ifdef __ANDROID__
	static const SDL_DialogFileFilter filters[] = { { "All files", "*" }, { "All files", "*" } };   // it doesn't know .iso
#else
	static const SDL_DialogFileFilter filters[] = { { "Disc images", "iso" }, { "All files", "*" } };
#endif
	SDL_ShowOpenFileDialog([](void * play, const char * const * files, int) {
		if (files && files[0]) Post(POST_DISC_CHOSEN, (intptr_t)play, new std::wstring(Wide(files[0])));
	}, (void *)(intptr_t)play, s_window, filters, 2, nullptr, false);
}

// An Xbox disc image (XDVDFS). The file system starts at 0 in an image of the game partition alone, further in for a
// whole disc.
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
	if (table[0] == 0xFF && table[1] == 0xFF) return true;  // an empty directory is a sector of padding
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

// Keeps only the game's executable, as default.xbe, and Media. On the Sega GT 2002 double packs default.xbe is a menu
// and the game is SegaJSRF.xbe. The European one spells it media. Returns whether it is the game.
static bool KeepGame(std::vector<DiscFile> & files) {
	const wchar_t * xbe = L"default.xbe";
	for (const DiscFile & f : files)
		if (!_wcsicmp(f.path.c_str(), L"SegaJSRF.xbe")) xbe = L"SegaJSRF.xbe";
	std::vector<DiscFile> kept;
	bool executable = false;
	for (DiscFile & f : files) {
		if (!_wcsicmp(f.path.c_str(), xbe)) {
			f.path = L"default.xbe";
			executable = true;
		} else if (!_wcsnicmp(f.path.c_str(), L"Media\\", 6)) {
			f.path.replace(0, 6, L"Media\\");
		} else {
			continue;
		}
		kept.push_back(f);
	}
	files.swap(kept);
	return executable && files.size() > 1;
}

static std::wstring s_gameHome;   // the folder to unpack game into
#ifdef __ANDROID__
// The app's folder on a memory card (Jet2Activity.java), or nothing
static std::wstring Card() {
	const char * card = getenv("JET2_CARD");
	return card ? Wide(card) + L"/" : L"";
}
static bool OnCard() { return !Card().empty() && !IsFolder(s_folder + L"game\\Media") && IsFolder(Card() + L"game/Media"); }

static bool Ask(const char * text, const char * no, const char * yes) {
	const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, no }, { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, yes } };
	const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, s_window, "Jet Set Radio Future", text, 2, buttons, nullptr };
	int pressed = 0;
	return SDL_ShowMessageBox(&box, &pressed) && pressed == 1;
}

// Moves the game to the memory card, or back. Returns the error, or null.
static const wchar_t * MoveGame() {
	const bool back = OnCard();
	const fs::path from = PathOf((back ? Card() : s_folder) + L"game"), to = PathOf(back ? s_folder : Card()), partial = to / "game.partial";
	std::error_code error;
	uint64_t total = 0, done = 0;
	std::vector<fs::path> files;
	for (auto it = fs::recursive_directory_iterator(from, error); !error && it != fs::recursive_directory_iterator(); it.increment(error))
		if (it->is_regular_file(error)) files.push_back(it->path()), total += it->file_size(error);
	if (auto space = fs::space(to, error); !error && space.available < total) return back ? L"There is not enough free space on this device." : L"There is not enough free space on the SD card.";
	for (size_t i = 0; !error && i < files.size(); i++) {
		const fs::path file = partial / files[i].lexically_relative(from);
		fs::create_directories(file.parent_path(), error);
		if (!error) fs::copy_file(files[i], file, fs::copy_options::overwrite_existing, error);
		if (!error && fs::file_size(file, error) != fs::file_size(files[i])) error = std::make_error_code(std::errc::io_error);
		if (!error) Post(POST_UNPACK_PROGRESS, (intptr_t)((done += fs::file_size(file)) * 1000 / total));
	}
	if (!error) fs::remove_all(to / "game", error);   // left by a move that was cut off
	if (!error) fs::rename(partial, to / "game", error);
	if (error || files.empty()) {
		fs::remove_all(partial, error);
		return L"Could not move the game. It is still where it was.";
	}
	fs::remove_all(from, error);
	SetEnvironmentVariableW(L"JSRF_DATA", back ? nullptr : (Card() + L"game").c_str());
	return nullptr;
}
#endif

// Unpacks into game.partial, which is renamed to game once everything is out. Returns the error, or null.
static const wchar_t * Unpack(const std::wstring & disc) {
	const std::wstring home = s_gameHome.empty() ? s_folder : s_gameHome;
#ifdef __ANDROID__
	HANDLE file = disc.compare(0, 10, L"content://") ? CreateFileW(disc.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
	                                                 : OpenPicked(Utf8(disc));
#else
	HANDLE file = CreateFileW(disc.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN,
	                          nullptr);
#endif
	if (file == INVALID_HANDLE_VALUE) return L"Could not open the disc image.";
	std::vector<DiscFile> files;
	bool read = ReadDisc(file, files) && KeepGame(files);
	unsigned long long total = 0, done = 0;
	for (const DiscFile & f : files) total += f.size;
	const wchar_t * error = nullptr;
	std::error_code failed;
	std::wstring partial = home + L"game.partial\\";
	if (!read)
		error = L"That file is not a disc image of Jet Set Radio Future. It needs to be an Xbox ISO of the game.";
	else if (auto space = fs::space(PathOf(home), failed); !failed && space.available < total)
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
			if (now != shown) Post(POST_UNPACK_PROGRESS, shown = now);
		}
		CloseHandle(out);
	}
	CloseHandle(file);
	if (!error) fs::rename(PathOf(home + L"game.partial"), PathOf(home + L"game"), failed);
	if (!error && failed)
		error = L"Could not finish unpacking. Rename the folder game.partial to game, or delete it and try again.";
	if (!error && home != s_folder) SetEnvironmentVariableW(L"JSRF_DATA", (home + L"game").c_str());
	return error;
}

struct UnpackJob { std::wstring disc; };

static DWORD WINAPI UnpackThread(void * parameter) {
	UnpackJob * job = (UnpackJob *)parameter;
#ifdef __ANDROID__
	if (job->disc.empty()) Post(POST_UNPACK_DONE, 0, MoveGame());
	else
#endif
	Post(POST_UNPACK_DONE, 0, Unpack(job->disc));
	delete job;
	return 0;
}

static void FindMissions() {
	s_missions.clear();
	s_languagesHere.clear();
	wchar_t data[MAX_PATH];
	std::wstring media = (GetEnvironmentVariableW(L"JSRF_DATA", data, MAX_PATH) ? std::wstring(data) + L"\\" : s_folder + L"game\\") + L"Media\\";
	for (int i = 0; i < (int)std::size(s_languages); i++)
		if (GetFileAttributesW((media + L"Mark\\" + s_languages[i].file).c_str()) != INVALID_FILE_ATTRIBUTES) s_languagesHere.push_back(i);
	s_european = std::find(s_languagesHere.begin(), s_languagesHere.end(), 5) != s_languagesHere.end();
	if (s_languagesHere.empty()) s_languagesHere.push_back(1);
	WIN32_FIND_DATAW found;
	HANDLE find = FindFirstFileW((media + L"Mission\\mssn????.bin").c_str(), &found);
	if (find == INVALID_HANDLE_VALUE) return;
	do {
		int number = _wtoi(found.cFileName + 4);
		if (wcslen(found.cFileName) != 12 || number >= 1000 || number % 100 >= 94) continue;
		Mission m = { number / 100, number % 100 };
		FILE * file = _wfopen((media + L"Mission\\" + found.cFileName).c_str(), L"rb");
		if (!file) continue;
		// the stage, and the English text of the mission's first message. The command list is at 0x174 (offset,
		// count), 0x54 bytes each; 0xEF at 0x10 is a message, with its text offsets after it.
		unsigned stage = 0, list[2] = {};
		fread(&stage, 4, 1, file);
		const wchar_t * name = number / 100 == 8 && stage >= 0x40000 ? L"Finale" : L"?";
		for (auto & known : s_stages) if (known.id == stage) name = known.name;
		std::wstring text;
		if (!fseek(file, 0x174, SEEK_SET) && fread(list, 4, 2, file) == 2 && list[1] <= 2048) {
			for (unsigned i = 0; i < list[1] && text.empty(); i++) {
				unsigned command[3];
				if (fseek(file, (long)(list[0] + 0x54 * i + 0x10), SEEK_SET) || fread(command, 4, 3, file) != 3) break;
				if (command[0] != 0xEF || !command[2] || fseek(file, (long)command[2], SEEK_SET)) continue;
				char raw[128] = {};
				fread(raw, 1, sizeof raw - 1, file);
				for (const char * c = raw; *c; c++) {
					if (*c == '$' && c[1]) { c += c[1] == 'c' && c[2] ? 2 : 1; continue; }   // markup: breaks, colours
					if (*c < 0x20 || *c > 0x7E) continue;
					if (*c == ' ' && (text.empty() || text.back() == L' ')) continue;
					text += (wchar_t)*c;
				}
				while (!text.empty() && text.back() == L' ') text.pop_back();
			}
		}
		fclose(file);
		wchar_t label[200];
		swprintf(label, 200, text.empty() ? L"%d-%02d  %ls" : L"%d-%02d  %ls: %ls", m.chapter, m.mission, name, text.c_str());
		m.name = label;
		s_missions.push_back(m);
	} while (FindNextFileW(find, &found));
	FindClose(find);
	std::sort(s_missions.begin(), s_missions.end(), [](const Mission & a, const Mission & b) {
		return a.chapter * 100 + a.mission < b.chapter * 100 + b.mission; });
}

static std::wstring KeyName(int key) {
	if (!key) return L"-";
	if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) return std::wstring(1, (wchar_t)key);
	static const struct { int key; const wchar_t * name; } names[] = {
		{ VK_SPACE, L"Space" }, { VK_RETURN, L"Enter" }, { VK_BACK, L"Backspace" }, { VK_SHIFT, L"Shift" },
		{ VK_CONTROL, L"Ctrl" }, { VK_MENU, L"Alt" }, { VK_TAB, L"Tab" }, { VK_UP, L"Up" }, { VK_DOWN, L"Down" },
		{ VK_LEFT, L"Left" }, { VK_RIGHT, L"Right" }, { VK_LBUTTON, L"Mouse left" }, { VK_RBUTTON, L"Mouse right" },
		{ VK_MBUTTON, L"Mouse middle" }, { VK_XBUTTON1, L"Mouse 4" }, { VK_XBUTTON2, L"Mouse 5" }, { VK_ESCAPE, L"Esc" } };
	for (auto & n : names) if (n.key == key) return n.name;
	SDL_Scancode place = ScancodeOf(key);
	const char * name = place == SDL_SCANCODE_UNKNOWN ? nullptr : SDL_GetKeyName(SDL_GetKeyFromScancode(place, SDL_KMOD_NONE, false));
	return name && name[0] ? Wide(name) : L"Key " + std::to_wstring(key);
}

// Updates: at start the launcher asks GitHub for the latest release and offers it if its tag is newer than
// JET2_VERSION (the VERSION file, passed by build.py). Skipped quietly when offline, while the game is running, for
// dev builds (no version) and for pre-releases (a VERSION with a suffix, like 0.9.0-native.1).
#ifndef JET2_VERSION
#define JET2_VERSION ""
#endif
#define JET2_W2(x) L##x
#define JET2_W(x) JET2_W2(x)
#define JET2_WVERSION JET2_W(JET2_VERSION)

static bool ParseVersion(const std::string & s, int v[3]) {
	size_t i = s.find_first_of("0123456789");
	return i != std::string::npos && sscanf(s.c_str() + i, "%d.%d.%d", &v[0], &v[1], &v[2]) == 3;
}

static std::string JsonString(const std::string & json, const char * key, size_t from = 0) {
	size_t i = json.find(std::string("\"") + key + "\"", from);
	if (i == std::string::npos) return {};
	i = json.find('"', json.find(':', i) + 1);
	size_t j = json.find('"', i + 1);
	return i == std::string::npos || j == std::string::npos ? std::string() : json.substr(i + 1, j - i - 1);
}

// The release file whose name has this ending, from GitHub's answer. Its size and SHA-256 come before its address
// there.
struct Asset { std::string url, digest; long long size = 0; };
static Asset FindAsset(const std::string & text, const char * ending) {
	Asset found;
	const char * const key = "\"browser_download_url\"";
	size_t length = strlen(ending), before = 0;
	for (size_t i = 0; (i = text.find(key, i)) != std::string::npos; before = i, i++) {
		std::string url = JsonString(text, "browser_download_url", i);
		if (url.size() < length || url.compare(url.size() - length, length, ending)) continue;
		found.url = url;
		size_t size = text.rfind("\"size\"", i), digest = text.rfind("\"digest\"", i);
		if (size != std::string::npos && size > before) found.size = atoll(text.c_str() + text.find(':', size) + 1);
		if (digest != std::string::npos && digest > before) found.digest = JsonString(text, "digest", digest);
		if (found.digest.compare(0, 7, "sha256:") || found.digest.size() != 71) found.digest.clear();
		break;
	}
	return found;
}

// Returns the latest release's tag if it's newer than this launcher, else nothing
static std::string NewerTag(const std::string & text) {
	int have[3], latest[3];
	std::string tag = JsonString(text, "tag_name");
	if (strchr(JET2_VERSION, '-') || !ParseVersion(JET2_VERSION, have) || !ParseVersion(tag, latest)) return {};
	return std::lexicographical_compare(have, have + 3, latest, latest + 3) ? tag : std::string();
}
static const char * const LATEST = "https://api.github.com/repos/2Jet2Set/Jet2/releases/latest";
static const wchar_t * const NOT_UPDATED = L"The update could not be installed; starting this version.";

static bool AskUpdate(const std::string & tag) {
	if (getenv("JSRF_LAUNCHER_UPDATE")) return true;   // tests: install without asking
	std::string text = "Jet2 " + tag + " is out (you have v" JET2_VERSION ").\n\nInstall it now? Your saves and settings are kept.";
	const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No" }, { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes" } };
	const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, nullptr, "New update!", text.c_str(), 2, buttons, nullptr };
	int pressed = 0;
	return SDL_ShowMessageBox(&box, &pressed) && pressed == 1;
}

static std::string Sha256Of(const fs::path & path) {
	FILE * f = apk::Open(path, "rb");
	if (!f) return {};
	Sha256 sum;
	std::vector<char> buffer(1 << 16);
	for (size_t n; (n = fread(buffer.data(), 1, buffer.size(), f)); ) sum.Add(buffer.data(), n);
	fclose(f);
	std::string text;
	char two[3];
	for (uint8_t byte : sum.End()) snprintf(two, sizeof two, "%02x", byte), text += two;
	return text;
}

#ifndef __ANDROID__
#ifdef _WIN32
#define PROGRAM(name) name ".exe"
#else
#define PROGRAM(name) name
#endif

// This system's file in a release, and the launcher inside it
#ifdef _WIN32
static const char * const RELEASE_FILE = "-windows.zip", * const RELEASE_LAUNCHER = "launcher.exe";
#elif defined(__APPLE__)
static const char * const RELEASE_FILE = "-macos.tar.gz", * const RELEASE_LAUNCHER = "Jet2.app/Contents/MacOS/launcher";
#else
static const char * const RELEASE_FILE = "-linux.tar.gz", * const RELEASE_LAUNCHER = "launcher";
#endif

// Downloads with the system's curl (in Windows since 10) or else wget. Calls waiting meanwhile.
static bool Download(const std::string & url, const std::string & path, int seconds, const std::function<void()> & waiting = nullptr) {
	const char * const agent = "Jet2 launcher/" JET2_VERSION;
	int code = sys::Run({ "curl", "-fsSL", "--connect-timeout", "8", "--max-time", std::to_string(seconds), "-A", agent, "-o", path, url }, waiting);
	if (code == 127) code = sys::Run({ "wget", "-q", "-T", "8", "-t", "1", "-U", agent, "-O", path, url }, waiting);
	return code == 0;
}

struct UpdateNote {
	SDL_Window * window;
	SDL_Renderer * renderer = nullptr;
	explicit UpdateNote(const std::string & title) {
		window = SDL_CreateWindow(title.c_str(), 420, 76, 0);
		if (window) renderer = SDL_CreateRenderer(window, nullptr);
		if (window) SetWindowIcon(window);
		Show(0);
	}
	void Show(float part) {
		SDL_PumpEvents();
		if (!renderer) return;
		SDL_SetRenderDrawColor(renderer, 0x1B, 0x10, 0x30, 255);
		SDL_RenderClear(renderer);
		SDL_FRect whole = { 24, 30, 372, 16 }, done = { 24, 30, 372 * (std::min)((std::max)(part, 0.0f), 1.0f), 16 };
		SDL_SetRenderDrawColor(renderer, 0x2A, 0x17, 0x46, 255);
		SDL_RenderFillRect(renderer, &whole);
		SDL_SetRenderDrawColor(renderer, 0xFF, 0x4F, 0xC3, 255);
		SDL_RenderFillRect(renderer, &done);
		SDL_RenderPresent(renderer);
	}
	~UpdateNote() {
		if (renderer) SDL_DestroyRenderer(renderer);
		if (window) SDL_DestroyWindow(window);
		SDL_PumpEvents();
		SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);   // a click on its close box isn't for the launcher
	}
};

// Puts the release's files in place and keeps the old ones aside until it's done. Files are renamed, never
// overwritten, because that works for running programs and loaded libraries. Undo puts everything back.
struct Swap {
	std::vector<std::pair<fs::path, fs::path>> moved;   // from, to

	bool Move(const fs::path & from, const fs::path & to) {
		std::error_code error;
		for (int tries = 0; tries < 20; tries++) {   // an antivirus may be holding a new file
			fs::rename(from, to, error);
			if (!error) {
				moved.push_back({ from, to });
				return true;
			}
			SDL_Delay(100);
		}
		return false;
	}
	// A folder's files go one by one into the existing folder, to keep what the player added (mods). A file or
	// Jet2.app is moved whole.
	bool Put(const fs::path & from, const fs::path & to, const fs::path & old) {
		std::error_code error;
		if (fs::is_directory(from, error) && from.extension() != ".app") {
			fs::create_directories(to, error);
			if (error) return false;
			std::vector<fs::path> inside;
			for (auto & entry : fs::directory_iterator(from, error)) inside.push_back(entry.path());
			for (const fs::path & each : inside)
				if (!Put(each, to / each.filename(), old / each.filename())) return false;
			return !error;
		}
		if (fs::exists(fs::symlink_status(to, error))) {
			fs::create_directories(old.parent_path(), error);
			if (error || !Move(to, old)) return false;
		}
		return Move(from, to);
	}
	void Undo() {
		std::error_code error;
		for (; !moved.empty(); moved.pop_back()) fs::rename(moved.back().second, moved.back().first, error);
	}
};

// Starts a program with the current environment and more. On failure the reason is in SDL_GetError.
static SDL_Process * Launch(const fs::path & program, const std::map<std::string, std::string> & more = {}) {
	std::error_code error;
	fs::current_path(PathOf(s_folder), error);
	std::string path = TextOf(program);
	const char * words[] = { path.c_str(), nullptr };
	SDL_Environment * environment = SDL_CreateEnvironment(true);
	for (auto & each : more) SDL_SetEnvironmentVariable(environment, each.first.c_str(), each.second.c_str(), true);
	SDL_PropertiesID how = SDL_CreateProperties();
	SDL_SetPointerProperty(how, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, words);
	SDL_SetPointerProperty(how, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, environment);
	SDL_Process * process = SDL_CreateProcessWithProperties(how);
	SDL_DestroyProperties(how);
	SDL_DestroyEnvironment(environment);
	return process;
}

static bool StartProgram(const fs::path & program) {
	SDL_Process * process = Launch(program);
	if (process) SDL_DestroyProcess(process);   // it keeps running
	return process != nullptr;
}

// Tells the player if the game stops as it starts, when they would see nothing at all. A Mac says so itself.
static void WatchStart(SDL_Process * game) {
#ifndef __APPLE__
	int code = 0;
	for (int i = 0; i < 100 && !SDL_WaitProcess(game, false, &code); i++) SDL_Delay(100);
	if (code == 0 || code == 1) return;   // 1: HostFatal, which said why
	char text[200];
	snprintf(text, sizeof text, "Jet2 stopped as it started (error %X).\n\nPlease report it on Discord or GitHub with jsrf.log, which is beside the launcher.", (unsigned)code);
	Say(Wide(text), SDL_MESSAGEBOX_ERROR);
#endif
}

static fs::path GameProgram() {   // in Jet2.app in a Mac release
	std::string path = HostProgramFolder() + PROGRAM("Jet2");
	return std::u8string(path.begin(), path.end());
}

// Returns true when the new launcher was started and this one should exit. Downloads and unpacks in .update, and
// replaces nothing until all of it is there and checked.
static bool Update() {
	fs::path root = PathOf(s_folder), work = root / ".update";
	std::error_code error;
	fs::remove_all(work, error);   // left by the last update (on Windows, the launcher that was running)
	// left on Windows by versions before 0.9.17 (jsrf.exe was the game before 0.9.0)
	fs::remove(root / "launcher.exe.old", error);
	if (fs::exists(root / "Jet2.exe", error))
		for (const char * old : { "jsrf.exe", "nvngx_dlss.dll" }) fs::remove(root / old, error);
	// only where a release has the launcher, not a Mac build in the repository outside Jet2.app
	std::string exe = HostRealExecutable();
	if (!fs::equivalent(fs::path(std::u8string(exe.begin(), exe.end())), root / RELEASE_LAUNCHER, error)) return false;
	fs::path game = root / PROGRAM("Jet2");
	if (fs::exists(game, error)) {
		FILE * held = apk::Open(game, "r+b");
		if (!held) return false;
		fclose(held);
	}
	fs::create_directories(work, error);
	if (error) return false;   // the folder can't be written to
	fs::remove(root / "android.apk", error);   // in releases up to 0.9.28
	struct Tidy { fs::path work; ~Tidy() { std::error_code e; fs::remove_all(work, e); } } tidy{ work };

	apk::Bytes answer;
	if (!Download(LATEST, TextOf(work / "latest.json"), 12) || !apk::ReadAll(work / "latest.json", answer)) return false;
	std::string text(answer.begin(), answer.end()), tag = NewerTag(text);
	Asset asset = FindAsset(text, RELEASE_FILE);
	if (tag.empty() || asset.url.empty() || !AskUpdate(tag)) return false;

	bool ok;
	{
		UpdateNote note("Updating Jet2 to " + tag + "...");
		fs::path archive = work / "release", into = work / "new";
		ok = Download(asset.url, TextOf(archive), 1800, [&] {
			std::error_code e;
			auto here = fs::file_size(archive, e);
			note.Show(e || asset.size <= 0 ? 0 : (float)here / asset.size);
		});
		note.Show(1);
		ok = ok && (asset.digest.empty() || Sha256Of(archive) == asset.digest.substr(7));
		ok = ok && fs::create_directories(into, error);
		ok = ok && sys::Run({ "tar", "-xf", TextOf(archive), "-C", TextOf(into) }, [&] { note.Show(1); }) == 0;
		if (fs::is_directory(into / "Jet2", error)) into /= "Jet2";   // the Windows zip has no folder around its files
		ok = ok && fs::exists(into / RELEASE_LAUNCHER, error);
		if (ok) {
			Swap swap;
			std::vector<fs::path> inside;
			for (auto & entry : fs::directory_iterator(into, error)) inside.push_back(entry.path());
			for (const fs::path & each : inside) ok = ok && swap.Put(each, root / each.filename(), work / "old" / each.filename());
			if (!ok) swap.Undo();
		}
	}
	if (!ok) {
		Say(NOT_UPDATED, SDL_MESSAGEBOX_WARNING, "Jet2");
		return false;
	}
#ifdef __APPLE__
	return sys::Run({ "/usr/bin/open", "-n", TextOf(root / "Jet2.app") }) == 0;
#else
	return StartProgram(root / RELEASE_LAUNCHER);
#endif
}
#else
// Android: LauncherActivity.java's update downloads the release's app and has the system install it over this one. An
// app made by a desktop launcher up to 0.9.28 has the player's game in it and is signed with the player's key, so the
// release is first made into another such app (UpdatePacked).
static jvalue CallActivity(const char * method, const char * signature, const std::string * word = nullptr, const std::string * second = nullptr, jlong number = 0) {
	JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	jobject activity = (jobject)SDL_GetAndroidActivity();
	jclass type = env->GetObjectClass(activity);
	jmethodID id = env->GetMethodID(type, method, signature);
	jstring a = word ? env->NewStringUTF(word->c_str()) : nullptr, b = second ? env->NewStringUTF(second->c_str()) : nullptr;
	jvalue result = {}, args[3] = {};
	if (a) args[0].l = a;
	if (b) args[1].l = b;
	args[!!a + !!b].j = number;
	switch (strrchr(signature, ')')[1]) {
	case 'V': env->CallVoidMethodA(activity, id, args); break;
	case 'Z': result.z = env->CallBooleanMethodA(activity, id, args); break;
	case 'I': result.i = env->CallIntMethodA(activity, id, args); break;
	default: result.l = env->CallObjectMethodA(activity, id, args);
	}
	if (env->ExceptionCheck()) env->ExceptionClear(), result = {};
	if (a) env->DeleteLocalRef(a);
	if (b) env->DeleteLocalRef(b);
	env->DeleteLocalRef(type);
	env->DeleteLocalRef(activity);
	return result;
}

// Puts this app's game and key into the release, signs it and hands it to the system. Returns the error, or null.
static const wchar_t * UpdatePacked(const Asset & asset, const std::string & tag, const std::vector<apk::File> & files) {
	apk::Bytes key, app;
	apk::Hash secret;
	uint64_t total = asset.size;
	for (const apk::File & file : files) {
		total += file.size;
		if (file.name == apk::KEY) apk::Read(file, key);
	}
	if (key.size() != secret.size()) return NOT_UPDATED;
	std::copy(key.begin(), key.end(), secret.begin());
	fs::path release = PathOf(s_folder + L"update.apk");
	std::error_code error;
	if (auto space = fs::space(release.parent_path(), error); !error && space.available < total + asset.size + (200 << 20))
		return L"There is not enough free space for the update. It needs as much as the app takes, until it is installed.";
	std::string path = TextOf(release);
	CallActivity("showNote", "(Ljava/lang/String;)V", &tag);
	bool ok = CallActivity("download", "(Ljava/lang/String;Ljava/lang/String;J)Z", &asset.url, &path, (jlong)asset.size).z &&
	          !asset.digest.empty() && Sha256Of(release) == asset.digest.substr(7) && apk::ReadAll(release, app);
	fs::remove(release, error);
	if (ok) {
		// straight into the system's installer, because there may not be room for it twice
		int pipe = CallActivity("openInstall", "(J)I", nullptr, nullptr, (jlong)total).i;
		FILE * f = pipe > 0 ? fdopen(pipe, "wb") : nullptr;
		int shown = -1;
		ok = f && apk::Write(app, files, f, secret, [&](int now) {
			if (now != shown) CallActivity("progress", "(J)V", nullptr, nullptr, shown = now);
		});
		if (f) ok = !fclose(f) && ok;
		ok = CallActivity("closeInstall", "(J)Z", nullptr, nullptr, ok).z;
	}
	if (!ok) CallActivity("hideNote", "()V");
	return ok ? nullptr : NOT_UPDATED;
}

// never true: the app ends when the system replaces it
static bool Update() {
	std::error_code error;
	fs::remove(PathOf(s_folder + L"update.apk"), error);   // left by an interrupted update
	std::string address = LATEST, text;
	if (jstring answer = (jstring)CallActivity("fetch", "(Ljava/lang/String;)Ljava/lang/String;", &address).l) {
		JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
		const char * chars = env->GetStringUTFChars(answer, nullptr);
		if (chars) text = chars, env->ReleaseStringUTFChars(answer, chars);
		env->DeleteLocalRef(answer);
	}
	std::string tag = NewerTag(text);
	Asset asset = FindAsset(text, "-android.apk");
	if (tag.empty() || asset.url.empty()) return false;
	const char * installed = getenv("JET2_APK");
	std::vector<apk::File> files = apk::Added(installed ? installed : "");
	if (!AskUpdate(tag)) return false;
	if (!files.empty()) {
		if (const wchar_t * wrong = UpdatePacked(asset, tag, files)) Say(wrong, SDL_MESSAGEBOX_WARNING, "Jet2");
		return false;
	}
	if (!CallActivity("update", "(Ljava/lang/String;Ljava/lang/String;J)Z", &asset.url, &tag, (jlong)asset.size).z)
		Say(NOT_UPDATED, SDL_MESSAGEBOX_WARNING, "Jet2");
	return false;
}
#endif

// The window looks like the game's load and save screen and uses its text font. Everything is drawn into one bitmap,
// in units of 1/96 inch scaled to the display. The mouse, the keyboard and a pad all work it. Always 1280 x 800 at
// the display's scale (W x H units of 4/3 pixel), with a box as tall as the tallest page (Controls) needs.
static const float W = 960, H = 600, MARGIN = 12;
static const int WINDOW_W = 1280, WINDOW_H = 800;
static const uint32_t YELLOW = 0xFFBE00, ORANGE = 0xEE9D00, BAND = 0xF8AE00, BLACK = 0x000000, WHITE = 0xFFFFFF, GREY = 0x8C8C8C,
                      TEAL = 0x009B9E, DEEP = 0x004E3E;
static const float BOX_X = MARGIN, BOX_Y = 44, BOX_W = W - 2 * MARGIN, EDGE = 7;   // the settings box, and its black edge
static const float ROW_Y = BOX_Y + 16, ROW_PITCH = 31;   // a page's rows
// the Controls page: its rows, and Reset Controls below them
static const int CONTROL_ROWS = 23;
static const float CONTROL_TOP = BOX_Y + 29, CONTROL_PITCH = 18, CONTROL_RESET = CONTROL_TOP + CONTROL_ROWS * CONTROL_PITCH + 6, CONTROL_RESET_PITCH = 22;
static const float PLAY_GAP = 10, PLAY_H = 44;   // the Play bar below the box
static const float BOX_H = H - BOX_Y - PLAY_GAP - PLAY_H - MARGIN;

// Indexes into the lists (s_modes, s_logics, ...), or 0 and 1
static struct Settings {
	int resolution, fullscreen, logic, vsync, hdr, msaa, scale, anisotropy, draw, objects, fog,
	    camera, mouseSens, stickSens, stickInvert, stickDead, start, character, language, output, customMusic,
	    musicVolume, effectVolume, musicShuffle,   // volumes in steps of 5%
	    bars, speedNumber, icons, dx11, touch, xboxDsp, boost, snow, fps;   // fps: 0 no limit, then FPS_LEAST and up
} s_set;
// Macs have at most 4x MSAA
#ifdef __APPLE__
static const int SAMPLES = (int)std::size(s_samples) - 1;
#else
static const int SAMPLES = (int)std::size(s_samples);
#endif

enum { PAGE_GAME, PAGE_GRAPHICS, PAGE_CONTROLS, PAGE_MODS, PAGE_LINK, PAGES };
static const wchar_t * s_pageNames[PAGES] = { L"Game", L"Display", L"Controls", L"Mods", L"Link" };
enum { IT_START = 1, IT_CHARACTER, IT_MSAA, IT_RESET, IT_LOOK, IT_SENS, IT_FPS, IT_SKINS, IT_CUSTOM, IT_GRAFFITI, IT_MUSIC, IT_ALL, IT_SAVE, IT_PLACE };
// A value from a list, or a button if it has no value. gap: space above it.
struct Item {
	const wchar_t * name; int * value; int count; std::wstring (*text)(int); int id; float gap;
};
static std::vector<Item> s_pages[PAGES];

// Up to two keys for each control, and the pad button for each of the game's buttons (host/input.cpp)
static int s_controlKeys[pads::CONTROLS][2], s_controlPad[pads::BUTTONS];
static int s_waitRow = -1, s_waitColumn;   // the box waiting for input: columns 0 and 1 a key, 2 a pad button
static uint16_t s_padBefore = 0xFFFF;

static float s_scale = 1;
static bool s_dirty = true;    // redraw before the next frame
static int s_again;            // redraw for this many more frames: Android shows the first one after a return as black
static float s_density = 1;    // window pixels per SDL unit
static uint32_t * s_pixels;    // the window's bitmap
static int s_width, s_height;
static int s_page, s_focus = -1;
static int s_drop = -1, s_dropPick, s_dropScroll, s_dropRows;   // the open list: row, highlighted entry, first shown, count
static float s_dropWidth, s_trackY, s_trackH;
static bool s_dragging;
static float s_rowY[24];       // where each row was last drawn, for placing its list
static bool s_haveGame, s_forceSetup, s_unpacking, s_playWhenUnpacked;
static bool s_adding;          // mods picked on Android are being copied
static int s_progress;         // of the unpacking, in tenths of a percent
static bool s_measuring;       // RunSpecs is at work
static bool s_encoding, s_playWhenEncoded;   // custom music is being encoded; Play was pressed meanwhile
static int s_musicProgress;                  // its progress, in tenths of a percent
static std::vector<std::wstring> s_musicFailed;   // songs that could not be encoded, not tried again
static std::wstring s_disc;    // the disc image found next to the launcher
// What the mouse can press, as last drawn, later ones on top. While a list is open only those from s_modal on count.
enum { A_NONE, A_TAB, A_PLAY, A_ROW, A_PREV, A_NEXT, A_ROW_END, A_PICK, A_CLOSE, A_SCROLL, A_CELL, A_SETUP, A_LINK, A_LOG };
struct Hot { float x, y, w, h; int action, a, b; };
static std::vector<Hot> s_hots;
static size_t s_modal;
static Hot s_hover;
static float s_mouseX = -1, s_mouseY = -1;

static std::wstring Number(const wchar_t * format, int a, int b = 0) {
	wchar_t text[64];
	swprintf(text, 64, format, a, b);
	return text;
}
static std::wstring OnOff(int i) { return i ? L"On" : L"Off"; }
static std::wstring SnowText(int i) { return i == 2 ? L"High" : i ? L"Low" : L"Off"; }
// Whether a touch brings the touch controls back while a gamepad is connected
[[maybe_unused]] static std::wstring TouchText(int i) { return i ? L"On" : L"Off With A Gamepad"; }
static std::wstring CustomMusicText(int i) { return i == 2 ? L"Only" : i == 1 ? L"Mixed" : L"Off"; }
static std::wstring OpenText(int) { return L"Open Folder"; }
#ifdef __ANDROID__
static std::wstring AddText(int) { return s_adding ? L"Adding..." : L"Add Files"; }
#else
#define AddText OpenText
#endif
// As in host/sound.cpp's Output
static const struct { const char * word; const wchar_t * name; } s_outputs[] = {
	{ "auto", L"Auto" }, { "headphones", L"Headphones" }, { "stereo", L"Stereo Speakers" }, { "5.1", L"5.1" }, { "7.1", L"7.1" },
};
static const int OUTPUTS = (int)std::size(s_outputs);
static std::wstring OutputText(int i) { return s_outputs[i].name; }
static std::wstring VolumeText(int i) { return Number(L"%d%%", i * 5); }
static std::wstring ShuffleText(int i) { return i == 2 ? L"Shuffle All Music" : i == 1 ? L"Shuffle Chapter Music" : L"Normal"; }
static std::wstring ResolutionText(int i) {
	int width, height;
	DesktopSize(width, height);
	bool desktop = s_modes[i].first == width && s_modes[i].second == height;
	std::wstring text = Number(L"%d x %d", s_modes[i].first, s_modes[i].second);
	if (const char * shape = modes::ShapeOf(s_modes[i].first, s_modes[i].second)) text += L"  " + std::wstring(shape, shape + strlen(shape));
	return desktop ? text + L"  (desktop)" : text;
}
static std::wstring LogicText(int i) { return Number(s_logics[i] == 60 ? L"%d Hz  (original)" : L"%d Hz", s_logics[i]); }
static std::wstring FpsText(int i) { return i ? Number(L"%d FPS", FPS_LEAST - 1 + i) : L"Off"; }
static std::wstring BoostText(int i) { return i ? L"Original (Half FPS)" : L"Smooth"; }
static std::wstring XboxDspText(int i) { return i ? L"On  (VERY HEAVY)" : L"Off"; }
static std::wstring MsaaText(int i) {
	return i == 0 ? L"Off" : Number(L"%dx MSAA", s_samples[i]); }
// jsrf.ini's freelook and camerarecenter in one: the Xbox's camera, turned by the right stick and mouse until left
// alone, or staying where it was put
static std::wstring CameraText(int i) {
	static const wchar_t * const names[3] = { L"Off", L"On", L"On (No Recentering)" };
	return names[i < 0 ? 0 : i > 2 ? 2 : i];
}
static std::wstring MouseSensText(int i) { return Number(L"%d%%", i + 1); }
static std::wstring StickSensText(int i) { return Number(L"%d%%", 10 + i * 5); }   // 10 to 400 in steps of 5
#ifdef _WIN32
static std::wstring RendererText(int i) { return i ? L"DirectX 11 (Not Recommended)" : L"Vulkan"; }
#endif
static std::wstring IconsText(int i) { return i == 2 ? L"PlayStation" : i ? L"Xbox" : L"Auto"; }
static std::wstring StickDeadText(int i) { return Number(L"%d%%", i); }
static std::wstring ScaleText(int i) { return Number(s_scales[i] == 100 ? L"%d%%  (native)" : L"%d%%", s_scales[i]); }
static std::wstring AnisotropyText(int i) { return i == 0 ? L"Off" : Number(L"%dx", s_anisotropies[i]); }
// The first in the list is the original's
static std::wstring Times(const int * table, int i) {
	return Number(i == 0 ? L"%d  (original)" : L"%d", table[i]);
}
static std::wstring DrawTimes(int i) { return Times(s_draws, i); }
static std::wstring ObjectTimes(int i) { return Times(s_objects, i); }
static std::wstring StartText(int i) { return i < STARTS ? s_starts[i].name : s_missions[i - STARTS].name; }
static std::wstring CharacterText(int i) { return s_characters[i]; }
static std::wstring LanguageText(int i) {
	int language = s_languagesHere[i];
	return std::wstring(s_languages[language].name) + (language >= 2 && !s_european ? L" (partial)" : L"");
}

#ifdef __ANDROID__
static std::wstring PlaceText(int) { return OnCard() ? L"SD Card" : L"This Device"; }
#endif

static void BuildPages() {
	s_pages[PAGE_GAME] = {
		{ L"Start In", &s_set.start, STARTS + (int)s_missions.size(), StartText, IT_START, 12 },
		{ L"Character", &s_set.character, (int)std::size(s_characters), CharacterText, IT_CHARACTER },
		{ L"Language", &s_set.language, (int)s_languagesHere.size(), LanguageText },
		{ L"Speed Number", &s_set.speedNumber, 2, OnOff },
		{ L"Cutscene Bars", &s_set.bars, 2, OnOff },
		{ L"Stick Dead Zone", &s_set.stickDead, 61, StickDeadText },   // both sticks
		{ L"Freelook", &s_set.camera, 3, CameraText, 0, 12 },
		{ L"Mouse Sensitivity", &s_set.mouseSens, SENS_MOST, MouseSensText, IT_SENS },
		{ L"Stick Sensitivity", &s_set.stickSens, 79, StickSensText, IT_LOOK },
		{ L"Invert Stick Y", &s_set.stickInvert, 2, OnOff },
		{ L"Button Icons", &s_set.icons, 3, IconsText },
#ifdef __ANDROID__
		{ L"Touch Controls", &s_set.touch, 2, TouchText },   // with a gamepad connected
#endif
		{ L"Sound Output", &s_set.output, OUTPUTS, OutputText, 0, 12 },
		{ L"Xbox DSP", &s_set.xboxDsp, 2, XboxDspText },
		{ L"Music Volume", &s_set.musicVolume, 21, VolumeText },   // the game's own sound settings
		{ L"Effect Volume", &s_set.effectVolume, 21, VolumeText },
		{ L"Music Shuffle", &s_set.musicShuffle, 3, ShuffleText },
		{ L"Custom Music", &s_set.customMusic, 3, CustomMusicText },   // songs in mods/music
	};
#ifdef __ANDROID__
	if (!Card().empty()) s_pages[PAGE_GAME].push_back({ L"Game Data", nullptr, 0, PlaceText, IT_PLACE });
#endif
	s_pages[PAGE_GRAPHICS] = {
		{ L"Fullscreen", &s_set.fullscreen, 2, OnOff },
		{ L"Screen Resolution", &s_set.resolution, (int)s_modes.size(), ResolutionText },
		{ L"Render Scale", &s_set.scale, (int)std::size(s_scales), ScaleText },
		{ L"Update Rate", &s_set.logic, (int)std::size(s_logics), LogicText },
		{ L"Frame Rate Limit", &s_set.fps, FPS_MOST - FPS_LEAST + 2, FpsText, IT_FPS },
		{ L"VSync", &s_set.vsync, 2, OnOff },
		{ L"HDR", &s_set.hdr, 2, OnOff },
#ifdef _WIN32
		{ L"Renderer", &s_set.dx11, 2, RendererText },
#endif
		{ L"Anti-aliasing", &s_set.msaa, SAMPLES, MsaaText, IT_MSAA, 12 },
		{ L"Anisotropic Filtering", &s_set.anisotropy, ANISOTROPIES, AnisotropyText },
		{ L"Draw Distance", &s_set.draw, DRAWS, DrawTimes },
		{ L"Object Draw Distance", &s_set.objects, OBJECTS, ObjectTimes },
		{ L"Fog", &s_set.fog, 2, OnOff },
		{ L"Snow", &s_set.snow, 3, SnowText },
		{ L"Boost Effect", &s_set.boost, 2, BoostText },
	};
	s_pages[PAGE_CONTROLS] = {
		{ L"Reset Controls", nullptr, 0, nullptr, IT_RESET },
	};
	s_pages[PAGE_MODS] = {
		{ L"Skins", nullptr, 0, OpenText, IT_SKINS, 12 },
		{ L"Custom Characters", nullptr, 0, AddText, IT_CUSTOM },
		{ L"Graffiti", nullptr, 0, AddText, IT_GRAFFITI, 12 },
		{ L"Music", nullptr, 0, AddText, IT_MUSIC },
#ifdef __ANDROID__
		{ L"All Mods", nullptr, 0, OpenText, IT_ALL, 12 },
#endif
	};
}

static std::vector<Item> & Items() { return s_pages[s_page]; }

// The mouse and stick settings need freelook, and the character a stage to start in
static bool Locked(const Item & item) {
	if ((item.id == IT_LOOK || item.id == IT_SENS) && s_set.camera == 0) return true;
	return item.id == IT_CHARACTER && s_set.start < START_STAGES;
}

static int Shown(const Item & item) {
	if (!item.value) return 0;
	int value = *item.value;
	return value >= 0 && value < item.count ? value : 0;
}

static void Redraw() { s_dirty = true; }

// The row being typed in (mouse sensitivity, frame rate limit). Enter or a click elsewhere takes the number, Esc
// keeps the old one.
static int s_typeRow = -1;
static std::wstring s_typed;
static void Set(struct Item & item, int value);
static void CommitTyped();

static void DefaultControls() {
	memcpy(s_controlKeys, pads::DEFAULT_KEYS, sizeof s_controlKeys);
	for (int i = 0; i < pads::BUTTONS; i++) s_controlPad[i] = i;
}

static void CloseDrop() {
	s_drop = -1;
	s_dragging = false;
}

static void Set(Item & item, int value) {
	if (Locked(item) || !item.value || value < 0 || value >= item.count) return;
	*item.value = value;
}

static void CommitTyped() {
	if (s_typeRow < 0) return;
	int row = s_typeRow;
	s_typeRow = -1;
	std::vector<Item> & items = Items();
	if (s_typed.empty() || row >= (int)items.size()) return;
	int percent = _wtoi(s_typed.c_str());
	if (items[row].id == IT_FPS) {   // 0: no limit
		Set(items[row], percent <= 0 ? 0 : std::clamp(percent, FPS_LEAST, FPS_MOST) - FPS_LEAST + 1);
		return;
	}
	Set(items[row], (percent < 1 ? 1 : percent > SENS_MOST ? SENS_MOST : percent) - 1);
}

// The game's text font: two pages, 256 texels wide in the original, with 12 by 7 cells of 21 by 34 texels and
// the letter in the alpha. Cells are in ASCII order from '!' to 'z', without the backslash. The narrow characters
// below have a start texel and a width (g_latinWidths), the rest are a whole cell wide. Text is drawn at 0.76 of the
// cell, each character 4 units closer than its width, and a space is 0.532 of a cell (CTextRenderer::LayOut).
static std::vector<BYTE> s_sheet[2];
static int s_sheetSide;
struct Face { int cell, side; std::vector<BYTE> alpha[2]; };   // the pages at one size. cell: a cell's height in pixels
static std::vector<Face> s_faces;
static const struct { wchar_t code; short start, width; } s_narrow[] = {
	{ 33, 4, 13 }, { 39, 129, 11 }, { 49, 89, 14 }, { 58, 25, 13 }, { 59, 46, 13 }, { 73, 88, 13 }, { 102, 170, 19 },
	{ 105, 235, 13 }, { 106, 1, 17 }, { 108, 46, 13 },
	{ 44, 232, 12 }, { 46, 22, 12 } };   // the comma and the full stop, a whole cell wide in the game

static void LoadFont() {
	static const struct { const uint8_t * file; size_t size; } pages[2] = { { s_font0, sizeof s_font0 }, { s_font1, sizeof s_font1 } };
	for (int page = 0; page < 2; page++) {
		std::vector<uint32_t> pixels;
		UINT width = 0, height = 0;
		HostPngLoad(pages[page].file, pages[page].size, pixels, width, height);
		s_sheet[page].resize(pixels.size());
		for (size_t i = 0; i < pixels.size(); i++) s_sheet[page][i] = (BYTE)(pixels[i] >> 24);
		s_sheetSide = (int)width;
	}
}

// The pages shrunk to a size, averaging the pixels
static Face & FaceOf(int cell) {
	for (Face & face : s_faces) if (face.cell == cell) return face;
	Face face;
	face.cell = cell;
	double k = cell * 256.0 / (34.0 * s_sheetSide);   // face pixels per page pixel
	face.side = (int)ceil(s_sheetSide * k);
	std::vector<int> from(face.side + 1);
	for (int i = 0; i <= face.side; i++) from[i] = (std::min)(s_sheetSide, (int)(i / k + 0.5));
	for (int page = 0; page < 2; page++) {
		face.alpha[page].resize((size_t)face.side * face.side);
		for (int y = 0; y < face.side; y++) {
			int y0 = from[y], y1 = (std::max)(y0 + 1, from[y + 1]);
			for (int x = 0; x < face.side; x++) {
				int x0 = from[x], x1 = (std::max)(x0 + 1, from[x + 1]), sum = 0, count = 0;
				for (int sy = y0; sy < y1 && sy < s_sheetSide; sy++)
					for (int sx = x0; sx < x1 && sx < s_sheetSide; sx++) sum += s_sheet[page][(size_t)sy * s_sheetSide + sx], count++;
				face.alpha[page][(size_t)y * face.side + x] = count ? (BYTE)(sum / count) : 0;
			}
		}
	}
	s_faces.push_back(std::move(face));
	return s_faces.back();
}

static uint32_t Mix(uint32_t under, uint32_t over, int alpha) {   // alpha: 0 to 256
	uint32_t rb = ((under & 0xFF00FF) * (256 - alpha) + (over & 0xFF00FF) * alpha) >> 8 & 0xFF00FF;
	uint32_t g = ((under & 0x00FF00) * (256 - alpha) + (over & 0x00FF00) * alpha) >> 8 & 0x00FF00;
	return rb | g;
}

// Draws text at (x, y) in window pixels and returns its width. cell: a cell's height in pixels. alpha 0 only
// measures.
static float Line(const std::wstring & text, float x, int y, int cell, uint32_t colour, int alpha) {
	const Face & face = FaceOf(cell);
	float texel = cell / 34.0f, unit = cell / (34 * 0.76f), pen = x;
	for (wchar_t c : text) {
		if (c == L' ') { pen += 21 * 0.532f * unit; continue; }
		if (c < 0x21 || c > 0x7A || c == L'\\') c = L'?';
		int glyph = c - 0x21 - (c > L'\\'), page = glyph / 84, row = glyph % 84 / 12, column = glyph % 12;
		float start = column * 21.f, width = 21;
		for (auto & n : s_narrow) if (n.code == c) start = n.start, width = n.width;
		if (alpha) {
			int sx = (int)(start * texel + 0.5f), sy = row * cell, dx = (int)(pen + 0.5f), wide = (int)ceilf(width * texel);
			for (int j = 0; j < cell; j++) {
				int py = y + j;
				if (py < 0 || py >= s_height) continue;
				const BYTE * from = &face.alpha[page][(size_t)(sy + j) * face.side];
				uint32_t * to = s_pixels + (size_t)py * s_width;
				for (int i = 0; i < wide; i++) {
					int px = dx + i, a = sx + i < face.side ? from[sx + i] : 0;
					if (a && px >= 0 && px < s_width) to[px] = Mix(to[px], colour, (a * alpha + 128) >> 8);
				}
			}
		}
		pen += width * texel - 4 * unit;
	}
	return pen - x + (text.empty() ? 0 : 4 * unit - 3 * texel);   // the last character's own width, less its cell's empty edge
}

// From here on x, y and sizes are in the window's units

static int Cell(float size) { return (int)(size * s_scale + 0.5f); }

static float Width(const std::wstring & text, float size) { return Line(text, 0, 0, Cell(size), 0, 0) / s_scale; }

// align: 0 from x, 1 centred on it, 2 ending at it. Text wider than limit, if given, is cut with dots. Returns its
// width.
static float Text(std::wstring text, float x, float y, float size, uint32_t colour = BLACK, float alpha = 1, int align = 0, float limit = 0) {
	float width = Width(text, size);
	if (limit > 0 && width > limit) {
		while (!text.empty() && Width(text + L"...", size) > limit) text.pop_back();
		text += L"...";
		width = Width(text, size);
	}
	if (align) x -= align == 1 ? width / 2 : width;
	Line(text, x * s_scale, (int)(y * s_scale + 0.5f), Cell(size), colour, (int)(alpha * 256));
	return width;
}

static void Fill(float x, float y, float w, float h, uint32_t colour, float alpha = 1) {
	int x0 = (std::max)(0, (int)(x * s_scale + 0.5f)), x1 = (std::min)(s_width, (int)((x + w) * s_scale + 0.5f));
	int y0 = (std::max)(0, (int)(y * s_scale + 0.5f)), y1 = (std::min)(s_height, (int)((y + h) * s_scale + 0.5f));
	if (x1 <= x0 && w > 0) x1 = (std::min)(s_width, x0 + 1);   // a hairline is at least one pixel
	if (y1 <= y0 && h > 0) y1 = (std::min)(s_height, y0 + 1);
	for (int py = y0; py < y1; py++)
		for (int px = x0; px < x1; px++) s_pixels[(size_t)py * s_width + px] = Mix(s_pixels[(size_t)py * s_width + px], colour, (int)(alpha * 256));
}

// Returns whether the mouse is on it
static bool Hit(float x, float y, float w, float h, int action, int a = 0, int b = 0) {
	s_hots.push_back({ x, y, w, h, action, a, b });
	return s_hover.action == action && s_hover.a == a && s_hover.b == b;
}

static int HoverRow() { return s_drop < 0 && s_hover.action >= A_ROW && s_hover.action < A_ROW_END ? s_hover.a : -1; }

// The highlighted row: the one under the mouse, else the one chosen with the keys. None while the mouse is among the
// Controls page's key boxes.
static int Chosen() { return s_drop >= 0 ? s_drop : s_page == PAGE_CONTROLS && s_mouseY > BOX_Y && s_mouseY < CONTROL_RESET ? (HoverRow() >= 0 ? HoverRow() : -1) : HoverRow() >= 0 ? HoverRow() : s_hover.action == A_NONE || s_hover.action == A_PLAY ? s_focus : -1; }

// The load screen's background
static void DrawGround() {
	float low = BOX_Y + BOX_H + PLAY_GAP / 2, turn = (std::min)(250.f, low * 0.45f);
	Fill(0, 0, W, H, ORANGE);
	Fill(0, 0, W - 52, turn, YELLOW);
	Fill(172, turn, W - 224, low - turn, YELLOW);
	static const float bars[][2] = { { 96, 30 }, { 236, 5 }, { 451, 55 }, { 520, 25 } };
	for (auto & bar : bars) Fill(bar[0], 0, bar[1], 8, ORANGE);
}

// The black bar across the top. Returns where its text starts.
static const float BAR_Y = MARGIN;
static float DrawBar() {
	Fill(12, BAR_Y, 42, 24, BLACK);
	Fill(62, BAR_Y, 4, 24, BLACK);
	Fill(70, BAR_Y, 10, 24, BLACK);
	Fill(88, BAR_Y, W - 250, 24, BLACK);
	return 96;
}

static void DrawTabs() {
	float x = DrawBar();
	for (int i = 0; i < PAGES; i++) {
		float width = Width(s_pageNames[i], 22);
		bool hot = Hit(x - 10, BAR_Y - 4, width + 20, 32, A_TAB, i);
		Text(s_pageNames[i], x, BAR_Y + 1, 22, hot ? YELLOW : i == s_page ? WHITE : GREY);
		x += width + 24;
	}
}

static void Box(float x, float y, float w, float h) {
	Fill(x, y, w, h, BLACK);
	Fill(x + EDGE, y + EDGE, w - 2 * EDGE, h - 2 * EDGE, TEAL);
}

// A page's rows: the name, then the value. The chosen row is white on a black band.
struct Column { float x, value, y, pitch, size, right, band, bandWidth; };
static const Column s_column = { 38, 470, ROW_Y, ROW_PITCH, 27, W - 28, BOX_X + EDGE, BOX_W - 2 * EDGE },
                    s_controlColumn = { 30, 272, CONTROL_RESET, CONTROL_RESET_PITCH, 18, W - 28, BOX_X + EDGE, BOX_W - 2 * EDGE };

static void DrawRows(Column c) {
	std::vector<Item> & items = Items();
	float y = c.y, room = BOX_Y + BOX_H - 2 * EDGE - c.y;
	for (const Item & item : items) room -= item.gap;
	c.pitch = std::min(c.pitch, room / items.size());   // a long page's rows are closer together
	c.size = std::min(c.size, c.pitch * 1.1f);
	int chosen = Chosen();
	for (int i = 0; i < (int)items.size(); i++) {
		Item & item = items[i];
		y += item.gap;
		if (i < (int)std::size(s_rowY)) s_rowY[i] = y;
		bool locked = Locked(item), on = chosen == i;
		uint32_t colour = on ? WHITE : BLACK;
		float alpha = locked ? 0.4f : 1, top = y + (c.pitch - c.size) / 2;
		Hit(c.band, y, c.bandWidth, c.pitch, A_ROW, i);
		if (on) Fill(c.band, y, c.bandWidth, c.pitch, BLACK);
		Text(item.name, c.x, top, c.size, colour, alpha);
		if (item.value) {
			int value = Shown(item);
			bool typing = s_typeRow == i;
			float width = Text(typing ? s_typed + L"_" : item.text(value), c.value, top, c.size, typing ? YELLOW : colour, alpha, 0, c.right - c.value - c.size);
			if (on && !locked && s_drop < 0 && !typing) {
				float left = c.value - c.size * 0.9f, right = c.value + width + c.size * 0.3f;
				bool down = Hit(left - 4, y, c.size * 0.9f, c.pitch, A_PREV, i), up = Hit(right - 4, y, c.size * 0.9f, c.pitch, A_NEXT, i);
				Text(L"<", left, top, c.size, down ? YELLOW : WHITE, value > 0 ? 1 : 0.35f);
				Text(L">", right, top, c.size, up ? YELLOW : WHITE, value < item.count - 1 ? 1 : 0.35f);
			}
		} else if (item.text) {   // a button row
			Text(item.text(0), c.value, top, c.size, colour, on ? 1 : 0.55f, 0, c.right - c.value - c.size);
		}
		y += c.pitch;
	}
}

static void DrawCell(float x, float y, float width, int row, int column, const std::wstring & text, bool locked) {
	bool waiting = s_waitRow == row && s_waitColumn == column, hot = !locked && Hit(x - 4, y, width, 17.5f, A_CELL, row, column);
	if (waiting || hot) Fill(x - 4, y, width, 17.5f, BLACK);
	Text(waiting ? L"Press..." : text, x, y, 18, waiting ? YELLOW : hot ? WHITE : BLACK, locked || (text == L"-" && !waiting && !hot) ? 0.4f : 1, 0, width - 6);
}

// The Controls page: one row per action, with its controller button and its two keys (or mouse buttons)
static const wchar_t * const s_actions[pads::CONTROLS] = {
	L"Jump", L"Boost", L"Trick 1", L"Trick 2", L"Photo Mode", L"Hide HUD", L"Center Camera", L"Spray", L"Back", L"Pause",
	L"Shuffle", L"Right Stick Click", L"D-Pad Up", L"D-Pad Down", L"D-Pad Left", L"D-Pad Right",
	L"Move Forward", L"Move Back", L"Move Left", L"Move Right", L"Camera Up", L"Camera Down", L"Camera Left", L"Camera Right" };
static const wchar_t * const s_stickNames[pads::CONTROLS - pads::BUTTONS] = {
	L"Left stick up", L"Left stick down", L"Left stick left", L"Left stick right",
	L"Right stick up", L"Right stick down", L"Right stick left", L"Right stick right" };
// what matters most first; those at the bottom do little or nothing in play
static const int s_controlRows[] = {
	pads::MOVE_UP, pads::MOVE_DOWN, pads::MOVE_LEFT, pads::MOVE_RIGHT,
	pads::A, pads::B, pads::X, pads::Y, pads::RT, pads::L3, pads::LT,
	pads::LOOK_UP, pads::LOOK_DOWN, pads::LOOK_LEFT, pads::LOOK_RIGHT, pads::LB, pads::START,
	pads::UP, pads::DOWN, pads::LEFT, pads::RIGHT, pads::BACK, pads::RB };

static_assert(std::size(s_controlRows) == CONTROL_ROWS, "the Controls page's height is CONTROL_ROWS rows");

static void DrawControls() {
	static const struct { const wchar_t * text; float x; } heads[] = {
		{ L"Action", 30 }, { L"Controller", 290 }, { L"Key", 520 }, { L"2nd Key", 730 } };
	for (auto & h : heads) Text(h.text, h.x, BOX_Y + 10, 15, BLACK, 0.55f);
	for (int n = 0; n < (int)std::size(s_controlRows); n++) {
		int i = s_controlRows[n];
		float y = CONTROL_TOP + n * CONTROL_PITCH;
		Text(s_actions[i], 30, y, 18, BLACK, 1, 0, 250);
		if (i < pads::BUTTONS) DrawCell(290, y, 220, i, 2, s_controlPad[i] < 0 ? L"-" : pads::BUTTON_NAMES[s_controlPad[i]], false);
		else Text(s_stickNames[i - pads::BUTTONS], 290, y, 18, BLACK, 0.4f, 0, 214);
		for (int column = 0; column < 2; column++)
			DrawCell(520.f + column * 210, y, 200, i, column, KeyName(s_controlKeys[i][column]), false);
	}
	DrawRows(s_controlColumn);
}

// The Link page, for playing on more than one device. A player is the key in save/online.key, and devices with the
// same key share the story's saves and the online player. A code from the server copies the key from one device to
// another (host/vault.h). The old key is kept as online.key.old.
enum { LINK_KEYS = 11, LINK_DELETE = 10 };   // the digit buttons, 1 to 9 and 0, and the one that deletes a digit
static std::wstring s_linkCode;      // this device's code from the server
static double s_linkUntil;           // when it expires (vault::Clock)
static std::wstring s_linkTyped;     // digits typed of another device's code
static int s_linkBusy;               // LINK_MAKE or LINK_TAKE while waiting for the server
static std::wstring s_linkSaid;      // how the last request went
static bool s_linkGood;
static int s_linkFocus = -1;         // chosen with the keys or the pad: 0 Get a Code, 1 and up the digit buttons
struct LinkJob { int op; std::string server, key, code; std::wstring path; };
struct LinkDone { int op, result, seconds; std::string code; };

static LinkDone * LinkRun(LinkJob * job) {
	auto * done = new LinkDone{ job->op, 0, 0, "" };
	uint8_t secret[32], mine[32];
	vault::Session session;
	if (job->op == wire::LINK_MAKE) {
		if (!vault::ReadSecret(job->path, secret, true)) done->result = -2;
		else if (session.Open(job->server, job->key)) done->result = vault::LinkMake(session, secret, done->code, done->seconds);
	} else {
		bool had = vault::ReadSecret(job->path, mine, false);
		if (session.Open(job->server, job->key)) done->result = vault::LinkTake(session, job->code, secret);
		if (done->result == 1) {
			if (had && !crypto_verify32(mine, secret)) done->result = 2;   // this device is that player already
			else if (!vault::KeepSecret(job->path, secret)) done->result = -2;
		}
	}
	crypto_wipe(secret, 32);
	crypto_wipe(mine, 32);
	return done;
}

static void LinkThread(LinkJob * job) {
	Post(POST_LINK_DONE, 0, LinkRun(job));
	delete job;
}

static void LinkDoneNow(LinkDone * done);
// now: for tests (JSRF_LAUNCHER_LINK), waits for the answer
static void StartLink(int op, bool now = false) {
	if (s_linkBusy) return;
	auto * job = new LinkJob{ op, MOTHER_SERVER, MOTHER_KEY };
	// always the official server, whatever jsrf.ini names, because it gets the player's own secret (tests have their
	// own: JSRF_INI, JSRF_SAVE)
	std::string server, key;
	wchar_t own[MAX_PATH];
	std::wstring ini = s_folder + L"jsrf.ini", save = s_folder + L"save";
	if (GetEnvironmentVariableW(L"JSRF_INI", own, MAX_PATH)) ini = own;
	if (GetEnvironmentVariableW(L"JSRF_SAVE", own, MAX_PATH)) save = own;
	if (FILE * file = _wfopen(ini.c_str(), L"r")) {
		char line[512];
		while (fgets(line, sizeof line, file)) {
			line[strcspn(line, "\r\n")] = 0;
			if (!strncmp(line, "server=", 7)) server = line + 7;
			if (!strncmp(line, "serverkey=", 10)) key = line + 10;
		}
		fclose(file);
	}
	if (now && !server.empty()) job->server = server, job->key = key;
	for (wchar_t c : s_linkTyped) job->code += (char)c;
	CreateDirectoryW(save.c_str(), nullptr);
	job->path = save + L"\\online.key";
	s_linkSaid.clear();
	if (job->server.empty()) {
		s_linkSaid = L"This build has no server, so devices cannot be linked.", s_linkGood = false;
		delete job;
		return;
	}
	s_linkBusy = op;
	if (now) {
		LinkDoneNow(LinkRun(job));
		delete job;
	} else std::thread(LinkThread, job).detach();
}

static void LinkDoneNow(LinkDone * done) {
	const wchar_t * silent = L"No answer from the server. Check your connection and try again.";
	s_linkBusy = 0;
	s_linkGood = done->result > 0;
	if (done->op == wire::LINK_MAKE) {
		if (done->result == 1) {
			s_linkCode = std::wstring(done->code.begin(), done->code.end());
			s_linkUntil = vault::Clock() + done->seconds;
			s_linkSaid.clear();
		} else s_linkSaid = done->result == -2 ? L"The save folder could not be written to." : silent;
	} else {
		s_linkSaid = done->result == 1 ? L"Linked. Both devices now share one player. Press Play." :
		             done->result == 2 ? L"This device is that player already." :
		             done->result == -1 ? L"That code is wrong or has expired. Codes last ten minutes and work once. Get a new one." :
		             done->result == -2 ? L"The save folder could not be written to." : silent;
		if (done->result != 0) s_linkTyped.clear();   // no answer: keep the digits to send again
	}
	delete done;
}

// The last digit sends the code
static void LinkKey(int key) {
	if (s_linkBusy) return;
	if (key == LINK_DELETE) {
		if (!s_linkTyped.empty()) s_linkTyped.pop_back();
		return;
	}
	if (s_linkTyped.size() >= wire::LINK_CODE) s_linkTyped.clear();   // the last code got no answer: start again
	s_linkTyped += (wchar_t)(L'0' + key);
	if (s_linkTyped.size() == wire::LINK_CODE) StartLink(wire::LINK_TAKE);
}

static void LinkPress(int which) {
	if (which == 0) StartLink(wire::LINK_MAKE);
	else if (which >= 1 && which <= LINK_KEYS) LinkKey(which == LINK_KEYS ? LINK_DELETE : which % 10);
}

// Up to Get a Code, down to the digits, and along them
static void LinkMove(int dx, int dy) {
	if (s_linkFocus < 0) s_linkFocus = dy > 0 || dx ? 1 : 0;
	else if (dy < 0) s_linkFocus = 0;
	else if (dy > 0 && s_linkFocus == 0) s_linkFocus = 1;
	else if (dx && s_linkFocus >= 1) s_linkFocus = 1 + (s_linkFocus - 1 + dx + LINK_KEYS) % LINK_KEYS;
}

// Minutes left on this device's code
static int LinkMinutes() { return s_linkCode.empty() ? 0 : (int)ceil((s_linkUntil - vault::Clock()) / 60); }

static void DrawLink() {
	const float x = 38, wide = W - 2 * x;
	float y = BOX_Y + 18;
	Text(L"Play on more than one device? Link them.", x, y, 26);
	Text(L"Your story saves and online player stay the same on all of them.", x, y + 34, 17, BLACK, 0.7f, 0, wide);

	y += 82;
	Text(L"1.  On the device that has your progress", x, y, 21);
	bool make = Hit(x, y + 32, 210, 40, A_LINK, 0) || s_linkFocus == 0;
	Fill(x, y + 32, 210, 40, BLACK);
	Text(s_linkBusy == wire::LINK_MAKE ? L"Asking..." : L"Get a Code", x + 105, y + 38, 26, s_linkBusy ? GREY : make ? YELLOW : WHITE, 1, 1);
	int minutes = LinkMinutes();
	if (minutes > 0) {
		std::wstring code = s_linkCode;
		code.insert(code.size() / 2, L" ");
		Text(code, x + 240, y + 28, 44);
		Text((minutes == 1 ? std::wstring(L"Good for a minute more.") : Number(L"Good for %d more minutes.", minutes)) + L" Type it into this page on your other device.",
		     x, y + 82, 16, BLACK, 0.7f, 0, wide);
	} else if (!s_linkCode.empty()) Text(L"That code has run out. Get another.", x + 240, y + 40, 20, BLACK, 0.7f);

	y += 126;
	Text(L"2.  On the other device, its code here", x, y, 21);
	const float cell = 46, cellH = 54;
	for (int i = 0; i < (int)wire::LINK_CODE; i++) {
		float cx = x + i * (cell + 6) + (i >= (int)wire::LINK_CODE / 2 ? 16 : 0);
		Fill(cx, y + 32, cell, cellH, i < (int)s_linkTyped.size() ? BLACK : DEEP, i < (int)s_linkTyped.size() ? 1 : i == (int)s_linkTyped.size() && !s_linkBusy ? 0.55f : 0.3f);
		if (i < (int)s_linkTyped.size()) Text(std::wstring(1, s_linkTyped[i]), cx + cell / 2, y + 37, 42, WHITE, 1, 1);
	}
	if (s_linkBusy == wire::LINK_TAKE) Text(L"Linking...", x + 8 * (cell + 6) + 34, y + 46, 22, BLACK, 0.7f);
	for (int k = 0; k < LINK_KEYS; k++) {
		float kx = x + k * 58, ky = y + 100;
		bool hot = (Hit(kx, ky, 52, 44, A_LINK, k + 1) || s_linkFocus == k + 1) && !s_linkBusy;
		Fill(kx, ky, 52, 44, BLACK);
		Text(k == LINK_DELETE ? L"<" : std::wstring(1, (wchar_t)(L'0' + (k + 1) % 10)), kx + 26, ky + 5, 32, s_linkBusy ? GREY : hot ? YELLOW : WHITE, 1, 1);
	}
	Text(L"The device you type it on loses its own online progress. The longer story save is kept.", x, y + 156, 16, BLACK, 0.7f, 0, wide);
	if (!s_linkSaid.empty()) Text(s_linkSaid, x, y + 188, 20, s_linkGood ? BLACK : WHITE, 1, 0, wide);
}

// Shown while there is no disc
static void DrawSetup() {
	Text(s_measuring ? L"Getting ready, hold on" : s_unpacking ? s_disc.empty() ? L"Moving, hold on" : L"Unpacking, hold on" : s_disc.empty() ? L"Pick a disc image, already" : L"Disc image found", DrawBar(), BAR_Y + 1, 22, WHITE);
	if (!s_unpacking && !s_measuring) Hit(BOX_X, BOX_Y, BOX_W, BOX_H, A_SETUP);
	const float x = 38, y = BOX_Y + 20;
	if (s_unpacking || s_measuring) {
		Text(!s_measuring ? Number(s_disc.empty() ? L"Moving  %d%%" : L"Unpacking  %d%%", s_progress / 10) : s_progress < 2000 ? L"Please wait for Jet2 to compile its shaders..."
		     : L"Please wait 30 seconds for Jet2 to optimize your settings...", x, y, 24);
		Fill(x, y + 40, W - 76, 14, DEEP);
		Fill(x, y + 40, (W - 76) * (s_measuring ? s_progress % 1000 : s_progress) / 1000.f, 14, BLACK);
	} else if (!s_disc.empty()) {
		Text(s_disc.substr(s_disc.find_last_of(L'\\') + 1), x, y, 24, BLACK, 1, 0, W - 84);
		Text(L"Press Unpack.", x, y + 30, 24);
	} else {
#ifdef __ANDROID__
		Text(L"Copy your Jet Set Radio Future disc image", x, y, 24);
		Text(L"onto this device, then tap to pick it.", x, y + 30, 24);
#else
		Text(L"Drop your Jet Set Radio Future disc image here,", x, y, 24);
		Text(L"or click to pick it.", x, y + 30, 24);
#endif
		Text(L"An Xbox ISO, any release.", x, y + 68, 18, BLACK, 0.55f);
	}
}

// Help for the highlighted row, at the bottom left
static const struct { const wchar_t * name, * help; } s_helps[] = {
	{ L"Start In", L"Where the game begins." },
	{ L"Character", L"Who you play when starting in a stage." },
	{ L"Language", L"The language of the game's text." },
	{ L"Game Data", L"Where the game's files are. Saves always stay on the device." },
	{ L"Stick Dead Zone", L"How far a stick moves before it counts." },
	{ L"Freelook", L"The right stick or mouse turns the camera." },
	{ L"Mouse Sensitivity", L"Camera speed with the mouse." },
	{ L"Stick Sensitivity", L"Camera speed with the right stick." },
	{ L"Invert Stick Y", L"Swaps up and down on the right stick." },
	{ L"Touch Controls", L"Off: with a gamepad connected, a touch does not bring them back." },
	{ L"Sound Output", L"What you listen on. Auto asks the system." },
	{ L"Xbox DSP", L"WARNING: VERY HEAVY. Xbox 3D sound on an emulated chip. Crackles on slow devices." },
	{ L"Music Volume", L"How loud the music is." },
	{ L"Effect Volume", L"Volume of everything except music." },
	{ L"Music Shuffle", L"The order the soundtrack plays in." },
	{ L"Custom Music", L"Your songs from mods/music, mixed in or alone." },
	{ L"Fullscreen", L"The whole screen, or a window." },
	{ L"Screen Resolution", L"The size of the picture." },
	{ L"Render Scale", L"Over 100% is sharper and slower. Under is faster." },
	{ L"Update Rate", L"Ticks a second. Higher is smoother and needs more CPU." },
	{ L"Frame Rate Limit", L"Click and type any number from 60 to 480. 0 is off." },
	{ L"VSync", L"No tearing. Limits the frame rate to the screen's." },
	{ L"HDR", L"For an HDR screen." },
	{ L"Renderer", L"Vulkan is faster on every device. DirectX 11 is not recommended." },
	{ L"Anti-aliasing", L"Smooths edges. More costs more." },
	{ L"Anisotropic Filtering", L"Sharper ground and walls at a slant." },
	{ L"Draw Distance", L"How far the stage is drawn." },
	{ L"Object Draw Distance", L"How far people, cars and objects are drawn." },
	{ L"Fog", L"The stages' distance fog." },
	{ L"Snow", L"Low costs almost nothing. High is deep, with trails." },
	{ L"Boost Effect", L"Original: half the frame rate, as on the Xbox." },
	{ L"Cutscene Bars", L"Black bars above and below cutscenes." },
	{ L"Speed Number", L"Your speed in digits, beside the gauge." },
	{ L"Reset Controls", L"Reset every key and button to its default." },
	{ L"Skins", L"Paint your character. Everyone online sees it." },
	{ L"Custom Characters", L"Character mods, zipped or not. Everyone online sees them." },
	{ L"Graffiti", L"Your graffiti: ss, s, m, l and xl.png." },
	{ L"Music", L"Your songs: .mp3, .flac or .wav." },
	{ L"All Mods", L"Everything you added. Delete a mod here to remove it." },
};
static const wchar_t * Help() {
#ifdef __ANDROID__
	if (s_page == PAGE_CONTROLS && s_waitRow >= 0) return L"Press a button. Tap again for none.";
#else
	if (s_page == PAGE_CONTROLS && s_waitRow >= 0) return s_waitColumn == 2 ? L"Press a button. Delete for none." : L"Press a key. Delete for none, Esc to cancel.";
	if (s_page == PAGE_CONTROLS && s_hover.action == A_CELL) return L"Click to change it. Right click for none.";
#endif
	int row = Chosen();
	if (row < 0 || row >= (int)Items().size()) return nullptr;
	for (const auto & h : s_helps)
		if (!wcscmp(h.name, Items()[row].name)) return h.help;
	return nullptr;
}

// The bottom bar
static void DrawPlay() {
	bool busy = s_unpacking || s_measuring || s_playWhenEncoded || s_adding;
	const wchar_t * play = busy ? L"Wait" : s_haveGame ? L"Play" : s_disc.empty() ? L"Add Disc" : L"Unpack";
	const float x = W - MARGIN - 240, y = BOX_Y + BOX_H + PLAY_GAP;
	bool hot = Hit(x, y, 240, PLAY_H, A_PLAY) && !busy;
	Fill(x, y, 240, PLAY_H, BLACK);
	if (s_encoding) Fill(x, y, 240 * s_musicProgress / 1000.f, PLAY_H, TEAL);
	Text(play, x + 120, y + 2, 40, busy ? GREY : hot ? YELLOW : WHITE, 1, 1);
	float room = x - 2 * MARGIN;   // left of the button
	if (const wchar_t * help = Help()) Text(help, MARGIN, y + 3, 17, BLACK, 1, 0, room);
	if (s_encoding) Text(Number(L"Getting your music ready  %d%%", s_musicProgress / 10), MARGIN, y + PLAY_H - 17, 15, BLACK, 0.55f);
	else if (*JET2_VERSION) Text(L"Jet2  v" JET2_WVERSION, MARGIN, y + PLAY_H - 17, 15, BLACK, 0.55f);
#ifdef __ANDROID__
	if (!s_encoding) Text(L"Share Log", MARGIN + 120, y + PLAY_H - 19, 17, Hit(MARGIN + 110, y + PLAY_H - 28, 110, 36, A_LOG) ? WHITE : BLACK);
#endif
}

// A click outside closes it
static void DrawDrop() {
	Item & item = Items()[s_drop];
	const Column & c = s_page == PAGE_CONTROLS ? s_controlColumn : s_column;
	const float pitch = 29, size = 26;
	s_dropRows = (std::min)(item.count, (std::min)(14, (int)((BOX_H - 2 * EDGE - 8) / pitch)));   // no taller than the settings box
	s_dropScroll = (std::max)(0, (std::min)(s_dropScroll, item.count - s_dropRows));
	bool bar = item.count > s_dropRows;
	float w = (std::min)(W - 48, (std::max)(c.right - c.value + 40, s_dropWidth + 56)), h = s_dropRows * pitch + 2 * EDGE + 8;
	float x = (std::max)(24.f, (std::min)(c.value - 24, W - 24 - w)), y = s_rowY[s_drop] + c.pitch / 2 - h / 2;
	y = (std::max)(BOX_Y, (std::min)(y, BOX_Y + BOX_H - h));
	s_modal = s_hots.size();
	Hit(0, 0, W, H, A_CLOSE);
	Box(x, y, w, h);
	for (int n = 0; n < s_dropRows; n++) {
		int i = s_dropScroll + n;
		float top = y + EDGE + 4 + n * pitch, wide = w - 2 * EDGE - (bar ? 14 : 0);
		Hit(x + EDGE, top, wide, pitch, A_PICK, i);
		if (i == s_dropPick) Fill(x + EDGE, top, wide, pitch, BLACK);
		Text(item.text(i), x + EDGE + 14, top + 1, size, i == s_dropPick ? WHITE : BLACK, 1, 0, wide - 22);
	}
	if (bar) {
		s_trackY = y + EDGE + 4, s_trackH = h - 2 * EDGE - 8;
		Hit(x + w - EDGE - 14, y, 14 + EDGE, h, A_SCROLL);
		Fill(x + w - EDGE - 9, s_trackY, 4, s_trackH, DEEP);
		Fill(x + w - EDGE - 9, s_trackY + s_trackH * s_dropScroll / item.count, 4, s_trackH * s_dropRows / item.count, BLACK);
	}
}

static void Render() {
	s_hots.clear();
	s_modal = 0;
	DrawGround();
	Box(BOX_X, BOX_Y, BOX_W, BOX_H);
	if (!s_haveGame || s_forceSetup || s_measuring || s_unpacking) DrawSetup();
	else {
		DrawTabs();
		if (s_page == PAGE_CONTROLS) DrawControls();
		else if (s_page == PAGE_LINK) DrawLink();
		else DrawRows(s_column);
	}
	DrawPlay();
	if (s_drop >= 0) DrawDrop();
}

// What the mouse is on now

static void FindHover() {
	Hot now = {};
	for (size_t i = s_hots.size(); i-- > s_modal;) {
		const Hot & h = s_hots[i];
		if (s_mouseX >= h.x && s_mouseX < h.x + h.w && s_mouseY >= h.y && s_mouseY < h.y + h.h) { now = h; break; }
	}
	if (now.action == s_hover.action && now.a == s_hover.a && now.b == s_hover.b) return;
	s_hover = now;
	if (now.action == A_PICK) s_dropPick = now.a;
	// the last row the mouse was on stays highlighted when it leaves
	if (s_drop < 0 && now.action >= A_ROW && now.action < A_ROW_END) s_focus = now.a;
	Redraw();
}

static void OpenDrop(int index) {
	Item & item = Items()[index];
	if (!item.value || Locked(item) || index >= (int)std::size(s_rowY)) return;
	s_focus = s_drop = index;
	s_dropPick = Shown(item);
	s_dropScroll = s_dropPick - 6;
	s_dropWidth = 0;   // as wide as its longest entry
	for (int i = 0; i < item.count; i++) s_dropWidth = (std::max)(s_dropWidth, Width(item.text(i), 26));
}

// Highlights an entry and scrolls to it
static void DropPick(int pick) {
	Item & item = Items()[s_drop];
	s_dropPick = (std::max)(0, (std::min)(pick, item.count - 1));
	if (s_dropPick < s_dropScroll) s_dropScroll = s_dropPick;
	if (s_dropPick >= s_dropScroll + s_dropRows) s_dropScroll = s_dropPick - s_dropRows + 1;
}

static void DragScroll() {
	if (s_drop < 0 || s_trackH <= 0) return;
	Item & item = Items()[s_drop];
	s_dropScroll = (int)((s_mouseY - s_trackY) / s_trackH * item.count - s_dropRows / 2.f + 0.5f);
	s_dropScroll = (std::max)(0, (std::min)(s_dropScroll, item.count - s_dropRows));
}

static void ShowPage(int page) {
	CommitTyped();
	s_page = (page + PAGES) % PAGES;
	s_focus = s_linkFocus = -1;
	CloseDrop();
	s_waitRow = -1;
}

static void Step(int index, int by) {
	std::vector<Item> & items = Items();
	if (index < 0 || index >= (int)items.size()) return;
	Set(items[index], Shown(items[index]) + by);
}

static void Play();
static bool s_played;   // the game was started
static SDL_Process * s_game;
static void OpenMods(int id);
static void UnpackMods();
static void StartUnpack(const std::wstring & disc, bool play);

// Opens a row's list, or toggles it if it has two values
static void Activate(int index) {
	std::vector<Item> & items = Items();
	if (index < 0 || index >= (int)items.size()) return;
	Item & item = items[index];
	s_focus = index;
	if (item.id == IT_RESET && !Locked(item)) DefaultControls();
	else if (item.id >= IT_SKINS && item.id <= IT_SAVE) OpenMods(item.id);
#ifdef __ANDROID__
	else if (item.id == IT_PLACE) {
		if (Ask(OnCard() ? "Move the game to this device?" : "Move the game to the SD card?", "No", "Move")) StartUnpack(L"", false);
	}
#endif
#ifdef __ANDROID__
	else if (item.id == IT_SENS) {   // no keyboard to type the limit on, so it gets its list
#else
	else if (item.id == IT_SENS || item.id == IT_FPS) {
#endif
		if (!Locked(item)) s_typeRow = index, s_typed.clear();
	} else if (item.count == 2) Set(item, !Shown(item));
	else OpenDrop(index);
}

static void MoveFocus(int by) {
	int count = (int)Items().size();
	if (!count || !s_haveGame) return;
	s_focus = s_focus < 0 ? (by > 0 ? 0 : count - 1) : (s_focus + by + count) % count;
}

static void Unbind(int row, int column) {
	if (column < 2) s_controlKeys[row][column] = 0;
	else if (row < pads::BUTTONS) s_controlPad[row] = -1;
	s_waitRow = -1;
}

static void Click(const Hot & hot) {
	if (hot.action != A_CELL) s_waitRow = -1;
	CommitTyped();
	switch (hot.action) {
	case A_TAB: ShowPage(hot.a); break;
	case A_PLAY: Play(); break;
	case A_ROW: Activate(hot.a); break;
	case A_PREV: s_focus = hot.a; Step(hot.a, -1); break;
	case A_NEXT: s_focus = hot.a; Step(hot.a, 1); break;
	case A_PICK: Set(Items()[s_drop], hot.a); CloseDrop(); break;
	case A_CLOSE: CloseDrop(); break;
	case A_SCROLL: s_dragging = true; SDL_CaptureMouse(true); DragScroll(); break;
	case A_CELL:
		if (s_waitRow == hot.a && s_waitColumn == hot.b) {   // pressed again while it waits: clear it
			Unbind(hot.a, hot.b);
			break;
		}
		s_waitRow = hot.a, s_waitColumn = hot.b;
		s_padBefore = 0xFFFF;
		break;
	case A_LINK: s_linkFocus = -1; LinkPress(hot.a); break;
#ifdef __ANDROID__
	case A_LOG: if (!CallActivity("shareLog", "()Z").z) Say(L"There is no log yet. Play first.", SDL_MESSAGEBOX_INFORMATION); break;
#endif
	case A_SETUP: {
		if (s_disc.empty()) ChooseDisc(false);
		else StartUnpack(s_disc, false);
		break;
	}
	}
}

static bool WaitMouse(int key) {
	if (s_waitRow < 0 || s_waitColumn >= 2) return false;
	s_controlKeys[s_waitRow][s_waitColumn] = key;
	s_waitRow = -1;
	return true;
}
static void Key(int key) {
	if (s_waitRow >= 0) {
		if (key == VK_DELETE) {
			Unbind(s_waitRow, s_waitColumn);
			return;
		}
		if (s_waitColumn < 2 && key != VK_ESCAPE && key > 0 && key < 256) s_controlKeys[s_waitRow][s_waitColumn] = key;
		else if (key != VK_ESCAPE) return;
		s_waitRow = -1;
		return;
	}
	if (s_typeRow >= 0) {
		if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) key = '0' + key - VK_NUMPAD0;
		if (key >= '0' && key <= '9' && s_typed.size() < 4) s_typed += (wchar_t)key;
		else if (key == VK_BACK && !s_typed.empty()) s_typed.pop_back();
		else if (key == VK_RETURN) CommitTyped();
		else if (key == VK_ESCAPE) s_typeRow = -1;
		return;
	}
	if (s_drop >= 0) {
		switch (key) {
		case VK_UP: DropPick(s_dropPick - 1); break;
		case VK_DOWN: DropPick(s_dropPick + 1); break;
		case VK_PRIOR: DropPick(s_dropPick - s_dropRows); break;
		case VK_NEXT: DropPick(s_dropPick + s_dropRows); break;
		case VK_HOME: DropPick(0); break;
		case VK_END: DropPick(1 << 20); break;
		case VK_RETURN: case VK_SPACE: Set(Items()[s_drop], s_dropPick); CloseDrop(); break;
		case VK_ESCAPE: CloseDrop(); break;
		}
		return;
	}
	bool shift = SDL_GetModState() & SDL_KMOD_SHIFT, control = SDL_GetModState() & SDL_KMOD_CTRL;
	if (s_page == PAGE_LINK && s_haveGame && !s_forceSetup) {
		int digit = key >= VK_NUMPAD0 && key <= VK_NUMPAD9 ? key - VK_NUMPAD0 : key >= '0' && key <= '9' ? key - '0' : -1;
		switch (key) {
		case VK_UP: LinkMove(0, -1); return;
		case VK_DOWN: LinkMove(0, 1); return;
		case VK_LEFT: LinkMove(-1, 0); return;
		case VK_RIGHT: LinkMove(1, 0); return;
		case VK_BACK: LinkKey(LINK_DELETE); return;
		case VK_SPACE: if (s_linkFocus >= 0) LinkPress(s_linkFocus); return;
		}
		if (digit >= 0) { LinkKey(digit); return; }
	}
	switch (key) {
	case VK_UP: MoveFocus(-1); break;
	case VK_DOWN: MoveFocus(1); break;
	case VK_TAB:
		if (control) ShowPage(s_page + (shift ? -1 : 1));
		else MoveFocus(shift ? -1 : 1);
		break;
	case VK_LEFT: Step(s_focus, -1); break;
	case VK_RIGHT: Step(s_focus, 1); break;
	case VK_PRIOR: ShowPage(s_page - 1); break;
	case VK_NEXT: ShowPage(s_page + 1); break;
	case VK_SPACE: if (s_focus >= 0) Activate(s_focus); break;
	case VK_RETURN: Play(); break;
	case VK_ESCAPE: Post(POST_CLOSE); break;
	}
}

// The pads, thirty times a second
static void Pad() {
	static int minutes;   // redraw when the Link code's minutes change
	if (s_page == PAGE_LINK && LinkMinutes() != minutes) minutes = LinkMinutes(), Redraw();
	uint16_t now = 0, buttons = 0;
	for (int port = 0; port < 4; port++) {
		pads::State state = pads::Read(port);
		buttons |= state.buttons;
		if (state.ly > 20000) now |= 1 << pads::UP;
		if (state.ly < -20000) now |= 1 << pads::DOWN;
		if (state.lx < -20000) now |= 1 << pads::LEFT;
		if (state.lx > 20000) now |= 1 << pads::RIGHT;
	}
	now |= buttons;
	uint16_t pressed = now & ~s_padBefore;
	s_padBefore = now;
	if (!pressed || SDL_GetKeyboardFocus() != s_window) return;
	auto down = [pressed](int button) { return (pressed & 1 << button) != 0; };
	if (s_waitRow >= 0) {
		if (s_waitColumn != 2) return;
		for (int b = 0; b < pads::BUTTONS; b++) {   // real buttons only, not the stick read as the D-pad above
			if (!(pressed & buttons & 1 << b)) continue;
			if (s_waitRow < pads::BUTTONS) s_controlPad[s_waitRow] = b;
			s_waitRow = -1;
			break;
		}
	} else if (s_drop >= 0) {
		if (down(pads::UP)) DropPick(s_dropPick - 1);
		if (down(pads::DOWN)) DropPick(s_dropPick + 1);
		if (down(pads::A)) Set(Items()[s_drop], s_dropPick), CloseDrop();
		else if (down(pads::B)) CloseDrop();
	} else {
		bool link = s_page == PAGE_LINK && s_haveGame && !s_forceSetup;
		if (link) {
			if (down(pads::UP) || down(pads::DOWN) || down(pads::LEFT) || down(pads::RIGHT)) LinkMove(down(pads::RIGHT) - down(pads::LEFT), down(pads::DOWN) - down(pads::UP));
			if (down(pads::A) && s_linkFocus >= 0) LinkPress(s_linkFocus);
			if (down(pads::B) || down(pads::X)) LinkKey(LINK_DELETE);
		} else {
			if (down(pads::UP)) MoveFocus(-1);
			if (down(pads::DOWN)) MoveFocus(1);
			if (down(pads::LEFT)) Step(s_focus, -1);
			if (down(pads::RIGHT)) Step(s_focus, 1);
			if (down(pads::A)) Activate(s_focus < 0 ? 0 : s_focus);
		}
		if (down(pads::LB) || down(pads::LT)) ShowPage(s_page - 1);
		if (down(pads::RB) || down(pads::RT)) ShowPage(s_page + 1);
		if (down(pads::START)) { Play(); return; }
	}
	Redraw();
}

static void LoadSettings(const Options & o) {
	Settings & s = s_set;
	s = {};
	// the saved size, else the largest that fits in it
	for (size_t i = 0; i < s_modes.size(); i++)
		if (s_modes[i].first <= o.width && s_modes[i].second <= o.height) s.resolution = (int)i;
	s.fullscreen = o.fullscreen;
	for (int i = 0; i < (int)std::size(s_logics); i++) if (s_logics[i] == o.logic) s.logic = i;
	s.vsync = o.vsync;
	for (int i = 0; i < OUTPUTS; i++) if (o.speakers == s_outputs[i].word) s.output = i;
	s.customMusic = o.customMusic;
	s.musicVolume = (o.musicVolume + 2) / 5;
	s.effectVolume = (o.effectVolume + 2) / 5;
	s.musicShuffle = o.musicShuffle;
	s.hdr = o.hdr;
	for (int i = 0; i < SAMPLES; i++) if (s_samples[i] <= o.msaa) s.msaa = i;
	for (int i = 0; i < (int)std::size(s_scales); i++) if (s_scales[i] <= o.scale) s.scale = i;
	for (int i = 0; i < ANISOTROPIES; i++) if (s_anisotropies[i] <= o.anisotropy) s.anisotropy = i;
	for (int i = 0; i < DRAWS; i++) if (s_draws[i] == o.draw) s.draw = i;
	for (int i = 0; i < OBJECTS; i++) if (s_objects[i] == o.objects) s.objects = i;
	s.fog = !o.noFog;
	s.camera = !o.freeLook ? 0 : o.cameraRecenter ? 1 : 2;
	s.bars = o.bars;
	s.speedNumber = o.speedNumber;
	s.icons = o.icons;
	s.dx11 = o.dx11;
	s.xboxDsp = o.xboxDsp;
	s.boost = o.boost;
	s.snow = o.snow;
	s.fps = o.fps <= 0 ? 0 : std::clamp(o.fps, FPS_LEAST, FPS_MOST) - FPS_LEAST + 1;
	s.touch = o.touch;
	s.mouseSens = (o.mouseSens < 1 ? 1 : o.mouseSens > SENS_MOST ? SENS_MOST : o.mouseSens) - 1;
	s.stickSens = (o.stickSens < 10 ? 10 : o.stickSens > 400 ? 400 : o.stickSens) / 5 - 2;
	s.stickInvert = o.stickInvert;
	s.stickDead = o.stickDead < 0 ? 0 : o.stickDead > 60 ? 60 : o.stickDead;
	s.start = o.start >= 0 && o.start < STARTS ? o.start : 0;
	for (size_t i = 0; i < s_missions.size(); i++)
		if (o.start >= STARTS && s_missions[i].chapter == o.missionChapter && s_missions[i].mission == o.missionNumber) s.start = STARTS + (int)i;
	s.character = o.character >= 0 && o.character < (int)std::size(s_characters) ? o.character : 0;
	// the saved language if the disc has it, else English, else the first
	for (size_t i = 0; i < s_languagesHere.size(); i++) if (s_languagesHere[i] == 1) s.language = (int)i;
	for (size_t i = 0; i < s_languagesHere.size(); i++) if (s_languagesHere[i] == o.language) s.language = (int)i;
	// the controls, as host/input.cpp reads them
	DefaultControls();
	const char * p = o.keys.c_str();
	for (int i = 0; i < pads::CONTROLS && p && *p; i++) {
		int first = 0, second = 0;
		sscanf(p, "%d:%d", &first, &second);
		s_controlKeys[i][0] = first > 0 && first < 256 ? first : 0;
		s_controlKeys[i][1] = second > 0 && second < 256 ? second : 0;
		p = strchr(p, ',');
		if (p) p++;
	}
	p = o.pad.c_str();
	for (int i = 0; i < pads::BUTTONS && p && *p; i++) {
		int from = atoi(p);
		if (from >= -1 && from < pads::BUTTONS) s_controlPad[i] = from;
		p = strchr(p, ',');
		if (p) p++;
	}
}

// start: where this run starts (an entry of the Start In list)
static bool Save(Options & o, int & start) {
	const Settings & s = s_set;
	o = Read();
	o.width = s_modes[s.resolution].first;
	o.height = s_modes[s.resolution].second;
	o.logic = s_logics[s.logic];
	o.draw = s_draws[s.draw];
	o.objects = s_objects[s.objects];
	o.freeLook = s.camera != 0;
	o.cameraRecenter = s.camera != 2;
	o.bars = s.bars != 0;
	o.speedNumber = s.speedNumber != 0;
	o.icons = s.icons;
	if (o.dx11 != (s.dx11 != 0)) o.dx11 = !o.dx11, o.shaders.clear();   // its shaders are compiled at the next start
	o.xboxDsp = s.xboxDsp;
	o.boost = s.boost != 0;
	o.snow = s.snow;
	o.fps = s.fps ? FPS_LEAST - 1 + s.fps : 0;
	o.touch = s.touch != 0;
	o.mouseSens = s.mouseSens + 1;
	o.stickSens = 10 + s.stickSens * 5;
	o.stickDead = s.stickDead;
	o.stickInvert = s.stickInvert != 0;
	o.noFog = !s.fog;
	o.anisotropy = s_anisotropies[s.anisotropy];
	o.msaa = s_samples[s.msaa];
	o.scale = s_scales[s.scale];
	o.vsync = s.vsync != 0;
	o.speakers = s_outputs[s.output].word;
	o.customMusic = s.customMusic;
	o.musicVolume = s.musicVolume * 5;
	o.effectVolume = s.effectVolume * 5;
	o.musicShuffle = s.musicShuffle;
	o.hdr = s.hdr != 0;
	if (s.language >= 0 && s.language < (int)s_languagesHere.size()) o.language = s_languagesHere[s.language];
	o.fullscreen = s.fullscreen != 0;
	o.character = s.character;
	start = s.start;
	if (start < 0 || start >= STARTS + (int)s_missions.size()) start = 0;
	if (start >= STARTS) {   // from the list of every mission
		o.start = STARTS;
		o.missionChapter = s_missions[start - STARTS].chapter;
		o.missionNumber = s_missions[start - STARTS].mission;
	} else {
		o.start = start;
		o.missionChapter = start >= START_STAGES ? s_starts[start].chapter : -1;
		o.missionNumber = s_starts[start].mission;
	}
	bool usualKeys = !memcmp(s_controlKeys, pads::DEFAULT_KEYS, sizeof s_controlKeys), usualPad = true;
	o.keys.clear();
	o.pad.clear();
	for (int i = 0; i < pads::CONTROLS && !usualKeys; i++)
		o.keys += std::to_string(s_controlKeys[i][0]) + ":" + std::to_string(s_controlKeys[i][1]) + (i + 1 < pads::CONTROLS ? "," : "");
	for (int i = 0; i < pads::BUTTONS; i++) usualPad = usualPad && s_controlPad[i] == i;
	for (int i = 0; i < pads::BUTTONS && !usualPad; i++) o.pad += std::to_string(s_controlPad[i]) + (i + 1 < pads::BUTTONS ? "," : "");
	return Write(o);
}

static void StartUnpack(const std::wstring & disc, bool play) {
	if (s_unpacking) return;
#ifdef __ANDROID__
	if (!disc.empty() && !Card().empty()) s_gameHome = Ask("Where should the game go?", "This Device", "SD Card") ? Card() : L"";
#endif
	s_unpacking = true;
	s_playWhenUnpacked = play;
	s_progress = 0;
	s_disc = disc;
	CloseDrop();
	SDL_SetWindowTitle(s_window, "Unpacking your disc image...");
	HANDLE thread = CreateThread(nullptr, 0, UnpackThread, new UnpackJob{ disc }, 0, nullptr);
	if (thread) CloseHandle(thread);
	Redraw();
}

// Encodes the songs the cache lacks, on as many threads as the processor has
struct MusicJob { std::vector<musiccache::SongFile> songs; };

static DWORD WINAPI MusicThread(void * parameter) {
	MusicJob * job = (MusicJob *)parameter;
	unsigned long long total = 0;
	for (auto & song : job->songs) total += musiccache::Length(song);
	std::atomic<long long> done = 0;
	std::atomic<size_t> next = 0;
	std::vector<std::thread> workers;
	size_t count = (std::min)(job->songs.size(), (size_t)(std::max)(1u, std::thread::hardware_concurrency()));
	std::atomic<size_t> running = count;
	std::vector<char> failed(job->songs.size());
	for (size_t i = 0; i < count; i++)
		workers.emplace_back([&] {
			for (size_t n; (n = next++) < job->songs.size();) failed[n] = !musiccache::Prepare(job->songs[n], &done);
			running--;
		});
	while (running > 0) {
		Sleep(100);
		if (total) Post(POST_MUSIC_PROGRESS, (intptr_t)(std::min)(999ull, done * 1000ull / total));
	}
	for (auto & worker : workers) worker.join();
	auto * gone = new std::vector<std::wstring>;
	for (size_t n = 0; n < job->songs.size(); n++)
		if (failed[n]) gone->push_back(job->songs[n].source.wstring());
	Post(POST_MUSIC_DONE, 0, gone);
	delete job;
	return 0;
}

// Returns false if the cache has every song, after tidying it
static bool StartMusic() {
	if (s_encoding) return true;
	fs::path folder = musiccache::Folder(PathOf(s_folder));
	bool listed;
	std::vector<musiccache::SongFile> songs = musiccache::List(folder, &listed), missing;
	for (auto & song : songs)
		if (!musiccache::Ready(song) && std::find(s_musicFailed.begin(), s_musicFailed.end(), song.source.wstring()) == s_musicFailed.end())
			missing.push_back(song);
	if (missing.empty()) {
		musiccache::Clean(folder, songs, listed);
		return false;
	}
	s_encoding = true;
	s_musicProgress = 0;
	HANDLE thread = CreateThread(nullptr, 0, MusicThread, new MusicJob{ missing }, 0, nullptr);
	if (!thread) {
		s_encoding = false;
		return false;
	}
	CloseHandle(thread);
	Redraw();
	return true;
}

static void OpenFolder(const std::wstring & path) {
#ifdef __ANDROID__   // only mods (ModsProvider.java)
	std::string folder = HostNativePath(path.c_str());
	if (!CallActivity("openFolder", "(Ljava/lang/String;)Z", &folder).z) Say(L"This device has no Files app to open the folder with.", SDL_MESSAGEBOX_WARNING);
#else
	HostOpenFolder(path.c_str());
#endif
}

// The Mods page. Skins exports every character's textures to mods/skins to paint over (host/skins.cpp). Custom
// characters replace the disc's files (host/files.cpp).
static std::wstring ModsFolder(const wchar_t * kind) {
	std::wstring folder = s_folder + L"mods";
	CreateDirectoryW(folder.c_str(), nullptr);
	folder += std::wstring(L"\\") + kind;
	CreateDirectoryW(folder.c_str(), nullptr);
	return folder;
}

static std::wstring DataFolder() {
	wchar_t data[MAX_PATH];
	return GetEnvironmentVariableW(L"JSRF_DATA", data, MAX_PATH) ? std::wstring(data) + L"\\" : s_folder + L"game\\";
}

// Files under mods, skipping music, graffiti and skins
static void ModFiles(const fs::path & folder, std::vector<fs::path> & out) {
	std::error_code error;
	for (auto it = fs::recursive_directory_iterator(folder, fs::directory_options::skip_permission_denied, error);
	     !error && it != fs::recursive_directory_iterator(); it.increment(error)) {
		std::string name = TextOf(it->path().filename());
		for (char & c : name) c = (char)tolower((unsigned char)c);
		if (it.depth() == 0 && it->is_directory(error) && (name == "music" || name == "graffiti" || name == "skins")) { it.disable_recursion_pending(); continue; }
		if (it->is_regular_file(error)) out.push_back(it->path());
	}
}

// _wfopen, because on Android the game may be inside the app
static bool ReadCharacter(int character, std::vector<uint8_t> & out) {
	FILE * f = _wfopen((DataFolder() + L"Media\\Player\\" + Wide(skin::FILE_NAME[character]) + L".dat").c_str(), L"rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	out.resize(size > 0 ? size : 0);
	bool ok = !out.empty() && fread(out.data(), 1, out.size(), f) == out.size();
	fclose(f);
	return ok;
}

// Write mods/skins/<Name>/1.png, 2.png... for files that aren't there yet
static void PutSkins() {
	std::wstring skins = ModsFolder(L"skins");
	for (int c = 0; c < skin::CHARACTERS; c++) {
		std::vector<uint8_t> dat;
		if (!ReadCharacter(c, dat)) continue;
		std::vector<skin::Picture> pictures = skin::Pictures(dat.data(), dat.size());
		if (pictures.empty()) continue;
		std::wstring folder = skins + L"\\" + Wide(skin::NAME[c]);
		CreateDirectoryW(folder.c_str(), nullptr);
		for (size_t n = 0; n < pictures.size(); n++) {
			std::wstring path = folder + L"\\" + std::to_wstring(n + 1) + L".png";
			if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) continue;
			std::vector<uint32_t> pixels = skin::Decode(dat.data() + pictures[n].at, pictures[n].width, pictures[n].format);
			HostPngSave(path.c_str(), pixels.data(), pictures[n].width, pictures[n].width, true);
		}
	}
}

static std::string Extension(const fs::path & path) {
	std::string extension = TextOf(path.extension());
	for (char & c : extension) c = (char)tolower((unsigned char)c);
	return extension;
}
static bool IsArchive(const fs::path & path) {
	std::string extension = Extension(path);
	return extension == ".zip" || extension == ".7z" || extension == ".rar";
}

#ifndef __ANDROID__
// No links, only plain files and folders
static bool OnlyFiles(const fs::path & folder) {
	std::error_code error;
	fs::recursive_directory_iterator it(folder, error), end;
	for (; !error && it != end; it.increment(error)) {
		fs::file_status is = it->symlink_status(error);
		if (error || (!fs::is_directory(is) && !fs::is_regular_file(is))) return false;
		if (fs::is_regular_file(is) && (it->hard_link_count(error) != 1 || error)) return false;
	}
	return !error;
}
#endif

// links: set when it was refused for having one
static bool Extract(const fs::path & archive, const fs::path & into, bool * links = nullptr) {
#ifdef __ANDROID__
	struct archive * in = archive_read_new();
	archive_read_support_format_zip(in);
	archive_read_support_format_7zip(in);
	archive_read_support_format_rar(in);
	archive_read_support_format_rar5(in);
	bool ok = archive_read_open_filename(in, archive.c_str(), 1 << 16) == ARCHIVE_OK;
	int files = 0;
	std::vector<char> buffer(1 << 16);
	for (archive_entry * entry; ok;) {
		int next = archive_read_next_header(in, &entry);
		if (next == ARCHIVE_EOF) break;
		const char * path = next >= ARCHIVE_WARN ? archive_entry_pathname(entry) : nullptr;
		if (!path) { ok = false; break; }
		if (archive_entry_filetype(entry) != AE_IFREG) continue;
		std::string name = path;
		for (char & c : name) c = c == '\\' ? '/' : strchr(":*?\"<>|", c) ? '_' : c;   // not allowed in shared storage
		fs::path inside = fs::path(name).lexically_normal();
		if (inside.empty() || inside.is_absolute() || *inside.begin() == "..") { ok = false; break; }
		std::error_code error;
		fs::create_directories((into / inside).parent_path(), error);
		FILE * out = fopen((into / inside).c_str(), "wb");
		if (!out) { ok = false; break; }
		la_ssize_t got;
		while ((got = archive_read_data(in, buffer.data(), buffer.size())) > 0 && ok) ok = fwrite(buffer.data(), 1, got, out) == (size_t)got;
		ok = !fclose(out) && ok && got == 0;
		files++;
	}
	archive_read_free(in);
	return ok && files;
#else
	// Windows and macOS tar read all three, Linux's GNU tar reads none, so try other tools too
	std::string extension = Extension(archive), from = TextOf(archive), to = TextOf(into);
	std::vector<std::vector<std::string>> tools = { { "tar", "-xf", from, "-C", to }, { "bsdtar", "-xf", from, "-C", to },
		{ "7z", "x", "-y", "-o" + to, from }, { "7zz", "x", "-y", "-o" + to, from } };
	if (extension == ".zip") tools.push_back({ "unzip", "-q", "-o", from, "-d", to });
	if (extension == ".rar") tools.push_back({ "unrar", "x", "-o+", from, to + "/" });
	for (const auto & tool : tools) {   // each in an empty folder, or a link left by one would lead the next out of it
		std::error_code error;
		fs::remove_all(into, error);
		if (!fs::create_directories(into, error)) return false;
		if (sys::Run(tool) != 0) continue;
		bool fine = OnlyFiles(into);
		if (links) *links = !fine;
		return fine;
	}
	return false;
#endif
}

// Unpack new archives in mods into a folder of the same name
static void UnpackMods() {
	std::vector<fs::path> files;
	ModFiles(PathOf(s_folder + L"mods"), files);
	for (const fs::path & archive : files) {
		if (!IsArchive(archive)) continue;
		std::error_code error;
		fs::path into = archive.parent_path() / archive.stem();
		if (fs::exists(into, error)) continue;
		fs::create_directories(into, error);
		bool links = false;
		if (!Extract(archive, into, &links)) {
			fs::remove_all(into, error);
			if (links) Say(Wide(TextOf(archive.filename())) + L" was not unpacked because it contains links, which mods never need. Only use mods from people you trust.", SDL_MESSAGEBOX_WARNING);
			else Say(L"Could not unpack " + Wide(TextOf(archive.filename())) + L". Unpack it into mods/characters yourself.", SDL_MESSAGEBOX_WARNING);
		}
	}
}

#ifdef __ANDROID__
// Android hides an app's folder from the player, so files are picked and copied in
struct Picked { int id; std::vector<std::string> files; };

static void PickMods(int id) {
	static const SDL_DialogFileFilter all = { "All files", "*" };
	if (s_adding) return;
	SDL_ShowOpenFileDialog([](void * id, const char * const * files, int) {
		Picked * picked = new Picked{ (int)(intptr_t)id };
		for (; files && *files; files++) picked->files.push_back(*files);
		Post(POST_MODS_PICKED, 0, picked);
	}, (void *)(intptr_t)id, s_window, &all, 1, nullptr, true);
}

// Moves a picked file into its folder of mods. An archive becomes a folder of its name, replacing the old one.
// Returns the error, or nothing.
static std::wstring AddMod(int id, const fs::path & file) {
	std::string name = TextOf(file.filename()), extension = Extension(file);
	fs::path from = file, to = PathOf(ModsFolder(id == IT_CUSTOM ? L"characters" : id == IT_GRAFFITI ? L"graffiti" : L"music"));
	std::error_code error;
	if (id == IT_GRAFFITI) {
		for (char & c : name) c = (char)tolower((unsigned char)c);
		if (name != "ss.png" && name != "s.png" && name != "m.png" && name != "l.png" && name != "xl.png")
			return L"Graffiti pictures have to be named ss.png, s.png, m.png, l.png or xl.png.";
	} else if (IsArchive(file)) {
		name = TextOf(file.stem());
		if (name.empty() || name == "." || name == "..") return L"Could not unpack " + Wide(TextOf(file.filename())) + L".";
		from = file.parent_path() / "unpacked";
		fs::create_directories(from, error);
		if (!Extract(file, from)) return L"Could not unpack " + Wide(TextOf(file.filename())) + L".";
		fs::remove_all(to / name, error);
	} else if (id == IT_MUSIC && extension != ".mp3" && extension != ".flac" && extension != ".wav")
		return L"Songs have to be .mp3, .flac or .wav.";
	fs::rename(from, to / name, error);
	return error ? L"Could not add " + Wide(name) + L"." : L"";
}

static void AddMods(Picked * picked) {
	fs::path work = PathOf(s_folder + L"adding");
	std::error_code error;
	std::wstring * failed = new std::wstring;
	for (const std::string & address : picked->files) {
		fs::remove_all(work, error);
		fs::create_directories(work, error);
		std::string folder = TextOf(work);
		std::wstring wrong = L"Could not read the file.";
		if (CallActivity("copyPicked", "(Ljava/lang/String;Ljava/lang/String;)Z", &address, &folder).z)
			if (fs::directory_iterator copied(work, error); !error && copied != fs::directory_iterator()) wrong = AddMod(picked->id, copied->path());
		if (failed->empty()) *failed = wrong;
	}
	fs::remove_all(work, error);
	delete picked;
	Post(POST_MODS_ADDED, 0, failed);
}
#else
static void PickMods(int id) { OpenFolder(ModsFolder(id == IT_CUSTOM ? L"characters" : id == IT_GRAFFITI ? L"graffiti" : L"music")); }
#endif

static void OpenMods(int id) {
	switch (id) {
	case IT_SKINS: PutSkins(); OpenFolder(ModsFolder(L"skins")); break;
	case IT_CUSTOM: PickMods(id); UnpackMods(); break;
	case IT_GRAFFITI: case IT_MUSIC: PickMods(id); break;
	case IT_ALL: OpenFolder(s_folder + L"mods"); break;
	}
}

static void Play() {
	if (s_unpacking || s_measuring || s_playWhenEncoded || s_adding) return;
	if (!HaveGame()) {
		std::wstring disc = FindDisc();
		if (disc.empty()) ChooseDisc(true);
		else StartUnpack(disc, true);
		return;
	}
	Options o;
	int start;
	if (!Save(o, start)) {
		Say(L"Could not write jsrf.ini.", SDL_MESSAGEBOX_ERROR);
		return;
	}
	UnpackMods();
	// encode custom music first: songs may have been added since the launcher started
	if (o.customMusic && StartMusic()) {
		s_playWhenEncoded = true;
		Redraw();
		return;
	}
#ifdef __ANDROID__
	StartGame();
#else
	fs::path game = GameProgram();
	std::error_code error;
	bool here = fs::exists(game, error);
	if (!here || !(s_game = Launch(game))) {
		// give the system's reason: an antivirus, a blocked download and a bad copy look alike without it
		Say(here ? L"Could not start Jet2.\n\n" + Wide(SDL_GetError())
		         : L"Could not start Jet2.\n\n" + Wide(PROGRAM("Jet2")) + L" is not beside the launcher. If it was there, your antivirus may have removed it.", SDL_MESSAGEBOX_ERROR);
		return;
	}
	s_played = true;
#endif
	s_closed = true;
}

// Whether the disc is unpacked, else the disc image next to the launcher
static void LookForGame() {
	s_haveGame = HaveGame();
	s_disc = s_haveGame ? L"" : FindDisc();
}

// The update rate for a screen: its refresh rate, rounded up
static int UpdateRate(float refresh) {
	for (int rate : s_logics) if (rate >= refresh - 1) return rate;
	return s_logics[std::size(s_logics) - 1];
}
static float RefreshRate() {
	const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	return mode && mode->refresh_rate > 0 ? mode->refresh_rate : 60;
}

// The first start of a version: the game runs hidden and compiles its shaders, and once also finds the display settings
// this computer can hold (host/specs.cpp)
static std::thread s_specs;
static std::atomic<bool> s_specsStop;
static std::wstring SpecsIni() { return s_folder + L".specs\\jsrf.ini"; }

static void RunSpecs(Options o, float refresh) {
	const Options before = o;
	const bool measure = o.specs < 1;
	const fs::path folder = PathOf(s_folder) / ".specs", save = folder / "save";
	std::error_code error;
	fs::remove_all(folder, error);
	fs::create_directories(save, error);
	if (measure) {
		DesktopSize(o.width, o.height);
		o.logic = UpdateRate(refresh), o.scale = 100, o.objects = 500, o.anisotropy = 1, o.msaa = 1, o.draw = 10000, o.snow = o.snowAuto = 1;
	}
	o.fullscreen = true, o.vsync = false, o.fps = 0, o.customMusic = 0;
	o.specs = 0;
	o.others = { "sync=0\n" };
	const std::map<std::string, std::string> how = {
		{ "JSRF_SPECS", measure ? std::to_string(refresh) : "0" }, { "JSRF_INI", TextOf(folder / "jsrf.ini") }, { "JSRF_SAVE", TextOf(save) },
		{ "JSRF_START", "1,20,2" }, { "JSRF_AUTO", "1" }, { "JSRF_BACKGROUND", "1" }, { "JSRF_MUTE", "1" }, { "JSRF_INPUTLOG", "0" }, { "JSRF_DISCORD", "-" } };
	// ended without progress for a minute: it hangs
	Uint64 moved = SDL_GetTicks();
	int progress = 0;
	auto wait = [&] {
		int now = 0;
		if (FILE * file = apk::Open(save / "progress", "r")) {
			if (fscanf(file, "%d", &now) != 1) now = 0;
			fclose(file);
		}
		if (now > progress) progress = now, moved = SDL_GetTicks(), Post(POST_SPECS_PROGRESS, now);
		SDL_Delay(100);
		return !s_specsStop && SDL_GetTicks() - moved < 60000;
	};
	if (Write(o, SpecsIni())) {
#ifdef __ANDROID__
		std::string lines;
		for (auto & each : how) lines += each.first + "=" + each.second + "\n";
		StartGame(lines.c_str());
		while (wait() && (GameRunning() || (!progress && SDL_GetTicks() - moved < 5000))) {}
#else
		bool ended = false;
		if (SDL_Process * process = Launch(GameProgram(), how)) {
			while (!(ended = SDL_WaitProcess(process, false, nullptr)) && wait()) {}
			if (!ended) SDL_KillProcess(process, true), SDL_WaitProcess(process, true, nullptr);
			SDL_DestroyProcess(process);
		}
#endif
	}
	const bool left = s_specsStop || fs::exists(save / "left", error);   // GameActivity.java
	if (left) {   // doesn't count as a try
		Options now = Read();
		now.specs = before.specs, now.shaders = before.shaders;
		Write(now);
		fs::remove_all(folder, error);
	}
	Post(POST_SPECS_DONE, left);
}

static bool StartSpecs();
static void SpecsDone(bool again = false) {
	if (s_specs.joinable()) s_specs.join();
	s_measuring = false;
	if (again && StartSpecs()) return;
	const Options found = Read(SpecsIni());
	std::error_code error;
	fs::remove_all(PathOf(s_folder) / ".specs", error);
	Options o;
	int start;
	Save(o, start);
	if (found.specs > 0 && o.specs < 1) {
		DesktopSize(o.width, o.height);
		o.logic = found.logic, o.scale = found.scale, o.draw = found.draw, o.objects = found.objects;
		o.anisotropy = found.anisotropy, o.msaa = found.msaa, o.snow = o.snowAuto = found.snow;
		o.specs = 1;
	}
	Write(o);
	LoadSettings(o);
	BuildPages();
	StartMusic();
	Redraw();
	if (s_playWhenUnpacked) Play();
}

// Whether that is being done now
static bool StartSpecs() {
	if (!s_haveGame) return false;
	Options o = Read();
	if (o.specs < 1 && Read(SpecsIni()).specs > 0) {   // done, but Android closed the launcher meanwhile
		SpecsDone();
		return true;
	}
	if (o.specs >= 0 && o.shaders == JET2_VERSION) return false;
	// counted first, so that it's not tried forever if it goes wrong
	const Options before = o;
	if (o.specs < 0) o.specs++;
	o.shaders = JET2_VERSION;
	Write(o);
	s_measuring = true;
	s_progress = 0;
	CloseDrop();
	s_specs = std::thread(RunSpecs, before, RefreshRate());
	Redraw();
	return true;
}

// Handles what threads posted to the window
static bool Closing();
static void Posted(int message, intptr_t a, void * b) {
	switch (message) {
	case POST_CLOSE:
		if (Closing()) s_closed = true;
		break;
	case POST_DISC_CHOSEN: {
		std::unique_ptr<std::wstring> disc((std::wstring *)b);
		if (!HaveGame()) StartUnpack(*disc, a != 0);
		break;
	}
	case POST_LINK_DONE:
		LinkDoneNow((LinkDone *)b);
		Redraw();
		break;
	case POST_MUSIC_PROGRESS:
		s_musicProgress = (int)a;
		Redraw();
		break;
	case POST_MUSIC_DONE: {
		auto * failed = (std::vector<std::wstring> *)b;
		s_musicFailed.insert(s_musicFailed.end(), failed->begin(), failed->end());
		delete failed;
		s_encoding = false;
		Redraw();
		if (s_playWhenEncoded) {
			s_playWhenEncoded = false;
			Play();
		}
		break;
	}
#ifdef __ANDROID__
	case POST_MODS_PICKED: {
		Picked * picked = (Picked *)b;
		if (picked->files.empty()) { delete picked; break; }
		s_adding = true;
		std::thread(AddMods, picked).detach();
		Redraw();
		break;
	}
	case POST_MODS_ADDED: {
		std::unique_ptr<std::wstring> failed((std::wstring *)b);
		s_adding = false;
		StartMusic();
		Redraw();
		if (failed->empty()) SDL_ShowAndroidToast("Added. Press Play.", 0, -1, 0, 0);
		else Say(*failed, SDL_MESSAGEBOX_WARNING);
		break;
	}
#endif
	case POST_UNPACK_PROGRESS:
		s_progress = (int)a;
		Redraw();
		break;
	case POST_UNPACK_DONE: {
		const bool moved = s_disc.empty();
		s_unpacking = false;
		SDL_SetWindowTitle(s_window, "Jet Set Radio Future");
		LookForGame();
		if (!b && !moved) {
			FindMissions();
			s_set.language = 0;
			for (size_t i = 0; i < s_languagesHere.size(); i++) if (s_languagesHere[i] == 1) s_set.language = (int)i;
			BuildPages();
		}
		Redraw();
		if (b) Say((const wchar_t *)b, SDL_MESSAGEBOX_ERROR);
		else if (!moved && !StartSpecs() && s_playWhenUnpacked) Play();
		break;
	}
	case POST_SPECS_PROGRESS:
		s_progress = (int)a;
		Redraw();
		break;
	case POST_SPECS_DONE:
		SpecsDone(a != 0);
		break;
	}
}

// Writes the settings. Returns false while the disc is being unpacked, because game.partial would be left half
// written.
static bool Closing() {
	if (s_unpacking) return false;
	Options o;
	int start;
	Save(o, start);
	return true;
}

// For tests: JSRF_LAUNCHER_SHOT=file.png draws the window into that file and exits. JSRF_LAUNCHER_SCALE is the
// display's scale in percent. JSRF_LAUNCHER_VIEW="page list setup x y": the page, the row whose list is open (-1
// none), a setup screen (1: no disc, 2: unpacking, 3: no disc image found, 4: the pages, encoding music, 5: measuring) and the
// mouse.
static bool ShotDraw() {
	wchar_t view[64];
	if (!GetEnvironmentVariableW(L"JSRF_LAUNCHER_SHOT", nullptr, 0)) return false;
	int page = 0, list = -1, setup = 0, x = -1, y = -1;
	if (GetEnvironmentVariableW(L"JSRF_LAUNCHER_VIEW", view, 64)) swscanf(view, L"%d %d %d %d %d", &page, &list, &setup, &x, &y);
	BuildPages();
	ShowPage(page);
	s_forceSetup = setup != 0 && setup != 4;
	if (setup == 2) s_unpacking = true, s_progress = 420;
	if (setup == 4) s_encoding = true, s_musicProgress = 420;
	if (setup == 5) s_measuring = true, s_progress = 2420;
	if (setup == 3) s_disc.clear(), s_haveGame = false;
	s_mouseX = (float)x, s_mouseY = (float)y;
	// JSRF_LAUNCHER_LINK=make, or a code (tests): gets or enters a code on the Link page, and prints the result
	wchar_t link[32];
	if (GetEnvironmentVariableW(L"JSRF_LAUNCHER_LINK", link, 32)) {
		s_folder = Folder();
		if (wcscmp(link, L"make")) s_linkTyped = link;
		StartLink(s_linkTyped.empty() ? wire::LINK_MAKE : wire::LINK_TAKE, true);
		fprintf(stderr, "link: %ls%ls\n", s_linkCode.empty() ? L"" : (L"code " + s_linkCode + L" ").c_str(), s_linkSaid.c_str());
	}
	for (int pass = 0; pass < 3; pass++) {   // the first pass finds what's under the mouse and opens the list
		Render();
		FindHover();
		if (pass == 0 && list >= 0 && list < (int)Items().size()) OpenDrop(list);
	}
	return true;
}

static bool Shoot() {
	wchar_t path[MAX_PATH];
	if (!GetEnvironmentVariableW(L"JSRF_LAUNCHER_SHOT", path, MAX_PATH) || !ShotDraw()) return true;
	std::vector<uint32_t> opaque(s_pixels, s_pixels + (size_t)s_width * s_height);
	for (uint32_t & pixel : opaque) pixel |= 0xFF000000;
	HostPngSave(path, opaque.data(), (UINT)s_width, (UINT)s_height, true);
	return true;
}

#ifdef __APPLE__
// macOS runs a downloaded app from a random folder (App Translocation) until its quarantine is gone, and refuses the
// game inside it. Clears it from Jet2.app only, not from what is beside it.
static void Unquarantine(const fs::path & app) {
	std::error_code error;
	removexattr(app.c_str(), "com.apple.quarantine", XATTR_NOFOLLOW);
	for (auto & inner : fs::recursive_directory_iterator(app, error))
		removexattr(inner.path().c_str(), "com.apple.quarantine", XATTR_NOFOLLOW);
}

// true: the original was opened and this copy should exit
static bool LeaveTranslocation() {
	CFURLRef bundle = CFBundleCopyBundleURL(CFBundleGetMainBundle());
	if (!bundle) return false;
	char path[4096] = "";
	CFURLGetFileSystemRepresentation(bundle, true, (UInt8 *)path, sizeof path);
	bool moved = false;
	if (strstr(path, "/AppTranslocation/")) {
		void * security = dlopen("/System/Library/Frameworks/Security.framework/Security", RTLD_LAZY);
		auto original = security ? (CFURLRef (*)(CFURLRef, CFErrorRef *))dlsym(security, "SecTranslocateCreateOriginalPathForURL") : nullptr;
		if (CFURLRef from = original ? original(bundle, nullptr) : nullptr) {
			char app[4096] = "";
			CFURLGetFileSystemRepresentation(from, true, (UInt8 *)app, sizeof app);
			CFRelease(from);
			Unquarantine(app);
			moved = sys::Run({ "/usr/bin/open", "-n", app }) == 0;
		}
	} else if (fs::path(path).extension() == ".app") Unquarantine(path);
	CFRelease(bundle);
	return moved;
}
#endif

static float MouseUnit(float x) { return x * s_density / s_scale; }

static void Frame(SDL_Renderer * renderer, SDL_Texture *& texture) {
	if (!s_dirty) return;
	s_dirty = false;
	Render();
	if (!texture || texture->w != s_width || texture->h < s_height) {
		if (texture) SDL_DestroyTexture(texture);
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, s_width, s_height);
	}
	SDL_Rect part = { 0, 0, s_width, s_height };
	SDL_UpdateTexture(texture, &part, s_pixels, s_width * 4);
	SDL_FRect from = { 0, 0, (float)s_width, (float)s_height };
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, texture, &from, nullptr);
	SDL_RenderPresent(renderer);
	FindHover();   // what's under the mouse may have changed
}

#ifdef __ANDROID__
extern "C" int SDL_main(int, char **) {
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#else
int main(int, char **) {
#endif
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	pads::Load();
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_EVENTS)) {
		fprintf(stderr, "launcher: SDL could not start: %s\n", SDL_GetError());
		return 1;
	}
	s_folder = Folder();
#ifdef __APPLE__
	if (LeaveTranslocation()) return 0;
#endif
	s_posted = SDL_RegisterEvents(1);
	// for tests: JSRF_LAUNCHER_UNPACK=image unpacks it and exits
	wchar_t image[MAX_PATH];
	if (GetEnvironmentVariableW(L"JSRF_LAUNCHER_UNPACK", image, MAX_PATH)) {
		const wchar_t * error = Unpack(image);
		if (error) fprintf(stderr, "launcher: %s\n", Utf8(error).c_str());
		return error ? 1 : 0;
	}
#ifndef __ANDROID__
	if (GetEnvironmentVariableW(L"JSRF_LAUNCHER_MODS", nullptr, 0)) {   // test: export skins, unpack zips, exit
		PutSkins();
		UnpackMods();
		return 0;
	}
#endif
	bool shooting = GetEnvironmentVariableW(L"JSRF_LAUNCHER_SHOT", nullptr, 0) != 0;
	if (!shooting && Update()) return 0;
	if (!shooting) UnpackMods();
	LoadFont();

	int desktopW, desktopH;
	DesktopSize(desktopW, desktopH);
#ifdef __ANDROID__
	// the screen's own size, which may be more than its GPU can draw, and smaller sizes of the same shape
	s_modes.push_back({ desktopW, desktopH });
	for (int height : { 480, 600, 720, 900, 1080, 1440 })
		if (height < s_modes[0].second) s_modes.push_back({ (int)((long long)height * s_modes[0].first / s_modes[0].second + 1) & ~1, height });
	s_modes.push_back({ 640, 480 });
	std::sort(s_modes.begin(), s_modes.end());
	s_modes.erase(std::unique(s_modes.begin(), s_modes.end()), s_modes.end());
#else
	// the common resolutions that fit the desktop, and its own (host/modes.h)
	s_modes = modes::List(desktopW, desktopH);
#endif
	FindMissions();
	Options o = Read();
	if (!o.width) {
		o.width = desktopW;
		o.height = desktopH;
#ifdef __ANDROID__
		// a new player's settings on a phone: at most 1080 rows, 2x MSAA, vsync
		for (auto & mode : s_modes)
			if (mode.second <= 1080 && mode.first > mode.second * 4 / 3) o.width = mode.first, o.height = mode.second;
		o.msaa = 2;
		o.vsync = true;
#endif
		o.logic = UpdateRate(RefreshRate());
	}
	LoadSettings(o);
	BuildPages();
	LookForGame();

	// 1280 x 800 at the display's scale, smaller only if the desktop has no room. Some systems give the scale as
	// pixels per unit, others as how many units to use.
	float large = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
	int windowW = (int)(WINDOW_W * (large > 0 ? large : 1)), windowH = (int)(WINDOW_H * (large > 0 ? large : 1));
	SDL_Rect usable;
	if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable) && (usable.w < windowW || usable.h * 0.92f < windowH)) {
		float fit = (std::min)((float)usable.w / windowW, usable.h * 0.92f / windowH);
		windowW = (int)(windowW * fit), windowH = (int)(windowH * fit);
	}
#ifdef __ANDROID__
	s_window = SDL_CreateWindow("Jet Set Radio Future", windowW, windowH, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#else
	s_window = SDL_CreateWindow("Jet Set Radio Future", windowW, windowH, SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#endif
	if (!s_window) {
		fprintf(stderr, "launcher: no window: %s\n", SDL_GetError());
		return 1;
	}
	s_density = SDL_GetWindowPixelDensity(s_window);
	if (s_density <= 0) s_density = 1;
	s_scale = windowW * s_density / W;
#ifdef __ANDROID__
	// the window is the whole screen, with the launcher as large as it fits in the middle (SDL's letterbox, below)
	s_density = 1;
	s_scale = (std::min)(desktopW / W, desktopH / H);
#endif
	wchar_t percent[16];
	if (shooting && GetEnvironmentVariableW(L"JSRF_LAUNCHER_SCALE", percent, 16)) s_scale = _wtoi(percent) / 100.0f;
	s_width = (int)(W * s_scale + 0.5f);
	s_height = (int)(H * s_scale + 0.5f);
	s_pixels = (uint32_t *)calloc((size_t)s_width * s_height, 4);
	if (shooting) return Shoot() ? 0 : 1;
	SDL_SetWindowPosition(s_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	SDL_Renderer * renderer = SDL_CreateRenderer(s_window, nullptr);
	if (!renderer) {
		fprintf(stderr, "launcher: no renderer: %s\n", SDL_GetError());
		return 1;
	}
#ifdef __ANDROID__
	SDL_SetRenderLogicalPresentation(renderer, s_width, s_height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
#endif
	SDL_Texture * texture = nullptr;
	SetWindowIcon(s_window);
	pads::Start();
	if (!StartSpecs()) StartMusic();   // even with the setting off, to have it ready when it's turned on
	if (!getenv("JSRF_BACKGROUND")) SDL_ShowWindow(s_window), SDL_RaiseWindow(s_window);   // set by tests

	Uint64 padNext = 0;
	while (!s_closed) {
		SDL_Event event;
		Uint64 now = SDL_GetTicks();
		if (now >= padNext) {
			Pad();
			padNext = now + 33;
		}
		Frame(renderer, texture);
		if (s_again) s_again--, s_dirty = true;
		if (!SDL_WaitEventTimeout(&event, (Sint32)(padNext > now ? padNext - now : 1))) continue;
		do {
#ifdef __ANDROID__
			SDL_ConvertEventToRenderCoordinates(renderer, &event);
#endif
			switch (event.type) {
			case SDL_EVENT_RENDER_DEVICE_RESET:
			case SDL_EVENT_RENDER_TARGETS_RESET:   // the app was in the background, so what was drawn is gone
				if (texture) SDL_DestroyTexture(texture);
				texture = nullptr;
				s_dirty = true;
				break;
			case SDL_EVENT_QUIT:
			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				if (Closing()) s_closed = true;
				break;
			case SDL_EVENT_WINDOW_RESTORED:   // an Android app back in front
				s_again = 3;
				[[fallthrough]];
			case SDL_EVENT_WINDOW_EXPOSED:
			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
				s_dirty = true;
				break;
			case SDL_EVENT_MOUSE_MOTION:
				s_mouseX = MouseUnit(event.motion.x), s_mouseY = MouseUnit(event.motion.y);
				if (s_dragging) DragScroll(), Redraw();
				FindHover();
				break;
			case SDL_EVENT_WINDOW_MOUSE_LEAVE:
				s_mouseX = s_mouseY = -1;
				FindHover();
				break;
			case SDL_EVENT_MOUSE_BUTTON_DOWN: {
				s_mouseX = MouseUnit(event.button.x), s_mouseY = MouseUnit(event.button.y);
				int button = event.button.button;
				int key = button == SDL_BUTTON_LEFT ? VK_LBUTTON : button == SDL_BUTTON_RIGHT ? VK_RBUTTON : button == SDL_BUTTON_MIDDLE ? VK_MBUTTON
				          : button == SDL_BUTTON_X1 ? VK_XBUTTON1 : VK_XBUTTON2;
				if (WaitMouse(key)) { Redraw(); break; }
				if (button == SDL_BUTTON_LEFT) {
					FindHover();
					Click(s_hover);
				} else if (button == SDL_BUTTON_RIGHT) {
					FindHover();
					if (s_hover.action == A_CELL) Unbind(s_hover.a, s_hover.b);
					s_waitRow = -1;
				}
				Redraw();
				break;
			}
			case SDL_EVENT_MOUSE_BUTTON_UP:
				if (event.button.button == SDL_BUTTON_LEFT) {
					if (s_dragging) SDL_CaptureMouse(false);
					s_dragging = false;
				}
				break;
			case SDL_EVENT_MOUSE_WHEEL:
				if (s_drop >= 0) {
					s_dropScroll -= (int)(event.wheel.y * 3);
					Redraw();
				}
				break;
			case SDL_EVENT_KEY_DOWN: {
				int key = KeyOf(event.key);
				if (key) Key(key);
				Redraw();
				break;
			}
			case SDL_EVENT_DROP_FILE:
				if (event.drop.data) {
					if (HaveGame()) Say(L"The game is already unpacked. Press Play.", SDL_MESSAGEBOX_INFORMATION);
					else StartUnpack(Wide(event.drop.data), false);
				}
				break;
			default:
				if (event.type == s_posted) Posted(event.user.code, (intptr_t)event.user.data1, event.user.data2);
				break;
			}
		} while (!s_closed && SDL_PollEvent(&event));
	}
	s_specsStop = true;
	if (s_specs.joinable()) s_specs.join();
	if (texture) SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(s_window);
	s_window = nullptr;
#ifndef __ANDROID__
	if (s_game) WatchStart(s_game);
#endif
	if (!s_played) pads::End(), SDL_Quit();   // if the game was started, it has the pads now
	return 0;
}
