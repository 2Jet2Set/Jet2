/* JSRF Decompilation: JSRF/MissionPlayerState.cpp
Object 0x000C0E00-0x000C12EF: the plain class MissionPlayerState (no vtable), the
player-tracking state of the stage and its list of sounds. Evidence for the
edges: 0x000C0E00 is the constructor (it has an exception handler block of its
own, 0x0018873B, and sets the fields the other functions use; it is called
by the singleton maker in MissionObjectManager); 0x000C0EB0 is the destructor (it
frees the lists that the constructor makes); the other functions are called
with ecx loaded from 0x00257CE4. The previous function, 0x000C0DE0, is the
scalar deleting destructor of CMissionObjectManager (MissionObjectManager). The
next function, 0x000C12F0, stores the vtable of CMissionGeometry (CMissionGeometry).
*/

#include <string.h>
#include "MissionPlayerState.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"
#include "TrtSoundXbox.hpp"

// Address: 0x000C0E00
// Status: matching
// The lists start empty; the random generator is seeded with 0x19F and the
// two misc files (type 0xB, kinds 1 and 4) are fetched.
MissionPlayerState::MissionPlayerState() {
	this->playerBox = -1;
	for (int i = 0; i < 0x1d; i++) {
		this->lists[i] = NULL;
	}
	this->random = new FRNG;
	this->random->seed(0x19F);
	this->tagModel = FileGet(eFILETYPE_MISC, 0, 1, 6);
	this->tagMotion = (Motion *)FileGet(eFILETYPE_MISC, 0, 4, 4);
	this->tagFrame = 0;
	this->entryCount = 0;
}

// Address: 0x000C0EB0
// Status: matching
// Frees the lists (the random generator is freed without a test).
MissionPlayerState::~MissionPlayerState() {
	for (int i = 0; i < 0x1d; i++) {
		if (this->lists[i] != NULL) {
			delete this->lists[i];
			this->lists[i] = NULL;
		}
	}
	operator delete(this->random);
}

// Address: 0x000C0EF0
// Status: matching
// The heading of the direction at g_playerDirection, a half turn on.
void MissionPlayerState::SetHeading() {
	if (g_playerDirection->z != 0.0f) {
		this->angle = ATan(g_playerDirection->x, g_playerDirection->z) + 0x8000;
	} else if (g_playerDirection->x > 0.0f) {
		this->angle = -0x4000;
	} else if (g_playerDirection->x < 0.0f) {
		this->angle = 0x4000;
	} else {
		this->angle = 0;
	}
}

// Address: 0x000C0F70
// Status: matching
// Plays the sounds that were asked for during the frame (the ones that are
// not playing yet through playSound) and empties the list.
void MissionPlayerState::PlayRequests() {
	SoundRequest * entry = this->entries;
	UINT i = 0;
	if (this->entryCount > 0) {
		do {
			if (entry->handle == 0) {
				SetSoundPosition3D(entry->sound, &entry->position);
			} else {
				playSound(entry->halves[1], entry->handle & 0xFFFF, &entry->position);
			}
			entry++;
			i++;
		} while (i < this->entryCount);
	}
	this->entryCount = 0;
}

// Address: 0x000C0FE0
// Status: matching
// The entry of a sound, made when there is none (at most 0x40): -1 when full.
UINT MissionPlayerState::GetEntry(int sound) {
	SoundRequest * entry = this->entries;
	UINT i;
	for (i = 0; i < this->entryCount; entry++, i++) {
		if (entry->sound == sound) {
			goto found;
		}
	}
	{
		UINT count = this->entryCount;
		if (count < 0x40) {
			this->entryCount = count + 1;
			entry = &this->entries[count];
			entry->sound = sound;
			entry->handle = 0;
			entry->distance = 10000.0f;
			return count;
		}
		return -1;
	}
found:
	return i;
}

// Address: 0x000C1050
// Status: matching
// Takes the player's state of the frame (the last positions are kept), finds
// the box of the graph that holds the player, steps the frame of the motion
// and plays the sounds.
void MissionPlayerState::UpdateFromPlayer() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL) {
		this->olderPosition = this->prevPosition;
		this->prevPosition = this->playerPosition;
		this->playerPosition = player->position;
		this->olderPositionCopy = this->olderPosition;
		this->prevMovement = this->playerMovement;
		this->playerMovement = player->movementState;
		this->playerSpeed = player->speedForwards;
		this->moveVector = player->moveVector;
		this->moveLength = player->moveLength;
		this->playerBox = g_graphSearch->FindContainingBox(&player->position.x);
	} else {
		this->playerBox = -1;
	}
	addModOrClamp(this->tagMotion, &this->tagFrame, 0.5f, 0);
	this->PlayRequests();
}

// Address: 0x000C1160
// Status: matching
// Asks for a sound at a position: the entry of the sound id is kept for the
// nearest request of the frame; a sound the system can not queue is played at once.
// Returns the id, -1 when the list is full.
UINT MissionPlayerState::RequestSound(UINT group, UINT soundID, D3DVECTOR * position) {
	UINT id = FindFreeSoundCopy(group, soundID);
	UINT slot = this->GetEntry(id);
	if (slot != -1) {
		float distance = vDist(position, &g_missionPlayer->playerPosition);
		if (IsSoundPlaying(id)) {
			if (this->entries[slot].distance > distance) {
				this->entries[slot].handle = (group << 16) | soundID;
				this->entries[slot].position = *position;
				this->entries[slot].distance = distance;
			}
		} else {
			id = playSound(group, soundID, position);
			this->entries[slot].handle = 0;
			this->entries[slot].position = *position;
			this->entries[slot].distance = distance;
		}
		return id;
	}
	return -1;
}

// Address: 0x000C1270
// Status: matching
// Moves the request of a sound that is already playing to a nearer position.
void MissionPlayerState::MoveRequest(int sound, D3DVECTOR * position) {
	UINT slot = this->GetEntry(sound);
	if (slot != -1) {
		float distance = vDist(position, &g_missionPlayer->playerPosition);
		if (distance < this->entries[slot].distance) {
			this->entries[slot].handle = 0;
			this->entries[slot].position = *position;
			this->entries[slot].distance = distance;
		}
	}
}
