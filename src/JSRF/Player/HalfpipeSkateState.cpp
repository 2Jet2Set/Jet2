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
	int push = ePLAYERPUSH_NONE;
	switch (MoveStep(&push, NULL)) {
	case ePLAYERMOVE_RAIL:
		if (GetButtons() & ePLAYERBUTTON_XTRICK) {
			handplant();
		} else {
			grind(0);
		}
		break;
	case ePLAYERMOVE_GROUND:
		if (GetButtons() & ePLAYERBUTTON_JUMPPRESSED) {
			if (IsOnHalfpipe() && this->angleFromUp > DEG(60) && this->slopeAngle > DEG(50)) {
				halfpipeAir();
				break;
			}
			Jump(eJUMP_GROUND);
		} else if (IsOnHalfpipe()) {
			ContinueHalfpipeSkate();
			this->leavingHandplant = 0;
		} else {
			EnterSkate(eLANDING_PLAIN);
		}
		break;
	case ePLAYERMOVE_AIR:
		if (IsOnHalfpipe() && this->angleFromUp > DEG(60) && this->slopeAngle > DEG(50)) {
			halfpipeAir();
			break;
		}
		Jump(eJUMP_FALL);
		break;
	}
}
