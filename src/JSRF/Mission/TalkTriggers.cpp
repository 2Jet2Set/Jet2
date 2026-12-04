/* JSRF Decompilation: JSRF/Mission/TalkTriggers.cpp
The object after StageBin: the order the compiler emits StageBin in ends there.
*/

#include <string.h>
#include "RacePathManager.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CStageRegions.hpp"

inline BOOL IsRegionVisible(CStageRegions * regions, int id) {
	if (id >= 0 && (regions->visible[id >> 5] & (1 << (id & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0006C360
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// Lists the sorted objects (type 1) of the visible regions by depth (radix
// sort on the float bits) and returns the nearest depth.
float StageBin::ListSorted() {
	UINT i = 0;
	this->drawList = NULL;
	this->drawTail = &this->drawList;
	this->drawCount = 0;
	float nearest = 10000.0f;
	for (; i < this->fileVisuals->count; i++) {
		if (IsRegionVisible(&g_stageRegions, i)) {
			for (UINT k = 0; k < ((StageObjectGroup *)this->fileVisuals->groups.p)[i].count; k++) {
				StageObject * object = &((StageObject *)((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.p)[k];
				if (object->type == 1 && this->models[object->model].progress != NULL) {
					PushMatrix();
					MultiMatrix(object->matrix);
					D3DVECTOR centre;
					TransformVertex(&centre.x, &this->models[object->model].progress->meshes->sphere.x);
					this->draws[this->drawCount].object = object;
					this->draws[this->drawCount].depth = centre.z;
					float back = centre.z + this->models[object->model].progress->meshes->sphere.w;
					if (centre.z >= 0.0f) {
						this->draws[this->drawCount].key = *(DWORD *)&back | 0x80000000;
					} else {
						this->draws[this->drawCount].key = -*(int *)&back;
					}
					this->draws[this->drawCount].next = NULL;
					nearest = fmin(nearest, centre.z);
					*this->drawTail = &this->draws[this->drawCount];
					this->drawTail = &this->draws[this->drawCount].next;
					this->drawCount++;
					PopMatrix();
				}
			}
		}
	}
	RadixPass(0);
	RadixPass(8);
	RadixPass(16);
	RadixPass(24);
	return nearest;
}

// Address: 0x0006C540
// Status: matching
// Quality: stand-in (the entries sized by a bare 0x48 where sizeof(TalkEntry) belongs)
// Adds a copy of a talk character to the list; returns its id.
int CTalkRegistry::AddTalkCharacter(TalkCharacter * talkChar, int talkCharIndex, int talkEvent) {
	TalkCharacterNode * character = (TalkCharacterNode *)operator new(sizeof(TalkCharacterNode));
	memset(character, 0, sizeof(TalkCharacterNode));
	character->character = *talkChar;
	character->entries = operator new(talkChar->entryCount * 0x48);
	character->entryCount = talkChar->entryCount;
	memcpy(character->entries, talkChar->entries, talkChar->entryCount * 0x48);
	character->index = talkCharIndex;
	character->event = talkEvent;
	*this->charactersTail = character;
	character->prevNext = this->charactersTail;
	this->charactersTail = &character->next;
	character->next = NULL;
	character->id = this->count;
	this->count++;
	return character->id;
}

// Address: 0x0006C610
// Status: matching
TalkCharacterNode * CTalkRegistry::FindTalkCharacter(int id) {
	for (TalkCharacterNode * character = this->characters; character != NULL; character = character->next) {
		if (character->id == id) {
			return character;
		}
	}
	return NULL;
}

// Address: 0x0006C640
// Status: matching
void CTalkRegistry::AddTalkTrigger(TalkTrigger * trigger, int exclusive_MAYBE, int matchId_MAYBE, int entering_MAYBE, int characterId) {
	*this->triggersTail = trigger;
	this->triggersTail = &trigger->next;
	trigger->character = 0;
	trigger->touched_MAYBE = FALSE;
	trigger->entered_MAYBE = FALSE;
	trigger->noEvent_MAYBE = FALSE;
	trigger->characterId = characterId;
	trigger->exclusive_MAYBE = exclusive_MAYBE;
	trigger->matchId_MAYBE = matchId_MAYBE;
	trigger->entering_MAYBE = entering_MAYBE;
	trigger->next = NULL;
}

// Address: 0x0006C680
// Status: matching
BOOL CTalkRegistry::IsTriggerEntered(int trigger, int talkCharIndex) {
	for (TalkCharacterNode * character = this->characters; character != NULL; character = character->next) {
		if (character->enteredTrigger > 0 && character->enteredTrigger == trigger + 1 && character->index == talkCharIndex) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0006C6D0
// Status: matching
void CTalkRegistry::ClearTriggers() {
	this->triggers = NULL;
	this->triggersTail = &this->triggers;
}

// Address: 0x0006C6E0
// Status: matching
// Quality: stand-in (gotos into the bodies of if blocks that only shape the code)
// Tests every trigger against every talk character's regions.
void CTalkRegistry::calledDuringExec() {
	for (TalkCharacterNode * character = this->characters; character != NULL; character = character->next) {
		character->enteredTrigger = 0;
		BOOL hit = FALSE;
		for (TalkTrigger * trigger = this->triggers; trigger != NULL; trigger = trigger->next) {
			if (trigger->matchId_MAYBE) {
				if (trigger->characterId == character->id) {
					if (character->character.boundsOnly_MAYBE) {
						if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds)) {
							goto matched;
						}
					} else if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds2)) {
						goto matched;
					} else if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds) && !trigger->exclusive_MAYBE) {
						goto matched;
					}
					if (hit) {
					matched:
						trigger->character = character->id;
						trigger->characterIndex = character->index;
						break;
					}
				}
			} else {
				if (trigger->entering_MAYBE) {
					if (character->character.boundsOnly_MAYBE) {
						if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds)) {
							goto entered;
						}
					} else if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds2)) {
						goto entered;
					} else if (someVecsDirectionCheck((D3DVECTOR *)trigger, (D3DVECTOR *)character->character.bounds)) {
						if (trigger->exclusive_MAYBE) {
							hit = TRUE;
						}
						trigger->touched_MAYBE = TRUE;
					}
				}
				if (hit) {
				entered:
					trigger->entered_MAYBE = TRUE;
					trigger->character = character->id;
					trigger->characterIndex = character->index;
					if (character->character.event == -1) {
						trigger->noEvent_MAYBE = TRUE;
					} else {
						character->enteredTrigger = trigger->index + 1;
					}
					break;
				}
			}
		}
	}
}
