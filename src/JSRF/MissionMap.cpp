/* Map screen object 0x001118F0-0x00113C3D: the stage map of a mission (CMissionMap, vtable
   0x1D27C8, constructor 0x111DF0 with EH handler 0x189DEB) and three panels of the 0x1167
   object (CSoulCounters, CStageCounters, CPinPanel; constructors with handlers 0x189E08,
   0x189E3E, 0x189E58). Each class puts its scalar deleting destructor after its last
   function (0x1120F0, 0x113020, 0x1136E0, 0x113C20).
   Edges: the previous object ends with the window CPauseWindow (0x110EE0-0x1118EF). The
   scalar deleting destructor at 0x113C20 calls CPinPanel's destructor, so it belongs here;
   the next object starts at 0x113C40 (CPauseMap's destructor, handler 0x189E78).
   CPinPanel's Exec0Default (vtable slot 1 points at 0x113CD0, CPauseMap's) was folded
   by the linker, so it has no bytes here and is defined last, unclaimed.
   Compiler quirk: the destructor of CMissionMap is emitted after the other functions in
   our build, which is why match.py reports the unit as disordered. */
#include "MissionMap.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "Files.hpp"

// Address: 0x00111DF0
// Status: matching
// Each angle of the table is read into a float local ahead of its conversion: the copy leaves no code, but an entry
// in the compiler's list, and with the three of them the first 81 entries, which are scheduled together, end at the
// store of the map, so its test stays behind it.
// Loads the map of the stage, its pins and (for kind 4 maps) the route.
CMissionMap::CMissionMap(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD stageId) : CDrawBase(lpParent, ActID, ActFlag) {
    this->stageId = stageId;
    this->file = *(WORD *)((BYTE *)&this->stageId + 2);
    UINT stage16 = this->stageId & 0xFFFF;
    this->stageNumber = StageIndex(stageId);
    this->map = NULL;
    MissionStats out;
    FillPauseSummary(&out);
    this->settings = out.pauseOptions;
    int n = StageIndex(this->stageId);
    this->position.x = g_stageCameraPositions[n].x;
    this->position.y = g_stageCameraPositions[n].y;
    this->position.z = g_stageCameraPositions[n].z;
    this->target.x = g_stageCameraTargets[n].x;
    this->target.y = g_stageCameraTargets[n].y;
    this->target.z = g_stageCameraTargets[n].z;
    float x = g_stageCameraAngles[n].x;
    this->angles[0] = (int)(x * (65536.0f / 360.0f));
    float y = g_stageCameraAngles[n].y;
    this->angles[1] = (int)(y * (65536.0f / 360.0f));
    float z = g_stageCameraAngles[n].z;
    this->angles[2] = (int)(z * (65536.0f / 360.0f));
    this->offset.x = -32.0f;
    this->offset.y = 24.0f;
    this->offset.z = 42.0f;
    this->state = 0;
    this->spare_MAYBE = 0;
    this->map = (Progress *)FileGet(eFILETYPE_MAP, this->file, 1, stage16 + 2);
    if (this->map != NULL) {
        this->map->flags &= ~1;
        this->map->flags |= 1;
    }
    for (int i = 0; i < 12; i++) {
        this->sprites[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, i + 0x6C);
        this->sprites[i]->flags &= ~1;
        this->sprites[i]->flags |= 1;
    }
    for (int i = 12; i < 35; i++) {
        this->sprites[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, i + 0xB2);
        if (this->sprites[i] != NULL) {
            this->sprites[i]->flags &= ~1;
            this->sprites[i]->flags |= 1;
        }
    }
    UINT number = this->stageNumber;
    PauseOptions * settings = this->settings;
    this->m_dwZSort = 0x16;
    this->scale = (1.0f - ((g_stageCameraPositions[2].z - g_stageCameraTargets[2].z) - (g_stageCameraPositions[number].z - g_stageCameraTargets[number].z)) * 0.014f) * 0.7f;
    this->hasPath = 0;
    this->frame = 0;
    this->pathCount = 0;
    this->pathIndex = 0;
    this->path = NULL;
    if (settings != NULL) {
        for (UINT i = 0; i < this->settings->mapObjectCnt; i++) {
            if (settings->mapObjects[i].type == 4) {
                this->hasPath = 1;
                this->pathCount = g_stagePathCounts[number];
                this->path = (D3DVECTOR *)FileGet(eFILETYPE_MAP, this->file, 3, stage16 + 1);
                break;
            }
        }
    }
}

// Address: 0x001118F0
// Status: matching
CMissionMap::~CMissionMap() {
}

// Address: 0x00111900
// Status: matching
// Same shape as CPauseMap::DrawTagMarkers: a plain mark loop, the test after it rereads
// GMarkCnt, and v at function scope (a block-scope v lets VC7 keep tag->data in a register).
// Draws the map marker of every tag that still has an unpainted mark.
void CMissionMap::DrawTagMarkers() {
    D3DVECTOR v;
    if (this->settings->showPauseIntro != 6) {
        CSysTagManagerChild * tag = g_lpTagManager.getTagList();
        if (tag != NULL) do {
            if (tag->active != 0) {
                UINT total = tag->GMarkCnt;
                UINT painted;
                for (painted = 0; painted < total; painted++) {
                    if ((tag->frontTagState & (7 << (painted * 3))) == (7 << (painted * 3))) break;
                }
                if (painted < tag->GMarkCnt) {
                    PushMatrix();
                    v.x = tag->data->position.x * 0.01f;
                    v.y = tag->data->position.y * 0.01f;
                    v.z = tag->data->position.z * 0.01f;
                    SetTranslateTransformedCoord(&v.x);
                    Scale(this->scale, this->scale, this->scale);
                    if (this->sprites[0] != NULL) this->sprites[0]->Draw(NULL, 0.0f);
                    PopMatrix();
                }
            }
            tag = tag->next;
        } while (tag != NULL);
    }
}

// Address: 0x00111A00
// Status: matching
// Draws the sprite of every entry of every talk character at its matrix.
void CMissionMap::DrawTalkMarkers() {
    for (TalkCharacterNode * character = (TalkCharacterNode *)((LanguageGetter *)&g_talkRegistry)->GetFirstDWORDMember();
         character != NULL; character = character->next) {
        UINT i = 0;
        if (character->entryCount > 0) {
            int offset = 0;
            do {
                PushMatrix();
                Scale(0.01f, 0.01f, 0.01f);
                MultiMatrix((float *)((BYTE *)character->entries + 8 + offset));
                Scale(this->scale, this->scale, this->scale);
                if (this->sprites[7] != NULL) this->sprites[7]->Draw(NULL, 0.0f);
                PopMatrix();
                i++;
                offset += 0x48;
            } while (i < character->entryCount);
        }
    }
}

// Address: 0x00111A90
// Status: matching
// Draws the ball marker at the position of the ball spawner (kind 7).
void CMissionMap::DrawBallMarker() {
    if (this->settings->showPauseIntro == 7) {
        D3DVECTOR v;
        if (g_CarriedBall.GetPosition(&v)) {
            PushMatrix();
            v.x = v.x * 0.01f;
            v.y = v.y * 0.01f;
            v.z = v.z * 0.01f;
            SetTranslateTransformedCoord(&v.x);
            Scale(this->scale, this->scale, this->scale);
            if (this->sprites[6] != NULL) this->sprites[6]->Draw(NULL, 0.0f);
            PopMatrix();
        }
    }
}

// Address: 0x00111B30
// Status: matching
// Draws the marker of the target of the race (kinds 4 and 0xC).
void CMissionMap::DrawTargetMarker() {
    if (this->settings->showPauseIntro == 4 || this->settings->showPauseIntro == 0xC) {
        D3DVECTOR v;
        if (CurrentFlagPosition(&v)) {
            PushMatrix();
            v.x = v.x * 0.01f;
            v.y = v.y * 0.01f;
            v.z = v.z * 0.01f;
            SetTranslateTransformedCoord(&v.x);
            Scale(this->scale, this->scale, this->scale);
            if (this->sprites[5] != NULL) this->sprites[5]->Draw(NULL, 0.0f);
            PopMatrix();
        }
    }
}

// Address: 0x00111BD0
// Status: matching
// Symbol: ?HeadingBetween@CMissionMap@@QAEHPAM0@Z
// The heading from one point to another, in 16-bit angles.
int CMissionMap::HeadingBetween(float * from, float * to) {
    float d[3];
    d[0] = to[0] - from[0];
    d[2] = to[2] - from[2];
    return ATan(d[0], d[2]);
}

// Address: 0x00111C10
// Status: matching
// Steps the animation of the route: a new point every six frames.
void CMissionMap::StepPath() {
    if (this->hasPath != 0 && this->path != NULL) {
        if (++this->frame >= 6) {
            this->frame = 0;
            this->pathIndex++;
            if (this->pathIndex >= this->pathCount) this->pathIndex = 0;
        }
    }
}

// Address: 0x00111C60
// Status: matching
// Draws the route up to the current point, and an arrow towards the next one.
void CMissionMap::DrawPath() {
    if (this->hasPath != 0 && this->path != NULL) {
        PushMatrix();
        if (this->map != NULL) TranslateTransformed(this->map->meshes[1].nodeMatrix.m);
        g_pMGameGLInterface->SetDepthBias(0.0f);
        for (int i = 0; i < this->pathIndex - 1; i++) {
            PushMatrix();
            SetTranslateTransformedCoord(&this->path[i].x);
            float s = this->scale * 1.5f;
            Scale(s, s, s);
            if (this->sprites[8] != NULL) this->sprites[8]->Draw(NULL, 0.0f);
            PopMatrix();
        }
        int next = this->pathIndex + 1;
        if (next >= this->pathCount) next = 0;
        float d[3];
        d[0] = this->path[next].x - this->path[this->pathIndex].x;
        d[2] = this->path[next].z - this->path[this->pathIndex].z;
        int angle = ATan(d[0], d[2]);
        if (this->sprites[4] != NULL) {
            PushMatrix();
            SetTranslateTransformedCoord(&this->path[this->pathIndex].x);
            RotateY(angle + 0x8000);
            float s = this->scale * 0.7f;
            Scale(s, s, s);
            this->sprites[4]->Draw(NULL, 0.0f);
            PopMatrix();
        }
        PopMatrix();
    }
}

// The event state draws as the default one (a body the linker folded).
inline void CMissionMap::DrawListEvent(unsigned pass) {
    DrawListDefault(pass);
}

// Address: 0x00111DE0
// Status: matching
void CMissionMap::SetState(int state) {
    this->state = state;
}

// Address: 0x001120F0
// Status: matching
// Symbol: ??_GCMissionMap@@UAEPAXI@Z
// Compiler-generated scalar deleting destructor.

extern D3DVECTOR g_stageCameraTargets[23];

extern D3DVECTOR g_stageCameraPositions[23];

extern D3DVECTOR g_stageCameraAngles[23];

extern int g_stagePathCounts[48];
