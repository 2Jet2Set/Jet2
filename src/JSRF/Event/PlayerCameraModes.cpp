/* PlayerCamera's modes (0 to 14) and drawing. Each mode has a function for when it's entered (g_modeEnterFunctions),
for Exec0Default (g_modeExec0Functions) and for Exec1Default (cameraModeFunctions). */

#include "PlayerCameraModes.hpp"
#include "../CMusashi.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Player/PlayerTick.hpp"
#include "../Input/PadHost.hpp"
#include "../../MUSASHI/MGameGL.hpp"

// Evaluates x twice
#define ABS(x) ((x) < 0 ? -(x) : (x))

inline void CopyVector(D3DVECTOR * dst, D3DVECTOR * src) {
	*dst = *src;
}

#define EASE_OUT(t) (1.0f - (1.0f - (t)) * (1.0f - (t)))

extern __declspec(align(8)) ScreenQuadVertex g_boostBlendVertices[4];
extern ScreenQuadVertex g_fadeOverlayVertices[3];
#define g_fadeOverlayQuad (g_fadeOverlayVertices + 1)
extern float g_boostBumpMatrix[];

extern BOOL  g_lighting;
extern DWORD g_specularEnable;
extern BOOL  g_alphaBlendEnabled;
extern DWORD g_textureOps[4];
extern int   g_texIndex;
extern int   g_texIndexPerStage[4];

extern CQuadBatch * g_quadBatch;

// The Boost Effect setting whose shaders are ready in this stage. Until then a boost is drawn without it, or the
// screen would be black.
static int s_boostReady;

// Address: 0x000A4D80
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
	this->drawInterface_MAYBE = g_drawFactory;
	this->drawInterface_MAYBE->CreateEntryList(1, 0, &this->quadList);
	this->drawInterface_MAYBE->createChild(1, 0, &this->quadDrawer_MAYBE);
	this->quadEntry = this->quadList->MakeEntryFromMesh(0x202, &this->quadMesh, 0);
	PopMatrix();
	this->boostFrame = 0;
	s_boostReady = -1;
	for (int i = 0; i < 4; i++) {
		this->fadeColour[i] = 0.0f;
		this->fadeTarget[i] = 0.0f;
	}
	this->overlay = 0;
	this->fadeDone = 1;
	this->fadeStep = 0.0166666675f;
	this->m_SomeActID = (eACTID)((CPlayer *)this->getParentAction())->controllerIndex;
	this->hasKeptYaw = 0;
	TickRateConvert(*(const void * const *)this);
}

// Address: 0x000A2820
extern "C" void HostFreeCamEnd(void);   // host/input.cpp
PlayerCamera::~PlayerCamera() {
	if (this->viewportIndex == 0) HostFreeCamEnd();   // port
	this->quadList->FreeEntry(this->quadEntry);
	this->quadList->Release();
	this->quadDrawer_MAYBE->ClearVertices();
	this->quadDrawer_MAYBE->Release();
	this->drawInterface_MAYBE = NULL;
}

// Address: 0x000A28B0
// Runs the mode, then copies the camera into the draw state
static void FreeCamera(PlayerCamera * camera);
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
	FreeCamera(this);
}

// Free camera (F9 or left bumper by default, host/input.cpp). The left stick flies, the right stick or mouse looks,
// the triggers go up and down, and A or B is four times faster. The player gets no input meanwhile
// (CPlayerInput.cpp).
extern "C" int HostFreeCam(void);
extern "C" void HostFreeCamTake(void);
extern "C" int HostMouseTurn(int pad, int * yaw, int * pitch);

// Spectator camera (/spectate, Mission/NetRace.cpp): behind the watched player, turning with them. The right stick or
// mouse looks around.
BOOL NetRaceWatchView(D3DVECTOR * at, int * angleY);
static void WatchCamera(PlayerCamera * camera) {
	static bool on;
	static int yaw, round, pitch;
	D3DVECTOR at;
	int angle;
	if (!NetRaceWatchView(&at, &angle)) {
		on = false;
		return;
	}
	if (!on) on = true, yaw = angle, round = 0, pitch = 0x440;
	const Inputs & in = g_inputs[g_activeController_MAYBE < 4 ? g_activeController_MAYBE : 0];
	auto dead = [](float v) { return v > -0.2f && v < 0.2f ? 0.0f : v; };
	int mouseYaw = 0, mousePitch = 0;
	HostMouseTurn(0, &mouseYaw, &mousePitch);
	yaw += (int)((float)(short)(angle - yaw) * 0.06f * g_tickStep);
	round += (int)(dead(in.rStickX2) * 0x1C0 * g_tickStep) + mouseYaw;
	pitch += (int)(dead(in.rStickY1) * 0x120 * g_tickStep) + mousePitch;
	if (pitch > 0x3000) pitch = 0x3000;
	if (pitch < -0x1000) pitch = -0x1000;
	int turn = yaw + round;
	D3DVECTOR ahead = { Sin(turn) * Cos(pitch), -Sin(pitch), Cos(turn) * Cos(pitch) };
	at.y += 14.0f;   // the same view as PlaceBehindPlayer
	camera->cameraPosition[0] = at.x - ahead.x * 38.2f, camera->cameraPosition[1] = at.y - ahead.y * 38.2f, camera->cameraPosition[2] = at.z - ahead.z * 38.2f;
	camera->cameraTarget[0] = at.x, camera->cameraTarget[1] = at.y, camera->cameraTarget[2] = at.z;
	camera->viewYaw = turn;
	camera->eyeDistance = 38.2f;
}

static void FreeCamera(PlayerCamera * camera) {
	static bool on;
	static D3DVECTOR eye;
	static int yaw, pitch;
	if (camera->viewportIndex != 0) return;
	HostFreeCamTake();
	if (!HostFreeCam()) {
		on = false;
		WatchCamera(camera);
		return;
	}
	if (!on) {
		on = true;
		eye.x = camera->cameraPosition[0], eye.y = camera->cameraPosition[1], eye.z = camera->cameraPosition[2];
		yaw = (int)camera->viewYaw;
		pitch = 0;
	}
	const Inputs & in = g_inputs[g_activeController_MAYBE < 4 ? g_activeController_MAYBE : 0];
	auto dead = [](float v) { return v > -0.2f && v < 0.2f ? 0.0f : v; };
	float lx = dead(in.lStickX), ly = dead(in.lStickY), rx = dead(in.rStickX2), ry = dead(in.rStickY1);
	int mouseYaw = 0, mousePitch = 0;
	HostMouseTurn(0, &mouseYaw, &mousePitch);
	yaw += (int)(rx * 0x1C0 * g_tickStep) + mouseYaw;
	pitch += (int)(ry * 0x120 * g_tickStep) + mousePitch;
	if (pitch > 0x3C00) pitch = 0x3C00;
	if (pitch < -0x3C00) pitch = -0x3C00;
	float speed = (in.heldButtonMask & 0xC ? 24.0f : 6.0f) * g_tickStep;
	D3DVECTOR ahead = { Sin(yaw) * Cos(pitch), -Sin(pitch), Cos(yaw) * Cos(pitch) };
	eye.x += (ahead.x * -ly + Sin(yaw + 0x4000) * lx) * speed;
	eye.y += (ahead.y * -ly + in.rTrigger - in.lTrigger) * speed;
	eye.z += (ahead.z * -ly + Cos(yaw + 0x4000) * lx) * speed;
	camera->cameraPosition[0] = eye.x, camera->cameraPosition[1] = eye.y, camera->cameraPosition[2] = eye.z;
	camera->cameraTarget[0] = eye.x + ahead.x * 100.0f, camera->cameraTarget[1] = eye.y + ahead.y * 100.0f, camera->cameraTarget[2] = eye.z + ahead.z * 100.0f;
	camera->cameraRoll = 0;
}

extern PlayerCameraModeFunc cameraModeFunctions[15];
void FreeLookLost(PlayerCamera * camera);

// The boost's fade runs on 60 Hz frames, or it would be four times too fast at 240 Hz. boostFrame still counts drawn
// frames, since its parity picks the texture to render into. One per screen.
static float s_boostTime[4];    // 60 Hz frames since the boost began
static float s_boostAlpha[4] = { 255.0f, 255.0f, 255.0f, 255.0f };

// The Xbox drew the scene into boostTexture0 (512x512, the picture) and boostTexture1 (128x128, the ghost under the
// ripples) on alternate frames, halving the frame rate during a boost. Here every frame goes into boostTexture0, and
// the host then shrinks it into boostTexture1 as the next frame's ghost.
extern "C" void HostShrinkScene(void * from, void * to);   // host/device.cpp

// Boost Effect set to Original: the Xbox's way, at half the frame rate
extern "C" int HostOriginalBoost(void);        // host/window.cpp
extern "C" int HostAskShaders(int on);         // host/device.cpp
extern "C" void HostBoostQuads(int on);        // host/device.cpp

// Address: 0x000A2960
// The boost effect: during a boost with mission flag 0x80 set, the scene is rendered to a texture (phase 0x13) and
// blended back with the fade quads (phase 0x14)
void PlayerCamera::DrawListDefault(unsigned phase) {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DRECT * viewport;
	switch (phase) {
	case 0x13:
		if (s_boostReady != HostOriginalBoost() || player->boostTimer <= 0 || (getMissionFlags5Inverted() & 0x80) == 0 ||
		    !player->movementStateInSomeRange()) {
			this->boostFrame = 0;
			this->boostFade = 0.0f;
			this->boostAlpha = 0xFF;
			if (g_texIndex != -1) {
				g_texIndex = -1;
				g_pMGameGLInterface->setRenderTargetFromArray(-1);
			}
			g_pMGameGLInterface->setViewport(&this->m_Viewport);
			s_boostTime[this->viewportIndex & 3] = 0.0f;
			s_boostAlpha[this->viewportIndex & 3] = 255.0f;
		} else {
			BOOL original = HostOriginalBoost();
			this->boostFrame++;
			s_boostTime[this->viewportIndex & 3] += g_tickStep;
			int index = g_textureSlots.getTexIndex(original && (this->boostFrame & 1) == 0 ? this->boostTexture1 : this->boostTexture0);
			if (g_texIndex != index) {
				g_texIndex = index;
				g_pMGameGLInterface->setRenderTargetFromArray(index);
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
	case 0x14: {
		BOOL ask = this->boostFrame == 0 && s_boostReady != HostOriginalBoost();
		viewport = &this->m_Viewport;
		g_pMGameGLInterface->setViewport(viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		if (ask) {
			HostAskShaders(TRUE);
			this->boostFrame = 2;   // the first frame has no ripple
			HostShrinkScene(g_someTextureArray[g_textureSlots.getTexIndex(this->boostTexture0)],
			                g_someTextureArray[g_textureSlots.getTexIndex(this->boostTexture1)]);
		}
		if (this->boostFrame != 0) {
			HostBoostQuads(TRUE);
			if (this->boostFrame == 1) {
				PushIdentityMatrix();
				g_boostQuadVertices[0].x = (float)viewport->x1;
				g_boostQuadVertices[0].y = (float)this->m_Viewport.y1;
				g_boostQuadVertices[1].x = (float)this->m_Viewport.x2;
				g_boostQuadVertices[1].y = (float)this->m_Viewport.y1;
				g_boostQuadVertices[2].x = (float)viewport->x1;
				g_boostQuadVertices[2].y = (float)this->m_Viewport.y2;
				g_boostQuadVertices[3].x = (float)this->m_Viewport.x2;
				g_boostQuadVertices[3].y = (float)this->m_Viewport.y2;
				g_pMGameGLInterface->SetProjection(0x2AAA, 1.0f, 20.0f);
				g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[0].x, &g_boostQuadVertices[0].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[1].x, &g_boostQuadVertices[1].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[2].x, &g_boostQuadVertices[2].x, 2.45f);
				g_pMGameGLInterface->UnprojectHomogeneous(&g_boostQuadVertices[3].x, &g_boostQuadVertices[3].x, 2.45f);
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
				this->boostFade = this->boostFade + 0.0018f * g_tickStep;
			}
			g_boostQuadVertices[0].u0 = this->boostFade;
			g_boostQuadVertices[0].v0 = this->boostFade;
			g_boostQuadVertices[1].u0 = 1.0f - this->boostFade;
			g_boostQuadVertices[1].v0 = this->boostFade;
			g_boostQuadVertices[2].u0 = this->boostFade;
			g_boostQuadVertices[2].v0 = 1.0f - this->boostFade;
			g_boostQuadVertices[3].u0 = 1.0f - this->boostFade;
			g_boostQuadVertices[3].v0 = 1.0f - this->boostFade;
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
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex((UINT)(size_t)this->miscFile)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex((UINT)(size_t)this->miscFile);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex((UINT)(size_t)this->miscFile));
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
			if (g_tickRate == 60) {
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
			} else {
				float & alpha = s_boostAlpha[this->viewportIndex & 3];
				alpha += (s_boostTime[this->viewportIndex & 3] < 0x8C ? -4.0f : 4.0f) * g_tickStep;
				if (alpha < 128.0f) alpha = 128.0f;
				if (alpha > 255.0f) alpha = 255.0f;
				this->boostAlpha = (DWORD)(alpha + 0.5f);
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
			if (!HostOriginalBoost())
				HostShrinkScene(g_someTextureArray[g_textureSlots.getTexIndex(this->boostTexture0)],
				                g_someTextureArray[g_textureSlots.getTexIndex(this->boostTexture1)]);
			HostBoostQuads(FALSE);
		}
		if (ask) {
			this->boostFrame = 0;
			s_boostReady = HostAskShaders(FALSE) ? HostOriginalBoost() : -1;
			g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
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
			g_quadBatch->SetScale(2.0f, 0);
			g_quadBatch->DrawQuad(g_fadeOverlayQuad, 1);
			g_quadBatch->SetScale(5.0f, 0);
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
		}
		g_lpActMan->DrawChildren();
		break;
	}
	}
}

inline void PlayerCamera::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000A32B0
// Places the eye behind and above the player, and the target above them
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
	FreeLookLost(this);   // free look starts over from here
}

extern "C" int HostFreeLook(void);   // host/window.cpp
extern "C" int HostCameraRecenter(void);   // host/window.cpp: 1 the view recentres (On), 0 it doesn't (Off)
extern "C" int HostStickSens(void);        // the right stick's turn rate, percent
// host/input.cpp: how far the mouse of a pad's player turned the view this tick, right and down positive. Consumed by
// the call. Returns 0 if it didn't move.
extern "C" int HostMouseTurn(int pad, int * yaw, int * pitch);

// Free look, for the right stick and the mouse. A turn moves the eye around the skater at once, and while the player
// has the view every gameplay camera keeps that side and tilt. jsrf.ini's camerarecenter says when the game takes it
// back:
// - On: FREE_LOOK_STAY frames after the last turn, the eye eases behind the skater over FREE_LOOK_BACK frames, then
//   the game's camera takes over
// - Off: only when another camera takes the eye, such as a cutscene's (FreeLookLost)
//
// One per screen (viewportIndex).
static const int FREE_LOOK_YAW_RATE = 0x1C0;     // about 150 degrees a second at full tilt
static const int FREE_LOOK_PITCH_RATE = 0x120;
static const int FREE_LOOK_PITCH_UP = -0x0C00;   // looking up, about 17 degrees
static const int FREE_LOOK_PITCH_DOWN = 0x2000;  // looking down, 45 degrees
static const float FREE_LOOK_STAY = 30.0f;       // half a second
static const float FREE_LOOK_BACK = 30.0f;       // half a second
struct FreeLook {
	int pitch;      // added to the eye's elevation; positive raises it
	int setPitch;   // the tilt that pitch eases back from
	bool fpMouse;   // the mouse set the first-person pitch, so it doesn't return to level
	bool touched;   // the player turned the view since the game last had it (for Off)
	bool held;      // yaw is valid, for camera mode heldBy
	int heldBy;
	int yaw;        // the eye's angle around the player
	float idle;     // 60 Hz frames since the last turn
	bool returning; // easing behind the skater from backFrom
	int backFrom;
};
static FreeLook s_freeLook[4];
static float FreeLookShare(const FreeLook & look);

// Another camera moved the eye, so the player's view is lost
void FreeLookLost(PlayerCamera * camera) {
	s_freeLook[camera->viewportIndex & 3].held = false;
	s_freeLook[camera->viewportIndex & 3].touched = false;
}

// A gameplay camera left the eye in place: take yaw from it again and keep the player's view
void FreeLookHandOver(PlayerCamera * camera) {
	s_freeLook[camera->viewportIndex & 3].held = false;
}

// The pad of the camera's player, 4 or more if none
static UINT CameraPad(PlayerCamera * camera) {
	CPlayerInput * state = (CPlayerInput *)camera->getParentAction()->m_lpParent;
	if (state == NULL || state->controller < 0 || state->controller >= 8) return 4;
	UINT pad = someControllerMapping[state->controller];
	// 4 means the active controller
	if (pad == 4) pad = g_activeController_MAYBE;
	return pad;
}

// The mouse's turn this tick. False if it didn't move.
static bool CameraMouse(PlayerCamera * camera, int * yaw, int * pitch) {
	*yaw = *pitch = 0;
	UINT pad = CameraPad(camera);
	return pad < 4 && HostMouseTurn((int)pad, yaw, pitch);
}

// The right stick, with a curve for fine control at small tilts (the dead zone is StickDeadZone, host/input.cpp).
// Right and down are positive. Down raises the eye to look down.
static void FreeLookStick(PlayerCamera * camera, float * x, float * y) {
	*x = *y = 0.0f;
	UINT pad = CameraPad(camera);
	if (pad >= 4) return;
	float sx = g_inputs[pad].rStickX2, sy = g_inputs[pad].rStickY1;
	float m = (float)sqrt(sx * sx + sy * sy);
	if (m <= 0.0f) return;
	float t = m > 1.0f ? 1.0f : m;
	t = 0.4f * t + 0.6f * t * t;
	*x = sx / m * t;
	*y = sy / m * t;
}

// Applies the stick's and mouse's tilt and returns their turn in yaw. False if free look is off.
static bool FreeLookInput(PlayerCamera * camera, int * yaw) {
	FreeLook & look = s_freeLook[camera->viewportIndex & 3];
	*yaw = 0;
	if (!HostFreeLook()) {
		look.pitch = 0;
		look.setPitch = 0;
		look.held = false;
		look.touched = false;
		return false;
	}
	float x, y;
	FreeLookStick(camera, &x, &y);
	x *= HostStickSens() / 100.0f;
	y *= HostStickSens() / 100.0f;
	// the mouse has no dead zone, curve or speed limit
	int mouseYaw, mousePitch;
	CameraMouse(camera, &mouseYaw, &mousePitch);
	*yaw = mouseYaw;
	if (x != 0.0f) *yaw += TickWhole(&g_cameraRest[camera->viewportIndex & 3][3], x * FREE_LOOK_YAW_RATE);
	look.pitch += mousePitch;
	if (y != 0.0f) look.pitch += TickWhole(&g_cameraRest[camera->viewportIndex & 3][4], y * FREE_LOOK_PITCH_RATE);
	if (look.pitch < FREE_LOOK_PITCH_UP) look.pitch = FREE_LOOK_PITCH_UP;
	if (look.pitch > FREE_LOOK_PITCH_DOWN) look.pitch = FREE_LOOK_PITCH_DOWN;
	if (x != 0.0f || y != 0.0f || mousePitch != 0 || mouseYaw != 0) {
		look.idle = 0.0f;
		look.setPitch = look.pitch;
		look.touched = true;
	} else if (!HostCameraRecenter() && look.touched) {
		// Off: the view stays where the player left it
		look.idle = FREE_LOOK_STAY;
	} else {
		if (look.idle < FREE_LOOK_STAY + FREE_LOOK_BACK) {
			look.idle += g_tickStep;
		}
		// ease the tilt back as the camera takes over
		float share = FreeLookShare(look);
		look.pitch = (int)(look.setPitch * (1.0f - share * share * (3.0f - 2.0f * share)));
	}
	return true;
}

// The game camera's share of the view: 0 during a turn and just after, 1 once the view has been left alone
static float FreeLookShare(const FreeLook & look) {
	float share = (look.idle - FREE_LOOK_STAY) / FREE_LOOK_BACK;
	return share < 0.0f ? 0.0f : share > 1.0f ? 1.0f : share;
}

// Turns the eye (camera->pos) about centre by the player's input. It keeps its side while the player has the view,
// then eases to the angle `behind` (FreeLookShare). Returns the share of its own turn the camera should make (0 or
// 1), and the tilt to add in pitch.
static float FreeLookMove(PlayerCamera * camera, const D3DVECTOR * centre, int behind, int * pitch) {
	FreeLook & look = s_freeLook[camera->viewportIndex & 3];
	int turn;
	*pitch = 0;
	if (!FreeLookInput(camera, &turn)) return 1.0f;
	*pitch = look.pitch;
	float share = FreeLookShare(look);
	float dx = camera->pos.x - centre->x, dz = camera->pos.z - centre->z;
	float length = (float)sqrt(dx * dx + dz * dz);
	if (length <= 0.001f) return share >= 1.0f ? 1.0f : 0.0f;
	int trail = ATan(dx, dz);
	if (!look.held || look.heldBy != camera->mode) {
		look.held = true;
		look.heldBy = camera->mode;
		look.yaw = trail;
		look.returning = false;
	}
	if (share >= 1.0f) {
		look.yaw = trail;
		look.returning = false;
	} else if (share > 0.0f) {
		if (!look.returning) {
			look.returning = true;
			look.backFrom = look.yaw;
		}
		float eased = share * share * (3.0f - 2.0f * share);
		look.yaw = look.backFrom + (int)((short)(behind - look.backFrom) * eased);
	} else {
		look.returning = false;
	}
	look.yaw += turn;
	if ((short)(look.yaw - trail) != 0) {
		camera->pos.x = Sin(look.yaw) * length + centre->x;
		camera->pos.z = Cos(look.yaw) * length + centre->z;
	}
	return share >= 1.0f ? 1.0f : 0.0f;
}

// For the chase camera, which only trails the player. Returns the tilt.
static int FreeLookTurn(PlayerCamera * camera, const D3DVECTOR * centre) {
	int pitch;
	FreeLookMove(camera, centre, ((CPlayer *)camera->getParentAction())->angleY + 0x8000, &pitch);
	return pitch;
}

// For cameras that turn the eye behind the player (rail, wall)
static float FreeLookBehind(PlayerCamera * camera, const D3DVECTOR * centre, int behind, int * pitch) {
	return FreeLookMove(camera, centre, behind, pitch);
}

// Address: 0x000A3360
// ChaseCamera, but the eye stays on the line from the player to the old eye, 33 to 38 away, and rises with the player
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
	// free look turns and tilts the eye around the player at the same distance
	int pitch = FreeLookTurn(this, &player->position);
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
	float rise = 0.0f, across = dist;
	if (pitch != 0) {
		rise = Sin(pitch) * dist;
		across = Cos(pitch) * dist;
	}
	newEye.x = dir.x * across + player->position.x;
	newEye.z = dir.z * across + player->position.z;
	newTarget.x = dir.x * (dist - 38.0f) + player->position.x;
	newTarget.z = dir.z * (dist - 38.0f) + player->position.z;
	offset.y = player->position.y - (player->groundY + 20.0f);
	if (offset.y > 0.0f) {
		offset.y = offset.y + 18.0f;
	} else {
		offset.y = 18.0f;
	}
	offset.y += rise;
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
	this->fov = TurnAngle(this->fov, 0x3555, TickWhole(&g_cameraRest[this->viewportIndex & 3][1], 0xB6));
	this->roll = TurnAngle(this->roll, 0, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], 0xB6));
}

// Scales the step by which the wall and chase cameras lead the eye. The camera then moves TickApproach(0.2) of the
// way there (ApproachVector), so this makes the two together match a 60 Hz frame. 1 at 60 Hz.
static inline float CameraLead() {
	return 0.2f * g_tickStep / TickApproach(0.2f);
}

// Address: 0x000A35E0
// Camera for wall runs and hanging (verticalGrind): ChaseCamera with other offsets. When hanging, the offset comes
// from railSide (x) and the sign of slopeAngle (y), and the eye turns by 0x222, or by 0x555 when over 0x1555 away.
void PlayerCamera::WallCamera(D3DVECTOR * eye, D3DVECTOR * target) {
	UINT fov = g_cameraFov;
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR behind;
	int angle;
	int to;
	// this camera's share of its turn while the player has the view (FreeLookBehind)
	float pull;
	int pitch;
	PushMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	if (player->verticalGrind != 0) {
		RotateY(player->grindYaw);
		D3DVECTOR offset = g_verticalGrindEyeOffset;
		offset.y = player->slopeAngle < 0 ? 35.0f : -20.0f;
		offset.x = player->railSide != 0 ? 15.0f : -15.0f;
		TransformVertex(&behind.x, &offset.x);
		TransformVertex(&target->x, &g_verticalGrindTargetOffset.x);
		pull = FreeLookBehind(this, target, ATan(behind.x - target->x, behind.z - target->z), &pitch);
		angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
		to = ATan(behind.x - target->x, behind.z - target->z);
		if (ABS(AngleDiff(angle, to)) > 0x1555) {
			angle = TurnAngle(angle, to, (int)(0x555 * CameraLead() * pull));
		} else {
			angle = TurnAngle(angle, to, (int)(0x222 * CameraLead() * pull));
		}
	} else {
		RotateX(player->angleX);
		RotateZ(player->angleZ);
		RotateY(player->angleY + 0x8000);
		TransformVertex(&behind.x, &g_wallEyeOffset.x);
		TransformVertex(&target->x, &g_playerTargetOffset.x);
		pull = FreeLookBehind(this, target, ATan(behind.x - target->x, behind.z - target->z), &pitch);
		angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
		to = ATan(behind.x - target->x, behind.z - target->z);
		angle = TurnAngle(angle, to, (int)(0x111 * CameraLead() * pull));
	}
	PopMatrix();
	DistanceXZ(&this->pos.x, &target->x);
	float dist = DistanceXZ(&behind.x, &target->x);
	dist = Approach(this->eyeDistanceXZ, dist, 0.462962955f * CameraLead());
	if (dist < 33.0f) {
		dist = 33.0f;
	} else if (dist > 38.0f) {
		dist = 38.0f;
	}
	eye->x = Sin(angle) * dist + target->x;
	eye->y = behind.y;
	eye->z = Cos(angle) * dist + target->z;
	if (pitch != 0) {
		eye->x = Sin(angle) * Cos(pitch) * dist + target->x;
		eye->y = behind.y + Sin(pitch) * dist;
		eye->z = Cos(angle) * Cos(pitch) * dist + target->z;
	}
	this->fov = TurnAngle(this->fov, fov, TickWhole(&g_cameraRest[this->viewportIndex & 3][1], 0xB6));
	this->roll = TurnAngle(this->roll, 0, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], 0xB6));
}

// Address: 0x000A3890
// Chase camera (mode 4): the eye turns towards the point behind the player and stays 33 to 38 away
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
	int pitch;   // free look's tilt
	float pull = FreeLookBehind(this, target, ATan(behind.x - target->x, behind.z - target->z), &pitch);
	int angle = ATan(this->pos.x - target->x, this->pos.z - target->z);
	int to = ATan(behind.x - target->x, behind.z - target->z);
	angle = TurnAngle(angle, to, (int)(0x111 * CameraLead() * pull));
	DistanceXZ(&this->pos.x, &target->x);
	float dist = DistanceXZ(&behind.x, &target->x);
	dist = Approach(this->eyeDistanceXZ, dist, 0.462962955f * CameraLead());
	if (dist < 33.0f) {
		dist = 33.0f;
	} else if (dist > 38.0f) {
		dist = 38.0f;
	}
	eye->x = Sin(angle) * dist + target->x;
	eye->y = behind.y;
	eye->z = Cos(angle) * dist + target->z;
	if (pitch != 0) {
		eye->x = Sin(angle) * Cos(pitch) * dist + target->x;
		eye->y = behind.y + Sin(pitch) * dist;
		eye->z = Cos(angle) * Cos(pitch) * dist + target->z;
	}
	this->fov = TurnAngle(this->fov, fov, TickWhole(&g_cameraRest[this->viewportIndex & 3][1], 0xB6));
	if (player->wallOnNegativeX != 0) {
		this->roll = TurnAngle(this->roll, 0x4000, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], 0xB6));
	} else {
		this->roll = TurnAngle(this->roll, -0x4000, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], 0xB6));
	}
}

// Address: 0x000A3A70
// Mode 0: plays camera animation alsoCurrentPlayerFiles[2 + animationIndex] around the player, then goes to mode 3
void SampleCameraAnimSmooth(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out);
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
		// At 60 Hz the animation shows whole keys (1.2 keys a frame, rounded down). Above that it's interpolated,
		// except over cuts (SampleCameraAnimSmooth, CEventCamera.cpp).
		if (g_tickStep == 1.0f) {
			SampleCameraAnim(&in, (CameraAnim *)file, (float)floor(this->animationFrame), &out);
		} else {
			SampleCameraAnimSmooth(&in, (CameraAnim *)file, this->animationFrame, &out);
		}
		if (AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.2f * g_tickStep, 1)) {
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
// Mode 1: plays camera animation alsoCurrentPlayerFiles[0]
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
		AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.0f * g_tickStep, 1);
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
// Mode 2: plays camera animation alsoCurrentPlayerFiles[1]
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
		AdvanceFrame((CameraAnim *)file, &this->animationFrame, 1.0f * g_tickStep, 1);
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
// Keeps the yaw, height and distance of the current eye and of the point g_halfpipeAirEyeOffset behind the player,
// for UpdateMode6 to blend
void PlayerCamera::EnterMode6() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR p;
	D3DVECTOR from;
	D3DVECTOR to;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->angleX);
	RotateZ(player->angleZ);
	RotateY(player->halfpipeAirYaws[1] + 0x8000);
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
// Blends the eye to EnterMode6's point over 60 frames, easing out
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
	this->mode6Blend += 0.0166666675f * g_tickStep;
	if (this->mode6Blend > 1.0f) {
		this->mode6Blend = 1.0f;
	}
	CopyVector(&this->pos, &this->trackingCameraPos);
	CopyVector(&this->target, &this->fpCameraPos);
}

// Address: 0x000A4100
// Picks the closer of the two points g_handplantEyeOffset at 75 degrees either side of handplantFacing, on the
// player's slope. mode7Pitch and mode7Roll level the plane through the player, that point and the eye, where
// UpdateMode7 blends yaw and distance.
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
// Blends the eye to EnterMode7's point in the tilted plane over 60 frames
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
	this->mode7Blend += 0.0166666675f * g_tickStep;
	if (this->mode7Blend > 1.0f) {
		this->mode7Blend = 1.0f;
	}
	CopyVector(&this->pos, &this->trackingCameraPos);
	CopyVector(&this->target, &this->fpCameraPos);
}

// Address: 0x000A4640
// The target is 14 above the player. cameraRegionMode sets the eye: 0 a fixed point, 1 the point on a plane, 2 an
// offset from the player, 3 a blend to a fixed point over cameraRegionDuration seconds.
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
			this->mode10Blend += g_tickStep / (player->cameraRegionDuration * 60.0f);
		} else {
			this->mode10Blend += 0.0166666675f * g_tickStep;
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
// The target is 14 above the player. The eye stays.
void PlayerCamera::UpdateMode11() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	CopyVector(&this->target, &player->position);
	this->target.y += 14.0f;
	CopyVector(&this->fpCameraPos, &this->target);
}

// Address: 0x000A4890
// Enters first person: the eye goes to the player's head (14 up), with pitch and yaw from the direction to the
// current eye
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
// Moves the eye into the head (phase 0), then turns it with the right stick (phase 1). Pitch returns to level when
// the stick is released.
void PlayerCamera::UpdateFirstPerson() {
	CPlayerInput * state = (CPlayerInput *)this->getParentAction()->m_lpParent;
	switch (this->fpPhase) {
	case 0:
		this->fpBlend += 0.0833333358f * g_tickStep;
		if (this->fpBlend > 1.0f) {
			this->fpBlend = 1.0f;
			this->fpPhase = 1;
		}
		break;
	case 1:
		// Below, test a whole 60 Hz frame's turn: this tick's part can round to 0
		this->fpPitchInput = TickWhole(&g_cameraRest[this->viewportIndex & 3][6], state->rightStickY * -318.566681f);
		// the mouse turns this view too, and its pitch stays
		int mouseYaw, mousePitch;
		bool & fpMouse = s_freeLook[this->viewportIndex & 3].fpMouse;
		if (CameraMouse(this, &mouseYaw, &mousePitch)) {
			this->fpCamYaw += mouseYaw;
			this->fpCamPitch -= mousePitch;
			if (this->fpCamPitch < -0x2AAA) this->fpCamPitch = -0x2AAA;
			if (this->fpCamPitch > 0x2AAA) this->fpCamPitch = 0x2AAA;
			if (mousePitch != 0) fpMouse = true;
		}
		if ((int)(state->rightStickY * -318.566681f) != 0) {
			fpMouse = false;
			this->fpCamPitch += this->fpPitchInput;
			if (this->fpCamPitch < -0x2AAA) {
				this->fpCamPitch = -0x2AAA;
			}
			if (this->fpCamPitch > 0x2AAA) {
				this->fpCamPitch = 0x2AAA;
			}
		} else if (!fpMouse) {
			if (this->fpCamPitch > 0) {
				this->fpCamPitch -= TickWhole(&g_cameraRest[this->viewportIndex & 3][5], 0x13E);
				if (this->fpCamPitch < 0) {
					this->fpCamPitch = 0;
				}
			}
			if (this->fpCamPitch < 0) {
				this->fpCamPitch += TickWhole(&g_cameraRest[this->viewportIndex & 3][5], 0x13E);
				if (this->fpCamPitch > 0) {
					this->fpCamPitch = 0;
				}
			}
		}
		this->fpYawInput = TickWhole(&g_cameraRest[this->viewportIndex & 3][7], state->rightStickX * 318.566681f);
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
// Shows the overlays of the set mission flags and hides the others
void PlayerCamera::ShowFlagOverlays() {
	SetWindowPartFlags(this->textOverlayID_MAYBE, ~g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), FALSE);
	SetWindowPartFlags(this->textOverlayID_MAYBE, g_lpActMan->GetGlobal(eGLOBAL_MISSIONFLAGS1), TRUE);
}

// Address: 0x000A4BD0
void PlayerCamera::KeepViewYaw() {
	if (this->hasKeptYaw == 0) {
		this->keptYaw = this->viewYaw;
		this->hasKeptYaw = 1;
	}
}

// Address: 0x000A4C00
UINT PlayerCamera::GetPlayerCursor() {
	return this->viewportIndex;
}

// Address: 0x000A4C10
void PlayerCamera::SetViewportRect(D3DRECT * viewport) {
	g_pMGameGLInterface->setViewport(viewport);
}

// Address: 0x000A4C30
// Fades to the colour (A8R8G8B8) by step per frame
void PlayerCamera::SetFade_MAYBE(UINT colour, float step) {
	this->fadeDone = 0;
	this->fadeTarget[0] = (colour >> 24) * (1.0f / 255.0f);
	this->fadeTarget[1] = ((colour >> 16) & 0xFF) * (1.0f / 255.0f);
	this->fadeTarget[2] = ((colour >> 8) & 0xFF) * (1.0f / 255.0f);
	this->fadeTarget[3] = (colour & 0xFF) * (1.0f / 255.0f);
	this->fadeStep = step;
}

// Address: 0x000A4CF0
// Clamps the four channels to 0..1 and packs them as A8R8G8B8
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

inline void PlayerCamera::DrawListFreezeCam(unsigned) {
}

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
D3DRECT g_viewportsByPlayerCount[5][4] = {
	{ { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
	{ { 0, 0, 640, 480 }, { 0, 0, 640, 480 }, { 0, 0, 640, 480 }, { 0, 0, 640, 480 } },
	{ { 0, 0, 320, 480 }, { 320, 0, 640, 480 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
	{ { 0, 0, 320, 240 }, { 320, 0, 640, 240 }, { 160, 240, 480, 480 }, { 0, 0, 0, 0 } },
	{ { 0, 0, 320, 240 }, { 320, 0, 640, 240 }, { 0, 240, 320, 480 }, { 320, 240, 640, 480 } }
};

// Address: 0x00215728
// Row 0 is unused. The quad is the next two rows.
ScreenQuadVertex g_fadeOverlayVertices[3] = {
	{ 0.0f, 0.0f, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f, 0.0f },
	{ 640.0f, 480.0f, 0xFFFFFFFF, 0.0f, 1.0f, 1.0f }
};
