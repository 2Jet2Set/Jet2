/* What the host reads of the game's objects. The host doesn't include the game's headers, and on x64 their layout
isn't the Xbox's. */
#include "ActSequence.hpp"
#include "../Files/SaveData.hpp"

// For host/start.cpp
extern "C" int * HostSequenceMethod(CActBase * sequence) {
	return (int *)&((CActSequence *)sequence)->m_NextMethod;
}

extern CActBase * g_hostDrawAction;   // Action.cpp

// Id and vtable of the action being drawn, for the widescreen HUD (host/device.cpp). -1 and 0 if none.
extern "C" int HostCurrentDrawAction(void ** vtable) {
	CActBase * draw = g_hostDrawAction;
	*vtable = draw ? *(void **)draw : 0;
	return draw ? (int)draw->m_ActID : -1;
}

// Where the HUD's parts go (Hud/HudEdge.hpp)
#include "../Hud/HudEdge.hpp"
extern "C" float HostHudX(int gauges);   // host/device.cpp
extern "C" float HostHudY(void);
extern "C" float HostHudAway(void);      // the HUD is hidden
float HudWindowDx(int side) { return (float)side * (HostHudAway() > 0.0f ? HostHudAway() : HostHudX(0)); }
extern "C" int HostPlayerViews(void) {
	int views = 0;
	for (int id = 0x4C; g_lpActMan && id <= 0x4F; id++)   // eACTID_PLAYERCAMERA_MIN to _MAX
		if (g_lpActMan->GetAction((eACTID)id)) views++;
	return views;
}
float HudDx(int side) {
	if (HostHudAway() > 0.0f) return (float)side * HostHudAway();
	return HostPlayerViews() > 1 ? 0.0f : (float)side * HostHudX(1);
}
extern "C" float HostTouchRoom(void);
float HudClearOfTouch(float dx) { return dx - HostTouchRoom(); }
extern "C" int HostTouchShown(void);     // host/pads.cpp
float HudUnderTouch() { return HostTouchShown() ? 17.0f : 0.0f; }
float HudDy(int end) { return HostPlayerViews() > 1 ? 0.0f : (float)end * HostHudY(); }

// The action being drawn, or 0 for the game's own draws (host/device.cpp)
extern "C" void * HostDrawActionObject(void) { return g_hostDrawAction; }

// The chapter the story is in, for Start In
extern "C" void HostStoryChapter(int chapter) {
	g_SaveData.m_SaveData.m_dwReturnChapterNo = chapter;
}

extern "C" void HostStoryFlag(int list, int index) { g_SaveData.WriteStateFlagUnpacked((eFLAGLIST)list, index, 1); }

// Sets the save data up as the title screen does, for tests that start at a later step (step:N in host/start.cpp).
// Without it every chosen graffiti is 0, the small grf_0_01, and the graffiti menu reads past its end.
extern "C" void HostNewGameSave(void) {
	g_SaveData.Reset();
	g_SaveData.ResetSelectedTags();
}

// Writes the game's state for crash and F12 reports (host/log.cpp): every non-zero global and every action with an id
#include <stdio.h>
extern "C" void HostGameState(void (*put)(const char * line)) {
	if (!g_lpActMan) return;
	char line[160];
	int used = 0;
	put("the game's globals that are not zero (number=value, hex):");
	for (int g = 0; g < GLOBAL_CNT; g++) {
		DWORD value = g_lpActMan->GetGlobal((eGLOBAL)g);
		if (!value) continue;
		used += snprintf(line + used, sizeof line - used, " %x=%lx", g, (unsigned long)value);
		if (used > 120) put(line), used = 0;
	}
	if (used) put(line), used = 0;
	put("the actions with an id (hex):");
	for (int id = 0; id < eACTID_CNT; id++) {
		if (!g_lpActMan->GetAction((eACTID)id)) continue;
		used += snprintf(line + used, sizeof line - used, " %x", id);
		if (used > 120) put(line), used = 0;
	}
	if (used) put(line), used = 0;
	// Pointers that aren't the game's (its memory is above 4 GB, in multiples of 8) mean the table was overwritten.
	// Dump 64 entries around the first one, and the manager's members before the table, to show by what.
	int bad = 0, first = -1;
	for (int id = 0; id < eACTID_CNT; id++) {
		size_t p = (size_t)g_lpActMan->m_lpActTbl[id];
		if (p == 0 || (p >> 32 != 0 && p >> 47 == 0 && (p & 7) == 0)) continue;
		if (first < 0) first = id;
		bad++;
	}
	if (bad == 0) return;
	snprintf(line, sizeof line, "%d actions' pointers are none of the game's, the first action %x's: the table was written over", bad, first);
	put(line);
	auto bytes = [&](const char * what, const unsigned char * from, int count) {
		for (int at = 0; at < count; at += 32) {
			used = snprintf(line, sizeof line, " %s+%04x:", what, at);
			for (int b = at; b < at + 32 && b < count; b++)
				used += snprintf(line + used, sizeof line - used, b % 8 ? "%02x" : " %02x", from[b]);
			put(line);
		}
	};
	bytes("manager", (const unsigned char *)g_lpActMan, (int)((const unsigned char *)g_lpActMan->m_lpActTbl - (const unsigned char *)g_lpActMan));
	int from = first < 8 ? 0 : first - 8;
	if (from > eACTID_CNT - 64) from = eACTID_CNT - 64;
	snprintf(line, sizeof line, "the table from action %x:", from);
	put(line);
	bytes("table", (const unsigned char *)&g_lpActMan->m_lpActTbl[from], 64 * (int)sizeof g_lpActMan->m_lpActTbl[0]);
}

// Talk characters for test scripts (host/script.cpp, "where" and "near talk"): the n-th one's number in the mission
// file, its talk event (-1 if none) and its first entry's position. Returns 0 past the end.
#include "../Mission/RacePathManager.hpp"
static TalkCharacterNode * TalkNode(int n) {
	TalkCharacterNode * node = g_talkRegistry.characters;
	while (node && n-- > 0) node = node->next;
	return node;
}
extern "C" int HostTalkCharacter(int n, int * index, int * event, float * at) {
	TalkCharacterNode * node = TalkNode(n);
	if (!node) return 0;
	*index = node->index;
	*event = node->character.event;
	at[0] = at[1] = at[2] = 0.0f;
	if (node->entryCount && node->entries) {
		at[0] = node->entries[0].matrix._41;
		at[1] = node->entries[0].matrix._42;
		at[2] = node->entries[0].matrix._43;
	}
	return 1;
}
// 2 in the n-th character's inner box (talks by itself), 1 in the outer, 0 outside
extern "C" int HostTalkInside(int n, const float * point) {
	TalkCharacterNode * node = TalkNode(n);
	if (!node) return 0;
	D3DVECTOR p = { point[0], point[1], point[2] };
	if (!node->character.boundsOnly && IsInVolume(&p, &node->character.bounds2)) return 2;
	return IsInVolume(&p, &node->character.bounds) ? 1 : 0;
}

// Mission file number of the character the first player can talk to with the right trigger, -1 if none
#include "../Player/CPlayer.hpp"
extern "C" int HostTalkOffered(void) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p || !p->talkTrigger.canTalk) return -1;
	// the trigger doesn't record whose box it touched, so find the one the player is in
	float at[3] = { p->position.x, p->position.y, p->position.z };
	int n = 0;
	for (TalkCharacterNode * node = g_talkRegistry.characters; node; node = node->next, n++)
		if (HostTalkInside(n, at) == 1) return node->index;
	return -1;
}

// The mission's stage as the pause screen's map numbers it (StageIndex: 0 to 13 in story order, the Garage 22), -1
// without a mission. For host/discord.cpp.
#include "../Mission/CMission.hpp"
DWORD StageIndex(DWORD dwStageId);
extern "C" int HostStagePiece(void) {
	CMission * mission = g_lpActMan ? (CMission *)g_lpActMan->GetAction(eACTID_MISSION) : NULL;
	return mission ? (int)StageIndex(mission->stageId) : -1;
}
