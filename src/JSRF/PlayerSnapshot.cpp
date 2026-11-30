/* JSRF Decompilation: JSRF/PlayerSnapshot.cpp
Object 0x000C3B60-0x000C3D8F: the class CPlayerSnapshot, whose only virtual
function is the destructor (vtable 0x001CDDA0, one slot). Evidence for the
edges: the constructor (0x000C3B60) and the scalar deleting destructor
(0x000C3D70, the destructor inlined) store vtable 0x001CDDA0 and nothing else
does; the previous function, 0x000C3B40, is the scalar deleting destructor of
CEffectList (CEffectList), whose constructor and destructor store 0x1CDD60;
the next function, 0x000C3D90, is a slot of the vtable at 0x1CDDB8, another
class. The two methods are called by name from CMissionObjectManager
(MissionObjectManager) with the object of g_playerSnapshot in ecx.
*/

#include <string.h>
#include "PlayerSnapshot.hpp"
#include "Files.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x000C3B60
// Status: matching
CPlayerSnapshot::CPlayerSnapshot() {
	PlayerAngles * words = (PlayerAngles *)FileGet(eFILETYPE_PEOPLE, 0, 0, 0);
	this->sharedObjects = ((DWORD *)words)[0];
	this->variantAnimations = ((DWORD *)words)[6];
	this->sharedAnimations = ((DWORD *)words)[8];
	this->count = 0;
	memset(this->positions, 0, sizeof(this->positions));
	memset(this->speeds, 0, sizeof(this->speeds));
	memset(this->angles, 0, sizeof(this->angles));
	this->random.seed(0x7B);
}

// Address: 0x000C3BE0
// Status: matching
// Takes the position, speed and angles of the first four players found, and
// the direction (0, 0, 1) turned by the angles.
void CPlayerSnapshot::CopyPlayers() {
	this->count = 0;
	eACTID ActID = eACTID_PLAYER_MIN;
	do {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(ActID);
		if (player != NULL) {
			this->positions[this->count] = player->position;
			this->speeds[this->count] = *(DWORD *)&player->speedForwards;
			this->angles[this->count] = *(PlayerAngles *)&player->angleX;
			PushIdentityMatrix();
			float forward[4];
			forward[0] = 0.0f;
			forward[1] = 0.0f;
			forward[2] = 1.0f;
			forward[3] = 0.0f;
			RotateX(player->angleX);
			RotateZ(player->angleZ);
			RotateY(player->angleY);
			TransformNormal(this->directions[this->count], forward);
			PopMatrix();
		}
		this->count++;
	} while ((UINT)this->count < 4 && (ActID = (eACTID)(ActID + 1)) <= eACTID_PLAYER_MAX);
}

// Address: 0x000C3CF0
// Status: matching
// The heading of the direction that g_playerDirection holds, in 16-bit angles.
void CPlayerSnapshot::SetAngleFromDirection() {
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

inline CPlayerSnapshot::~CPlayerSnapshot() {
}

// Address: 0x000C3D70
// Status: matching
// CPlayerSnapshot::`scalar_deleting_destructor', generated with the vtable (the
// destructor is inline).
