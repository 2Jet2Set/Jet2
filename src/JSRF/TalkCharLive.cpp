/* JSRF Decompilation: JSRF/TalkCharLive.cpp
Object 0x0006C840-0x0006CEDF (provisional name): TalkCharLive, made by
newTalkCharLive for a talk character of the mission: one player state per
entry of the character, and a marker point in CPointRegistry.

Object edges: newTalkCharLive (0x0006CD00) and ~TalkCharLive (0x0006CE00) use
their own operator-delete and ~CActBase EH blocks (0x0018767B, 0x00187698);
equal-content blocks are used by StageBin::LoadExtraModels before and by
0x0006CEE0 after, so the object lies between those. CTalkRegistry::
RemoveTalkCharacter (g_talkRegistry in ecx at 0x0006CE28) is in this object while the
other CTalkRegistry methods (0x0006C540-0x0006C83A) are in RacePathManager.cpp;
this object probably starts at or before 0x0006C540 (open: the whole talk
group would then be one object).

Definition order: ~TalkCharLive is defined first; VC7 emits the first
vtable-storing function of a unit last (docs/layout.md).
*/

#include "TalkCharLive.hpp"
#include "CMission.hpp" // CMission

// Address: 0x0006CE00
// Status: matching
// Removes the character from g_talkRegistry and the marker point, and
// deletes the player states it made.
TalkCharLive::~TalkCharLive() {
	g_talkRegistry.RemoveTalkCharacter(this->id);
	g_pointRegistry.RemovePoint(this->marker);
	for (UINT i = 0; i < this->count; i++) {
		CActBase * action = g_lpActMan->GetAction(this->actIds[i]);
		if (action != NULL) {
			action->SetDelete(action);
			action->SetDeleteChild(action->m_lpChild);
		}
	}
	delete this->actIds;
	delete this->records;
}

// Address: 0x0006C840
// Status: matching
// Copies the talk character into g_talkRegistry; for every entry with an id,
// takes a free player state slot (ids 0x10-0x2B whose per-player global is
// unset) and gives it the entry's character id, placement and record; then
// adds the marker point 15 above the character (disabled).
TalkCharLive::TalkCharLive(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, TalkCharacter * talkChar, UINT talkCharIndex, UINT talkEvent) :
	CActBase(lpParent, ActID, ActFlag) {
	this->id = g_talkRegistry.AddTalkCharacter(talkChar, talkCharIndex, talkEvent);
	this->count = talkChar->entryCount;
	this->actIds = (eACTID *)operator new(this->count * sizeof(eACTID));
	this->records = (TalkCharRecord *)operator new(this->count * sizeof(TalkCharRecord));
	for (UINT i = 0; i < this->count; i++) {
		if (talkChar->entries[i].id != -1) {
			this->records[i].state = 8;
			this->records[i].startFlags_MAYBE = 0;
			this->records[i].speedAtStart = 0;
			PushIdentityMatrix();
			LoadMatrix(talkChar->entries[i].matrix);
			TransformVertex((float *)&this->records[i].position, NULL);
			MatrixAngles(&this->records[i].startAngles);
			PopMatrix();
			this->records[i].movementState = 0x18;
			this->records[i].flags_MAYBE = 0;
			this->records[i].link_MAYBE = 0;
			this->records[i].extra_MAYBE = 0;
			for (UINT j = 4; j < 32; j++) {
				if (g_lpActMan->ActionIDAvail((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN)) &&
				    g_lpActMan->GetGlobal((eGLOBAL)(j + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER)) == 0) {
					this->actIds[i] = (eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN);
					g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_CHARID_ALSO_MAYBE), talkChar->entries[i].id);
					g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), (DWORD)&this->records[i]);
					g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
					g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_ENDPOS), 0);
					g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_SOMETHINGPERCONTROLLER_BASE), (talkChar->entries[i].stateArgs_MAYBE & 0xFFFF) + 6);
					g_lpActMan->SetGlobal((eGLOBAL)(j + 205), 1);
					break;
				}
			}
		} else {
			this->actIds[i] = (eACTID)-1;
		}
	}
	this->marker = g_pointRegistry.AddMember(2, TRUE, -1, -1);
	PushIdentityMatrix();
	LoadMatrix((float *)talkChar->matrix);
	TranslateY(15.0f);
	D3DVECTOR position;
	TransformVertex((float *)&position, NULL);
	g_pointRegistry.SetPointPosition(this->marker, &position);
	PopMatrix();
	g_pointRegistry.SetPointEnabled(this->marker, FALSE);
	this->talking = FALSE;
}

// Address: 0x0006CAF0
// Status: matching
void TalkCharLive::Exec0Default() {
	if (this->talking) {
		g_pointRegistry.SetPointEnabled(this->marker, TRUE);
	} else {
		g_pointRegistry.SetPointEnabled(this->marker, FALSE);
	}
}

// Address: 0x0006CB20
// Status: matching
// Hands target and the high word + 1 of each entry to the player states
// (TurnTowards with 9), if the character is still in g_talkRegistry.
// Matching artefact: the dead copies of the list head renumber VC7's
// temporaries so the entry is addressed [offset + entries + 6] as in the
// original. Only 5, 6 or 13 copies work (0-4 and 7-12 do not), so the count
// acts like a hash bucket. No natural form found: a find
// helper, a while/early-return loop, id/entries/entry/value/action/frame
// locals in 32 combinations, locals hoisted out of the loops, a signed counter,
// arrays of the list head.
void TalkCharLive::StartTalk(D3DVECTOR * target) {
	TalkCharacterNode * c0 = g_talkRegistry.characters;
	TalkCharacterNode * c1 = c0;
	TalkCharacterNode * c2 = c1;
	TalkCharacterNode * c3 = c2;
	TalkCharacterNode * c4 = c3;
	for (TalkCharacterNode * character = c4; character != NULL; character = character->next) {
		if (character->id == this->id) {
			for (UINT i = 0; i < this->count; i++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->actIds[i]);
				if (state != NULL) {
					state->TurnTowards(target, 9, (((TalkEntry *)character->entries)[i].stateArgs_MAYBE >> 16) + 1);
				}
			}
			return;
		}
	}
}

// Address: 0x0006CBA0
// Status: matching
// Sets state 8 with the low word + 6 of each entry in the player states, if
// the character is still in g_talkRegistry.
void TalkCharLive::StopTalk() {
	for (TalkCharacterNode * character = g_talkRegistry.characters; character != NULL; character = character->next) {
		if (character->id == this->id) {
			for (UINT i = 0; i < this->count; i++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->actIds[i]);
				if (state != NULL) {
					state->setTwoFields(8, (((TalkEntry *)character->entries)[i].stateArgs_MAYBE & 0xFFFF) + 6);
				}
			}
			return;
		}
	}
}

// Address: 0x0006CC20
// Status: matching
// Stores talking, then does what StartTalk (talking set) or
// StopTalk (clear) does.
void TalkCharLive::SetTalking(D3DVECTOR * target, BOOL talking) {
	this->talking = talking;
	for (TalkCharacterNode * character = g_talkRegistry.characters; character != NULL; character = character->next) {
		if (character->id == this->id) {
			UINT i;
			if (talking) {
				for (i = 0; i < this->count; i++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->actIds[i]);
					if (state != NULL) {
						state->TurnTowards(target, 9, (((TalkEntry *)character->entries)[i].stateArgs_MAYBE >> 16) + 1);
					}
				}
			} else {
				for (i = 0; i < this->count; i++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(this->actIds[i]);
					if (state != NULL) {
						state->setTwoFields(8, (((TalkEntry *)character->entries)[i].stateArgs_MAYBE & 0xFFFF) + 6);
					}
				}
			}
			return;
		}
	}
}

// Address: 0x0006CD00
// Status: matching
// Makes a TalkCharLive under the mission with a free action id in
// 0x1DB7-0x1DD7; returns the id (negative if none).
int newTalkCharLive(CMission * mssn, TalkCharacter * talkChar, UINT talkCharIndex, UINT talkEvent) {
	int id = g_lpActMan->GetFreeActionID((eACTID)0x1DB7, (eACTID)0x1DD7);
	if (id >= 0) {
		new TalkCharLive(mssn, (eACTID)id, (eACTFLAG)0, talkChar, talkCharIndex, talkEvent);
	}
	return id;
}

// Address: 0x0006CD80
// Status: matching
// Removes the character with an id from the list and frees it.
void CTalkRegistry::RemoveTalkCharacter(int id) {
	for (TalkCharacterNode * character = this->characters; character != NULL; character = character->next) {
		if (character->id == id) {
			if (character->entries != NULL) {
				operator delete(character->entries);
			}
			*character->prevNext = character->next;
			if (character->next != NULL) {
				character->next->prevNext = character->prevNext;
			} else {
				this->charactersTail = character->prevNext;
			}
			operator delete(character);
			return;
		}
	}
}

// Address: 0x0006CEC0
// Status: matching
// TalkCharLive::`scalar_deleting_destructor', generated with the vtable.
