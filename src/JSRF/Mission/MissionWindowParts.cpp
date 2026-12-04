/* JSRF Decompilation: JSRF/Mission/MissionWindowParts.cpp
The object after CMissionWindow: the order the compiler emits CMissionWindow in ends there.
*/

#include "CMissionWindow.hpp"
#include "CTalkEvent.hpp"   // PlayerCamera
#include "../Menu/CClearScreen.hpp"   // CClearScreen, DeletableActor, CMissionOverlay
#include "../Menu/CMissionMenu.hpp"   // CMissionMenu
#include "../Hud/PopupSprite.hpp"   // CPopupSprite, CPlayerSprite
#include "../Menu/CEntryPictures.hpp"   // CEntryPictures
#include "../Hud/CFlagMarker.hpp"   // CFlagMarker
#include "../Hud/TrickName.hpp"   // CTrickName
#include "../Hud/DigitCounter.hpp"   // CDigitCounter
#include "../Hud/NumberCounter.hpp"   // CNumberCounter
#include "../Stage/CFlyingModel.hpp"   // CFlyingModel
#include "../Hud/CNumberPair.hpp"   // CNumberPair
#include "../Hud/TargetSprite.hpp"   // CTargetSprite
#include "../Hud/CTickGauge.hpp"   // CTickGauge
#include "../Hud/CSlotGlyphs_MAYBE.hpp"   // CSlotGlyphs_MAYBE
#include "../Hud/CSummaryGlyphs_MAYBE.hpp"   // CSummaryGlyphs_MAYBE
#include "../Hud/CScoreCounter.hpp"   // CScoreCounter
#include "../Hud/FillBar.hpp"   // CFillBar
#include "../Hud/CCanCounter.hpp"   // CCanCounter
#include "Countdown.hpp"   // CCountdown
#include "MissionWindowInterface.hpp"   // SetWindowEffectPart

void __fastcall DeleteActor(DeletableActor * actor);

// Deletes the part with the id in the slot, when the id is set and the part still exists (the id
// stays).
// Quality: stand-in (forced inline; plain inline does not give the bytes)
__forceinline void SetDeletePart(eACTID * slot) {
	if (*slot != eACTID_NOTINDEXED) {
		if (g_lpActMan->GetAction(*slot) != NULL) {
			CActBase * part = g_lpActMan->GetAction(*slot);
			if (part != NULL) {
				part->SetDelete(part);
				part->SetDeleteChild(part->m_lpChild);
			}
		}
	}
}

// Deletes the part and forgets the id.
// Quality: stand-in (forced inline; plain inline does not give the bytes)
__forceinline void DeletePart(eACTID * slot) {
	if (*slot != eACTID_NOTINDEXED) {
		SetDeletePart(slot);
		*slot = eACTID_NOTINDEXED;
	}
}
inline void ClosePart(CMissionWindow * window, int index, int how) {
	CEffectModel * part = (CEffectModel *)g_lpActMan->GetAction(window->parts[index]);
	if (part != NULL) {
		part->SetState(how);
		if ((UINT)how >= 6 && (UINT)how <= 7) {
			window->parts[index] = eACTID_NOTINDEXED;
		}
	}
}
inline void SetPartMask(CMissionWindow * window, UINT index, UINT mask, BOOL on) {
	CEffectModel * part = (CEffectModel *)g_lpActMan->GetAction(window->parts[index]);
	if (part != NULL) {
		part->SetFlagBits(mask, on);
	}
}

// Address: 0x00108840
// Status: matching
// While the flag 0x20000000 is on and the CEffectModel with the index 8 exists, it sets its mask bit.
void CMissionWindow::Exec0Default() {
	if (this->windowFlags & 0x20000000) {
		CEffectModel * part = (CEffectModel *)g_lpActMan->GetAction(this->parts[8]);
		if (part != NULL) {
			part->SetFlagBits(0x20000000, 1);
		}
	}
}

// Address: 0x00108870
// Status: matching
// The CEffectModel parts are closed and masked through the inline copies of CloseHudPart and
// SetHudPartMask (ClosePart, SetPartMask): their parameter copies give the original's register
// moves before the GetAction pushes. The bit tests are all masks (`& 0x80` gives `test bl,bl;
// jns`, `(int)mask < 0` would give jge).
// Makes (enabled != 0) or deletes the parts of the window in the mask:
//   0x2000000 gauge CFillBar      0x80000000 gauge CTickGauge     0x200 CTargetSprite
//   0x8000000 pictures CEntryPictures   0x4000000 CCanCounter (the cans)  0x1000000, 0x2000, 0x1000
//   the three CPlayerSprite sprites    0x40000000 score CScoreCounter     0x80000 and 0x20000 the
//   two CEffectModel (the 0x20000 one only when the flag 0x20000 of the word at 0x16AC is set)
//   0x800000 CSlotGlyphs_MAYBE   0x10000 CSummaryGlyphs_MAYBE   0x800 the sprite (through SetWindowEffectPart)
// Deleting 0x40000000 tests the part 6 but deletes the part 10 (as the original does), and deleting
// 0x1000000 does not delete the part 5 at all (it only clears the bit 31 of 0x16B0). The CEffectModel
// parts are closed with SetState(6) and give back the mask bits 0x20000000 and 0x10000000.
void CMissionWindow::SetParts(UINT mask, int enabled) {
	if (enabled != 0) {
		if ((mask & 0x2000000) != 0 && this->parts[0] == eACTID_NOTINDEXED) {
			this->parts[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CFillBar(this, this->parts[0], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x80000000) != 0 && this->parts[1] == eACTID_NOTINDEXED) {
			this->parts[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CTickGauge(this, this->parts[1], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x200) != 0 && this->parts[2] == eACTID_NOTINDEXED) {
			this->parts[2] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CTargetSprite(this, this->parts[2], (eACTFLAG)0x100);
		}
		if ((mask & 0x4000000) != 0 && this->parts[4] == eACTID_NOTINDEXED) {
			this->parts[4] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CCanCounter(this, this->parts[4], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x1000000) != 0) {
			if (this->parts[5] == eACTID_NOTINDEXED) {
				this->parts[5] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CPlayerSprite(this, this->parts[5], (eACTFLAG)0x100, this->m_ActID, 0);
			}
			this->playerSpriteFlags |= 0x80000000;
		}
		if ((mask & 0x40000000) != 0 && this->parts[6] == eACTID_NOTINDEXED) {
			this->parts[6] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CScoreCounter(this, this->parts[6], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x80000) != 0 && this->parts[7] == eACTID_NOTINDEXED) {
			this->parts[7] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CEffectModel(this, this->parts[7], (eACTFLAG)0x100, 8, NULL, 0x58000000, 0xFFFFFFFF);
		}
		if ((mask & 0x20000) != 0 && (this->partFlags & 0x20000) != 0 && this->parts[8] == eACTID_NOTINDEXED) {
			this->parts[8] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CEffectModel(this, this->parts[8], (eACTFLAG)0x100, 9, NULL, 0x58000000, 0xFFFFFFFF);
		}
		if ((mask & 0x800000) != 0 && this->parts[10] == eACTID_NOTINDEXED) {
			this->parts[10] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CSlotGlyphs_MAYBE(this, this->parts[10], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x10000) != 0 && this->parts[11] == eACTID_NOTINDEXED) {
			this->parts[11] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CSummaryGlyphs_MAYBE(this, this->parts[11], (eACTFLAG)0x100, this->m_ActID);
		}
		if ((mask & 0x2000) != 0) {
			if (this->parts[13] == eACTID_NOTINDEXED) {
				this->parts[13] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CPlayerSprite(this, this->parts[13], (eACTFLAG)0x100, this->m_ActID, 1);
			}
			this->playerSpriteFlags |= 0x40000000;
		}
		if ((mask & 0x1000) != 0) {
			if (this->parts[14] == eACTID_NOTINDEXED) {
				this->parts[14] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CPlayerSprite(this, this->parts[14], (eACTFLAG)0x100, this->m_ActID, 2);
			}
			this->playerSpriteFlags |= 0x20000000;
		}
		if ((mask & 0x800) != 0) {
			SetWindowEffectPart(this->m_ActID, 0, 1);
		}
		if ((mask & 0x8000000) != 0 && this->parts[3] == eACTID_NOTINDEXED) {
			this->parts[3] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CEntryPictures(this, this->parts[3], (eACTFLAG)0x100, this->m_ActID);
		}
	} else {
		if ((mask & 0x2000000) != 0) {
			DeletePart(&this->parts[0]);
		}
		if ((mask & 0x80000000) != 0) {
			DeletePart(&this->parts[1]);
		}
		if ((mask & 0x200) != 0) {
			DeletePart(&this->parts[2]);
		}
		if ((mask & 0x8000000) != 0) {
			DeletePart(&this->parts[3]);
		}
		if ((mask & 0x4000000) != 0) {
			DeletePart(&this->parts[4]);
		}
		if ((mask & 0x1000000) != 0) {
			this->playerSpriteFlags &= 0x7FFFFFFF;
		}
		if ((mask & 0x40000000) != 0 && this->parts[6] != eACTID_NOTINDEXED) {
			if (g_lpActMan->GetAction(this->parts[10]) != NULL) {
				CActBase * part = g_lpActMan->GetAction(this->parts[10]);
				if (part != NULL) {
					part->SetDelete(part);
					part->SetDeleteChild(part->m_lpChild);
				}
			}
			this->parts[10] = eACTID_NOTINDEXED;
		}
		if ((mask & 0x80000) != 0) {
			if (this->parts[7] != eACTID_NOTINDEXED) {
				ClosePart(this, 7, 6);
				this->parts[7] = eACTID_NOTINDEXED;
			}
			this->windowFlags &= 0xDFFFFFFF;
			if (this->parts[8] != eACTID_NOTINDEXED) {
				SetPartMask(this, 8, 0x20000000, FALSE);
				SetPartMask(this, 8, 0x10000000, TRUE);
			}
		}
		if ((mask & 0x20000) != 0 && this->parts[8] != eACTID_NOTINDEXED) {
			ClosePart(this, 8, 6);
			this->parts[8] = eACTID_NOTINDEXED;
		}
		if ((mask & 0x800000) != 0) {
			DeletePart(&this->parts[10]);
		}
		if ((mask & 0x10000) != 0) {
			DeletePart(&this->parts[11]);
		}
		if ((mask & 0x2000) != 0) {
			this->playerSpriteFlags &= 0xBFFFFFFF;
		}
		if ((mask & 0x1000) != 0) {
			this->playerSpriteFlags &= 0xDFFFFFFF;
		}
		if ((mask & 0x80) != 0) {
			DeletePart(&this->parts[9]);
			this->windowFlags &= 0xDFFFFFFF;
			if (this->parts[8] != eACTID_NOTINDEXED) {
				SetPartMask(this, 8, 0x20000000, FALSE);
				SetPartMask(this, 8, 0x10000000, TRUE);
			}
		}
		if ((mask & 0x800) != 0) {
			DeletePart(&this->parts[15]);
		}
	}
}

// Address: 0x001091D0
// Status: matching
// Closes the window: every part goes (SetParts), the messages of the manager (id 0x1163) are
// cleared, and the three parts that SetParts does not know (the counter, the counter of
// CNumberPair and the CEffectModel of the clear screen) are deleted by hand.
void CMissionWindow::CloseWindow() {
	this->partFlags = 0;
	SetParts(-1, 0);
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->ClearObjectsIfReady();
	}
	DeletePart(&this->parts[17]);
	DeletePart(&this->parts[12]);
	DeletePart(&this->parts[16]);
	this->windowFlags &= 0xDFFFFFFF;
}

// Address: 0x00109300
// Status: matching
// Shows the clear screen of the kind ClearType (1-21; the flag word of the screen is chosen by the
// kind), after closing the old clear screen and the menu. Does nothing when that screen is already
// shown. The kinds 16 and 17 make the screen a child of the manager 0x1163 and close the other
// windows too; the others keep the id of the screen at 0x8C.
void CMissionWindow::ShowClearScreen(eCLEARTYPE ClearType) {
	CActBase * parent = this;
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (this->parts[18] != eACTID_NOTINDEXED) {
		if (this->shownKind == ClearType) {
			return;
		}
		CActBase * clear = g_lpActMan->GetAction(this->parts[18]);
		if (clear != NULL) {
			DeleteActor((DeletableActor *)clear);
		}
	}
	if (this->parts[19] != eACTID_NOTINDEXED) {
		CMissionMenu * menu = (CMissionMenu *)g_lpActMan->GetAction(this->parts[19]);
		if (menu != NULL) {
			menu->CloseFromOwner();
		}
		if ((UINT)ClearType >= 16 && (UINT)ClearType <= 17) {
			this->windowFlags |= 0x10000000;
			this->parts[19] = eACTID_NOTINDEXED;
		}
	}
	CloseWindow();
	manager->ReleaseActor(0);
	this->windowFlags &= 0x7FFFFFFF;
	eACTID id = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x11E6, (eACTID)0x11F6);
	UINT flags;
	switch (ClearType) {
	case 1:
		flags = 0xC002000;
		this->parts[18] = id;
		break;
	case 2:
		flags = 0x217C2000;
		this->parts[18] = id;
		break;
	case 5:
		flags = 0x137C2000;
		this->parts[18] = id;
		break;
	case 3:
	case 4:
	case 6:
		flags = 0x117C2000;
		this->parts[18] = id;
		break;
	case 8:
		flags = 0x62040;
		this->parts[18] = id;
		break;
	case 7:
	case 9:
		flags = 0x21803000;
		this->parts[18] = id;
		break;
	case 10:
		flags = 0x11003000;
		this->parts[18] = id;
		break;
	case 11:
		flags = 0x20002000;
		this->parts[18] = id;
		break;
	case 12:
		flags = 0x4002000;
		this->parts[18] = id;
		break;
	case 13:
		flags = 0x3018800;
		this->parts[18] = id;
		break;
	case 14:
		flags = 0x13008800;
		this->parts[18] = id;
		break;
	case 20:
		flags = 0x10008800;
		this->parts[18] = id;
		break;
	case 21:
		flags = 0x18800;
		this->parts[18] = id;
		break;
	case 15:
		flags = 0x10002000;
		this->parts[18] = id;
		break;
	case 16:
		for (int i = 0x115E; i < 0x1162; i++) {
			CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)i);
			if (window != NULL) {
				window->CloseWindow();
				window->CloseClearAndMenu();
			}
		}
		manager->SetObjects(0xFFF80001, 0, 0);
		manager->children[2] = id;
		flags = 0x540;
		parent = manager;
		break;
	case 17:
		for (int i = 0x115E; i < 0x1162; i++) {
			CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)i);
			if (window != NULL) {
				window->CloseWindow();
				window->CloseClearAndMenu();
			}
		}
		manager->SetObjects(0xFFF80001, 0, 0);
		manager->children[2] = id;
		flags = 0x380;
		parent = manager;
		break;
	case 18:
		flags = 0x8006000;
		this->parts[18] = id;
		break;
	case 19:
		flags = 0x2020;
		this->parts[18] = id;
		break;
	default:
		flags = 0;
		break;
	}
	this->lastClearType_MAYBE = ClearType;
	if ((flags & 0x8000) != 0) {
		manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
		manager->SetPadAction(this->parts[18], this->pad);
	}
	new CClearScreen(parent, id, (eACTFLAG)0x100, this->m_ActID, flags);
}

// Address: 0x00109690
// Status: matching
// Shows the menu CMissionMenu of the given kind (2-11; the flag word of the menu is chosen by the
// kind), after closing the old menu and the clear screen. Does nothing when that kind is already
// shown.
void CMissionWindow::ShowMenu(int kind) {
	if (this->parts[19] != eACTID_NOTINDEXED) {
		if (this->shownKind == kind) {
			return;
		}
		CMissionMenu * menu = (CMissionMenu *)g_lpActMan->GetAction(this->parts[19]);
		if (menu != NULL) {
			menu->CloseFromOwner();
		}
	}
	if (this->parts[18] != eACTID_NOTINDEXED) {
		CActBase * clear = g_lpActMan->GetAction(this->parts[18]);
		if (clear != NULL) {
			DeleteActor((DeletableActor *)clear);
		}
	}
	UINT flags;
	switch (kind) {
	case 2:
		flags = 0x40000001;
		break;
	case 3:
		flags = 0x20000001;
		break;
	case 4:
		flags = 0x18000001;
		break;
	case 5:
		flags = 0x80000002;
		break;
	case 6:
		flags = 0x18000004;
		break;
	case 7:
		flags = 0x20000003;
		break;
	case 8:
		flags = 0x84000000;
		break;
	case 9:
		flags = 0x26000000;
		break;
	case 10:
		flags = 0x6000000;
		break;
	case 11:
		flags = 0x24000000;
		break;
	default:
		flags = 0x80000001;
		break;
	}
	this->shownKind = kind;
	CloseWindow();
	this->windowFlags &= 0xAFFFFFFF;
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->ReleaseActor(0);
	}
	this->parts[19] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_UNKNOWN_0x11F7_MIN, eACTID_UNKNOWN_0x11F7_MAX);
	if ((flags & 0x4000000) != 0) {
		manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
		manager->SetPadAction(this->parts[19], this->pad);
	}
	new CMissionMenu(this, this->parts[19], (eACTFLAG)0x100, this->m_ActID, flags);
}

// Address: 0x00109850
// Status: matching
// Quality: stand-in (the player's can count written through a padded view struct)
// Sets the number of spray cans that the HUD shows: through the part with the index 4 when it
// exists, otherwise in the data of the player.
void CMissionWindow::SetSprayCans(UINT cans) {
	CCanCounter * part = (CCanCounter *)g_lpActMan->GetAction(this->parts[4]);
	if (part != NULL) {
		part->SetCanCount(cans);
		return;
	}
	CActBase * camera = g_lpActMan->GetAction(this->cameraId);
	if (camera != NULL && camera->m_lpParent != NULL) {
		((PlayerHudView *)camera->m_lpParent)->cans = cans;
	}
}

// Address: 0x001098A0
// Status: matching
// Turns the parts in the given mask on or off (the flags of the window are kept in 0x16AC);
// only some of the bits make or delete a part (the masks 0xCEE10A00 and 0x80881).
void CMissionWindow::SetPartFlags(UINT mask, int enabled) {
	if (enabled != 0) {
		this->partFlags |= mask;
		SetParts(mask & 0xCEE10A00, 1);
	} else {
		this->partFlags &= ~mask;
		SetParts(mask & 0x80881, 0);
	}
}
