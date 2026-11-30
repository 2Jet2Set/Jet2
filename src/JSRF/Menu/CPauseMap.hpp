/* The map of the pause screen of a mission (vtable 0x001D2B28, 0x194 bytes, PauseMap): made by the 0x1167
object, it draws the map file of the stage with the markers, the pins of the mission and the path. */
#ifndef CPAUSEMAP_HPP
#define CPAUSEMAP_HPP

#include "../Event/Action.hpp"


struct CPauseMap : CDrawBase {
	Progress *     map;           // 0x98, FileGet(eFILETYPE_MAP, file, 1, variant + 2)
	float             fade;          // 0x9C, pulse 0 to 1.5 and back
	float             fadeStep;      // 0xA0, 1.0 or -1.0
	float             scale;         // 0xA4, of the markers, from the height of the camera of the stage
	Progress *  sprites[35];   // 0xA8, SPRNORM 0x6C-0x77 and 0xBE-0xD4
	eACTID            childId;       // 0x134, the effect CEffectModel of the map
	UINT              stageNumber;   // 0x138, StageIndex of the stage id
	D3DVECTOR         position;      // 0x13C, g_stageCameraPositions by stage number
	int               angles[3];     // 0x148, g_stageCameraAngles in 16-bit angles
	D3DVECTOR         target;        // 0x154, g_stageCameraTargets
	D3DVECTOR         offset;        // 0x160, (-32, 24, 42)
	float             tiltX;         // 0x16C, right stick, -1 to 1
	float             tiltY;         // 0x170, right stick, wraps
	float             tiltZ_MAYBE;
	DWORD             spare1_MAYBE;
	DWORD             spare2_MAYBE;
	BOOL              hasPath;       // 0x180
	int               pathTick;      // 0x184
	int               pathCount;     // 0x188
	int               pathIndex;     // 0x18C
	D3DVECTOR *       path;          // 0x190, FileGet(eFILETYPE_MAP, file, 3, variant + 1)

	CPauseMap(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00114250
	virtual ~CPauseMap();                                       // 0x00113C40, scalar deleting destructor 0x001145D0
	virtual void Exec0Default();                                   // 0x00113CD0, shared by three panels
	virtual void Exec0CoveredPause();                              // 0x001145F0
	virtual void DrawListCoveredPause(unsigned phase);           // 0x00114A80

	// Inline slots (the events and the frozen camera call Exec0Default; the frozen camera draws nothing)
	void Exec0Event();
	void Exec0FreezeCam()                { Exec0Default(); }
	void DrawListFreezeCam(unsigned);

	void DrawTagMarkers();
	void DrawTalkMarkers();
	void DrawSoulMarkers();
	void DrawBallMarker();
	void DrawTargetMarker();
	int HeadingBetween(float * from, float * to);
	void StepPath();
	void DrawPath();
	void DrawMapItems();
};

#endif
