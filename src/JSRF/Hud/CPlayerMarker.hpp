/* JSRF Decompilation: JSRF/Hud/CPlayerMarker.hpp
Declarations for the object at 0x000BE1B0 (the action with vtable 0x001CDB20,
CPlayerMarker, and the helper CMarkCamera that it makes): a placed stage
object (record kind 0xF of the stage object file) that bobs above
the players, can take part in the collision manager with up to six boxes and
shows a mark (an offscreen render, drawn by CMarkCamera) where the players
are. The constructor (0x000BEA80) is the last function of the object.
*/

#ifndef CPLAYERMARKER_HPP
#define CPLAYERMARKER_HPP

#include "../Stage/CMotionStageObjects.hpp" // ObjectCollisionNode, ObjectCollisionEntry, StageObjectPlacement
#include "../Actor/TrackCarGroup.hpp" // ColliderBox
#include "../Player/CPlayer.hpp" // ColliderSphereQuery, ColliderResult
#include "../Core/CBatchBuffer.hpp" // g_texIndexPerStage, g_lighting
#include "../Player/PlayerHelpers.hpp" // Sin
#include "../../MUSASHI/MMatrix.hpp"

extern BOOL g_alphaBlendEnabled;
extern int g_texIndex;
void __fastcall RotateCoord(int * angles, int unused);

// The object at CMusashi + 0x598: only the slot used here is named
// The shaders and the vertex buffer of CMusashi
#include "../../MUSASHI/CVertexShader.hpp"
#include "../../MUSASHI/CPixelShader.hpp"
#include "../../MUSASHI/CVertexBuffer.hpp"

// The mesh object of the model (model + 4), called COM style

// Record of the stage object file (FileGet type 6, kind 5, entry 0xF) that the
// placement selects (0x34 bytes)
struct PlayerMarkerRecord {
	DWORD unused_0x00;
	int   modelKey;       // 0x04, FileGet kind 2
	int   collisionKey;   // 0x08, FileGet kind 4, -1 for none
	UINT  kind;           // 0x0C, nonzero: the mark is made; 1: boxes follow the object
	int   boxCount;       // 0x10, boxes of kind 1
	int   boxKey;         // 0x14, key of the first box (FileGet kind 7)
	float tuning[5];    // copied to 0xCC
	DWORD unused_0x2C;
	DWORD unused_0x30;
};


// The vertex buffer object (this + 0x170): release and free by handle, and a draw slot

// The helper made by CPlayerMarker (vtable 0x001CDB60, 0x98 bytes, a CDrawBase):
// it renders the scene seen from the mark into a texture. It copies the
// position of its parent every frame.
struct CMarkCamera : CDrawBase {
	inline CMarkCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CMarkCamera();                        // 0x000BE8F0
	virtual void Exec1Default();                    // 0x000BE900
	virtual void DrawListDefault(unsigned phase); // 0x000BE930
};

// The action with vtable 0x001CDB20 (0x320 bytes)
struct CPlayerMarker : CActBase {
	StageObjectPlacement    placement;     // 0x44
	Progress *      model;         // 0x6C, FileGet kind 2
	UINT *                   modelTextureKeys;      // model + 0x60
	UINT                     stage1Key;      // texture key, from modelTextureKeys[1]
	UINT                     stage0Key;      // texture key, from modelTextureKeys[2]
	float                    textureTransform[5];
	float                    phase;      // phase, 0 to 1
	CBufferEntryList *     entryList;      // model + 4
	ProgressMesh *       mesh;      // model + 8
	StageObjectPlacement *  placementPtr;      // this + 0x44
	void *                   recordTable;      // FileGet kind 5 entry 0xF
	int                      regionHandle;      // handle from CStageRegions::FindRegion
	D3DVECTOR                position;      // 0xA8
	int                      angles[3];     // 0xB4
	float                    scale[3];      // 0xC0
	float                    bumpScaleX;
	float                    bumpScaleY;
	float                    phaseStep;      // how far the phase moves per frame
	float                    bobAmplitude;      // how far the object bobs
	float                    markHeight;
	DWORD                    textureKeys[3];
	int                      playerCount;      // players looked at so far
	D3DVECTOR                playerPositions[4]; // 0xF0
	float                    playerDistances[4]; // 0x120
	float                    matrix[16];    // 0x130
	CBufferEntryList *           markEntries;
	BufferEntry *        markEntry;
	CollisionTreeNode *                   collisionTree;     // collision file (FileGet kind 4)
	ObjectCollisionNode *  collisionObject;     // its collision object
	ObjectCollisionEntry collisionEntry;     // registered each frame with CSysColiManager
	// Layout: stand-in (a pointer to the box template held as a DWORD)
	DWORD                    boxPart;
	ColliderBoxQuery         boxQueries[6]; // 0x18C
	ColliderBox          boxes[6];      // 0x264
	int                      boxCount;     // boxes in use
	int                      boxTouched;     // set while something touches a box
	UINT                     playersFound;     // players found
	D3DVECTOR                markPosition;
	UINT                     markTexture;     // texture key made by CTextureSlots::CreateDepthBufferKey_MAYBE
	int                      hasMark;     // the record's flag for the mark
	D3DVECTOR                cameraAt;

	CPlayerMarker(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CPlayerMarker();                               // 0x000BE1B0
	virtual void Exec0Default();                           // 0x000BE280
	virtual void Exec1Default();                           // 0x000BE480
	virtual void DrawListDefault(unsigned phase);        // 0x000BE4E0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000B3DE0
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
};

#endif
