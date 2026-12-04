/* Window object 0x110EE0-0x1118EF (vtable 0x1D2788).
   The constructor uses handler 0x189D91; the destructor uses 0x189DA8.
   Vtable slot 1 is Exec0Default at 0x1117B0. The next destructor at
   0x1118F0 stores 0x1D27C8; its constructor is emitted later at 0x111DF0. */
#include <string.h>
#include "PauseWindow.hpp"
#include "../Mission/CMissionOverlay.hpp"
#include "../Mission/CMission.hpp"
#include "../Hud/CSpriteChild.hpp"
#include "CMarquee.hpp"
#include "CChoiceBox.hpp"
#include "../Hud/CSummaryGlyphs_MAYBE.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Effect/LightStack.hpp"
#include "../Input/PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"

extern char * g_pressAButtonTexts[5];
extern char * g_readyTexts[5];
BOOL PauseAllSounds(int paused);

// Address: 0x00110EE0
// Status: matching
// Quality: stand-in (the file number is read as the high word of the mission's stage id through a WORD cast)
// Builds the window and its labels, then enables its lighting and background.
// The label's fourth argument is 5.0f (push 0x40A00000): CMarquee's 0x48 is a float.
// The original dereferences the mission output's settings pointer before testing
// it, and leaves the output block uninitialized if no mission fills it.
CPauseWindow::CPauseWindow(CActBase * parent, eACTID id, eACTFLAG flags, int confirmFlags, int extra_MAYBE) :
    CActBase(parent, id, flags) {
    CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY);
    if (manager != NULL) manager->pauseWindowClosed = 0;
    this->confirmFlags = confirmFlags;
    this->extra_MAYBE = extra_MAYBE;
    this->panelTop_MAYBE = NULL;
    this->panelBottom_MAYBE = NULL;
    this->extraSprite_MAYBE = NULL;
    this->introSprite = NULL;
    this->introAnim = NULL;
    this->introFrame = 0.0f;
    MissionStats out;
    FillPauseSummary(&out);
    this->settings = out.pauseOptions;
    this->position.x = g_defaultPosition_MAYBE.x;
    this->position.y = g_defaultPosition_MAYBE.y;
    this->position.z = g_defaultPosition_MAYBE.z;
    this->state = 0;
    this->spare_MAYBE = 0;
    CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
    DWORD stage;
    if (mission != NULL) {
        stage = ((CMission *)mission)->stageId;
        this->file = ((WORD *)&((CMission *)mission)->stageId)[1];
        this->variant = ((CMission *)mission)->stageId & 0xFFFF;
    } else {
        stage = 0;
        this->file = 1;
        this->variant = 0;
    }
    this->panelTop_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 3);
    this->panelBottom_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
    this->counterIcon = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6B);
    this->counterAnim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12);
    this->counterFrame = 0.0f;
    this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x80);
    this->childId = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
    new CMissionMap(g_lpActMan->GetAction(eACTID_MISSION), this->childId, (eACTFLAG)0x10003, stage);
    if (this->settings->pauseMarquee != NULL) {
        new CMarquee(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 5.0f, 48.0f, 2.0f, this->settings->pauseMarquee);
    }
    if (this->settings != NULL) {
        if (g_Language.Get() == eLANGUAGE_JA) {
            new CSpriteChild(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 0, -1, this->settings->showPauseIntro + 15, -1, NULL, NULL, NULL, NULL, 0.0f, 0);
        } else {
            new CSpriteChild(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 0, -1, this->settings->showPauseIntro + 15, -1, NULL, NULL, NULL, NULL, 0.0f, 0x80000000);
        }
        if (this->settings->showPauseIntro == 4 || this->settings->showPauseIntro == 12) {
            this->introSprite = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0x10);
            this->introAnim = (Motion *)FileGet(eFILETYPE_MISC, 0, 4, 7);
        }
    }
    DWORD number = StageIndex(stage);
    new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, number + 15, NULL, 0x80000000, -1);
    g_lpActMan->SetFallbackBgColor(0x469696, TRUE);
    LightSettings light;
    memset(&light, 0, sizeof(light));
    light.lightDirection1.x = 0.0f;
    light.lightDirection1.y = 0.0f;
    light.lightDirection1.z = 1.0f;
    light.fogEnable = FALSE;
    light.lightColour = 0xFFFFFF;
    light.ambient = 0;
    g_lightStack.SetBasePart(&light);
    g_lightStack.SetPart(&light);
    g_lightStack.ApplyPartLights(FALSE);
    PauseAllSounds(1);
}

// Address: 0x00111790
// Status: matching
// CPauseWindow::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x001117B0
// Status: matching
// Waits for input, confirmation and reconnect messages; closes its child on exit.
void CPauseWindow::Exec0Default() {
    switch (this->state) {
    case 0: this->state = 1;
    case 1:
        if (!CheckReconnect()) WaitForAPress();
        break;
    case 2:
        if (this->closed != 0) this->state = this->choice != 0 ? 1 : 4;
        break;
    case 3:
        if (IsMessageBoxAbsent()) this->state = this->previousState;
        break;
    case 4: {
        CMissionMap * child = (CMissionMap *)g_lpActMan->GetAction(this->childId);
        if (child != NULL) child->SetState(2);
        CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY);
        if (manager != NULL) manager->pauseWindowClosed = 1;
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
        break;
    }
    }
    this->counterFrame = this->counterFrame + 1.0f;
    if (this->counterFrame >= (float)this->counterAnim->frames - 1.0f) this->counterFrame = 0.0f;
    if (this->introAnim != NULL) {
        this->introFrame = this->introFrame + 1.0f;
        if (this->introFrame >= (float)this->introAnim->frames - 1.0f) this->introFrame = 0.0f;
    }
}

// Address: 0x001112A0
// Status: matching
CPauseWindow::~CPauseWindow() {
    g_lpActMan->SetFallbackBgColor(0x72B1, FALSE);
    g_lpActMan->setCoveredPauseNextFrame(FALSE);
    PauseAllSounds(0);
}

// Address: 0x00111320
// Status: matching
// Quality: stand-in (the sprite's alpha override is reached by raw offset 0x58)
// Draws the frame and animated sprites in passes 0/8; pass 7 sets its depth.
// The two material outputs are separate DWORDs (an 8-byte array forces an 8-aligned frame) and the
// saved sprite value is a float (kept in a stack slot shared with them, not in esi).
void CPauseWindow::DrawListDefault(unsigned pass) {
    switch (pass) {
    case 0:
    case 8: {
        PushIdentityMatrix();
        SetTranslateTransformedCoord(&this->position.x);
        LightSettings light = *g_lightStack.ptrIntoArray1;
        light.lightDirection1.x = 0.0f;
        light.lightDirection1.y = 0.0f;
        light.lightDirection1.z = 1.0f;
        light.fogEnable = FALSE;
        light.lightColour = 0xFFFFFF;
        light.ambient = 0;
        g_lightStack.PushPart();
        g_lightStack.SetPart(&light);
        g_lightStack.ApplyPartLights(FALSE);
        if (this->background != NULL) {
            DWORD material0;
            DWORD material1;
            g_pMGameGLInterface->GetMaterialPart(((Progress *)this->background)->meshes->parts->texture, 1, &material0);
            g_pMGameGLInterface->GetMaterialPart(((Progress *)this->background)->meshes->parts->texture, 4, &material1);
            this->background->Draw(NULL, 0.0f);
        }
        g_pMGameGLInterface->SetDepthBias(-25.0f);
        if (this->panelTop_MAYBE != NULL) this->panelTop_MAYBE->Draw(NULL, 0.0f);
        if (this->panelBottom_MAYBE != NULL) this->panelBottom_MAYBE->Draw(NULL, 0.0f);
        if (this->counterIcon != NULL) this->counterIcon->Draw(this->counterAnim, this->counterFrame);
        if (this->extraSprite_MAYBE != NULL) this->extraSprite_MAYBE->Draw(NULL, 0.0f);
        if (this->introSprite != NULL) {
            PushMatrix();
            SetTranslateTransformed(9.0f, -19.0f, 0.0f);
            Scale(0.5f, 0.5f, 1.0f);
            float saved = ((float *)this->introSprite)[0x58 / 4];
            ((float *)this->introSprite)[0x58 / 4] = -1.0f;
            this->introSprite->Draw(this->introAnim, this->introFrame);
            ((float *)this->introSprite)[0x58 / 4] = saved;
            PopMatrix();
        }
        g_lightStack.PopPart();
        PopMatrix();
        g_pMGameGLInterface->SetDepthBias(0.0f);
        if (this->state == 1) {
            if (g_Language.Get() == eLANGUAGE_JA) {
                float width = TextStringWidth(0.7f, g_pressAButtonTexts[g_Language.Get()]);
                drawText(580.0f - width, 412.0f, 1.1f, -1, 0.7f, 0.7f, g_pressAButtonTexts[g_Language.Get()]);
            } else {
                float width = TextStringWidth(1.0f, g_pressAButtonTexts[g_Language.Get()]);
                drawText(580.0f - width, 410.0f, 1.1f, -1, 1.0f, 1.0f, g_pressAButtonTexts[g_Language.Get()]);
            }
        }
        break;
    }
    case 7: this->m_fZ = 1.0f; break;
    }
}

// Address: 0x001115C0
// Status: matching
// Quality: stand-in (a word of the mission file is read by index through an int cast; the button masks are cast to BYTE)
// Accepts the active controller, or any controller in a multi-pad mission.
void CPauseWindow::WaitForAPress() {
    if (this->state == 1) {
        CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
        if (mission != NULL) {
            BOOL pressed = FALSE;
            if (((int *)((CMission *)mission)->missionBin)[7] == 0) {
                if ((BYTE)g_activeControllerInput_MAYBE.pressedButtonMask & 4) pressed = TRUE;
                else if ((BYTE)g_activeControllerInput_MAYBE.pressedButtonMask & 1) pressed = TRUE;
            } else if (((BYTE)g_inputs[0].pressedButtonMask & 5) || ((BYTE)g_inputs[1].pressedButtonMask & 5) ||
                       ((BYTE)g_inputs[2].pressedButtonMask & 5) || ((BYTE)g_inputs[3].pressedButtonMask & 5)) pressed = TRUE;
            if (pressed) {
                playSound(eSFXFILE_SYS, 0, NULL);
                if ((this->confirmFlags & 0x80000000) == 0) {
                    this->state = 4;
                    return;
                }
                this->state = 2;
                this->closed = 0;
                new CChoiceBox(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, &this->closed, &this->choice, 0, g_readyTexts[g_Language.Get()], 0);
            }
        }
    }
}

// Address: 0x001116E0
// Status: matching
// Quality: stand-in (the loop over the pads walks a pointer to the connected flag by 0x10 and ends on an address compare)
// Reuses the reconnect check of the yes/no box, saving this window's state.
BOOL CPauseWindow::CheckReconnect() {
    CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
    if (mission != NULL) {
        if (((int *)((CMission *)mission)->missionBin)[7] == 0) {
            if (g_inputs[g_activeController_MAYBE].connected == 0) {
                showReconnectNMessage(g_activeController_MAYBE);
                this->previousState = this->state;
                this->state = 3;
                return TRUE;
            }
        } else {
            UINT n = 0;
            BOOL * connected = &g_inputs[0].connected;
            do {
                if ((int)g_lpActMan->GetGlobal((eGLOBAL)(n + 0x1BC)) > 0 && *connected == 0) {
                    showReconnectNMessage(n);
                    this->previousState = this->state;
                    this->state = 3;
                    return TRUE;
                }
                connected += 0x10;
                n++;
            } while ((int)connected < (int)&g_activeControllerInput_MAYBE.connected);
        }
    }
    return FALSE;
}

// Address: 0x00221940
char * g_pressAButtonTexts[5] = {
	"\202`\203{\203^\203\223\202\305\203Q\201[\203\200\203X\203^\201[\203g\201I",
	"Press the A Button!",
	"Press the A Button!",
	"Press the A Button!",
	"Press the A Button!"
};

// Address: 0x00221954
char * g_readyTexts[5] = {
	"\203Q\201[\203\200\202\360\202\315\202\266\202\337\202\351\202\272",
	"Are you ready?",
	"Are you ready?(Fr)",
	"Are you ready?(Gr)",
	"Are you ready?(Esp)"
};
