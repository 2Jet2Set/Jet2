/* JSRF PC port: JSRF/Core/TickRate.cpp
The tick rate (TickRate.hpp): the host says it (jsrf.ini, "logic"), the actions made for it are known by their vtables.
*/

#include "TickRate.hpp"
#include "../Event/Action.hpp"
#include "../Stage/CSysColiManager.hpp"
#include "../Input/PadHost.hpp"

extern "C" int HostTickRate(void);

int g_tickRate = 60;
float g_tickStep = 1.0f;
BOOL g_tick60 = TRUE;

static UINT s_tick;
static const void * s_converted[64];
static UINT s_convertedCnt;
static UINT s_pressed[4], s_released[4];          // since the last 60 Hz frame
static UINT s_tickPressed[4], s_tickReleased[4];  // of this tick, while an action of the 60 Hz frames runs
static BOOL s_entered;

void TickRateBegin() {
	int rate = HostTickRate();
	if (rate != 120 && rate != 240) rate = 60;
	if (rate != g_tickRate) s_tick = 0;   // changed in play: the next tick starts a 60 Hz frame
	g_tickRate = rate;
	g_tickStep = 60.0f / rate;
	UINT per = rate / 60;
	s_tick++;
	// the first tick of each 60 Hz frame runs every action: what the others register (the stage, objects, triggers) and
	// decide is there for all of the frame's ticks, as on the Xbox, where a frame registers it all before anything moves
	g_tick60 = s_tick % per == 1 % per;
}

void TickRateConvert(const void * vtable) {
	for (UINT i = 0; i < s_convertedCnt; i++)
		if (s_converted[i] == vtable) return;
	if (s_convertedCnt < sizeof s_converted / sizeof *s_converted) s_converted[s_convertedCnt++] = vtable;
}

static BOOL Converted(const CActBase * lpAct) {
	const void * vtable = *(const void * const *)lpAct;
	for (UINT i = 0; i < s_convertedCnt; i++)
		if (s_converted[i] == vtable) return TRUE;
	return FALSE;
}

BOOL TickRateRuns(const CActBase * lpAct) {
	return g_tick60 || Converted(lpAct);
}

void TickRateInputRead() {
	for (UINT i = 0; i < 4; i++) {
		s_pressed[i] |= g_inputs[i].pressedButtonMask;
		s_released[i] |= g_inputs[i].releasedButtonMask;
	}
}

BOOL TickRateEnter(const CActBase * lpAct) {
	if (Converted(lpAct)) return TRUE;
	if (!g_tick60) return FALSE;
	if (g_tickRate != 60) {
		for (UINT i = 0; i < 4; i++) {
			s_tickPressed[i] = g_inputs[i].pressedButtonMask;
			s_tickReleased[i] = g_inputs[i].releasedButtonMask;
			g_inputs[i].pressedButtonMask = s_pressed[i];
			g_inputs[i].releasedButtonMask = s_released[i];
		}
		g_activeControllerInput_MAYBE.pressedButtonMask = s_pressed[g_activeController_MAYBE];
		g_activeControllerInput_MAYBE.releasedButtonMask = s_released[g_activeController_MAYBE];
		s_entered = TRUE;
	}
	return TRUE;
}

void TickRateLeave() {
	if (!s_entered) return;
	s_entered = FALSE;
	for (UINT i = 0; i < 4; i++) {
		g_inputs[i].pressedButtonMask = s_tickPressed[i];
		g_inputs[i].releasedButtonMask = s_tickReleased[i];
	}
	g_activeControllerInput_MAYBE.pressedButtonMask = s_tickPressed[g_activeController_MAYBE];
	g_activeControllerInput_MAYBE.releasedButtonMask = s_tickReleased[g_activeController_MAYBE];
}

void TickRateInputFrameEnd() {
	if (!g_tick60) return;
	for (UINT i = 0; i < 4; i++) s_pressed[i] = s_released[i] = 0;
}

void TickRateResetQueries() {
	CSysColiManager * m = &g_collisionManager;
	m->queries = NULL;
	m->queriesTail = &m->queries;
	m->colliderSphereQueries = NULL;
	m->colliderCylinderQueries = NULL;
	m->colliderBoxQueries = NULL;
	m->colliderSphereQueriesEnd = &m->colliderSphereQueries;
	m->colliderCylinderQueriesEnd = &m->colliderCylinderQueries;
	m->colliderBoxQueriesEnd = &m->colliderBoxQueries;
	m->stageTraceCnt = 0;
	m->grindPathTraceCnt = 0;
	m->objectTraceCnt = 0;
	m->objectGrindPathTraceCnt = 0;
}
