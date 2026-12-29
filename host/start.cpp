// JSRF_START=title starts at the title screen, without the logos and the boot warning.
// JSRF_START="chapter,mission,character" goes straight into that mission, as New Game does with 1,1 and Yoyo.
// Missions are Media/Mission/mssnCCMM.bin (1,0 the Garage, 1,10 Dogenzaka Hill, 1,20 Shibuya Terminal). Characters: 0
// Beat, 1 Corn, 2 Gum, 3 Combo, 4 Rhyth, 5 Soda, 6 Yoyo.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"
#include "video.h"
#include "net.h"

struct CActBase;
enum eGLOBAL {};
enum eACTID {};
typedef unsigned int GameDword;   // the game's 32-bit long
struct CActMan {
	void SetGlobal(eGLOBAL id, GameDword value);
	GameDword GetGlobal(eGLOBAL id);
	CActBase * GetAction(eACTID id);
};
extern CActMan * g_lpActMan;
extern "C" int * HostSequenceMethod(CActBase * sequence);   // CActSequence::m_NextMethod (src/JSRF/Event/HostGlue.cpp)

enum {
	GLOBAL_CHAPTER = 2, GLOBAL_MISSION = 3, GLOBAL_MENUMISSION = 6, GLOBAL_CHARID_P1 = 13, GLOBAL_SPAWNPOS = 77, GLOBAL_TITLEMENUSELECTION = 460,
	SEQUENCE_LOADLOGOS = 6, SEQUENCE_WAITLOGOS = 8, SEQUENCE_PREPARETITLE = 10, SEQUENCE_HANDLETITLEMENU = 14,
	SEQUENCE_WAITENDLOADGAMEMENU = 16, SEQUENCE_LOADTAGS = 17, SEQUENCE_WAITLOADTAGS = 18, SEQUENCE_GARAGEMENU = 20,
	SEQUENCE_NOP = 24, SEQUENCE_STORYMISSION = 28, TITLE_LOADGAME = 1,
	TITLE_VSMENU = 2, ACT_SAVEMENU = 0x12AF,
};

// Game time when the title's Load Game menu first came up, or -1. Scripted presses can be timed from it ("a@m1.5",
// host/input.cpp).
double HostGameSeconds();   // host/device.cpp
extern "C" double HostLoadMenuSeconds(void) {
	static double up = -1;
	if (up < 0 && g_lpActMan && g_lpActMan->GetAction((eACTID)ACT_SAVEMENU)) {
		CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
		if (sequence && *HostSequenceMethod(sequence) == SEQUENCE_WAITENDLOADGAMEMENU) {
			up = HostGameSeconds();
			HostLog("the Load Game menu is up at %.2f s", up);
		}
	}
	return up;
}

// A network session (host/net.cpp) only plays the versus mode: from the logos to the title's VS menu, until that menu
// is left. JSRF_NET_VS="mission,p1,p2,...", for tests: straight into that versus mission (its number in the menu's
// list) with those characters.
static void NetFlow() {
	static int step;
	if (!g_lpActMan) return;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	if (!sequence) return;
	int & method = *HostSequenceMethod(sequence);
	if (step == 0 && method == SEQUENCE_LOADLOGOS) {
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_TITLEMENUSELECTION, TITLE_VSMENU);
		method = SEQUENCE_HANDLETITLEMENU;
		step = 1;
	} else if (step == 1 && method == SEQUENCE_PREPARETITLE) {
		step = 2;
		net::End(nullptr);
	}
}

// Each frame, turns the logos into the title's New Game and sets the mission it creates. Without a mission the logos
// just count as shown, which hides the loading mark and leads to the title.
static int s_startOnline, s_startMission, s_startStraight;
extern "C" void HostNetConnect(void);
extern "C" int  HostNetLobby(char * text, int size);
extern "C" int  HostNetFollow(int * mission);
extern "C" int  HostNetGang(void);
extern "C" void HostNetJoinGang(int gang);

// Turns the New Game that is about to begin into the online game (src/JSRF/Menu/NetLobby.cpp): the story finished
// with everything open, character select (mission 97), then this mission of chapter 9. 0 is the Garage, else it is
// the stage the server says has the most players.
extern "C" void HostNetWorld(void);
extern "C" int HostNetWorldGraffiti(void);
extern "C" int HostNetGangCharacter(void);   // host/online.cpp
extern "C" void HostNetRemember(int character);
extern "C" int HostNetRemembered(int * persona, int * character);
extern "C" void HostNetPersonaFirst(int which);
extern "C" int HostNetPersona(void);
extern "C" int HostNetPersonas(int index, int * which, int * gang, int * cash, int * reputation);
extern "C" void HostNetPersonaPick(int which);
extern "C" int HostNetOwnsCharacter(int character);
extern "C" int HostNetHasName(void);
extern "C" int HostNetOnlineAvailable(void);
extern "C" void HostNetCancel(void);
extern "C" int HostNetState(void);
extern "C" int HostNetOneCharacter(void);
extern "C" void HostStartOnline(int mission) {
	s_startOnline = 1;
	s_startMission = mission;
	// JSRF_NET_MISSION, for tests: start in this mission, wherever the others are
	if (const char * test = getenv("JSRF_NET_MISSION")) s_startMission = atoi(test);
}

extern "C" void HostNewGameSave(void);
extern "C" void HostStoryFlag(int list, int index);
extern "C" void HostStoryChapter(int chapter);
extern "C" int HostDiscFileExists(const char * name);   // host/files.cpp

// JSRF_START, else the launcher's Start In, which also works without the launcher
static const char * StartAsked() {
	if (const char * test = getenv("JSRF_START")) return test;
	if (g_options.start == 1) return "title";
	if (g_options.start == 2 && g_options.startList >= 2) return "online";
	if (g_options.start < 2 || g_options.startChapter < 0) return nullptr;
	static char text[32];
	snprintf(text, sizeof text, "%d,%d,%d", g_options.startChapter, g_options.startMission, g_options.character);
	return text;
}

// The chapter flags the story has set on the way into a mission. Without them nobody comes to a fight or a race, and
// the stage around it begins again afterwards.
static const struct { int chapter, mission; short flags[7]; } s_wayIn[] = {
	{ 1, 10, { 2 } }, { 1, 11, { 5 } }, { 1, 12, { 8 } }, { 1, 13, { 10 } },
	{ 1, 21, { 11, 20, 21, 22, 23, 123 } }, { 1, 22, { 11, 20, 21, 22, 33 } }, { 1, 23, { 11, 20, 21, 22, 31 } },
	{ 2, 31, { 10, 12 } }, { 2, 32, { 10, 14, 200 } }, { 2, 41, { 20, 22, 101 } }, { 2, 42, { 10, 16, 200, 20, 22, 23 } },
	{ 2, 43, { 20, 22, 400 } }, { 2, 51, { 30, 32, 150 } }, { 2, 52, { 30, 32 } },
	{ 3, 41, { 400 } }, { 3, 61, { 1, 3 } }, { 3, 71, { 1, 11, 12 } },
	{ 4, 26, { 400 } }, { 4, 51, { 10, 12, 103 } }, { 4, 52, { 10, 12, 101 } }, { 4, 61, { 20, 22, 150, 151, 152, 153 } },
	{ 4, 62, { 20, 23, 24 } }, { 4, 63, { 20, 23, 24 } }, { 4, 71, { 30, 32, 200 } }, { 4, 72, { 30, 33, 34 } }, { 4, 81, { 50, 51 } },
	{ 5, 11, { 1 } }, { 5, 12, { 2 } }, { 5, 13, { 3 } },
	{ 6, 31, { 400 } }, { 6, 61, { 52 } },
	{ 7, 31, { 400 } }, { 7, 51, { 51, 54 } }, { 7, 52, { 51, 54 } },
	{ 8, 12, { 60 } }, { 8, 31, { 400 } }, { 8, 32, { 1, 220 } },
	{ 9, 31, { 400 } },
};

void HostSkipToMission() {
	static const char * value = StartAsked();
	static int step = 0, chapter = 1, mission = 0, character = 6;
	HostLoadMenuSeconds();
	if (net::Session()) { NetFlow(); return; }
	if (s_startOnline && g_lpActMan) {
		CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
		// The online save data has to exist before LoadTags makes the player's graffiti texture from it, or they see
		// their own marks as chapter 1's. The sequence waits in an empty step while the files are busy.
		int method = sequence ? *HostSequenceMethod(sequence) : -1;
		if (s_startOnline == 1 && method == SEQUENCE_LOADTAGS) {
			HostNetWorld();
			s_startOnline = 2;
		}
		if (s_startOnline == 2 && (method == SEQUENCE_LOADTAGS || method == SEQUENCE_NOP)) {
			if (HostNetWorldGraffiti()) s_startOnline = 3;
			*HostSequenceMethod(sequence) = s_startOnline == 3 ? SEQUENCE_WAITLOADTAGS : SEQUENCE_NOP;
		}
		if (sequence && *HostSequenceMethod(sequence) == SEQUENCE_STORYMISSION) {
			if (s_startOnline == 1) HostNetWorld();
			g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHAPTER, 9);
			g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MISSION, 97);
			g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MENUMISSION, s_startMission);
			g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_SPAWNPOS, 0);
			// character select begins on the gang's own character, which every player has
			g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHARID_P1, (unsigned)HostNetGangCharacter());
			// no character select for JSRF_START=online, or with only the gang's own character to choose
			if (s_startStraight || HostNetOneCharacter()) {
				g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MISSION, s_startMission);
				// the character last played there, if this player has it
				int persona = 0, last = -1;
				bool theirs = s_startStraight && HostNetRemembered(&persona, &last) && HostNetOwnsCharacter(last);
				g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHARID_P1, (unsigned)(theirs ? last : HostNetGangCharacter()));
			}
			HostLog("starting the online game in mission %d", s_startMission);
			s_startOnline = 0;
		}
	}
	// JSRF_TEST_GRAFFITI, for tests: Return to Title on the pause screen opens the graffiti menu, as the garage does
	// (CRoboyMenu's globals, CActSequence::LoadFullRoboyMenu)
	static const char * graffiti = getenv("JSRF_TEST_GRAFFITI");
	if (graffiti && g_lpActMan && g_lpActMan->GetGlobal((eGLOBAL)0x199) == SEQUENCE_PREPARETITLE) {
		g_lpActMan->SetGlobal((eGLOBAL)0x199, 20);
		g_lpActMan->SetGlobal((eGLOBAL)0x1A7, 1);
		HostLog("test: leaving for the graffiti menu");
	}
	// JSRF_TEST_ROBOY=page,item: the same for the garage's menu and its stage list
	static const char * roboy = getenv("JSRF_TEST_ROBOY");
	if (roboy && g_lpActMan && g_lpActMan->GetGlobal((eGLOBAL)0x199) == SEQUENCE_PREPARETITLE) {
		g_lpActMan->SetGlobal((eGLOBAL)0x199, 20);
		g_lpActMan->SetGlobal((eGLOBAL)0x1A7, 0);
		g_lpActMan->SetGlobal((eGLOBAL)0x1A9, 1);
		int page = 0, item = 0;
		if (sscanf(roboy, "%d,%d", &page, &item) == 2) {
			g_lpActMan->SetGlobal((eGLOBAL)0x1A3, page);
			g_lpActMan->SetGlobal((eGLOBAL)0x1A4, item);
		}
		HostLog("test: leaving for the garage's menu");
	}
	// JSRF_START=online: straight into the online world with the player, character and gang last used, or the first
	// gang. It stays at the title without a name or an answer from the server.
	if (value && !strcmp(value, "online")) {
		static int stage, joined, remembered;
		CActBase * to = g_lpActMan ? g_lpActMan->GetAction((eACTID)0) : NULL;
		if (!to) return;
		int & at = *HostSequenceMethod(to);
		if (stage == 0 && at == SEQUENCE_LOADLOGOS) {
			if (!HostNetHasName() || !HostNetOnlineAvailable()) {
				HostLog("cannot start online without a name and a server, going to the title");
				value = "title";
				at = SEQUENCE_WAITLOGOS;
				step = 2;
				return;
			}
			int persona = 0, character = 0;
			remembered = HostNetRemembered(&persona, &character);
			if (remembered) HostNetPersonaFirst(persona);
			HostNetConnect();
			at = SEQUENCE_NOP;
			stage = 1;
		} else if (stage == 1) {
			char text[160];
			int mission = 0;
			int lobby = HostNetLobby(text, sizeof text);
			if (lobby == 5 || lobby == 0) {
				HostLog("cannot start online, the server did not answer (%s), going to the title", text);
				HostNetCancel();
				value = "title";
				at = SEQUENCE_WAITLOGOS;
				step = 2;
				return;
			}
			if (lobby == 3 && !remembered) {   // a device just linked: take their player with the most cash
				remembered = 1;
				int best = HostNetPersona(), most = -1, which, gang, cash, reputation;
				for (int i = 0; HostNetPersonas(i, &which, &gang, &cash, &reputation); i++)
					if (gang != 0 && (cash > most || (cash == most && which == HostNetPersona()))) best = which, most = cash;
				if (best != HostNetPersona()) {
					HostLog("starting online as player %d, the one with the most cash", best);
					HostNetPersonaPick(best);
					return;
				}
			}
			if (lobby == 3 && !joined) {
				HostNetJoinGang(HostNetGang() ? HostNetGang() : 1);
				joined = 1;
			}
			if (joined && HostNetFollow(&mission)) {
				HostStartOnline(mission);
				s_startStraight = 1;
				g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_TITLEMENUSELECTION, 0);
				at = SEQUENCE_HANDLETITLEMENU;
				stage = 2;
				HostLog("test: straight into the online world");
			}
		}
		return;
	}
	if (!value || step == 2 || !g_lpActMan) return;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	if (!sequence) return;
	int & method = *HostSequenceMethod(sequence);
	// JSRF_START=step:N, for tests: goes from the logos to step N of the main sequence (SEQUENCE_STEPS below)
	if (!strncmp(value, "step:", 5)) {
		if (method == SEQUENCE_LOADLOGOS) {
			HostNewGameSave();
			if (getenv("JSRF_WORLD")) HostNetWorld();
			method = atoi(value + 5);
			HostLog("test: the main sequence sent to step %d", method);
			step = 2;
		}
		return;
	}
	if (!strcmp(value, "title") || !strcmp(value, "menu") || !strcmp(value, "load")) {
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
		// JSRF_WORLD, for tests: the online game's save data (story finished, everything open) without a server
		if (getenv("JSRF_WORLD")) HostNetWorld();
		// JSRF_FLAG=list,index, for tests: a story flag the mission needs, such as the wave of police of 2,51 (1,150)
		int list, index;
		if (const char * flag = getenv("JSRF_FLAG"); flag && sscanf(flag, "%d,%d", &list, &index) == 2) HostStoryFlag(list, index);
		HostStoryChapter(chapter);
		for (auto & way : s_wayIn)
			if (way.chapter == chapter && way.mission == mission)
				for (int flag : way.flags) if (flag) HostStoryFlag(1, flag);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHAPTER, chapter);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MISSION, mission);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHARID_P1, character);
		// Screens between stages (94 to 99) continue to MENUMISSION, which is 0 on a cold start. Only chapter 1 has a
		// mission 0, so use the chapter's first mission on the disc.
		if (mission >= 94) {
			for (int m = 1; m < 94; m++) {
				char path[64];
				snprintf(path, sizeof path, "D:\\Media\\Mission\\mssn%02d%02d.bin", chapter, m);
				if (HostDiscFileExists(path)) {
					g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MENUMISSION, m);
					break;
				}
			}
		}
		HostLog("starting chapter %d mission %d with character %d", chapter, mission, character);
		step = 2;
	}
}

// JSRF_START=menu goes to the title's menu as if start had been pressed, and load also chooses Load Game. Both go
// through the title, which sets up what its menus draw with. CTitleScreen asks for each once.
static const char * TitleStart() {
	const char * value = getenv("JSRF_START");
	return value && (!strcmp(value, "menu") || !strcmp(value, "load")) ? value : nullptr;
}

extern "C" int HostTitleSkipPress(void) {
	static bool done;
	if (done || !TitleStart()) return 0;
	done = true;
	HostLog("test: at the title's menu");
	return 1;
}

extern "C" int HostTitleChoice(void) {
	static bool done;
	const char * value = TitleStart();
	if (done || !value || strcmp(value, "load")) return -1;
	done = true;
	HostLog("test: Load Game chosen");
	return TITLE_LOADGAME;
}

// JSRF_GLOBALDUMP=tick: writes the game's globals after that tick to globals.txt, to compare two runs
void HostDumpGlobals(unsigned long tick) {
	static const char * at = getenv("JSRF_GLOBALDUMP");
	if (!at || !g_lpActMan || tick != strtoul(at, nullptr, 10)) return;
	if (FILE * file = fopen("globals.txt", "w")) {
		for (int g = 0; g < 461; g++) fprintf(file, "%d %08lX\n", g, g_lpActMan->GetGlobal((eGLOBAL)g));
		fclose(file);
	}
}

void HostWhere(int * chapter, int * mission, int * character) {
	if (!g_lpActMan) return;
	*chapter = (int)g_lpActMan->GetGlobal((eGLOBAL)GLOBAL_CHAPTER);
	*mission = (int)g_lpActMan->GetGlobal((eGLOBAL)GLOBAL_MISSION);
	*character = (int)g_lpActMan->GetGlobal((eGLOBAL)GLOBAL_CHARID_P1);
}

// Whether a story game is running, not the title or its demo. Only then can other players be shown (NetGhost.cpp).
extern "C" int HostInStory(void) {
	CActBase * sequence = g_lpActMan ? g_lpActMan->GetAction((eACTID)0) : nullptr;
	return sequence && *HostSequenceMethod(sequence) >= SEQUENCE_STORYMISSION;
}

// Whether the game is at the title, or on the way to or from it: the steps below the garage's menus, which a story
// game also visits
extern "C" int HostAtTitle(void) {
	CActBase * sequence = g_lpActMan ? g_lpActMan->GetAction((eACTID)0) : nullptr;
	return !sequence || *HostSequenceMethod(sequence) < SEQUENCE_GARAGEMENU;
}

// Main sequence step * 2, plus 1 while playing, or -1. Input logging times presses from it (host/inputlog.cpp).
bool HostPlaying();
int HostFlowState() {
	if (!g_lpActMan) return -1;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	int method = sequence ? *HostSequenceMethod(sequence) : -1;
	return method * 2 + (HostPlaying() ? 1 : 0);
}

// The main sequence's steps (eSEQUENCE, Jet2Decomp/src/JSRF/Event/ActSequence.hpp)
static const char * const SEQUENCE_STEPS[] = {
	"Init", "LoadSprNorm", "WaitSaveLoadErr", "StartBuildCache", "WaitStartupGone", "SwitchOnGlobal0x5", "LoadLogos",
	"StartLogos", "WaitDestructLogos", "FreeLogos", "PrepareTitle", "SetMethodAfterTitle", "WaitEndTitle",
	"SwitchOnGlobal0xd", "PrepareHandleTitleMenuSelection", "PrepareLoadGameMenu", "WaitEndLoadGameMenu",
	"LoadMarks", "WaitLoadMarks", "StartHandleTitleMenuSelection", "LoadFullRoboyMenu", "StartFullRoboyMenu",
	"WaitEndFullRoboyMenu", "ReturnFromFullRoboyMenu", "nop0x18", "nop0x19", "nop0x1a", "nop0x1b",
	"PrepareStoryOrVsMission", "NopStoryOrVsMission", "WaitEndStoryOrVsMission", "ReturnFromStoryOrVsMission",
	"PrepareTutorial", "NopTutorial", "WaitEndTutorial", "ReturnFromTutorial", "PrepareTestRun", "NopTestRun",
	"WaitEndTestRun", "ReturnFromTestRun", "PrepareVsMission", "NopVsMission", "WaitEndVsMission", "ReturnFromVsMission",
	"PrepareGraffitiMenu", "WaitLoadGraffitiMenu", "WaitEndGraffitiMenu", "ReturnFromGraffitiMenu", "NopStinger",
	"PrepareStinger", "WaitEndStinger", "ReturnFromStinger", "PrepareEnding", "WaitLoadEnding", "WaitEndEnding",
	"ReturnFromEnding", "PrepareVsMenu", "WaitLoadVsMenu", "WaitEndVsMenu", "ReturnFromVsMenu", "PrepareEndingSaveMenu",
	"StartEndingSaveMenu", "WaitEndEndingSaveMenu", "ReturnFromEndingSaveMenu"
};

const char * HostStepName(int step) {
	return step >= 0 && step < (int)(sizeof SEQUENCE_STEPS / sizeof *SEQUENCE_STEPS) ? SEQUENCE_STEPS[step] : "?";
}

bool HostPlaying();
// Once a frame: logs each change of sequence step, play state, stage, mission or character
void HostLogWhere() {
	static int lastFlow = -2, lastChapter = -1, lastMission = -1, lastCharacter = -1;
	int flow = HostFlowState();
	int chapter = 0, mission = 0, character = 0;
	HostWhere(&chapter, &mission, &character);
	if (flow == lastFlow && chapter == lastChapter && mission == lastMission && character == lastCharacter) return;
	lastFlow = flow, lastChapter = chapter, lastMission = mission, lastCharacter = character;
	int step = flow < 0 ? -1 : flow / 2;
	const char * name = step >= 0 && step < (int)(sizeof SEQUENCE_STEPS / sizeof *SEQUENCE_STEPS) ? SEQUENCE_STEPS[step] : "?";
	HostLog("where: %s (step %d), %s; chapter %d mission %d character %d", name, step, flow >= 0 && flow % 2 ? "playing" : "no play",
	        chapter, mission, character);
	if (flow >= 0 && flow % 2 && chapter == 9 && HostNetState() == 3) HostNetRemember(character);
}

static bool MenuShowing() {
	static const unsigned menus[] = { 0x128A, 0x12AC, 0x12AF, 0x1DE2, 0x1DEB, 0x1167, 0x1DD8, 0x1DD9 };
	if (!g_lpActMan) return true;
	for (unsigned id : menus)
		if (g_lpActMan->GetAction((eACTID)id)) return true;
	return false;
}

// Whether a player's camera is up (eACTID_PLAYERCAMERA_MIN to _MAX), and so a stage is drawn, even behind a menu
bool HostStageUp() {
	if (!g_lpActMan) return false;
	for (unsigned id = 0x4C; id <= 0x4F; id++)
		if (g_lpActMan->GetAction((eACTID)id)) return true;
	return false;
}

bool HostActionUp(unsigned id) { return g_lpActMan && g_lpActMan->GetAction((eACTID)id); }

// Whether the HUD is up: a player's camera and no menu. Only then does widescreen move the HUD to the window's edges.
// Other 2D stays in the 4:3 area unless it covers the full width.
bool HostPlaying() { return g_lpActMan && !MenuShowing() && HostStageUp(); }

// Holding start for HOLD seconds of game time skips a scene, even one never seen before (CEventPlayer, mission event
// command 0xF9). Scenes ask every frame. All that ask in the frame the hold completes are skipped, and start has to
// be released before the next hold.
double HostGameSeconds();   // host/device.cpp
extern "C" int HostAutoSkip(void);
extern "C" int HostNetState(void);   // host/online.cpp: 3 online
static const double HOLD = 1.0;
static double s_skipAsked = -1, s_holdFrom = -1, s_skipAt = -1, s_letGo = -1, s_fill;
static bool s_waitRelease;

static bool AutoScenes() {
	static const bool play = getenv("JSRF_AUTO") && atoi(getenv("JSRF_AUTO")) == 2;
	return play;
}

extern "C" void HostScreen(const char * format, ...);   // host/script.cpp
extern "C" int HostSkipEvent(int startHeld) {
	HostScreen("scene");
	if (HostAutoSkip() && !AutoScenes()) return 1;
	if (HostNetState() == 3) return 1;   // online there are no scenes, since nobody waits for one
	double now = HostGameSeconds();
	s_skipAsked = now;
	if (now == s_skipAt) return 1;
	if (!startHeld) {
		if (s_holdFrom >= 0) s_letGo = now;
		s_holdFrom = -1;
		s_waitRelease = false;
		return 0;
	}
	if (s_waitRelease) return 0;
	if (s_holdFrom < 0) s_holdFrom = now;
	s_fill = (now - s_holdFrom) / HOLD;
	if (s_fill < 1.0) return 0;
	s_skipAt = now;
	s_holdFrom = -1;
	s_letGo = now;
	s_waitRelease = true;
	return 1;
}

// The prompt's opacity, and in *fill how far round the circle is. It fades for 0.2 s after start is released or the
// scene is skipped.
extern "C" float HostSkipPrompt(float * fill) {
	double now = HostGameSeconds();
	if (s_skipAsked < 0 || now - s_skipAsked > 0.1) return 0.0f;
	if (s_holdFrom >= 0) {
		*fill = (float)(s_fill < 1.0 ? s_fill : 1.0);
		return 1.0f;
	}
	double fade = s_letGo < 0 ? 1.0 : (now - s_letGo) / 0.2;
	*fill = s_letGo == s_skipAt ? 1.0f : (float)s_fill;
	return fade < 1.0 ? (float)(1.0 - fade) : 0.0f;
}

// JSRF_AUTO=1, for tests: event scenes end as they begin and text boxes advance by themselves (hooks in x64/edits.py
// and src/JSRF/Mission/CMission.cpp). JSRF_AUTO=2 only does the text boxes.
extern "C" int HostAutoSkip(void) {
	static const bool on = getenv("JSRF_AUTO") && atoi(getenv("JSRF_AUTO"));
	return on;
}
