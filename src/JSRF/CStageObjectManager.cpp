/* JSRF Decompilation: JSRF/CStageObjectManager.cpp
The object 0x000BAC20-0x000BB4B7: the methods of CStageObjectManager
(vtable 0x001CD9E0), two helpers, and the action CStageSpawnGroup (vtable
0x001CDA20). Evidence for one object: the vtables 0x001CD9E0 and 0x001CDA20 are
adjacent in .rdata and the functions of the two classes are interleaved: the
destructor of CStageSpawnGroup (0x000BAE00) and its MakeObjectsOfKind lie between the
methods and the constructor of CStageObjectManager (0x000BB1A0), whose
scalar deleting destructor (0x000BB250) comes before the constructor of
CStageSpawnGroup (0x000BB270), its scalar deleting destructor (0x000BB420) and the
factory MakeSpawnAction. The object has one run of unwind funclets. The next
function, 0x000BB4C0, is the constructor of another class (CStageCarObject, its
own handler block 0x001885F8). The destructors 0x000BAC20 and 0x000BAE00 are
empty (vtable store and a jump to ~CActBase); the scalar deleting destructors
are generated with the vtables. The object starts after SetupModelSlot (StageObjectHelpers.cpp), which no
class method calls. DeleteCarGroupCars and AddCarToGroup are free functions that
reach an CCarGroup by its action ID; they follow the class's methods.

Order. Each class is written constructor, destructor, members. Both constructors
call a member defined behind them (the inline ClearChildren and MakeObjectsOfKind),
so they wait, and each scalar deleting destructor, which follows its constructor,
waits for the destructor: the destructors and the members come out first, then the
two constructors, each with its scalar deleting destructor, and MakeSpawnAction,
which makes a CStageSpawnGroup.
*/

#include "CStageObjectManager.hpp"
#include "CMotionStageObject.hpp" // CMotionStageObject
#include "CStageHitObject.hpp" // CStageHitObject
#include "CAnimatedStageObject.hpp" // CAnimatedStageObject
#include "CStageChildObject.hpp" // CStageChildObject
#include "CSwingDoors_MAYBE.hpp" // CSwingDoors_MAYBE
#include "CStageParentObject.hpp" // CStageParentObject
#include "CClothStageObject.hpp" // CClothStageObject

// Address: 0x000BB1A0
// Status: matching
// The manager of the stage objects. It seeds the second random number
// generator; without debugMode_MAYBE it calls a function that the build removed.
CStageObjectManager::CStageObjectManager(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, BOOL debugMode_MAYBE)
	: CActBase(lpParent, ActID, Flags) {
	this->ClearChildren();
	this->lastSpawnID_MAYBE = 0;
	this->ready_MAYBE = 1;
	g_stageObjectRng.seed(0x416C);
	if (debugMode_MAYBE == 0) {
		LTCG::Nop0Arg(this);
	}
	this->spawnCount = 0;
	this->spawnTotal_MAYBE = 0;
	this->carSets_MAYBE = 0;
}

// Frees every slot; expanded in the constructor, its only user.
inline void CStageObjectManager::ClearChildren() {
	for (int i = 0; i < 20; i++) {
		this->children[i] = (eACTID)0;
	}
}

// Address: 0x000BAC20
// Status: matching
CStageObjectManager::~CStageObjectManager() {
}

// Address: 0x000BB250
// Status: matching
// CStageObjectManager::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000BAC30
// Status: matching
// Counts the call and makes the stage object for a spawn record. record
// points at the record (a placement and its kind, StageObjectSpawn); only the
// stage ID is handed on, and -1 twice.
eACTID CStageObjectManager::SpawnFromRecord(UINT * record, UINT stageID, UINT unused, int unused2) {
	this->spawnCount++;
	return SpawnStageObject(this, (StageObjectSpawn *)record, stageID, -1, -1);
}

// Address: 0x000BAC60
// Status: matching
// Makes an CCarGroup (a set of cars on a track) for the id in the
// first free one of the 20 slots; the placement it is given has the position
// and the angles zero and the scale one.
int CStageObjectManager::AddCarSet(UINT id, int makeCars) {
	int result = 0;
	for (int slot = 0; slot < 20; slot++) {
		if (this->children[slot] == 0) {
			result = g_lpActMan->GetFreeActionID((eACTID)0x10EE, (eACTID)0x10F8);
			this->children[slot] = (eACTID)result;
			StageObjectPlacement placement;
			placement.position.x = 0.0f;
			placement.position.y = 0.0f;
			placement.position.z = 0.0f;
			placement.angles[0] = 0;
			placement.angles[1] = 0;
			placement.angles[2] = 0;
			placement.scale[0] = 1.0f;
			placement.scale[1] = 1.0f;
			placement.scale[2] = 1.0f;
			placement.id = id;
			new CCarGroup(this, (eACTID)result, (eACTFLAG)4, (CarGroupSpec *)&placement, makeCars);
			break;
		}
	}
	return result;
}

// Address: 0x000BAD50
// Status: matching
// Forgets the action in its slot.
void CStageObjectManager::ForgetAction(eACTID ActID) {
	for (int i = 0; i < 20; i++) {
		if (this->children[i] == ActID) {
			this->children[i] = (eACTID)0;
			return;
		}
	}
}

// Address: 0x000BAD80
// Status: matching
// Symbol: ?DeleteCarGroupCars@@YGXW4eACTID@@@Z
// A folded body: CMission calls the identical thiscall member of the manager
// class (CMission), which the linker folded into this function.
void __stdcall DeleteCarGroupCars(eACTID ActID) {
	CCarGroup * owner = (CCarGroup *)g_lpActMan->GetAction(ActID);
	if (owner != NULL && !(owner->flags & 0x80000000)) {
		owner->DeleteAllCars();
	}
}

// Address: 0x000BADB0
// Status: matching
// Symbol: ?AddCarToGroup@@YGHW4eACTID@@IIMM@Z
// A folded body: CMission calls the identical thiscall member of the manager
// class (CMission), which the linker folded into this function.
int __stdcall AddCarToGroup(eACTID ActID, UINT flags, UINT id, float startDistance, float speed) {
	int result = 0;
	CCarGroup * owner = (CCarGroup *)g_lpActMan->GetAction(ActID);
	if (owner != NULL && !(owner->flags & 0x80000000)) {
		result = owner->AddCar(flags, id, startDistance, speed);
	}
	return result;
}

// Address: 0x000BB270
// Status: matching
// Sorts the spawn records by kind (two passes: count, then copy into one
// buffer per kind) and makes the objects of each kind.
CStageSpawnGroup::CStageSpawnGroup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectSpawn * spawns, UINT count)
	: CActBase(lpParent, ActID, Flags) {
	StageObjectPlacement * buckets[24];
	UINT counts[24];
	UINT i;
	for (i = 0; i < 24; i++) {
		counts[i] = 0;
	}
	for (i = 0; i < count; i++) {
		counts[spawns[i].kind]++;
	}
	for (i = 0; i < 24; i++) {
		if (counts[i] > 0) {
			buckets[i] = (StageObjectPlacement *)operator new(counts[i] * sizeof(StageObjectPlacement));
		} else {
			buckets[i] = NULL;
		}
	}
	for (i = 0; i < 24; i++) {
		counts[i] = 0;
	}
	for (i = 0; i < count; i++) {
		buckets[spawns[i].kind][counts[spawns[i].kind]] = spawns[i].placement;
		counts[spawns[i].kind]++;
	}
	for (i = 0; i < 24; i++) {
		if (buckets[i] != NULL) {
			switch (i) {
			case 3:
			case 6:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 17:
			case 18:
			case 19:
			case 20:
				this->MakeObjectsOfKind(i, buckets[i], counts[i]);
				break;
			default:
				this->children[i] = MakeStageObjects(this, i, buckets[i], counts[i]);
			}
			operator delete(buckets[i]);
			buckets[i] = NULL;
		}
	}
}

// Address: 0x000BAE00
// Status: matching
CStageSpawnGroup::~CStageSpawnGroup() {
}

// Address: 0x000BB420
// Status: matching
// CStageSpawnGroup::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000BAE10
// Status: matching
// A counted loop indexing the placements: walking the argument or a copy of it moves the load of the
// pointer and rotates the frame slots.
// Makes the actions of one kind for a list of placements, one action per
// placement. The cases are in the original's block order (the unwind states of
// the new expressions follow it). Kinds 7, 0x15 and 0x16 make nothing here.
void CStageSpawnGroup::MakeObjectsOfKind(UINT kind, StageObjectPlacement * placements, UINT count) {
	eACTID id;
	for (UINT i = 0; i < count; i++) {
		id = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0xEC, (eACTID)0x10EC);
		switch (kind) {
		case 0xD:
			new CMotionStageObject(this, id, (eACTFLAG)0x200010, &placements[i]);
			break;
		case 6:
			new CStageHitObject(this, id, (eACTFLAG)0x200010, &placements[i]);
			break;
		case 8:
			new CStageHitEffect(this, id, (eACTFLAG)0x200100, &placements[i]);
			break;
		case 0xE:
			new CKnockableObject(this, id, (eACTFLAG)0x200100, &placements[i]);
			break;
		case 9:
			new CAnimatedStageObject(this, id, (eACTFLAG)0x200100, &placements[i]);
			break;
		case 0x17:
			new CStageChildObject(this, id, (eACTFLAG)0x200010, &placements[i]);
			break;
		case 10:
			new CStageCarObject(this, id, (eACTFLAG)0x200010, &placements[i], 0, -1, -1);
			break;
		case 0xB:
			new CSwingDoors_MAYBE(this, id, (eACTFLAG)0x200010, &placements[i]);
			break;
		case 0xC:
			new CStageParentObject(this, id, (eACTFLAG)0x200100, &placements[i]);
			break;
		case 0x11:
			new CClothStageObject(this, id, (eACTFLAG)0x200010, &placements[i]);
			break;
		case 0xF:
			MakeEffect(placements[i].id, (D3DVECTOR *)&placements[i], placements[i].angles);
			break;
		case 0x10:
			LTCG::Nop0Arg((void *)placements[i].id, &placements[i]);
			break;
		case 0x12:
			new CPlayerMarker(this, id, (eACTFLAG)0x200100, &placements[i]);
			break;
		case 0x13:
			AddSoundSource(placements[i].id, (D3DVECTOR *)&placements[i], placements[i].scale[0], placements[i].scale[1]);
			break;
		case 0x14:
			QueueVoiceLine(placements[i].id, (D3DVECTOR *)&placements[i]);
			break;
		}
	}
}

// Address: 0x000BB440
// Status: matching
// Makes the action (a free id between 0xEC and 0x10EC) that creates the
// objects for a list of spawn records. The caller is CMission::runNonblockingCmd.
eACTID CStageObjectManager::MakeSpawnAction(StageObjectSpawn * spawns, UINT count) {
	eACTID id = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0xEC, (eACTID)0x10EC);
	new CStageSpawnGroup(this, id, (eACTFLAG)0, spawns, count);
	return id;
}
