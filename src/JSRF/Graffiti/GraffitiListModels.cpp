/* JSRF Decompilation: JSRF/Graffiti/GraffitiListModels.cpp
A separate object: functions of GraffitiTagEdit call forward into it, and a function never lies below a callee of its own object.
*/

#include "GraffitiTagEdit.hpp"

// Address: 0x00227510
float g_tagTextureMatrix[6] = {
	1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f
};

// Address: 0x00227528
float g_tagTextureOffsets[5][2] = { { 0.0f, 0.0f }, { 0.5f, 0.0f }, { 0.0f, 0.25f }, { 0.5f, 0.25f }, { 0.0f, 0.5f } };


// Address: 0x00227550
// The level of the pulsing cursor (0x60 to 0xFF, DrawListModels)
static UINT g_cursorPulseLevel = 0xFF;
// Address: 0x00258F88
// The direction of the pulse g_cursorPulseLevel (DrawListModels)
static BOOL g_cursorPulseFalling = 0;
// Address: 0x00258F8C
// The frames of the motions 2 of the list (DrawListModels, DrawPointer)
static float g_listMotion2Frame = 0.0f;
// Address: 0x00258F90
static float g_firstPointerFrame = 0.0f;
// Address: 0x00258F94
static float g_secondPointerFrame = 0.0f;

// Address: 0x00125DF0
// Status: matching
// Draws the list models of the menu that listShown selects (List.dat, 137 entries): the frames
// and buttons (0-9), the tag pages (0x19-0x34 with the texture offsets of the tag size, the
// cells 0x37-0x6E, the custom tag cells 0x53 on, the cursor cells 0x75 and 0x76 pulsing with
// g_cursorPulseLevel), the pointers 0x7A and 0x7B and the page number 0x87. With openingCamera set (the
// opening camera) only the entries 0-6 are drawn.
void CGraffitiEditor::DrawListModels(BOOL openingCamera) {
	UINT keys[2] = { 1, 0 };
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	Motion * motion = menu->motionDat[2];
	if (motion != NULL) {
		g_listMotion2Frame += 1.0f;
		if (g_listMotion2Frame >= motion->frames) {
			g_listMotion2Frame = 0.0f;
		}
	}
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	if (g_textureOps[1] != 0) {
		g_textureOps[1] = 0;
		g_pMGameGLInterface->setTextureOps(1, 0);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	if (g_cursorPulseFalling == FALSE) {
		g_cursorPulseLevel -= 8;
		if (g_cursorPulseLevel <= 0x60) {
			g_cursorPulseFalling = TRUE;
		}
	} else {
		g_cursorPulseLevel += 8;
		if (g_cursorPulseLevel >= 0xFF) {
			g_cursorPulseFalling = FALSE;
		}
	}
	for (int i = 0; i < 137; i++) {
		if (!menu->listShown[i]) {
			continue;
		}
		PushMatrix();
		menu->listProgress[i]->drawMode = 0;
		menu->listProgress[i]->SetPartColour(0xFFFFFFFF);
		menu->listProgress[i]->flags &= ~1;
		Progress * model = menu->listProgress[i];
		switch (i) {
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
			menu->wallProgress[i]->entryList->SetTextureTransformKind(0, 0);
			g_pMGameGLInterface->SetAddressMode(0, FALSE);
			keys[1] = menu->pictureKey_MAYBE;
			menu->listProgress[i]->partTextures = keys;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->flags |= 1;
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(menu->listDepth);
			menu->listProgress[i]->Draw(0, 0);
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetAddressMode(0, TRUE);
			break;
		case 0:
		case 1:
			menu->wallProgress[i]->entryList->SetTextureTransformKind(0, 0);
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->flags |= 1;
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(menu->listDepth);
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x36:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			g_pMGameGLInterface->SetDepthBias(-1.0f);
			if (menu->column >= 0 && menu->listShown[0x74] == 0) {
				int cell = menu->row * 7 + menu->column;
				TranslateX(g_gridCellOffsets_MAYBE[cell][0]);
				TranslateY(g_gridCellOffsets_MAYBE[cell][1]);
				TranslateZ(100.0f);
				menu->listProgress[i]->Draw(0, 0);
			}
			g_pMGameGLInterface->SetDepthBias(0.0f);
			break;
		case 0x71:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			g_pMGameGLInterface->SetDepthBias(-1.0f);
			if (menu->column >= 0 && menu->listShown[0x74] == 0) {
				int cell = menu->row * 7 + menu->column;
				TranslateX(g_cursorCellOffsets_MAYBE[cell][0]);
				TranslateY(g_cursorCellOffsets_MAYBE[cell][1]);
				TranslateZ(100.0f);
				menu->listProgress[i]->drawMode = 0;
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->Draw(0, 0);
			}
			g_pMGameGLInterface->SetDepthBias(0.0f);
			break;
		case 0x74:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			g_pMGameGLInterface->SetDepthBias(-1.0f);
			if (menu->column < 0) {
				TranslateX(11.9678698f);
			} else {
				TranslateX(26.2878704f);
			}
			TranslateY(-14.73419f);
			TranslateZ(100.0f);
			menu->listProgress[i]->Draw(0, 0);
			g_pMGameGLInterface->SetDepthBias(0.0f);
			break;
		case 0x79:
			if (openingCamera != FALSE) {
				break;
			}
			TranslateZ(100.0f);
			menu->listProgress[i]->alphaOverride = menu->alpha;
			menu->listProgress[i]->drawMode = 0;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(0, 0);
			g_pMGameGLInterface->SetDepthBias(0.0f);
			break;
		case 7:
		case 8:
			if (openingCamera != FALSE) {
				break;
			}
			TranslateZ(100.0f);
			menu->listProgress[i]->alphaOverride = menu->alpha;
			menu->listProgress[i]->drawMode = 0;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 9:
			if (openingCamera != FALSE) {
				break;
			}
			TranslateZ(100.0f);
			menu->listProgress[i]->alphaOverride = menu->tagFade;
			menu->listProgress[i]->drawMode = 0;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x70:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(100.0f);
			if (menu->slotScanned[menu->driveSlot] != 1) {
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->SetPartColour(0xFF5C5C5C);
			} else {
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->SetPartColour(0xFFFFFFFF);
			}
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x72:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			TranslateZ(100.0f);
			menu->listProgress[i]->drawMode = 0;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x7A:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			if (menu->alpha >= 1.0f) {
				menu->listProgress[i]->drawMode = 2;
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->flags |= 1;
			} else {
				menu->listProgress[i]->drawMode = 0;
				menu->listProgress[i]->flags &= ~1;
			}
			TranslateX(menu->firstPointerX);
			TranslateY(menu->firstPointerY);
			TranslateZ(menu->firstPointerZ);
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(menu->motionDat[2], g_listMotion2Frame);
			break;
		case 0x7B:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			if (menu->alpha >= 1.0f) {
				menu->listProgress[i]->drawMode = 2;
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->flags |= 1;
			} else {
				menu->listProgress[i]->drawMode = 0;
				menu->listProgress[i]->flags &= ~1;
			}
			TranslateX(menu->secondPointerX);
			TranslateY(menu->secondPointerY);
			TranslateZ(menu->secondPointerZ);
			menu->listProgress[i]->Draw(menu->motionDat[2], g_listMotion2Frame);
			break;
		case 0x77:
		case 0x78:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			menu->listProgress[i]->drawMode = 0;
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->flags |= 1;
			menu->listProgress[i]->SetPartColour((g_cursorPulseLevel | 0xFFFF0000) << 8);
			TranslateZ(100.0f);
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x86:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			if (menu->alpha >= 1.0f) {
				menu->listProgress[i]->drawMode = 2;
			} else {
				menu->listProgress[i]->drawMode = 0;
			}
			// Overwrites the value just chosen (a defect of the original)
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(100.0f);
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x87:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(100.0f);
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(menu->motionDat[4], (float)menu->page);
			break;
		case 0x0A:
		case 0x0C:
		case 0x10:
		case 0x12:
		case 0x15:
		case 0x16:
		case 0x18:
			if (openingCamera != FALSE) {
				break;
			}
			if (menu->alpha >= 1.0f) {
				model->drawMode = 2;
			} else {
				model->drawMode = 0;
			}
			TranslateZ(100.0f);
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x73:
			break;
		default:
			if (openingCamera != FALSE) {
				break;
			}
			model->alphaOverride = menu->alpha;
			if (i >= 0x19 && i <= 0x34) {
				g_pMGameGLInterface->SetDepthBias(-0.5f);
				g_tagTextureMatrix[2] = g_tagTextureOffsets[menu->tagType][0];
				g_tagTextureMatrix[5] = g_tagTextureOffsets[menu->tagType][1];
				menu->listProgress[i]->entryList->SetTextureTransformKind(0, 7);
				menu->listProgress[i]->entryList->SetTextureTransform(0, g_tagTextureMatrix);
				TranslateZ(100.0f);
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->Draw(0, 0);
				menu->listProgress[i]->entryList->ResetTextureTransform(0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
			} else if (i == 0x75 || i == 0x76 || (i >= 0x53 && i <= 0x6E) || (i >= 0x37 && i <= 0x52)) {
				if ((menu->driveSlot < 8 && i == menu->row * 7 + menu->column + 0x53) ||
					(menu->driveSlot == 8 && menu->column < 7 && menu->column != -1 && i == menu->row * 7 + menu->column + 0x37) ||
					(menu->driveSlot == 8 && menu->column == -1 && i == 0x75) ||
					(menu->driveSlot == 8 && menu->column == 7 && i == 0x76)) {
					menu->listProgress[i]->drawMode = 0;
					menu->listProgress[i]->flags &= ~1;
					menu->listProgress[i]->SetPartColour((((g_cursorPulseLevel | 0xFFFFFF00) << 8) | g_cursorPulseLevel) << 8 | g_cursorPulseLevel);
					TranslateZ(100.0f);
					menu->listProgress[i]->Draw(0, 0);
				} else {
					menu->listProgress[i]->drawMode = 0;
					menu->listProgress[i]->flags &= ~1;
					menu->listProgress[i]->SetPartColour(0xFFC0C0C0);
					TranslateZ(100.0f);
					menu->listProgress[i]->Draw(0, 0);
				}
			} else {
				menu->listProgress[i]->drawMode = 0;
				TranslateZ(100.0f);
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->Draw(0, 0);
			}
			break;
		}
		PopMatrix();
	}
}

// Address: 0x00126920
// Status: matching
// Draws one of the two pointers of the custom tag editor (list entries 0x7A and 0x7B) at its
// position, playing the motion 2.
void CGraffitiMenu::DrawPointer(BOOL secondPointer) {
	PushMatrix();
	g_pMGameGLInterface->SetDepthBias(-10.0f);
	if (secondPointer == FALSE) {
		TranslateX(this->firstPointerX);
		TranslateY(this->firstPointerY);
		TranslateZ(this->firstPointerZ);
		Motion * motion = this->motionDat[2];
		if (motion != NULL) {
			g_firstPointerFrame += 1.0f;
			if (g_firstPointerFrame >= motion->frames) {
				g_firstPointerFrame = 0.0f;
			}
		}
		this->listProgress[0x7A]->SetPartColour(0xFFFFFFFF);
		this->listProgress[0x7A]->alphaOverride = 1.0f;
		this->listProgress[0x7A]->drawMode = 0;
		this->listProgress[0x7A]->flags &= ~1;
		this->listProgress[0x7A]->Draw(this->motionDat[2], g_firstPointerFrame);
	} else {
		TranslateX(this->secondPointerX);
		TranslateY(this->secondPointerY);
		TranslateZ(this->secondPointerZ);
		Motion * motion = this->motionDat[2];
		if (motion != NULL) {
			g_secondPointerFrame += 1.0f;
			if (g_secondPointerFrame >= motion->frames) {
				g_secondPointerFrame = 0.0f;
			}
		}
		this->listProgress[0x7B]->SetPartColour(0xFFFFFFFF);
		this->listProgress[0x7B]->alphaOverride = 1.0f;
		this->listProgress[0x7B]->drawMode = 0;
		this->listProgress[0x7B]->flags &= ~1;
		this->listProgress[0x7B]->Draw(this->motionDat[2], g_secondPointerFrame);
	}
	g_pMGameGLInterface->SetDepthBias(0.0f);
	PopMatrix();
}

// Address: 0x00227558
float g_cursorCellOffsets_MAYBE[28][2] = { { 13.607876f, -11.974193f }, { 15.447876f, -11.974193f }, { 17.287874f, -11.974193f }, { 19.127874f, -11.974193f }, { 20.967875f, -11.974193f }, { 22.807873f, -11.974193f }, { 24.647873f, -11.974193f }, { 13.607876f, -13.814191f }, { 15.447876f, -13.814191f }, { 17.287874f, -13.814191f }, { 19.127874f, -13.814191f }, { 20.967875f, -13.814191f }, { 22.807873f, -13.814191f }, { 24.647873f, -13.814191f }, { 13.607876f, -15.654191f }, { 15.447876f, -15.654191f }, { 17.287874f, -15.654191f }, { 19.127874f, -15.654191f }, { 20.967875f, -15.654191f }, { 22.807873f, -15.654191f }, { 24.647873f, -15.654191f }, { 13.607876f, -17.49419f }, { 15.447876f, -17.49419f }, { 17.287874f, -17.49419f }, { 19.127874f, -17.49419f }, { 20.967875f, -17.49419f }, { 22.807873f, -17.49419f }, { 24.647873f, -17.49419f } };

// Address: 0x00227638
float g_gridCellOffsets_MAYBE[28][2] = { { 12.200012f, -12.150002f }, { 14.500008f, -12.150002f }, { 16.80001f, -12.150002f }, { 19.10001f, -12.150002f }, { 21.40001f, -12.150002f }, { 23.700012f, -12.150002f }, { 26.000008f, -12.150002f }, { 12.200012f, -14.449997f }, { 14.500008f, -14.449997f }, { 16.80001f, -14.449997f }, { 19.10001f, -14.449997f }, { 21.40001f, -14.449997f }, { 23.700012f, -14.449997f }, { 26.000008f, -14.449997f }, { 12.200012f, -16.75f }, { 14.500008f, -16.75f }, { 16.80001f, -16.75f }, { 19.10001f, -16.75f }, { 21.40001f, -16.75f }, { 23.700012f, -16.75f }, { 26.000008f, -16.75f }, { 12.200012f, -19.049995f }, { 14.500008f, -19.049995f }, { 16.80001f, -19.049995f }, { 19.10001f, -19.049995f }, { 21.40001f, -19.049995f }, { 23.700012f, -19.049995f }, { 26.000008f, -19.049995f } };
