/* CCopSpawnView: the camera view shown when cops spawn */

#include "../Event/EventPlayerTypes.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0001E280
CCopSpawnView::CCopSpawnView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CopSpawnData * mssnData) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->position   = mssnData->position;
	this->cameraPos1 = mssnData->cameraPos1;
	this->cameraPos2 = mssnData->cameraPos2;

	this->fieldOfView = DEG(100);
	this->rollStart = DEG(13.7);
	this->rollEnd = -DEG(17.6);

	this->m_Viewport = g_fullScreenViewport;

	this->progress = 0.0f;
	this->progressStep = 1.0f / 90.0f;
	this->stage = STAGE_FLIES;
	this->framesLeft = 90;

	g_lpActMan->setFreezeCamNextFrame(TRUE);
}

// Address: 0x0001E140
CCopSpawnView::~CCopSpawnView() {
	g_lpActMan->setFreezeCamNextFrame(FALSE);
}

inline void CCopSpawnView::Exec0FreezeCam() {
	TICK_EVERY(this);
	this->SaveLastCamera();
}

// Address: 0x0001E3C0
// Phase 0 advances the move, clamped at 1. When its frame count runs out, phase 1 holds for 30 frames, then the view
// and its children are deleted.
void CCopSpawnView::Exec1FreezeCam() {
	switch (this->stage) {
		case STAGE_FLIES:
			// the move advances every tick, framesLeft counts 60 Hz frames
			this->progress += this->progressStep * g_step;
			if (this->progress > 1.0f) {
				this->progress = 1.0f;
			}
			if (g_frame && this->framesLeft > 0 && --this->framesLeft == 0) {
				this->stage = STAGE_STAYS;
				this->framesLeft = 30;
			}
			break;
		case STAGE_STAYS:
			if (g_frame && this->framesLeft > 0 && --this->framesLeft == 0) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
			}
			break;
	}
	this->PlaceCamera();
}

// Eases the camera from the first to the second position (1 - (1 - t)^2), looking at the target, with the roll scaled
// the same way
inline void CCopSpawnView::PlaceCamera() {
	float t = 1.0f - this->progress;
	float s = 1.0f - t * t;

	D3DVECTOR pos;
	pos.x = (this->cameraPos2.x - this->cameraPos1.x) * s + this->cameraPos1.x;
	pos.y = (this->cameraPos2.y - this->cameraPos1.y) * s + this->cameraPos1.y;
	pos.z = (this->cameraPos2.z - this->cameraPos1.z) * s + this->cameraPos1.z;

	int roll = (int)(AngleDiff(this->rollStart, this->rollEnd) * s) + this->rollStart;

	this->cameraPosition.x = pos.x;
	this->cameraPosition.y = pos.y;
	this->cameraPosition.z = pos.z;
	this->cameraTarget.x = this->position.x;
	this->cameraTarget.y = this->position.y;
	this->cameraTarget.z = this->position.z;
	this->cameraFov    = this->fieldOfView;
	this->cameraRoll    = roll;
}

// Address: 0x0001E1A0
// Phase 0x13 places the camera and draws the children in their own view. Phase 0x14 draws them again with only the
// viewport and projection.
void CCopSpawnView::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_AFTERCAMERA:
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		g_lpActMan->DrawChildren();
		break;
	case eDRAWPHASE_CAMERA:
		SET_RENDER_TARGET(-1);
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		LookAt(&this->cameraPosition, &this->cameraTarget, this->cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&this->cameraPosition);
		g_lightStack.LoadLightSettings(&this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

// Address: 0x0001E460
// Called from CMission::MakeCopSpawnView. mssn is a CMission.
int createCopSpawnView(CActBase * mssn, CopSpawnData * mssnData) {
	g_lpActMan->GetAction(eACTID_COPSPAWNVIEW);
	new CCopSpawnView(mssn, eACTID_COPSPAWNVIEW, eACTFLAG_CAMERA, mssnData);
	return eACTID_COPSPAWNVIEW;
}

// Address: 0x001EBAD0
D3DRECT g_fullScreenViewport = { 0, 0, 640, 480 };
