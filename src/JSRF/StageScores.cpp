/* JSRF Decompilation: JSRF/StageScores.cpp
Object 0x0011A210-0x0011AC3D: the page CStageScores (vtable 0x001D7C20) of the full garage menu, in
original address order: the destructor (it deletes the five row children; handler 0x00189FD8),
Exec0Default (slot 1, handler 0x00189FFB), DrawListDefault (slot 3), the test of a stage's runs
IsStageComplete (jump table 0x0011A88C and byte table 0x0011A898 after it), the constructor (handler
0x0018A023) and the scalar deleting destructor (slot 0).

Edge evidence. The previous class (CGridLabel) ends with its scalar deleting destructor 0x0011A1F0-0x0011A20D;
the next one (CCharacterSelectOverlay) begins with its destructor 0x0011AC40. The constructor is the
last function, as in the other objects whose class stores its vtable first in the constructor. The
switch cases of IsStageComplete (0x0011A808, 0x0011A81B, 0x0011A836) are part of the function at 0x0011A6F0.
*/

#include "StageScores.hpp"
#include "Files.hpp"
#include "TrtSoundXbox.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x0011A8B0
// Status: matching
// Takes the page from the menu's page 6 selection, loads the sprites, makes the five score rows
// and, when the chapter is 9 and the stage is complete, unlocks the stage's character (once) with
// the tags that come with some of them.
CStageScores::CStageScores(CActBase * parent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(parent, ActID, ActFlag) {
	int i;
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (menu->PageSelection(6)) {
	case 1:
		this->page = 1;
		break;
	case 2:
		this->page = 2;
		break;
	case 3:
		this->page = 3;
		break;
	default:
		this->page = 0;
		break;
	}
	this->cellMarker = NULL;
	this->pageTitle = NULL;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	this->alpha = 0;
	int selected = menu->PageSelection(this->page + 8);
	this->cell = selected;
	this->previous = selected;
	switch (this->page) {
	case 0:
		this->pageTitle = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 10);
		this->preview = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x15);
		break;
	case 1:
		this->pageTitle = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 10);
		this->preview = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x19);
		break;
	case 2:
		this->pageTitle = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 12);
		this->preview = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x17);
		break;
	case 3:
		this->pageTitle = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 11);
		this->preview = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x13);
		break;
	}
	if (this->pageTitle != NULL) {
		this->pageTitle->flags &= ~1;
		this->pageTitle->flags &= ~8;
	}
	if (this->preview != NULL) {
		this->preview->flags &= ~1;
		this->preview->flags |= 1;
	}
	this->cellMarker = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 13);
	if (this->cellMarker != NULL) {
		this->cellMarker->flags &= ~1;
		this->cellMarker->flags &= ~8;
	}
	this->background = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x42);
	if (this->background != NULL) {
		this->background->flags &= ~1;
		this->background->flags |= 1;
	}
	this->backgroundAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 0);
	this->frame = 0.0f;
	memset(this->children, 0, sizeof(this->children));
	for (i = 0; i < 5; i++) {
		this->children[i] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x128B, (eACTID)0x12AB);
		new CBestScoreRow(this, this->children[i], (eACTFLAG)0x100, i + 1, menu->PageSelection(6),
			menu->ItemId(menu->PageSelection(6) + 8, this->cell));
	}
	if (((LanguageGetter *)&g_SaveData)->GetFirstDWORDMember() == 9 && this->IsStageComplete()) {
		int stage = menu->ItemId(this->page + 8, this->cell);
		if (!g_SaveData.IsCharacterUnlocked(someCharIdArray[g_iStageToCharIdArrayIndex[stage]])) {
			g_SaveData.UnlockCharacter(someCharIdArray[g_iStageToCharIdArrayIndex[stage]]);
			showCharacterJoinMessage(someCharIdArray[g_iStageToCharIdArrayIndex[stage]], g_activeController_MAYBE);
			menu->SetState(5);
			switch (g_iStageToCharIdArrayIndex[stage]) {
			case ePLAYERCHARID_POISONJAM:
				for (int tag = 0; tag < 5; tag++) {
					g_SaveData.SetSoulCollected(tagIdsPoisonJam[tag]);
				}
				break;
			case ePLAYERCHARID_IMMORTALS:
				for (int tag = 0; tag < 5; tag++) {
					g_SaveData.SetSoulCollected(tagIdsImmortals[tag]);
				}
				break;
			case ePLAYERCHARID_ROBOY:
				for (int tag = 0; tag < 5; tag++) {
					g_SaveData.SetSoulCollected(tagIdsZeroBeat[tag]);
				}
				break;
			}
		}
	}
}

// Address: 0x0011A210
// Status: matching
CStageScores::~CStageScores() {
	for (int i = 0; i < 5; i++) {
		if (g_lpActMan->GetAction(this->children[i]) != NULL) {
			CActBase * child = g_lpActMan->GetAction(this->children[i]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
		}
	}
}

// Address: 0x0011A2C0
// Status: matching
// Follows the selection of the menu page: when the item changes, plays a sound and makes the five
// score rows again for the new stage; steps the fade of the title and the animation frame.
void CStageScores::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
	case 1:
		this->state = 3;
		{
			int selected = menu->PageSelection(this->page + 8);
			this->cell = selected;
			this->previous = selected;
		}
	case 3:
		this->cell = menu->PageSelection(this->page + 8);
		if (this->cell != this->previous) {
			playSound(eSFXFILE_SYS, 3, NULL);
			this->previous = this->cell;
			for (int i = 0; i < 5; i++) {
				if (g_lpActMan->GetAction(this->children[i]) != NULL) {
					CActBase * child = g_lpActMan->GetAction(this->children[i]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[i] = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x128B, (eACTID)0x12AB);
				new CBestScoreRow(this, this->children[i], (eACTFLAG)0x100, i + 1, menu->PageSelection(6),
					menu->ItemId(menu->PageSelection(6) + 8, this->cell));
			}
		}
		break;
	default:
		return;
	}
	this->alpha += 4;
	if (this->alpha > 255) {
		this->alpha = 0;
	}
	if (this->backgroundAnim != NULL) {
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->backgroundAnim->frames) {
			this->frame = 0.0f;
		}
	}
}

// Address: 0x0011A490
// Status: matching
// Draws the preview sprite of the stage, its name (right-aligned at 580) and the text below.
void CStageScores::DrawListDefault(unsigned phase) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (phase) {
	case 0:
	case 8: {
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		LightSettings light = *g_lightStack.ptrIntoArray1;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0x644600;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		if (this->background != NULL) {
			this->background->Draw(this->backgroundAnim, this->frame);
		}
		PushMatrix();
		SetTranslateTransformedCoord(&g_stageCellPositions[this->cell].x);
		if (this->cellMarker != NULL) {
			this->cellMarker->Draw(NULL, 0.0f);
		}
		PopMatrix();
		PushMatrix();
		if (this->preview != NULL) {
			TranslateTransformed(&this->preview->meshes->sphere.x);
			TranslateTransformed(this->preview->meshes->nodeMatrix.m);
			SetTranslateTransformed(8.655578f, -40.618755f, 2.0f);
			this->preview->Draw(NULL, 0.0f);
		}
		PopMatrix();
		if (this->pageTitle != NULL) {
			this->pageTitle->Draw(NULL, 0.0f);
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		UINT stage = menu->ItemId(this->page + 8, this->cell);
		float width = TextStringWidth(0.75f, stageNames[g_Language.Get()][stage]);
		stage = menu->ItemId(this->page + 8, this->cell);
		drawText(580.0f - width, 56.0f, 1.0f, 0xFFFFFFFF, 0.75f, 0.75f, stageNames[g_Language.Get()][stage]);
		drawText(300.0f, 404.0f, 1.0f, (this->alpha << 24) | 0xFFFFFF, 0.75f, 0.75f, *g_pressStart[g_Language.Get()]);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011A6F0
// Status: matching
// Whether the stage shown is complete: Graffiti and Jet Tech ranked 5 or better, and Dash or
// Flag (by the stage). The stages 5 and 7 are one course, played in both directions, and need
// both. The switch (byte table 0x0011A898) picks Flag for the stages 0, 3, 4, 5, 8, 9 and 13,
// Dash for 1, 2, 6, 7, 10 and 12, and nothing for 11 and the stages above 13.
BOOL CStageScores::IsStageComplete() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (menu == NULL) {
		return FALSE;
	}
	UINT stage = menu->ItemId(this->page + 8, this->cell);
	STestRunScoreUnpacked score;
	g_SaveData.GetHighScore(g_iStageIndexToId[stage], eTESTRUN_GRAFFITI, 0, &score);
	if (score.m_dwTimeRank < 5) {
		return FALSE;
	}
	switch (stage) {
	case 7:
		g_SaveData.GetHighScore(g_iStageIndexToId[5], eTESTRUN_GRAFFITI, 0, &score);
		if (score.m_dwTimeRank < 5) {
			return FALSE;
		}
		break;
	case 5:
		g_SaveData.GetHighScore(g_iStageIndexToId[7], eTESTRUN_GRAFFITI, 0, &score);
		if (score.m_dwTimeRank < 5) {
			return FALSE;
		}
		break;
	}
	g_SaveData.GetHighScore(g_iStageIndexToId[stage], eTESTRUN_TECH, 0, &score);
	if (score.m_dwScoreRank < 5) {
		return FALSE;
	}
	switch (stage) {
	case 7:
		g_SaveData.GetHighScore(g_iStageIndexToId[5], eTESTRUN_TECH, 0, &score);
		if (score.m_dwScoreRank < 5) {
			return FALSE;
		}
		break;
	case 5:
		g_SaveData.GetHighScore(g_iStageIndexToId[7], eTESTRUN_TECH, 0, &score);
		if (score.m_dwScoreRank < 5) {
			return FALSE;
		}
		break;
	}
	switch (stage) {
	case 1:
	case 2:
	case 6:
	case 7:
	case 10:
	case 12:
		g_SaveData.GetHighScore(g_iStageIndexToId[stage], eTESTRUN_DASH, 0, &score);
		break;
	case 0:
	case 3:
	case 4:
	case 5:
	case 8:
	case 9:
	case 13:
		g_SaveData.GetHighScore(g_iStageIndexToId[stage], eTESTRUN_FLAG, 0, &score);
		break;
	}
	if (score.m_dwTimeRank < 5) {
		return FALSE;
	}
	switch (stage) {
	case 7:
		g_SaveData.GetHighScore(g_iStageIndexToId[5], eTESTRUN_FLAG, 0, &score);
		if (score.m_dwTimeRank < 5) {
			return FALSE;
		}
		break;
	case 5:
		g_SaveData.GetHighScore(g_iStageIndexToId[7], eTESTRUN_DASH, 0, &score);
		if (score.m_dwTimeRank < 5) {
			return FALSE;
		}
		break;
	}
	return TRUE;
}

// Address: 0x0011AC20
// Status: matching
// CStageScores::`scalar_deleting_destructor', generated with the vtable.

extern char * g_stageNamesJapanese[14];

extern char * g_stageNamesEnglish[14];

extern char * g_stageNamesFrench[14];

extern char * g_stageNamesGerman[14];

extern char * g_stageNamesSpanish[14];

extern char ** stageNames[5];

extern int g_iStageToCharIdArrayIndex[14];

extern UINT tagIdsPoisonJam[5];

extern UINT tagIdsImmortals[5];

extern UINT tagIdsZeroBeat[5];

// Address: 0x00225028
D3DVECTOR g_stageCellPositions[14] = {
	{ 13.25659f, -9.508184f, 0.075508f },
	{ 20.411324f, -12.83978f, 0.075508f },
	{ 15.222775f, -14.259804f, 0.075508f },
	{ 19.15515f, -16.908693f, 0.075508f },
	{ 22.759825f, -18.41064f, 0.075508f },
	{ 23.879457f, -22.370321f, 0.075508f },
	{ 15.960093f, -22.889175f, 0.075508f },
	{ 18.008204f, -26.985395f, 0.075508f },
	{ 9.597288f, -28.24157f, 0.075508f },
	{ 13.365815f, -29.743517f, 0.075508f },
	{ 17.89897f, -30.781227f, 0.075508f },
	{ 15.714318f, -33.40281f, 0.075508f },
	{ 23.169449f, -34.65898f, 0.075508f },
	{ 25.272175f, -36.78902f, 0.075508f }
};


// Address: 0x002250D0
char * g_pressStartJa[2] = {
	"\202`\203{\203^\203\223\202\305\203Q\201[\203\200\203X\203^\201[\203g\201I",
	"\202a\202\305\203\202\203h\202\351"
};

// Address: 0x002250D8
char * g_pressStartEn[2] = {
	"Press the A button to start",
	"Press the B,Back"
};

// Address: 0x002250E0
char * g_pressStartFr[2] = {
	"Press the A button to start",
	"Press the B,Back"
};

// Address: 0x002250E8
char * g_pressStartDe[2] = {
	"Press the A button to start",
	"Press the B,Back"
};

// Address: 0x002250F0
char * g_pressStartEs[2] = {
	"Press the A button to start",
	"Press the B,Back"
};



extern char * g_pressStartJa[2];
extern char * g_pressStartEn[2];
extern char * g_pressStartFr[2];
extern char * g_pressStartDe[2];
extern char * g_pressStartEs[2];
// Address: 0x002250F8
char ** g_pressStart[5] = {
	g_pressStartJa,
	g_pressStartEn,
	g_pressStartFr,
	g_pressStartDe,
	g_pressStartEs
};


