/* JSRF Decompilation: JSRF/TargetSprite.cpp
Object 0x00104E00-0x001052B0: the action CTargetSprite (vtable 0x001D1F58, 16 slots; the
exception handler 0x00189978 serves its constructor).

Evidence for the edges. The previous object (vtable 0x001D1F18, NumberCounter) ends with
its scalar deleting destructor 0x00104DE0-0x00104DFD; 0x00104E00 is a constructor that
stores the vtable 0x001D1F58 (handler 0x00189978). It is followed by the destructor
0x00104EE0 (only a store of the vtable and a jump to the base destructor), the placement
helper 0x00104EF0 (jump table 0x00105038), the scalar deleting destructor 0x00105050
(slot 0) and DrawListDefault (slot 3, 0x00105070, with a movzx byte table at 0x001052C0 and
a jump table at 0x001052B4). Slot 1 is the base no-op. The next object starts at
0x001052D0.

The sprite model is drawn at the screen position of the camera target of the owner's player
(projected by CMGameGL slot 0x90), moved by the same placement as CPlayerSprite (whole
screen, two halves, or quarters), with the material of its texture tinted (0xFFB40000)
while it is drawn at 0.7 or more of the way.
*/

#include <string.h>
#include "TargetSprite.hpp"
#include "Files.hpp"

// Address: 0x00104E00
// Status: matching
CTargetSprite::CTargetSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->getParentAction();
	memset(this->files, 0, sizeof(this->files));
	this->animation = NULL;
	this->secondOffset_MAYBE.x = 0.0f;
	this->secondOffset_MAYBE.y = 0.0f;
	this->secondOffset_MAYBE.z = 0.0f;
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 1220.0f;
	for (int i = 0; i < 3; i++) {
		this->files[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFB + i);
		if (this->files[i] != NULL) {
			this->files[i]->flags &= ~1;
			this->files[i]->drawMode = 5;
		}
	}
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x2C);
	this->quadSlot_MAYBE = 0;
	this->player = 0;
}

// Address: 0x00105050
// Status: matching
// CTargetSprite::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00105070
// Status: matching
// Frame 0x14: the 0xFFB40000 tint is a second dword of the `material` array, stored between the
// two CMGameGL calls. `material` is declared at function scope: declared in the `front` block,
// the second +0x1B8 call loads [parent+0x1030] before g_pMGameGLInterface and the tint store.
// Passes 0, 3, 5 and 8 draw the model at the projected camera target when the owner
// shows it (bit 0x200 of its word at 0x16AC) and the target is in front of the camera;
// passes 2 and 7 sort the action in front.
void CTargetSprite::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)this->getParentAction();
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(owner->cameraId);
	DWORD material[2];
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		if (*(UINT *)((BYTE *)owner + 0x16AC) & 0x200) {
			this->player = camera->GetPlayerCursor();
			CActBase * parent = camera->m_lpParent;
			if (parent != NULL && *(DWORD *)((BYTE *)parent + 0x1020) != 0) {
				BOOL front = FALSE;
				float position[3];
				PushIdentityMatrix();
				g_pMGameGLInterface->SetProjection(camera->finalFov, 1.0f, 4000.0f);
				LookAt(camera->unknown0x44, camera->unknown0x5C, camera->unknown0x7C);
				TransformVertex(position, (float *)((BYTE *)parent + 0x1024));
				if (position[2] > 1.0f) {
					front = TRUE;
				}
				g_pMGameGLInterface->projectHomogeneous(this->screen, (D3DVECTOR *)position);
				g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
				PopMatrix();
				if (front) {
					g_pMGameGLInterface->SetDepthBias(-25.0f);
					PushIdentityMatrix();
					SetTranslateTransformedCoord(&this->offset.x);
					this->PlaceSprite(position);
					position[2] = 0.0f;
					SetTranslateTransformedCoord(position);
					float ratio = 1.0f - *(float *)((BYTE *)parent + 0x1034) / *(float *)((BYTE *)parent + 0x1038);
					if (ratio >= 0.7f) {
						g_pMGameGLInterface->GetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->files[*(UINT *)((BYTE *)parent + 0x1030)] + 0xC) + 0xC) + 0x10), 1, &material[0]);
						material[1] = 0xFFB40000;
						g_pMGameGLInterface->SetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->files[*(UINT *)((BYTE *)parent + 0x1030)] + 0xC) + 0xC) + 0x10), 1, material[1]);
					}
					this->files[*(UINT *)((BYTE *)parent + 0x1030)]->Draw(this->animation, ratio);
					if (ratio >= 0.7f) {
						g_pMGameGLInterface->SetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->files[*(UINT *)((BYTE *)parent + 0x1030)] + 0xC) + 0xC) + 0x10), 1, material[0]);
					}
					PopMatrix();
					g_pMGameGLInterface->SetDepthBias(0.0f);
				}
			}
		}
		break;
	case 2:
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}

// Address: 0x00104EE0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CTargetSprite::~CTargetSprite() {
}

// Address: 0x00104EF0
// Status: matching
// Where the sprite goes, from the camera target on the screen (screen) in the
// 640x480 frame: the offset to the middle of the player's own view with one to
// four cameras, scaled to the draw space (the same as CPlayerSprite::PlaceSprite).
// out[2] is cleared once after the switch; VC7 copies that store into every
// return path. Writing it in each path (or gotos to shared tails) makes VC7
// keep the zero in edx and store and compare through it.
void CTargetSprite::PlaceSprite(float * out) {
	switch (g_lpActMan->GetGlobal((eGLOBAL)12)) {
	case 4:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 2:
			out[0] = this->screen[0] * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		case 3:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 3:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			out[1] = this->screen[1] * -0.2f;
			break;
		case 2:
			out[0] = (this->screen[0] - 160.0f) * 0.2f;
			out[1] = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 2:
		switch (this->player) {
		case 0:
			out[0] = this->screen[0] * 0.2f;
			break;
		case 1:
			out[0] = (this->screen[0] - 320.0f) * 0.2f;
			break;
		}
		if (this->screen[1] < 240.0f) {
			out[1] = (this->screen[1] + this->screen[1] - 240.0f) * -0.1f;
		} else {
			out[1] = ((this->screen[1] - 240.0f) + (this->screen[1] - 240.0f) + 240.0f) * -0.1f;
		}
		break;
	default:
		out[0] = this->screen[0] * 0.1f;
		out[1] = this->screen[1] * -0.1f;
		break;
	}
	out[2] = 0.0f;
}

// 0x00105050 is the scalar deleting destructor (slot 0), generated with the destructor.
