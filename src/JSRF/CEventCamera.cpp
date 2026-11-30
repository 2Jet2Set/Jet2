/* JSRF Decompilation: JSRF/CEventCamera.cpp
Object 0x000239D0-0x0002423F: CEventCamera (vtable 0x001C4C88, id 0x1DDC), the
camera and screen fade of an event: the setters CEventPlayer calls on it, the
update (slot 4) and draw (slot 6) of the event states, and the constructor.

Evidence for the edges. The previous function, CEventPlayer::exec (0x00023790),
ends at 0x000239C9; ~CEventCamera has its own EH block (0x00186D48, not the
0x00186D36 of CEventPlayer::LoadEvent), and an object boundary falls here
(U005/U006 in docs/generated/objects.md). The next object is Event (Event):
compiling CEventCamera, Event and CFadeManager as one unit puts the first
function defined (the constructor, defined first here) at the end of the whole
unit, where the original has each class's constructor and scalar deleting
destructor at the end of its own run, so the three are objects of their own.

The constructor is defined first: VC7 emits the first function that stores
the vtable after the rest of the object (with the scalar deleting destructor
0x00024220), the destructor stays first. Slot 5 (Exec1Event) calls slot 4.
*/

#include "CEventCamera.hpp"
#include "CStageRegions.hpp"
#include "CTextureSlots.hpp"

// Address: 0x00024150
// Status: matching
CEventCamera::CEventCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused) :
	CDrawBase(lpParent, ActID, ActFlag) {
	memset(&this->reserved_MAYBE, 0, 0x19 * sizeof(DWORD));
	this->fov = 0x3555;
	new CSunFlareSpawner(this, eACTID_NOTINDEXED, (eACTFLAG)0, 0x64);
	PauseAllSounds(1);
	memset(&this->from, 0, sizeof(D3DVECTOR));
	memset(&this->to, 0, sizeof(D3DVECTOR));
	this->to.y = 1.0f;
}

// Address: 0x000239D0
// Status: matching
CEventCamera::~CEventCamera() {
	PauseAllSounds(0);
}

// Address: 0x00023A30
// Status: matching
void CEventCamera::SetFrom(D3DVECTOR * point) {
	this->from.x = point->x;
	this->from.y = point->y;
	this->from.z = point->z;
}

// Address: 0x00023A60
// Status: matching
void CEventCamera::SetTo(D3DVECTOR * point) {
	this->to.x = point->x;
	this->to.y = point->y;
	this->to.z = point->z;
}

// Address: 0x00023A90
// Status: matching
void CEventCamera::SetAngle(int newAngle) {
	this->angle = newAngle;
}

// Address: 0x00023AA0
// Status: matching
void CEventCamera::SetFov(int newFov) {
	this->fov = newFov;
}

// Address: 0x00023AB0
// Status: matching
void CEventCamera::SetUseFrom(int newUseFrom) {
	this->useFrom = newUseFrom;
}

// Address: 0x00023AC0
// Status: matching
void CEventCamera::SetDrawChildren(int newDrawChildren) {
	this->drawChildren = newDrawChildren;
}

// Address: 0x00023AD0
// Status: matching
// Sets the colour at once (A8R8G8B8).
void CEventCamera::SetColour(UINT newColour) {
	this->done = 1;
	this->colour[0] = (newColour >> 24) * (1.0f / 255.0f);
	this->colour[1] = ((newColour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->colour[2] = ((newColour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->colour[3] = (newColour & 0xFF) * (1.0f / 255.0f);
	this->packed = newColour;
}

// Address: 0x00023B90
// Status: matching
// Sets the colour to fade to (A8R8G8B8) and the step per frame.
void CEventCamera::StartColourFade(UINT targetColour, float step) {
	this->done = 0;
	this->target[0] = (targetColour >> 24) * (1.0f / 255.0f);
	this->target[1] = ((targetColour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->target[2] = ((targetColour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->target[3] = (targetColour & 0xFF) * (1.0f / 255.0f);
	this->speed = step;
}

// Clamps the four channels to 0..1 and packs them as A8R8G8B8: the same code as PlayerCamera::packVec4,
// into which the linker folds it.
DWORD CEventCamera::packVec4(D3DVECTOR4 * v) {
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
// Status: matching
void CEventCamera::Exec0Event() {
	this->copySomeVectors();
	this->unknown0x44[0] = this->from.x;
	this->unknown0x44[1] = this->from.y;
	this->unknown0x44[2] = this->from.z;
	this->unknown0x5C[0] = this->to.x;
	this->unknown0x5C[1] = this->to.y;
	this->unknown0x5C[2] = this->to.z;
	this->unknown0x74 = this->fov;
	this->unknown0x7C = this->angle;
	if (this->done == 0) {
		int reached = 0;
		for (int i = 0; i < 4; i++) {
			if (this->colour[i] == this->target[i]) {
				reached++;
			}
			if (this->colour[i] < this->target[i]) {
				this->colour[i] += this->speed;
				if (this->colour[i] >= this->target[i]) {
					this->colour[i] = this->target[i];
					reached++;
				}
			}
			if (this->colour[i] > this->target[i]) {
				this->colour[i] -= this->speed;
				if (this->colour[i] <= this->target[i]) {
					this->colour[i] = this->target[i];
					reached++;
				}
			}
		}
		if (reached == 4) {
			this->done = 1;
		}
		this->packed = this->packVec4((D3DVECTOR4 *)this->colour);
	}
}

// Address: 0x00023F10
// Status: matching
void CEventCamera::Exec1Event() {
	this->Exec0Event();
}

// Address: 0x00023F20
// Status: matching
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
			g_quadBatch->SetScale(1.51f, 0);
			g_quadBatch->DrawQuad(g_fadeQuad, 1);
			g_quadBatch->SetScale(5.0f, 0);
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
		}
		break;
	case 0x13: {
		D3DVECTOR * to = &this->to;
		D3DVECTOR * from = &this->from;
		if (this->to.x == this->from.x && this->to.y == this->from.y && this->to.z == this->from.z) {
			to->x += 1.0f;
		}
		g_pMGameGLInterface->setViewport(&g_viewports[this->viewport]);
		g_pMGameGLInterface->SetProjection(this->fov, 1.5f, 5000.0f);
		LookAt(&from->x, &to->x, this->angle);
		if (this->useFrom) {
			g_stageRegions.UpdateVisibleRegions(from);
		} else {
			g_stageRegions.UpdateVisibleRegions(&farAway);
		}
		g_lightStack.LoadLightSettings((D3DVECTOR *)&this->unknown0x44);
		g_lightStack.ApplyPartLights(FALSE);
		g_textureSlots.SetKey100Index(g_lightStack.ptrIntoArray1->key100Index);
		g_textureSlots.SetKey101Index(g_lightStack.ptrIntoArray1->key101Index);
		break;
	}
	default:
		return;
	}
	if (this->drawChildren != 0) {
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00024220
// Status: matching
// CEventCamera::`scalar_deleting_destructor', generated with the vtable of
// the constructor.

// Address: 0x001EBF20
D3DRECT g_viewports[12] = {
	{ 0, 0, 0x280, 0x1e0 },
	{ 0, 0, 0x280, 0x1e0 },
	{ 0, 0, 0x280, 0xf0 },
	{ 0, 0xf0, 0x280, 0x1e0 },
	{ 0, 0, 0x280, 0xa0 },
	{ 0, 0xa0, 0x280, 0x140 },
	{ 0, 0x140, 0x280, 0x1e0 },
	{ 0, 0, 0x140, 0xf0 },
	{ 0x140, 0, 0x280, 0xf0 },
	{ 0, 0xf0, 0x140, 0x1e0 },
	{ 0x140, 0xf0, 0x280, 0x1e0 },
	{ 0, 0, 0, 0 }
};

// Address: 0x001EBFE0
ScreenVertex g_fadeQuad[2] = {
	{ 0.0f, 0.0f, 0xffffffff, 0.0f, 0.0f, 0.0f },
	{ 640.0f, 480.0f, 0xffffffff, 0.0f, 1.0f, 1.0f }
};

extern CQuadBatch * g_quadBatch;
