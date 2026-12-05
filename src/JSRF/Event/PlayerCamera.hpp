/* The player camera action PlayerCamera and the fade quad it keeps. */
#ifndef PLAYERCAMERA_HPP
#define PLAYERCAMERA_HPP

#include "Action.hpp"
#include "../Stage/CSysColiManager.hpp" // CollisionQuery
#include "../../MUSASHI/CDrawFactory.hpp"

// The player camera action (eACTID 0x4C; 0x240 bytes). Its methods are in JSRF/PlayerCameraModes (the camera modes:
// animationFrame to framesWithoutWall are the state of the mode functions).
struct PlayerCamera : CDrawBase {
	UINT      viewportIndex; // 0x98, PlayerSetup::screenIndex_MAYBE
	CollisionQuery stageQuery; // 0x9C, box around the target (mask 0x33B7)
	BOOL      eyePushedIn; // 0xE0, set while the eye is pushed in by a wall
	float     cameraHeight;      // 0xE4, 0 to 30
	float     eyeDistanceXZ; // 0xE8, distance of the eye to the target
	int       lockOnYaw; // 0xEC, yaw of the lock-on camera
	int       graffitiYaw; // 0xF0, yaw of the graffiti camera
	float     animationFrame; // 0xF4, frame of the animated cameras
	int       mode7Pitch; // 0xF8, pitch of the eye (mode 7)
	int       mode7Roll; // 0xFC, roll of the eye (mode 7)
	int       mode7YawFrom; // 0x100, yaw of the eye from (mode 7)
	int       mode7YawTo; // 0x104, yaw of the eye to
	float     mode7DistFrom; // 0x108, distance of the eye from (mode 7)
	float     mode7DistTo; // 0x10C, distance of the eye to
	float     mode7Blend; // 0x110, blend of mode 7, 0 to 1
	int       mode6YawFrom; // 0x114, yaw from (mode 6)
	int       mode6YawTo; // 0x118, yaw to
	float     mode6HeightFrom; // 0x11C, height from (mode 6)
	float     mode6HeightTo; // 0x120, height to
	float     mode6DistFrom; // 0x124, distance from (mode 6)
	float     mode6DistTo; // 0x128, distance to
	float     mode6Blend; // 0x12C, blend of mode 6, 0 to 1
	int       fpPitchBase; // 0x130, pitch of the first-person camera (mode 14)
	int       fpCamPitch;        // 0x134
	int       fpCamYaw;          // 0x138
	float     fpDistFrom; // 0x13C, distance of the eye from (mode 14)
	float     fpDistTo; // 0x140, distance of the eye to
	float     fpBlend; // 0x144, blend of mode 14, 0 to 1
	int       fpPhase; // 0x148, phase of mode 14
	float     fpPosDistance; // 0x14C, distance of pos from the head
	int       fpPitchInput; // 0x150, last pitch input of the stick
	int       fpYawInput; // 0x154, last yaw input of the stick
	D3DVECTOR mode10EyeFrom; // 0x158, eye when mode 10 was entered
	float     mode10Blend; // 0x164, blend of mode 10, 0 to 1
	UINT      framesWithoutWall; // 0x168, frames without a wall in front
	DWORD     boostTexture0; // 0x16C, texture of the boost effect, copied from the act manager (0x8838)
	DWORD     boostTexture1; // 0x170, texture of the boost effect, copied from the act manager (0x883C)
	void *    miscFile;          // 0x174
	CBufferEntryList *       quadList; // 0x178, the drawing list, made by g_drawFactory slot 4
	struct CDrawFactory * drawInterface_MAYBE; // 0x17C, g_drawFactory
	CQuadBatch *    quadDrawer_MAYBE; // 0x180, made by g_drawFactory slot 9, draws the quads of the effect
	BufferEntry *    quadEntry; // 0x184, its entry for the quad
	MeshDescription             quadMesh; // 0x188, the fade quad: vertices and indices (the last two words unset)
	DWORD                unused_0x1A8;
	UINT      boostFrame; // 0x1AC, frames of the boost effect, 0 while the player does not boost
	DWORD     boostAlpha; // 0x1B0, alpha of the blend quad, 0x80 to 0xFF
	float     boostFade; // 0x1B4, texture offset of the boost effect, grows while the alpha is high
	float     fadeColour[4]; // 0x1B8, fade colour (alpha, red, green, blue)
	float     fadeTarget[4]; // 0x1C8, its target, set by SetFade_MAYBE
	float     fadeStep; // 0x1D8, fade step per frame
	D3DCOLOR  overlay;           // 0x1DC, packed fade colour
	BOOL      fadeDone; // 0x1E0, set when the fade reached its target
	D3DVECTOR pos;               // 0x1E4
	D3DVECTOR target; // 0x1F0, the point looked at
	int       roll;              // 0x1FC
	UINT      fov;               // 0x200
	DWORD     animationIndex; // 0x204, camera animation of mode 0
	UINT      mode;              // 0x208, CameraMode
	D3DVECTOR trackingCameraPos; // 0x20C
	D3DVECTOR fpCameraPos;       // 0x218
	int       finalRoll; // 0x224, roll of the frame, copied to the draw state
	DWORD     viewYaw; // 0x228, yaw from the eye to the target, set each frame
	DWORD     finalFov; // 0x22C, fov of the frame, copied to the draw state
	float     eyeDistance; // 0x230, distance from the eye to the target, set each frame
	int       keptYaw; // 0x234, yaw of the camera kept for the stick while hasKeptYaw is set
	DWORD     hasKeptYaw; // 0x238, set while keptYaw is in use
	eACTID    textOverlayID_MAYBE; // 0x23C

	PlayerCamera(CActBase * parent, eACTID index, eACTFLAG bitfieldValue, struct PlayerSetup * setup);
	virtual ~PlayerCamera();                    // 0x000A2820
	virtual void Exec0Default();                // 0x000A5070
	virtual void Exec1Default();                // 0x000A28B0
	virtual void DrawListDefault(unsigned);     // 0x000A2960
	virtual void DrawListFreezeCam(unsigned);         // inline, folded into the empty Nop1Arg
	virtual void DrawListUncoveredPause(unsigned);    // inline, folded into 0x000B3DE0

	void SetFade_MAYBE(UINT colour, float step);
	static void SetOverlaySprayCans(eACTID overlay, int cans); // cdecl, shows the can count

	// Defined in JSRF/PlayerCameraModes (camera modes and their helpers)
	void ChaseCamera(D3DVECTOR * eye, D3DVECTOR * target);
	void ExecMode0();
	void ExecMode1();
	void ExecMode2();
	void EnterMode6();
	void UpdateMode6();
	void EnterMode7();
	void UpdateMode7();
	void UpdateMode10();
	void UpdateMode11();
	void EnterFirstPerson();
	void UpdateFirstPerson();
	void ShowFlagOverlays();
	void KeepViewYaw();
	UINT GetPlayerCursor();
	void SetViewportRect(D3DRECT * viewport);
	// Also called on CFadeManager and CEventCamera (all CDrawBase): it
	// belongs to a common base, declared here until that is settled
	DWORD packVec4(struct D3DVECTOR4 * v);
	void LockOnCamera(D3DVECTOR * eye, D3DVECTOR * target);
	void GraffitiCamera(D3DVECTOR * eye, D3DVECTOR * target);
	void EnterAnimation();
	void EnterMode2();
	void EnterChase();
	void QueryStage();
	void EnterLockOn();
	void EnterMode10();
	void EnterMode12();
	void EnterGraffiti();
	void UpdateMoving();
	void SetScreenViewport();
	void ExecMoving();
	// Defined in another object
	void PlaceBehindPlayer(D3DVECTOR * eye, D3DVECTOR * target);
	void ChaseCameraKeepDistance(D3DVECTOR * eye, D3DVECTOR * target);
	void WallCamera(D3DVECTOR * eye, D3DVECTOR * target);
	void Nop0Arg() { }   // what the mode tables hold for a mode with nothing to do
};

#endif
