/* JSRF Decompilation: JSRF/VersusTagSelectStart.cpp
Object 0x001346F0-0x0013512F: the start of the action CVersusTagSelect (vtable 0x001DE828, action 0x1DE7:
the choice of the tags of the four players of a versus game): its constructor, destructor, scalar
deleting destructor, DrawListDefault and Exec0Default with their helpers. The class spans three
objects (this one, CVersusTagCamera and VersusTagDraw).

The data are the request to reconnect the controller by language and port (0x0022C66C-0x0022C6E3),
which the graffiti menu reads (0x00134490). They are this object's: their strings lie in the image
ahead of the vtable and behind the last constants of the graffiti menu, where only this object's data
can lie: the French text, then the Japanese ones last first (the English ones are another object's,
pooled). Their .data follows the menu's in definition order, where static tables of the reading
function would come out last named first.

Evidence for the edges. The code before (GraffitiMenuPages, members of CGraffitiMenu) has no exception
handler; this object starts with a constructor (the first store of the vtable 0x001DE828, the
handler 0x0018A2A6; its funclet block follows the one of the previous object). The end: the
constructor 0x001346F0 calls the constructor of the camera, 0x00135290, and Exec0Default 0x00134F00
calls 0x00135B40; DrawListDefault 0x00134B30 calls 0x001357A0. Callees are emitted before their
callers in an object (docs/layout.md), so these forward calls put an edge in 0x00134F00-0x00135290,
and CVersusTagCamera (0x00135130-0x0013530E: its destructor, constructor and scalar deleting
destructor) is not split, which leaves 0x00135130.

0x00134D70 is a function of its own, not part of Exec0Default (which tail-calls it).
*/

#include "VersusTagSelectStart.hpp"
#include "Language.hpp"
#include "LightStack.hpp"

// Address: 0x001346F0
// Status: matching
CVersusTagSelect::CVersusTagSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x200);
	this->state = 0;
	new CVersusTagCamera(this, (eACTID)0x1DE6, (eACTFLAG)1);
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.fogEnable = 0;
	part.diffuseVertexData2 = 0xFFFFFF;
	part.diffuseVertexData1 = 0xFFFFFF;
	part.lightDirection1.x = 0.0f;
	part.lightDirection1.y = 0.0f;
	part.lightDirection1.z = 1.0f;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0;
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	this->pulseAlpha_MAYBE = 100;
	this->pulseRed = 100;
	this->pulseGreen = 100;
	this->pulseBlue = 100;
	this->highlightAlpha = 100;
	this->mountedPort = 0;
	this->mountedSlot = 0;
	this->mountedDrive = 0;
	this->pulse = 0.0f;
	this->highlightFading = 0;
	this->pulseRate = 1.0f;
	for (int i = 0; i < 0x46; i++) {
		((DWORD *)this->loaded)[i] = 0;
	}
}

// Address: 0x00134880
// Status: matching
CVersusTagSelect::~CVersusTagSelect() {
}

// Address: 0x00134890
// Status: matching
// Looks for a player whose pad is missing: a player in the game (the global 0x1BC + player is not
// zero, 0x1C0 to 0x1C3 here) needs its bit of XGetDevices. Sets missingPad to the first player
// without one and returns 0, or returns 1.
int CVersusTagSelect::HasAllPads() {
	DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	UINT present[4];
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1C0) != 0) {
		present[0] = devices & 1;
	} else {
		present[0] = 1;
	}
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1C1) != 0) {
		present[1] = devices & 2;
	} else {
		present[1] = 1;
	}
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1C2) != 0) {
		present[2] = devices & 4;
	} else {
		present[2] = 1;
	}
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1C3) != 0) {
		present[3] = devices & 8;
	} else {
		present[3] = 1;
	}
	UINT i = 0;
	do {
		if (present[i] == 0) {
			this->missingPad = i;
			return 0;
		}
		i++;
	} while (i < 4);
	return 1;
}

// Address: 0x00134970
// Status: matching
// Reads the pads again and clears the table of the tags in use; finds the first tag of the table
// that was read (loaded) and starts every player without a pick.
void CVersusTagSelect::ResetPicks() {
	this->devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	for (int j = 0; j < 8; j++) {
		this->usedTags_MAYBE[j] = 0;
	}
	for (int j = 0; j < 0x46; j++) {
		((DWORD *)this->loaded)[j] = 0;
	}
	this->hasLoadedTags_MAYBE = this->ReadHardDiskTags(8);
	int i = 0;
	do {
		if (this->loaded[i]) {
			break;
		}
		if (this->loaded[i + 1]) {
			i += 1;
			break;
		}
		if (this->loaded[i + 2]) {
			i += 2;
			break;
		}
		if (this->loaded[i + 3]) {
			i += 3;
			break;
		}
		if (this->loaded[i + 4]) {
			i += 4;
			break;
		}
		if (this->loaded[i + 5]) {
			i += 5;
			break;
		}
		if (this->loaded[i + 6]) {
			i += 6;
			break;
		}
		if (this->loaded[i + 7]) {
			i += 7;
			break;
		}
		if (this->loaded[i + 8]) {
			i += 8;
			break;
		}
		if (this->loaded[i + 9]) {
			i += 9;
			break;
		}
		i += 10;
	} while (i < 0x118);
	if (i == 0x118) {
		this->hasLoadedTags_MAYBE = 0;
	}
	for (int player = 0; player < 4; player++) {
		for (int j = 0; j < 5; j++) {
			this->tags[player].custom[j] = -1;
			if (this->players[player].colour < 0) {
				this->tags[player].selected[j] = -1;
			} else {
				this->tags[player].selected[j] = player;
			}
		}
	}
}

// Address: 0x00134AB0
// Status: matching
// Reads the colours of the players from the globals 0x1BC to 0x1BF (-1 for a player who is not in
// the game), puts every player in state 0 and runs its step once, then sets up the rest.
void CVersusTagSelect::StartSelection() {
	for (int i = 0; i < 4; i++) {
		DWORD colour = g_lpActMan->GetGlobal((eGLOBAL)(0x1BC + i));
		if (colour >= 0xFF000000) {
			this->players[i].colour = -1;
		} else if (colour == 0) {
			this->players[i].colour = -1;
		} else {
			this->players[i].colour = colour;
		}
	}
	for (int i = 0; i < 4; i++) {
		this->players[i].state = 0;
		this->StepPlayer(i);
	}
	this->MakeQuads();
	this->MakeTagSurfaces();
	this->ResetPicks();
}

// Address: 0x00134B30
// Status: matching
// Slot 3. Draws on the screen of the versus menu (the pass 9 once the menu is in state 3): the
// pages of the four players that are in the game while they pick (states 5, 7 to 9), and in state
// 9 the request to reconnect the pad of the first player whose pad is missing (the text comes in
// Japanese, English and French; there is none in the other languages).
void CVersusTagSelect::DrawListDefault(unsigned phase) {
	CVersusMenu * menu = (CVersusMenu *)g_lpActMan->GetAction((eACTID)0x1DEB);
	if (menu->ShownPage() != 3 || phase != 9) {
		return;
	}
	g_pMGameGLInterface->setClearColour(0);
	g_pMGameGLInterface->clear(-1);
	if (g_pMGameGLInterface->return0() < 0) {
		return;
	}
	if (this->state == 5 || (this->state > 6 && this->state <= 9)) {
		for (int i = 0; i < 4; i++) {
			if (this->players[i].colour >= 0) {
				this->DrawPlayerBar(i);
				this->DrawSizeBars(i);
			}
		}
		this->DrawBackground();
		for (int i = 0; i < 4; i++) {
			if (this->players[i].colour >= 0) {
				this->DrawTags(i);
				this->DrawPlayerRow(i);
			} else {
				this->DrawPlayerBar(i);
			}
		}
	}
	if (this->state == 9) {
		this->DrawTitleFrame();
		switch (g_Language.Get()) {
		case eLANGUAGE_JA:
			switch (this->missingPad) {
			case 0:
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.7f, 0.8f, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202P\202\311\220\332\221\261\202\265$n\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B");
				break;
			case 1:
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.7f, 0.8f, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202Q\202\311\220\332\221\261\202\265$n\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B");
				break;
			case 2:
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.7f, 0.8f, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202R\202\311\220\332\221\261\202\265$n\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B");
				break;
			case 3:
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.7f, 0.8f, "\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202S\202\311\220\332\221\261\202\265$n\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B");
				break;
			}
			break;
		case eLANGUAGE_EN:
			switch (this->missingPad) {
			case 0:
				drawTextEx(170.0f, 194.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "to the controller port 1.");
				break;
			case 1:
				drawTextEx(170.0f, 194.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "to the controller port 2.");
				break;
			case 2:
				drawTextEx(170.0f, 194.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "to the controller port 3.");
				break;
			case 3:
				drawTextEx(170.0f, 194.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "to the controller port 4.");
				break;
			}
			if (this->missingPad >= 0 && this->missingPad <= 3) {
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please reconnect the controller");
			}
			break;
		case eLANGUAGE_FR:
			if (this->missingPad >= 0 && this->missingPad <= 3) {
				drawTextEx(170.0f, 170.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Pour continuer, rebrancher la manette et appuyer sur START.");
			}
			break;
		}
	}
	g_pMGameGLInterface->ReturnZeroAlt();
}

// Address: 0x00134D50
// Status: matching
// CVersusTagSelect::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0022C66C
char * g_reconnectTextJa[4] = {
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202P\202\311\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202Q\202\311\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202R\202\311\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B",
	"\203R\203\223\203g\203\215\201[\203\211\202\360\203|\201[\203g\202S\202\311\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B"
};

// Address: 0x0022C67C
char * g_reconnectTextEn[4] = {
	"to the controller port 1.",
	"to the controller port 2.",
	"to the controller port 3.",
	"to the controller port 4."
};

// Address: 0x0022C68C
char * g_reconnectTextFr[4] = {
	"Pour continuer, rebrancher la manette et appuyer sur START.",
	"Pour continuer, rebrancher la manette et appuyer sur START.",
	"Pour continuer, rebrancher la manette et appuyer sur START.",
	"Pour continuer, rebrancher la manette et appuyer sur START."
};

// Address: 0x0022C69C
char * g_reconnectTextDe[4] = {
	"to the controller port 1.",
	"to the controller port 2.",
	"to the controller port 3.",
	"to the controller port 4."
};

// Address: 0x0022C6AC
char * g_reconnectTextEs[4] = {
	"to the controller port 1.",
	"to the controller port 2.",
	"to the controller port 3.",
	"to the controller port 4."
};

// Address: 0x0022C6BC
char * g_reconnectTextIt[4] = {
	"to the controller port 1.",
	"to the controller port 2.",
	"to the controller port 3.",
	"to the controller port 4."
};

// Address: 0x0022C6CC
char ** reconnectController[6] = {
	g_reconnectTextJa,
	g_reconnectTextEn,
	g_reconnectTextFr,
	g_reconnectTextDe,
	g_reconnectTextEs,
	g_reconnectTextIt
};
