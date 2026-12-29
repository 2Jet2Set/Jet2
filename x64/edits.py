"""Small changes to Jet2's sources, by file. Each (old, new) must match exactly once, so the build stops if upstream
changes the text. Applied to build/src by build.py. Whole functions go in x64/<path>, changes for every file in
build.py's X64_REWRITES.
"""

EDITS = {
    # Combo levels go up to 8 but the table has 8 rows. The Xbox read { 8, 16 } from whatever came next.
    'JSRF/Player/PlayerCombo.hpp': [('extern int comboMultipliers[8][2];', 'extern int comboMultipliers[9][2];')],
    'JSRF/Player/PlayerCombo.cpp': [(
        'int comboMultipliers[8][2] = { { 1, 1 }, { 2, 2 }, { 4, 4 }, { 8, 8 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 } };',
        'int comboMultipliers[9][2] = { { 1, 1 }, { 2, 2 }, { 4, 4 }, { 8, 8 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 }, { 8, 0x10 } };')],
    # The first trick of a grind indexes two adjacent tables of six by side and character (0 to 5), so make them one
    # table. g_missionSpawnFuncs likewise needs a 29th entry for kind 28, a flock's birds
    # (src/JSRF/Stage/CStageObjectSet.cpp).
    'JSRF/Mission/MissionObjectManager.hpp': [
        ('extern MissionSpawnFunc g_missionSpawnFuncs[0x1c];', 'extern MissionSpawnFunc g_missionSpawnFuncs[0x1d];')],
    'JSRF/Player/PlayerStateTables.hpp': [(
        'extern UINT g_comboSideAnimations_MAYBE[6];', 'extern UINT g_comboSideAnimations_MAYBE[12];')],
    'JSRF/Player/PlayerStateTables.cpp': [(
        'UINT g_comboSideAnimations_MAYBE[6] = { 0x19, 0x1a, 0x21, 0x22, 0x29, 0x2a };',
        'UINT g_comboSideAnimations_MAYBE[12] = { 0x19, 0x1a, 0x21, 0x22, 0x29, 0x2a, 0x31, 0x32, 0x39, 0x3a, 0x41, 0x42 };')],
    # Original bug: the sun shone through walls. Each piece of the line to the sun was tested from its box's smallest
    # corner to its largest, which is only the real line when the sun is ahead on all three axes.
    'JSRF/Effect/CLensFlare.cpp': [(
        '			if (g_collisionManager.TraceSegment(&query->results, &query->bounds.min, &query->bounds.max, &out, 0xFFFF, -1)) {',
        '''			D3DVECTOR from = query->bounds.min, to = query->bounds.max;
			if (this->sunPosition.x < this->cameraPosition.x) from.x = query->bounds.max.x, to.x = query->bounds.min.x;
			if (this->sunPosition.y < this->cameraPosition.y) from.y = query->bounds.max.y, to.y = query->bounds.min.y;
			if (this->sunPosition.z < this->cameraPosition.z) from.z = query->bounds.max.z, to.z = query->bounds.min.z;
			if (g_collisionManager.TraceSegment(&query->results, &from, &to, &out, 0xFFFF, -1)) {''')],
    # Getters the Xbox's linker folded into another class's. That body reads the wrong offset on x64, where the vtable
    # pointer is larger.
    'JSRF/Mission/CTalkRegistry.hpp': [('	TalkCharacterNode * GetCharacters();   // the body is CCarriedBall::GetFirstDWORDMember\'s, folded with it',
                                        '	TalkCharacterNode * GetCharacters() { return this->characters; }')],
    'JSRF/Mission/RacePathManager.hpp': [('	StageCollisions * GetCollisions();   // the body is CCarriedBall::GetSecondDWORDMember\'s, folded with it',
                                          '	StageCollisions * GetCollisions() { return this->collisions; }'),
                                         # reads 0x0C on the Xbox, after CSaveData's vtable pointer
                                         ("	StageRails * GetRails();             // the body is CSaveData::GetSpawnPosIndex's, folded with it",
                                          '	StageRails * GetRails() { return this->fileRails; }')],
    # second DWORD of g_Language (videoMode)
    'JSRF/Files/Language.hpp': [("	UINT GetId_MAYBE(); // the body is CCarriedBall::GetFirstDWORDMember's, folded with it",
                                 '	UINT GetId_MAYBE() { return ((UINT *)this)[1]; }'),
                                # the language set in the launcher (host/window.cpp HostLanguage), else English
                                ('extern const int g_videoModeByStandard[4]; // by video standard: 2 for PAL, else 0',
                                 'extern const int g_videoModeByStandard[4]; // by video standard: 2 for PAL, else 0\nextern "C" int HostLanguage(void);\n'
                                 '#include "Europe.hpp"   // a European disc\'s texts'),
                                ('	Language() : id(eLANGUAGE_EN), reserved_MAYBE(0) {',
                                 '	Language() : id((eLANGUAGE)HostLanguage()), reserved_MAYBE(0) {')],
    # clang miscompiles casting a 32-bit base pointer straight to a class whose base isn't at offset 0 (CActBase,
    # CPathNode). Go through a native pointer.
    'JSRF/Mission/CObjectiveTarget.cpp': [('				member = (CObjectiveTarget *)member->next;',
                                           '				member = (CObjectiveTarget *)(CPathNode *)member->next;')],
    'JSRF/Effect/ShadowVolumes.cpp': [('			node = static_cast<CPathThrower_MAYBE *>(node->next);',
                                       '			node = static_cast<CPathThrower_MAYBE *>((CPathNode *)node->next);')],
    # ADXPD_GetNumBlk is also called on an ADXB (ADXSJD_GetBlkSmpl) and reads 0x10 for both. pd must be 32 bits to
    # keep smplblk there, or no ADX stream plays.
    'CRI/cri_adxb.h': [('	void *pd;', '	void * __ptr32 pd;')],
    # This record is copied whole into a SoundBlock whose directSound is a DWORD. x64rewrite.py misses the pointer in
    # the LPDIRECTSOUND typedef. If it is 8 bytes there are no sound effects.
    'MUSASHI/SoundSystemFactory.hpp': [('	LPDIRECTSOUND directSound; // 0x08', '	IDirectSound * directSound; // 0x08')],
    # Original bug: GetVolumeFraction never sets its result on success. VC7 happened to return something non-negative.
    'MUSASHI/CSoundBuffer.cpp': [
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;',
         '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;'),
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;',
                                  '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;')],
    'MUSASHI/CStreamSound.cpp': [
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;',
         '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;'),
        ('\tHRESULT hr;\n\tif (this->stream != NULL) {\n\t\tif (position != NULL) {\n\t\t\tUINT index = 0;',
         '\tHRESULT hr = S_OK;\n\tif (this->stream != NULL) {\n\t\tif (position != NULL) {\n\t\t\tUINT index = 0;'),
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;',
                                  '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;')],
    'MUSASHI/CSoundBuffer.hpp': [
        ('GetVolumeFractionInline(int * out) {\n\t\tHRESULT hr;',
         'GetVolumeFractionInline(int * out) {\n\t\tHRESULT hr = S_OK;'),
        ('	LPDIRECTSOUND  directSound;  // 0x008', '	IDirectSound *  directSound;  // 0x008')],
    # 32-bit view of a native float * (g_lpMatrixStackHead). The upper half is zero.
    'MUSASHI/MMatrix.cpp': [
        ('	g_MMatrixExport.m_lplpCurrentMatrix = g_lplpCurrentMatrix;', '	g_MMatrixExport.m_lplpCurrentMatrix = (float * __ptr32 *)g_lplpCurrentMatrix;'),
        ('			g_lplpCurrentMatrix = lpState->m_lplpCurrentMatrix;', '			g_lplpCurrentMatrix = (float * *)lpState->m_lplpCurrentMatrix;'),
    ],
    # Pointer members whose address is taken in ways x64/ptr32_fixes.py doesn't cover. BeginReadFromPath keeps the
    # address and writes it when the read is done.
    'JSRF/Files/FileManager.hpp': [
        ('BOOL BeginReadFromPath(char * filePath, void ** buf);', 'BOOL BeginReadFromPath(char * filePath, void * __ptr32 * buf);'),
        # other players' voices are counted after our own (OtherVoice, Sound/NetSounds.cpp)
        ('	UINT playerSoundUsers[24]; // 0x1FC, by player\n',
         '	UINT playerSoundUsers[48];\n	static UINT VoiceUser(UINT id) { return (id & 0xFF) + (id >> 16 ? 24 : 0); }\n'),
    ],
    'JSRF/Files/FileTypeReaders.cpp': [
        ('	for (int i = 0; i < 0x18; i++) {\n		this->playerSoundUsers[i] = 0;', '	for (int i = 0; i < 48; i++) {\n		this->playerSoundUsers[i] = 0;'),
        ('BOOL FileManager::BeginReadFromPath(char * filePath, void ** buf) {',
         'BOOL FileManager::BeginReadFromPath(char * filePath, void * __ptr32 * buf) {'),
        # files read from the cache need the size too (HostTalkEventLanguage)
        ('					readSize = GetFileSize(file, NULL);\n', '					readSize = this->fileSize = GetFileSize(file, NULL);\n'),
    ],
    'MUSASHI/CAlertableThread.cpp': [
        ('			hr = MakeNamedEvent(0, 1, 1, 0, (void * *)&this->lock, NULL);',
         '			void * lockOut = NULL;\n			hr = MakeNamedEvent(0, 1, 1, 0, &lockOut, NULL);\n			this->lock = (CEventGroup *)lockOut;'),
        ('					SafeRelease((void * *)&this->lock);', '					SafeRelease(&lockOut);\n					this->lock = NULL;'),
    ],
    # The frame's collision buffers were sized for four players with no bounds checks, and 20 players on a start line
    # overflowed them. 8 times the room (32 for collider results), and counts that stop at the end (ColiCount in
    # CSysColiManager.hpp).
    'JSRF/Stage/CSysColiManager.hpp': [
        ('\n\tUINT                         stageResultCnt;               // 0x38\n', '\n\tColiCount<12000> stageResultCnt;               // 0x38\n'),
        ('\n\tUINT                         stageGrindPathResultCnt;      // 0x3C\n', '\n\tColiCount<4800> stageGrindPathResultCnt;      // 0x3C\n'),
        ('\n\tUINT                         objectResultCnt;              // 0x40\n', '\n\tColiCount<4800> objectResultCnt;              // 0x40\n'),
        ('\n\tUINT                         objectGrindPathResultCnt;     // 0x44\n', '\n\tColiCount<4800> objectGrindPathResultCnt;     // 0x44\n'),
        ('\n\tUINT                         colliderResultCnt;            // 0x58\n', '\n\tColiCount<32000> colliderResultCnt;            // 0x58\n'),
        ('\n\tUINT                         stageTraceCnt;                // 0x60\n', '\n\tColiCount<4800> stageTraceCnt;                // 0x60\n'),
        ('\n\tUINT                         grindPathTraceCnt;            // 0x64\n', '\n\tColiCount<4800> grindPathTraceCnt;            // 0x64\n'),
        ('\n\tUINT                         objectTraceCnt;               // 0x68\n', '\n\tColiCount<4800> objectTraceCnt;               // 0x68\n'),
        ('\n\tUINT                         objectGrindPathTraceCnt;      // 0x6C\n', '\n\tColiCount<4800> objectGrindPathTraceCnt;      // 0x6C\n'),
        ('struct CSysColiManager {\n', "// A count that stops at the buffer's last element, so extra results overwrite it instead of running past the end\ntemplate <unsigned MOST> struct ColiCount {\n\tUINT n;\n\toperator UINT() const { return n; }\n\tColiCount & operator=(UINT value) { n = value; return *this; }\n\tvoid operator++(int) { if (n < MOST - 1) n++; }\n};\n\nstruct CSysColiManager {\n"),
    ],
    'JSRF/Stage/CSysColiManager.cpp': [
        ('new StageCollisionQueryResult[1500]', 'new StageCollisionQueryResult[12000]'),
        ('new ObjectCollisionTriangle[600]', 'new ObjectCollisionTriangle[4800]'),
        ('new ObjectGrindPathEntry[600]', 'new ObjectGrindPathEntry[4800]'),
        ('new SegmentStageHit[600]', 'new SegmentStageHit[4800]'),
        ('new GrindPathHit[600]', 'new GrindPathHit[4800]'),
        ('new SegmentObjectHit[600]', 'new SegmentObjectHit[4800]'),
        ('new ObjectGrindPathHit[600]', 'new ObjectGrindPathHit[4800]'),
        ('new ColliderResult[1000]', 'new ColliderResult[32000]'),
        # tick rate: registration and collider offsets for classes that run every tick
        ('void CSysColiManager::registerStageCollisions(CollisionsEntry * ent) {\n',
         'void CSysColiManager::registerStageCollisions(CollisionsEntry * ent) {\n\tif (!g_tick60) return;   // registered once per 60 Hz frame (Core/TickRate.hpp)\n'),
        ('void CSysColiManager::registerStageGrindPath(GrindPathEntry * ent) {\n',
         'void CSysColiManager::registerStageGrindPath(GrindPathEntry * ent) {\n\tif (!g_tick60) return;   // registered once per 60 Hz frame (Core/TickRate.hpp)\n'),
        ('void CSysColiManager::registerObjectCollisions(ObjectCollisionEntry * ent) {\n',
         'void CSysColiManager::registerObjectCollisions(ObjectCollisionEntry * ent) {\n\tif (!g_tick60) return;   // registered once per 60 Hz frame (Core/TickRate.hpp)\n'),
        ('#include "CSysColiManager.hpp"\n',
         '#include "CSysColiManager.hpp"\n#include "../Core/TickRate.hpp"\n'),
        ('\t\tvDiff(&u->offset, (D3DVECTOR *)u, &previous);\n',
         '\t\tvDiff(&u->offset, (D3DVECTOR *)u, &previous);\n\t\tif (g_colliderStep != 1.0f) u->offset.x /= g_colliderStep, u->offset.y /= g_colliderStep, u->offset.z /= g_colliderStep;   // frame units (Core/TickRate.hpp)\n'),
        ('\t\tvDiff(&u->offset, &u->from, &previous);\n',
         '\t\tvDiff(&u->offset, &u->from, &previous);\n\t\tif (g_colliderStep != 1.0f) u->offset.x /= g_colliderStep, u->offset.y /= g_colliderStep, u->offset.z /= g_colliderStep;   // frame units (Core/TickRate.hpp)\n'),
        # Original bug: this compared the bytes of the pointer `to` instead of the point, so being pushed through a
        # wall gave a different result on every machine
        ('						vDiff(&delta, (D3DVECTOR *)&to, &hit);\n						if (vDot(&delta, (D3DVECTOR *)&plane->normal) < 0.0f) {\n							depths[0] = dTo + radius;\n						} else {\n							depths[0] = dFrom + radius;\n						}\n						goto stageHit;',
         '						vDiff(&delta, to, &hit);\n						if (vDot(&delta, (D3DVECTOR *)&plane->normal) < 0.0f) {\n							depths[0] = dTo + radius;\n						} else {\n							depths[0] = dFrom + radius;\n						}\n						goto stageHit;'),
        ('						vDiff(&delta, (D3DVECTOR *)&to, &hit);\n						if (vDot(&delta, (D3DVECTOR *)&plane->normal) < 0.0f) {\n							depths[0] = dTo + radius;\n						} else {\n							depths[0] = dFrom + radius;\n						}\n						goto objectHit;',
         '						vDiff(&delta, to, &hit);\n						if (vDot(&delta, (D3DVECTOR *)&plane->normal) < 0.0f) {\n							depths[0] = dTo + radius;\n						} else {\n							depths[0] = dFrom + radius;\n						}\n						goto objectHit;'),
        ('inline BOOL SameEntries(GrindPath * * a, GrindPath * * b, UINT count) {',
         'inline BOOL SameEntries(GrindPath * __ptr32 * a, GrindPath * __ptr32 * b, UINT count) {'),
    ],
    # 32-bit view of a native float * (g_lpMatrixStackHead). The upper half is zero.
    'MUSASHI/DeviceLights.cpp': [
        ('	g_worldMatrixPtr = this->m_lplpMMatrixCurrentMatrix;', '	g_worldMatrixPtr = (float * *)this->m_lplpMMatrixCurrentMatrix;'),
        # far plane, for drawing and visibility tests
        ('#include "fold_DeviceLights.h"\n', '#include "fold_DeviceLights.h"\n#include "../JSRF/Core/DrawDistance.hpp"\n'),
        ('	this->nearZ = nearZ;\n	this->fieldOfView = angle;', '	farZ *= DrawFarScale();\n	this->nearZ = nearZ;\n	this->fieldOfView = angle;'),
    ],
    'JSRF/Files/EventFiles.cpp': [
        ('	if (info->lookModelCnts[kind] > 0) {\n		Progress ** models;', '	if (info->lookModelCnts[kind] > 0) {\n		Progress * __ptr32 * models;'),
    ],
    # The original reuses the last frame's buffer after the last logo (logoIndex 5). Do it on purpose.
    'JSRF/Menu/Opening.cpp': [
        ('	const void * logoBuf;\n	switch (logoIndex) {', '	const void * logoBuf = legalLogoBufs[this->language];\n	switch (logoIndex) {'),
    ],
    # the first word of a file entry, a 32-bit pointer
    'JSRF/Core/CBatchBuffer.hpp': [
        ('MeshDescription ** meshSlot', 'MeshDescription * __ptr32 * meshSlot'),
    ],
    'JSRF/Core/CBatchBuffer.cpp': [
        ('MeshDescription ** meshSlot', 'MeshDescription * __ptr32 * meshSlot'),
    ],
    'JSRF/Files/FileManager.cpp': [
        ('(MeshDescription **)&mesh->first);', '(MeshDescription * __ptr32 *)&mesh->first);'),
    ],
    'MUSASHI/Thread.cpp': [('			hr = MakeEvent(1, 1, &this->doneEvent, NULL);', '			hr = MakeEvent(1, 1, OUTP() * &this->doneEvent, NULL);')],
    'JSRF/Effect/SkinShaders.cpp': [('		source->CreateList(modelCount, 1, device);', '		source->CreateList(modelCount, 1, OUTP() * device);')],

    # Draw distance: every fade and cull distance is times DrawScale() (src/JSRF/Core/DrawDistance.hpp). Not scaled:
    # distances that affect gameplay (off-screen enemies, 0x1000000, and effect sequences past 300).
    #
    # Visibility regions: draw the stage's lists plus anything in sight that they miss (MarkSeen). Game logic uses
    # only the lists (g_regionsInSight). Draw none when the camera is in no region, like the original.
    #
    # Region hits: the buffer had room for 100 and no bounds check, which an online start line overflows. Now 4096 and
    # checked.
    'JSRF/Stage/CSysBoxRegionManager.hpp': [('operator new(sizeof(AreaHit) * 100)', 'operator new(sizeof(AreaHit) * 4096)')],
    'JSRF/Stage/CSysBoxRegionManager.cpp': [
        ('\t\t\tif (i < region->count) {\n\t\t\t\tregion->hits[region->hitCount].kind', '\t\t\tif (i < region->count && this->used < 4096) {\n\t\t\t\tregion->hits[region->hitCount].kind'),
    ],
    'JSRF/Files/StageBin.cpp': [
        ('#include <string.h>\n', '#include <string.h>\nvoid NetDoorsModel(struct StageBin * stage, struct ProgressNode * node, const void * textures);   // JSRF/Mission/NetDoors.cpp\nvoid NetDoorsHalls(struct StageBin * stage);\nvoid NetDoorsStageGone(struct StageBin * stage);\n#include "../Core/DrawDistance.hpp"\nunsigned g_regionsInSight[8];\nextern "C" void HostBackdrop(int on);\nextern "C" void HostSnowView(const float * view);   // host/snow.cpp\nextern "C" int HostFreeCam(void);\n'),
        # the parks' exits (JSRF/Mission/NetDoors.cpp) are cut out as models load and drawn after them
        ('\t\t\t\tif (mode != 0) {\n\t\t\t\t\tthis->models[model].progress->Create(',
         '\t\t\t\tNetDoorsModel(this, node, this->models[model].textures);\n\t\t\t\tif (mode != 0) {\n\t\t\t\t\tthis->models[model].progress->Create('),
        ('\tif (g_specularEnable != FALSE) {\n\t\tg_specularEnable = FALSE;\n\t\tg_pMGameGLInterface->setSpecularEnable(FALSE);\n\t}\n}\n\n// Address: 0x0006B8F0',
         '\tNetDoorsHalls(this);\n\tif (g_specularEnable != FALSE) {\n\t\tg_specularEnable = FALSE;\n\t\tg_pMGameGLInterface->setSpecularEnable(FALSE);\n\t}\n}\n\n// Address: 0x0006B8F0'),
        ('\tif (this->models != NULL) {\n\t\toperator delete(this->models);',
         '\tNetDoorsStageGone(this);\n\tif (this->models != NULL) {\n\t\toperator delete(this->models);'),
        # the free camera can be outside every region, so mark them all
        ('void CStageRegions::UpdateVisibleRegions(D3DVECTOR * position) {\n',
         'static void MarkAll(CStageRegions * regions) {\n'
         '\tfor (UINT r = 0; r < regions->visuals->count; r++)\n'
         '\t\tfor (UINT n = 0; n < ((StageVisual *)regions->visuals->regions.p)[r].visibleCount; n++) {\n'
         '\t\t\tUINT seen = ((UINT *)((StageVisual *)regions->visuals->regions.p)[r].visible.p)[n];\n'
         '\t\t\tregions->visible[seen >> 5] |= 1 << (seen & 0x1F);\n'
         '\t\t}\n'
         '}\n'
         '// Regions in sight from r but missing from its list\n'
         'static const struct { unsigned char regions; unsigned short listed; unsigned char from, seen; } s_seen[] = {\n'
         '#include "SeenRegions.inc"\n'
         '};\n'
         'static void MarkSeen(CStageRegions * regions, UINT r) {\n'
         '\tUINT listed = 0;\n'
         '\tfor (UINT n = 0; n < regions->visuals->count; n++) listed += ((StageVisual *)regions->visuals->regions.p)[n].visibleCount;\n'
         '\tfor (UINT k = 0; k < sizeof s_seen / sizeof *s_seen; k++)\n'
         '\t\tif (s_seen[k].from == r && s_seen[k].regions == regions->visuals->count && s_seen[k].listed == listed)\n'
         '\t\t\tregions->visible[s_seen[k].seen >> 5] |= 1 << (s_seen[k].seen & 0x1F);\n'
         '}\n'
         'void CStageRegions::UpdateVisibleRegions(D3DVECTOR * position) {\n'),
        ('\t\t\t}\n\t\t}\n\t}\n}\n\n#define REGIONS(visuals)', '\t\t\t}\n\t\t}\n\t}\n\tif (HostFreeCam()) MarkAll(this);\n}\n\n#define REGIONS(visuals)'),
        ('\t\tthis->visible[b] = 0;\n', '\t\tthis->visible[b] = 0;\n\t\tg_regionsInSight[b] = 0;\n'),
        ('\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n\t\t\t\treturn;\n',
         '\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n'
         '\t\t\t\tfor (int b = 0; b < 8; b++) g_regionsInSight[b] = this->visible[b];\n'
         '\t\t\t\tMarkSeen(this, i);\n'
         '\t\t\t\tif (HostFreeCam()) MarkAll(this);\n'
         '\t\t\t\treturn;\n'),
        ('\tStoreMatrix(matrix);\n\tmatrix[12] = 0.0f;', '\tStoreMatrix(matrix);\n\tfloat view[16];\n\tmemcpy(view, matrix, sizeof view);\n\tmatrix[12] = 0.0f;'),
        # the sky must not hide the farther draw distance (host/device.cpp)
        ('\tfor (k = 0; k < 5; k++) {\n\t\tif (this->progresses[this->animGroup][k] != NULL) {\n',
         '\tHostSnowView(view);\n\tHostBackdrop(1);\n\tfor (k = 0; k < 5; k++) {\n\t\tif (this->progresses[this->animGroup][k] != NULL) {\n'),
        ('this->animFrames[this->animGroup][k]);\n\t\t}\n\t}\n\tPopMatrix();\n',
         'this->animFrames[this->animGroup][k]);\n\t\t}\n\t}\n\tHostBackdrop(0);\n\tPopMatrix();\n'),
    ],
    # stage objects, cars, doors, shards, sparks: fade from 400 to 500
    'JSRF/Stage/StageObjectHelpers.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('		if (*out <= 400.0f) {', '		if (*out <= 400.0f * DrawScale()) {'),
        ('		if (*out < 500.0f) {', '		if (*out < 500.0f * DrawScale()) {'),
        ('		if (*out > 500.0f) {', '		if (*out > 500.0f * DrawScale()) {'),
        ('	float fade = 1.0f - (value - 400.0f) * 0.01f;', '	float fade = 1.0f - (value - 400.0f * DrawScale()) * (0.01f / DrawScale());'),
    ],
    # walkers, cops, enemies, birds, targets. Outlines go when the fade starts.
    'JSRF/Mission/CMissionGeometry.cpp': [
        ('#include "CMissionGeometry.hpp"\n', '#include "CMissionGeometry.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	float depth = position->z;\n	if (!(depth > farLimit)',
         '	float depth = position->z;\n	nearLimit *= DrawScale();\n	fadeStart *= DrawScale();\n	farLimit *= DrawScale();\n	if (!(depth > farLimit)'),
    ],
    # pickups, graffiti souls, tapes: fade from 450 to 500
    'JSRF/Player/CPlayer.cpp': [
        ('#include "CPlayer.hpp"\n', '#include "CPlayer.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	if (!(v.z > 500.0f)) {', '	if (!(v.z > 500.0f * DrawScale())) {'),
        ('			if (v.z < 450.0f) {', '			if (v.z < 450.0f * DrawScale()) {'),
        ('			*out = (500.0f - v.z) * 0.02f;', '			*out = (500.0f * DrawScale() - v.z) * (0.02f / DrawScale());'),
    ],
    # flags: fade from 300 to 400
    'JSRF/Files/CFlagListAllocated.cpp': [
        ('#include "CFlagListAllocated.hpp"\n', '#include "CFlagListAllocated.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	if (!(v.z > 400.0f)) {', '	if (!(v.z > 400.0f * DrawScale())) {'),
        ('			if (v.z < 300.0f) {', '			if (v.z < 300.0f * DrawScale()) {'),
        ('			*out = (400.0f - v.z) * 0.01f;', '			*out = (400.0f * DrawScale() - v.z) * (0.01f / DrawScale());'),
    ],
    # litter: fade from 300 to 400
    'JSRF/Effect/ScatterEffect.cpp': [
        ('#include "CScatterEffect_MAYBE.hpp"\n', '#include "CScatterEffect_MAYBE.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('			object->alphaOverride = (400.0f - this->cameraDistance) * 0.01f;',
         '			object->alphaOverride = (400.0f * DrawScale() - this->cameraDistance) * (0.01f / DrawScale());'),
        ('	if (depth < 400.0f) {', '	if (depth < 400.0f * DrawScale()) {'),
        ('				if (this->cameraDistance < 300.0f) {', '				if (this->cameraDistance < 300.0f * DrawScale()) {'),
    ],
    # effects up to 400, their second pass to 50
    'JSRF/Effect/CEffectList.cpp': [
        ('#include "CEffectList.hpp"\n', '#include "CEffectList.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('		if (element->cameraDistance < 400.0f) {', '		if (element->cameraDistance < 400.0f * DrawScale()) {'),
        ('		if (element->cameraDistance <= 400.0f && ', '		if (element->cameraDistance <= 400.0f * DrawScale() && '),
        ('element->cameraDistance <= 50.0f) {', 'element->cameraDistance <= 50.0f * DrawScale()) {'),
    ],
    # particles: fade from 800 to 1200
    'JSRF/Effect/CParticleSystem.cpp': [
        # startDelay counts 60 Hz frames, but this runs every draw (g_draw60, Core/TickRate.hpp)
        ('\tint angles[4];\n\tif (this->startDelay > 0) {\n\t\tthis->startDelay--;',
         '\tint angles[4];\n\tif (this->startDelay > 0) {\n\t\t{ extern BOOL g_draw60; if (g_draw60) this->startDelay--; }'),
        ('#include "../Musashi.hpp"\n', '#include "../Musashi.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	this->fadeNear = 800.0f;\n	this->fadeFar = 1200.0f;', '	this->fadeNear = 800.0f * DrawScale();\n	this->fadeFar = 1200.0f * DrawScale();'),
    ],
    # sprayers' outlines up to 600, in Draw and DrawEvent_MAYBE
    'JSRF/Graffiti/CSprayer.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('void CSprayer::Draw(unsigned phase) {\n\tSetTranslateTransformedCoord(&this->owner->position.x);\n\tRotateY(this->owner->angles.y + 0x8000);\n'
         '\tRotateX(this->owner->angles.x);\n\tRotateZ(this->owner->angles.z);\n\tswitch (phase) {\n\tcase 0: {\n\t\tProgress * model = this->model;\n'
         '\t\tTransformVertex(&this->position4.x, &model->secondMesh->sphere.x);\n\t\tif (this->position4.z < 600.0f) {',
         'void CSprayer::Draw(unsigned phase) {\n\tSetTranslateTransformedCoord(&this->owner->position.x);\n\tRotateY(this->owner->angles.y + 0x8000);\n'
         '\tRotateX(this->owner->angles.x);\n\tRotateZ(this->owner->angles.z);\n\tswitch (phase) {\n\tcase 0: {\n\t\tProgress * model = this->model;\n'
         '\t\tTransformVertex(&this->position4.x, &model->secondMesh->sphere.x);\n\t\tif (this->position4.z < 600.0f * DrawScale()) {'),
        ('\t\tif (this->position4.z < 600.0f) {', '\t\tif (this->position4.z < 600.0f * DrawScale()) {'),
    ],
    'JSRF/Graffiti/CSprayMember.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('void CSprayMember::DrawListDefault(unsigned phase) {\n\tswitch (phase) {\n\tcase 0: {\n\t\tProgress * model = this->model;\n'
         '\t\tmodel->Animate(this->pose, 0.0f);\n\t\tmodel->LoadMeshMatrix(0);\n'
         '\t\tTransformVertex(&this->sphere.x, &this->models[0]->secondMesh->sphere.x);\n\t\tif (this->sphere.z < 600.0f) {',
         'void CSprayMember::DrawListDefault(unsigned phase) {\n\tswitch (phase) {\n\tcase 0: {\n\t\tProgress * model = this->model;\n'
         '\t\tmodel->Animate(this->pose, 0.0f);\n\t\tmodel->LoadMeshMatrix(0);\n'
         '\t\tTransformVertex(&this->sphere.x, &this->models[0]->secondMesh->sphere.x);\n\t\tif (this->sphere.z < 600.0f * DrawScale()) {'),
        ('\t\tif (this->sphere.z < 600.0f) {', '\t\tif (this->sphere.z < 600.0f * DrawScale()) {'),
    ],
    # tag marks within 200
    'JSRF/Stage/CSysTagManager.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('			if (view->distance < 200.0f) {', '			if (view->distance < 200.0f * DrawScale()) {'),
    ],
    'JSRF/Actor/CStageCarObject.cpp': [
        ('#include "CStageCarObject.hpp"\n', '#include "CStageCarObject.hpp"\n#include "../Core/DrawDistance.hpp"\n'
                                             'extern unsigned g_regionsInSight[8];   // JSRF/Files/StageBin.cpp\n'),
        ('					if (dist < 200.0f) {', '					if (dist < 200.0f * DrawScale()) {'),
        # collision and sound follow the stage's lists, not what is drawn
        ('	case 1:\n		if (this->handle != -1 && g_stageRegions.IsRegionMarked(this->handle)) {',
         '	case 1:\n		if (this->handle != -1 && (g_regionsInSight[this->handle >> 5] >> (this->handle & 31) & 1)) {'),
    ],
    # Original bug: NT 3000 (YoyoB) uses Yoyo's voice file, and Yoyo went silent when NT 3000 was freed. Every disc
    # has pv_yoyob.dat, so give NT 3000 that as file 57.
    'JSRF/Files/PlayerFileLoaders.cpp': [
        ('UINT g_PlayerSoundFileMap[24] = { 0xb, 0xd, 0xc, 0xe, 0x11, 0x14, 0x13, 0x13,',
         'UINT g_PlayerSoundFileMap[24] = { 0xb, 0xd, 0xc, 0xe, 0x11, 0x14, 0x13, 57,'),
        # the next loops use this i after the for, which VC7 allowed
        ('		for (UINT i = 0; i < this->pendingCharacter->textureCount; i++) {',
         '		UINT i;\n		for (i = 0; i < this->pendingCharacter->textureCount; i++) {'),
        # readPlayer frees a .dat but keeps the address, and freePlayer could free it again after something else got
        # it. Online play hit this often.
        ('		VirtualFree(this->currentPlayerTempFileBuf, 0, MEM_RELEASE);\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPCMN;',
         '		VirtualFree(this->currentPlayerTempFileBuf, 0, MEM_RELEASE);\n		this->currentPlayerTempFileBuf = NULL;\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPCMN;'),
        # models with more than ten textures overflowed textureKeys
        ('								character->textureKeys[character->textureCount++] = g_textureSlots.ParseTexture(data);',
         '								if (character->textureCount < 10) character->textureKeys[character->textureCount++] = g_textureSlots.ParseTexture(data);'),
        # another player's model loads as character | k << 16 from A:\$net\k, without the cache
        ('		wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.bin", g_pczPlayerFileNameMap[this->characterId & 0xFF]);',
         '		if (this->characterId >> 16) wsprintf(pathBuf, "A:\\\\$net\\\\%u\\\\%s.bin", this->characterId >> 16, g_pczPlayerFileNameMap[this->characterId & 0xFF]);\n'
         '		else wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.bin", g_pczPlayerFileNameMap[this->characterId & 0xFF]);'),
        ('		wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.dat", g_pczPlayerFileNameMap[this->characterId & 0xFF]);',
         '		if (this->characterId >> 16) wsprintf(pathBuf, "A:\\\\$net\\\\%u\\\\%s.dat", this->characterId >> 16, g_pczPlayerFileNameMap[this->characterId & 0xFF]);\n'
         '		else wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.dat", g_pczPlayerFileNameMap[this->characterId & 0xFF]);'),
        ('		if ((ch->charId & 0xFF) == id) {', '		if (ch->charId < 0x10000 && (ch->charId & 0xFF) == id) {'),
        # and has the disc's voice, not our mod's. The game left pvFileId 0 when the voice was already loaded.
        ('extern UINT g_PlayerSoundFileMap[24];  // the sound effect file of each player\n',
         'extern UINT g_PlayerSoundFileMap[24];  // the sound effect file of each player\n'
         'UINT OtherVoice(UINT character);   // Sound/NetSounds.cpp\n'
         'static UINT VoiceFile(UINT id) { return id >> 16 ? OtherVoice(id & 0xFF) : g_PlayerSoundFileMap[id & 0xFF]; }\n'),
        ('		UINT charId = this->characterId & 0xFF;\n		if (this->playerSoundUsers[charId] > 0) {',
         '		UINT charId = VoiceUser(this->characterId);\n		this->pendingCharacter->charId = this->characterId;\n'
         '		this->pendingCharacter->pvFileId = VoiceFile(this->characterId);\n		if (this->playerSoundUsers[charId] > 0) {'),
        ('makeSoundEffectFilepath(g_PlayerSoundFileMap[charId]), &this->currentPlayerTempFileBuf)) {\n			return FALSE;\n		}\n'
         '		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_PARSEPV;\n	}\n',
         'makeSoundEffectFilepath(VoiceFile(this->characterId)), &this->currentPlayerTempFileBuf)) {\n'
         # a character whose voice file is missing goes without, or the game would stop with the disc error
         '			if (this->readAttempts > 60) this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_ADDTOLINKEDLIST;\n'
         '			return FALSE;\n		}\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_PARSEPV;\n	}\n'),
        ('makeSoundEffectFilepath(g_PlayerSoundFileMap[charId]), &this->currentPlayerTempFileBuf)) {\n			return FALSE;\n		}\n'
         '		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPV;\n',
         'makeSoundEffectFilepath(g_PlayerSoundFileMap[charId]), &this->currentPlayerTempFileBuf)) {\n'
         '			if (this->readAttempts > 60) {\n				this->pendingCharacter->pvFileId = g_PlayerSoundFileMap[charId];\n'
         '				this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_PARSEPV;\n			}\n'
         '			return FALSE;\n		}\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPV;\n'),
        ('		AddWavInfo(g_PlayerSoundFileMap[this->characterId & 0xFF], this->currentPlayerTempFileBuf);\n'
         '		virtualFree(this->currentPlayerTempFileBuf);\n		UINT charId = this->characterId & 0xFF;\n',
         '		AddWavInfo(VoiceFile(this->characterId), this->currentPlayerTempFileBuf);\n'
         '		virtualFree(this->currentPlayerTempFileBuf);\n		UINT charId = VoiceUser(this->characterId);\n'),
        ('		this->pendingCharacter->pvFileId = g_PlayerSoundFileMap[this->characterId & 0xFF];\n', ''),
        ('			UINT charId = this->pendingCharacter->charId;\n', '			UINT charId = VoiceUser(this->pendingCharacter->charId);\n'),
        ('			if (this->playerSoundUsers[this->pendingCharacter->charId] == 0) {', '			if (*users == 0) {'),
    ],
    'JSRF/Files/FileManagerPlayerGet.cpp': [
        ('		if ((ch->charId & 0xFF) == id && ch->current == 0) {', '		if (ch->charId < 0x10000 && (ch->charId & 0xFF) == id && ch->current == 0) {'),
        ('			UINT charId = this->pendingCharacter->charId & 0xFF;\n', '			UINT charId = VoiceUser(this->pendingCharacter->charId);\n'),
        ('			if (this->playerSoundUsers[this->pendingCharacter->charId & 0xFF] == 0) {', '			if (*users == 0) {'),
        ('			this->playerSoundUsers[ptr->charId & 0xFF]--;\n			if (this->playerSoundUsers[ptr->charId & 0xFF] == 0) {',
         '			if (--this->playerSoundUsers[VoiceUser(ptr->charId)] == 0) {'),
    ],
    # CRI's header declares these with different types than their definitions, which clang rejects
    'CRI/adx_sjd.c': [('#include "cri_ext.h"', '#define ADXSJD_Destroy ADXSJD_Destroy_declared\n#include "cri_ext.h"\n#undef ADXSJD_Destroy')],
    'CRI/lsc.c': [('#include "cri_lsc.h"', '#define LSC_Destroy LSC_Destroy_declared\n#include "cri_lsc.h"\n#undef LSC_Destroy')],
    'CRI/mw_rna.c': [('#include "cri_ext.h"', '#define mwRnaSetupSnd mwRnaSetupSnd_declared\n#include "cri_ext.h"\n#undef mwRnaSetupSnd')],
    # List heads are native pointers and next is 32 bits, so `SJUNI_CK **link` can't walk both. Track the last chunk
    # instead.
    'CRI/sj_uni.c': [
        ('	for (link = &sj->list[id]; *link != 0; link = &(*link)->next)\n		last = *link;',
         '	for (node = sj->list[id]; node != 0; node = node->next)\n		last = node;\n	link = 0;'),
        ('			*link = node;', '			if (last != 0)\n				last->next = node;\n			else\n				sj->list[id] = node;'),
    ],
    # SJUNI's vtable with 32-bit pointers in static data, which clang won't do from a cast
    'CRI/mw_snd.c': [
        ('unsigned long sjuni_class_MAYBE[16] = {\n	0x4b52414d, 0x63736c3a, 0x6a626f5f, 0, 0, 0, 0, (unsigned long)SJUNI_Destroy,\n'
         '	(unsigned long)SJUNI_GetUuid, (unsigned long)SJUNI_Reset, (unsigned long)SJUNI_GetChunk, (unsigned long)SJUNI_UngetChunk, (unsigned long)SJUNI_PutChunk, (unsigned long)SJUNI_GetNumData, (unsigned long)SJUNI_IsGetChunk, (unsigned long)SJUNI_EntryErrFunc\n',
         '#define P32V (void * __ptr32)\n'
         'void * __ptr32 sjuni_class_MAYBE[16] = {\n	P32V 0x4b52414d, P32V 0x63736c3a, P32V 0x6a626f5f, 0, 0, 0, 0, P32V SJUNI_Destroy,\n'
         '	P32V SJUNI_GetUuid, P32V SJUNI_Reset, P32V SJUNI_GetChunk, P32V SJUNI_UngetChunk, P32V SJUNI_PutChunk, P32V SJUNI_GetNumData, P32V SJUNI_IsGetChunk, P32V SJUNI_EntryErrFunc\n'),
    ],
    # Banks 57 (NT 3000's voice, above) and 60 to 83 (other players' voices, Sound/NetSounds.cpp) are ours
    'JSRF/Sound/SoundBankPlay.cpp': [
        ('		if ((g_bankRecordTables[id][index].flags & 0x10000) == 0) {',
         '		extern SoundBankRecord * BankRecords(UINT id);\n		if ((BankRecords(id)[index].flags & 0x10000) == 0) {'),
        ('CTrtSoundXbox::~CTrtSoundXbox() {\n', 'CTrtSoundXbox::~CTrtSoundXbox() {\n\textern void NetSoundsStop();\n\tNetSoundsStop();\n'),
    ],
    # The font's printf read its arguments off the stack, which only works on x86. Texture slot 500 means none, so
    # don't write past the table when full.
    'JSRF/Core/CTextureSlots.cpp': [
        ('			return node->slot;', '			return node->slot < 500 ? node->slot : -1;'),
        ('				this->slotUsed[node->slot] = FALSE;\n				g_pMGameGLInterface->freeOneOrAllOfSomeTextureArray(node->slot);',
         '				if (node->slot < 500) {\n					this->slotUsed[node->slot] = FALSE;\n					g_pMGameGLInterface->freeOneOrAllOfSomeTextureArray(node->slot);\n				}'),
    ],
    'MUSASHI/MGameGL.cpp': [
        ('	wvsprintfA(g_buf, fmt, (char *)((&fmt) + 1));',
         '	va_list arguments;\n	va_start(arguments, fmt);\n	wvsprintfA(g_buf, fmt, arguments);\n	va_end(arguments);'),
        # mods can name a material the node doesn't have (handle -1). Use a spare slot instead of writing before the
        # table.
        ('int __stdcall CMGameGL::setMaterial(UINT index) {',
         'static MaterialSlot s_spareMaterial;\n'
         'static MaterialSlot * Slot(UINT index) { return index < g_materialSlotCount ? &g_materialSlots[index] : &s_spareMaterial; }\n'
         'int __stdcall CMGameGL::setMaterial(UINT index) {'),
        ('	g_material = &g_materialSlots[index].material;\n	D3DDevice_SetMaterial(&g_materialSlots[index].material);',
         '	g_material = &Slot(index)->material;\n	D3DDevice_SetMaterial(&Slot(index)->material);'),
        ('	MaterialSlot * slot = &g_materialSlots[index];', '	MaterialSlot * slot = Slot(index);'),
        ('	D3DMATERIAL8 * m = &g_materialSlots[index].material;', '	D3DMATERIAL8 * m = &Slot(index)->material;'),
    ],
    # Clutch's ear was drawn with the other class's pixel shader, which lays the graffiti sheet over it
    'JSRF/Mission/CWeightedProgress_MAYBE.cpp': [
        ('		if (vertex->SelectShader() >= 0) {\n			if (!constantsSet) {\n				D3DVECTOR4 extra;',
         '		if (pixel == g_lpMusashi->pixelShaders[5]) pixel = g_lpMusashi->pixelShaders[1];\n'
         '		if (vertex->SelectShader() >= 0) {\n			if (!constantsSet) {\n				D3DVECTOR4 extra;'),
    ],
    # the map shows R from the menu sheet, not a PlayStation R2 (host/textures.cpp)
    'JSRF/Hud/SoulCounters.cpp': [
        ('#include "../Files/Files.hpp"\n', '#include "../Files/Files.hpp"\nextern "C" void HostPlainSheet(int plain);\n'),
        ('                    this->bonusSprite_MAYBE->Draw(this->animation3, this->frame3);',
         '                    HostPlainSheet(1);\n                    this->bonusSprite_MAYBE->Draw(this->animation3, this->frame3);\n                    HostPlainSheet(0);'),
    ],
    'JSRF/Hud/StageCounters.cpp': [
        ('#include "../Files/Files.hpp"\n', '#include "../Files/Files.hpp"\nextern "C" void HostPlainSheet(int plain);\n'),
        ('                this->bonusSprite_MAYBE->Draw(this->animation2, this->frame2);',
         '                HostPlainSheet(1);\n                this->bonusSprite_MAYBE->Draw(this->animation2, this->frame2);\n                HostPlainSheet(0);'),
    ],
    'JSRF/Player/PlayerPartSettings.cpp': [
        ('void CPlayer::die(int animation) {\n',
         'void CPlayer::die(int animation) {\n	extern void HostLog(const char * format, ...);\n'
         '	if (this->cameraActID > 0) HostLog("player: goes down at %.0f %.0f %.0f, %d health left", this->position.x, this->position.y, this->position.z, (int)this->stamina);\n'),
    ],
    'JSRF/Sound/TrtSoundXbox.cpp': [
        ('		this->entries = g_bankRecordTables[id];',
         '		extern SoundBankRecord * BankRecords(UINT id);\n		this->entries = BankRecords(id);'),
        ('\twsprintf(g_soundEffectFilepathBuf, "%s%s", g_soundEffectDir, g_pczSoundEffectFilenames[language][id]);',
         '\textern int VoiceOfOther(UINT id);\n\tint own = VoiceOfOther(id);\n'
         '\twsprintf(g_soundEffectFilepathBuf, "%s%s", own != id ? "A:\\\\$disc\\\\Media\\\\Sounds\\\\SE\\\\" : g_soundEffectDir, own == 57 ? "pv_yoyob.dat" : g_pczSoundEffectFilenames[language][own]);'),
        # other players' sounds too (Sound/NetSounds.cpp)
        ('\t\tthis->voices[id]->Release();\n', '\t\textern void NetSoundsRelease(UINT bank);\n\t\tNetSoundsRelease(id);\n\t\tthis->voices[id]->Release();\n'),
        ('BOOL PauseAllSounds(int paused) {\n', 'BOOL PauseAllSounds(int paused) {\n\textern void NetSoundsPause(BOOL paused);\n\tNetSoundsPause(paused);\n'),
        ('void StopAllSounds() {\n', 'void StopAllSounds() {\n\textern void NetSoundsStop();\n\tNetSoundsStop();\n'),
    ],
    # These advance animations while drawing, which now happens every tick. Frames step by g_drawStep, counters only
    # on g_draw60 (Core/TickRate.hpp).
    #
    # Also the online world's gangs in the graffiti menu (Hud/GangWar.cpp, Graffiti/NetGraffiti.cpp): cells, name, and
    # only your gang's graffiti.
    'JSRF/Graffiti/CGraffitiEditor.cpp': [
        # arrows and WASD act as the D-pad here (host/input.cpp HostCrossMenu)
        ('void CGraffitiEditor::Exec0Default() {\n', 'extern "C" void HostCrossMenu(void);\nvoid CGraffitiEditor::Exec0Default() {\n\tHostCrossMenu();\n'),
        ('\tstate = this->state;\n\tif (state == 3 || state == 0xC || state == 0x12 || state == 0x10 || state == 0x11 || state == 4) {',
         '\tstate = this->state;\n\textern void NetGangMenu(CGraffitiMenu * menu, BOOL board);\n\tif (menu->padState == 0 && state == 2) NetGangMenu(menu, FALSE);\n'
         '\tif (menu->padState == 0 && state == 3) NetGangMenu(menu, TRUE);\n'
         '\tif (state == 3 || state == 0xC || state == 0x12 || state == 0x10 || state == 0x11 || state == 4) {'),
        ('\t\t\tif (!g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, menu->tagIndex)) {\n',
         '\t\t\textern BOOL NetGraffitiLocked(int tag);\n'
         '\t\t\textern void NetGraffitiBuy(int tag);\n'
         '\t\t\tif (NetGraffitiLocked(menu->tagType * 28 + menu->tagIndex)) NetGraffitiBuy(menu->tagType * 28 + menu->tagIndex);\n'
         '\t\t\tif (!g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, menu->tagIndex) || NetGraffitiLocked(menu->tagType * 28 + menu->tagIndex)) {\n'),
    ],
    'JSRF/Graffiti/GraffitiListModels.cpp': [
        ('g_listMotion2Frame += 1.0f;',
         '{ extern float g_drawStep; g_listMotion2Frame += g_drawStep; }'),
        ('g_firstPointerFrame += 1.0f;',
         '{ extern float g_drawStep; g_firstPointerFrame += g_drawStep; }'),
        ('g_secondPointerFrame += 1.0f;',
         '{ extern float g_drawStep; g_secondPointerFrame += g_drawStep; }'),
        ('\tif (g_cursorPulseFalling == FALSE) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_cursorPulseFalling == FALSE) {'),
    ],
    'JSRF/Graffiti/GraffitiMenu.cpp': [
        ('g_wallMotionFrame += 1.0f;',
         '{ extern float g_drawStep; g_wallMotionFrame += g_drawStep; }'),
    ],
    'JSRF/Graffiti/GraffitiMenuTypes.cpp': [
        ('g_cursorMotionFrame_MAYBE += 1.0f;',
         '{ extern float g_drawStep; g_cursorMotionFrame_MAYBE += g_drawStep; }'),
        ('menu->scroll += 1.0f;',
         '{ extern float g_drawStep; menu->scroll += g_drawStep; }'),
        ('\tif (g_pulseRising == 0) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_pulseRising == 0) {'),
    ],
    'JSRF/Graffiti/GraffitiTagEdit.cpp': [
        ('\tif (g_cursorBlinkFalling == 0) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_cursorBlinkFalling == 0) {'),
        ('\tg_cursorBlinkFrame = (g_cursorBlinkFrame + 1) & 0x3F;',
         '\tg_cursorBlinkFrame = (g_cursorBlinkFrame + (g_draw60 ? 1 : 0)) & 0x3F;'),
    ],
    'JSRF/Graffiti/GraffitiMenuEditor.cpp': [
        ('\tUINT t = (this->blink + 1) & 0x1F;\n\tthis->blink = t;\n\tif (t == 0x10) {',
         '\textern BOOL g_draw60;\n\tUINT t = (this->blink + (g_draw60 ? 1 : 0)) & 0x1F;\n\tthis->blink = t;\n\tif (t == 0x10 && g_draw60) {'),
    ],
    'JSRF/Graffiti/ColourPicker.cpp': [
        ('\tif (++this->pickerBlink > 0x24) {',
         '\textern BOOL g_draw60;\n\tif (g_draw60 && ++this->pickerBlink > 0x24) {'),
    ],
    'JSRF/Menu/VersusModeSelect.cpp': [
        # labels from a European disc (src/JSRF/Files/Europe.cpp). These tables are function statics, so swap them
        # where they are used.
        ('kindLabels[this->kind + g_Language.Get() * 2]', 'EuropeFlat(EUROPE_kindLabels, kindLabels)[this->kind + g_Language.Get() * 2]'),
        ('choiceLabels[g_Language.Get() * 5 + this->choice]', 'EuropeFlat(EUROPE_choiceLabels, choiceLabels)[g_Language.Get() * 5 + this->choice]'),
        ('stageLabels[g_Language.Get() * 9 + this->stage]', 'EuropeFlat(EUROPE_stageLabels, stageLabels)[g_Language.Get() * 9 + this->stage]'),
        ('playerCountLabels[g_Language.Get() * 2 + 1]', 'EuropeFlat(EUROPE_playerCountLabels, playerCountLabels)[g_Language.Get() * 2 + 1]'),
        ('backLabels[g_Language.Get()]', 'EuropeFlat(EUROPE_backLabels, backLabels)[g_Language.Get()]'),
        ('\tstatic VsModeLabel noticeLines[9] = {', '\tstatic VsModeLabel noticeLinesUsa[9] = {'),
        ('\t\tfor (int i = 0; noticeLines[i].language != -1; i++) {',
         '\t\tVsModeLabel * noticeLines = (VsModeLabel *)EuropeLabels(EUROPE_noticeLines, noticeLinesUsa);\n'
         '\t\tfor (int i = 0; noticeLines[i].language != -1; i++) {'),
        ('\t\tthis->frame += 0.5f;',
         '\t\t{ extern float g_drawStep; this->frame += 0.5f * g_drawStep; }'),
        ('\t\tif (this->fadingOut != 0) {\n\t\t\tif (this->fadeAlpha > 8) {',
         '\t\textern BOOL g_draw60;\n\t\tif (!g_draw60) {\n\t\t} else if (this->fadingOut != 0) {\n\t\t\tif (this->fadeAlpha > 8) {'),
    ],
    'JSRF/Mission/CGizaProgress_MAYBE.cpp': [
        ('\t\tthis->frame++;\n\t\tif (this->frame >= 3) {',
         '\t\t{ extern BOOL g_draw60; if (g_draw60) this->frame++; }\n\t\tif (this->frame >= 3) {'),
    ],
    'JSRF/Effect/CRibbon.cpp': [
        ('\t\t\tg_pMGameGLInterface->SetBlendFunc(0x302, 0x303);\n\t\t\taddModOrClamp(this->animation, &this->frame, 0.5f, FALSE);',
         '\t\t\tg_pMGameGLInterface->SetBlendFunc(0x302, 0x303);\n\t\t\t{ extern float g_drawStep; addModOrClamp(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    'JSRF/Effect/CPlacedEffect.cpp': [
        ('\tcase 0xD:\n\t\taddModOrClamp(this->animation, &this->frame, 0.5f, FALSE);',
         '\tcase 0xD:\n\t\t{ extern float g_drawStep; addModOrClamp(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    'JSRF/Stage/CPlacedModel.cpp': [
        ('\tthis->model->Draw(this->animation, this->frame);\n\taddModOrClamp(this->animation, &this->frame, 0.5f, FALSE);',
         '\tthis->model->Draw(this->animation, this->frame);\n\t{ extern float g_drawStep; addModOrClamp(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    'JSRF/Actor/CPathEnemy.cpp': [
        ('addModOrClamp(this->file->entries[15], &this->frame, 0.5f, FALSE);',
         '{ extern float g_drawStep; addModOrClamp(this->file->entries[15], &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    'JSRF/Actor/HoverMember_MAYBE.cpp': [
        ('addModOrClamp(this->file->entries[15], &this->frame, 0.5f, FALSE);',
         '{ extern float g_drawStep; addModOrClamp(this->file->entries[15], &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    'JSRF/Player/RailModel.cpp': [
        ('addModOrClamp(this->animation, &this->frame, 0.5f, FALSE);',
         '{ extern float g_drawStep; addModOrClamp(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }'),
    ],
    # Contact functions take a float speed but are called through a table typed with int, which x64 passes in another
    # register.
    'JSRF/Player/CPlayer.hpp': [
        ('\tvoid DispatchDamage(int kind, float hitSpeed);',
         '\tint DispatchDamage(int kind, float hitSpeed);'),
        ('\tvoid DispatchContact(int kind, float hitSpeed);',
         '\tint DispatchContact(int kind, float hitSpeed);'),
        ('\tvoid GrindTimedContact_MAYBE(int animation, int hitSpeed);',
         '\tint GrindTimedContact_MAYBE(int animation, float hitSpeed);'),
        ('\tvoid GunContact(int animation, int hitSpeed);',
         '\tint GunContact(int animation, float hitSpeed);'),
        ('\tvoid AirGunContact(int animation, int hitSpeed);',
         '\tint AirGunContact(int animation, float hitSpeed);'),
        ('\tvoid GroundTimedContact_MAYBE(int animation, int hitSpeed);',
         '\tint GroundTimedContact_MAYBE(int animation, float hitSpeed);'),
        ('\tvoid AirTimedContact_MAYBE(int animation, int hitSpeed);',
         '\tint AirTimedContact_MAYBE(int animation, float hitSpeed);'),
        ('\tvoid MiscContact(int kind, int unused);',
         '\tint MiscContact(int kind, float unused);'),
        ('\tvoid damageMisc1(int kind, int unused);',
         '\tint damageMisc1(int kind, float unused);'),
        ('\tvoid ExplosionContact(int kind, int unused);',
         '\tint ExplosionContact(int kind, float unused);'),
        ('\tvoid damageExplosion(int kind, int unused);',
         '\tint damageExplosion(int kind, float unused);'),
        ('\tvoid FenceContact(int kind, int unused);',
         '\tint FenceContact(int kind, float unused);'),
        ('\tvoid damageMisc2(int kind, int unused);',
         '\tint damageMisc2(int kind, float unused);'),
        ('\tint ResetBoost(int animation, int hitSpeed);',
         '\tint ResetBoost(int animation, float hitSpeed);'),
        ('\tint ResetBoostToFlatSkate(int animation, int hitSpeed);',
         '\tint ResetBoostToFlatSkate(int animation, float hitSpeed);'),
        ('\tint damageFire(int kind, int unused);',
         '\tint damageFire(int kind, float unused);'),
    ],
    'JSRF/Player/PlayerLandState.hpp': [
        ('(CPlayer::*PlayerContactMethod)(int animation, int hitSpeed);',
         '(CPlayer::*PlayerContactMethod)(int animation, float hitSpeed);'),
    ],
    'JSRF/Player/PlayerAirState.hpp': [
        ('(CPlayer::*PlayerContactMethod)(int first, int second);',
         '(CPlayer::*PlayerContactMethod)(int animation, float hitSpeed);'),
    ],
    'MUSASHI/AsyncFile.cpp': [
        ('DWORD count, DWORD * done) {\n\tHRESULT hr;\n\tmemset(&this->overlapped',
         'DWORD count, DWORD * done) {\n\tHRESULT hr = S_OK;   // at the end of the file\n\tmemset(&this->overlapped'),
    ],
    'CRI/cri_cvfs.c': [
        # the message was left out, so whatever was in its register got used as a format string
        ('void cvFsCallUsrErrFn(void *p)\n', 'void cvFsCallUsrErrFn(void *p, const char *msg, Sint32 code)\n'),
        ('		cvfs_errfn(cvfs_errobj);', '		cvfs_errfn(cvfs_errobj, msg, code);'),
    ],
    # The vsync thread reads streams under ADXCRS's lock, but the game's thread opened and closed them without it.
    # Crashed on multicore when music changed.
    'CRI/adx_stmc.c': [
        ('\tADX_STM *stm = 0;\n\tSint32 i;\n\tfor (i = 0; i < adxstmf_rtim_num; i++) {',
         '\tADX_STM *stm = 0;\n\tSint32 i;\n\tADXCRS_Lock();\n\tfor (i = 0; i < adxstmf_rtim_num; i++) {'),
        ('\tif (i == adxstmf_rtim_num)\n\t\treturn 0;\n',
         '\tif (i == adxstmf_rtim_num) {\n\t\tADXCRS_Unlock();\n\t\treturn 0;\n\t}\n'),
        ('\tstm->used = 1;\n\treturn stm;',
         '\tstm->used = 1;\n\tADXCRS_Unlock();\n\treturn stm;'),
        ('\tcvFsSeek(stm->fh, stm->base + off, 0);\n\treturn cvFsTell(stm->fh) - stm->base;',
         '\tSint32 pos;\n\tADXCRS_Lock();\n\tcvFsSeek(stm->fh, stm->base + off, 0);\n\tpos = cvFsTell(stm->fh) - stm->base;\n\tADXCRS_Unlock();\n\treturn pos;'),
        ('\tif (stm->size == 0) {\n\t\tstm->readBytes = 0;\n\t\tstm->startPos = 0;\n\t\tstm->stat = 3;\n\t\treturn 1;',
         '\tADXCRS_Lock();\n\tif (stm->size == 0) {\n\t\tstm->readBytes = 0;\n\t\tstm->startPos = 0;\n\t\tstm->stat = 3;\n\t\tADXCRS_Unlock();\n\t\treturn 1;'),
        ('\tstm->startPos = ADXSTM_Tell(stm);\n\tstm->rtryCnt = 0;\n',
         '\tstm->startPos = ADXSTM_Tell(stm);\n\tstm->rtryCnt = 0;\n\tADXCRS_Unlock();\n'),
        ('void ADXSTM_Stop(ADX_STM *stm)\n{\n\tstm->stat = 1;\n\tif (stm->busy == 1 && stm->fh != 0) {\n\t\tcvFsStopTr(stm->fh);\n\t\tstm->busy = 0;\n\t}\n',
         'void ADXSTM_Stop(ADX_STM *stm)\n{\n\tADXCRS_Lock();\n\tstm->stat = 1;\n\tif (stm->busy == 1 && stm->fh != 0) {\n\t\tcvFsStopTr(stm->fh);\n\t\tstm->busy = 0;\n\t}\n\tADXCRS_Unlock();\n'),
        ('\tif (stm == 0)\n\t\treturn;\n\tstm->stat = 1;',
         '\tif (stm == 0)\n\t\treturn;\n\tADXCRS_Lock();\n\tstm->stat = 1;'),
        ('\tmemset(stm, 0, sizeof(ADX_STM));\n',
         '\tmemset(stm, 0, sizeof(ADX_STM));\n\tADXCRS_Unlock();\n'),
    ],
    'CRI/adx_tlk.c': [
        ('void ADXT_Stop(ADXT adxt)\n{\n',
         'void ADXT_Stop(ADXT adxt)\n{\n\tADXCRS_Lock();\n'),
        ('\tADXT_StopWithoutLsc(adxt);\n}\n\n// Address: 0x0013A720',
         '\tADXT_StopWithoutLsc(adxt);\n\tADXCRS_Unlock();\n}\n\n// Address: 0x0013A720'),
        ('\t\tadxt_detach_func_MAYBE(adxt);\n\tif (adxt->used == 1)',
         '\t\tadxt_detach_func_MAYBE(adxt);\n\tADXCRS_Lock();\n\tif (adxt->used == 1)'),
        ('\t\tLSC_Destroy(adxt->lsc);\n\tADXCRS_Lock();\n',
         '\t\tLSC_Destroy(adxt->lsc);\n'),
    ],
    # These forwarding functions didn't declare their arguments and results, and only worked if the registers
    # survived.
    'CRI/adx_rnas.c': [
        ('extern void mwRnaInit();',
         'extern void mwRnaInit(void);'),
        ('extern void mwRnaFinish();',
         'extern void mwRnaFinish(void);'),
        ('extern void mwRnaCreate();',
         'extern ADXRNA mwRnaCreate(SJ *sjo, Sint32 maxnch);'),
        ('void ADXRNA_Create()\n{\n\tmwRnaCreate();',
         'ADXRNA ADXRNA_Create(SJ *sjo, Sint32 maxnch)\n{\n\treturn mwRnaCreate(sjo, maxnch);'),
        ('extern void mwRnaStop();',
         'extern void mwRnaStop(ADXRNA rna);'),
        ('void ADXRNA_Stop()\n{\n\tmwRnaStop();',
         'void ADXRNA_Stop(ADXRNA rna)\n{\n\tmwRnaStop(rna);'),
        ('extern void mwRnaSetTransSw();',
         'extern void mwRnaSetTransSw(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetTransSw()\n{\n\tmwRnaSetTransSw();',
         'void ADXRNA_SetTransSw(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetTransSw(rna, v);'),
        ('extern void mwRnaSetPlaySw();',
         'extern void mwRnaSetPlaySw(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetPlaySw()\n{\n\tmwRnaSetPlaySw();',
         'void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetPlaySw(rna, v);'),
        ('extern void mwRnaSetNumChan();',
         'extern void mwRnaSetNumChan(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetNumChan()\n{\n\tmwRnaSetNumChan();',
         'void ADXRNA_SetNumChan(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetNumChan(rna, v);'),
        ('extern void mwRnaSetSfreq();',
         'extern void mwRnaSetSfreq(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetSfreq()\n{\n\tmwRnaSetSfreq();',
         'void ADXRNA_SetSfreq(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetSfreq(rna, v);'),
        ('extern void mwRnaSetOutVol();',
         'extern void mwRnaSetOutVol(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetOutVol()\n{\n\tmwRnaSetOutVol();',
         'void ADXRNA_SetOutVol(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetOutVol(rna, v);'),
        ('extern void mwRnaSetBitPerSmpl();',
         'extern void mwRnaSetBitPerSmpl(ADXRNA rna, Sint32 v);'),
        ('void ADXRNA_SetBitPerSmpl()\n{\n\tmwRnaSetBitPerSmpl();',
         'void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 v)\n{\n\tmwRnaSetBitPerSmpl(rna, v);'),
        ('extern void mwRnaGetTime();',
         'extern void mwRnaGetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale);'),
        ('void ADXRNA_GetTime()\n{\n\tmwRnaGetTime();',
         'void ADXRNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale)\n{\n\tmwRnaGetTime(rna, ncount, tscale);'),
        ('extern void mwRnaGetNumData();',
         'extern Sint32 mwRnaGetNumData(ADXRNA rna);'),
        ('void ADXRNA_GetNumData()\n{\n\tmwRnaGetNumData();',
         'Sint32 ADXRNA_GetNumData(ADXRNA rna)\n{\n\treturn mwRnaGetNumData(rna);'),
        ('extern void mwRnaExecServer();',
         'extern void mwRnaExecServer(void);'),
        ('void ADXRNA_ExecServer()\n{\n\tmwRnaExecServer();',
         'void ADXRNA_ExecServer(void)\n{\n\tmwRnaExecServer();'),
        ('extern void mwRnaSetOutPan();',
         'extern void mwRnaSetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);'),
        ('void ADXRNA_SetOutPan()\n{\n\tmwRnaSetOutPan();',
         'void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan)\n{\n\tmwRnaSetOutPan(rna, ch, pan);'),
    ],
}

# Test hooks and PC-only fixes
HOOKS = {
    # JSRF_AUTO=1 skips scenes and text boxes (host/start.cpp). Holding start also skips scenes (HostSkipEvent).
    'JSRF/Input/PadHost.hpp': [('extern int g_controllerReconnected_MAYBE;',
                                'extern int g_controllerReconnected_MAYBE;\nextern "C" int HostAutoSkip(void);\nextern "C" int HostSkipEvent(int startHeld);\n'
                                'extern "C" void HostScreen(const char * format, ...);')],
    # with JSRF_FAST the game outruns the sound, so don't show the disc error for a stream that waits (-2). x64 has
    # this in its own CTrtADXStreamManagerXbox.
    'JSRF/Sound/CTrtADXStreamManagerXbox.cpp': [
        ('#include <string.h>\n', '#include <string.h>\nextern "C" int HostFast(void);   // host/device.cpp\n'),
        ('			this->errorCode = err;\n			ShowProblemWithDisc();', '			this->errorCode = err;\n			if (!HostFast()) ShowProblemWithDisc();'),
    ],
    # src/JSRF/Mission/CMission.cpp has its own copy
    'JSRF/Mission/CMission.cpp': [
        ('				if (g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '				if (HostSkipEvent(g_activeControllerInput_MAYBE.heldButtonMask & 1) || g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    'JSRF/Event/CEventPlayer.cpp': [
        ('		if (g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '		if (HostSkipEvent(g_activeControllerInput_MAYBE.heldButtonMask & 1) || g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    # On a keyboard, text shows keys instead of buttons (MenuKeyText, src/JSRF/Menu/MenuKeys.cpp). Done where text is
    # drawn and where it is measured.
    'JSRF/Hud/TextGlyphs.cpp': [
        # a dollar sign ("$$") had no width
        ('''			if (code == 'c') {
				text++;
			}
''', '''			if (code == 'c') {
				text++;
			} else if (code == '$') {
				width = (this->LatinWidth('$') + width) - 4.0f;
			}
'''),
        # missing glyphs are blank, same as src/JSRF/Hud/CTextRenderer.cpp
        ('''		if (page >= g_fontSheets[1].pages) {
			cell = -1;
			page = 0;
		}
		out->page = page;
		out->sheet = 1;''', '''		if (page >= g_fontSheets[1].pages || entry == -1) {
			cell = -1;
			page = 0;
		}
		out->page = page;
		out->sheet = 1;'''),
        ('void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n',
         'char * MenuKeyText(char * text);\n'
         'void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n'
         '	str = MenuKeyText(str);\n'),
        ('void drawTextEx(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n',
         'void drawTextEx(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n'
         '	str = MenuKeyText(str);\n'),
        ('float TextStringWidth(float scaleFactor, char * text) {\n',
         'float TextStringWidth(float scaleFactor, char * text) {\n'
         '	text = MenuKeyText(text);\n'),
    ],
    # Inset glyph rows by half a texel so filtering doesn't bleed in the row above. Same as
    # src/JSRF/Hud/CTextRenderer.cpp.
    'JSRF/Hud/CTextRenderer.cpp': [
        ('''			glyph->v0 = row * g_fontSheets[1].dv;
			glyph->v1 = glyph->v0 + g_fontSheets[1].dv;''',
         '''			glyph->v0 = row * g_fontSheets[1].dv + 0.5f / g_fontSheets[1].textureWidth;
			glyph->v1 = row * g_fontSheets[1].dv + g_fontSheets[1].dv - 0.5f / g_fontSheets[1].textureWidth;'''),
    ],
    'JSRF/Hud/CTextBox.cpp': [
        ('''		if (this->canSkip != 0
			&& ((g_inputs[0].pressedButtonMask & 4)''', '''		if (this->canSkip != 0
			&& ((HostScreen("text:writing"), HostAutoSkip()) || (g_inputs[0].pressedButtonMask & 4)'''),
        ('''			if (g_inputs[0].pressedButtonMask & 4) {
				this->AdvanceLine();''', '''			HostScreen("text:written line=%d of=%d %.200s", this->line, this->lineCount, this->buffer);
			if (HostAutoSkip() || (g_inputs[0].pressedButtonMask & 4)) {
				this->AdvanceLine();'''),
    ],
    # Test scripts (JSRF_SCRIPT, host/script.cpp) need to know which screen reads the pad and what the cursor is on.
    # For the save menu: its list, saving or loading, and which saves are used.
    #
    # bars=0 in jsrf.ini hides the black bars in scenes and talks (host/window.cpp).
    'JSRF/Menu/ScreenBars.cpp': [
        ('\t\tthis->child->SetScale(this->scale, 0);\n\t\tif (this->child->BeginBatch() >= 0) {',
         '\t\tthis->child->SetScale(this->scale, 0);\n\t\tif (HostCutsceneBars() && this->child->BeginBatch() >= 0) {'),
        ('void CScreenBars::DrawListDefault(unsigned phase) {',
         'extern "C" int HostCutsceneBars(void);   // host/window.cpp\nvoid CScreenBars::DrawListDefault(unsigned phase) {'),
    ],
    'JSRF/Menu/CSaveMenu.cpp': [
        ('''		if (this->inputEnabled_MAYBE) {
			InputMenu();''', '''		if (this->inputEnabled_MAYBE) {
			HostScreen("save:%s mode=%s cursor=%d used=%d%d%d", this->current == 0 ? "devices" : this->current == 1 ? "slots" : "confirm",
			           this->mode == 0 ? "save" : "load", this->menus[this->current].cursor, this->slots[0].used == TRUE, this->slots[1].used == TRUE, this->slots[2].used == TRUE);
			InputMenu();'''),
    ],
    # the logos (coming in, shown, going out), then the legal screen, which can't be skipped for seven seconds
    'JSRF/Menu/Opening.cpp': [
        ('''void Opening::Exec0Default() {
	g_lpActMan->DrawChildren();''', '''void Opening::Exec0Default() {
	if (this->logoDisplayState < 12) HostScreen("logos logo=%d %s", (int)this->logoDisplayState / 3, this->logoDisplayState % 3 == 0 ? "in" : this->logoDisplayState % 3 == 1 ? "shown" : "out");
	else HostScreen("logos legal");
	g_lpActMan->DrawChildren();'''),
    ],
    'JSRF/Actor/CSysPortalManager.cpp': [
        ('#include "../Hud/Timer.hpp"\n', '#include "../Hud/Timer.hpp"\nextern "C" void HostScreen(const char * format, ...);   // host/script.cpp\n'),
        ('''	case 1:
		if (this->controller >= 0) {
			this->CheckOwnerPadInput();''', '''	case 1:
		HostScreen("message %s", this->message ? this->message : "");
		if (this->controller >= 0) {
			this->CheckOwnerPadInput();'''),
    ],
    # two-choice box, cursor 0 is Yes
    'JSRF/Menu/CChoiceBox.cpp': [
        # Quit to Desktop on the title uses this without a mission, and any pad answers
        ('		if (!this->ShowMissingPad() && mission != NULL) {\n			if (((CMission *)mission)->layout->multipleControllers == 0) {',
         '		if (mission == NULL) {\n			this->ReadChoiceAnyPad();\n		} else if (!this->ShowMissingPad()) {\n			if (((CMission *)mission)->layout->multipleControllers == 0) {'),
        ('void CChoiceBox::ReadChoiceAnyPad() {\n', 'void CChoiceBox::ReadChoiceAnyPad() {\n	HostScreen("choice cursor=%d", *this->choice);\n'),
        ('void CChoiceBox::ReadChoiceInput() {\n', 'void CChoiceBox::ReadChoiceInput() {\n	HostScreen("choice cursor=%d", *this->choice);\n'),
    ],
    # PC-only fixes. A cubic curve at 0 copied its own descriptor's addresses as floats, which are near 0 on the Xbox
    # but anything on a PC. Return the origin.
    'MUSASHI/LinearCurve.cpp': [
        ('\t\tCopyVector16((float *)out, (const float *)this->keys);',
         '\t\tstatic const __declspec(align(16)) float origin[4] = { 0 };\n\t\tCopyVector16((float *)out, origin);'),
    ],
    # European discs have a sixth language, Italian, in event dialogue. Convert it to five (host/files.cpp
    # HostEventDialogue).
    'JSRF/Files/EventFiles.cpp': [
        ('#include "../Core/CTextureSlots.hpp"\n',
         '#include "../Core/CTextureSlots.hpp"\nextern "C" void __cdecl HostEventDialogue(void * section, unsigned size);   // host/files.cpp\n'),
        ('				if (entry->size != 0) parseEventDatDialogue_LTCG(info, (UINT *)(entry + 1), this->eventState.language);',
         '				if (entry->size != 0) HostEventDialogue(entry + 1, entry->size);\n'
         '				if (entry->size != 0) parseEventDatDialogue_LTCG(info, (UINT *)(entry + 1), this->eventState.language);'),
    ],
    # Menu text from a European disc (src/JSRF/Files/Europe.cpp). Globals are set before the game starts, function
    # statics where they are used.
    'JSRF/Jet2.cpp': [
        ('#include "Event/Action.hpp"\n', '#include "Event/Action.hpp"\n#include "Files/Europe.hpp"\n'),
        ('\tg_lpActMan = new CActMan(NULL, 0);', '\tEuropeTexts();\n\tg_lpActMan = new CActMan(NULL, 0);'),
    ],
    'JSRF/Menu/CharacterGridMenu.cpp': [
        ('g_choiceMenuTexts[g_Language.Get() * 3 + this->choice]',
         'EuropeFlat(EUROPE_g_choiceMenuTexts, g_choiceMenuTexts)[g_Language.Get() * 3 + this->choice]'),
        ('\tstatic MenuLabel g_padPromptLabels[23] = {', '\tstatic MenuLabel g_padPromptLabelsUsa[23] = {'),
        ('\tfor (int i = 0; g_padPromptLabels[i].language != -1; i++) {',
         '\tMenuLabel * g_padPromptLabels = (MenuLabel *)EuropeLabels(EUROPE_g_padPromptLabels, g_padPromptLabelsUsa);\n'
         '\tfor (int i = 0; g_padPromptLabels[i].language != -1; i++) {'),
    ],
    # Talks only have Japanese and English, so other languages read missing tables. Use the European discs' PTE files
    # if present, else English (host/files.cpp HostTalkEventFile, HostTalkEventLanguage).
    'JSRF/Files/TalkEventFiles.cpp': [
        ('#include "Language.hpp"\n',
         '#include "Language.hpp"\nextern "C" const char * HostTalkEventFile(const char * name);   // host/files.cpp\n'
         'extern "C" int HostTalkEventLanguage(void * file, unsigned size, int language);\n'),
        ('		strcat(path, filename);\n		if (this->BeginReadFromPath(path, &this->eventBin)) {',
         '		strcat(path, HostTalkEventFile(filename));\n		if (this->BeginReadFromPath(path, &this->eventBin)) {'),
        ('			parseTalkEvent_LTCG((UINT *)this->eventBin, *link, (eLANGUAGE)this->eventState.language);',
         '			parseTalkEvent_LTCG((UINT *)this->eventBin, *link, (eLANGUAGE)HostTalkEventLanguage(this->eventBin, this->fileSize, this->eventState.language));'),
    ],
    # the thread may be inside the heap when it is suspended (host/threads.cpp HostSuspendThread)
    'MUSASHI/CAlertableThread.hpp': [
        ('#include "CEventGroup.hpp"\n', '#include "CEventGroup.hpp"\nextern "C" void __stdcall HostSuspendThread(HANDLE thread);   // host/threads.cpp\n'),
        ('\t\t\tSuspendThread(this->thread);\n\t\t\treturn S_OK;',
         '\t\t\tHostSuspendThread(this->thread);\n\t\t\treturn S_OK;'),
    ],
    # This sets an error and clears it again in the same check. On multicore the game's thread could see it and show
    # the disc error, so work on a copy.
    'CRI/adx_tsvr.c': [
        ('''void ADXT_ExecErrChk(ADXT adxt)
{
	Sint32 stat = adxt->stat;
	if (stat == 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != stat) {
		Sint32 pos = ADXB_GetLpStartOfst(adxt->sjd);
		if (adxt->edecpos == pos) {
			adxt->edeccnt++;
			if (adxt->edeccnt > adxt->svrfreq * 5)
				adxt->ercode = -2;
		} else {
			adxt->edeccnt = 0;
		}
		adxt->edecpos = pos;
		if (adxt->ercode != 0) {
			if (adxt->autorcvr == 1 || adxt->autorcvr == 2)
				ADXT_Stop(adxt);
			if (adxt->autorcvr != 0) {
				adxt->ercode = 0;
				adxt->edeccnt = 0;
			}
		}
	} else {
		adxt->edeccnt = 0;
	}
	if (stat >= 1 && stat <= 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != 3
	    && (adxt->sji == 0 || adxt->sji->vtbl->GetNumData(adxt->sji, 1) < 0x40)) {
		adxt->eshrtcnt++;
		if (stat == 3) {
			if (adxt->eshrtcnt > adxt->svrfreq * 5)
				adxt->ercode = -1;
		} else {
			if (adxt->eshrtcnt > adxt->svrfreq * 20)
				adxt->ercode = -1;
		}
		if (adxt->ercode != 0) {
			if (adxt->autorcvr == 1)
				ADXT_Stop(adxt);
			else if (adxt->autorcvr == 2)
				adxt_RcvrReplay(adxt);
			if (adxt->autorcvr != 0) {
				adxt->ercode = 0;
				adxt->eshrtcnt = 0;
			}
		}
	} else {
		adxt->eshrtcnt = 0;
	}
	if (adxt->stm != 0 && ADXT_GetStat(adxt->stm) == 4) {
		if (adxt->autorcvr == 1)
			ADXT_Stop(adxt);
		else if (adxt->autorcvr == 2)
			adxt_RcvrReplay(adxt);
		if (adxt->autorcvr != 0) {
			adxt->ercode = 0;
			adxt->eshrtcnt = 0;
		}
	}
}
''',
         '''void ADXT_ExecErrChk(ADXT adxt)
{
	Sint32 stat = adxt->stat;
	Sint32 ercode0 = adxt->ercode, ercode = ercode0;
	if (stat == 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != stat) {
		Sint32 pos = ADXB_GetLpStartOfst(adxt->sjd);
		if (adxt->edecpos == pos) {
			adxt->edeccnt++;
			if (adxt->edeccnt > adxt->svrfreq * 5)
				ercode = -2;
		} else {
			adxt->edeccnt = 0;
		}
		adxt->edecpos = pos;
		if (ercode != 0) {
			if (adxt->autorcvr == 1 || adxt->autorcvr == 2)
				ADXT_Stop(adxt);
			if (adxt->autorcvr != 0) {
				ercode = 0;
				adxt->edeccnt = 0;
			}
		}
	} else {
		adxt->edeccnt = 0;
	}
	if (stat >= 1 && stat <= 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != 3
	    && (adxt->sji == 0 || adxt->sji->vtbl->GetNumData(adxt->sji, 1) < 0x40)) {
		adxt->eshrtcnt++;
		if (stat == 3) {
			if (adxt->eshrtcnt > adxt->svrfreq * 5)
				ercode = -1;
		} else {
			if (adxt->eshrtcnt > adxt->svrfreq * 20)
				ercode = -1;
		}
		if (ercode != 0) {
			if (adxt->autorcvr == 1)
				ADXT_Stop(adxt);
			else if (adxt->autorcvr == 2)
				adxt_RcvrReplay(adxt);
			if (adxt->autorcvr != 0) {
				ercode = 0;
				adxt->eshrtcnt = 0;
			}
		}
	} else {
		adxt->eshrtcnt = 0;
	}
	if (adxt->stm != 0 && ADXT_GetStat(adxt->stm) == 4) {
		if (adxt->autorcvr == 1)
			ADXT_Stop(adxt);
		else if (adxt->autorcvr == 2)
			adxt_RcvrReplay(adxt);
		if (adxt->autorcvr != 0) {
			ercode = 0;
			adxt->eshrtcnt = 0;
		}
	}
	if (ercode != ercode0)
		adxt->ercode = ercode;
}
'''),
    ],
    # controller 4 reads g_inputs[4], which is g_activeControllerInput_MAYBE. host/globals.asm keeps them adjacent.
    'JSRF/Input/PadHost.cpp': [
        ('Inputs g_inputs[4] = { 0 };\n',
         '// g_inputs[4]: host/globals.asm\ntypedef char InputsSize[sizeof(Inputs) == 0x40];   // must match globals.asm\n'),
        ('Inputs g_activeControllerInput_MAYBE = { 0 };\n',
         '// g_activeControllerInput_MAYBE: host/globals.asm, right after g_inputs\n'),
    ],
    # accept saves signed by an Xbox or xemu (host/files.cpp HostSignatureCompare)
    'JSRF/Mission/Progress.cpp': [('#include "../../MUSASHI/CMGameGL.hpp"\n', '#include "../../MUSASHI/CMGameGL.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Menu/VersusTagSaves.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Files/FileManager.cpp': [
        # online arenas load versus missions (src/JSRF/Mission/NetDoors.cpp)
        ('\t\treadOk = this->BeginReadFromPath(missionBinPath, ', '\t\tNetDoorsPath(missionBinPath, this->missionId);\n\t\treadOk = this->BeginReadFromPath(missionBinPath, '),
        ('\t\treadOk = this->BeginReadFromPath(path, &this->missionDatFile);', '\t\tNetDoorsPath(path, this->missionDatId);\n\t\treadOk = this->BeginReadFromPath(path, &this->missionDatFile);'),
        # pictures in mods/graffiti replace the player's graffiti (host/textures.cpp HostModGraffiti), except in
        # versus
        ('\tUINT n = 0;\n\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {\n\t\tfor (UINT row = y * 32;',
         '\tUINT n = 0;\n\tstatic DWORD s_modTag[0x10000];\n\tif (gang == 0 && !this->multiplayer && HostModGraffiti(size, s_modTag)) {\n'
         '\t\tfor (UINT row = y * 32; row < (y + h) * 32; row++)\n\t\t\tfor (UINT col = x * 128; col < (x + w) * 128; col++) g_combinedImage[row * 1024 + col] = s_modTag[n++];\n'
         '\t\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) VirtualFree(this->tagFile, 0, MEM_RELEASE), this->tagFile = NULL;\n'
         '\t\treturn;\n\t}\n'
         '\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {\n\t\tfor (UINT row = y * 32;'),
        # a new game copies the disc's finished sheet of graffiti, which can't have the player's pictures in it
        ('\tdefault:\n\t\tthis->multiplayer = FALSE;\n\t\tthis->tagReadState = 0;\n', '\tdefault:\n\t\tthis->multiplayer = FALSE;\n\t\tthis->tagReadState = HostModGraffitiAny() ? 4 : 0;\n'),
        # the graffiti file was freed after each picture and again at the end
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002D950',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\tthis->tagFile = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002D950'),
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002D9D0',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\tthis->tagFile = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002D9D0'),
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002DA70',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\tthis->tagFile = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002DA70'),
        ('\t\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\t\treturn;\n\t}\n', '\t\tVirtualFree(this->tagFile, 0, MEM_RELEASE);\n\t\tthis->tagFile = NULL;\n\t\treturn;\n\t}\n'),
        ('#include "Language.hpp"\n', '#include "Language.hpp"\nvoid NetDoorsPath(char * path, UINT missionId);\nextern "C" int HostModGraffiti(int size, void * out);\nextern "C" int HostModGraffitiAny(void);\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    # names of the online doors (src/JSRF/Mission/NetDoors.cpp)
    'JSRF/Mission/MissionWindowInterface.cpp': [('\t\t\tif (entry < 0x17) {', '\t\t\tif (entry < 0x17 || entry >= 0x100) {')],
    'JSRF/Graffiti/GraffitiTagSave.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    # Loading a save sets characters to -1, and this indexes someCharIdMapping with it. The Xbox read the word before
    # the array (0x29, no cell), x64 crashed 4 GB past it.
    'JSRF/Menu/CCharacterSelectOverlay.cpp': [
        # for test scripts, like the save menu
        ('''		} else {
			this->State3();''', '''		} else {
			extern BOOL NetCharacterMine(int character);
			HostScreen("character cursor=%d mine=%d", this->cursor, (int)NetCharacterMine(someCharIdArray[this->cells[this->cursor].id]));
			this->State3();'''),
        ('	this->character = someCharIdMapping[g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1)];',
         '	UINT charId = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);\n'
         '	extern BOOL NetCharacterMine(int character);\n'
         '	extern int NetCharacterStart(void);\n'
         '	if (charId < 24 && !NetCharacterMine((int)charId)) charId = (UINT)NetCharacterStart();   // online: the gang\'s starting character\n'
         '	this->character = charId < 24 ? someCharIdMapping[charId] : (ePLAYERCHARID)0x29;'),
        # online characters are bought (Hud/GangWar.cpp). Shows the price under the name.
        ('void CCharacterSelectOverlay::ConfirmCharacter() {\n	if (g_lpActMan->GetGlobal((eGLOBAL)0x1AD) == 0) {\n',
         'BOOL NetCharacterTake(int character);\nvoid NetCharacterPrice(int character);\n'
         'void CCharacterSelectOverlay::ConfirmCharacter() {\n	if (!NetCharacterTake(someCharIdArray[this->cells[this->cursor].id])) return;\n'
         '	if (g_lpActMan->GetGlobal((eGLOBAL)0x1AD) == 0) {\n'),
        ('		drawText(320.0f - width, 416.0f, 1.1f, 0xFF000064, 0.8f, 0.8f, charNames[g_Language.Get()][someCharIdArray[this->cells[this->cursor].id]]);\n',
         '		drawText(320.0f - width, 416.0f, 1.1f, 0xFF000064, 0.8f, 0.8f, charNames[g_Language.Get()][someCharIdArray[this->cells[this->cursor].id]]);\n'
         '		extern void NetCharacterPrice(int character);\n'
         '		NetCharacterPrice(someCharIdArray[this->cells[this->cursor].id]);\n'),
    ],
    # the save points' character page online: characters you don't own are dark, with the price at the bottom.
    # CPauseScreen::SelectItem does the buying.
    'JSRF/Menu/CharacterPortraits.cpp': [
        ('				if (menu->GetItemValue(1, i) == 0) {\n',
         '				extern BOOL NetCharacterMine(int character);\n'
         '				if (menu->GetItemValue(1, i) == 0 && NetCharacterMine(someCharIdArray[menu->GetItemId(1, i)])) {\n'),
        ('		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);\n',
         '		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);\n'
         '		extern void NetCharacterPrice(int character);\n'
         '		NetCharacterPrice(someCharIdArray[menu->GetItemId(1, menu->GetPageSelection(1))]);\n'),
    ],
    # Versus effects (file 5) read entry 25 of g_effectPaths, which has 25. The Xbox read g_effectPathPtcl00_MAYBE
    # next to it, so use that by name. Enemies without effects release file -1, which read zeros on the Xbox and
    # another table here.
    'JSRF/Effect/EffectView.cpp': [
        ('	if (!g_effectFileStates[id].loaded) return;', '	if (id < 0 || !g_effectFileStates[id].loaded) return;'),
        ('	strcpy(g_effectPathBuffer, g_effectPaths[id]);',
         '	extern char * g_effectPathPtcl00_MAYBE[1];\n'
         '	strcpy(g_effectPathBuffer, id == 25 ? g_effectPathPtcl00_MAYBE[0] : g_effectPaths[id]);'),
    ],
    # JSRF_TRACE logs the first player once per 60 Hz frame to compare builds and tick rates: position, speeds,
    # angles, movement state and random number. 0 when there is no player.
    'JSRF/Player/CPlayer.cpp': [('#include "../../MUSASHI/CMGameGL.hpp"\n', '''#include "../../MUSASHI/CMGameGL.hpp"
extern "C" int HostPlayerState(float * f, int * i) {
	if (!g_lpActMan) return 0;
	CPlayer * p = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (!p) return 0;
	f[0] = p->position.x; f[1] = p->position.y; f[2] = p->position.z;
	f[3] = p->speedForwards; f[4] = p->someSpeed;
	i[0] = p->angleX; i[1] = (int)p->angleY; i[2] = p->angleZ; i[3] = (int)p->movementState; i[4] = (int)g_dwRandom;
	return 1;
}
// Hash of the game's state, compared between machines in a network session (host/device.cpp StateHash). Parts: the two
// random numbers, the globals, every player, the action count.
#include "../Core/FRNG.hpp"
static unsigned HashWords(unsigned hash, const void * data, unsigned bytes) {
	const unsigned char * p = (const unsigned char *)data;
	for (unsigned i = 0; i < bytes; i++) hash = (hash ^ p[i]) * 16777619u;
	return hash;
}
extern "C" unsigned HostStateHash(unsigned * parts) {
	parts[0] = parts[1] = parts[2] = parts[3] = 0;
	if (!g_lpActMan) return 0;
	unsigned random[2] = { g_dwRandom, g_fRng.state };
	parts[0] = HashWords(2166136261u, random, sizeof random);
	parts[1] = 2166136261u;
	for (int g = 0; g < GLOBAL_CNT; g++) {
		if (g >= eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER && g < eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + 4) continue;   // addresses
		DWORD value = g_lpActMan->GetGlobal((eGLOBAL)g);
		parts[1] = HashWords(parts[1], &value, sizeof value);
	}
	parts[2] = 2166136261u;
	for (int id = eACTID_PLAYER_MIN; id <= eACTID_PLAYER_MAX; id++) {
		CPlayer * p = (CPlayer *)g_lpActMan->GetAction((eACTID)id);
		if (!p) continue;
		float f[5] = { p->position.x, p->position.y, p->position.z, p->speedForwards, p->someSpeed };
		int i[6] = { id, (int)p->angleX, (int)p->angleY, (int)p->angleZ, (int)p->movementState, (int)p->cans };
		parts[2] = HashWords(HashWords(parts[2], f, sizeof f), i, sizeof i);
	}
	parts[3] = g_lpActMan->m_dwActCount;
	return HashWords(2166136261u, parts, 4 * sizeof *parts);
}
// JSRF_CANS=n: the first player starts with n cans. Returns 0 if there is no player yet.
extern "C" int HostPlayerCans(int n) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p) return 0;
	if (p->cans < n) p->cans = n;
	return 1;
}
// JSRF_AT=x,y,z,angle: moves the first player there when play begins. Takes the numbers of a report's "player" line.
// Returns 0 if there is no player yet.
#include "../Event/PlayerCamera.hpp"
extern "C" int HostPlayerPlace(const float * at, int angleY) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p) return 0;
	p->position.x = p->lastPosition.x = at[0];
	p->position.y = p->lastPosition.y = at[1];
	p->position.z = p->lastPosition.z = at[2];
	p->angleY = (UINT)angleY;
	p->speedForwards = 0.0f;
	// put the camera behind, like a respawn
	if (PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(p->cameraActID)) {
		camera->PlaceBehindPlayer(&camera->pos, &camera->target);
		camera->hasKeptYaw = 0;
	}
	return 1;
}
''')],
}
