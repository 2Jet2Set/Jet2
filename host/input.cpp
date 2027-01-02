// The Xbox gamepads: the PC's pads (host/pads.h), and the keyboard on port 1
#include <math.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "video.h"
#include "host.h"
#include "inputlog.h"
#include "pads.h"
#include "net.h"

struct XDeviceType { int unused; };
extern "C" XDeviceType XDEVICE_TYPE_GAMEPAD_TABLE = {}, XDEVICE_TYPE_MEMORY_UNIT_TABLE = {};

#pragma pack(push, 1)
struct XPad {
	WORD buttons;
	BYTE analog[8];      // A, B, X, Y, black, white, left trigger, right trigger
	SHORT lx, ly, rx, ry;
};
#pragma pack(pop)
struct XPadState {
	DWORD packet;
	XPad pad;
};

// XInput must be loaded before main (see pads::Load)
static struct PadLoader {
	PadLoader() { pads::Load(); }
} s_padLoader;

const char * HostIniPath();   // host/window.cpp

// The player's controls from jsrf.ini. s_padMap: "pad=", the pad button for each game button, 16 numbers in
// pads::Button order. s_keys: "keys=", two keys per control as "key:key", in pads::CONTROL_NAMES order.
static int s_padMap[pads::BUTTONS];
static int s_keys[pads::CONTROLS][2];

static void ReadControls() {
	static bool read;
	if (read) return;
	read = true;
	for (int i = 0; i < pads::BUTTONS; i++) s_padMap[i] = i;
	memcpy(s_keys, pads::DEFAULT_KEYS, sizeof s_keys);
	FILE * file = fopen(HostIniPath(), "r");
	char line[512];
	while (file && fgets(line, sizeof line, file)) {
		if (!strncmp(line, "pad=", 4)) {
			const char * p = line + 4;
			for (int i = 0; i < pads::BUTTONS && p && *p; i++) {   // -1: no button
				int from = atoi(p);
				if (from >= -1 && from < pads::BUTTONS) s_padMap[i] = from;
				p = strchr(p, ',');
				if (p) p++;
			}
		} else if (!strncmp(line, "keys=", 5)) {
			const char * p = line + 5;
			for (int i = 0; i < pads::CONTROLS && p && *p; i++) {
				int first = 0, second = 0;
				sscanf(p, "%d:%d", &first, &second);
				s_keys[i][0] = first > 0 && first < 256 ? first : 0;
				s_keys[i][1] = second > 0 && second < 256 ? second : 0;
				p = strchr(p, ',');
				if (p) p++;
			}
		}
	}
	if (file) fclose(file);
}

static bool Connected(DWORD port) {
	pads::Start();
	return port == 0 || pads::Connected((int)port);
}

static DWORD Mask() {
	DWORD mask = 0;
	for (DWORD i = 0; i < 4; i++)
		if (Connected(i)) mask |= 1 << i;
	if (net::Session()) return (1u << net::Players()) - 1;   // one port per player in a network session
	return InputLogMask(mask);   // logged or replayed (host/inputlog.cpp)
}

// devices the game knows about, shared by XGetDevices and XGetDeviceChanges
static DWORD s_known;

// A key, or a mouse button (virtual keys below 7), which only counts inside the picture
static bool Key(int key) {
	if (!key || !HostKeyDown(key)) return false;
	return key >= 7 || key == VK_CANCEL || HostPointerInWindow();
}

static bool Held(int control) { return Key(s_keys[control][0]) || Key(s_keys[control][1]); }

// Whether the last press was on the keyboard or mouse, not a pad. Hints name the matching buttons.
#ifdef JET2_TESTS
static bool s_keysLast = !getenv("JSRF_PLAYSTATION");   // JSRF_PLAYSTATION: tests with a PlayStation pad
#else
static bool s_keysLast = true;
#endif

double HostGameSeconds();               // host/device.cpp
// The menu for picking graffiti only reads the D-pad, so while it's open the arrows and WASD act as one too.
// CGraffitiPicker::Exec0Default calls HostCrossMenu each tick (x64/edits.py).
static double s_crossMenu = -1.0;
extern "C" void HostCrossMenu(void) { s_crossMenu = HostGameSeconds(); }

extern "C" int HostNetTyping(void);   // host/online.cpp
static void Keyboard(XPad & pad) {
	// the Enter or Esc that ends a chat line must not also press Start
	static bool typed;
	if (HostNetTyping()) typed = true;
	if (!HostWindowFront() || HostNetTyping()) return;
	if (typed && (Key(VK_ESCAPE) || Key(VK_RETURN))) return;
	typed = false;
	ReadControls();
	using namespace pads;
	const XPad before = pad;
	if (Held(MOVE_LEFT)) pad.lx = -32767;
	if (Held(MOVE_RIGHT)) pad.lx = 32767;
	if (Held(MOVE_DOWN)) pad.ly = -32767;
	if (Held(MOVE_UP)) pad.ly = 32767;
	if (Held(LOOK_LEFT)) pad.rx = -32767;
	if (Held(LOOK_RIGHT)) pad.rx = 32767;
	if (Held(LOOK_DOWN)) pad.ry = -32767;
	if (Held(LOOK_UP)) pad.ry = 32767;
	if (Held(UP)) pad.buttons |= 1;
	if (Held(DOWN)) pad.buttons |= 2;
	if (Held(LEFT)) pad.buttons |= 4;
	if (Held(RIGHT)) pad.buttons |= 8;
	if (s_crossMenu >= 0 && HostGameSeconds() - s_crossMenu < 0.1) {
		if (Held(MOVE_UP) || Held(LOOK_UP)) pad.buttons |= 1;
		if (Held(MOVE_DOWN) || Held(LOOK_DOWN)) pad.buttons |= 2;
		if (Held(MOVE_LEFT) || Held(LOOK_LEFT)) pad.buttons |= 4;
		if (Held(MOVE_RIGHT) || Held(LOOK_RIGHT)) pad.buttons |= 8;
	}
	if (Held(START)) pad.buttons |= 0x10;
	if (Held(BACK)) pad.buttons |= 0x20;
	if (Held(L3)) pad.buttons |= 0x40;
	if (Held(R3)) pad.buttons |= 0x80;
	if (Held(A)) pad.analog[0] = 255;
	if (Held(B)) pad.analog[1] = 255;
	if (Held(X)) pad.analog[2] = 255;
	if (Held(Y)) pad.analog[3] = 255;
	if (Held(RB)) pad.analog[4] = 255;   // black
	if (Held(LB)) pad.analog[5] = 255;   // white
	if (Held(LT)) pad.analog[6] = 255;
	if (Held(RT)) pad.analog[7] = 255;
	if (memcmp(&before, &pad, sizeof pad)) s_keysLast = true;
}

// A control's key for a hint, such as "E" or "Shift", else its mouse button. Null if the player last used a pad or
// the control has no key.
extern "C" const char * HostKeyHint(int control) {
	ReadControls();
	if (!s_keysLast || control < 0 || control >= pads::CONTROLS) return nullptr;
	int key = s_keys[control][0] >= 7 || !s_keys[control][1] ? s_keys[control][0] : s_keys[control][1];
	if (!key) return nullptr;
	static char text[pads::CONTROLS][24];
	char * out = text[control];
	static const struct { int key; const char * name; } names[] = {
		{ VK_SPACE, "Space" }, { VK_RETURN, "Enter" }, { VK_BACK, "Backspace" }, { VK_SHIFT, "Shift" }, { VK_CONTROL, "Ctrl" },
		{ VK_MENU, "Alt" }, { VK_TAB, "Tab" }, { VK_ESCAPE, "Esc" }, { VK_UP, "Up" }, { VK_DOWN, "Down" }, { VK_LEFT, "Left" },
		{ VK_RIGHT, "Right" }, { VK_LBUTTON, "Mouse L" }, { VK_RBUTTON, "Mouse R" }, { VK_MBUTTON, "Mouse M" },
		{ VK_XBUTTON1, "Mouse 4" }, { VK_XBUTTON2, "Mouse 5" } };
	for (auto & n : names)
		if (n.key == key) return n.name;
	if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) {
		out[0] = (char)key, out[1] = 0;
		return out;
	}
	if (!HostKeyName(key, out, 24)) snprintf(out, 24, "Key %d", key);
	return out;
}

// The PlayStation pad's generation if it's in use, else 0
int HostPlayStation() { return s_keysLast ? 0 : pads::PlayStation(0, g_options.icons); }

// A control's PlayStation name, or null on other pads. Characters 1 to 4 of the game's font are cross, circle, square
// and triangle (src/JSRF/Hud/CTextRenderer.cpp).
extern "C" const char * HostPadHint(int control) {
	int model = HostPlayStation();
	if (!model || control < 0 || control >= pads::BUTTONS || s_padMap[control] < 0) return nullptr;
	static const char * const names[pads::BUTTONS] = { "\1", "\2", "\3", "\4", "L1", "R1", "L2", "R2", nullptr, nullptr, "L3", "R3",
		"Up", "Down", "Left", "Right" };
	int button = s_padMap[control];
	if (button == pads::BACK) return model == 3 ? "Select" : model == 4 ? "Share" : "Create";
	if (button == pads::START) return model == 3 ? "Start" : "Options";
	return names[button];
}

extern "C" const char * HostButtonHint(int control) {
	static const char * const xbox[pads::BUTTONS] = { "A", "B", "X", "Y", "White", "Black", "L", "R", "Back", "Start", "L3", "R3",
		"Up", "Down", "Left", "Right" };
	const char * name = HostKeyHint(control);
	if (!name) name = HostPadHint(control);
	return name ? name : control >= 0 && control < pads::BUTTONS ? xbox[control] : "";
}

// Mouse look (jsrf.ini "mouselook", "mousesens"). Each tick's mouse turn travels in the pad, so input logs and
// network sessions carry it. MOUSE_TURN, a button bit the Xbox doesn't use, marks it, and the right stick holds the
// turn in game angles (65536 a circle, right and down positive). PadState removes it again, and the cameras read it
// with HostMouseTurn.
//
// JSRF_MOUSE="x,y" moves the mouse that many counts a second, for tests. MOUSE_STEER is obsolete, but old logs may
// still have it.
static const WORD MOUSE_TURN = 0x8000, MOUSE_STEER = 0x4000;
bool HostMouseLook();                        // host/window.cpp
void HostMouseTake(long * x, long * y);
static void Mouse(XPad & pad) {
	if (!HostMouseLook()) return;
	static const char * test = getenv("JSRF_MOUSE");
	static bool held;
	static double restX, restY;   // leftover fraction of an angle
	long dx, dy;
	HostMouseTake(&dx, &dy);
	bool active = HostWindowFront() && !HostNetTyping();
	if (test) {
		double x = 0, y = 0;
		static double partX, partY;
		sscanf(test, "%lf,%lf", &x, &y);
		partX += x / g_options.logic, partY += y / g_options.logic;
		dx = (long)partX, dy = (long)partY;
		partX -= dx, partY -= dy;
		active = true;
	} else if (active) {
		// hold the pointer only once it's inside the picture, so the window's edge and title stay reachable
		if (!held && HostPointerInWindow() && !HostKeyDown(VK_LBUTTON)) held = true;
		if (!held) active = false;
		else HostMouseHold(true);
	} else if (held) {
		held = false;
		HostMouseHold(false);
	}
	if (!active) {
		restX = restY = 0;
		return;
	}
	const double perCount = 10.0 * g_options.mouseSens / 100;   // about 0.055 degrees per count
	restX += dx * perCount, restY += dy * perCount;
	int x = (int)restX, y = (int)restY;
	if (x > 32767) x = 32767;
	if (x < -32767) x = -32767;
	if (y > 32767) y = 32767;
	if (y < -32767) y = -32767;
	restX -= x, restY -= y;
	if (!x && !y) return;
	pad.rx = (SHORT)x;
	pad.ry = (SHORT)y;
	pad.buttons |= MOUSE_TURN;
}

// Each port's mouse turn, until a camera takes it
static int s_mouseTurn[4][2];

extern "C" int HostMouseTurn(int pad, int * yaw, int * pitch) {
	if (pad < 0 || pad > 3) return 0;
	*yaw = s_mouseTurn[pad][0];
	*pitch = s_mouseTurn[pad][1];
	s_mouseTurn[pad][0] = s_mouseTurn[pad][1] = 0;
	return *yaw || *pitch;
}

extern "C" {

void __stdcall XInitDevices(DWORD, void *) { s_known = Mask(); }

DWORD __stdcall XGetDevices(const XDeviceType * type) {
	if (type != &XDEVICE_TYPE_GAMEPAD_TABLE) return 0;
	return s_known = Mask();
}

BOOL __stdcall XGetDeviceChanges(const XDeviceType * type, DWORD * inserted, DWORD * removed) {
	*inserted = *removed = 0;
	if (type != &XDEVICE_TYPE_GAMEPAD_TABLE) return FALSE;
	DWORD mask = Mask();
	if (mask == s_known) return FALSE;
	*inserted = mask & ~s_known;
	*removed = s_known & ~mask;
	s_known = mask;
	return TRUE;
}

HANDLE __stdcall XInputOpen(const XDeviceType *, DWORD port, DWORD, const void *) { return (HANDLE)(DWORD_PTR)(port + 1); }
void __stdcall XInputClose(HANDLE) {}
DWORD __stdcall XInputPoll(HANDLE) { return ERROR_SUCCESS; }

}

static DWORD PadState(HANDLE device, XPadState * out);

double HostGameSeconds();               // host/device.cpp
double HostTestTime(const char * text);

// JSRF_INPUT="start@20,a@24,up@30+5,a@p2,a@m1" presses buttons for tests, at seconds of the game's clock ("p2": 2 s
// after play begins, "m1": 1 s after the title's Load Game menu opens), for 0.1 s or the time after '+'. This presses
// one button by name.
static void Down(XPad & pad, const char * name) {
	static const char * analog[8] = { "a", "b", "x", "y", "black", "white", "lt", "rt" };
	for (int i = 0; i < 8; i++)
		if (!strcmp(name, analog[i])) pad.analog[i] = 255;
	if (!strcmp(name, "start")) pad.buttons |= 0x10;
	if (!strcmp(name, "back")) pad.buttons |= 0x20;
	if (!strcmp(name, "up")) pad.ly = 32767;
	if (!strcmp(name, "down")) pad.ly = -32767;
	if (!strcmp(name, "left")) pad.lx = -32767;
	if (!strcmp(name, "right")) pad.lx = 32767;
	if (!strcmp(name, "dup")) pad.buttons |= 1;
	if (!strcmp(name, "ddown")) pad.buttons |= 2;
	if (!strcmp(name, "dleft")) pad.buttons |= 4;
	if (!strcmp(name, "dright")) pad.buttons |= 8;
	if (!strcmp(name, "look") || !strcmp(name, "lookright")) pad.rx = 32767;
	if (!strcmp(name, "lookleft")) pad.rx = -32767;
	if (!strcmp(name, "lookup")) pad.ry = 32767;
	if (!strcmp(name, "lookdown")) pad.ry = -32767;
}

const char * HostScriptButton();   // host/script.cpp: the button JSRF_SCRIPT is holding
#ifdef JET2_TESTS
#include "input.inc"
#else
static void Scripted(XPad &) {}
static void Monkey(XPad &) {}
#endif

extern "C" {

DWORD __stdcall HostInputGetState(HANDLE device, XPadState * out) { return PadState(device, out); }

DWORD __stdcall HostInputGetCapabilities(HANDLE, void * out) {
	// XINPUT_CAPABILITIES: subtype, reserved word, gamepad with everything set, rumble motors
	memset(out, 0, 25);
	*(BYTE *)out = 1;
	memset((BYTE *)out + 3, 0xFF, 18 + 4);
	return ERROR_SUCCESS;
}

DWORD __stdcall HostInputSetState(HANDLE device, BYTE * feedback) {
	// XINPUT_FEEDBACK's header is 68 bytes on the Xbox. The two motor words follow it.
	DWORD port = (DWORD)(DWORD_PTR)device - 1;
	DWORD result = ERROR_DEVICE_NOT_CONNECTED;
	// in a network session the first pad plays on the session's port
	if (net::Session()) {
		if ((int)port == net::Slot()) pads::Rumble(0, *(WORD *)(feedback + 68), *(WORD *)(feedback + 70));
		*(DWORD *)feedback = ERROR_SUCCESS;
		return ERROR_SUCCESS;
	}
	if (port < 4 && pads::Rumble((int)port, *(WORD *)(feedback + 68), *(WORD *)(feedback + 70))) result = ERROR_SUCCESS;
	*(DWORD *)feedback = result;
	return result;
}

}

// JSRF_RECORD=file writes the first pad's presses as JSRF_INPUT ("a@12.35+0.20,"), one per line. A stick past halfway
// counts as a press.
static void Record(const XPad & pad) {
	static const char * path = getenv("JSRF_RECORD");
	if (!path) return;
	static FILE * file = fopen(path, "w");
	if (!file) return;
	static const char * names[] = { "a", "b", "x", "y", "black", "white", "lt", "rt", "start", "back", "dup", "ddown",
		"dleft", "dright", "up", "down", "left", "right", "lookleft", "lookright", "lookup", "lookdown" };
	const int count = sizeof names / sizeof *names;
	bool down[count];
	for (int i = 0; i < 8; i++) down[i] = pad.analog[i] > 128;
	down[8] = pad.buttons & 0x10, down[9] = pad.buttons & 0x20;
	down[10] = pad.buttons & 1, down[11] = pad.buttons & 2, down[12] = pad.buttons & 4, down[13] = pad.buttons & 8;
	down[14] = pad.ly > 16000, down[15] = pad.ly < -16000, down[16] = pad.lx < -16000, down[17] = pad.lx > 16000;
	down[18] = pad.rx < -16000, down[19] = pad.rx > 16000, down[20] = pad.ry > 16000, down[21] = pad.ry < -16000;
	if (pad.buttons & MOUSE_TURN) down[18] = down[19] = down[20] = down[21] = false;   // a mouse turn, not the stick
	static double since[count];
	static bool was[count];
	double now = HostGameSeconds();
	for (int i = 0; i < count; i++) {
		if (down[i] && !was[i]) since[i] = now;
		if (!down[i] && was[i]) {
			fprintf(file, "%s@%.2f+%.2f,\n", names[i], since[i], now - since[i]);
			fflush(file);
		}
		was[i] = down[i];
	}
}

#ifdef JET2_TESTS
#include "pads.inc"
#else
static void PadRecord(const XPad &) {}
static void PadPlay(XPad &) {}
#endif

// Next song: N, or a click of the first pad's right stick whatever it's mapped to. The stream manager takes it at its
// next update (HostMusicSkip).
static bool s_musicSkip;
static void MusicSkipInput(const pads::State & p) {
	static bool held;
	bool front = HostWindowFront() && !HostNetTyping();
	const char * scripted = HostScriptButton();   // "press next" in a test script
	bool down = (front && ((p.connected && (p.buttons & 1 << pads::R3)) || Key('N'))) || (scripted && !strcmp(scripted, "next"));
	if (down && !held) s_musicSkip = true;
	held = down;
}

// H or the Xbox pad's black button (X or the right bumper by default) hides the HUD (HostHudAway, host/device.cpp),
// then online players' names too (NetGhostNameplate), then shows everything again
static int s_hudMode = -1;
static bool s_photo;
static void HudInput(const XPad & pad) {
	static bool held;
	if (s_hudMode < 0) s_hudMode = getenv("JSRF_HUD") ? atoi(getenv("JSRF_HUD")) % 3 : 0;   // for tests
	bool down = pad.analog[4] > 30 || (HostWindowFront() && !HostNetTyping() && Key('H'));   // black
	if (down && !held && !s_photo) s_hudMode = (s_hudMode + 1) % 3;
	held = down;
}
extern "C" int HostHudHidden(void) { return s_hudMode >= 1 || s_photo; }
extern "C" int HostNamesHidden(void) { return s_hudMode == 2; }

// Photo mode: the Xbox pad's white button (F9 or the left bumper by default) stops the game (CActMan::RunFrame) and
// starts the free camera. The sticks and triggers then fly the view (src/JSRF/Event/PlayerCameraModes.cpp), the
// player gets no input, and Y lets the game run and stops it again. Online it never stops.
static bool s_freeCam;
static ULONGLONG s_freeCamAsked, s_freeCamChanged;
static void FreeCamInput(const XPad & pad) {
	static bool held;
	bool down = pad.analog[5] > 30;   // white
	if (down && !held) s_freeCamAsked = GetTickCount64();
	held = down;
}

extern "C" int HostFreeCam(void) { return s_freeCam; }

extern "C" int HostNetState(void);   // host/online.cpp, 3 in the online world
extern "C" int HostPhotoOffered(void) { return !net::Session() && HostNetState() != 3; }
extern "C" int HostPhoto(void) { return s_photo; }
extern "C" void HostPhotoStop(int stop) {
	s_photo = stop && HostPhotoOffered();
	s_freeCamChanged = GetTickCount64();
}

// Once per left click: a spectator's next player (src/JSRF/Mission/NetRace.cpp)
extern "C" int HostMouseClicked(void) {
	static bool was;
	bool down = HostKeyDown(VK_LBUTTON), click = down && !was;
	was = down;
	return click;
}

// Called on the camera's tick, which only runs in play
extern "C" void HostFreeCamTake(void) {
	if (s_freeCamAsked && GetTickCount64() - s_freeCamAsked < 150) {
		s_freeCam = !s_freeCam;
		HostPhotoStop(s_freeCam);
	}
	s_freeCamAsked = 0;
}

// The stage was left, so the next free camera starts behind its player
extern "C" void HostFreeCamEnd(void) {
	s_freeCam = s_photo = false;
	s_freeCamAsked = s_freeCamChanged = 0;
}

// Opacity of the on/off notice
extern "C" float HostFreeCamNotice(void) {
	if (!s_freeCamChanged) return 0;
	float t = (GetTickCount64() - s_freeCamChanged) / 1000.0f;
	return t < 1.5f ? 1.0f : t < 2.0f ? (2.0f - t) * 2 : 0;
}

extern "C" int HostMusicSkip(void) {
	bool skip = s_musicSkip;
	s_musicSkip = false;
	return skip;
}

// Stick Dead Zone (jsrf.ini stickdead, percent of the travel), round. Past it, the stick runs from `from`, where the
// game starts reading it, to the edge. That's 0.354 for the left stick (readInput, src/JSRF/Input/PadHost.cpp) and 0
// for the right. MUSASHI's own per-axis dead zone is off (src/MUSASHI/CInputDevice.cpp).
static void StickDeadZone(SHORT & x, SHORT & y, float from) {
	float fx = x / 32767.0f, fy = y / 32767.0f;
	float length = sqrtf(fx * fx + fy * fy);
	if (length >= 1.0f) return;
	float dead = g_options.stickDead / 100.0f;
	if (length <= dead || length <= 0.0f) {
		x = y = 0;
		return;
	}
	float to = from + (length - dead) / (1.0f - dead) * (1.0f - from);
	x = (SHORT)lroundf(fx / length * to * 32767.0f);
	y = (SHORT)lroundf(fy / length * to * 32767.0f);
}


void HostInputEnd() {
	pads::End();
}

// This machine's pad for a port. The first port also gets the keyboard and test input.
static XPad LocalPad(DWORD port) {
	XPad pad = {};
	pads::State p = InputReplaying() ? pads::State() : pads::Read((int)port);
	// only while the window is in front, so two copies of the game can be played in turn
	if (p.connected && HostWindowFront()) {
		// a trigger stays analog wherever it's mapped
		ReadControls();
		using namespace pads;
		auto down = [&](int control) -> BYTE {
			int from = s_padMap[control];
			if (from < 0) return 0;
			if (from == LT) return p.lt;
			if (from == RT) return p.rt;
			return p.buttons & 1 << from ? 255 : 0;
		};
		if (down(UP)) pad.buttons |= 1;
		if (down(DOWN)) pad.buttons |= 2;
		if (down(LEFT)) pad.buttons |= 4;
		if (down(RIGHT)) pad.buttons |= 8;
		if (down(START)) pad.buttons |= 0x10;
		if (down(BACK)) pad.buttons |= 0x20;
		if (down(L3)) pad.buttons |= 0x40;
		if (down(R3)) pad.buttons |= 0x80;
		pad.analog[0] = down(A);
		pad.analog[1] = down(B);
		pad.analog[2] = down(X);
		pad.analog[3] = down(Y);
		pad.analog[4] = down(RB);   // black
		pad.analog[5] = down(LB);   // white
		pad.analog[6] = down(LT);
		pad.analog[7] = down(RT);
		pad.lx = p.lx;
		pad.ly = p.ly;
		pad.rx = p.rx;
		pad.ry = g_options.stickInvert ? (SHORT)(p.ry < -32767 ? 32767 : -p.ry) : p.ry;
		if (port == 0 && (pad.buttons || memcmp(pad.analog, XPad().analog, sizeof pad.analog) || abs(pad.lx) > 16000 || abs(pad.ly) > 16000))
			s_keysLast = false;
	}
	if (port == 0 && !InputReplaying()) {
		MusicSkipInput(p);
		Keyboard(pad);
		Mouse(pad);
		Scripted(pad);
		HudInput(pad);
		Monkey(pad);
		PadPlay(pad);
		Record(pad);
		PadRecord(pad);
	}
	// JSRF_PADREC and JSRF_PADPLAY use the raw sticks, before the dead zone. A mouse turn must not get one.
	StickDeadZone(pad.lx, pad.ly, 0.36f);
	if (!(pad.buttons & MOUSE_TURN)) StickDeadZone(pad.rx, pad.ry, 0.0f);
	return pad;
}

static_assert(sizeof(XPad) == sizeof(LogPad), "the logged pad is XPad");

// Called before a tick reads its pads (src/JSRF/Event/ActMan.cpp). In a network session, waits for every player's
// (host/net.cpp).
extern "C" void HostNetTick(void) {
	if (!net::Session()) return;
	pads::Start();
	XPad pad = LocalPad(0);
	FreeCamInput(pad);
	net::Tick(*(LogPad *)&pad);
}

static DWORD PadState(HANDLE device, XPadState * out) {
	DWORD port = (DWORD)(DWORD_PTR)device - 1;
	if (port > 3) return ERROR_DEVICE_NOT_CONNECTED;
	XPad pad;
	if (net::Session()) {
		if ((int)port >= net::Players()) return ERROR_DEVICE_NOT_CONNECTED;
		net::Pad((int)port, *(LogPad *)&pad);
	} else {
		pad = LocalPad(port);
		InputLogPad((int)port, *(LogPad *)&pad);   // logged, or replaced in a replay
		if (port == 0) FreeCamInput(pad);
	}
	// a mouse turn goes to the cameras, not the stick (see Mouse)
	s_mouseTurn[port][0] = s_mouseTurn[port][1] = 0;
	if (pad.buttons & MOUSE_TURN) {
		s_mouseTurn[port][0] = pad.rx;
		s_mouseTurn[port][1] = pad.ry;
		pad.rx = pad.ry = 0;
	}
	pad.buttons &= ~(MOUSE_TURN | MOUSE_STEER);
	static XPad last[4];
	static DWORD packet[4];
	if (memcmp(&pad, &last[port], sizeof pad)) {
		last[port] = pad;
		packet[port]++;
	}
	out->packet = packet[port];
	out->pad = pad;
	return ERROR_SUCCESS;
}
