/* CItemPicture: twelve models, one drawn for the window's current entry (CMissionWindow::GetPlayerWord(12)). On
windows wider than 4:3 it is drawn from the window's edge (HudEdge.hpp). */

#include <string.h>
#include "CItemPicture.hpp"
#include "../Hud/HudEdge.hpp"
#include "../Files/Files.hpp"
#include "../Effect/LightStack.hpp"
#include "../../MUSASHI/MMath.hpp"

// Address: 0x00109900
// Loads the twelve entry models, clears flag 8 and sets every mesh texture's colour to 0xFFFFFF
CItemPicture::CItemPicture(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	memset(this->models, 0, sizeof(this->models));
	this->state = STATE_NEW;
	this->current = 0;
	this->rouletteItem = -1;
	this->counter = 0;
	this->alpha2 = this->alpha = 255.0f;
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 1220.0f;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	this->shown = this->previous = this->current = owner->GetPlayerWord(ePLAYERWORD_ITEM);
	this->player = owner->GetViewportIndex();
	this->scale = 1.0f;
	this->models[0] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x41);
	this->models[1] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x3E);
	this->models[2] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x3F);
	this->models[3] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x40);
	this->models[4] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x42);
	this->models[5] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x43);
	this->models[6] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x44);
	this->models[7] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x3D);
	this->models[10] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x3B);
	this->models[11] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x47);
	this->models[8] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x45);
	this->models[9] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x46);
	for (UINT n = 0; n < 12; n++) {
		if (this->models[n] != NULL) {
			SET_MODEL_FLAG(this->models[n], eMODELFLAG_CULLED, FALSE);
			for (UINT i = 0; i < this->models[n]->matrixCount; i++) {
				for (UINT j = 0; j < this->models[n]->meshes[i].partCount; j++) {
					g_pMGameGLInterface->SetMaterialPart(this->models[n]->meshes[i].parts[j].texture, eMATERIALPART_AMBIENT, 0xFFFFFF);
				}
			}
		}
	}
}

// Address: 0x0010A0E0
// States: 0 starts, 2 waits for the entry, 3 fades in, 4 and 5 pulse (a second copy grows and fades, then ten steps
// of rest), 6 and 7 fade out, 8 plays models 0 to 8 in turn for 180 steps
void CItemPicture::Exec0Default() {
	switch (this->state) {
	case STATE_NEW:
		if (g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) > 1) {
			this->scale = 1.4f;
		}
		this->state = STATE_SHOWN;
	case STATE_SHOWN:
		this->FollowHeldItem();
		return;
	default:
		return;
	case STATE_FADES_IN:
		this->alpha2 += 1.0f / 30.0f;
		if (this->alpha2 >= 1.0f) {
			this->alpha2 = 1.0f;
		}
		this->alpha += 1.0f / 30.0f;
		this->pulse = this->alpha;
		if (this->alpha >= 1.0f) {
			this->alpha = 1.0f;
			this->pulses = 0;
			this->state = STATE_RESTS;
		}
		this->FollowHeldItem();
		return;
	case STATE_PULSES:
		this->pulse += 1.0f / 30.0f;
		if (this->pulse >= 1.0f) {
			this->pulse = 1.0f;
			this->pulses++;
			this->counter = 0;
			this->state = (this->pulses < 2) ? 5 : 2;
		}
		this->FollowHeldItem();
		return;
	case STATE_RESTS:
		this->counter++;
		if (this->counter >= 10) {
			this->counter = 0;
			this->pulse = 0.0f;
			this->state = STATE_PULSES;
		}
		this->FollowHeldItem();
		return;
	case STATE_FADES_OUT_FOR_NEXT:
		this->alpha -= 1.0f / 30.0f;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_FADES_IN;
		}
		this->FollowHeldItem();
		return;
	case STATE_FADES_OUT:
		this->alpha -= 1.0f / 30.0f;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_SHOWN;
		}
		this->alpha2 = this->alpha;
		this->FollowHeldItem();
		return;
	case STATE_ROULETTE:
		break;
	}
	this->alpha += 1.0f / 30.0f;
	this->alpha2 += 1.0f / 30.0f;
	if (this->alpha2 >= 1.0) {
		this->alpha2 = 1.0f;
	}
	if (this->alpha >= 1.0f) {
		this->alpha = 1.0f;
	}
	this->rouletteItem++;
	if (this->rouletteItem >= 9) {
		this->rouletteItem = 0;
	}
	this->counter++;
	if (this->counter >= 0xB4) {
		this->alpha = 0.0f;
		this->pulse = 0.0f;
		this->pulses = 0;
		this->alpha2 = 1.0f;
		this->state = STATE_FADES_IN;
		this->shown = this->current;
		this->rouletteItem = -1;
	}
}

// Address: 0x00109B60
CItemPicture::~CItemPicture() {
}

// Address: 0x00109B70
// Passes 0, 3, 5 and 8 draw the entry's models while the owner shows its window (bit 0x8000000 of its word at
// 0x16AC), with a bigger, fainter copy for the pulse in states 3 and 4. Passes 2 and 7 sort the action in front.
void CItemPicture::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_SORTED1:
	case eDRAWPHASE_OPAQUE2:
	case eDRAWPHASE_SORTED2:
		if (owner->partFlags & eWINDOWPART_ITEM) {
			BOOL blend = g_alphaBlendEnabled;
			SET_ALPHA_BLEND(TRUE);
			g_pMGameGLInterface->SetDepthBias(-24.0f);
			PushIdentityMatrix();
			TranslateCoord(&this->offset);
			HudTranslate(HudDx(1), this->offset.z);
			LightSettings light = *g_lightStack.currentPart;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.fogEnable = FALSE;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0xFFFFFF;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
			if (this->scale > 1.0f) {
				TranslateCoord(&g_itemPictureOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4]);
			}
			if (this->current >= 0 || this->state == STATE_ROULETTE) {
				if (this->models[11] != NULL) {
					PushMatrix();
					if (this->alpha2 < 1.0f) {
						this->models[11]->SetPartColour((rint(this->alpha2 * 255.0f) << 24) | 0xFFFFFF);
					}
					if (this->scale > 1.0f) {
						TranslateCoord(&this->models[11]->meshes->placement.position);
						Scale(this->scale, this->scale, this->scale);
						TranslateNegativeCoord(&this->models[11]->meshes->placement.position);
					}
					this->models[11]->Draw(0, 0);
					if (this->alpha2 < 1.0f) {
						this->models[11]->SetPartColour(0xFFFFFFFF);
					}
					PopMatrix();
				}
				int index;
				if (this->state != STATE_ROULETTE) {
					index = this->shown;
				} else {
					index = this->rouletteItem;
				}
				if (this->models[index] != NULL) {
					PushMatrix();
					if (this->alpha < 1.0f) {
						this->models[index]->SetPartColour((rint(this->alpha * 255.0f) << 24) | 0xFFFFFF);
					}
					if (this->scale > 1.0f) {
						TranslateCoord(&this->models[index]->meshes->placement.position);
						Scale(this->scale, this->scale, this->scale);
						TranslateNegativeCoord(&this->models[index]->meshes->placement.position);
					}
					this->models[index]->Draw(0, 0);
					if (this->alpha < 1.0f) {
						this->models[index]->SetPartColour(0xFFFFFFFF);
					}
					PopMatrix();
					if (this->state >= STATE_FADES_IN && this->state <= STATE_PULSES) {
						g_pMGameGLInterface->SetDepthBias(-24.1f);
						PushMatrix();
						TranslateCoord(&this->models[index]->meshes->placement.position);
						float grow = this->pulse * 5.0f;
						float s = grow * this->scale + 1.0f;
						Scale(s, s, this->scale);
						TranslateNegativeCoord(&this->models[index]->meshes->placement.position);
						if (this->pulse < 1.0f) {
							this->models[index]->SetPartColour((rint((1.0f - this->pulse) * 255.0f) << 24) | 0xFFFFFF);
						}
						this->models[index]->Draw(0, 0);
						if (this->pulse < 1.0f) {
							this->models[index]->SetPartColour(0xFFFFFFFF);
						}
						PopMatrix();
					}
				}
			}
			g_lightStack.PopPart();
			PopMatrix();
			g_pMGameGLInterface->SetDepthBias(0.0f);
			SET_ALPHA_BLEND(blend);
		}
		break;
	case eDRAWPHASE_DEPTH1:
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = 0.8f;
		break;
	}
}

// Address: 0x00109FA0
// Starts fading the pictures in (direction 0) or out (1)
void CItemPicture::SetRoulette(int stop) {
	switch (stop) {
	case 1:
		if (this->rouletteItem != -1) {
			this->alpha = 0.0f;
			this->pulses = 0;
			this->alpha2 = 255.0f;
			this->state = STATE_FADES_IN;
			this->shown = this->current;
			this->rouletteItem = -1;
			return;
		}
		break;
	case 0:
		if (this->current != -1) {
			this->rouletteItem = this->current;
		} else {
			this->rouletteItem = 0;
			this->alpha = 0.0f;
			this->alpha2 = 0.0f;
		}
		this->counter = 0;
		this->state = STATE_ROULETTE;
		break;
	}
}

// Address: 0x0010A040
BOOL CItemPicture::IsRouletteIdle() {
	return this->rouletteItem == -1;
}

// Address: 0x0010A050
// Follows the window's entry: a new entry fades in (state 3), none fades out (state 7)
void CItemPicture::FollowHeldItem() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	int entry = owner->GetPlayerWord(ePLAYERWORD_ITEM);
	this->current = entry;
	if (this->previous != entry) {
		if (entry >= 0) {
			this->alpha = 0.0f;
			this->alpha2 = 0.0f;
			this->pulse = 0.0f;
			this->pulses = 0;
			this->state = STATE_FADES_IN;
			this->shown = entry;
		} else {
			this->state = STATE_FADES_OUT;
		}
		this->previous = entry;
	}
}

// Address: 0x00220B90
D3DVECTOR g_itemPictureOffsets[20] = {
	{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
	{ 0.0f, 20.0f, 0.0f }, { -8.0f, 20.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
	{ 0.0f, -2.0f, 0.0f }, { -2.0f, -2.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
	{ 0.0f, -2.0f, 0.0f }, { -2.0f, -2.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { -2.0f, 1.0f, 0.0f }
};
