/* JSRF Decompilation: JSRF/CFlagListAllocated.cpp
Object 0x0003B940-0x0003C14F (provisional name): CFlagListAllocated, the action
(id 0x19B5) that places the flags of a flag-collecting mission and tracks who
takes them, SpawnFlags, which replaces it, and the global functions that find
it by its id.

Edges. The object before it is CSaveData (SaveData.cpp); its last function,
AddHighScore, ends at 0x0003B925 and its switch table fills 0x0003B92A-0x0003B93F,
so 0x0003B940 follows without a gap. CFlagListAllocated is a CActBase subclass with
its own exception handler block (0x00187128, shared by its constructor and
destructor; SpawnFlags has 0x0018714B), and nothing in SaveData.cpp refers to it,
so it is taken as a separate object, but the evidence is only the class: there
is no data or handler block of SaveData to compare with. The next object starts
at 0x0003C150 (CTextRenderer, whose header gives the same edge).
*/

#include "CFlagListAllocated.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "CStageRegions.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Layout: stand-in (the image keeps one "%s %d" between CSaveData's vtable and this object's; its user there was a
// function the link dropped, the live user is CSaveSlots::DrawListDefault)
extern __declspec(selectany) const char * const g_saveSlotFormat = "%s %d";

// Address: 0x001F7048
static ColliderSpherePart g_flagColliderPart = { { 5.0f, 2.5f, 0.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0 };

// Address: 0x001F706C
// Template for the flag colliders: one sphere
static ColliderSphere g_flagCollider = { &g_flagColliderPart, 1, { 5.0f, 2.5f, 0.0f, 5.0f } };

// Address: 0x0003B940
// Status: matching
CFlagListAllocated::CFlagListAllocated(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, OffCnt * lpBinFlagList) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 4);
	this->nextFlag = 0;
	this->count = lpBinFlagList->count;
	this->flags = new Flag[this->count];

	for (UINT i = 0; i < this->count; i++) {
		MissionBinFlag * bin = (MissionBinFlag *)lpBinFlagList->offset.p;
		this->flags[i].position = bin[i].position;
		this->flags[i].controllerIndex = -1;
		this->flags[i].team = -1;
		this->flags[i].region_MAYBE = g_stageRegions.FindRegion(&this->flags[i].position, -1);
		this->flags[i].state = 0;
		this->flags[i].frame = 0.0f;
		this->flags[i].drawn = FALSE;
		this->flags[i].countdown = 30;
		this->flags[i].scaleX = 1.0f;
		this->flags[i].scaleY = 1.0f;
		this->flags[i].fade = 1.0f;
		this->flags[i].light = g_lightStack.LightValue(&this->flags[i].position, -1);

		PushMatrix();
		this->flags[i].query.collider = g_collisionManager.createColliderSphere(&g_flagCollider);
		SetTranslateTransformedCoord(&this->flags[i].position.x);
		g_collisionManager.setupSphereCollider(this->flags[i].query.collider, &g_flagCollider);
		this->flags[i].query.mask1 = 0x400000;
		this->flags[i].query.mask2 = 0x200000;
		this->flags[i].query.collider->parts->type = 0x16;
		this->flags[i].query.collider->parts->subtype = i;
		PopMatrix();
	}

	this->model = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0x10);
	this->modelFrames = FileGet(eFILETYPE_MISC, 0, 4, 7);
}

// Address: 0x0003BB10
// Status: matching
CFlagListAllocated::~CFlagListAllocated() {
	if (this->flags != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->flags[i].query.collider != NULL) {
				g_collisionManager.freeCollider(this->flags[i].query.collider);
			}
		}
		delete[] this->flags;
	}
}

// Address: 0x0003BBA0
// Status: matching
// The flag whose turn it is becomes live and is queried for the player's
// collider. A taken flag shrinks and fades for thirty frames, then is gone.
void CFlagListAllocated::Exec0Default() {
	for (UINT i = 0; i < this->count; i++) {
		if (i == this->nextFlag) {
			switch (this->flags[i].state) {
				case 0:
					this->flags[i].state++;
				case 1:
					g_collisionManager.addColliderSphereQuery(&this->flags[i].query);
					break;
			}
		} else {
			switch (this->flags[i].state) {
				case 2:
					if (this->flags[i].countdown > 0) {
						this->flags[i].countdown--;
						float t = 1.0f - this->flags[i].countdown * 0.033333335f;
						t = t * t;
						float f = 1.0f - t * 0.98f;
						this->flags[i].fade = f;
						this->flags[i].scaleX = t * 5.0f + 1.0f;
						this->flags[i].scaleY = f;
					} else {
						this->flags[i].state = 3;
					}
					break;
			}
		}
	}
}

// Address: 0x0003BC80
// Status: matching
void CFlagListAllocated::Exec1Default() {
	for (UINT i = 0; i < this->count; i++) {
		this->flags[i].drawn = FALSE;
		addModOrClamp((Motion *)this->modelFrames, &this->flags[i].frame, 0.5f, FALSE);
	}
}

// Address: 0x0003C060
// Status: matching
void CFlagListAllocated::DrawListDefault(unsigned phase) {
	if (phase != 0) {
		return;
	}
	g_pMGameGLInterface->SetNormalizeNormals(TRUE);
	for (UINT i = 0; i < this->count; i++) {
		if (this->flags[i].state > 0 && this->flags[i].state <= 2) {
			PushMatrix();
			SetTranslateTransformedCoord(&this->flags[i].position.x);
			Scale(this->flags[i].scaleX, this->flags[i].scaleY, 1.0f);
			if (this->GetFlagFade(&this->model->alphaOverride)) {
				this->model->alphaOverride = this->flags[i].fade * this->model->alphaOverride;
				this->model->stage1AlphaOffset = this->flags[i].light;
				this->model->Draw((Motion *)this->modelFrames, this->flags[i].frame);
				this->flags[i].drawn = TRUE;
			}
			PopMatrix();
		}
	}
	g_pMGameGLInterface->SetNormalizeNormals(FALSE);
}

// Address: 0x0003BCD0
// Status: matching
// Same test as CActBase::GetFadeInView (0x000435B0), with other distances: the
// current matrix origin (radius 5) is visible and within 400 units; writes a
// fade that falls from 1 at 300 to 0 at 400. Does not use this.
int CFlagListAllocated::GetFlagFade(float * out) {
	D3DVECTOR4 v = { 0.0f, 0.0f, 0.0f, 5.0f };

	TransformVertex(&v.x, NULL);
	if (!(v.z > 400.0f)) {
		if (g_pMGameGLInterface->SphereVisibility(&v)) {
			if (v.z < 300.0f) {
				*out = 1.0f;
				return TRUE;
			}
			*out = (400.0f - v.z) * 0.01f;
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0003BD80
// Status: matching
// Gives the flag whose turn it is to a player; fails for any other index.
BOOL CFlagListAllocated::TakeFlag(int controllerIndex, int team, UINT flagIndex) {
	if (this->nextFlag == flagIndex) {
		this->flags[this->nextFlag].controllerIndex = controllerIndex;
		this->flags[this->nextFlag].team = team;
		this->flags[this->nextFlag].state = 2;
		this->nextFlag++;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0003BDD0
// Status: matching
// Deletes the running flag list, if any, and spawns a new one under the
// mission. The first parameter is only passed on as the parent.
void SpawnFlags(CActBase * mssn, OffCnt * lpFlagList) {
	CActBase * old = g_lpActMan->GetAction((eACTID)0x19B5);
	if (old != NULL) {
		old->SetDelete(old);
		old->SetDeleteChild(old->m_lpChild);
	}
	new CFlagListAllocated(mssn, (eACTID)0x19B5, eACTFLAG_NONE, lpFlagList);
}

// Address: 0x0003BE60
// Status: matching
void DeleteFlagList() {
	CActBase * lpAct = g_lpActMan->GetAction((eACTID)0x19B5);
	if (lpAct != NULL) {
		lpAct->SetDelete(lpAct);
		lpAct->SetDeleteChild(lpAct->m_lpChild);
	}
}

// Address: 0x0003BE90
// Status: matching
BOOL GiveActiveFlag(UINT controllerIndex, int team, UINT flagIndex) {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		return list->TakeFlag(controllerIndex, team, flagIndex);
	}
	return FALSE;
}

// Address: 0x0003BEC0
// Status: matching
// Number of flags the player has taken
UINT PlayerFlagCount(UINT controllerIndex) {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		UINT n = 0;
		for (UINT i = 0; i < list->count; i++) {
			if (list->flags[i].controllerIndex == controllerIndex) {
				n++;
			}
		}
		return n;
	}
	return 0;
}

// Address: 0x0003BF00
// Status: matching
// Number of flags the team has taken
UINT TeamFlagCount(UINT team) {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		UINT n = 0;
		for (UINT i = 0; i < list->count; i++) {
			if (list->flags[i].team == team) {
				n++;
			}
		}
		return n;
	}
	return 0;
}

// Address: 0x0003BF40
// Status: matching
// Position of the flag whose turn it is
BOOL CurrentFlagPosition(D3DVECTOR * out) {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL && list->nextFlag < list->count && out != NULL) {
		*out = list->flags[list->nextFlag].position;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0003BF90
// Status: matching
// Number of flags taken, -1 without a list
int FlagsTaken() {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		return list->nextFlag;
	}
	return -1;
}

// Address: 0x0003BFB0
// Status: matching
// Whether every flag is taken
BOOL AllFlagsTaken() {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		return list->nextFlag >= list->count;
	}
	return FALSE;
}

// Address: 0x0003BFE0
// Status: matching
// Number of flags left, -1 without a list
int FlagsLeft() {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		return list->count - list->nextFlag;
	}
	return -1;
}

// Address: 0x0003C010
// Status: matching
// Controller that took flag number index, -1 without a list
int FlagTaker(UINT index) {
	CFlagListAllocated * list = (CFlagListAllocated *)g_lpActMan->GetAction((eACTID)0x19B5);
	if (list != NULL) {
		return list->flags[index].controllerIndex;
	}
	return -1;
}

// Address: 0x0003C040
// Status: matching
// CFlagListAllocated::`scalar_deleting_destructor', generated with the vtable
// of the constructor 0x0003B940; the destructor body is at 0x0003BB10.
