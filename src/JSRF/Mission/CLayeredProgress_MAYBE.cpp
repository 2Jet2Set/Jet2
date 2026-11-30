/* JSRF Decompilation: JSRF/Mission/CLayeredProgress_MAYBE.cpp
CLayeredProgress_MAYBE, 0x000425D0-0x000427C0.
*/

#include "CWeightedProgress_MAYBE.hpp"
#include "../../MUSASHI/MMatrix.hpp"

BOOL IsMeshVisible(DWORD flags, ProgressMesh * mesh);
void * __stdcall AllocAligned16(UINT size);

// Address: 0x000425D0
// Status: matching
// Slot 1: as CWeightedProgress_MAYBE's, with the buffer of kind 1 made in place
// (CreateMesh without the pass and weight).
void CLayeredProgress_MAYBE::Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes) {
	UINT nodeCount = 0;
	UINT modelCount = 0;
	this->CountNodes(nodes, &nodeCount, &modelCount);
	this->CollectTextures(nodes, nodeCount);
	source->CreateEntryList(modelCount, 0, &this->entryList);
	this->ReadDrawKind(nodes, nodeCount);
	if (this->drawKind == 1 || this->drawKind == 2) {
		this->secondMesh = new ProgressMesh;
		this->UnlinkLastSibling(nodes);
		nodeCount--;
		int index = 0;
		this->BuildTree(&nodes[nodeCount], &this->secondMesh, &index);
		if (this->drawKind == 1) {
			ProgressMesh * mesh = this->secondMesh;
			ProgressNode * node = &nodes[nodeCount];
			MeshDescription * model = node->model;
			mesh->entry = this->entryList->MakeEntryFromMesh(g_secondTextureLayouts[this->shaderIndex], model, 0x100);
			mesh->colouredEntry = 0;
			this->CopyParts(node, mesh);
		}
	}
	this->matrixCount = nodeCount;
	if (nodeCount > 0 && !(this->flags & 4)) {
		this->meshes = new ProgressMesh[nodeCount];
		this->matrices = (ProgressMatrix *)AllocAligned16(nodeCount * sizeof(ProgressMatrix));
		ProgressMesh * cursor = this->meshes;
		int index = 0;
		this->BuildTree(nodes, &cursor, &index);
		cursor = this->meshes;
		for (UINT i = 0; i < nodeCount; i++) {
			cursor->entry = 0;
			cursor->colouredEntry = 0;
			cursor->partCount = 0;
			cursor->parts = NULL;
			cursor++;
		}
	}
}

// Address: 0x00042750
// Status: matching
// Slot 5.
void CLayeredProgress_MAYBE::Draw(Motion * anim, float frame) {
	if (this->entryList != NULL) {
		PushMatrix();
		this->Animate(anim, frame);
		LoadMatrix(this->matrices[0].m);
		if (IsMeshVisible(this->flags, this->secondMesh)) {
			if (this->drawMode == 5) {
				this->DrawPartsByMaterial(this->matrices, this);
			} else {
				this->DrawPartsWithMatrices(this->matrices, this);
			}
		}
		PopMatrix();
	}
}

// Address: 0x000427C0
// Status: matching
// Slot 6: at the matrices of another Progress.
void CLayeredProgress_MAYBE::DrawAt(Progress * other) {
	if (this->entryList != NULL) {
		PushMatrix();
		LoadMatrix(other->matrices[0].m);
		if (IsMeshVisible(this->flags, this->secondMesh)) {
			if (this->drawMode == 5) {
				this->DrawPartsByMaterial(other->matrices, other);
			} else {
				this->DrawPartsWithMatrices(other->matrices, other);
			}
		}
		PopMatrix();
	}
}

extern DWORD g_secondTextureLayouts[4];
