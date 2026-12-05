/* JSRF Decompilation: JSRF/Mission/MissionStats.hpp
What CMission hands to the pause screen and the windows of the mission manager: the summary that FillPauseSummary and
CMission::FillMissionStats fill (0x118 bytes), whose last word points at the mission's pause options (CMission at 0x1054,
set by CMission::setPauseOptions). The first option is the screen's kind (the pause screen and its map switch on 4,
6, 7 and 12, the 0x1163 windows on 7 and 9-12), the fifth the number of laps of a race and the row of the mode
glyph. */

#ifndef MISSIONSTATS_HPP
#define MISSIONSTATS_HPP

// A map object of the mission bin
struct MapObject {
	int type;           // 0x00, 1/2 and 0xC-0x22 are pins, 3 a line, 4 the end mark
	D3DVECTOR position; // 0x04, in hundredths
};

struct PauseOptions {
	BOOL               showPauseIntro;   // 0x00
	char *             pauseMarquee;     // 0x04, in the current language
	UINT               mapObjectCnt;     // 0x08
	MapObject * mapObjects;       // 0x0C, from the bin
	UINT               pauseGameType;    // 0x10
	DWORD              pauseOption6_MAYBE; // 0x14, set by CMission::setPauseOptions
	DWORD              pauseOption7_MAYBE; // 0x18
};

struct MissionStats {
	UINT   totalTags;      // 0x00
	UINT   finishedTags;   // 0x04
	int    objectsTotal;   // 0x08, from CMissionObjectManager::GetCounts
	DWORD  extraCount_MAYBE; // 0x0C, set to 0 by CMission::FillMissionStats
	int    objectsDefeated; // 0x10, also from GetCounts
	UINT   itemWeightsWithCamera[4][8];    // 0x14, by level, bytes 0x00-0x1F of the bin's playerItemWeights
	UINT   itemWeightsWithoutCamera[4][8]; // 0x94, by level, bytes 0x20-0x3F
	PauseOptions * pauseOptions; // 0x114, CMission::pauseOptions
};

#endif
