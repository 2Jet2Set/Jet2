/* JSRF Decompilation: JSRF/Graffiti/CGraffitiEditor.cpp
The object after GraffitiTagEdit: the order the compiler emits GraffitiTagEdit in ends there.
*/

#include "GraffitiTagEdit.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"

// Address: 0x00124B20
// Status: matching
// Shows the list entries of the current tag size (or of a custom tag, with its parts).
void CGraffitiEditor::ShowListEntries() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (menu->tagType == 5) {
		menu->listShown[0x71] = TRUE;
		menu->listShown[0x86] = TRUE;
		menu->listShown[0x87] = TRUE;
		this->ShowUsedParts();
		menu->listShown[0x72] = TRUE;
		menu->listShown[0x07] = TRUE;
		menu->listShown[0x6F] = TRUE;
		menu->listShown[0x08] = TRUE;
		menu->listShown[0x75] = TRUE;
		menu->listShown[0x76] = TRUE;
		return;
	}
	menu->listShown[0x35] = TRUE;
	menu->listShown[0x88] = TRUE;
	menu->listShown[0x36] = TRUE;
	for (int i = 0; i < 28; i++) {
		if (g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, i) == TRUE) {
			menu->listShown[0x19 + i] = TRUE;
		}
	}
}

// Address: 0x00124BD0
// Status: matching
// Quality: stand-in (the camera is sampled into a second layout of CameraBlock through casts)
// Draws the editor in pass 4: the off-screen layers of the tag (state 4), the list models
// (DrawListModels, with the opening camera in state 0x14), the parts and the texts.
void CGraffitiEditor::DrawListDefault(unsigned phase) {
	if (phase != 4) {
		return;
	}
	if (this->state == 0x18 || this->state == 0x19 || this->state == 0x1A || this->state == 0x16) {
		return;
	}
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	D3DCOLOR colour;
	if (menu->alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(menu->alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	int state = this->state;
	if (state != 0x12) {
		menu->listShown[0x7B] = TRUE;
		if (state == 0x15) {
			menu->listShown[0x14] = TRUE;
			menu->listShown[0x13] = TRUE;
			menu->listShown[0x11] = TRUE;
			menu->listShown[0x0F] = TRUE;
			menu->listShown[0x17] = TRUE;
			menu->listShown[0x0B] = TRUE;
		}
	} else {
		menu->listShown[0x79] = TRUE;
	}
	g_pMGameGLInterface->SetAddressMode(0, FALSE);
	if (this->state == 4) {
		menu->HidePageModels();
		menu->modelShown[0x20] = TRUE;
		menu->modelShown[0x24] = TRUE;
		if (menu->pageBoxEntry == 0) {
			menu->modelShown[0x23] = TRUE;
			menu->modelShown[0x1E] = TRUE;
		} else {
			menu->modelShown[0x22] = TRUE;
			menu->modelShown[0x1F] = TRUE;
		}
		if (g_pMGameGLInterface->return0() >= 0) {
			menu->DrawPageModels();
			g_pMGameGLInterface->ReturnZeroAlt();
		}
		if (menu->padState == 0) {
			menu->RenderPicture(menu->variant);
			if (g_pMGameGLInterface->return0() >= 0) {
				menu->DrawRowQuadWithMenuAlpha(menu->variant);
				if (menu->tagType < 5) {
					menu->listShown[0x09] = TRUE;
				}
				g_pMGameGLInterface->ReturnZeroAlt();
			}
		}
	}
	if (this->state == 0x10 || this->state == 0x11) {
		if (menu->tagType < 5) {
			menu->listShown[0x09] = TRUE;
		}
	}
	if (g_texIndexPerStage[0] != -1) {
		g_texIndexPerStage[0] = -1;
		g_pMGameGLInterface->setTextureByIndex(0, -1);
	}
	g_pMGameGLInterface->SetAddressMode(0, TRUE);
	g_pMGameGLInterface->setViewport(NULL);
	if (this->state == 0x14) {
		GraffitiCameraBlock camera;
		SampleCameraAnim((const CameraBlock *)menu->cameraDat0, (CameraAnim *)menu->cameraDat1, menu->cameraFrame, (CameraBlock *)&camera);
		g_pMGameGLInterface->SetProjection(camera.fov, camera.nearZ, camera.farZ);
		LookAt(camera.from, camera.to, camera.angle);
	}
	if (g_pMGameGLInterface->return0() < 0) {
		return;
	}
	if (this->state == 0x14) {
		this->DrawListModels(TRUE);
	} else {
		this->DrawListModels(FALSE);
	}
	if (menu->padState != 0) {
		menu->showReconnectControllerMessage();
	}
	g_pMGameGLInterface->SetAddressMode(0, FALSE);
	if (this->state != 0 && this->state != 1) {
		for (int i = 0; i < 5; i++) {
			menu->RenderPicture(i);
		}
	}
	if (g_texIndexPerStage[0] != -1) {
		g_texIndexPerStage[0] = -1;
		g_pMGameGLInterface->setTextureByIndex(0, -1);
	}
	g_pMGameGLInterface->SetAddressMode(0, TRUE);
	if (this->state == 0x10 || this->state == 0x11) {
		g_pMGameGLInterface->SetAddressMode(0, FALSE);
		g_pMGameGLInterface->SetAddressMode(1, FALSE);
		menu->RenderPictureUnlit(menu->variant);
		menu->DrawRowQuadWithAlpha(menu->variant, menu->tagFade);
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_pMGameGLInterface->SetAddressMode(0, TRUE);
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
	}
	this->DrawEditorMessage();
	if (this->state == 4) {
		if (menu->padState == 0 && menu->tagType < 5) {
			this->DrawTagName(1.0f);
		}
	} else if (this->state == 0x10 || this->state == 0x11) {
		if (menu->tagType < 5) {
			this->DrawTagName(menu->tagFade);
		}
	}
	if (this->state != 0x14 && this->state != 0 && menu->padState == 0) {
		g_pMGameGLInterface->SetAddressMode(0, FALSE);
		state = this->state;
		if (state != 0xC && state != 0xD && state != 0xE && state != 0x10 && state != 0x11 && state != 0xF &&
			menu->tagType >= 0 && menu->tagType <= 4 && state != 4) {
			menu->DrawRowQuadWithMenuAlpha(menu->tagType);
		}
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_pMGameGLInterface->SetAddressMode(0, TRUE);
	}
	if (this->state != 0x12) {
		if (menu->padState == 0) {
			drawTextEx(90.0f, 173.0f, 1.0f, colour, 0.8f, 0.8f, g_backHintTexts[g_Language.Get()][0]);
		}
	} else {
		menu->ShowSaveMessage(1);
	}
	state = this->state;
	if (state == 3 || state == 0xC || state == 0x12 || state == 0x10 || state == 0x11 || state == 4) {
		if (menu->tagType == 5) {
			menu->Nop0Arg();
			menu->DrawCellNumber();
		} else {
			menu->DrawCellDigits();
		}
	}
	g_pMGameGLInterface->ReturnZeroAlt();
}

// Address: 0x00125100
// Status: matching
// Quality: stand-in (the menu cast to CCharacterGrid for its sound, the default tag read twice and the tail written out per case)
// The editor: loads the five selected tags (state 0x16), opens with the camera (0x14, 0x15),
// lets the player pick a tag of a size (3, the tags of the save data) or a custom one (the
// pages of slotGood), loads it (0xC-0xE) and edits it (4), then saves the five tags to their
// files (6) and loads the Mark press textures again before deleting itself (0x17-0x1A).
// Spelling notes: the default tag is read twice before the FileQueue call (`tag` and the
// argument; VC7 shares the load and copies it into edi after the pushes), and the custom tag
// is looked up through variant just stored (keeps the store before the argument load).
// Several cases end with an explicit `this->ShowListEntries(); return;` instead of `break`: those
// keep their own copy of the tail, which the original's other exits jump into (0x10, 0x11, 0xD,
// 0xE, the page check of 3 and the pad check of 4). The page buttons test menu->column, not
// the local, so that VC7 does not thread the -1 path past the 7 test.
void CGraffitiEditor::Exec0Default() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	menu->secondPointerX = -24.0f;
	menu->secondPointerY = 5.4f;
	menu->secondPointerZ = 100.0f;
	memset(menu->listShown, 0, sizeof(menu->listShown));
	menu->listShown[0x0A] = TRUE;
	menu->listShown[0x00] = TRUE;
	menu->listShown[0x01] = TRUE;
	menu->listShown[0x05] = TRUE;
	menu->listShown[0x04] = TRUE;
	menu->listShown[0x03] = TRUE;
	menu->listShown[0x02] = TRUE;
	menu->listShown[0x06] = TRUE;
	switch ((UINT)this->state) {
	case 0:
		this->state = 1;
		this->counter = 0;
		menu->tagType = 0;
		menu->alpha = 0.0f;
		menu->ResetSavedLayers();
		menu->driveSlot = 8;
		menu->ResetBoardCursor();
		return;
	case 1:
		if (g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
			this->state = 0x16;
			this->step = 0;
		}
		return;
	case 0x16:
		switch ((UINT)this->step) {
		case 0:
			if (menu->tags[0].custom[0]) {
				menu->variant = 0;
				int found = menu->LoadCustomTag(TRUE, menu->tags[0].selected[menu->variant]);
				this->loading = TRUE;
				if (found == 0) {
					int tag = g_defaultTags[0];
					FileQueue(eFILETYPE_MARKTEX, g_defaultTags[0]);
					menu->tags[0].custom[0] = FALSE;
					menu->tags[0].selected[0] = tag;
					this->loading = FALSE;
				}
			} else {
				FileQueue(eFILETYPE_MARKTEX, menu->tags[0].selected[0]);
				this->loading = FALSE;
			}
			this->step = 1;
		case 1:
			if (!FileCheck(eFILETYPE_MARKTEX, 0) && this->loading != TRUE) {
				return;
			}
			if (this->loading == FALSE) {
				menu->CopyFilePicture(0);
			}
			this->step = 2;
			if (menu->tags[0].custom[1]) {
				menu->variant = 1;
				int found = menu->LoadCustomTag(TRUE, menu->tags[0].selected[menu->variant]);
				this->loading = TRUE;
				if (found == 0) {
					int tag = g_defaultTags[1];
					FileQueue(eFILETYPE_MARKTEX, g_defaultTags[1]);
					menu->tags[0].custom[1] = FALSE;
					menu->tags[0].selected[1] = tag;
					this->loading = FALSE;
				}
			} else {
				FileQueue(eFILETYPE_MARKTEX, menu->tags[0].selected[1]);
				this->loading = FALSE;
			}
		case 2:
			if (!FileCheck(eFILETYPE_MARKTEX, 0) && this->loading != TRUE) {
				return;
			}
			if (this->loading == FALSE) {
				menu->CopyFilePicture(1);
			}
			this->step = 3;
			if (menu->tags[0].custom[2]) {
				menu->variant = 2;
				int found = menu->LoadCustomTag(TRUE, menu->tags[0].selected[menu->variant]);
				this->loading = TRUE;
				if (found == 0) {
					int tag = g_defaultTags[2];
					FileQueue(eFILETYPE_MARKTEX, g_defaultTags[2]);
					menu->tags[0].custom[2] = FALSE;
					menu->tags[0].selected[2] = tag;
					this->loading = FALSE;
				}
			} else {
				FileQueue(eFILETYPE_MARKTEX, menu->tags[0].selected[2]);
				this->loading = FALSE;
			}
		case 3:
			if (!FileCheck(eFILETYPE_MARKTEX, 0) && this->loading != TRUE) {
				return;
			}
			if (this->loading == FALSE) {
				menu->CopyFilePicture(2);
			}
			this->step = 4;
			if (menu->tags[0].custom[3]) {
				menu->variant = 3;
				int found = menu->LoadCustomTag(TRUE, menu->tags[0].selected[menu->variant]);
				this->loading = TRUE;
				if (found == 0) {
					int tag = g_defaultTags[3];
					FileQueue(eFILETYPE_MARKTEX, g_defaultTags[3]);
					menu->tags[0].custom[3] = FALSE;
					menu->tags[0].selected[3] = tag;
					this->loading = FALSE;
				}
			} else {
				FileQueue(eFILETYPE_MARKTEX, menu->tags[0].selected[3]);
				this->loading = FALSE;
			}
		case 4:
			if (!FileCheck(eFILETYPE_MARKTEX, 0) && this->loading != TRUE) {
				return;
			}
			if (this->loading == FALSE) {
				menu->CopyFilePicture(3);
			}
			this->step = 5;
			if (menu->tags[0].custom[4]) {
				menu->variant = 4;
				int found = menu->LoadCustomTag(TRUE, menu->tags[0].selected[menu->variant]);
				this->loading = TRUE;
				if (found == 0) {
					int tag = g_defaultTags[4];
					FileQueue(eFILETYPE_MARKTEX, g_defaultTags[4]);
					menu->tags[0].custom[4] = FALSE;
					menu->tags[0].selected[4] = tag;
					this->loading = FALSE;
				}
			} else {
				FileQueue(eFILETYPE_MARKTEX, menu->tags[0].selected[4]);
				this->loading = FALSE;
			}
		case 5:
			if (!FileCheck(eFILETYPE_MARKTEX, 0) && this->loading != TRUE) {
				return;
			}
			if (this->loading == FALSE) {
				menu->CopyFilePicture(4);
			}
			this->step = 6;
			this->state = 8;
			return;
		}
		return;
	case 8:
		if (getSomeUnknownAllocated_0x6Field()) {
			SetFadeEndColour(0, (1.0f / 60.0f));
			this->state = 0x14;
			menu->cameraFrame = 0.0f;
			menu->skipCamera = 0;
		}
		return;
	case 0x14:
		menu->cameraFrame += 1.0f;
		if (menu->cameraFrame > 299.0f) {
			menu->cameraFrame = 299.0f;
			menu->alpha = 0.0f;
			this->state = 0x15;
			return;
		}
		if (menu->cameraFrame > 30.0f) {
			if (menu->padState != 0) {
				menu->cameraFrame = 299.0f;
				menu->skipCamera = 1;
				return;
			}
			if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
				menu->cameraFrame = 298.0f;
				menu->skipCamera = 1;
				((CCharacterGrid *)menu)->PlayMenuSound(0);
			}
		}
		if (menu->padState != 0) {
			menu->cameraFrame = 299.0f;
			menu->skipCamera = 1;
		}
		return;
	case 0x15:
		menu->alpha += 0.08f;
		if (menu->alpha >= 1.0f || menu->skipCamera != 0) {
			menu->skipCamera = 0;
			menu->alpha = 1.0f;
			this->state = 2;
			menu->InputTagSizePage();
		}
		return;
	case 2: {
		if (menu->padState != 0) {
			menu->InputTagSizePage();
			return;
		}
		int result = menu->InputTagSizePage();
		if (result < 0) {
			this->counter = 10;
			this->state = 5;
			return;
		}
		if (result > 0) {
			this->state = menu->tagType == 5 ? 10 : 3;
			menu->column = 0;
			menu->row = 0;
		}
		return;
	}
	case 0xA:
		menu->slotScanned[menu->driveSlot] = menu->StartScan(menu->driveSlot);
		this->state = 0xB;
		return;
	case 0xB:
		if (g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
			this->ShowUsedParts();
			this->state = 3;
		}
		menu->ResetBoardCursor();
		return;
	case 0x13:
		menu->slotScanned[menu->driveSlot] = menu->ScanHardDisk(menu->driveSlot);
		menu->ResetBoardCursor();
		this->ShowUsedParts();
		this->state = 2;
		break;
	case 3: {
		this->ShowCollectedTags();
		if (menu->padState != 0) {
			break;
		}
		int result = menu->InputBoardCell();
		if (result < 0) {
			this->state = 2;
		}
		if (result <= 0) {
			break;
		}
		if (menu->tagType == 5) {
			int column = menu->column;
			if (column < 0 || column > 6) {
				if (menu->driveSlot != 8) {
					break;
				}
				if (menu->column == -1) {
					if (--menu->page < 0) {
						menu->page = 0;
					}
				}
				if (menu->column == 7) {
					if (++menu->page > 9) {
						menu->page = 9;
					}
				}
				break;
			}
			menu->tagIndex = column + (menu->row + menu->page * 4) * 7;
			menu->tagCustom = 1;
			if (menu->slotGood[menu->tagIndex] == 0) {
				this->ShowListEntries();
				return;
			}
		} else {
			menu->tagIndex = menu->row * 7 + menu->column;
			menu->tagCustom = 1;
			if (!g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, menu->tagIndex)) {
				break;
			}
			menu->tagIndex += menu->tagType * 28;
		}
		menu->pageBoxEntry = 1;
		if (menu->tagType == 5) {
			menu->variant = menu->slotKind[menu->tagIndex];
		} else {
			menu->variant = menu->tagType;
		}
		if (menu->tagType == 5) {
			this->backupIndex_MAYBE = 0;
		} else {
			this->backupIndex_MAYBE = 2;
		}
		if (menu->variant >= 4) {
			this->backupIndex_MAYBE++;
		}
		menu->SaveLayer(menu->variant);
		menu->CopyPixelsToSecondHalf(this->backupIndex_MAYBE);
		this->state = 0xC;
		if (menu->tagType == 5) {
			menu->savedSelected[0] = menu->tags[0].selected[menu->variant];
			menu->savedCustom[0] = menu->tags[0].custom[menu->variant];
			menu->tags[0].selected[menu->variant] = menu->tagIndex;
			menu->tags[0].custom[menu->variant] = TRUE;
		} else {
			menu->savedSelected[0] = menu->tags[0].selected[menu->tagType];
			menu->savedCustom[0] = menu->tags[0].custom[menu->tagType];
			menu->tags[0].selected[menu->tagType] = menu->row * 7 + menu->column;
			menu->tags[0].selected[menu->tagType] += menu->tagType * 28;
			menu->tags[0].custom[menu->variant] = FALSE;
		}
		break;
	}
	case 0x12:
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			((CCharacterGrid *)menu)->PlayMenuSound(0);
			this->state = 0x11;
		}
		break;
	case 0xC:
		if (menu->tagType == 5) {
			if (menu->LoadCustomTag(menu->tagCustom, menu->tagIndex) == 0) {
				this->state = 0x12;
				return;
			}
			this->state = 0x10;
			menu->tagFade = 0.0f;
			break;
		}
		FileQueue(eFILETYPE_MARKTEX, menu->tagIndex);
		this->state = 0xD;
		break;
	case 0x10:
		menu->tagFade += 0.08f;
		if (menu->tagFade >= 1.0f) {
			menu->tagFade = 1.0f;
			this->state = 4;
		}
		this->ShowListEntries();
		return;
	case 0x11:
		menu->tagFade -= 0.08f;
		if (menu->tagFade <= 0.0f) {
			menu->tagFade = 0.0f;
			menu->tags[0].selected[menu->variant] = menu->savedSelected[0];
			menu->tags[0].custom[menu->variant] = menu->savedCustom[0];
			menu->RestoreLayer(menu->variant);
			if (menu->tags[0].custom[menu->variant]) {
				menu->LoadCustomTag(menu->tags[0].custom[menu->variant], menu->tags[0].selected[menu->variant]);
			}
			menu->CopyPixelsFromSecondHalf(this->backupIndex_MAYBE);
			this->state = 3;
		}
		this->ShowListEntries();
		return;
	case 0xE:
		if (FileCheck(eFILETYPE_MARKTEX, 0)) {
			menu->CopyFilePicture(menu->variant);
			this->state = 3;
		}
		this->ShowListEntries();
		return;
	case 0xD:
		if (FileCheck(eFILETYPE_MARKTEX, 0)) {
			menu->CopyFilePicture(menu->tagType);
			this->state = 0x10;
			menu->tagFade = 0.0f;
		}
		this->ShowListEntries();
		return;
	case 4: {
		if (menu->padState != 0) {
			this->ShowListEntries();
			return;
		}
		int result = menu->InputYesNoBare();
		if (result == 1) {
			this->state = 2;
		} else if (result == -1) {
			this->state = 0x11;
		}
		break;
	}
	case 5:
		this->state = 6;
		return;
	case 6: {
		for (int i = 0; i < 5; i++) {
			BOOL custom = menu->tags[0].custom[i];
			g_SaveData.SetSelectedTag(0, (eTAGTYPE)i, menu->tags[0].selected[i], FALSE);
			g_SaveData.SetCustomTagSelected(0, (eTAGTYPE)i, custom, FALSE);
			if (custom) {
				this->WriteTagFile(i);
			}
		}
		this->state = 0x17;
		if (g_tagBufferSS != NULL) {
			operator delete(g_tagBufferSS);
			g_tagBufferSS = NULL;
		}
		if (g_tagBufferS != NULL) {
			operator delete(g_tagBufferS);
			g_tagBufferS = NULL;
		}
		if (g_tagBufferM != NULL) {
			operator delete(g_tagBufferM);
			g_tagBufferM = NULL;
		}
		if (g_tagBufferL != NULL) {
			operator delete(g_tagBufferL);
			g_tagBufferL = NULL;
		}
		if (g_tagBufferXL != NULL) {
			operator delete(g_tagBufferXL);
			g_tagBufferXL = NULL;
		}
		g_lpProgress->Show(FALSE, TRUE);
		return;
	}
	case 0x17:
		this->state = 0x18;
		menu->FreeTextures();
		menu->ReleaseSizeQuads();
		menu->ReleaseRowQuads();
		return;
	case 0x18:
		if (FileQueue(eFILETYPE_MARKPRESSORTEX, 4) == TRUE) {
			this->state = 0x19;
		}
		return;
	case 0x19:
		if (FileCheck(eFILETYPE_MARKPRESSORTEX, 0)) {
			this->state = 0x1A;
		}
		return;
	case 0x1A:
		g_lpProgress->Hide();
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		return;
	case 7:
		if (this->counter++ > 10 && getSomeUnknownAllocated_0x6Field()) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		return;
	case 9:
		menu->listShown[0x14] = TRUE;
		menu->listShown[0x13] = TRUE;
		menu->listShown[0x11] = TRUE;
		menu->listShown[0x0F] = TRUE;
		menu->listShown[0x17] = TRUE;
		menu->listShown[0x0B] = TRUE;
		if (getSomeUnknownAllocated_0x6Field()) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		return;
	default:
		return;
	}
	this->ShowListEntries();
}

extern int g_defaultTags[5];
