/* JSRF Decompilation: JSRF/Player/PlayerSkateFrame.cpp
The object after PlayerStateTables: the order the compiler emits PlayerStateTables in ends there.
*/

#include "PlayerStateTables.hpp"

#define ABS(x) ((x) < 0 ? -(x) : (x))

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
