/* The player's halfpipe skating state, and landing on a halfpipe */

#include "AirborneState.hpp"
#include "../Event/PlayerCameraModes.hpp" // TurnAngle
#include "PlayerTick.hpp"

// Address: 0x00099AA0
int CPlayer::ResolveHalfpipeLanding() {
	if (IsOnHalfpipe()) {
		this->speedForwards = this->verticalSpeed < 0.0f ? -this->verticalSpeed : this->verticalSpeed;
		float speed = this->verticalSpeed < 0.0f ? -this->verticalSpeed : this->verticalSpeed;
		PlayerParams * params = this->params;
		speed = speed - params->halfpipeSpeedBase - params->boostHalfpipeSpeedScale;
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
	UpdateHalfpipeSkate();
	AddGroundStageQuery();
	UpdateTalkTrigger(0);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
}

// Address: 0x00099B80
void CPlayer::UpdateHalfpipeSkateState() {
	int side;
	float hitSpeed;
	if (g_playerFrame) {
		TakePickups();
		Spray();
		FollowTagStamina();
	}
	FindPriorityContact(&side, &hitSpeed);
	int angle = 0;
	switch (MoveStep(&angle, NULL)) {
	case 2:
		if (GetButtons() & 0x10) {
			handplant();
		} else {
			grind(0);
		}
		break;
	case 1:
		if (GetButtons() & 0x10000) {
			if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && this->slopeAngle > 0x238E) {
				goto halfpipe;
			}
			Jump(0);
		} else if (IsOnHalfpipe()) {
			ContinueHalfpipeSkate();
			this->leavingHandplant = 0;
		} else {
			EnterSkate(1);
		}
		break;
	case 0:
		if (IsOnHalfpipe() && this->angleFromUp > 0x2AAA && this->slopeAngle > 0x238E) {
		halfpipe:
			halfpipeAir();
		} else {
			Jump(5);
		}
		break;
	}
}
