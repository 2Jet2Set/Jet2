/* JSRF Decompilation: JSRF/Stage/CStageRegions.hpp
The visual regions of the stage (g_stageRegions): which region a position is in, and
the regions visible from the camera's region.
*/

#ifndef CSTAGEREGIONS_HPP
#define CSTAGEREGIONS_HPP

#include <xtl.h>
#include "../Effect/LightStack.hpp"

struct CStageRegions {
	struct StageVisuals * visuals;    // 0x04, StageBin::fileVisuals
	DWORD                     visible[8]; // 0x08, bit per region

	virtual ~CStageRegions();

	void setFirstMember(struct StageVisuals * visuals);
	void UpdateVisibleRegions(D3DVECTOR * position);
	D3DCOLOR PackColour(float * colour);
	D3DCOLOR PackRgb(float * colour);

	// Called by PickupList (CPlayer): FindRegion with a position and
	// -1 returns a handle that IsRegionMarked later tests. IsRegionMarked is a
	// free function; the call sites pass g_stageRegions in ecx.
	int FindRegion(D3DVECTOR * position, int hint);
	int IsRegionMarked(int region);

	// Called by LightStack and CLensFlare (CLensFlare); a free function,
	// called with g_stageRegions in ecx
	float GetRegionValue(D3DVECTOR * position, int hint);
	void  GetLightSettings(D3DVECTOR * position, LightSettings * out);
};
extern CStageRegions g_stageRegions;

#endif
