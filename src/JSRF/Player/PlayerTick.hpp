/* JSRF PC port: JSRF/Player/PlayerTick.hpp
The player at the tick rate (Core/TickRate.hpp). The movement states made for it (skating, the air, the grind, the wall
ride and the halfpipe) run every tick; the others run on the 60 Hz frames alone, as on the Xbox. While a state runs,
g_playerStep is the share of a 60 Hz frame it moves by, g_playerFrame says whether its counters and waits advance, and
g_playerEveryTick whether the presses it sees are those of this tick or all of those since the last 60 Hz frame.
*/
#pragma once

#include <math.h>
#include "../Core/TickRate.hpp"

struct CPlayer;

extern float g_playerStep;
extern BOOL  g_playerFrame;
extern BOOL  g_playerEveryTick;

BOOL PlayerTickBegin(UINT movementState);   // sets the three for the state; whether it runs this tick
void PlayerTickFrame();                     // the three for the bookkeeping of a 60 Hz frame

// What the port keeps of a player beside CPlayer: where the tick started, the presses since the last 60 Hz frame
struct PlayerTickState {
	const CPlayer * player;
	D3DVECTOR tickFrom;
	UINT pending;
	BOOL pendingTaken;  // the 60 Hz frame that saw pending is over
	UINT skated;        // 2 after a tick that skated, 1 the tick after it: whether the skate goes on
	float skateSteps;   // of a 60 Hz frame, the steps skated since the skate began
};
// Whether skating's rail search waits: at 60 Hz the first search after the skate begins (a landing off a rail, from the
// air) is a whole frame's step on, so a rail within that step is not met; the ticks before that step is made do not
// search either, or the end of the rail just left is taken again
BOOL PlayerTickRailWait(const CPlayer * player);
PlayerTickState * PlayerTickOf(const CPlayer * player);
UINT PlayerTickMask(const CPlayer * player, UINT mask);    // the input mask as the running code sees it
void PlayerTickPresses(const CPlayer * player, UINT mask); // the input mask of this tick, for pending

// The share of the way an approach by k a frame makes in a step of the player
inline float PlayerApproach(float k) {
	if (g_playerStep == 1.0f) return k;
	return 1.0f - (float)pow(1.0 - k, (double)g_playerStep);
}

// value / divisor a frame (a turn by a part of what is left), for a step of the player
inline int PlayerShare(int value, int divisor) {
	if (g_playerStep == 1.0f) return value / divisor;
	return (int)(value * PlayerApproach(1.0f / divisor));
}

// The same for code that runs every tick whatever the player does (the camera)
inline float TickApproach(float k) {
	if (g_tickStep == 1.0f) return k;
	return 1.0f - (float)pow(1.0 - k, (double)g_tickStep);
}
