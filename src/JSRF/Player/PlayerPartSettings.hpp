/* JSRF Decompilation: JSRF/Player/PlayerPartSettings.hpp
Declarations for the object at 0x0009C3C0: the class PointDrawAction (declared in
PlayerHelpers.hpp, which CPlayer::CPlayer needs), the player's victory, death,
defeat and item functions, loading of the current player's files, and the
animation set-up of the skating states and of the movement states (up to 0x0009E90F here).

*/

#ifndef PLAYERPARTSETTINGS_HPP
#define PLAYERPARTSETTINGS_HPP

#include "PlayerCombo.hpp"
#include "../Stage/CPointRegistry.hpp" // RegisteredPoint
#include "PlayerAirState.hpp" // ICurve
#include "PlayerStateTables.hpp" // PlayerStateEntry and the player tables

// Marks a point as drawn (mode 0 to 3) for the action that is drawing
void __cdecl UpdatePlayerWindowSprite(UINT actId, UINT point, UINT mode);

// Sets the effect of a sprite file (cdecl)
void __cdecl UseCanPowerUp(UINT ActID, int cans);

// Animation functions of the player (cdecl): NewAnimation makes a pose from an
// animation, PoseTreeAtTime poses the model with one animation at a frame,
// PoseTreeBlend blends two animations (or an animation into a pose) by a weight
struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);
BOOL PoseTreeAtTime(ProgressMesh * root, Motion * dst, int frame, Motion * src, float time);
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend);
// PoseTree adds an animation at a time on top of a pose (the pose twice, the frame 0 twice)
void PoseTree(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB);
void operator_delete_wrapper(void * ptr);

// The part of one of the ten entries of CPlayer::parts (PlayerPart, 0x250
// bytes) that attachCurrentPlayerFiles_MAYBE copies into the part's
// CClothGrid_MAYBE; the numbers are the offsets in the entry
// Layout: stand-in (a third view of the 0x250-byte part entry beside PlayerPart and PlayerPartPose)
struct PlayerPartSettings {
	float gravity;
	float velocityScale;
	float anchorPull;
	float windStrength;
	float firstWindX;
	float firstWindY;
	float firstWindZ;
	DWORD unused_0x1C;
	float lastWindX;
	float lastWindY;
	float lastWindZ;
	DWORD unused_0x2C;
	float modelHeight;   // the height of the part's model
	DWORD unused_0x34;
	BOOL  shown; // 0x38
	float wobbleStrength;
	BYTE  pad_0x40[0x250 - 0x40];
};

#endif
