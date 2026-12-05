/* JSRF PC port: JSRF/Player/PlayerTick.cpp
The player at the tick rate (PlayerTick.hpp).
*/

#include <string.h>
#include "PlayerTick.hpp"

float g_playerStep = 1.0f;
BOOL  g_playerFrame = TRUE;
BOOL  g_playerEveryTick = TRUE;

static PlayerTickState s_states[16];
static UINT s_next;

// Skating, the air, the grind, the wall ride, the halfpipe and its air
static BOOL Converted(UINT movementState) {
	return movementState <= 6;
}

BOOL PlayerTickBegin(UINT movementState) {
	if (Converted(movementState)) {
		g_playerStep = g_tickStep;
		g_playerFrame = g_tick60;
		g_playerEveryTick = TRUE;
		return TRUE;
	}
	PlayerTickFrame();
	return g_tick60;
}

void PlayerTickFrame() {
	g_playerStep = 1.0f;
	g_playerFrame = TRUE;
	g_playerEveryTick = FALSE;
}

PlayerTickState * PlayerTickOf(const CPlayer * player) {
	for (UINT i = 0; i < sizeof s_states / sizeof *s_states; i++)
		if (s_states[i].player == player) return &s_states[i];
	PlayerTickState * s = &s_states[s_next++ % (sizeof s_states / sizeof *s_states)];
	memset(s, 0, sizeof *s);
	s->player = player;
	return s;
}

BOOL PlayerTickRailWait(const CPlayer * player) {
	return PlayerTickOf(player)->skateSteps < 0.999f;
}

// pending holds the presses of the ticks since the last 60 Hz frame and of that frame's own
void PlayerTickPresses(const CPlayer * player, UINT mask) {
	PlayerTickState * s = PlayerTickOf(player);
	if (s->pendingTaken) {
		s->pending = 0;
		s->pendingTaken = FALSE;
	}
	s->pending |= mask & 0xFF0000;
	if (g_tick60) s->pendingTaken = TRUE;
}

// Presses (0xFF0000) last one tick; code that runs on the 60 Hz frames alone gets all of them since the last one
UINT PlayerTickMask(const CPlayer * player, UINT mask) {
	if (g_playerEveryTick) return mask;
	return mask | PlayerTickOf(player)->pending;
}
