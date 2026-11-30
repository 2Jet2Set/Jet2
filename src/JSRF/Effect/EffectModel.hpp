/* JSRF Decompilation: JSRF/Effect/EffectModel.hpp
Declarations for the object at 0x000FBFD0 (see EffectModel.cpp): the action
CEffectModel (vtable 0x001D1B68, 16 slots), a short effect of models and
animations of the game files (type SPRNORM) that a creator starts with a kind
number (0-0x2C) and that runs through eight states.
*/

#ifndef EFFECTMODEL_HPP
#define EFFECTMODEL_HPP

#include "CLensFlare.hpp" // Progress, LightStack
#include "../Menu/CharacterGridMenu.hpp" // Motion, FileGet
#include "../../MUSASHI/MMatrix.hpp"

struct CEffectModel : CActBase {
	UINT              drawFlags_MAYBE; // 0x10000000 fading in, 0x20000000 fading out, 0x40000000 moved by g_effectDrawOffsets
	D3DVECTOR         position;       // 0x48, g_defaultPosition_MAYBE
	int               kind;           // 0x54, constructor argument 4
	int               type;           // 0x58, 0, 1 or 2 by kind: the tables of the states
	UINT              flags;          // 0x5C, constructor argument 6; 0x10000000-0x08000000 say which action is the owner
	Progress *        models[3];      // 0x60
	Motion *  animation3;     // 0x6C, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x10)
	float             frame3;         // 0x70
	float             alpha;          // 0x74
	float             pulseStep_MAYBE; // -1.0 at first, the step of the pulse (its sign turns at the ends)
	Progress *        model7C;        // 0x7C
	Motion *  animation;      // 0x80, the one that runs
	Motion *  animations[2];  // 0x84, FileGet(eFILETYPE_SPRNORM, 0, 2, 7 and 8)
	float             frame;          // 0x8C
	float             alpha2;         // 0x90
	int               state;          // 0x94
	UINT              counter;        // 0x98
	int *             done;           // 0x9C, constructor argument 5: set to 1 in state 4
	int               delay;          // 0xA0, constructor argument 7
	int               playerCursor;   // the cursor of the owner, an index into g_effectDrawOffsets (four per camera mode)
	float             scale;          // 0xA8

	CEffectModel(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT kind, void * done, UINT flags, UINT delay);   // 0x000FBFD0
	virtual ~CEffectModel();                                       // 0x000FC1A0, scalar deleting destructor 0x000FD850
	virtual void Exec0Default();                                   // 0x000FC250
	virtual void DrawListDefault(unsigned phase);                // 0x000FC370

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	int  SetState(int state);
	void SetFlagBits(UINT mask, BOOL on);
	void LoadType0Files();
	void LoadType1Files();
	void LoadType2Files();
	void UpdateType0();
	void UpdateType1();
	void UpdateType2();
	void DrawType0Or1();
	void DrawType2();
};

typedef void (CEffectModel::*EffectModelState)();

#endif
