/* JSRF Decompilation: JSRF/Effect/CClothGrid_MAYBE.hpp
The model of an actor drawn as a grid of nodes that swing like hair or cloth (vtable 0x001C454C, 0x118 bytes,
ClothGrid_MAYBE): the player owns ten (at 0xF5C) and deletes them through the virtual destructor; a stage object
(CClothStageObject, CClothStageObject) makes one for its model and fills its constants and winds from its record. */

#ifndef CCLOTHGRID_MAYBE_HPP
#define CCLOTHGRID_MAYBE_HPP

#include <xtl.h>
#include "../Core/FRNG.hpp"   // FRNG
#include "../../MUSASHI/MMatrix.hpp"

struct Progress;
struct ClothGridNode_MAYBE;

struct CClothGrid_MAYBE {
	float           gravity;      // 0x04, taken from the vertical velocity every step
	float           velocityScale; // 0x08, 0.6, share of the velocity that is added to the position
	float           anchorPull;   // 0x0C, 0.01, pull of the anchor
	float           wobbleStrength; // 0x10, 0.1, strength of the wobble
	float           windStrength; // 0x14, push of the winds on the first and last row
	D3DVECTOR4      winds[2];     // 0x18, for the first and the last row
	Progress *      model;        // 0x38
	int             wobblePhase;  // 0x3C, phase of the wobble
	FRNG            random;       // 0x40
	float           matrix[16];   // 0x44, the matrix when the step started
	ClothGridNode_MAYBE *  nodes;        // 0x84, the root node and rows of columns nodes
	UINT            vectorCount;  // 0x88
	D3DVECTOR4      vectors[8];   // 0x8C, spheres (x, y, z, radius) the nodes keep out of
	UINT            columns;      // 0x10C
	UINT            rows;         // 0x110
	UINT            flags;        // 0x114, bit 0: put the nodes on their anchors

	CClothGrid_MAYBE(Progress * model);   // 0x00015420
	virtual ~CClothGrid_MAYBE();
	void PlaceNodesOnMeshes();
	void StepNodes();
	void PoseMeshes();
	void AddVector(void * vector);
	void MakeGrid();
	void DrawModel();
};

#endif
