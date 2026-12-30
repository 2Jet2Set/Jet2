/* State machine of a CMissionObject mission object: runs its effects, ribbons, shots and sounds */

#include "CTrainMachine.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021B0F0
static TrainMachineState g_trainStates[32] = {
	&CTrainMachine::ChooseAttack,
	&CTrainMachine::Wait,
	&CTrainMachine::StartPairs,
	&CTrainMachine::WaitForPair,
	&CTrainMachine::SlowForPair,
	&CTrainMachine::PlacePairRibbons,
	&CTrainMachine::FeedPairRibbons,
	&CTrainMachine::EndPairs,
	&CTrainMachine::StartSingles,
	&CTrainMachine::WaitForSingle,
	&CTrainMachine::SlowForSingle,
	&CTrainMachine::PlaceSingleRibbon,
	&CTrainMachine::FeedSingleRibbon,
	&CTrainMachine::EndSingles,
	&CTrainMachine::StartTriples,
	&CTrainMachine::WaitForTriple,
	&CTrainMachine::SlowForTriple,
	&CTrainMachine::PlaceTripleRibbons,
	&CTrainMachine::FeedTripleRibbons,
	&CTrainMachine::EndTriples,
	&CTrainMachine::StartGuns,
	&CTrainMachine::WaitForGun,
	&CTrainMachine::SlowForGun,
	&CTrainMachine::ShootGun,
	&CTrainMachine::CloseGun,
	&CTrainMachine::EndGuns,
	&CTrainMachine::StartBothGuns,
	&CTrainMachine::WaitForBothGuns,
	&CTrainMachine::SlowForBothGuns,
	&CTrainMachine::ShootBothGuns,
	&CTrainMachine::CloseBothGuns,
	&CTrainMachine::EndBothGuns
};

// Address: 0x0021B170
// Effect positions on the model's bones, the bones, and the order the effects run in
static D3DVECTOR g_ribbonPlace = { 0.0f, 71.229f, 56.9943f };
// Address: 0x0021B17C
static int g_ribbonParts[4] = { 0x12, 0x14, 5, 7 };
// Address: 0x0021B18C
static D3DVECTOR g_shotEffectPlace = { 0.0f, 22.3439f, -82.3802f };
// Address: 0x0021B198
static D3DVECTOR g_shotOrigin = { -9.0f, 0.0f, -80.0f };
// Address: 0x0021B1A4
static int g_shotParts[2] = { 0x15, 8 };
// Address: 0x0021B1AC
static D3DVECTOR g_effectPlaceFirst = { 0.0f, 40.6981f, 70.4582f };
// Address: 0x0021B1B8
static D3DVECTOR g_effectPlaceSecond = { 0.0f, 48.7832f, 61.8721f };
// Address: 0x0021B1C4
static D3DVECTOR g_effectPlaceThird = { 0.0f, 71.229f, 56.9943f };
// Address: 0x0021B1D0
static int g_effectParts[4] = { 0x12, 0x14, 5, 7 };
// Address: 0x0021B1E0
static D3DVECTOR g_gunSoundPlace = { 0.0f, 0.0f, -80.0f };
// Address: 0x0021B1EC
static int g_gunParts[2] = { 0x15, 8 };
// Address: 0x0021B1F4
static int g_pairNextEffect[4] = { 1, 0, 3, 2 };
// Address: 0x0021B204
static int g_effectOrder[5] = { 2, 0, 3, 1, -1 };

// Address: 0x000F2090
// Waits 60 frames, then goes to state 8 if the owner has flag 0x4000000, else state 2
void CTrainMachine::ChooseAttack() {
	CMissionObject * owner = this->owner;
	this->state = STATE_WAIT;
	this->next = (owner->flags & eTRAINFLAG_HALFPAINTED) ? STATE_START_SINGLES : STATE_START_PAIRS;
	this->counter = 0x3C;
	owner->flags &= ~eTRAINFLAG_FAR;
}

// Address: 0x000F20D0
// Waits for the counter, then goes to the state in next
void CTrainMachine::Wait() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = this->next;
	}
}

// Address: 0x000F20F0
void CTrainMachine::WaitForPair() {
	if (this->effectStates[this->firstEffect] == PART_RUNS) {
		this->state = STATE_SLOW_FOR_PAIR;
		this->counter = 0x78;
		this->owner->flags |= eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F2120
void CTrainMachine::SlowForPair() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = STATE_PLACE_PAIR_RIBBONS;
		this->owner->flags &= ~eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F2140
// Once no effect runs, waits and goes to state 0x14, or to state 0 if the owner is done or too far away
void CTrainMachine::EndPairs() {
	BOOL idle = TRUE;
	if (this->effectStates[0] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[1] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[2] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[3] == PART_OFF && idle) {
		if ((this->owner->flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0) {
			this->state = STATE_WAIT;
			this->next = STATE_START_GUNS;
			this->counter = 0x78;
		} else {
			this->state = STATE_CHOOSE_ATTACK;
		}
	}
}

// Address: 0x000F21A0
void CTrainMachine::WaitForSingle() {
	if (this->effectStates[this->effectIndex] == PART_RUNS) {
		this->state = STATE_SLOW_FOR_SINGLE;
		this->counter = 0x3C;
		this->owner->flags |= eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F21D0
void CTrainMachine::SlowForSingle() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = STATE_PLACE_SINGLE_RIBBON;
		this->owner->flags &= ~eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F21F0
// As State7, continuing at state 0xE
void CTrainMachine::EndSingles() {
	BOOL idle = TRUE;
	if (this->effectStates[0] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[1] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[2] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[3] == PART_OFF && idle) {
		if ((this->owner->flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0) {
			this->state = STATE_WAIT;
			this->next = STATE_START_TRIPLES;
			this->counter = 0x78;
		} else {
			this->state = STATE_CHOOSE_ATTACK;
		}
	}
}

// Address: 0x000F2250
void CTrainMachine::WaitForTriple() {
	if (this->effectStates[this->effectIndex] == PART_RUNS) {
		this->state = STATE_SLOW_FOR_TRIPLE;
		this->counter = 0x78;
		this->owner->flags |= eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F2280
void CTrainMachine::SlowForTriple() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = STATE_PLACE_TRIPLE_RIBBONS;
		this->owner->flags &= ~eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F22A0
// As State7, continuing at state 0x1A
void CTrainMachine::EndTriples() {
	BOOL idle = TRUE;
	if (this->effectStates[0] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[1] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[2] != PART_OFF) {
		idle = FALSE;
	}
	if (this->effectStates[3] == PART_OFF && idle) {
		if ((this->owner->flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0) {
			this->state = STATE_WAIT;
			this->next = STATE_START_BOTH_GUNS;
			this->counter = 0x78;
		} else {
			this->state = STATE_CHOOSE_ATTACK;
		}
	}
}

// Address: 0x000F2300
void CTrainMachine::WaitForGun() {
	if (this->gunStates[this->step] == PART_RUNS) {
		this->state = STATE_SLOW_FOR_GUN;
		this->counter = 0x3C;
		this->owner->flags |= eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F2330
void CTrainMachine::SlowForGun() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = STATE_SHOOT_GUN;
		this->owner->flags &= ~eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F2350
// Once both animations are off, waits and goes to state 2, or to state 0 if the owner is done or too far away
void CTrainMachine::EndGuns() {
	if (this->gunStates[0] == PART_OFF && this->gunStates[1] == PART_OFF) {
		if ((this->owner->flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0) {
			this->state = STATE_WAIT;
			this->next = STATE_START_PAIRS;
			this->counter = 0xF0;
		} else {
			this->state = STATE_CHOOSE_ATTACK;
		}
	}
}

// Address: 0x000F2390
void CTrainMachine::WaitForBothGuns() {
	if (this->gunStates[0] == PART_RUNS) {
		this->state = STATE_SLOW_FOR_BOTH_GUNS;
		this->counter = 0x3C;
		this->owner->flags |= eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F23C0
void CTrainMachine::SlowForBothGuns() {
	this->counter--;
	if (this->counter <= 0) {
		this->state = STATE_SHOOT_BOTH_GUNS;
		this->owner->flags &= ~eTRAINFLAG_SLOW;
	}
}

// Address: 0x000F23E0
// As State25, continuing at state 8
void CTrainMachine::EndBothGuns() {
	if (this->gunStates[0] == PART_OFF && this->gunStates[1] == PART_OFF) {
		if ((this->owner->flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0) {
			this->state = STATE_WAIT;
			this->next = STATE_START_SINGLES;
			this->counter = 0xF0;
		} else {
			this->state = STATE_CHOOSE_ATTACK;
		}
	}
}

// Address: 0x000F2420
// Starts a ribbon at the effect's position on the model (create), or adds a point to it, and moves its sound along
void CTrainMachine::LayRibbon(int index, BOOL create) {
	D3DVECTOR position;
	PushIdentityMatrix();
	this->body->model->Animate(this->body->pose, 0.0f);
	this->body->model->LoadMeshMatrix(g_ribbonParts[index]);
	TransformVertex(&position, &g_ribbonPlace);
	PopMatrix();
	if (create == 0) {
		CRibbon * ribbon = (CRibbon *)g_lpActMan->GetAction((eACTID)this->ribbons[index]);
		if (ribbon != NULL) {
			ribbon->AddPoint(&position);
		}
	} else {
		this->ribbons[index] = CreateRibbon(&position);
	}
	if (this->owner->IsSoundHandlePlaying(this->ribbonSounds[index])) {
		this->owner->MoveSoundHandle(this->ribbonSounds[index], &position);
	} else {
		this->ribbonSounds[index] = this->owner->PlayEventSound(eENEMYSOUND_RIBBON, &position);
	}
}

// Address: 0x000F2500
// Fires a shot from one of the two parts, with its effect and sound
void CTrainMachine::Shoot(int index) {
	D3DVECTOR direction;
	D3DVECTOR position;
	direction.x = 0.0f;
	direction.y = 0.0f;
	direction.z = -1.0f;
	PushIdentityMatrix();
	this->body->model->Animate(this->body->pose, 0.0f);
	this->body->model->LoadMeshMatrix(g_shotParts[index]);
	TransformVertex(&position, &g_shotOrigin);
	TransformNormal(&direction, &direction);
	MakeRailSlider(&position, &direction);
	TransformVertex(&position, &g_shotEffectPlace);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(eEFFECT_TRAINSHOT, &position, &direction);
	}
	PopMatrix();
	this->owner->PlayEventSound(eENEMYSOUND_TRAINSHOT, &position);
}

// Address: 0x000F25E0
// Moves the three effects of each running kind, and its sound, to their positions on the model
void CTrainMachine::MoveEffects() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects == NULL) {
		return;
	}
	PushIdentityMatrix();
	for (UINT i = 0; i < 4; i++) {
		if (this->body->clips[i] != NULL) {
			D3DVECTOR position;
			this->body->model->LoadMeshMatrix(g_effectParts[i]);
			TransformVertex(&position, &g_effectPlaceFirst);
			effects->SetPosition(this->effects[i * 3], &position);
			TransformVertex(&position, &g_effectPlaceSecond);
			effects->SetPosition(this->effects[i * 3 + 1], &position);
			TransformVertex(&position, &g_effectPlaceThird);
			effects->SetPosition(this->effects[i * 3 + 2], &position);
			if (!g_frame) {
				continue;   // sounds move once a frame
			}
			if (this->owner->IsSoundHandlePlaying(this->effectSounds[i])) {
				this->owner->MoveSoundHandle(this->effectSounds[i], &position);
			} else {
				this->effectSounds[i] = this->owner->PlayEventSound(eENEMYSOUND_TRAINEFFECT, &position);
			}
		}
	}
	PopMatrix();
}

// Address: 0x000F2710
CTrainMachine::CTrainMachine(CMissionObject * owner) {
	this->state = STATE_CHOOSE_ATTACK;
	memset(this->effectStates, 0, sizeof(this->effectStates));
	for (int i = 0; i < 4; i++) {
		this->ribbons[i] = -1;
		this->effectSounds[i] = -1;
		this->ribbonSounds[i] = -1;
	}
	this->gunSounds[0] = -1;
	this->gunSounds[1] = -1;
	this->firstEffect = 0;
	this->secondEffect = 2;
}

// Address: 0x000F2C10
// Runs the current state after advancing the animations and moving the effects and sounds. If the owner is done (flag
// 0x2000) it drops its effects and sounds instead. Beyond 300 from the player it winds the effects down.
void CTrainMachine::Exec0() {
	if (this->owner->flags & eOBJECTFLAG_BEATEN) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			for (int i = 0; i < 4; i++) {
				for (int j = 0; j < 3; j++) {
					effects->DeleteEffect(this->effects[i * 3 + j]);
				}
				this->owner->StopSoundHandle(&this->effectSounds[i]);
				this->owner->StopSoundHandle(&this->ribbonSounds[i]);
			}
		}
		this->owner->StopSoundHandle(&this->gunSounds[0]);
		this->owner->StopSoundHandle(&this->gunSounds[1]);
		return;
	}
	for (UINT i = 0; i < 4; i++) {
		if (this->body->clips[i] != NULL) {
			if (this->effectStates[i] == PART_STARTS) {
				if (AdvanceMotionFrame(this->body->clips[i], &this->body->frames[i], 0.5f * g_step, TRUE)) {
					this->body->clips[i] = this->body->animations[i + 6];
					this->body->frames[i] = 0.0f;
					this->effectStates[i] = PART_RUNS;
				}
			} else if (this->effectStates[i] == PART_STOPS) {
				if (AdvanceMotionFrame(this->body->clips[i], &this->body->frames[i], -0.5f * g_step, TRUE)) {
					this->body->clips[i] = NULL;
					this->body->frames[i] = 0.0f;
					this->effectStates[i] = PART_OFF;
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						effects->DeleteEffect(this->effects[i * 3]);
						effects->DeleteEffect(this->effects[i * 3 + 1]);
						effects->DeleteEffect(this->effects[i * 3 + 2]);
					}
				}
				this->owner->StopSoundHandle(&this->ribbonSounds[i]);
			}
		}
	}
	this->body->model->Animate(this->body->pose, 0.0f);
	this->MoveEffects();
	for (UINT i = 0; i < 2; i++) {
		if (this->body->gunClips[i] != NULL) {
			D3DVECTOR position;
			PushIdentityMatrix();
			this->body->model->LoadMeshMatrix(g_gunParts[i]);
			TransformVertex(&position, &g_gunSoundPlace);
			PopMatrix();
			if (!g_frame) {
			} else if (this->owner->IsSoundHandlePlaying(this->gunSounds[i])) {
				this->owner->MoveSoundHandle(this->gunSounds[i], &position);
			} else {
				this->gunSounds[i] = this->owner->PlayEventSound(eENEMYSOUND_TRAINGUN, &position);
			}
			if (this->gunStates[i] == PART_STARTS) {
				if (AdvanceMotionFrame(this->body->gunClips[i], &this->body->gunFrames[i], 0.5f * g_step, TRUE)) {
					this->body->gunClips[i] = this->body->animations[i + 12];
					this->body->secondGunClips[i] = this->body->animations[i + 16];
					this->body->gunFrames[i] = 0.0f;
					this->gunStates[i] = PART_RUNS;
					this->owner->StopSoundHandle(&this->gunSounds[i]);
				}
			} else if (this->gunStates[i] == PART_STOPS) {
				if (AdvanceMotionFrame(this->body->gunClips[i], &this->body->gunFrames[i], -0.5f * g_step, TRUE)) {
					this->body->gunClips[i] = NULL;
					this->body->secondGunClips[i] = NULL;
					this->body->gunFrames[i] = 0.0f;
					this->gunStates[i] = PART_OFF;
					this->owner->StopSoundHandle(&this->gunSounds[i]);
				}
			}
		}
	}
	// Animations and effects move every tick. States count frames, so they run once a frame.
	if (!g_frame) {
		return;
	}
	(this->*g_trainStates[this->state])();
	UINT flags = this->owner->flags;
	if ((flags & (eTRAINFLAG_FAR | eOBJECTFLAG_BEATEN)) == 0 && this->owner->playerDistance > 300.0f) {
		this->owner->flags = flags | eTRAINFLAG_FAR;
		switch (this->state) {
		case STATE_CHOOSE_ATTACK:
		case STATE_WAIT:
			this->state = STATE_CHOOSE_ATTACK;
			return;
		case STATE_START_PAIRS:
		case STATE_WAIT_FOR_PAIR:
		case STATE_SLOW_FOR_PAIR:
		case STATE_PLACE_PAIR_RIBBONS:
		case STATE_FEED_PAIR_RIBBONS:
			this->SetEffectState(0, 1);
			this->SetEffectState(1, 1);
			this->SetEffectState(2, 1);
			this->SetEffectState(3, 1);
			this->owner->flags &= ~eTRAINFLAG_SLOW;
		case STATE_END_PAIRS:
			this->state = STATE_END_PAIRS;
			return;
		case STATE_START_SINGLES:
		case STATE_WAIT_FOR_SINGLE:
		case STATE_SLOW_FOR_SINGLE:
		case STATE_PLACE_SINGLE_RIBBON:
		case STATE_FEED_SINGLE_RIBBON:
			this->SetEffectState(0, 1);
			this->SetEffectState(1, 1);
			this->SetEffectState(2, 1);
			this->SetEffectState(3, 1);
			this->owner->flags &= ~eTRAINFLAG_SLOW;
		case STATE_END_SINGLES:
			this->state = STATE_END_SINGLES;
			return;
		case STATE_START_TRIPLES:
		case STATE_WAIT_FOR_TRIPLE:
		case STATE_SLOW_FOR_TRIPLE:
		case STATE_PLACE_TRIPLE_RIBBONS:
		case STATE_FEED_TRIPLE_RIBBONS:
			this->SetEffectState(0, 1);
			this->SetEffectState(1, 1);
			this->SetEffectState(2, 1);
			this->SetEffectState(3, 1);
			this->owner->flags &= ~eTRAINFLAG_SLOW;
		case STATE_END_TRIPLES:
			this->state = STATE_END_TRIPLES;
			return;
		case STATE_START_GUNS:
		case STATE_WAIT_FOR_GUN:
		case STATE_SLOW_FOR_GUN:
		case STATE_SHOOT_GUN:
		case STATE_CLOSE_GUN:
			this->SetGunState(0, 1);
			this->SetGunState(1, 1);
			this->owner->flags &= ~eTRAINFLAG_SLOW;
		case STATE_END_GUNS:
			this->state = STATE_END_GUNS;
			return;
		case STATE_START_BOTH_GUNS:
		case STATE_WAIT_FOR_BOTH_GUNS:
		case STATE_SLOW_FOR_BOTH_GUNS:
		case STATE_SHOOT_BOTH_GUNS:
		case STATE_CLOSE_BOTH_GUNS:
			this->SetGunState(0, 1);
			this->SetGunState(1, 1);
			this->owner->flags &= ~eTRAINFLAG_SLOW;
		case STATE_END_BOTH_GUNS:
			this->state = STATE_END_BOTH_GUNS;
		}
	}
}

// Address: 0x000F3180
void CTrainMachine::StartPairs() {
	this->state = STATE_WAIT_FOR_PAIR;
	this->step = 0;
	this->effectIndex = 0;
	this->SetEffectState(this->firstEffect, 0);
	this->SetEffectState(this->secondEffect, 0);
}

// Address: 0x000F31C0
void CTrainMachine::FeedPairRibbons() {
	this->counter--;
	if (this->counter <= 0) {
		this->SetEffectState(this->firstEffect, TRUE);
		this->SetEffectState(this->secondEffect, TRUE);
		this->firstEffect = g_pairNextEffect[this->firstEffect];
		this->secondEffect = g_pairNextEffect[this->secondEffect];
		this->step++;
		if (this->step < 3) {
			this->state = STATE_WAIT_FOR_PAIR;
			this->SetEffectState(this->firstEffect, 0);
			this->SetEffectState(this->secondEffect, 0);
		} else {
			this->state = STATE_END_PAIRS;
		}
	} else if (this->counter >= 0x5A) {
		this->LayRibbon(this->firstEffect, 0);
		this->LayRibbon(this->secondEffect, 0);
	}
}

// Address: 0x000F3300
void CTrainMachine::StartSingles() {
	this->state = STATE_WAIT_FOR_SINGLE;
	this->step = 0;
	this->effectIndex = 2;
	this->SetEffectState(2, 0);
}

// Address: 0x000F3320
void CTrainMachine::FeedSingleRibbon() {
	this->counter--;
	if (this->counter <= 0) {
		this->SetEffectState(this->effectIndex, TRUE);
		this->step++;
		this->effectIndex = g_effectOrder[this->step];
		if (this->effectIndex != -1) {
			this->state = STATE_WAIT_FOR_SINGLE;
			this->SetEffectState(this->effectIndex, 0);
		} else {
			this->state = STATE_END_SINGLES;
		}
	} else if (this->counter >= 0x1E) {
		this->LayRibbon(this->effectIndex, 0);
	}
}

// Address: 0x000F33E0
void CTrainMachine::StartTriples() {
	this->state = STATE_WAIT_FOR_TRIPLE;
	this->step = 0;
	this->effectIndex = 0;
	this->SetEffectState(0, 0);
	this->SetEffectState(1, 0);
	this->SetEffectState(2, 0);
}

// Address: 0x000F3420
void CTrainMachine::FeedTripleRibbons() {
	this->counter--;
	if (this->counter <= 0) {
		if (this->step == 0) {
			this->step = 1;
			this->state = STATE_WAIT_FOR_TRIPLE;
			this->effectIndex = 3;
			this->SetEffectState(0, TRUE);
			this->SetEffectState(1, TRUE);
			this->SetEffectState(2, TRUE);
			this->SetEffectState(1, 0);
			this->SetEffectState(2, 0);
			this->SetEffectState(3, 0);
		} else {
			this->state = STATE_END_TRIPLES;
			this->SetEffectState(0, TRUE);
			this->SetEffectState(1, TRUE);
			this->SetEffectState(2, TRUE);
			this->SetEffectState(3, TRUE);
		}
	} else if (this->step == 0) {
		this->LayRibbon(0, 0);
		this->LayRibbon(1, 0);
		this->LayRibbon(2, 0);
	} else {
		this->LayRibbon(1, 0);
		this->LayRibbon(2, 0);
		this->LayRibbon(3, 0);
	}
}

// Address: 0x000F36E0
void CTrainMachine::StartGuns() {
	this->state = STATE_WAIT_FOR_GUN;
	this->step = 0;
	this->SetGunState(0, 0);
}

// Address: 0x000F3700
void CTrainMachine::CloseGun() {
	this->counter--;
	if (this->counter <= 0) {
		this->SetGunState(this->step, 1);
		this->step++;
		if (this->step < 2) {
			this->state = STATE_WAIT_FOR_GUN;
			this->SetGunState(1, 0);
		} else {
			this->state = STATE_END_GUNS;
		}
	}
}

// Address: 0x000F3750
void CTrainMachine::StartBothGuns() {
	this->state = STATE_WAIT_FOR_BOTH_GUNS;
	this->step = 0;
	this->SetGunState(0, 0);
	this->SetGunState(1, 0);
}

// Address: 0x000F3780
void CTrainMachine::CloseBothGuns() {
	this->counter--;
	if (this->counter <= 0) {
		this->SetGunState(0, 1);
		this->SetGunState(1, 1);
		this->state = STATE_END_BOTH_GUNS;
	}
}

// Address: 0x000F2770
CTrainMachine::~CTrainMachine() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			for (int j = 0; j < 3; j++) {
				effects->DeleteEffect(this->effects[i * 3 + j]);
			}
			this->owner->StopSoundHandle(&this->effectSounds[i]);
			this->owner->StopSoundHandle(&this->ribbonSounds[i]);
		}
	}
	this->owner->StopSoundHandle(&this->gunSounds[0]);
	this->owner->StopSoundHandle(&this->gunSounds[1]);
}

// Address: 0x000F2850
void CTrainMachine::PlacePairRibbons() {
	this->LayRibbon(this->firstEffect, 1);
	this->LayRibbon(this->secondEffect, 1);
	this->state = STATE_FEED_PAIR_RIBBONS;
	this->counter = 0x10E;
}

// Address: 0x000F2880
void CTrainMachine::PlaceSingleRibbon() {
	this->LayRibbon(this->effectIndex, 1);
	this->state = STATE_FEED_SINGLE_RIBBON;
	this->counter = 0x96;
}

// Address: 0x000F28A0
void CTrainMachine::PlaceTripleRibbons() {
	if (this->step == 0) {
		this->LayRibbon(0, 1);
		this->LayRibbon(1, 1);
		this->LayRibbon(2, 1);
	} else {
		this->LayRibbon(1, 1);
		this->LayRibbon(2, 1);
		this->LayRibbon(3, 1);
	}
	this->state = STATE_FEED_TRIPLE_RIBBONS;
	this->counter = 0x78;
}

// Address: 0x000F2900
void CTrainMachine::ShootGun() {
	this->Shoot(this->step);
	this->state = STATE_CLOSE_GUN;
	this->counter = 0x78;
}

// Address: 0x000F2920
void CTrainMachine::ShootBothGuns() {
	this->Shoot(0);
	this->Shoot(1);
	this->step++;
	if (this->step < 3) {
		this->state = STATE_SLOW_FOR_BOTH_GUNS;
		this->owner->flags |= eTRAINFLAG_SLOW;
		this->counter = 0x78;
	} else {
		this->state = STATE_CLOSE_BOTH_GUNS;
		this->counter = 0x78;
	}
}

// Address: 0x000F2970
// Starts an effect kind, or finishes it if finish is set: its model animation and three effects
inline void CTrainMachine::SetEffectState(int index, BOOL finish) {
	if (finish == 0) {
		if (this->effectStates[index] != PART_RUNS) {
			this->body->clips[index] = this->body->animations[index + 2];
			if (this->effectStates[index] == PART_OFF) {
				this->body->frames[index] = 0.0f;
			}
			this->effectStates[index] = PART_STARTS;
			CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (effects != NULL) {
				this->effects[index * 3] = effects->CreateEffect(eEFFECT_TRAINRIBBON, NULL, NULL);
				this->effects[index * 3 + 1] = effects->CreateEffect(eEFFECT_TRAINRIBBON2, NULL, NULL);
				this->effects[index * 3 + 2] = effects->CreateEffect(eEFFECT_TRAINRIBBON3, NULL, NULL);
			}
			this->body->model->Animate(this->body->pose, 0.0f);
			this->MoveEffects();
		}
	} else {
		if (this->effectStates[index] != PART_OFF) {
			this->body->clips[index] = this->body->animations[index + 2];
			if (this->effectStates[index] == PART_RUNS) {
				this->body->frames[index] = (float)this->body->clips[index]->frames - 1.0f;
			}
			this->effectStates[index] = PART_STOPS;
		}
	}
}

// Address: 0x000F2AA0
void CTrainMachine::SetGunState(int index, BOOL finish) {
	D3DVECTOR position;
	if (finish == 0) {
		if (this->gunStates[index] != PART_RUNS) {
			this->body->gunClips[index] = this->body->animations[index + 10];
			this->body->secondGunClips[index] = this->body->animations[index + 14];
			if (this->gunStates[index] == PART_OFF) {
				this->body->gunFrames[index] = 0.0f;
			}
			this->gunStates[index] = PART_STARTS;
			this->body->model->Animate(this->body->pose, 0.0f);
			PushIdentityMatrix();
			this->body->model->LoadMeshMatrix(g_gunParts[index]);
			TransformVertex(&position, &g_gunSoundPlace);
			PopMatrix();
			this->owner->PlayEventSound(eENEMYSOUND_TRAINGUNOPENS, &position);
		}
	} else if (this->gunStates[index] != PART_OFF) {
		this->body->gunClips[index] = this->body->animations[index + 10];
		this->body->secondGunClips[index] = this->body->animations[index + 14];
		if (this->gunStates[index] == PART_RUNS) {
			this->body->gunFrames[index] = (float)this->body->gunClips[index]->frames - 1.0f;
		}
		this->gunStates[index] = PART_STOPS;
	}
}
