/* The player's halfpipe skating state, and landing on a halfpipe */

#include "PlayerAirState.hpp"
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "PlayerTick.hpp"

// Address: 0x00099AA0
int CPlayer::ResolveLanding() {
	if (IsOnHalfpipe()) {
		this->speedForwards = this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed;
		float speed = this->someSpeed < 0.0f ? -this->someSpeed : this->someSpeed;
		PlayerParams * params = this->params;
		speed = speed - params->railSpeedBase - params->boostRailSpeedScale;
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
void CPlayer::UpdateHalfpipeSkateFrame() {
	ChooseHalfpipeAction();
	AddGroundStageQuery_MAYBE();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x00099B80
void CPlayer::UpdateHalfpipeSkateState() {
	int first;
	int second;
	if (g_playerFrame) {
		TakePickups();
		spray_MAYBE();
		FollowTagStamina();
	}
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
			if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && this->slopeAngle > 0x238E) {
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
		if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && this->slopeAngle > 0x238E) {
		halfpipe:
			halfpipeAir();
		} else {
			jump_MAYBE(5);
		}
		break;
	}
}
