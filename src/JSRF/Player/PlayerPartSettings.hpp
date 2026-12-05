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


#endif
