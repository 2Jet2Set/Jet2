/* Camera and screen fade of a cutscene. CEventPlayer sets it. */

#include "CEventCamera.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"
#include <math.h>

// Whether a step between two frames is a cut: several times longer than the steps before and after it
BOOL CameraJumps(D3DVECTOR * from, D3DVECTOR * to, D3DVECTOR * before, D3DVECTOR * after) {
	float step = vDist(from, to);
	float around = vDist(before, from);
	float next = vDist(to, after);
	if (next > around) {
		around = next;
	}
	return step > around * 3.0f;
}

// SampleCameraAnim for the ticks between 60 Hz frames: goes part of the way to the next key, except over a cut of the
// eye or the target, which waits for its frame.
void SampleCameraAnimSmooth(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out) {
	float whole = (float)floor(frame);
	if (frame == whole || frame < 0.0f) {
		SampleCameraAnim(in, anim, frame, out);
		return;
	}
	CameraBlock from, to, before, after;
	SampleCameraAnim(in, anim, whole, &from);
	SampleCameraAnim(in, anim, whole + 1.0f, &to);
	SampleCameraAnim(in, anim, whole >= 1.0f ? whole - 1.0f : whole, &before);
	SampleCameraAnim(in, anim, whole + 2.0f, &after);
	if (CameraJumps(&from.position, &to.position, &before.position, &after.position)
		|| CameraJumps(&from.direction, &to.direction, &before.direction, &after.direction)) {
		*out = from;
		return;
	}
	SampleCameraAnim(in, anim, frame, out);
}

// Address: 0x00024150
CEventCamera::CEventCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused) :
	CDrawBase(lpParent, ActID, ActFlag) {
	memset(&this->unused_0x98, 0, sizeof(CEventCamera) - sizeof(CDrawBase));
	this->fov = 0x3555;
	new CSunFlareSpawner(this, eACTID_NOTINDEXED, (eACTFLAG)0, 0x64);
	PauseAllSounds(1);
	memset(&this->from, 0, sizeof(D3DVECTOR));
	memset(&this->to, 0, sizeof(D3DVECTOR));
	this->to.y = 1.0f;
}

// Address: 0x000239D0
CEventCamera::~CEventCamera() {
	PauseAllSounds(0);
}

// Address: 0x00023A30
void CEventCamera::SetFrom(D3DVECTOR * point) {
	this->from.x = point->x;
	this->from.y = point->y;
	this->from.z = point->z;
}

// Address: 0x00023A60
void CEventCamera::SetTo(D3DVECTOR * point) {
	this->to.x = point->x;
	this->to.y = point->y;
	this->to.z = point->z;
}

// Address: 0x00023A90
void CEventCamera::SetRoll(int newRoll) {
	this->roll = newRoll;
}

// Address: 0x00023AA0
void CEventCamera::SetFov(int newFov) {
	this->fov = newFov;
}

// Address: 0x00023AB0
void CEventCamera::SetRegionsFollowEye(int newRegionsFollowEye) {
	this->regionsFollowEye = newRegionsFollowEye;
}

// Address: 0x00023AC0
void CEventCamera::SetDrawChildren(int newDrawChildren) {
	this->drawChildren = newDrawChildren;
}

// Address: 0x00023AD0
// A8R8G8B8, applied at once
void CEventCamera::SetColour(UINT newColour) {
	this->done = 1;
	this->colour[0] = (newColour >> 24) * (1.0f / 255.0f);
	this->colour[1] = ((newColour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->colour[2] = ((newColour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->colour[3] = (newColour & 0xFF) * (1.0f / 255.0f);
	this->packed = newColour;
}

// Address: 0x00023B90
// Fades to targetColour (A8R8G8B8) by step per frame
void CEventCamera::StartColourFade(UINT targetColour, float step) {
	this->done = 0;
	this->target[0] = (targetColour >> 24) * (1.0f / 255.0f);
	this->target[1] = ((targetColour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->target[2] = ((targetColour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->target[3] = (targetColour & 0xFF) * (1.0f / 255.0f);
	this->speed = step;
}

// Clamps the four channels to 0..1 and packs them as A8R8G8B8
DWORD CEventCamera::PackColour(D3DVECTOR4 * v) {
	float * c = (float *)v;
	for (UINT i = 0; i < 4; i++) {
		c[i] = fmin(c[i], 1.0f);
		c[i] = fmax(c[i], 0.0f);
	}
	DWORD packed = (int)(v->x * 255.0f);
	packed = (packed << 8) | (int)(v->y * 255.0f);
	packed = (packed << 8) | (int)(v->z * 255.0f);
	packed = (packed << 8) | (int)(v->w * 255.0f);
	return packed;
}

// Address: 0x00023C50
// Exec1Event calls this too, so the fade moves two steps a frame, as on the Xbox
void CEventCamera::Exec0Event() {
	TICK_EVERY(this);
	this->SaveLastCamera();
	this->cameraPosition[0] = this->from.x;
	this->cameraPosition[1] = this->from.y;
	this->cameraPosition[2] = this->from.z;
	this->cameraTarget[0] = this->to.x;
	this->cameraTarget[1] = this->to.y;
	this->cameraTarget[2] = this->to.z;
	this->cameraFov = this->fov;
	this->cameraRoll = this->roll;
	if (this->done == 0) {
		int reached = 0;
		for (int i = 0; i < 4; i++) {
			if (this->colour[i] == this->target[i]) {
				reached++;
			}
			if (this->colour[i] < this->target[i]) {
				this->colour[i] += this->speed * g_step;
				if (this->colour[i] >= this->target[i]) {
					this->colour[i] = this->target[i];
					reached++;
				}
			}
			if (this->colour[i] > this->target[i]) {
				this->colour[i] -= this->speed * g_step;
				if (this->colour[i] <= this->target[i]) {
					this->colour[i] = this->target[i];
					reached++;
				}
			}
		}
		if (reached == 4) {
			this->done = 1;
		}
		this->packed = this->PackColour((D3DVECTOR4 *)this->colour);
	}
}

// Address: 0x00023F10
void CEventCamera::Exec1Event() {
	this->Exec0Event();
}

// Address: 0x00023F20
void CEventCamera::DrawListEvent(unsigned phase) {
	D3DVECTOR farAway = { 100000.0f, 100000.0f, 100000.0f };
	switch (phase) {
	case 0x14:
		if (this->packed & 0xFF000000) {
			BOOL blend = g_alphaBlendEnabled;
			if (g_alphaBlendEnabled != TRUE) {
				g_alphaBlendEnabled = TRUE;
				g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
			}
			g_fadeQuad[0].colour = this->packed;
			g_fadeQuad[1].colour = this->packed;
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			g_quadBatch->SetDepth(1.51f, 0);
			g_quadBatch->DrawQuad(g_fadeQuad, 1);
			g_quadBatch->SetDepth(5.0f, 0);
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
		}
		break;
	case 0x13: {
		if (this->to.x == this->from.x && this->to.y == this->from.y && this->to.z == this->from.z) {
			this->to.x += 1.0f;
		}
		g_pMGameGLInterface->setViewport(&g_viewports[this->viewport]);
		g_pMGameGLInterface->SetProjection(this->fov, 1.5f, 5000.0f);
		LookAt(&this->from.x, &this->to.x, this->roll);
		if (this->regionsFollowEye) {
			g_stageRegions.UpdateVisibleRegions(&this->from);
		} else {
			g_stageRegions.UpdateVisibleRegions(&farAway);
		}
		g_lightStack.LoadLightSettings((D3DVECTOR *)&this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_textureSlots.SetKey100Index(g_lightStack.currentPart->key100Index);
		g_textureSlots.SetKey101Index(g_lightStack.currentPart->key101Index);
		break;
	}
	default:
		return;
	}
	if (this->drawChildren != 0) {
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x001EBF20
D3DRECT g_viewports[12] = {
	{ 0, 0, 640, 480 },
	{ 0, 0, 640, 480 },
	{ 0, 0, 640, 240 },
	{ 0, 240, 640, 480 },
	{ 0, 0, 640, 160 },
	{ 0, 160, 640, 320 },
	{ 0, 320, 640, 480 },
	{ 0, 0, 320, 240 },
	{ 320, 0, 640, 240 },
	{ 0, 240, 320, 480 },
	{ 320, 240, 640, 480 },
	{ 0, 0, 0, 0 }
};

// Address: 0x001EBFE0
ScreenVertex g_fadeQuad[2] = {
	{ 0.0f, 0.0f, 0xffffffff, 0.0f, 0.0f, 0.0f },
	{ 640.0f, 480.0f, 0xffffffff, 0.0f, 1.0f, 1.0f }
};
