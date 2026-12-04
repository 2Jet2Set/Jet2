/* JSRF Decompilation: JSRF/Stage/CStageObjectManager.hpp
Declarations for the object 0x000BAC20-0x000BB4B7 (see CStageObjectManager.cpp): the
free functions that reach an CCarGroup by its action ID, the action
CStageSpawnGroup (vtable 0x001CDA20) that makes the stage objects of a list of
spawn records, and the constructors of classes that are not recovered yet
(opaque, sized from the operator new calls in MakeObjectsOfKind).
*/

#ifndef CSTAGEOBJECTMANAGER_HPP
#define CSTAGEOBJECTMANAGER_HPP

#include "CSysTagManager.hpp" // CStageObjectManager
#include "../Actor/TrackCarGroup.hpp" // CCarGroup
#include "StageObjectHelpers.hpp" // SpawnStageObject
#include "../Effect/CSparks.hpp" // StageObjectSpawn, MakeStageObjects, g_stageObjectRng
#include "../Actor/CStageCarObject.hpp" // CStageCarObject
#include "../Effect/CStageHitEffect.hpp" // CStageHitEffect
#include "../Hud/CPlayerMarker.hpp" // CPlayerMarker
#include "../Actor/CKnockableObject.hpp" // CKnockableObject
#include "../../MUSASHI/MMatrix.hpp"

// Deletes the cars of the CCarGroup with this action ID, unless it has no track
void __stdcall DeleteCarGroupCars(eACTID ActID);

// Makes a car for the CCarGroup with this action ID (CCarGroup::AddCar); 0 without one
int __stdcall AddCarToGroup(eACTID ActID, UINT flags, UINT id, float startDistance, float speed);


// Folded empty functions (0x00011C90) that the original still calls with arguments
// Layout: stand-in (two overloads invented for one empty function that is called with different arguments)
namespace LTCG {
	void Nop0Arg(void * object);
	void Nop0Arg(void * id, void * placement);
}

// Unnamed functions that MakeObjectsOfKind calls for some kinds (cdecl)
int __cdecl MakeEffect(int kind, D3DVECTOR * position, int * angles);
void AddSoundSource(int entry, D3DVECTOR * place, float nearDistance, float farDistance);
void __cdecl QueueVoiceLine(UINT line, D3DVECTOR * position);

// The action with vtable 0x001CDA20 (0xA4 bytes)
struct CStageSpawnGroup : CActBase {
	eACTID children[24];   // 0x44, the action made for each kind that MakeStageObjects makes

	CStageSpawnGroup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectSpawn * spawns, UINT count);
	~CStageSpawnGroup();

	void MakeObjectsOfKind(UINT kind, StageObjectPlacement * placements, UINT count);
};

#endif
