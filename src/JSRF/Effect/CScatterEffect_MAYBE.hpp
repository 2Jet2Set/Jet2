/* JSRF Decompilation: JSRF/Effect/CScatterEffect_MAYBE.hpp
Declarations for the object at 0x000C2010 (see CScatterEffect_MAYBE.cpp): the effect
classes that CEffectList (CEffectList) makes from the 20-byte records of a
stage table. CScatterEffect_MAYBE (vtable 0x001CDCF8) is the base: an animated
object that follows a path of points through a state machine of nine
virtual functions (the state at 0x34 selects one through the table at
0x00215E50) and is drawn as one of the Progress objects of CPlayerSnapshot.
CScatterEffectFx_MAYBE (0xD0 bytes) adds a handle in the effect manager and CScatterEffectPlain_MAYBE
(0xCC bytes) adds nothing.
*/

#ifndef CSCATTEREFFECT_MAYBE_HPP
#define CSCATTEREFFECT_MAYBE_HPP

#include <string.h>
#include "../Player/PlayerHelpers.hpp" // vector helpers, CPlayer, IsSoundPlaying, CEffectManager
#include "../Player/PlayerMethodsTwo.hpp" // SegmentStageHit, SegmentObjectHit, SegmentHits
#include "../Mission/CMissionGeometry.hpp" // CMissionGeometry
#include "../Player/PlayerSnapshot.hpp" // CPlayerSnapshot
#include "CLensFlare.hpp" // Progress
#include "../../MUSASHI/MMatrix.hpp"

extern CPlayerSnapshot * g_playerSnapshot;
extern CMissionGeometry * g_missionGeometry;

#include "../../MUSASHI/PaddedVector.hpp"

// One record of the table (0x14 bytes)
struct EffectPathRecord {
	BYTE        kind;      // 0x00, 0xFF ends the table
	BYTE        variant;   // 0x01, index into the tables of speeds and animations
	BYTE        playOut_MAYBE;
	BYTE        count;     // 0x03, points of the path
	D3DVECTOR * path;      // 0x04
	PlayerAngles angles; // 0x08
};

// Tables of the effects (0x00215E90: a sound per kind; 0x00216008: a speed
// per variant), and a float read by TurnToPathPoint
struct EffectSound {
	short unused_0x00;
	short soundID;   // 0x02
	DWORD unused_0x04;
};
extern EffectSound g_effectSounds[];
extern float g_pathTolerance;
struct EffectSpeed {
	float speed;
	DWORD unused_0x04;
};
extern EffectSpeed g_effectSpeeds[];

// Cdecl helpers of the sound queue (IsSoundOfBankPlaying tells whether the sound
// id of the bank index is playing)
BOOL IsSoundOfBankPlaying(UINT id, UINT index);
UINT __fastcall StepRng(void * random);

struct CScatterEffect_MAYBE;
typedef void (CScatterEffect_MAYBE::*EffectState)();

struct CScatterEffect_MAYBE {
	virtual void State0();                         // state 0: sets the object up, 0x000C2630
	virtual void State1();                         // state 1, 0x000C2700
	virtual void State2();                         // state 2, 0x000C3800
	virtual void State3();                         // state 3, 0x000C30C0
	virtual void State4();                         // state 4, 0x000C3100
	virtual void State5();                         // state 5, 0x000C3140
	virtual void State6();                         // state 6, 0x000C31B0
	virtual void State7();                         // state 7, 0x000C3350
	virtual void State8();                         // state 8, 0x000C33C0
	virtual ~CScatterEffect_MAYBE();                         // 0x000C2470, the scalar deleting destructor is 0x000C2FC0
	virtual void Update();                         // 0x000C2480
	virtual void TryStart();                         // 0x000C36F0
	virtual void Draw();                         // 0x000C2FE0
	virtual void DrawFaded();                         // 0x000C2500
	virtual void DrawShadow_MAYBE();                         // 0x000C2560
	virtual void DrawSecondPass_MAYBE();                         // 0x000C25D0
	virtual BOOL IsTriggered();                         // 0x000C2AA0

	D3DVECTOR        position;      // 0x04
	D3DVECTOR        target;        // 0x10, where the object goes
	PlayerAngles angles;        // 0x1C
	float            speed;         // 0x28
	float            vy;            // 0x2C
	UINT             flags;         // 0x30
	UINT             state;         // 0x34
	int              pathIndex;     // 0x38
	int              pathStep;      // 0x3C
	int              heading;       // 0x40
	float            distance;      // 0x44, to the nearest player
	float            cameraDistance;      // 0x48, distance from the camera
	int              visibility;    // 0x4C, 0 to 3
	D3DVECTOR        direction;     // 0x50
	float            nearestSide;      // 0x5C, side of the nearest player
	UINT             kind;          // 0x60, from the record
	int              variant;       // 0x64
	int              nearest;       // 0x68, index of the nearest player
	float            light;         // 0x6C
	int              lastVariant;   // 0x70
	float            duration;      // 0x74
	EffectPathRecord * record;      // 0x78
	short *          animation;     // 0x7C, the frame count is the word at +2
	float            frame;         // 0x80
	CollisionQuery   query;         // 0x84
	CScatterEffect_MAYBE *   next;          // 0xC8, the list of CEffectList

	CScatterEffect_MAYBE(BYTE * record);                                         // 0x000C2420
	void QueryCollisions();
	void AlignToStageHit(SegmentStageHit * hit);
	void AlignToObjectHit(SegmentObjectHit * hit);
	int  GetVisibility(Progress * object);
	void TurnToPlayerSide(int angle);
	BOOL TurnToPathPoint();
	void StepFrame(short * animation, float * frame);
	void MoveOnGround();
	void MoveAlongPath();
};

extern EffectState g_effectStates[9];

struct CScatterEffectFx_MAYBE : CScatterEffect_MAYBE {
	int handle;                                                          // 0xCC, in the effect manager

	CScatterEffectFx_MAYBE(BYTE * record);                                         // 0x000C2010
	virtual ~CScatterEffectFx_MAYBE();                                             // 0x000C2030
	virtual void State5();                                             // 0x000C20D0
	virtual void State6();                                             // 0x000C21B0
	virtual void TryStart();                                             // 0x000C20A0
	virtual void DrawShadow_MAYBE() {}                                           // inline, folded into 0x00011C90
	virtual void DrawSecondPass_MAYBE() {}                                           // inline, folded into 0x00011C90
	virtual BOOL IsTriggered();                                             // 0x000C22C0
};

struct CScatterEffectPlain_MAYBE : CScatterEffect_MAYBE {
	CScatterEffectPlain_MAYBE(BYTE * record);                                         // 0x000C23D0
};

#endif
