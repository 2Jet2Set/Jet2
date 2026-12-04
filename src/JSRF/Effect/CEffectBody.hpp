/* JSRF Decompilation: JSRF/Effect/CEffectBody.hpp
Declarations for the object at 0x000F0CF0 (see CEffectBody.cpp): the sound
callback of the owner and the class CEffectBody (vtable 0x001CF02C, 0x1AC
bytes), the model-posing half of a mission object with two models and the
effects, tags and sounds that go with them, derived directly from the
abstract CMissionComponent_MAYBE. Its factory also makes the state machine CEffectSequence
(CEffectSequence).
*/

#ifndef CEFFECTBODY_HPP
#define CEFFECTBODY_HPP

#include "../Actor/CTagWalker_MAYBE.hpp" // CMissionComponent_MAYBE, g_missionPlayer, g_missionGeometry, EnemyModel, AnimationTable, ColliderSphereQuery, ObjectCollisionEntry

// A model with the words that the object poses it with (the scales at 0x74 to
// 0x80 and the words at 0x88 to 0x94)
struct EffectBodyModel : EnemyModel {
	float tagGlowLast_MAYBE;
	DWORD unused_0x84;
	DWORD poseWords[4];  // 0x88
};

// What the object reads of the file FileGet(eFILETYPE_ENEMY, 0xD, 0, 0)
// returns
struct EffectBodyFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	AnimationTable *         animations;   // 0x18
	BYTE                   pad_0x1C[4];
	CollisionTreeNode * *               collisions;   // 0x20
};

struct CEffectBody : CMissionComponent_MAYBE {
	CFlock *           owner;         // 0x04
	BYTE                     pad_0x08[0x28];
	int                      releasePoint;      // 0x30, set when the point has to be released
	float                    previous[4];   // 0x34, the scales of the last frame
	int sparkEffects[4];    // 0x44, the last is the one that IsOver asks about
	int trailEffects[4];   // 0x54
	int tagEffects[4];   // 0x64
	int                      trailStopped;      // 0x74
	EffectBodyModel *      model;         // 0x78
	EffectBodyModel *      model2;        // 0x7C
	EffectBodyModel *      model3;        // 0x80, posed instead of model2 once the owner is given up
	AnimationTable *           animations;    // 0x84
	Motion *                  clips[4];      // 0x88
	Motion *                  clips2[2];     // 0x98
	Motion *                  clips3[2];     // 0xA0
	Motion *                   pose;          // 0xA8
	Motion *                   pose2;         // 0xAC
	float baseFrame;      // 0xB0, 200.0f
	float                    frames[4];     // 0xB4, of clips
	float                    frames2[2];    // 0xC4, of clips2 and clips3
	BYTE                     pad_0xCC[8];
	ColliderSphereQuery      queries[4];    // 0xD4, two pairs of probes
	ObjectCollisionEntry entry;         // 0x164
	UINT                     tags[4];       // 0x16C
	float                    scales[4];     // 0x17C
	DWORD                    tagWords[4];  // 0x18C
	int                      point;         // 0x19C
	int                      handles[3];    // 0x1A0

	CEffectBody(CFlock * owner);                  // 0x000F1820
	virtual void Update();                             // 0x000F1C30
	virtual void LateUpdate_MAYBE();                             // 0x000F0DE0
	virtual void Draw(unsigned phase);             // 0x000F0F70
	virtual void DrawEvent_MAYBE(unsigned phase);             // 0x000F1170
	virtual ~CEffectBody();                             // 0x000F1AE0, scalar deleting destructor 0x000F2070

	// Not virtual
	void PoseModels();
	void PlaceProbes();
	void EaseSpeed();
	void DrawWhenGivenUp();
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayEffectSequenceSound(int event, D3DVECTOR * position);

// Makes the object and its state machine for a mission object
void __cdecl MakeEffectSequence(CFlock * owner);

#endif
