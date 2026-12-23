/* HUD and menus of the online gang war (rules in host/netwire.h, graffiti in Graffiti/NetGraffiti.cpp).
- NetGangHud: reputation and cash in the corner, each gang's share of the world and the stage under the gauges.
- NetGangMenu: marks unbought graffiti in the Garage's menu and shows the price.
- NetGraffitiBuy, NetCharacterTake: buy with the confirm button. */

#include <stdio.h>
#include "CTextBox.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Event/Action.hpp"
#include "../Graffiti/GraffitiTagEdit.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Files/SaveData.hpp"

enum { GANGS = 3 };
extern "C" int  HostInStory(void);              // host/start.cpp
extern "C" int  HostNetGraffitiId(void);        // host/online.cpp, like the rest
extern "C" int  HostNetGang(void);
extern "C" int  HostNetReputation(int index);
extern "C" int  HostNetCash(void);
extern "C" int  HostNetOwnsCharacter(int character);
extern "C" int  HostNetOwnsTag(int tag);
extern "C" int  HostNetCharacterPrice(int character);
extern "C" int  HostNetCharacterGang(int character);
extern "C" int  HostNetTagPrice(int tag);
extern "C" void HostNetBuy(int kind, int which);   // 0 a character, 1 a graffiti
extern "C" int  HostNetState(void);
extern "C" int  HostNetGangShare(int stage, float share[4]);
extern "C" int  HostGangOfTag(int tag);
extern "C" const char * HostGangName(int gang, int sentence);
extern "C" unsigned HostGangColour(int gang);
float HudDx(int side);   // Hud/HudEdge.hpp
float HudDy(int end);
float TextStringWidth(float scaleFactor, char * text);
int NetGraffitiKey(UINT stageID, UINT tagIndex);
BOOL NetGraffitiLocked(int tag);
BOOL NetDoorsOnTrack();   // Mission/NetDoors.cpp
double HostGameSeconds();   // host/device.cpp

// Below the health gauge (ends at y 60) and the cans (end at 106)
static const float HUD_SCALE = 0.45f, HUD_TOP = 114.0f, HUD_ROW = 15.0f;
static const float HUD_STAGE = 585.0f, HUD_WORLD = 543.0f, HUD_NAME = 507.0f;   // right edges of the columns, STAGE's the gauges'

// Text with a shadow, ending at x
static void TextEndingAt(float x, float y, DWORD colour, char * text) {
	x += HudDx(1) - TextStringWidth(HUD_SCALE, text);
	y += HudDy(-1);
	drawText(x + 1.0f, y + 1.0f, 1.1f, 0xC0000000, HUD_SCALE, HUD_SCALE, text);
	drawText(x, y, 1.1f, colour, HUD_SCALE, HUD_SCALE, text);
}

extern "C" int HostNetInEvent(void);   // host/online.cpp

void NetGangHud() {
	if (HostNetGraffitiId() == 0 || !HostInStory()) return;
	if (g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN) == NULL) return;   // only while playing
	if (g_lpActMan->GetAction((eACTID)0x1167) != NULL) return;
	if (HostNetInEvent()) return;                                            // events have their own HUD
	// In the corner above the health gauge, which starts at y 40
	char line[64];
	int reputation = HostNetReputation(-1), cash = HostNetCash();
	if (reputation >= 0 && cash >= 0) {
		sprintf(line, "$$%d", cash);
		TextEndingAt(HUD_STAGE, 22.0f, 0xFFFFFFFF, line);
		float left = HUD_STAGE - 12.0f - TextStringWidth(HUD_SCALE, line);
		sprintf(line, "Reputation: %d", reputation);
		TextEndingAt(left, 22.0f, 0xFFFFFFFF, line);
	}
	if (NetDoorsOnTrack()) return;                                           // races have their own HUD
	// Take the stage from its tags. Stages without tags, such as the Garage, have no share.
	int stage = -1;
	for (CSysTagManagerChild * tag = g_lpTagManager.getTagList(); tag != NULL && stage < 0; tag = tag->next) {
		int key = tag->excludeFromTagProgress ? -1 : NetGraffitiKey(tag->stageID, tag->tagIndex);
		if (key >= 0) stage = key / 80;
	}
	float world[4], here[4];
	char text[64];
	HostNetGangShare(-1, world);
	BOOL held = stage >= 0 && HostNetGangShare(stage, here);
	int mine = HostNetGang();
	float top = HUD_TOP;
	TextEndingAt(HUD_WORLD, top, 0xFFFFFFFF, "WORLD");
	TextEndingAt(HUD_STAGE, top, 0xFFFFFFFF, "STAGE");
	for (int gang = 1; gang <= GANGS; gang++) {
		float y = top + HUD_ROW * gang;
		DWORD colour = (gang == mine || mine == 0 ? 0xFF000000 : 0xB0000000) | HostGangColour(gang);
		if (gang == mine) TextEndingAt(HUD_NAME, y, colour, ">");   // your own gang. The colours show which gang is which.
		sprintf(text, "%.1f%%", world[gang] * 100.0f);
		TextEndingAt(HUD_WORLD, y, colour, text);
		if (held) sprintf(text, "%.1f%%", here[gang] * 100.0f);
		else strcpy(text, "-");
		TextEndingAt(HUD_STAGE, y, colour, text);
	}
}

// The board of 28 graffiti per size (page DrawCellDigits), in 640x480 pixels: first cell's corner, cell size and
// spacing
static const float CELL_X = 435.0f, CELL_Y = 355.0f, CELL_SIZE = 19.0f, CELL_STEP = 23.0f;

// board: the menu is at the board or further in
void NetGangMenu(CGraffitiMenu * menu, BOOL board) {
	if (HostNetGraffitiId() == 0 || menu->tagType < 0 || menu->tagType >= 5) return;
	char text[64];
	int mine = HostNetGang();
	(void)mine;
	if (!board) return;
	for (int stage = 0; stage < 2; stage++) {
		if (g_texIndexPerStage[stage] != -1) {
			g_texIndexPerStage[stage] = -1;
			g_pMGameGLInterface->setTextureByIndex(stage, -1);
		}
	}
	g_quadBatch->SetScale(1.51f, 0);
	for (int cell = 0; cell < 28; cell++) {
		int tag = menu->tagType * 28 + cell;
		if (!NetGraffitiLocked(tag)) continue;
		float x = CELL_X + CELL_STEP * (cell % 7), y = CELL_Y + CELL_STEP * (cell / 7);
		DWORD colour = 0xD0101010;
		ScreenVertex box[2] = { { x, y, colour, 0.0f, 0.0f, 0.0f }, { x + CELL_SIZE, y + CELL_SIZE, colour, 0.0f, 1.0f, 1.0f } };
		g_quadBatch->DrawQuad(box, 1);
	}
	g_quadBatch->SetScale(5.0f, 0);
	int under = (menu->tagType * 4 + menu->row) * 7 + menu->column, cash = HostNetCash();
	if (menu->row < 0 || menu->row > 3 || menu->column < 0 || menu->column > 6) return;
	if (!NetGraffitiLocked(under)) return;   // already owned
	if (cash >= HostNetTagPrice(under)) sprintf(text, "$$%d: confirm to buy   (you have $$%d)", HostNetTagPrice(under), cash);
	else sprintf(text, "$$%d   (you have $$%d)", HostNetTagPrice(under), cash);
	drawTextEx(48.0f, 400.0f, 1.0f, NetGraffitiLocked(under) ? 0xFFFFE040 : 0xFFFFFFFF, 0.7f, 0.7f, text);
}

// A bar filled by part (0 to 1), used by Tagger's Tag (Mission/NetRace.cpp) for what's left of a player's back
void NetHudBar(float x, float y, float width, float height, float part, DWORD colour) {
	for (int stage = 0; stage < 2; stage++) {
		if (g_texIndexPerStage[stage] != -1) {
			g_texIndexPerStage[stage] = -1;
			g_pMGameGLInterface->setTextureByIndex(stage, -1);
		}
	}
	part = part < 0.0f ? 0.0f : part > 1.0f ? 1.0f : part;
	g_quadBatch->SetScale(1.51f, 0);
	ScreenVertex back[2] = { { x - 1.0f, y - 1.0f, 0xC0000000, 0.0f, 0.0f, 0.0f }, { x + width + 1.0f, y + height + 1.0f, 0xC0000000, 0.0f, 1.0f, 1.0f } };
	g_quadBatch->DrawQuad(back, 1);
	if (part > 0.0f) {
		ScreenVertex bar[2] = { { x, y, colour, 0.0f, 0.0f, 0.0f }, { x + width * part, y + height, colour, 0.0f, 1.0f, 1.0f } };
		g_quadBatch->DrawQuad(bar, 1);
	}
	g_quadBatch->SetScale(5.0f, 0);
}

void NetGraffitiBuy(int tag) {
	if (HostNetGraffitiId() == 0 || HostNetOwnsTag(tag) || HostNetCash() < HostNetTagPrice(tag)) return;
	static double asked;   // one request per press, the answer takes a moment
	if (HostGameSeconds() - asked < 1.0) return;
	asked = HostGameSeconds();
	HostNetBuy(1, tag);
}

// Online character select: TRUE if the player owns the character. Otherwise the confirm button buys it if they can
// pay, and the next press takes it.
BOOL NetCharacterTake(int character) {
	if (HostNetState() != 3 || HostNetOwnsCharacter(character)) return TRUE;
	static double asked;
	if (HostNetCharacterGang(character) != 0) return FALSE;   // other gangs' characters aren't for sale
	if (HostNetCash() >= HostNetCharacterPrice(character) && HostGameSeconds() - asked >= 1.0) {
		asked = HostGameSeconds();
		HostNetBuy(0, character);
	}
	return FALSE;
}

// Where the select starts online if the player doesn't own the usual character: their gang's own. -1 when offline.
extern "C" int HostNetGangCharacter(void);
int NetCharacterStart(void) { return HostNetState() == 3 ? HostNetGangCharacter() : -1; }

BOOL NetCharacterMine(int character) { return HostNetState() != 3 || HostNetOwnsCharacter(character); }

// The price, under the name of the middle character
void NetCharacterPrice(int character) {
	if (HostNetState() != 3 || HostNetCash() < 0) return;
	char text[96];
	int cash = HostNetCash(), price = HostNetCharacterPrice(character);
	if (HostNetOwnsCharacter(character)) sprintf(text, "You have $$%d", cash);
	else if (HostNetCharacterGang(character) != 0) sprintf(text, "Only for %s", HostGangName(HostNetCharacterGang(character), 1));
	else if (cash >= price) sprintf(text, "$$%d: confirm to buy   (you have $$%d)", price, cash);
	else sprintf(text, "Locked: $$%d   (you have $$%d)", price, cash);
	drawText(320.0f - TextStringWidth(0.6f, text) * 0.5f, 444.0f, 1.1f, HostNetOwnsCharacter(character) ? 0xFFFFFFFF : 0xFFFFE040, 0.6f, 0.6f, text);
}
