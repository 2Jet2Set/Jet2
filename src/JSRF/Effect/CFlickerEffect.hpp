/* JSRF Decompilation: JSRF/Effect/CFlickerEffect.hpp
Declarations for the object at 0x000D0680 (see CFlickerEffect.cpp): the mission
effect CFlickerEffect (vtable 0x001CE400, 0x98 bytes), a model that flickers
through eight textures and fades while it plays an animation, with a sphere
collider.
*/

#ifndef CFLICKEREFFECT_HPP
#define CFLICKEREFFECT_HPP

#include "CMotionTrail.hpp" // EnemyFile, EnemyFileData, Progress, vDiff, vNormalized
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry
#include "../Mission/MissionObjectManager.hpp" // g_missionGeometry
#include "../../MUSASHI/MMatrix.hpp"

// What SampleBonePose writes for an animation frame (only the scale at 0x18 is
// used; the size is that of the original's stack frame)
struct BoneSample {
	float pad_0x00[6];
	float scale;       // 0x18
	float pad_0x1C[2];
};

BOOL SampleBonePose(struct Motion * anim, float frame, UINT bone, struct AnimPose * out);

// The effect (0x98 bytes)
struct CFlickerEffect : CActBase {
	D3DVECTOR            position;    // 0x44
	float                scale;       // 0x50
	float                fade;        // 0x54
	UINT                 index;       // 0x58, the texture of the flicker
	int                  angle;       // 0x5C
	Progress *           model1;      // 0x60
	Progress *           model2;      // 0x64
	EnemyFileData *      data;        // 0x68
	Motion *              animation;   // 0x6C
	float                frame;       // 0x70
	ColliderSphereQuery  query;       // 0x74, the collider is at 0x7C

	CFlickerEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position);
	virtual ~CFlickerEffect();                                // 0x000D07A0, scalar deleting destructor 0x000D0A60
	virtual void Exec0Default();                            // 0x000D0800
	virtual void DrawListDefault(unsigned phase);         // 0x000D08F0
	virtual void DrawListFreezeCam(unsigned phase);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0
};

int MakeFlickerEffect(CActBase * parent, D3DVECTOR * position);

inline void CFlickerEffect::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CFlickerEffect::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

#endif
