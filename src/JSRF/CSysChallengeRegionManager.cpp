/* JSRF Decompilation: JSRF/CSysChallengeRegionManager.cpp
Object part 0x00014ED0-0x00015418: CSysChallengeRegionManager (vtable
0x001C4544, one slot; global g_ChallengeRegionManager at 0x001EB994), see
CSysChallengeRegionManager.hpp.

Edges. 0x15130 calls 0x15040, the only call inside the part, and it is from a
higher to a lower address, so it is no evidence of an edge. The part in front
(the class of the global at 0x1EB938, CarriedBall.cpp) ends with its
scalar deleting destructor at 0x14E80; the part behind (CClothGrid_MAYBE,
ClothGrid_MAYBE.cpp) starts with a constructor at 0x15420. No object
boundary falls at either place, so these may be one object. The float 1/60
at 0x1C4548 follows the vtable.

The scalar deleting destructor 0x00015110 is generated where the global is
defined (inline destructor), as for g_DeathWarpManager.
*/

#include "CSysChallengeRegionManager.hpp"

// Address: 0x00015110
// Status: matching
// CSysChallengeRegionManager::`scalar_deleting_destructor', generated with
// the global.

// Address: 0x00015130
// Status: matching
// Moves every member through the steps of every region. A region's record of
// a member is made when the member is first tested against it and stays until
// the region is freed. A step needs the member (position inside the volumes
// of the step, and the state the step wants) to gather an amount or stay a
// while, or just to be in the state; being inside the fail volumes restarts
// the region. Each case is written out because the original is: the
// identical tails are merged by the compiler.
void CSysChallengeRegionManager::calledDuringExec0Default() {
	for (ChallengeMember * member = this->members; member != NULL; member = member->next) {
		for (ChallengeRegion * region = this->regions; region != NULL; region = region->next) {
			if (region->progress[member->controllerIndex] == NULL) {
				region->progress[member->controllerIndex] = (ChallengeProgress *)operator new(sizeof(ChallengeProgress));
				region->progress[member->controllerIndex]->done = FALSE;
				region->progress[member->controllerIndex]->failed = FALSE;
				region->progress[member->controllerIndex]->step = 0;
				region->progress[member->controllerIndex]->time = 0.0f;
				region->progress[member->controllerIndex]->amount = 0.0f;
			}
			ChallengeProgress * progress = region->progress[member->controllerIndex];
			if (progress != NULL && progress->failed == 0 && progress->done == 0) {
				ChallengeStep * step = &region->data->steps[progress->step];
				switch (step->kind) {
				case 0:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 1) {
							progress->amount = member->amount + progress->amount;
							if (progress->amount >= step->amount) {
								progress->step++;
								progress->amount = 0.0f;
								progress->time = 0.0f;
							}
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 1:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 1) {
							progress->time = progress->time + 0.016666668f;
							if (progress->time >= step->seconds) {
								progress->step++;
								progress->amount = 0.0f;
								progress->time = 0.0f;
							}
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 2:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 2) {
							progress->amount = member->amount + progress->amount;
							if (progress->amount >= step->amount) {
								progress->step++;
								progress->amount = 0.0f;
								progress->time = 0.0f;
							}
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 3:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 2) {
							progress->time = progress->time + 0.016666668f;
							if (progress->time >= step->seconds) {
								progress->step++;
								progress->amount = 0.0f;
								progress->time = 0.0f;
							}
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 4:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 3) {
							progress->step++;
							progress->amount = 0.0f;
							progress->time = 0.0f;
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 5:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 4) {
							progress->step++;
							progress->amount = 0.0f;
							progress->time = 0.0f;
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 6:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 5) {
							progress->step++;
							progress->amount = 0.0f;
							progress->time = 0.0f;
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 7:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 6) {
							progress->step++;
							progress->amount = 0.0f;
							progress->time = 0.0f;
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 8:
					if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->volumes, step->volumeCount)) {
						if (member->state == 7) {
							progress->step++;
							progress->amount = 0.0f;
							progress->time = 0.0f;
						}
					} else if (this->IsInsideVolumes(&member->position, (D3DVECTOR *)step->failVolumes, step->failCount)) {
						progress->failed = TRUE;
						progress->step = 0;
						progress->amount = 0.0f;
						progress->time = 0.0f;
					}
					break;
				case 9:
					progress->done = TRUE;
				}
			}
		}
	}
}

// Address: 0x0018ACF0
// Status: matching
// Symbol: _$E1
// Address: 0x0018C940
// Status: matching
// Symbol: _$E2
// Address: 0x0001EB994
CSysChallengeRegionManager g_ChallengeRegionManager;

// Address: 0x00014ED0
// Status: matching
// Adds a region.
ChallengeRegion * CSysChallengeRegionManager::AddRegion(ChallengeSteps * data) {
	ChallengeRegion * region = (ChallengeRegion *)operator new(sizeof(ChallengeRegion));
	region->data = data;
	for (UINT i = 0; i < 32; i++) {
		region->progress[i] = NULL;
	}
	region->next = NULL;
	*this->regionsTail = region;
	region->prevNext = this->regionsTail;
	this->regionsTail = &region->next;
	return region;
}

// Address: 0x00014F20
// Status: matching
// Removes a region and frees its progress records.
void CSysChallengeRegionManager::freeChallengeRegion(ChallengeRegion * region) {
	*region->prevNext = region->next;
	if (region->next != NULL) {
		region->next->prevNext = region->prevNext;
	} else {
		this->regionsTail = region->prevNext;
	}
	for (UINT i = 0; i < 32; i++) {
		if (region->progress[i] != NULL) {
			operator delete(region->progress[i]);
		}
	}
	operator delete(region);
}

// Address: 0x00014F90
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
ChallengeMember * CSysChallengeRegionManager::AddMember(UINT controllerIndex) {
	ChallengeMember * member = (ChallengeMember *)operator new(sizeof(ChallengeMember));
	member->controllerIndex = controllerIndex;
	member->position.x = 0.0f;
	member->position.y = 0.0f;
	member->position.z = 0.0f;
	member->state = 0;
	member->amount = 0.0f;
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Address: 0x00014FD0
// Status: matching
void CSysChallengeRegionManager::RemoveMember(ChallengeMember * member) {
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x00015010
// Status: matching
// Where the member is, what it is doing and how much it has gathered.
void CSysChallengeRegionManager::SetMemberState(ChallengeMember * member, D3DVECTOR * position, int state, int amount) {
	member->position = *position;
	member->state = state;
	*(int *)&member->amount = amount;
}

// Address: 0x00015040
// Status: matching
// Whether the point is inside one of the volumes. Ignores this.
BOOL CSysChallengeRegionManager::IsInsideVolumes(D3DVECTOR * point, D3DVECTOR * volumes, UINT count) {
	for (UINT i = 0; i < count; i++) {
		if (someVecsDirectionCheck(point, volumes + i * 12)) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00015090
// Status: matching
// Whether the member has finished the region (0 if it has no record yet).
// Ignores this, like the three that follow.
UINT CSysChallengeRegionManager::IsRegionDone(ChallengeRegion * region, UINT controllerIndex) {
	ChallengeProgress * progress = region->progress[controllerIndex];
	if (progress != NULL) {
		return progress->done;
	}
	return 0;
}

// Address: 0x000150B0
// Status: matching
void CSysChallengeRegionManager::ClearRegionDone(ChallengeRegion * region, UINT controllerIndex) {
	ChallengeProgress * progress = region->progress[controllerIndex];
	if (progress != NULL) {
		progress->done = FALSE;
	}
}

// Address: 0x000150D0
// Status: matching
// Whether the member has failed the region.
UINT CSysChallengeRegionManager::IsRegionFailed(ChallengeRegion * region, UINT controllerIndex) {
	ChallengeProgress * progress = region->progress[controllerIndex];
	if (progress != NULL) {
		return progress->failed;
	}
	return 0;
}

// Address: 0x000150F0
// Status: matching
void CSysChallengeRegionManager::ClearRegionFailed(ChallengeRegion * region, UINT controllerIndex) {
	ChallengeProgress * progress = region->progress[controllerIndex];
	if (progress != NULL) {
		progress->failed = FALSE;
	}
}

inline CSysChallengeRegionManager::~CSysChallengeRegionManager() {
}
