/* JSRF Decompilation: JSRF/PopupSpriteDraw.cpp
Object 0x00106390-0x00106B8F: the action CPopupSprite (vtable 0x001D1FD8, 16 slots; the
exception handler 0x001899B8 serves its constructor).

Evidence for the edges. The previous object (vtable 0x001D1F98, CTickGauge) ends with its
scalar deleting destructor 0x00106370-0x0010638D; 0x00106390 is the destructor of the next
class (only a store of the vtable 0x001D1FD8 and a jump to the base destructor), followed by
Exec0Default (slot 1, 0x001063A0, jump table 0x00106564), two small members (0x00106580,
0x00106590), the placement helper 0x001065C0 (jump table 0x0010678C), the constructor
0x001067A0 (which stores the vtable; handler 0x001899B8), the scalar deleting destructor
0x001068C0 (slot 0) and DrawListDefault (slot 3, 0x001068E0, with a jump table at 0x00106B74
and a byte table at 0x00106B80). The functions that follow (0x00106B90 on) are free functions.

The sprite (a 2D model and an animation of the game files, type SPRNORM) is drawn at the screen
position of a point (the camera target of the owner's player, or a position given to the
constructor), moved by a placement that depends on the number of cameras. It grows from ten
times its size to its own (state 2), plays its animation in a loop (3) and shrinks away
again (5). The constants of the object follow the vtable in .rdata (160.0f at 0x001D1D40 is
shared with CPlayerSprite; 0.45f and 0.03f at 0x001D2018 and 0x001D201C).
*/

#include "PopupSprite.hpp"
#include "LightStack.hpp"

// Address: 0x001068E0
// Status: matching
// Passes 0, 3, 5 and 8 draw the sprite at the projected point when it is in front of the camera,
// while the owner shows it (bit 0x40000 of its word at 0x16AC) or the flags ask for it (bit 30);
// the tint is applied to the material of its texture while it is drawn. Passes 2 and 7 sort the
// action in front. A sprite that follows a target (bit 31 clear) ends when the owner no longer
// has the window.
void CPopupSprite::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	HudCameraView * camera = (HudCameraView *)g_lpActMan->GetAction(owner->cameraId);
	if (this->state != 6) {
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (!(this->flags & 0x80000000) && owner->IsSpriteOn(this->m_ActID) == 0) {
				this->state = 6;
				return;
			}
			if ((*(UINT *)((BYTE *)owner + 0x16AC) & 0x40000) || (this->flags & 0x40000000)) {
				if (this->sprite != NULL) {
					BOOL front = FALSE;
					float position[3];
					PushIdentityMatrix();
					g_pMGameGLInterface->SetProjection(camera->projection, 1.0f, 4000.0f);
					LookAt(camera->position, camera->target, camera->angle);
					TransformVertex(position, &this->position.x);
					if (position[2] > 1.0f) {
						front = TRUE;
					}
					g_pMGameGLInterface->projectHomogeneous(this->screen, (D3DVECTOR *)position);
					PopMatrix();
					g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
					if (front) {
						g_pMGameGLInterface->SetDepthBias(-25.0f);
						LightSettings light = *g_lightStack.ptrIntoArray1;
						light.lightDirection1.x = 0.0f;
						light.lightDirection1.y = 0.0f;
						light.lightDirection1.z = 1.0f;
						light.fogEnable = FALSE;
						light.lightColour = 0xFFFFFF;
						light.ambient = 0xFFFFFF;
						g_lightStack.PushPart();
						g_lightStack.SetPart(&light);
						g_lightStack.ApplyPartLights(FALSE);
						PushIdentityMatrix();
						SetTranslateTransformedCoord(&this->offset.x);
						this->PlaceSprite(position);
						SetTranslateTransformedCoord(position);
						Scale(this->scale, this->scale, 1.0f);
						if (this->alpha > 0.0f) {
							*(float *)((BYTE *)this->sprite + 0x58) = this->alpha;
							g_pMGameGLInterface->SetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->sprite + 0xC) + 0xC) + 0x30), 1, this->colour);
							this->sprite->Draw(this->animation, this->frame);
							g_pMGameGLInterface->SetMaterialPart(*(int *)(*(BYTE **)(*(BYTE **)((BYTE *)this->sprite + 0xC) + 0xC) + 0x30), 1, 0xFFFFD600);
							*(float *)((BYTE *)this->sprite + 0x58) = -1.0f;
						}
						g_lightStack.PopPart();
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
}
