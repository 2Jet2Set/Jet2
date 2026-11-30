/* JSRF Decompilation: JSRF/Menu/VersusModeSelect.hpp
Declarations for the action CVersusModeSelect (vtable 0x001DEA60, made by the versus menu as action
0x1DE9), the page on which the players pick the kind of game of a versus game (player count, stage,
...): its object 0x001379E0-0x00139B4F (VersusModeSelect.cpp) and the members of VersusModeSelectInput.cpp.

The class is spelled out by offset, as far as this code uses it. It is built on the quad objects and
the helpers of the Roboy menu (CharacterGridMenu.hpp), whose drawing code this page repeats.
*/

#ifndef VERSUSMODESELECT_HPP
#define VERSUSMODESELECT_HPP

#include <stdlib.h>
#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp, CVersusMenu, XGetDevices
#include "../Mission/RacePathManager.hpp"   // g_texIndexPerStage, getSomeUnknownAllocated_0x6Field
#include "../../MUSASHI/MMatrix.hpp"

// The number of pads at the last call of ReadPads
extern UINT g_lastPadCount;

// The row of the table of the games (0x22CEE0, 0x6F rows of five words) that holds a set of choices
struct VsModeGame {
	int choice;     // 0x00, compared with 0x50
	int kind;       // 0x04, with 0x4C
	int stage;      // 0x08, with 0x54
	int count;      // 0x0C, with 0x58
	int unused_0x10;
};
extern VsModeGame g_vsModeGames[0x6F];

// A line of the notice of state 10, shown when its language is the current one
struct VsModeLabel {
	int    language;
	char * text;
};

// A point of the page
struct VsModePoint {
	float x;
	float y;
};
struct VsModeLine {
	float x0;
	float y0;
	float x1;
	float y1;
};

#include "CVersusModeSelect.hpp"

#endif
