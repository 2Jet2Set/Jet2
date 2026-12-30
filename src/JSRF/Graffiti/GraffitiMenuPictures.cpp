/* The parts of CGraffitiMenu that create and draw its off-screen textures and quads, and the action CGraffitiTagBoard */

#include "GraffitiMenuPictures.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"

// Address: 0x00120420
// Makes the menu's two textures (key 0x400 each) and two quad buffers
void CGraffitiMenu::CreateTextures() {
	this->tagKey = g_textureSlots.CreateBlankTextureKey(0x400);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->tagKey), eSURFACETYPE_TEXTURE,
			(CSurface **)&this->tagSurface);
	this->tagSurface->Fill(0);
	this->pictureKey = g_textureSlots.CreateRenderTargetKey(0x400);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->pictureKey), eSURFACETYPE_TEXTURE,
			(CSurface **)&this->pictureSurface);
	this->pictureSurface->Fill(0xFF000000);
	if (g_drawFactory->CreateQuadBatch(1, 0, &g_unusedQuad) < 0) {
		g_unusedQuad = NULL;
		return;
	}
	if (g_drawFactory->CreateQuadBatch(1, 0, &g_tagQuad) < 0) {
		g_tagQuad = NULL;
	}
}

// Address: 0x00120510
void CGraffitiMenu::FreeTextures() {
	if (this->pictureKey != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->pictureKey);
		operator delete(this->pictureSurface);
		this->pictureKey = 0xFFFFFFFF;
	}
	if (this->tagKey != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->tagKey);
		operator delete(this->tagSurface);
		this->tagKey = 0xFFFFFFFF;
	}
	SAFE_RELEASE(g_unusedQuad);
	SAFE_RELEASE(g_tagQuad);
}

// Address: 0x001205A0
void CGraffitiMenu::CreatePreviewQuads() {
	for (int i = 0; i < 5; i++) {
		if (g_drawFactory->CreateQuadBatch(1, 0, &g_previewQuads[i]) < 0) {
			g_previewQuads[i] = NULL;
		}
	}
}

// Address: 0x001205D0
void CGraffitiMenu::ReleasePreviewQuads() {
	for (int i = 0; i < 5; i++) {
		SAFE_RELEASE(g_previewQuads[i]);
	}
}

// Address: 0x00120600
// Copies brushSurface's pixels for this size's picture into a new buffer
void CGraffitiMenu::SaveCanvas(int index) {
	g_savedPixels = new DWORD[0x40000];
	DWORD * pixels;
	this->canvasSurface->Lock((void **)&pixels, 0, 0);
	DWORD * src = pixels;
	for (UINT i = 0; i < g_picturePixelCounts[index]; i++) {
		g_savedPixels[i] = src[i];
	}
	this->canvasSurface->Unlock();
}

// Address: 0x00120670
// Draws this size's picture into its render target (grey background, the row of five quads) and keeps two copies of
// tagSurface: every step-th pixel (at most 0x1000) and every pixel (at most 0x40000)
void CGraffitiMenu::CapturePicture(int index) {
	WORD * pixels;
	SET_ALPHA_BLEND(TRUE);
	SET_LIGHTING(TRUE);
	if (g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(this->renderKey)) >= 0) {
		D3DRECT rect;
		rect.x1 = 0;
		rect.y1 = 0;
		rect.x2 = g_renderSizes[index].w;
		rect.y2 = g_renderSizes[index].h;
		g_pMGameGLInterface->setViewport(&rect);
		g_pMGameGLInterface->setClearColour(0xC0C0C0);
		g_pMGameGLInterface->clear(0xFFFFFFFF);
		rect.x2 = g_renderSizes[index].w - 1;
		rect.y2 = g_renderSizes[index].h - 1;
		rect.x1 = 1;
		rect.y1 = 1;
		g_pMGameGLInterface->setViewport(&rect);
		if (g_pMGameGLInterface->BeginScene() >= 0) {
			SET_TEXTURE_OP(0, eTEXTUREOP_MODULATE);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			g_pMGameGLInterface->SetAddressMode(0, eADDRESSMODE_CLAMP);
			this->DrawEditorPicture();
			SET_TEXTURE(0, -1);
			g_pMGameGLInterface->SetAddressMode(0, eADDRESSMODE_WRAP);
			this->DrawLayer();
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
			g_pMGameGLInterface->setViewport(NULL);
			g_pMGameGLInterface->EndScene();
		}
		g_savedThumbnail = new WORD[0x1000];
		g_savedPicture = new WORD[0x40000];
		this->renderSurface->Lock((void **)&pixels, 0, 0);
		WORD * src = pixels;
		UINT n = 0;
		for (UINT y = 0; y < g_pictureSampling[index].rows; y += g_pictureSampling[index].step) {
			for (UINT x = 0; x < g_pictureSampling[index].cols; x += g_pictureSampling[index].step) {
				if (n >= 0x1000) {
					break;
				}
				g_savedThumbnail[n] = src[g_pictureSampling[index].pitch * y + x];
				n++;
			}
		}
		n = 0;
		for (UINT y = 0; y < g_pictureSampling[index].rows; y++) {
			for (UINT x = 0; x < g_pictureSampling[index].cols; x++) {
				if (n >= 0x40000) {
					break;
				}
				g_savedPicture[n] = src[g_pictureSampling[index].pitch * y + x];
				n++;
			}
		}
		this->renderSurface->Unlock();
	}
}

// Address: 0x00120960
// Copies the saved pixels back into brushSurface and frees the three buffers
void CGraffitiMenu::RestoreCanvas(int index) {
	DWORD * pixels;
	this->canvasSurface->Lock((void **)&pixels, 0, 0);
	DWORD * dst = pixels;
	for (UINT i = 0; i < g_picturePixelCounts[index]; i++) {
		dst[i] = g_savedPixels[i];
	}
	this->canvasSurface->Unlock();
	delete[] g_savedPixels;
	delete[] g_savedThumbnail;
	delete[] g_savedPicture;
}

// Address: 0x001209E0
// Draws this size's list entries, rotated by its record
void CGraffitiMenu::DrawSavedLayer(int index) {
	PushIdentityMatrix();
	RotateZ((int)((float)this->layerViews[index].angleZ * 182.04444885253906f));
	GraffitiPart * entry = this->layers[index];
	for (int i = 15; i != 0; i--) {
		if (entry->id >= 0) {
			PushMatrix();
			this->DrawPart(entry, &this->layerViews[index]);
			g_pMGameGLInterface->SetProjection(0x18E3, 1.0f, 20000.0f);
			PopMatrix();
		}
		entry++;
	}
	PopMatrix();
}

// Address: 0x00120A80
// Draws this size's row quad in the given colour with texture renderKey
void CGraffitiMenu::DrawPreviewQuad(int index, D3DCOLOR colour) {
	float u = g_picturePositions[index].x;
	CQuadBatch * quads = g_previewQuads[index];
	float v = g_picturePositions[index].y;
	if (quads->BeginBatch() >= 0) {
		SET_TEXTURE(0, g_textureSlots.getTexIndex(this->pictureKey));
		g_previewVertices[0].x = g_previewPlaces[index].x;
		g_previewVertices[0].y = g_previewPlaces[index].y;
		g_previewVertices[0].colour = colour;
		g_previewVertices[0].specular = 0;
		g_previewVertices[0].u = u;
		g_previewVertices[0].v = v;
		float width = (float)g_tagPictureSizes[index].w * g_previewPlaces[index].scale;
		g_previewVertices[1].x = width + g_previewPlaces[index].x;
		float top = g_previewPlaces[index].y;
		g_previewVertices[1].y = top;
		g_previewVertices[1].colour = colour;
		g_previewVertices[1].specular = 0;
		g_previewVertices[1].u = (float)g_tagPictureSizes[index].w + u;
		g_previewVertices[1].v = v;
		g_previewVertices[2].x = g_previewPlaces[index].x;
		g_previewVertices[2].y = (float)(g_previewPlaces[index].scale * (float)g_tagPictureSizes[index].h) + g_previewPlaces[index].y;
		g_previewVertices[2].colour = colour;
		g_previewVertices[2].specular = 0;
		g_previewVertices[2].u = u;
		g_previewVertices[2].v = v + (float)g_tagPictureSizes[index].h;
		g_previewVertices[3].x = g_previewPlaces[index].x + ((float)g_tagPictureSizes[index].w * g_previewPlaces[index].scale);
		float height = (float)g_tagPictureSizes[index].h * g_previewPlaces[index].scale;
		g_previewVertices[3].y = height + g_previewPlaces[index].y;
		g_previewVertices[3].colour = colour;
		g_previewVertices[3].specular = 0;
		g_previewVertices[3].u = (float)g_tagPictureSizes[index].w + u;
		g_previewVertices[3].v = (float)g_tagPictureSizes[index].h + v;
		g_previewQuads[index]->WriteQuad(g_previewVertices, eQUADSOURCE_FOURCORNERS);
		g_previewQuads[index]->EndBatch();
		g_previewQuads[index]->SetDepth(2.0f, -0.1f);
		g_previewQuads[index]->DrawQuads(1);
	}
}

// Address: 0x00120C70
// Copies the file's picture into canvasSurface at this size's position. The pixels start 0x12 bytes in, rows are
// bottom-up.
void CGraffitiMenu::CopyFilePicture(int index) {
	DWORD ** file = (DWORD **)FileGet(eFILETYPE_MARKTEX, 0, 0, 0);
	if (file != NULL) {
		DWORD * pixels;
		this->tagSurface->Lock((void **)&pixels, 0, 0);
		DWORD * dst = pixels;
		int last = g_filePictureSizes[index].w - 1;
		DWORD * src = (DWORD *)((BYTE *)*file + 0x12);
		int row = g_filePictureSizes[index].h - 1;
		int k = 0;
		for (; row >= 0; k++, row--) {
			for (int x = 0; x <= last; x++) {
				float fy = ((float)k + g_picturePositions[index].y) * 1024.0f;
				float fx = (float)x + g_picturePositions[index].x;
				dst[(int)(fy + fx)] = src[g_filePictureSizes[index].w * row + x];
			}
		}
		this->tagSurface->Unlock();
		FileFree(eFILETYPE_MARKTEX, 0);
	}
}

// Address: 0x00120EA0
// Copies canvasSurface's first 0x80000 pixels to the next 0x80000. The parameter is unused.
void CGraffitiMenu::BackUpTagPixels(int backupIndex) {
	DWORD * pixels;
	this->tagSurface->Lock((void **)&pixels, 0, 0);
	DWORD * p = pixels;
	UINT i = 0;
	UINT j = 0x80000;
	while (i < 0x80000) {
		p[j] = p[i];
		i++;
		j++;
	}
	this->tagSurface->Unlock();
}

// Address: 0x00120EF0
// Reverse of BackUpTagPixels, parameter unused
void CGraffitiMenu::RestoreTagPixels(int backupIndex) {
	DWORD * pixels;
	this->tagSurface->Lock((void **)&pixels, 0, 0);
	DWORD * p = pixels;
	UINT i = 0;
	UINT j = 0x80000;
	while (i < 0x80000) {
		p[i] = p[j];
		i++;
		j++;
	}
	this->tagSurface->Unlock();
}

// Address: 0x00120F40
// Draws this size's text quad in white with texture keyA. The other parameters are unused.
void CGraffitiMenu::DrawTagQuad(int index, int customIndex, int unused) {
	if (g_tagQuad->BeginBatch() >= 0) {
		SET_TEXTURE(0, g_textureSlots.getTexIndex(this->tagKey));
		float x = g_picturePositions[index].x;
		float y = g_picturePositions[index].y;
		g_tagQuadVertices[0].x = x;
		g_tagQuadVertices[0].y = y;
		g_tagQuadVertices[0].colour = 0xFFFFFFFF;
		g_tagQuadVertices[0].specular = 0;
		g_tagQuadVertices[0].u = x;
		g_tagQuadVertices[0].v = y;
		g_tagQuadVertices[1].x = x + g_tagQuadWidths[index];
		g_tagQuadVertices[1].y = y;
		g_tagQuadVertices[1].colour = 0xFFFFFFFF;
		g_tagQuadVertices[1].specular = 0;
		g_tagQuadVertices[1].u = x + g_tagQuadTexWidths[index];
		g_tagQuadVertices[1].v = y;
		g_tagQuadVertices[2].x = x;
		g_tagQuadVertices[2].y = y + g_tagQuadHeights[index];
		g_tagQuadVertices[2].colour = 0xFFFFFFFF;
		g_tagQuadVertices[2].specular = 0;
		g_tagQuadVertices[2].u = x;
		g_tagQuadVertices[2].v = y + g_tagQuadTexHeights[index];
		g_tagQuadVertices[3].x = x + g_tagQuadWidths[index];
		g_tagQuadVertices[3].y = y + g_tagQuadHeights[index];
		g_tagQuadVertices[3].colour = 0xFFFFFFFF;
		g_tagQuadVertices[3].specular = 0;
		g_tagQuadVertices[3].u = x + g_tagQuadTexWidths[index];
		g_tagQuadVertices[3].v = y + g_tagQuadTexHeights[index];
		g_tagQuad->SetDepth(this->sceneDepth + 14900.0f, -0.1f);
		g_tagQuad->WriteQuad(g_tagQuadVertices, eQUADSOURCE_FOURCORNERS);
		g_tagQuad->EndBatch();
	}
	g_tagQuad->DrawQuads(1);
}

// Address: 0x00121100
void CGraffitiMenu::DrawPlainTagQuad(int index) {
	if (g_tagQuad->BeginBatch() >= 0) {
		SET_TEXTURE(0, g_textureSlots.getTexIndex(this->tagKey));
		float x = g_picturePositions[index].x;
		float y = g_picturePositions[index].y;
		g_tagQuadVertices[0].x = x;
		g_tagQuadVertices[0].y = y;
		g_tagQuadVertices[0].colour = 0xFFFFFFFF;
		g_tagQuadVertices[0].specular = 0;
		g_tagQuadVertices[0].u = x;
		g_tagQuadVertices[0].v = y;
		g_tagQuadVertices[1].x = x + g_tagQuadWidths[index];
		g_tagQuadVertices[1].y = y;
		g_tagQuadVertices[1].colour = 0xFFFFFFFF;
		g_tagQuadVertices[1].specular = 0;
		g_tagQuadVertices[1].u = x + g_tagQuadTexWidths[index];
		g_tagQuadVertices[1].v = y;
		g_tagQuadVertices[2].x = x;
		g_tagQuadVertices[2].y = y + g_tagQuadHeights[index];
		g_tagQuadVertices[2].colour = 0xFFFFFFFF;
		g_tagQuadVertices[2].specular = 0;
		g_tagQuadVertices[2].u = x;
		g_tagQuadVertices[2].v = y + g_tagQuadTexHeights[index];
		g_tagQuadVertices[3].x = x + g_tagQuadWidths[index];
		g_tagQuadVertices[3].y = y + g_tagQuadHeights[index];
		g_tagQuadVertices[3].colour = 0xFFFFFFFF;
		g_tagQuadVertices[3].specular = 0;
		g_tagQuadVertices[3].u = x + g_tagQuadTexWidths[index];
		g_tagQuadVertices[3].v = y + g_tagQuadTexHeights[index];
		g_tagQuad->SetDepth(this->sceneDepth + 14900.0f, -0.1f);
		g_tagQuad->WriteQuad(g_tagQuadVertices, eQUADSOURCE_FOURCORNERS);
		g_tagQuad->EndBatch();
	}
	g_tagQuad->DrawQuads(1);
}

// Address: 0x001212C0
// Draws this size's picture into render target renderKey: the text quad, the row and the list entries, on a transparent
// background
void CGraffitiMenu::RenderPicture(int index) {
	SET_ALPHA_BLEND(TRUE);
	SET_LIGHTING(TRUE);
	float u = g_picturePositions[index].x;
	float v = g_picturePositions[index].y;
	if (g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(this->pictureKey)) >= 0) {
		D3DRECT rect;
		rect.x1 = (int)u;
		rect.y1 = (int)v;
		rect.x2 = (int)((float)g_tagPictureSizes[index].w + u);
		rect.y2 = (int)((float)g_tagPictureSizes[index].h + v);
		g_pMGameGLInterface->setViewport(&rect);
		if (g_pMGameGLInterface->BeginScene() >= 0) {
			g_pMGameGLInterface->setClearColour(0);
			g_pMGameGLInterface->clear(0xFFFFFFFF);
			SET_TEXTURE_OP(0, eTEXTUREOP_MODULATE);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			this->DrawPictureBackground(index);
			// Draw the picture over its backing whatever their depths, which differ by a few millionths and can come
			// out in either order. Otherwise the confirmation prompt can show only the backing.
			g_pMGameGLInterface->SetDepthFunc(0x207);
			if (this->tags[0].selected[index] >= 500) {
				this->DrawTagQuad(index, this->tags[0].selected[index] - 500, 0);
			} else {
				this->DrawPlainTagQuad(index);
			}
			g_pMGameGLInterface->SetDepthFunc(0x203);
			this->DrawSavedLayer(index);
			g_pMGameGLInterface->setViewport(NULL);
			g_pMGameGLInterface->EndScene();
		}
		g_pMGameGLInterface->setRenderTargetFromArray(-1);
	}
}

// Address: 0x00121480
// RenderPicture without the clear colour and with lighting off
void CGraffitiMenu::RenderPictureUnlit(int index) {
	SET_ALPHA_BLEND(TRUE);
	SET_LIGHTING(FALSE);
	float u = g_picturePositions[index].x;
	float v = g_picturePositions[index].y;
	if (g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(this->pictureKey)) >= 0) {
		D3DRECT rect;
		rect.x1 = (int)u;
		rect.y1 = (int)v;
		rect.x2 = (int)((float)g_tagPictureSizes[index].w + u);
		rect.y2 = (int)((float)g_tagPictureSizes[index].h + v);
		g_pMGameGLInterface->setViewport(&rect);
		if (g_pMGameGLInterface->BeginScene() >= 0) {
			g_pMGameGLInterface->clear(0xFFFFFFFF);
			SET_TEXTURE_OP(0, eTEXTUREOP_MODULATE);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			this->DrawPictureBackground(index);
			// see RenderPicture
			g_pMGameGLInterface->SetDepthFunc(0x207);
			if (this->tags[0].selected[index] >= 500) {
				this->DrawTagQuad(index, this->tags[0].selected[index] - 500, 0);
			} else {
				this->DrawPlainTagQuad(index);
			}
			g_pMGameGLInterface->SetDepthFunc(0x203);
			this->DrawSavedLayer(index);
			g_pMGameGLInterface->setViewport(NULL);
			g_pMGameGLInterface->EndScene();
		}
		g_pMGameGLInterface->setRenderTargetFromArray(-1);
	}
}

// Address: 0x00121640
// Draws the row quad in white, faded by the menu's alpha when it is below 1
void CGraffitiMenu::DrawPreviewQuadWithMenuAlpha(int index) {
	D3DCOLOR colour;
	if (this->alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(this->alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	this->DrawPreviewQuad(index, colour);
}

// Address: 0x001216A0
void CGraffitiMenu::DrawPreviewQuadWithAlpha(int index, float alpha) {
	D3DCOLOR colour;
	if (alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	this->DrawPreviewQuad(index, colour);
}

// Address: 0x001216F0
CGraffitiTagBoard::CGraffitiTagBoard(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_AFTERSORTED2);
	this->state = STATE_START;
	menu->CreateTextures();
	menu->CreatePictureBackgroundQuads();
	menu->CreatePreviewQuads();
	g_lpActMan->SetGlobal(eGLOBAL_TAGSCANDONE, 1);
	for (int i = 0; i < 4; i++) {
		this->tags[i].selected[eTAGTYPE_SS] = menu->tags[i].selected[eTAGTYPE_SS];
		this->tags[i].selected[eTAGTYPE_S] = menu->tags[i].selected[eTAGTYPE_S];
		this->tags[i].selected[eTAGTYPE_M] = menu->tags[i].selected[eTAGTYPE_M];
		this->tags[i].selected[eTAGTYPE_L] = menu->tags[i].selected[eTAGTYPE_L];
		this->tags[i].selected[eTAGTYPE_XL] = menu->tags[i].selected[eTAGTYPE_XL];
	}
}

// Address: 0x001217D0
CGraffitiTagBoard::~CGraffitiTagBoard() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	menu->FreeTextures();
	menu->ReleasePictureBackgroundQuads();
	menu->ReleasePreviewQuads();
	for (int i = 0; i < 4; i++) {
		menu->tags[i].selected[eTAGTYPE_SS] = this->tags[i].selected[eTAGTYPE_SS];
		menu->tags[i].selected[eTAGTYPE_S] = this->tags[i].selected[eTAGTYPE_S];
		menu->tags[i].selected[eTAGTYPE_M] = this->tags[i].selected[eTAGTYPE_M];
		menu->tags[i].selected[eTAGTYPE_L] = this->tags[i].selected[eTAGTYPE_L];
		menu->tags[i].selected[eTAGTYPE_XL] = this->tags[i].selected[eTAGTYPE_XL];
	}
}

// Address: 0x00121880
// Draws the state's hint (the language's first or second string) at the bottom left, faded by the menu's alpha.
// Unused.
void CGraffitiTagBoard::DrawStateHint() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (this->state == STATE_START) {
		return;
	}
	D3DCOLOR colour;
	if (menu->alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(menu->alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	switch (this->state) {
	case STATE_WAIT_FOR_SCAN:
	case STATE_FADE_IN_TEXTS:
	case STATE_PICK_CELL:
	case STATE_LOAD_TAG:
	case STATE_LEAVE:
	case STATE_SCAN:
	case STATE_NOT_READ:
		drawTextNow(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_tagBoardHints[g_Language.Get()][0]);
		break;
	case STATE_ASK:
		drawTextNow(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_tagBoardHints[g_Language.Get()][1]);
		break;
	}
}

// Address: 0x00121960
// CGraffitiTagBoard::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00225B18
D3DRECT g_graffitiViewport = { 0, 0, 0x280, 0x1e0 };

// Address: 0x00225B28
D3DRECT g_graffitiViewport2 = { 0, 0, 0x280, 0x1e0 };

// Address: 0x00225B38
// Texture widths of the five sizes. Unused, like the three other copies below.
UINT g_textureWidths1[5] = { 0x80, 0x80, 0x200, 0x200, 0x400 };

// Address: 0x00225B4C
GraffitiSize g_tagPictureSizes[5] = {
	{ 0x80, 0x80 },
	{ 0x80, 0x80 },
	{ 0x180, 0x100 },
	{ 0x200, 0x100 },
	{ 0x400, 0x100 }
};

// Address: 0x00225B74
GraffitiPos g_picturePositions[5] = {
	{ 896.0f, 0.0f },
	{ 896.0f, 128.0f },
	{ 512.0f, 0.0f },
	{ 0.0f, 0.0f },
	{ 0.0f, 256.0f }
};

// Address: 0x00225B9C
UINT g_textureWidths2[5] = { 0x80, 0x80, 0x200, 0x200, 0x400 };

// Address: 0x00225BB0
UINT g_textureWidths3[5] = { 0x80, 0x80, 0x200, 0x200, 0x400 };

// Address: 0x00225BC4
UINT g_picturePixelCounts[5] = {
	0x4000, 0x4000, 0x20000, 0x20000, 0x40000
};

// Address: 0x00225BD8
GraffitiPixels g_pictureSampling[5] = {
	{ 0x80, 0x80, 0x80, 4 },
	{ 0x80, 0x80, 0x80, 4 },
	{ 0x200, 0x180, 0x100, 8 },
	{ 0x200, 0x200, 0x100, 8 },
	{ 0x400, 0x400, 0x100, 8 }
};

// Address: 0x00225C28
GraffitiSize g_renderSizes[10] = {
	{ 0x80, 0x80 },
	{ 0x80, 0x80 },
	{ 0x180, 0x100 },
	{ 0x200, 0x100 },
	{ 0x400, 0x100 },
	{ 0x20, 0x20 },
	{ 0x20, 0x20 },
	{ 0x30, 0x20 },
	{ 0x40, 0x20 },
	{ 0x80, 0x20 }
};

// Address: 0x00225C78
int g_unusedIndex1 = -1;

// Address: 0x00225C7C
GraffitiPlace g_previewPlaces[5] = {
	{ 256.0f, 40.0f, 1.0f },
	{ 256.0f, 40.0f, 1.0f },
	{ 224.0f, 40.0f, 0.5f },
	{ 192.0f, 40.0f, 0.5f },
	{ 64.0f, 40.0f, 0.5f }
};

// Address: 0x00225CB8
float g_tagQuadWidths[5] = { 128.0f, 128.0f, 384.0f, 512.0f, 1024.0f };

// Address: 0x00225CCC
float g_tagQuadHeights[5] = { 128.0f, 128.0f, 256.0f, 256.0f, 256.0f };

// Address: 0x00225CE0
float g_tagQuadTexWidths[5] = { 128.0f, 128.0f, 384.0f, 512.0f, 1024.0f };

// Address: 0x00225CF4
float g_tagQuadTexHeights[5] = { 128.0f, 128.0f, 256.0f, 256.0f, 256.0f };

// Address: 0x00225D08
// Unused copies of the text quads' widths and heights
float g_tagQuadWidths2[5] = { 128.0f, 128.0f, 384.0f, 512.0f, 1024.0f };

// Address: 0x00225D1C
float g_tagQuadHeights2[5] = { 128.0f, 128.0f, 256.0f, 256.0f, 256.0f };

// Address: 0x00225D30
float g_tagQuadWidths3[5] = { 128.0f, 128.0f, 384.0f, 512.0f, 1024.0f };

// Address: 0x00225D44
float g_tagQuadHeights3[5] = { 128.0f, 128.0f, 256.0f, 256.0f, 256.0f };

// Address: 0x00225D58
// Unused: the five pictures' rectangles in the texture (left, top, right, bottom)
float g_pictureRects[5][4] = {
	{ 896.0f, 0.0f, 1024.0f, 128.0f },
	{ 896.0f, 128.0f, 1024.0f, 256.0f },
	{ 512.0f, 0.0f, 896.0f, 256.0f },
	{ 0.0f, 0.0f, 512.0f, 256.0f },
	{ 0.0f, 256.0f, 1024.0f, 256.0f }
};

// Address: 0x00225DA8
GraffitiSize g_filePictureSizes[5] = {
	{ 0x80, 0x80 },
	{ 0x80, 0x80 },
	{ 0x180, 0x100 },
	{ 0x200, 0x100 },
	{ 0x400, 0x100 }
};

// Address: 0x00225DD0
UINT g_textureWidths4[5] = { 0x80, 0x80, 0x200, 0x200, 0x400 };

// Address: 0x00225DE4
int g_unusedIndex2 = -1;

// Address: 0x00258B00
GraffitiVertex g_previewVertices[8] = { 0 };

// Address: 0x00258BC0
CQuadBatch * g_previewQuads[5] = { 0 };

// Address: 0x00258BD4
// Nothing reads these 13 words; they may be several variables.
DWORD g_unusedQuadWords[13] = { 0 };

// Address: 0x00258C08
GraffitiVertex g_tagQuadVertices[4] = { 0 };

// Address: 0x00258C68
CQuadBatch * g_unusedQuad = 0;

// Address: 0x00258C6C
CQuadBatch * g_tagQuad = 0;

// Address: 0x00258C70
DWORD * g_savedPixels = 0;

// Address: 0x00258C74
WORD * g_savedThumbnail = 0;

// Address: 0x00258C78
WORD * g_savedPicture = 0;

// Address: 0x00258C7C
// Unused
DWORD g_unusedWords[3] = { 0 };
