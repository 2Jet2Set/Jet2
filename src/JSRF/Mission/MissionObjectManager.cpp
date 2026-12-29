#include <string.h>
#include "MissionObjectManager.hpp"
#include "../Files/Files.hpp" // eENEMY
#include "../Actor/CPeopleList.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000C0470
void CMissionObjectManager::Exec0Default() {
	TICK_EVERY(this);
	// The players' snapshot and the sounds are once a frame. Between frames only the marker over a tag being sprayed
	// animates (MissionPlayerState::tagFrame, half a frame per frame).
	if (!g_frame) {
		if (g_missionPlayer != NULL) {
			AdvanceMotionFrame(g_missionPlayer->tagMotion, &g_missionPlayer->tagFrame, 0.5f * g_step, 0);
		}
		return;
	}
	if (g_peopleShared != NULL) {
		g_peopleShared->CopyPlayers();
	}
	if (g_missionPlayer != NULL) {
		g_missionPlayer->UpdateFromPlayer();
		// UpdateFromPlayer advanced the marker by a whole frame, so cut that to this tick's share
		if (g_step != 1.0f) {
			AdvanceMotionFrame(g_missionPlayer->tagMotion, &g_missionPlayer->tagFrame, 0.5f * g_step - 0.5f, 0);
		}
	}
}

// Address: 0x000C0490
void CMissionObjectManager::Exec1Default() {
	if (!g_frame) {
		return;
	}
	if (g_missionPlayer != NULL) {
		g_missionPlayer->Exec1();
	}
}

// Address: 0x000C04A0
void CMissionObjectManager::DrawListDefault(unsigned phase) {
	if (g_peopleShared != NULL) {
		g_peopleShared->SetShadowAngle();
	}
	if (g_missionPlayer != NULL) {
		g_missionPlayer->SetLightAngle();
	}
}

// Address: 0x000C04D0
// Makes g_missionGeometry and g_graphSearch. A second call prints a debug string (Shift-JIS: initialized twice, or
// not terminated).
void CMissionObjectManager::InitSingletons() {
	if (g_missionGeometry == NULL) {
		g_missionGeometry = new CMissionGeometry;
	} else {
		OutputDebugStringA("\217\211\212\372\211\273\202\252\223\361\223x\214\304\202\316\202\352\202\304\202\242\202\351\202\251\217I\227\271\217\210\227\235\202\252\214\304\202\316\202\352\202\304\202\242\202\310\202\242");
	}
	if (g_graphSearch == NULL) {
		g_graphSearch = new GraphSearch;
	} else {
		OutputDebugStringA("\217\211\212\372\211\273\202\252\223\361\223x\214\304\202\316\202\352\202\304\202\242\202\351\202\251\217I\227\271\217\210\227\235\202\252\214\304\202\316\202\352\202\304\202\242\202\310\202\242");
	}
	this->defeatedCount = 0;
	this->totalCount = 0;
}

// Address: 0x000C05A0
void CMissionObjectManager::SetGraph(BoxGraph * graph) {
	if (g_graphSearch != NULL) {
		g_graphSearch->graph = graph;
	}
}

// Address: 0x000C05C0
void CMissionObjectManager::ForcePlayerInRegion(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL) {
		object->flags |= 0x800;
	}
}

// Address: 0x000C05F0
BOOL CMissionObjectManager::IsBeaten(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL && (object->flags & 0x2000) == 0) {
		return 0;
	}
	return 1;
}

// Address: 0x000C0620
BOOL CMissionObjectManager::IsDefeated(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL && (object->flags & 0x20) == 0) {
		return 0;
	}
	return 1;
}

// Address: 0x000C0650
void CMissionObjectManager::SendAway(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL) {
		object->flags |= 0x10;
	}
}

// Address: 0x000C0670
void CMissionObjectManager::GetCounts(int * outDefeated, int * outTotal) {
	*outDefeated = this->defeatedCount;
	*outTotal = this->totalCount;
}

// Address: 0x000C0690
void CMissionObjectManager::AddDefeated(int amount) {
	this->defeatedCount += amount;
}

// Address: 0x000C06A0
BOOL CMissionObjectManager::IsPainted(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL && (object->flags & 0x10000) != 0) {
		return 1;
	}
	return 0;
}

// Address: 0x000C06D0
// Whether the action has flag 0x10000. TRUE if it doesn't exist.
BOOL CMissionObjectManager::IsPaintedOrGone(eACTID ActID) {
	CMissionObject * object = (CMissionObject *)g_lpActMan->GetAction(ActID);
	if (object != NULL) {
		if ((object->flags & 0x10000) != 0) {
			return TRUE;
		}
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000C0700
// Makes the people file's singleton (g_peopleShared) if needed, and an action with a free ID in 0x12B2-0x13B2 for
// the kinds of objects in table. Returns its ID.
int CMissionObjectManager::CreatePeopleList(CActBase * lpParent, BYTE * table) {
	if (g_peopleShared == NULL) {
		g_peopleShared = new CPeopleShared;
	}
	int ActID = g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX);
	new CPeopleList(lpParent, (eACTID)ActID, eACTFLAG_NONE, table);
	return ActID;
}

void CMissionObjectManager::Exec0FreezeCam() {
	this->Exec0Default();
}

void CMissionObjectManager::Exec1FreezeCam() {
	this->Exec1Default();
}

// Address: 0x000C07B0
void CMissionObjectManager::SetupRoute(CMissionObject * object, MissionRecord * record) {
	MissionRecordData * data = record->data;
	object->home = data->position;
	object->position = data->position;
	object->angles = data->targetAngles;
	object->homeAngles = data->targetAngles;
	UINT count = data->nodeCount;
	object->memberCount = count;
	if (count > 5) {
		object->memberCount = 5;
	} else if ((int)count <= 0) {
		object->memberCount = 0;
		object->flags |= 0x20;
	}
	RouteStep * value = object->MakeStepRing(100);
	object->route = value;
	object->routeBuffer = value;
	object->StartRoute();
}

// Address: 0x000C0880
void CMissionObjectManager::SetupStill(CMissionObject * object, MissionRecord * record) {
	MissionRecordData * data = record->data;
	object->memberCount = 1;
	object->home = data->position;
	object->position = data->position;
	memset(&object->angles, 0, sizeof(Angles));
	memset(&object->homeAngles, 0, sizeof(Angles));
}

// Address: 0x000C08F0
void CMissionObjectManager::SetupRouteHeading(CMissionObject * object, MissionRecord * record) {
	MissionRecordData * data = record->data;
	object->home = data->position;
	object->position = data->position;
	memset(&object->angles, 0, sizeof(Angles));
	memset(&object->homeAngles, 0, sizeof(Angles));
	int value = data->targetAngles.x;
	object->homeAngles.y = value;
	object->angles.y = value;
	object->memberCount = 1;
	RouteStep * handle = object->MakeStepRing(100);
	object->route = handle;
	object->routeBuffer = handle;
	object->StartRoute();
}

// Address: 0x000C0980
void CMissionObjectManager::SetupFacing(CMissionObject * object, MissionRecord * record) {
	MissionRecordData * data = record->data;
	object->memberCount = 1;
	object->home = data->position;
	object->position = data->position;
	D3DVECTOR direction;
	vDiff(&direction, &data->target, &data->position);
	Angles * angles = &object->angles;
	memset(angles, 0, sizeof(Angles));
	g_missionGeometry->TurnTowards(&angles->x, &direction, 0x8000);
	angles->x = 0;
	object->homeAngles = object->angles;
}

// Address: 0x000C0A20
void CMissionObjectManager::SetCountFromRecord(CMissionObject * object, MissionRecord * record) {
	object->memberCount = record->count;
	if (object->memberCount <= 0) {
		object->memberCount = 0;
		object->flags |= 0x2020;
	}
}

// Address: 0x000C0AC0
void CMissionObjectManager::FreeSingletons() {
	if (g_peopleShared != NULL) {
		delete g_peopleShared;
		g_peopleShared = NULL;
	}
	if (g_missionPlayer != NULL) {
		delete g_missionPlayer;
		g_missionPlayer = NULL;
	}
	if (g_graphSearch != NULL) {
		delete g_graphSearch;
		g_graphSearch = NULL;
	}
	if (g_missionGeometry != NULL) {
		delete g_missionGeometry;
		g_missionGeometry = NULL;
	}
}

// Address: 0x000C0B30
// Makes a mission object from a record (kinds 1 to 0x1B), appends it to its kind's list and finishes it with
// g_missionSpawnFuncs. Returns the action ID, or -1 if the kind has no function or there is no data.
int CMissionObjectManager::SpawnMissionObject(CActBase * lpParent, MissionRecord * record, BOOL taggable) {
	if (g_missionSpawnFuncs[record->kind] == NULL) {
		return -1;
	}
	if (record->data == NULL) {
		return -1;
	}
	int ActID = g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX);
	CMissionObject * object = new CMissionObject(lpParent, (eACTID)ActID, eACTFLAG_NONE);
	if (g_missionPlayer == NULL) {
		g_missionPlayer = new MissionPlayerState;
	}
	object->chainPrev = 0;
	object->chainNext = 0;
	object->flags = 0x101;
	object->kind = record->kind;
	object->regionKind = record->regionKind;
	object->region = record->region;
	object->targetNode = -1;
	if (taggable != 0) {
		object->flags = 0x4101;
	}
	switch (record->kind) {
	case eENEMY_PATCAR:
	case eENEMY_HELI:
	case eENEMY_HARRIER:
	case eENEMY_TANK:
	case eENEMY_BENZ:
	case eENEMY_ARMKAIJIN:
		this->SetupStill(object, record);
		break;
	case eENEMY_HAYASHI:
		this->SetupRouteHeading(object, record);
		break;
	case eENEMY_FIREKAIJIN:
	case eENEMY_ROBO:
		this->SetupFacing(object, record);
		break;
	case eENEMY_TRAIN:
	case eENEMY_NOISETANK:
	case eENEMY_SEARCHLIGHT:
	case eENEMY_EFFECT:
	case eENEMY_AKUMU:
	case eENEMY_SWITCH:
	case eMISSIONKIND_PLACEDZAKO:
	case eMISSIONKIND_PLACEDKIGURUMI:
	case eMISSIONKIND_PLACEDROBO:
		this->SetCountFromRecord(object, record);
		break;
	case eENEMY_BARRICADE:
	case eENEMY_LASTSTAGE:
	case eENEMY_TOWER:
	case eENEMY_MANIKIN:
	case eMISSIONKIND_PLACEDBARRICADE:
		this->SetEmpty(object, record);
		break;
	default:
		this->SetupRoute(object, record);
		break;
	}
	this->totalCount += object->memberCount;
	if (object->kind < eMISSIONKIND_PLACEDZAKO) {
		MissionObjectNode * head = g_missionPlayer->lists[object->kind];
		if (head == NULL) {
			MissionObjectNode * node = new MissionObjectNode;
			g_missionPlayer->lists[object->kind] = node;
			node->object = object;
			node->next = head;
		} else {
			while (head->next != NULL) {
				head = head->next;
			}
			MissionObjectNode * node = new MissionObjectNode;
			head->next = node;
			node->object = object;
			node->next = NULL;
		}
	} else {
		g_missionPlayer->lists[object->kind] = NULL;
	}
	if (g_missionSpawnFuncs[object->kind] != NULL) {
		g_missionSpawnFuncs[object->kind](object, record);
	}
	return ActID;
}

// Address: 0x000C0A60
void CMissionObjectManager::SetEmpty(CMissionObject * object, MissionRecord * record) {
	object->memberCount = 0;
	object->flags |= 0x2020;
}

// Address: 0x000C0A90
CMissionObjectManager::CMissionObjectManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag)
	: CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 4);
	this->unused_0x4C = 0;
}

// Address: 0x000C0D90
CMissionObjectManager::~CMissionObjectManager() {
	this->FreeSingletons();
}

inline void CMissionObjectManager::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMissionObjectManager::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x00257CE0
GraphSearch * g_graphSearch = 0;

// Address: 0x00257CE4
MissionPlayerState * g_missionPlayer = 0;

// Address: 0x00257CE8
CMissionGeometry * g_missionGeometry = 0;

// Address: 0x00257CEC
CPeopleShared * g_peopleShared = 0;
