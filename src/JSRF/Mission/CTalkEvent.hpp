/* JSRF Decompilation: JSRF/Mission/CTalkEvent.hpp
Types of the object at 0x0006CEE0-0x0006DA7F: CTalkEvent, the action that plays a talk event file
(eFILETYPE 8): its text lines, voices and camera.
*/

#ifndef CTALKEVENT_HPP
#define CTALKEVENT_HPP

#include "../Event/Action.hpp"
#include "../Player/CPlayer.hpp" // CPlayer, CameraBlock
#include "../Effect/CLensFlare.hpp" // CollisionQuery
#include "../../MUSASHI/MMatrix.hpp"

// Camera animation of a talk event (first dword unknown, then the frame count)
struct TalkEventAnim {
	DWORD headerUnused;
	UINT  frameCount; // 0x04
};

// A loaded talk event file (FileGet(8, id)). The arrays of five are indexed
// by variant (it also selects the row of the speaker names).
struct TalkEventFile {
	DWORD               headerUnused;
	int                 variant;          // 0x04
	DWORD               flags;            // 0x08, bit 1: no text
	UINT                lineCount[5];     // 0x0C
	int *               textIds[5];       // 0x20, text ids per line ([0] is used)
	int *               lineSpeakers[5];  // 0x34, index into g_talkSpeakers per line
	int *               lineAltSpeakers[5]; // 0x48, per line: speaker kind 4 becomes 5
	DWORD               lineUnused[10];   // 0x5C
	int * *             lineDelays[5];    // 0x84, frames per line and part
	DWORD               charDelay;        // 0x98, passed to ShowMessageWithResponses
	DWORD               pairUnused[2];    // 0x9C
	// Layout: stand-in (string pointers held as DWORDs)
	DWORD *             lineStrings;      // 0xA4, copied per line to the action
	TalkEventAnim *     anims[4];         // 0xA8
	CameraBlock *   animInputs[4];    // 0xB8
	int                 roll;             // 0xC8, 1, 2 or 3: camera roll
};

#include "../Event/PlayerCamera.hpp"


// Camera offsets of a talk event (0x28 bytes, table g_talkCameraSets)
struct TalkCameraSet {
	DWORD     animIndices_MAYBE[4];
	D3DVECTOR positionOffset;  // 0x10, added to the camera block position
	D3DVECTOR fpOffset;        // 0x1C, first-person camera offset
};

// The talk event (vtable 0x001CC5D0, 0x188 bytes)
struct CTalkEvent : CActBase {
	DWORD               reserved_MAYBE;
	UINT                mappingIndex;   // getTalkEventMappingIndex of the event
	UINT                eventId;        // 0x4C, talk event file id
	DWORD               active_MAYBE;   // 0x50, 1
	int *               responses;      // 0x54, the mission's yes/no responses, passed to ShowMessageWithResponses
	int                 state;          // 0x58
	TalkEventFile *     file;           // 0x5C
	UINT                count;          // 0x60, lines
	// Layout: stand-in (string pointers held as DWORDs)
	DWORD *             lineStrings;    // 0x64, per line, from file->lineStrings
	int                 line;           // 0x68
	int                 part;           // 0x6C, part of the line
	int *               texts;          // 0x70, file->textIds[0]
	int                 delay;          // 0x74, frames left of the part
	int                 startWait;      // 0x78, frames before the first line (30)
	int                 endWait;        // 0x7C, frames after the last line (30)
	TalkEventAnim *     anims[4];       // 0x80
	CameraBlock *   animInputs[4];  // 0x90
	D3DVECTOR           positionOffset; // 0xA0, camera position offset
	D3DVECTOR           fpOffset;       // 0xAC, first-person camera offset
	float               frame;          // 0xB8
	DWORD               frameStart_MAYBE; // 0xBC, cleared when the camera matrices are built
	int                 cameraSet;      // 0xC0, camera set, then matrix index
	int                 mode;           // 0xC4, -1: no camera
	float               frameCounts[4]; // 0xC8
	float               matrices[2][16]; // 0xD8
	int                 roll;           // 0x158, file->roll
	DWORD               pad_0x15C[4];
	BOOL                speakerStarted; // 0x16C, the speaker has talked (camera mode 0-1)
	BOOL                windowOpen[6];  // 0x170, per entry of g_talkSpeakers used

	CTalkEvent(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT eventId, int mode, float * matrix, int * responses);
	virtual ~CTalkEvent();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void Exec0Event();  // inline, folded into 0x000AECC0
	virtual void Exec1Event();  // inline, folded into 0x000AEE80

	void LoadEventFile();
	BOOL AdvanceLine();
	void BuildCameraMatrices(float * matrix);
	void PlaceCamera(int matrixIndex);
};

// Talk text and voice functions (cdecl)
void __cdecl SetBarsTarget(int target);
void EndWindow(int window);
void TurnPage(int window);
int  GetWindowState(int window);
void setShowText(int window, int textId, UINT charDelay, char * str, int autoAdvance_MAYBE);
void ShowMessageWithResponses(int window, int textId, UINT charDelay, char * str, BOOL autoAdvance_MAYBE, int * responses);
UINT getTalkEventMappingIndex(UINT id);
void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);

#endif
