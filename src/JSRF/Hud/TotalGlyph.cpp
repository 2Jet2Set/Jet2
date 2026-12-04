/* JSRF Decompilation: JSRF/Hud/TotalGlyph.cpp
The object after CTotalCounter: the order the compiler emits CTotalCounter in ends there.
*/

#include "CTotalCounter.hpp"
#include "CounterWindow.hpp"
#include "../Mission/CTalkEvent.hpp"
void FillTextGlyph(char * str, struct TextGlyph * out);
// Layout: stand-in (a padded view of TextGlyph, cast back to it at each call)
struct TotalGlyph {
	DWORD pad_0x00[4];
	float width,height,u0,v0,u1,v1;
	DWORD pad_0x28[2];
};
extern D3DRECT g_totalViewports[4];
extern float g_totalDigitX[7];
extern float g_totalDigitY[11];

// Address: 0x00110B40
// Status: matching
// The digit that slides in is read into a local for its test and its glyph:
// read twice through next[n], the digit pointer has a reference more than the
// x table and takes its register. glyph and text are function-scope locals
// (block-scope text reuses the argument's slot) and the glyph record is 0x30 bytes.
void CTotalCounter::DrawListDefault(unsigned phase) {
	PlayerCamera *camera = (PlayerCamera *)this->m_lpParent->m_lpParent->m_lpParent;
	TotalGlyph glyph;
	char text[3];
	if (this->state < 2) return;
	camera->SetViewportRect(&g_totalViewports[camera->GetPlayerCursor()]);
	switch (phase) {
	case 0:
	case 8: {
		if (g_texIndexPerStage[0] != this->texIndex) {
			g_texIndexPerStage[0] = this->texIndex;
			g_pMGameGLInterface->setTextureByIndex(0,this->texIndex);
		}
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1,-1);
		}
		if (this->quad->BeginBatch() >= 0) {
			for (int n=0;n<7;n++) {
				if (this->next[n] == -1) {
					short code = (char)this->shown[n] - 0x7DB1;
					text[2] = 0;
					text[0] = (char)((unsigned short)code>>8);
					text[1] = (char)code;
					FillTextGlyph(text,(TextGlyph *)&glyph);
					this->vertices[0].x = this->xOffset + g_totalDigitX[n];
					this->vertices[0].y = g_totalDigitY[camera->GetPlayerCursor()];
					this->vertices[1].x = glyph.width + this->vertices[0].x;
					this->vertices[1].y = this->vertices[0].y;
					this->vertices[2].x = this->vertices[0].x;
					this->vertices[2].y = glyph.height + this->vertices[0].y;
					this->vertices[3].x = glyph.width + this->vertices[0].x;
					this->vertices[3].y = glyph.height + this->vertices[0].y;
					this->vertices[0].u = glyph.u0;
					this->vertices[0].v = glyph.v0;
					this->vertices[1].u = glyph.u1;
					this->vertices[1].v = glyph.v0;
					this->vertices[2].u = glyph.u0;
					this->vertices[2].v = glyph.v1;
					this->vertices[3].u = glyph.u1;
					this->vertices[3].v = glyph.v1;
					this->quad->WriteQuad(this->vertices,FALSE);
				} else {
					short code = (char)this->shown[n] - 0x7DB1;
					text[2] = 0;
					text[0] = (char)((unsigned short)code>>8);
					text[1] = (char)code;
					FillTextGlyph(text,(TextGlyph *)&glyph);
					this->vertices[0].x = this->xOffset + g_totalDigitX[n];
					this->vertices[0].y = g_totalDigitY[camera->GetPlayerCursor()] - this->slide;
					this->vertices[1].x = glyph.width + this->vertices[0].x;
					this->vertices[1].y = this->vertices[0].y;
					this->vertices[2].x = this->vertices[0].x;
					this->vertices[2].y = glyph.height + this->vertices[0].y;
					this->vertices[3].x = glyph.width + this->vertices[0].x;
					this->vertices[3].y = glyph.height + this->vertices[0].y;
					this->vertices[0].u = glyph.u0;
					this->vertices[0].v = glyph.v0;
					this->vertices[1].u = glyph.u1;
					this->vertices[1].v = glyph.v0;
					this->vertices[2].u = glyph.u0;
					this->vertices[2].v = glyph.v1;
					this->vertices[3].u = glyph.u1;
					this->vertices[3].v = glyph.v1;
					this->quad->WriteQuad(this->vertices,FALSE);
					int next = this->next[n];
					if (next > 9) {
						short code = (char)next - 0x7DB1;
						text[2] = 0;
						text[0] = (char)((unsigned short)code>>8);
						text[1] = (char)code;
						FillTextGlyph(text,(TextGlyph *)&glyph);
						this->vertices[0].x = this->xOffset + g_totalDigitX[n];
						this->vertices[0].y = (glyph.height + g_totalDigitY[camera->GetPlayerCursor()]) - this->slide;
						this->vertices[1].x = glyph.width + this->vertices[0].x;
						this->vertices[1].y = this->vertices[0].y;
						this->vertices[2].x = this->vertices[0].x;
						this->vertices[2].y = glyph.height + this->vertices[0].y;
						this->vertices[3].x = glyph.width + this->vertices[0].x;
						this->vertices[3].y = glyph.height + this->vertices[0].y;
						this->vertices[0].u = glyph.u0;
						this->vertices[0].v = glyph.v0;
						this->vertices[1].u = glyph.u1;
						this->vertices[1].v = glyph.v0;
						this->vertices[2].u = glyph.u0;
						this->vertices[2].v = glyph.v1;
						this->vertices[3].u = glyph.u1;
						this->vertices[3].v = glyph.v1;
						this->quad->WriteQuad(this->vertices,FALSE);
					}
				}
			}
			this->saved = this->quad->EndBatch();
			this->quad->SetScale(1.4f,0.0f);
			this->quad->DrawQuads(this->saved);
		}
		drawText(this->xOffset+40.0f,203.0f,1.1f,0xFFFFFFFF,1.0f,1.0f,"TOTAL");
		drawText(this->xOffset+280.0f,203.0f,1.1f,0xFFFFFFFF,1.0f,1.0f,"PTS");
		camera->SetScreenViewport();
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}


// Address: 0x002218D0
DWORD g_totalTable_MAYBE[28] = {
	0x7f, 0x11e, 0x12c, 0x136, 0x7f, 0x11e, 0x12c, 0x136,
	0x7f, 0x11e, 0x12c, 0x136, 0x7f, 0x11e, 0x12c, 0x136,
	0x7f, 0x11e, 0x12c, 0x136, 0x7f, 0x11e, 0x12c, 0x136,
	0x7f, 0x11e, 0x12c, 0x136
};
