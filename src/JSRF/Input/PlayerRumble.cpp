/* JSRF Decompilation: JSRF/Input/PlayerRumble.cpp
The object after PlayerStateTables: the order the compiler emits PlayerStateTables in ends there.
*/

#include "../Player/PlayerStateTables.hpp"
#include "../Sound/TrtSoundXbox.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// The variant GetStateEntry gives, where the original inlines it
static inline PlayerStateEntry * stateEntry(CPlayer * player, int id) {
	if (player->mirrored != 0) {
		return &g_playerStateEntries[id].mirrored;
	}
	return &g_playerStateEntries[id].normal;
}

// Starts the rumble pattern 0 of the controller of the player (called by dealDamage_MAYBE).
// Address: 0x000A1C20
// Status: matching
void CPlayer::RumbleHit() {
	CPlayerInput * state = (CPlayerInput *)getParentAction();
	if (state->controller != -1) {
		g_rumble.Start(someControllerMapping[state->controller], 0, NULL);
	}
}

// Address: 0x000A1C50
// Status: matching
int CPlayer::StartTiredLoop() {
	return playSound((UINT)this->playerSfxFileID, 15, &this->position);
}

// Address: 0x000A1C70
// Status: matching
void CPlayer::StartLoopSound() {
	if (this->loopSound < 0) {
		this->loopSound = playSound((UINT)this->playerSfxFileID, 0x17, &this->position);
	}
}

// Follows the looping sound of the handle loopSound while it plays and drops the handle when it ends.
// Address: 0x000A1CA0
// Status: matching
void CPlayer::FollowLoopSound() {
	if (this->loopSound >= 0) {
		if (IsSoundPlaying(this->loopSound)) {
			SetSoundPosition3D(this->loopSound, &this->position);
			return;
		}
		StopSound(this->loopSound);
		this->loopSound = -1;
	}
}
