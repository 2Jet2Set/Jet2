/* JSRF Decompilation: JSRF/Hud/SoulCounters.cpp
CMissionMap, CSoulCounters, 0x00112110-0x00113020.
*/

#include "../Mission/MissionMap.hpp"
#include "../Files/Files.hpp"

// Address: 0x00112110
// Status: matching
// Two frames after the first it steps the route; state 2 closes the map.
void CMissionMap::Exec0Default() {
    switch (this->state) {
    case 0:
        this->state = 1;
    case 1:
        StepPath();
        break;
    case 2:
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
        break;
    }
}

// Address: 0x00112150
// Status: matching
// Quality: stand-in (the map objects read at raw byte offsets through float and int casts, beside the MapObject type it also uses)
// Draws the items of the mission: pins projected to the screen, and lines between pairs of points.
void CMissionMap::DrawMapItems() {
    float screen[2];
    float origin[3];
    float v[3];
    D3DVECTOR projected;
    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    if (this->settings != NULL) {
        UINT i = 0;
        if (this->settings->mapObjectCnt > 0) {
            int offset = 0;
            do {
                PushMatrix();
                v[0] = *(float *)((BYTE *)this->settings->mapObjects + offset + 4) * 0.01f;
                v[1] = *(float *)((BYTE *)this->settings->mapObjects + offset + 8) * 0.01f;
                v[2] = *(float *)((BYTE *)this->settings->mapObjects + offset + 12) * 0.01f;
                SetTranslateTransformedCoord(v);
                switch (*(int *)((BYTE *)this->settings->mapObjects + offset)) {
                case 0xC: case 0xD: case 0xE: case 0xF: case 0x10: case 0x11: case 0x12: case 0x13:
                case 0x14: case 0x15: case 0x16: case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B:
                case 0x1C: case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: {
                    TransformVertex(&projected.x, origin);
                    g_pMGameGLInterface->projectHomogeneous(screen, &projected);
                    PushIdentityMatrix();
                    SetTranslateTransformedCoord(&this->offset.x);
                    TranslateX(screen[0] * 0.1f);
                    TranslateY(screen[1] * -0.1f);
                    TranslateZ(1.0f);
                    g_pMGameGLInterface->SetDepthBias(-25.0f);
                    Scale(1.4f, 1.4f, 0.0f);
                    Progress * sprite = this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)];
                    if (sprite != NULL) sprite->Draw(NULL, 0.0f);
                    g_pMGameGLInterface->SetDepthBias(0.0f);
                    PopMatrix();
                    break;
                }
                case 1:
                case 2: {
                    TransformVertex(&projected.x, origin);
                    g_pMGameGLInterface->projectHomogeneous(screen, &projected);
                    PushIdentityMatrix();
                    SetTranslateTransformedCoord(&this->offset.x);
                    TranslateX(screen[0] * 0.1f);
                    TranslateY(screen[1] * -0.1f);
                    g_pMGameGLInterface->SetDepthBias(-25.0f);
                    Progress * sprite = this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)];
                    if (sprite != NULL) sprite->Draw(NULL, 0.0f);
                    g_pMGameGLInterface->SetDepthBias(0.0f);
                    PopMatrix();
                    break;
                }
                case 3: {
                    g_pMGameGLInterface->SetDepthBias(0.0f);
                    MapObject * item = (MapObject *)((BYTE *)this->settings->mapObjects + offset);
                    if (item[1].type == 3) {
                        int angle = this->HeadingBetween(&item->position.x, &item[1].position.x);
                        if (this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)] != NULL) {
                            PushMatrix();
                            RotateY(angle);
                            this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)]->Draw(NULL, 0.0f);
                            PopMatrix();
                        }
                        i++;
                        offset += 0x10;
                    } else if (this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)] != NULL) {
                        PushMatrix();
                        this->sprites[*(int *)((BYTE *)this->settings->mapObjects + offset)]->Draw(NULL, 0.0f);
                        PopMatrix();
                    }
                    break;
                }
                }
                PopMatrix();
                i++;
                offset += 0x10;
            } while (i < this->settings->mapObjectCnt);
        }
    }
}

// Address: 0x00112470
// Status: matching
// Quality: stand-in (the light settings copied through a made-up direction type cast back to LightSettings)
// Draws the stage map in pass 0, 8 and 0x13 with its own camera, light and the markers.
// Pass 7 sets the depth.
void CMissionMap::DrawListDefault(unsigned pass) {
    if (this->state != 2) {
        D3DVECTOR zero = {0.0f, 0.0f, 0.0f};
        D3DRECT rect = {0, 0, 640, 480};
        g_pMGameGLInterface->SetDepthBias(0.0f);
        g_pMGameGLInterface->setViewport(&rect);
        g_pMGameGLInterface->SetProjection(0x3555, 1.0f, 4000.0f);
        g_lpActMan->DrawChildren();
        switch (pass) {
        case 0:
        case 8:
        case 0x13: {
            g_pMGameGLInterface->SetDepthBias(0.0f);
            PushIdentityMatrix();
            SetTranslateTransformedCoord(&this->position.x);
            RotateCoord(this->angles, 0);
            LookAt(&this->target.x, &zero.x, 0);
            LightSettings light = *(LightSettings *)g_playerDirection;
            light.lightDirection1.x = 0.0f;
            light.lightDirection1.y = 0.0f;
            light.lightDirection1.z = 1.0f;
            light.fogEnable = FALSE;
            light.lightColour = 0xFFFFFF;
            light.ambient = 0;
            g_lightStack.PushPart();
            g_lightStack.SetPart(&light);
            g_lightStack.ApplyPartLights(FALSE);
            PushMatrix();
            if (this->map != NULL) SetTranslateTransformedCoord(this->map->meshes[1].nodeMatrix.m);
            this->DrawMapItems();
            this->DrawTagMarkers();
            this->DrawTalkMarkers();
            this->DrawBallMarker();
            this->DrawTargetMarker();
            this->DrawPath();
            PopMatrix();
            g_pMGameGLInterface->SetDepthBias(0.0f);
            if (this->map != NULL) this->map->Draw(NULL, 0.0f);
            g_lightStack.PopPart();
            PopMatrix();
            g_pMGameGLInterface->SetDepthBias(0.0f);
            break;
        }
        case 7:
            this->m_fZ = 5.0f;
            break;
        }
    }
}

// Address: 0x00112680
// Status: matching
// Loads the sprites of the soul counters; closes itself when the 0x1167 object is gone.
CSoulCounters::CSoulCounters(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    if (owner == NULL) {
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    } else {
        this->panelTop_MAYBE = NULL;
        this->panelBottom_MAYBE = NULL;
        this->pageSprite3 = NULL;
        this->pageSprite0 = NULL;
        this->spareSprite1_MAYBE = NULL;
        this->pageSprite2 = NULL;
        this->pageSprite1 = NULL;
        this->spareSprite2_MAYBE = NULL;
        this->extraSprite_MAYBE = NULL;
        this->counterIcon = NULL;
        this->heldSoulsSprite = NULL;
        this->soulCountSprite = NULL;
        this->position.x = g_defaultPosition_MAYBE.x;
        this->position.y = g_defaultPosition_MAYBE.y;
        this->position.z = g_defaultPosition_MAYBE.z;
        this->count1_MAYBE = 0;
        this->count2_MAYBE = 0;
        this->page = owner->GetPageSelection(0);
        this->timer = 0.0f;
        this->panelTop_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 3);
        this->panelBottom_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
        this->counterIcon = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6B);
        this->animation1 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12);
        this->frame1 = 0.0f;
        this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x80);
        this->pageSprite3 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 5);
        this->pageSprite0 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 6);
        this->pageSprite1 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 8);
        this->pageSprite2 = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 9);
        this->heldSoulsSprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9C);
        if (this->heldSoulsSprite != NULL) {
            this->heldSoulsSprite->flags &= ~1;
            this->heldSoulsSprite->flags |= 1;
        }
        this->soulCountSprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9D);
        this->extraLeft_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x101);
        this->extraRight_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x102);
        this->animation2 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x11);
        this->frame2 = 0.0f;
        this->bonusSprite_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x100);
        this->animation3 = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2F);
        this->frame3 = 0.0f;
    }
}

// Address: 0x001128B0
// Status: matching
CSoulCounters::~CSoulCounters() {
}

// Address: 0x001128C0
// Status: matching
// Counts the timer and steps the three animations while the 0x1167 object exists.
void CSoulCounters::Exec0CoveredPause() {
    this->timer = this->timer - 0.016666668f;
    if (this->timer <= 0.0f) this->timer = 1.0f;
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
        this->frame3 = this->frame3 + 1.0f;
        if (this->frame3 >= (float)this->animation3->frames - 1.0f) this->frame3 = 0.0f;
    }
}

// Address: 0x001129E0
// Status: matching
// Quality: stand-in (the light settings copied through a made-up direction type cast back to LightSettings)
// Draws the soul counters, the stage sprites tinted by the page, and the texts.
void CSoulCounters::DrawListCoveredPause(unsigned pass) {
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    switch (pass) {
    case 0:
    case 8: {
        int alpha = rint(this->timer * 255.0f);
        PushIdentityMatrix();
        SetTranslateTransformedCoord(&this->position.x);
        LightSettings light = *(LightSettings *)g_playerDirection;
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
            DWORD material[2];
            g_pMGameGLInterface->GetMaterialPart(((Progress *)this->background)->meshes->parts->texture, 1, &material[1]);
            g_pMGameGLInterface->GetMaterialPart(((Progress *)this->background)->meshes->parts->texture, 4, &material[0]);
            this->background->Draw(NULL, 0.0f);
        }
        g_pMGameGLInterface->SetDepthBias(-25.0f);
        if (this->panelTop_MAYBE != NULL) this->panelTop_MAYBE->Draw(NULL, 0.0f);
        if (this->panelBottom_MAYBE != NULL) this->panelBottom_MAYBE->Draw(NULL, 0.0f);
        if (this->counterIcon != NULL) this->counterIcon->Draw(this->animation1, this->frame1);
        if (this->pageSprite0 != NULL) {
            if (!owner->IsItemEnabled(0, 0)) ((Progress *)this->pageSprite0)->SetPartColour(0xFF505050);
            else if (this->page == 0) ((Progress *)this->pageSprite0)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite0->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 0) || this->page == 0) ((Progress *)this->pageSprite0)->SetPartColour(0xFFFFFFFF);
        }
        if (this->pageSprite1 != NULL) {
            if (!owner->IsItemEnabled(0, 1)) ((Progress *)this->pageSprite1)->SetPartColour(0xFF505050);
            else if (this->page == 1) ((Progress *)this->pageSprite1)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite1->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 1) || this->page == 1) ((Progress *)this->pageSprite1)->SetPartColour(0xFFFFFFFF);
        }
        if (this->pageSprite2 != NULL) {
            if (!owner->IsItemEnabled(0, 2)) ((Progress *)this->pageSprite2)->SetPartColour(0xFF505050);
            else if (this->page == 2) ((Progress *)this->pageSprite2)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite2->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 2) || this->page == 2) ((Progress *)this->pageSprite2)->SetPartColour(0xFFFFFFFF);
        }
        if (this->pageSprite3 != NULL) {
            if (!owner->IsItemEnabled(0, 3)) ((Progress *)this->pageSprite3)->SetPartColour(0xFF505050);
            else if (this->page == 3) ((Progress *)this->pageSprite3)->SetPartColour(alpha | 0xFFFFFF00);
            this->pageSprite3->Draw(NULL, 0.0f);
            if (!owner->IsItemEnabled(0, 3) || this->page == 3) ((Progress *)this->pageSprite3)->SetPartColour(0xFFFFFFFF);
        }
        if (this->extraSprite_MAYBE != NULL) this->extraSprite_MAYBE->Draw(NULL, 0.0f);
        if (this->soulCountSprite != NULL) this->soulCountSprite->Draw(NULL, 0.0f);
        char text[16];
        wsprintf(text, "%d", owner->soulCount);
        drawText(540.0f, 84.0f, 1.1f, -1, 0.8f, 0.8f, text);
        if (owner->toggle == 0) {
            if (this->heldSoulsSprite != NULL) this->heldSoulsSprite->Draw(NULL, 0.0f);
            wsprintf(text, "%d", owner->heldSouls);
            drawText(116.0f, 352.0f, 1.1f, -1, 0.8f, 0.8f, text);
            wsprintf(text, "%d(%d%%)", owner->finishedTags, owner->tagPercent);
            drawText(116.0f, 376.0f, 1.1f, -1, 0.8f, 0.8f, text);
            if (StageIndex(owner->stageId) != 2 && StageIndex(owner->stageId) != 7) {
                if (this->bonusSprite_MAYBE != NULL) {
                    PushMatrix();
                    SetTranslateTransformed(6.465473f, -31.199984f, 0.0f);
                    this->bonusSprite_MAYBE->Draw(this->animation3, this->frame3);
                    PopMatrix();
                }
                drawText(48.0f, 322.0f, 1.1f, -1, 0.6f, 0.6f, g_pausePanelTexts[g_Language.Get()][5]);
            }
        }
        if (owner->hasToggle != 0) {
            if (this->extraLeft_MAYBE != NULL) {
                PushMatrix();
                SetTranslateTransformed(7.732626f, -13.7f, 0.0f);
                this->extraLeft_MAYBE->Draw(this->animation2, this->frame2);
                PopMatrix();
            }
            if (this->extraRight_MAYBE != NULL) {
                PushMatrix();
                SetTranslateTransformed(5.759878f, -13.7f, 0.0f);
                this->extraRight_MAYBE->Draw(this->animation2, this->frame2);
                PopMatrix();
            }
            drawText(48.0f, 150.0f, 1.1f, -1, 0.6f, 0.6f, g_pausePanelTexts[g_Language.Get()][4]);
        }
        g_lightStack.PopPart();
        PopMatrix();
        g_pMGameGLInterface->SetDepthBias(0.0f);
        float width = TextStringWidth(0.8f, g_pausePanelTexts[g_Language.Get()][owner->GetPageSelection(0)]);
        drawText(576.0f - width, 410.0f, 1.1f, -1, 0.8f, 0.8f, g_pausePanelTexts[g_Language.Get()][owner->GetPageSelection(0)]);
        break;
    }
    case 7:
        this->m_fZ = 1.0f;
        break;
    }
}

// Address: 0x00113020
// Status: matching
// Symbol: ??_GCSoulCounters@@UAEPAXI@Z
// Compiler-generated scalar deleting destructor.

// Address: 0x00221968
char * g_pausePanelTextsJa[6] = {
	"\203L\203\203\203\211\203N\203^\201[\203`\203F\203\223\203W",
	"\203Z\201[\203u",
	"\202f\202f\216\350\222\240\202\360\214\251\202\351",
	"\203Q\201[\203\200\202\311\202\340\202\307\202\351",
	"\203}\203b\203v\202\253\202\350\202\251\202\246",
	"\203}\203b\203v\211\361\223]"
};

// Address: 0x00221980
char * g_pausePanelTextsEn[6] = {
	"CHANGE CHARACTERS",
	"SAVE",
	"READ GG-notebook",
	"RETURN TO GAME",
	"CHANGE MAP",
	"ROTATE MAP"
};

// Address: 0x00221998
char * g_pausePanelTextsFr[6] = {
	"CHANGE CHARACTERS(Fr)",
	"SAVE(Fr)",
	"READ GG-notebook(Fr)",
	"RETURN TO GAME(Fr)",
	"CHANGE MAP(Fr)",
	"ROTATE MAP(Fr)"
};

// Address: 0x002219B0
char * g_pausePanelTextsGer[6] = {
	"CHANGE CHARACTERS(Ger)",
	"SAVE(Ger)",
	"READ GG-notebook(Ger)",
	"RETURN TO GAME(Ger)",
	"CHANGE MAP(Ger)",
	"ROTATE MAP(Ger)"
};

// Address: 0x002219C8
char * g_pausePanelTextsEsp[6] = {
	"CHANGE CHARACTERS(Esp)",
	"SAVE(Esp)",
	"READ GG-notebook(Esp)",
	"RETURN TO GAME(Esp)",
	"CHANGE MAP(Esp)",
	"ROTATE MAP(Esp)"
};


extern char * g_pausePanelTextsJa[6];
extern char * g_pausePanelTextsEn[6];
extern char * g_pausePanelTextsFr[6];
extern char * g_pausePanelTextsGer[6];
extern char * g_pausePanelTextsEsp[6];
// Address: 0x002219E0
char ** g_pausePanelTexts[5] = {
	g_pausePanelTextsJa,
	g_pausePanelTextsEn,
	g_pausePanelTextsFr,
	g_pausePanelTextsGer,
	g_pausePanelTextsEsp
};
