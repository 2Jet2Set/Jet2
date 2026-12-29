#include <string.h>
#include "../Mission/MissionMap.hpp"
#include "../Files/Files.hpp"

void NetGhostCityCounts();   // Player/NetGhost.cpp
BOOL PauseSettingsOpen();    // Menu/PauseSettings.cpp

// Online, each stage's piece of the map is tinted with the colour of the gang holding most of its marks
// (HostNetGangShare). 0 leaves the piece untinted.
extern "C" int HostNetState(void);
extern "C" int HostNetGangShare(int stage, float share[4]);
extern "C" unsigned HostGangColour(int gang);
int NetGraffitiKey(UINT stageID, UINT tagIndex);   // Graffiti/NetGraffiti.cpp
extern int g_iStageIndexToId[24];
extern BOOL g_fogEnable;
// The tint is linear fog, stretched far enough that the whole map gets the same amount: PIECE_FOG of the gang's
// colour
static const float PIECE_FOG = 0.75f, PIECE_FOG_END = 100000.0f * (1.0f - PIECE_FOG), PIECE_FOG_START = -100000.0f * PIECE_FOG;

static DWORD PieceColour(UINT piece) {
    if (HostNetState() != 3) return 0;
    int key = NetGraffitiKey((UINT)g_iStageIndexToId[piece], 0);
    float share[4];
    if (key < 0 || !HostNetGangShare(key / 80, share)) return 0;
    int most = 0;
    for (int gang = 1; gang < 4; gang++)
        if (share[gang] > share[most]) most = gang;   // share[0] is 0, a tie goes to the lower gang
    return most ? HostGangColour(most) : 0;
}

// Address: 0x00113A30
// Loads the panel and mark sprites that the owner flagged
CCityMap::CCityMap(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CDrawBase(lpParent, ActID, ActFlag) {
    CPauseScreen * owner = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
    if (owner == NULL) {
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    } else {
        for (int i = 0; i < 23; i++) {
            this->stagePieces[i] = NULL;
            this->stageNames[i] = NULL;
        }
        this->eye.x = g_cityMapEye.x;
        this->eye.y = g_cityMapEye.y;
        this->eye.z = g_cityMapEye.z;
        this->target.x = g_cityMapTarget.x;
        this->target.y = g_cityMapTarget.y;
        this->target.z = g_cityMapTarget.z;
        this->angles[0] = (int)(g_cityMapAngles.x * (65536.0f / 360.0f));
        this->angles[1] = (int)(g_cityMapAngles.y * (65536.0f / 360.0f));
        this->angles[2] = (int)(g_cityMapAngles.z * (65536.0f / 360.0f));
        this->unused_0x208 = 0;
        this->unused_0x20C = 0;
        this->progress = 0.0f;
        this->offset.x = -32.0f;
        this->offset.y = 24.0f;
        this->offset.z = 42.0f;
        this->speed = 1.0f;
        for (int i = 0; i < 23; i++) {
            if (owner->stageOpen[i] == 1) {
                this->stagePieces[i] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, 1, i + 0xA7);
                if (this->stagePieces[i] != NULL) {
                    this->stagePieces[i]->flags &= ~1;
                    this->stagePieces[i]->flags |= 1;
                }
                this->stageNames[i] = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, 1, i + 0xBE);
                if (this->stageNames[i] != NULL) {
                    this->stageNames[i]->flags &= ~1;
                    this->stageNames[i]->flags |= 1;
                }
            }
        }
        this->m_dwZSort = 0x15;
    }
}

// Address: 0x00113700
CCityMap::~CCityMap() {
}

// Address: 0x00113710
// Runs the fade (0 to 1.5 and back) and closes the panel when object 0x1167 is gone
void CCityMap::Exec0CoveredPause() {
    if (g_lpActMan->GetAction(eACTID_PAUSESCREEN) == NULL && this != NULL) {
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    }
    this->progress = this->speed * (1.0f / 30.0f) + this->progress;
    if (this->speed > 0.0f) {
        if (this->progress >= 1.5f) {
            this->progress = 1.5f;
            this->speed = -1.0f;
        }
    } else if (this->progress <= 0.0f) {
        this->progress = 0.0f;
        this->speed = 1.0f;
    }
}

// Address: 0x001137B0
// Draws the flagged pins' panels, each with its mark projected on top
void CCityMap::DrawListCoveredPause(unsigned pass) {
    if (PauseSettingsOpen()) return;
    float origin[3];
    float screen[2];
    D3DVECTOR projected;
    D3DRECT rect;
    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    float a = this->progress;
    if (a > 1.0f) a = 1.0f;
    rint(a * 255.0f);
    rect.x1 = 0;
    rect.y1 = 0;
    rect.x2 = 640;
    rect.y2 = 480;
    g_pMGameGLInterface->SetDepthBias(0.0f);
    g_pMGameGLInterface->setViewport(&rect);
    g_pMGameGLInterface->SetProjection(0x3555, 1.0f, 4000.0f);
    g_lpActMan->DrawChildren();
    if (g_lpActMan->GetAction(eACTID_PAUSESCREEN) != NULL) {
        switch (pass) {
        case 0:
        case 8:
        case 0x13: {
            PushIdentityMatrix();
            TranslateCoord(&this->eye.x);
            RotateCoord(this->angles, 0);
            LookAt(&this->target.x, origin, 0);
            LightSettings light = *g_lightStack.currentPart;
            light.lightDirection1.x = 0.0f;
            light.lightDirection1.y = 0.0f;
            light.lightDirection1.z = 1.0f;
            light.fogEnable = FALSE;
            light.lightColour = 0xFFFFFF;
            light.ambient = 0xFFFFFF;
            g_lightStack.PushPart();
            g_lightStack.SetPart(&light);
            g_lightStack.ApplyPartLights(FALSE);
            // save the fog state: enable, mode, start, end and density (consecutive), and colour
            DWORD fog[6];
            memcpy(fog, &D3D__RenderState[D3DRS_FOGENABLE], 5 * sizeof(DWORD));
            fog[5] = D3D__RenderState[D3DRS_FOGCOLOR];
            for (UINT i = 0; i < 23; i++) {
                if (this->stagePieces[i] != NULL) {
                    DWORD colour = PieceColour(i);
                    if (colour) {
                        g_pMGameGLInterface->SetFogColour(colour);
                        g_pMGameGLInterface->SetFogTable(*(DWORD *)&PIECE_FOG_START, *(DWORD *)&PIECE_FOG_END, 1.0f);
                        g_pMGameGLInterface->setFogEnable(TRUE);
                    }
                    this->stagePieces[i]->Draw(NULL, 0.0f);
                    if (colour) {
                        g_pMGameGLInterface->setFogEnable(g_fogEnable);
                        g_pMGameGLInterface->SetFogColour(fog[5]);
                        memcpy(&D3D__RenderState[D3DRS_FOGTABLEMODE], fog + 1, 4 * sizeof(DWORD));
                    }
                }
                if (this->stageNames[i] != NULL) {
                    PushMatrix();
                    TransformVertex(&projected.x, (float *)&this->stagePieces[i]->meshes->nodeMatrix);
                    g_pMGameGLInterface->ProjectToScreen(screen, &projected);
                    PopMatrix();
                    PushIdentityMatrix();
                    TranslateCoord(&this->offset.x);
                    TranslateX(screen[0] * 0.1f);
                    TranslateY(screen[1] * -0.1f);
                    this->stageNames[i]->Draw(NULL, 0.0f);
                    PopMatrix();
                }
            }
            g_lightStack.PopPart();
            PopMatrix();
            NetGhostCityCounts();   // how many players are in each stage
            g_pMGameGLInterface->SetDepthBias(0.0f);
            break;
        }
        case 7:
            this->m_fZ = 5.0f;
            break;
        }
    }
}

void CCityMap::Exec0Default() {
    if (g_lpActMan->GetAction(eACTID_PAUSESCREEN) == NULL && this != NULL) {
        this->SetDelete(this);
        this->SetDeleteChild(this->m_lpChild);
    }
}

extern D3DVECTOR g_cityMapTarget;
