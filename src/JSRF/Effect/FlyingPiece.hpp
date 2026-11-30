/* JSRF Decompilation: JSRF/Effect/FlyingPiece.hpp
Declarations for the object at 0x000EB290 (see FlyingPiece.cpp): the action
CFlyingPiece (vtable 0x001CEED8), one of ten pieces that fly out of a place,
derived from CActBase.
*/

#ifndef FLYINGPIECE_HPP
#define FLYINGPIECE_HPP

#include "CLensFlare.hpp" // CollisionQuery, Progress
#include "../Actor/CPathEnemy.hpp" // SegmentHits, SegmentStageHit
#include "CMotionTrail.hpp" // EnemyFile
#include "../Stage/TouchTrigger.hpp" // MakeMissionObject
#include "../Player/PlayerHelpers.hpp" // vDiff, vSum, vAdd
#include "../Stage/CFadingModel.hpp" // vMultNorm
#include "../../MUSASHI/MMatrix.hpp"

// The callers pass edx = 0 as a second argument, which RotateCoord ignores
void __fastcall RotateCoord(int * angles, int ignored);

struct CFlyingPiece : CActBase {
	D3DVECTOR       position;    // 0x44
	D3DVECTOR       target;      // 0x50, where the piece goes this frame
	D3DVECTOR       direction;   // 0x5C
	float           fall;        // 0x68, added to the height every frame
	int             angles[3];   // 0x6C, the spin of the model
	int             state;       // 0x78, 0 flies, 1 waits, 2 is done
	UINT            counter;     // 0x7C
	UINT            timer;       // 0x80
	Progress *      model;       // 0x84
	CollisionQuery  query;       // 0x88
	D3DVECTOR       corner;      // 0xCC, the place of the piece for the query
	float           radius;      // 0xD8
	float           speed;       // 0xDC

	CFlyingPiece(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction);   // 0x000EB290
	virtual void Exec0Default();                                   // 0x000EB630
	virtual void Exec1Default();                                   // 0x000EB740
	virtual void DrawListDefault(unsigned phase);                // 0x000EB390
	virtual void DrawListFreezeCam(unsigned phase);              // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	void PutQueryBox();
	void MoveOutOfContact();
};

// Makes the ten pieces at a place; the indices pick the spin and the speed
void __cdecl SpawnPieces(D3DVECTOR * position, int column, int row);

#endif
