/* The stage's graffiti tags (CSysTagManager, TagList and Tag) and the functions that spawn them */

#include <string.h>
#include "../Core/DrawDistance.hpp"
#include "CSysTagManager.hpp"
#include "../Core/CBatchBuffer.hpp" // BatchDrawRecord
#include "../../MUSASHI/MMatrix.hpp"
#include "CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"
#include "Flood.hpp"

// Graffiti of the online world (Graffiti/NetGraffiti.cpp)
int  NetGraffitiKey(UINT stageID, UINT tagIndex);
BOOL NetGraffitiPaint(int key, UINT mark, BOOL fromHardDisk, UINT * textureKey, UINT * part);
BOOL NetGraffitiShared();
BOOL NetGraffitiBare(int key, UINT mark);

// Address: 0x0003E690
CSysTagManager::CSysTagManager() {
	this->nextTagID = 1;
	for (UINT i = 0; i < 256; i++) {
		this->byID[i] = NULL;
		this->byIDTail[i] = &this->byID[i];
	}
	this->tagRoot = NULL;
	this->tagPtr = &this->tagRoot;
	this->secondTagRoot = NULL;
	this->secondTagPtr = &this->secondTagRoot;
}

inline CSysTagManager::~CSysTagManager() {
}

// Address: 0x0003EE90
// Copies a tag record of the mission file into a new CSysTagManagerChild with room for its marks, adds it to the
// lists and returns its id
UINT CSysTagManager::AddTag(TagData * binData, UINT stageId, UINT tagIndex, BOOL excludeFromTagProgress, float gStamina, DWORD targetKind, DWORD ownerActID, DWORD team) {
	UINT size = binData->markCount * (sizeof(TagMarkSource) + sizeof(TagMark)) + sizeof(CSysTagManagerChild);
	if (binData->pointsAndNormal != NULL) {
		size += sizeof(TagPointBlock) * 2;
	}
	if (binData->graffitiStopVolume != NULL) {
		size += sizeof(Volume) * 2;
	}
	if (binData->matrix != NULL) {
		size += sizeof(D3DMATRIX) * 2;
	}
	CSysTagManagerChild * tag = (CSysTagManagerChild *)operator new(size);
	memset(tag, 0, size);
	TagData * copy = &tag->bin;
	copy->volume = binData->volume;
	copy->position.x = binData->position.x;
	copy->position.y = binData->position.y;
	copy->position.z = binData->position.z;
	copy->type = binData->type;
	copy->markCount = binData->markCount;
	copy->marks = (TagMarkSource *)(copy + 1);
	for (UINT i = 0; i < copy->markCount; i++) {
		copy->marks[i] = binData->marks[i];
	}
	BYTE * cursor = (BYTE *)(copy->marks + copy->markCount);
	if (binData->pointsAndNormal != NULL) {
		copy->pointsAndNormal = (TagPointBlock *)cursor;
		memcpy(cursor, binData->pointsAndNormal, sizeof(TagPointBlock));
		cursor += sizeof(TagPointBlock);
	}
	if (binData->graffitiStopVolume != NULL) {
		copy->graffitiStopVolume = (Volume *)cursor;
		memcpy(cursor, binData->graffitiStopVolume, sizeof(Volume));
		cursor += sizeof(Volume);
	}
	if (binData->matrix != NULL) {
		copy->matrix = (D3DMATRIX *)cursor;
		memcpy(cursor, binData->matrix, sizeof(D3DMATRIX));
		cursor += sizeof(D3DMATRIX);
	}
	tag->marks = (TagMark *)cursor;
	tag->stageID = stageId;
	tag->data = copy;
	tag->tagIndex = tagIndex;
	cursor += copy->markCount * sizeof(TagMark);
	tag->GMarkCnt = copy->markCount;
	tag->id = this->nextTagID << 4;
	tag->active = TRUE;
	tag->type = copy->type;
	tag->excludeFromTagProgress = excludeFromTagProgress;
	tag->stamina = gStamina * 60.0f;
	tag->targetKind = targetKind;
	tag->maxStamina = gStamina * 60.0f;
	tag->team = team;
	tag->ownerActID = ownerActID;
	tag->isGraffitiStop = 0;
	tag->ownerPlayer = -1;
	tag->graffitiWarsOwner = -1;
	if (stageId == -1 || tagIndex == -1) {
		tag->frontTagState = -1;
		tag->backTagState = -1;
	} else {
		tag->frontTagState = g_SaveData.GetTagState(stageId, tagIndex, 0);
		tag->backTagState = g_SaveData.GetTagState(tag->stageID, tag->tagIndex, 1);
	}
	tag->delayedFrontTagState = tag->frontTagState;
	tag->rivalOwners = -1;
	tag->delayedBackTagState = tag->backTagState;
	for (UINT i = 0; i < tag->GMarkCnt; i++) {
		tag->marks[i].paintFade = 0.0f;
		tag->marks[i].unused_0xAC = 0;
		tag->marks[i].unused_0xB0 = 0;
		tag->marks[i].unused_0xB4 = 0;
	}
	if (binData->pointsAndNormal != NULL) {
		tag->transformedPoints = (TagPointBlock *)cursor;
		cursor += 80;
	}
	if (binData->graffitiStopVolume != NULL) {
		tag->graffitiStopVolume = (Volume *)cursor;
		cursor += 144;
	}
	if (binData->matrix != NULL) {
		tag->transformedMatrix = (D3DMATRIX *)cursor;
	}
	UINT bucket = tag->id & 0xFF;
	*this->byIDTail[bucket] = tag;
	tag->prevByID = this->byIDTail[bucket];
	this->byIDTail[bucket] = &tag->nextByID;
	tag->nextByID = NULL;
	*this->tagPtr = tag;
	tag->prevNext = this->tagPtr;
	this->tagPtr = &tag->next;
	tag->next = NULL;
	*this->secondTagPtr = tag;
	tag->secondTagPrevNext = this->secondTagPtr;
	this->secondTagPtr = &tag->secondTagNext;
	tag->secondTagNext = NULL;
	this->TransformTag(tag);
	this->nextTagID++;
	return tag->id;
}

// Address: 0x0003F280
// Writes the tag's states to the save data and removes it from the lists
void CSysTagManager::RemoveTag(UINT id) {
	CSysTagManagerChild * tag = this->FindTag(id);
	if (tag != NULL) {
		if (tag->stageID != -1 && tag->tagIndex != -1) {
			g_SaveData.SetTagState(tag->stageID, tag->tagIndex, 0, tag->frontTagState);
			g_SaveData.SetTagState(tag->stageID, tag->tagIndex, 1, tag->backTagState);
		}
		if (tag->prevByID != NULL) {
			*tag->prevByID = tag->nextByID;
			if (tag->nextByID != NULL) {
				tag->nextByID->prevByID = tag->prevByID;
			} else {
				this->byIDTail[id & 0xFF] = tag->prevByID;
			}
		}
		if (tag->prevNext != NULL) {
			*tag->prevNext = tag->next;
			if (tag->next != NULL) {
				tag->next->prevNext = tag->prevNext;
			} else {
				this->tagPtr = tag->prevNext;
			}
		}
		if (tag->secondTagPrevNext != NULL) {
			*tag->secondTagPrevNext = tag->secondTagNext;
			if (tag->secondTagNext != NULL) {
				tag->secondTagNext->secondTagPrevNext = tag->secondTagPrevNext;
				operator delete(tag);
				return;
			}
			this->secondTagPtr = tag->secondTagPrevNext;
		}
		operator delete(tag);
	}
}

// Address: 0x0003F3D0
void CSysTagManager::RefreshTag(UINT id) {
	CSysTagManagerChild * tag = this->FindTag(id);
	if (tag != NULL) {
		this->TransformTag(tag);
	}
}

// Address: 0x0003F410
void CSysTagManager::SetTagActive(UINT id, BOOL active) {
	CSysTagManagerChild * tag = this->FindTag(id);
	if (tag != NULL) {
		tag->active = active;
	}
}

// Address: 0x0003F450
inline BOOL CSysTagManager::IsTagActive(UINT id) {
	CSysTagManagerChild * tag = this->FindTag(id);
	if (tag == NULL) {
		return FALSE;
	}
	return tag->active;
}

// Address: 0x0003F490
void CSysTagManager::SetTagPosition(UINT id, D3DVECTOR * position) {
	CSysTagManagerChild * tag = this->FindTag(id);
	if (tag != NULL) {
		tag->position = *position;
	}
}

// Address: 0x0003E6F0
void CSysTagManager::AddTagQuery(TagQuery * query) {
	*this->queryPtr = query;
	this->queryPtr = &query->next;
	query->tagID = 0;
	query->atGraffitiStop = 0;
	query->next = NULL;
}

// Address: 0x0003E720
inline CSysTagManagerChild * CSysTagManager::FindTag(UINT id) {
	UINT idx = id & 0xFF;
	CSysTagManagerChild * tag = this->byID[idx];
	while (tag != NULL) {
		if (tag->id == id) {
			return tag;
		}
		tag = tag->nextByID;
	}
	return NULL;
}

// Address: 0x0003E750
CSysTagManagerChild * CSysTagManager::getTagList() {
	return this->tagRoot;
}

// Address: 0x0003E760
int CSysTagManager::getTotalTagCount() {
	int ret = 0;
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->excludeFromTagProgress == 0 && tag->tagIndex >= 3) {
			ret++;
		}
	}
	return ret;
}

// Address: 0x0003E7A0
UINT CSysTagManager::getFinishedTagCount(BOOL delayed) {
	UINT tagCnt = 0;
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->excludeFromTagProgress == 0 && tag->tagIndex >= 3) {
			UINT marksTotal = tag->GMarkCnt;
			UINT marksPainted;
			for (marksPainted = 0; marksPainted < marksTotal; marksPainted++) {
				UINT state = ((delayed != 0 ? tag->delayedFrontTagState : tag->frontTagState) >> marksPainted * 3) & 7;
				// the same test twice: with one it compiles differently
				if (state == eMARK_UNPAINTED || state == eMARK_UNPAINTED) {
					break;
				}
			}
			if (marksPainted >= tag->GMarkCnt) {
				tagCnt++;
			}
		}
	}
	return tagCnt;
}

// Address: 0x0003E830
UINT CSysTagManager::countTagsByPlayer(UINT playerIndex, UINT unused) {
	UINT cnt = 0;
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->excludeFromTagProgress == 0 && tag->tagIndex >= 3 && tag->ownerPlayer == playerIndex) {
			cnt++;
		}
	}
	return cnt;
}

// Address: 0x0003E870
int CSysTagManager::getGraffitiWarsScore(UINT player) {
	int score = 0;
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->excludeFromTagProgress == 0 && tag->tagIndex >= 3 && tag->graffitiWarsOwner == player) {
			score++;
		}
	}
	return score;
}

// Address: 0x0003E8B0
BOOL CSysTagManager::allTagsFinished(BOOL delayed) {
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->excludeFromTagProgress == 0 && tag->tagIndex >= 3) {
			UINT marksTotal = tag->GMarkCnt;
			UINT marksPainted;
			for (marksPainted = 0; marksPainted < marksTotal; marksPainted++) {
				UINT state = ((delayed != 0 ? tag->delayedFrontTagState : tag->frontTagState) >> marksPainted * 3) & 7;
				// the same test twice: with one it compiles differently
				if (state == eMARK_UNPAINTED || state == eMARK_UNPAINTED) {
					break;
				}
			}
			if (marksPainted < tag->GMarkCnt) {
				return FALSE;
			}
		}
	}
	return TRUE;
}

// Address: 0x0003E930
void CSysTagManager::updateSaveDataTagState() {
	for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
		if (tag->stageID != -1 && tag->tagIndex != -1) {
			g_SaveData.SetTagState(tag->stageID, tag->tagIndex, 0, tag->frontTagState);
			g_SaveData.SetTagState(tag->stageID, tag->tagIndex, 1, tag->backTagState);
		}
	}
}

// Address: 0x0003E9A0
void CSysTagManager::ClearQueries() {
	this->queryRoot = NULL;
	this->queryPtr = &this->queryRoot;
}

// Address: 0x0003E9C0
extern "C" int HostNetInEvent(void);   // host/online.cpp

void CSysTagManager::RunQueries() {
	for (TagQuery * query = this->queryRoot; query != NULL; query = query->next) {
		// Online, in a Tagger's Tag (Player/NetGhost.cpp), the tag on a player's back must win over a wall's tag at
		// the same place. During any online event the stage's own tags can't be sprayed.
		BOOL hit = FALSE, event = HostNetInEvent();
		for (CSysTagManagerChild * tag = this->tagRoot; tag != NULL; tag = tag->next) {
			if (event && !tag->excludeFromTagProgress) continue;
			if (tag->ownerActID != query->ownerActID) {
				if (tag->isGraffitiStop != 0 && tag->active == 0) {
					if (tag->graffitiStopVolume != NULL && IsInVolume(&query->position, tag->graffitiStopVolume)) {
						query->atGraffitiStop = 1;
						query->tagID = tag->id;
					}
				}
				if (tag->active != 0) {
					if (IsInVolume(&query->position, &tag->volume)) {
						if (!hit) query->tagID = tag->id;
						hit = TRUE;
						if (!tag->excludeFromTagProgress) continue;
						query->tagID = tag->id;
						break;
					}
				}
			}
		}
	}
}

// Address: 0x0003EA80
void CSysTagManager::TransformTag(CSysTagManagerChild * tag) {
	TagData * data = tag->data;
	TransformVolume(&tag->volume, &data->volume);
	for (UINT i = 0; i < tag->GMarkCnt; i++) {
		TransformVolume(&tag->marks[i].volume, &data->marks[i].volume);
		TransformVertex(&tag->marks[i].position, &data->marks[i].position);
		TransformVertex(&tag->marks[i].cameraPosition, &data->marks[i].cameraPosition);
	}
	if (tag->transformedPoints != NULL) {
		UINT i = 0;
		do {
			TransformVertex(&tag->transformedPoints->points[i], &data->pointsAndNormal->points[i]);
			i++;
		} while (i < 5);
		TransformNormal(&tag->transformedPoints->normal, &data->pointsAndNormal->normal);
	}
	if (tag->graffitiStopVolume != NULL) {
		TransformVolume(tag->graffitiStopVolume, data->graffitiStopVolume);
	}
	if (tag->transformedMatrix != NULL) {
		PushMatrix();
		MultiMatrix(data->matrix);
		StoreMatrix(tag->transformedMatrix);
		PopMatrix();
	}
}

// Address: 0x0003F4E0
Tag::Tag(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, UINT mssnID, UINT stageID, UINT tagIndex, TagData * binData) :
	CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_BLENDED2);
	this->mssnID = mssnID;
	this->stageID = stageID;
	this->tagIndex = tagIndex;
	this->binData = binData;
	this->mode = MODE_OFF;
	this->managerTagId = g_lpTagManager.AddTag(binData, stageID, tagIndex, 0, 0.0f, eTAGTARGET_STAGE, -1, -1);
	this->statePlayer = g_SaveData.GetTagState(this->stageID, this->tagIndex, 0);
	this->stateRival = g_SaveData.GetTagState(this->stageID, this->tagIndex, 1);
	this->regionHandle = g_stageRegions.FindRegion(&binData->position, -1);
	this->miscFiles[0] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 6);
	this->miscFiles[1] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 7);
	this->miscFiles[2] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 8);
	this->miscFiles[3] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 9);
	this->miscFiles[4] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 10);
	this->miscFiles[5] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 8);
	this->miscFile7 = FileGet(eFILETYPE_MISC, 0, eMISCDATA_MOTION, 4);
	this->miscFile7Frame = 0.0f;
	this->mssnDatData1 = (MissionDatRecordHead *)FileGet(eFILETYPE_MISSIONDAT, this->mssnID, 0, this->binData->idInMssnDat);
	this->mssnDatData2 = (BatchDrawRecord *)FileGet(eFILETYPE_MISSIONDAT, this->mssnID, 1, this->binData->idInMssnDat);
	if (this->mssnDatData1 != NULL) {
		this->texture.count = 1;
		switch (this->mssnDatData1->type) {
		case eTAGTYPE_SS:
		case eTAGTYPE_S:
		case eTAGTYPE_M:
		case eTAGTYPE_L:
			this->texture.key = (UINT)(size_t)FileGet(eFILETYPE_MISC, 0, eMISCDATA_TEXTURE, 257);
			break;
		case eTAGTYPE_XL:
			this->texture.key = (UINT)(size_t)FileGet(eFILETYPE_MISC, 0, eMISCDATA_TEXTURE, 256);
			break;
		case eTAGTYPE_GRAFFITISTOP:
			this->texture.key = (UINT)(size_t)FileGet(eFILETYPE_MISC, 0, eMISCDATA_TEXTURE, 1);
			break;
		}		if (this->mssnDatData2 != NULL) {
			this->mssnDatData2->texture = &this->texture;
		}
	}
	CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
	for (UINT i = 0; i < tag->GMarkCnt; i++) {
		if (((tag->frontTagState >> i * 3) & 7) != eMARK_UNPAINTED) {
			tag->marks[i].paintFade = 1.5f;
		}
	}
	this->viewCount = 0;
	this->effectHandle = -1;
}

// Address: 0x0003F760
Tag::~Tag() {
	g_lpTagManager.RemoveTag(this->managerTagId);
	if (this->effectHandle >= 0) {
		CEffectManager * act = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (act != NULL) {
			act->StopEmission(this->effectHandle);
		}
	}
}

// Address: 0x0003FEC0
void Tag::Exec0Default() {
	TICK_EVERY(this);
	// The marker's animation and the fades move every tick. Tag manager updates and mark states are read on the 60 Hz
	// frame.
	AdvanceMotionFrame((Motion *)this->miscFile7, &this->miscFile7Frame, 0.5f * g_step, 0);
	switch (this->mode) {
	case MODE_OFF:
		if (g_frame) {
			g_lpTagManager.SetTagActive(this->managerTagId, 0);
		}
		break;
	case MODE_PAINT: {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
		UINT total = tag->GMarkCnt;
		UINT i;
		CSysTagManagerChild * other;
		if (g_frame) {
			// Online, marks other players sprayed can be sprayed over like empty ones, except on save points (type
			// 5), which are each player's own (NetGraffiti.cpp)
			BOOL shared = NetGraffitiShared() && this->mssnDatData1->type != 5;
			for (i = 0; i < total; i++) {
				if ((tag->frontTagState & (7 << i * 3)) == (7 << i * 3)) {
					break;
				}
				if (shared && (tag->frontTagState & (7 << i * 3)) != 0) {
					break;
				}
			}
			if (i < tag->GMarkCnt) {
				other = g_lpTagManager.FindTag(this->managerTagId);
				if (other != NULL) {
					other->active = 1;
				}
			} else {
				other = g_lpTagManager.FindTag(this->managerTagId);
				if (other != NULL) {
					other->active = 0;
				}
			}
			// players in an online event can't spray the stage's tags and don't see their markers
			if (HostNetInEvent() && (other = g_lpTagManager.FindTag(this->managerTagId)) != NULL) other->active = 0;
		}
		for (i = 0; i < tag->GMarkCnt; i++) {
			if (((tag->frontTagState >> i * 3) & 7) != eMARK_UNPAINTED) {
				float * p = &tag->marks[i].paintFade;
				if (*p < 1.5f) {
					*p = *p + 0.05f * g_step;
				}
				if (tag->marks[i].paintFade > 1.5f) {
					tag->marks[i].paintFade = 1.5f;
				}
			}
		}
		if (g_frame && this->mssnDatData1->type == eTAGTYPE_GRAFFITISTOP) {
			other = g_lpTagManager.FindTag(this->managerTagId);
			if (other != NULL) {
				other->isGraffitiStop = 1;
			}
		}
		if (tag->isGraffitiStop != 0 && tag->active == 0 && tag->transformedMatrix != NULL && !HostNetInEvent()) {
			CEffectManager * act = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (act != NULL) {
				D3DVECTOR position;
				D3DVECTOR normal;
				D3DVECTOR up;
				PushIdentityMatrix();
				LoadMatrix(tag->transformedMatrix);
				TransformVertex(&position, NULL);
				up.x = 0.0f;
				up.y = 1.0f;
				up.z = 0.0f;
				TransformNormal(&normal, &up);
				if (this->effectHandle < 0) {
					this->effectHandle = act->CreateEffect(eEFFECT_GRAFFITISTOP, &position, &normal);
				}
				PopMatrix();
				this->UpdateViews();
				return;
			}
		}
		break;
	}
	case MODE_CHANGE_HANDS: {
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
		UINT i;
		for (i = 0; g_frame && i < tag->GMarkCnt; i++) {
			UINT state = (UINT)this->statePlayer >> i * 3 & 7;
			if ((tag->frontTagState >> i * 3 & 7) != state) {
				tag->backTagState = ~(7 << i * 3) & tag->backTagState | state << i * 3;
				tag->marks[i].paintFade = 0.0f;
			}
		}
		for (i = 0; i < tag->GMarkCnt; i++) {
			if (((tag->frontTagState >> i * 3) & 7) != eMARK_UNPAINTED) {
				float * p = &tag->marks[i].paintFade;
				if (*p < 1.5f) {
					*p = *p + 0.05f * g_step;
				}
				if (tag->marks[i].paintFade > 1.5f) {
					tag->marks[i].paintFade = 1.5f;
				}
			}
		}
		if (g_frame) {
			this->statePlayer = tag->frontTagState;
			this->stateRival = tag->backTagState;
		}
		break;
	}
	}
	this->UpdateViews();
}

// Address: 0x000402C0
void Tag::DrawListDefault(unsigned phase) {
	if (g_stageRegions.IsVisible(this->regionHandle) != 0) {
		if (phase == eDRAWPHASE_OPAQUE1) {
			this->RegisterView();
		}
		this->DrawPaint(phase);
	}
}

// Address: 0x00040300
void Tag::DrawListEvent(unsigned phase) {
	if (g_stageRegions.IsVisible(this->regionHandle) != 0) {
		this->DrawPaint(phase);
	}
}

// Address: 0x0003EBC0
void Tag::RegisterView() {
	UINT count = this->viewCount;
	UINT i = 0;
	if (count > 0) {
		for (; i < this->viewCount; i++) {
			if (this->views[i].actID == g_lpActMan->m_CurrentDrawActID) {
				TagView * view = &this->views[i];
				if (view != NULL) {
					view->distance = vDist(&g_lpActMan->m_pCurrentDraw->cameraPosition, &this->binData->position);
					return;
				}
				break;
			}
		}
	}
	if (count < 4) {
		this->views[count].active = TRUE;
		this->views[this->viewCount].actID = g_lpActMan->m_CurrentDrawActID;
		this->views[this->viewCount].playerIndex = g_lpActMan->m_CurrentDrawViewIndex;
		this->views[this->viewCount].fade = 0.0f;
		this->views[this->viewCount].distance = 1000.0f;
		CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
		for (i = 0; i < tag->GMarkCnt; i++) {
			if (((tag->frontTagState >> i * 3) & 7) != eMARK_UNPAINTED) {
				this->views[this->viewCount].marks[i] = 0.0f;
			} else {
				this->views[this->viewCount].marks[i] = 1.0f;
			}
		}
		this->viewCount++;
	}
}

// Address: 0x0003F7F0
// Updates the camera views, then removes the inactive ones
void Tag::UpdateViews() {
	UINT kept = 0;
	UINT i;
	for (i = 0; i < this->viewCount; i++) {
		TagView * view = &this->views[i];
		if (g_lpTagManager.IsTagActive(this->managerTagId)) {
			view->active = TRUE;
			if (view->distance < 200.0f * DrawScale()) {
				view->fade += (1.0f / 30.0f) * g_step;
				if (view->fade > 1.0f) {
					view->fade = 1.0f;
				}
			} else {
				view->fade -= (1.0f / 30.0f) * g_step;
				if (view->fade < 0.0f) {
					view->fade = 0.0f;
				}
			}
			CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
			for (UINT j = 0; j < tag->GMarkCnt; j++) {
				if (((tag->frontTagState >> j * 3) & 7) != view->playerIndex) {
					view->marks[j] = 1.0f;
				} else {
					if (view->marks[j] > 0.0f) {
						view->marks[j] -= (1.0f / 30.0f) * g_step;
					}
					if (view->marks[j] < 0.0f) {
						view->marks[j] = 0.0f;
					}
				}
			}
		}
	}
	for (i = 0; i < this->viewCount; i++) {
		if (this->views[kept].active != 0) {
			kept++;
		} else {
			for (UINT k = kept; k < this->viewCount - 1; k++) {
				this->views[k] = this->views[k + 1];
			}
		}
	}
	this->viewCount = kept;
}

// Address: 0x0003F9E0
// Draws the tag's paint (phase 6): writes every mark's state to the mission data record, then draws the tag's model
// for the marks of every camera view
void Tag::DrawPaint(UINT phase) {
	if (phase != eDRAWPHASE_BLENDED2) {
		return;
	}
	CSysTagManagerChild * tag = g_lpTagManager.FindTag(this->managerTagId);
	if (tag != NULL) {
		if ((tag->frontTagState != -1 || tag->backTagState != -1) && this->mssnDatData2 != NULL && this->mssnDatData1 != NULL) {
			// Other online players' marks are drawn from their own textures (Graffiti/NetGraffiti.cpp), one draw per
			// texture with all other marks hidden. The game's own texture goes first, with the paint underneath (the
			// back state).
			UINT ownKey = this->texture.key;
			UINT otherKey[11];
			UINT otherPart[11];
			UINT others = 0;
			int key = NetGraffitiKey(this->stageID, this->tagIndex);
			for (UINT i = 0; i < tag->GMarkCnt; i++) {
				float level;
				UINT state = (tag->frontTagState >> i * 3) & 7;
				otherKey[i] = 0;
				// online, a wall nobody sprayed is bare, whatever the story's mission painted on it
				BOOL bare = this->mssnDatData1->type < 5 && NetGraffitiBare(key, i);
				if (state == eMARK_UNPAINTED || (bare && state != 0)) {
					this->mssnDatData2->paintFades[i][1] = 0.0f;
					this->mssnDatData2->paintStates[i][1] = 1.75f;
				} else if (this->mssnDatData1->type < 5 && NetGraffitiPaint(key, i, this->mssnDatData1->type == 4, &otherKey[i], &otherPart[i])) {
					this->mssnDatData2->paintFades[i][1] = 0.0f;
					this->mssnDatData2->paintStates[i][1] = 1.75f;
					others++;
				} else {
					this->mssnDatData2->paintFades[i][1] = tag->marks[i].paintFade;
					level = (float)state * 0.25f;
					this->mssnDatData2->paintStates[i][1] = level;
				}
				state = (tag->backTagState >> i * 3) & 7;
				if (state == eMARK_UNPAINTED || (this->mssnDatData1->type < 5 && NetGraffitiShared())) {
					this->mssnDatData2->paintFades[i][0] = 0.0f;
					this->mssnDatData2->paintStates[i][0] = 1.75f;
				} else {
					this->mssnDatData2->paintFades[i][0] = 1.5f;
					level = (float)state * 0.25f;
					this->mssnDatData2->paintStates[i][0] = level;
				}
			}
			PushMatrix();
			MultiMatrix(&this->mssnDatData1->matrix);
			this->mssnDatData2->DrawBatch();
			while (others > 0) {
				UINT drawn = 0;
				for (UINT i = 0; i < tag->GMarkCnt; i++) {
					this->mssnDatData2->paintFades[i][0] = 0.0f;
					this->mssnDatData2->paintStates[i][0] = 1.75f;
					this->mssnDatData2->paintFades[i][1] = 0.0f;
					this->mssnDatData2->paintStates[i][1] = 1.75f;
					if (otherKey[i] != 0 && (drawn == 0 || otherKey[i] == drawn)) {
						drawn = otherKey[i];
						otherKey[i] = 0;
						others--;
						this->mssnDatData2->paintFades[i][1] = tag->marks[i].paintFade;
						this->mssnDatData2->paintStates[i][1] = (float)otherPart[i] * 0.25f;
					}
				}
				this->texture.key = drawn;
				this->mssnDatData2->DrawBatch();
			}
			this->texture.key = ownKey;
			PopMatrix();
		}
	}
	SET_LIGHTING(TRUE);
	if (g_lpTagManager.IsTagActive(this->managerTagId)) {
		TagView * view = NULL;
		for (UINT i = 0; i < this->viewCount; i++) {
			if (this->views[i].actID == g_lpActMan->m_CurrentDrawActID) {
				view = &this->views[i];
				break;
			}
		}
		if (view != NULL) {
			tag = g_lpTagManager.FindTag(this->managerTagId);
			if (tag != NULL) {
				if (view->fade != 0.0f) {
					for (UINT j = 0; j < tag->GMarkCnt; j++) {
						if (view->marks[j] > 0.0f) {
							D3DVECTOR position;
							position.x = (this->binData->marks[j].position.x - this->binData->position.x) * view->fade + this->binData->position.x;
							position.y = (this->binData->marks[j].position.y - this->binData->position.y) * view->fade + this->binData->position.y;
							position.z = (this->binData->marks[j].position.z - this->binData->position.z) * view->fade + this->binData->position.z;
							PushMatrix();
							TranslateCoord(&position);
							IdentityRotate();
							this->miscFiles[this->mssnDatData1->type]->alphaOverride = view->marks[j];
							this->miscFiles[this->mssnDatData1->type]->Draw((Motion *)this->miscFile7, this->miscFile7Frame);
							PopMatrix();
						}
					}
				} else {
					UINT unpainted = 0;
					for (UINT j = 0; j < tag->GMarkCnt; j++) {
						if (view->marks[j] == 1.0f) {
							unpainted++;
						}
					}
					if (unpainted > 0) {
						PushMatrix();
						TranslateCoord(&this->binData->position);
						IdentityRotate();
						this->miscFiles[this->mssnDatData1->type]->Draw((Motion *)this->miscFile7, this->miscFile7Frame);
						PopMatrix();
					}
				}
			}
		}
	}
	SET_LIGHTING(FALSE);
}

// Address: 0x00040330
TagList::TagList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, UINT mssnID, UINT stageID, MssnBinTagList * mssnBinTagList) :
	CActBase(lpParent, ActID, Flags) {
	this->missionID = mssnID;
	this->stageID = stageID;
	this->mssnBinTagList = mssnBinTagList;
	this->len = mssnBinTagList->count;
	this->tags = new TagMeta[this->len];
	for (UINT i = 0; i < this->len; i++) {
		switch (this->mssnBinTagList->tags[i].kind) {
		case MssnBinTag::KIND_TAG:
			this->tags[i].kind = MssnBinTag::KIND_TAG;
			this->tags[i].actID = allocateTag(this, this->missionID, this->stageID, this->mssnBinTagList->tags[i].tagIndex, this->mssnBinTagList->tags[i].data);
			break;
		case MssnBinTag::KIND_STAGEOBJECT: {
			CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
			if (manager != NULL) {
				TagData * data = this->mssnBinTagList->tags[i].data;
				this->tags[i].kind = MssnBinTag::KIND_STAGEOBJECT;
				this->tags[i].actID = manager->SpawnFromRecord((StageObjectSpawn *)&data, this->stageID, this->mssnBinTagList->tags[i].tagIndex, -1);
			}
			break;
		}
		case MssnBinTag::KIND_STAGEOBJECT2: {
			CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
			if (manager != NULL) {
				TagData * data = this->mssnBinTagList->tags[i].data;
				this->tags[i].kind = MssnBinTag::KIND_STAGEOBJECT2;
				this->tags[i].actID = manager->SpawnFromRecord((StageObjectSpawn *)&data, this->stageID, this->mssnBinTagList->tags[i].tagIndex, -1);
			}
			break;
		}
		}
	}
}

// Address: 0x0003ED40
TagList::~TagList() {
	if (this->tags != NULL) {
		delete[] this->tags;
	}
}

// Address: 0x0003EDA0
void TagList::SetMode(UINT val) {
	for (UINT i = 0; i < this->len; i++) {
		if (this->tags[i].kind == MssnBinTag::KIND_TAG) {
			Tag * tag = (Tag *)g_lpActMan->GetAction(this->tags[i].actID);
			if (tag != NULL) {
				tag->mode = val;
			}
		}
	}
}

// Address: 0x0003FE20
eACTID allocateTag(CActBase * parent, UINT mssnID, UINT stageID, UINT tagIndex, TagData * binData) {
	eACTID ActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_TAG_MIN, eACTID_TAG_MAX);
	if (!FloodedTag(tagIndex)) new Tag(parent, ActID, eFLAGLIST_MISSION, mssnID, stageID, tagIndex, binData);
	return ActID;
}

// Address: 0x0003EDF0
void SetTagListMode(eACTID TagListActID, UINT Value) {
	TagList * list = (TagList *)g_lpActMan->GetAction(TagListActID);
	if (list != NULL) {
		list->SetMode(Value);
	}
}

// Address: 0x000404C0
eACTID spawnTags(CMission * mssn, UINT mssnID, UINT stageID, MssnBinTagList * mssnBinTagList) {
	eACTID ActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_TAG_MIN, eACTID_TAG_MAX);
	new TagList((CActBase *)mssn, ActID, eACTFLAG_NONE, mssnID, stageID, mssnBinTagList);
	return ActID;
}

// Address: 0x0018AD80
// Address: 0x0018C9B0
// Address: 0x002314B0
CSysTagManager g_lpTagManager;
