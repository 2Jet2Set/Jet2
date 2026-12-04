/* JSRF Decompilation: JSRF/Actor/CSysPortalManager.cpp
The object after Timer: the order the compiler emits Timer in ends there.
*/

#include <string.h>
#include "../Hud/Timer.hpp"
#include "../Files/Language.hpp"

// Address: 0x0018AF90
// Status: matching
// Symbol: _$E1
// Address: 0x0018CB20
// Status: matching
// Symbol: _$E2
// Address: 0x0020CC58
CSysPortalManager g_PortalManager;

// Address: 0x002537D0
// Reference counts of the CMGameGL handles of CreateGLHandle
UINT g_glHandleRefs[0x1000];

// Address: 0x0006F3A0
// Status: matching
// State 0 starts the box; state 1 reads the controllers and counts down the
// timeout. The button sprite animation loops.
void CMessageBox::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		this->timer = 0;
		break;
	case 1:
		if (this->controller >= 0) {
			this->CheckOwnerPadInput();
		} else {
			this->CheckAnyPadInput();
		}
		if (this->timeout >= 0) {
			if (this->timer >= this->timeout) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
			}
			this->timer++;
		}
		break;
	}
	if (this->anim != NULL) {
		this->frame += 1.0f;
		if (this->frame >= (float)this->anim->frames - 1.0f) {
			this->frame = 0.0f;
		}
	}
}

// Address: 0x0006F450
// Status: matching
// Makes the message box under the sequence, or changes the message of the
// one shown.
void ShowMessage(char * msg, int timeout, DWORD flags, int controller) {
	if (g_lpActMan->GetAction(eACTID_MESSAGEBOX) == NULL) {
		new CMessageBox(g_lpActMan->GetAction(eACTID_ACTSEQUENCE), eACTID_MESSAGEBOX, (eACTFLAG)0x10003, msg, timeout, flags, controller);
	} else {
		CMessageBox * box = (CMessageBox *)g_lpActMan->GetAction(eACTID_MESSAGEBOX);
		if (box != NULL) {
			box->setMessage(msg, timeout, flags, controller);
		}
	}
}

// Address: 0x0006F520
// Status: matching
void showInsufficientMemory(int controller) {
	char buffer[300];
	wsprintf(buffer, ioMessages[g_Language.Get()][3], g_XboxSaveManager.GetBlocksNeeded(8));
	ShowMessage(buffer, -1, 0xA8000000, controller);
}

// Address: 0x0006F580
// Status: matching
void showUnableToLoadGraffiti(int controller) {
	ShowMessage(ioMessages[g_Language.Get()][14], -1, 0x28080000, controller);
}

// Address: 0x0006F5B0
// Status: matching
void showReconnectNMessage(UINT controllerId) {
	char buffer[256];
	wsprintf(buffer, ioMessages[g_Language.Get()][10], controllerId + 1);
	ShowMessage(buffer, -1, 0x200000, controllerId);
}

// Address: 0x0006F600
// Status: matching
void showReconnectNAndStartMessage1(UINT controllerId) {
	char buffer[256];
	wsprintf(buffer, ioMessages[g_Language.Get()][13], controllerId + 1);
	ShowMessage(buffer, -1, 0x200000, controllerId);
}

// Address: 0x0006F650
// Status: matching
// As showReconnectNAndStartMessage1 with flag 0x100000 (the controller
// becomes the active one).
void showReconnectNAndStartMessage2(UINT controllerId) {
	char buffer[256];
	wsprintf(buffer, ioMessages[g_Language.Get()][13], controllerId + 1);
	ShowMessage(buffer, -1, 0x300000, controllerId);
}

// Address: 0x0006F6A0
// Status: matching
void showReconnectControllerMessage() {
	ShowMessage(ioMessages[g_Language.Get()][12], -1, 0x200000, -1);
}

// Address: 0x0006F6D0
// Status: matching
void showCharacterJoinMessage(int character, int controller) {
	char buffer[256];
	wsprintf(buffer, hasJoinedYou[g_Language.Get()], charNames[g_Language.Get()][character]);
	ShowMessage(buffer, -1, 0xB000000, controller);
}

// Address: 0x0006F730
// Status: matching
void ShowProblemWithDisc() {
	ShowMessage(ioMessages[g_Language.Get()][11], -1, 0x400000, 0);
}

// Address: 0x0006F760
// Status: matching
void ShowSaveLoadErr() {
	switch (g_lpActMan->GetGlobal(eGLOBAL_SAVELOADERR)) {
	case 1:
		showInsufficientMemory(-1);
		break;
	case 2:
		ShowMessage(ioMessages[g_Language.Get()][1], -1, 0x28000000, -1);
		break;
	}
}

// CSysPortalManager ///////////////////////////////////////////////////////////

// Address: 0x0006F7B0
// Status: matching
// Adds a portal made of the two planes of a section and its destination.
Portal * CSysPortalManager::AddPortal(RaceSectionSource * section, D3DVECTOR * destination) {
	Portal * portal = (Portal *)operator new(sizeof(Portal));
	MakeTriangle((float *)&portal->a, (float *)&section->p0, (float *)&section->p3, (float *)&section->p2);
	MakeTriangle((float *)&portal->b, (float *)&section->p0, (float *)&section->p2, (float *)&section->p1);
	portal->destination.x = destination->x;
	portal->destination.y = destination->y;
	portal->destination.z = destination->z;
	portal->next = NULL;
	*this->portalsTail = portal;
	portal->prevNext = this->portalsTail;
	this->portalsTail = &portal->next;
	return portal;
}

// Address: 0x0006F820
// Status: matching
void CSysPortalManager::freePortal(Portal * portal) {
	*portal->prevNext = portal->next;
	if (portal->next != NULL) {
		portal->next->prevNext = portal->prevNext;
	} else {
		this->portalsTail = portal->prevNext;
	}
	operator delete(portal);
}

// Address: 0x0006F860
// Status: matching
// Adds a member (CPlayer::CPlayer keeps it).
PortalMember * CSysPortalManager::AddMember() {
	PortalMember * member = (PortalMember *)operator new(sizeof(PortalMember));
	member->crossed = FALSE;
	member->next = NULL;
	*this->membersTail = member;
	member->prevNext = this->membersTail;
	this->membersTail = &member->next;
	return member;
}

// Removes a member; folded into the identical method of CSysTeleporterManager
// (0x0001DEF0).
void CSysPortalManager::UnlinkMember(void * memberToUnlink) {
	PortalMember * member = (PortalMember *)memberToUnlink;
	*member->prevNext = member->next;
	if (member->next != NULL) {
		member->next->prevNext = member->prevNext;
	} else {
		this->membersTail = member->prevNext;
	}
	operator delete(member);
}

// Address: 0x0006F890
// Status: matching
// Sets a member's line and clears its crossing.
void CSysPortalManager::SetMemberLine(PortalMember * member, D3DVECTOR * previous, D3DVECTOR * position) {
	MakeSegment((float *)&member->line, (float *)previous, (float *)position);
	member->crossed = FALSE;
}

// Address: 0x0006F8C0
// Status: matching
// Marks every member whose line crosses a portal plane from the front, with
// the portal's destination.
void CSysPortalManager::calledDuringExec0Default() {
	for (PortalMember * member = this->members; member != NULL; member = member->next) {
		for (Portal * portal = this->portals; portal != NULL; portal = portal->next) {
			D3DVECTOR hit;
			if (vDot(&member->line.direction, &portal->a.normal) < 0.0f && IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&portal->a) &&
			    IsPointBetween((float *)&member->line, (float *)&hit) && IsInTriangle((float *)&portal->a, (float *)&hit)) {
				goto crossed;
			}
			if (vDot(&member->line.direction, &portal->b.normal) < 0.0f && IntersectLinePlane((float *)&hit, (float *)&member->line, (float *)&portal->b) &&
			    IsPointBetween((float *)&member->line, (float *)&hit) && IsInTriangle((float *)&portal->b, (float *)&hit)) {
				goto crossed;
			}
			continue;
		crossed:
			member->crossed = TRUE;
			member->destination.x = portal->destination.x;
			member->destination.y = portal->destination.y;
			member->destination.z = portal->destination.z;
			break;
		}
	}
}

// Inline: the scalar deleting destructor stores the vtable only
inline CSysPortalManager::~CSysPortalManager() {
}

// Address: 0x0006F9C0
// Status: matching
// CSysPortalManager::`scalar_deleting_destructor'. It waits for the destructor
// and ends the object.

extern char * g_charNamesJapanese[24];

extern char * g_charNamesEnglish[24];

extern char * g_charNamesFrench[24];

extern char * g_charNamesGerman[24];

extern char * g_charNamesSpanish[24];

extern char * hasJoinedYou[5];

