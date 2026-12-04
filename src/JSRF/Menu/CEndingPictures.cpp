/* JSRF Decompilation: JSRF/Menu/CEndingPictures.cpp
CEndingPictures, 0x000720B0-0x000728C0.
*/

#include "CCharacterGridSearch.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

extern BOOL g_alphaBlendEnabled;

// Read the graphics interface's vtable again at every call.

// Address: 0x000720B0
// Status: matching
// The speed scrollSpeed is set to the same 0.8 in all three ranges of time:
// VC7 merges the three stores into one after
// the compares are laid out, which leaves the original's compares, the last
// one without a branch. The constants are on the left because the original
// loads them first (fld constant; fcomp member). The loop starts at element 0:
// VC7 substitutes the just-stored 0.8 in the first unrolled step only. The
// fade-in of fadeAlpha is an if/else (test ah,5; jp), not an ||.
void CEndingPictures::Exec0Default() {
	if (3088.0f <= this->time && 5111.0f > this->time) {
		this->scrollSpeed = 0.8f;
	} else if (5111.0f <= this->time) {
		this->scrollSpeed = 0.8f;
	} else {
		this->scrollSpeed = 0.8f;
	}
	if (this->state != 0) {
		this->frameTick++;
		if (this->frameTick >= 60) {
			this->frameTick = 0;
			this->secondTick++;
			if (this->secondTick >= 60) {
				this->secondTick = 0;
				this->minuteTick++;
			}
		}
		this->time += 0.8f;
	}
	switch (this->state) {
	case 0:
		this->time = 0.0f;
		this->frameTick = 0;
		this->secondTick = 0;
		this->minuteTick = 0;
		this->fadeAlpha = 0.0f;
		this->pictureY[0] = 960.0f;
		this->pictureY[1] = 1984.0f;
		this->pictureY[2] = 3008.0f;
		this->pictureY[3] = 4032.0f;
		this->pictureY[4] = 5056.0f;
		this->pictureY[5] = 6080.0f;
		this->pictureY[6] = 7104.0f;
		this->pictureY[7] = 8128.0f;
		this->pictureY[8] = 9152.0f;
		this->pictureY[9] = 10176.0f;
		this->pictureAlpha = 255.0f;
		this->state = 1;
		break;
	case 1:
		for (int i = 0; i < 10; i++) {
			if (this->pictureY[i] > -1100.0f) {
				this->pictureY[i] -= this->scrollSpeed;
			}
		}
		if (this->time >= 10728.0f) {
			this->state = 2;
		}
		break;
	case 2:
		if (this->fadeAlpha < 255.0f) {
			this->fadeAlpha += 2.0f;
			if (this->fadeAlpha >= 255.0f) {
				this->fadeAlpha = 255.0f;
			}
		} else {
			this->fadeAlpha = 255.0f;
		}
		if (this->time >= 11064.0f) {
			this->state = 3;
		}
		break;
	case 3:
		this->pictureAlpha -= 3.0f;
		if (this->pictureAlpha <= 0.0f) {
			this->pictureAlpha = 0.0f;
			this->state = 5;
		}
		break;
	case 4:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->state = 5;
		}
		break;
	}
}

// Address: 0x00072370
// Status: matching
// Quality: stand-in (the loop is a down-counter beside a walking pointer, cast to its own type)
void CEndingPictures::CreateQuads() {
	CQuadBatch ** out = g_endingPictureQuads;
	for (int n = 10; n != 0; n--) {
		g_drawFactory->createChild(1, 0, (CQuadBatch * *)out);
		out++;
	}
	g_drawFactory->createChild(1, 0, &g_endingFadeQuad);
}

// Address: 0x000723B0
// Status: matching
void CEndingPictures::ReleaseQuads() {
	for (UINT i = 0; i < 10; i++) {
		if (g_endingPictureQuads[i] != NULL) {
			g_endingPictureQuads[i]->Release();
			g_endingPictureQuads[i] = NULL;
		}
	}
	if (g_endingFadeQuad != NULL) {
		g_endingFadeQuad->Release();
		g_endingFadeQuad = NULL;
	}
}

// Address: 0x000723F0
// Status: matching
void CEndingPictures::DrawImageHalf(UINT index, float x, float y, D3DCOLOR colour) {
	if (g_endingPictureQuads[index]->BeginBatch() >= 0) {
		float u = 0.0f;
		if (index & 1) {
			u = 0.5f;
		}
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_ENDING, 0, 2, index >> 1));
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1, -1);
		}
		g_endingPictureVertices[index][0].x = x;
		g_endingPictureVertices[index][0].y = y;
		g_endingPictureVertices[index][0].colour = colour;
		g_endingPictureVertices[index][0].specular_MAYBE = 0;
		g_endingPictureVertices[index][0].u = u;
		g_endingPictureVertices[index][0].v = 0.0009765625f;
		g_endingPictureVertices[index][1].x = x + 512.0f;
		g_endingPictureVertices[index][1].y = y;
		g_endingPictureVertices[index][1].colour = colour;
		g_endingPictureVertices[index][1].specular_MAYBE = 0;
		g_endingPictureVertices[index][1].u = u + 0.5f;
		g_endingPictureVertices[index][1].v = 0.0009765625f;
		g_endingPictureVertices[index][2].x = x;
		g_endingPictureVertices[index][2].y = y + 1024.0f;
		g_endingPictureVertices[index][2].colour = colour;
		g_endingPictureVertices[index][2].specular_MAYBE = 0;
		g_endingPictureVertices[index][2].u = u;
		g_endingPictureVertices[index][2].v = 0.9990234375f;
		g_endingPictureVertices[index][3].x = x + 512.0f;
		g_endingPictureVertices[index][3].y = y + 1024.0f;
		g_endingPictureVertices[index][3].colour = colour;
		g_endingPictureVertices[index][3].specular_MAYBE = 0;
		g_endingPictureVertices[index][3].u = u + 0.5f;
		g_endingPictureVertices[index][3].v = 0.9990234375f;
		g_endingPictureQuads[index]->SetScale(2.0f, -0.1f);
		g_endingPictureQuads[index]->WriteQuad(g_endingPictureVertices[index], FALSE);
		g_endingPictureQuads[index]->EndBatch();
	}
	g_endingPictureQuads[index]->DrawQuads(1);
}

// Address: 0x000725B0
// Status: matching
void CEndingPictures::FillScreen(D3DCOLOR colour) {
	if (g_endingFadeQuad->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1, -1);
		}
		g_endingFadeVertices[0].x = -1.0f;
		g_endingFadeVertices[0].y = -1.0f;
		g_endingFadeVertices[0].specular_MAYBE = 0;
		g_endingFadeVertices[1].x = 641.0f;
		g_endingFadeVertices[1].y = 481.0f;
		g_endingFadeVertices[1].specular_MAYBE = 0;
		g_endingFadeVertices[0].colour = colour;
		g_endingFadeVertices[1].colour = colour;
		g_endingFadeQuad->SetScale(3.0f, -0.1f);
		g_endingFadeQuad->WriteQuad(g_endingFadeVertices, TRUE);
		g_endingFadeQuad->EndBatch();
	}
	g_endingFadeQuad->DrawQuads(1);
}

// Address: 0x000726A0
// Status: matching
CEndingPictures::CEndingPictures(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->state = 0;
	this->CreateQuads();
	g_lpProgress->Hide();
}

// Address: 0x00072710
// Status: matching
CEndingPictures::~CEndingPictures() {
	this->ReleaseQuads();
}

// Address: 0x00072760
// Status: matching
// Draws the fade over the pictures in the states 2-5 and the ten pictures
// that are on the screen (their y position pictureY[i] lies between -1100 and
// 490). The graphics interface's second slot 0xB0 returns a failure code.
void CEndingPictures::DrawListDefault(unsigned phase) {
	switch ((UINT)this->state) {
	case 1:
		break;
	case 2:
	case 3:
	case 4:
	case 5:
		this->FillScreen((UINT)(BYTE)(int)this->fadeAlpha << 24);
		break;
	default:
		return;
	}
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_pMGameGLInterface->return0() < 0) {
		return;
	}
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	for (UINT i = 0; i < 10; i++) {
		if (this->pictureY[i] > -1100.0f && this->pictureY[i] < 490.0f) {
			this->DrawImageHalf(i, 64.0f, this->pictureY[i], ((UINT)(BYTE)(int)this->pictureAlpha << 24) | 0xFFFFFF);
		}
	}
	g_pMGameGLInterface->ReturnZeroAlt();
}

// Address: 0x000728A0
// Status: matching
// CEndingPictures::`scalar_deleting_destructor', generated with the vtable: it waits for the
// destructor and comes out last.

// Address: 0x0020CE10
UINT g_playerPadGlobalIds[4] = { 0x1bc, 0x1bd, 0x1be, 0x1bf };

// Address: 0x0020CE20
// Layout: stand-in (two rectangles as eight words)
DWORD g_screenRects_MAYBE[8] = {
	0, 0, 0x280, 0x1e0, 0, 0, 0x280, 0x1e0
};

// Address: 0x002577D8
CQuadBatch * g_endingFadeQuad = 0;

// Address: 0x002577E0
MenuVertex g_endingPictureVertices[10][4] = { 0 };

// Address: 0x00257BA0
MenuVertex g_endingFadeVertices[2] = { 0 };

// Address: 0x00257BD0
CQuadBatch * g_endingPictureQuads[10] = { 0 };
