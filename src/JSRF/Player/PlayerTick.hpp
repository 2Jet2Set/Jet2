/* Runs the player at the tick rate (Core/TickRate.hpp). g_playerStep is the share of a 60 Hz frame a tick moves by
and g_playerFrame says whether counters and waits advance.

Bookkeeping that counts in 60 Hz frames (PlayerTickFrame) runs with a step of 1. g_playerEveryTick is FALSE there,
and it sees all presses since the last frame, not just this tick's. */
#pragma once

#include <math.h>
#include "../Core/TickRate.hpp"

struct CPlayer;

extern float g_playerStep;
extern BOOL  g_playerFrame;
extern BOOL  g_playerEveryTick;

void PlayerTickBegin();                     // for a tick of the player
void PlayerTickFrame();                     // for the bookkeeping of a 60 Hz frame
void FollowPlayerSounds(CPlayer * player);  // moves the player's sounds to their position (Sound/PlayerSounds.cpp)

// Per-player state kept outside CPlayer
struct PlayerTickState {
	const CPlayer * player;
	D3DVECTOR tickFrom;
	UINT pending;
	BOOL pendingTaken;  // the 60 Hz frame that saw pending is over
	UINT skated;        // 2 after a tick that skated, 1 a tick later, 0 once the skate has ended
	float skateSteps;   // steps skated since the skate began, in 60 Hz frames
	BOOL inputSkipped;  // this 60 Hz frame's input is skipped (CPlayerInput::Exec0Default)
	float yawRest, turnRest, leanRest;   // left over by PlayerWhole
	BOOL riseWaits;     // jump begun between 60 Hz frames: don't rise until the next one (UpdateAir, MoveAirborne)
	float shareRestX, shareRestZ;   // left over by PlayerShare
	float fallAdd;      // added to the vertical speed of the next move in the air (PlayerFallAdd)
	UINT fallWaitFrame; // frameCounter of the frame that ends the rise, the fall begins with the next
	D3DVECTOR eventMove;   // the last 60 Hz frame's move in a cutscene (Exec1Event)
	int surfaceId;              // the object stood on (SurfaceMove, MoveStep)
	D3DVECTOR canvasSurface[3], renderSurface[3];   // its triangle in its two poses, as of the last tick
	BOOL surfacePosed;          // posed anew last tick (surfaceEveryTick: on every tick, not per frame)
	BOOL surfaceEveryTick;
	D3DVECTOR grindMove;        // the grind's last move along its rail (AdvanceGrind)
	float grindMoveStep;        // that tick's step, 0 for none
};
// Whether skating skips its rail search. At 60 Hz the first search is a whole frame's step after the skate begins.
// Searching sooner takes the end of the rail just left again.
BOOL PlayerTickRailWait(const CPlayer * player);
PlayerTickState * PlayerTickOf(const CPlayer * player);
UINT PlayerTickMask(const CPlayer * player, UINT mask);    // the input mask the running code sees
void PlayerTickPresses(const CPlayer * player, UINT mask); // adds this tick's input mask to pending

// The share of an approach by k per 60 Hz frame that this step makes
inline float PlayerApproach(float k) {
	if (g_playerStep == 1.0f) return k;
	return 1.0f - (float)pow(1.0 - k, (double)g_playerStep);
}

// value / divisor per 60 Hz frame (a turn by part of what is left), for one step. Carries the fraction in *rest,
// since truncating every tick stops the turn short.
inline int PlayerShare(float * rest, int value, int divisor) {
	if (g_playerStep == 1.0f) return value / divisor;
	if (value < divisor) {
		*rest = 0.0f;
		return 0;
	}
	float x = value * PlayerApproach(1.0f / divisor) + *rest;
	int whole = (int)x;
	*rest = x - (float)whole;
	return whole;
}

// Correction for the next move in the air. A fall gains fallStep per frame, and with shorter steps the ticks of a
// frame move fallStep * (1 - step) / 2 more or less than the frame did. sign: -1 if the speed changes before the move
// (the jump, the halfpipe's air), +1 if after it (the heavy hit).
inline float PlayerFallAdd(float fallStep, float sign) {
	return sign * fallStep * (1.0f - g_playerStep) * 0.5f;
}

// (int)perFrame units per 60 Hz frame, for one step. Carries the fraction in *rest, or small steps would never turn
// at all.
inline int PlayerWhole(float * rest, float perFrame) {
	if (g_playerStep == 1.0f) return (int)perFrame;
	float x = (float)(int)perFrame * g_playerStep + *rest;
	int whole = (int)x;
	*rest = x - (float)whole;
	return whole;
}

// The camera's TickWhole remainders by viewport
extern float g_cameraRest[4][8];

