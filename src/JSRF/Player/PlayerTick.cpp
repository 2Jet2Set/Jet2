#include <string.h>
#include "PlayerTick.hpp"

float g_playerStep = 1.0f;
BOOL  g_playerFrame = TRUE;
BOOL  g_playerEveryTick = TRUE;

// more than the game's 32 players, since a player that loses its state gets its trail drawn from the map's middle
static PlayerTickState s_states[48];
static UINT s_next;
float g_cameraRest[4][8];

void PlayerTickBegin() {
	g_playerStep = g_tickStep;
	g_playerFrame = g_tick60;
	g_playerEveryTick = TRUE;
	g_colliderStep = 1.0f;   // the player scales its own colliders to frame units (g_playerStep)
	g_step = g_playerStep;   // for shared code the player calls (Core/TickRate.hpp)
	g_frame = g_playerFrame;
}

void PlayerTickFrame() {
	g_playerStep = 1.0f;
	g_playerFrame = TRUE;
	g_playerEveryTick = FALSE;
	g_colliderStep = 1.0f;
	g_step = 1.0f;
	g_frame = TRUE;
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

// pending collects the presses since the last 60 Hz frame, including the current frame's
void PlayerTickPresses(const CPlayer * player, UINT mask) {
	PlayerTickState * s = PlayerTickOf(player);
	if (s->pendingTaken) {
		s->pending = 0;
		s->pendingTaken = FALSE;
	}
	s->pending |= mask & 0xFF0000;
	if (g_tick60) s->pendingTaken = TRUE;
}

// Presses (0xFF0000) last one tick, but the bookkeeping of a 60 Hz frame gets all of them since the last one
UINT PlayerTickMask(const CPlayer * player, UINT mask) {
	if (g_playerEveryTick) return mask;
	return mask | PlayerTickOf(player)->pending;
}
