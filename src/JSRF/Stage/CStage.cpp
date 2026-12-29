/* CStage: a loaded stage file as an action */

#include "CStage.hpp"
#include "CStageRegions.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

UINT getMissionFlags5Inverted();
void NetDoorsGuestTick(StageBin * stage);

// Address: 0x00074BD0
// Sets three flag bits (0x20810C), takes the stage file and stores its GetVisuals value in g_stageRegions
CStage::CStage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, StageBin * stageBin) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x20810C);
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
	this->collisions.header = (Collisions *)this->stageFile->GetCollisions();
	g_collisionManager.registerStageCollisions(&this->collisions);
	NetDoorsGuestTick(this->stageFile);   // the online world's Rokkaku Expo Stadium tower (NetDoors.cpp)
	this->grindPaths.header = (GrindPathGroup * *)this->stageFile->GetRails();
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
// 0x100 of getMissionFlags5Inverted is set
void CStage::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
		this->stageFile->DrawStatic();
		break;
	case 1:
		this->stageFile->DrawTransparent();
		break;
	case 7:
		this->m_fZ = this->stageFile->ListSorted();
		break;
	case 8:
		this->stageFile->DrawSorted();
		break;
	case 17:
	case 18:
		if (getMissionFlags5Inverted() & 0x100) {
			this->stageFile->DrawOwnMatrix();
		}
		break;
	}
}

inline void CStage::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
