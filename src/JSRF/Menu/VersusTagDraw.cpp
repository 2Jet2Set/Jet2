/* JSRF Decompilation: JSRF/Menu/VersusTagDraw.cpp
Object 0x00136300-0x0013738F: the end of the action CVersusTagSelect (VersusTagSelectStart.hpp): the save data
of the picked tags, the mounting of the memory units, the quads and surfaces of the tag pages and
their drawing.
*/

#include "CVersusTagCamera.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00136300
// Status: matching
// Clears the table of the 0x118 hard disk slots (loaded and kind) and reads each of them back from the hard
// disk (U:); only called with 8, the number of the hard disk.
int CVersusTagSelect::ReadHardDiskTags(int unit) {
	if (unit != 8) {
		return 0;
	}
	for (int i = 0; i < 0x118; i++) {
		this->loaded[i] = 0;
		this->kind[i] = 0;
		this->ReadTagHeader('U', 8, i);
	}
	return 1;
}

// Address: 0x00136350
// Status: matching
// Quality: stand-in (the header's first byte and the pixels are read through casts; the surface is held as a pointer to its table slot and the locked pointer copied to a second local, for the registers)
// Reads the tag in `slot` from the unit `index` and copies its pixels (16 bits, the width and height of the
// size of the tag) into the surface `surface` of the slot and size, locked for the copy. Returns 1 when read.
// The locked pointer is copied to a local that is not address-taken, so that the loops keep it in a register.
int CVersusTagSelect::CopyTagToSurface(int surface, int index, int slot) {
	if (this->ReadTag(index, slot) == 1) {
		UINT kind = *(BYTE *)g_vsTagHeader;
		CSurfaceBase ** entry = &g_tagSurfaces[surface * 5 + kind];
		WORD * locked;
		(*entry)->Lock((void **)&locked, 0, 0);
		WORD * pixels = locked;
		int n = 0;
		for (UINT row = 0; row < g_tagDimensions[kind].rows; row++) {
			for (UINT col = 0; col < g_tagDimensions[kind].cols; col++) {
				pixels[g_tagSurfaceWidths[kind] * row + col] = ((WORD *)g_tagPixels)[n++];
			}
		}
		(*entry)->Unlock();
		return 1;
	}
	return 0;
}

// Address: 0x00136410
// Status: matching
// Quality: stand-in (the second loop walks a pointer into the selected numbers and reaches the custom ones at index -6, with a byte-step counter as its end test)
// Puts the tags that the players have picked into the save data: first moves the tags of the first player
// that has a controller (global 0x1C0 + index) to the first place when the global 0x1B5 is 1, then sets for
// each player and size the selected tag, a custom one or the default one of the size (28 per size from the
// number picked). The buffer of 0x80000 bytes that it allocates is not used. The swap keeps its loop (no
// unrolling) with the temporaries as one PlayerTags, which also keeps the counter unscaled.
int CVersusTagSelect::SavePicks() {
	g_pickBuffer_MAYBE = operator new(0x80000);
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1B5) == 1) {
		for (UINT player = 0; player < 4; player++) {
			if (g_lpActMan->GetGlobal((eGLOBAL)(player + 0x1C0)) != 0) {
				if (player != 0) {
					PlayerTags temp;
					UINT size = 0;
					do {
						temp.custom[size] = this->tags[player].custom[size];
						temp.selected[size] = this->tags[player].selected[size];
						this->tags[player].custom[size] = this->tags[0].custom[size];
						this->tags[player].selected[size] = this->tags[0].selected[size];
						this->tags[0].custom[size] = temp.custom[size];
						this->tags[0].selected[size] = temp.selected[size];
						size++;
					} while (size < 5);
				}
				break;
			}
		}
	}
	DWORD player = 0;
	int * row = this->tags[0].selected;
	do {
		eTAGTYPE type = eTAGTYPE_SS;
		UINT offset = 0;
		int * selected = row;
		do {
			if (selected[-6] >= 0) {
				g_SaveData.SetSelectedTag(player, type, *selected, 1);
				g_SaveData.SetCustomTagSelected(player, type, 1, 1);
			} else {
				g_SaveData.SetSelectedTag(player, type, *selected + offset, 1);
				g_SaveData.SetCustomTagSelected(player, type, 0, 1);
			}
			offset += 0x1C;
			type = (eTAGTYPE)(type + eTAGTYPE_S);
			selected++;
		} while (offset < 0x8C);
		player++;
		row += 12;
	} while (player < 4);
	if (g_pickBuffer_MAYBE != NULL) {
		operator delete(g_pickBuffer_MAYBE);
		g_pickBuffer_MAYBE = NULL;
	}
	return 1;
}

// Address: 0x00136550
// Status: matching
// Unmounts the memory unit that is mounted (the drive letter is not 0).
void CVersusTagSelect::UnmountMemoryUnit() {
	if (this->mountedDrive != 0) {
		XUnmountMU(this->mountedPort, this->mountedSlot);
		this->mountedPort = 0;
		this->mountedSlot = 0;
		this->mountedDrive = 0;
	}
}

// Address: 0x00136580
// Status: matching
// Mounts the memory unit in `slot` of the controller port `port` (unmounting the one that is mounted):
// returns 1 and keeps the port, slot and drive letter, or returns 0 and the error in *result.
int CVersusTagSelect::MountMemoryUnit(DWORD port, DWORD slot, DWORD * result) {
	char drive;
	if (this->mountedDrive != 0) {
		XUnmountMU(this->mountedPort, this->mountedSlot);
		this->mountedPort = 0;
		this->mountedSlot = 0;
		this->mountedDrive = 0;
	}
	*result = XMountMUA(port, slot, &drive);
	if (*result != 0) {
		return 0;
	}
	this->mountedPort = port;
	this->mountedSlot = slot;
	this->mountedDrive = drive;
	return 1;
}

// Address: 0x001365F0
// Status: matching
// Makes the quads of the pages: for each of the four players five in each of the two layers and one
// more (g_playerBarQuads), then the two single ones.
void CVersusTagSelect::MakeQuads() {
	for (int player = 0; player < 4; player++) {
		for (int size = 0; size < 5; size++) {
			g_drawFactory->createChild(1, 0, &g_tagQuads[player * 5 + size]);
			g_drawFactory->createChild(1, 0, &g_barQuads[player * 5 + size]);
		}
		g_drawFactory->createChild(1, 0, &g_playerBarQuads[player]);
	}
	g_drawFactory->createChild(1, 0, &g_backgroundQuad);
	g_drawFactory->createChild(1, 0, &g_titleFrameQuad);
}

// Address: 0x00136690
// Status: matching
// Releases the quads that MakeQuads made.
void CVersusTagSelect::ReleaseQuads() {
	for (int player = 0; player < 4; player++) {
		for (int size = 0; size < 5; size++) {
			if (g_tagQuads[player * 5 + size] != NULL) {
				g_tagQuads[player * 5 + size]->Release();
				g_tagQuads[player * 5 + size] = NULL;
			}
			if (g_barQuads[player * 5 + size] != NULL) {
				g_barQuads[player * 5 + size]->Release();
				g_barQuads[player * 5 + size] = NULL;
			}
		}
		if (g_playerBarQuads[player] != NULL) {
			g_playerBarQuads[player]->Release();
			g_playerBarQuads[player] = NULL;
		}
	}
	if (g_backgroundQuad != NULL) {
		g_backgroundQuad->Release();
		g_backgroundQuad = NULL;
	}
	if (g_titleFrameQuad != NULL) {
		g_titleFrameQuad->Release();
		g_titleFrameQuad = NULL;
	}
}

// Address: 0x00136720
// Status: matching
// Nested player and size loops with the index player * 5 + size, as ReleaseQuads: VC7 merges them into the
// one byte offset of the original ([esi + DAT], outer end 0x50); a single running index does not.
// Makes the surfaces of the tags of the four players, five sizes each: a texture of the key of the size
// (g_tagTextureSizes) in g_tagTextureKeys and a surface of it in g_tagSurfaces, cleared.
void CVersusTagSelect::MakeTagSurfaces() {
	for (int player = 0; player < 4; player++) {
		for (int size = 0; size < 5; size++) {
			g_pMGameGLInterface->SetAddressMode(0, 0);
			g_tagTextureKeys[player * 5 + size] = g_textureSlots.CreateDepthBufferKey_MAYBE(g_tagTextureSizes[size]);
			g_pMGameGLInterface->SetAddressMode(0, 1);
			g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(g_tagTextureKeys[player * 5 + size]), 2, (CSurface **)&g_tagSurfaces[player * 5 + size]);
			g_tagSurfaces[player * 5 + size]->Fill(0);
		}
	}
}

// Address: 0x001367D0
// Status: matching
// Releases the textures and deletes the surfaces that MakeTagSurfaces made. The nested loops with the index
// player * 5 + size give the original byte offset and the null kept in ebx (see MakeTagSurfaces).
void CVersusTagSelect::ReleaseTagSurfaces() {
	for (int player = 0; player < 4; player++) {
		for (int size = 0; size < 5; size++) {
			if (g_tagTextureKeys[player * 5 + size] != -1) {
				g_textureSlots.ReleaseTexture(g_tagTextureKeys[player * 5 + size]);
			}
			if (g_tagSurfaces[player * 5 + size] != NULL) {
				operator delete(g_tagSurfaces[player * 5 + size]);
				g_tagSurfaces[player * 5 + size] = NULL;
			}
		}
	}
}

// Address: 0x00136830
// Status: matching
// Quality: stand-in (the stores of the two vertices are interleaved out of member order, for the schedule of one store)
// Draws the five bars under the tags of the player: the one that is selected (the pulse of highlightAlpha in
// red-free blue), the others in dark red; the bars are 102 units apart by player. A plain indexed loop: VC7
// turns it into the walk over the y0 of g_vsTagRects and the quads that the original has; x1 is stored
// between the colours, as the original schedules it.
void CVersusTagSelect::DrawSizeBars(int player) {
	UINT selected = this->players[player].type;
	if (selected >= 5) {
		selected -= 5;
	}
	for (int i = 0; i < 5; i++) {
		D3DCOLOR colour;
		if (i == selected) {
			colour = (this->highlightAlpha | 0xFFFFFF00) << 16;
		} else {
			colour = 0xFF640000;
		}
		if (g_barQuads[player * 5 + i]->BeginBatch() >= 0) {
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_barVertices[0].x = g_vsTagRects[i].x0;
			int base = player * 0x66;
			g_barVertices[0].specular_MAYBE = 0;
			g_barVertices[0].u = 0;
			g_barVertices[0].v = 0;
			g_barVertices[0].y = (float)base + g_vsTagRects[i].y0;
			g_barVertices[1].specular_MAYBE = 0;
			g_barVertices[1].u = 0;
			g_barVertices[1].v = 0;
			g_barVertices[0].colour = colour;
			g_barVertices[1].x = g_vsTagRects[i].x1;
			g_barVertices[1].colour = colour;
			g_barVertices[1].y = (float)base + g_vsTagRects[i].y1;
			g_barQuads[player * 5 + i]->SetScale(110.0f, -0.1f);
			g_barQuads[player * 5 + i]->WriteQuad(g_barVertices, 1);
			g_barQuads[player * 5 + i]->EndBatch();
		}
		g_barQuads[player * 5 + i]->DrawQuads(1);
	}
}

// Address: 0x00136990
// Status: matching
// Draws the bar of the player: a dark band across the screen when the player has no custom tag in the slot
// +0x10 (negative), otherwise a bar of the state of the player (1 and 6 the first rectangle, 2 the second,
// 3 and 4 the third; the other states draw nothing) in the pulse colour, or cyan for 6. The vertices of the
// bar are written in the order of their members, x of the first before the y offset (the original reuses
// one register for both x).
void CVersusTagSelect::DrawPlayerBar(int player) {
	if (this->players[player].colour < 0) {
		float y = (float)(player * 0x66) + 36.0f;
		if (g_playerBarQuads[player]->BeginBatch() >= 0) {
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_playerBarVertices[0].y = y;
			g_playerBarVertices[0].colour = 0x96000000;
			g_playerBarVertices[1].y = y + 102.0f;
			g_playerBarVertices[1].colour = 0x96000000;
			g_playerBarVertices[0].x = 48.0f;
			g_playerBarVertices[0].specular_MAYBE = 0;
			g_playerBarVertices[0].u = 0;
			g_playerBarVertices[0].v = 0;
			g_playerBarVertices[1].x = 592.0f;
			g_playerBarVertices[1].specular_MAYBE = 0;
			g_playerBarVertices[1].u = 0;
			g_playerBarVertices[1].v = 0;
			g_playerBarQuads[player]->SetScale(4.0f, -0.1f);
			g_playerBarQuads[player]->WriteQuad(g_playerBarVertices, 1);
			g_playerBarQuads[player]->EndBatch();
		}
		g_playerBarQuads[player]->DrawQuads(1);
		return;
	}
	D3DCOLOR colour = ((((this->pulseRed | 0xFFFFFF00) << 8) | this->pulseGreen) << 8) | this->pulseBlue;
	int row;
	switch (this->players[player].state) {
	case 2:
		row = 1;
		break;
	case 3:
	case 4:
		row = 2;
		break;
	default:
		return;
	case 6:
		colour = 0xFF00FFFF;
	case 1:
		row = 0;
	}
	if (g_playerBarQuads[player]->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_playerBarVertices[0].x = g_playerBarRects[row].x0;
		float y = (float)(player * 0x66);
		g_playerBarVertices[0].y = y + g_playerBarRects[row].y0;
		g_playerBarVertices[0].colour = colour;
		g_playerBarVertices[0].specular_MAYBE = 0;
		g_playerBarVertices[0].u = 0;
		g_playerBarVertices[0].v = 0;
		g_playerBarVertices[1].x = g_playerBarRects[row].x1;
		g_playerBarVertices[1].y = y + g_playerBarRects[row].y1;
		g_playerBarVertices[1].colour = colour;
		g_playerBarVertices[1].specular_MAYBE = 0;
		g_playerBarVertices[1].u = 0;
		g_playerBarVertices[1].v = 0;

		g_playerBarQuads[player]->SetScale(110.0f, -0.1f);
		g_playerBarQuads[player]->WriteQuad(g_playerBarVertices, 1);
		g_playerBarQuads[player]->EndBatch();
	}
	g_playerBarQuads[player]->DrawQuads(1);
}

// Address: 0x00136C30
// Status: matching
// Draws the background of the page: the picture of the garage file 3 over the whole screen (640 by 480, using
// the part of the picture that is 0.625 by 0.46875 of it).
void CVersusTagSelect::DrawBackground() {
	if (g_backgroundQuad->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		g_backgroundVertices[0].colour = 0xFFFFFFFF;
		g_backgroundVertices[1].colour = 0xFFFFFFFF;
		g_backgroundVertices[0].x = 0;
		g_backgroundVertices[0].y = 0;
		g_backgroundVertices[0].specular_MAYBE = 0;
		g_backgroundVertices[0].u = 0;
		g_backgroundVertices[0].v = 0;
		g_backgroundVertices[1].x = 640.0f;
		g_backgroundVertices[1].y = 480.0f;
		g_backgroundVertices[1].specular_MAYBE = 0;
		g_backgroundVertices[1].u = 0.625f;
		g_backgroundVertices[1].v = 0.46875f;
		g_backgroundQuad->SetScale(100.0f, -0.1f);
		g_backgroundQuad->WriteQuad(g_backgroundVertices, 1);
		g_backgroundQuad->EndBatch();
	}
	g_backgroundQuad->DrawQuads(1);
}

// Address: 0x00136D30
// Status: matching
// Draws the frame of the title: the same picture, in four corners.
void CVersusTagSelect::DrawTitleFrame() {
	if (g_titleFrameQuad->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		g_titleFrameVertices[0].colour = 0xFFFFFFFF;
		g_titleFrameVertices[1].colour = 0xFFFFFFFF;
		g_titleFrameVertices[2].colour = 0xFFFFFFFF;
		g_titleFrameVertices[3].colour = 0xFFFFFFFF;
		g_titleFrameVertices[0].x = 145.0f;
		g_titleFrameVertices[0].y = 140.0f;
		g_titleFrameVertices[0].specular_MAYBE = 0;
		g_titleFrameVertices[0].u = 0.642578125f;
		g_titleFrameVertices[0].v = 0.015625f;
		g_titleFrameVertices[1].x = 495.0f;
		g_titleFrameVertices[1].y = 140.0f;
		g_titleFrameVertices[1].specular_MAYBE = 0;
		g_titleFrameVertices[1].u = 0.9853515625f;
		g_titleFrameVertices[1].v = 0.015625f;
		g_titleFrameVertices[2].x = 145.0f;
		g_titleFrameVertices[2].y = 340.0f;
		g_titleFrameVertices[2].specular_MAYBE = 0;
		g_titleFrameVertices[2].u = 0.642578125f;
		g_titleFrameVertices[2].v = 0.2119140625f;
		g_titleFrameVertices[3].x = 495.0f;
		g_titleFrameVertices[3].y = 340.0f;
		g_titleFrameVertices[3].specular_MAYBE = 0;
		g_titleFrameVertices[3].u = 0.9853515625f;
		g_titleFrameVertices[3].v = 0.2119140625f;
		g_titleFrameQuad->SetScale(3.0f, -0.1f);
		g_titleFrameQuad->WriteQuad(g_titleFrameVertices, 0);
		g_titleFrameQuad->EndBatch();
	}
	g_titleFrameQuad->DrawQuads(1);
}

// Address: 0x00136E90
// Status: matching
// Spelling that the original needs: the quads and vertices are indexed in place (locals for them change the
// registers and the frame), x and y are declared once for both branches (they share the slots), the row is
// added to y in a statement of its own (fld, fiadd), and the products in u and v are parenthesized (VC7 keeps
// the grouping, which schedules the store of x before player * 0x66; without them the two swap).
// Draws the tags of the player: one size when TagSetOffset_MAYBE returns -1, else the five. A custom tag (a negative
// number in the slot) is cut out of the picture of the tags, from the position that its selected number gives;
// the others are the textures that MakeTagSurfaces made, drawn across the whole rectangle.
void CVersusTagSelect::DrawTags(int player) {
	int count = this->TagSetOffset_MAYBE() != -1 ? 1 : 5;
	for (int i = 0; i < count; i++) {
		float x;
		float y;
		if (this->tags[player].custom[i] < 0) {
			if (g_tagQuads[player * 5 + i]->BeginBatch() >= 0) {
				x = g_tagPagePositions[i].x;
				y = g_tagPagePositions[i].y;
				y += player * 0x66;
				float selected = (float)this->tags[player].selected[i];
				float u = (selected * g_tagPictureSteps[i].x) + g_tagPictureStarts[i].x;
				float v = (selected * g_tagPictureSteps[i].y) + g_tagPictureStarts[i].y;

				int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 4));
				if (g_texIndexPerStage[0] != texIndex) {
					g_texIndexPerStage[0] = texIndex;
					g_pMGameGLInterface->setTextureByIndex(0, texIndex);
				}
				g_tagVertices[player][i][0].x = x;
				g_tagVertices[player][i][0].y = y;
				g_tagVertices[player][i][0].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][0].specular_MAYBE = 0;
				g_tagVertices[player][i][0].u = u;
				g_tagVertices[player][i][0].v = v;
				g_tagVertices[player][i][1].x = x + g_tagQuadSizes[i].w;
				g_tagVertices[player][i][1].y = y;
				g_tagVertices[player][i][1].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][1].specular_MAYBE = 0;
				g_tagVertices[player][i][1].u = u + g_tagQuadSizes[i].uw;
				g_tagVertices[player][i][1].v = v;
				g_tagVertices[player][i][2].x = x;
				g_tagVertices[player][i][2].y = y + g_tagQuadSizes[i].h;
				g_tagVertices[player][i][2].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][2].specular_MAYBE = 0;
				g_tagVertices[player][i][2].u = u;
				g_tagVertices[player][i][2].v = v + g_tagQuadSizes[i].uh;
				g_tagVertices[player][i][3].x = x + g_tagQuadSizes[i].w;
				g_tagVertices[player][i][3].y = y + g_tagQuadSizes[i].h;
				g_tagVertices[player][i][3].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][3].specular_MAYBE = 0;
				g_tagVertices[player][i][3].u = u + g_tagQuadSizes[i].uw;
				g_tagVertices[player][i][3].v = v + g_tagQuadSizes[i].uh;
				g_tagQuads[player * 5 + i]->SetScale(10.0f, -0.1f);
				g_tagQuads[player * 5 + i]->WriteQuad(g_tagVertices[player][i], 0);
			}
			g_tagQuads[player * 5 + i]->EndBatch();
			g_tagQuads[player * 5 + i]->DrawQuads(0xFFFFFFFF);
		} else {
			g_pMGameGLInterface->SetAddressMode(0, 0);
			if (g_tagQuads[player * 5 + i]->BeginBatch() >= 0) {
				x = g_tagPagePositions[i].x;
				y = g_tagPagePositions[i].y;
				y += player * 0x66;
				if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(g_tagTextureKeys[player * 5 + i])) {
					g_texIndexPerStage[0] = g_textureSlots.getTexIndex(g_tagTextureKeys[player * 5 + i]);
					g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(g_tagTextureKeys[player * 5 + i]));
				}
				g_tagVertices[player][i][0].x = x;
				g_tagVertices[player][i][0].y = y;
				g_tagVertices[player][i][0].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][0].specular_MAYBE = 0;
				g_tagVertices[player][i][0].u = 0;
				g_tagVertices[player][i][0].v = 0;
				g_tagVertices[player][i][1].x = x + g_tagQuadSizes[i].w;
				g_tagVertices[player][i][1].y = y;
				g_tagVertices[player][i][1].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][1].specular_MAYBE = 0;
				g_tagVertices[player][i][1].u = g_tagQuadSizes[i].w;
				g_tagVertices[player][i][1].v = 0;
				g_tagVertices[player][i][2].x = x;
				g_tagVertices[player][i][2].y = y + g_tagQuadSizes[i].h;
				g_tagVertices[player][i][2].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][2].specular_MAYBE = 0;
				g_tagVertices[player][i][2].u = 0;
				g_tagVertices[player][i][2].v = g_tagQuadSizes[i].h;
				g_tagVertices[player][i][3].x = x + g_tagQuadSizes[i].w;
				g_tagVertices[player][i][3].y = y + g_tagQuadSizes[i].h;
				g_tagVertices[player][i][3].colour = 0xFFFFFFFF;
				g_tagVertices[player][i][3].specular_MAYBE = 0;
				g_tagVertices[player][i][3].u = g_tagQuadSizes[i].w;
				g_tagVertices[player][i][3].v = g_tagQuadSizes[i].h;
				g_tagQuads[player * 5 + i]->SetScale(10.0f, -0.1f);
				g_tagQuads[player * 5 + i]->WriteQuad(g_tagVertices[player][i], 0);
			}
			g_tagQuads[player * 5 + i]->EndBatch();
			g_tagQuads[player * 5 + i]->DrawQuads(0xFFFFFFFF);
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetAddressMode(0, 1);
		}
	}
}

// Address: 0x00137250
// Status: matching
// Quality: stand-in (gotos out of both arms shape the turn of the pulse)
// Steps the pulse of the highlight by a frame (1/30 of its rate; at 0 or 1 it turns), sets the colour from it
// (red down from 100 by up to 100, green and blue up from 100 by up to 155) and moves the alpha of the other
// highlight between 100 and 255 in steps of 5.
void CVersusTagSelect::StepPulse() {
	this->pulse = this->pulseRate * (1.0f / 30.0f) + this->pulse;
	if (this->pulseRate > 0.0f) {
		if (this->pulse >= 1.0f) {
			this->pulse = 1.0f;
		} else {
			goto colours;
		}
	} else {
		if (this->pulse <= 0.0f) {
			this->pulse = 0.0f;
		} else {
			goto colours;
		}
	}
	this->pulseRate = this->pulseRate * -1.0f;
colours:
	this->pulseRed = (BYTE)(rint(this->pulse * -100.0f) + 100.0f);
	this->pulseGreen = (BYTE)(rint(this->pulse * 155.0f) + 100.0f);
	this->pulseBlue = (BYTE)(rint(this->pulse * 155.0f) + 100.0f);
	if (this->highlightFading == 0) {
		this->highlightAlpha += 5;
		if (this->highlightAlpha >= 0xFF) {
			this->highlightFading = 1;
		}
	} else {
		this->highlightAlpha -= 5;
		if (this->highlightAlpha <= 100) {
			this->highlightFading = 0;
		}
	}
}

// Address: 0x0025E358
void * g_pickBuffer_MAYBE = 0;

// Address: 0x0025E360
CQuadBatch * g_tagQuads[20] = { 0 };

// Address: 0x0025E3B0
GraffitiVertex g_barVertices[2] = { 0 };

// Address: 0x0025E3E0
GraffitiVertex g_backgroundVertices[2] = { 0 };

// Address: 0x0025E410
GraffitiVertex g_tagVertices[4][5][4] = { 0 };

// Address: 0x0025EB90
CQuadBatch * g_titleFrameQuad = 0;

// Address: 0x0025EB98
UINT g_tagTextureKeys[20] = { 0 };

// Address: 0x0025EBE8
CQuadBatch * g_barQuads[20] = { 0 };

// Address: 0x0025EC38
GraffitiVertex g_titleFrameVertices[4] = { 0 };

// Address: 0x0025EC98
CQuadBatch * g_playerBarQuads[4] = { 0 };

// Address: 0x0025ECA8
CSurfaceBase * g_tagSurfaces[20] = { 0 };

// Address: 0x0025ECF8
CQuadBatch * g_backgroundQuad = 0;

// Address: 0x0025ECFC
GraffitiVertex g_playerBarVertices[2] = { 0 };
