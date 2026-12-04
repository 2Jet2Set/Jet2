/* JSRF Decompilation: JSRF/Stage/CGlowProp_MAYBE.hpp
Declarations for the object at 0x000F08E0 (see CGlowProp_MAYBE.cpp): the action
CGlowProp_MAYBE (vtable 0x001CEFE8, 0x78 bytes), a model with two effects that
plays two animations and is drawn with the parts of its model posed.
*/

#ifndef CGLOWPROP_MAYBE_HPP
#define CGLOWPROP_MAYBE_HPP

#include "../Actor/CPathEnemy.hpp" // EnemyModel, AnimationTable, CEffectManager, Angles
#include "../Effect/FlyingPiece.hpp" // RotateCoord
#include "../Event/Action.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// Where the action stands and how it is turned (0x1C bytes)
struct GlowPropRecord {
	D3DVECTOR  position;   // 0x00
	Angles angles;     // 0x0C
	UINT       unused_0x18;
};
// Layout: stand-in (a padded view of the record list, the same shape as PlacementList)
struct GlowPropRecords {
	BYTE                 pad_0x00[0x0C];
	UINT                 count;     // 0x0C
	GlowPropRecord * entries;   // 0x10
};

// What the action reads of the file FileGet(eFILETYPE_ENEMY, 0x15, 0, 0)
// returns: the models at 0x00 and the table of the animations at 0x18
// Layout: stand-in (a padded view of the enemy file's header, declared again for this reader)
struct GlowPropFile {
	EnemyModel * *  models;       // 0x00
	BYTE                   pad_0x04[0x14];
	AnimationTable *         animations;   // 0x18
};

struct CGlowProp_MAYBE : CActBase {
	D3DVECTOR               position;    // 0x44
	Angles              angles;      // 0x50
	EnemyModel * *   models;      // 0x5C
	float                   light;       // 0x60, from LightStack::LightValue
	AnimationTable *          animations;  // 0x64
	float                   frames[2];   // 0x68
	int                     effects[2];  // 0x70, handles of CEffectManager::CreateEffect

	CGlowProp_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, GlowPropRecord * record);   // 0x000F08E0
	virtual ~CGlowProp_MAYBE();                                // 0x000F0A40, scalar deleting destructor 0x000F0CD0
	virtual void Exec0Default();                            // 0x000F0AC0
	virtual void DrawListDefault(unsigned phase);         // 0x000F0B00
	virtual void DrawListFreezeCam(unsigned phase);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0
};

#endif
