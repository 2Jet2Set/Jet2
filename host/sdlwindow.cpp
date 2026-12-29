// The game's SDL window: size, events, keys and mouse. Settings are in host/window.cpp.
//
// SDL's video and events belong to the thread that made the window (the game's), so only that thread may call this.
// Sizes are in pixels. SDL uses desktop units, which can be larger (the pixel density says how much).
#include <SDL3/SDL.h>
#include <windows.h>
#include <winuser.h>
#include <algorithm>
#include <atomic>
#include <string>
#include <vector>
#include "posix/sys.h"
#include "video.h"
#include "gpu.h"
#include "host.h"
#include "icon.h"
#include "sdlkeys.h"
#include "pads.h"
#include "native.h"
#ifdef __ANDROID__
#include <jni.h>
#endif
#ifdef __APPLE__
// declared here because the runtime headers' BOOL clashes with windows.h
extern "C" void * sel_registerName(const char * name);
extern "C" void objc_msgSend(void);
#endif

extern "C" int HostNetKey(unsigned message, unsigned long long key);  // host/online.cpp: the chat's keys
extern "C" int HostNetTyping(void);                                    // host/online.cpp: a line is being typed
extern "C" void HostNetChatScroll(float rows);
void HostReadOptions();                                               // host/window.cpp
void HostSettleSize();
void HostFitWindow();
void HostMouseMoved(int x, int y);
bool HostMouseLook();

#ifdef __ANDROID__
extern std::atomic<bool> g_surfaceNew;   // host/gpu_vulkan.cpp
void HostInFront(bool front);            // host/device.cpp
#endif

// Starts SDL's video when something first needs the monitor or the window
static void Start() {
	static bool started;
	if (started) return;
	started = true;
#ifdef __ANDROID__
	// the on-screen keyboard stays enabled here, and opens only while typing (HostPumpMessages)
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");   // Back is Esc (KeyDown)
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");         // fingers are for the touch controls (Jet2's GameActivity)
	SDL_AddEventWatch([](void *, SDL_Event * event) {
		if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND) HostInFront(false);
		if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND) {
			g_surfaceNew = true;
			HostInFront(true);
		}
		return true;
	}, nullptr);
#else
	SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "0");
#endif
	// for tests: no Dock icon on macOS, and the window isn't activated when shown
	if (HostBackground()) {
		SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
		SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
	}
	if (!SDL_Init(SDL_INIT_VIDEO)) HostFatal("SDL has no display: %s", SDL_GetError());
}

static SDL_DisplayID Display() {
	Start();
	SDL_DisplayID display = g_window ? SDL_GetDisplayForWindow(g_window) : 0;
	return display ? display : SDL_GetPrimaryDisplay();
}

static float Density(SDL_DisplayID display) {
	const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(display);
	return mode && mode->pixel_density > 0 ? mode->pixel_density : 1.0f;
}

#ifdef __APPLE__
// Height in desktop units of the strip beside a MacBook's notch, or 0. Fullscreen windows don't get it (3456x2168 of
// a 16-inch screen's 3456x2234), so a picture of the full size would be squashed.
extern "C" void * objc_getClass(const char * name);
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

// The monitor's size as a fullscreen window gets it
void HostMonitorSize(int & width, int & height) {
	width = height = 0;
	const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(Display());
	if (!mode) return;
	float density = mode->pixel_density > 0 ? mode->pixel_density : 1.0f;
	width = (int)(mode->w * density + 0.5f);
	height = (int)(mode->h * density + 0.5f);
#ifdef __APPLE__
	height -= (int)(NotchStrip(mode->w, mode->h) * density + 0.5);
#endif
}

// The monitor's refresh rate now, or 0 if unknown
int HostRefreshRate() {
	const SDL_DisplayMode * mode = SDL_GetCurrentDisplayMode(Display());
	return mode ? (int)(mode->refresh_rate + 0.5f) : 0;
}

// The monitor's full size, with the strip beside the notch
void HostMonitorPanel(int & width, int & height) {
	width = height = 0;
	const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(Display());
	if (!mode) return;
	float density = mode->pixel_density > 0 ? mode->pixel_density : 1.0f;
	width = (int)(mode->w * density + 0.5f);
	height = (int)(mode->h * density + 0.5f);
}

// Largest picture a window on the monitor can hold. The frame's size is only known once the window is shown.
bool HostWindowRoom(int & width, int & height) {
	SDL_DisplayID display = Display();
	SDL_Rect usable;
	if (!SDL_GetDisplayUsableBounds(display, &usable)) return false;
	int top = 0, left = 0, bottom = 0, right = 0;
	if (g_window) SDL_GetWindowBordersSize(g_window, &top, &left, &bottom, &right);
	float density = Density(display);
	width = (int)((usable.w - left - right) * density);
	height = (int)((usable.h - top - bottom) * density);
	return true;
}

// Keys are Windows key codes (host/sdlkeys.h)

// Updates the keyboard and mouse, at most once a millisecond. The game reads its keys every tick, not once a frame.
static void Refresh() {
	static Uint64 refreshed;
	Uint64 now = SDL_GetTicks();
	if (now == refreshed) return;
	refreshed = now;
	SDL_PumpEvents();
}

bool HostKeyDown(int key) {
	if (!g_window) return false;
	Refresh();
	if (key >= VK_LBUTTON && key <= VK_XBUTTON2) {
		static const SDL_MouseButtonFlags buttons[] = { 0, SDL_BUTTON_LMASK, SDL_BUTTON_RMASK, 0, SDL_BUTTON_MMASK,
		                                                SDL_BUTTON_X1MASK, SDL_BUTTON_X2MASK };
		return (SDL_GetMouseState(nullptr, nullptr) & buttons[key]) != 0;
	}
	int count = 0;
	const bool * keys = SDL_GetKeyboardState(&count);
	if (LetterOrDigit(key)) {
		SDL_Scancode scan = ScancodeOf(key);
		return scan < count && keys[scan];
	}
	for (auto & k : s_keys)
		if (k.key == key && k.scan < count && keys[k.scan]) return true;
	return false;
}

bool HostWindowFront() { return !HostBackground() && g_window && SDL_GetKeyboardFocus() == g_window; }

void HostWindowTitle(const char * text) {
	if (g_window) SDL_SetWindowTitle(g_window, text);
}

void HostErrorBox(const char * text) {
#ifdef __APPLE__
	if (!SDL_IsMainThread()) return;   // it would wait for the main thread, which may be waiting for this one
#endif
	if (!HostBackground()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Jet2", text, g_window);
}

// A key's name in the keyboard's layout, for on-screen hints (host/input.cpp)
bool HostKeyName(int key, char * name, int size) {
	SDL_Scancode scan = ScancodeOf(key);
	if (scan == SDL_SCANCODE_UNKNOWN) return false;
	const char * text = SDL_GetKeyName(SDL_GetKeyFromScancode(scan, SDL_KMOD_NONE, false));
	if (!text || !text[0]) return false;
	snprintf(name, size, "%s", text);
	return true;
}

// Whether the pointer is over the picture, not the title bar, the border or another window
bool HostPointerInWindow() { return g_window && SDL_GetMouseFocus() == g_window; }

// Mouse look: hides the pointer and reads the mouse's own motion, which doesn't stop at the screen's edge
void HostMouseHold(bool hold) {
	if (HostBackground()) return;
	if (g_window && SDL_GetWindowRelativeMouseMode(g_window) != hold) SDL_SetWindowRelativeMouseMode(g_window, hold);
}

// Whether the window's display shows HDR now, and its peak in nits. SDL gives the peak as a factor of the desktop's
// white, and that white as a factor of 80 nits.
#ifndef __APPLE__   // macOS: gpu_metal.mm
bool gpu::DisplayHdr(SDL_Window * window, float * peak, float * desktop) {
	SDL_PropertiesID properties = SDL_GetWindowProperties(window);
	if (!SDL_GetBooleanProperty(properties, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, false)) return false;
	float white = SDL_GetFloatProperty(properties, SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT, 1.0f);
	if (desktop) *desktop = 80.0f * white;
	if (peak) *peak = 80.0f * white * SDL_GetFloatProperty(properties, SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT, 1.0f);
	return true;
}
#endif

void HostResizeWindow();

void HostCreateWindow() {
	Start();
	HostReadOptions();
	HostSettleSize();
	HostFitWindow();
	// always in real pixels, whatever the desktop's scale
#ifdef __APPLE__
	const SDL_WindowFlags api = getenv("JSRF_RENDERER") && !strcmp(getenv("JSRF_RENDERER"), "vulkan") ? SDL_WINDOW_VULKAN : SDL_WINDOW_METAL;
#else
	const SDL_WindowFlags api = SDL_WINDOW_VULKAN;
#endif
	const SDL_WindowFlags background = HostBackground() ? SDL_WINDOW_NOT_FOCUSABLE : 0;
	g_window = SDL_CreateWindow("Jet2", 640, 480, api | background | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#ifdef _WIN32   // for Direct3D 11
	if (!g_window) g_window = SDL_CreateWindow("Jet2", 640, 480, background | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#endif
	if (!g_window) {   // as without Vulkan (InitDevice)
		HostLog("SDL made no window: %s", SDL_GetError());
		return;
	}
	SetWindowIcon(g_window);
	if (const SDL_DisplayMode * mode = SDL_GetDesktopDisplayMode(Display())) {
		int width, height, displays = 0;
		HostMonitorSize(width, height);
		SDL_free(SDL_GetDisplays(&displays));
		HostLog("display: %dx%d at %.0f Hz, %d monitors", width, height, mode->refresh_rate, displays);
	}
	if (HostSpecs()) return;
	HostResizeWindow();
	SDL_ShowWindow(g_window);
	SDL_SyncWindow(g_window);
	if (HostBackground())
		sys::WindowToBack([](const char * name) { return SDL_GetPointerProperty(SDL_GetWindowProperties(g_window), name, nullptr); });
}

// Applies the options: a borderless window over the whole monitor in fullscreen (host/device.cpp scales the picture),
// else one of the chosen size, centred. Waits for the system, because the window's buffers are made at the size it
// ends up with.
void HostResizeWindow() {
#ifdef __ANDROID__
	g_options.fullscreen = true;   // apps are always fullscreen
#endif
	if (HostSpecs()) return;
	HostFitWindow();
	SDL_Window * window = g_window;
	if (g_options.fullscreen && !HostBackground()) {
		SDL_SetWindowFullscreen(window, true);
	} else {
		SDL_DisplayID display = Display();
		SDL_SetWindowFullscreen(window, false);
		if (SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED) SDL_RestoreWindow(window);
		float density = SDL_GetWindowPixelDensity(window);
		if (density <= 0) density = 1.0f;
		SDL_SetWindowSize(window, (int)(g_options.width / density + 0.5f), (int)(g_options.height / density + 0.5f));
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
	}
	if (!(SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN)) SDL_SyncWindow(window);
}

extern "C" void HostNetCancel(void);   // host/online.cpp: leaves the online world
void HostFinishDrawing();               // host/device.cpp
[[noreturn]] static void Close(const char * why = "the window was closed") {
	HostNetCancel();   // tells the server this player has left
	HostFinishDrawing();
	HostLogEnded(why);
	ExitProcess(0);
}
extern "C" void HostQuit(void) { Close("the player quit"); }   // Quit to Desktop (src/JSRF/Menu/PauseSettings.cpp)

// Report a Problem: its folder, or Android's share screen (GameActivity.java)
void HostShowReport(const wchar_t * path) {
#ifdef __ANDROID__
	JNIEnv * env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	jobject activity = (jobject)SDL_GetAndroidActivity();
	jclass type = env->GetObjectClass(activity);
	jstring name = env->NewStringUTF(HostNativePath(path).c_str());
	env->CallVoidMethod(activity, env->GetMethodID(type, "shareReport", "(Ljava/lang/String;)V"), name);
	env->DeleteLocalRef(name);
	env->DeleteLocalRef(type);
	env->DeleteLocalRef(activity);
#else
	if (!HostBackground()) HostOpenFolder(std::wstring(path, wcsrchr(path, L'\\')).c_str());
#endif
}

static void Typed(unsigned character) { HostNetKey(WM_CHAR, character); }

static void KeyDown(const SDL_KeyboardEvent & event) {
	int key = KeyOf(event);
	// Alt combinations belong to the system, not the chat
	if (event.mod & SDL_KMOD_ALT) {
		if (key == VK_F4) Close();
		if (key == VK_RETURN && !event.repeat) HostToggleFullscreen();
		return;
	}
	int typing = HostNetTyping();
	if (key && !HostNetKey(WM_KEYDOWN, key)) {
		if (key == VK_F12) g_dumpRequested = true;
		if (key == VK_F10) g_burstRequested = true;
		if (key == VK_F11 && !event.repeat) HostToggleFullscreen();
	}
	// T has just opened the chat, which ignores the first 't'. SDL sends no text until a line is open, so send it
	// here. The keys below are characters on Windows but not in SDL, and the chat edits and ends lines with them.
	if (!typing && HostNetTyping() && key == 'T') Typed('t');
	if (event.mod & SDL_KMOD_CTRL) return;
	if (key == VK_BACK) Typed('\b');
	if (key == VK_TAB) Typed('\t');
	if (key == VK_RETURN) Typed('\r');
	if (key == VK_ESCAPE) Typed(27);
}

static void Text(const char * text) {
	const unsigned char * s = (const unsigned char *)text;
	while (*s) {
		unsigned c = *s++;
		int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
		if (more) c &= 0x3F >> more;
		for (; more && (*s & 0xC0) == 0x80; more--) c = c << 6 | (*s++ & 0x3F);
		Typed(c);
	}
}

// Input from test scripts (host/script.cpp)
void HostTestKey(int key) {
	SDL_Event event = {};
	event.type = SDL_EVENT_KEY_DOWN;
	event.key.scancode = ScancodeOf(key);
	event.key.key = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
	event.key.down = true;
	SDL_PushEvent(&event);
}
void HostTestWheel(float notches) {
	SDL_Event event = {};
	event.type = SDL_EVENT_MOUSE_WHEEL;
	event.wheel.y = notches;
	SDL_PushEvent(&event);
}

void HostPumpMessages() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
			// for tests to see
			if (HostBackground()) HostLog("background: the window took the focus");
			break;
		case SDL_EVENT_QUIT:
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			Close();
		case SDL_EVENT_MOUSE_MOTION: {
			// keep the fraction of a count for next time
			static float restX, restY;
			if (event.motion.which == SDL_TOUCH_MOUSEID) break;
			restX += event.motion.xrel, restY += event.motion.yrel;
			int x = (int)restX, y = (int)restY;
			restX -= x, restY -= y;
			if (x || y) HostMouseMoved(x, y);
			break;
		}
		case SDL_EVENT_MOUSE_WHEEL:
			HostNetChatScroll(event.wheel.y * 3.0f);   // three rows a notch
			break;
		case SDL_EVENT_KEY_DOWN:
			KeyDown(event.key);
			break;
		case SDL_EVENT_TEXT_INPUT:
			Text(event.text.text);
			break;
		case SDL_EVENT_SCREEN_KEYBOARD_HIDDEN:   // closed by the player: the line is dropped
			if (HostNetTyping()) HostNetKey(WM_KEYDOWN, VK_ESCAPE);
			break;
		}
	}
#ifdef __ANDROID__
	// a finger scrolls the chat while typing (its rows are 17 of the picture's 480)
	HostNetChatScroll(pads::Dragged(HostNetTyping() != 0) * 480.0f / 17.0f);
#endif
	// text input is only on while typing, or macOS opens its accent picker for a held W and the game stalls
	static int typed = 0;
	int type = HostNetTyping() != 0 && !HostBackground();
	if (type != typed) {
		typed = type;
		if (type) SDL_StartTextInput(g_window);
		else SDL_StopTextInput(g_window);
	}
	static int hidden = -1;
	int hide = (g_options.fullscreen || HostMouseLook()) && !HostBackground();
	if (hide != hidden) {
		hidden = hide;
		if (hide) SDL_HideCursor();
		else SDL_ShowCursor();
	}
}
