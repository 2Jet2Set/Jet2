#include "CPeople.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Mission/MissionObjectManager.hpp"
#include "../Core/TickRate.hpp"

float __cdecl fmin(float x, float y);
float __cdecl fmax(float x, float y);

// Address: 0x000C2010
CPeopleBird::CPeopleBird(PeoplePathRecord * record)
	: CPeople(record) {
}

// Address: 0x000C2030
CPeopleBird::~CPeopleBird() {
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		manager->DeleteEffect(this->handle);
	}
}

// Address: 0x000C20A0
void CPeopleBird::TryFlee() {
	// once a frame, the test uses a random number
	if (!g_frame) {
		return;
	}
	if (this->state > STATE_WAIT_UNSEEN && this->state != STATE_FLEE) {
		if (this->IsPlayerComing()) {
			this->state = STATE_START_FLEEING;
		}
	}
}

// Address: 0x000C20D0
// Starts the animation and makes the effect
void CPeopleBird::StartFleeing() {
	this->frame = 0.0f;
	this->state = STATE_FLEE;
	this->animation = g_peopleShared->sharedAnimations[3];
	this->speed = 0.6944444f;
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &this->direction);
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		int effect = this->kind == ePEOPLE_PIGEON ? eEFFECT_PIGEONFLEES : eEFFECT_CROWFLEES;
		PaddedVector inverse;
		vNegate(&inverse, &this->direction);
		this->handle = manager->CreateEffect(effect, &this->position, &inverse);
		if (!IsSoundOfBankPlaying(eSFXFILE_SE_STG01_2, g_peopleSounds[this->kind].soundID)) {
			playSound(eSFXFILE_SE_STG01_2, g_peopleSounds[this->kind].soundID, &this->position);
		}
	} else {
		this->handle = -1;
	}
}

// Address: 0x000C21B0
// Moves the object and its effect
void CPeopleBird::Flee() {
	if (!(this->flags & FLAG_SEEN)) {
		this->state = STATE_PLACE;
		if (this->handle != -1) {
			CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (manager != NULL) {
				manager->DeleteEffect(this->handle);
				this->handle = -1;
			}
		}
		return;
	}
	this->vy += 0.1388889f * g_step;
	if (this->vy >= 0.9259259f) {
		this->vy = 0.9259259f;
	}
	this->position.x = this->speed * this->direction.x * g_step + this->position.x;
	this->position.y = this->vy * g_step + this->position.y;
	this->position.z = this->direction.z * this->speed * g_step + this->position.z;
	this->StepFrame(this->animation, &this->frame);
	if (this->handle != -1) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->SetPosition(this->handle, &this->position);
			PaddedVector inverse;
			vNegate(&inverse, &this->direction);
			manager->SetDirection(this->handle, &inverse);
		}
	}
}

// Address: 0x000C22C0
// Whether the nearest player is moving and is within 12, or close and heading for the object
BOOL CPeopleBird::IsPlayerComing() {
	float strength = g_peopleShared->speeds[this->nearest];
	if (strength == 0.0f) {
		return FALSE;
	}
	if (!(this->distance > 12.0f)) {
		return TRUE;
	}
	PaddedVector toObject;
	vDiff(&toObject, &this->position, &g_peopleShared->positions[this->nearest]);
	vNormalized(&toObject, &toObject);
	double distance = this->distance;
	if (distance > (g_peopleShared->random.get() + 0.3f) * strength * 30.0) {
		return FALSE;
	}
	if (vDot(&toObject, (D3DVECTOR *)&g_peopleShared->directions[this->nearest]) < 0.866f) {
		return FALSE;
	}
	vVecProd(&toObject, &toObject, (D3DVECTOR *)&g_peopleShared->directions[this->nearest]);
	this->nearestSide = toObject.y;
	return TRUE;
}
