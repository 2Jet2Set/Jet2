/* JSRF Decompilation: JSRF/ClothGrid_MAYBE.cpp
First half of the object of CClothGrid_MAYBE (vtable 0x001C454C), 0x15420-
0x15B9F: the constructor, the placing of the nodes on their anchors and the
step of the nodes. The second half, 0x15BA0-0x16038 (the posing of the meshes, the vector
list, the scalar deleting destructor, the node set-up and the draw), follows
in this file.

Edges. The functions here call only lower addresses (the MUSASHI helpers) and
MakeGrid of the second half calls 0x15480, so the two halves are one
object; the front edge is the end of the member list of
CSysChallengeRegionManager (CSysChallengeRegionManager.cpp), 0x15418. The global float
table g_gridShaderConstants that the second half reads follows g_ChallengeRegionManager
in .data, which would put that class in this object too; tools/objects.py
does not cut at 0x15420 either.
*/

#include <string.h>
#include "ClothGrid_MAYBE.hpp"
#include "SaveData.hpp" // g_scratchPad
#include "CMusashi.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x00015420
// Status: matching
CClothGrid_MAYBE::CClothGrid_MAYBE(Progress * model) {
	this->model = (Progress *)model;
	this->vectorCount = 0;
	this->gravity = 0.0f;
	this->windStrength = 0.0f;
	this->winds[0].x = this->winds[0].y = this->winds[0].z = 0.0f;
	this->winds[1].x = this->winds[1].y = this->winds[1].z = 0.0f;
	this->velocityScale = 0.6f;
	this->anchorPull = 0.01f;
	this->wobbleStrength = 0.1f;
}

// Address: 0x00015D50
// Status: matching
// CClothGrid_MAYBE::`scalar_deleting_destructor', generated with the vtable:
// frees the node grid.

// Address: 0x00015D90
// Status: matching
// Makes the grid of nodes for the model: one node per mesh, a column count
// that is the length of the chain of first children of the first mesh and
// the rows that fill the rest. Then sets the directions along each row and
// down each column (the scratch pad holds the down directions of one node
// per entry) and the node normals.
void CClothGrid_MAYBE::MakeGrid() {
	this->nodes = (ClothGridNode_MAYBE *)operator new(this->model->matrixCount * sizeof(ClothGridNode_MAYBE));
	memset(this->nodes, 0, this->model->matrixCount * sizeof(ClothGridNode_MAYBE));
	this->PlaceNodesOnMeshes();
	ProgressMesh * * chain = &this->model->meshes->child->child;
	this->columns = 1;
	while (*chain != NULL) {
		this->columns++;
		chain = &(*chain)->child;
	}
	this->rows = (this->model->matrixCount - 1) / this->columns;
	ClothGridNode_MAYBE * node = this->nodes + 1;
	D3DVECTOR * down = (D3DVECTOR *)&g_scratchPad;
	for (UINT row = 0; row < this->rows; row++) {
		vDiff(&this->nodes->alongDir, &node->anchor, &this->nodes->anchor);
		node->alongLength = vNormalizedEx(&this->nodes->alongDir, &this->nodes->alongDir);
		for (UINT column = 0; column < this->columns; column++) {
			if (column < this->columns - 1) {
				vDiff(&node->alongDir, &node[1].anchor, &node->anchor);
				node[1].alongLength = vNormalizedEx(&node->alongDir, &node->alongDir);
			} else if (column > 0) {
				node->alongDir.x = node[-1].alongDir.x;
				node->alongDir.y = node[-1].alongDir.y;
				node->alongDir.z = node[-1].alongDir.z;
			}
			if (row < this->rows - 1) {
				vDiff(down, &node[this->columns].anchor, &node->anchor);
				node->downLength = vNormalizedEx(down, down);
			} else if (row > 0) {
				down->x = down[-(int)this->columns].x;
				down->y = down[-(int)this->columns].y;
				down->z = down[-(int)this->columns].z;
			}
			if (this->rows > 1) {
				vVecProd(&node->normal, &node->alongDir, down);
				vNormalized(&node->normal, &node->normal);
			}
			node++;
			down++;
		}
	}
}

// Address: 0x00015F90
// Status: matching
// Draws the model: sets the constants of vertex shader context 4 (a constant
// vector and the matrix of every mesh, which PoseMeshes poses first), then
// calls the model's slot 6 on itself.
void CClothGrid_MAYBE::DrawModel() {
	CVertexShader * context = g_lpMusashi->progressShaders[this->model->shaderIndex][4];
	context->SetShaderConstant(0, g_gridShaderConstants, 2);
	context->SetShaderConstant(6, NULL, 0x30);
	context->SetShaderConstant(7, NULL, 3);
	this->PoseMeshes();
	for (UINT i = 0; i < this->model->matrixCount; i++) {
		PushMatrix();
		LoadMatrix(this->model->matrices[i].m);
		context->SetShaderConstant(i * 4 + 11, NULL, 2);
		PopMatrix();
	}
	this->model->DrawAt(this->model);
}

// Address: 0x00015480
// Status: matching
// The node pointer is declared at function scope and the copies are written
// previous first, then the anchor (VC7 then loads z, x, y once and
// interleaves the stores); the mesh is a walking pointer stepped at the end of
// the body (the step comes before the counter's in the latch).
// Puts the node of every mesh on the mesh: the anchor and the previous
// position become the position of the mesh and the velocity is cleared.
void CClothGrid_MAYBE::PlaceNodesOnMeshes() {
	ClothGridNode_MAYBE * node;
	ProgressMesh * mesh = this->model->meshes;
	PushIdentityMatrix();
	for (UINT i = 0; i < this->model->matrixCount; i++) {
		PushMatrix();
		SetTranslateTransformedCoord(&mesh->nodeMatrix.m[0]);
		node = &this->nodes[mesh->matrix];
		TransformVertex(&node->position.x, NULL);
		node->previous.z = node->position.z;
		node->previous.x = node->position.x;
		node->previous.y = node->position.y;
		node->anchor.z = node->position.z;
		node->anchor.x = node->position.x;
		node->anchor.y = node->position.y;
		memset(&node->velocity, 0, sizeof(node->velocity));
		PopMatrix();
		mesh++;
	}
	PopMatrix();
	this->wobblePhase = 0;
	this->vectorCount = 0;
	this->flags |= 1;
}

// Address: 0x00015520
// Status: matching
// delta is the local that aligns the frame: with its 16 bytes the locals stay
// under the size from which the compiler sorts them by use, and the padding
// below rotation is what its alignment leaves. Each row loop has its own
// column. up is copied as three words, which leaves the first float use of
// its members to the tests (z, then x and y).
// One step of the nodes. First every mesh puts its node at the anchor it has
// now (and, if the object was just placed, the node there too). Then, unless
// it was just placed: the node of each row's first column stays on its
// anchor, the other nodes move by their velocity with gravity, a wobble that
// grows with the speed and the column, a pull to the anchor and the winds on
// the first and last row; the links of each row are brought back to their
// lengths, the rows are kept apart by the length of their links, the
// nodes are pushed out of the spheres of the vector list, and the velocities
// are taken from the moves. The vector list is emptied.
void CClothGrid_MAYBE::StepNodes() {
	D3DVECTOR4 winds[2];
	MGLROTATE rotation;
	__declspec(align(32)) D3DVECTOR4 delta;
	D3DVECTOR4 side;
	ClothGridNode_MAYBE * node;
	UINT row;
	UINT i;
	int phase;
	UINT k;
	StoreMatrix(this->matrix);
	for (i = 0; i < this->model->matrixCount; i++) {
		PushMatrix();
		SetTranslateTransformedCoord(&this->model->meshes[i].nodeMatrix.m[0]);
		TransformVertex(&this->nodes[i].anchor.x, NULL);
		TransformNormal(&this->nodes[i].up.x, &this->nodes[i].alongDir.x);
		TransformNormal(&winds[0].x, &this->winds[0].x);
		TransformNormal(&winds[1].x, &this->winds[1].x);
		PopMatrix();
		if (this->flags & 1) {
			this->nodes[i].position.x = this->nodes[i].anchor.x;
			this->nodes[i].position.y = this->nodes[i].anchor.y;
			this->nodes[i].position.z = this->nodes[i].anchor.z;
			this->nodes[i].previous.x = this->nodes[i].anchor.x;
			this->nodes[i].previous.y = this->nodes[i].anchor.y;
			this->nodes[i].previous.z = this->nodes[i].anchor.z;
		}
	}
	if ((this->flags & 1) == 0) {
		node = this->nodes;
		node->position.x = node->anchor.x;
		node->position.y = node->anchor.y;
		node->position.z = node->anchor.z;
		node++;
		this->wobblePhase += 0x800;
		phase = this->wobblePhase;
		for (row = 0; row < this->rows; row++) {
			node->position.x = node->anchor.x;
			node->position.y = node->anchor.y;
			node->position.z = node->anchor.z;
			node++;
			for (UINT column = 1; column < this->columns; column++) {
				node->velocity.y -= this->gravity;
				vAddProd(&node->position, &node->velocity, this->velocityScale);
				float speed = vNorm(&node->velocity);
				phase += rint(FRandom() * 16384.0f);
				float wobble = Sin(phase);
				float swing = (float)column * wobble;
				float amount = (float)(swing * this->wobbleStrength) * speed * speed;
				if (this->rows > 1) {
					TransformNormal(&side.x, &node->normal.x);
				} else {
					D3DVECTOR4 up;
					*(DWORD *)&up.x = *(DWORD *)&node->up.x;
					*(DWORD *)&up.y = *(DWORD *)&node->up.y;
					*(DWORD *)&up.z = *(DWORD *)&node->up.z;
					if (up.z != 0.0f) {
						side.x = 1.0f;
						side.y = 1.0f;
						side.z = -((up.x + up.y) / up.z);
					} else if (up.y != 0.0f) {
						side.x = 1.0f;
						side.z = 1.0f;
						side.y = -((up.z + up.x) / up.y);
					} else {
						side.y = 1.0f;
						side.z = 1.0f;
						side.x = -((up.z + up.y) / up.x);
					}
					vNormalized((D3DVECTOR *)&side, (D3DVECTOR *)&side);
					rotation.axis[0] = up.x;
					rotation.axis[1] = up.y;
					rotation.axis[2] = up.z;
					rotation.angle = rint(FRandom() * 32768.0f);
					PushIdentityMatrix();
					Rotate(&rotation);
					TransformNormal(&side.x, &side.x);
					PopMatrix();
				}
				vAddProd(&node->position, (D3DVECTOR *)&side, amount);
				vDiff((D3DVECTOR *)&delta, &node->anchor, &node->position);
				vAddProd(&node->position, (D3DVECTOR *)&delta, this->anchorPull);
				if (row == 0) {
					vAddProd(&node->position, (D3DVECTOR *)&winds[0], speed * this->windStrength);
				} else if (row == this->rows - 1) {
					vAddProd(&node->position, (D3DVECTOR *)&winds[1], speed * this->windStrength);
				}
				node++;
			}
		}
		node = this->nodes + 1;
		for (row = 0; row < this->rows; row++) {
			for (UINT column = 0; column < this->columns - 1; column++) {
				vDiff((D3DVECTOR *)&delta, &node[1].position, &node->position);
				float length = node[1].alongLength;
				vMultNorm((D3DVECTOR *)&delta, (D3DVECTOR *)&delta, length);
				vSum(&node[1].position, &node->position, (D3DVECTOR *)&delta);
				node++;
			}
			node++;
		}
		node = this->nodes + 1;
		for (row = 0; row < this->rows - 1; row++) {
			node++;
			for (UINT column = 1; column < this->columns; column++) {
				vDiff((D3DVECTOR *)&delta, &node[this->columns].position, &node->position);
				float length = vNormalizedEx((D3DVECTOR *)&delta, (D3DVECTOR *)&delta);
				if (length != 0.0f) {
					length = (length - node->downLength) * 0.5f;
					vAddProd(&node->position, (D3DVECTOR *)&delta, length);
					vAddProd(&node[this->columns].position, (D3DVECTOR *)&delta, -length);
				}
				node++;
			}
		}
		for (k = 0; k < this->vectorCount; k++) {
			ProgressMesh * mesh = this->model->meshes + 1;
			node = this->nodes + 1;
			for (row = 0; row < this->rows; row++) {
				node++;
				mesh++;
				for (UINT column = 1; column < this->columns; column++) {
					float radius = mesh->sphere.w + this->vectors[k].w;
					if (vDist(&node->position, (D3DVECTOR *)&this->vectors[k]) < radius) {
						vDiff((D3DVECTOR *)&delta, &node->position, (D3DVECTOR *)&this->vectors[k]);
						vMultNorm((D3DVECTOR *)&delta, (D3DVECTOR *)&delta, radius);
						vSum(&node->position, (D3DVECTOR *)&this->vectors[k], (D3DVECTOR *)&delta);
					}
					node++;
					mesh++;
				}
			}
		}
		node = this->nodes;
		for (i = 0; i < this->model->matrixCount; i++) {
			vDiff(&node->velocity, &node->position, &node->previous);
			node->previous.x = node->position.x;
			node->previous.y = node->position.y;
			node->previous.z = node->position.z;
			node++;
		}
	} else {
		this->flags &= ~1;
	}
	this->vectorCount = 0;
}

// Address: 0x00015BA0
// Status: matching
// Stores the matrix of every mesh of the model: the first mesh gets the
// object's matrix, the others are moved to their node and turned from the
// node's up direction to the direction of the next node in the row.
void CClothGrid_MAYBE::PoseMeshes() {
	ProgressMesh * mesh = this->model->meshes;
	ClothGridNode_MAYBE * node = this->nodes;
	PushMatrix();
	MultiMatrix(this->matrix);
	StoreMatrix(this->model->matrices[mesh->matrix].m);
	PopMatrix();
	mesh++;
	node++;
	for (UINT row = 0; row < this->rows; row++) {
		for (UINT column = 0; column < this->columns; column++) {
			PushMatrix();
			SetTranslateTransformedCoord(&node->position.x);
			if (column != this->columns - 1) {
				D3DVECTOR4 direction;
				vDiff((D3DVECTOR *)&direction, &node[1].position, &node->position);
				vNormalized((D3DVECTOR *)&direction, (D3DVECTOR *)&direction);
				D3DVECTOR4 up;
				up.x = node->up.x;
				up.y = node->up.y;
				up.z = node->up.z;
				float cosine = vDot((D3DVECTOR *)&up, (D3DVECTOR *)&direction);
				if (FAbs(cosine) < 0.999f) {
					MGLROTATE rotation;
					vVecProd((D3DVECTOR *)&rotation, (D3DVECTOR *)&up, (D3DVECTOR *)&direction);
					vNormalized((D3DVECTOR *)&rotation, (D3DVECTOR *)&rotation);
					rotation.angle = ASin(cosine);
					Rotate(&rotation);
				}
			}
			TranslateTransformed(&node->anchor.x);
			MultiMatrix(this->matrix);
			StoreMatrix(this->model->matrices[mesh->matrix].m);
			PopMatrix();
			node++;
			mesh++;
		}
	}
}

// Address: 0x00015D10
// Status: matching
// Adds a vector to the list (room for eight).
void CClothGrid_MAYBE::AddVector(void * vector) {
	if (this->vectorCount < 8) {
		this->vectors[this->vectorCount] = *(D3DVECTOR4 *)vector;
		this->vectorCount++;
	}
}

// Inline: the scalar deleting destructor 0x00015D50 holds the body
inline CClothGrid_MAYBE::~CClothGrid_MAYBE() {
	if (this->nodes != NULL) {
		operator delete(this->nodes);
	}
}

// Address: 0x001EB9A8
float g_gridShaderConstants[4] = { 1024.0f, 1.0f, 0.0f, 0.5f };
