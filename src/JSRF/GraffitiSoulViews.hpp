/* JSRF Decompilation: JSRF/GraffitiSoulViews.hpp
Classes of the object at 0x00042820 (provisional name until evidence names the
object): CGraffitiSoulSpawnView, the camera view shown when a graffiti
soul appears, and CGraffitiSoulCollectView, the view shown when one is
collected.
*/

#ifndef GRAFFITISOULVIEWS_HPP
#define GRAFFITISOULVIEWS_HPP

#include "Action.hpp"
#include "CPlayer.hpp" // GraffitiSoul, and the types of CMysteryTapeCollectView::Exec0FreezeCam
#include <xtl.h>

// The full 640x480 screen, copied into each view's viewport
extern D3DRECT fullscreenViewport;

// Returns an angle difference used for the camera roll; defined in another
// object
int AngleDiff(int a, int b);

// Camera view for a graffiti soul appearing; vtable 0x001CA5F0, size 0xD8.
// The camera moves from the soul's first appearance camera position to the
// second while looking at the soul, then holds for a while and deletes
// itself. CopSpawnView (vtable 0x001C45C8) has the same four camera
// methods; the linker folded them (slots 10 to 12 of both vtables).
struct CGraffitiSoulSpawnView : CDrawBase {
	D3DVECTOR position_MAYBE;   // 0x98, GraffitiSoul::position_MAYBE, the camera target
	D3DVECTOR cameraPos1_MAYBE; // 0xA4, GraffitiSoul::appearCameraPos1_MAYBE
	D3DVECTOR cameraPos2_MAYBE; // 0xB0, GraffitiSoul::appearCameraPos2_MAYBE
	int       rollStart;        // 0xBC, 0x9BE, the roll the camera starts with (written to CDrawBase::unknown0x7C)
	int       rollEnd;          // 0xC0, -0xC83, the roll it ends with
	int       fieldOfView;      // 0xC4, 0x471C, copied to CDrawBase::unknown0x74
	float     progress;         // 0xC8, progress 0..1 of the camera move
	float     progressStep;     // 0xCC, progress step per frame (1/90)
	unsigned  stage;            // 0xD0, phase: 0 moving, 1 holding
	unsigned  framesLeft;       // 0xD4, frames left in the phase (90, then 30)

	CGraffitiSoulSpawnView(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, GraffitiSoul * soul);
	virtual ~CGraffitiSoulSpawnView();

	void PlaceCamera();

	virtual void Exec0FreezeCam(); // 0x00042880

	virtual void Exec1FreezeCam(); // inline, folded into 0x0001E3C0 (see the .cpp)
	virtual void DrawListFreezeCam(unsigned phase); // folded into 0x0001E1A0
};

// Camera view for a graffiti soul being collected; vtable 0x001CA630, size
// 0xA8. Its Exec0FreezeCam is identical to CMysteryTapeCollectView's and was
// folded into it (0x000439F0).
struct CGraffitiSoulCollectView : CDrawBase {
	void * m_lpvMiscFile; // 0x98, FileGet(eFILETYPE_MISC, 0, 5, 0)
	float  animFrame;      // frame value of the camera animation
	BOOL   soundPlayed;      // set once the collect sound has played
	DWORD  m_dwSoulID;    // 0xA4

	CGraffitiSoulCollectView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD dwSoulID);
	virtual ~CGraffitiSoulCollectView();

	virtual void Exec0FreezeCam(); // inline, folded into 0x000439F0 (see the .cpp)
	virtual void DrawListFreezeCam(unsigned phase); // folded into 0x0001E1A0
};

void createGraffitiSoulCollectView(CActBase * lpParent, DWORD dwSoulID);
void SpawnGraffitiSoulView(CActBase * mssn, GraffitiSoul * soul);

#endif
