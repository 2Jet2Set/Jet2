/* JSRF Decompilation: JSRF/Player/PlayerSkateFrame.cpp
The object after PlayerStateTables: the order the compiler emits PlayerStateTables in ends there.
*/

#include "PlayerStateTables.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

// The variant GetStateEntry gives, where the original inlines it
static inline PlayerStateEntry * stateEntry(CPlayer * player, int id) {
	if (player->mirrored != 0) {
		return &g_playerStateEntries[id].mirrored;
	}
	return &g_playerStateEntries[id].normal;
}

// Address: 0x000A1BE0
// Status: matching
void CPlayer::UpdateSkateFrame() {
	UpdateSkate();
	AddGroundStageQuery_MAYBE();
	UpdateTalkTrigger(1);
	QueueTagLookup();
	PlaceBackTag();
	SetupSphereQuery();
	QueueCylinder();
}
