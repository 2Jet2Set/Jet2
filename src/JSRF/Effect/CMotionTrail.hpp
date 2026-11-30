/* JSRF Decompilation: JSRF/Effect/CMotionTrail.hpp
Declarations for the object at 0x000CFA90 (see CMotionTrail.cpp): the mission
effect CMotionTrail (vtable 0x001CE3B8, 0x90 bytes) that draws a trail behind
a moving point in eight directions, and the strip CMotionTrailStrip (vtable
0x001CE3F8, 0x1DAC bytes) that each direction owns.
*/

#ifndef CMOTIONTRAIL_HPP
#define CMOTIONTRAIL_HPP

#include "../Mission/MissionPlayerState.hpp" // MissionPlayerState, CPlayer, vDistSquared
#include "../Mission/MissionObjectManager.hpp" // g_missionPlayer, g_missionGeometry
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry, vAddProd, vInverse
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Player/PlayerHelpers.hpp" // vDiff, vNormalizedEx, vVecProd, vSum
#include "../../MUSASHI/MMatrix.hpp"

void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);

// What the effect reads of the file FileGet(eFILETYPE_ENEMY, 0x13, 0, 0)
// returns: the keys of the textures of eight frames (0x0C) and, after them,
// the texture of the strip (0x2C)
struct EnemyFileData {
	BYTE  pad_0x00[0x0C];
	DWORD keys[8];    // 0x0C
	DWORD texture;    // 0x2C
};

// What the effect reads of the animation file at 0x18 of that file
struct EnemyFileAnimation {
	BYTE   pad_0x00[0x64];
	short * animation;
};

// The file FileGet(eFILETYPE_ENEMY, 0x13, 0, 0) returns
struct EnemyFile {
	Progress **         models;   // 0x00, the models are at 0x38 and 0x3C of the table
	BYTE                pad_0x04[0x0C];
	EnemyFileData *     data;     // 0x10
	BYTE                pad_0x14[4];
	EnemyFileAnimation * animation; // 0x18
};

extern int g_texIndexPerStage[4];

// The vertex buffer of the strip, called through its vtable with the buffer as
// the first stack argument (COM style)
#include "../../MUSASHI/CVertexBuffer.hpp"

// A vertex of the strip (0x18 bytes)
struct MotionTrailVertex {
	D3DVECTOR position;   // 0x00
	DWORD     colour;     // 0x0C
	float     u;          // 0x10, the number of the point
	float     v;          // 0x14, 0 on one edge, 1 on the other
};

struct CMotionTrailStrip;

// The effect (0x90 bytes)
struct CMotionTrail : CActBase {
	int             state;        // 0x44, 0 grows, 1 fades, 2 ends
	CMotionTrailStrip *  strips[8];    // 0x48
	UINT            frames;       // 0x68, the number of points of the strips
	float           alpha;        // 0x6C
	DWORD           flags;        // 0x70, bit 0 ends it, bit 1 deletes it when it ends
	D3DVECTOR       start;        // 0x74, the point that the strips leave
	D3DVECTOR       end;          // 0x80, the point that they turn to
	DWORD           texture;      // 0x8C

	CMotionTrail(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position);
	virtual ~CMotionTrail();                                // 0x000CFA90, scalar deleting destructor 0x000D02D0
	virtual void Exec0Default();                            // 0x000D05C0
	virtual void DrawListDefault(unsigned phase);         // 0x000D02F0
	virtual void DrawListFreezeCam(unsigned phase);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0

	void SetEndpoints(D3DVECTOR * start, D3DVECTOR * end);
	BOOL IsNotEnded();
	void RequestStop();
};

// One direction of the effect (not an action; the effect deletes it)
struct CMotionTrailStrip {
	D3DVECTOR            points[600];   // 0x0004, the trail
	D3DVECTOR            direction;     // 0x1C24
	int                  turnRate;    // 0x1C30, the turn of the direction
	int                  phase;         // 0x1C34
	int                  handle;        // 0x1C38, the effect of CEffectManager
	CMotionTrail *       owner;         // 0x1C3C
	ColliderSphereQuery  queries[10];   // 0x1C40
	CVertexBuffer *    buffer;        // 0x1DA8

	CMotionTrailStrip(CMotionTrail * owner, D3DVECTOR * direction, int phase);
	virtual ~CMotionTrailStrip();                                // 0x000CFC70, scalar deleting destructor 0x000D03F0

	void DrawStrip();
	void ExtendTrail();
	void SwayDirection();
	void UpdateStrip();
};

int MakeTrailEffect(CActBase * parent, D3DVECTOR * position);

inline void CMotionTrail::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMotionTrail::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

#endif
