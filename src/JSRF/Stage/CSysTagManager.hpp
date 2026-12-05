/* JSRF Decompilation: JSRF/Stage/CSysTagManager.hpp
Classes of the object at 0x0003E690: CSysTagManager, which keeps every graffiti tag of the stage in hash
chains and lists, and the actions that spawn and draw the tags: TagList (one
per mission tag list) and Tag (one per tag).

Fields are named after analysis/names/datatypes.tsv where it has a name; the
others by offset.
*/

#ifndef CSYSTAGMANAGER_HPP
#define CSYSTAGMANAGER_HPP

#include "../Event/Action.hpp"

// A point looked up against the tags by CSysTagManager::calledDuringExec
// (0x1C bytes); queued with AddTagQuery
struct TagQuery {
	D3DVECTOR      position; // 0x00
	DWORD          tagID;    // 0x0C, set to the tag that contains the point
	DWORD          found;    // 0x10, set when the point is inside a tag's second volume
	DWORD          ownerActID; // compared with CSysTagManagerChild::ownerActID
	TagQuery * next;     // 0x18
};

#include "../Files/SaveData.hpp"
#include "../Player/CPlayer.hpp" // Progress
#include <xtl.h>
#include "CSysBoxRegionManager.hpp"
#include "CSysChallengeRegionManager.hpp"
#include "CSysRouteSectionManager.hpp"
#include "../Effect/CEffectManager.hpp"
#include "../Core/CBatchBuffer.hpp"

// Declared again here (RacePathManager.hpp has them too) so that units whose
// headers define CDrawFactory differently can include this header.
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
extern BOOL g_lighting;

// A bounding volume (0x90 bytes) of a tag or of one of its marks. TransformVolume
// copies it through the current matrix; someVecsDirectionCheck tests a point
// against it.
struct TagVolume {
	// Six planes: CPlayer::CPlayer builds a box as the two corners, each
	// three times, with the normals -x, -y, -z, +x, +y, +z (PlayerHelpers)
	D3DVECTOR points[6];  // 0x00
	D3DVECTOR normals[6]; // 0x48
};

// The five points and the normal of a tag (0x50 bytes)
struct TagPointBlock {
	D3DVECTOR points[5]; // 0x00
	D3DVECTOR normal;    // 0x3C
	BYTE      pad_0x48[8];
};

// One mark of a tag as stored in the mission file (0xA8 bytes)
struct TagMarkSource {
	TagVolume volume;
	D3DVECTOR     position;     // transformed into TagMark::position
	D3DVECTOR     cameraPosition; // transformed into TagMark::cameraPosition
};

// One mark of a tag as kept by CSysTagManager (0xB8 bytes)
struct TagMark {
	TagVolume volume;   // transformed copy of the source volume
	float         paintFade; // 0 or 1.5 while drawing
	D3DVECTOR     position;
	D3DVECTOR     cameraPosition;
	DWORD         paintState1_MAYBE; // 0 when made
	DWORD         paintState2_MAYBE; // 0 when made
	DWORD         paintState3_MAYBE; // 0 when made
};

// Tag record of the mission file (0xB8 bytes). The offsets are relocated by RelocateTagRecord.
struct TagData {
	TagVolume volume;       // 0x00
	D3DVECTOR     position;     // 0x90
	OffCnt        marks;        // 0x9C, TagMarkSource
	eTAGTYPE      type;         // 0xA4
	UINT          idInMssnDat;  // 0xA8, index into the mission data file (FileGet type 0x1D)
	OffPtr        pointsAndNormal;     // 0x50 bytes: five vertices and a normal
	OffPtr        secondVolume;     // 0x90 bytes: a volume
	OffPtr        matrix;     // 0x40 bytes: a matrix
};

// A tag as CSysTagManager keeps it (0x1D0 bytes). It is allocated with room after it for the
// marks (a copy of the mission file's, then the runtime marks) and for copies of
// the three optional blocks of the TagData.
struct CSysTagManagerChild {
	TagData *                data;                   // 0x00, &bin
	TagVolume            volume;                 // 0x04, data->volume transformed by TransformTag
	TagMark *            marks;                  // 0x94, GMarkCnt marks
	UINT                     GMarkCnt;               // 0x98
	UINT                     id;                     // 0x9C, CSysTagManager::nextTagID << 4
	BOOL                     active;               // set by SetTagActive
	DWORD                    frontTagState;          // 0xA4, 3 bits per mark
	DWORD                    backTagState;           // 0xA8
	DWORD                    backTagState2_MAYBE;    // 0xAC
	DWORD                    tagValue_MAYBE;          // set from the spray timer, copy of backTagState at the start
	DWORD                    rivalOwners;           // -1 when made, 3 bits per mark: the team owning it
	int                      stageID;                // 0xB8
	UINT                     tagIndex;               // 0xBC
	eTAGTYPE                 type;                    // bin.type
	BOOL                     excludeFromTagProgress; // 0xC4
	float                    stamina;                // frames of paint left (gStamina * 60), the spray takes one a frame
	float                    maxStamina;             // frames of paint when made
	DWORD                    kind_MAYBE;             // the kind the caller gave (0 to 2)
	D3DVECTOR                position;               // set by SetTagPosition
	DWORD                    team;                   // the team of the maker (-1 none)
	DWORD                    matrixEffect_MAYBE;     // 1 for tags of model type 5: an effect at the matrix while inactive
	DWORD                    ownerActID;             // the action that made the tag
	UINT                     somePlayerIndex;        // 0xEC
	UINT                     graffitiWarsOwner;      // 0xF0
	TagPointBlock *          transformedPoints;         // transformed copy of bin.pointsAndNormal
	TagVolume *          secondVolume;             // transformed copy of bin.secondVolume
	float *                  transformedMatrix;        // transformed copy of bin.matrix
	CSysTagManagerChild * *  prevByID;               // 0x100, hash chain of CSysTagManager::byID
	CSysTagManagerChild *    nextByID;               // 0x104
	CSysTagManagerChild * *  prevNext;                // links in CSysTagManager::tagRoot
	CSysTagManagerChild *    next;                   // 0x10C
	CSysTagManagerChild * *  secondTagPrevNext_MAYBE;    // links in CSysTagManager::secondTagRoot_MAYBE
	CSysTagManagerChild *    secondTagNext_MAYBE;
	TagData                  bin;                    // 0x118, copy of the mission file's record
};

// The tag manager, global g_lpTagManager (0x002314B0, 0x820 bytes)
struct CSysTagManager {
	UINT                     nextTagID;            // 0x04, starts at 1
	CSysTagManagerChild *    byID[256];            // 0x08, chain heads by id & 0xFF
	CSysTagManagerChild * *  byIDTail[256];        // 0x408, where the next link is stored
	CSysTagManagerChild *    tagRoot;              // 0x808, every tag
	CSysTagManagerChild * *  tagPtr;               // 0x80C
	CSysTagManagerChild *    secondTagRoot_MAYBE;     // 0x810
	CSysTagManagerChild * *  secondTagPtr_MAYBE;      // 0x814
	TagQuery *           queryRoot;     // 0x818
	TagQuery * *         queryPtr;      // 0x81C

	CSysTagManager();
	virtual ~CSysTagManager();

	// The chain search of FindTag, defined by the one other object that has
	// it (CStageCarObject); every other object calls FindTag.
	CSysTagManagerChild * find(UINT id);

	void AddTagQuery(TagQuery * query);
	CSysTagManagerChild * FindTag(UINT id);
	CSysTagManagerChild * getTagList();
	int  getTotalTagCount();
	UINT getFinishedTagCount(BOOL bBackLayer);
	UINT countTagsByPlayer(UINT playerIndex, UINT flag_MAYBE);
	int  getGraffitiWarsScore(UINT player);
	BOOL allTagsFinished(BOOL bBackLayer);
	void updateSaveDataTagState();
	void resetSomeList();
	void calledDuringExec();
	void TransformTag(CSysTagManagerChild * tag);
	UINT registerTag_MAYBE(TagData * binData, UINT stageId, UINT tagID_MAYBE, BOOL excludeFromTagProgress, float gStamina, DWORD kind, DWORD ownerActID, DWORD team);
	void RemoveTag(UINT id);
	void RefreshTag(UINT id);
	void SetTagActive(UINT id, BOOL active);
	BOOL IsTagActive(UINT id);
	void SetTagPosition(UINT id, D3DVECTOR * position);
};
extern CSysTagManager g_lpTagManager;

// Record of the mission data file (FileGet type 0x1D, kind 0) that a Tag reads:
// the model type 0..5 and a matrix. Kind 1 is a draw record, BatchDrawRecord
// (CBatchBuffer).
struct TagMssnDat1 {
	DWORD pad_0x00[2];
	UINT  type;       // 0x08, index of the model in Tag::miscFiles
	DWORD unused_0x0C;
	float matrix[16]; // 0x10
};
struct BatchDrawRecord;

// The action with ID 0xEB (vtable 0x001CD9E0, 0xB0 bytes, CStageObjectManager): the manager
// that makes the stage objects of the mission. Its 20 slots hold the actions it made.
struct StageObjectSpawn;
struct CStageObjectManager : CActBase {
	eACTID children[20];  // 0x44, 0 for a free slot
	DWORD  lastSpawnID_MAYBE;
	DWORD  unused_0x98;
	DWORD  unused_0x9C;
	UINT   spawnCount;     // counts the calls of SpawnFromRecord
	BOOL   ready_MAYBE;     // 1 from the constructor on
	DWORD  spawnTotal_MAYBE;
	DWORD  carSets_MAYBE;

	CStageObjectManager(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, BOOL debugMode_MAYBE);
	~CStageObjectManager();
	eACTID SpawnFromRecord(StageObjectSpawn * record, UINT stageID, UINT unused, int unused2);
	void   ForgetAction(eACTID ActID);
	// Deletes the cars of the CCarGroup with this action ID, unless it has no track
	void   DeleteCarGroupCars(eACTID ActID);
	// Makes a car for the CCarGroup with this action ID (CCarGroup::AddCar); 0 without one
	int    AddCarToGroup(eACTID ActID, UINT flags, UINT id, float startDistance, float speed);
	// Makes an CCarGroup (CStageObjectManager) in the first free slot; returns its action ID or 0
	int    AddCarSet(UINT id, int makeCars);
	// Makes one object per spawn record (CStageObjectManager); this is the parent of the objects
	eACTID MakeSpawnAction(StageObjectSpawn * spawns, UINT count);
	void   ClearChildren();   // inline (CStageObjectManager)
};

// Per-camera state of a Tag (0x3C bytes): the fade and distance of the tag for
// the draw tree of one camera, and the fade of each mark
struct TagView {
	BOOL   active;      // 0x00
	eACTID actID;       // 0x04, CActMan::m_CurrentDrawActID
	DWORD  drawState_MAYBE;    // compared with the state of each mark (CActMan::m_CurrentDrawSomeActID)
	float  fade;        // 0x0C
	float  distance;    // 0x10, from the camera
	float  marks[10];   // 0x14, 1.0 while the mark is not finished
};

// Spawned for one tag of the mission file (vtable
// 0x001CA558, 0x190 bytes). The array miscFiles holds the six misc file
// members: the model of the mission data type indexes it.
struct Tag : CActBase {
	UINT              mssnID;       // 0x44
	UINT              stageID;      // 0x48
	int               statePlayer;  // 0x4C
	int               stateRival;   // 0x50
	TagData *         binData;      // 0x54
	UINT              managerTagId; // id in CSysTagManager (registerTag_MAYBE)
	UINT              tagID_MAYBE;  // 0x5C
	UINT              mode;     // mode 0..2, set by setFieldForAllTags
	Progress *  miscFiles[6];  // FileGet(eFILETYPE_MISC, 0, 1, 6..10 and 8)
	void *            miscFile7;    // 0x7C, FileGet(eFILETYPE_MISC, 0, 4, 4)
	float             miscFile7Frame;// animation frame of miscFile7
	BatchTexture      texture;      // 0x84, the draw record's texture; key: FileGet(eFILETYPE_MISC, 0, 0, 0x101, 0x100 or 1)
	TagMssnDat1 *     mssnDatData1; // 0x8C, FileGet(0x1D, mssnID, 0, idInMssnDat)
	BatchDrawRecord *   mssnDatData2; // 0x90, FileGet(0x1D, mssnID, 1, idInMssnDat)
	TagView       views[4];     // 0x94
	UINT              viewCount;    // 0x184
	int               regionHandle;  // handle from CStageRegions::FindRegion
	int               effectHandle;  // handle returned by CreateEffect, -1 for none

	Tag(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, UINT mssnID, UINT stageID, UINT tagID_MAYBE, TagData * binData);
	virtual ~Tag();

	virtual void Exec0Default();                        // 0x0003FEC0
	virtual void DrawListDefault(unsigned phase);       // 0x000402C0
	virtual void DrawListEvent(unsigned phase);         // 0x00040300
	virtual void DrawListFreezeCam(unsigned phase)      { DrawListDefault(phase); }
	virtual void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void RegisterView();
	void UpdateViews();
	void DrawPaint(UINT phase);
};

// Entry of a mission's tag list in the mission file
struct MssnBinTag {
	UINT kind;        // 0 a Tag, 1 and 2 an action of eACTID 0xEB
	UINT tagID_MAYBE;
	UINT tagData;     // a TagData * for kind 0
};

// One tag of a mission's tag list (8 bytes): where
// the entry came from and the action that was spawned for it
struct TagMeta {
	DWORD  kind;  // 0 a Tag, 1 and 2 an action of eACTID 0xEB
	eACTID actID;
};

// The tag list (vtable 0x001CA510, 0x58 bytes)
struct TagList : CActBase {
	UINT      missionID;     // 0x44
	UINT      stageID;       // 0x48
	OffCnt *  mssnBinTagList; // 0x4C
	TagMeta * tags;          // 0x50
	UINT      len;           // 0x54

	TagList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, UINT mssnID, UINT stageID, OffCnt * mssnBinTagList);
	virtual ~TagList();

	void setFieldForAllTags(UINT val);
};

struct CMission;

void TransformVolume(D3DVECTOR * out, D3DVECTOR * in);
void setFieldForAllTagsInList(eACTID TagListActID, UINT Value);
void RelocateTagRecord(TagData * record);
eACTID allocateTag(CActBase * parent, UINT mssnID, UINT stageID, UINT tagID_MAYBE, TagData * binData);
eACTID spawnTags(CMission * mssn, UINT mssnID, UINT stageID, OffCnt * mssnBinTagList);

#endif
