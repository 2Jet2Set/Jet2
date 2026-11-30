/* JSRF Decompilation: JSRF/CUncoveredPauseMenu.hpp
Types of the object at 0x00079B50-0x0007BC0F (provisional name until evidence
names the object): CUncoveredPauseMenu (vtable 0x001CCDE8, 0x144 bytes), a
three-way choice drawn with sprites and the key strings, and DemoInitializer
(vtable 0x001CCE30), which plays the attract demo or the ending from a
file, with its camera child CDemoCamera (vtable 0x001CCE70).
*/

#ifndef CUNCOVEREDPAUSEMENU_HPP
#define CUNCOVEREDPAUSEMENU_HPP

#include "RacePathManager.hpp"  // RepeatTimer, Progress (CLensFlare.hpp)
#include "../MUSASHI/MMatrix.hpp"

#include "CMissionOverlay.hpp"

#include "CEndingPicturesParent.hpp"


// Key strings by language (char ** [5] at 0x0020D2A4)
extern char ** g_uncoveredMenuTexts[5];
extern D3DVECTOR g_defaultPosition_MAYBE;
extern int g_texIndex;

float __fastcall Cos(int x);
int  DegreesToAngle(float degrees);
int  __fastcall ClampUnsigned(int x, int min, int max);
int  __fastcall LerpColour(int from, int to, float t);
float TextStringWidth(float scale, char * text);
// Draws a string; cdecl, x/y in 640x480 pixels (also in CharacterGridMenu.hpp)
void drawTextEx(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
void showReconnectNAndStartMessage2(UINT controllerId);

struct CUncoveredPauseMenu : CDrawBase {
	int              mode;          // 0x98, constructor argument 4
	Progress * sprites[4];    // 0x9C, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xF0..0xF3)
	Motion *   anims[4];      // 0xAC, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x28..0x2B)
	UINT             alpha;         // 0xBC, of the selected string
	UINT             alphaNext;     // 0xC0, of the next selected string
	float            frame;         // 0xC4
	D3DVECTOR        position;      // 0xC8, g_defaultPosition_MAYBE
	int              selection;     // 0xD4
	int              selectionNext; // 0xD8
	float            fade;          // 0xDC, 0 to 1 while the selection changes
	int              highlight[3];  // 0xE0, alpha of each sprite
	int              angle;         // 0xEC
	DWORD            state;         // 0xF0
	RepeatTimer  timers[10];    // 0xF4

	CUncoveredPauseMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode);
	virtual ~CUncoveredPauseMenu();
	virtual void Exec0UncoveredPause();
	virtual void DrawListUncoveredPause(unsigned);

	BOOL ShowReconnectMessage();
	void ConfirmSelection();
	void GoBack();
	void SelectPrevious();
	void SelectNext();
	void ReadInput();
	void ReadAllControllers();
};

// One entry of the demo file (0x1C bytes)
struct DemoEntry {
	UINT  frames;      // 0x00
	DWORD globals[4];  // 0x04, globals 0x14D-0x150
	void * cameraEntries;
	DWORD cameraCount;
};
// The demo file (FileGet(eFILETYPE_TITLE or eFILETYPE_ENDING, 0, 1, 0))
struct DemoFile {
	UINT            count;        // 0x00
	union {                       // 0x04: mission digits 3-4 in the low
		DWORD       missionCode;     // byte, the chapter in the next
		BYTE        bytes[4];
	};
	int             charIds[4];   // 0x08, character id + 1 of players 1-4
	DemoEntry * entries;      // 0x18
};

// Eye and target of the camera of a demo entry, with the two values that
// follow them (the 0x20 bytes at CDemoCamera::eye)
struct DemoCameraPose {
	D3DVECTOR eye;      // 0x00
	D3DVECTOR target;   // 0x0C
	DWORD     projection; // passed to slot 0x7C of the graphics object
	int       angle; // angle for LookAt
};
// Animation of the camera of an entry (read by SampleCameraAnim)
struct DemoCamKeys {
	DWORD unused_0x00;
	UINT  count;        // 0x04, number of frames
};
// One entry of the camera path (0x30 bytes), see CDemoCamera::Exec0Default
struct DemoCamEntry {
	UINT             frames;   // 0x00, frames to stay on this entry
	UINT             flags;    // 0x04
	UINT             mode;     // 0x08, below 4: attached to that player
	DemoCamKeys * keys;    // 0x0C, animation of the camera, or NULL
	D3DVECTOR        eye;      // 0x10
	D3DVECTOR        target;   // 0x1C
	DWORD            projection_MAYBE; // 0x28
	DWORD            angle_MAYBE; // 0x2C
};

// Camera of a demo entry (vtable 0x001CCE70, 0xD0 bytes)
struct CDemoCamera : CDrawBase {
	void *    entries;
	DWORD     entryCount;
	DWORD     entry;
	DWORD     entryFrame;
	float     keyTime;     // position along the keys of the entry
	BOOL      ready;     // set when the camera is ready
	D3DVECTOR eye;     // eye
	D3DVECTOR target;     // target
	DWORD     projection;     // passed to slot 0x7C
	int       angle;     // angle for LookAt

	CDemoCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, void * entries, DWORD entryCount);
	virtual ~CDemoCamera();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned phase);
};

#include "CTitleScreenHost.hpp"

struct DemoInitializer : CActBase {
	UINT           index;   // 0x44, current entry
	UINT           timer;   // 0x48, frames left of the entry
	DemoFile * file;    // 0x4C
	BOOL           first;   // 0x50
	BOOL           loading; // 0x54
	BOOL           waiting; // 0x58
	BOOL           faded;   // 0x5C

	// ret 0x10: a fourth argument that is not used
	DemoInitializer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused);
	virtual ~DemoInitializer();
	virtual void Exec0Default();
};

void MissionCreate(UINT chapter, UINT idDigits34, BOOL alwaysFalse);
BOOL IsMissionSetUp();
BOOL setupMssnFromBin(BOOL loadBin);
void setMusic(int id, UINT mode);
UINT GetMusicState();

#endif
