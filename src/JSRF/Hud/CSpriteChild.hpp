/* JSRF Decompilation: JSRF/Hud/CSpriteChild.hpp
Declarations for the object at 0x000F7AF0 (see CSpriteChild.cpp): the sprite
class CSpriteChild (vtable 0x001D0770), a second copy of the sprite object
CSprite of CharacterGridMenu / CCharacterGridTypes with the same fields and
constructor, and the helpers in front of it.
*/

#ifndef CSPRITECHILD_HPP
#define CSPRITECHILD_HPP

#include "../Menu/CCharacterGridTypes.hpp" // Progress, Motion, SpriteSource
#include "../Menu/ScreenBars.hpp" // CScreenBars
#include "../../MUSASHI/MMatrix.hpp"

struct CSpriteChild : CActBase {
	int              flags;
	DWORD            counter_MAYBE;
	D3DVECTOR        position;     // g_defaultPosition_MAYBE
	DWORD            pad_0x58[2];
	D3DVECTOR        offset;
	// Layout: stand-in (three int angles typed as a D3DVECTOR and cast back to int at the draw)
	D3DVECTOR        rotation;
	D3DVECTOR        scale;
	float            depth;
	DWORD            kind;
	DWORD            fileIndex;
	DWORD            spriteIndex;
	DWORD            animIndex;
	Progress * sprite;
	Motion * animation;
	float            frame;     // animation frame
	DWORD            phase_MAYBE;
	DWORD            state;     // 0: start, 1: playing
	DWORD            timer_MAYBE;
	SpriteSource textureTransform;
	BOOL             hasTextureTransform;

	CSpriteChild(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, UINT fileIndex, UINT spriteIndex,
		int animIndex, D3DVECTOR * offset, D3DVECTOR * rotation, D3DVECTOR * scale, SpriteSource * spriteSource,
		float depth, int flags);   // 0x000F7C50
	virtual ~CSpriteChild();                                       // 0x000F7E80, scalar deleting destructor 0x000F80A0
	virtual void Exec0Default();                                   // 0x000F7E90
	virtual void DrawListDefault(unsigned phase);                // 0x000F7F00

	// Not overridden: inline (COMDAT), folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
};

// Makes the bars of the screen (CScreenBars) if there are none and opens them
void __cdecl OpenBars(float frames);
// Plays a sound of the sound manager 8
void __cdecl PlaySystemSound(UINT soundId);
// The number of a stage from its id (the file in the high word, the stage in
// the low one)
DWORD __cdecl StageIndex(DWORD dwStageId);

#endif
