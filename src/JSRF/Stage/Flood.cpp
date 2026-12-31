#include <math.h>
#include <string.h>
#include "Flood.hpp"
#include "../CMusashi.hpp"
#include "../Mission/CMission.hpp"
#include "../Core/TickRate.hpp"

extern "C" int HostNetState(void);   // host/online.cpp, 3 in the online world
extern bool g_snowless;              // host/device.cpp

static const DWORD SKYSCRAPER_DISTRICT = 0x30004;
static const float DEEP = 466;   // over the floor round the pyramid. Nothing is seen below it, and nobody lives.

bool Flooded() {
	if (HostNetState() != 3) return false;
	CMission * m = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	return m != NULL && m->stageId == SKYSCRAPER_DISTRICT;
}

bool FloodedTag(UINT index) { return index == 26 && Flooded(); }

bool FloodWading(const D3DVECTOR & at) {
	return at.y < FLOOD_SURFACE + 1 && at.y > DEEP && Flooded();
}

bool FloodDrowns(const D3DVECTOR & at) { return at.y < DEEP && Flooded(); }

// The surface, with the textures of the pyramid's waterfall, which is in every mission of the district
struct CFlood : CActBase {
	CBufferEntryList * list;
	BufferEntry *      surface, * deep;
	UINT               bumpKey, colourKey;
	float              transform[6];   // the last one moves the waves
	float              swell;
	D3DMATRIX          surfaceAt, deepAt;

	CFlood(CWaterStageObject * waterfall) : CActBase(waterfall, eACTID_NOTINDEXED, (eACTFLAG)(eACTFLAG_SORTED2 | eACTFLAG_NOPORTALCOPY)),
		bumpKey(waterfall->stage0Key), colourKey(waterfall->stage1Key), transform{ 1, 0, 0, 0, 1, 0 }, swell(0) {
		static const int SIDE = 64, CORNERS = SIDE + 1;   // in squares, because the fog is by vertex
		static const float X = -1100, Z = 1700, SIZE = 12000, WAVES = 1 / 90.0f, PICTURE = 1 / 400.0f;
		struct Vertex { float x, y, z, nx, ny, nz; DWORD colour; float wave[2], picture[2]; };
		Vertex * v = new Vertex[CORNERS * CORNERS];
		WORD * indices = new WORD[SIDE * SIDE * 12];
		for (int i = 0; i < CORNERS * CORNERS; i++) {
			float x = (i % CORNERS * 2.0f / SIDE - 1) * SIZE, z = (i / CORNERS * 2.0f / SIDE - 1) * SIZE;
			float light = 1.4f - sqrtf(x * x + z * z) / 7000;   // dark at the horizon, as the sky is
			v[i] = { X + x, 0, Z + z, 0, 1, 0, 0xB4000000 | (DWORD)(light > 1 ? 255 : light > 0 ? light * 255 : 0) * 0x10101, { x * WAVES, z * WAVES }, { x * PICTURE, z * PICTURE } };
		}
		for (int i = 0; i < SIDE * SIDE; i++) {
			WORD a = (WORD)(i + i / SIDE), b = a + 1, c = a + CORNERS, d = c + 1;
			const WORD square[12] = { a, c, b, b, c, d, a, b, c, b, d, c };   // seen from below too
			memcpy(indices + i * 12, square, sizeof square);
		}
		MeshDescription mesh = {};
		mesh.vertices = (BYTE *)v;
		mesh.vertexCount = CORNERS * CORNERS;
		mesh.flags = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX2;
		mesh.stride = sizeof(Vertex);
		mesh.indices = indices;
		mesh.indexCount = SIDE * SIDE * 12;
		g_drawFactory->CreateEntryList(2, 0, &this->list);
		this->surface = this->list->MakeEntryFromMesh(mesh.flags, &mesh, 0);
		for (UINT i = 0; i < mesh.vertexCount; i++) v[i].colour = 0xFF000000 | (v[i].colour >> 2 & 0x3F3F3F);
		this->deep = this->list->MakeEntryFromMesh(mesh.flags, &mesh, 0);
		delete[] v;
		delete[] indices;
	}
	~CFlood() {
		this->list->FreeEntry(this->surface);
		this->list->FreeEntry(this->deep);
		this->list->Release();
	}
	void Exec0Default() {
		TICK_EVERY(this);
		this->transform[5] = fmodf(this->transform[5] + 0.001f * g_step, 1.0f);
		this->swell = fmodf(this->swell + 0.0175f * g_step, 6.2831853f);
	}
	void DrawListDefault(unsigned phase) {
		static const float bump[4] = { 0.06f, 0, 0, 0.06f };
		if (phase == eDRAWPHASE_DEPTH2) {
			D3DVECTOR up = { 0, FLOOD_SURFACE + sinf(this->swell) * 0.4f, 0 }, down = { 0, DEEP - FLOOD_SURFACE, 0 };
			PushMatrix();
			TranslateCoord(&up);
			StoreMatrix(&this->surfaceAt);
			TranslateCoord(&down);
			StoreMatrix(&this->deepAt);
			PopMatrix();
			this->m_fZ = FLOOD_DISTANCE;
		} else if (phase == eDRAWPHASE_SORTED2) {
			g_snowless = true;
			DrawWater(&this->deepAt, this->bumpKey, this->colourKey, bump, this->transform, this->list, this->deep);
			DrawWater(&this->surfaceAt, this->bumpKey, this->colourKey, bump, this->transform, this->list, this->surface);
			g_snowless = false;
		}
	}
	void Exec0Event() { this->Exec0Default(); }
	void DrawListEvent(unsigned phase) { this->DrawListDefault(phase); }
	void DrawListFreezeCam(unsigned phase) { this->DrawListDefault(phase); }
};

void MakeFlood(CWaterStageObject * waterfall) { new CFlood(waterfall); }
