// JSRF_NOINTRO=1: past the logos and the warning at boot to the title.
// JSRF_START="chapter,mission,character": past the logos and the title straight into that mission, the way New Game
// goes into chapter 1, mission 1 with Yoyo. Missions are Media\Mission\mssnCCMM.bin (1,0 the Garage, 1,10 Dogenzaka
// Hill, 1,20 Shibuya Terminal); characters 0 Beat, 1 Corn, 2 Gum, 3 Combo, 4 Rhyth, 5 Soda, 6 Yoyo.
#include <stdio.h>
#include <stdlib.h>
#include "host.h"

struct CActBase;
enum eGLOBAL {};
enum eACTID {};
struct CActMan {
	void SetGlobal(eGLOBAL id, unsigned long value);
	CActBase * GetAction(eACTID id);
};
extern CActMan * g_lpActMan;
extern "C" int * HostSequenceMethod(CActBase * sequence);   // CActSequence::m_NextMethod (src/JSRF/Event/HostGlue.cpp)

enum {
	GLOBAL_CHAPTER = 2, GLOBAL_MISSION = 3, GLOBAL_CHARID_P1 = 13, GLOBAL_TITLEMENUSELECTION = 460,
	SEQUENCE_LOADLOGOS = 6, SEQUENCE_WAITLOGOS = 8, SEQUENCE_HANDLETITLEMENU = 14, SEQUENCE_STORYMISSION = 28,
};

// Each frame: the logos become New Game from the title, and the mission it is about to create becomes the one asked for;
// or, without a mission, the logos are taken as shown (waiting for them to end hides the loading mark, then the title).
void HostSkipToMission() {
	static const char * value = getenv("JSRF_START");
	static const bool noIntro = getenv("JSRF_NOINTRO") && atoi(getenv("JSRF_NOINTRO"));
	static int step = 0, chapter = 1, mission = 0, character = 6;
	if ((!value && !noIntro) || step == 2 || !g_lpActMan) return;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	if (!sequence) return;
	int & method = *HostSequenceMethod(sequence);
	if (!value) {
		if (method == SEQUENCE_LOADLOGOS) {
			method = SEQUENCE_WAITLOGOS;
			step = 2;
		}
		return;
	}
	if (step == 0 && method == SEQUENCE_LOADLOGOS) {
		sscanf(value, "%d,%d,%d", &chapter, &mission, &character);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_TITLEMENUSELECTION, 0);
		method = SEQUENCE_HANDLETITLEMENU;
		step = 1;
	} else if (step == 1 && method == SEQUENCE_STORYMISSION) {
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHAPTER, chapter);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MISSION, mission);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHARID_P1, character);
		HostLog("starting chapter %d mission %d with character %d", chapter, mission, character);
		step = 2;
	}
}

// Whether a menu of the game is up: the garage menu, character select, the save menu, the graffiti and VS menus, the
// pause screen or the title.
static bool MenuShowing() {
	static const unsigned menus[] = { 0x128A, 0x12AC, 0x12AF, 0x1DE2, 0x1DEB, 0x1167, 0x1DD8, 0x1DD9 };
	if (!g_lpActMan) return true;
	for (unsigned id : menus)
		if (g_lpActMan->GetAction((eACTID)id)) return true;
	return false;
}

// Whether the HUD of play is up: a player's camera (eACTID_PLAYERCAMERA_MIN to _MAX) and no menu over it. Only then
// does widescreen move the HUD to the window's edges; everywhere else the 2D stays where the 4:3 picture has it and
// only what covers the whole width stretches, so a screen nobody has looked at in widescreen is not pulled apart.
bool HostPlaying() {
	if (!g_lpActMan || MenuShowing()) return false;
	for (unsigned id = 0x4C; id <= 0x4F; id++)
		if (g_lpActMan->GetAction((eACTID)id)) return true;
	return false;
}

// JSRF_AUTO=1, for tests: the event scenes end as they begin and the text boxes move on by themselves, where the game
// waits for a press (the hooks are x64/edits.py's and src/JSRF/Mission/CMission.cpp's).
extern "C" int HostAutoSkip(void) {
	static const bool on = getenv("JSRF_AUTO") && atoi(getenv("JSRF_AUTO"));
	return on;
}
