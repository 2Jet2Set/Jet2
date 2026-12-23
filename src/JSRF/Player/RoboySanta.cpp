/* Port: in December the Roboy who runs the Garage wears a Santa outfit (SantaMesh.hpp) */

#include "PlayerHelpers.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Mission/CMission.hpp"
#include "../Mission/CWeightedProgress_MAYBE.hpp"
#include "SantaMesh.hpp"

int TextureKeyForKind(int kind);
BOOL NetGhostIs(const CPlayer * player);

static CLayeredProgress_MAYBE * MakeSanta() {
	const DWORD KEY = 0x53414E54;
	// a column of 4x4 DXT1 blocks for each SantaColour
	struct { DWORD key, unused[4], width, flags, levels; WORD blocks[4][4][4]; } texture = { KEY, {}, 16, 0x105, 0 };
	const WORD COLOURS[4] = { 0xD0E3, 0xFFFE, 0x18E4, 0xF5C5 };
	for (auto & row : texture.blocks)
		for (int c = 0; c < 4; c++) row[c][0] = row[c][1] = COLOURS[c];
	g_textureSlots.ParseTexture(&texture);

	SantaMesh santa;
	santa.Make();
	MeshDescription mesh = { (BYTE *)santa.vertices.data(), (UINT)santa.vertices.size(), 0x1118, sizeof(SantaVertex), santa.indices.data(), (UINT)santa.indices.size() };
	PackedMaterial material = { 0xFFFFFFFF, 0x144400, 0xFFFFFF, 0, 50.0f };   // as his body's
	ProgressNode node = {};
	node.model = &mesh;
	node.textures = &material;
	node.textureCount = 1;
	node.sphere = { 0, 10, 0, 11 };

	static UINT keys[] = { 1, KEY };
	CLayeredProgress_MAYBE * model = new CLayeredProgress_MAYBE;
	model->flags = (model->flags & ~8) | 6;
	model->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, &node);
	model->partTextures = keys;
	model->stage1Key = TextureKeyForKind(0);
	model->stage23Key = 0x102;
	return model;
}

static bool December() {
	SYSTEMTIME now;
	GetLocalTime(&now);
	return now.wMonth == 12;
}

void DrawSanta(CPlayer * p, float fade) {
	if (p->charID != ePLAYERCHARID_ROBOY || p->controllerIndex < 4 || NetGhostIs(p)) return;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission == NULL || mission->stageId != 0 || g_lpActMan->GetAction(eACTID_CHARACTERSELECT) != NULL) return;
	// a modded Roboy has another shape
	Progress * body = p->model(0);
	if (fabsf(body->secondMesh->sphere.w - 9.05f) > 0.01f) return;
	static CLayeredProgress_MAYBE * santa = December() ? MakeSanta() : NULL;
	if (santa == NULL) return;
	santa->matrixCount = body->matrixCount;
	santa->alphaOverride = fade;
	santa->stage1AlphaOffset = p->regionValue;
	p->SetModelColour((ModelNode *)santa->secondMesh, p->modelColour);
	santa->DrawAt(body);
}
