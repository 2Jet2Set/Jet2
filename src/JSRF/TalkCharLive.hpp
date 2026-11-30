/* JSRF Decompilation: JSRF/TalkCharLive.hpp
Types of the object at 0x0006C840-0x0006CEDF (provisional name until evidence
names the object): TalkCharLive, the action that places the player states of a
talk character's entries and its marker point (CPointRegistry).
*/

#ifndef TALKCHARLIVE_HPP
#define TALKCHARLIVE_HPP

#include "Action.hpp"
#include "RacePathManager.hpp" // TalkCharacter, CTalkRegistry
#include "CPlayer.hpp" // CPlayerInput
#include "CPointRegistry.hpp" // CPointRegistry
#include "../MUSASHI/MMatrix.hpp"

// The per-player record a TalkCharLive hands to the player state through
// eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER (0x34 bytes)
struct TalkCharRecord {
	DWORD     state;  // 8
	DWORD     startFlags_MAYBE;
	DWORD     speedAtStart;
	D3DVECTOR position;  // 0x0C, of the entry's matrix
	D3DVECTOR startAngles;  // MatrixAngles of the entry's matrix
	DWORD     movementState;  // 0x18
	DWORD     flags_MAYBE;
	DWORD     link_MAYBE;
	DWORD     extra_MAYBE;
};

// TalkCharLive (vtable 0x001CC158, 0x68 bytes, made by newTalkCharLive)
struct TalkCharLive : CActBase {
	int                  id;      // 0x44, from CTalkRegistry::AddTalkCharacter
	BYTE                 pad_0x48[0x0C];
	UINT                 count;   // 0x54, entries of the talk character
	eACTID *             actIds;  // 0x58, player state per entry, -1 for none
	TalkCharRecord * records; // 0x5C
	BOOL                 talking; // enables the marker point
	int                  marker;  // 0x64, CPointRegistry point id

	TalkCharLive(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, TalkCharacter * talkChar, UINT talkCharIndex, UINT talkEvent);
	virtual ~TalkCharLive();
	virtual void Exec0Default();

	void StartTalk(D3DVECTOR * target);
	void StopTalk();
	void SetTalking(D3DVECTOR * target, BOOL talking);
};

int newTalkCharLive(struct CMission * mssn, TalkCharacter * talkChar, UINT talkCharIndex, UINT talkEvent);

// Fills a vector from the current matrix (one stack argument, caller
// cleans)
void MatrixAngles(D3DVECTOR * angles);

#endif
