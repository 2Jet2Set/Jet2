/* The collision tree, tag record and rail record of the data files, and loaders that build the game's structures from
them (see WideFiles.hpp).

Offsets are from the start of the record they're in. Plain arrays (vertices, triangles, marks, matrices, rail
nodes) stay in the file's block. A loader returns one allocation, deleted when the block is freed
(FreeLoadedRecords, FreeGrindPathRecords). */
#ifndef WIDESTAGE_HPP
#define WIDESTAGE_HPP

#include <stddef.h>
#include <xtl.h>

struct CollisionTreeNode;
struct TagData;
struct ObjectGrindPathFile;

// Collision tree: section 3 of a stage object .bin, section 5 of a car .bin, section 2 of an enemy .bin. A record
// starts with the root node. Nodes and parts aren't shared.

// A node (0x30 bytes)
struct CollisionTreeNodeDisc {
	float position[3];  // 0x00
	int   angles[3];    // 0x0C, 0x10000 a turn
	float scale[3];     // 0x18
	UINT  source;       // 0x24, offset of a CollisionTreeSourceDisc, 0: none
	UINT  child;        // 0x28, offset of the first node of the next level, 0: none
	UINT  next;         // 0x2C, offset of the next node of this level, 0: none
};
static_assert(sizeof(CollisionTreeNodeDisc) == 0x30, "CollisionTreeNodeDisc");
static_assert(offsetof(CollisionTreeNodeDisc, source) == 0x24, "CollisionTreeNodeDisc::source");
static_assert(offsetof(CollisionTreeNodeDisc, child) == 0x28, "CollisionTreeNodeDisc::child");
static_assert(offsetof(CollisionTreeNodeDisc, next) == 0x2C, "CollisionTreeNodeDisc::next");

// The part of a node (0x10 bytes)
struct CollisionTreeSourceDisc {
	UINT vertices;      // 0x00, offset of vertexCnt D3DVECTORs (12 bytes each), 0: none
	UINT vertexCnt;     // 0x04
	UINT triangles;     // 0x08, offset of triangleCnt ObjectModelTriangles (12 bytes each), 0: none
	UINT triangleCnt;   // 0x0C
};
static_assert(sizeof(CollisionTreeSourceDisc) == 0x10, "CollisionTreeSourceDisc");
static_assert(offsetof(CollisionTreeSourceDisc, vertices) == 0x00, "CollisionTreeSourceDisc::vertices");
static_assert(offsetof(CollisionTreeSourceDisc, triangles) == 0x08, "CollisionTreeSourceDisc::triangles");

// Tag record: section 4 of a car .bin. A header of 0xAC bytes, then its marks. The game's TagData has three more
// members after the header (pointsAndNormal, graffitiStopVolume, matrix) that the files don't have.
struct TagRecordDisc {
	float volume[36];   // 0x00, a TagVolume: six points and six normals
	float position[3];  // 0x90
	UINT  marks;        // 0x9C, offset of markCount TagMarkSources (0xA8 bytes each), 0: none
	UINT  markCount;    // 0xA0
	UINT  type;         // 0xA4, an eTAGTYPE
	UINT  idInMssnDat;  // 0xA8
};
static_assert(sizeof(TagRecordDisc) == 0xAC, "TagRecordDisc");
static_assert(offsetof(TagRecordDisc, marks) == 0x9C, "TagRecordDisc::marks");

// Rail record (12 bytes): entries 0 to 4 of section 4 of a kind 2 stage object .bin, 7 to 0x12 of a kind 3 one
struct GrindPathRecordDisc {
	UINT nodes;         // 0x00, offset of nodeCnt GrindPathNodes (24 bytes each), 0: none
	UINT nodeCnt;       // 0x04
	UINT flags;         // 0x08
};
static_assert(sizeof(GrindPathRecordDisc) == 12, "GrindPathRecordDisc");
static_assert(offsetof(GrindPathRecordDisc, nodes) == 0x00, "GrindPathRecordDisc::nodes");

// block is the start of the record in the file's block, size its size in the file. Offsets and counts that go past it
// read as 0.
CollisionTreeNode *   LoadCollisionTree(void * block, UINT size);
TagData *             LoadTagRecord(void * block, UINT size);
ObjectGrindPathFile * LoadGrindPathRecord(void * block, UINT size);

// Whether entry i of section 4 of a stage object file is a rail record, built by LoadGrindPathRecord
inline bool GrindPathEntryIsBuilt(UINT kind, UINT i) {
	return (kind == 2 && i <= 4) || (kind == 3 && i >= 7 && i <= 0x12);
}

void FreeBuiltRecord(void * record);

// Frees the records the loaders made in a table (colliders, tags, an enemy's extras, a stage object's collision
// trees). The owner frees the table.
template <class T> void FreeLoadedRecords(T * table, UINT count) {
	if (table == NULL) return;
	for (UINT i = 0; i < count; i++) FreeBuiltRecord((void *)table[i]);
}
// Same for section 4 of a stage object file, where only the rail records are built
template <class T> void FreeGrindPathRecords(T * table, UINT count, UINT kind) {
	if (table == NULL) return;
	for (UINT i = 0; i < count; i++) {
		if (GrindPathEntryIsBuilt(kind, i)) FreeBuiltRecord((void *)table[i]);
	}
}

#endif
