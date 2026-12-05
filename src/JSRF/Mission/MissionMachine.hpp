/* JSRF Decompilation: JSRF/Mission/MissionMachine.hpp
Declarations for the object at 0x000C3D90 (see MissionMachine.cpp): the state
machines of the mission objects. CMissionMachine_MAYBE (vtable 0x001CDDA4) is their
abstract base, CFlockState_MAYBE and CFlockChain_MAYBE their two implementations; each
runs one of the state functions of a table by its state number.
*/

#ifndef MISSIONMACHINE_HPP
#define MISSIONMACHINE_HPP

#include "MissionObjectManager.hpp" // CFlock, CPathNode, MissionPlayerState
#include "../../MUSASHI/MMatrix.hpp"

// What the state machines read of their parameters (0x14 bytes)
struct MissionStateParams {
	int     frames;   // 0x00, the number of frames
	int     interval_MAYBE;   // 0x04
	int     limit_MAYBE;   // 0x08
	float   maxDistance_MAYBE;   // 0x0C
	UINT *  curveStep_MAYBE;   // 0x10
};

// The record of the helper CFlockChain_MAYBE (0x24 bytes, g_bounceHelperParams)
struct BounceHelperRecord {
	int   stepFrames;   // 0x00, frames
	int   loopCount_MAYBE;   // 0x04
	float radius;   // 0x08
	int   throws;
	int   windupFrames_MAYBE;
	int   pathCount;   // 0x14, the nodes of the path the chain walks
	int   throwWaitFrames_MAYBE;
	int   fallFrames_MAYBE;
	int   extra_MAYBE;
};

// The base: vtable slots 0 and 1 are pure, 2 and 3 do nothing. Its constructor is written: a derived
// constructor that is the first in its file does not wait for one the compiler would write (0x000F2710).
struct CMissionMachine_MAYBE {
	CMissionMachine_MAYBE() {}
	virtual void Exec0() = 0;
	virtual void Exec1() = 0;
	virtual void DrawList(unsigned phase) {}
	virtual void DrawListFreezeCam(unsigned phase) {}
	virtual ~CMissionMachine_MAYBE() {}                                   // 0x000C4070
};

struct CFlockState_MAYBE : CMissionMachine_MAYBE {
	CFlock *           owner;    // 0x04
	int                      state;    // 0x08
	int                      counter;  // 0x0C
	CPathNode *    current;  // 0x10
	MissionStateParams * params;   // 0x14

	CFlockState_MAYBE();                                              // 0x000C4090
	virtual void Exec0();                                     // 0x000C3D90
	virtual void Exec1() {}
	void State0();
	void State1();
	void PlaceNextNode();
	void State3();
	void State4();
	void PointOnCurve(D3DVECTOR * out);
};

struct CFlockChain_MAYBE : CMissionMachine_MAYBE {
	CFlock *           owner;    // 0x04
	int                      state;    // 0x08
	int                      counter;  // 0x0C
	CPathNode *    current;  // 0x10
	BounceHelperRecord * params;   // 0x14
	int                      index;    // 0x18

	CFlockChain_MAYBE();                                              // 0x000C44D0
	virtual void Exec0();                                     // 0x000C41B0
	virtual void Exec1() {}
	void StartAtFirstNode();
	void State1();
	void State2();
	void State3();
};

typedef void (CFlockState_MAYBE::*FlockStateFunc)();
typedef void (CFlockChain_MAYBE::*ChainStateFunc)();
extern FlockStateFunc g_flockStateFuncs[5];
extern ChainStateFunc g_chainStateFuncs[4];

#endif
