/* JSRF Decompilation: JSRF/Hud/CFlagMarker.hpp
Declarations for the object at 0x001022C0 (see CFlagMarker.cpp): the action
CFlagMarker (vtable 0x001D1DD0, 16 slots), an effect model (a sprite of the
game files, type SPRNORM) drawn at a position next to the camera target of a
player, turned to face the camera. It starts a short effect object
(CEffectModel) and fades in and out with the state of its owner.
*/

#ifndef CFLAGMARKER_HPP
#define CFLAGMARKER_HPP

#include "../Menu/CClearScreen.hpp"   // CMissionWindow, CEffectModel (EffectModel.hpp), CharacterGridMenu.hpp
extern D3DVECTOR g_defaultPosition_MAYBE;
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MMath.hpp"

// The view of the camera of the owner's player that the aim reads (the object whose
// id is at CMissionWindow::cameraId): the eye and the point it looks at, and its
// parent, which holds the position of the player
// Layout: stand-in (the player seen as a pad up to its position at 0xCA4)
struct PlayerView : CActBase {
	BYTE  pad_0x44[0xCA4 - 0x44];
	float position[3];   // 0xCA4
};
// Layout: stand-in (the camera seen as a pad up to its eye at 0x1E4)
struct AimCameraView : CActBase {
	BYTE  pad_0x44[0x1E4 - 0x44];
	float eye[2];        // 0x1E4, x and the height
	float eyeZ;          // 0x1EC
	float look[2];       // 0x1F0
	float lookZ;         // 0x1F8
};

int  __cdecl CurrentFlagPosition(D3DVECTOR * out);
float __fastcall vNorm(D3DVECTOR * v);
int  __cdecl ATan(float x, float y);

struct CFlagMarker : CActBase {
	UINT              spare_MAYBE;    // 0
	D3DVECTOR         origin;         // 0x48, g_defaultPosition_MAYBE
	eACTID            ownerId;        // 0x54, constructor argument 4: the player object
	int               mode;           // 0x58, constructor argument 5: 0 or 1 (1 follows the player and turns up)
	UINT              effectKind;     // 0x5C, constructor argument 6: the kind of the CEffectModel (mode 0)
	D3DVECTOR         target;         // 0x60, constructor argument 7, or CurrentFlagPosition in mode 1
	D3DVECTOR         targetCopy;     // 0x6C
	int               angleX;         // 0x78
	int               angleY;         // 0x7C
	DWORD             spares_MAYBE[7]; // 0x80-0x98, 0
	Progress *  sprite;         // 0x9C, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x78 or 0x79)
	float             alpha;          // 0xA0
	int               state;          // 0xA4
	DWORD             spare2_MAYBE;   // 0
	eACTID            effectId;       // 0xAC, the CEffectModel it made
	int               effectDone;     // 0xB0, set by the effect when it ends

	CFlagMarker(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int mode, UINT effectKind, D3DVECTOR * target);   // 0x001022C0
	virtual ~CFlagMarker();                                       // 0x00102480, scalar deleting destructor 0x001026E0
	virtual void Exec0Default();                                   // 0x00102700
	virtual void DrawListDefault(unsigned phase);                // 0x00102490

	// Inline slots
	void Exec0UncoveredPause()   { Exec0Default(); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void FaceCamera();
	void StartFadeOut();
};

#endif
