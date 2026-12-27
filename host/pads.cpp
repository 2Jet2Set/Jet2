// The pads (host/pads.h), through SDL. Everything here runs on the window's thread, the game's or the launcher's.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <string>
#include "pads.h"
#include "posix/sys.h"
void HostLog(const char * format, ...);   // host/log.cpp, or the launcher's
#ifdef __ANDROID__
#include <jni.h>
#include <atomic>

// The touch controls, drawn and read by Jet2's GameActivity (TouchPad). They play on port 0, along with its pad.
static std::atomic<bool> s_touched;
static bool s_touchLast;                           // the last press was on the screen, not a pad
static std::atomic<uint32_t> s_touchButtons;       // 1 << pads::Button
static std::atomic<uint64_t> s_touchSticks;        // lx, ly, rx, ry, 16 bits each from the lowest
extern "C" JNIEXPORT void JNICALL Java_org_jet2set_jet2_TouchPad_nativeTouch(JNIEnv *, jclass, jint buttons, jint lx, jint ly, jint rx, jint ry) {
	s_touchButtons = (uint32_t)buttons;
	s_touchSticks = (uint64_t)(uint16_t)lx | (uint64_t)(uint16_t)ly << 16 | (uint64_t)(uint16_t)rx << 32 | (uint64_t)(uint16_t)ry << 48;
	s_touched = true;
}
// How far a finger on no button moved down, in millionths of the screen's height
static std::atomic<int> s_touchDrag;
extern "C" JNIEXPORT void JNICALL Java_org_jet2set_jet2_TouchPad_nativeDrag(JNIEnv *, jclass, jfloat down) { s_touchDrag += (int)(down * 1e6f); }
static bool s_dragOnly;
float pads::Dragged(bool only) {
	s_dragOnly = only;
	return (float)s_touchDrag.exchange(0) * 1e-6f;
}
#endif

namespace pads {

namespace {

SDL_Gamepad * s_pads[4];     // by port, null if none
WORD s_left[4], s_right[4];  // the motors as last set
Uint64 s_rumbled[4];         // when SDL was last told, in milliseconds
struct { WORD strength; Uint64 until; } s_effect[4];      // an effect over the game's rumble (Effect)
bool s_steam2026[4];         // a 2026 Steam Controller
bool s_started;

// Gives a pad SDL doesn't know the usual layout: buttons A B X Y, bumpers, triggers, back, start, stick clicks. The
// left stick is the first two axes, the right one the next two, or the two after a trigger's if there are five or
// more. Skips wheels, flight sticks and throttles.
void MapUnknown(SDL_JoystickID id) {
	static SDL_JoystickID seen[16];
	static int next;
	for (SDL_JoystickID s : seen)
		if (s == id) return;
	seen[next++ % 16] = id;
	SDL_JoystickType type = SDL_GetJoystickTypeForID(id);
	if (type == SDL_JOYSTICK_TYPE_WHEEL || type == SDL_JOYSTICK_TYPE_FLIGHT_STICK || type == SDL_JOYSTICK_TYPE_THROTTLE) return;
	SDL_Joystick * stick = SDL_OpenJoystick(id);
	if (!stick) return;
	int axes = SDL_GetNumJoystickAxes(stick), buttons = SDL_GetNumJoystickButtons(stick), hats = SDL_GetNumJoystickHats(stick);
	if (axes >= 2 && buttons >= 4) {
		static const char * const names[12] = { "a", "b", "x", "y", "leftshoulder", "rightshoulder", "lefttrigger", "righttrigger",
		                                        "back", "start", "leftstick", "rightstick" };
		char guid[33];
		SDL_GUIDToString(SDL_GetJoystickGUIDForID(id), guid, sizeof guid);
		std::string map = std::string(guid) + ",Gamepad,leftx:a0,lefty:a1,";
		for (int i = 0; i < 12 && i < buttons; i++) map += std::string(names[i]) + ":b" + std::to_string(i) + ",";
		if (axes >= 4) map += axes >= 5 ? "rightx:a3,righty:a4," : "rightx:a2,righty:a3,";
		if (hats) map += "dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,";
		const char * name = SDL_GetJoystickName(stick);
		HostLog("pads: SDL has no mapping for %s (%d axes, %d buttons, %d hats), using the default", name ? name : "a joystick", axes, buttons, hats);
		if (SDL_AddGamepadMapping(map.c_str()) < 0) HostLog("pads: %s", SDL_GetError());
	}
	SDL_CloseJoystick(stick);
}

// A pad keeps its port while it's plugged in, and a new one takes the first free port
void Scan() {
	for (int port = 0; port < 4; port++) {
		if (s_pads[port] && !SDL_GamepadConnected(s_pads[port])) {
			SDL_CloseGamepad(s_pads[port]);
			s_pads[port] = nullptr;
			HostLog("pad %d: none", port + 1);
		}
	}
	int count = 0;
	SDL_JoystickID * ids = SDL_GetJoysticks(&count);
	for (int i = 0; ids && i < count; i++)
		if (!SDL_IsGamepad(ids[i])) MapUnknown(ids[i]);
	SDL_free(ids);
	ids = SDL_GetGamepads(&count);
	for (int i = 0; ids && i < count; i++) {
		int free = -1;
		bool placed = false;
		for (int port = 3; port >= 0; port--) {
			if (!s_pads[port]) free = port;
			else if (SDL_GetGamepadID(s_pads[port]) == ids[i]) placed = true;
		}
		if (placed || free < 0) continue;
		s_pads[free] = SDL_OpenGamepad(ids[i]);
		s_left[free] = s_right[free] = 0;
		s_effect[free] = {};
		if (!s_pads[free]) {
			static SDL_JoystickID told;
			if (told != ids[i]) HostLog("pads: %s does not open (%s)", SDL_GetGamepadNameForID(ids[i]), SDL_GetError());
			told = ids[i];
			continue;
		}
		const char * name = SDL_GetGamepadName(s_pads[free]);
		HostLog("pad %d: %s (%04x:%04x)", free + 1, name ? name : "a gamepad", SDL_GetGamepadVendor(s_pads[free]), SDL_GetGamepadProduct(s_pads[free]));
	}
	SDL_free(ids);
	// 1302 by cable, 1303 by Bluetooth, 1304 and 1305 its pucks. SDL gives the real IDs under Steam Input too, but asks
	// XInput for them each time, and Steam can put another controller behind the same pad. So they're read here.
	for (int port = 0; port < 4; port++) {
		Uint16 product = s_pads[port] ? SDL_GetGamepadProduct(s_pads[port]) : 0;
		s_steam2026[port] = product >= 0x1302 && product <= 0x1305 && SDL_GetGamepadVendor(s_pads[port]) == 0x28de;
	}
}

// SDL stops a rumble after about a minute, but the Xbox's motors run until told to stop. Each motor runs at the game's
// level or an effect's, whichever is stronger. An effect on its own is given its own length, so SDL ends it too.
void Rumbling(int port) {
	auto & effect = s_effect[port];
	Uint64 now = SDL_GetTicks();
	if (now >= effect.until) effect = {};
	WORD left = s_left[port] > effect.strength ? s_left[port] : effect.strength;
	WORD right = s_right[port] > effect.strength ? s_right[port] : effect.strength;
	Uint32 ms = s_left[port] || s_right[port] ? 60000 : effect.until ? (Uint32)(effect.until - now) : 0;
	SDL_RumbleGamepad(s_pads[port], left, right, ms);
	s_rumbled[port] = now;
}

// Reads the pads at most once a millisecond, since the game reads them every tick but SDL's events only come once a
// frame. Looks for new pads every second and a half, and repeats a rumble every half minute.
void Refresh() {
	static Uint64 updated, scanned;
	Uint64 now = SDL_GetTicks();
	if (now == updated) return;
	updated = now;
	SDL_UpdateGamepads();
	if (now - scanned >= 1500) {
		scanned = now;
		Scan();
	}
	for (int port = 0; port < 4; port++) {
		if (!s_pads[port]) continue;
		bool over = s_effect[port].until && now >= s_effect[port].until;
		if (over || ((s_left[port] || s_right[port]) && now - s_rumbled[port] >= 30000)) Rumbling(port);
	}
}

}  // namespace

// On Windows, loads XInput before main, while there's only one thread. xinput1_4's DllMain waits on a thread it
// starts, so loading it later (through SDL) can deadlock on the loader lock.
void Load() {
	sys::Start();
	SDL_SetMainReady();   // main is ours, not SDL's
}

void Start() {
	static bool tried;
	if (s_started || tried) return;
	tried = true;
	// read pads even without the keyboard focus, as on Windows
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
		HostLog("pads: SDL has none (%s)", SDL_GetError());
		return;
	}
	s_started = true;
	Scan();
}

static State ReadPad(int port) {
	State s = {};
	if (port < 0 || port > 3 || !s_started) return s;
	Refresh();
	SDL_Gamepad * pad = s_pads[port];
	if (!pad || !SDL_GamepadConnected(pad)) return s;
	static const struct { SDL_GamepadButton from; int button; } map[] = {
		{ SDL_GAMEPAD_BUTTON_SOUTH, A }, { SDL_GAMEPAD_BUTTON_EAST, B }, { SDL_GAMEPAD_BUTTON_WEST, X },
		{ SDL_GAMEPAD_BUTTON_NORTH, Y }, { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, LB }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, RB },
		{ SDL_GAMEPAD_BUTTON_BACK, BACK }, { SDL_GAMEPAD_BUTTON_START, START }, { SDL_GAMEPAD_BUTTON_LEFT_STICK, L3 },
		{ SDL_GAMEPAD_BUTTON_RIGHT_STICK, R3 }, { SDL_GAMEPAD_BUTTON_DPAD_UP, UP }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN, DOWN },
		{ SDL_GAMEPAD_BUTTON_DPAD_LEFT, LEFT }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, RIGHT } };
	s.connected = true;
	for (auto & m : map)
		if (SDL_GetGamepadButton(pad, m.from)) s.buttons |= 1 << m.button;
	// SDL's triggers are 0 to 32767, ours 0 to 255
	auto trigger = [&](SDL_GamepadAxis axis) {
		int v = SDL_GetGamepadAxis(pad, axis);
		return (uint8_t)(v <= 0 ? 0 : v * 255 / 32767);
	};
	s.lt = trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
	s.rt = trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
	if (s.lt > 85) s.buttons |= 1 << LT;
	if (s.rt > 85) s.buttons |= 1 << RT;
	// SDL's y axis points down, XInput's up
	auto up = [&](SDL_GamepadAxis axis) {
		int v = -SDL_GetGamepadAxis(pad, axis);
		return (short)(v > 32767 ? 32767 : v);
	};
	s.lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
	s.ly = up(SDL_GAMEPAD_AXIS_LEFTY);
	s.rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
	s.ry = up(SDL_GAMEPAD_AXIS_RIGHTY);
	return s;
}

State Read(int port) {
	State s = ReadPad(port);
#ifdef __ANDROID__
	if (port == 0 && s_touched) {
		uint32_t buttons = s_touchButtons;
		uint64_t sticks = s_dragOnly ? 0 : s_touchSticks.load();
		if (buttons || sticks) s_touchLast = true;
		else if (s.buttons) s_touchLast = false;
		s.connected = true;
		s.buttons |= (uint16_t)buttons;
		if (buttons & 1 << LT) s.lt = 255;
		if (buttons & 1 << RT) s.rt = 255;
		// the touch stick while it's used, else the pad's
		if (sticks & 0xFFFFFFFF) s.lx = (short)sticks, s.ly = (short)(sticks >> 16);
		if (sticks >> 32) s.rx = (short)(sticks >> 32), s.ry = (short)(sticks >> 48);
	}
#endif
	return s;
}

bool Connected(int port) {
#ifdef __ANDROID__
	if (port == 0 && s_touched) return true;
#endif
	if (port < 0 || port > 3 || !s_started) return false;
	Refresh();
	return s_pads[port] != nullptr;
}

int PlayStation(int port) {
#ifdef JET2_TESTS
	static const char * test = getenv("JSRF_PLAYSTATION");
	if (test) return atoi(test);
#endif
#ifdef __ANDROID__
	if (port == 0 && s_touchLast) return 0;   // the touch buttons are the Xbox's
#endif
	if (port < 0 || port > 3 || !s_started || !s_pads[port]) return 0;
	switch (SDL_GetGamepadType(s_pads[port])) {
	case SDL_GAMEPAD_TYPE_PS3: return 3;
	case SDL_GAMEPAD_TYPE_PS4: return 4;
	case SDL_GAMEPAD_TYPE_PS5: return 5;
	default: return 0;
	}
}

bool Rumble(int port, WORD left, WORD right) {
	if (port < 0 || port > 3 || !s_started || !s_pads[port]) return false;
	if (s_left[port] == left && s_right[port] == right) return true;
	s_left[port] = left;
	s_right[port] = right;
	Rumbling(port);
	return true;
}

void Effect(int port, WORD strength, int ms) {
	if (port < 0 || port > 3 || !s_started || !s_pads[port] || !s_steam2026[port]) return;
	auto & effect = s_effect[port];
	Uint64 now = SDL_GetTicks();
	Uint64 until = now + ms;
	// a weaker effect doesn't cut a stronger one short, nor a shorter one its equal
	if (now < effect.until && (strength < effect.strength || (strength == effect.strength && until < effect.until))) return;
	effect = { strength, until };
	Rumbling(port);
}

void End() {
	if (!s_started) return;
	s_started = false;
	for (SDL_Gamepad *& pad : s_pads) {
		if (pad) SDL_CloseGamepad(pad);
		pad = nullptr;
	}
}

}  // namespace pads
