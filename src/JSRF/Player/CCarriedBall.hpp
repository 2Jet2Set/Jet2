/* JSRF Decompilation: JSRF/Player/CCarriedBall.hpp
The class of the global at 0x001EB938 (vtable 0x001C4540, one slot, 0x5C bytes, CarriedBall): the point and the
player of a carried object (the ball of ThrowBall) for the race and tag modes. The players, the stage objects,
the mission commands and the race windows call it. */

#ifndef CCARRIEDBALL_HPP
#define CCARRIEDBALL_HPP

#include "../Event/Action.hpp"
#include "../Actor/CBall.hpp"

// A player of the carrying team: whether it is the carrier, and its
// controller index
struct CarryEntry {
	BOOL isCarrier;        // 0x00
	UINT controllerIndex;  // 0x04
};

struct CCarriedBall {
	DWORD          active;          // 0x04, set by Activate, read by the folded getter at 0x000149D0
	int            state;           // 0x08, 2: carried by a player; read by the folded getter at 0x000149E0
	D3DVECTOR      position;        // 0x0C, where the object is
	int            unusedIndex_MAYBE; // 0x18, -1 after the reset, never read
	UINT           controllerIndex; // 0x1C, of the carrier
	int            team;            // 0x20, of the carrier (-1: none)
	CarryEntry entries[4];      // 0x24, the carrier's team mates
	UINT           entryCount;      // 0x44
	int            carrierStartLap;    // 0x48, lap of the carrier when it took the object
	int            lastMateLap;        // 0x4C, lap of the last team mate seen
	int            carrierStartSection; // 0x50, section of the carrier when it took the object
	int            section;         // 0x54, of the carrier
	int            progress;        // 0x58, sections the carrier has moved (round the lap length)

	CCarriedBall() {
		this->active = 0;
		this->state = 0;
		this->position.x = 0.0f;
		this->position.y = 0.0f;
		this->position.z = 0.0f;
		this->unusedIndex_MAYBE = -1;
		this->controllerIndex = -1;
		this->team = -1;
		if (g_lpActMan != NULL) {
			CBall * action = (CBall *)g_lpActMan->GetAction((eACTID)0x50);
			if (action != NULL) {
				action->SetRestPosition(&this->position);
			}
		}
	}
	virtual ~CCarriedBall();

	void Reset();
	void Activate();
	DWORD GetFirstDWORDMember();
	DWORD GetSecondDWORDMember();
	void SetState(int newState);
	BOOL GetPosition(D3DVECTOR * out);
	void SetPosition(D3DVECTOR * position);
	void SetPositionOnly(D3DVECTOR * point);
	BOOL PickUp(int controllerIndex, int team);
	BOOL GetCarrier(int * controllerIndex, int * team);
	BOOL IsCarriedBy(int controllerIndex);
	BOOL IsCarriedByTeam(int team);
	BOOL GetCarrierAfterLap(int * controllerIndex, int * team);
	int  ThrowBall(UINT controllerIndex, int receiverIndex, D3DVECTOR * position, D3DVECTOR * direction, D3DVECTOR * previousPosition, int mode);
	void MoveToSection(int section);
};

extern CCarriedBall g_CarriedBall;

#endif
