/* JSRF Decompilation: JSRF/Stage/CFadingModel.hpp
Declarations for the object at 0x000C4510 (see CFadingModel.cpp): two small
effect actions of the mission, the one with vtable 0x001CDDE0 (a model that
plays an animation and fades out, with sound effects through the effect
manager) and the one with vtable 0x001CDE20 (a particle that bounces off the
stage), and the free functions that make them.
*/

#ifndef CFADINGMODEL_HPP
#define CFADINGMODEL_HPP

#include "../Effect/CLensFlare.hpp" // Progress, CollisionQuery, AABB
#include "CSysTagManager.hpp" // CEffectManager
#include "../Player/PlayerHelpers.hpp" // vDiff, vNormalizedEx, vDot, vAdd
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

void __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a);
void __fastcall vMultNorm(D3DVECTOR * out, D3DVECTOR * v, float a);

// Tables indexed by the kind (0 to 5) of the first effect
extern int g_fadingModelEffects[6];  // the effect for CEffectManager::CreateEffect
extern int g_fadingModelAnimations[6];  // index of the animation in the file
extern int g_fadingModelModels[6];  // index of the model in the file
extern int g_fadingModelFiles[6];  // the file (FileGet type 5)

// The part of a hit record that the bouncing particle reads
// Layout: stand-in (a padded view over the stage and object contact records, which have types of their own)
struct BounceHit {
	BYTE      pad_0x00[0x3C];
	D3DVECTOR stagePush;    // 0x3C
	D3DVECTOR stageNormal;  // 0x48
	BYTE      pad_0x54[0xC];
	D3DVECTOR objectPush;   // 0x60
	D3DVECTOR objectNormal; // 0x6C
};

// The action with vtable 0x001CDDE0 (0xA8 bytes)
struct CFadingModel : CActBase {
	Progress * progress;     // 0x44
	Motion *    animation;    // 0x48
	float      frame;        // 0x4C, in the animation
	float      fade;         // 0x50
	float      matrix[16];   // 0x54, the matrix of the creator
	UINT       kind;         // 0x94
	int        handles[4];   // 0x98, the effects that follow the model

	CFadingModel(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, UINT kind);
	virtual void Exec0Default();                           // 0x000C4670
	virtual void DrawListDefault(unsigned phase);        // 0x000C47F0
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

// The action with vtable 0x001CDE20 (0xC0 bytes)
struct CBouncingParticle : CActBase {
	D3DVECTOR      position;   // 0x44
	D3DVECTOR      velocity;   // 0x50
	int            spin_MAYBE;   // 0x5C, angles for the draw
	int            heading_MAYBE;   // 0x60
	int            tilt_MAYBE;   // 0x64
	float          speed;      // 0x68
	float          gravity;    // 0x6C
	float          life;       // 0x70
	int            bounced;   // 0x74
	Progress *     model;   // 0x78
	CollisionQuery query;      // 0x7C

	CBouncingParticle(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction, float heading_MAYBE);
	virtual void Exec0Default();                           // 0x000C4960
	virtual void Exec1Default();                           // 0x000C4C60
	virtual void DrawListDefault(unsigned phase);        // 0x000C4A10
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void BounceOff(BounceHit * hit, BOOL stage);
};

void SpawnFadingModel(UINT kind);
void SpawnParticle(int kind, D3DVECTOR * position, D3DVECTOR * direction, float heading_MAYBE);

#endif
