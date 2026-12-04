/* JSRF Decompilation: JSRF/Event/EventPlayerTypes.hpp
Declarations for the CEventPlayer object (vtable 0x001C4BA8, id 0x1DDD,
0x0001DEF0-0x000239C9; it ends before ~CEventCamera of CEventCamera): the
teleporter manager's member list, CopSpawnView, the event's actors and the
event itself (EventPlayerTypes.cpp, one translation unit).

CEventPlayer plays an event: its data record (the event file, FileGet type 9)
holds the actors (entities) with their keyframes; the loader allocates what
each actor needs and the update steps them.
*/

#ifndef EVENTPLAYERTYPES_HPP
#define EVENTPLAYERTYPES_HPP

#include <string.h>
#include "Action.hpp"
#include "../Files/SaveData.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "../Files/Files.hpp"
#include "../Stage/PlaneRegionManager.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Menu/ScreenBars.hpp"
#include "../Player/Motion.hpp"

// The sound cues of an actor (0x24 bytes)
struct EventCues {
	UINT      count;
	UINT *    start;       // 0x04, frame the sound starts on
	UINT *    stop;        // 0x08, frame it stops on (0: never)
	UINT *    sound;       // 0x0C
	UINT *    volume;      // 0x10, second argument of playSound
	DWORD     unused_0x14;
	D3DVECTOR * position;  // 0x18
	int *     model;       // 0x1C, the cue is also set on the model
	int *     part;        // 0x20
};

// The effect cues of an actor (0x20 bytes)
struct EventEffects {
	UINT      count;
	UINT *    start;       // 0x04, frame the effect starts on
	UINT *    stop;        // 0x08, frame it stops on
	UINT *    kind;        // 0x0C, index in EventData::effectFiles
	UINT *    model;       // 0x10, the effect is also set on the model
	UINT *    part;        // 0x14
	D3DVECTOR * position;  // 0x18
	D3DVECTOR * direction; // 0x1C
};

// The record an actor of the event is made from (read by offset)
struct EventEntityRecord {
	DWORD    unused_0x00;
	UINT     kind;            // 0x04, index in the flag arrays of the event data
	DWORD    hasPlayerModel;
	BYTE     pad_0x0C[0x14 - 0x0C];
	UINT     pathCount;       // 0x14, the path segments
	int *    pathIds;         // 0x18, path (index in the event data's path tables) of each segment
	UINT *   pathStart;       // 0x1C, first frame of each segment
	UINT *   pathEnd;         // 0x20
	BYTE     pad_0x24[0x34 - 0x24];
	UINT     resourceCount;   // 0x34
	int *    resources;       // 0x38, indices in the event data's resource list
	UINT *   resourceStart;   // 0x3C, first frame of each resource
	UINT *   resourceEnd;     // 0x40
	int *    resourceLoop;    // 0x44, the resource animation loops
	UINT *   resourceLength;  // 0x48, last frame of the animation of each resource
	int *    resourceRandom;  // 0x4C, 1: the loader starts the animation of the resource on a random frame
	BYTE     pad_0x50[0x54 - 0x50];
	float *  resourceSpeed;   // 0x54, animation frames per event frame, doubled
	UINT     sceneCount;      // 0x58, the scene segments (the actor follows a scene animation)
	BYTE     pad_0x5C[0x60 - 0x5C];
	UINT *   sceneStart;      // 0x60, first frame of each segment
	UINT *   sceneEnd;        // 0x64
	int *    sceneFlags;      // 0x68, copied to CEventPlayer::sceneFlags (bit 1: use the animation position)
	UINT *   sceneFrame;      // 0x6C, frame of the animation at the start
	UINT *   sceneParent;     // 0x70, actor whose path gives the position (0: the fixed position)
	D3DVECTOR * scenePosition;  // 0x74
	D3DVECTOR * sceneAngle;     // 0x78, y: the turn of the actor
	float *  sceneSpeed;      // 0x7C
	UINT     followCount;     // 0x80, the follow segments (the actor follows another actor)
	UINT *   followStart;     // 0x84
	UINT *   followEnd;       // 0x88
	int *    followActor;     // 0x8C, the actor followed
	D3DVECTOR * followOffset; // 0x90
	UINT     turnCount;       // 0x94, keys of the turn of the actor around the vertical axis
	int *    turnValues;      // 0x98, in degrees
	UINT *   turnKeys;        // 0x9C, event frames
	int *    turnEased;       // 0xA0, 0: the value is held until the next key
	UINT     angleCount;      // 0xA4, keys of the roll of the actor (of the camera, for the first actor)
	int *    angleValues;     // 0xA8, in degrees
	UINT *   angleKeys;       // 0xAC, event frames
	int *    angleEased;      // 0xB0, 0: the value is held until the next key
	UINT     fovCount;        // 0xB4, keys of the field of view
	int *    fovValues;       // 0xB8, in degrees
	UINT *   fovKeys;         // 0xBC
	int *    fovEased;        // 0xC0
	union {
		// Layout: stand-in (the first member of the cue block named a second time through a union)
		UINT            cueCount;   // count of the sound cues (and of the entries of EventEntity::soundHandles)
		EventCues   cues;       // 0xC4
	};
	UINT     lookCount;       // 0xE8, changes of the look values of the actor
	UINT *   lookFrame;       // 0xEC
	UINT *   lookSlot;        // 0xF0, index in EventEntity::look
	int *    lookValue;       // 0xF4
	union {
		// Layout: stand-in (the first member of the effect block named a second time through a union)
		UINT            effectCueCount;   // count of the entries of EventEntity::effectHandles
		EventEffects effects;   // 0xF8
	};
	DWORD    unused_0x118;
	UINT     voiceCount;      // 0x11C, voice lines of the player model
	UINT *   voiceStart;      // 0x120, event frame each starts on
	UINT *   voiceStop;       // 0x124, event frame each stops on
	int *    voiceAnimation;  // 0x128, player animation each starts
};

// Three look values of an actor (copied as a block)
struct EventLook {
	int value[3];
};

// An actor of the event (0xA8 bytes)
struct EventEntity {
	DWORD                   unused_0x00;
	DWORD                   slot_MAYBE;    // -1 when made
	EventEntityRecord * record;      // 0x08
	struct CPlayerHolder *   player;    // the player of the actor (its look)
	D3DVECTOR               direction;   // 0x10
	D3DVECTOR               position;    // 0x1C
	D3DVECTOR               prevPosition; // 0x28, the position of the last frame
	DWORD                   pathValue;    // value of the path point (SampleActor)
	int                     pathId;    // index in EventData::pathTilts
	int                     turn;
	int                     roll;
	int                     pitch;
	int                     heading;
	// Layout: stand-in (the effect and sound handle arrays typed void *, allocated as floats and read through int casts)
	void *                  effectHandles;    // allocated by the loader
	void *                  soundHandles;    // allocated by the loader
	int                     resource;    // index of the resource, -1 none
	int                     secondResource;    // index of the second resource, -1 none
	float                   resourceFrame;
	float                   secondResourceFrame;    // frame of the second resource
	float                   effectFrame;    // a random value up to 15, set when made
	UINT                    mover;       // 0x68, index in g_loadMovers and g_updateMovers
	float                   blend;       // 0x6C, weight of the second of two resources that play together
	void *                  blendedPose;    // made by NewAnimation from the first resource
	struct CClothGrid_MAYBE * firstGrid;   // made by MakeOwnedParts
	struct CClothGrid_MAYBE * secondGrid;
	int                     blinkFrames;    // a countdown
	int                     drawPhase;    // 8 when made
	int                     modelState;    // -1 when made
	int                     stateFrames;    // a countdown of StepModelState
	DWORD                   characterId;    // file id of the actor (-1 none)
	EventLook           look;        // 0x90, the look values of the player (eyes, mouth, head)
	int                     voiceHold_MAYBE;    // -1 when made
	int                     voiceLine;    // -1 when made
	float                   speed;    // distance of the actor to its last position (StepPlayerActor)

	// 0x0001E4D0, made with operator new(0xA8) for each record of the event
	EventEntity(EventEntityRecord * record);
};

// A key of a curve (12 bytes): the parameter and the value it maps to
struct EaseKey {
	float x;
	float y;
	float unused_0x08;
};

// What an event resource points at: the first field is an object whose
// field 0x44 the loader sets
// Layout: stand-in (a padded view of the part objects, cast to Progress wherever Progress's own calls are wanted)
struct EventResourceObject {
	virtual void UnusedSlot0() = 0;
	virtual void UnusedSlot1() = 0;
	virtual void UnusedSlot2() = 0;
	virtual void UnusedSlot3() = 0;
	virtual void UnusedSlot4() = 0;
	virtual void SetAnimation(Motion * animation, float frame) = 0;   // slot 5 (0x14); NULL, 0 clears it
	virtual void Attach(EventResourceObject * owner) = 0;      // slot 6 (0x18)
	BYTE  pad_0x04[0x24 - 0x04];
	DWORD flags;       // 0x24, bit 0x10 set for the parts that are not drawn
	BYTE  pad_0x28[0x34 - 0x28];
	float alpha;
	BYTE  pad_0x38[0x44 - 0x38];
	DWORD textureKey;
	BYTE  pad_0x48[0x58 - 0x48];
	float alphaOverride;
	float regionLight;
	BYTE  pad_0x60[0x74 - 0x60];
	float shaderValues[4];   // 0x74
	DWORD shaderFlags_MAYBE;
};
// The parts an event kind loads (an array of EventData::partCount entries)
struct EventResource {
	EventResourceObject * object[1];
};

// What FileGet(eFILETYPE_EVENT, id, 0, 0) returns (read by offset): by kind,
// whether the kind is made from the first enemy file, and its index there
struct EventFile {
	BYTE  pad_0x00[0x50];
	int * fromEnemy;     // 0x50, by kind: 1 when the part is taken from FileGet(eFILETYPE_ENEMY, 0, 0, 0)
	BYTE  pad_0x54[4];
	int * enemyIndex;    // 0x58
};

// The files of FileGet(eFILETYPE_ENEMY and others, id, 0, 0) that give parts
// of a kind: a list of objects and its length
struct EventPartFile {
	EventResourceObject ** list;
	UINT                       count;
};

// FileGet(eFILETYPE_ENEMY, 0, 0, 0) (read by offset): the list of the objects
// that kinds taken from it use
struct EventEnemyFile {
	struct EventResourceObject ** objects;   // 0x00
	BYTE  pad_0x04[0x18 - 0x04];
	void ** list;        // 0x18
};

// g_partSources, by kind of update: where the parts of the kind come from (0x10 bytes)
struct EventPartSource {
	eFILETYPE type;
	int       count;     // how many parts
	UINT      id;
	int       shownPart;  // the part (-1 none) whose draw flag stays
};
extern EventPartSource g_partSources[];

// An effect file of the event (8 bytes)
struct EventEffectFile {
	int file;
	int unused_0x04;
};

// The sounds the event waits for (12 bytes)
struct EventSounds {
	UINT  count;
	int * frames;     // 0x04, the event frame each sound is started on
	int * list;       // 0x08
};

// The screen fades of the event (0x14 bytes)
struct EventFades {
	UINT   count;
	int *  frames;      // 0x04, the event frame each fade starts on
	UINT * durations;   // 0x08, in frames
	int *  toBlack;     // 0x0C, 0 fades out from opaque, else in
	int *  white;       // 0x10, the fade colour is white, else black
};

// The data of an event (the event file; read by offset, not complete)
struct EventData {
	DWORD   eventId;
	int     frameCount;       // 0x04, the update stops after this many frames
	UINT    language;         // 0x08, index in the arrays at 0xE8 and 0x138
	int     useFrom;         // passed to CEventCamera::SetUseFrom
	DWORD   unused_0x10;
	int     keepOtherUseFrom_MAYBE;
	UINT    entityCount;      // 0x18
	EventEntityRecord * records;   // 0x1C, entityCount records
	BYTE    pad_0x20[0x24 - 0x20];
	int *   pathPointCount;   // 0x24, by path: the number of points
	int *   pathEased;        // 0x28, by path: the parameter goes through a curve
	int *   pathTilts;         // 0x2C, by path: nonzero when an actor on it pitches with its direction

	D3DVECTOR ** pathPoints;  // 0x30, by path: the points
	DWORD ** pathValues;      // 0x34, by path: a value for each point
	EaseKey ** curves;    // 0x38, the curves (100 keys each)
	BYTE    pad_0x3C[0x44 - 0x3C];
	UINT    resourceFileCount; // 0x44, the resources LoadActorFile fetches
	BYTE    pad_0x48[0x60 - 0x48];
	void ** resources;        // 0x60
	UINT    hasResources;     // 0x64
	int *   moverFlags;       // 0x68, by entity record kind: loader movers
	int *   hidesOtherParts;         // 0x6C, by kind
	int *   drawMode_MAYBE;         // 0x70, by kind
	UINT *  textureKeyKind;   // 0x74, by resource: the texture key SetDrawStates gives its parts (0 and 1 by kind, 2 a fixed key)
	int *   shaderMode_MAYBE;         // 0x78, by kind
	int *   playerSlot;         // 0x7C, by kind: a player slot (negative none)
	int *   hasExtraPart;         // 0x80, by kind
	BYTE    pad_0x84[0x88 - 0x84];
	UINT *  updateFlags;      // 0x88, by entity record kind: update movers (1: a resource)
	int *   characterIds;         // 0x8C, by kind: a file id
	BYTE    pad_0x90[0x94 - 0x90];
	char ** names;            // 0x94, by resource: the file name
	int *   partCount;        // 0x98, by kind: the number of parts
	EventResource ** parts;   // 0x9C, by resource
	// Layout: stand-in (pointers to part objects held as ints)
	int *   extraParts;         // 0xA0, by kind
	BYTE    pad_0xA4[0xBC - 0xA4];
	int *   firstLookModels;         // 0xBC, by look: values of the first slot, from 4 on
	int *   secondLookModels;         // 0xC0, second slot
	int *   thirdLookModels;         // 0xC4, third slot
	BYTE    pad_0xC8[0xD0 - 0xC8];
	void ** sceneAnimations;         // 0xD0, by resource: the animation file
	BYTE    pad_0xD4[0xE8 - 0xD4];
	UINT    lineCounts[5];      // by language: the number of lines of the subtitles
	int *   textIds[5];      // the text ids of the lines (StepSubtitles reads the first of the five)
	int *   lineStyles[5];     // by language: style of each line (index in g_subtitleBoxes)
	int *   secondBoxFlags[5];     // by language: flag of each line
	int *   lineWaits[5];     // by language: frames to wait after each line, the first int is the count of the pages
	int **  pageFrames[5];     // by language: frames of each page of each line
	int *   pad_0x160[5];
	DWORD   charDelay;
	int     showBars;
	BYTE    pad_0x17C[0x184 - 0x17C];
	char ** texts;        // 0x184, the text of each line
	EventFades fades;     // 0x188
	EventSounds soundList;  // 0x19C
	BYTE    pad_0x1A8[4];
	struct EventEffectFile * effectFiles;   // 0x1AC
};

// The camera of an event (id 0x1DDD, vtable 0x001C4BA8, 0x108 bytes)
struct CEventPlayer : CActBase {
	DWORD            flags_MAYBE;
	float            matrix[16];   // 0x48, stored by the draw
	int              state;        // 0x88, 0 loading, 1 waiting for the sound, 2 playing
	UINT             eventId;      // 0x8C
	UINT             index;        // 0x90, row of eventId in g_eventMappings
	int              frame;        // 0x94, the frame of the event
	int              frameHold;
	BYTE             pad_0x9C[0xB0 - 0x9C];
	int              textBox;      // 0xB0, window of the subtitle box (g_subtitleBoxes, 5 for the second box)
	int              page;         // 0xB4, page of the line showing
	BOOL             audioPaused_MAYBE;     // toggled by UpdateSoundList
	
	float *          depths;       // 0xBC, depth of each visible actor
	int *            order;        // 0xC0, the actors by depth
	int              visibleCount; // 0xC4
	int              regionHandle;     // handle of the camera region (CStageRegions::FindRegion)
	float            file14Frames[4]; // 0xCC, frames of the four animations of enemy file 0x14 (DrawOwnedParts)
	EventData *  data;         // 0xDC
	EventEntity ** entities;   // 0xE0
	DWORD            sceneValues[5];  // set by SampleScene from the scene animation
	DWORD            sceneFlags;     // flags of the scene segment
	int              pageCountdown; // 0xFC, frames left on the page showing
	int              lineWait;     // 0x100, frames to wait before the next line
	int              line;         // 0x104, index of the line showing (-1 before the first)

	CEventPlayer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int eventId);   // 0x0001E540
	virtual ~CEventPlayer();                                                          // 0x00022990, scalar deleting destructor 0x00023380

	void PatchActors();
	float MapThroughCurve(int curve, float t);
	int   FindSegment(int entity, UINT frame, int useScene, UINT * kind);
	int   FindResources(int entity, UINT frame, int * out);
	int   ResourceFrames(int entity, int frame, int * indices, float * frames);
	void  SampleScene(int entity, int index, int frame, D3DVECTOR * out);
	void  SamplePath(int entity, int segment, int frame, D3DVECTOR * position, D3DVECTOR * direction, DWORD * value);
	int   SampleActor(int entity, UINT frame, D3DVECTOR * position, int * pathId, D3DVECTOR * direction, DWORD * value, int useScene);
	int   ActorHeading(int entity);
	void endEvent_MAYBE();                       // 0x0001E8C0
	void LoadActorFile(UINT kind);
	void LoadActorParts(UINT kind);
	void UseFixedTextureKey(UINT entity);
	void MakeOwnedParts(UINT entity);
	void RandomCountdown(UINT entity);
	void AdvanceActorAnimation(UINT entity);
	void AdvanceFile11Animation(UINT entity);
	void AdvanceFile10Animation(UINT entity);
	void DrawOwnedParts(UINT entity);
	void AdvanceFile2Animation(UINT entity);
	void DrawFacingObject();
	void DrawPlayerParts(int entity, int state, Motion * animation, float unused);
	void DrawWithFacingObject(int entity, int state, Motion * animation, float unused);
	void DrawMover10(int entity, int state, Motion * animation, float unused);
	void DrawMover5(int entity, int state, Motion * animation, float frame);
	void DrawMover6(int entity, int state, Motion * animation, float frame);
	void DrawMover3(int entity, int state, Motion * animation, float frame);
	void DrawMover13(int entity, int state, Motion * animation, float frame);
	void SetSecondPartAnimation(int entity, int state, Motion * animation, float frame);
	void DrawMover14(int entity, int state, Motion * animation, float frame);
	void DrawMover18(int entity, int state, Motion * animation, float frame);
	void SetFirstPartAnimation(int entity, int state, Motion * animation, float frame);
	void DrawMover19(int entity, int state, Motion * animation, float frame);
	void DrawMover20(int entity, int state, Motion * animation, float frame);
	void DrawMover24(int entity, int state, Motion * animation, float frame);
	void DrawMover23(int entity, int state, Motion * animation, float frame);
	void DrawMover25(int entity, int state, Motion * animation, float frame);
	void DrawMover26(int entity, int state, Motion * animation, float frame);
	void DrawWithFacingObjectAtFrame(int entity, int state, Motion * animation, float frame);
	void DrawMover9(int entity, int state, Motion * animation, float frame);
	void SetKindAnimation(int entity, int state, Motion * animation, float frame);
	void DrawActor(int entity, int phase);
	void DrawActorInOrder(int index, unsigned phase);
	void PlaceEventCamera();
	int  StepSubtitles();
	void RunSoundCues(UINT entity);
	void UpdateSoundList();
	void UpdateLooks(UINT entity);
	void StartScreenFades();
	void RunEffectCues(UINT entity);
	void StepModelState(UINT entityIndex);
	void StepPlayerActor(UINT entity);
	void SetDrawStates();
	void SortDepths(int mode, int first, int last);
	void StepActors();
	void LoadEventData(void * unused);

	void SortActors();                         // 0x000231E0
	void LoadEvent();                         // 0x000233A0

	virtual void Exec0Event();                   // 0x00023790
	virtual void DrawListEvent(unsigned phase);  // 0x000232A0
	void Nop1Arg(UINT entity) { }   // what the mover tables hold for a mover with nothing to do
};

// Method pointers by actor mover: the loader calls g_loadMovers, the update g_updateMovers
extern void (CEventPlayer::*g_loadMovers[])(UINT entity);
extern void (CEventPlayer::*g_updateMovers[])(UINT entity);
extern void (CEventPlayer::*g_drawMovers[])(int entity, int phase, Motion * animation, float frame);

// The table of the events
#include "EventMapping.hpp"

// Calls on other objects and globals
void StopVoiceLines();
void ResumeVoiceStream(BOOL index);
void RestartVoiceStream(BOOL slot, int id);
UINT GetVoiceLineState(int which);
void FadeStream(int slot, UINT mode, float target, UINT frames);
Motion * NewAnimation(Motion * anim, UINT frames);
int  GetWindowState(int kind);
void __cdecl SetBarsTarget(int target);
void __cdecl SetBarsFrames(float frames);

// 0x1EBAD0 and 0x1EBAE0: the full screen, in .data
extern D3DRECT g_fullScreenViewport;
extern D3DRECT g_fullScreenRect_MAYBE;

#include "../../MUSASHI/CollisionPlane.hpp"
struct ProgressMesh;
struct Motion;
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend);
void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);

// A teleporter of g_TeleporterManager (0x8C bytes): two planes and the run
// behind them; the members that cross a plane take the run
struct Teleporter {
	TrianglePlane     a;            // 0x00
	TrianglePlane     b;            // 0x30
	D3DVECTOR         start;        // 0x60
	D3DVECTOR         end;          // 0x6C
	D3DVECTOR         cameraPosition; // 0x78
	Teleporter * * prevNext;    // 0x84
	Teleporter *  next;         // 0x88
};
#include "../Actor/TeleporterMember.hpp"
// CSysTeleporterManager (CSysTeleporterManager.hpp) with its fields spelled out
// Layout: stand-in (a second declaration of CSysTeleporterManager with typed fields, cast over this in every method while the class declares them void)
struct TeleporterManagerData {
	void *                   vtable;
	Teleporter *         teleporters;     // 0x04
	Teleporter * *       teleportersTail; // 0x08
	TeleporterMember *   members;         // 0x0C
	TeleporterMember * * membersTail;     // 0x10
};

// The owned part of an actor
#include "../Effect/CClothGrid_MAYBE.hpp"

#include "../Mission/Progress.hpp"

// The player of an actor
#include "../Player/CPlayerHolder.hpp"

// Look indices of the player to the values its model takes (4 each), in .data
extern int g_eyeParts[4];
extern int g_mouthParts_MAYBE[4];
extern int g_headParts_MAYBE[4];

BOOL StopSound(int handle);
// Style of a subtitle line to the text box it uses (.rdata)
extern const int g_subtitleBoxes[];
// The subtitle texts by language (0x2D each), in .data
extern char * g_talkSpeakerNames[6][45];
void TurnPage(int kind);
void setShowText(int kind, int iconCharacter, UINT charDelay, char * str, int canSkip);
int __cdecl MakeQuadSystemKind84FromAction(struct ParticleParams * settings, D3DVECTOR * position, D3DVECTOR * normal);
void __cdecl StopEffectEmission(int handle);
void __cdecl SetEffectDirection(int handle, D3DVECTOR * direction);
void __cdecl SetEffectNormal(int handle, D3DVECTOR * direction);
BOOL SetSoundPosition3D(int handle, D3DVECTOR * position);

// Two points of the stage, read as three floats
extern float g_sphereOffsetMesh2_MAYBE[3];
extern float g_sphereOffsetMesh1_MAYBE[9];
extern float g_file14Position_MAYBE[3];
#include "../Input/DirectionSource.hpp"

// Mission data of a cop spawn (read by offset)
struct CopSpawnData {
	D3DVECTOR cameraPos1;   // 0x00
	DWORD     unused_0x0C;
	D3DVECTOR cameraPos2;   // 0x10
	DWORD     unused_0x1C;
	D3DVECTOR position;     // 0x20
};

// The camera view shown when cops spawn (id 0x1DDF, vtable 0x001C45C8, 0xD8
// bytes): the same camera as CGraffitiSoulSpawnView (GraffitiSoulViews), whose
// methods the linker folded with this class's.
struct CopSpawnView : CDrawBase {
	D3DVECTOR position;     // 0x98, the camera target
	D3DVECTOR cameraPos1;   // 0xA4
	D3DVECTOR cameraPos2;   // 0xB0
	int       rollStart;    // 0xBC, 0x9BE, the roll the camera starts with
	int       rollEnd;      // 0xC0, -0xC83, the roll it ends with
	int       fieldOfView;  // 0xC4, 0x471C, the projection angle
	float     progress;     // 0xC8, 0..1 of the camera move
	float     progressStep; // 0xCC, per frame (1/90)
	unsigned  stage;        // 0xD0, 0 moving, 1 holding
	unsigned  framesLeft;   // 0xD4, in the stage (90, then 30)

	CopSpawnView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CopSpawnData * mssnData);
	virtual ~CopSpawnView();

	// Folded into 0x00042890 of GraffitiSoulViews (same body, other class)
	void PlaceCamera();

	virtual void Exec0FreezeCam();   // inline, folded into 0x00042880 (GraffitiSoulViews)
	virtual void Exec1FreezeCam();   // 0x0001E3C0
	virtual void DrawListFreezeCam(unsigned phase);   // 0x0001E1A0
};

int createCopSpawnView(CActBase * mssn, CopSpawnData * mssnData);   // 0x0001E460

int AngleDiff(int a, int b);   // GraffitiSoulViews.hpp
void __cdecl EndEffect(int handle);
void EndWindow(int kind);
float __cdecl FSqrt(float x);
int __cdecl ACos(float x);
float __cdecl sub_scale_add(float x, float y, float z);
extern int g_texIndex;
void operator_delete_wrapper(void * ptr);
void pauseMusicVoiceStreams(BOOL paused);
void PauseThirdADXTrack(int paused);
int TextureKeyForKind(int kind);   // FileManager.hpp

UINT findInEventMappingArray(UINT targetId);   // 0x0002ABC0

#endif
