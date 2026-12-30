#include <string.h>
#include "CHarrier.hpp"
#include "../Core/TickRate.hpp"


// Address: 0x00217508
static TagMarkSource g_harrierTagMark = {
	{ {
		{ -76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, 98.4694f },
		{ -76.259995f, -20.338135f, 98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ -76.259995f, 40.f, -98.4694f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 26.0f, 0.0f },
	{ 0.0f, 9.0f, 0.0f }
};

// Address: 0x002175B0
TagData g_harrierTag = {
	{ {
		{ -76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, 98.4694f },
		{ -76.259995f, -20.338135f, 98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ -76.259995f, 40.f, -98.4694f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 26.0f, 0.0f },
	&g_harrierTagMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x00217668
PointWalkParams g_harrierParams = {
	0.055555556f, 2.7777777f, 0.027777778f, 100.0f, 300.0f, 700.0f, 10.0f, 0xAAA, 1.3333334f, 0x10, 350.0f
};

// Address: 0x00217694
HarrierRecord g_harrierRecord = {
	0x6B, 1, 350.0f, 6, 0x6B, 1, 0x6B, 0x5A, 0
};

// Address: 0x002176B8
static ColliderSpherePart g_harrierColliderParts[3] = {
	{ { { 0.0f, 0.0f, -30.0f }, 20.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_HARRIER },
	{ { { 0.0f, 0.0f, 0.0f }, 20.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_HARRIER },
	{ { { 0.0f, 0.0f, 30.0f }, 20.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_HARRIER }
};
// Address: 0x00217724
ColliderSphere g_harrierCollider = { g_harrierColliderParts, 3, { { 0.0f, 8.0f, 0.0f }, 11.0f } };

// Address: 0x0021773C
// Where throws and effects start, in model space
static D3DVECTOR g_harrierMissilePlaces[4] = {
	{ -36.691f, -5.68f, 8.737f },
	{ 36.691f, -5.68f, 8.737f },
	{ -31.3f, -5.68f, 7.657f },
	{ 31.3f, -5.68f, 7.657f }
};
// Address: 0x0021776C
static D3DVECTOR g_harrierHoverEffectPlaces[2] = {
	{ -11.1991f, -6.6892f, -15.595f },
	{ 11.1991f, -6.6892f, -15.595f }
};
// Address: 0x00217784
static D3DVECTOR g_harrierFlyEffectPlaces[2] = {
	{ -7.6264f, -1.0618f, 19.7616f },
	{ 7.6264f, -1.0618f, 19.7616f }
};

// Address: 0x0021779C
HarrierState g_harrierStates[12] = {
	&CHarrier::PlaceAtStart, &CHarrier::WaitForPlayer, &CHarrier::Patrol, &CHarrier::WatchPlayer,
	&CHarrier::TurnToPoint, &CHarrier::BlowUp, &CHarrier::HideAfterBlast, &CHarrier::Remove,
	&CHarrier::HoldFire, &CHarrier::StartAttack, &CHarrier::LaunchMissile, &CHarrier::Rearm
};

// Address: 0x000DC490
// Runs the mode's state and updates the owner's effects
void CHarrier::UpdatePose() {
	(this->*g_harrierStates[8 + this->mode])();
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + 0x8000);
	RotateX(this->owner->angles.x);
	RotateZ(this->owner->angles.z);
	this->UpdateCollision();
	if (g_frame && this->tag != -1 && !(this->owner->flags & eOBJECTFLAG_WAITS)) {
		g_missionGeometry->RefreshTagPosition(this->tag);
	}
	if (this->state != STATE_PATROL) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			D3DVECTOR normal;
			normal.x = 0.0f;
			normal.y = -1.0f;
			normal.z = 0.0f;
			D3DVECTOR * source = g_harrierHoverEffectPlaces;
			int * handle = this->effectHandles;
			for (int count = 2; count != 0; count--, handle++, source++) {
				D3DVECTOR vertex;
				TransformVertex(&vertex, source);
				if (handle[0] < 0 || effects->IsOver(handle[0]) != 0) {
					handle[0] = effects->CreateEffect(eEFFECT_HARRIERHOVER, &vertex, &normal);
					effects->SetBlend(handle[0], 1.0f);
				} else {
					effects->SetPosition(handle[0], &vertex);
				}
				if (handle[2] >= 0) {
					effects->DeleteEffect(handle[2]);
					handle[2] = -1;
				}
			}
		}
		this->owner->StopSoundHandle(&this->flySound);
		if (!g_frame) {
			// the sound updates once a frame
		} else if (this->owner->IsSoundHandlePlaying(this->hoverSound)) {
			this->owner->MoveSoundHandle(this->hoverSound, &this->owner->position);
		} else {
			this->hoverSound = this->owner->PlayEventSound(eENEMYSOUND_HOVER, &this->owner->position);
		}
		PopMatrix();
		return;
	}
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		D3DVECTOR normal;
		normal.x = 0.0f;
		normal.y = 0.0f;
		normal.z = 1.0f;
		D3DVECTOR * source = g_harrierFlyEffectPlaces;
		int * handle = this->effectHandles + 2;
		for (int count = 2; count != 0; count--, handle++, source++) {
			D3DVECTOR vertex;
			TransformVertex(&vertex, source);
			TransformNormal(&normal, &normal);
			if (handle[0] >= 0) {
				effects->SetPosition(handle[0], &vertex);
				effects->SetDirection(handle[0], &normal);
			} else {
				handle[0] = effects->CreateEffect(eEFFECT_HARRIERFLY, &vertex, &normal);
				effects->SetBlend(handle[0], 1.0f);
			}
			if (handle[-2] >= 0) {
				effects->DeleteEffect(handle[-2]);
				handle[-2] = -1;
			}
		}
	}
	this->owner->StopSoundHandle(&this->hoverSound);
	if (!g_frame) {
	} else if (this->owner->IsSoundHandlePlaying(this->flySound)) {
		this->owner->MoveSoundHandle(this->flySound, &this->owner->position);
	} else {
		this->flySound = this->owner->PlayEventSound(eENEMYSOUND_FLY, &this->owner->position);
	}
	PopMatrix();
}

// Address: 0x000DC750
// Moves the owner to the position and checks whether the tag was hit
void CHarrier::UpdateContacts() {
	this->owner->position = this->position;
	// the tag and points update once a frame
	if (g_frame && !(this->owner->flags & FLAG_PAINTED)) {
		if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->owner->flags |= FLAG_PAINTED;
			this->state = STATE_BLOW_UP;
			this->owner->CountDefeated(1);
			this->releasePoint = 1;
		} else {
			AddMapObject(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointPosition(this->point, &this->owner->position);
		}
	}
}

// Address: 0x000DC800
// Turns toward the player
void CHarrier::WatchPlayer() {
	if (!(this->owner->flags & FLAG_RIDDEN)) {
		Angles angles = this->owner->angles;
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		this->TurnTowardPoint(&angles.x, this->owner->playerDistance, &direction);
		if (this->mode == MODE_HOLD_FIRE && this->IsPlayerInAttackRange()) {
			int turn = angles.y - this->owner->angles.y;
			turn = max(turn, -turn);
			// a defect: turn is an angle, not a cosine; only an exact aim is below 0.7
			if ((float)turn > 0.7f) {
				this->mode = MODE_START_ATTACK;
			}
		}
		this->owner->angles.y = angles.y;
	} else if (this->mode == MODE_HOLD_FIRE && this->IsPlayerInAttackRange()) {
		this->mode = MODE_START_ATTACK;
	}
}

// Address: 0x000DC8E0
// Mode 2: throws from the four places in turn
void CHarrier::LaunchMissile() {
	if (this->IsPlayerInAttackRange()) {
		// the wait between throws counts frames
		if (!g_frame) return;
		this->countdown--;
		if (this->countdown > 0) {
			return;
		}
		this->owner->flags |= FLAG_SHOOTS;
		this->countdown = this->record->shotInterval;
		D3DVECTOR direction;
		direction.x = 0.0f;
		direction.y = 0.0f;
		direction.z = -1.0f;
		PushMatrix();
		TranslateCoord(&this->position);
		RotateY(this->owner->angles.y + 0x8000);
		D3DVECTOR vertex;
		TransformVertex(&vertex, &g_harrierMissilePlaces[this->nextPlace]);
		TransformNormal(&direction, &direction);
		SpawnMissile(&vertex, &direction, this->owner->m_ActID);
		this->owner->PlayEventSound(eENEMYSOUND_FIRE, &vertex);
		PopMatrix();
		this->nextPlace++;
		if (this->nextPlace >= 4) {
			this->nextPlace = 0;
		}
	} else {
		this->mode = MODE_REARM;
		this->countdown = this->record->rearmFrames;
	}
}
