/* JSRF Decompilation: JSRF/RibbonTrail.cpp
Object 0x00013FF0-0x00014954 (provisional name): CRibbonTrail, the ribbon
trail behind a point. Each drawing action that moves the point gets an entry
(a ring of positions); the draw phase of that action turns the ring into a
strip of two vertices per point and draws it. Entries of an action that
stopped adding points fade out through the second list.

Edges. The functions form a call chain with callers above callees only
(0x14680 -> 0x141E0, 0x146E0 -> 0x140D0, 0x147A0 -> 0x14610,
0x14840 -> 0x147A0, 0x14720 -> 0x14370), so the order below is the original
address order. The scalar deleting destructor 0x14700 is generated with the
vtable. The next function, 0x14960, belongs to the class of the global at
0x1EB938 (it zeroes the fields that class keeps), see CarriedBall.cpp.
tools/objects.py cuts at 0x14A05 instead; its cut is inside that class.
*/

#include "RibbonTrail.hpp"
#include "CTextureSlots.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// Address: 0x00013FF0
// Status: matching
// Adds the current position to the entry of the action that is being drawn
// (making the entry if there is room).
void CRibbonTrail::AddPoint() {
	if (this->enabled) {
		for (UINT i = 0; i < this->liveCount; i++) {
			if (this->live[i]->drawActID == g_lpActMan->m_CurrentDrawActID) {
				TrailEntry * entry = this->live[i];
				TransformVertex(&entry->points[entry->last].x, &this->param.position.x);
				entry->lastDrawn = entry->last;
				return;
			}
		}
		if (this->liveCount < 8) {
			TrailEntry * entry = (TrailEntry *)operator new(sizeof(TrailEntry));
			this->live[this->liveCount] = entry;
			entry->drawActID = g_lpActMan->m_CurrentDrawActID;
			entry->first = 0;
			entry->last = 0;
			entry->points = (D3DVECTOR *)operator new(this->param.maxPoints * sizeof(D3DVECTOR));
			entry->lastDrawn = 0;
			TransformVertex(&entry->points[entry->last].x, &this->param.position.x);
			this->liveCount++;
		}
	}
}

// Address: 0x000140D0
// Status: matching
// As AddPoint, but only when the current position is inside the view.
void CRibbonTrail::AddPointInView() {
	if (this->enabled) {
		D3DVECTOR4 sphere;
		sphere.w = this->param.width;
		TransformVertex(&sphere.x, &this->param.position.x);
		if (g_pMGameGLInterface->SphereVisibility(&sphere)) {
			for (UINT i = 0; i < this->liveCount; i++) {
				if (this->live[i]->drawActID == g_lpActMan->m_CurrentDrawActID) {
					TrailEntry * entry = this->live[i];
					TransformVertex(&entry->points[entry->last].x, &this->param.position.x);
					entry->lastDrawn = entry->last;
					return;
				}
			}
			if (this->liveCount < 8) {
				TrailEntry * entry = (TrailEntry *)operator new(sizeof(TrailEntry));
				this->live[this->liveCount] = entry;
				entry->drawActID = g_lpActMan->m_CurrentDrawActID;
				entry->first = 0;
				entry->last = 0;
				entry->points = (D3DVECTOR *)operator new(this->param.maxPoints * sizeof(D3DVECTOR));
				entry->lastDrawn = 0;
				TransformVertex(&entry->points[entry->last].x, &this->param.position.x);
				this->liveCount++;
			}
		}
	}
}

// Address: 0x000141E0
// Status: matching
CRibbonTrail::CRibbonTrail(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, TrailParam * param) :
	CActBase(lpParent, ActID, ActFlag) {
	this->param = *param;
	this->liveCount = 0;
	this->dyingCount = 0;
	this->enabled = TRUE;
	g_pMGameGLInterface->CreateBuffers(0x142, this->param.maxPoints * 2, 0, 0, (CVertexBuffer **)&this->buffer);
}

// Address: 0x00014700
// Status: matching
// CRibbonTrail::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00014720
// Status: matching
// Draws the ribbons of the action that is being drawn.
void CRibbonTrail::DrawListDefault(unsigned phase) {
	eACTID current = g_lpActMan->m_CurrentDrawActID;
	for (UINT i = 0; i < this->liveCount; i++) {
		if (this->live[i]->drawActID == current) {
			this->DrawEntry(this->live[i]);
			break;
		}
	}
	for (UINT i = 0; i < this->dyingCount; i++) {
		if (this->dying[i]->drawActID == current) {
			this->DrawEntry(this->dying[i]);
		}
	}
}

// Address: 0x000147A0
// Status: matching
// Ends the ribbon of a drawing action: it fades out if it was drawn since the
// last frame's point, and is freed otherwise.
void CRibbonTrail::EndEntry(UINT index) {
	TrailEntry * * slot = &this->live[index];
	TrailEntry * entry = *slot;
	if (entry->lastDrawn != entry->first) {
		if (this->dyingCount >= 8) {
			this->RemoveDying(0);
		}
		entry->last = entry->lastDrawn;
		this->dying[this->dyingCount] = entry;
		this->dyingCount++;
	} else {
		delete entry->points;
		delete entry;
	}
	for (UINT i = index; i < this->liveCount - 1; i++) {
		this->live[i] = this->live[i + 1];
	}
	this->liveCount--;
}

// Address: 0x00014840
// Status: matching
// Turns the ribbon off (the ribbons in the making start to fade) or on.
void CRibbonTrail::SetEnabled(BOOL enabled) {
	this->enabled = enabled;
	if (!enabled) {
		for (int i = this->liveCount - 1; i >= 0; i--) {
			this->EndEntry(i);
		}
	}
}

// Address: 0x00014870
// Status: matching
// Each frame: every live ribbon moves its end on (and drops the oldest point
// when the ring is full), copying the end point; ribbons that fade drop their
// oldest point and are freed when none is left.
void CRibbonTrail::Exec0Default() {
	for (UINT i = 0; i < this->liveCount; i++) {
		TrailEntry * entry = this->live[i];
		UINT old = entry->last++;
		if (entry->last >= this->param.maxPoints) {
			entry->last = 0;
		}
		if (entry->last == entry->first) {
			entry->first++;
			if (entry->first >= this->param.maxPoints) {
				entry->first = 0;
			}
		}
		entry->points[entry->last] = entry->points[old];
		if (entry->lastDrawn != entry->last && entry->lastDrawn != old) {
			this->EndEntry(i);
		}
	}
	for (UINT i = 0; i < this->dyingCount; ) {
		TrailEntry * entry = this->dying[i];
		entry->first++;
		if (entry->first >= this->param.maxPoints) {
			entry->first = 0;
		}
		if (entry->first == entry->last) {
			this->RemoveDying(i);
		} else {
			i++;
		}
	}
}

// Address: 0x00014280
// Status: matching
CRibbonTrail::~CRibbonTrail() {
	for (UINT i = 0; i < this->liveCount; i++) {
		delete this->live[i]->points;
		delete this->live[i];
	}
	this->liveCount = 0;
	for (UINT i = 0; i < this->dyingCount; i++) {
		delete this->dying[i]->points;
		delete this->dying[i];
	}
	this->dyingCount = 0;
	if (this->buffer != NULL) {
		this->buffer->Release();
		this->buffer = NULL;
	}
}

// Address: 0x00014370
// Status: matching
// Turns the ring of an entry into a strip (two vertices per point, offset
// sideways by the width, fading along the ring), fills the vertex buffer with
// it and draws it. The last point has no next point, so it keeps the side
// vector of the one before it (uninitialized for a ring of one point).
void CRibbonTrail::DrawEntry(TrailEntry * entry) {
	if (entry->first != entry->last) {
		float range = this->param.alphaEnd - this->param.alphaStart;
		TrailVertex * out = (TrailVertex *)&g_scratchPad;
		UINT cur = entry->first;
		UINT next = cur + 1;
		int segments = entry->last - entry->first;
		if (segments < 0) {
			segments += this->param.maxPoints;
		}
		float step = range / (float)segments;
		if (next >= this->param.maxPoints) {
			next = 0;
		}
		int i;
		D3DVECTOR side;
		for (i = 0; i <= segments; i++) {
			D3DVECTOR * point = &entry->points[cur];
			if (i < segments) {
				vDiff(&side, &entry->points[next], point);
				if (vNormalizedEx(&side, &side) > 0.0f) {
					D3DVECTOR normal;
					vNormalized(&normal, point);
					vVecProd(&side, &side, &normal);
					vNormalized(&side, &side);
				} else {
					side.x = 1.0f;
					side.y = 0.0f;
					side.z = 0.0f;
				}
				vProd(&side, &side, this->param.getWidth());
			}
			vSum(&out->position, point, &side);
			float fade = i * step;
			out->v = this->param.alphaEnd - fade;
			out->across_MAYBE = this->param.acrossFirst_MAYBE;
			out->colour = this->param.colour;
			out++;
			vDiff(&out->position, point, &side);
			out->v = this->param.alphaEnd - fade;
			out->across_MAYBE = this->param.acrossSecond_MAYBE;
			out->colour = this->param.colour;
			out++;
			cur = next;
			next++;
			if (next >= this->param.maxPoints) {
				next = 0;
			}
		}
		if (this->buffer->LockVertices((BYTE * *)&out, 0) >= 0) {
			memcpy(out, &g_scratchPad, i * 2 * sizeof(TrailVertex));
			this->buffer->UnlockVertices();
		}
		if (g_lighting) {
			g_lighting = FALSE;
			g_pMGameGLInterface->setLighting(FALSE);
		}
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->param.texKey)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->param.texKey);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->param.texKey));
		}
		PushIdentityMatrix();
		g_pMGameGLInterface->SetBlendFunc(0x302, 1);
		g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
		this->buffer->SelectVertexShader();
		this->buffer->SetStreamSource(0);
		this->buffer->DrawTriangleStrip(i * 2 - 2);
		g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		PopMatrix();
	}
}
// Address: 0x00014610
// Status: matching
// Removes a fading ribbon (frees its entry) and closes the gap in the list.
void CRibbonTrail::RemoveDying(UINT index) {
	TrailEntry * * slot = &this->dying[index];
	delete (*slot)->points;
	delete *slot;
	for (UINT i = index; i < this->dyingCount - 1; i++) {
		this->dying[i] = this->dying[i + 1];
	}
	this->dyingCount--;
}

// Address: 0x00014680
// Status: matching
// Makes the ribbon action.
void MakeRibbon(CActBase * lpParent, eACTID ActID, TrailParam * param) {
	new CRibbonTrail(lpParent, ActID, (eACTFLAG)0x2000, param);
}

// Address: 0x000146E0
// Status: matching
void AddRibbonPoint(eACTID index) {
	CRibbonTrail * trail = (CRibbonTrail *)g_lpActMan->GetAction(index);
	if (trail != NULL) {
		trail->AddPointInView();
	}
}

extern ScratchPad g_scratchPad;
