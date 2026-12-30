/* Sun lens flare (CLensFlare, CSunFlareSpawner), light settings (LightStack), memory unit saves (CXboxSaveManager),
Progress and drawing helpers */

#include <string.h>
#include "CLensFlare.hpp"
#include "../Files/SaveData.hpp"
#include "../Mission/CMission.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "LightStack.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Files/MotionFile.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Core/TickRate.hpp"

extern FlareElement g_flareElements[10];

extern FlareSettings g_flareSettings[2];

extern D3DVECTOR g_sunPositions[5];

extern float g_lensFlareQuad[4][5];

extern D3DVECTOR g_squareCorners[4];

// 0x10 bytes that no code reads; the empty destructor is still registered at the start
struct UnusedObject {
	BYTE bytes[16];

	~UnusedObject() { }
};

extern void HostLog(const char * format, ...);

// Address: 0x0018ADC0
// Address: 0x0018C9E0
// Address: 0x00251DB0
UnusedObject g_unusedObject;

// Address: 0x00044940
CLensFlare::CLensFlare(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD stageId,
                           int settingsIndex, D3DVECTOR * sunPosition, DWORD layers, BOOL fixedView) :
	CActBase(lpParent, ActID, ActFlag) {
	g_lpActMan->GetAction(eACTID_FILEMANAGER);
	memset(&this->unused_0x44, 0, sizeof *this - sizeof(CActBase));
	this->stageId  = stageId;
	this->fixedView = fixedView;
	this->layers = layers;
	this->drawStyle = DRAW_POINTS;
	if (sunPosition != NULL) {
		this->sunGiven      = TRUE;
		this->sunPosition.x = sunPosition->x;
		this->sunPosition.y = sunPosition->y;
		this->sunPosition.z = sunPosition->z;
	}
	if (this->quadBuffer == NULL) {
		g_drawFactory->CreateQuadBuffer(5, 5, 0, &this->quadBuffer);
		this->quadBuffer->RefillCopy((const DWORD *)g_lensFlareQuad, 1);
	}
	this->settings = g_flareSettings[settingsIndex];
	this->elements = new FlareElement[3];
	memset(this->elements, 0, sizeof(FlareElement) * 3);
	this->elements[0] = g_flareElements[0];
	this->elements[1] = g_flareElements[1];
	this->elements[2] = g_flareElements[2];
	this->vertices = new FlareVertex[3];
	memset(this->vertices, 0, sizeof(FlareVertex) * 3);
	this->cosFadeStart = Cos(DEG(55));
	this->cosFadeEnd = Cos(DEG(80));
	this->filesPending = TRUE;
}

// Address: 0x00044AE0
CLensFlare::~CLensFlare() {
	if (this->elements != NULL) {
		delete[] this->elements;
	}
	if (this->vertices != NULL) {
		delete[] this->vertices;
	}
	if (this->billboardQuads != NULL) {
		delete this->billboardQuads;
	}
	if (this->billboardVertices != NULL) {
		while (this->billboardVertices->Release() != 0) {
		}
	}
	if (this->quadBuffer != NULL) {
		while (this->quadBuffer->Release() != 0) {
		}
		this->quadBuffer = NULL;
	}
}

// Address: 0x00044BA0
// Counts the fade timer down. A finished fade in (3) becomes visible (1), a finished fade out (4) hidden (2). The
// three flare elements grow a step per frame, ten frames apart.
void CLensFlare::UpdateFade() {
	if (this->timer != 0) {
		int t = this->timer - 1;
		this->timer = t;
		if (t <= 0) {
			if (this->state == STATE_FADES_IN) {
				this->state = STATE_VISIBLE;
			}
			if (this->state == STATE_FADES_OUT) {
				this->state = STATE_HIDDEN;
			}
		}
		if (this->settings.drawElements) {   // FALSE in both g_flareSettings
			int n;
			n = 6;
			if (t >= 0) {
				n = 6 - t;
				if (n < 0) {
					n = 0;
				}
			}
			this->elements[0].fadeStep = n;
			t = this->timer - 10;
			n = 6;
			if (t >= 0) {
				n = 6 - t;
				if (n < 0) {
					n = 0;
				}
			}
			this->elements[1].fadeStep = n;
			t = this->timer - 20;
			n = 6;
			if (t >= 0) {
				n = 6 - t;
				if (n < 0) {
					n = 0;
				}
			}
			this->elements[2].fadeStep = n;
		}
	}
}

inline void CLensFlare::Exec0Event() {
	this->Exec0Default();
}

inline void CLensFlare::Exec1FreezeCam() {
	this->Exec1Default();
}

inline void CLensFlare::Exec1UncoveredPause() {
	this->Exec1Default();
}

// Address: 0x00046340
// Places the sun along the light direction unless it's fixed, and computes how directly the camera looks at it
void CLensFlare::UpdateSunPosition() {
	CActBase * parent = this->getParentAction();
	if (parent != NULL) {
		D3DVECTOR * camera = &((CDrawBase *)parent)->cameraPosition;
		this->cameraPosition.x = camera->x;
		this->cameraPosition.y = camera->y;
		this->cameraPosition.z = camera->z;
	}
	if (g_lpActMan->GetAction(eACTID_LIGHTINGACTION) != NULL) {
		D3DVECTOR dir;
		if (!this->sunGiven) {
			LightSettings light;
			g_stageRegions.GetLightSettings(&this->cameraPosition, &light);
			dir.x = -light.lightDirection1.x;
			dir.y = -light.lightDirection1.y;
			dir.z = -light.lightDirection1.z;
			Normalize(&dir);
			this->sunPosition.x = dir.x * 1000.0f + this->cameraPosition.x;
			this->sunPosition.y = dir.y * 530.0f + this->cameraPosition.y;
			this->sunPosition.z = dir.z * 1000.0f + this->cameraPosition.z;
			this->modelPosition.x = dir.x * 10.0f + this->cameraPosition.x;
			this->modelPosition.y = dir.y * 5.2999997f + this->cameraPosition.y;
			this->modelPosition.z = dir.z * 10.0f + this->cameraPosition.z;
		} else {
			dir.x = this->sunPosition.x - this->cameraPosition.x;
			dir.y = this->sunPosition.y - this->cameraPosition.y;
			dir.z = this->sunPosition.z - this->cameraPosition.z;
			Normalize(&dir);
		}
		D3DVECTOR view;
		PushMatrix();
		LoadMatrix(&this->viewMatrix);
		TransformNormal(&view, &dir);
		PopMatrix();
		Normalize(&view);
		this->viewCos = (view.x + view.y) * 0.0f + view.z;
	}
}

// Address: 0x000464C0
// Advances the visibility state from the collision result
int CLensFlare::UpdateVisibility() {
	if (!(this->viewCos >= this->cosFadeEnd)) {
		this->state = STATE_OFF;
		this->timer = 0;
		return STATE_OFF;
	}
	BOOL hidden = IsOccluded();
	switch (this->state) {
		case STATE_OFF:
			this->state = hidden ? STATE_HIDDEN : STATE_VISIBLE;
			break;
		case STATE_VISIBLE:
			if (hidden) {
				this->state = STATE_FADES_OUT;
				this->timer = 30;
				return STATE_FADES_OUT;
			}
			break;
		case STATE_HIDDEN:
			if (!hidden) {
				this->state = STATE_FADES_IN;
				this->timer = 6;
			}
			break;
		case STATE_FADES_IN:
			if (hidden) {
				this->state = STATE_FADES_OUT;
				this->timer = (6 - this->timer) * 5;
			}
			break;
		case STATE_FADES_OUT:
			if (!hidden) {
				this->timer = (30 - this->timer) / 5;
				this->state = STATE_FADES_IN;
			}
			break;
	}
	return this->state;
}

// Address: 0x000465B0
// The sun follows the camera every tick. The occlusion boxes are queued once a frame (frame) and read by
// Exec1Default.
static void UpdateFlare(CLensFlare * flare, BOOL frame) {
	if (flare->filesPending && FileCheck(eFILETYPE_EFFECT, flare->stageId)) {
		flare->layer1Texture = (UINT)(size_t)FileGet(eFILETYPE_EFFECT, flare->stageId, 1, 0);
		flare->layer2Texture = (UINT)(size_t)FileGet(eFILETYPE_EFFECT, flare->stageId, 1, 1);
		flare->filesPending = FALSE;
		HostLog("flare: the sun's pictures of stage file %lu are there", (unsigned long)flare->stageId);
	} else if (flare->filesPending) {
		static DWORD told = (DWORD)-1;
		if (told != flare->stageId) HostLog("flare: no effect file %lu is loaded: the sun has no pictures", (unsigned long)(told = flare->stageId));
	}
	if (!flare->fixedView) {
		flare->UpdateSunPosition();
		if (flare->state != 0 && frame) {
			flare->QueueSunQueries();
		}
	}
}

void CLensFlare::Exec0Default() {
	TICK_EVERY(this);
	UpdateFlare(this, g_frame);
}

// Address: 0x00046630
void CLensFlare::Exec1Default() {
	// The fade timer counts frames. Between them, ComputeFlareColours adds the part of a frame that has passed.
	float * part = TickRest(this, 0);
	if (!g_frame) {
		*part += g_step;
		return;
	}
	*part = 0.0f;
	if (!this->fixedView && UpdateVisibility()) {
		UpdateFade();
	}
}

// Address: 0x00044C40
void CLensFlare::Normalize(D3DVECTOR * v) {
	float f = 1.0f / FSqrt(v->x * v->x + v->y * v->y + v->z * v->z);
	v->x = f * v->x;
	v->y = f * v->y;
	v->z = f * v->z;
}

// Address: 0x00044C90
// Splits the line from the camera to the sun into at most 30 boxes of about 100 units and queues a collision query
// for each
void CLensFlare::QueueSunQueries() {
	float dx = this->sunPosition.x - this->cameraPosition.x;
	float dy = this->sunPosition.y - this->cameraPosition.y;
	float dz = this->sunPosition.z - this->cameraPosition.z;
	this->queryCount = 1 + (int)(FSqrt(dx * dx + dy * dy + dz * dz) / 100.0f);
	if (this->queryCount > 30) {
		this->queryCount = 30;
	}
	D3DVECTOR step;
	step.x = (this->sunPosition.x - this->cameraPosition.x) / (float)this->queryCount;
	step.y = (this->sunPosition.y - this->cameraPosition.y) / (float)this->queryCount;
	step.z = (this->sunPosition.z - this->cameraPosition.z) / (float)this->queryCount;
	for (int i = 0; i < this->queryCount; i++) {
		D3DVECTOR a;
		D3DVECTOR b;
		a.x = step.x * (float)i + this->cameraPosition.x;
		a.y = step.y * (float)i + this->cameraPosition.y;
		a.z = step.z * (float)i + this->cameraPosition.z;
		b.x = step.x * (float)(i + 1) + this->cameraPosition.x;
		b.y = step.y * (float)(i + 1) + this->cameraPosition.y;
		b.z = step.z * (float)(i + 1) + this->cameraPosition.z;
		this->queries[i].mask = eSURFACEMASK_ALL;
		this->queries[i].bounds.min.x = a.x < b.x ? a.x : b.x;
		this->queries[i].bounds.min.y = a.y < b.y ? a.y : b.y;
		this->queries[i].bounds.min.z = a.z < b.z ? a.z : b.z;
		this->queries[i].bounds.max.x = a.x > b.x ? a.x : b.x;
		this->queries[i].bounds.max.y = a.y > b.y ? a.y : b.y;
		this->queries[i].bounds.max.z = a.z > b.z ? a.z : b.z;
		g_collisionManager.addQuery(&this->queries[i], -1);
	}
}

// Address: 0x00044E80
// TRUE if any queued box hit stage geometry
BOOL CLensFlare::IsOccluded() {
	SegmentHits out;
	for (int i = 0; i < this->queryCount; i++) {
		CollisionQuery * query = &this->queries[i];
		if (query->results.stageResultCnt > 0 || query->results.objectResultCnt > 0) {
			D3DVECTOR from = query->bounds.min, to = query->bounds.max;
			if (this->sunPosition.x < this->cameraPosition.x) from.x = query->bounds.max.x, to.x = query->bounds.min.x;
			if (this->sunPosition.y < this->cameraPosition.y) from.y = query->bounds.max.y, to.y = query->bounds.min.y;
			if (this->sunPosition.z < this->cameraPosition.z) from.z = query->bounds.max.z, to.z = query->bounds.min.z;
			if (g_collisionManager.TraceSegment(&query->results, &from, &to, &out, 0xFFFF, -1)) {
				return TRUE;
			}
		}
	}
	return FALSE;
}

// Linear interpolation from x0 (s = 0) to x1 (s = 1)
static inline float Interpolate(float s, float x0, float x1) {
	return (1.0f - s) * x0 + s * x1;
}

// Address: 0x00044F00
// Alpha of the two flare layers, from the fade state and how close the sun is to the view direction
void CLensFlare::ComputeFlareColours(D3DCOLOR * out1, D3DCOLOR * out2) {
	float t = this->viewCos < this->cosFadeStart
		? (this->cosFadeStart - this->viewCos) / (this->cosFadeStart - this->cosFadeEnd)
		: 0.0f;
	float a;
	float b;
	float k;
	switch (this->state) {
		case STATE_FADES_IN:
			// The timer can stay at 0 in state 3 (fully faded in). Clamp k, or the alpha passes 255 and wraps to
			// nothing.
			k = ((float)this->timer - *TickRest(this, 0)) * (1.0f / 6.0f);
			if (k < 0.0f) k = 0.0f;
			a = Interpolate(t, k, 1.0f);
			b = Interpolate(t, 1.0f - k, 1.0f);
			break;
		case STATE_FADES_OUT:
			k = ((float)this->timer - *TickRest(this, 0)) * (1.0f / 30.0f);
			a = Interpolate(t, 1.0f - k, 1.0f);
			b = Interpolate(t, k, 1.0f);
			break;
		default:
			b = t;
			a = t;
			break;
	}
	int alpha = (int)Interpolate(a, 255.0f, 0.0f);
	if (alpha < 0) {
		alpha = 0;
	}
	*out1 = (this->settings.colour & 0xFFFFFF) + (alpha << 24);
	alpha = (int)Interpolate(b, 255.0f, 0.0f);
	if (alpha < 0) {
		alpha = 0;
	}
	*out2 = (this->settings.colour & 0xFFFFFF) + (alpha << 24);
}

// Address: 0x00045040
// Writes one point vertex and uploads the vertex array
void CLensFlare::DrawPoint(int index, D3DVECTOR * position, D3DCOLOR colour, float size, DWORD angle) {
	this->vertices[index].position.x = position->x;
	this->vertices[index].position.y = position->y;
	this->vertices[index].position.z = position->z;
	this->vertices[index].scaleY   = size;
	this->vertices[index].scaleX   = size;
	this->vertices[index].angle   = angle;
	this->vertices[index].colour     = colour;
	this->vertices[index].block   = 0;
	this->quadBuffer->FillQuads((const QuadDesc *)this->vertices, 1, sizeof(FlareVertex));
}

// Address: 0x000450E0
// Writes the quad `index` of billboardQuads as two triangles: the corners are the position plus size
// times the four vectors in axes.
void CLensFlare::WriteQuad(int index, D3DVECTOR * position, D3DCOLOR colour, float size, D3DVECTOR * axes) {
	FlareQuadVertex * v = &this->billboardQuads[index * 6];
	v->position.x = size * axes[2].x + position->x;
	v->position.y = size * axes[2].y + position->y;
	v->position.z = size * axes[2].z + position->z;
	v->colour = colour;
	v->u      = 0.0f;
	v->v      = 1.0f;
	v++;
	v->position.x = size * axes[3].x + position->x;
	v->position.y = size * axes[3].y + position->y;
	v->position.z = size * axes[3].z + position->z;
	v->colour = colour;
	v->u      = 1.0f;
	v->v      = 1.0f;
	v++;
	v->position.x = size * axes[0].x + position->x;
	v->position.y = size * axes[0].y + position->y;
	v->position.z = size * axes[0].z + position->z;
	v->colour = colour;
	v->u      = 0.0f;
	v->v      = 0.0f;
	v++;
	*v = this->billboardQuads[index * 6 + 2];
	v++;
	*v = this->billboardQuads[index * 6 + 1];
	v++;
	v->position.x = size * axes[1].x + position->x;
	v->position.y = size * axes[1].y + position->y;
	v->position.z = size * axes[1].z + position->z;
	v->colour = colour;
	v->u      = 1.0f;
	v->v      = 0.0f;
}

// Address: 0x00045220
// Style 0: one point sprite per layer, in screen space, or at the sun's fixed position relative to the camera
void CLensFlare::DrawPointSprites() {
	D3DCOLOR  colour1;
	D3DCOLOR  colour2;
	D3DVECTOR position;
	if (!this->fixedView) {
		IdentityMatrix();
		ComputeFlareColours(&colour1, &colour2);
		g_pMGameGLInterface->UnprojectFromScreen(&position, this->projected, 10.0f);
		if ((this->layers & LAYER_SUN) && (this->state == STATE_FADES_OUT || this->state == STATE_FADES_IN || this->state == STATE_VISIBLE)) {
			DrawPoint(0, &position, colour1, 9.0f, 0);
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer1Texture)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer1Texture);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer1Texture));
			}
			this->quadBuffer->DrawQuads(1);
		}
		if ((this->layers & LAYER_BEHIND) && (this->state == STATE_FADES_OUT || this->state == STATE_FADES_IN || this->state == STATE_HIDDEN)) {
			DrawPoint(0, &position, colour2, 9.0f, 0);
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer2Texture)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer2Texture);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer2Texture));
			}
			this->quadBuffer->DrawQuads(1);
		}
	} else {
		PlayerCamera * camera = (PlayerCamera *)this->getParentAction();
		position = this->sunPosition;
		position.x += camera->finalEye.x;
		position.y += camera->finalEye.y;
		position.z += camera->finalEye.z;
		DrawPoint(0, &position, 0xFFFFFFFF, this->settings.size, 0);
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer1Texture)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer1Texture);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer1Texture));
		}
		this->quadBuffer->DrawQuads(1);
	}
}

// Address: 0x00045450
// Style 1: one camera-facing quad per layer
void CLensFlare::DrawBillboardQuads() {
	void *    lock = NULL;
	D3DMATRIX m;
	D3DCOLOR  colour1;
	D3DCOLOR  colour2;
	D3DVECTOR screen;
	D3DVECTOR axes[4];
	D3DVECTOR center;
	IdentityMatrix();
	PushMatrix();
	LoadMatrix(&this->viewMatrix);
	InverseMatrix();
	StoreMatrix(&m);
	PopMatrix();
	axes[0].x = g_squareCorners[0].x * m._11 + g_squareCorners[0].y * m._21 + g_squareCorners[0].z * m._31;
	axes[0].y = g_squareCorners[0].x * m._12 + g_squareCorners[0].y * m._22 + g_squareCorners[0].z * m._32;
	axes[0].z = g_squareCorners[0].x * m._13 + g_squareCorners[0].y * m._23 + g_squareCorners[0].z * m._33;
	axes[1].x = g_squareCorners[1].x * m._11 + g_squareCorners[1].y * m._21 + g_squareCorners[1].z * m._31;
	axes[1].y = g_squareCorners[1].x * m._12 + g_squareCorners[1].y * m._22 + g_squareCorners[1].z * m._32;
	axes[1].z = g_squareCorners[1].x * m._13 + g_squareCorners[1].y * m._23 + g_squareCorners[1].z * m._33;
	axes[2].x = g_squareCorners[2].x * m._11 + g_squareCorners[2].y * m._21 + g_squareCorners[2].z * m._31;
	axes[2].y = g_squareCorners[2].x * m._12 + g_squareCorners[2].y * m._22 + g_squareCorners[2].z * m._32;
	axes[2].z = g_squareCorners[2].x * m._13 + g_squareCorners[2].y * m._23 + g_squareCorners[2].z * m._33;
	axes[3].x = g_squareCorners[3].x * m._11 + g_squareCorners[3].y * m._21 + g_squareCorners[3].z * m._31;
	axes[3].y = g_squareCorners[3].x * m._12 + g_squareCorners[3].y * m._22 + g_squareCorners[3].z * m._32;
	axes[3].z = g_squareCorners[3].x * m._13 + g_squareCorners[3].y * m._23 + g_squareCorners[3].z * m._33;
	screen = g_squareCorners[3];
	ComputeFlareColours(&colour1, &colour2);
	g_pMGameGLInterface->UnprojectFromScreen(&screen, this->projected, 10.0f);
	PushMatrix();
	LoadMatrix(&m);
	TransformVertex(&center, &screen);
	PopMatrix();
	if (this->state == 4 || this->state == 3 || this->state == 1) {
		WriteQuad(0, &center, colour1, this->settings.size, axes);
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer1Texture)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer1Texture);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer1Texture));
		}
		this->billboardVertices->LockVertices((BYTE * *)&lock, 0);
		*(FlareQuad *)lock = *(FlareQuad *)this->billboardQuads;
		this->billboardVertices->UnlockVertices();
		g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
		g_pMGameGLInterface->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, 0x18);
		g_pMGameGLInterface->setMaterial(7);
		this->billboardVertices->SelectVertexShader();
		this->billboardVertices->SetStreamSource(0);
		this->billboardVertices->DrawTriangleList(2);
	}
	if (this->state == 4 || this->state == 3 || this->state == 2) {
		WriteQuad(0, &center, colour2, 15.0f, axes);
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer2Texture)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer2Texture);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer2Texture));
		}
		this->billboardVertices->LockVertices((BYTE * *)&lock, 0);
		*(FlareQuad *)lock = *(FlareQuad *)this->billboardQuads;
		this->billboardVertices->UnlockVertices();
		g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
		g_pMGameGLInterface->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, 0x18);
		g_pMGameGLInterface->setMaterial(7);
		this->billboardVertices->SelectVertexShader();
		this->billboardVertices->SetStreamSource(0);
		this->billboardVertices->DrawTriangleList(2);
	}
}

// Address: 0x00045910
// Style 2: the sun as a model that faces the camera
void CLensFlare::DrawSunModel() {
	D3DCOLOR  colour2;
	D3DCOLOR  colour1;
	D3DVECTOR scale;
	D3DVECTOR screen;
	D3DVECTOR center;
	D3DMATRIX rotation;
	D3DMATRIX view;
	g_lpActMan->GetAction(eACTID_FILEMANAGER);
	scale.x = 9.0f;
	scale.y = 9.0f;
	scale.z = 9.0f;
	PushMatrix();
	LoadMatrix(&this->viewMatrix);
	InverseMatrix();
	StoreMatrix(&view);
	StoreMatrix(&rotation);
	PopMatrix();
	rotation._41 = 0.0f;
	rotation._42 = 0.0f;
	rotation._43 = 0.0f;
	ComputeFlareColours(&colour1, &colour2);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_AMBIENT, 0);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_EMISSIVE, 0xFFFFFF);
	SET_MODEL_FLAG(this->sunModel, eMODELFLAG_CULLED, FALSE);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_AMBIENT, 0);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_EMISSIVE, 0xFFFFFF);
	SET_MODEL_FLAG(this->sunModel, eMODELFLAG_CULLED, FALSE);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_DIFFUSE, colour1);
	g_pMGameGLInterface->SetMaterialPart(this->sunModel->meshes->parts->texture, eMATERIALPART_DIFFUSE, colour2);
	g_pMGameGLInterface->UnprojectFromScreen(&screen, this->projected, 10.0f);
	PushMatrix();
	LoadMatrix(&view);
	TransformVertex(&center, &screen);
	PopMatrix();
	PushMatrix();
	float dx = this->sunPosition.x - this->cameraPosition.x;
	float dy = this->sunPosition.y - this->cameraPosition.y;
	float dz = this->sunPosition.z - this->cameraPosition.z;
	FSqrt(dx * dx + dy * dy + dz * dz);
	TranslateCoord(&this->modelPosition);
	MultiMatrix(&rotation);
	ScaleCoord(&scale.x);
	if (this->state == STATE_FADES_OUT || this->state == STATE_FADES_IN || this->state == STATE_VISIBLE) {
		this->sunModel->Draw(0, 0);
	}
	if (this->state == STATE_FADES_OUT || this->state == STATE_FADES_IN || this->state == STATE_HIDDEN) {
		this->sunModel->Draw(0, 0);
	}
	PopMatrix();
}

// Address: 0x00045B70
// Draws the three flare elements on the line from the sun through the screen centre. They are sized and coloured by
// how close the sun is to the centre.
void CLensFlare::DrawElements() {
	int i;
	for (i = 0; i < 2; i++) {
		this->elements[i] = g_flareElements[i];
	}
	this->elements[2] = g_flareElements[2];
	if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->layer2Texture)) {
		g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->layer2Texture);
		g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->layer2Texture));
	}
	for (i = 0; i < 3; i++) {
		float     screen[2];
		D3DVECTOR position;
		screen[0] = this->elements[i].scale * this->screenOffsetX + 320.0f;
		screen[1] = this->elements[i].scale * this->screenOffsetY + 240.0f;
		g_pMGameGLInterface->UnprojectFromScreen(&position, screen, 10.0f);
		float t = (1.0f - this->viewCos) / (1.0f - this->cosFadeStart);
		if (t > 1.0f) {
			t = 1.0f;
		}
		D3DCOLOR colour = ((((((int)Interpolate(t, (float)((this->elements[i].colourCentre >> 24) & 0xFF), (float)((this->elements[i].colourEdge >> 24) & 0xFF)) << 8)
		                  | (int)Interpolate(t, (float)((this->elements[i].colourCentre >> 16) & 0xFF), (float)((this->elements[i].colourEdge >> 16) & 0xFF))) << 8)
		                  | (int)Interpolate(t, (float)((this->elements[i].colourCentre >> 8) & 0xFF), (float)((this->elements[i].colourEdge >> 8) & 0xFF))) << 8)
		                  | (int)Interpolate(t, (float)(int)(this->elements[i].colourCentre & 0xFF), (float)(int)(this->elements[i].colourEdge & 0xFF));
		DrawPoint(0, &position, colour, Interpolate(t, this->elements[i].sizeCentre, this->elements[i].sizeEdge), 0);
		this->quadBuffer->BeginQuads();
		this->quadBuffer->FillQuads((const QuadDesc *)this->vertices, 1, sizeof(FlareVertex));
		this->quadBuffer->EndQuads();
		this->quadBuffer->DrawQuads(1);
	}
}

// Address: 0x00045DB0
void CLensFlare::Exec1Event() {
	if (this->stageId == 100) {
		this->Exec1Default();
	}
}

// Address: 0x00045DC0
// Draws the flare with additive blending from the parent's camera. Passes 2, 7 and 12 only set the sort depth.
void CLensFlare::DrawListDefault(unsigned drawPass) {
	PlayerCamera * camera = (PlayerCamera *)this->getParentAction();
	if (drawPass == eDRAWPHASE_DEPTH1 || drawPass == eDRAWPHASE_DEPTH2 || drawPass == eDRAWPHASE_DEPTH3) {
		this->m_fZ = 9.0f;
		return;
	}
	if (!this->fixedView) {
		PushIdentityMatrix();
		LookAt(&camera->finalEye, &camera->finalTarget, camera->finalRoll);
		StoreMatrix(&this->viewMatrix);
		PopMatrix();
		if (this->state == STATE_OFF) {
			return;
		}
		PushMatrix();
		LoadMatrix(&this->viewMatrix);
		TransformVertex(&this->sunViewPosition, &this->sunPosition);
		PopMatrix();
		g_pMGameGLInterface->ProjectToScreen(this->projected, &this->sunViewPosition);
		this->screenOffsetX = this->projected[0] - 320.0f;
		this->screenOffsetY = this->projected[1] - 240.0f;
	}
	SET_ALPHA_BLEND(TRUE);
	SET_LIGHTING(FALSE);
	SET_TEXTURE(1, -1);
	g_pMGameGLInterface->SetDepthWriteEnable(FALSE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	PushMatrix();
	if (this->state != STATE_OFF || this->fixedView == TRUE) {
		switch (this->drawStyle) {
			case DRAW_POINTS:
				DrawPointSprites();
				break;
			case DRAW_QUADS:
				DrawBillboardQuads();
				break;
			case DRAW_MODEL:
				DrawSunModel();
				break;
		}
	}
	if (this->settings.drawElements && this->state != STATE_HIDDEN) {
		DrawElements();
	}
	PopMatrix();
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetDepthWriteEnable(TRUE);
}

// Address: 0x00045FB0
// As DrawListDefault, with the event camera
void CLensFlare::DrawListEvent(unsigned drawPass) {
	CEventCamera * camera = (CEventCamera *)this->getParentAction();
	if (drawPass == eDRAWPHASE_DEPTH1 || drawPass == eDRAWPHASE_DEPTH2 || drawPass == eDRAWPHASE_DEPTH3) {
		this->m_fZ = 9.0f;
		return;
	}
	if (!this->fixedView) {
		PushIdentityMatrix();
		LookAt(&camera->from, &camera->to, camera->roll);
		StoreMatrix(&this->viewMatrix);
		PopMatrix();
		if (this->state == STATE_OFF) {
			return;
		}
		PushMatrix();
		LoadMatrix(&this->viewMatrix);
		TransformVertex(&this->sunViewPosition, &this->sunPosition);
		PopMatrix();
		g_pMGameGLInterface->ProjectToScreen(this->projected, &this->sunViewPosition);
		this->screenOffsetX = this->projected[0] - 320.0f;
		this->screenOffsetY = this->projected[1] - 240.0f;
		SET_ALPHA_BLEND(TRUE);
		SET_LIGHTING(FALSE);
	}
	SET_TEXTURE(1, -1);
	g_pMGameGLInterface->SetDepthWriteEnable(FALSE);
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
	PushMatrix();
	if (this->state != STATE_OFF) {
		switch (this->drawStyle) {
			case DRAW_POINTS:
				DrawPointSprites();
				break;
			case DRAW_QUADS:
				DrawBillboardQuads();
				break;
			case DRAW_MODEL:
				DrawSunModel();
				break;
		}
	}
	if (this->settings.drawElements && this->state != STATE_HIDDEN) {
		DrawElements();
	}
	PopMatrix();
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	g_pMGameGLInterface->SetDepthWriteEnable(TRUE);
}

// Address: 0x000461A0
void CLensFlare::DrawListFreezeCam(unsigned drawPass) {
	UpdateFlare(this, TRUE);   // called from a draw, so not part of a tick
}

// Address: 0x000461B0
// Creates the sun flare for the stages that have one, if the mission flags allow it
CSunFlareSpawner::CSunFlareSpawner(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused) :
	CActBase(lpParent, ActID, ActFlag) {
	DWORD stageIdMinor = 0;
	DWORD stageIdMajor = 0;
	CMission * mssn = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (GetMissionEffects() & eMISSIONEFFECT_LENSFLARE) {
		if (mssn != NULL) {
			stageIdMajor = (mssn->stageId >> 16) & 0xFFFF;
			stageIdMinor = mssn->stageId & 0xFFFF;
		}
		switch (stageIdMajor) {
			case 0:
			case 1:
				new CLensFlare(this->getParentAction(), eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_SORTED1 | eACTFLAG_SORTED2), stageIdMajor, 0, NULL, 3, FALSE);
				break;
			case 2:
				if (stageIdMinor == 1 || stageIdMinor == 3) {
					break;
				}
				new CLensFlare(this->getParentAction(), eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_SORTED1 | eACTFLAG_SORTED2), 2, 0, NULL, 3, FALSE);
				break;
			case 3:
				break;
			case 4:
				if (stageIdMinor != 2) {
					break;
				}
				new CLensFlare(this->getParentAction(), eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_SORTED1 | eACTFLAG_SORTED2), 4, 1, &g_sunPositions[4], 3, TRUE);
				break;
		}
	}
}

inline void CLensFlare::DrawListUncoveredPause(unsigned drawPass) {
	UpdateFlare(this, TRUE);
}

// Address: 0x00046310
CSunFlareSpawner::~CSunFlareSpawner() {
}

