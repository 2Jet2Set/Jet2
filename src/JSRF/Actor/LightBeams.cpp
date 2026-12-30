/* CLightBeams, and CSearchLight::Exec1Default */

#include "CSearchLight.hpp"
#include "../../MUSASHI/CQuadBatch.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000E4F10
void CSearchLight::Exec1Default() {
	if (!(this->flags & eMEMBERFLAG_BEATEN)) {
		if ((UINT)this->state <= STATE_SHOOT_AT_PLAYER) {
			this->TraceBeam();
			this->length = vDist(&this->probeFrom, &this->probeTo);
		}
		// once a frame, like the registries
		if (!g_frame) {
			return;
		}
		if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->flags |= eMEMBERFLAG_BEATEN;
			this->state = STATE_ENTER_FINISHED;
			this->releasePoint = 1;
		} else {
			AddMapObject(this->owner->kind, &this->position);
		}
		if (this->point != -1) {
			PushMatrix();
			TranslateCoord(&this->position);
			RotateY(this->angles.y + DEG(180));
			RotateX(this->angles.x);
			RotateZ(this->angles.z);
			this->models[0]->Animate(this->pose, 0.0f);
			this->models[0]->LoadMeshMatrix(2);
			D3DVECTOR here;
			TransformVertex(&here, NULL);
			PopMatrix();
			g_pointRegistry.SetPointPosition(this->point, &here);
		}
	}
}

#include "../Hud/ScreenVertex.hpp"

// Address: 0x00218B70
// The full-screen quad that darkens the volumes
static ScreenVertex g_beamScreenCorners[4] = {
	{ 0.0f, 0.0f, 0x80808060, 0, 0.0f, 0.0f },
	{ 640.0f, 0.0f, 0x80808060, 0, 1.0f, 0.0f },
	{ 0.0f, 480.0f, 0x80808060, 0, 0.0f, 1.0f },
	{ 640.0f, 480.0f, 0x80808060, 0, 1.0f, 1.0f }
};

// Address: 0x000E5030
// Pass 10: darkens the screen inside the stencil volumes of the owner's objects
void CLightBeams::Draw(unsigned phase) {
	if (phase == eDRAWPHASE_OPAQUE3) {
		this->buffer->SetDepth(1.0f, 1.0f);
		this->buffer->AppendQuads(g_beamScreenCorners, 1, eQUADSOURCE_FOURCORNERS);
		CMissionMember * first = this->owner->firstMember;
		CSearchLight * node = static_cast<CSearchLight *>(first);
		CActBase * player = g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		BOOL blend = g_alphaBlendEnabled;
		SET_LIGHTING(FALSE);
		SET_ALPHA_BLEND(TRUE);
		LightSettings light = *g_lightStack.currentPart;
		g_lightStack.PushPart();
		g_pMGameGLInterface->setStencilEnable(1);
		g_pMGameGLInterface->SetDepthWriteEnable(0);
		while (node != NULL) {
			if ((node->flags & (CSearchLight::FLAG_BEAM_HIDDEN | eMEMBERFLAG_BEATEN)) == 0) {
				g_pMGameGLInterface->clear(D3DCLEAR_STENCIL);
				g_pMGameGLInterface->SetBlendFunc(D3DBLEND_ZERO, D3DBLEND_ONE);
				g_pMGameGLInterface->SetDepthFunc(D3DCMP_GREATEREQUAL);
				PushMatrix();
				LoadMatrix(&node->matrix);
				ScaleZ(node->length);
				g_pMGameGLInterface->SetCullMode(eCULLMODE_CW);
				g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_INCRSAT, D3DCMP_ALWAYS, 1);
				node->models[3]->Draw(0, 0);
				g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
				g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_DECRSAT, D3DCMP_ALWAYS, 1);
				node->models[3]->Draw(0, 0);
				PopMatrix();
				if (node->state == CSearchLight::STATE_SHOOT_AT_PLAYER) {
					TransformNormal((D3DVECTOR *)&light.lightDirection2, &node->normal);
					g_lightStack.SetPart(&light);
					g_lightStack.ApplyPartLights(TRUE);
					g_pMGameGLInterface->SetCullMode(eCULLMODE_CW);
					g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_INCRSAT, D3DCMP_NOTEQUAL, 0);
					player->DrawListDefault(eDRAWPHASE_SHADOWINCR1);
					g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
					g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_DECRSAT, D3DCMP_NOTEQUAL, 0);
					player->DrawListDefault(eDRAWPHASE_SHADOWDECR1);
				}
				g_pMGameGLInterface->SetDepthFunc(D3DCMP_LESSEQUAL);
				g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_KEEP, D3DCMP_EQUAL, 1);
				g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
				this->buffer->DrawQuads(1);
			}
			if (node->next == 0) {
				break;
			}
			node = static_cast<CSearchLight *>((CMissionMember *)node->next);
		}
		g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		g_pMGameGLInterface->SetDepthWriteEnable(1);
		g_pMGameGLInterface->setStencilEnable(0);
		g_lightStack.PopPart();
		SET_ALPHA_BLEND(blend);
	}
}

// Address: 0x000E5380
CLightBeams::CLightBeams() {
	g_drawFactory->CreateQuadBatch(1, 0, &this->buffer);
}

// Address: 0x000E53D0
CLightBeams::~CLightBeams() {
	this->buffer->ClearVertices();
	this->buffer->Release();
}

inline void CLightBeams::DrawFreezeCam(unsigned phase) {
	this->Draw(phase);
}
