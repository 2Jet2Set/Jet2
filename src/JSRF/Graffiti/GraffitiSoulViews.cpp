/* The camera views shown when a graffiti soul appears and when it is collected */

#include "GraffitiSoulViews.hpp"
#include "../Files/SaveData.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../Core/TickRate.hpp"

void SampleCameraAnimSmooth(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out);   // CEventCamera.cpp

// Address: 0x00042B00
CGraffitiSoulSpawnView::CGraffitiSoulSpawnView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, GraffitiSoul * soul) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->position.x   = soul->position.x;
	this->position.y   = soul->position.y;
	this->position.z   = soul->position.z;
	this->cameraPos1.x = soul->appearCameraPos1.x;
	this->cameraPos1.y = soul->appearCameraPos1.y;
	this->cameraPos1.z = soul->appearCameraPos1.z;
	this->cameraPos2.x = soul->appearCameraPos2.x;
	this->cameraPos2.y = soul->appearCameraPos2.y;
	this->cameraPos2.z = soul->appearCameraPos2.z;

	this->fieldOfView = 0x471C;
	this->rollStart = 0x9BE;
	this->rollEnd = -0xC83;

	this->m_Viewport = fullscreenViewport;

	this->progress = 0.0f;
	this->progressStep = 1.0f / 90.0f;
	this->stage = 0;
	this->framesLeft = 90;

	g_lpActMan->setFreezeCamNextFrame(TRUE);
}

// Address: 0x00042C40
// Called from CMission::runNonblockingCmd when a graffiti soul appears. mssn is a CMission.
void SpawnGraffitiSoulView(CActBase * mssn, GraffitiSoul * soul) {
	new CGraffitiSoulSpawnView(mssn, eACTID_NOTINDEXED, eACTFLAG_CAMERA, soul);
}

// Address: 0x00042820
CGraffitiSoulSpawnView::~CGraffitiSoulSpawnView() {
	g_lpActMan->setFreezeCamNextFrame(FALSE);
}

// Address: 0x00042880
void CGraffitiSoulSpawnView::Exec0FreezeCam() {
	TICK_EVERY(this);
	this->SaveLastCamera();
}

// Address: 0x00042890
// Eases the camera from the first to the second position (1 - (1 - t)^2), looking at the soul, with the roll scaled
// the same way
void CGraffitiSoulSpawnView::PlaceCamera() {
	float t = 1.0f - this->progress;
	float s = 1.0f - t * t;

	D3DVECTOR pos;
	pos.x = (this->cameraPos2.x - this->cameraPos1.x) * s + this->cameraPos1.x;
	pos.y = (this->cameraPos2.y - this->cameraPos1.y) * s + this->cameraPos1.y;
	pos.z = (this->cameraPos2.z - this->cameraPos1.z) * s + this->cameraPos1.z;

	int roll = (int)(AngleDiff(this->rollStart, this->rollEnd) * s) + this->rollStart;

	this->cameraPosition[0] = pos.x;
	this->cameraPosition[1] = pos.y;
	this->cameraPosition[2] = pos.z;
	this->cameraTarget[0] = this->position.x;
	this->cameraTarget[1] = this->position.y;
	this->cameraTarget[2] = this->position.z;
	this->cameraFov    = this->fieldOfView;
	this->cameraRoll    = roll;
}

void CGraffitiSoulSpawnView::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case 0x14:
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		g_lpActMan->DrawChildren();
		break;
	case 0x13:
		if (g_texIndex != -1) {
			g_texIndex = -1;
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
		}
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		LookAt(this->cameraPosition, this->cameraTarget, this->cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)this->cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

// Address: 0x00042970
CGraffitiSoulCollectView::CGraffitiSoulCollectView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD dwSoulID) :
	CDrawBase(lpParent, ActID, Flags) {
	this->m_Viewport    = fullscreenViewport;
	this->m_lpvMiscFile = FileGet(eFILETYPE_MISC, 0, 5, 0);
	this->animFrame      = 0;
	this->soundPlayed      = 0;
	this->m_dwSoulID    = dwSoulID;
	g_lpActMan->setFreezeCamNextFrame(TRUE);
}

// Plays the collect sound once, then places the camera from the misc-file animation relative to the first player.
// Deletes the view when the animation ends.
inline void CGraffitiSoulCollectView::Exec0FreezeCam() {
	TICK_EVERY(this);
	if (this->soundPlayed == FALSE) {
		playSound(eSFXFILE_P_CMN, 0x17, NULL);
		this->soundPlayed = TRUE;
	}
	this->SaveLastCamera();

	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
	if (state == NULL) {
		return;
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
	if (player == NULL) {
		return;
	}

	CameraBlock in;
	CameraBlock out;

	PushIdentityMatrix();
	TranslateCoord(&player->position.x);
	RotateX(player->drawAngles[0]);
	RotateZ(player->drawAngles[2]);
	RotateY(player->drawAngles[1] + 0x8000);

	void * file = this->m_lpvMiscFile;
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.target.x = 0.0f;
	in.target.y = 0.0f;
	in.target.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	if (file != NULL) {
		// the animation advances one key per 60 Hz frame, ticks in between interpolate the camera
		SampleCameraAnimSmooth(&in, (CameraAnim *)file, this->animFrame, &out);
		if (AdvanceFrame((CameraAnim *)file, &this->animFrame, 1.0f * g_step, 1)) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else {
		out = in;
	}
	PopMatrix();

	this->cameraPosition[0] = out.position.x;
	this->cameraPosition[1] = out.position.y;
	this->cameraPosition[2] = out.position.z;
	this->cameraTarget[0] = out.target.x;
	this->cameraTarget[1] = out.target.y;
	this->cameraTarget[2] = out.target.z;
	this->cameraFov    = out.fov;
	this->cameraRoll    = out.roll;
}

// Address: 0x00042CA0
// Status: matching
// CGraffitiSoulCollectView::`scalar_deleting_destructor'.

// Address: 0x001F8C38
int g_soulIdToStageIndex[286] = {
	-1, -1, -1, -1, 4, 4, 2, 2,
	3, 6, 6, 0xb, 7, -1, 7, 9,
	9, 5, 8, -1, 8, 0xf, 0xe, 0xe,
	-1, 0xc, 0xc, 0xa, -1, -1, -1, -1,
	-1, 4, 4, 2, 3, 3, 6, 6,
	0xb, 7, 7, 9, 5, 5, 8, -1,
	8, 0xf, 0xe, 0xe, -1, 0xc, 0xc, 0xa,
	-1, -1, -1, -1, 4, 4, 2, 3,
	3, -1, 6, 0xb, 0xb, 7, 7, 9,
	5, 5, -1, 8, 0xf, -1, 0xf, 0xe,
	0xe, 0xc, 0xa, 0xa, -1, -1, -1, -1,
	-1, -1, -1, 4, 2, 2, 3, 3,
	6, 0xb, 0xb, 7, 9, 9, 5, 5,
	8, 0xf, 0xf, 0xe, 0xc, 0xc, 0xa, 0xa,
	-1, -1, -1, -1, 4, -1, 2, -1,
	2, 3, 6, 6, -1, 0xb, 0xb, 7,
	9, 9, 5, 8, 8, 0xf, 0xf, 0xe,
	0xc, 0xc, 0xa, 0xa, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1
};

// Address: 0x001F90B0
D3DRECT fullscreenViewport = { 0, 0, 640, 480 };

// Address: 0x00042A30
CGraffitiSoulCollectView::~CGraffitiSoulCollectView() {
	g_SaveData.SetSoulCollected(this->m_dwSoulID);
	g_lpActMan->setFreezeCamNextFrame(FALSE);
}

// Phase 0x13 places the camera and draws the children in their own view. Phase 0x14 draws them again with only the
// viewport and projection.
void CGraffitiSoulCollectView::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case 0x14:
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		g_lpActMan->DrawChildren();
		break;
	case 0x13:
		if (g_texIndex != -1) {
			g_texIndex = -1;
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
		}
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		LookAt(this->cameraPosition, this->cameraTarget, this->cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)this->cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

// Address: 0x00042AA0
// Called from CPlayer::TakePickups when the player collects a soul
void createGraffitiSoulCollectView(CActBase * lpParent, DWORD dwSoulID) {
	new CGraffitiSoulCollectView(lpParent, eACTID_NOTINDEXED, eACTFLAG_CAMERA, dwSoulID);
}

// Phase 0 advances the move, clamped at 1. When its frame count runs out, phase 1 holds for 30 frames, then the view
// and its children are deleted.
inline void CGraffitiSoulSpawnView::Exec1FreezeCam() {
	switch (this->stage) {
		case 0:
			// the move advances every tick, framesLeft counts 60 Hz frames
			this->progress += this->progressStep * g_step;
			if (this->progress > 1.0f) {
				this->progress = 1.0f;
			}
			if (g_frame && this->framesLeft > 0 && --this->framesLeft == 0) {
				this->stage = 1;
				this->framesLeft = 30;
			}
			break;
		case 1:
			if (g_frame && this->framesLeft > 0 && --this->framesLeft == 0) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
			}
			break;
	}
	this->PlaceCamera();
}
