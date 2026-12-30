/* CPauseMap: the pause screen's map */

#include "PauseMap.hpp"
#include "../Input/PadHost.hpp"

// Address: 0x001145F0
// Deletes the map when object 0x1167 is gone. Pulses the fade between 0 and 1.5 and advances the path. While object
// 0x1167 is in state 3 the right stick tilts the map (x clamps, y wraps).
void CPauseMap::Exec0CoveredPause() {
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	if (owner == NULL) {
		if (this != NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		return;
	}
	this->fade = this->fadeStep * (1.0f / 30.0f) + this->fade;
	if (this->fadeStep > 0.0f) {
		if (this->fade >= 1.5f) {
			this->fade = 1.5f;
			this->fadeStep = -1.0f;
		}
	} else if (this->fade <= 0.0f) {
		this->fade = 0.0f;
		this->fadeStep = 1.0f;
	}
	if (owner->state == CPauseScreen::STATE_RUNS) {
		float y = g_activeControllerInput.rStickY1;
		if (FAbs(y) >= 0.5f) {
			this->tiltX += y * 0.01f;
			if (this->tiltX > 1.0f) {
				this->tiltX = 1.0f;
			}
			if (this->tiltX < -1.0f) {
				this->tiltX = -1.0f;
			}
		}
		float x = g_activeControllerInput.rStickX2;
		if (FAbs(x) >= 0.5f) {
			this->tiltY += x * 0.01f;
			if (this->tiltY > 1.0f) {
				this->tiltY = -1.0f;
			}
			if (this->tiltY < -1.0f) {
				this->tiltY = 1.0f;
			}
		}
	}
	this->StepPath();
}

// Address: 0x00114790
// Draws the mission's pins. Flat (kinds 1, 2) and standing ones (0xC to 0x22) are projected to the screen in front of
// the map. A line (kind 3) runs to the next pin if that is a line too, which uses up both.
void CPauseMap::DrawMapItems() {
	D3DVECTOR zero = { 0.0f, 0.0f, 0.0f };
	D3DVECTOR position;
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	PauseOptions * settings;
	CModel ** sprites = this->sprites;
	D3DVECTOR * offset = &this->offset;
	if (owner != NULL && (settings = owner->pauseOptions) != NULL) {
		D3DVECTOR projected;
		float screen[2];
		for (UINT i = 0; i < settings->mapObjectCnt; i++) {
			PushMatrix();
			position.x = settings->mapObjects[i].position.x * 0.01f;
			position.y = settings->mapObjects[i].position.y * 0.01f;
			position.z = settings->mapObjects[i].position.z * 0.01f;
			TranslateCoord(&position);
			switch (settings->mapObjects[i].type) {
			case eMAPSPRITE_STAGENAME + eSTAGE_SHIBUYATERMINAL: case eMAPSPRITE_STAGENAME + eSTAGE_CHUOSTREET:
			case eMAPSPRITE_STAGENAME + eSTAGE_DOGENZAKAHILL: case eMAPSPRITE_STAGENAME + eSTAGE_HIKAGESTREET:
			case eMAPSPRITE_STAGENAME + eSTAGE_ROKKAKUDAIHEIGHTS: case eMAPSPRITE_STAGENAME + eSTAGE_SEWAGEFACILITY:
			case eMAPSPRITE_STAGENAME + eSTAGE_KIBOGAOKAHILL: case eMAPSPRITE_STAGENAME + eSTAGE_SEWAGEBOTTOM:
			case eMAPSPRITE_STAGENAME + eSTAGE_RESIDENTIALZONE: case eMAPSPRITE_STAGENAME + eSTAGE_99THSTREET:
			case eMAPSPRITE_STAGENAME + eSTAGE_DINOSAURIANSQUARE: case eMAPSPRITE_STAGENAME + eSTAGE_EXPOSTADIUM:
			case eMAPSPRITE_STAGENAME + eSTAGE_HIGHWAYZERO: case eMAPSPRITE_STAGENAME + eSTAGE_PHARAOHPARK:
			case eMAPSPRITE_STAGENAME + eSTAGE_LASTSTAGE: case eMAPSPRITE_STAGENAME + eSTAGE_TOKYOLINE:
			case eMAPSPRITE_STAGENAME + eSTAGE_TOWER: case eMAPSPRITE_STAGENAME + eSTAGE_SHOWAPARK:
			case eMAPSPRITE_STAGENAME + eSTAGE_RADENPARK: case eMAPSPRITE_STAGENAME + eSTAGE_TSUZURAPARK:
			case eMAPSPRITE_STAGENAME + eSTAGE_REGULATORYDISTRICT: case eMAPSPRITE_STAGENAME + eSTAGE_SECONDSTADIUM:
			case eMAPSPRITE_STAGENAME + eSTAGE_GARAGE:
				TransformVertex(&projected, &zero);
				g_pMGameGLInterface->ProjectToScreen(screen, &projected);
				PushIdentityMatrix();
				TranslateCoord(offset);
				TranslateX(screen[0] * 0.1f);
				TranslateY(screen[1] * -0.1f);
				TranslateZ(1.0f);
				g_pMGameGLInterface->SetDepthBias(-25.0f);
				Scale(1.4f, 1.4f, 0.0f);
				if (sprites[settings->mapObjects[i].type] != NULL) {
					sprites[settings->mapObjects[i].type]->Draw(NULL, 0.0f);
				}
				g_pMGameGLInterface->SetDepthBias(0.0f);
				PopMatrix();
				break;
			case eMAPSPRITE_EXIT: case eMAPSPRITE_STARTGOAL:
				TransformVertex(&projected, &zero);
				g_pMGameGLInterface->ProjectToScreen(screen, &projected);
				PushIdentityMatrix();
				TranslateCoord(offset);
				TranslateX(screen[0] * 0.1f);
				TranslateY(screen[1] * -0.1f);
				g_pMGameGLInterface->SetDepthBias(-25.0f);
				if (sprites[settings->mapObjects[i].type] != NULL) {
					sprites[settings->mapObjects[i].type]->Draw(NULL, 0.0f);
				}
				g_pMGameGLInterface->SetDepthBias(0.0f);
				PopMatrix();
				break;
			case eMAPSPRITE_LINE: {
				g_pMGameGLInterface->SetDepthBias(0.0f);
				MapObject * item = &settings->mapObjects[i];
				if (item[1].type == eMAPSPRITE_LINE) {
					int angle = this->HeadingBetween(&item->position, &item[1].position);
					if (sprites[settings->mapObjects[i].type] != NULL) {
						PushMatrix();
						RotateY(angle);
						sprites[settings->mapObjects[i].type]->Draw(NULL, 0.0f);
						PopMatrix();
					}
					i++;
				} else if (sprites[settings->mapObjects[i].type] != NULL) {
					PushMatrix();
					sprites[settings->mapObjects[i].type]->Draw(NULL, 0.0f);
					PopMatrix();
				}
				break;
			}
			}
			PopMatrix();
		}
	}
}

// Address: 0x00114A80
// Phases 0, 8 and 0x13 draw the map with the stick's tilt, its markers (tags, talk characters, souls, path, ball,
// target), the mission's pins and the players. Phase 7 sets the draw order.
BOOL PauseSettingsOpen();   // Menu/PauseSettings.cpp
BOOL NetGhostWhere(int index, D3DVECTOR * at);   // Player/NetGhost.cpp
void NetGhostMapName(int index);

void CPauseMap::DrawListCoveredPause(unsigned phase) {
	if (PauseSettingsOpen()) return;
	D3DVECTOR zero = { 0.0f, 0.0f, 0.0f };
	D3DVECTOR position;
	float fade = this->fade;
	if (fade > 1.0f) {
		fade = 1.0f;
	}
	rint(fade * 255.0f);
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->SetDepthBias(0.0f);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x3555, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	if (owner == NULL) {
		return;
	}
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_SORTED2:
	case eDRAWPHASE_CAMERA: {
		PushIdentityMatrix();
		LookAt(&this->target, &zero, 0);
		TranslateCoord(&this->position);
		RotateCoord(this->angles, 0);
		if (StageIndex(owner->stageId) != eSTAGE_DOGENZAKAHILL && StageIndex(owner->stageId) != eSTAGE_SEWAGEBOTTOM) {
			float tiltX = this->tiltX * 90.0f;
			RotateX((int)(tiltX * (65536.0f / 360.0f)));
			float tiltY = this->tiltY * 360.0f;
			RotateY((int)(tiltY * (65536.0f / 360.0f)));
		}
		PushMatrix();
		if (this->map != NULL) {
			TranslateCoord(&this->map->meshes[1].placement.position);
		}
		PUSH_FRONT_LIGHT(0);
		this->DrawMapItems();
		this->DrawTagMarkers();
		this->DrawTalkMarkers();
		this->DrawSoulMarkers();
		this->DrawPath();
		this->DrawBallMarker();
		this->DrawFlagMarker();
		for (int i = 0; i < owner->mapObjectCnt; i++) {
			PushMatrix();
			position.x = owner->mapObjects[i].position.x * 0.01f;
			position.y = owner->mapObjects[i].position.y * 0.01f;
			position.z = owner->mapObjects[i].position.z * 0.01f;
			TranslateCoord(&position);
			Scale(this->scale, this->scale, this->scale);
			switch (owner->mapObjects[i].type) {
			case eENEMY_HAYASHI: case eENEMY_ARMED: case eENEMY_KIGURUMI: case eENEMY_HARRIER: case eENEMY_FIREKAIJIN:
			case eENEMY_ARMKAIJIN: case eENEMY_ROBO: case eENEMY_TRAIN: case eENEMY_UNUSED14:
			case eENEMY_EFFECT: case eENEMY_AKUMU: case eENEMY_LASTSTAGE: case eENEMY_TOWER: case eENEMY_SWITCH:
				if (this->sprites[eMAPSPRITE_STAR] != NULL) this->sprites[eMAPSPRITE_STAR]->Draw(NULL, 0.0f);
				break;
			default:
				if (this->sprites[eMAPSPRITE_ENEMY] != NULL) this->sprites[eMAPSPRITE_ENEMY]->Draw(NULL, 0.0f);
				break;
			}
			PopMatrix();
		}
		for (int i = 0; i < owner->playerCount; i++) {
			if (owner->players[i].charId != (int)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1)) {
				PushMatrix();
					position.x = owner->players[i].position.x * 0.01f;
				position.y = owner->players[i].position.y * 0.01f;
				position.z = owner->players[i].position.z * 0.01f;
				TranslateCoord(&position);
				Scale(this->scale, this->scale, this->scale);
				if (this->sprites[eMAPSPRITE_PERSON] != NULL) this->sprites[eMAPSPRITE_PERSON]->Draw(NULL, 0.0f);
				if (owner->pauseOptions->missionKind == eMISSIONTYPE_BALLHOG && g_CarriedBall.IsCarriedBy(owner->players[i].charId) && this->sprites[eMAPSPRITE_BALL] != NULL) {
					this->sprites[eMAPSPRITE_BALL]->Draw(NULL, 0.0f);
				}
				PopMatrix();
			}
		}
		// online players in this stage, drawn at their live positions like versus opponents
		for (int i = 0; i < 28; i++) {
			D3DVECTOR at;
			if (!NetGhostWhere(i, &at)) continue;
			PushMatrix();
			position.x = at.x * 0.01f;
			position.y = at.y * 0.01f;
			position.z = at.z * 0.01f;
			TranslateCoord(&position);
			NetGhostMapName(i);
			Scale(this->scale, this->scale, this->scale);
			if (this->sprites[7] != NULL) this->sprites[7]->Draw(NULL, 0.0f);
			PopMatrix();
		}
		for (int i = 0; i < owner->playerCount; i++) {
			if (owner->players[i].charId == (int)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1)) {
				PushMatrix();
					position.x = owner->players[i].position.x * 0.01f;
				position.y = owner->players[i].position.y * 0.01f;
				position.z = owner->players[i].position.z * 0.01f;
				TranslateCoord(&position);
				RotateY(owner->players[i].angle + 0x8000);
				Scale(this->scale, this->scale, this->scale);
				if (this->sprites[eMAPSPRITE_PLAYER] != NULL) this->sprites[eMAPSPRITE_PLAYER]->Draw(NULL, 0.0f);
				if (owner->pauseOptions->missionKind == eMISSIONTYPE_BALLHOG && g_CarriedBall.IsCarriedBy(owner->players[i].charId) && this->sprites[eMAPSPRITE_BALL] != NULL) {
					this->sprites[eMAPSPRITE_BALL]->Draw(NULL, 0.0f);
				}
				PopMatrix();
			}
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (this->map != NULL) this->map->Draw(NULL, 0.0f);
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	}
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = 5.0f;
		break;
	}
}
