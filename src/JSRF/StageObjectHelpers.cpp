/* JSRF Decompilation: JSRF/StageObjectHelpers.cpp
Object 0x000B99D0-0x000BAC1F: the helpers the stage object actions share, the
two factories for the stage objects (SpawnStageObject for kinds 6 to 0x17,
MakeStageObjects for kinds 0 to 7) and the sound and model-slot functions that
follow them. Evidence for the edges: the previous object, CStageHitObject
(CStageHitObject), ends at 0x000B99CC; the next object starts with the
vtable-storing destructor 0x000BAC20 of CStageObjectManager
(CStageObjectManager.cpp), which no function of this object calls.
Evidence that the run is one object: FindNthMesh (0x000BA4C0) matches only
with NthMesh (0x000B9C20) compiled in the same unit (the caller keeps
ecx across the calls because VC7 knows what the callee clobbers, see
docs/compiler.md), SetupModelSlot calls the three statics SlotBitsKind1,
SlotBitsKind2 and SlotBitsKind3 that take their argument in eax (a register
convention that VC7 gives only to functions with internal linkage), and the
run has one set of unwind funclets (0x00188479 SpawnStageObject, 0x001884D2
MakeStageObjects). The two halves on either side of 0x000BA246 cannot be compiled apart.
The functions are in original address order. Both factories need the
constructors of classes that are not recovered (CStageHitEffect, CKnockableObject,
CPlayerMarker, CStageCarObject and, for MakeStageObjects, CBouncingStageObjects): declared in
CStageObjectManager.hpp and CBouncingStageObjects.hpp.
*/

#include <string.h>
#include "StageObjectHelpers.hpp"
#include "CStageObjectManager.hpp" // the constructors of the classes not recovered yet, LTCG::Nop0Arg, AddSoundSource, QueueVoiceLine
#include "CMotionStageObject.hpp" // CMotionStageObject
#include "CStageHitObject.hpp" // CStageHitObject
#include "CAnimatedStageObject.hpp" // CAnimatedStageObject
#include "CStageChildObject.hpp" // CStageChildObject
#include "CSwingDoors_MAYBE.hpp" // CSwingDoors_MAYBE
#include "CStageParentObject.hpp" // CStageParentObject
#include "CClothStageObject.hpp" // CClothStageObject
#include "TrtSoundXbox.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x000B99D0
// Status: matching
// Adds a turn to an angle (0x10000 is a full turn).
int AddTurn(int angle, int delta) {
	return (angle + delta) & 0xFFFF;
}

// Address: 0x000B99E0
// Status: matching
// Looks in the contacts of a sphere query for the first one with the type 0 or
// 1 (a contact with the stage) and makes the hit record from it: the normal
// as the direction (its length, which must be above 0.5, is the strength), the
// angle of that around the vertical axis, the contact's second vector and in
// 0x2C the side the hit came from. Both side tests must be positive. Returns 1
// for a hit; the record is cleared first.
// One result and one return: the return of the empty list is copied ahead of the loop and takes its 0 from the
// zero that clears forward (mov eax, edx), as in the original. The two sides are an array whose first element stays
// on the x87 stack (the unused word under the second), and the two transformed vectors are declared at the top, so
// they do not share slots. The parentheses around the offset's two reads in the angle and around the two products
// of the side of the hit give the original's order: without them the loads of
// out->direction.x * out->normal.z are the other way round and the 1 of the result moves above the fsubp.
int StageHitFromContacts(ColliderResult * * results, StageHitInfo * out) {
	int hit = 0;
	memset(out, 0, sizeof(*out));
	ColliderResult * contact = *results;
	float forward[3] = {0.0f, 0.0f, -1.0f};
	D3DVECTOR left;
	D3DVECTOR right;
	while (contact != NULL) {
		if (contact->otherType == 0 || contact->otherType == 1) {
			float strength = vNorm(&contact->otherOffset);
			if (strength > 0.5f) {
				int angle = ATan(-(contact->otherOffset.x), -(contact->otherOffset.z));
				PushMatrix();
				IdentityMatrix();
				RotateY(angle - 0x4000);
				TransformVertex(&left.x, forward);
				RotateY(0x8000);
				TransformVertex(&right.x, forward);
				PopMatrix();
				float side[2];
				side[0] = -(left.z * contact->normal.x) - -(left.x * contact->normal.z);
				side[1] = -(right.x * contact->normal.z) - -(right.z * contact->normal.x);
				if (side[0] > 0.0f && side[1] > 0.0f) {
					out->normal.x = contact->normal.x;
					out->normal.y = contact->normal.y;
					out->normal.z = contact->normal.z;
					out->direction.x = contact->otherOffset.x;
					out->direction.y = contact->otherOffset.y;
					out->direction.z = contact->otherOffset.z;
					out->angle = angle;
					out->strength = strength;
					out->sideTurn_MAYBE = (out->normal.x * out->direction.z) - (out->direction.x * out->normal.z);
					hit = 1;
				}
			}
			break;
		}
		contact = contact->next;
	}
	return hit;
}

// Address: 0x000B9B50
// Status: matching
// Tests a model for the draw list: transforms the bounding sphere of its mesh
// (the first of the second tree when the first has none; unset when the model
// has neither), stores the depth in *out and asks the interface whether the
// sphere is in view. In view it returns 0 up to 400 units, 1 up to 500 and 2
// beyond (a depth of exactly 500 falls through to 3 with |depth| stored); 3
// when it is not in view.
int TestModelVisible(Progress * model, float * out) {
	ProgressMesh * mesh = model->secondMesh;
	D3DVECTOR4 sphere;
	if (mesh != NULL || (mesh = model->meshes) != NULL) {
		sphere = mesh->sphere;
	}
	TransformVertex(&sphere.x, &sphere.x);
	*out = sphere.z;
	if (g_pMGameGLInterface->SphereVisibility(&sphere)) {
		if (*out <= 400.0f) {
			return 0;
		}
		if (*out < 500.0f) {
			return 1;
		}
		if (*out > 500.0f) {
			return 2;
		}
		*out = FAbs(*out);
	}
	return 3;
}

// Address: 0x000B9C20
// Status: matching
// Finds the mesh that is `*index` steps on in a depth-first walk of the tree of
// meshes (first child, then next sibling); the count goes down as it goes.
ProgressMesh * NthMesh(ProgressMesh * mesh, int * index) {
	if (*index == 0) {
		return mesh;
	}
	(*index)--;
	ProgressMesh * found;
	if (mesh->child != NULL) {
		found = NthMesh(mesh->child, index);
		if (found != NULL) {
			return found;
		}
	}
	if (mesh->sibling != NULL) {
		found = NthMesh(mesh->sibling, index);
		if (found != NULL) {
			return found;
		}
	}
	return NULL;
}

// Address: 0x000B9C70
// Status: matching
// Fade of a model by its depth: 1 up to 400 units, falling by 0.01 per unit to 0.
float DepthFade(float value) {
	float fade = 1.0f - (value - 400.0f) * 0.01f;
	if (fade > 1.0f) {
		return 1.0f;
	}
	if (fade < 0.0f) {
		fade = 0.0f;
	}
	return fade;
}

// Address: 0x000B9CC0
// Status: matching
// Passes slot 0x1B8 of the interface the texture of every part of a mesh, its
// children and its siblings.
void PassMeshTextures(ProgressMesh * mesh, DWORD materialData) {
	do {
		UINT i = 0;
		ProgressMeshPart * part = mesh->parts;
		for (; i < mesh->partCount; i++, part++) {
			g_pMGameGLInterface->SetMaterialPart(part->texture, 1, materialData);
		}
		if (mesh->child != NULL) {
			PassMeshTextures(mesh->child, materialData);
		}
		mesh = mesh->sibling;
	} while (mesh != NULL);
}

// Address: 0x000B9D20
// Status: matching
// Picks the contact to react to among those of a query: the nearest contact
// with the stage, preferring the nearest of those that have bit 0 or 1 set,
// and then any contact with an object that is nearer. *out is the contact
// (NULL when there is none); the result is 1 when it is an object contact.
// The contacts are indexed through the list at every use (the original loads list->stage again behind every
// store through out), the counts are tested with > 0, the object flag is set ahead of the distance, and the flags
// are tested bit by bit, which the compiler joins into one test of 3.
// The first contact's flags are read once into a local and tested twice, bit by bit for the distance and as & 3
// for the flag: the second test is one more reference to the flags' register, which gives the flags ecx and out ebx.
int PickContact(SegmentHits * list, void * * out) {
	float flaggedDistance = -1.0f;
	int flagged = 0;
	int object = 0;
	float nearest = -1.0f;
	*out = NULL;
	if (list->stageCnt > 0) {
		UINT flags = list->stage[0].flags;
		if ((flags & 1) || (flags & 2)) {
			flaggedDistance = list->stage[0].distance;
		}
		if (flags & 3) {
			flagged = 1;
		}
		nearest = list->stage[0].distance;
		*out = (void *)&list->stage[0];
		for (UINT i = 0; i < list->stageCnt; i++) {
			if (list->stage[i].distance < nearest) {
				if (flagged == 1) {
					if (!(list->stage[i].flags & 1) && !(list->stage[i].flags & 2)) {
						continue;
					}
					flaggedDistance = list->stage[i].distance;
				}
				nearest = list->stage[i].distance;
				*out = (void *)&list->stage[i];
				if ((list->stage[i].flags & 1) || (list->stage[i].flags & 2)) {
					flaggedDistance = list->stage[i].distance;
					flagged = 1;
				}
			} else if ((list->stage[i].flags & 2) || (list->stage[i].flags & 1)) {
				if (flaggedDistance > list->stage[i].distance || flaggedDistance == -1.0f) {
					flaggedDistance = list->stage[i].distance;
					*out = (void *)&list->stage[i];
					flagged = 1;
				}
			}
		}
	}
	if (list->objectCnt > 0) {
		if (nearest < 0.0f) {
			object = 1;
			nearest = list->object[0].tri.distance;
			*out = (void *)&list->object[0];
		}
		for (UINT i = 0; i < list->objectCnt; i++) {
			if (list->object[i].tri.distance < nearest) {
				object = 1;
				nearest = list->object[i].tri.distance;
				*out = (void *)&list->object[i];
			}
		}
	}
	return object;
}

// Address: 0x000B9E70
// Status: matching
// The last two arguments are pushed by the one caller (-1, -1) and unused.
// Makes the action for one spawn record of the stage file, by kind. The cases
// are in the original's block order (the unwind states of the new expressions
// follow it); kind 7, 0x15 and 0x16 make nothing. Kinds 0xF, 0x10, 0x13 and 0x14
// call functions instead of making a class (0x10 a folded empty body).
eACTID SpawnStageObject(CActBase * parent, StageObjectSpawn * spawn, int stageID, int unused, int unused2) {
	eACTID id = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0xEC, (eACTID)0x10EC);
	switch (spawn->kind) {
	case 0xD:
		new CMotionStageObject(parent, id, (eACTFLAG)0x200010, &spawn->placement);
		break;
	case 6:
		new CStageHitObject(parent, id, (eACTFLAG)0x200010, &spawn->placement);
		break;
	case 8:
		new CStageHitEffect(parent, id, (eACTFLAG)0x200100, &spawn->placement);
		break;
	case 0xE:
		new CKnockableObject(parent, id, (eACTFLAG)0x200100, &spawn->placement);
		break;
	case 9:
		new CAnimatedStageObject(parent, id, (eACTFLAG)0x200100, &spawn->placement);
		break;
	case 0x17:
		new CStageChildObject(parent, id, (eACTFLAG)0x200010, &spawn->placement);
		break;
	case 10:
		new CStageCarObject(parent, id, (eACTFLAG)0x200010, &spawn->placement, stageID, -1, -1);
		break;
	case 0xB:
		new CSwingDoors_MAYBE(parent, id, (eACTFLAG)0x200010, &spawn->placement);
		break;
	case 0xC:
		new CStageParentObject(parent, id, (eACTFLAG)0x200100, &spawn->placement);
		break;
	case 0xF:
		MakeEffectOn(id, spawn->placement.id, (D3DVECTOR *)&spawn->placement, spawn->placement.angles);
		break;
	case 0x10:
		LTCG::Nop0Arg((void *)spawn->placement.id, &spawn->placement);
		break;
	case 0x11:
		new CClothStageObject(parent, id, (eACTFLAG)0x200010, &spawn->placement);
		break;
	case 0x12:
		new CPlayerMarker(parent, id, (eACTFLAG)0x200100, &spawn->placement);
		break;
	case 0x13:
		AddSoundSource(spawn->placement.id, (D3DVECTOR *)&spawn->placement, spawn->placement.scale[0], spawn->placement.scale[1]);
		break;
	case 0x14:
		QueueVoiceLine(spawn->placement.id, (D3DVECTOR *)&spawn->placement);
		break;
	}
	return id;
}

// Address: 0x000BA290
// Status: matching
eACTID MakeStageObjects(CActBase * lpParent, UINT kind, void * placements, UINT count) {
	eACTID id = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0xEC, (eACTID)0x10EC);
	switch (kind) {
	case 0:
		new CFallingStageObjects(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	case 1:
		new CShards(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	case 2:
		new CSparks(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	case 4:
		new CMotionStageObjects(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	case 5:
		new CStageObjectSet(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	case 7:
		new CBouncingStageObjects(lpParent, id, (eACTFLAG)0x200008, (StageObjectPlacement *)placements, count);
		break;
	}
	return id;
}

// Address: 0x000BA4C0
// Status: matching
CarMeshNode * FindNthMesh(ProgressMesh * meshes, int index) {
	if (index == 0) {
		return (CarMeshNode *)meshes;
	}
	index--;
	ProgressMesh * found;
	if (meshes->child != NULL) {
		found = NthMesh(meshes->child, &index);
		if (found != NULL) {
			return (CarMeshNode *)found;
		}
	}
	if (meshes->sibling != NULL) {
		found = NthMesh(meshes->sibling, &index);
		if (found != NULL) {
			return (CarMeshNode *)found;
		}
	}
	return NULL;
}

// Address: 0x000BA510
// Status: matching
static UINT SlotBitsKind1(UINT value) {
	switch (value) {
	case 0x1E:
		return 0;
	case 0x1F:
	case 0x21:
	case 0x58:
	case 0x59:
	case 0x5A:
	case 0xAE:
	case 0xAF:
	case 0xC1:
	case 0xC2:
	case 0xC3:
		return 0xA0000800;
	case 0x3F:
	case 0x5B:
		return 0x90000800;
	case 0x93:
	case 0x94:
	case 0xB1:
	case 0xB2:
		return 0x90000000;
	case 0x42:
	case 0x44:
		return 0x10000080;
	case 0x4F:
	case 0x50:
	case 0xAD:
		return 0x10000800;
	case 0xBC:
	case 0xBD:
	case 0xBE:
		return 0x8000000;
	}
	return 0x20000800;
}

// Address: 0x000BA620
// Status: matching
static UINT SlotBitsKind2(UINT value) {
	switch (value) {
	case 0x36:
		return 0;
	case 0x39:
	case 0x4B:
	case 0x4C:
	case 0x4D:
	case 0x4E:
	case 0x4F:
	case 0x50:
	case 0x56:
	case 0x57:
	case 0x58:
	case 0x59:
	case 0x5A:
	case 0x5B:
	case 0x5C:
	case 0x5D:
	case 0x5E:
	case 0x5F:
	case 0x60:
	case 0x61:
	case 0x62:
	case 0x63:
	case 0x64:
	case 0x65:
	case 0x66:
		return 0x8000000;
	case 0x40:
	case 0x42:
	case 0x43:
	case 0x6B:
		return 0x10000800;
	case 0x6:
	case 0x12:
	case 0x13:
	case 0x37:
	case 0x52:
	case 0x6A:
	case 0x78:
		return 0xA0000800;
	case 0x6E:
		return 0x86000800;
	case 0x14:
	case 0x15:
	case 0x54:
	case 0x6C:
		return 0x90000800;
	case 0x7D:
	case 0x7E:
		return 0x90000000;
	}
	return 0x20000800;
}

// Address: 0x000BA700
// Status: matching
static UINT SlotBitsKind3(UINT value) {
	switch (value) {
	case 0x37:
	case 0x38:
	case 0x3B:
	case 0x3C:
	case 0x3D:
		return 0;
	case 0x5:
	case 0x43:
	case 0x44:
	case 0x6F:
		return 0xA0000800;
	case 0x0:
	case 0x2:
	case 0x4:
		return 0x90000800;
	case 0x3:
	case 0xB:
	case 0x10:
		return 0x10000000;
	case 0x1:
	case 0x8:
	case 0xA:
	case 0xC:
	case 0x11:
	case 0x12:
	case 0x14:
	case 0x15:
	case 0x16:
	case 0x17:
	case 0x18:
	case 0x1A:
	case 0x1B:
	case 0x1D:
	case 0x1E:
	case 0x1F:
	case 0x20:
	case 0x21:
	case 0x22:
	case 0x23:
	case 0x35:
	case 0x36:
	case 0x39:
	case 0x3A:
	case 0x3E:
	case 0x3F:
	case 0x41:
	case 0x45:
	case 0x72:
	case 0x73:
	case 0x74:
	case 0x75:
	case 0x76:
	case 0x77:
	case 0x78:
	case 0x79:
	case 0x7A:
	case 0x8A:
	case 0x8B:
		return 0x10000800;
	case 0x13:
	case 0x1C:
		return 0x18000800;
	case 0x5B:
		return 0x10000080;
	case 0x86:
	case 0x87:
	case 0x88:
	case 0x89:
		return 0x8000000;
	}
	return 0x20000800;
}

// Address: 0x000BA800
// Status: matching
// Quality: stand-in (volatile, see note)
// Plays the sound of a stage object (group and index from its file number and
// the number that the record gives) unless the previous sound of the object
// still plays, in which case it moves that one and returns its handle. The file index is volatile as a stand-in: the
// original switches on it in eax and rereads it from the stack in the default block, where VC7 would otherwise keep it
// in esi for the whole function.
int PlayObjectSound(volatile UINT fileIndex, int variant_MAYBE, int offset, D3DVECTOR * position, int previous) {
	UINT group;
	UINT base;
	switch (fileIndex) {
	case 0:
	case 2:
	case 4:
		group = 0x34;
		base = 0;
		break;
	case 1:
	case 3:
		group = 0x34;
		switch (variant_MAYBE) {
		case 0:
			base = 0;
			break;
		case 1:
			base = 0x1A;
			break;
		default:
			base = fileIndex;
			break;
		}
		break;
	default:
		group = fileIndex;
		base = fileIndex;
		break;
	}
	if (IsSoundPlaying(previous) == 0) {
		return playSound(group, base + offset, position);
	}
	SetSoundPosition3D(previous, position);
	return previous;
}

// Address: 0x000BA890
// Status: matching
int IsNestedSetModel(UINT modelKey) {
	switch (modelKey) {
	case 4:
	case 0x41E:
	case 0x42A:
	case 0x42B:
	case 0x43B:
	case 0x444:
	case 0x45C:
	case 0x45D:
	case 0x45E:
	case 0x45F:
	case 0x473:
	case 0x482:
	case 0x493:
	case 0x494:
	case 0x4B1:
	case 0x4B2:
	case 0x4B3:
	case 0x4BC:
	case 0x4BD:
	case 0x4BE:
	case 0x839:
	case 0x83A:
	case 0x83B:
	case 0x841:
	case 0x847:
	case 0x848:
	case 0x84B:
	case 0x84C:
	case 0x84D:
	case 0x84E:
	case 0x84F:
	case 0x850:
	case 0x856:
	case 0x857:
	case 0x858:
	case 0x859:
	case 0x85A:
	case 0x85B:
	case 0x85C:
	case 0x85D:
	case 0x85E:
	case 0x85F:
	case 0x860:
	case 0x861:
	case 0x862:
	case 0x863:
	case 0x864:
	case 0x865:
	case 0x866:
	case 0x87D:
	case 0x87E:
	case 0x886:
	case 0x887:
	case 0x888:
	case 0xC1D:
	case 0xC1E:
	case 0xC1F:
	case 0xC20:
	case 0xC21:
	case 0xC23:
	case 0xC45:
	case 0xC46:
	case 0xC5B:
	case 0xC85:
	case 0xC86:
	case 0xC87:
	case 0xC88:
	case 0xC89:
	case 0xC8B:
		return 1;
	default:
		return 0;
	}
}

// Address: 0x000BAA30
// Status: matching
// Quality: stand-in (x ? x : x copy, see note)
// Sets up the model slot `index` of a set from a table of flag words: the mode
// of the set picks the function that maps the index to the flags (modes 1 to
// 3; the others a fixed word). Bit 31 selects the first of two ways to start
// the slot, 0x2000000 the slot call to use, 0x20000000 the state and the
// default of the four floats, bits 8 to 11 a fresh handle for the slot and
// bits 4 to 7 one of the four values of the set. The statics SlotBitsKind1,
// SlotBitsKind2 and SlotBitsKind3 take the index in eax.
// The default case repeats the test of index so that it threads: A2000800, A0000800
// and 20000800 come out in that order. A parameter read in the arms of a jump table
// is reloaded from its home in each arm; the original keeps it in ecx, so it is a local
// with its own web. `index ? index : index` is a stand-in for whatever gave the
// original a local that copy propagation could not remove: a plain copy is propagated
// away and gives the reloads back.
void SetupModelSlot(StageObjFile * file, UINT index, ProgressNode * nodes) {
	UINT slot = index ? index : index;
	UINT bits;
	switch (file->kind) {
	case 1:
		bits = SlotBitsKind1(slot);
		break;
	case 2:
		bits = SlotBitsKind2(slot);
		break;
	case 3:
		bits = SlotBitsKind3(slot);
		break;
	default:
		if (slot > 2 && slot == 3) {
			bits = 0xA2000800;
		} else if (slot <= 2) {
			bits = 0xA0000800;
		} else {
	case 4:
			bits = 0x20000800;
		}
	}
	Progress * entry = file->models[slot];
	if (bits & 0x80000000) {
		entry->flags |= 2;
		if ((bits & 0x2000000) == 0) {
			entry->CreateShared(g_pMGameGLInterface, file->device, nodes);
		} else {
			entry->CreateSharedWithSecondBuffer(g_pMGameGLInterface, file->device, nodes);
		}
		if (bits & 0x20000000) {
			entry->drawMode = 4;
			if ((bits & 0x4000000) == 0) {
				entry->stage1Colour.x = 0.25f;
				entry->stage1Colour.y = 0.25f;
				entry->stage1Colour.z = 0.0f;
				entry->stage1Colour.w = 0.0f;
			}
		} else {
			entry->drawMode = (bits & 0x10000000) ? 5 : 3;
		}
	} else {
		UINT held = bits & 0x10000000;
		if (held == 0 && (bits & 0x8000000) == 0) {
			entry->flags |= 0x40;
		}
		if ((bits & 0x2000000) == 0) {
			entry->CreateShared(g_pMGameGLInterface, file->device, nodes);
		} else {
			entry->CreateSharedWithSecondBuffer(g_pMGameGLInterface, file->device, nodes);
		}
		if (bits & 0x20000000) {
			entry->drawMode = 1;
			if ((bits & 0x4000000) == 0) {
				entry->stage1Colour.x = 0.25f;
				entry->stage1Colour.y = 0.25f;
				entry->stage1Colour.z = 0.0f;
				entry->stage1Colour.w = 0.0f;
			}
		} else {
			entry->drawMode = held ? 2 : 0;
		}
	}
	if (bits & 0x800) {
		entry->stage1Key = TextureKeyForKind(1);
	} else if (bits & 0x400) {
		entry->stage1Key = TextureKeyForKind(1);
	} else if (bits & 0x200) {
		entry->stage1Key = TextureKeyForKind(1);
	} else if (bits & 0x100) {
		entry->stage1Key = TextureKeyForKind(1);
	} else if (bits & 0x80) {
		entry->stage1Key = file->textures1[4];
	} else if (bits & 0x40) {
		entry->stage1Key = file->textures1[5];
	} else if (bits & 0x20) {
		entry->stage1Key = file->textures1[6];
	} else if (bits & 0x10) {
		entry->stage1Key = file->textures1[7];
	} else if (!(bits & 0x8000) && (bits & 0x4000000)) {
		entry->stage1Key = TextureKeyForKind(0);
	}
}
