/* JSRF Decompilation: JSRF/Graffiti/CGraffitiTagBoard.cpp
CGraffitiTagBoard, 0x00121980-0x00121F10.
*/

#include "GraffitiMenuPictures.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"


// Address: 0x00121980
// Status: matching
// Quality: stand-in (the menu cast to CCharacterGrid for its sound)
// The steps of the tag board: fade in (0), wait for the menu (1), the title screen (2, up to 299
// frames or a confirm button after 30), fade in the board (3), pick a cell (4), take the tag of
// the cell (5), show it (6), hide it (7), confirm it (8), fade out and delete (9), and back to
// the board (10 to 12). The flags of the menu are set again every frame.
void CGraffitiTagBoard::Exec0Default() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	CGraffitiEditor * editor = (CGraffitiEditor *)g_lpActMan->GetAction(eACTID_GRAFFITIEDITOR);
	menu->secondPointerX = -24.0f;
	menu->secondPointerY = 5.4f;
	menu->secondPointerZ = 100.0f;
	memset(menu->listShown, 0, sizeof(menu->listShown));
	menu->listShown[0x0A] = 1;
	menu->listShown[0x00] = 1;
	menu->listShown[0x01] = 1;
	menu->listShown[0x71] = 1;
	menu->listShown[0x86] = 1;
	menu->listShown[0x87] = 1;
	editor->ShowUsedParts();
	menu->listShown[0x72] = 1;
	menu->listShown[0x07] = 1;
	menu->listShown[0x6F] = 1;
	menu->listShown[0x08] = 1;
	menu->listShown[0x75] = 1;
	menu->listShown[0x76] = 1;
	switch (this->state) {
	case 0:
		this->state = 1;
		SetFadeEndColour(0xFF000000, 0.05f);
		menu->phase = 0;
		menu->alpha = 0.0f;
		menu->ResetSavedLayers();
		menu->driveSlot = 8;
		menu->tagType = 5;
		menu->ResetBoardCursor();
		menu->slotScanned[menu->driveSlot] = menu->StartScan(menu->driveSlot);
		break;
	case 1:
		if (getSomeUnknownAllocated_0x6Field() && g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
			SetFadeEndColour(0, (1.0f / 60.0f));
			this->state = 2;
			menu->cameraFrame = 0.0f;
			menu->skipCamera = 0;
		}
		break;
	case 2:
		menu->cameraFrame += 1.0f;
		if (menu->cameraFrame > 299.0f) {
			menu->cameraFrame = 299.0f;
			menu->alpha = 0.0f;
			this->state = 3;
			break;
		}
		if (menu->cameraFrame > 30.0f && menu->padState == 0 && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
			menu->cameraFrame = 298.0f;
			menu->skipCamera = 1;
			((CCharacterGrid *)menu)->PlayMenuSound(0);
		}
		if (menu->padState != 0) {
			menu->skipCamera = 1;
			menu->cameraFrame = 299.0f;
		}
		break;
	case 3:
		menu->alpha += 0.08f;
		if (menu->alpha >= 1.0f || menu->skipCamera) {
			menu->alpha = 1.0f;
			menu->skipCamera = 0;
			this->state = 4;
		}
		break;
	case 10:
		menu->slotScanned[menu->driveSlot] = menu->StartScan(menu->driveSlot);
		this->state = 11;
		break;
	case 11:
		if (g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
			menu->ResetBoardCursor();
			editor->ShowUsedParts();
			this->state = 4;
		}
		break;
	case 12:
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			((CCharacterGrid *)menu)->PlayMenuSound(0);
			this->state = 10;
		}
		break;
	case 4: {
		menu->tagType = 5;
		if (menu->padState != 0) {
			break;
		}
		int picked = menu->InputBoardCell();
		if (picked < 0) {
			this->state = 9;
			SetFadeEndColour(0xFF000000, 0.05f);
		}
		if (picked <= 0) {
			break;
		}
		if (menu->column >= 0 && menu->column <= 6) {
			if (menu->driveSlot < 8) {
				menu->tagIndex = menu->row * 7 + menu->column;
				menu->tagCustom = 0;
			} else {
				menu->tagIndex = (menu->row + menu->page * 4) * 7 + menu->column;
				menu->tagCustom = 1;
			}
			if (menu->slotGood[menu->tagIndex]) {
				this->state = 5;
				menu->pageBoxEntry = 1;
			}
		} else if (menu->driveSlot == 8) {
			if (menu->column == -1 && --menu->page < 0) {
				menu->page = 0;
			}
			if (menu->column == 7 && ++menu->page > 9) {
				menu->page = 9;
			}
		}
		break;
	}
	case 5:
		menu->variant = menu->slotKind[menu->tagIndex];
		if (!menu->LoadTagPicture(menu->tagCustom, menu->tagIndex)) {
			this->state = 12;
			break;
		}
		menu->savedSelected[0] = menu->tags[0].selected[menu->variant];
		menu->tags[0].selected[menu->variant] = menu->tagIndex;
		this->state = 6;
		menu->pageBoxEntry = 1;
		menu->tagFade = 0.0f;
		break;
	case 6:
		menu->tagFade += 0.08f;
		if (menu->tagFade >= 1.0f) {
			menu->tagFade = 1.0f;
			this->state = 8;
		}
		break;
	case 7:
		menu->tagFade -= 0.08f;
		if (menu->tagFade <= 0.0f) {
			menu->tagFade = 0.0f;
			this->state = 4;
		}
		break;
	case 8: {
		if (menu->padState != 0) {
			break;
		}
		int answer = menu->InputYesNoBare();
		if (answer == 1) {
			menu->hasPicture = 1;
			this->state = 9;
			SetFadeEndColour(0xFF000000, 0.05f);
		} else if (answer == -1) {
			this->state = 7;
			menu->tags[0].selected[menu->variant] = menu->savedSelected[0];
		}
		break;
	}
	case 9:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
}

// Address: 0x00121F10
// Status: matching
// Quality: stand-in (the camera is sampled into a second layout of CameraBlock through casts, and the empty member is called as LTCG::Nop0Arg(menu))
// In pass 9: draws the tag board of the menu between the two render calls of the graphics
// interface: the picked tag (state 8) or the one being shown (6, 7), the camera of the first
// screen (2), the hints, and the message of a missing pad.
void CGraffitiTagBoard::DrawListDefault(unsigned phase) {
	if (phase != 9) {
		return;
	}
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	CGraffitiEditor * editor = (CGraffitiEditor *)g_lpActMan->GetAction(eACTID_GRAFFITIEDITOR);
	D3DCOLOR colour;
	if (menu->alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(menu->alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	if (this->state != 12) {
		menu->listShown[0x7B] = 1;
	} else {
		menu->listShown[0x79] = 1;
	}
	if (g_pMGameGLInterface->return0() >= 0) {
		g_pMGameGLInterface->SetAddressMode(0, FALSE);
		g_pMGameGLInterface->SetAddressMode(1, FALSE);
		if (this->state == 8) {
			menu->HidePageModels();
			if (menu->padState == 0) {
				menu->modelShown[0x20] = 1;
				menu->modelShown[0x24] = 1;
				if (menu->pageBoxEntry == 0) {
					menu->modelShown[0x23] = 1;
					menu->modelShown[0x1E] = 1;
				} else {
					menu->modelShown[0x22] = 1;
					menu->modelShown[0x1F] = 1;
				}
				menu->RenderPictureUnlit(menu->variant);
				menu->DrawRowQuadWithMenuAlpha(menu->variant);
			}
		}
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_pMGameGLInterface->SetAddressMode(0, TRUE);
		g_pMGameGLInterface->SetAddressMode(1, TRUE);
		g_pMGameGLInterface->setViewport(NULL);
		if (this->state == 2) {
			GraffitiCameraBlock camera;
			// The frame is passed as the bits of the float counter.
			SampleCameraAnim((const CameraBlock *)menu->cameraDat0, (CameraAnim *)menu->cameraDat1, menu->cameraFrame, (CameraBlock *)&camera);
			g_pMGameGLInterface->SetProjection(camera.fov, camera.nearZ, camera.farZ);
			LookAt(camera.from, camera.to, camera.angle);
		}
		if (this->state == 2) {
			editor->DrawListModels(TRUE);
		} else {
			editor->DrawListModels(FALSE);
		}
		if (this->state == 6 || this->state == 7) {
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
		this->DrawStateHint();
		if (this->state != 2) {
			LTCG::Nop0Arg(menu);
		}
		if (this->state != 2) {
			menu->DrawCellNumber();
		}
		if (this->state == 8) {
			menu->DrawPageModels();
		}
		if (this->state != 12) {
			if (menu->padState == 0) {
				drawTextEx(90.0f, 173.0f, 1.0f, colour, 0.8f, 0.8f, g_backHintTexts[g_Language.Get()][0]);
			}
		} else {
			menu->ShowSaveMessage(1);
		}
		g_pMGameGLInterface->ReturnZeroAlt();
	}
	if (menu->padState != 0) {
		menu->showReconnectControllerMessage();
	}
}

extern char * g_backHintJapanese[1];

extern char * g_backHintEnglish[1];

extern char * g_backHintFrench[1];

extern char * g_backHintGerman[1];

extern char * g_backHintSpanish[1];

extern char * g_backHintItalian[1];

extern char ** g_backHintTexts[6];
