/* JSRF Decompilation: JSRF/Menu/VersusTagSelectStart.hpp
Declarations for the action CVersusTagSelect (vtable 0x001DE828, made by the versus menu as action
0x1DE7), which lets the four players pick the tags they spray in a versus game, and its camera
CVersusTagCamera (vtable 0x001DE938, action 0x1DE6, made by the constructor of the first). The class
spans three objects: VersusTagSelectStart.cpp (0x001346F0-0x0013512F), CVersusTagCamera.cpp (with the camera)
and VersusTagDraw.cpp.

CVersusTagSelect is spelled out by offset, as far as these objects use it.
*/

#ifndef VERSUSTAGSELECTSTART_HPP
#define VERSUSTAGSELECTSTART_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include "../Core/CBatchBuffer.hpp"   // g_textureOps
#include "CharacterGridMenu.hpp"   // CCharacterGrid::PlayMenuSound, CTrtSoundXbox::PlaySound, drawTextEx
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>


#include "../Mission/CProgress.hpp"
extern CProgress * g_lpProgress;

#include "CVersusMenu.hpp"

// The controller of each player (0x0022C6E4, four ints) and the viewport (0x0022C6F4, a D3DRECT)
extern int g_playerControllers[4];
extern D3DRECT g_versusViewport;
// The digits (0x0022C790, ten strings)
extern char * g_fullWidthDigits[10];
// The kind of tag of each entry of the kind row (0x0022C7B8, ten per set)
extern UINT g_kindRowTypes[];
// The names of the kinds of tag drawn on the rows (0x0022C768)
extern char * g_tagTypeNames[];
// The first pick of each player for each kind (0x0022C718, five per player)
extern int g_defaultSelected[];
// The name of the save game of the tag in a slot: "GRAFFITI" and three digits (0x0025E338)
extern WCHAR g_vsSaveGameName[16];

// The camera of CVersusTagSelect (action 0x1DE6, 0xB0 bytes): a fixed view of the tags
struct CVersusTagCamera : CDrawBase {
	float eye[3];      // 0x98, 0, 0, 0
	float target[3];   // 0xA4, 0, 0, 3000.0

	CVersusTagCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00135290
	virtual ~CVersusTagCamera();                                              // 0x00135130, scalar deleting destructor 0x001352F0
	virtual void DrawListDefault(unsigned phase);                         // 0x00135140

	void InitView();
};

#include "CVersusTagSelect.hpp"

#endif
