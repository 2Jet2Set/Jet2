/* CTitleScreen: the title screen and its menu, with the port's Online entry, settings and quit prompt */

#include "../Hud/CTextBox.hpp"
#include "CTitleScreen.hpp"
#include "../Files/LoadedFiles.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Event/ActSequence.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Mission/CProgress.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Files/CXboxSaveManager.hpp"
#include "../Files/Files.hpp"
#include "../Input/PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Hud/CTextRenderer.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../Core/CBatchBuffer.hpp"
#include "../Mission/CProgressObject.hpp"
#include "../../MUSASHI/CQuadBatch.hpp"
#include "../Hud/ScreenVertex.hpp"

extern BOOL g_fogEnable;
extern UINT g_activeController;
int IsFadeOver();
void setMusic(int id, UINT fadeFrames);
void setGarageMusic(int id);   // Sound/CTrtADXStreamManagerXbox.cpp
void OpenTitleSettingsShortcut();
void DrawTitleSettingsOverlay();
// The pause screen's settings (Menu/PauseSettings.cpp), also opened with Y here
BOOL PauseSettingsOpen();
void PauseSettingsShow();
BOOL PauseSettingsInput();
void PauseSettingsOverlay();
// Quit to Desktop, on Back (Menu/PauseSettings.cpp)
BOOL QuitOffered();
void AskQuit(CActBase * parent, int * done, int * choice);
void DrawQuitHint(BOOL overTitle);
void DrawQuitBox(int choice);
extern "C" void HostQuit(void);   // host/sdlwindow.cpp
static BOOL s_quitAsked;
static int s_quitClosed, s_quitChoice;
// Online, the fourth entry (Menu/NetLobby.cpp)
extern CQuadBatch * g_quadBatch;
extern int g_texIndexPerStage[4];
extern "C" void HostOnlineSheet(int on);   // host/textures.cpp
float TextStringWidth(float scaleFactor, char * text);
BOOL NetLobbyAvailable();
BOOL NetLobbyOpen();
void NetLobbyShow();
BOOL NetLobbyInput();
BOOL NetLobbyWaiting();
int NetLobbyStart();
extern "C" int HostTitleSkipPress(void);
extern "C" int HostTitleChoice(void);
void NetLobbyOverlay();

// Exec and draw methods by state. State 8 does nothing, 9 is unset.
static void (CTitleScreen::*g_titleStateExecs[])() = {
	&CTitleScreen::WaitOneSecond,
	&CTitleScreen::PlayAnimationForward,
	&CTitleScreen::WaitForPress,
	&CTitleScreen::PulsePressStart,
	&CTitleScreen::RunTitleMenu,
	&CTitleScreen::PlayAnimationBackward,
	&CTitleScreen::PulseUntilPress,
	&CTitleScreen::DeleteDemoWhenReady,
	&CTitleScreen::nop,
	NULL
};

static void (CTitleScreen::*g_titleStateDraws[])() = {
	&CTitleScreen::nop,
	&CTitleScreen::DrawAnimationFrame,
	&CTitleScreen::DrawAnimationFrame,
	&CTitleScreen::DrawPressStartScreen,
	&CTitleScreen::DrawMenuScreen,
	&CTitleScreen::DrawAnimationFrame,
	&CTitleScreen::DrawLogoParts,
	&CTitleScreen::DrawAnimationAtStart,
	&CTitleScreen::nop,
	NULL,
	&CTitleScreen::DrawPressStart,
	&CTitleScreen::DrawMenuItems
};

// LookAt's eye and target, then the depth bias (its last three values are unused)
static D3DVECTOR g_titleEye = { 32.0f, -24.0f, -3900.0f };
static D3DVECTOR g_titleTarget = { 32.0f, -24.0f, 0.0f };
static float g_titleDepthBias[4] = { -5.0f, 0.0f, 0.0f, -50.0f };

// Address: 0x0007D5D0
CTitleScreen::CTitleScreen(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->state = STATE_WAIT_ONE_SECOND;
	this->frameCount = 0;
	this->stateFrames = 0;
	this->pressSeen = 0;
	this->menuCursor = 0;
	this->unused_0x58 = 0;
	this->animFrame = 0;
	this->lastDirection = DIRECTION_NONE;
	this->directionFrames = 0;
	this->menuFrames = 0;
	this->chosen = 0;
	this->padConnected = 0;
	this->saveExists = g_XboxSaveManager.SaveDataExists(NULL);
	TitleFile * file = (TitleFile *)FileGet(eFILETYPE_TITLE, 0, eTITLEDATA_FILE, 0);
	this->models = file->models;
	this->motions = file->motions;
	g_lpProgress->Hide();
}

// Address: 0x0007D680
CTitleScreen::~CTitleScreen() {
	if (this->chosen == 0) {
		FadeOutMusic(0);
	}
}

// Address: 0x0007D6E0
void CTitleScreen::Exec0Default() {
	// a player who joined a game waits for the host at the menu (RunTitleMenu), not at PRESS START
	if (NetLobbyWaiting() && (this->state == 2 || this->state == 3 || this->state == 5 || this->state == 6)) {
		this->state = 4;
		this->stateFrames = 0;
		this->pressSeen = 1;
		this->animFrame = (float)(*this->motions)->frames - 1.0f;
	}
	// JSRF_START=menu or load (host/start.cpp) starts a test at the menu
	if (this->state < 4 && HostTitleSkipPress()) {
		this->state = 4;
		this->stateFrames = 0;
		this->pressSeen = 1;
		this->fadeStep = 1.0f / 60.0f;
		this->models[2]->alphaOverride = 0;
		this->animFrame = (float)(*this->motions)->frames - 1.0f;
	}
	// test scripts wait on these (host/script.cpp). The intro is anything Start skips before or after PRESS START.
	if (this->state == 1 || this->state == 2 || this->state == 5 || this->state == 6) HostScreen("title:intro");
	if (this->state == 3) HostScreen("title:press");
	if (this->state == 4 && !PauseSettingsOpen() && !NetLobbyOpen()) HostScreen("title:menu cursor=%d saves=%d", this->menuCursor, this->saveExists);
	(this->*g_titleStateExecs[this->state])();
	this->frameCount++;
}

// Address: 0x0007DA30
void CTitleScreen::DrawListDefault(unsigned) {
	BOOL fog = g_fogEnable;
	SET_FOG(FALSE);
	this->SetView();
	(this->*g_titleStateDraws[this->state])();
	g_pMGameGLInterface->SetDepthBias(0);
	SET_FOG(fog);
}

// Address: 0x0007D700
void CTitleScreen::WaitOneSecond() {
	if (this->stateFrames++ >= 60) {
		this->state = STATE_PLAY_FORWARD;
		this->stateFrames = 0;
		this->animFrame = 0;
		this->fadeStep = 1.0f / 60.0f;
		this->models[2]->alphaOverride = 0;
	}
}

// Address: 0x0007D730
void CTitleScreen::PlayAnimationForward() {
	float frame = this->animFrame + 1.0f;
	this->animFrame = frame;
	if (!(g_inputs[0].pressedButtonMask & (ePAD_A | ePAD_START)) && !(g_inputs[1].pressedButtonMask & (ePAD_A | ePAD_START)) &&
		!(g_inputs[2].pressedButtonMask & (ePAD_A | ePAD_START)) && !(g_inputs[3].pressedButtonMask & (ePAD_A | ePAD_START))) {
		float last = (float)(*this->motions)->frames - 1.0f;
		if (last <= frame) {
			this->state = STATE_WAIT_FOR_PRESS;
			this->stateFrames = 0;
			this->animFrame = (float)(*this->motions)->frames - 1.0f;
		}
	} else {
		this->state = STATE_PULSE_PRESS_START;
		this->stateFrames = 0;
		this->animFrame = (float)(*this->motions)->frames - 1.0f;
	}
}

// Address: 0x0007D7F0
void CTitleScreen::WaitForPress() {
	if (!(g_inputs[0].pressedButtonMask & ePAD_START) && !(g_inputs[1].pressedButtonMask & ePAD_START) &&
		!(g_inputs[2].pressedButtonMask & ePAD_START) && !(g_inputs[3].pressedButtonMask & ePAD_START)) {
		if (this->stateFrames++ >= 180) {
			this->stateFrames = 0;
			this->state = STATE_PULSE_PRESS_START;
			this->pressSeen = 0;
		}
	} else {
		this->stateFrames = 0;
		this->state = STATE_PULSE_PRESS_START;
		this->pressSeen = 1;
	}
}

// Address: 0x0007DAE0
void CTitleScreen::PulsePressStart() {
	if (!(g_inputs[0].pressedButtonMask & ePAD_START) && !(g_inputs[1].pressedButtonMask & ePAD_START) &&
		!(g_inputs[2].pressedButtonMask & ePAD_START) && !(g_inputs[3].pressedButtonMask & ePAD_START)) {
		if (this->stateFrames++ >= 420) {
			this->state = STATE_PLAY_BACKWARD;
			this->UpdateControllerConnections();
			this->stateFrames = 0;
			this->pressSeen = 1;
			this->animFrame = (float)(*this->motions)->frames - 1.0f;
		}
	} else {
		this->state = STATE_MENU;
		this->stateFrames = 0;
		this->pressSeen = 1;
		playSound(eSFXFILE_SYS, eSYSSOUND_OK, NULL);
	}
	this->models[2]->alphaOverride = this->fadeStep + this->models[2]->alphaOverride;
	if (this->models[2]->alphaOverride > 1.0f) {
		this->models[2]->alphaOverride = 1.0f;
		this->fadeStep = -1.0f / 60.0f;
	}
	if (this->models[2]->alphaOverride < 0.0f) {
		this->models[2]->alphaOverride = 0;
		this->fadeStep = 1.0f / 60.0f;
	}
}

// Address: 0x0007DBD0
// Up (held 0x1000 or the stick) wins over down (0x2000 or the stick). With neither, A or Start chooses the item, and
// 600 idle frames run the animation backward (state 5).
void CTitleScreen::RunTitleMenu() {
	this->menuFrames++;
	if (g_lpActMan->GetAction(eACTID_ROBOYMENUFULL) != NULL) return;
	UINT confirmMask = 5;   // A or Start
	// The settings (Y or Back) take the pad while open. Reset the idle timer, or the title would go back to its demo.
	if (PauseSettingsInput()) {
		this->stateFrames = 0;
		this->lastDirection = 0;
		return;
	}
	// Online begins through New Game (host/start.cpp), when its host chooses Start or for a player who joined.
	// JSRF_START=load makes a test choose Load Game.
	int begin = NetLobbyStart();
	if (begin < 0) begin = HostTitleChoice();
	if (begin >= 0) {
		this->menuCursor = begin;
		this->state = 7;
		g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, 14);
		g_lpActMan->SetGlobal(eGLOBAL_TITLEMENUSELECTION, begin);
		this->lastDirection = 0;
		SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
		playSound(eSFXFILE_SYS, 0, NULL);
		this->chosen = 1;
		setGarageMusic(0x1E);   // the default song, or custom music
		return;
	}
	if (NetLobbyInput() || NetLobbyWaiting()) {
		this->stateFrames = 0;
		this->lastDirection = 0;
		// reopen Online only while waiting for the host, otherwise B has just closed it
		if (!NetLobbyOpen() && NetLobbyWaiting()) NetLobbyShow();
		return;
	}
	if (s_quitAsked) {
		this->stateFrames = 0;
		this->lastDirection = 0;
		if (!s_quitClosed) return;
		s_quitAsked = FALSE;
		if (!s_quitChoice) HostQuit();
		return;
	}
	for (UINT i = 0; i < 4 && QuitOffered(); i++) {
		if (g_inputs[i].pressedButtonMask & 2) {
			g_activeController = i;
			AskQuit(this, &s_quitClosed, &s_quitChoice);
			s_quitAsked = TRUE;
			return;
		}
	}
	for (UINT i = 0; i < 4; i++) {
		if (g_inputs[i].pressedButtonMask & (0x40 | 0x200)) {
			g_activeController = i;
			PauseSettingsShow();
			this->stateFrames = 0;
			this->lastDirection = 0;
			return;
		}
	}
	// no idle timeout while the fourth entry is selected
	if (this->menuCursor == 3) this->stateFrames = 0;
	BOOL up = FALSE;
	BOOL down = FALSE;
	// The original only read the left stick. Also read the d-pad, to reach the fourth entry.
	for (UINT i = 0; i < 4; i++) {
		if (g_inputs[i].pressedButtonMask & 0x1000) {
			up = TRUE;
			break;
		}
		if (g_inputs[i].pressedButtonMask & 0x2000) {
			down = TRUE;
			break;
		}
	}
	if (up || down) {
		// the d-pad already chose
	} else if ((g_inputs[0].heldButtonMask & ePAD_UP) || (g_inputs[1].heldButtonMask & ePAD_UP) ||
		(g_inputs[2].heldButtonMask & ePAD_UP) || (g_inputs[3].heldButtonMask & ePAD_UP)) {
		up = TRUE;
	} else {
		for (UINT i = 0; i < 4; i++) {
			if (g_inputs[i].lStickY <= -0.5f) {
				up = TRUE;
				break;
			}
		}
	}
	if (!up && !down) {
		if ((g_inputs[0].heldButtonMask & ePAD_DOWN) || (g_inputs[1].heldButtonMask & ePAD_DOWN) ||
			(g_inputs[2].heldButtonMask & ePAD_DOWN) || (g_inputs[3].heldButtonMask & ePAD_DOWN)) {
			down = TRUE;
		} else {
			for (UINT i = 0; i < 4; i++) {
				if (g_inputs[i].lStickY >= 0.5f) {
					down = TRUE;
					break;
				}
			}
		}
	}
	if (!up && !down) {
		if ((g_inputs[0].pressedButtonMask & confirmMask) || (g_inputs[1].pressedButtonMask & confirmMask) ||
			(g_inputs[2].pressedButtonMask & confirmMask) || (g_inputs[3].pressedButtonMask & confirmMask)) {
			for (UINT i = 0; i < 4; i++) {
				if (g_inputs[i].pressedButtonMask & confirmMask) {
					g_activeController = i;
					break;
				}
			}
			if (this->menuCursor == 3) {
				NetLobbyShow();
				this->lastDirection = 0;
				return;
			}
			this->state = STATE_DELETE_DEMO;
			g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareHandleTitleMenuSelection);
			g_lpActMan->SetGlobal(eGLOBAL_TITLEMENUSELECTION, this->menuCursor);
			this->lastDirection = DIRECTION_NONE;
			SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
			playSound(eSFXFILE_SYS, eSYSSOUND_OK, NULL);
			this->chosen = 1;
			setGarageMusic(eSONG_G_PARK);
		} else {
			if (this->menuCursor != 3 && this->stateFrames++ >= 600) {
				this->state = STATE_PLAY_BACKWARD;
				this->UpdateControllerConnections();
				this->stateFrames = 0;
				this->animFrame = (float)(*this->motions)->frames - 1.0f;
			}
			this->lastDirection = DIRECTION_NONE;
		}
		return;
	}
	if (down) {
		if (this->lastDirection != DIRECTION_DOWN || ++this->directionFrames > 10) {
			this->menuCursor++;
			if (this->menuCursor >= (NetLobbyAvailable() ? 4 : 3)) {
				this->menuCursor = 0;
			}
			if (this->saveExists == 0 && this->menuCursor == 1) {
				this->menuCursor = 2;
			}
			this->stateFrames = 0;
			this->lastDirection = DIRECTION_DOWN;
			this->directionFrames = 0;
			playSound(eSFXFILE_SYS, eSYSSOUND_CURSOR, NULL);
		}
	} else {
		if (this->lastDirection != DIRECTION_UP || ++this->directionFrames > 10) {
			this->menuCursor--;
			if (this->menuCursor < 0) {
				this->menuCursor = NetLobbyAvailable() ? 3 : 2;
			}
			if (this->saveExists == 0 && this->menuCursor == 1) {
				this->menuCursor = 0;
			}
			this->stateFrames = 0;
			this->lastDirection = DIRECTION_UP;
			this->directionFrames = 0;
			playSound(eSFXFILE_SYS, eSYSSOUND_CURSOR, NULL);
		}
	}
}

// Address: 0x0007DE20
void CTitleScreen::PlayAnimationBackward() {
	this->animFrame -= 1.0f;
	if (!(g_inputs[0].pressedButtonMask & ePAD_ANYBUTTON) && !(g_inputs[1].pressedButtonMask & ePAD_ANYBUTTON) &&
		!(g_inputs[2].pressedButtonMask & ePAD_ANYBUTTON) && !(g_inputs[3].pressedButtonMask & ePAD_ANYBUTTON) &&
		!this->UpdateControllerConnections()) {
		if (this->animFrame <= 0.0f) {
			this->state = STATE_PULSE_UNTIL_PRESS;
			this->stateFrames = 0;
			this->animFrame = 0;
			this->models[1]->alphaOverride = 0;
			this->fadeStep = 1.0f / 60.0f;
		}
	} else {
		this->state = STATE_PULSE_PRESS_START;
		this->stateFrames = 0;
		this->animFrame = (float)(*this->motions)->frames - 1.0f;
		this->models[2]->alphaOverride = 0;
	}
}

// Address: 0x0007DED0
void CTitleScreen::PulseUntilPress() {
	if ((g_inputs[0].pressedButtonMask & ePAD_ANYBUTTON) || (g_inputs[1].pressedButtonMask & ePAD_ANYBUTTON) ||
		(g_inputs[2].pressedButtonMask & ePAD_ANYBUTTON) || (g_inputs[3].pressedButtonMask & ePAD_ANYBUTTON) ||
		this->UpdateControllerConnections()) {
		this->state = STATE_PULSE_PRESS_START;
		this->models[2]->alphaOverride = 0;
		this->stateFrames = 0;
		this->animFrame = (float)(*this->motions)->frames - 1.0f;
	}
	this->models[1]->alphaOverride = this->fadeStep + this->models[1]->alphaOverride;
	if (this->models[1]->alphaOverride > 1.0f) {
		this->models[1]->alphaOverride = 1.0f;
		this->fadeStep = -1.0f / 60.0f;
	}
	if (this->models[1]->alphaOverride < 0.0f) {
		this->models[1]->alphaOverride = 0;
		this->fadeStep = 1.0f / 60.0f;
	}
}

// Address: 0x0007D850
void CTitleScreen::DeleteDemoWhenReady() {
	if (IsFadeOver()) {
		CActBase * demo = g_lpActMan->GetAction(eACTID_PLAYDEMO);
		if (demo != NULL) {
			demo->SetDelete(demo);
			demo->SetDeleteChild(demo->m_lpChild);
		}
		this->state = STATE_DONE;
	}
}

// Address: 0x0007D890
inline void CTitleScreen::DrawAnimationFrame() {
	this->models[3]->Draw(*this->motions, this->animFrame);
}

// Address: 0x0007DFA0
void CTitleScreen::DrawPressStartScreen() {
	this->DrawAnimationFrame();
	this->DrawPressStart();
}

// Address: 0x0007DFD0
void CTitleScreen::DrawMenuScreen() {
	if (g_lpActMan->GetAction(eACTID_ROBOYMENUFULL) != NULL) {
		DrawTitleSettingsOverlay();
		return;
	}
	// The open settings replace the logo and the menu. Otherwise the menu draws their hint.
	if (PauseSettingsOpen()) {
		PauseSettingsOverlay();
		return;
	}
	if (NetLobbyOpen()) {
		NetLobbyOverlay();
		return;
	}
	this->models[3]->Draw(*this->motions, (float)(*this->motions)->frames - 1.0f);
	this->DrawMenuItems();
}

// Address: 0x0007D8B0
void CTitleScreen::DrawLogoParts() {
	this->models[0]->Draw(NULL, 0);
	this->models[1]->Draw(NULL, 0);
}

// Address: 0x0007D8E0
void CTitleScreen::DrawAnimationAtStart() {
	this->models[3]->Draw(NULL, 0);
}

// Address: 0x0007D8F0
inline void CTitleScreen::DrawPressStart() {
	this->models[2]->Draw(NULL, 0);
}

// Address: 0x0007D900
void CTitleScreen::DrawMenuItems() {
	if (s_quitAsked) {   // replaces the entries
		DrawQuitBox(s_quitChoice);
		return;
	}
	for (int i = 0; i < 3; i++) {
		if (i != this->menuCursor) {
			this->models[4 + i]->SetPartColour(0xFF646464);
		} else {
			this->models[4 + i]->SetPartColour(0xFFFFA000);
		}
	}
	this->models[4]->Draw(NULL, 0);
	this->models[5]->Draw(NULL, 0);
	this->models[6]->Draw(NULL, 0);
	// The fourth entry, Online (Menu/NetLobby.cpp), from the fourth panel of the entries' sheet (rows 160 to 200 of
	// 256). It is empty in Sega's sheet and says ONLINE in the HD one.
	// Entries are 25.6 by 4 title units, 10.667 pixels per unit from the picture's centre.
	if (NetLobbyAvailable()) {
		D3DCOLOR colour = this->menuCursor == 3 ? 0xFFFFA000 : 0xFF646464;
		CModel * third = this->models[6];
		int sheet = -1;
		for (UINT i = 0; i < third->matrixCount && sheet < 0; i++)
			if (third->meshes[i].partCount) sheet = third->GetPartTexture(third->meshes[i].parts[0].partTextureIndex);
		if (sheet >= 0) {
			const float left = 320.0f - 12.8f * 32.0f / 3.0f, right = 320.0f + 12.8f * 32.0f / 3.0f;
			const float top = 240.0f + 10.0f * 32.0f / 3.0f, bottom = 240.0f + 14.0f * 32.0f / 3.0f;
			ScreenVertex panel[4] = {
				{ left, top, colour, 0, 0.0f, 0.625f },
				{ right, top, colour, 0, 1.0f, 0.625f },
				{ left, bottom, colour, 0, 0.0f, 0.78125f },
				{ right, bottom, colour, 0, 1.0f, 0.78125f },
			};
			if (g_texIndexPerStage[0] != sheet) {
				g_texIndexPerStage[0] = sheet;
				g_pMGameGLInterface->setTextureByIndex(0, sheet);
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			g_quadBatch->SetDepth(1.51f, 0);
			HostOnlineSheet(1);
			g_quadBatch->DrawQuad(panel, 0);
			HostOnlineSheet(0);
			g_quadBatch->SetDepth(5.0f, 0);
		}
		if (sheet < 0) {
			static char entry[] = "ONLINE";
			drawText(320.0f - TextStringWidth(1.15f, entry) * 0.5f, 353.0f, 1.05f, colour, 1.15f, 1.15f, entry);
		}
	}
	PauseSettingsOverlay();   // the hint, while the settings are closed
	if (QuitOffered()) DrawQuitHint(FALSE);
}

// Address: 0x0007D970
BOOL CTitleScreen::UpdateControllerConnections() {
	BOOL changed = FALSE;
	for (int i = 0; i < 4; i++) {
		UINT bit = 1 << i;
		if (g_inputs[i].connected) {
			if (!(this->padConnected & bit)) {
				changed = TRUE;
			}
			this->padConnected |= bit;
		} else {
			this->padConnected &= ~bit;
		}
	}
	return changed;
}

inline void CTitleScreen::SetView() {
	g_pMGameGLInterface->SetDepthBias(g_titleDepthBias[0]);
	g_pMGameGLInterface->SetProjection(DEG(1), 1.0f, 4000.0f);
	LookAt(&g_titleEye, &g_titleTarget, 0);
}

void CTitleScreen::nop() {
}
