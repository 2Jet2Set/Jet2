/* JSRF Decompilation: JSRF/CSysChallengeRegionManager.hpp
Types of the object part 0x00014ED0-0x00015418 (provisional name until
evidence names the object): CSysChallengeRegionManager (vtable 0x001C4544,
one slot; global g_ChallengeRegionManager at 0x001EB994), the list of
challenge regions that the mission commands make and the list of members that
are tested against them (CPlayer keeps one member each). The design is that of
CSysPortalManager (Timer) and CSysDeathWarpManager (CSysDeathWarpManager).
*/

#ifndef CSYSCHALLENGEREGIONMANAGER_HPP
#define CSYSCHALLENGEREGIONMANAGER_HPP

#include <stddef.h>
#include <xtl.h>

// Whether a point is inside a volume (0x90 bytes each; CSysTagManager.hpp)
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);

// One step of a challenge: what a member has to do inside the volumes
struct ChallengeStep {
	UINT   kind;         // 0x00, 0 to 9: which states the member passes through
	float  amount;        // 0x04, amount to gather (kinds 0 and 2)
	float  seconds;       // 0x08, seconds to stay (kinds 1 and 3)
	DWORD  unused_0x0C;
	void * volumes;      // 0x10, the volumes that count (0x90 bytes each)
	UINT   volumeCount;  // 0x14
	void * failVolumes;  // 0x18, entering one of these restarts the challenge
	UINT   failCount;    // 0x1C
};
struct ChallengeSteps {
	ChallengeStep * steps; // 0x00
};

// What a member has done in a region (0x14 bytes)
struct ChallengeProgress {
	BOOL  done;      // 0x00
	BOOL  failed;    // 0x04
	UINT  step;      // 0x08
	float time;      // 0x0C, seconds in the step
	float amount;    // 0x10
};

// A region (0x8C bytes): its steps, and one progress record per member
// (made when the member is first tested against the region)
struct ChallengeRegion {
	ChallengeSteps *     data;           // 0x00
	ChallengeProgress *  progress[32];   // 0x04, by controller index
	ChallengeRegion * *  prevNext;       // 0x84
	ChallengeRegion *    next;           // 0x88
};

// A member tested against the regions (0x20 bytes)
struct ChallengeMember {
	UINT                     controllerIndex; // 0x00
	D3DVECTOR                position;        // 0x04
	int                      state;           // 0x10, what the member is doing (0 to 7)
	float                    amount;          // 0x14, gathered since the last test
	ChallengeMember * *  prevNext;        // 0x18
	ChallengeMember *    next;            // 0x1C
};

struct CSysChallengeRegionManager {
	ChallengeRegion *    regions;       // 0x04
	ChallengeRegion * *  regionsTail;   // 0x08
	ChallengeMember *    members;       // 0x0C
	ChallengeMember * *  membersTail;   // 0x10

	// Inline: the scalar deleting destructor 0x00015110 stores the vtable only
	CSysChallengeRegionManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members) { }
	virtual ~CSysChallengeRegionManager();

	ChallengeRegion * AddRegion(ChallengeSteps * data);
	void freeChallengeRegion(ChallengeRegion * region);
	ChallengeMember * AddMember(UINT controllerIndex);
	void RemoveMember(ChallengeMember * member);
	void SetMemberState(ChallengeMember * member, D3DVECTOR * position, int state, int amount);
	BOOL IsInsideVolumes(D3DVECTOR * point, D3DVECTOR * volumes, UINT count);
	UINT IsRegionDone(ChallengeRegion * region, UINT controllerIndex);
	void ClearRegionDone(ChallengeRegion * region, UINT controllerIndex);
	UINT IsRegionFailed(ChallengeRegion * region, UINT controllerIndex);
	void ClearRegionFailed(ChallengeRegion * region, UINT controllerIndex);
	void calledDuringExec0Default();
};
extern CSysChallengeRegionManager g_ChallengeRegionManager;

#endif
