/* JSRF Decompilation: JSRF/Event/PlayerCameraModes.cpp
Object 0x000A2820-0x000A506F: PlayerCamera without its
Exec0Default: destructor, Exec1Default, the draw function, the helpers of the
camera modes, the constructor and the scalar deleting destructor, and the
camera's data.

PlayerCamera keeps a mode (field mode, 0 to 14). Three tables of member
functions select per mode what runs when the mode is entered (g_modeEnterFunctions),
in Exec0Default (g_modeExec0Functions) and in Exec1Default (cameraModeFunctions).

*/

#include "PlayerCameraModes.hpp"
#include "../CMusashi.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"

// Evaluates x twice, as the original does (EnterMode7 calls AngleDiff
// again for the result)
#define ABS(x) ((x) < 0 ? -(x) : (x))

// Vector copies go through pointers (the original forms both addresses
// first, then copies the three components)
// Layout: stand-in (a one-line helper that only orders the address computations of a vector copy)
inline void CopyVector(D3DVECTOR * dst, D3DVECTOR * src) {
	*dst = *src;
}

// Easing out over the progress t of a blend: 1 - (1 - t)^2
#define EASE_OUT(t) (1.0f - (1.0f - (t)) * (1.0f - (t)))


// Layout: stand-in (a second view of the boost quad vertices cast over their real type)
#define QUAD1C ((BoostQuadVertexView *)g_boostQuadVertices)
extern __declspec(align(8)) ScreenQuadVertex g_boostBlendVertices[4];
extern ScreenQuadVertex g_fadeOverlayVertices[3];
// Layout: stand-in (the fade quad reached one vertex into a three-vertex array declared over the data before it)
#define g_fadeOverlayQuad (g_fadeOverlayVertices + 1)
extern float g_boostBumpMatrix[];

extern BOOL  g_lighting;
extern DWORD g_specularEnable;
extern BOOL  g_alphaBlendEnabled;
extern DWORD g_textureOps[4];
extern int   g_texIndex;
extern int   g_texIndexPerStage[4];

extern CQuadBatch * g_quadBatch;
// Layout: stand-in (a macro that casts g_quadBatch to the type it already has)
#define OVERLAY_COM ((CQuadBatch *)g_quadBatch)



// Address: 0x000A4D80
// Status: matching
PlayerCamera::PlayerCamera(CActBase * parent, eACTID index, eACTFLAG bitfieldValue, PlayerSetup * setup) :
	CDrawBase(parent, index, bitfieldValue) {
	this->viewportIndex = setup->screenIndex_MAYBE;
	this->mode = 15;
	new CSunFlareSpawner(this, eACTID_NOTINDEXED, (eACTFLAG)0, 0);
	this->textOverlayID_MAYBE = MakeWindow(this);
	SetWindowPartFlags(this->textOverlayID_MAYBE, ~g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), FALSE);
	SetWindowPartFlags(this->textOverlayID_MAYBE, g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), TRUE);
	this->PlaceBehindPlayer(&this->pos, &this->target);
	this->eyePushedIn = 0;
	this->cameraHeight = 0.0f;
	this->eyeDistanceXZ = 1.0f;
	this->framesWithoutWall = 0;
	this->lockOnYaw = 0;
	this->boostTexture0 = g_lpActMan->m_depthBufferKey0_MAYBE;
	this->boostTexture1 = g_lpActMan->m_depthBufferKey1_MAYBE;
	this->miscFile = FileGet(eFILETYPE_MISC, 0, 0, 0);
	PushIdentityMatrix();
	g_pMGameGLInterface->SetProjection(0x2AAA, 1.0f, 20.0f);
	g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[0].x, &g_boostQuadVertices[0].x, 2.45f);
	g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[1].x, &g_boostQuadVertices[1].x, 2.45f);
	g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[2].x, &g_boostQuadVertices[2].x, 2.45f);
	g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[3].x, &g_boostQuadVertices[3].x, 2.45f);
	this->quadMesh.vertices = (BYTE *)g_boostQuadVertices;
	this->quadMesh.vertexCount = 4;
	this->quadMesh.flags = 0x202;
	this->quadMesh.stride = sizeof(BoostQuadVertex);
	this->quadMesh.indices = g_boostQuadIndices;
	this->quadMesh.indexCount = 6;
	this->drawInterface_MAYBE = (CDrawFactory *)g_drawFactory;
	this->drawInterface_MAYBE->CreateEntryList(1, 0, &this->quadList);
	this->drawInterface_MAYBE->createChild(1, 0, &this->quadDrawer_MAYBE);
	this->quadEntry = this->quadList->MakeEntryFromMesh(0x202, &this->quadMesh, 0);
	PopMatrix();
	this->boostFrame = 0;
	for (int i = 0; i < 4; i++) {
		this->fadeColour[i] = 0.0f;
		this->fadeTarget[i] = 0.0f;
	}
	this->overlay = 0;
	this->fadeDone = 1;
	this->fadeStep = 0.0166666675f;
	this->m_SomeActID = (eACTID)((CPlayer *)this->getParentAction())->controllerIndex;
	this->hasKeptYaw = 0;
}

// Address: 0x000A2820
// Status: matching
PlayerCamera::~PlayerCamera() {
	this->quadList->FreeEntry(this->quadEntry);
	this->quadList->Release();
	this->quadDrawer_MAYBE->ClearVertices();
	this->quadDrawer_MAYBE->Release();
	this->drawInterface_MAYBE = NULL;
}

// Copies the camera position and target into the draw state, with the angle and
// distance between them. The members are named at each use: a pointer local for
// fpCameraPos changes the schedule (the original's ebx/edi are the vDist
// arguments, which VC7 reuses for the offset-0 reads).
// Address: 0x000A28B0
// Status: matching
void PlayerCamera::Exec1Default() {
	if (cameraModeFunctions[this->mode] != NULL) {
		(this->*cameraModeFunctions[this->mode])();
	}
	this->cameraPosition[0] = this->trackingCameraPos.x;
	this->cameraPosition[1] = this->trackingCameraPos.y;
	this->cameraPosition[2] = this->trackingCameraPos.z;
	this->cameraTarget[0] = this->fpCameraPos.x;
	this->cameraTarget[1] = this->fpCameraPos.y;
	this->cameraTarget[2] = this->fpCameraPos.z;
	this->cameraFov = this->finalFov;
	this->cameraRoll = this->finalRoll;
	this->viewYaw = xyToAngle(this->fpCameraPos.x - this->trackingCameraPos.x, this->fpCameraPos.z - this->trackingCameraPos.z);
	this->eyeDistance = vDist(&this->fpCameraPos, &this->trackingCameraPos);
}


extern PlayerCameraModeFunc cameraModeFunctions[15];

// The boost effect of the camera: while the player boosts (and mission flag
// 0x80 is set) two textures are rendered alternately (phase 0x13) and blended
// back with the fade quads (phase 0x14).
// The MUSASHI target is read again at each use (a local keeps it in ebx and
// rotates the registers of the whole function: 1 in ebx, 0 in edi); the mission
// flag is a mask test (`test al,al; jns`); phase 0x13 calls setViewport in
// each branch (the pushes stay in the branches) and reads the blend state only
// inside the overlay test.
// Address: 0x000A2960
// Status: matching
// Quality: stand-in (the frame says a table used here is declared aligned; which of three, and by how much, is not known)
void PlayerCamera::DrawListDefault(unsigned phase) {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DRECT * viewport;
	switch (phase) {
	case 0x13:
		if (player->boostTimer <= 0 || (getMissionFlags5Inverted() & 0x80) == 0 || !player->movementStateInSomeRange()) {
			this->boostFrame = 0;
			this->boostFade = 0.0f;
			this->boostAlpha = 0xFF;
			if (g_texIndex != -1) {
				g_texIndex = -1;
				g_pMGameGLInterface->setRenderTargetFromArray(-1);
			}
			g_pMGameGLInterface->setViewport(&this->m_Viewport);
		} else {
			this->boostFrame++;
			if ((this->boostFrame & 1) == 0) {
				int index = g_textureSlots.getTexIndex(this->boostTexture1);
				if (g_texIndex != index) {
					g_texIndex = g_textureSlots.getTexIndex(this->boostTexture1);
					g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(this->boostTexture1));
				}
			} else {
				int index = g_textureSlots.getTexIndex(this->boostTexture0);
				if (g_texIndex != index) {
					g_texIndex = g_textureSlots.getTexIndex(this->boostTexture0);
					g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(this->boostTexture0));
				}
			}
			g_lpActMan->ClearScreen();
			g_pMGameGLInterface->setViewport(NULL);
		}
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		LookAt(this->cameraPosition, this->cameraTarget, this->cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)this->cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)this->cameraPosition);
		g_lightStack.ApplyPartLights(0);
		g_lpActMan->DrawChildren();
		break;
	case 0x14:
		viewport = &this->m_Viewport;
		g_pMGameGLInterface->setViewport(viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		if (player->boostTimer > 0 && (getMissionFlags5Inverted() & 0x80) != 0 && player->movementStateInSomeRange()) {
			if (this->boostFrame == 1) {
				PushIdentityMatrix();
				QUAD1C[0].x = (float)viewport->x1;
				QUAD1C[0].y = (float)this->m_Viewport.y1;
				QUAD1C[1].x = (float)this->m_Viewport.x2;
				QUAD1C[1].y = (float)this->m_Viewport.y1;
				QUAD1C[2].x = (float)viewport->x1;
				QUAD1C[2].y = (float)this->m_Viewport.y2;
				QUAD1C[3].x = (float)this->m_Viewport.x2;
				QUAD1C[3].y = (float)this->m_Viewport.y2;
				g_pMGameGLInterface->SetProjection(0x2AAA, 1.0f, 20.0f);
				g_pMGameGLInterface->UnprojectHomogeneous(&QUAD1C[0].x, &QUAD1C[0].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&QUAD1C[1].x, &QUAD1C[1].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&QUAD1C[2].x, &QUAD1C[2].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&QUAD1C[3].x, &QUAD1C[3].x, 2.45f);
				PopMatrix();
				g_boostBlendVertices[0].x = (float)viewport->x1;
				g_boostBlendVertices[0].y = (float)this->m_Viewport.y1;
				g_boostBlendVertices[1].x = (float)this->m_Viewport.x2;
				g_boostBlendVertices[1].y = (float)this->m_Viewport.y1;
				g_boostBlendVertices[2].x = (float)viewport->x1;
				g_boostBlendVertices[2].y = (float)this->m_Viewport.y2;
				g_boostBlendVertices[3].x = (float)this->m_Viewport.x2;
				g_boostBlendVertices[3].y = (float)this->m_Viewport.y2;
			}
			g_pMGameGLInterface->SetAddressMode(1, 0);
			this->quadList->FreeEntry(this->quadEntry);
			if (this->boostAlpha > 0x3C) {
				this->boostFade = this->boostFade + 0.0018f;
			}
			QUAD1C[0].u0 = this->boostFade;
			QUAD1C[0].v0 = this->boostFade;
			QUAD1C[1].u0 = 1.0f - this->boostFade;
			QUAD1C[1].v0 = this->boostFade;
			QUAD1C[2].u0 = this->boostFade;
			QUAD1C[2].v0 = 1.0f - this->boostFade;
			QUAD1C[3].u0 = 1.0f - this->boostFade;
			QUAD1C[3].v0 = 1.0f - this->boostFade;
			this->quadEntry = this->quadList->MakeEntryFromMesh(0x202, &this->quadMesh, 0);
			PushIdentityMatrix();
			if (g_lighting != 0) {
				g_lighting = 0;
				g_pMGameGLInterface->setLighting(0);
			}
			if (g_specularEnable != 0) {
				g_specularEnable = 0;
				g_pMGameGLInterface->setSpecularEnable(0);
			}
			if (g_alphaBlendEnabled != 0) {
				g_alphaBlendEnabled = 0;
				g_pMGameGLInterface->setAlphaBlendEnabled(0);
			}
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex((UINT)this->miscFile)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex((UINT)this->miscFile);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex((UINT)this->miscFile));
			}
			if (g_texIndexPerStage[1] != g_textureSlots.getTexIndex(this->boostTexture1)) {
				g_texIndexPerStage[1] = g_textureSlots.getTexIndex(this->boostTexture1);
				g_pMGameGLInterface->setTextureByIndex(1, g_textureSlots.getTexIndex(this->boostTexture1));
			}
			if (g_lpMusashi->pixelShaders[9]->SelectPixelShader() >= 0) {
				g_pMGameGLInterface->SetBumpEnvMatrix(1, (DWORD *)g_boostBumpMatrix);
				g_pMGameGLInterface->SetProjection(0x2AAA, 1.0f, 20.0f);
				if (this->boostFrame != 1) {
					this->quadList->DrawBufferEntry(this->quadEntry);
				}
				g_lpMusashi->pixelShaders[9]->DeselectPixelShader();
			}
			PopMatrix();
			PushIdentityMatrix();
			if (g_lighting != 0) {
				g_lighting = 0;
				g_pMGameGLInterface->setLighting(0);
			}
			if (g_specularEnable != 0) {
				g_specularEnable = 0;
				g_pMGameGLInterface->setSpecularEnable(0);
			}
			if (this->boostFrame < 0x8C) {
				this->boostAlpha = this->boostAlpha - 4;
			} else {
				this->boostAlpha = this->boostAlpha + 4;
			}
			if (this->boostAlpha < 0x80) {
				this->boostAlpha = 0x80;
			}
			if (this->boostAlpha > 0xFF) {
				this->boostAlpha = 0xFF;
			}
			g_boostBlendVertices[0].colour = this->boostAlpha << 24 | 0xFFFFFF;
			g_boostBlendVertices[1].colour = this->boostAlpha << 24 | 0xFFFFFF;
			g_boostBlendVertices[2].colour = this->boostAlpha << 24 | 0xFFFFFF;
			g_boostBlendVertices[3].colour = this->boostAlpha << 24 | 0xFFFFFF;
			if (this->boostFrame == 1) {
				if (g_alphaBlendEnabled != 0) {
					g_alphaBlendEnabled = 0;
					g_pMGameGLInterface->setAlphaBlendEnabled(0);
				}
			} else if (g_alphaBlendEnabled != 1) {
				g_alphaBlendEnabled = 1;
				g_pMGameGLInterface->setAlphaBlendEnabled(1);
			}
			this->quadDrawer_MAYBE->SetScale(1.45f, 1.0f);
			g_pMGameGLInterface->SetAddressMode(0, 0);
			if (g_textureOps[0] != 6) {
				g_textureOps[0] = 6;
				g_pMGameGLInterface->setTextureOps(0, 6);
			}
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->boostTexture0)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->boostTexture0);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->boostTexture0));
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			this->quadDrawer_MAYBE->DrawQuad(g_boostBlendVertices, 0);
			if (g_textureOps[0] != 2) {
				g_textureOps[0] = 2;
				g_pMGameGLInterface->setTextureOps(0, 2);
			}
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetAddressMode(0, 1);
			PopMatrix();
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			g_pMGameGLInterface->SetAddressMode(1, 1);
		}
		if ((this->overlay & 0xFF000000) != 0) {
			BOOL blend = g_alphaBlendEnabled;
			if (g_alphaBlendEnabled != 1) {
				g_alphaBlendEnabled = 1;
				g_pMGameGLInterface->setAlphaBlendEnabled(1);
			}
			g_fadeOverlayQuad[0].colour = this->overlay;
			g_fadeOverlayQuad[1].colour = this->overlay;
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			OVERLAY_COM->SetScale(2.0f, 0);
			OVERLAY_COM->DrawQuad(g_fadeOverlayQuad, 1);
			OVERLAY_COM->SetScale(5.0f, 0);
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
		}
		g_lpActMan->DrawChildren();
		break;
	}
}

// Slot 15: not in this object's code; folded into the identical body at
// 0x000B3DE0 (a virtual call of slot 3).
// Layout: stand-in (a virtual defined inline outside the class, behind its users, for where it is emitted)
inline void PlayerCamera::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}


// The set-up of the camera that rides on the player: the eye behind and above,
// the target above the player.
// Address: 0x000A32B0
// Status: matching
void PlayerCamera::PlaceBehindPlayer(D3DVECTOR * eye, D3DVECTOR * target) {
	CPlayer * player = (CPlayer *)this->getParentAction();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	RotateY(player->angleY);
	PushMatrix();
	SetTranslateTransformed(0.0f, 14.0f, 0.0f);
	TransformVertex(&target->x, NULL);
	PopMatrix();
	PushMatrix();
	SetTranslateTransformed(0.0f, 18.0f, -38.0f);
	TransformVertex(&eye->x, NULL);
	PopMatrix();
	PopMatrix();
	this->roll = 0;
	this->cameraHeight = 0.0f;
	this->fov = 0x3555;
}

// The chase camera: like ChaseCamera, but the eye is placed on the line from
// the player to the old eye, 33 to 38 away, and rises with the player.
// Address: 0x000A3360
// Status: matching
void PlayerCamera::ChaseCameraKeepDistance(D3DVECTOR * eye, D3DVECTOR * target) {
	D3DVECTOR newTarget;
	D3DVECTOR out;
	D3DVECTOR newEye;
	D3DVECTOR dir;
	D3DVECTOR offset;
	float baseY;
	float dist;
	CPlayer * player = (CPlayer *)this->getParentAction();
	if (player->position.y + 5.0f < player->groundY) {
		baseY = player->position.y;
	} else {
		baseY = player->groundY;
	}
	dist = DistanceXZ(&this->pos.x, &player->position.x);
	if (dist > 38.0f) {
		dist = 38.0f;
	} else if (dist < 33.0f) {
		dist = 33.0f;
	}
	dir.x = this->pos.x - player->position.x;
	dir.y = 0.0f;
	dir.z = this->pos.z - player->position.z;
	vNormalized(&dir, &dir);
	newEye.x = dir.x * dist + player->position.x;
	newEye.z = dir.z * dist + player->position.z;
	newTarget.x = newEye.x - dir.x * 38.0f;
	newTarget.z = newEye.z - dir.z * 38.0f;
	offset.y = player->position.y - (player->groundY + 20.0f);
	if (offset.y > 0.0f) {
		offset.y = offset.y + 18.0f;
	} else {
		offset.y = 18.0f;
	}
	offset.x = 0.0f;
	offset.z = 0.0f;
	PushMatrix();
	SetTranslateTransformed(player->position.x, baseY, player->position.z);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	TransformVertex(&out.x, &offset.x);
	PopMatrix();
	eye->x = newEye.x;
	eye->y = out.y;
	eye->z = newEye.z;
	offset.y = player->position.y - (player->groundY + 10.0f);
	if (offset.y > 0.0f) {
		offset.y = offset.y + 14.0f;
	} else {
		offset.y = 14.0f;
	}
	offset.x = 0.0f;
	offset.z = 0.0f;
	PushMatrix();
	SetTranslateTransformed(player->position.x, baseY, player->position.z);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	TransformVertex(&out.x, &offset.x);
	PopMatrix();
	target->x = newTarget.x;
	target->y = out.y;
	target->z = newTarget.z;
	this->fov = TurnAngle(this->fov, 0x3555, 0xB6);
	this->roll = TurnAngle(this->roll, 0, 0xB6);
}

// Eye and target of the camera of the player on a wall run or hanging (verticalGrind set) or
// not: like ChaseCamera with other offsets behind the player. With verticalGrind set the
// offset behind is built from the state of the player (x from railSide, y from the sign of
// slopeAngle) and the eye turns by 0x222 or, when the angle is over 0x1555, by 0x555.
// Address: 0x000A35E0
// Status: matching
void PlayerCamera::WallCamera(D3DVECTOR * eye, D3DVECTOR * target) {
	UINT fov = g_cameraFov;
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR behind;
	int angle;
	int to;
	PushMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	if (player->verticalGrind != 0) {
		RotateY(player->grindYaw);
		D3DVECTOR offset = g_verticalGrindEyeOffset;
		offset.y = (int)player->slopeAngle < 0 ? 35.0f : -20.0f;
		offset.x = player->railSide != 0 ? 15.0f : -15.0f;
		TransformVertex(&behind.x, &offset.x);
		TransformVertex(&target->x, &g_verticalGrindTargetOffset.x);
		angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
		to = ATan(behind.x - target->x, behind.z - target->z);
		if (ABS(AngleDiff(angle, to)) > 0x1555) {
			angle = TurnAngle(angle, to, 0x555);
		} else {
			angle = TurnAngle(angle, to, 0x222);
		}
	} else {
		RotateX(player->angleX);
		RotateZ(player->angleZ);
		RotateY(player->angleY + 0x8000);
		TransformVertex(&behind.x, &g_wallEyeOffset.x);
		TransformVertex(&target->x, &g_playerTargetOffset.x);
		angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
		to = ATan(behind.x - target->x, behind.z - target->z);
		angle = TurnAngle(angle, to, 0x111);
	}
	PopMatrix();
	DistanceXZ(&this->pos.x, &target->x);
	float dist = DistanceXZ(&behind.x, &target->x);
	dist = Approach(this->eyeDistanceXZ, dist, 0.462962955f);
	if (dist < 33.0f) {
		dist = 33.0f;
	} else if (dist > 38.0f) {
		dist = 38.0f;
	}
	eye->x = Sin(angle) * dist + target->x;
	eye->y = behind.y;
	eye->z = Cos(angle) * dist + target->z;
	this->fov = TurnAngle(this->fov, fov, 0xB6);
	this->roll = TurnAngle(this->roll, 0, 0xB6);
}

// The target of MUSASHI at 0x570, read again at each use.


// Address: 0x000A3890
// Status: matching
// Eye and target of the chase camera (mode 4): the eye turns towards the
// point behind the player and keeps its distance between 33 and 38 (the
// literals g_cameraMinDist and g_cameraMaxDist).
void PlayerCamera::ChaseCamera(D3DVECTOR * eye, D3DVECTOR * target) {
	D3DVECTOR offset = g_chaseEyeOffset;
	UINT fov = g_chaseFov;
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR behind;
	PushMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	RotateY(player->angleY + 0x8000);
	TransformVertex(&behind.x, &offset.x);
	TransformVertex(&target->x, &g_playerTargetOffset.x);
	PopMatrix();
	int angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
	int to = ATan(behind.x - target->x, behind.z - target->z);
	angle = TurnAngle(angle, to, 0x111);
	DistanceXZ(&this->pos.x, &target->x);
	float dist = DistanceXZ(&behind.x, &target->x);
	dist = Approach(this->eyeDistanceXZ, dist, 0.462962955f);
	if (dist < 33.0f) {
		dist = 33.0f;
	} else if (dist > 38.0f) {
		dist = 38.0f;
	}
	eye->x = Sin(angle) * dist + target->x;
	eye->y = behind.y;
	eye->z = Cos(angle) * dist + target->z;
	this->fov = TurnAngle(this->fov, fov, 0xB6);
	if (player->wallOnNegativeX != 0) {
		this->roll = TurnAngle(this->roll, 0x4000, 0xB6);
	} else {
		this->roll = TurnAngle(this->roll, -0x4000, 0xB6);
	}
}

// Address: 0x000A3A70
// Status: matching
// Exec0Default of modes 0: the camera animation alsoCurrentPlayerFiles[2 +
// animationIndex] played around the player; mode 3 follows when it ends.
void PlayerCamera::ExecMode0() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CameraBlock in;
	CameraBlock out;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->someAngleYZ);
	RotateZ(player->someAngleXY);
	RotateY(player->someAngleXZ + 0x8000);
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.direction.x = 0.0f;
	in.direction.y = 0.0f;
	in.direction.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	void * file = player->alsoCurrentPlayerFiles[this->animationIndex + 2];
	if (file != NULL) {
		SampleCameraAnim(&in, (CameraAnim *)file, (float)floor(this->animationFrame), &out);
		if (AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.2f, 1)) {
			player->cameraMode = 3;
		}
	} else {
		out = in;
		player->cameraMode = 3;
	}
	PopMatrix();
	this->trackingCameraPos.x = out.position.x;
	this->trackingCameraPos.y = out.position.y;
	this->trackingCameraPos.z = out.position.z;
	this->fpCameraPos.x = out.direction.x;
	this->fpCameraPos.y = out.direction.y;
	this->fpCameraPos.z = out.direction.z;
	this->finalFov = out.fov;
	this->finalRoll = out.roll;
}

// Address: 0x000A3BD0
// Status: matching
// Exec0Default of mode 1: the camera animation alsoCurrentPlayerFiles[0].
void PlayerCamera::ExecMode1() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CameraBlock in;
	CameraBlock out;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->someAngleYZ);
	RotateZ(player->someAngleXY);
	RotateY(player->someAngleXZ + 0x8000);
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.direction.x = 0.0f;
	in.direction.y = 0.0f;
	in.direction.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	void * file = player->alsoCurrentPlayerFiles[0];
	if (file != NULL) {
		SampleCameraAnim(&in, (CameraAnim *)file, this->animationFrame, &out);
		AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.0f, 1);
	} else {
		out = in;
		player->cameraMode = 3;
	}
	PopMatrix();
	this->trackingCameraPos.x = out.position.x;
	this->trackingCameraPos.y = out.position.y;
	this->trackingCameraPos.z = out.position.z;
	this->fpCameraPos.x = out.direction.x;
	this->fpCameraPos.y = out.direction.y;
	this->fpCameraPos.z = out.direction.z;
	this->finalFov = out.fov;
	this->finalRoll = out.roll;
}

// Address: 0x000A3D10
// Status: matching
// Exec0Default of mode 2: the camera animation alsoCurrentPlayerFiles[1].
void PlayerCamera::ExecMode2() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CameraBlock in;
	CameraBlock out;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->someAngleYZ);
	RotateZ(player->someAngleXY);
	RotateY(player->someAngleXZ + 0x8000);
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.direction.x = 0.0f;
	in.direction.y = 0.0f;
	in.direction.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	void * file = player->alsoCurrentPlayerFiles[1];
	if (file != NULL) {
		SampleCameraAnim(&in, (CameraAnim *)file, this->animationFrame, &out);
		AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.0f, 1);
	} else {
		out = in;
		player->cameraMode = 3;
	}
	PopMatrix();
	this->trackingCameraPos.x = out.position.x;
	this->trackingCameraPos.y = out.position.y;
	this->trackingCameraPos.z = out.position.z;
	this->fpCameraPos.x = out.direction.x;
	this->fpCameraPos.y = out.direction.y;
	this->fpCameraPos.z = out.direction.z;
	this->finalFov = out.fov;
	this->finalRoll = out.roll;
}

// Address: 0x000A3E50
// Status: matching
// Quality: stand-in (the yaw read as an int through a cast of the fifth entry of halfpipeAirYaws)
// Entering mode 6: keeps the yaw, height and distance of the current eye
// and of the point g_halfpipeAirEyeOffset behind the player, to blend between them.
void PlayerCamera::EnterMode6() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR p;
	D3DVECTOR from;
	D3DVECTOR to;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	RotateY(*(int *)&player->halfpipeAirYaws[4] + 0x8000);
	TransformVertex(&p.x, &g_halfpipeAirEyeOffset.x);
	PopMatrix();
	from.x = this->trackingCameraPos.x - player->position.x;
	from.z = this->trackingCameraPos.z - player->position.z;
	to.x = p.x - player->position.x;
	to.z = p.z - player->position.z;
	this->mode6YawFrom = ATan(from.x, from.z);
	this->mode6YawTo = ATan(to.x, to.z);
	this->mode6HeightFrom = this->trackingCameraPos.y - player->position.y;
	this->mode6HeightTo = p.y - player->position.y;
	this->mode6DistFrom = DistanceXZ(&player->position.x, &this->trackingCameraPos.x);
	this->mode6DistTo = DistanceXZ(&player->position.x, &p.x);
	this->mode6Blend = 0.0f;
}

// Address: 0x000A3F70
// Status: matching
// Quality: stand-in (three locals hold the same eased factor, for the three stack slots)
// Exec1Default of mode 6: blends yaw, height and distance from the values
// EnterMode6 kept, easing out (1 - (1 - t)^2) over 60 frames.
// Each blend has its own factor local, each initialized with the whole
// EASE_OUT expression: VC7 computes it once (fld st(0), fmulp) and stores it
// to three slots (fst x2, fstp). One factor variable, copies of it, or a
// float[3] are propagated into one slot; the results go in new locals (the
// factors updated in place get other slots).
void PlayerCamera::UpdateMode6() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	float tYaw = EASE_OUT(this->mode6Blend);
	float tDist = EASE_OUT(this->mode6Blend);
	float tHeight = EASE_OUT(this->mode6Blend);
	int yaw = (int)(AngleDiff(this->mode6YawFrom, this->mode6YawTo) * tYaw) + this->mode6YawFrom;
	float dist = (this->mode6DistTo - this->mode6DistFrom) * tDist + this->mode6DistFrom;
	float height = (this->mode6HeightTo - this->mode6HeightFrom) * tHeight + this->mode6HeightFrom;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	TransformVertex(&this->fpCameraPos.x, &g_halfpipeAirTargetOffset.x);
	PopMatrix();
	D3DVECTOR base;
	CopyVector(&base, &player->position);
	base.y += height;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&base.x);
	RotateY(yaw);
	TranslateZ(dist);
	TransformVertex(&this->trackingCameraPos.x, NULL);
	PopMatrix();
	this->mode6Blend += 0.0166666675f;
	if (this->mode6Blend > 1.0f) {
		this->mode6Blend = 1.0f;
	}
	CopyVector(&this->pos, &this->trackingCameraPos);
	CopyVector(&this->target, &this->fpCameraPos);
}

// Address: 0x000A4100
// Status: matching
// Entering mode 7: of the two points g_handplantEyeOffset left and right of the
// player (turned by handplantFacing +- 60 degrees, on the player's slope
// handplantAngleX/handplantAngleZ), takes the one whose side the eye is on. Pitch and
// roll put the plane through the player, that point and the eye flat; the
// yaws and distances of the eye and of that point are blended by
// UpdateMode7.
void PlayerCamera::EnterMode7() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR left;
	D3DVECTOR right;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->handplantAngleX);
	RotateZ(player->handplantAngleZ);
	PushMatrix();
	RotateY(player->handplantFacing + 0x3555);
	TransformVertex(&left.x, &g_handplantEyeOffset.x);
	PopMatrix();
	PushMatrix();
	RotateY(player->handplantFacing - 0x3555);
	TransformVertex(&right.x, &g_handplantEyeOffset.x);
	PopMatrix();
	PopMatrix();
	D3DVECTOR toLeft;
	D3DVECTOR toRight;
	D3DVECTOR toEye;
	toLeft.x = left.x - player->position.x;
	toLeft.y = left.y - player->position.y;
	toLeft.z = left.z - player->position.z;
	toRight.x = right.x - player->position.x;
	toRight.y = right.y - player->position.y;
	toRight.z = right.z - player->position.z;
	toEye.x = this->trackingCameraPos.x - player->position.x;
	toEye.y = this->trackingCameraPos.y - player->position.y;
	toEye.z = this->trackingCameraPos.z - player->position.z;
	D3DVECTOR normalLeft;
	D3DVECTOR normalRight;
	vVecProd(&normalLeft, &toLeft, &toEye);
	vVecProd(&normalRight, &toRight, &toEye);
	int pitchLeft = -ATan(-normalLeft.z, normalLeft.y);
	int rollLeft = ATan(-normalLeft.x, FSqrt(normalLeft.y * normalLeft.y + normalLeft.z * normalLeft.z));
	int pitchRight = -ATan(-normalRight.z, normalRight.y);
	int rollRight = ATan(-normalRight.x, FSqrt(normalRight.y * normalRight.y + normalRight.z * normalRight.z));
	D3DVECTOR eyeLeft;
	D3DVECTOR eyeRight;
	D3DVECTOR leftFlat;
	D3DVECTOR rightFlat;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(pitchLeft);
	RotateZ(rollLeft);
	InverseMatrix();
	TransformVertex(&eyeLeft.x, &this->trackingCameraPos.x);
	TransformVertex(&leftFlat.x, &left.x);
	PopMatrix();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(pitchRight);
	RotateZ(rollRight);
	InverseMatrix();
	TransformVertex(&eyeRight.x, &this->trackingCameraPos.x);
	TransformVertex(&rightFlat.x, &right.x);
	PopMatrix();
	int eyeYawLeft = ATan(eyeLeft.x, eyeLeft.z);
	int eyeYawRight = ATan(eyeRight.x, eyeRight.z);
	float dist = vDist(&player->position, &this->trackingCameraPos);
	int yawLeft = ATan(leftFlat.x, leftFlat.z);
	int yawRight = ATan(rightFlat.x, rightFlat.z);
	int diffLeft = ABS(AngleDiff(eyeYawLeft, yawLeft));
	int diffRight = ABS(AngleDiff(eyeYawRight, yawRight));
	if (diffLeft < diffRight) {
		this->mode7Pitch = pitchLeft;
		this->mode7Roll = rollLeft;
		this->mode7YawFrom = eyeYawLeft;
		this->mode7YawTo = yawLeft;
		this->mode7DistFrom = dist;
		this->mode7DistTo = vDist(&player->position, &left);
	} else {
		this->mode7Pitch = pitchRight;
		this->mode7Roll = rollRight;
		this->mode7YawFrom = eyeYawRight;
		this->mode7DistFrom = dist;
		this->mode7YawTo = yawRight;
		this->mode7DistTo = vDist(&player->position, &right);
	}
	this->mode7Blend = 0.0f;
}

// Address: 0x000A44E0
// Status: matching
// Exec1Default of mode 7: blends the eye from where it was to the point
// EnterMode7 chose, in the tilted plane, over 60 frames.
void PlayerCamera::UpdateMode7() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	float t = 1.0f - this->mode7Blend;
	t = 1.0f - t * t;
	int yaw = (int)(AngleDiff(this->mode7YawFrom, this->mode7YawTo) * t) + this->mode7YawFrom;
	float dist = (this->mode7DistTo - this->mode7DistFrom) * t + this->mode7DistFrom;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	PushMatrix();
	RotateX(player->handplantAngleX);
	RotateZ(player->handplantAngleZ);
	TransformVertex(&this->fpCameraPos.x, &g_handplantTargetOffset.x);
	PopMatrix();
	PushMatrix();
	RotateX(this->mode7Pitch);
	RotateZ(this->mode7Roll);
	RotateY(yaw);
	TranslateZ(dist);
	TransformVertex(&this->trackingCameraPos.x, NULL);
	PopMatrix();
	PopMatrix();
	this->mode7Blend += 0.0166666675f;
	if (this->mode7Blend > 1.0f) {
		this->mode7Blend = 1.0f;
	}
	CopyVector(&this->pos, &this->trackingCameraPos);
	CopyVector(&this->target, &this->fpCameraPos);
}

// Address: 0x000A4640
// Status: matching
// Exec1Default of mode 10: the target is 14 above the player; the eye is
// chosen by the player's cameraRegionMode (a fixed point, the point on a plane,
// an offset from the player, or a blend to a fixed point over
// cameraRegionDuration seconds).
void PlayerCamera::UpdateMode10() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CopyVector(&this->target, &player->position);
	switch (player->cameraRegionMode) {
	case 0:
		this->target.y += 14.0f;
		CopyVector(&this->pos, &player->cameraRegionPosition);
		break;
	case 1:
		this->target.y += 14.0f;
		DistanceToPlane((float *)&this->pos, (float *)&this->target, (float *)player->cameraRegionSettings);
		break;
	case 2:
		CopyVector(&this->pos, &player->position);
		this->target.y += 14.0f;
		vAdd(&this->pos, &player->cameraRegionPosition);
		break;
	case 3: {
		this->target.y += 14.0f;
		float t = 1.0f - this->mode10Blend;
		t = 1.0f - t * t;
		this->pos.x = (player->cameraRegionPosition.x - this->mode10EyeFrom.x) * t + this->mode10EyeFrom.x;
		this->pos.y = (player->cameraRegionPosition.y - this->mode10EyeFrom.y) * t + this->mode10EyeFrom.y;
		this->pos.z = (player->cameraRegionPosition.z - this->mode10EyeFrom.z) * t + this->mode10EyeFrom.z;
		if (player->cameraRegionDuration != 0.0f) {
			this->mode10Blend += 1.0f / (player->cameraRegionDuration * 60.0f);
		} else {
			this->mode10Blend += 0.0166666675f;
		}
		if (this->mode10Blend > 1.0f) {
			this->mode10Blend = 1.0f;
		}
		break;
	}
	}
	CopyVector(&this->fpCameraPos, &this->target);
	CopyVector(&this->trackingCameraPos, &this->pos);
}

// Address: 0x000A4840
// Status: matching
// Exec1Default of mode 11: the target is 14 above the player; the eye stays.
void PlayerCamera::UpdateMode11() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CopyVector(&this->target, &player->position);
	this->target.y += 14.0f;
	CopyVector(&this->fpCameraPos, &this->target);
}

// Address: 0x000A4890
// Status: matching
// Entering mode 14 (first person): the eye moves to the player's head (14
// above the position); pitch and yaw start from the direction to the
// current eye.
void PlayerCamera::EnterFirstPerson() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	RotateY(player->angleY);
	SetTranslateTransformed(0.0f, 14.0f, 0.0f);
	TransformVertex(&this->fpCameraPos.x, NULL);
	PopMatrix();
	D3DVECTOR d;
	d.x = this->pos.x - this->fpCameraPos.x;
	d.y = this->pos.y - this->fpCameraPos.y;
	d.z = this->pos.z - this->fpCameraPos.z;
	this->fpPitchBase = ATan(d.y, FSqrt(d.x * d.x + d.z * d.z));
	this->fpCamPitch = 0;
	this->fpCamYaw = ATan(d.x, d.z);
	this->fpDistFrom = vDist(&this->fpCameraPos, &this->pos);
	this->fpDistTo = 1.0f;
	this->fpBlend = 0.0f;
	this->fpPosDistance = vDist(&this->target, &this->pos);
	this->fpPhase = 0;
	this->fpPitchInput = 0;
	this->fpYawInput = 0;
}

// Address: 0x000A49C0
// Status: matching
// Exec1Default of mode 14: first moves the eye into the head (phase 0),
// then turns it with the right stick of the player state (phase 1). The
// pitch springs back to level when the stick is released.
void PlayerCamera::UpdateFirstPerson() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction()->m_lpParent;
	switch (this->fpPhase) {
	case 0:
		this->fpBlend += 0.0833333358f;
		if (this->fpBlend > 1.0f) {
			this->fpBlend = 1.0f;
			this->fpPhase = 1;
		}
		break;
	case 1:
		this->fpPitchInput = (int)(state->rightStickY * -318.566681f);
		if (this->fpPitchInput != 0) {
			this->fpCamPitch += this->fpPitchInput;
			if (this->fpCamPitch < -0x2AAA) {
				this->fpCamPitch = -0x2AAA;
			}
			if (this->fpCamPitch > 0x2AAA) {
				this->fpCamPitch = 0x2AAA;
			}
		} else {
			if (this->fpCamPitch > 0) {
				this->fpCamPitch -= 0x13E;
				if (this->fpCamPitch < 0) {
					this->fpCamPitch = 0;
				}
			}
			if (this->fpCamPitch < 0) {
				this->fpCamPitch += 0x13E;
				if (this->fpCamPitch > 0) {
					this->fpCamPitch = 0;
				}
			}
		}
		this->fpYawInput = (int)(state->rightStickX * 318.566681f);
		this->fpCamYaw += this->fpYawInput;
		break;
	}
	float t = 1.0f - this->fpBlend;
	t = 1.0f - t * t;
	float dist = (this->fpDistTo - this->fpDistFrom) * t + this->fpDistFrom;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->fpCameraPos.x);
	RotateY(this->fpCamYaw);
	RotateX(this->fpCamPitch + this->fpPitchBase);
	D3DVECTOR v;
	v.x = 0.0f;
	v.y = 0.0f;
	v.z = dist;
	TransformVertex(&this->trackingCameraPos.x, &v.x);
	v.z = this->fpPosDistance;
	TransformVertex(&this->pos.x, &v.x);
	PopMatrix();
}

// Address: 0x000A4B80
// Status: matching
// Shows the overlays of the mission flags and hides the others.
void PlayerCamera::ShowFlagOverlays() {
	SetWindowPartFlags(this->textOverlayID_MAYBE, ~g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), FALSE);
	SetWindowPartFlags(this->textOverlayID_MAYBE, g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), TRUE);
}

// Address: 0x000A4BD0
// Status: matching
void PlayerCamera::KeepViewYaw() {
	if (this->hasKeptYaw == 0) {
		this->keptYaw = this->viewYaw;
		this->hasKeptYaw = 1;
	}
}

// Address: 0x000A4C00
// Status: matching
UINT PlayerCamera::GetPlayerCursor() {
	return this->viewportIndex;
}

// Address: 0x000A4C10
// Status: matching
void PlayerCamera::SetViewportRect(D3DRECT * viewport) {
	g_pMGameGLInterface->setViewport(viewport);
}

// Address: 0x000A4C30
// Status: matching
// Quality: stand-in (the float step taken as an int and stored through an int cast of the member)
// Starts a fade to the colour (A8R8G8B8) with the step per frame. The step
// is a float (the constructor sets 1/60); CPlayer::SetCameraFade_MAYBE forwards it
// as an int, so its bits are stored.
void PlayerCamera::SetFade_MAYBE(UINT colour, int step) {
	this->fadeDone = 0;
	this->fadeTarget[0] = (colour >> 24) * (1.0f / 255.0f);
	this->fadeTarget[1] = ((colour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->fadeTarget[2] = ((colour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->fadeTarget[3] = (colour & 0xFF) * (1.0f / 255.0f);
	*(int *)&this->fadeStep = step;
}

// Address: 0x000A4CF0
// Status: matching
// Symbol: ?packVec4@PlayerCamera@@QAEKPAUD3DVECTOR4@@@Z
// Clamps the four channels to 0..1 and packs them as A8R8G8B8.
DWORD PlayerCamera::packVec4(D3DVECTOR4 * v) {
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

// Slot 12: not in this object's code; folded into the empty Nop1Arg.
// Layout: stand-in (a virtual defined inline outside the class, behind its users, for where it is emitted)
inline void PlayerCamera::DrawListFreezeCam(unsigned) {
}

// Address: 0x000A5050
// Status: matching
// PlayerCamera::`scalar deleting destructor', generated with the vtable.


// Address: 0x002153A0
D3DVECTOR g_chaseEyeOffset = { 0.0f, 20.0f, 25.0f };

// Address: 0x002153AC
UINT g_chaseFov = 0x3555;

// Address: 0x002153B0
D3DVECTOR g_wallEyeOffset = { 0.0f, 25.0f, 25.0f };

// Address: 0x002153BC
D3DVECTOR g_verticalGrindEyeOffset = { 0.0f, 0.0f, 25.0f };

// Address: 0x002153C8
D3DVECTOR g_verticalGrindTargetOffset = { 0.0f, 0.0f, 5.0f };

// Address: 0x002153D4
UINT g_cameraFov = 0x3555;

// Address: 0x002153D8
UINT g_spareFov_MAYBE = 0x3555;

// Address: 0x002153DC
D3DVECTOR g_playerTargetOffset = { 0.0f, 14.0f, 0.0f };

// Address: 0x002153E8
D3DVECTOR g_lockOnOffsets[2] = { { 0.0f, 18.0f, -33.0f }, { 0.0f, 14.0f, 33.0f } };

// Address: 0x00215400
D3DVECTOR g_graffitiOffsets[2] = { { 0.0f, 18.0f, -33.0f }, { 0.0f, 14.0f, 33.0f } };

// Address: 0x00215418
D3DVECTOR g_halfpipeAirEyeOffset = { 0.0f, 0.0f, 20.0f };

// Address: 0x00215424
D3DVECTOR g_halfpipeAirTargetOffset = { 0.0f, 14.0f, 0.0f };

// Address: 0x00215430
D3DVECTOR g_handplantEyeOffset = { 0.0f, 5.0f, 33.0f };

// Address: 0x0021543C
D3DVECTOR g_handplantTargetOffset = { 0.0f, 14.0f, 0.0f };

// Address: 0x00215448
float g_boostBumpMatrix[4] = { 0.8f, 0, 0, 0.8f };

// Address: 0x00215458
BoostQuadVertex g_boostQuadVertices[4] = {
	{ 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 16.0f },
	{ 640.0f, 0.0f, 1.0f, 1.0f, 0.0f, 128.0f, 16.0f },
	{ 0.0f, 480.0f, 1.0f, 0.0f, 1.0f, 0.0f, 112.0f },
	{ 640.0f, 480.0f, 1.0f, 1.0f, 1.0f, 128.0f, 112.0f }
};

// Address: 0x002154C8
ScreenQuadVertex g_boostBlendVertices[4] = {
	{ 0.0f, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f, 64.0f },
	{ 640.0f, 0.0f, 0xFFFFFFFF, 0.0f, 512.0f, 64.0f },
	{ 0.0f, 480.0f, 0xFFFFFFFF, 0.0f, 0.0f, 448.0f },
	{ 640.0f, 480.0f, 0xFFFFFFFF, 0.0f, 512.0f, 448.0f }
};

// Address: 0x00215528
WORD g_boostQuadIndices[6] = { 0, 1, 2, 1, 3, 2 };

// Address: 0x00215534
PlayerCameraModeFunc g_modeEnterFunctions[15] = {
	&PlayerCamera::EnterAnimation,
	&PlayerCamera::EnterAnimation,
	&PlayerCamera::EnterMode2,
	&PlayerCamera::EnterChase,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::EnterMode6,
	&PlayerCamera::EnterMode7,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::EnterLockOn,
	&PlayerCamera::EnterMode10,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::EnterMode12,
	&PlayerCamera::EnterGraffiti,
	&PlayerCamera::EnterFirstPerson
};

// Address: 0x00215570
PlayerCameraModeFunc g_modeExec0Functions[15] = {
	&PlayerCamera::ExecMode0,
	&PlayerCamera::ExecMode1,
	&PlayerCamera::ExecMode2,
	&PlayerCamera::QueryStage,
	&PlayerCamera::QueryStage,
	&PlayerCamera::QueryStage,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::QueryStage,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::QueryStage,
	&PlayerCamera::Nop0Arg
};

extern PlayerCameraModeFunc cameraModeFunctions[15];
// Address: 0x002155AC
PlayerCameraModeFunc cameraModeFunctions[15] = {
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::ExecMoving,
	&PlayerCamera::ExecMoving,
	&PlayerCamera::ExecMoving,
	&PlayerCamera::UpdateMode6,
	&PlayerCamera::UpdateMode7,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::ExecMoving,
	&PlayerCamera::UpdateMode10,
	&PlayerCamera::UpdateMode11,
	&PlayerCamera::Nop0Arg,
	&PlayerCamera::ExecMoving,
	&PlayerCamera::UpdateFirstPerson
};

// Address: 0x002155E8
// Layout: stand-in (the screen sizes 640, 480 and their halves and quarters written in hex)
D3DRECT g_viewportsByPlayerCount[5][4] = { { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } }, { { 0, 0, 0x280, 0x1e0 }, { 0, 0, 0x280, 0x1e0 }, { 0, 0, 0x280, 0x1e0 }, { 0, 0, 0x280, 0x1e0 } }, { { 0, 0, 0x140, 0x1e0 }, { 0x140, 0, 0x280, 0x1e0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } }, { { 0, 0, 0x140, 0xf0 }, { 0x140, 0, 0x280, 0xf0 }, { 0xa0, 0xf0, 0x1e0, 0x1e0 }, { 0, 0, 0, 0 } }, { { 0, 0, 0x140, 0xf0 }, { 0x140, 0, 0x280, 0xf0 }, { 0, 0xf0, 0x140, 0x1e0 }, { 0x140, 0xf0, 0x280, 0x1e0 } } };

// Address: 0x00215728
// Layout: stand-in (the first row is 0x18 bytes no code reads; the quad is the two rows behind it, at a multiple of 32)
ScreenQuadVertex g_fadeOverlayVertices[3] = {
	{ 0.0f, 0.0f, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f, 0.0f },
	{ 640.0f, 480.0f, 0xFFFFFFFF, 0.0f, 1.0f, 1.0f }
};
