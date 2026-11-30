/* JSRF Decompilation: JSRF/GraffitiMenu.cpp
Object 0x00126AC0-0x00127E5F: the graffiti menu CGraffitiMenu (vtable 0x001DA300, 16 slots;
the exception handlers 0x0018A1F8, 0x0018A223 and 0x0018A25C serve its destructor, constructor
and Exec0Default).

Evidence for the edges. The object before ends with the members of the graffiti editor
CGraffitiEditor (GraffitiTagEdit) and the CGraffitiMenu member
0x00126920; its constructor and destructor share the handler 0x0018A1D8, whose block has the
same content as the one of 0x0018A1F8 here, so they are two objects. This object starts with
the destructor 0x00126AC0 (the first store of the vtable 0x001DA300), then the two input
helpers 0x00126CA0 and 0x00126E20, the getters 0x00127060 and 0x00127070 (called by the earlier
object 0x00122240, which therefore is another object), DrawListDefault (slot 3), the controller
check 0x001274D0, the constructor 0x00127590, the scalar deleting destructor 0x001277F0 (slot
0) and Exec0Default (slot 1, jump table 0x00127E3C). The destructor of CGraffitiTagSelect at
0x00127E60 begins the next object. The doubles -0.5 and 0.5 of ReadStick follow the
vtable in .rdata (0x001DA340, 0x001DA348).

The menu offers three pages (cursor 0-2): the graffiti editor CGraffitiEditor (eACTID 0x1DE3),
CGraffitiTagSelect (0x1DE4) and CGraffitiTagBoard (0x1DE5); state 4 waits on the menu, 5 opens the
page, 6 and 7 wait for it to finish.
*/

#include "GraffitiMenu.hpp"
#include "CFadeManager.hpp"
#include "CTextureSlots.hpp"
#include "Files.hpp"
#include "Language.hpp"
#include "PadHost.hpp"

// Address: 0x00127590
// Status: matching
CGraffitiMenu::CGraffitiMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag)
{
	int i;
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x200);
	this->cursor = 0;
	this->childId = (eACTID)-1;
	this->state = 0;
	this->counter = 0;
	this->variant = 0;
	this->padState = 0;
	this->saveDevice_MAYBE = 0;
	this->saveCount_MAYBE = 0;
	this->driveLetter = 0;
	this->AllocSaveBlocks();
	this->offsetX_MAYBE = 0;
	this->offsetY_MAYBE = 0;
	this->scale_MAYBE = 1.0f;
	this->partsX = 0;
	this->partsY = 0;
	this->partsZ = 102.0f;
	this->rangeX_MAYBE = 22.0f;
	this->rangeY_MAYBE = 30.0f;
	this->rangeSize_MAYBE = 2064.0f;
	this->listDepth = 320.0f;
	this->posX_MAYBE = 68.0f;
	this->posY_MAYBE = 312.0f;
	this->posScale_MAYBE = 1.0f;
	this->angle_MAYBE = 0x3555;
	this->shiftX_MAYBE = -17.0f;
	this->shiftY_MAYBE = -22.0f;
	for (i = 0; i < 4; i++) {
		for (int j = 0; j < 5; j++) {
			this->tags[i].selected[j] = 0;
			this->tags[i].custom[j] = 0;
		}
		this->savedSelected[i] = 0;
		this->savedCustom[i] = 0;
	}
	this->ResetLayer();
	this->ResetSavedLayers();
	this->ResetEditing();
	this->hasPicture = 0;
	for (i = 0; i < 10 * 28; i++) {
		this->slotGood[i] = 0;
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1C8, 1);
	for (i = 0; i < 128; i++) {
		this->modelShown[i] = 0;
		this->frame[i] = 0.0f;
		this->motion[i] = 0;
	}
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 15; j++) {
			this->layers[i][j].id = -1;
		}
	}
	new CGraffitiCamera(this, (eACTID)0x1DE6, (eACTFLAG)1);
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
}

// Address: 0x00227718
// The pulse of the highlighted wall: 0.5 when the menu opens, then down by 1/60 a frame
// (Exec0Default); g_wallTintRate is the rate of the tint g_wallTint
static float g_wallTintRate = 1.0f;
// Address: 0x0022771C
static float g_wallPopTime = 0.5f;
// Address: 0x00258F98
// The tint of the highlighted wall, 0 to 1 (Exec0Default, DrawListDefault)
static float g_wallTint = {0};
// Address: 0x00258F9C
// The frame of the motion of wall 7 (DrawListDefault)
static float g_wallMotionFrame = {0};

// Address: 0x00126AC0
// Status: matching
// Frees the textures of the menu (keys of CTextureSlots) and deletes the models loaded by
// the Mark loaders of FileManager (FileManager), then frees the Mark file.
CGraffitiMenu::~CGraffitiMenu() {
	int i;
	this->FreeSaveBlocks();
	if (this->textures4[0] != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->textures4[0]);
	}
	if (this->textures4[1] != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->textures4[1]);
	}
	if (this->textures4[2] != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->textures4[2]);
	}
	if (this->textures4[3] != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->textures4[3]);
	}
	for (i = 0; i < 80; i++) {
		if (this->textures2[i] != 0xFFFFFFFF) {
			g_textureSlots.ReleaseTexture(this->textures2[i]);
		}
		if (this->textures1[i] != 0xFFFFFFFF) {
			g_textureSlots.ReleaseTexture(this->textures1[i]);
		}
	}
	for (i = 0; i < 14; i++) {
		if (this->textures3[i] != 0xFFFFFFFF) {
			g_textureSlots.ReleaseTexture(this->textures3[i]);
		}
	}
	for (i = 0; i < 80; i++) {
		if (this->textures5[i] != 0xFFFFFFFF) {
			g_textureSlots.ReleaseTexture(this->textures5[i]);
		}
	}
	for (i = 0; i < 70; i++) {
		if (this->keyboard[i] != NULL) {
			delete this->keyboard[i];
		}
	}
	for (i = 0; i < 128; i++) {
		if (this->models[i] != NULL) {
			delete this->models[i];
		}
	}
	for (i = 0; i < 370; i++) {
		if (this->font1Progress2[i] != NULL) {
			delete this->font1Progress2[i];
		}
		if (this->font1Progress[i] != NULL) {
			delete this->font1Progress[i];
		}
	}
	for (i = 0; i < 12; i++) {
		if (this->wallProgress[i] != NULL) {
			delete this->wallProgress[i];
		}
	}
	for (i = 0; i < 137; i++) {
		if (this->listProgress[i] != NULL) {
			delete this->listProgress[i];
		}
	}
	FileFree(eFILETYPE_MARK, 0);
}

// Address: 0x00126CA0
// Status: matching
// The stores of +0xB68 and +0xB6C come before the other flags: in member order the original's
// registers (0 in eax, 1 and 100.0f in edx) are not reached (found by permute.py).
// Resets the editing state of the menu (the constructor, and Exec0Default when a page closes).
void CGraffitiMenu::ResetEditing() {
	this->inputEnabled_MAYBE = 1;
	this->boxEntry = 1;
	this->colourR = 0xFF;
	this->colourG = 0;
	this->yesNoBoxEntry = 1;
	this->pageBoxEntry = 1;
	this->firstPointerZ = 100.0f;
	this->secondPointerZ = 100.0f;
	this->colourB = 0;
	this->strength = 0;
	this->sprayDelay = 0;
	this->still = 0;
	this->hasPainted_MAYBE = 0;
	this->tool = 4;
	this->stamp = 0;
	this->sizeIndex = 0;
	this->brushX = 0.0f;
	this->brushY = 0.0f;
	this->lastBrushX = 0.0f;
	this->lastBrushY = 0.0f;
	this->pickerColumn = 0.0f;
	this->pickerRow = 0.0f;
	this->holdUp = 0;
	this->holdDown = 0;
	this->holdLeft = 0;
	this->holdRight = 0;
	this->scrollX = 0.0f;
	this->scrollY = 0.0f;
	this->scroll = 0.0f;
	this->pressure = 0;
	this->cursorX = 0.0f;
	this->cursorY = 0.0f;
	this->alpha = 1.0f;
	this->cameraFrame = 0;
	this->skipCamera = 0;
	this->thirdBoxEntry_MAYBE = 0;
	this->cursorPulse2_MAYBE = 0;
	this->cursorPulse2Falling_MAYBE = 0;
	this->cursorPulse = 0;
	this->cursorPulseFalling = 0;
	this->column = 0;
	this->row = 0;
	this->tagType = 0;
	this->driveSlot = 8;
	this->page = 0;
	this->firstPointerX = 0;
	this->firstPointerY = 0;
	this->secondPointerX = 0;
	this->secondPointerY = 0;
	for (int i = 0; i < 16; i++) {
		this->grains[i].active = 0;
		this->grains[i].x = 0.0f;
		this->grains[i].y = 0.0f;
		this->grains[i].wait = 0;
		this->grains[i].life = 0;
		this->grains[i].red = 0;
		this->grains[i].green = 0;
		this->grains[i].blue = 0;
		this->grains[i].alpha = 0;
		this->grains[i].fall = 0.0f;
		this->grains[i].speed = 0.0f;
	}
}

// Address: 0x00126E20
// Status: matching
// Turns the left stick into steps: stickX and stickY are -1, 0 or 1 for one frame per push and
// again every few frames while the stick is held (after 25 frames, then every 10 or 20). The
// first two compares of each axis are with double constants (0x001DA340, 0x001DA348), the
// others with floats.
void CGraffitiMenu::ReadStick() {
	if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.5f) {
		this->stickX = 0;
		this->stickXHeld = 0;
		this->stickY = 0;
		this->stickYHeld = 0;
		this->repeatXLeft = 0;
		this->repeatXRight = 0;
		return;
	}
	if (this->screen == 8 || this->state == 4) {
		float x = g_activeControllerInput_MAYBE.lStickX;
		UINT delay = this->screen == 8 ? 10 : 20;
		if (x < -0.5) {
			this->repeatXLeft++;
		} else {
			this->repeatXLeft = 0;
		}
		if (x >= 0.5) {
			this->repeatXRight++;
		} else {
			this->repeatXRight = 0;
		}
		if (this->stickXHeld != 0 && this->repeatXLeft <= 25 && this->repeatXRight <= 25) {
			this->stickX = 0;
		} else {
			if (x >= 0.5f || this->repeatXRight > 25) {
				if (this->repeatXRight > 25) {
					this->repeatXRight = delay;
				}
				this->stickX = 1;
				this->stickXHeld = 1;
			}
			if (x < -0.5f || this->repeatXLeft > 25) {
				if (this->repeatXLeft > 25) {
					this->repeatXLeft = delay;
				}
				this->stickX = -1;
				this->stickXHeld = 1;
			}
		}
	} else {
		float x = g_activeControllerInput_MAYBE.lStickX;
		if (this->stickXHeld == 0) {
			if (x >= 0.5f) {
				this->stickX = 1;
				this->stickXHeld = 1;
			}
			if (x < -0.5f) {
				this->stickX = -1;
				this->stickXHeld = 1;
			}
		} else {
			this->stickX = 0;
		}
	}
	float y = g_activeControllerInput_MAYBE.lStickY;
	if (y < -0.5) {
		this->repeatYUp++;
	} else {
		this->repeatYUp = 0;
	}
	if (y >= 0.5) {
		this->repeatYDown++;
	} else {
		this->repeatYDown = 0;
	}
	if (this->stickYHeld != 0 && this->repeatYUp <= 25 && this->repeatYDown <= 25) {
		this->stickY = 0;
		return;
	}
	if (y >= 0.5f || this->repeatYDown > 25) {
		if (this->repeatYDown > 25) {
			this->repeatYDown = 10;
		}
		this->stickY = -1;
		this->stickYHeld = 1;
	}
	if (y < -0.5f || this->repeatYUp > 25) {
		if (this->repeatYUp > 25) {
			this->repeatYUp = 10;
		}
		this->stickY = 1;
		this->stickYHeld = 1;
	}
}

// Address: 0x00127060
// Status: matching
int CGraffitiMenu::GetStickX() {
	return this->stickX;
}

// Address: 0x00127070
// Status: matching
int CGraffitiMenu::GetStickY() {
	return this->stickY;
}

// Address: 0x00127080
// Status: matching
// The tint is the colour-channel idiom of DrawSpriteLit (an int c[4] whose register-held elements
// keep their slots; docs/compiler.md). material is declared at function scope: as a block local
// VC7 homes it in the dead slot of the first parameter, where the original has the conversion temporaries
// and scale.
// Draws the twelve walls of the menu (the models of wall.dat) in the states 4 and 8: the wall of
// the page under the cursor (9, 10 or 11) pops out while g_wallPopTime falls from 0.5 and is
// tinted towards cyan by g_wallTint; wall 7 plays the motion 3. Then the name of the page.
void CGraffitiMenu::DrawListDefault(unsigned phase) {
	int i;
	DWORD material;
	g_lpActMan->GetAction((eACTID)0x1DE3);
	g_lpActMan->GetAction((eACTID)0x1DE6);
	if (phase != 9) {
		return;
	}
	switch (this->state) {
	case 3:
		g_pMGameGLInterface->setClearColour(0);
		g_pMGameGLInterface->clear(0xFFFFFFFF);
		g_wallPopTime = 0.5f;
		return;
	case 4:
	case 8:
		for (i = 0; i < 12; i++) {
			if (!this->wallShown[i]) {
				continue;
			}
			PushMatrix();
			if ((this->cursor == 0 && i == 9) || (this->cursor == 1 && i == 10) || (this->cursor == 2 && i == 11)) {
				this->wallProgress[i]->flags &= ~1;
				this->wallProgress[i]->drawMode = 0;
				SetTranslateTransformed(-32.0f, 24.0f, 949.0f);
				if (g_wallPopTime > 0.0f && this->wallProgress[i] != NULL) {
					float scale = 0.5f - g_wallPopTime + 1.0f;
					PushMatrix();
					TranslateZ(0.5f);
					if (scale > 1.0f) {
						SetTranslateTransformedCoord(this->wallProgress[i]->meshes->nodeMatrix.m);
						Scale(scale, scale, 0.0f);
						TranslateTransformed(this->wallProgress[i]->meshes->nodeMatrix.m);
					}
					if (g_wallPopTime < 1.0f) {
						this->wallProgress[i]->alphaOverride = g_wallPopTime;
					}
					this->wallProgress[i]->Draw(0, 0);
					if (g_wallPopTime < 1.0f) {
						this->wallProgress[i]->alphaOverride = -1.0f;
					}
					PopMatrix();
				}
				if (this->wallProgress[i] != NULL) {
					g_pMGameGLInterface->GetMaterialPart(this->wallProgress[i]->meshes->parts[1].texture, 1, &material);
					int c[4];
					c[0] = material >> 24;
					c[1] = (material >> 16) & 0xFF;
					c[2] = (material >> 8) & 0xFF;
					c[3] = material & 0xFF;
					UINT tint = ((rint((float)(255 - c[2]) * g_wallTint) + c[2]) << 8) | ((rint((float)-c[1] * g_wallTint) + c[1]) << 16) | (rint((float)(255 - c[3]) * g_wallTint) + c[3]) | (c[0] << 24);
					g_pMGameGLInterface->SetMaterialPart(this->wallProgress[i]->meshes->parts[1].texture, 1, tint);
					this->wallProgress[i]->Draw(0, 0);
					g_pMGameGLInterface->SetMaterialPart(this->wallProgress[i]->meshes->parts[1].texture, 1, material);
				}
			} else if (i == 7) {
				this->wallProgress[7]->flags &= ~1;
				this->wallProgress[7]->flags |= 1;
				this->wallProgress[7]->drawMode = 0;
				Motion * motion = this->motionDat[3];
				if (motion != NULL) {
					g_wallMotionFrame += 1.0f;
					if (g_wallMotionFrame >= motion->frames) {
						g_wallMotionFrame = 0.0f;
					}
				}
				SetTranslateTransformed(-32.0f, 24.0f, 950.0f);
				this->wallProgress[7]->Draw(this->motionDat[3], g_wallMotionFrame);
			} else {
				SetTranslateTransformed(-32.0f, 24.0f, 950.0f);
				this->wallProgress[i]->Draw(0, 0);
			}
			PopMatrix();
		}
		if (this->padState == 0) {
			drawTextEx(100.0f, 290.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, graffitiMenuStrings[g_Language.Get()][this->cursor]);
		}
		if (this->padState != 0) {
			this->showReconnectControllerMessage();
		}
		break;
	case 5:
	case 6:
	case 7:
		break;
	case 0:
	case 1:
	case 2:
		return;
	}
}

// Address: 0x00127810
// Status: matching
// The menu: waits for the sequence (eSEQUENCE_WaitEndGraffitiMenu) and the fade, then lets the
// player pick a page with the stick or the d-pad (state 4; B or Back leaves the menu, A or Start
// fades out, state 8) and opens it (state 5), until the page deletes itself.
void CGraffitiMenu::Exec0Default() {
	CActSequence * sequence = (CActSequence *)g_lpActMan->GetAction(eACTID_ACTSEQUENCE);
	this->WatchControllers();
	this->counter++;
	this->ReadStick();
	int i;
	for (i = 0; i < 137; i++) {
		this->listShown[i] = 0;
	}
	UINT state = this->state;
	if (state == 4 || state == 8) {
		g_wallTint += g_wallTintRate * 0.033333335f;
		if (g_wallTintRate > 0.0f) {
			if (g_wallTint >= 1.0f) {
				g_wallTint = 1.0f;
				g_wallTintRate *= -1.0f;
			}
		} else if (g_wallTint <= 0.0f) {
			g_wallTint = 0.0f;
			g_wallTintRate *= -1.0f;
		}
		g_wallPopTime -= 0.016666668f;
		if (g_wallPopTime < 0.0f) {
			g_wallPopTime = 0.5f;
		}
	}
	switch (state) {
	case 0:
		this->state = 1;
	case 1:
		if (sequence->m_NextMethod == eSEQUENCE_WaitEndGraffitiMenu) {
			this->state = 2;
			SetFadeEndColour(0xFF000000, 0.05f);
		}
		break;
	case 2:
		if (getSomeUnknownAllocated_0x6Field() && g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
			SetFadeEndColour(0, 0.016666668f);
			this->state = 3;
		}
		break;
	case 3:
		this->mode = 0;
		this->surfaceA = 0;
		this->sizeIndex = 0;
		this->state = 4;
		this->inputEnabled_MAYBE = 1;
		return;
	case 4: {
		for (i = 0; i < 12; i++) {
			this->wallShown[i] = 0;
		}
		this->wallShown[7] = 1;
		this->wallShown[8] = 1;
		this->wallShown[9] = 1;
		this->wallShown[10] = 1;
		this->wallShown[11] = 1;
		if (this->padState != 0) {
			break;
		}
		int cursor;
		if (this->stickX != 0) {
			cursor = this->cursor;
			if (this->stickX < 0) {
				cursor--;
				CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
				if (sound != NULL) {
					sound->PlaySound(8, 3, NULL);
				}
			}
			if (this->stickX > 0) {
				cursor++;
				CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
				if (sound != NULL) {
					sound->PlaySound(8, 3, NULL);
				}
			}
			if (cursor < 0) {
				cursor = 2;
			} else if (cursor > 2) {
				cursor = 0;
			}
		} else {
			if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
				this->holdLeft++;
			} else {
				this->holdLeft = 0;
			}
			if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
				this->holdRight++;
			} else {
				this->holdRight = 0;
			}
			cursor = this->cursor;
			if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
				cursor--;
				CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
				if (sound != NULL) {
					sound->PlaySound(8, 3, NULL);
				}
				if (this->holdLeft > 25) {
					this->holdLeft = 20;
				}
			}
			if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
				cursor++;
				CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
				if (sound != NULL) {
					sound->PlaySound(8, 3, NULL);
				}
				if (this->holdRight > 25) {
					this->holdRight = 20;
				}
			}
			if (cursor < 0) {
				cursor = 2;
			} else if (cursor > 2) {
				cursor = 0;
			}
		}
		this->cursor = cursor;
		if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
			if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
			if (sound != NULL) {
				sound->PlaySound(8, 0, NULL);
			}
			this->state = 8;
			this->counter = 0;
			SetFadeEndColour(0xFF000000, 0.05f);
			}
		} else {
			CTrtSoundXbox * sound = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
			if (sound != NULL) {
				sound->PlaySound(8, 2, NULL);
			}
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			return;
		}
		break;
	}
	case 8:
		if (this->counter >= 15 && getSomeUnknownAllocated_0x6Field()) {
			this->state = 5;
			switch (this->cursor) {
			case 0:
				new CGraffitiEditor(this, (eACTID)0x1DE3, (eACTFLAG)0x300);
				this->childId = (eACTID)0x1DE3;
				this->wallShown[9] = 1;
				return;
			case 1:
				new CGraffitiTagSelect(this, (eACTID)0x1DE4, (eACTFLAG)0x300);
				this->wallShown[10] = 1;
				this->childId = (eACTID)0x1DE4;
				return;
			case 2:
				new CGraffitiTagBoard(this, (eACTID)0x1DE5, (eACTFLAG)0x300);
				this->childId = (eACTID)0x1DE5;
				this->wallShown[11] = 1;
				return;
			}
			break;
		}
		switch (this->cursor) {
		case 0:
			this->wallShown[9] = 1;
			return;
		case 1:
			this->wallShown[10] = 1;
			return;
		case 2:
			this->wallShown[11] = 1;
			return;
		}
		break;
	case 5:
		if (g_lpActMan->GetAction(this->childId) == NULL && getSomeUnknownAllocated_0x6Field()) {
			this->state = 3;
			if (this->hasPicture != 0) {
				this->state = 6;
			}
			this->ResetEditing();
			SetFadeEndColour(0, 0.016666668f);
		}
		break;
	case 6:
		new CGraffitiTagSelect(this, (eACTID)0x1DE4, (eACTFLAG)0x300);
		this->childId = (eACTID)0x1DE4;
		this->state = 7;
		return;
	case 7:
		if (g_lpActMan->GetAction(this->childId) == NULL && getSomeUnknownAllocated_0x6Field()) {
			this->state = 3;
			this->hasPicture = 0;
			SetFadeEndColour(0, 0.016666668f);
		}
		break;
	}
}

// Address: 0x001274D0
// Status: matching
// The store through the pointer keeps the last two stores from becoming a setne: the clear merges into the first arm's.
// Watches the controllers: padState 1 when no gamepad is attached any more, 2 while the
// active one is missing, back to 0 when it is pressed again.
void CGraffitiMenu::WatchControllers() {
	DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	UINT * state = &this->padState;
	if (*state > 1) {
		if (*state == 2 && (g_inputs[g_activeController_MAYBE].releasedButtonMask & 1)) {
			this->padState = 0;
		}
	} else {
		DWORD found[4];
		for (int k = 0; k < 4; k++) {
			found[k] = TRUE;
		}
		switch (g_activeController_MAYBE) {
		case 0: found[0] = devices & 1; break;
		case 1: found[1] = devices & 2; break;
		case 2: found[2] = devices & 4; break;
		case 3: found[3] = devices & 8; break;
		}
		int missing = 0;
		UINT i = 0;
		do {
			if (!found[i]) {
				missing++;
			}
		} while (++i < 4);
		if (missing == 0) {
			this->padState = 0;
		} else {
			*state = 1;
		}
	}
}

// Address: 0x001277F0
// Status: matching
// CGraffitiMenu::`scalar_deleting_destructor', generated with the vtable.

extern char * graffitiMenu_ja[3];

extern char * graffitiMenu_en[3];

extern char * graffitiMenu_fr[3];

extern char * graffitiMenu_de[3];

extern char * graffitiMenu_es[3];

extern char * graffitiMenu_it[3];
