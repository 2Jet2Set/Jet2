/* JSRF Decompilation: JSRF/Player/PlayerAirState.cpp
CPlayer methods 0x00099AA0-0x0009B4C5: the air movement. jump_MAYBE starts a
jump (jumpSub_MAYBE sets up the hop, the air trick, the wall jump and the
rest from a mask of flags), UpdateAir runs it every frame, and the
handlers around them react to the landing, to the contacts and to the
*/

#include "PlayerAirState.hpp"
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "PlayerGrindView.hpp" // HALFPIPE

// Address: 0x00099AA0
// Status: matching
// Quality: stand-in (the parameters read through the PlayerParams view over an int pointer)
int CPlayer::ResolveLanding() {
	if (IsOnHalfpipe()) {
		this->speedForwards = this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed;
		float speed = this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed;
		PlayerParams * params = (PlayerParams *)this->params;
		speed = speed - params->landingLoss_MAYBE - params->landingLossExtra_MAYBE;
		if (speed < 0.0f) {
			speed = 0.0f;
		}
		StartHalfpipeSkate(1, 0, 1, speed);
		return 1;
	}
	StartLanding();
	return 1;
}

// Address: 0x00099B50
// Status: matching
void CPlayer::UpdateHalfpipeSkateFrame() {
	ChooseHalfpipeAction();
	AddGroundStageQuery_MAYBE();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x00099B80
// Status: matching
// Quality: stand-in (a goto into another case that only shapes the code, and the angle read as an int through a cast of a pointer member)
void CPlayer::UpdateHalfpipeSkateState() {
	int first;
	int second;
	TakePickups();
	spray_MAYBE();
	FollowTagStamina();
	FindPriorityContact(&first, &second);
	int angle = 0;
	switch (MoveStep(&angle, NULL)) {
	case 2:
		if (getInputMask_MAYBE() & 0x10) {
			handplant();
		} else {
			grind(0);
		}
		break;
	case 1:
		if (getInputMask_MAYBE() & 0x10000) {
			if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && (int)this->slopeAngle > 0x238E) {
				goto halfpipe;
			}
			jump_MAYBE(0);
		} else if (IsOnHalfpipe()) {
			ContinueHalfpipeSkate();
			this->halfpipeSkating_MAYBE = 0;
		} else {
			NextState(1);
		}
		break;
	case 0:
		if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && (int)this->slopeAngle > 0x238E) {
		halfpipe:
			halfpipeAir();
		} else {
			jump_MAYBE(5);
		}
		break;
	}
}
