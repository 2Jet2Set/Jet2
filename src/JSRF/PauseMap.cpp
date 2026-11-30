/* JSRF Decompilation: JSRF/PauseMap.cpp
Object 0x00113C40-0x00114FCF: the action CPauseMap (vtable 0x001D2B28, 16 slots), the map of
the pause screen.

Evidence for the edges. tools/objects.py proposed 0x00113C20 and 0x00114B66 as starts; neither
is one.
  - 0x00113C20 is the scalar deleting destructor of CPinPanel (vtable 0x001D2AE8 slot 0, it
    calls ~CPinPanel at 0x00113700), the last function of that class; the class pattern in
    this stretch is destructor, methods, constructor, scalar deleting destructor. The destructor
    of this class is 0x00113C40 (it stores the vtable 0x001D2B28), its constructor 0x00114250,
    its deleting destructor 0x001145D0 (slot 0).
  - 0x00114B66 is the jump table case block of DrawListCoveredPause (0x00114A80, slot 9); the
    function is 0x00114A80-0x00114F86 and its jump tables follow at 0x00114F90.
  - 0x00114FD0 stores the vtable 0x001D2B68 and calls ~CActBase: the destructor of the next
    class (CPausePage).
  - 0x00113CD0 (slot 1) is shared by this class and by CPinPanel and CCharacterPortraits (their
    slot 1 points here too): identical bodies folded by the linker.
The slots 4 and 10 are inline calls of Exec0Default (0x000AECC0), slot 12 is an empty body
(0x00011C80); slots 7 and 9 are this class's.

Layout. match.py reports this unit as disordered: compiled alone, VC7 emits the first
destructor of the unit (with the scalar deleting destructor) last, where the original has
the destructor first and the constructor with its deleting destructor in the middle (the
pattern of every class of this stretch: destructor, methods, constructor, deleting
destructor). The original source order is the one used here, so the unit probably belongs to a
larger translation unit that has an earlier vtable-storing function, most likely the panels
before it (MissionMap).

Idioms found here (the matching functions show them).
  - Scale(this->scale, this->scale, this->scale) with three loads, not a local float: the local
    gets a stack home that the original does not have.
  - A vector or array that is written field by field and then passed by address must be declared
    at function scope (not in the loop) for the loads of pointers in front of it to be repeated.
  - A vector of three components whose y is never read still has all three slots (DrawPath).
*/

#include "PauseMap.hpp"
#include "Files.hpp"

// Address: 0x00114250
// Status: matching
// Looks up the 0x1167 object (the map deletes itself without it), then takes the camera of the
// stage from the tables, loads the map file of the stage and its markers, starts the effect
// CEffectModel that belongs to it and scales the markers by how high the camera of the stage
// sits relative to the first stage. A mission with a pin of kind 4 has a path of points
// (the number of points by stage, the points in a map file).
CPauseMap::CPauseMap(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167);
	if (owner == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	this->map = NULL;
	this->stageNumber = StageIndex(owner->stageId);
	UINT variant;
	if (owner->stageId != 0x40003) {
		variant = owner->variant;
	} else {
		variant = 2;
	}
	this->position.x = g_stageCameraPositions[this->stageNumber].x;
	this->position.y = g_stageCameraPositions[this->stageNumber].y;
	this->position.z = g_stageCameraPositions[this->stageNumber].z;
	this->target.x = g_stageCameraTargets[this->stageNumber].x;
	this->target.y = g_stageCameraTargets[this->stageNumber].y;
	this->target.z = g_stageCameraTargets[this->stageNumber].z;
	this->angles[0] = (int)(g_stageCameraAngles[this->stageNumber].x * (65536.0f / 360.0f));
	this->angles[1] = (int)(g_stageCameraAngles[this->stageNumber].y * (65536.0f / 360.0f));
	this->angles[2] = (int)(g_stageCameraAngles[this->stageNumber].z * (65536.0f / 360.0f));
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 42.0f;
	this->spare1_MAYBE = 0;
	this->spare2_MAYBE = 0;
	this->fade = 0.0f;
	this->fadeStep = 1.0f;
	this->tiltX = 0.0f;
	this->tiltY = 0.0f;
	this->tiltZ_MAYBE = 0.0f;
	this->map = (Progress *)FileGet(eFILETYPE_MAP, owner->file, 1, variant + 2);
	if (this->map != NULL) {
		this->map->flags &= ~1;
		this->map->flags |= 1;
	}
	for (int i = 0; i < 12; i++) {
		this->sprites[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6C + i);
		this->sprites[i]->flags &= ~1;
		this->sprites[i]->flags |= 1;
	}
	for (int i = 12; i < 35; i++) {
		this->sprites[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xB2 + i);
		if (this->sprites[i] != NULL) {
			this->sprites[i]->flags &= ~1;
			this->sprites[i]->flags |= 1;
		}
	}
	this->childId = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
	new CEffectModel(owner, this->childId, (eACTFLAG)0x100, this->stageNumber + 0xF, NULL, 0x80000000, -1);
	this->m_dwZSort = 0x15;
	this->scale = (1.0f - ((g_stageCameraPositions[2].z - g_stageCameraTargets[2].z) - (g_stageCameraPositions[this->stageNumber].z - g_stageCameraTargets[this->stageNumber].z)) * 0.014f) * 0.7f;
	this->hasPath = FALSE;
	PauseOptions * settings = owner->pauseOptions;
	this->pathTick = 0;
	this->pathCount = 0;
	this->pathIndex = 0;
	this->path = NULL;
	if (settings != NULL) {
		for (UINT i = 0; i < settings->mapObjectCnt; i++) {
			if (settings->mapObjects[i].type == 4) {
				this->hasPath = TRUE;
				this->pathCount = g_stagePathCounts[this->stageNumber];
				this->path = (D3DVECTOR *)FileGet(eFILETYPE_MAP, owner->file, 3, variant + 1);
				break;
			}
		}
	}
}

// 0x001145D0 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x00113C40
// Status: matching
// Deletes the effect of the map with it.
CPauseMap::~CPauseMap() {
	if (g_lpActMan->GetAction(this->childId) != NULL) {
		CActBase * child = g_lpActMan->GetAction(this->childId);
		if (child != NULL) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
	}
}

// Address: 0x00113CD0
// Status: matching
// Deletes the map (and its children) when the 0x1167 object is gone.
void CPauseMap::Exec0Default() {
	if (g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167) == NULL && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x00113D00
// Status: matching
// The mark loop is a plain for loop that writes the 3-bit mask out (a mask variable or a
// stepped bit offset swaps the operands of the and), and the test after it rereads GMarkCnt
// (with the local total VC7 knows the loop exit and skips the test).
// Draws the marker (sprite 0) of every tag that still has an unpainted mark; the original
// tests the exclusion flag of the tag, which the map of a running mission does not.
void CPauseMap::DrawTagMarkers() {
	D3DVECTOR v;
	CSysTagManagerChild * tag = g_lpTagManager.getTagList();
	if (tag != NULL) do {
		if (tag->active != 0 && tag->excludeFromTagProgress == 0) {
			UINT total = tag->GMarkCnt;
			UINT painted;
			for (painted = 0; painted < total; painted++) {
				if ((tag->frontTagState & (7 << (painted * 3))) == (7 << (painted * 3))) break;
			}
			if (painted < tag->GMarkCnt) {
				PushMatrix();
				v.x = tag->data->position.x * 0.01f;
				v.y = tag->data->position.y * 0.01f;
				v.z = tag->data->position.z * 0.01f;
				SetTranslateTransformedCoord(&v.x);
				Scale(this->scale, this->scale, this->scale);
				if (this->sprites[0] != NULL) this->sprites[0]->Draw(NULL, 0.0f);
				PopMatrix();
			}
		}
		tag = tag->next;
	} while (tag != NULL);
}

// Address: 0x00113E00
// Status: matching
// Draws sprite 7 at every placement of every talk character.
void CPauseMap::DrawTalkMarkers() {
	for (TalkCharacterNode * character = (TalkCharacterNode *)((DWORDGetters *)&g_talkRegistry)->GetFirstDWORDMember(); character != NULL; character = character->next) {
		for (UINT i = 0; i < character->entryCount; i++) {
			PushMatrix();
			Scale(0.01f, 0.01f, 0.01f);
			MultiMatrix(((TalkEntry *)character->entries)[i].matrix);
			Scale(this->scale, this->scale, this->scale);
			if (this->sprites[7] != NULL) this->sprites[7]->Draw(NULL, 0.0f);
			PopMatrix();
		}
	}
}

// The heading from one point to another, in 16-bit angles; folded into the
// identical CMissionMap::HeadingBetween (0x00111BD0).
int CPauseMap::HeadingBetween(float * from, float * to) {
	float d[3];
	d[0] = to[0] - from[0];
	d[2] = to[2] - from[2];
	return ATan(d[0], d[2]);
}

// Address: 0x00113E90
// Status: matching
// Draws sprite 5 at every soul that has spawned and not been collected.
void CPauseMap::DrawSoulMarkers() {
	for (SoulRecord * soul = (SoulRecord *)(UINT)((Language *)&g_graffitiSoulList)->Get(); soul != NULL; soul = soul->next) {
		if (g_SaveData.IsSoulSpawnedUncollected(soul->soulId)) {
			PushMatrix();
			SetTranslateTransformed(soul->position.x * 0.01f, soul->position.y * 0.01f, soul->position.z * 0.01f);
			Scale(this->scale, this->scale, this->scale);
			if (this->sprites[5] != NULL) this->sprites[5]->Draw(NULL, 0.0f);
			PopMatrix();
		}
	}
}

// Address: 0x00113F20
// Status: matching
// Draws sprite 6 at the ball when the mission is of kind 7.
void CPauseMap::DrawBallMarker() {
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167);
	if (owner->pauseOptions->showPauseIntro == 7) {
		D3DVECTOR p;
		if (g_CarriedBall.GetPosition(&p)) {
			PushMatrix();
			p.x = p.x * 0.01f;
			p.y = p.y * 0.01f;
			p.z = p.z * 0.01f;
			SetTranslateTransformedCoord(&p.x);
			Scale(this->scale, this->scale, this->scale);
			if (this->sprites[6] != NULL) this->sprites[6]->Draw(NULL, 0.0f);
			PopMatrix();
		}
	}
}

// The events run the default state (a body the linker folded into 0x000AECC0).
inline void CPauseMap::Exec0Event() {
	Exec0Default();
}

// Address: 0x00113FD0
// Status: matching
// Draws sprite 5 at the target of the mission when it is of kind 4 or 12.
void CPauseMap::DrawTargetMarker() {
	CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167);
	if (owner->pauseOptions->showPauseIntro == 4 || owner->pauseOptions->showPauseIntro == 0xC) {
		D3DVECTOR p;
		if (CurrentFlagPosition(&p)) {
			PushMatrix();
			p.x = p.x * 0.01f;
			p.y = p.y * 0.01f;
			p.z = p.z * 0.01f;
			SetTranslateTransformedCoord(&p.x);
			Scale(this->scale, this->scale, this->scale);
			if (this->sprites[5] != NULL) this->sprites[5]->Draw(NULL, 0.0f);
			PopMatrix();
		}
	}
}

// Address: 0x00114080
// Status: matching
// Steps the animation of the path: every sixth frame the marker moves to the next point.
void CPauseMap::StepPath() {
	if (this->hasPath != 0 && this->path != NULL) {
		this->pathTick++;
		if (this->pathTick >= 6) {
			this->pathTick = 0;
			this->pathIndex++;
			if (this->pathIndex >= this->pathCount) {
				this->pathIndex = 0;
			}
		}
	}
}

// Address: 0x001140D0
// Status: matching
// Draws the points of the path up to the marker (sprite 8) and the marker (sprite 4), turned to
// the next point. The vector from the marker to the next point has all three components in the
// original (its y is never read; the stack slot is still there).
void CPauseMap::DrawPath() {
	if (this->hasPath != 0 && this->path != NULL) {
		PushMatrix();
		if (this->map != NULL) {
			TranslateTransformed(this->map->meshes[1].nodeMatrix.m);
		}
		g_pMGameGLInterface->SetDepthBias(0.0f);
		for (int i = 0; i < this->pathIndex - 1; i++) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->path[i].x);
			float s = this->scale * 1.5f;
			Scale(s, s, s);
			if (this->sprites[8] != NULL) this->sprites[8]->Draw(NULL, 0.0f);
			PopMatrix();
		}
		int next = this->pathIndex + 1;
		if (next >= this->pathCount) {
			next = 0;
		}
		D3DVECTOR d;
		d.x = this->path[next].x - this->path[this->pathIndex].x;
		d.y = this->path[next].y - this->path[this->pathIndex].y;
		d.z = this->path[next].z - this->path[this->pathIndex].z;
		int angle = ATan(d.x, d.z);
		if (this->sprites[4] != NULL) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->path[this->pathIndex].x);
			RotateY(angle + 0x8000);
			float s = this->scale * 0.7f;
			Scale(s, s, s);
			this->sprites[4]->Draw(NULL, 0.0f);
			PopMatrix();
		}
		PopMatrix();
	}
}

// The frozen camera draws nothing (a body the linker folded into 0x00011C80).
inline void CPauseMap::DrawListFreezeCam(unsigned) {
}

// Address: 0x001145D0
// Status: matching
// CPauseMap::`scalar_deleting_destructor', generated with the vtable.
