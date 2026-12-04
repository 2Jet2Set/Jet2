/* JSRF Decompilation: JSRF/Hud/StageCounters.cpp
CStageCounters, 0x00113040-0x001136E0.
*/

#include "../Mission/MissionMap.hpp"
#include "../Files/Files.hpp"

// Address: 0x00113040
// Status: matching
// Loads the sprites of the stage counters; closes itself when the 0x1167 object is gone.
CStageCounters::CStageCounters(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    if (owner == NULL) {
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    } else {
        this->panelTop_MAYBE = NULL;
        this->panelBottom_MAYBE = NULL;
        this->pageSprite0 = NULL;
        this->pageSprite1 = NULL;
        this->spareSprite1_MAYBE = NULL;
        this->spareSprite2_MAYBE = NULL;
        this->counterIcon = NULL;
        this->introSprite = NULL;
        this->introAnim = NULL;
        this->introFrame = 0.0f;
        this->position.x = g_defaultPosition_MAYBE.x;
        this->position.y = g_defaultPosition_MAYBE.y;
        this->position.z = g_defaultPosition_MAYBE.z;
        this->count1_MAYBE = 0;
        this->count2_MAYBE = 0;
        this->page = owner->GetPageSelection(0);
        this->timer = 0.0f;
        this->panelTop_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 3);
        this->panelBottom_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
        this->pageSprite0 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 5);
        this->pageSprite1 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 7);
        this->counterIcon = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6B);
        this->animation1 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12);
        this->frame1 = 0.0f;
        this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x80);
        if (owner->pauseOptions != NULL) {
            if (g_Language.Get() == eLANGUAGE_JA) {
                new CSpriteChild(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 0, -1, owner->pauseOptions->showPauseIntro + 15, -1, NULL, NULL, NULL, NULL, 0.0f, 0);
            } else {
                new CSpriteChild(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 0, -1, owner->pauseOptions->showPauseIntro + 15, -1, NULL, NULL, NULL, NULL, 0.0f, 0x80000000);
            }
            if (owner->pauseOptions->showPauseIntro == 4 || owner->pauseOptions->showPauseIntro == 0xC) {
                this->introSprite = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0x10);
                this->introAnim = (Motion *)FileGet(eFILETYPE_MISC, 0, 4, 7);
            }
        }
        this->bonusSprite_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x100);
        this->animation2 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2F);
        this->frame2 = 0.0f;
    }
}

// Address: 0x00113280
// Status: matching
CStageCounters::~CStageCounters() {
}

// Address: 0x00113290
// Status: matching
// Wraps the timer at half a second and steps the animations while the 0x1167 object exists.
void CStageCounters::Exec0CoveredPause() {
    this->timer = this->timer + 0.016666668f;
    if (this->timer >= 0.5f) this->timer = 0.0f;
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    if (owner != NULL) {
        if (this->page != owner->GetPageSelection(0)) {
            this->page = owner->GetPageSelection(0);
            this->timer = 0.0f;
        }
        this->frame1 = this->frame1 + 1.0f;
        if (this->frame1 >= (float)this->animation1->frames - 1.0f) this->frame1 = 0.0f;
        this->frame2 = this->frame2 + 1.0f;
        if (this->frame2 >= (float)this->animation2->frames - 1.0f) this->frame2 = 0.0f;
        if (this->introAnim != NULL) {
            this->introFrame = this->introFrame + 1.0f;
            if (this->introFrame >= (float)this->introAnim->frames - 1.0f) this->introFrame = 0.0f;
        }
    }
}

// Address: 0x001133A0
// Status: matching
// Quality: stand-in (the sprite's alpha reached by indexing the sprite as floats at the byte offset 0x58)
// Draws the stage counters, the two tinted sprites for the current page and the texts.
void CStageCounters::DrawListCoveredPause(unsigned pass) {
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    switch (pass) {
    case 0:
    case 8: {
        int alpha = rint(this->timer * 255.0f);
        PushIdentityMatrix();
        SetTranslateTransformedCoord(&this->position.x);
        if (this->background != NULL) this->background->Draw(NULL, 0.0f);
        g_pMGameGLInterface->SetDepthBias(-25.0f);
        if (this->panelTop_MAYBE != NULL) this->panelTop_MAYBE->Draw(NULL, 0.0f);
        if (this->panelBottom_MAYBE != NULL) this->panelBottom_MAYBE->Draw(NULL, 0.0f);
        if (this->counterIcon != NULL) this->counterIcon->Draw(this->animation1, this->frame1);
        if (this->pageSprite0 != NULL) {
            if (!owner->IsItemEnabled(0, 3)) ((Progress *)this->pageSprite0)->SetPartColour(0xFF505050);
            else if (this->page == 0) ((Progress *)this->pageSprite0)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite0->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 3) || this->page == 0) ((Progress *)this->pageSprite0)->SetPartColour(0xFFFFFFFF);
        }
        if (this->pageSprite1 != NULL) {
            if (!owner->IsItemEnabled(0, 4)) ((Progress *)this->pageSprite1)->SetPartColour(0xFF505050);
            else if (this->page == 1) ((Progress *)this->pageSprite1)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite1->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 4) || this->page == 1) ((Progress *)this->pageSprite1)->SetPartColour(0xFFFFFFFF);
        }
        if (this->spareSprite2_MAYBE != NULL) this->spareSprite2_MAYBE->Draw(NULL, 0.0f);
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
        if (owner->toggle == 0 && StageIndex(owner->stageId) != 2 && StageIndex(owner->stageId) != 7) {
            if (this->bonusSprite_MAYBE != NULL) {
                PushMatrix();
                SetTranslateTransformed(6.465473f, -31.199984f, 0.0f);
                this->bonusSprite_MAYBE->Draw(this->animation2, this->frame2);
                PopMatrix();
            }
            drawText(48.0f, 322.0f, 1.1f, -1, 0.6f, 0.6f, g_stagePanelTexts[g_Language.Get()][2]);
        }
        PopMatrix();
        g_pMGameGLInterface->SetDepthBias(0.0f);
        float width = TextStringWidth(0.8f, g_stagePanelTexts[g_Language.Get()][owner->GetPageSelection(0)]);
        drawText(580.0f - width, 410.0f, 1.1f, -1, 0.8f, 0.8f, g_stagePanelTexts[g_Language.Get()][owner->GetPageSelection(0)]);
        break;
    }
    case 7:
        this->m_fZ = 1.0f;
        break;
    }
}

// Address: 0x001136E0
// Status: matching
// Symbol: ??_GCStageCounters@@UAEPAXI@Z
// Compiler-generated scalar deleting destructor.

extern char * g_stagePanelTextsJa[3];

extern char * g_stagePanelTextsEn[3];

extern char * g_stagePanelTextsFr[3];

extern char * g_stagePanelTextsGer[3];

extern char * g_stagePanelTextsEsp[3];

extern char ** g_stagePanelTexts[5];

// Address: 0x002219F4
char * g_stagePanelTextsJa[3] = {
	"\203Q\201[\203\200\202\311\202\340\202\307\202\351",
	"\216n\202\337\202\251\202\347\202\342\202\350\202\310\202\250\202\267",
	"\203}\203b\203v\211\361\223]"
};

// Address: 0x00221A00
char * g_stagePanelTextsEn[3] = {
	"RETURN TO GAME",
	"START OVER",
	"ROTATE MAP"
};

// Address: 0x00221A0C
char * g_stagePanelTextsFr[3] = {
	"RETURN TO GAME(Fr)",
	"START OVER(Fr)",
	"ROTATE MAP(Fr)"
};

// Address: 0x00221A18
char * g_stagePanelTextsGer[3] = {
	"RETURN TO GAME(Ger)",
	"START OVER(Ger)",
	"ROTATE MAP(Ger)"
};

// Address: 0x00221A24
char * g_stagePanelTextsEsp[3] = {
	"RETURN TO GAME(Esp)",
	"START OVER(Esp)",
	"ROTATE MAP(Esp)"
};

extern char * g_stagePanelTextsJa[3];
extern char * g_stagePanelTextsEn[3];
extern char * g_stagePanelTextsFr[3];
extern char * g_stagePanelTextsGer[3];
extern char * g_stagePanelTextsEsp[3];
// Address: 0x00221A30
char ** g_stagePanelTexts[5] = {
	(char * *)g_stagePanelTextsJa,
	(char * *)g_stagePanelTextsEn,
	(char * *)g_stagePanelTextsFr,
	(char * *)g_stagePanelTextsGer,
	(char * *)g_stagePanelTextsEsp
};
