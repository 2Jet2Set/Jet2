/* JSRF Decompilation: JSRF/Player/CPlayerHolder.hpp
Holder of a player state (vtable 0x001CD088, made by CMissionChild1,
CMissionChild3 and LoadEventData): it allocates the 0x34-byte record of a
free player slot (4 to 31) and forwards calls to the player of the state
with id +0x08. Its destructor is defined in PlayerHelpers.cpp. */

#ifndef CPLAYERHOLDER_HPP
#define CPLAYERHOLDER_HPP

#include "../Event/Action.hpp"

struct TalkCharRecord;
struct PlayerModel;
struct Motion;

struct CPlayerHolder {
	TalkCharRecord * record;  // 0x04
	eACTID               stateID; // 0x08, -1 when no slot was free

	// The callers pass a fourth argument (0) that is not used
	CPlayerHolder(UINT charId, D3DVECTOR * position, int * rotationAngles, int unused);
	virtual ~CPlayerHolder();   // expanded into the scalar deleting destructor (0x00084160)

	void     PlayAnimation(int animation);
	void     SetPose(Motion * pose, float blendSeconds, float frame);
	void     SetPartModels(int model0, int model1, int model2);
	void     SetReplacementModels(PlayerModel * model0, PlayerModel * model1, PlayerModel * model2);
	int      IsAnimationDone();
	void     PlacePlayerAt(D3DVECTOR * position, int * angles, float speed, float stickLean);
};

#endif
