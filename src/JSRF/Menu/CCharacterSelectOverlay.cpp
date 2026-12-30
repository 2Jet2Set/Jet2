/* JSRF Decompilation: JSRF/Menu/CCharacterSelectOverlay.cpp
CCharacterSelectOverlay, the choice of a character in a mission.
*/

#include "CCharacterSelectOverlay.hpp"
#include <stdio.h>
#include "../Event/CFadeManager.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"

extern char ** charNames[5];

extern "C" int HostNetState(void);
extern "C" int HostNativeStatClass(int character);
extern "C" int HostStatSource(int profile);
extern "C" int HostNetStatShop(void);
extern "C" int HostNetStatPrice(int profile);
extern "C" int HostNetStatCash(void);
extern "C" int HostNetStatOwned(int character, int profile);
extern "C" int HostNetStatEquipped(int character);
extern "C" void HostNetStatRequest(int character, int profile, int equip);
double HostGameSeconds();
extern "C" char * getenv(const char *);

static const struct {
	char * name;
	const char * skaters;
} profiles[] = {
	{ "Balanced", "Beat / Corn / Zero Beat" },
	{ "Speed", "Gum / Rapid 99" },
	{ "Speed+", "Love Shockers / Immortals" },
	{ "Tough", "Combo / Poison Jam" },
	{ "Tough+", "Gouji" },
	{ "Tough++", "A.KU.MU" },
	{ "Grind", "Garam / Boogie / Doom Riders" },
	{ "Cans--", "Noise Tank / Roboy" },
	{ "Cans-", "Soda / Cube" },
	{ "Cans+", "Clutch / Jazz" },
	{ "Graffiti", "Rhyth / Yoyo / NT-3000" },
	{ "Graffiti+", "Pots" },
};
static const int profileCount = sizeof profiles / sizeof profiles[0];
enum { STAT_BUY, STAT_EQUIPPED, STAT_OWNED, STAT_TOO_EXPENSIVE, STAT_DEFAULT };
static int equipped[24];   // profile + 1, zero until chosen
static int browsing = -1;
static bool localShop;
static int pendingEquip = -1;
static double nextStatRequest;
static int shownStatus;
static int shownPrice;
static char description[128];

static int EquippedStats(int character) {
	int profile = HostNetStatEquipped(character);
	return profile >= 0 ? profile : HostNativeStatClass(character);
}

static void PreviewStats(int chosen, int profile) {
	int price = HostNetStatPrice(profile);
	int status = STAT_BUY;
	if (HostNetStatShop()) {
		if (EquippedStats(chosen) == profile) status = STAT_EQUIPPED;
		else if (profile == HostNativeStatClass(chosen) || HostNetStatOwned(chosen, profile)) status = STAT_OWNED;
		else if (HostNetStatCash() < price) status = STAT_TOO_EXPENSIVE;
	} else if (profile == HostNativeStatClass(chosen)) {
		status = STAT_DEFAULT;
	}
	if (browsing == profile && shownStatus == status && shownPrice == price) return;
	if (browsing != profile) pendingEquip = -1;
	else if (status == STAT_OWNED && shownStatus != STAT_OWNED) nextStatRequest = 0;
	browsing = profile;
	shownStatus = status;
	shownPrice = price;
	const char * skaters = profiles[profile].skaters;
	switch (status) {
	case STAT_EQUIPPED: snprintf(description, sizeof description, "%s stats (Equipped, Select to continue)", skaters); break;
	case STAT_OWNED: snprintf(description, sizeof description, "%s stats (Owned, Select to equip)", skaters); break;
	case STAT_TOO_EXPENSIVE: snprintf(description, sizeof description, "%s stats (Need $$%d)", skaters, price); break;
	case STAT_DEFAULT: snprintf(description, sizeof description, "%s stats (Default, free)", skaters); break;
	default: snprintf(description, sizeof description, "%s stats (%s$$%d)", skaters, HostNetStatShop() ? "Buy " : "", price); break;
	}
}

int StatSource(UINT character) {
	if (character >= 24) return -1;
	int profile = HostNetStatEquipped(character);
	if (localShop && HostNetState() == 0 && equipped[character]) profile = equipped[character] - 1;
	return profile < 0 || profile == HostNativeStatClass(character) ? -1 : HostStatSource(profile);
}

// Address: 0x0011B450
CCharacterSelectOverlay::CCharacterSelectOverlay(CActBase * lpParent, eACTID ActID, eACTFLAG Flags) :
	CActBase(lpParent, ActID, Flags) {
	browsing = pendingEquip = -1;
	nextStatRequest = 0;
	localShop = HostNetState() == 0 && getenv("JSRF_STAT_SHOP");
	this->state = STATE_NEW;
	this->unused_0x48 = 0;
	g_lpActMan->SetGlobal(eGLOBAL_CHARACTERSELECTRESULT, 0);
	this->position = g_spriteOrigins[1][0];
	UINT charId = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	extern BOOL NetCharacterMine(int character);
	extern int NetCharacterStart(void);
	if (charId < 24 && !NetCharacterMine((int)charId)) charId = (UINT)NetCharacterStart();   // online: the gang's starting character
	this->portrait = charId < 24 ? g_charPortraitIds[charId] : (ePLAYERCHARID)0x29;
	this->InitCells();
	this->cursor = 0;
	for (int i = 0; i < 24; i++) {
		if (this->cells[i].id == this->portrait) {
			if (this->cells[i].unlocked != 0) {
				this->cursor = i;
				goto found;
			}
			break;
		}
	}
	this->cursor = 0;
	while (this->cells[this->cursor].unlocked != 1) {
		this->cursor++;
	}
found:
	g_lpActMan->SetGlobal(eGLOBAL_SELECTEDCHARID, this->cursor);
	for (int i = 0; i < 10; i++) {
		this->repeat[i].count = 0;
		this->repeat[i].delay = 15;
	}
	this->repeat[eREPEAT_STICKUP].count = -1;
	this->repeat[eREPEAT_STICKDOWN].count = -1;
	for (int i = 0; i < 24; i++) {
		this->portraits[i] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0xD6 + i);
		if (this->portraits[i] != NULL) {
			SET_MODEL_FLAG(this->portraits[i], eMODELFLAG_LIT, TRUE);
		}
	}
	for (int i = 0; i < 7; i++) {
		this->stats[i] = (CModel *)FileGet(eFILETYPE_MAP, 0, eMAPDATA_MODEL, 0x18 + i);
		if (this->stats[i] != NULL) {
			SET_MODEL_FLAG(this->stats[i], eMODELFLAG_LIT, TRUE);
		}
	}
	this->frame = (CModel *)FileGet(eFILETYPE_MAP, 0, eMAPDATA_MODEL, 0x17);
	if (this->frame != NULL) {
		SET_MODEL_FLAG(this->frame, eMODELFLAG_LIT, TRUE);
	}
	this->values = (float *)FileGet(eFILETYPE_MAP, 0, eMAPDATA_TABLE, 0);
	SetFadeStartColour(0xFF000000);
	SetFadeEndColour(0, 0.083333336f);
}

// Address: 0x0011AC40
// Only the vtable store and the base destructor.
CCharacterSelectOverlay::~CCharacterSelectOverlay() {
}

// Address: 0x0011B660
// CCharacterSelectOverlay::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0011BA00
void CCharacterSelectOverlay::Exec0Default() {
	switch (this->state) {
	case STATE_NEW:
		this->state = STATE_STARTS;
	case STATE_WAITS_FOR_FADE:
		if (IsFadeOver()) {
			this->state = STATE_STARTS;
		}
		break;
	case STATE_STARTS:
		this->state = STATE_READS_INPUT;
		break;
	case STATE_READS_INPUT:
		if (g_inputs[g_activeController].connected == 0) {
			showReconnectNMessage(g_activeController);
			this->state = STATE_PAD_MISSING;
		} else {
			extern BOOL NetCharacterMine(int character);
			if (browsing >= 0) {
				int chosen = g_portraitCharIds[this->cells[this->cursor].id];
				if (!localShop && !HostNetStatShop()) browsing = pendingEquip = -1;
				else {
					if (!localShop) PreviewStats(chosen, browsing);
					HostScreen("stats character=%d profile=%d status=%d", chosen, browsing, shownStatus);
					if (pendingEquip == browsing && EquippedStats(chosen) == browsing) {
						ConfirmCharacter();
						break;
					}
				}
			}
			else HostScreen("character cursor=%d mine=%d", this->cursor, (int)NetCharacterMine(g_portraitCharIds[this->cells[this->cursor].id]));
			this->ReadInput();
		}
		break;
	case STATE_PAD_MISSING:
		if (IsMessageBoxAbsent()) {
			this->state = STATE_READS_INPUT;
		}
		break;
	case STATE_CANCEL_FADES:
		if (IsFadeOver()) {
			g_lpActMan->SetGlobal(eGLOBAL_CHARACTERSELECTRESULT, eCHARACTERSELECTRESULT_CANCELLED);
			this->state = STATE_ENDS;
		}
		break;
	case STATE_ENDS:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x0011B680
// A or START takes the character under the cursor, B or BACK fades out if
// eGLOBAL_CHARACTERSELECTCANCEL allows it. The d-pad and the left stick move the cursor and repeat: the first
// step after 15 frames, each next one a frame sooner, down to 10.
void CCharacterSelectOverlay::ReadInput() {
	if (g_activeControllerInput.pressedButtonMask & ePAD_A) {
		this->ConfirmCharacter();
		return;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_START) {
		this->ConfirmCharacter();
		return;
	}
	if (browsing >= 0 && (g_activeControllerInput.pressedButtonMask & 10)) {
		browsing = pendingEquip = -1;
		return;
	}
	if (g_lpActMan->GetGlobal(eGLOBAL_CHARACTERSELECTCANCEL) == 1) {
		if (g_activeControllerInput.pressedButtonMask & ePAD_B) {
			this->CancelSelect();
			return;
		}
		if (g_activeControllerInput.pressedButtonMask & ePAD_BACK) {
			this->CancelSelect();
			return;
		}
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_UP) {
		this->repeat[eREPEAT_UP].count++;
		if (this->repeat[eREPEAT_UP].count > this->repeat[eREPEAT_UP].delay) {
			int delay = this->repeat[eREPEAT_UP].delay - 1;
			this->repeat[eREPEAT_UP].count = 0;
			this->repeat[eREPEAT_UP].delay = delay;
			if (delay < 10) {
				this->repeat[eREPEAT_UP].delay = 10;
			}
		}
	} else {
		this->repeat[eREPEAT_UP].count = 0;
		this->repeat[eREPEAT_UP].delay = 15;
	}
	if (g_activeControllerInput.lStickY <= -0.5f) {
		if (this->repeat[eREPEAT_STICKUP].count == -1) {
			this->repeat[eREPEAT_STICKUP].count = 0;
		} else {
			this->repeat[eREPEAT_STICKUP].count++;
			if (this->repeat[eREPEAT_STICKUP].count > this->repeat[eREPEAT_STICKUP].delay) {
				int delay = this->repeat[eREPEAT_STICKUP].delay - 1;
				this->repeat[eREPEAT_STICKUP].count = 0;
				this->repeat[eREPEAT_STICKUP].delay = delay;
				if (delay < 10) {
					this->repeat[eREPEAT_STICKUP].delay = 10;
				}
			}
		}
	} else {
		this->repeat[eREPEAT_STICKUP].count = -1;
		this->repeat[eREPEAT_STICKUP].delay = 15;
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_DOWN) {
		this->repeat[eREPEAT_DOWN].count++;
		if (this->repeat[eREPEAT_DOWN].count > this->repeat[eREPEAT_DOWN].delay) {
			int delay = this->repeat[eREPEAT_DOWN].delay - 1;
			this->repeat[eREPEAT_DOWN].count = 0;
			this->repeat[eREPEAT_DOWN].delay = delay;
			if (delay < 10) {
				this->repeat[eREPEAT_DOWN].delay = 10;
			}
		}
	} else {
		this->repeat[eREPEAT_DOWN].count = 0;
		this->repeat[eREPEAT_DOWN].delay = 15;
	}
	if (g_activeControllerInput.lStickY >= 0.5f) {
		if (this->repeat[eREPEAT_STICKDOWN].count == -1) {
			this->repeat[eREPEAT_STICKDOWN].count = 0;
		} else {
			this->repeat[eREPEAT_STICKDOWN].count++;
			if (this->repeat[eREPEAT_STICKDOWN].count > this->repeat[eREPEAT_STICKDOWN].delay) {
				int delay = this->repeat[eREPEAT_STICKDOWN].delay - 1;
				this->repeat[eREPEAT_STICKDOWN].count = 0;
				this->repeat[eREPEAT_STICKDOWN].delay = delay;
				if (delay < 10) {
					this->repeat[eREPEAT_STICKDOWN].delay = 10;
				}
			}
		}
	} else {
		this->repeat[eREPEAT_STICKDOWN].count = -1;
		this->repeat[eREPEAT_STICKDOWN].delay = 15;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_LEFT) {
		this->MoveCursorPrev();
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_LEFT) {
		this->repeat[eREPEAT_LEFT].count++;
		if (this->repeat[eREPEAT_LEFT].count > this->repeat[eREPEAT_LEFT].delay) {
			this->MoveCursorPrev();
			this->repeat[eREPEAT_LEFT].count = 0;
			this->repeat[eREPEAT_LEFT].delay = this->repeat[eREPEAT_LEFT].delay - 1;
			if (this->repeat[eREPEAT_LEFT].delay < 10) {
				this->repeat[eREPEAT_LEFT].delay = 10;
			}
		}
	} else {
		this->repeat[eREPEAT_LEFT].count = 0;
		this->repeat[eREPEAT_LEFT].delay = 15;
	}
	if (g_activeControllerInput.lStickX <= -0.5f) {
		if (this->repeat[eREPEAT_STICKLEFT].count == -1) {
			this->repeat[eREPEAT_STICKLEFT].count = 0;
			this->MoveCursorPrev();
		} else {
			this->repeat[eREPEAT_STICKLEFT].count++;
			if (this->repeat[eREPEAT_STICKLEFT].count > this->repeat[eREPEAT_STICKLEFT].delay) {
				this->MoveCursorPrev();
				this->repeat[eREPEAT_STICKLEFT].count = 0;
				this->repeat[eREPEAT_STICKLEFT].delay = this->repeat[eREPEAT_STICKLEFT].delay - 1;
				if (this->repeat[eREPEAT_STICKLEFT].delay < 10) {
					this->repeat[eREPEAT_STICKLEFT].delay = 10;
				}
			}
		}
	} else {
		this->repeat[eREPEAT_STICKLEFT].count = -1;
		this->repeat[eREPEAT_STICKLEFT].delay = 15;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_RIGHT) {
		this->MoveCursorNext();
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_RIGHT) {
		this->repeat[eREPEAT_RIGHT].count++;
		if (this->repeat[eREPEAT_RIGHT].count > this->repeat[eREPEAT_RIGHT].delay) {
			this->MoveCursorNext();
			this->repeat[eREPEAT_RIGHT].count = 0;
			this->repeat[eREPEAT_RIGHT].delay = this->repeat[eREPEAT_RIGHT].delay - 1;
			if (this->repeat[eREPEAT_RIGHT].delay < 10) {
				this->repeat[eREPEAT_RIGHT].delay = 10;
			}
		}
	} else {
		this->repeat[eREPEAT_RIGHT].count = 0;
		this->repeat[eREPEAT_RIGHT].delay = 15;
	}
	if (g_activeControllerInput.lStickX >= 0.5f) {
		if (this->repeat[eREPEAT_STICKRIGHT].count == -1) {
			this->repeat[eREPEAT_STICKRIGHT].count = 0;
			this->MoveCursorNext();
		} else {
			this->repeat[eREPEAT_STICKRIGHT].count++;
			if (this->repeat[eREPEAT_STICKRIGHT].count > this->repeat[eREPEAT_STICKRIGHT].delay) {
				this->MoveCursorNext();
				this->repeat[eREPEAT_STICKRIGHT].count = 0;
				this->repeat[eREPEAT_STICKRIGHT].delay = this->repeat[eREPEAT_STICKRIGHT].delay - 1;
				if (this->repeat[eREPEAT_STICKRIGHT].delay < 10) {
					this->repeat[eREPEAT_STICKRIGHT].delay = 10;
				}
			}
		}
	} else {
		this->repeat[eREPEAT_STICKRIGHT].count = -1;
		this->repeat[eREPEAT_STICKRIGHT].delay = 15;
	}
}

// Address: 0x0011AC50
// Draws the previous, the current and the next unlocked character: a portrait and the name
// each, and for the current one the seven stat bars with their names.
void CCharacterSelectOverlay::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 8:
		break;
	case 7:
		this->m_fZ = 1.0f;
		return;
	default:
		return;
	}
	if (this->state == 3 || (this->state > 4 && this->state <= 6)) {
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		TranslateCoord(&this->position);
		LightSettings light = *g_lightStack.currentPart;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		if (this->frame != NULL) {
			this->frame->Draw(NULL, 0.0f);
		}
		int chosen = g_portraitCharIds[this->cells[this->cursor].id];
		int barId = this->cells[this->cursor].id;
		for (int side = -1; side <= 1; side++) {
			int id;
			char * label;
			if (browsing >= 0) {
				int profile = (browsing + side + profileCount) % profileCount;
				id = g_charPortraitIds[HostStatSource(profile)];
				label = profiles[profile].name;
				if (!side) barId = id;
			} else {
				int slot = this->cursor;
				if (side) {
					do slot = (slot + side + 24) % 24;
					while (!this->cells[slot].unlocked);
				}
				id = this->cells[slot].id;
				label = charNames[g_Language.Get()][g_portraitCharIds[id]];
			}
			CModel * icon = this->portraits[id];
			if (icon) {
				PushMatrix();
				TranslateNegativeCoord(&icon->meshes->placement.position);
				Translate(32.0f + side * 19.0f, -39.0f, -2.0f);
				if (side) {
					TranslateCoord(&icon->meshes->placement.position);
					Scale(0.6f, 0.6f, 1.0f);
					TranslateNegativeCoord(&icon->meshes->placement.position);
				}
				icon->SetPartColour(0xFF323232);
				icon->Draw(NULL, 0.0f);
				icon->SetPartColour(0xFF94FFDB);
				PopMatrix();
			}
			float size = side ? 0.6f : 0.8f;
			float x = 320.0f + side * 190.0f - TextStringWidth(size, label) * 0.5f;
			drawText(x, 416.0f, 1.1f, 0xFF000064, size, size, label);
		}
		for (int i = 0; i < 7; i++) {
			if (this->stats[i] != NULL) {
				PushMatrix();
				TranslateCoord(&this->stats[i]->meshes->placement.position);
				ScaleX(this->values[barId * 7 + i]);
				TranslateNegativeCoord(&this->stats[i]->meshes->placement.position);
				this->stats[i]->Draw(NULL, 0.0f);
				PopMatrix();
			}
			float offset = (float)i * 16.0f;
			drawText(340.0f, offset + 230.0f, 1.1f, 0xFF000064, 0.53f, 0.53f, statNames[g_Language.Get()][i]);
		}
		if (browsing >= 0) {
			drawText(320.0f - TextStringWidth(0.6f, description) * 0.5f, 444.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, description);
		} else {
			extern void NetCharacterPrice(int character);
			NetCharacterPrice(chosen);
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
	}
}

// Address: 0x0011B240
// Copies the cell table and marks the cells of the unlocked characters.
void CCharacterSelectOverlay::InitCells() {
	memcpy(this->cells, g_charSelectCells, sizeof(this->cells));
	for (int i = 0; i < 24; i++) {
		if (g_SaveData.IsCharacterUnlocked(g_portraitCharIds[this->cells[i].id])) {
			this->cells[i].unlocked = 1;
		}
	}
}

// Address: 0x0011B290
// Confirm: keeps the character under the cursor in global 0xD and closes (state 7).
BOOL NetCharacterTake(int character);
void CCharacterSelectOverlay::ConfirmCharacter() {
	int chosen = g_portraitCharIds[this->cells[this->cursor].id];
	if (!NetCharacterTake(chosen)) return;
	if (g_lpActMan->GetGlobal(eGLOBAL_CHARACTERLOADING) == 0) {
		if (HostNetStatShop()) {
			if (browsing < 0) {
				PreviewStats(chosen, EquippedStats(chosen));
				return;
			}
			if (EquippedStats(chosen) != browsing) {
				double now = HostGameSeconds();
				if (now < nextStatRequest) return;
				if (shownStatus == STAT_TOO_EXPENSIVE) return;
				bool owned = shownStatus == STAT_OWNED;
				nextStatRequest = now + 0.5;
				HostNetStatRequest(chosen, browsing, owned);
				if (owned) pendingEquip = browsing;
				return;
			}
		} else if (localShop) {
			if (browsing < 0) {
				PreviewStats(chosen, equipped[chosen] ? equipped[chosen] - 1 : HostNativeStatClass(chosen));
				return;
			}
			equipped[chosen] = browsing + 1;
		}
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P1, chosen);
		g_lpActMan->SetGlobal(eGLOBAL_CHARACTERSELECTRESULT, eCHARACTERSELECTRESULT_CONFIRMED);
		this->state = STATE_ENDS;
	}
}

// Address: 0x0011B2F0
// Cancel: fades out.
void CCharacterSelectOverlay::CancelSelect() {
	if (g_lpActMan->GetGlobal(eGLOBAL_CHARACTERLOADING) == 0) {
		SetFadeEndColour(0xFF000000, (1.0f / 60.0f));
		this->state = STATE_CANCEL_FADES;
	}
}

// Address: 0x0011B330
// Moves the cursor to the previous unlocked cell.
void CCharacterSelectOverlay::MoveCursorPrev() {
	if (g_lpActMan->GetGlobal(eGLOBAL_CHARACTERLOADING) == 0) {
		if (browsing >= 0) {
			PreviewStats(g_portraitCharIds[this->cells[this->cursor].id], (browsing + profileCount - 1) % profileCount);
			return;
		}
		this->cursor--;
		if (this->cursor < 0) {
			this->cursor = 23;
		}
		while (this->cells[this->cursor].unlocked != 1) {
			this->cursor--;
			if (this->cursor < 0) {
				this->cursor = 23;
			}
		}
		g_lpActMan->SetGlobal(eGLOBAL_SELECTEDCHARID, this->cursor);
	}
}

// Address: 0x0011B3A0
// Moves the cursor to the next unlocked cell.
void CCharacterSelectOverlay::MoveCursorNext() {
	if (g_lpActMan->GetGlobal(eGLOBAL_CHARACTERLOADING) == 0) {
		if (browsing >= 0) {
			PreviewStats(g_portraitCharIds[this->cells[this->cursor].id], (browsing + 1) % profileCount);
			return;
		}
		this->cursor++;
		if (this->cursor >= 24) {
			this->cursor = 0;
		}
		while (this->cells[this->cursor].unlocked != 1) {
			this->cursor++;
			if (this->cursor >= 24) {
				this->cursor = 0;
			}
		}
		g_lpActMan->SetGlobal(eGLOBAL_SELECTEDCHARID, this->cursor);
	}
}

// Address: 0x0011B420
void SetCancelAllowed(int allowed) {
	if (allowed != 0) {
		g_lpActMan->SetGlobal(eGLOBAL_CHARACTERSELECTCANCEL, 1);
		return;
	}
	g_lpActMan->SetGlobal(eGLOBAL_CHARACTERSELECTCANCEL, 0);
}

// Address: 0x00225110
CharSelectCell g_charSelectCells[24] = {
	{ 8, 0, 0, 0, { 3, 1, 0x14, 4 } },
	{ 1, 0, 0, 0, { 0, 2, 0x15, 5 } },
	{ 2, 0, 0, 0, { 1, 3, 0x16, 6 } },
	{ 0, 0, 0, 0, { 2, 0, 0x13, 7 } },
	{ 3, 0, 0, 0, { 7, 5, 0, 8 } },
	{ 5, 0, 0, 0, { 4, 6, 1, 9 } },
	{ 9, 0, 0, 0, { 5, 7, 2, 0xa } },
	{ 4, 0, 0, 0, { 6, 4, 3, 0xb } },
	{ 6, 0, 0, 0, { 0xb, 9, 4, 0xc } },
	{ 7, 0, 0, 0, { 8, 0xa, 5, 0xd } },
	{ 0xa, 0, 0, 0, { 9, 0xb, 6, 0xe } },
	{ 0xb, 0, 0, 0, { 0xa, 8, 7, 0xf } },
	{ 0xc, 0, 0, 0, { 0xf, 0xd, 8, 0x10 } },
	{ 0xd, 0, 0, 0, { 0xc, 0xe, 9, 0x11 } },
	{ 0xe, 0, 0, 0, { 0xd, 0xf, 0xa, 0x12 } },
	{ 0xf, 0, 0, 0, { 0xe, 0xc, 0xb, 0x13 } },
	{ 0x10, 0, 0, 0, { 0x13, 0x11, 0xc, 0x14 } },
	{ 0x11, 0, 0, 0, { 0x10, 0x12, 0xd, 0x15 } },
	{ 0x12, 0, 0, 0, { 0x11, 0x13, 0xe, 0x16 } },
	{ 0x14, 0, 0, 0, { 0x12, 0x10, 0xf, 3 } },
	{ 0x15, 0, 0, 0, { 0x16, 0x15, 0x10, 0 } },
	{ 0x13, 0, 0, 0, { 0x14, 0x16, 0x11, 1 } },
	{ 0x16, 0, 0, 0, { 0x15, 0x14, 0x12, 2 } },
	{ 0x17, 0, 0, 0, { 0x16, 0x14, 0x13, 3 } }
};

// Address: 0x00225410
char * g_statNamesJapanese[7] = {
	"\203X\203^\203~\203i",
	"\202f\203X\203^\203~\203i",
	"\203X\203v\203\214\201[",
	"\203O\203\211\203t\203B\203e\203B",
	"\203J\203\\\203N",
	"\203R\201[\203i\201[",
	"\203O\203\211\203C\203\223\203h"
};

// Address: 0x0022542C
char * g_statNamesEnglish[7] = {
	"STAMINA",
	"G-STAMINA",
	"SPRAY",
	"GRAFFITI",
	"ACCELERATION",
	"CORNERING",
	"GRIND"
};

// Address: 0x00225448
char * g_statNamesGerman[7] = {
	"STAMINA",
	"G-STAMINA",
	"SPRAY",
	"GRAFFITI",
	"ACCELERATION",
	"CORNERING",
	"GRIND"
};

// Address: 0x00225464
char * g_statNamesFrench[7] = {
	"STAMINA",
	"G-STAMINA",
	"SPRAY",
	"GRAFFITI",
	"ACCELERATION",
	"CORNERING",
	"GRIND"
};

// Address: 0x00225480
char * g_statNamesSpanish[7] = {
	"STAMINA",
	"G-STAMINA",
	"SPRAY",
	"GRAFFITI",
	"ACCELERATION",
	"CORNERING",
	"GRIND"
};

// Address: 0x0022549C
char ** statNames[5] = {
	g_statNamesJapanese,
	g_statNamesEnglish,
	g_statNamesFrench,
	g_statNamesGerman,
	g_statNamesSpanish
};
