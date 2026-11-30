// CompileFlags: /Ogityb2 /GF /GX /Gy
// Layout: stand-in (/Ob2 for this unit alone; a game project is built with one set of flags)
/* JSRF Decompilation: JSRF/LightStack.cpp
This object alone is built with /Ob2 (docs/building.md): it is what inlines ~Progress into the scalar deleting
destructor and keeps the out-of-line copy, and every other function here is the same under it.
Object 0x00044940-0x0004A694 (provisional name): the sun lens-flare action
CLensFlare and CSunFlareSpawner, which creates it; LightStack, the stack
of light settings; CXboxSaveManager, the memory-unit save file code; Progress
and a group of unnamed drawing helpers.

Object boundaries: this object has its own ~CActBase EH block (0x00187288),
separate from the previous object's (CPlayer, 0x00187228), and the next
object starts with its own copy (docs/generated/objects.md, U024). Progress::DrawAtMode5 (entry 5 of the
member function table g_progressDrawAtFuncs) runs from before 0x00049E99 to 0x0004A694,
and Progress's scalar deleting destructor (0x0004A6C0)
follows.

Compile flags: /GF (read-only string pooling) instead of the default /Gf. The
original keeps its string literals in .rdata ("%s%s" at 0x001CAA7C), and only
with read-only literals does VC7 store the drive name "X:\\" as an immediate
(mov dword ptr [esp+n], 0x005C3A58), as CXboxSaveManager does; with /Gf it is
copied from the literal. All other claims of the unit compile the same either
way.

Progress: slots 5 and 6 (0x00047690, 0x00047820) draw through the member
function tables g_progressDrawFuncs and g_progressDrawAtFuncs (.data of this object) by
+0x10. Code that the original repeats inline (the texture of a part,
GetPartTexture, and the drawing kind of the last node, ReadDrawKind) is
written once as a inline helper. Dead end: CollectTextures and
CopyParts have an EBP frame in the original that no source form tried
selects (see their comments).
*/

#include <string.h>
#include "CLensFlare.hpp"
#include "SaveData.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "LightStack.hpp"
#include "CMusashi.hpp"
#include "CStageRegions.hpp"
#include "CTextureSlots.hpp"
#include "../MUSASHI/CMGameGL.hpp"
#include "../MUSASHI/MMath.hpp"

float __fastcall Cos(int x);
float FSqrt(float x);
UINT  getMissionFlags5Inverted();
void getSmthFromInactiveMssnStg(int animGroup);
void * AllocVirtual(DWORD size);
void   virtualFree(void * ptr);
void __stdcall ReleaseGLHandle(UINT handle);
void __stdcall FreeAligned16(void * block);
int __stdcall CreateGLHandle(void * material);
void * __stdcall AllocAligned16(UINT size);
BOOL IsMeshVisible(DWORD flags, ProgressMesh * mesh);
void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
extern const DWORD g_materialTextureOps[]; // texture stage 1 operations by material blend
extern const DWORD g_materialBlendFactors[][2]; // blend factors by material blend
extern const DWORD g_materialAnimPeriods[]; // animation frame lengths by material blend
extern DWORD g_progressLayouts[]; // vertex formats by Progress::+0x18
void DrawAnimated(struct Progress * progress, struct ProgressMesh * meshes, struct Motion * anim, float time, int kind);
extern UINT g_objectCount;

extern BOOL g_fogEnable;
extern BOOL g_alphaBlendEnabled;
extern BOOL g_lighting;
extern int  g_texIndexPerStage[4];
extern DWORD g_textureOps[4];

// XAPI

extern FlareElement g_flareElements[10];

extern FlareSettings g_flareSettings[2];

extern D3DVECTOR g_sunPositions[5];

extern float g_lensFlareQuad[4][5];

extern D3DVECTOR g_squareCorners[4];

extern LightSettings g_defaultLightPart;

extern LightStack g_lightStack;

extern D3DVECTOR4 g_partLightAxisX;

extern D3DVECTOR4 g_partLightAxisDown;

extern char g_saveFileName[];

extern WCHAR g_jsrfSaveGameName[];

// Address: 0x00046670
// Status: matching
void LightStack::LoadLightSettings(D3DVECTOR * position) {
	StoreMatrix(this->savedMatrix);
	g_stageRegions.GetLightSettings(position, &this->parts[this->someOffsetInArray]);
	this->ptrIntoArray1 = &this->parts[this->someOffsetInArray];
	this->ptrIntoArray2 = &this->parts[this->someOffsetInArray];
}

// Address: 0x000466C0
// Status: matching
float LightStack::LightValue(D3DVECTOR * position, int region) {
	return g_stageRegions.GetRegionValue(position, region);
}

// Address: 0x000466D0
// Status: matching
// Pushes a copy of the current part.
void LightStack::PushPart() {
	this->parts[this->someOffsetInArray + 1] = this->parts[this->someOffsetInArray];
	this->someOffsetInArray++;
}

// Address: 0x00046700
// Status: matching
void LightStack::SetBasePart(LightSettings * settings) {
	this->parts[this->someOffsetInArray] = *settings;
	this->ptrIntoArray2 = &this->parts[this->someOffsetInArray];
	this->ptrIntoArray1 = &this->parts[this->someOffsetInArray];
}

// Address: 0x00046740
// Status: matching
void LightStack::SetPart(LightSettings * settings) {
	this->parts[this->someOffsetInArray] = *settings;
	this->ptrIntoArray1 = &this->parts[this->someOffsetInArray];
}

// Address: 0x00046770
// Status: matching
// Builds the rotation that turns the current part's direction (0x20) onto
// the axes, and applies it to two MUSASHI light vectors.
void LightStack::RotateLightVectors() {
	D3DVECTOR * v = &this->ptrIntoArray1->rotationDirection;
	int angleXY;
	int angleXZ;
	int angleYZ;
	D3DVECTOR4 r;
	PushIdentityMatrix();
	if (v->y != 0.0f) {
		angleXY = -ATan(v->x, v->y);
	} else if (v->x > 0.0f) {
		angleXY = -0x4000;
	} else if (v->x < 0.0f) {
		angleXY = 0x4000;
	} else {
		angleXY = 0;
	}
	RotateZ(-angleXY);
	TransformNormal(&r.x, &v->x);
	if (r.z != 0.0f) {
		angleXZ = ATan(r.x, r.z);
	} else if (r.x > 0.0f) {
		angleXZ = 0x4000;
	} else if (r.x < 0.0f) {
		angleXZ = -0x4000;
	} else {
		angleXZ = 0;
	}
	RotateY(-angleXZ);
	TransformNormal(&r.x, &r.x);
	if (r.z != 0.0f) {
		angleYZ = ATan(r.y, FAbs(r.z));
	} else if (r.y > 0.0f) {
		angleYZ = 0x4000;
	} else if (r.y < 0.0f) {
		angleYZ = -0x4000;
	} else {
		angleYZ = 0;
	}
	PopMatrix();
	PushMatrix();
	RotateZ(angleXY);
	RotateY(angleXZ);
	RotateX(angleYZ);
	TransformNormal(&g_lpMusashi->billboardAxisA_MAYBE.x, &g_partLightAxisX.x);
	TransformNormal(&g_lpMusashi->billboardAxisB_MAYBE.x, &g_partLightAxisDown.x);
	PopMatrix();
}

// Address: 0x00046920
// Status: matching
// A member: every caller passes g_lightStack in ecx; this is not used.
void LightStack::CopyDefaultPart(LightSettings * out) {
	*out = g_defaultLightPart;
}

// Address: 0x00046940
// Status: matching
// Applies the current part's light settings. The second half reads the
// global's pointer, not this.
void LightStack::ApplyPartLights(BOOL secondDirection) {
	if (secondDirection) {
		this->ptrIntoArray1->partLights = TRUE;
		g_pMGameGLInterface->setLightDirection(&this->ptrIntoArray1->lightDirection2);
		return;
	}
	this->ptrIntoArray1->partLights = FALSE;
	g_pMGameGLInterface->setLightDirection(&this->ptrIntoArray1->lightDirection1);
	g_pMGameGLInterface->setLightColour(this->ptrIntoArray1->lightColour);
	g_pMGameGLInterface->setAmbient(this->ptrIntoArray1->ambient);
	g_textureSlots.SetKey100Index(g_lightStack.ptrIntoArray1->key100Index);
	g_textureSlots.SetKey101Index(g_lightStack.ptrIntoArray1->key101Index);
	getSmthFromInactiveMssnStg(g_lightStack.ptrIntoArray1->missionValue_MAYBE);
	RotateLightVectors();
	if (g_fogEnable != this->ptrIntoArray1->fogEnable) {
		g_fogEnable = this->ptrIntoArray1->fogEnable;
		g_pMGameGLInterface->setFogEnable(this->ptrIntoArray1->fogEnable);
	}
}

// Address: 0x001F9148
// The ten lens-flare elements; the constructor and DrawElements copy the
// first three
FlareElement g_flareElements[10] = {
	{ TRUE,  0.8f, 0x20FFFFFF, 0x00FFFFFF, 0.2f, 0.5f, 0 },
	{ TRUE,  0.6f, 0x20FFFFFF, 0x00FFFFFF, 0.5f, 1.5f, 0 },
	{ TRUE,  0.4f, 0x20FFFFFF, 0x00FFFFFF, 0.2f, 3.0f, 0 },
	{ TRUE,  0.3f, 0x40FFFF00, 0x00FFFFFF, 0.6f, 0.0f, 0 },
	{ TRUE,  0.1f, 0x40FF0000, 0x00FFFFFF, 1.2f, 1.0f, 0 },
	{ TRUE, -0.1f, 0x40FFFFFF, 0x00FFFFFF, 0.6f, 3.0f, 0 },
	{ TRUE, -0.3f, 0x400000FF, 0x00FFFFFF, 1.0f, 2.0f, 0 },
	{ TRUE, -0.5f, 0x40FFFFFF, 0x00FFFFFF, 0.2f, 2.0f, 0 },
	{ TRUE, -0.7f, 0x40FFFFFF, 0x00FFFFFF, 0.2f, 4.0f, 0 },
	{ TRUE, -1.3f, 0x4000FFFF, 0x00FFFFFF, 5.0f, 0.0f, 0 },
};

// Address: 0x001F9260
// Flare settings selected by the constructor's index argument
FlareSettings g_flareSettings[2] = {
	{ 1, 0, 0, 0,  15.0f, 0xFFFFFFFF, FALSE },
	{ 0, 0, 0, 0, 720.0f, 0xFFFFFFFF, FALSE },
};

// Address: 0x001F9298
// Sun positions; CSunFlareSpawner passes the last one for stage 4-2
D3DVECTOR g_sunPositions[5] = {
	{   195.0f, 440.0f, -385.0f },
	{   195.0f, 440.0f, 1850.0f },
	{  1750.0f, 440.0f,  670.0f },
	{ -1400.0f, 440.0f,  670.0f },
	{ 1799.416f, 1643.128f, 2805.7f },
};

// Address: 0x001F92D8
// A unit quad: position and texture coordinates per corner
float g_lensFlareQuad[4][5] = {
	{ -1.0f,  1.0f, 0.0f, 0.0f, 0.0f },
	{  1.0f,  1.0f, 0.0f, 1.0f, 0.0f },
	{ -1.0f, -1.0f, 0.0f, 0.0f, 1.0f },
	{  1.0f, -1.0f, 0.0f, 1.0f, 1.0f },
};

// Address: 0x001F9328
// Corners of a unit square centred on the origin
D3DVECTOR g_squareCorners[4] = {
	{ -0.5f, -0.5f, 0.0f },
	{  0.5f, -0.5f, 0.0f },
	{ -0.5f,  0.5f, 0.0f },
	{  0.5f,  0.5f, 0.0f },
};

// Address: 0x001F9358
LightSettings g_defaultLightPart = {
	FALSE, 0xFFFFFFFF, 0xFFFFFFFF, 0,
	{ 0.0f, -1.0f, 0.0f }, 0,
	{ 0.0f, -1.0f, 0.0f }, 0,
	{ 0.0f, -1.0f, 0.0f }, 0,
	0xFFFFFFFF, 0, 0xFFFFFFFF, 0,
	FALSE, { 0x00FFFFFF, 0, 0 }, 0.0f, 0, 0, 0
};

inline LightStack::LightStack() {
	this->parts[0] = g_defaultLightPart;
	this->someOffsetInArray = 0;
	this->ptrIntoArray1 = &this->parts[0];
	this->ptrIntoArray2 = &this->parts[0];
}

// Address: 0x0018ADD0
// Status: matching
// Symbol: _$E1
// Address: 0x0018C9F0
// Status: matching
// Symbol: _$E2
// Address: 0x001F93C8
LightStack g_lightStack;

