/* CAttackMachine, CSquadAttack and CChainAttack */

#include "../Mission/MissionMachine.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000C4090
CSquadAttack::CSquadAttack() {
	this->state = 0;
}

// Address: 0x000C40A0
void CSquadAttack::SendNextMember() {
	CMissionObject * owner = this->owner;
	UINT flags = owner->flags;
	if (flags & 0x10) {
		this->state = 3;
		owner->flags |= 8;
		return;
	}
	MissionStateParams * params = this->params;
	if (owner->playerDistance > params->maxDistance || g_missionPlayer->playerBox < 0 || (flags & 0x2000)) {
		this->current = NULL;
		this->counter = 0;
	} else {
		this->counter--;
		if (this->counter <= 0) {
			if (owner->flags & 0x400) {
				this->counter = 1;
			} else {
				this->counter = params->frames;
			}
			for (; this->current != NULL; this->current = this->current->next) {
				if (this->current->flags & 0x40) {
					this->current->flags |= 2;
					this->PredictPlayerPosition(&this->current->aimPoint);
					this->current = this->current->next;
					break;
				}
			}
		}
	}
	if (this->current != NULL) {
		return;
	}
	this->owner->flags |= 8;
	this->state = 3;
	this->owner->speed = 0;
	this->counter = 0;
	CMissionObject * next = this->owner->chainNext;
	if (next != NULL) {
		next->chainPrev = 0;
		next->target = &g_missionPlayer->playerPosition;
		this->owner->chainNext = NULL;
	}
}

// Address: 0x000C41B0
void CChainAttack::Exec0() {
	// the states run once a frame
	if (!g_frame) {
		return;
	}
	(this->*g_chainAttackStates[this->state])();
	this->counter++;
}

// Address: 0x000C41D0
void CChainAttack::StartAtFirstMember() {
	this->state = 1;
	this->current = this->owner->firstMember;
}

// Address: 0x000C41F0
void CChainAttack::WaitForChase() {
	if (this->counter >= this->params->stepFrames) {
		CMissionObject * owner = this->owner;
		if (owner->chainPrev == 0) {
			UINT flags = owner->flags;
			if (flags & 2) {
				MissionObjectNode * node = g_missionPlayer->lists[owner->kind];
				CMissionMember * element = owner->firstMember;
				while (node != NULL) {
					CMissionObject * other = node->object;
					if (other != owner && (other->flags & 2)) {
						owner->flags = flags & ~2;
						return;
					}
					node = node->next;
				}
				while (element != NULL) {
					if (element->flags & 2) {
						owner->flags = flags & ~2;
						this->counter = this->params->stepFrames >> 1;
						return;
					}
					element = element->next;
				}
			}
		}
		if (owner->flags & 2) {
			this->state = 2;
		}
	}
}

// Address: 0x000C42A0
void CChainAttack::StartShots() {
	if (this->owner->chainPrev == 0) {
		this->owner->attacksLeft = this->params->attackCount;
		this->owner->flags |= 8;
		this->current = this->owner->firstMember;
	}
	this->turnCounter = 0;
	this->state = 3;
}

// Address: 0x000C42E0
void CChainAttack::PassTurn() {
	CMissionObject * owner = this->owner;
	UINT flags = owner->flags;
	if ((flags & 0x10) || (flags & 2) == 0) {
		this->state = 0;
		owner->flags &= ~2;
		return;
	}
	if (owner->chainPrev == 0) {
		if (this->counter >= this->params->stepFrames) {
			this->counter = 0;
			owner->flags |= 0x80000000;
			this->owner->attacksLeft = this->params->attackCount;
		}
		owner = this->owner;
		flags = owner->flags;
		if ((flags & 0x80000000) == 0) {
			for (CMissionObject * chain = owner->chainNext; chain != NULL; chain = chain->chainNext) {
				if (chain->flags & 0x80000000) {
					return;
				}
			}
			if ((g_missionPlayer->playerBox >= 0 || owner->kind == 8) && (flags & 0x2000) == 0) {
				float dx = owner->position.x - g_missionPlayer->playerPosition.x;
				float dz = owner->position.z - g_missionPlayer->playerPosition.z;
				float radius = this->params->radius;
				if (radius * radius >= dx * dx + dz * dz) {
					return;
				}
			}
			for (CMissionObject * chain = this->owner; chain != NULL; chain = chain->chainNext) {
				chain->flags &= ~2;
			}
			return;
		}
	}
	if ((flags & 0x80000000) == 0) {
		this->current = owner->firstMember;
		if (owner->chainPrev == 0) {
			owner->attacksLeft = this->params->attackCount;
			this->turnCounter = this->params->turnFrames;
		}
		return;
	}
	if (owner->attacksLeft > 0 && this->current != NULL) {
		this->turnCounter++;
		if (this->turnCounter >= this->params->turnFrames) {
			this->turnCounter = 0;
			if (this->current->flags & 0x40) {
				this->current->flags |= 0x80000002;
				this->owner->attacksLeft--;
			}
			CMissionMember * nx = this->current->next;
			this->current = nx;
			if (nx == NULL) {
				if (this->owner->chainNext != NULL && (this->owner->chainNext->flags & 0x40) && this->owner->attacksLeft > 0) {
					this->owner->chainNext->attacksLeft = this->owner->attacksLeft;
					this->owner->chainNext->flags |= 0x8000000A;
				}
			}
		}
	} else {
		owner->flags = flags & 0x7FFFFFFF;
		this->current = this->owner->firstMember;
	}
}

// Address: 0x000C44D0
CChainAttack::CChainAttack() {
	this->state = 0;
	this->turnCounter = 0;
	this->counter = 0;
}

// Address: 0x0021615C
ChainAttackState g_chainAttackStates[4] = {
	&CChainAttack::StartAtFirstMember,
	&CChainAttack::WaitForChase,
	&CChainAttack::StartShots,
	&CChainAttack::PassTurn
};
