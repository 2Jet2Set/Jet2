#include "Countdown.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Files/Files.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x0010E120
// Mode 0 loads all four countdown sprites and blocks the mission timer. Modes 1 and 2 load one word. Other modes
// leave the sprites unset.
CCountdown::CCountdown(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, int mode, UINT flags) : CActBase(lpParent, ActID, Flags) {
    this->flags = flags;
    this->mode = mode;
    this->unused_0x48 = 0;
    if (mode == MODE_321GO) g_lpActMan->SetGlobal(eGLOBAL_COUNTDOWN, 1);
    this->position.x = g_spriteOrigins[1][0].x;
    this->position.y = g_spriteOrigins[1][0].y;
    this->position.z = g_spriteOrigins[1][0].z;
    this->state = STATE_NEW;
    this->counter = 0;
    for (int i = 0; i < 4; i++) {
        this->alpha[i] = 0.0f;
        this->unused_0x7C[i] = 0;
        this->size[i] = 1.0f;
    }
    this->index = 0;
    switch (this->mode) {
    case MODE_OK:
        this->sprites[0] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x68);
        this->sprites[1] = NULL;
        this->sprites[2] = NULL;
        this->sprites[3] = NULL;
        this->animations[0] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xF);
        this->animations[1] = NULL;
        this->animations[2] = NULL;
        this->animations[3] = NULL;
        break;
    case MODE_GO:
        this->sprites[0] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x67);
        this->sprites[1] = NULL;
        this->sprites[2] = NULL;
        this->sprites[3] = NULL;
        this->animations[0] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xE);
        this->animations[1] = NULL;
        this->animations[2] = NULL;
        this->animations[3] = NULL;
        break;
    case MODE_321GO:
        this->sprites[0] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x63);
        this->sprites[1] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x64);
        this->sprites[2] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x65);
        this->sprites[3] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x66);
        this->animations[0] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xA);
        this->animations[1] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xB);
        this->animations[2] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xC);
        this->animations[3] = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 0xD);
        break;
    }
}

// Address: 0x0010E2C0
CCountdown::~CCountdown() {}

// Address: 0x0010E2D0
// State 0 falls through to the voice test even when a short mode selects state 2. The countdown only steps on the 60
// Hz frames: the counter must reach 240 while the sprites still run, or the mission timer stays blocked. The ticks
// between only move the drawing.
void CCountdown::Exec0Default() {
    TICK_EVERY(this);
    float * part = TickRest(this, 0);
    if (!g_frame) {
        *part += g_step;
        return;
    }
    *part = 0.0f;
    int i;
    switch ((UINT)this->state) {
    case STATE_NEW:
        this->counter = 0;
        for (i = 0; i < 4; i++) {
            this->alpha[i] = 0.0f;
            this->unused_0x7C[i] = 0;
            this->size[i] = 1.0f;
        }
        if (this->mode != MODE_321GO) this->state = STATE_SHOWS;
        else {
            this->state = STATE_WAITS_FOR_VOICE;
            playVoiceLine(1);
        }
    // falls through
    case STATE_WAITS_FOR_VOICE:
        if (GetVoiceLine1State() != eSTREAMSTATE_PLAYS) break;
        this->state = STATE_SHOWS;
        this->counter++;
        switch (this->mode) {
        case MODE_321GO:
            if (this->counter == 240) g_lpActMan->SetGlobal(eGLOBAL_COUNTDOWN, 0);
            this->alpha[this->index] += (1.0f / 60.0f);
            if (this->alpha[this->index] >= 1.0f) this->alpha[this->index] = 1.0f;
            this->size[this->index] -= (1.0f / 60.0f);
            if (this->size[this->index] <= 0.0f) {
                this->index++;
                if (this->index > 3) {
                    this->index = 3;
                    this->state = STATE_FADES_OUT;
                }
            }
            i = 0;
            if (this->index > 0) do {
                this->alpha[i] -= (1.0f / 30.0f);
                if (this->alpha[i] < 0.0f) this->alpha[i] = 0.0f;
                i++;
            } while (i < this->index);
            break;

        case MODE_GO:
        case MODE_OK:
            this->alpha[this->index] += (1.0f / 30.0f);
            if (this->alpha[this->index] >= 1.0f) this->alpha[this->index] = 1.0f;
            this->size[this->index] -= (1.0f / 30.0f);
            if (this->size[this->index] <= 0.0f) {
                this->counter = 0;
                this->state = STATE_PAUSES;
            }
            break;
        }
        break;
    case STATE_SHOWS:
        this->counter++;
        switch (this->mode) {
        case MODE_321GO:
            if (this->counter == 240) g_lpActMan->SetGlobal(eGLOBAL_COUNTDOWN, 0);
            this->alpha[this->index] += (1.0f / 60.0f);
            if (this->alpha[this->index] >= 1.0f) this->alpha[this->index] = 1.0f;
            this->size[this->index] -= (1.0f / 60.0f);
            if (this->size[this->index] <= 0.0f) {
                this->index++;
                if (this->index > 3) {
                    this->index = 3;
                    this->state = STATE_FADES_OUT;
                }
            }
            i = 0;
            if (this->index > 0) do {
                this->alpha[i] -= (1.0f / 30.0f);
                if (this->alpha[i] < 0.0f) this->alpha[i] = 0.0f;
                i++;
            } while (i < this->index);
            break;

        case MODE_GO:
        case MODE_OK:
            this->alpha[this->index] += (1.0f / 30.0f);
            if (this->alpha[this->index] >= 1.0f) this->alpha[this->index] = 1.0f;
            this->size[this->index] -= (1.0f / 30.0f);
            if (this->size[this->index] <= 0.0f) {
                this->counter = 0;
                this->state = STATE_PAUSES;
            }
            break;
        }
        break;
    case STATE_PAUSES:
        this->counter++;
        if (this->counter >= 60) this->state = STATE_FADES_OUT;
        break;
    case STATE_FADES_OUT:
        this->alpha[this->index] -= (1.0f / 30.0f);
        if (this->alpha[this->index] <= 0.0f) {
            this->alpha[this->index] = 0.0f;
            this->state = STATE_ENDS;
        }
        break;
    case STATE_ENDS:
        if (this->flags & FLAG_TELLS_WINDOW) {
            CActBase * parent = this->getParentAction();
            if (parent != NULL) ((CMissionWindow *)parent)->ForgetPart(CMissionWindow::PART_COUNTDOWN);
        }
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    }
}

// Address: 0x0010E750
// Passes 0, 3, 5 and 8 draw the sprites, scaled by size while they fade in. Alpha and size are moved on by the ticks
// since the last 60 Hz frame.
void CCountdown::DrawListDefault(unsigned phase) {
    float alpha[4];
    float size[4];
    float part = *TickRest(this, 0);
    for (int n = 0; n < 4; n++) {
        alpha[n] = this->alpha[n];
        size[n] = this->size[n];
    }
    if (part > 0.0f && this->state == 2) {
        float step = (this->mode == 0 ? (1.0f / 60.0f) : (1.0f / 30.0f)) * part;
        alpha[this->index] += step;
        if (alpha[this->index] >= 1.0f) alpha[this->index] = 1.0f;
        size[this->index] -= step;
        if (size[this->index] <= 0.0f) size[this->index] = 0.0f;
        if (this->mode == 0) {
            for (int n = 0; n < this->index; n++) {
                alpha[n] -= (1.0f / 30.0f) * part;
                if (alpha[n] < 0.0f) alpha[n] = 0.0f;
            }
        }
    } else if (part > 0.0f && this->state == 4) {
        alpha[this->index] -= (1.0f / 30.0f) * part;
        if (alpha[this->index] <= 0.0f) alpha[this->index] = 0.0f;
    }
    switch (phase) {
    case eDRAWPHASE_OPAQUE1:
    case eDRAWPHASE_SORTED1:
    case eDRAWPHASE_OPAQUE2:
    case eDRAWPHASE_SORTED2:
        if (this->state != STATE_ENDS) {
            g_pMGameGLInterface->SetDepthBias(-24.9f);
            PushIdentityMatrix();
            TranslateCoord(&this->position);
            for (int i = 0; i < 4; i++) {
                PushMatrix();
                if (this->sprites[i] != NULL) {
                    if (0.0f < alpha[i]) {
                        if (alpha[i] < 1.0f) this->sprites[i]->SetPartColour(rint(alpha[i] * 255.0f) << 24 | 0xFFFFFF);
                        if (alpha[i] > 0.0f) {
                            TranslateCoord(&this->sprites[i]->meshes->placement.position);
                            Scale(size[i] * 3.0f + 1.5f, size[i] * 3.0f + 1.5f, size[i] * 3.0f + 1.5f);
                            TranslateNegativeCoord(&this->sprites[i]->meshes->placement.position);
                            this->sprites[i]->Draw(NULL, 0.0f);
                        }
                    }
                    if (0.0f < alpha[i] && alpha[i] < 1.0f) this->sprites[i]->SetPartColour(0xFFFFFFFF);
                }
                PopMatrix();
            }
            PopMatrix();
            g_pMGameGLInterface->SetDepthBias(0.0f);
        }
        break;
    case eDRAWPHASE_DEPTH2:
        this->m_fZ = 0.9f;
        break;
    }
}

inline void CCountdown::Exec0UncoveredPause() {
    Exec0Default();
}
