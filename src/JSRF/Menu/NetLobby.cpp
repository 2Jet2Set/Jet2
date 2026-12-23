/* Online, the title menu's fourth entry (drawn and read by CTitleScreen). Asks for a name the first time, connects to
the world's server (host/online.cpp), lets the player pick a character and, for a new one, a gang, then starts the
online game in the stage with the most players, or the Garage. */

#include <stdio.h>
#include <string.h>
#include "../Input/PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Menu/RoboyMenuFull.hpp"
#include "../Hud/CTextBox.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Files/SaveData.hpp"

extern "C" {
int  HostNetOnlineAvailable(void);           // host/online.cpp: whether there is a server
void HostNetConnect(void);
void HostNetCancel(void);
int  HostNetLobby(char * text, int size);    // 0 closed, 2 connecting, 3 connected, 5 failed
int  HostNetState(void);                     // same as HostNetLobby, without polling
int  HostNetFollow(int * mission);           // once connected: the mission to begin in, only once
int  HostNetHasName(void);
void HostNetNameEntry(int open);             // typing the name
int  HostNetNameText(char * text, int size);
int  HostNetNameDone(void);
int  HostNetNameKey(void);                  // key pressed while typing the name: 1 Enter, 2 Esc
int  HostNetGang(void);                      // the player's gang, 0 when none
void HostNetJoinGang(int gang);
int  HostNetPersona(void);                   // the player's characters (host/netwire.h's PERSONAS)
int  HostNetPersonas(int index, int * which, int * gang, int * cash, int * reputation);
void HostNetPersonaPick(int which);
int  HostNetGangShare(int stage, float share[4]);
const char * HostGangName(int gang, int sentence);
unsigned HostGangColour(int gang);
void HostCrossMenu(void);                    // host/input.cpp: arrows and WASD act as the D-pad
void HostStartOnline(int mission);           // host/start.cpp
void HostNetWorld(void);
int  HostNetWorldGraffiti(void);
unsigned long HostFrameNumber(void);
void HostScreen(const char * format, ...);   // host/script.cpp: tells test scripts what is shown
}

static BOOL s_open;

enum { GANGS = 3 };
static BOOL s_joined;     // the gang is picked, the game can begin
static int  s_cursor;     // the gang under the cursor, 0 before it is asked
static int  s_direction;  // held: -1 up, 1 down
// The player's characters (host/netwire.h's PERSONAS), each with its gang, cash and reputation. A player who has any
// picks one, or a new one if there is room. Picking a different one reconnects.
enum { PERSONAS = 3 };
static BOOL s_chosen;     // the character is picked
static int  s_want = -1;  // the character to reconnect as, -1 for none
static int  s_row;        // the row under the cursor
struct LobbyCharacter { int which, gang, cash, reputation; };
static int Characters(LobbyCharacter list[PERSONAS]) {
	int count = 0;
	LobbyCharacter one;
	for (int i = 0; count < PERSONAS && HostNetPersonas(i, &one.which, &one.gang, &one.cash, &one.reputation); i++)
		if (one.gang != 0) list[count++] = one;
	return count;
}
static BOOL Choosing() {
	if (!s_open || s_chosen || HostNetState() != 3) return FALSE;
	LobbyCharacter list[PERSONAS];
	if (s_want >= 0 ? HostNetPersona() == s_want : Characters(list) == 0) s_chosen = TRUE;
	return !s_chosen && s_want < 0;
}
// A character's gang is permanent, so only ask when it has none
static BOOL Picking() {
	if (s_open && s_chosen && !s_joined && HostNetState() == 3 && HostNetGang() != 0) s_joined = TRUE;
	return s_open && s_chosen && !s_joined && HostNetState() == 3;
}

BOOL NetLobbyAvailable() { return HostNetOnlineAvailable() != 0; }
BOOL NetLobbyOpen() { return s_open; }
BOOL NetLobbyWaiting() { return FALSE; }

// The online game's save data, the same for everyone: the story over (chapter 9) and everything unlocked, except
// tapes, challenges and tags. The numbers are the flags that Media\Mission's missions set.
//     global   10-17                 the characters' challenges met
//     global   1, 21-28              first visits made
//     special  384-396, 416-428      tutorials open and taken
//     special  450-479, 499-502      stages on the map and their one-time messages
void NetGraffitiReset();
void HostNetWorld(void) {
	static const short global[][2] = { { 1, 1 }, { 10, 17 }, { 21, 28 } };
	static const short special[][2] = { { 384, 396 }, { 416, 428 }, { 450, 479 }, { 499, 502 } };
	g_SaveData.Reset();
	NetGraffitiReset();
	g_SaveData.m_SaveData.m_dwReturnChapterNo = 9;
	for (int c = ePLAYERCHARID_BEAT; c <= ePLAYERCHARID_ZEROBEAT; c++) g_SaveData.UnlockCharacter((ePLAYERCHARID)c);
	for (int r = 0; r < 3; r++)
		for (int f = global[r][0]; f <= global[r][1]; f++) g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_GLOBAL, f, 1);
	for (int r = 0; r < 4; r++)
		for (int f = special[r][0]; f <= special[r][1]; f++) g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_SPECIAL, f, 1);
	for (int e = 0; e < 16; e++) g_SaveData.m_SaveData.m_dwEventsSeen[e] = 0xFFFFFFFF;
	// Unlock every graffiti by collecting its soul, which also removes the souls from the stages
	for (DWORD soul = 0; soul < 0x100; soul++) {
		g_SaveData.SetSoulSpawned(soul);
		g_SaveData.SetSoulCollected(soul);
	}
}

// Makes the player's graffiti texture from their online selection, as a loaded game does (host/start.cpp, in place of
// the title's load for chapter 1). FALSE while the files are busy.
int HostNetWorldGraffiti(void) {
	return !IsReadPending() && FileQueue(eFILETYPE_MARKPRESSORTEX, 1);
}

// The title entry to begin with once connected (0, New Game, which host/start.cpp makes the online game), or -1
int NetLobbyStart() {
	int mission = 0;
	if (!s_open || !s_joined || !HostNetFollow(&mission)) return -1;
	HostStartOnline(mission);
	s_open = FALSE;
	return 0;
}

// Online was chosen: ask for a name if there is none, else connect
void NetLobbyShow() {
	s_open = TRUE;
	s_joined = FALSE;
	s_chosen = FALSE;
	s_want = -1;
	s_row = 0;
	s_cursor = 0;
	playSound(eSFXFILE_SYS, 0, NULL);
	if (HostNetHasName()) HostNetConnect();
	else HostNetNameEntry(1);
}

// Reads the pad while Online is open, else returns FALSE. Typing the name: A or Enter connects, B or Esc goes back.
// Connecting: X changes the name, B goes back. After a failure: A tries again.
BOOL NetLobbyInput() {
	if (!s_open) return FALSE;
	char text[256];
	int state = HostNetLobby(text, sizeof text);
	const Inputs & in = g_activeControllerInput_MAYBE;
	BOOL back = (in.pressedButtonMask & (8 | 2)) != 0, choose = (in.pressedButtonMask & (4 | 1)) != 0;
	BOOL rename = (in.pressedButtonMask & 0x20) != 0;   // X
	if (HostNetNameText(text, sizeof text)) {
		HostScreen("online:name");
		int key = HostNetNameKey();   // the keyboard types the name, so Enter and Esc come from here
		if (key == 1) choose = TRUE;
		if (key == 2) back = TRUE;
		if (back) {
			HostNetNameEntry(0);
			if (!HostNetHasName() || state == 0 || state == 5) s_open = FALSE;
			else HostNetConnect();
			playSound(eSFXFILE_SYS, 2, NULL);
		} else if (choose) {
			if (HostNetNameDone()) {
				HostNetCancel();
				HostNetConnect();
				playSound(eSFXFILE_SYS, 0, NULL);
			} else {
				playSound(eSFXFILE_SYS, 2, NULL);
			}
		}
		return TRUE;
	}
	if (Choosing()) {
		HostCrossMenu();
		LobbyCharacter list[PERSONAS];
		int count = Characters(list), rows = count < PERSONAS ? count + 1 : count;
		if (s_row >= rows) s_row = 0;
		HostScreen("online:character row=%d rows=%d", s_row, rows);
		int direction = (in.heldButtonMask & 0x1000) || in.lStickY <= -0.5f ? -1 : (in.heldButtonMask & 0x2000) || in.lStickY >= 0.5f ? 1 : 0;
		if (direction != 0 && direction != s_direction) {
			s_row = (s_row + direction + rows) % rows;
			playSound(eSFXFILE_SYS, 3, NULL);
		}
		s_direction = direction;
		if (choose) {
			int want = 0;
			if (s_row < count) want = list[s_row].which;
			else   // a new one: the first number not in use
				for (BOOL taken = TRUE; taken && want < PERSONAS; want += taken) {
					taken = FALSE;
					for (int i = 0; i < count; i++) taken |= list[i].which == want;
				}
			if (want == HostNetPersona()) s_chosen = TRUE;
			else s_want = want, HostNetPersonaPick(want);
			s_cursor = 0;
			playSound(eSFXFILE_SYS, 0, NULL);
			return TRUE;
		}
	} else if (Picking()) {
		HostCrossMenu();
		if (s_cursor == 0) s_cursor = HostNetGang() != 0 ? HostNetGang() : 1;
		HostScreen("online:gang cursor=%d", s_cursor);
		int direction = (in.heldButtonMask & 0x1000) || in.lStickY <= -0.5f ? -1 : (in.heldButtonMask & 0x2000) || in.lStickY >= 0.5f ? 1 : 0;
		if (direction != 0 && direction != s_direction) {
			s_cursor = (s_cursor - 1 + direction + GANGS) % GANGS + 1;
			playSound(eSFXFILE_SYS, 3, NULL);
		}
		s_direction = direction;
		if (choose) {
			HostNetJoinGang(s_cursor);
			s_joined = TRUE;
			playSound(eSFXFILE_SYS, 0, NULL);
			return TRUE;
		}
	}
	if (!Choosing() && !Picking()) HostScreen("online:wait state=%d", state);
	if (back) {
		HostNetCancel();
		s_open = FALSE;
		playSound(eSFXFILE_SYS, 2, NULL);
	} else if (rename) {
		HostNetCancel();
		HostNetNameEntry(1);
		playSound(eSFXFILE_SYS, 1, NULL);
	} else if (choose && state == 5) {
		HostNetConnect();
		playSound(eSFXFILE_SYS, 0, NULL);
	}
	return TRUE;
}

static void Text(float x, float y, DWORD colour, float scale, const char * text) {
	drawText(x, y, 1.05f, colour, scale, scale, (char *)text);
}

// Drawn by the title in place of its logo and menu while open
extern "C" const char * HostKeyHint(int control);   // host/input.cpp: a control's key, or NULL on a pad
extern "C" const char * HostButtonHint(int control);   // the key, or the pad's name for it

// The button hint line: "A Play    X Change name    B Back" on a pad, the player's keys on a keyboard. a, x and b say
// what each does, NULL for nothing.
static void Hint(const char * a, const char * x, const char * b) {
	static const int control[3] = { 0, 2, 1 };
	const char * does[3] = { a, x, b };
	char line[200];
	line[0] = 0;
	for (int i = 0; i < 3; i++) {
		if (does[i] == NULL) continue;
		sprintf(line + strlen(line), HostKeyHint(control[i]) ? "%s%s  %s" : "%s%s %s", line[0] ? "    " : "", HostButtonHint(control[i]), does[i]);
	}
	Text(70.0f, 312.0f, 0xFFFFFFFF, 0.5f, line);
}

void NetLobbyOverlay() {
	static unsigned long drawn = (unsigned long)-1;
	unsigned long frame = HostFrameNumber();
	if (!s_open || frame == drawn) return;
	drawn = frame;
	// dark box behind the text
	ScreenVertex box[2] = {
		{ 30.0f, 140.0f, 0xB0000000, 0.0f, 0.0f, 0.0f },
		{ 610.0f, 340.0f, 0xB0000000, 0.0f, 1.0f, 1.0f },
	};
	for (int stage = 0; stage < 2; stage++) {
		if (g_texIndexPerStage[stage] != -1) {
			g_texIndexPerStage[stage] = -1;
			g_pMGameGLInterface->setTextureByIndex(stage, -1);
		}
	}
	g_quadBatch->SetScale(1.51f, 0);
	g_quadBatch->DrawQuad(box, 1);
	g_quadBatch->SetScale(5.0f, 0);
	char text[256], name[64];
	int state = HostNetLobby(text, sizeof text);
	Text(70.0f, 160.0f, 0xFFFFFFFF, 0.9f, "Online");
	if (HostNetNameText(name, sizeof name)) {
		Text(70.0f, 210.0f, 0xFFFFFFFF, 0.5f, "YOUR NAME:");
		Text(70.0f, 236.0f, 0xFFFFA000, 0.8f, name);
		sprintf(text, "%s OK    %s Back", HostButtonHint(0), HostButtonHint(1));
		Text(70.0f, 312.0f, 0xFFFFFFFF, 0.5f, HostKeyHint(0) ? "Enter  OK    Esc  Back" : text);
		return;
	}
	if (Choosing()) {
		LobbyCharacter list[PERSONAS];
		int count = Characters(list);
		Text(210.0f, 170.0f, 0xFFFFFFFF, 0.6f, "Your characters");
		for (int row = 0; row <= count && row < PERSONAS + (count == PERSONAS ? 0 : 1); row++) {
			float y = 200.0f + 26.0f * row;
			if (row == count && count == PERSONAS) break;
			DWORD colour = (row == s_row ? 0xFF000000 : 0x70000000) | (row < count ? HostGangColour(list[row].gang) : 0xFFFFFF);
			if (row == s_row) Text(70.0f, y, colour, 0.7f, ">");
			if (row == count) { Text(96.0f, y, colour, 0.7f, "+ New character"); break; }
			Text(96.0f, y, colour, 0.7f, HostGangName(list[row].gang, FALSE));
			sprintf(text, "$$%d   Reputation: %d", list[row].cash, list[row].reputation);
			Text(340.0f, y + 3.0f, colour, 0.55f, text);
		}
		Hint("Play", "Change name", "Back");
		return;
	}
	if (Picking() && s_cursor != 0) {
		float world[4];
		HostNetGangShare(-1, world);
		// strengths of each gang's own skater, whom new players start as (from Media/Player's files)
		static const char * const best[GANGS + 1] = { "",
			"Hardest to tag out. Tough, good uphill, slow to turn.",
			"Best cornering and acceleration. Fragile, easy to tag out.",
			"Most health, best uphill, quick off the line. Wide turns, 20 cans.",
		};
		Text(210.0f, 170.0f, 0xFFFFFFFF, 0.6f, "Join a Gang (permanent)");
		Text(70.0f, 288.0f, 0xFF000000 | HostGangColour(s_cursor), 0.5f, best[s_cursor]);
		for (int gang = 1; gang <= GANGS; gang++) {
			float y = 198.0f + 28.0f * (gang - 1);
			DWORD colour = (gang == s_cursor ? 0xFF000000 : 0x70000000) | HostGangColour(gang);
			if (gang == s_cursor) Text(70.0f, y, colour, 0.8f, ">");
			Text(96.0f, y, colour, 0.8f, HostGangName(gang, FALSE));
			sprintf(text, "%.1f%% of the world", world[gang] * 100.0f);
			Text(340.0f, y + 4.0f, colour, 0.6f, text);
		}
		Hint("Join", "Change name", "Back");
		return;
	}
	Text(70.0f, 214.0f, 0xFFFFFFFF, 0.55f, text);
	Hint(state == 5 ? "Try again" : NULL, "Change name", "Back");
}
