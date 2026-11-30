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

enum {
	GLOBAL_CHAPTER = 2, GLOBAL_MISSION = 3, GLOBAL_CHARID_P1 = 13, GLOBAL_TITLEMENUSELECTION = 460,
	SEQUENCE_LOADLOGOS = 6, SEQUENCE_HANDLETITLEMENU = 14, SEQUENCE_STORYMISSION = 28,
	SEQUENCE_METHOD = 0x48,   // CActSequence::m_NextMethod
};

// Each frame: the logos become New Game from the title, and the mission it is about to create becomes the one asked for.
void HostSkipToMission() {
	static const char * value = getenv("JSRF_START");
	static int step = 0, chapter = 1, mission = 0, character = 6;
	if (!value || step == 2 || !g_lpActMan) return;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	if (!sequence) return;
	int & method = *(int *)((char *)sequence + SEQUENCE_METHOD);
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
