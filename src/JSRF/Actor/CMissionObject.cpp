/* CMissionObject: a mission object that owns a walker, a state machine and a path of CPathNodes */

#include <string.h>
#include "../Mission/MissionObjectManager.hpp"
#include "../Mission/MissionMachine.hpp"
#include "MissionComponent.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000C5830
CMissionObject::CMissionObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 4);
	this->formation = 0;
	this->region = 0;
	this->firstMember = NULL;
	this->walker = NULL;
	this->attack = NULL;
	this->routeBuffer = NULL;
	this->route = NULL;
	this->flags = 0;
	this->callback = NULL;
	memset(&this->movement, 0, sizeof(this->movement));
}

// Address: 0x000C58A0
// Runs the walker and the state machine every tick. Sets 0x2000 while every node of the path has it.
void CMissionObject::Exec0Default() {
	TICK_EVERY(this);
	this->playerDistance = vDist(&this->position, &g_missionPlayer->playerPosition);
	if (this->walker != NULL) {
		this->walker->Update();
	}
	if (this->attack != NULL) {
		this->attack->Exec0();
	}
	CMissionMember * node = this->firstMember;
	if (node != NULL) {
		UINT flags = this->flags | 0x2000;
		this->flags = flags;
		do {
			if ((node->flags & 0x2000) == 0) {
				this->flags = flags & ~0x2000;
				return;
			}
			node = node->next;
		} while (node != NULL);
	}
}

// Address: 0x000C5910
void CMissionObject::Exec1Default() {
	if (this->walker != NULL) {
		this->walker->LateUpdate();
	}
	if (this->attack != NULL) {
		this->attack->Exec1();
	}
}

// Address: 0x000C5940
void CMissionObject::DrawListDefault(unsigned phase) {
	if (this->walker != NULL) {
		this->walker->Draw(phase);
	}
	if (this->attack != NULL) {
		this->attack->DrawList(phase);
	}
}

// Address: 0x000C5970
void CMissionObject::DrawListFreezeCam(unsigned phase) {
	if (this->walker != NULL) {
		this->walker->DrawFreezeCam(phase);
	}
	if (this->attack != NULL) {
		this->attack->DrawListFreezeCam(phase);
	}
}

inline void CMissionObject::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C59A0
// Whether the player is in the region. Flag 0x800 forces one yes.
BOOL CMissionObject::IsPlayerInRegion() {
	if (this->flags & 0x800) {
		this->flags &= ~0x800;
		return TRUE;
	}
	return (this->*g_regionTests[this->regionKind])(&g_missionPlayer->playerPosition) != 0;
}

// Address: 0x000C59E0
// Starts the route at the graph node that holds the object
BOOL CMissionObject::StartRoute() {
	int node = g_graphSearch->FindContainingBox(&this->position.x);
	this->route->node = node;
	this->startNode = node;
	return node >= 0;
}

// Address: 0x000C5A10
// Updates the route to the graph node that holds the target. Returns 2 if the target is outside the graph, 0 if it's
// in the start node, else 1.
int CMissionObject::UpdateRoute() {
	int node = g_graphSearch->FindContainingBox(&this->target->x);
	if (node < 0) {
		this->route->node = -1;
		this->targetNode = node;
		return 2;
	}
	if (node == this->startNode) {
		this->route->node = node;
		this->route->kind = 0;
		this->route->point = &g_graphSearch->graph->nodes[node].center;
		this->route->next->node = -1;
		this->targetNode = node;
		return 0;
	}
	if (this->targetNode != node || this->route->node < 0) {
		g_graphSearch->FindRoute(this->route, this->startNode, node);
	}
	this->targetNode = node;
	return 1;
}

// Address: 0x000C5AD0
// Returns objects to the mission's count
void CMissionObject::CountDefeated(int count) {
	CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (manager != NULL) {
		manager->AddDefeated(count);
	}
	this->memberCount -= count;
	if (this->memberCount < 0) {
		this->memberCount = 0;
	}
}

// Address: 0x000C5B10
int CMissionObject::RunCallback(int event, D3DVECTOR * position) {
	if (this->callback != NULL) {
		return this->callback(event, position);
	}
	return -1;
}

// Address: 0x000C5B40
void CMissionObject::MoveSoundHandle(int sound, D3DVECTOR * position) {
	g_missionPlayer->MoveRequest(sound, position);
}

// Address: 0x000C5B50
void CMissionObject::StopSoundHandle(int * handle) {
	if (*handle >= 0) {
		StopSound(*handle);
		*handle = -1;
	}
}

// Address: 0x000C5B70
BOOL CMissionObject::IsSoundHandlePlaying(int handle) {
	if (handle >= 0) {
		return IsSoundPlaying(handle);
	}
	return FALSE;
}

// Address: 0x000C5B90
// Whether the point is inside the region's four corners, placed and turned with the object. Tests its two triangles
// by the sign of the cross products.
BOOL CMissionObject::IsInQuadRegion(D3DVECTOR * point) {
	MissionRegion * region = this->region;
	D3DVECTOR corners[3];
	D3DVECTOR products[3];
	D3DVECTOR transformed[4];
	corners[2].y = 0.0f;
	corners[1].y = 0.0f;
	corners[0].y = 0.0f;
	PushIdentityMatrix();
	TranslateCoord(&this->position.x);
	RotateY(this->angles.y);
	TransformVertex(&transformed[0].x, &region->corners[0].x);
	TransformVertex(&transformed[1].x, &region->corners[1].x);
	TransformVertex(&transformed[2].x, &region->corners[2].x);
	TransformVertex(&transformed[3].x, &region->corners[3].x);
	PopMatrix();
	corners[0].x = transformed[0].x - point->x;
	corners[0].z = transformed[0].z - point->z;
	corners[1].x = transformed[1].x - point->x;
	corners[1].z = transformed[1].z - point->z;
	corners[2].x = transformed[2].x - point->x;
	corners[2].z = transformed[2].z - point->z;
	vVecProd(&products[0], &corners[0], &corners[1]);
	vVecProd(&products[2], &corners[1], &corners[2]);
	vVecProd(&products[1], &corners[2], &corners[0]);
	if ((products[0].y >= 0.0f && products[2].y >= 0.0f && products[1].y >= 0.0f)
	 || (products[0].y <= 0.0f && products[2].y <= 0.0f && products[1].y <= 0.0f)) {
		return TRUE;
	}
	corners[0].x = transformed[3].x - point->x;
	corners[0].z = transformed[3].z - point->z;
	vVecProd(&products[0], &corners[0], &corners[1]);
	vVecProd(&products[1], &corners[2], &corners[0]);
	if ((products[0].y >= 0.0f && products[2].y >= 0.0f && products[1].y >= 0.0f)
	 || (products[0].y <= 0.0f && products[2].y <= 0.0f && products[1].y <= 0.0f)) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000C5DB0
// Whether the point is within the region's radius (second float) and within the angle in its first word of the
// object's heading
BOOL CMissionObject::IsInSectorRegion(D3DVECTOR * point) {
	MissionRegion * region = this->region;
	D3DVECTOR direction;
	D3DVECTOR delta;
	delta.x = point->x - this->position.x;
	delta.y = 0.0f;
	delta.z = point->z - this->position.z;
	if (delta.z * delta.z + delta.x * delta.x > region->sector.radius * region->sector.radius) {
		return FALSE;
	}
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &direction.x);
	return region->sector.angle >= g_missionGeometry->AngleBetween(&delta, &direction);
}

// Address: 0x000C5E50
BOOL CMissionObject::IsInCircleRegion(D3DVECTOR * point) {
	MissionRegion * region = this->region;
	float dx = point->x - this->position.x;
	float dz = point->z - this->position.z;
	if (dz * dz + dx * dx > region->radius * region->radius) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000C5EA0
// Makes a ring of count route steps, all set to -1 (end of route)
RouteStep * CMissionObject::MakeStepRing(int count) {
	RouteStep * first = (RouteStep *)operator new(count * sizeof(RouteStep));
	UINT remaining = count - 1;
	RouteStep * step = first;
	for (UINT i = remaining; i > 0; i--) {
		step->node = -1;
		step->next = step + 1;
		step++;
	}
	step->node = -1;
	step->next = first;
	return first;
}

// Address: 0x000C5EE0
// Intersects the lines through two segments in the XZ plane
BOOL CMissionObject::IntersectLines(D3DVECTOR * out, float * a, float * b) {
	float slopeB;
	float slopeA;
	float dxA = a[3] - a[0];
	if (dxA == 0.0f) {
		slopeA = 0.0f;
		out->x = a[0];
	} else {
		slopeA = (a[5] - a[2]) / dxA;
	}
	float dxB = b[3] - b[0];
	if (dxB == 0.0f) {
		slopeB = 0.0f;
		out->x = b[0];
	} else {
		slopeB = (b[5] - b[2]) / dxB;
	}
	if (FAbs(slopeA) == FAbs(slopeB)) {
		return FALSE;
	}
	if (dxA == 0.0f) {
		out->z = slopeB * out->x + (b[2] - slopeB * b[0]);
		return TRUE;
	}
	if (dxB == 0.0f) {
		out->z = slopeA * out->x + (a[2] - slopeA * a[0]);
		return TRUE;
	}
	if (slopeA != 0.0f && slopeB != 0.0f) {
		float interceptA = a[2] - slopeA * a[0];
		float x = ((b[2] - slopeB * b[0]) - interceptA) / (slopeA - slopeB);
		out->x = x;
		out->z = x * slopeA + interceptA;
		return TRUE;
	} else if (slopeA == 0.0f) {
		float interceptB = b[2] - slopeB * b[0];
		float z = a[2];
		out->z = z;
		out->x = (z - interceptB) / slopeB;
		return TRUE;
	} else {
		float interceptA = a[2] - slopeA * a[0];
		float z = b[2];
		out->z = z;
		out->x = (z - interceptA) / slopeA;
		return TRUE;
	}
}

// Address: 0x000C6090
// Appends after prev, or makes it the first node of the owner's path
void CMissionMember::AddToOwner(CMissionMember * prev, CMissionObject * owner, DWORD index) {
	this->memberIndex = index;
	this->owner = owner;
	this->next = NULL;
	this->prev = prev;
	if (prev != NULL) {
		prev->next = this;
	} else {
		owner->firstMember = this;
	}
}

// Address: 0x000C60C0
// Unlinks the node from the owner's path and returns its count to the mission
void CMissionMember::RemoveFromOwner() {
	if (this->prev != NULL) {
		this->prev->next = this->next;
		if (this->next != NULL) {
			this->next->prev = this->prev;
		}
	} else {
		this->owner->firstMember = this->next;
		if (this->next != NULL) {
			this->next->prev = NULL;
		}
	}
	CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (manager != NULL) {
		manager->AddDefeated(1);
	}
	this->owner->memberCount--;
	if (this->owner->memberCount <= 0) {
		this->owner->flags |= 0x2020;
		this->owner->memberCount = 0;
	}
}

// Address: 0x000C6150
CMissionObject::~CMissionObject() {
	if (this->attack != NULL) {
		delete this->attack;
		this->attack = NULL;
	}
	if (this->walker != NULL) {
		delete this->walker;
		this->walker = NULL;
	}
	if (this->routeBuffer != 0) {
		delete this->routeBuffer;
		this->routeBuffer = NULL;
	}
	UINT count = this->memberCount;
	if (count > 0) {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			manager->AddDefeated(count);
		}
		this->memberCount -= count;
		if (this->memberCount < 0) {
			this->memberCount = 0;
		}
	}
	if (this->chainNext != NULL) {
		this->chainNext->chainPrev = this->chainPrev;
		this->chainNext->target = &g_missionPlayer->playerPosition;
	}
	if (this->chainPrev != NULL) {
		this->chainPrev->chainNext = this->chainNext;
	}
	if (g_missionPlayer != NULL) {
		MissionObjectNode ** link = &g_missionPlayer->lists[this->kind];
		MissionObjectNode * node = *link;
		if (node != NULL) {
			if (node->object == this) {
				*link = node->next;
				delete node;
			} else {
				MissionObjectNode * previous = node;
				for (node = node->next; node != NULL; node = node->next) {
					if (node->object == this) {
						previous->next = node->next;
						delete node;
						break;
					}
					previous = node;
				}
			}
		}
	}
}

// Address: 0x000C62B0
// Whether the player's move from the previous position to the point crossed the region's segment (its first two
// points, in the XZ plane), in either direction
BOOL CMissionObject::HasCrossedRegion(D3DVECTOR * point) {
	D3DVECTOR crossing;
	D3DVECTOR movement[2];
	movement[0] = g_missionPlayer->prevPosition;
	movement[1] = *point;
	MissionRegion * region = this->region;
	if (this->IntersectLines(&crossing, &movement[0].x, &region->segment[0].x)) {
		if (region->segment[0].x < region->segment[1].x) {
			if (crossing.x < region->segment[0].x) {
				return FALSE;
			}
			if (region->segment[1].x < crossing.x) {
				return FALSE;
			}
		} else {
			if (crossing.x < region->segment[1].x) {
				return FALSE;
			}
			if (region->segment[0].x < crossing.x) {
				return FALSE;
			}
		}
		if (region->segment[0].z < region->segment[1].z) {
			if (crossing.z < region->segment[0].z) {
				return FALSE;
			}
			if (region->segment[1].z < crossing.z) {
				return FALSE;
			}
		} else {
			if (crossing.z < region->segment[1].z) {
				return FALSE;
			}
			if (region->segment[0].z < crossing.z) {
				return FALSE;
			}
		}
		if (movement[0].x < movement[1].x) {
			if (crossing.x < movement[0].x) {
				return FALSE;
			}
			if (movement[1].x < crossing.x) {
				return FALSE;
			}
		} else {
			if (crossing.x < movement[1].x) {
				return FALSE;
			}
			if (movement[0].x < crossing.x) {
				return FALSE;
			}
		}
		if (movement[0].z < movement[1].z) {
			if (crossing.z < movement[0].z) {
				return FALSE;
			}
			if (movement[1].z < crossing.z) {
				return FALSE;
			}
		} else {
			if (crossing.z < movement[1].z) {
				return FALSE;
			}
			if (movement[0].z < crossing.z) {
				return FALSE;
			}
		}
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000C6460
// Like HasCrossedRegion, but only in one direction
BOOL CMissionObject::HasCrossedRegionOneWay(D3DVECTOR * point) {
	D3DVECTOR crossing;
	D3DVECTOR movementDirection;
	D3DVECTOR regionDirection;
	D3DVECTOR product;
	D3DVECTOR movement[2];
	movement[0] = g_missionPlayer->prevPosition;
	movement[1] = *point;
	MissionRegion * region = this->region;
	if (!this->IntersectLines(&crossing, &movement[0].x, &region->segment[0].x)) {
		return FALSE;
	}
	if (region->segment[0].x < region->segment[1].x) {
		if (crossing.x < region->segment[0].x) {
			return FALSE;
		}
		if (region->segment[1].x < crossing.x) {
			return FALSE;
		}
	} else {
		if (crossing.x < region->segment[1].x) {
			return FALSE;
		}
		if (region->segment[0].x < crossing.x) {
			return FALSE;
		}
	}
	if (region->segment[0].z < region->segment[1].z) {
		if (crossing.z < region->segment[0].z) {
			return FALSE;
		}
		if (region->segment[1].z < crossing.z) {
			return FALSE;
		}
	} else {
		if (crossing.z < region->segment[1].z) {
			return FALSE;
		}
		if (region->segment[0].z < crossing.z) {
			return FALSE;
		}
	}
	if (movement[0].x < movement[1].x) {
		if (crossing.x < movement[0].x) {
			return FALSE;
		}
		if (movement[1].x < crossing.x) {
			return FALSE;
		}
	} else {
		if (crossing.x < movement[1].x) {
			return FALSE;
		}
		if (movement[0].x < crossing.x) {
			return FALSE;
		}
	}
	if (movement[0].z < movement[1].z) {
		if (crossing.z < movement[0].z) {
			return FALSE;
		}
		if (movement[1].z < crossing.z) {
			return FALSE;
		}
	} else {
		if (crossing.z < movement[1].z) {
			return FALSE;
		}
		if (movement[0].z < crossing.z) {
			return FALSE;
		}
	}
	regionDirection.x = region->segment[1].x - region->segment[0].x;
	regionDirection.y = 0.0f;
	regionDirection.z = region->segment[1].z - region->segment[0].z;
	movementDirection.x = movement[1].x - movement[0].x;
	movementDirection.y = 0.0f;
	movementDirection.z = movement[1].z - movement[0].z;
	vVecProd(&product, &regionDirection, &movementDirection);
	if (product.y >= 0.0f) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00216214
RegionTest g_regionTests[5] = {
	&CMissionObject::IsInQuadRegion,
	&CMissionObject::IsInSectorRegion,
	&CMissionObject::HasCrossedRegion,
	&CMissionObject::HasCrossedRegionOneWay,
	&CMissionObject::IsInCircleRegion
};
