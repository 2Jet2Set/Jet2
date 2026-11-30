// CompileFlags: /Ogityb2 /GF /GX /Gy
// Layout: stand-in (/Ob2 for this unit alone; a game project is built with one set of flags)
/* Aims the light at the two fixed directions of this object. */
#include <string.h>
#include "CLensFlare.hpp"
#include "SaveData.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "LightStack.hpp"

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

// Address: 0x00046A30
// Status: matching
// Pops the current part and applies the one below.
void LightStack::PopPart() {
	this->someOffsetInArray--;
	this->ptrIntoArray1 = &this->parts[this->someOffsetInArray];
	ApplyPartLights(this->ptrIntoArray1->partLights);
}

extern D3DVECTOR4 g_partLightAxisX;
// Address: 0x001F9644
D3DVECTOR4 g_partLightAxisX = { 1.0f, 0.0f, 0.0f, 0.0f };

extern D3DVECTOR4 g_partLightAxisDown;
// Address: 0x001F9654
D3DVECTOR4 g_partLightAxisDown = { 0.0f, -1.0f, 0.0f, 0.0f };
