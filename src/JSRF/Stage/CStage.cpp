/* CStage: a loaded stage file as an action */

#include "CStage.hpp"
#include "CStageRegions.hpp"
#include "../Mission/CMission.hpp" // eMISSIONEFFECT
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

UINT GetMissionEffects();
void NetDoorsGuestTick(StageBin * stage);

// Address: 0x00074BD0
// Sets three flag bits (0x20810C), takes the stage file and stores its GetVisuals value in g_stageRegions
CStage::CStage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, StageBin * stageBin) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_BLENDED1 | eACTFLAG_SORTED2 | eACTFLAG_SHADOW2 | eACTFLAG_NOPORTALCOPY);
	this->stageFile = stageBin;
	g_lpActMan->GetAction(eACTID_FILEMANAGER);
	g_stageRegions.SetVisuals(this->stageFile->GetVisuals());
}

// Address: 0x00074C60
CStage::~CStage() {
}

// Address: 0x00074C70
// Registers the stage file's collisions and grind paths, and advances its texture animations
void CStage::Exec0Default() {
	TICK_EVERY(this);
	this->collisions.header = this->stageFile->GetCollisions();
	g_collisionManager.registerStageCollisions(&this->collisions);
	NetDoorsGuestTick(this->stageFile);   // the online world's Rokkaku Expo Stadium tower (NetDoors.cpp)
	this->grindPaths.header = this->stageFile->GetRails();
	g_collisionManager.registerStageGrindPath(&this->grindPaths);
	// StageBin::AdvanceBackdropMotions scaled to a tick, so scrolling textures move every tick
	StageBin * file = this->stageFile;
	for (UINT k = 0; k < 5; k++) {
		if (file->backdropMotions[file->animGroup][k] != NULL) {
			AdvanceMotionFrame((Motion *)file->backdropMotions[file->animGroup][k], &file->backdropFrames[file->animGroup][k], g_backdropMotionIncrements[k] * g_step, FALSE);
		}
	}
}

inline void CStage::DrawListEvent(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CStage::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x00074CB0
// Phases 0, 1 and 8 draw the stage file, 7 stores ListSorted's result in m_fZ, 17 and 18 call DrawOwnMatrix when bit
// 0x100 of GetMissionEffects is set
void CStage::DrawListDefault(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
		this->stageFile->DrawStatic();
		break;
	case eDRAWPHASE_BLENDED1:
		this->stageFile->DrawTransparent();
		break;
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = this->stageFile->ListSorted();
		break;
	case eDRAWPHASE_SORTED2:
		this->stageFile->DrawSorted();
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		if (GetMissionEffects() & eMISSIONEFFECT_STAGESHADOWS) {
			this->stageFile->DrawOwnMatrix();
		}
		break;
	}
}

inline void CStage::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
