/* JSRF Decompilation: JSRF/Stage/CSysColiManager.hpp
CSysColiManager (g_collisionManager, 0x10AC bytes, no vtable) and the types it shares with its
callers: the stage collision and grind path data, the queries and their results, the colliders,
the hit records of the segment and sphere queries and the collision objects of object files.
The object runs from 0x00016040 to 0x1DA1B.
*/

#ifndef CSYSCOLIMANAGER_HPP
#define CSYSCOLIMANAGER_HPP

#include <stddef.h>
#include <xtl.h>
#include "../../MUSASHI/MMatrix.hpp"

// Layouts of the CSysColiManager data types
struct AABB {
	D3DVECTOR min;
	D3DVECTOR max;
};

struct CollisionTriangle {
	UINT vertexIndices; // three 10-bit indices
	UINT flags;
};

struct CollisionModel {
	AABB                bounds;        // 0x00
	float               transform[16]; // 0x18
	D3DVECTOR *         vertices;      // 0x58
	UINT                vertexCnt;     // 0x5C
	CollisionTriangle * triangles;     // 0x60
	UINT                triangleCnt;   // 0x64
	UINT                unused_0x68;
	UINT                unused_0x6C;
};

struct CollisionModelGroup {
	AABB             bounds;   // 0x00
	CollisionModel * models;   // 0x18
	UINT             modelCnt; // 0x1C
};

struct Collisions {
	CollisionModelGroup * groups;   // 0x00
	UINT                  groupCnt; // 0x04
	UINT                  pad_0x08[6];
};

struct CollisionsEntry {
	Collisions *      header;
	CollisionsEntry * next;
};

// A point of a grind path (0x18 bytes)
struct GrindPathNode {
	D3DVECTOR pos;
	D3DVECTOR normal;
};

struct GrindPath {
	GrindPathNode * nodes;   // 0x00
	UINT            nodeCnt; // 0x04
	UINT            flags;   // 0x08, bit 0: a point rail, bit 1: a wall
	AABB            bounds;  // 0x0C
};

struct GrindPathGroup {
	GrindPath * * grindPaths;
	UINT          cnt;
};

struct GrindPathEntry {
	GrindPathGroup * * header;
	GrindPathEntry *   next;
};

struct ObjectCollisionNode;
// Entry of the list that registerObjectCollisions appends to
struct ObjectCollisionEntry {
	ObjectCollisionNode *      collision;
	ObjectCollisionEntry * next;
};

struct SurfaceTriangle {
	D3DVECTOR4 point;  // 0x00, with the distance term in w
	D3DVECTOR4 normal; // 0x10
	D3DVECTOR4 cornerPointers; // 0x20, MakeTriangle keeps the second and third corner here
};
struct LineSegment {
	D3DVECTOR4 from;
	D3DVECTOR4 direction;
	D3DVECTOR4 to;
};

// A triangle of the stage found by a query (0x108 bytes)
struct StageCollisionQueryResult {
	D3DVECTOR       triangleVertices[3]; // 0x00
	UINT            flags;               // 0x24, the low half of the triangle flags
	UINT            attribute;           // 0x28, the high nibble of the triangle flags
	AABB            bounds;              // 0x2C
	UINT            planeMade;           // 0x44, never set
	SurfaceTriangle trianglePlane;       // 0x48
	LineSegment     triangleSegments[3]; // 0x78
};

// The first 0x20 bytes of a SurfaceTriangle, which the sweep (TraceSweptSphere) copies
// and moves to the end of the sweep
// Layout: stand-in (a view of the head of SurfaceTriangle cast over it; RailPlane declares the same plane again)
struct PlaneHead {
	D3DVECTOR4 point;
	D3DVECTOR4 normal;
};

struct ObjectGrindPathEntry;

// A triangle of an object found by a query (0x134 bytes): the vertices at the
// current frame, then at the previous one (the plane is made from those)
struct ObjectCollisionTriangle {
	D3DVECTOR       vertices[6];  // 0x00
	UINT            flags;        // 0x48
	UINT            attribute;    // 0x4C, the low half of the triangle flags
	UINT            collisionId;  // 0x50, id of the collision node the triangle belongs to
	AABB            bounds;       // 0x54
	int             objectId;     // 0x6C
	UINT            planeMade;    // 0x70, 1 once the plane is made
	SurfaceTriangle plane;        // 0x74
	LineSegment     segments[3];  // 0xA4
};

// What the segment and sphere queries (TraceSegment, TraceSphere, TraceSweptSphere)
// record of a hit on a stage triangle (0x58 bytes)
struct SegmentStageHit {
	D3DVECTOR vertices[3];
	UINT      flags;          // 0x24, surface flags (0x10: steep)
	UINT      attribute;      // 0x28, surface kind
	D3DVECTOR point;          // 0x2C
	float     distance;       // 0x38, from the start of the segment
	D3DVECTOR offset;         // 0x3C, how far to move the end out of the surface
	D3DVECTOR normal;         // 0x48
	float     fromDistance;   // 0x54, of the start of a sweep to the plane
};
// A hit on a triangle of an object (0x84 bytes): the triangle at the current
// frame, then the hit record of the previous one (whose plane was hit), and the
// object. CPlayer reads the record as tri, 0xAC0B0 member by member; neither
// compiles to the original with the other's spelling.
// Layout: stand-in (the previous triangle's hit is declared twice in a union, as SegmentStageHit and as loose fields, for two spellings of its reads)
struct SegmentObjectHit {
	D3DVECTOR vertices[3];        // 0x00
	union {
		SegmentStageHit tri;      // 0x24
		struct {
			D3DVECTOR previous[3];
			UINT      flags;      // 0x48
			UINT      attribute;  // 0x4C
			D3DVECTOR point;      // 0x50
			float     distance;   // 0x5C
			D3DVECTOR offset;     // 0x60
			D3DVECTOR normal;     // 0x6C
			float     fromDistance;
		};
	};
	int       objectId;           // 0x7C
	UINT      unused_0x80;
};
struct SegmentHits {
	SegmentStageHit *  stage;
	UINT               stageCnt;
	SegmentObjectHit * object;
	UINT               objectCnt;
};

struct CollisionQueryResults {
	StageCollisionQueryResult * stageResults;
	UINT                        stageResultCnt;
	GrindPath * *               stageGrindPathResults;
	UINT                        stageGrindPathResultCnt;
	ObjectCollisionTriangle *   objectResults;
	UINT                        objectResultCnt;
	ObjectGrindPathEntry *      objectGrindPathResults;
	UINT                        objectGrindPathResultCnt;
};

struct CollisionQuery {
	UINT                  mask;
	int                   objectId;
	AABB                  bounds;
	CollisionQueryResults results;
	CollisionQuery *      next;
};

// Colliders: the parts
// and a bounding sphere (x, y, z, radius)
struct ColliderSpherePart {
	D3DVECTOR4 sphere;
	D3DVECTOR  offset;  // 0x10, the movement since the previous frame
	UINT       type;    // 0x1C, collision kind set by the owner
	UINT       subtype; // 0x20, owner-specific tag
};
struct ColliderSphere {
	ColliderSpherePart * parts;
	UINT                 partCnt;
	union {
		D3DVECTOR4 bounds;
		struct {
			D3DVECTOR centre;
			float     radius;
		};
	};
};
struct ColliderCylinderPart {
	D3DVECTOR from;
	D3DVECTOR to;      // 0x0C
	float     radius;  // 0x18
	D3DVECTOR offset;  // 0x1C, the movement of the centre
	UINT      mask1;   // 0x28
	UINT      mask2;   // 0x2C
};
struct ColliderCylinder {
	ColliderCylinderPart * parts;
	UINT                   partCnt;
	union {
		D3DVECTOR4 bounds;
		struct {
			D3DVECTOR centre;
			float     radius;
		};
	};
};
struct ColliderBoxPart {
	D3DVECTOR corners[8];
	D3DVECTOR centre;  // 0x60
	UINT      type;    // 0x6C
	UINT      subtype; // 0x70
};
struct ColliderBox {
	ColliderBoxPart * parts;
	UINT              partCnt;
	union {
		D3DVECTOR4 bounds;
		struct {
			D3DVECTOR centre;
			float     radius;
		};
	};
};

// What a collider test reports to one of the two queries (0x3C bytes): the
// other collider's part, this collider's part, how deep they overlap and the
// direction away from the other part. The subtypes are read a byte at a time
// by CPlayer (the low byte selects the surface kind). For the contacts with
// the stage that CPlayer makes itself (otherType 0, 1 and 10) otherOffset
// holds the surface normal.
struct ColliderResult {
	UINT             otherType;    // 0x00
	union {
		UINT         otherSubtype; // 0x04
		struct {
			UINT     kind     : 8; // 0x04, 1 and 2: an object, 3 and 4: the stage
			UINT     otherVariant_MAYBE : 8; // 2: not counted
			UINT     otherController_MAYBE : 8;
			UINT     otherTeam_MAYBE : 8;
		};
	};
	D3DVECTOR        otherOffset;  // 0x08
	UINT             selfType;     // 0x14
	union {
		UINT         selfSubtype;  // 0x18
		struct {
			UINT     bit      : 8; // 0x18, kind of the surface
			UINT     selfVariant_MAYBE : 8;
			UINT     unused_0x1A : 8;
			UINT     unused_0x1B : 8;
		};
	};
	D3DVECTOR        selfOffset;   // 0x1C
	float            depth;        // 0x28
	union {
		D3DVECTOR    normal;       // 0x2C
		struct {
			float    normalX;
			float    normalY;
			float    normalZ;
		};
	};
	ColliderResult * next;         // 0x38
};

struct ColliderSphereQuery {
	UINT                  mask1;
	UINT                  mask2;
	ColliderSphere *      collider;
	ColliderResult *      results;    // 0x0C, non-NULL once something touched the collider
	ColliderResult * *    resultsEnd; // 0x10
	UINT                  resultCnt;  // 0x14
	UINT                  spareA_MAYBE; // 0x18, cleared when the query is added
	UINT                  spareB_MAYBE; // 0x1C
	ColliderSphereQuery * next;       // 0x20
};
struct ColliderCylinderQuery {
	UINT                    mask1;
	UINT                    mask2;
	ColliderCylinder *      collider;
	ColliderResult *        results;
	ColliderResult * *      resultsEnd;
	UINT                    resultCnt;
	UINT                    spareA_MAYBE;
	UINT                    spareB_MAYBE;
	ColliderCylinderQuery * next;
};
struct ColliderBoxQuery {
	UINT               mask1;
	UINT               mask2;
	ColliderBox *      collider;
	ColliderResult *   results;
	ColliderResult * * resultsEnd;
	UINT               resultCnt;
	UINT               spareA_MAYBE;
	UINT               spareB_MAYBE;
	ColliderBoxQuery * next;
};

// The tree of collision parts that CopyCollisionTree copies into one block (the
// copy is a node with its block behind it, children and siblings follow)
struct CollisionTreeSource {
	D3DVECTOR * vertices;     // 0x00
	UINT        vertexCnt;    // 0x04
	D3DVECTOR * triangles;    // 0x08, 12 bytes each
	UINT        triangleCnt;  // 0x0C
};
// Layout: stand-in (ObjectCollisionModel and ObjectModelNode declared again for the copy (with CollisionTreeCopy))
struct CollisionTreeBlock {
	AABB        bounds;       // 0x00
	UINT        frame;        // 0x18
	D3DVECTOR * source;       // 0x1C, the untransformed vertices
	D3DVECTOR * verticesA;    // 0x20
	D3DVECTOR * verticesB;    // 0x24
	UINT        vertexCnt;    // 0x28
	D3DVECTOR * triangles;    // 0x2C
	UINT        triangleCnt;  // 0x30
};
struct CollisionTreeNode {
	UINT                  header[9];
	CollisionTreeSource * source; // 0x24
	CollisionTreeNode *   child;  // 0x28
	CollisionTreeNode *   next;   // 0x2C
};
struct CollisionTreeCopy {
	UINT                 header[9];
	CollisionTreeBlock * block; // 0x24
	CollisionTreeCopy *  child; // 0x28
	CollisionTreeCopy *  next;  // 0x2C
};

// a triangle of an object's collision model (12 bytes)
struct ObjectModelTriangle {
	UINT vertexAB; // high half: first vertex, low half: second
	UINT vertexC;  // high half: third vertex, low half: query mask
	UINT flags;    // low half: material flags
};

// the block of a node of an object's collision tree (CollisionTreeBlock
// of CopyCollisionTree): the bounds, the current and previous vertex lists (indexed
// by frame) and the triangles
struct ObjectCollisionModel {
	AABB                 bounds;       // 0x00
	int                  frame;        // 0x18
	D3DVECTOR *          source;       // 0x1C, the untransformed vertices
	D3DVECTOR *          vertices[2];  // 0x20, indexed by frame and frame - 1
	UINT                 vertexCnt;    // 0x28
	ObjectModelTriangle * triangles;   // 0x2C
	UINT                 triangleCnt;  // 0x30
};
struct ObjectModelNode {
	UINT                  header[9];
	ObjectCollisionModel * model; // 0x24
	ObjectModelNode *     child;  // 0x28
	ObjectModelNode *     next;   // 0x2C
};

// The collision object of an object file (MakeObject makes it from the
// collision tree): a node of objectCollisionLists (by id & 0xFF) that is also
// on the list of all of them (objectCollisions)
struct ObjectCollisionPoint {
	int       a;
	D3DVECTOR v;
	float     b;
};
struct ObjectCollisionNode {
	ObjectModelNode *        model;      // 0x00, the copy of the collision tree (what MoveObjectCollision poses)
	UINT                     id;         // 0x04
	int                      objectId;   // 0x08, -1 for none
	ObjectCollisionPoint     points[4];  // 0x0C
	UINT                     pointCnt;   // 0x5C
	ObjectCollisionNode * *  bucketPrev; // 0x60
	ObjectCollisionNode *    bucketNext; // 0x64
	ObjectCollisionNode * *  prev;       // 0x68
	ObjectCollisionNode *    next;       // 0x6C
};

// A hit a rail node keeps for the player's grind (20 bytes)
struct ObjectGrindPathNodeHit {
	int   actId;    // 0x00
	int   segment;  // 0x04
	float t;        // 0x08, how far along the segment
	float radius;   // 0x0C
	BOOL  forward;  // 0x10
};

// A node of objectGrindPathLists (by id & 0xFF): the rail of an object
struct ObjectGrindPathNode {
	GrindPathNode *       source;     // 0x00, the untransformed nodes
	GrindPathNode *       nodes[2];   // 0x04, the one nodeSet selects
	int                   nodeSet;    // 0x0C
	AABB                  bounds;     // 0x10
	UINT                  nodeCnt;    // 0x28
	UINT                  flags;      // 0x2C, bit 0: a point rail, bit 1: a wall
	int                   objectId;   // 0x30, -1 for none
	int                   active;     // 0x34
	UINT                  id;         // 0x38
	ObjectGrindPathNodeHit hits[4];   // 0x3C
	UINT                  hitCnt;     // 0x8C
	ObjectGrindPathNode * * bucketPrev; // 0x90
	ObjectGrindPathNode * bucketNext; // 0x94
	ObjectGrindPathNode * * prev;     // 0x98, in objectGrindPaths
	ObjectGrindPathNode * next;       // 0x9C
};

// What a query lists of the rails of objects: the id of the rail and the
// object it belongs to
struct ObjectGrindPathEntry {
	UINT id;
	int  objectId;
};

// What FindRails records of a rail (or wall) it found near a segment (0x20
// bytes), and of the rail of an object (0x28 bytes)
struct GrindPathHit {
	GrindPath * path;       // 0x00
	D3DVECTOR   point;      // 0x04, the nearest point of the rail
	UINT        segment;    // 0x10, the node it ends at
	float       t;          // 0x14, how far along the segment
	BOOL        forward;    // 0x18, the rail runs the way the query faces
	float       distance;   // 0x1C, from the start of the query segment
};
struct ObjectGrindPathHit {
	ObjectGrindPathNode * rail;
	D3DVECTOR             point;
	UINT                  segment;
	float                 t;
	BOOL                  forward;
	float                 distance;
	UINT                  id;       // 0x20
	UINT                  unused_0x24;
};
struct GrindPathHits {
	GrindPathHit *       stage;
	UINT                 stageCnt;
	ObjectGrindPathHit * object;
	UINT                 objectCnt;
};

struct Motion;

// a tree of loaded collision data whose pointers are stored as offsets
// (RelocateTree rebases it)
struct RelocData {
	BYTE * vertices;    // 0x00
	UINT   vertexCnt;   // 0x04
	BYTE * triangles;   // 0x08
};
// Layout: stand-in (the collision tree node declared again with its header as padding)
struct RelocNode {
	BYTE            pad_0x00[0x24];
	RelocData * data;  // 0x24
	RelocNode * child; // 0x28
	RelocNode * next;  // 0x2C
};

// The rails of an object file: the nodes (position and normal) and their flags
struct ObjectGrindPathFile {
	GrindPathNode * nodes;   // 0x00
	UINT            nodeCnt; // 0x04
	UINT            flags;   // 0x08
};

struct CSysColiManager {
	CollisionsEntry * *          collisionsEntriesTail;        // 0x00
	GrindPathEntry * *           grindPathEntriesTail;         // 0x04
	ObjectCollisionEntry * * objectCollisionEntryListTail; // 0x08
	CollisionQuery * *           queriesTail;                  // 0x0C
	CollisionsEntry *            collisionsEntries;            // 0x10
	GrindPathEntry *             grindPathEntries;             // 0x14
	ObjectCollisionEntry *   objectCollisionEntryList;     // 0x18
	CollisionQuery *             queries;                      // 0x1C
	ColliderSphereQuery * *      colliderSphereQueriesEnd;     // 0x20
	ColliderCylinderQuery * *    colliderCylinderQueriesEnd;   // 0x24
	ColliderBoxQuery * *         colliderBoxQueriesEnd;        // 0x28
	ColliderSphereQuery *        colliderSphereQueries;        // 0x2C
	ColliderCylinderQuery *      colliderCylinderQueries;      // 0x30
	ColliderBoxQuery *           colliderBoxQueries;           // 0x34
	UINT                         stageResultCnt;               // 0x38
	UINT                         stageGrindPathResultCnt;      // 0x3C
	UINT                         objectResultCnt;              // 0x40
	UINT                         objectGrindPathResultCnt;     // 0x44
	StageCollisionQueryResult *  stageCollisionQueryResults;   // 0x48, 1500 of them
	GrindPath * *                grindPathQueryResults;        // 0x4C
	void *                       objectQueryResults;           // 0x50
	void *                       objectGrindPathQueryResults;  // 0x54
	UINT                         colliderResultCnt;            // 0x58
	void *                       colliderResults;              // 0x5C
	UINT                         stageTraceCnt;                // 0x60
	UINT                         grindPathTraceCnt;            // 0x64
	UINT                         objectTraceCnt;               // 0x68
	UINT                         objectGrindPathTraceCnt;      // 0x6C
	void *                       stageCollisionTraces;         // 0x70
	void *                       grindPathTraces;              // 0x74
	void *                       objectTraces;                 // 0x78
	void *                       objectGrindPathTraces;        // 0x7C
	UINT                         objectCounter;                // 0x80
	void *                       objectCollisionLists[256];    // 0x84
	void * *                     objectCollisionListEnds[256]; // 0x484
	void *                       objectCollisions;             // 0x884
	void * *                     objectCollisionsEnd;          // 0x888
	UINT                         objectGrindPathCnt;           // 0x88C
	void *                       objectGrindPathLists[256];    // 0x890
	void * *                     objectGrindPathListEnds[256]; // 0xC90
	void *                       objectGrindPaths;             // 0x1090
	void * *                     objectGrindPathsEnd;          // 0x1094
	MGLTRANSFORMVERTICES         transform;                    // 0x1098: output, input, strides
	D3DVECTOR4 *                 stageCollisionVertices;       // 0x10A8

	CSysColiManager();
	~CSysColiManager();
	void reset();
	void registerStageCollisions(CollisionsEntry * ent);
	void registerStageGrindPath(GrindPathEntry * ent);
	void registerObjectCollisions(ObjectCollisionEntry * ent);
	void addQuery(CollisionQuery * query, int objectId);
	void addColliderSphereQuery(ColliderSphereQuery * query);
	void addColliderCylinderQuery(ColliderCylinderQuery * query);
	void addColliderBoxQuery(ColliderBoxQuery * query);
	void RunQueries();
	BOOL AxisBoxesOverlap(AABB * boundsA, AABB * boundsB);
	BOOL SpheresTouch(float * sphereA, float * sphereB, float * depth);
	BOOL SphereTouchesCapsule(float * sphere, float * capsule, float * depth);
	BOOL SphereTouchesBox(float * sphere, D3DVECTOR * corners, float * depth);
	BOOL CapsulesTouch(float * capsuleA, float * capsuleB, float * depth);
	BOOL CapsuleTouchesBox(float * capsule, D3DVECTOR * corners, float * depth);
	BOOL BoxesTouch(D3DVECTOR * cornersA, D3DVECTOR * cornersB, float * depth);
	void CopyCollisionTree(CollisionTreeCopy * * cursor, CollisionTreeNode * src);
	int  CollisionTreeSize(CollisionTreeNode * node);
	void MoveObjectCollision(ObjectCollisionNode * collision, Motion * motion, float frame);
	void RemoveNode(ObjectCollisionNode * node);
	void AddPoint(UINT id, int a, D3DVECTOR * v, float b);
	ObjectGrindPathNode * FindGrindPathNode(UINT id);
	void AddHit(UINT id, int actId, int segment, float t, float radius, BOOL forward);
	void SegmentBounds(AABB * out, D3DVECTOR * a, D3DVECTOR * b);
	void SegmentBoundsGrown(AABB * out, D3DVECTOR * a, D3DVECTOR * b, float extent);
	void TriangleBounds(AABB * out, D3DVECTOR * a, D3DVECTOR * b, D3DVECTOR * c);
	void PointsBounds(AABB * outBounds, D3DVECTOR * points, UINT cnt);
	void makeAABB(AABB * outBounds, D3DVECTOR * inBounds, UINT count, float extent);
	void PathBounds(AABB * bounds, GrindPathNode * points, UINT count);
	void GrowSphere(D3DVECTOR4 * sphere, D3DVECTOR4 * other);
	void SphereColliderBounds(ColliderSphere * collider);
	void CylinderColliderBounds(ColliderCylinder * collider);
	void SphereOfCorners(D3DVECTOR4 * sphere, D3DVECTOR * corners);
	void BoxColliderBounds(ColliderBox * collider);
	float RaySphere(float * a, float * b, D3DVECTOR * dir, float radius);
	BOOL FindRails(CollisionQueryResults * candidates, D3DVECTOR * from, D3DVECTOR * to, float extent, GrindPathHits * hits, D3DVECTOR * dirA, D3DVECTOR * dirB, UINT mask, int objectId);
	BOOL TraceSegment(CollisionQueryResults * candidates, D3DVECTOR * from, D3DVECTOR * to, SegmentHits * hits, UINT mask, int objectId);
	int  NearestContact(SegmentHits * hits, void * * nearest);
	void setupSphereCollider(ColliderSphere * out, ColliderSphere * templ);
	void setupCylinderCollider(ColliderCylinder * out, ColliderCylinder * templ);
	ColliderSphere * createColliderSphere(ColliderSphere * templ);
	ColliderCylinder * createColliderCylinder(ColliderCylinder * templ);
	void freeCollider(void * collider);
	void RelocateTree(RelocNode * node, int offset);
	void AddIfNonZero(int * target, int delta);
	void CollectObjectTriangles(CollisionQuery * query, ObjectModelNode * node, UINT collisionId, UINT objectNumber);
	void SphereVsSphere(ColliderSphereQuery * a, ColliderSphereQuery * b);
	void SphereVsCapsule(ColliderSphereQuery * a, ColliderCylinderQuery * b);
	void SphereVsBox(ColliderSphereQuery * a, ColliderBoxQuery * b);
	void CylinderVsCylinder(ColliderCylinderQuery * a, ColliderCylinderQuery * b);
	void CylinderVsBox(ColliderCylinderQuery * a, ColliderBoxQuery * b);
	void BoxVsBox(ColliderBoxQuery * a, ColliderBoxQuery * b);
	void TransformModel(ObjectCollisionModel * model);
	void RemoveRail(UINT id);
	void SetRailActive(UINT id, BOOL active);
	void TransformRail(UINT id);
	BOOL TraceSweptSphere(CollisionQueryResults * candidates, D3DVECTOR * from, D3DVECTOR * to, float radius, SegmentHits * hits, UINT mask, D3DVECTOR * ref, int objectId);
	BOOL TraceSphere(CollisionQueryResults * candidates, D3DVECTOR * centre, float radius, SegmentHits * hits, UINT mask, int objectId);
	void QueryObjects();
	void TestQueryPairs();
	void PoseCollisionTree(ObjectModelNode * node);
	UINT MakeRail(ObjectGrindPathFile * file, int objectId);
	void calledDuringExec();
	void PoseObject(void * collision);
	ObjectCollisionNode * MakeObject(CollisionTreeNode * file, int objectId);
};

extern CSysColiManager g_collisionManager;

#endif
