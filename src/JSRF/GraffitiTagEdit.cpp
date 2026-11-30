/* JSRF Decompilation: JSRF/GraffitiTagEdit.cpp
Object 0x00122240-0x001244DF: members of the graffiti menu CGraffitiMenu that edit the parts of a custom tag:
reset, save and restore the layers, step the colours and values, turn, scale and move a part, draw the glyphs,
the parts, the layer and the keyboard, and read the keyboard.

Edge evidence. The functions before 0x00122240 are the members of the action CGraffitiTagBoard
(vtable 0x001D9118, GraffitiMenuPictures.cpp, and CGraffitiTagBoard.cpp); nothing between calls across, so the start at
0x00122240 is not otherwise proven. The end is read off .rdata: this object's constants (0.2 of InputTurn,
-0.05f of InputMove) lie ahead of the strings of the tag names, which are the data of the next object
(GraffitiEditor, the graffiti editor), since an object puts its data's strings out ahead of its code's.
*/

#include "GraffitiTagEdit.hpp"
#include "PadHost.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x00122240
// Status: matching
// Makes part `part` of the edited layer fresh: no glyph, the place and scale of the variant.
void CGraffitiMenu::ResetPart(int part) {
	this->parts[part].id = -1;
	this->parts[part].x = g_partPositions[this->variant][part][0];
	this->parts[part].y = g_partPositions[this->variant][part][1];
	this->parts[part].angleX = 0;
	this->parts[part].angleY = 0;
	this->parts[part].angleZ = 0;
	this->parts[part].depth = 10.0f;
	this->parts[part].scaleX = g_partScales[this->variant];
	this->parts[part].scaleY = g_partScales[this->variant];
	this->parts[part].scaleZ = g_partScales[this->variant];
	this->parts[part].colour = 0;
	this->parts[part].textureIndex = 0;
	this->parts[part].style = 0;
}

// Address: 0x00122300
// Status: matching
// Resets the edited layer: 15 fresh parts, nothing selected, the pen of the layer.
void CGraffitiMenu::ResetLayer() {
	for (int i = 0; i < 15; i++) {
		this->ResetPart(i);
	}
	this->selectedPart = 0;
	this->layerX = 0;
	this->layerY = 0;
	this->layerZ = 0;
	this->keyboardPage = 0;
	this->keyboardColumn = 0;
	this->keyboardRow = 0;
	this->keyboardPart = 0;
	this->keyboardState_MAYBE = 0;
	this->showKeyGlyph = 0;
	this->firstKindColour = 0;
	this->secondKindColour = 0;
	this->defaultTextureIndex = 0;
	this->pen.angleX = 0;
	this->pen.angleY = 0;
	this->pen.angleZ = 0;
	this->keyboardHoldRight = 0;
	this->keyboardHoldLeft = 0;
	this->keyboardHoldDown = 0;
	this->keyboardHoldUp = 0;
	this->keyGlyph = -1;
	this->selectionModel = -1;
	this->pen.size = 3;
}

// Address: 0x001223B0
// Status: matching
// Resets the five saved layers and their pens.
void CGraffitiMenu::ResetSavedLayers() {
	for (int layer = 0; layer < 5; layer++) {
		int i = 0;
		do {
			this->layers[layer][i].id = -1;
			this->layers[layer][i].x = g_partPositions[this->variant][i][0];
			this->layers[layer][i].y = g_partPositions[this->variant][i][1];
			this->layers[layer][i].depth = 10.0f;
			this->layers[layer][i].angleX = 0;
			this->layers[layer][i].angleY = 0;
			this->layers[layer][i].angleZ = 0;
			this->layers[layer][i].scaleX = g_partScales[this->variant];
			this->layers[layer][i].scaleY = g_partScales[this->variant];
			this->layers[layer][i].scaleZ = g_partScales[this->variant];
			this->layers[layer][i].colour = 0;
			this->layers[layer][i].textureIndex = 0;
			this->layers[layer][i].style = 0;
			i++;
		} while (i < 15);
		this->layerPens[layer].angleX = 0;
		this->layerPens[layer].angleY = 0;
		this->layerPens[layer].angleZ = 0;
		this->layerPens[layer].size = 3;
	}
}

// Address: 0x00122490
// Status: matching
// Moves layer `layer` into the saved layer (g_savedParts, g_savedPen) and makes it fresh.
void CGraffitiMenu::SaveLayer(int layer) {
	int i = 0;
	do {
		g_savedParts[i].id = this->layers[layer][i].id;
		g_savedParts[i].x = this->layers[layer][i].x;
		g_savedParts[i].y = this->layers[layer][i].y;
		g_savedParts[i].depth = this->layers[layer][i].depth;
		g_savedParts[i].angleX = this->layers[layer][i].angleX;
		g_savedParts[i].angleY = this->layers[layer][i].angleY;
		g_savedParts[i].angleZ = this->layers[layer][i].angleZ;
		g_savedParts[i].scaleX = this->layers[layer][i].scaleX;
		g_savedParts[i].scaleY = this->layers[layer][i].scaleY;
		g_savedParts[i].scaleZ = this->layers[layer][i].scaleZ;
		g_savedParts[i].colour = this->layers[layer][i].colour;
		g_savedParts[i].textureIndex = this->layers[layer][i].textureIndex;
		g_savedParts[i].style = this->layers[layer][i].style;
		this->layers[layer][i].id = -1;
		this->layers[layer][i].x = g_partPositions[this->variant][i][0];
		this->layers[layer][i].y = g_partPositions[this->variant][i][1];
		this->layers[layer][i].depth = 10.0f;
		this->layers[layer][i].angleX = 0;
		this->layers[layer][i].angleY = 0;
		this->layers[layer][i].angleZ = 0;
		this->layers[layer][i].scaleX = g_partScales[this->variant];
		this->layers[layer][i].scaleY = g_partScales[this->variant];
		this->layers[layer][i].scaleZ = g_partScales[this->variant];
		this->layers[layer][i].colour = 0;
		this->layers[layer][i].textureIndex = 0;
		this->layers[layer][i].style = 0;
		i++;
	} while (i < 15);
	g_savedPen.angleX = this->layerPens[layer].angleX;
	g_savedPen.angleY = this->layerPens[layer].angleY;
	g_savedPen.angleZ = this->layerPens[layer].angleZ;
	g_savedPen.size = this->layerPens[layer].size;
	this->layerPens[layer].angleX = 0;
	this->layerPens[layer].angleY = 0;
	this->layerPens[layer].angleZ = 0;
	this->layerPens[layer].size = 3;
}

// Address: 0x001225F0
// Status: matching
// Puts the saved layer back into layer `layer`.
void CGraffitiMenu::RestoreLayer(int layer) {
	int i = 0;
	do {
		this->layers[layer][i].id = g_savedParts[i].id;
		this->layers[layer][i].x = g_savedParts[i].x;
		this->layers[layer][i].y = g_savedParts[i].y;
		this->layers[layer][i].depth = g_savedParts[i].depth;
		this->layers[layer][i].angleX = g_savedParts[i].angleX;
		this->layers[layer][i].angleY = g_savedParts[i].angleY;
		this->layers[layer][i].angleZ = g_savedParts[i].angleZ;
		this->layers[layer][i].scaleX = g_savedParts[i].scaleX;
		this->layers[layer][i].scaleY = g_savedParts[i].scaleY;
		this->layers[layer][i].scaleZ = g_savedParts[i].scaleZ;
		this->layers[layer][i].colour = g_savedParts[i].colour;
		this->layers[layer][i].textureIndex = g_savedParts[i].textureIndex;
		this->layers[layer][i].style = g_savedParts[i].style;
		i++;
	} while (i < 15);
	this->layerPens[layer].angleX = g_savedPen.angleX;
	this->layerPens[layer].angleY = g_savedPen.angleY;
	this->layerPens[layer].angleZ = g_savedPen.angleZ;
	this->layerPens[layer].size = g_savedPen.size;
}

// Address: 0x001226B0
// Status: matching
// Steps the colour of the selected part with the pad (six colours for the first kind, two for
// the second), or with selectedPart -2 or -1 the colour of all parts of the first or second kind.
void CGraffitiMenu::StepPartColour() {
	int id = this->parts[this->selectedPart].id;
	if (id >= 0 || this->selectedPart < 0) {
		int count;
		if (this->selectedPart >= 0) {
			switch (GraffitiPartKind(id)) {
			case 0:
				count = 6;
				break;
			case 1:
				count = 2;
				break;
			default:
				return;
			}
		} else {
			count = this->selectedPart == -2 ? 6 : 2;
		}
		int colour;
		if (this->selectedPart < 0) {
			if (this->selectedPart == -2) {
				colour = this->firstKindColour;
			} else {
				colour = this->secondKindColour;
			}
		} else {
			colour = this->parts[this->selectedPart].colour;
		}
		BOOL changed = FALSE;
		if (this->GetStickY() > 0) {
			changed = TRUE;
			colour++;
			((CCharacterGrid *)this)->PlayMenuSound(changed);
		}
		if (this->GetStickY() < 0) {
			changed = TRUE;
			colour--;
			((CCharacterGrid *)this)->PlayMenuSound(changed);
		}
		if (colour < 0) {
			colour = count - 1;
		}
		if (colour >= count) {
			colour = 0;
		}
		if (this->selectedPart < 0) {
			if (!changed) {
				return;
			}
			for (int i = 0; i < 15; i++) {
				id = this->parts[i].id;
				if (id < 0x84 && id >= 0 && id < 0x5E) {
					if ((id < 0x24 && this->selectedPart == -2) || (id >= 0x24 && this->selectedPart == -1)) {
						this->parts[i].colour = colour;
					}
				}
			}
			if (this->selectedPart == -2) {
				this->firstKindColour = colour;
			} else {
				this->secondKindColour = colour;
			}
		} else {
			this->parts[this->selectedPart].colour = colour;
			id = this->parts[this->selectedPart].id;
			if (id < 0x84 && id >= 0 && id < 0x5E) {
				if (id < 0x24) {
					this->firstKindColour = colour;
				} else {
					this->secondKindColour = colour;
				}
			}
		}
	}
}

// Address: 0x00122840
// Status: matching
// With no part selected the shoulder buttons turn the pen's third value and the stick steps its
// first two (each 0 to 0x167, wrapping); with a part selected they turn the part (+-0x16C) and
// the stick moves it.
void CGraffitiMenu::InputTurn() {
	if (this->selectedPart < 0) {
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x200) {
			if (--this->pen.angleZ < 0) {
				this->pen.angleZ = 0x167;
			}
		} else if (g_activeControllerInput_MAYBE.heldButtonMask & 0x100) {
			if (++this->pen.angleZ > 0x167) {
				this->pen.angleZ = 0;
			}
		}
	}
	if (this->selectedPart < 0) {
		if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.7f) {
			return;
		}
		float x = -g_activeControllerInput_MAYBE.lStickX;
		float y = -g_activeControllerInput_MAYBE.lStickY;
		float stepX = x >= 0.7f ? 1.0f : (x <= -0.7f ? -1.0f : 0.0f);
		float stepY = y >= 0.7f ? 1.0f : (y <= -0.7f ? -1.0f : 0.0f);
		this->pen.angleX += (int)stepY;
		this->pen.angleY += (int)stepX;
		if (this->pen.angleX < 0) {
			this->pen.angleX = 0x167;
		}
		if (this->pen.angleX > 0x167) {
			this->pen.angleX = 0;
		}
		if (this->pen.angleY < 0) {
			this->pen.angleY = 0x167;
		}
		if (this->pen.angleY > 0x167) {
			this->pen.angleY = 0;
		}
		return;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x200) {
		this->parts[this->selectedPart].angleZ -= 0x16C;
	} else if (g_activeControllerInput_MAYBE.heldButtonMask & 0x100) {
		this->parts[this->selectedPart].angleZ += 0x16C;
	}
	if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.2) {
		return;
	}
	float x = -g_activeControllerInput_MAYBE.lStickX;
	float y = -g_activeControllerInput_MAYBE.lStickY;
	this->parts[this->selectedPart].angleX += (int)(y * 182.04445f);
	this->parts[this->selectedPart].angleY += (int)(x * 182.04445f);
}

// Address: 0x00122A50
// Status: matching
// On a confirm button: clears the selected part, and resets the layer when no part is left
// (or when nothing was selected).
void CGraffitiMenu::ClearPart() {
	if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
		return;
	}
	((CCharacterGrid *)this)->PlayMenuSound(0);
	if (this->selectedPart < 0) {
		this->ResetLayer();
		return;
	}
	this->ResetPart(this->selectedPart);
	int i;
	for (i = 0; i < 15; i++) {
		if (this->parts[i].id >= 0) {
			break;
		}
	}
	if (i == 15) {
		this->ResetLayer();
	}
}

// Address: 0x00122AE0
// Status: matching
// Steps the pen's size (1 to 7) with the pad.
void CGraffitiMenu::StepPenSize() {
	if (this->GetStickY() > 0 && this->pen.size < 7) {
		this->pen.size++;
		((CCharacterGrid *)this)->PlayMenuSound(1);
	}
	if (this->GetStickY() < 0 && this->pen.size > 1) {
		this->pen.size--;
		((CCharacterGrid *)this)->PlayMenuSound(1);
	}
}

// Address: 0x00122B30
// Status: matching
// The shoulder buttons grow or shrink scaleZ (0.5 to 5.0) of the selected part, or of all
// parts; the stick scales the part (0.1 to 5.0, more slowly for the variants from 2 on). When all
// parts are scaled, their places scale with them.
void CGraffitiMenu::InputScale() {
	float d = 0.0f;
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x200) {
		d = 0.01f;
	} else if (g_activeControllerInput_MAYBE.heldButtonMask & 0x100) {
		d = -0.01f;
	}
	if (this->selectedPart < 0) {
		for (int i = 0; i < 15; i++) {
			float v = d + this->parts[i].scaleZ;
			this->parts[i].scaleZ = v;
			if (v < 0.5f) {
				this->parts[i].scaleZ = 0.5f;
			} else if (v > 5.0f) {
				this->parts[i].scaleZ = 5.0f;
			}
		}
	} else {
		this->parts[this->selectedPart].scaleZ += d;
		if (this->parts[this->selectedPart].scaleZ < 0.5f) {
			this->parts[this->selectedPart].scaleZ = 0.5f;
		}
		if (this->parts[this->selectedPart].scaleZ > 5.0f) {
			this->parts[this->selectedPart].scaleZ = 5.0f;
		}
	}
	if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.2) {
		return;
	}
	float sx = g_activeControllerInput_MAYBE.lStickX;
	float sy = -g_activeControllerInput_MAYBE.lStickY;
	if (this->variant <= 1) {
		sx *= 0.01f;
		sy *= 0.01f;
	} else {
		sx *= 0.005f;
		sy *= 0.005f;
	}
	if (this->selectedPart < 0) {
		for (int i = 0; i < 15; i++) {
			float oldX = this->parts[i].scaleX;
			float oldY = this->parts[i].scaleY;
			this->parts[i].scaleX += sx;
			this->parts[i].scaleY += sy;
			if (this->parts[i].scaleX < 0.1f) {
				this->parts[i].scaleX = 0.1f;
			}
			if (this->parts[i].scaleY < 0.1f) {
				this->parts[i].scaleY = 0.1f;
			}
			if (this->parts[i].scaleX > 5.0f) {
				this->parts[i].scaleX = 5.0f;
			}
			if (this->parts[i].scaleY > 5.0f) {
				this->parts[i].scaleY = 5.0f;
			}
			this->parts[i].x = this->parts[i].scaleX / oldX * this->parts[i].x;
			this->parts[i].y = this->parts[i].scaleY / oldY * this->parts[i].y;
		}
		return;
	}
	this->parts[this->selectedPart].scaleX += sx;
	this->parts[this->selectedPart].scaleY += sy;
	if (this->parts[this->selectedPart].scaleX < 0.1f) {
		this->parts[this->selectedPart].scaleX = 0.1f;
	}
	if (this->parts[this->selectedPart].scaleY < 0.1f) {
		this->parts[this->selectedPart].scaleY = 0.1f;
	}
	if (this->parts[this->selectedPart].scaleX > 5.0f) {
		this->parts[this->selectedPart].scaleX = 5.0f;
	}
	if (this->parts[this->selectedPart].scaleY > 5.0f) {
		this->parts[this->selectedPart].scaleY = 5.0f;
	}
}

// Address: 0x00122E20
// Status: matching
// The shoulder buttons change the depth (9.0 to 14.0) of the selected part or of all parts; the
// stick moves the selected part, or all parts that have a glyph.
void CGraffitiMenu::InputMove() {
	float d = 0.0f;
	if (this->parts[this->selectedPart].id >= 0 || this->selectedPart < 0) {
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x200) {
			d = -0.05f;
		} else if (g_activeControllerInput_MAYBE.heldButtonMask & 0x100) {
			d = 0.05f;
		}
		if (this->selectedPart < 0) {
			for (int i = 0; i < 15; i++) {
				float v = d + this->parts[i].depth;
				this->parts[i].depth = v;
				if (v <= 9.0f) {
					this->parts[i].depth = 9.0f;
				} else if (v >= 14.0f) {
					this->parts[i].depth = 14.0f;
				}
			}
		} else {
			this->parts[this->selectedPart].depth += d;
			if (this->parts[this->selectedPart].depth <= 9.0f) {
				this->parts[this->selectedPart].depth = 9.0f;
			}
			if (this->parts[this->selectedPart].depth >= 14.0f) {
				this->parts[this->selectedPart].depth = 14.0f;
			}
		}
		if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.2) {
			return;
		}
		float sx = g_activeControllerInput_MAYBE.lStickX * 0.05f;
		float sy = -g_activeControllerInput_MAYBE.lStickY;
		sy *= 0.05f;
		if (this->selectedPart < 0) {
			for (int i = 0; i < 15; i++) {
				if (this->parts[i].id >= 0) {
					this->parts[i].x += sx;
					this->parts[i].y += sy;
				}
			}
		} else {
			this->parts[this->selectedPart].x += sx;
			this->parts[this->selectedPart].y += sy;
		}
	}
}

// Address: 0x00123060
// Status: matching
// Steps the texture index of the selected part (0 to 0x4F, wrapping) with the pad, or of all parts.
void CGraffitiMenu::StepPartValue() {
	int value;
	if (this->selectedPart < 0) {
		value = this->defaultTextureIndex;
	} else {
		value = this->parts[this->selectedPart].textureIndex;
	}
	BOOL changed = FALSE;
	if (this->GetStickY() > 0) {
		changed = TRUE;
		value++;
		((CCharacterGrid *)this)->PlayMenuSound(changed);
	}
	if (this->GetStickY() < 0) {
		changed = TRUE;
		value--;
		((CCharacterGrid *)this)->PlayMenuSound(changed);
	}
	if (value >= 0x50) {
		value = 0;
	} else if (value < 0) {
		value = 0x4F;
	}
	if (this->selectedPart < 0) {
		if (changed) {
			for (int i = 0; i < 15; i++) {
				this->parts[i].textureIndex = value;
			}
			this->defaultTextureIndex = value;
		}
	} else {
		this->parts[this->selectedPart].textureIndex = value;
		this->defaultTextureIndex = value;
	}
}

// Address: 0x00123120
// Status: matching
// Buttons 0x8000 and 0x4000 select the next or previous part (repeating after 25 frames held);
// below part 0 come -1 and, on screen 9 only, -2. Then shows the model of the selection.
void CGraffitiMenu::SelectPart() {
	int lowest = this->screen != 9 ? -1 : -2;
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
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		if (this->holdRight > 25) {
			this->holdRight = 20;
		}
		if (++this->selectedPart > 14) {
			this->selectedPart = lowest;
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		if (this->holdLeft > 25) {
			this->holdLeft = 20;
		}
		if (--this->selectedPart < lowest) {
			this->selectedPart = 14;
		}
	}
	if (this->selectedPart < 0) {
		if (this->screen == 9) {
			this->modelShown[0x55] = 1;
		} else {
			this->modelShown[0x7C] = 1;
		}
	} else {
		this->modelShown[0x54] = 1;
	}
}

// Address: 0x00123240
// Status: matching
// Draws the glyphs of the 15 parts with the models 0x5E-0x6C (0x6D-0x7B on screen 8) that are
// shown: each glyph is a cell of the model's texture, picked through the texture matrix. The
// first kind has a second set of cells per colour 1 (+0x38); with colour 2 the glyphs
// 0x3D-0x41 have their own cells.
void CGraffitiMenu::DrawGlyphs() {
	UINT first;
	UINT last;
	if (this->screen == 8) {
		first = 0x6D;
		last = 0x7B;
	} else {
		first = 0x5E;
		last = 0x6C;
	}
	int i = 0;
	for (UINT k = first; k <= last; k++) {
		if (this->modelShown[k]) {
			PushMatrix();
			if (this->parts[i].id >= 0) {
				UINT glyph = this->parts[i].id;
				if (glyph < 0x5E) {
					if (this->parts[i].style == 1) {
						glyph += 0x38;
					} else if (this->parts[i].style == 2) {
						if (this->parts[i].id == 0x3D) {
							glyph = 0x94;
						}
						if (this->parts[i].id == 0x3E) {
							glyph = 0x95;
						}
						if (this->parts[i].id == 0x3F) {
							glyph = 0x96;
						}
						if (this->parts[i].id == 0x40) {
							glyph = 0x97;
						}
						if (this->parts[i].id == 0x41) {
							glyph = 0x98;
						}
					} else if (glyph == 0x5D) {
						glyph = 0x5B;
					}
				} else {
					glyph += 0x3B;
				}
				g_pMGameGLInterface->SetDepthBias(-11.0f);
				g_glyphTextureMatrix[2] = g_glyphCells[glyph][0];
				g_glyphTextureMatrix[5] = g_glyphCells[glyph][1];
				this->models[k]->entryList->SetTextureTransformKind(0, 7);
				this->models[k]->entryList->SetTextureTransform(0, g_glyphTextureMatrix);
				SetTranslateTransformed(this->partsX, this->partsY, this->partsZ);
				this->models[k]->Draw(0, 0);
				this->models[k]->entryList->ResetTextureTransform(0);
				g_pMGameGLInterface->setTexCoordIndex(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
			}
			PopMatrix();
		}
		i++;
	}
	this->models[0]->entryList->SetTextureTransformKind(0, 0);
	this->models[0]->entryList->ResetTextureTransform(0);
}

// Address: 0x00123410
// Status: matching
// The font model of glyph keyGlyph (kind keyboardPage) in the colour of its kind, or -1.
int CGraffitiMenu::GlyphModel() {
	if (this->keyGlyph < 0) {
		return -1;
	}
	if (this->keyboardPage == 0) {
		return this->keyGlyph + this->firstKindColour * 36;
	}
	if (this->keyboardPage == 1) {
		return this->keyGlyph + this->secondKindColour * 0x3A + 0xB4;
	}
	return this->keyGlyph + 0xEE;
}

// Address: 0x00123460
// Status: matching
// Found by permute.py, then reduced. The cosine local and `0 <= part->id` are load-bearing; which of the parentheses
// in the translation are is not obvious, and they stay where removing one changes the bytes.
// Draws one part with the pen: places it on the sphere turned by the pen's angles (the part's
// place turned about the two axes), turns and scales it, then draws its glyph from font1 in the
// colour of its kind with the two textures of textureIndex, and the outline glyph of colour 1 or 2.
void CGraffitiMenu::DrawPart(GraffitiPart * part, GraffitiPen * pen) {
	float y;
	float x;
	UINT keys[3];
	keys[1] = 0;
	keys[2] = 0;
	keys[0] = 2;
	g_pMGameGLInterface->SetProjection(g_sizeProjectionAngles[pen->size], 0.005f, 10000.0f);
	float d = part->depth - 10.0f;
	x = part->x;
	y = part->y;
	float r = Hypot(d, x);
	int a = ATan(x, d);
	a += (int)(pen->angleY * 182.04445f);
	float tmp = Cos(a);
	d = (tmp * r);
	x = Sin(a) * r;
	r = Hypot(y, d);
	a = ATan(d, y);
	a += (int)(pen->angleX * 182.04445f);
	y = (Cos(a) * r);
	float z = Sin(a) * r;
	SetTranslateTransformed(x + this->layerX, y + this->layerY, (g_sizeDepths[pen->size] + this->layerZ) + z + 9.0f);
	RotateZ(part->angleZ);
	RotateY(part->angleY - (int)(pen->angleY * -182.04445f));
	RotateX(part->angleX - (int)(pen->angleX * -182.04445f));
	ScaleX(part->scaleX);
	ScaleY(part->scaleY);
	ScaleZ(part->scaleZ);
	if (0 <= part->id) {
		int glyph;
		switch (GraffitiPartKind(part->id)) {
		case 0:
			glyph = part->colour * 36;
			break;
		case 1:
			glyph = part->colour * 0x3A + 0xB4;
			break;
		default:
			glyph = 0xEE;
			break;
		}
		int base = glyph;
		glyph += part->id;
		this->font1Progress[glyph]->entryList->SetTextureTransformKind(0, 0);
		keys[1] = this->textures2[part->textureIndex];
		keys[2] = this->textures1[part->textureIndex];
		this->font1Progress[glyph]->partTextures = keys;
		this->font1Progress[glyph]->Draw(0, 0);
		this->font1Progress[glyph]->entryList->ResetTextureTransform(0);
		if (part->style == 1) {
			this->font1Progress[base + 0x5B]->entryList->SetTextureTransformKind(0, 0);
			this->font1Progress[base + 0x5B]->partTextures = keys;
			this->font1Progress[base + 0x5B]->Draw(0, 0);
			this->font1Progress[base + 0x5B]->entryList->ResetTextureTransform(0);
		} else if (part->style == 2) {
			this->font1Progress[base + 0x5C]->entryList->SetTextureTransformKind(0, 0);
			this->font1Progress[base + 0x5C]->partTextures = keys;
			this->font1Progress[base + 0x5C]->Draw(0, 0);
			this->font1Progress[base + 0x5C]->entryList->ResetTextureTransform(0);
		}
	}
}

// Address: 0x00123740
// Status: matching
// Puts glyph `id` into part `part` (a fresh part first if it had none), with no colour.
void CGraffitiMenu::SetGlyph(int part, int id) {
	if (this->parts[part].id < 0) {
		this->ResetPart(part);
	}
	this->parts[part].id = id;
	this->parts[part].colour = 0;
	this->parts[part].style = 0;
	this->parts[part].textureIndex = this->defaultTextureIndex;
}

// Address: 0x001237A0
// Status: matching
// Draws the edited layer turned by the pen, the glyph keyGlyph over the selected part, and the
// blinking cursor model (0x3E or 0x3F) at the selected part.
void CGraffitiMenu::DrawLayer() {
	UINT keys[3];
	keys[0] = 2;
	keys[1] = 0;
	keys[2] = 0;
	float matrix[16];
	g_lpActMan->GetAction((eACTID)0x1DE6);
	if (g_cursorBlinkFalling == 0) {
		g_cursorBlinkLevel -= 8;
		if (g_cursorBlinkLevel <= 0x60) {
			g_cursorBlinkFalling = 1;
		}
	} else {
		g_cursorBlinkLevel += 8;
		if (g_cursorBlinkLevel >= 0xFF) {
			g_cursorBlinkFalling = 0;
		}
	}
	g_cursorBlinkFrame = (g_cursorBlinkFrame + 1) & 0x3F;
	int sel = -1;
	this->selectionModel = -1;
	int model = 0x3E;
	if (this->mode == 3 && g_cursorBlinkFrame < 0x30) {
		switch (this->screen) {
		case 8:
			sel = this->keyboardPart;
			model = 0x3E;
			break;
		case 9:
		case 14:
			sel = this->selectedPart;
			model = 0x3F;
			if (sel < 0) {
				this->selectionModel = 0x5C;
			}
			break;
		case 10:
		case 11:
		case 12:
		case 15:
			sel = this->selectedPart;
			model = 0x3E;
			if (sel < 0) {
				this->selectionModel = g_allPartsModels[this->variant];
			}
			break;
		case 13:
			this->selectionModel = 0x5C;
		default:
			sel = 100;
			break;
		}
		if (!(g_activeControllerInput_MAYBE.lStickMagnitude <= 0.2f && sel >= 0 && sel < 100) && this->screen != 8) {
			sel = -1;
		}
	}
	PushMatrix();
	RotateZ((int)(this->pen.angleZ * 182.04445f));
	for (int i = 0; i < 15; i++) {
		if ((this->parts[i].id >= 0 || i == sel) && this->parts[i].id < 0x84) {
			PushMatrix();
			this->DrawPart(&this->parts[i], &this->pen);
			if (i == sel) {
				if (this->showKeyGlyph && this->keyGlyph != -1) {
					if (g_cursorBlinkFrame < 0x30) {
						PushMatrix();
						g_pMGameGLInterface->SetDepthBias(-0.5f);
						keys[1] = this->textures2[this->defaultTextureIndex];
						keys[2] = this->textures1[this->defaultTextureIndex];
						int glyph = this->GlyphModel();
						this->font1Progress2[glyph]->partTextures = keys;
						this->font1Progress2[glyph]->drawMode = 0;
						this->font1Progress2[glyph]->flags &= ~1;
						this->font1Progress2[glyph]->alphaOverride = 0.7f;
						this->font1Progress2[glyph]->Draw(0, 0);
						g_pMGameGLInterface->SetDepthBias(0.0f);
						PopMatrix();
					}
					this->showKeyGlyph = 0;
				}
				StoreMatrix(matrix);
			}
			g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
			PopMatrix();
		}
	}
	if (sel >= 0 && sel < 15) {
		LoadMatrix(matrix);
		g_pMGameGLInterface->SetProjection(g_sizeProjectionAngles[this->pen.size], 0.005f, 10000.0f);
		Scale(0.15f, 0.15f, 0.15f);
		g_pMGameGLInterface->SetDepthBias(-2.0f);
		this->models[model]->drawMode = 0;
		this->models[model]->flags &= ~1;
		this->models[model]->SetPartColour((g_cursorBlinkLevel | 0xFFFFFF00) << 16);
		this->models[model]->Draw(0, 0);
		g_pMGameGLInterface->SetDepthBias(0.0f);
		g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
	}
	PopMatrix();
}

// Address: 0x00123B50
// Status: matching
// Shows the keyboard (keys 0 to 0x45) with its plain textures and highlights the key under the
// cursor.
void CGraffitiMenu::DrawKeyboard() {
	this->keyboardShown[0] = 1;
	this->keyboardShown[0x45] = 1;
	for (int i = 1; i <= 0x44; i++) {
		this->keyboard[i]->partTextures = this->keyboardKeysA[i];
		this->keyboardShown[i] = 1;
	}
	int key = g_keyCodes[g_keyboardLayout[this->keyboardPage][this->keyboardRow][this->keyboardColumn]][0];
	if (key >= 1 && key <= 0x44) {
		this->keyboard[key]->partTextures = this->keyboardKeysB[key];
	}
}

// Address: 0x00123BE0
// Status: matching
// Gives the style `style` to the part keyboardPart if its glyph takes it, or else to the part
// before it.
void CGraffitiMenu::SetStyle(int style) {
	if (this->parts[this->keyboardPart].id >= 0 && GraffitiPartTakesStyle(this->parts[this->keyboardPart].id, style)) {
		this->parts[this->keyboardPart].style = style;
		return;
	}
	if (this->keyboardPart != 0 && GraffitiPartTakesStyle(this->parts[this->keyboardPart - 1].id, style)) {
		this->parts[this->keyboardPart - 1].style = style;
	}
}

// The code of the key under the keyboard cursor on the current page: a glyph below 800, or 800
// to 0x335 for the special keys (0x384 to 0x386 are gaps the cursor skips)
#define KEYBOARD_CODE() g_keyCodes[g_keyboardLayout[this->keyboardPage][this->keyboardRow][this->keyboardColumn]][this->keyboardPage + 1]

// Address: 0x00123C80
// Status: matching
// The keyboard of the tag name: the pad's left and right steps pick the part, the colour of the
// glyph keyGlyph steps with the other axis, the directions move the cursor (repeating after
// 25 frames held) and skip the gaps, the back buttons move to the end key, and a confirm button
// types the key into the part (or changes the page, clears, moves, styles). Returns 1 for the end
// key 0x324. colour and count are left uninitialized for a page other than 0 and 1, as in the
// original (the else path loads them from their stack home).
int CGraffitiMenu::InputKeyboard() {
	if (this->GetStickX() > 0) {
		if (++this->keyboardPart > 14) {
			this->keyboardPart = 0;
		}
		return 0;
	}
	if (this->GetStickX() < 0) {
		if (--this->keyboardPart < 0) {
			this->keyboardPart = 14;
		}
		return 0;
	}
	if (this->showKeyGlyph && this->keyGlyph != -1) {
		int colour;
		int count;
		if (this->keyboardPage == 0) {
			colour = this->firstKindColour;
			count = 6;
		}
		if (this->keyboardPage == 1) {
			colour = this->secondKindColour;
			count = 2;
		}
		if (this->keyboardPage != 2) {
			if (this->GetStickY() > 0) {
				colour++;
			}
			if (this->GetStickY() < 0) {
				colour--;
			}
			if (colour < 0) {
				colour = count - 1;
			}
			if (colour >= count) {
				colour = 0;
			}
			if (this->keyboardPage == 0) {
				this->firstKindColour = colour;
			} else {
				this->secondKindColour = colour;
			}
		}
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
		this->keyboardHoldUp++;
	} else {
		this->keyboardHoldUp = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
		this->keyboardHoldDown++;
	} else {
		this->keyboardHoldDown = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		this->keyboardHoldLeft++;
	} else {
		this->keyboardHoldLeft = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		this->keyboardHoldRight++;
	} else {
		this->keyboardHoldRight = 0;
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->keyboardHoldRight > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		this->keyboardColumn++;
		if (this->keyboardHoldRight > 25) {
			this->keyboardHoldRight = 20;
		}
		if (this->keyboardColumn > 17) {
			this->keyboardColumn = 0;
		}
		if (KEYBOARD_CODE() == 0x385) {
			this->keyboardColumn++;
		}
		while (KEYBOARD_CODE() == 0x386) {
			this->keyboardColumn++;
		}
	} else if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->keyboardHoldLeft > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		this->keyboardColumn--;
		if (this->keyboardHoldLeft > 25) {
			this->keyboardHoldLeft = 20;
		}
		if (this->keyboardColumn < 0) {
			this->keyboardColumn = 17;
		}
		if (KEYBOARD_CODE() == 0x384) {
			this->keyboardColumn--;
		}
		while (KEYBOARD_CODE() == 0x386) {
			this->keyboardColumn--;
		}
	} else if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) || this->keyboardHoldDown > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		this->keyboardRow++;
		if (this->keyboardHoldDown > 25) {
			this->keyboardHoldDown = 20;
		}
		if (this->keyboardRow > 3) {
			this->keyboardRow = 0;
		}
		if (KEYBOARD_CODE() == 0x385) {
			this->keyboardRow = 0;
		}
		while (KEYBOARD_CODE() == 0x386) {
			if (++this->keyboardRow > 3) {
				this->keyboardRow = 0;
			}
		}
	} else if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) || this->keyboardHoldUp > 25) {
		((CCharacterGrid *)this)->PlayMenuSound(3);
		this->keyboardRow--;
		if (this->keyboardHoldUp > 25) {
			this->keyboardHoldUp = 20;
		}
		if (this->keyboardRow < 0) {
			this->keyboardRow = 3;
		}
		if (KEYBOARD_CODE() == 0x385) {
			this->keyboardRow--;
		}
		while (KEYBOARD_CODE() == 0x386) {
			if (--this->keyboardRow < 0) {
				this->keyboardRow = 3;
			}
		}
	}
	if (KEYBOARD_CODE() == 0x384) {
		this->keyboardColumn++;
	}
	if (KEYBOARD_CODE() == 0x385) {
		if (--this->keyboardColumn < 0) {
			this->keyboardColumn = 17;
		}
	}
	if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
		int code = KEYBOARD_CODE();
		if (code >= 800) {
			code = -1;
		}
		this->keyGlyph = code;
		if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
			return 0;
		}
		((CCharacterGrid *)this)->PlayMenuSound(1);
		code = KEYBOARD_CODE();
		switch (code) {
		case -1:
		case 800:
			return 0;
		case 0x321:
			this->keyboardPage = 0;
			return 0;
		case 0x322:
			this->keyboardPage = 1;
			return 0;
		case 0x323:
			this->keyboardPage = 2;
			return 0;
		case 0x324:
			return 1;
		case 0x325:
			this->parts[this->keyboardPart].id = -1;
			return 0;
		case 0x328:
			if (++this->keyboardPart > 14) {
				this->keyboardPart = 0;
			}
			return 0;
		case 0x329:
			if (--this->keyboardPart < 0) {
				this->keyboardPart = 14;
			}
			return 0;
		case 0x32A:
			this->parts[this->keyboardPart].id = -1;
			break;
		case 0x334:
			this->SetStyle(1);
			return 0;
		case 0x335:
			if (this->parts[this->keyboardPart].id >= 0 && this->parts[this->keyboardPart].id >= 0x3D && this->parts[this->keyboardPart].id <= 0x41) {
				this->parts[this->keyboardPart].style = 2;
				return 0;
			}
			if (this->keyboardPart != 0 && this->parts[this->keyboardPart - 1].id >= 0x3D && this->parts[this->keyboardPart - 1].id <= 0x41) {
				this->parts[this->keyboardPart - 1].style = 2;
			}
			return 0;
		default:
			this->SetGlyph(this->keyboardPart, code);
			if (this->keyboardPage == 0) {
				this->parts[this->keyboardPart].colour = this->firstKindColour;
			}
			if (this->keyboardPage == 1) {
				this->parts[this->keyboardPart].colour = this->secondKindColour;
			}
			break;
		}
		if (this->keyboardPart < 14) {
			this->keyboardPart++;
		}
	} else {
		((CCharacterGrid *)this)->PlayMenuSound(2);
		this->keyboardColumn = 17;
		this->keyboardRow = 3;
	}
	return 0;
}

// Address: 0x00225DE8
float g_partPositions[5][15][2] = { { { -2.2f, 1.6f }, { -1.1f, 1.6f }, { 0.0f, 1.6f }, { 1.1f, 1.6f }, { 2.2f, 1.6f }, { -2.2f, 0.0f }, { -1.1f, 0.0f }, { 0.0f, 0.0f }, { 1.1f, 0.0f }, { 2.2f, 0.0f }, { -2.2f, -1.6f }, { -1.1f, -1.6f }, { 0.0f, -1.6f }, { 1.1f, -1.6f }, { 2.2f, -1.6f } }, { { -2.2f, 1.6f }, { -1.1f, 1.6f }, { 0.0f, 1.6f }, { 1.1f, 1.6f }, { 2.2f, 1.6f }, { -2.2f, 0.0f }, { -1.1f, 0.0f }, { 0.0f, 0.0f }, { 1.1f, 0.0f }, { 2.2f, 0.0f }, { -2.2f, -1.6f }, { -1.1f, -1.6f }, { 0.0f, -1.6f }, { 1.1f, -1.6f }, { 2.2f, -1.6f } }, { { -2.4f, 1.2f }, { -1.2f, 1.2f }, { 0.0f, 1.2f }, { 1.2f, 1.2f }, { 2.4f, 1.2f }, { -2.4f, 0.0f }, { -1.2f, 0.0f }, { 0.0f, 0.0f }, { 1.2f, 0.0f }, { 2.4f, 0.0f }, { -2.4f, -1.2f }, { -1.2f, -1.2f }, { 0.0f, -1.2f }, { 1.2f, -1.2f }, { 2.4f, -1.2f } }, { { -2.0f, 1.0f }, { -1.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 2.0f, 1.0f }, { -2.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 2.0f, 0.0f }, { -2.0f, -1.0f }, { -1.0f, -1.0f }, { 0.0f, -1.0f }, { 1.0f, -1.0f }, { 2.0f, -1.0f } }, { { -1.4f, 0.5f }, { -0.7f, 0.5f }, { 0.0f, 0.5f }, { 0.7f, 0.5f }, { 1.4f, 0.5f }, { -1.4f, 0.0f }, { -0.7f, 0.0f }, { 0.0f, 0.0f }, { 0.7f, 0.0f }, { 1.4f, 0.0f }, { -1.4f, -0.5f }, { -0.7f, -0.5f }, { 0.0f, -0.5f }, { 0.7f, -0.5f }, { 1.4f, -0.5f } } };

// Address: 0x00226040
float g_partScales[6] = { 0.7f, 0.7f, 0.6f, 0.5f, 0.3f, 0.0f };

// Address: 0x00226058
float g_glyphCells[209][2] = { { 0.0f, 0.0f }, { 0.05078125f, 0.0f }, { 0.1015625f, 0.0f }, { 0.15234375f, 0.0f }, { 0.203125f, 0.0f }, { 0.25390625f, 0.0f }, { 0.3046875f, 0.0f }, { 0.35546875f, 0.0f }, { 0.40625f, 0.0f }, { 0.45703125f, 0.0f }, { 0.5078125f, 0.0f }, { 0.55859375f, 0.0f }, { 0.609375f, 0.0f }, { 0.66015625f, 0.0f }, { 0.7109375f, 0.0f }, { 0.76171875f, 0.0f }, { 0.8125f, 0.0f }, { 0.86328125f, 0.0f }, { 0.9140625f, 0.0f }, { 0.0f, 0.05078125f }, { 0.05078125f, 0.05078125f }, { 0.1015625f, 0.05078125f }, { 0.15234375f, 0.05078125f }, { 0.203125f, 0.05078125f }, { 0.25390625f, 0.05078125f }, { 0.3046875f, 0.05078125f }, { 0.35546875f, 0.05078125f }, { 0.40625f, 0.05078125f }, { 0.45703125f, 0.05078125f }, { 0.5078125f, 0.05078125f }, { 0.55859375f, 0.05078125f }, { 0.609375f, 0.05078125f }, { 0.66015625f, 0.05078125f }, { 0.7109375f, 0.05078125f }, { 0.76171875f, 0.05078125f }, { 0.8125f, 0.05078125f }, { 0.86328125f, 0.05078125f }, { 0.9140625f, 0.05078125f }, { 0.0f, 0.1015625f }, { 0.05078125f, 0.1015625f }, { 0.1015625f, 0.1015625f }, { 0.15234375f, 0.1015625f }, { 0.203125f, 0.1015625f }, { 0.25390625f, 0.1015625f }, { 0.3046875f, 0.1015625f }, { 0.35546875f, 0.1015625f }, { 0.40625f, 0.1015625f }, { 0.45703125f, 0.1015625f }, { 0.5078125f, 0.1015625f }, { 0.55859375f, 0.1015625f }, { 0.609375f, 0.1015625f }, { 0.66015625f, 0.1015625f }, { 0.7109375f, 0.1015625f }, { 0.76171875f, 0.1015625f }, { 0.8125f, 0.1015625f }, { 0.86328125f, 0.1015625f }, { 0.9140625f, 0.1015625f }, { 0.0f, 0.15234375f }, { 0.05078125f, 0.15234375f }, { 0.1015625f, 0.15234375f }, { 0.15234375f, 0.15234375f }, { 0.203125f, 0.15234375f }, { 0.25390625f, 0.15234375f }, { 0.3046875f, 0.15234375f }, { 0.35546875f, 0.15234375f }, { 0.40625f, 0.15234375f }, { 0.45703125f, 0.15234375f }, { 0.5078125f, 0.15234375f }, { 0.55859375f, 0.15234375f }, { 0.609375f, 0.15234375f }, { 0.66015625f, 0.15234375f }, { 0.7109375f, 0.15234375f }, { 0.76171875f, 0.15234375f }, { 0.8125f, 0.15234375f }, { 0.86328125f, 0.15234375f }, { 0.9140625f, 0.15234375f }, { 0.0f, 0.203125f }, { 0.05078125f, 0.203125f }, { 0.1015625f, 0.203125f }, { 0.15234375f, 0.203125f }, { 0.203125f, 0.203125f }, { 0.25390625f, 0.203125f }, { 0.3046875f, 0.203125f }, { 0.35546875f, 0.203125f }, { 0.40625f, 0.203125f }, { 0.45703125f, 0.203125f }, { 0.5078125f, 0.203125f }, { 0.55859375f, 0.203125f }, { 0.609375f, 0.203125f }, { 0.66015625f, 0.203125f }, { 0.7109375f, 0.203125f }, { 0.76171875f, 0.203125f }, { 0.8125f, 0.203125f }, { 0.86328125f, 0.203125f }, { 0.9140625f, 0.203125f }, { 0.0f, 0.25390625f }, { 0.05078125f, 0.25390625f }, { 0.1015625f, 0.25390625f }, { 0.15234375f, 0.25390625f }, { 0.203125f, 0.25390625f }, { 0.25390625f, 0.25390625f }, { 0.3046875f, 0.25390625f }, { 0.35546875f, 0.25390625f }, { 0.40625f, 0.25390625f }, { 0.45703125f, 0.25390625f }, { 0.5078125f, 0.25390625f }, { 0.55859375f, 0.25390625f }, { 0.609375f, 0.25390625f }, { 0.66015625f, 0.25390625f }, { 0.7109375f, 0.25390625f }, { 0.76171875f, 0.25390625f }, { 0.8125f, 0.25390625f }, { 0.86328125f, 0.25390625f }, { 0.9140625f, 0.25390625f }, { 0.0f, 0.3046875f }, { 0.05078125f, 0.3046875f }, { 0.1015625f, 0.3046875f }, { 0.15234375f, 0.3046875f }, { 0.203125f, 0.3046875f }, { 0.25390625f, 0.3046875f }, { 0.3046875f, 0.3046875f }, { 0.35546875f, 0.3046875f }, { 0.40625f, 0.3046875f }, { 0.45703125f, 0.3046875f }, { 0.5078125f, 0.3046875f }, { 0.55859375f, 0.3046875f }, { 0.609375f, 0.3046875f }, { 0.66015625f, 0.3046875f }, { 0.7109375f, 0.3046875f }, { 0.76171875f, 0.3046875f }, { 0.8125f, 0.3046875f }, { 0.86328125f, 0.3046875f }, { 0.9140625f, 0.3046875f }, { 0.0f, 0.35546875f }, { 0.05078125f, 0.35546875f }, { 0.1015625f, 0.35546875f }, { 0.15234375f, 0.35546875f }, { 0.203125f, 0.35546875f }, { 0.25390625f, 0.35546875f }, { 0.3046875f, 0.35546875f }, { 0.35546875f, 0.35546875f }, { 0.40625f, 0.35546875f }, { 0.45703125f, 0.35546875f }, { 0.5078125f, 0.35546875f }, { 0.55859375f, 0.35546875f }, { 0.609375f, 0.35546875f }, { 0.66015625f, 0.35546875f }, { 0.7109375f, 0.35546875f }, { 0.76171875f, 0.35546875f }, { 0.8125f, 0.35546875f }, { 0.86328125f, 0.35546875f }, { 0.9140625f, 0.35546875f }, { 0.0f, 0.40625f }, { 0.05078125f, 0.40625f }, { 0.1015625f, 0.40625f }, { 0.15234375f, 0.40625f }, { 0.203125f, 0.40625f }, { 0.25390625f, 0.40625f }, { 0.3046875f, 0.40625f }, { 0.35546875f, 0.40625f }, { 0.40625f, 0.40625f }, { 0.45703125f, 0.40625f }, { 0.5078125f, 0.40625f }, { 0.55859375f, 0.40625f }, { 0.609375f, 0.40625f }, { 0.66015625f, 0.40625f }, { 0.7109375f, 0.40625f }, { 0.76171875f, 0.40625f }, { 0.8125f, 0.40625f }, { 0.86328125f, 0.40625f }, { 0.9140625f, 0.40625f }, { 0.0f, 0.45703125f }, { 0.05078125f, 0.45703125f }, { 0.1015625f, 0.45703125f }, { 0.15234375f, 0.45703125f }, { 0.203125f, 0.45703125f }, { 0.25390625f, 0.45703125f }, { 0.3046875f, 0.45703125f }, { 0.35546875f, 0.45703125f }, { 0.40625f, 0.45703125f }, { 0.45703125f, 0.45703125f }, { 0.5078125f, 0.45703125f }, { 0.55859375f, 0.45703125f }, { 0.609375f, 0.45703125f }, { 0.66015625f, 0.45703125f }, { 0.7109375f, 0.45703125f }, { 0.76171875f, 0.45703125f }, { 0.8125f, 0.45703125f }, { 0.86328125f, 0.45703125f }, { 0.9140625f, 0.45703125f }, { 0.0f, 0.5078125f }, { 0.05078125f, 0.5078125f }, { 0.1015625f, 0.5078125f }, { 0.15234375f, 0.5078125f }, { 0.203125f, 0.5078125f }, { 0.25390625f, 0.5078125f }, { 0.3046875f, 0.5078125f }, { 0.35546875f, 0.5078125f }, { 0.40625f, 0.5078125f }, { 0.45703125f, 0.5078125f }, { 0.5078125f, 0.5078125f }, { 0.55859375f, 0.5078125f }, { 0.609375f, 0.5078125f }, { 0.66015625f, 0.5078125f }, { 0.7109375f, 0.5078125f }, { 0.76171875f, 0.5078125f }, { 0.8125f, 0.5078125f }, { 0.86328125f, 0.5078125f }, { 0.9140625f, 0.5078125f } };

// Address: 0x002266E0
float g_glyphTextureMatrix[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };

// Address: 0x002266F8
DWORD g_sizeProjectionAngles[8] = { 0x38e, 0xe38, 0x18e3, 0x238e, 0x2e38, 0x38e3, 0x471c, 0x5c71 };

// Address: 0x00226718
float g_sizeDepths[8] = { 86.6f, 14.63f, 4.27f, 0.0f, -2.34f, -3.89f, -5.32f, -6.84f };

// Address: 0x00226738
int g_allPartsModels[5] = { 0x58, 0x58, 0x59, 0x5a, 0x5b };

// Address: 0x0022674C
UINT g_cursorBlinkLevel = 0xff;

// Address: 0x00226750
int g_keyboardLayout[3][4][18] = { { { 0x3d, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0x48, 0x48, 0x48, 0x48, 0x48, 0x40, 0x41 }, { 0x3e, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x48, 0x48, 0x48, 0x48, 0x48, 0x46, 0x42 }, { 0x3f, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x48, 0x48, 0x48, 0x48, 0x48, 0x46, 0x43 }, { 0x47, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x46, 0x44 } }, { { 0x3d, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x40, 0x41 }, { 0x3e, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x48, 0x48, 0x46, 0x42 }, { 0x3f, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x46, 0x43 }, { 0x47, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x46, 0x44 } }, { { 0x3d, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x40, 0x41 }, { 0x3e, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x46, 0x42 }, { 0x3f, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x46, 0x43 }, { 0x47, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x46, 0x44 } } };

// Address: 0x00226AB0
int g_keyCodes[73][4] = { { -1, -1, -1, -1 }, { 1, 1, 0x24, 0x5e }, { 2, 2, 0x25, 0x5f }, { 3, 3, 0x26, 0x60 }, { 4, 4, 0x27, 0x61 }, { 5, 5, 0x28, 0x62 }, { 6, 6, 0x38, 0x63 }, { 7, 7, 0x39, 0x64 }, { 8, 8, 0x3a, 0x65 }, { 9, 9, 0x3b, 0x66 }, { 0xa, 0, 0x3c, 0x67 }, { 0xb, -1, 0x4a, 0x68 }, { 0xc, -1, 0x4b, 0x69 }, { 0xd, -1, 0x4c, 0x6a }, { 0xe, -1, 0x4d, 0x6b }, { 0xf, -1, 0x4e, 0x6c }, { 0x10, 0xa, 0x29, 0x6d }, { 0x11, 0xb, 0x2a, 0x6e }, { 0x12, 0xc, 0x2b, 0x6f }, { 0x13, 0xd, 0x2c, 0x70 }, { 0x14, 0xe, 0x2d, 0x71 }, { 0x15, 0xf, 0x3d, 0x72 }, { 0x16, 0x10, 0x3e, 0x73 }, { 0x17, 0x11, 0x3f, 0x74 }, { 0x18, 0x12, 0x40, 0x75 }, { 0x19, 0x13, 0x41, 0x76 }, { 0x1a, -1, 0x4f, 0x77 }, { 0x1b, -1, 0x50, 0x78 }, { 0x1c, -1, 0x51, 0x79 }, { 0x1d, -1, -1, 0x7a }, { 0x1e, -1, -1, 0x7b }, { 0x1f, 0x14, 0x2e, 0x7c }, { 0x20, 0x15, 0x2f, 0x7d }, { 0x21, 0x16, 0x30, 0x7e }, { 0x22, 0x17, 0x31, 0x7f }, { 0x23, 0x18, 0x32, 0x80 }, { 0x24, 0x19, 0x42, 0x81 }, { 0x25, 0x1a, 0x43, 0x82 }, { 0x26, 0x1b, 0x44, 0x83 }, { 0x27, 0x1c, 0x45, -1 }, { 0x28, 0x1d, 0x46, -1 }, { 0x29, -1, 0x52, -1 }, { 0x2a, -1, 0x53, -1 }, { 0x2b, -1, 0x54, -1 }, { 0x2c, -1, 0x55, -1 }, { 0x2d, -1, 0x56, -1 }, { 0x2e, 0x1e, 0x33, -1 }, { 0x2f, 0x1f, 0x34, -1 }, { 0x30, 0x20, 0x35, -1 }, { 0x31, 0x21, 0x36, -1 }, { 0x32, 0x22, 0x37, -1 }, { 0x33, 0x23, 0x47, -1 }, { 0x34, -1, 0x48, -1 }, { 0x35, -1, 0x49, -1 }, { 0x36, -1, 0x334, -1 }, { 0x37, -1, 0x335, -1 }, { 0x38, -1, 0x57, -1 }, { 0x39, -1, 0x58, -1 }, { 0x3a, -1, 0x59, -1 }, { 0x3b, -1, 0x5a, -1 }, { 0x3c, -1, 0x5d, -1 }, { 0x40, 0x322, 0x322, 0x322 }, { 0x3d, 0x321, 0x321, 0x321 }, { 0x3e, 0x323, 0x323, 0x323 }, { 0x3f, 0x329, 0x329, 0x329 }, { 0x42, 0x328, 0x328, 0x328 }, { 0x44, 0x325, 0x325, 0x325 }, { 0x41, 0x32a, 0x32a, 0x32a }, { 0x43, 0x324, 0x324, 0x324 }, { -1, -1, -1, -1 }, { -1, 0x384, 0x384, 0x384 }, { -1, 0x385, 0x385, 0x385 }, { -1, 0x386, 0x386, 0x386 } };

// Address: 0x00258C88
GraffitiPart g_savedParts[15] = { 0 };

// Address: 0x00258F58
GraffitiPen g_savedPen = { 0 };

// Address: 0x00258F68
BYTE g_cursorBlinkFrame = 0;

// Address: 0x00258F6C
int g_cursorBlinkFalling = 0;

// Address: 0x00258F70
// Layout: stand-in (four bytes of the original's .bss that no code reads, between the two words of its neighbours)
int g_spareWordB_MAYBE = 0;
