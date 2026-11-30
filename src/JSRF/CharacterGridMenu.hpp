/* JSRF Decompilation: JSRF/CharacterGridMenu.hpp
Types of the provisional source group at 0x0006FA70 (see CharacterGridMenu.cpp): the helper functions
of the CCharacterGrid menu (a grid of 24
selectable cells, up to four players moving a cursor over them, five quad
objects that draw the frame, the cursor lines and the labels), the pad
auto-repeat reader ReadMenuButtons, two switch functions over the cell ids, and
the constructor of a CActBase-derived sprite object (vtable 0x001CCA38) whose
other methods follow in the same translation unit. Further declarations
are in CCharacterGridTypes.hpp and CCharacterGridSearch.hpp.

The helpers are thiscall on the menu (ecx), so they are members of the class.
The two cell id functions and the sound function take no ecx and are free
__stdcall functions.

The classes whose names are unk_<address> take the
address of the vtable. CCharacterGrid is in a header of its
own, and the few members of Inputs and Language that it needs are here.
*/

#ifndef CHARACTERGRIDMENU_HPP
#define CHARACTERGRIDMENU_HPP

#include "Action.hpp"
#include "SaveData.hpp"
#include "CBatchBuffer.hpp" // g_texIndexPerStage
#include <xtl.h>



// Draws a string; cdecl, x/y in 640x480 pixels
void drawTextEx(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str);

// Rounds to nearest (cvtss2si)
int rint(float x);

#include "CLightingAction.hpp"

// Vertex of the quads and lines drawn by the menu's quad objects
struct MenuVertex {
	float x;
	float y;
	DWORD colour;
	DWORD specular_MAYBE;
	float u;
	float v;
};

// COM-style 2D quad object; called with itself as the first stack argument.
// Only the slots used by the menu are named, by offset.
#include "../MUSASHI/CQuadBatch.hpp"

// A line drawn between two points, table at 0x0020CDE0
struct MenuLine {
	float x0;
	float y0;
	float x1;
	float y1;
};

// Entry of the label table at 0x0020CC90: shown when the language matches
// and the owner is the menu's current owner or -1; the table ends with a
// language of -1
struct MenuLabel {
	int    language;
	int    owner;
	char * text;
};

// Cursor move functions at 0x0020CC7C (MoveCursorDir0, 5E0, 650, 6C0), indexed
// by direction and called by MoveCursor; defined in data_0020CC6C.cpp
struct CCharacterGrid;
typedef int (CCharacterGrid::* MenuMoveFunc)(int player, int cell, UINT flags);
extern MenuMoveFunc g_gridMoveFuncs[];
// Pad auto-repeat countdown (frames), read and written by ReadMenuButtons
extern UINT g_menuRepeatFrames;
// Three floats copied into every sprite object at +0x4C
extern D3DVECTOR g_defaultPosition_MAYBE;

#include "CCharacterGrid.hpp"

// Sprite object (vtable 0x001CCA38, size 0xCC): its destructor, Exec0Default
// and DrawListDefault are in the next object, only the constructor is here.
// image and anim are files from FileGet (types 0xD, 0xF, 0x12 or 0xA
// by kind); a negative flagBits sets bit 0 of the first one's flags.
struct SpriteSource {
	float values[6]; // copied whole to the sprite
};
// The device of the sprite resource
#include "CLensFlare.hpp"
// Resource of the sprite (FileGet), drawn through its slot 5
#include "Motion.hpp"
struct CSprite : CActBase {
	int              flags;
	DWORD            frameOffset_MAYBE;
	D3DVECTOR        basePosition;     // g_defaultPosition_MAYBE
	DWORD            pad_0x58[2];
	D3DVECTOR        offset;
	D3DVECTOR        rotation;
	D3DVECTOR        scale;
	float            depth;
	DWORD            kind;
	DWORD            group;
	DWORD            spriteId;
	DWORD            animId;
	Progress * image;
	Motion * anim;
	float            animFrame;     // animation frame
	DWORD            animFlags_MAYBE;
	DWORD            animState;     // 0: start, 1: playing
	DWORD            animLoop_MAYBE;
	SpriteSource texMatrix;
	BOOL             hasTexMatrix;

	CSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, UINT fileGroup, UINT spriteFile,
		int animFile, D3DVECTOR * translation, D3DVECTOR * rotationIn, D3DVECTOR * scaleIn, SpriteSource * source,
		float depthBias, int flagBits);
	virtual ~CSprite();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);

	// Not overridden: execute and draw as in the Default state. Inline
	// (COMDAT), folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListCoveredPause  (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListFreezeCam     (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListUncoveredPause(unsigned unknown) { DrawListDefault(unknown); }
};

#include "CTrtSoundXbox.hpp"

#endif
