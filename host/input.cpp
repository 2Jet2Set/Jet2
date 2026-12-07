// The Xbox's gamepads: XInput pads, and the keyboard on the first port.
#include <windows.h>
#include <xinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "video.h"
#include "host.h"
#include "inputlog.h"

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

static bool s_connected[4];

// Windows' XInput is loaded by hand: its names are those of the Xbox's functions, which this host defines.
static DWORD(WINAPI * s_getState)(DWORD, XINPUT_STATE *);
static DWORD(WINAPI * s_setState)(DWORD, XINPUT_VIBRATION *);

// Loaded before main, while the process has one thread: xinput1_4's DllMain waits on a thread of its own, and
// loaded later from a game thread it can deadlock on the loader lock with the others.
static struct XInputLoader {
	XInputLoader() {
		if (HMODULE library = LoadLibraryA("xinput1_4.dll")) {
			s_getState = (decltype(s_getState))GetProcAddress(library, "XInputGetState");
			s_setState = (decltype(s_setState))GetProcAddress(library, "XInputSetState");
		}
	}
} s_xinputLoader;

static bool HostRead(DWORD port, XINPUT_STATE * state) {
	return s_getState && s_getState(port, state) == ERROR_SUCCESS;
}

static bool Connected(DWORD port) {
	// asking an empty XInput port is slow, so the answer is kept for a while
	static DWORD asked;
	DWORD now = GetTickCount();
	if (!asked || now - asked > 1000) {
		asked = now;
		for (DWORD i = 0; i < 4; i++) {
			XINPUT_STATE state;
			s_connected[i] = HostRead(i, &state);
		}
	}
	return port == 0 || s_connected[port];
}

static DWORD Mask() {
	DWORD mask = 0;
	for (DWORD i = 0; i < 4; i++)
		if (Connected(i)) mask |= 1 << i;
	return InputLogMask(mask);   // logged, or a replay's (host/inputlog.cpp)
}

// the devices the game has been told of: XGetDevices and XGetDeviceChanges both tell it
static DWORD s_known;

static bool Key(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

static void Keyboard(XPad & pad) {
	if (GetForegroundWindow() != g_window) return;
	if (Key('A')) pad.lx = -32767;
	if (Key('D')) pad.lx = 32767;
	if (Key('S')) pad.ly = -32767;
	if (Key('W')) pad.ly = 32767;
	if (Key(VK_LEFT)) pad.rx = -32767;
	if (Key(VK_RIGHT)) pad.rx = 32767;
	if (Key(VK_DOWN)) pad.ry = -32767;
	if (Key(VK_UP)) pad.ry = 32767;
	if (Key('T')) pad.buttons |= 1;
	if (Key('G')) pad.buttons |= 2;
	if (Key('F')) pad.buttons |= 4;
	if (Key('H')) pad.buttons |= 8;
	if (Key(VK_RETURN)) pad.buttons |= 0x10;
	if (Key(VK_BACK)) pad.buttons |= 0x20;
	if (Key(VK_SPACE)) pad.analog[0] = 255;
	if (Key('K')) pad.analog[1] = 255;
	if (Key('J')) pad.analog[2] = 255;
	if (Key('I')) pad.analog[3] = 255;
	if (Key('1')) pad.analog[4] = 255;
	if (Key('2')) pad.analog[5] = 255;
	if (Key('Q')) pad.analog[6] = 255;
	if (Key('E') || Key(VK_SHIFT)) pad.analog[7] = 255;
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

HANDLE __stdcall XInputOpen(const XDeviceType *, DWORD port, DWORD, const void *) { return (HANDLE)(port + 1); }
void __stdcall XInputClose(HANDLE) {}
DWORD __stdcall XInputPoll(HANDLE) { return ERROR_SUCCESS; }

}

static DWORD PadState(HANDLE device, XPadState * out);

double HostGameSeconds();               // host/device.cpp
double HostTestTime(const char * text);

// JSRF_INPUT="start@20,a@24,up@30+5,a@p2": presses for testing, at a time in seconds of the game's clock ("p2": two
// seconds after play begins), held 0.1 s or the time after '+'.
static void Scripted(XPad & pad) {
	static const char * script = getenv("JSRF_INPUT");
	if (!script) return;
	double now = HostGameSeconds();
	for (const char * p = script; p && *p; p = strchr(p, ','), p = p ? p + 1 : p) {
		char name[16], time[16];
		double held = 0.1;
		if (sscanf(p, "%15[a-z]@%15[p0-9.]+%lf", name, time, &held) < 2) continue;
		double at = HostTestTime(time);
		// down from at until at + held, not at it, so that a press is as long at every update rate (the clock's steps are
		// sums of 1/60 or 1/240: within a millionth)
		if (now + 1e-6 < at || now + 1e-6 >= at + held) continue;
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
}

extern "C" {

DWORD __stdcall HostInputGetState(HANDLE device, XPadState * out) { return PadState(device, out); }

DWORD __stdcall HostInputGetCapabilities(HANDLE, void * out) {
	// XINPUT_CAPABILITIES: the subtype, a reserved word, the gamepad with everything set, the rumble motors
	memset(out, 0, 25);
	*(BYTE *)out = 1;
	memset((BYTE *)out + 3, 0xFF, 18 + 4);
	return ERROR_SUCCESS;
}

DWORD __stdcall HostInputSetState(HANDLE device, BYTE * feedback) {
	// XINPUT_FEEDBACK's header occupies 68 bytes on the Xbox build; the two motor words follow it.
	DWORD port = (DWORD)device - 1;
	DWORD result = ERROR_DEVICE_NOT_CONNECTED;
	if (port < 4 && s_setState) {
		XINPUT_VIBRATION v = { *(WORD *)(feedback + 68), *(WORD *)(feedback + 70) };
		result = s_setState(port, &v);
	}
	*(DWORD *)feedback = result;
	return result;
}

}

// JSRF_RECORD=file: the first pad's presses, written as JSRF_INPUT replays them ("a@12.35+0.20,"), one a line, each
// when it is let go; a stick counts as a press past half way.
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

// JSRF_PADREC=file: the first pad's whole state (buttons, the analog buttons and triggers, the sticks' exact values)
// each time it changes after play begins, a line "seconds-since-play buttons a0..a7 lx ly rx ry". JSRF_PADPLAY=file
// replays one: at each read the pad is the last state recorded at or before that time of play, so a run at any update
// rate gets the same input as the one recorded (tools/capture.py).
static double PlaySeconds() {
	double start = HostTestTime("p0");
	return start > 1e29 ? -1 : HostGameSeconds() - start;
}

static void PadRecord(const XPad & pad) {
	static const char * path = getenv("JSRF_PADREC");
	static FILE * file = path ? fopen(path, "w") : nullptr;
	static XPad last;
	static bool any;
	double t = PlaySeconds();
	if (!file || t < 0 || (any && !memcmp(&pad, &last, sizeof pad))) return;
	any = true;
	last = pad;
	fprintf(file, "%.6f %u", t, pad.buttons);
	for (int i = 0; i < 8; i++) fprintf(file, " %u", pad.analog[i]);
	fprintf(file, " %d %d %d %d\n", pad.lx, pad.ly, pad.rx, pad.ry);
	fflush(file);
}

static void PadPlay(XPad & pad) {
	struct Entry { double t; XPad pad; };
	static const char * path = getenv("JSRF_PADPLAY");
	static Entry * entries;
	static size_t count, at;
	static bool loaded;
	if (!path) return;
	if (!loaded) {
		loaded = true;
		if (FILE * file = fopen(path, "r")) {
			size_t room = 0;
			Entry e = {};
			unsigned b, a[8];
			int lx, ly, rx, ry;
			while (fscanf(file, "%lf %u %u %u %u %u %u %u %u %u %d %d %d %d", &e.t, &b, &a[0], &a[1], &a[2], &a[3], &a[4],
			              &a[5], &a[6], &a[7], &lx, &ly, &rx, &ry) == 14) {
				e.pad.buttons = (WORD)b;
				for (int i = 0; i < 8; i++) e.pad.analog[i] = (BYTE)a[i];
				e.pad.lx = (SHORT)lx, e.pad.ly = (SHORT)ly, e.pad.rx = (SHORT)rx, e.pad.ry = (SHORT)ry;
				if (count == room) entries = (Entry *)realloc(entries, (room = room ? room * 2 : 1024) * sizeof *entries);
				entries[count++] = e;
			}
			fclose(file);
			HostLog("padplay: %u states from %s", (unsigned)count, path);
		}
	}
	double t = PlaySeconds();
	if (t < 0 || !count || t + 1e-6 < entries[0].t) return;
	while (at + 1 < count && entries[at + 1].t <= t + 1e-6) at++;
	pad = entries[at].pad;
}

static DWORD PadState(HANDLE device, XPadState * out) {
	DWORD port = (DWORD)device - 1;
	if (port > 3) return ERROR_DEVICE_NOT_CONNECTED;
	XPad pad = {};
	XINPUT_STATE state;
	if (!InputReplaying() && s_connected[port] && HostRead(port, &state)) {
		const XINPUT_GAMEPAD & g = state.Gamepad;
		pad.buttons = g.wButtons & 0xFF;
		auto pressed = [&](WORD bit) { return (BYTE)(g.wButtons & bit ? 255 : 0); };
		pad.analog[0] = pressed(XINPUT_GAMEPAD_A);
		pad.analog[1] = pressed(XINPUT_GAMEPAD_B);
		pad.analog[2] = pressed(XINPUT_GAMEPAD_X);
		pad.analog[3] = pressed(XINPUT_GAMEPAD_Y);
		pad.analog[4] = pressed(XINPUT_GAMEPAD_RIGHT_SHOULDER);
		pad.analog[5] = pressed(XINPUT_GAMEPAD_LEFT_SHOULDER);
		pad.analog[6] = g.bLeftTrigger;
		pad.analog[7] = g.bRightTrigger;
		pad.lx = g.sThumbLX;
		pad.ly = g.sThumbLY;
		pad.rx = g.sThumbRX;
		pad.ry = g.sThumbRY;
	}
	if (port == 0 && !InputReplaying()) {
		Keyboard(pad);
		Scripted(pad);
		PadPlay(pad);
		Record(pad);
		PadRecord(pad);
	}
	static_assert(sizeof(XPad) == sizeof(LogPad), "the logged pad is XPad");
	InputLogPad((int)port, *(LogPad *)&pad);   // input logging, or the replay's pad (host/inputlog.cpp)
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
