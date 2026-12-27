// Gamepads for the game (host/input.cpp) and the launcher's Controls window, through SDL (host/pads.cpp). Buttons are
// named by their place on an Xbox pad (A the lower face button, B the right one, ...).
#pragma once
#include <windows.h>
#include <winuser.h>   // the key codes
#include <stdint.h>

namespace pads {

enum Button { A, B, X, Y, LB, RB, LT, RT, BACK, START, L3, R3, UP, DOWN, LEFT, RIGHT, BUTTONS };
// What the player can set: the buttons above, then the sticks' directions, for the keyboard
enum { MOVE_UP = BUTTONS, MOVE_DOWN, MOVE_LEFT, MOVE_RIGHT, LOOK_UP, LOOK_DOWN, LOOK_LEFT, LOOK_RIGHT, CONTROLS };
inline const wchar_t * const CONTROL_NAMES[CONTROLS] = {
	L"A", L"B", L"X", L"Y", L"White", L"Black", L"Left trigger", L"Right trigger", L"Back", L"Start",
	L"Left stick click", L"Right stick click", L"D-pad up", L"D-pad down", L"D-pad left", L"D-pad right",
	L"Move up", L"Move down", L"Move left", L"Move right", L"Camera up", L"Camera down", L"Camera left", L"Camera right" };
inline const wchar_t * const BUTTON_NAMES[BUTTONS] = {
	L"A / Cross", L"B / Circle", L"X / Square", L"Y / Triangle", L"Left bumper", L"Right bumper", L"Left trigger",
	L"Right trigger", L"Back / Share", L"Start / Options", L"Left stick click", L"Right stick click", L"D-pad up",
	L"D-pad down", L"D-pad left", L"D-pad right" };
// Default keys, two per control at most (virtual key codes, 0 none). Mouse buttons count as keys (VK_LBUTTON and the
// rest).
inline const int DEFAULT_KEYS[CONTROLS][2] = {
	{ VK_SPACE, 0 }, { VK_SHIFT, 0 }, { VK_LBUTTON, 'Q' }, { VK_RBUTTON, 'E' }, { VK_F9, 0 }, { 'X', 0 }, { VK_MBUTTON, 'C' },
	{ 'F', 0 }, { VK_BACK, VK_TAB }, { VK_ESCAPE, VK_RETURN }, { VK_CONTROL, 0 }, { 'V', 0 }, { '1', 0 }, { '2', 0 },
	{ '3', 0 }, { '4', 0 },
	{ 'W', 0 }, { 'S', 0 }, { 'A', 0 }, { 'D', 0 }, { VK_UP, 0 }, { VK_DOWN, 0 }, { VK_LEFT, 0 }, { VK_RIGHT, 0 } };

struct State {
	bool connected;
	uint16_t buttons;     // 1 << Button; the triggers are down past a third
	uint8_t lt, rt;       // the triggers, 0 to 255
	short lx, ly, rx, ry; // the sticks, up and right positive
};

void Load();    // call before main (XInput on Windows)
void Start();   // starts looking for pads
State Read(int port);                         // port 0 to 3, not connected if there's none
bool Connected(int port);
int PlayStation(int port);                    // a Sony pad's generation, 3 to 5, else 0
#ifdef __ANDROID__
// How far a finger on no button moved down since the last call, in screen heights. only: it doesn't move a stick
// meanwhile.
float Dragged(bool only);
#endif
bool Rumble(int port, WORD left, WORD right); // 0 to 65535 each: the large left motor, the small right one
// A short rumble in both hands over the game's own, on a 2026 Steam Controller only
void Effect(int port, WORD strength, int ms);
void End();     // releases the pads (a Steam Controller is the desktop's mouse again)

}  // namespace pads
