/* CMissionMachine_MAYBE, CFlockState_MAYBE and CFlockChain_MAYBE */

#include "../Mission/MissionMachine.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000C4090
CFlockState_MAYBE::CFlockState_MAYBE() {
	this->state = 0;
}

// Address: 0x000C40A0
void CFlockState_MAYBE::PlaceNextNode() {
	CFlock * owner = this->owner;
	UINT flags = owner->flags;
	if (flags & 0x10) {
		this->state = 3;
		owner->flags |= 8;
		return;
	}
	MissionStateParams * params = this->params;
	if (owner->playerDistance > params->maxDistance_MAYBE || g_missionPlayer->playerBox < 0 || (flags & 0x2000)) {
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
					this->PointOnCurve(&this->current->wanderCentre_MAYBE);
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
	CFlock * next = this->owner->chainNext;
	if (next != NULL) {
		next->chainPrev = 0;
		next->target = &g_missionPlayer->playerPosition;
		this->owner->chainNext = NULL;
	}
}

// Address: 0x000C41B0
void CFlockChain_MAYBE::Exec0() {
	// the states run once a frame
	if (!g_frame) {
		return;
	}
	(this->*g_chainStateFuncs[this->state])();
	this->counter++;
}

// Address: 0x000C41D0
void CFlockChain_MAYBE::StartAtFirstNode() {
	this->state = 1;
	this->current = this->owner->first;
}

// Address: 0x000C41F0
void CFlockChain_MAYBE::State1() {
	if (this->counter >= this->params->stepFrames) {
		CFlock * owner = this->owner;
		if (owner->chainPrev == 0) {
			UINT flags = owner->flags;
			if (flags & 2) {
				MissionObjectNode * node = g_missionPlayer->lists[owner->kind];
				CPathNode * element = owner->first;
				while (node != NULL) {
					CFlock * other = node->object;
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
void CFlockChain_MAYBE::State2() {
	if (this->owner->chainPrev == 0) {
		this->owner->pathCount = this->params->pathCount;
		this->owner->flags |= 8;
		this->current = this->owner->first;
	}
	this->index = 0;
	this->state = 3;
}

// Address: 0x000C42E0
void CFlockChain_MAYBE::State3() {
	CFlock * owner = this->owner;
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
			this->owner->pathCount = this->params->pathCount;
		}
		owner = this->owner;
		flags = owner->flags;
		if ((flags & 0x80000000) == 0) {
			for (CFlock * chain = owner->chainNext; chain != NULL; chain = chain->chainNext) {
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
			for (CFlock * chain = this->owner; chain != NULL; chain = chain->chainNext) {
				chain->flags &= ~2;
			}
			return;
		}
	}
	if ((flags & 0x80000000) == 0) {
		this->current = owner->first;
		if (owner->chainPrev == 0) {
			owner->pathCount = this->params->pathCount;
			this->index = this->params->loopCount_MAYBE;
		}
		return;
	}
	if (owner->pathCount > 0 && this->current != NULL) {
		this->index++;
		if (this->index >= this->params->loopCount_MAYBE) {
			this->index = 0;
			if (this->current->flags & 0x40) {
				this->current->flags |= 0x80000002;
				this->owner->pathCount--;
			}
			CPathNode * nx = this->current->next;
			this->current = nx;
			if (nx == NULL) {
				if (this->owner->chainNext != NULL && (this->owner->chainNext->flags & 0x40) && this->owner->pathCount > 0) {
					this->owner->chainNext->pathCount = this->owner->pathCount;
					this->owner->chainNext->flags |= 0x8000000A;
				}
			}
		}
	} else {
		owner->flags = flags & 0x7FFFFFFF;
		this->current = this->owner->first;
	}
}

// Address: 0x000C44D0
CFlockChain_MAYBE::CFlockChain_MAYBE() {
	this->state = 0;
	this->index = 0;
	this->counter = 0;
}

// Address: 0x0021615C
ChainStateFunc g_chainStateFuncs[4] = {
	&CFlockChain_MAYBE::StartAtFirstNode,
	&CFlockChain_MAYBE::State1,
	&CFlockChain_MAYBE::State2,
	&CFlockChain_MAYBE::State3
};
