"""Small changes to Jet2's sources, by file. Each (old, new) must match exactly once, so the build stops if upstream
changes the text. Applied to build/src by build.py. Whole functions go in x64/<path>, changes for every file in
build.py's X64_REWRITES.
"""

EDITS = {
    # Original bug: the sun shone through walls. Each piece of the line to the sun was tested from its box's smallest
    # corner to its largest, which is only the real line when the sun is ahead on all three axes.
    'JSRF/Effect/CLensFlare.cpp': [],
    # Getters the Xbox's linker folded into another class's. That body reads the wrong offset on x64, where the vtable
    # pointer is larger.
    'JSRF/Mission/CTalkRegistry.hpp': [
        ('GetCharacters();',
         'GetCharacters() { return this->characters; }'),
    ],
    'JSRF/Mission/RacePathManager.hpp': [
                                         # reads 0x0C on the Xbox, after CSaveData's vtable pointer,
        ('GetCollisions();',
         'GetCollisions() { return this->collisions; }'),
        ('GetRails();',
         'GetRails() { return this->fileRails; }'),
    ],
    # second DWORD of g_Language (videoMode)
    'JSRF/Files/Language.hpp': [
                                # the language set in the launcher (host/window.cpp HostLanguage), else English
                                ('extern const int g_videoModeByStandard[4]; // by video standard: 2 for PAL, else 0',
                                 'extern const int g_videoModeByStandard[4]; // by video standard: 2 for PAL, else 0\nextern "C" int HostLanguage(void);\n'
                                 '#include "Europe.hpp"   // a European disc\'s texts'),
                                ('	Language() : id(eLANGUAGE_EN), unused_0x08(0) {',
                                 '	Language() : id((eLANGUAGE)HostLanguage()), unused_0x08(0) {'),
        ('eLANGUAGE Get();', 'eLANGUAGE Get() { return this->id; }'),
        ('UINT GetId();',
         'UINT GetId() { return ((UINT *)this)[1]; }'),
    ],
    # clang miscompiles casting a 32-bit base pointer straight to a class whose base isn't at offset 0 (CActBase,
    # CMissionMember). Go through a native pointer.
    'JSRF/Mission/CNoiseTank.cpp': [],
    'JSRF/Actor/LightBeams.cpp': [],
    # ADXPD_GetNumBlk is also called on an ADXB (ADXSJD_GetBlkSmpl) and reads 0x10 for both. pd must be 32 bits to
    # keep smplblk there, or no ADX stream plays.
    'CRI/cri_adxb.h': [('	void *pd;', '	void * __ptr32 pd;')],
    # This record is copied whole into a SoundBlock whose directSound is a DWORD. x64rewrite.py misses the pointer in
    # the LPDIRECTSOUND typedef. If it is 8 bytes there are no sound effects.
    # Original bug: GetVolumeFraction never sets its result on success. VC7 happened to return something non-negative.
    'MUSASHI/CSoundBuffer.cpp': [
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;',
         '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;'),
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;',
                                  '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;'),
    ],
    'MUSASHI/CStreamSound.cpp': [
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;',
         '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tif (out != NULL) {\n\t\t\t*out = this->frequency;'),
        ('\tHRESULT hr;\n\tif (this->stream != NULL) {\n\t\tif (position != NULL) {\n\t\t\tUINT index = 0;',
         '\tHRESULT hr = S_OK;\n\tif (this->stream != NULL) {\n\t\tif (position != NULL) {\n\t\t\tUINT index = 0;'),
        ('\tHRESULT hr;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;',
                                  '\tHRESULT hr = S_OK;\n\tif (this->directSoundBuffer != NULL) {\n\t\tint fraction;\n\t\tint level = this->volume;')],
    'MUSASHI/CSoundBuffer.hpp': [
],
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
        ('''	for (int i = 0; i < 24; i++) {
		this->playerSoundUsers[i] = 0;''', '''	for (int i = 0; i < 48; i++) {
		this->playerSoundUsers[i] = 0;'''),
        ('BOOL FileManager::BeginReadFromPath(char * filePath, void ** buf) {',
         'BOOL FileManager::BeginReadFromPath(char * filePath, void * __ptr32 * buf) {'),
        # files read from the cache need the size too (HostTalkEventLanguage)
        ('					readSize = GetFileSize(file, NULL);\n', '					readSize = this->fileSize = GetFileSize(file, NULL);\n'),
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
        ('\t\tvDiff(&u->velocity, &u->from, &previous);\n',
         '\t\tvDiff(&u->velocity, &u->from, &previous);\n\t\tif (g_colliderStep != 1.0f) u->velocity.x /= g_colliderStep, u->velocity.y /= g_colliderStep, u->velocity.z /= g_colliderStep;   // frame units (Core/TickRate.hpp)\n'),
        # Original bug: this compared the bytes of the pointer `to` instead of the point, so being pushed through a
        # wall gave a different result on every machine
        ('inline BOOL SameEntries(GrindPath * * a, GrindPath * * b, UINT count) {',
         'inline BOOL SameEntries(GrindPath * __ptr32 * a, GrindPath * __ptr32 * b, UINT count) {'),
        ('''						// decides which end gives the depth
						vDiff(&delta, (D3DVECTOR *)&to, &hit);
						if (vDot(&delta, &plane->normal) < 0.0f) {''',
         '''						// decides which end gives the depth
						vDiff(&delta, to, &hit);
						if (vDot(&delta, &plane->normal) < 0.0f) {'''),
        ('''						// the same defect
						vDiff(&delta, (D3DVECTOR *)&to, &hit);
						if (vDot(&delta, &plane->normal) < 0.0f) {''',
         '''						// the same defect
						vDiff(&delta, to, &hit);
						if (vDot(&delta, &plane->normal) < 0.0f) {'''),
        ('\t\tvDiff(&u->velocity, &u->sphere.centre, &previous);\n',
         '''		vDiff(&u->velocity, &u->sphere.centre, &previous);
		if (g_colliderStep != 1.0f) u->velocity.x /= g_colliderStep, u->velocity.y /= g_colliderStep, u->velocity.z /= g_colliderStep;   // frame units (Core/TickRate.hpp)
'''),
    ],
    # 32-bit view of a native float * (g_lpMatrixStackHead). The upper half is zero.
    'JSRF/Files/EventFiles.cpp': [
        ('	if (info->lookModelCounts[kind] > 0) {\n		CModel ** models;', '	if (info->lookModelCounts[kind] > 0) {\n		CModel * __ptr32 * models;'),
    ],
    # The original reuses the last frame's buffer after the last logo (logoIndex 5). Do it on purpose.
    'JSRF/Menu/CLogoScreen.cpp': [
        ('	const void * logoBuf;\n	switch (logoIndex) {', '	const void * logoBuf = g_legalLogoVertices[this->language];\n	switch (logoIndex) {'),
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
        ('''		this->tagImage.multiplayer = FALSE;
		this->tagReadState = eREADMARKPRESSORTEXPROGRESS_READCHAPTER;
''',
         '''		this->tagImage.multiplayer = FALSE;
		this->tagReadState = HostModGraffitiAny() ? eREADMARKPRESSORTEXPROGRESS_READTAG : eREADMARKPRESSORTEXPROGRESS_READCHAPTER;
'''),
    ],
    'MUSASHI/Thread.cpp': [('			hr = MakeEvent(TRUE, TRUE, &this->doneEvent, NULL);', '			hr = MakeEvent(TRUE, TRUE, OUTP() * &this->doneEvent, NULL);')],
    'JSRF/Effect/ModelShaders.cpp': [('\t\tsource->CreateShadowVolumeList(modelCount, eSHADOWLIST_SHADER, device);', '\t\tsource->CreateShadowVolumeList(modelCount, eSHADOWLIST_SHADER, OUTP() * device);')],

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
        ('#include <string.h>\n', '#include <string.h>\nvoid NetDoorsModel(struct StageBin * stage, struct ModelNode * node, const void * textures);   // JSRF/Mission/NetDoors.cpp\nvoid NetDoorsHalls(struct StageBin * stage);\nvoid NetDoorsStageGone(struct StageBin * stage);\n#include "../Core/DrawDistance.hpp"\nunsigned g_regionsInSight[8];\nextern "C" void HostBackdrop(int on);\nextern "C" void HostSnowView(const float * view);   // host/snow.cpp\nextern "C" int HostFreeCam(void);\n'),
        # the parks' exits (JSRF/Mission/NetDoors.cpp) are cut out as models load and drawn after them
        ('''				if (kind == StageModelRecord::KIND_QUADS || kind == StageModelRecord::KIND_QUADS_BY_MATERIAL) {
					SET_MODEL_FLAG(this->models[model].model, eMODELFLAG_QUADS, TRUE);
				}   // both arms are the same
				if (mode != StageModelRecord::LIGHT_LIT) {
					this->models[model].model->Create(g_pMGameGLInterface, g_drawFactory, node);''',
         '''				NetDoorsModel(this, node, this->models[model].partTextures);
				if (kind == StageModelRecord::KIND_QUADS || kind == StageModelRecord::KIND_QUADS_BY_MATERIAL) {
					SET_MODEL_FLAG(this->models[model].model, eMODELFLAG_QUADS, TRUE);
				}   // both arms are the same
				if (mode != StageModelRecord::LIGHT_LIT) {
					this->models[model].model->Create(g_pMGameGLInterface, g_drawFactory, node);'''),
        ('''	if (this->models != NULL) {
		delete[] this->models;''',
         '''	NetDoorsStageGone(this);
	if (this->models != NULL) {
		delete[] this->models;'''),
        # the free camera can be outside every region, so mark them all
        ('void CStageRegions::UpdateVisibleRegions(D3DVECTOR * position) {\n',
         'static void MarkAll(CStageRegions * regions) {\n'
         '\tfor (UINT r = 0; r < regions->visuals->count; r++)\n'
         '\t\tfor (UINT n = 0; n < regions->visuals->regions[r].visibleCount; n++) {\n'
         '\t\t\tUINT seen = regions->visuals->regions[r].visible[n];\n'
         '\t\t\tregions->visible[seen >> 5] |= 1 << (seen & 0x1F);\n'
         '\t\t}\n'
         '}\n'
         '// Regions in sight from r but missing from its list\n'
         'static const struct { unsigned char regions; unsigned short listed; unsigned char from, seen; } s_seen[] = {\n'
         '#include "SeenRegions.inc"\n'
         '};\n'
         'static void MarkSeen(CStageRegions * regions, UINT r) {\n'
         '\tUINT listed = 0;\n'
         '\tfor (UINT n = 0; n < regions->visuals->count; n++) listed += regions->visuals->regions[n].visibleCount;\n'
         '\tfor (UINT k = 0; k < sizeof s_seen / sizeof *s_seen; k++)\n'
         '\t\tif (s_seen[k].from == r && s_seen[k].regions == regions->visuals->count && s_seen[k].listed == listed)\n'
         '\t\t\tregions->visible[s_seen[k].seen >> 5] |= 1 << (s_seen[k].seen & 0x1F);\n'
         '}\n'
         'void CStageRegions::UpdateVisibleRegions(D3DVECTOR * position) {\n'),
        ('\t\tthis->visible[b] = 0;\n', '\t\tthis->visible[b] = 0;\n\t\tg_regionsInSight[b] = 0;\n'),
        ('\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n\t\t\t\treturn;\n',
         '\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n'
         '\t\t\t\tfor (int b = 0; b < 8; b++) g_regionsInSight[b] = this->visible[b];\n'
         '\t\t\t\tMarkSeen(this, i);\n'
         '\t\t\t\tif (HostFreeCam()) MarkAll(this);\n'
         '\t\t\t\treturn;\n'),
        # the sky must not hide the farther draw distance (host/device.cpp)
        ('\tfor (k = 0; k < 5; k++) {\n\t\tif (this->backdropModels[this->animGroup][k] != NULL) {\n',
         '\tHostSnowView(view);\n\tHostBackdrop(1);\n\tfor (k = 0; k < 5; k++) {\n\t\tif (this->backdropModels[this->animGroup][k] != NULL) {\n'),
        ('this->backdropFrames[this->animGroup][k]);\n\t\t}\n\t}\n\tPopMatrix();\n',
         'this->backdropFrames[this->animGroup][k]);\n\t\t}\n\t}\n\tHostBackdrop(0);\n\tPopMatrix();\n'),
        ('''	}
	SET_SPECULAR(FALSE);
}

// Address: 0x0006B8F0''',
         '''	}
	NetDoorsHalls(this);
	SET_SPECULAR(FALSE);
}

// Address: 0x0006B8F0'''),
        ('''				return;
			}
		}
	}
''',
         '''				return;
			}
		}
	}
	if (HostFreeCam()) MarkAll(this);
'''),
        ('''	StoreMatrix(&matrix);
	matrix._41 = 0.0f;''',
         '''	StoreMatrix(&matrix);
	float view[16];
	memcpy(view, &matrix, sizeof view);
	matrix._41 = 0.0f;'''),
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
        ('''	float depth = sphere->centre.z;
	if (!(depth > farLimit) && g_pMGameGLInterface->SphereVisibility(sphere)) {''',
         '''	float depth = sphere->centre.z;
	nearLimit *= DrawScale();
	fadeStart *= DrawScale();
	farLimit *= DrawScale();
	if (!(depth > farLimit) && g_pMGameGLInterface->SphereVisibility(sphere)) {'''),
    ],
    # pickups, graffiti souls, tapes: fade from 450 to 500
    'JSRF/Player/Pickups.cpp': [
    ],
    # flags: fade from 300 to 400
    'JSRF/Files/CFlagList.cpp': [
        ('#include "CFlagList.hpp"\n', '#include "CFlagList.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('\tif (!(sphere.centre.z > 400.0f)) {', '\tif (!(sphere.centre.z > 400.0f * DrawScale())) {'),
        ('\t\t\tif (sphere.centre.z < 300.0f) {', '\t\t\tif (sphere.centre.z < 300.0f * DrawScale()) {'),
        ('\t\t\t*out = (400.0f - sphere.centre.z) * 0.01f;', '\t\t\t*out = (400.0f * DrawScale() - sphere.centre.z) * (0.01f / DrawScale());'),
    ],
    # litter: fade from 300 to 400
    'JSRF/Actor/CPeople.cpp': [
    ],
    # effects up to 400, their second pass to 50
    'JSRF/Actor/CPeopleList.cpp': [
    ],
    # particles: fade from 800 to 1200
    'JSRF/Effect/CParticleSystem.cpp': [
        # startDelay counts 60 Hz frames, but this runs every draw (g_draw60, Core/TickRate.hpp)
    ],
    # sprayers' outlines up to 600, in Draw and DrawFreezeCam
    'JSRF/Graffiti/CRobo.cpp': [
    ],
    'JSRF/Graffiti/CPlacedRobo.cpp': [
    ],
    # tag marks within 200
    'JSRF/Stage/CSysTagManager.cpp': [
    ],
    'JSRF/Actor/CStageCarObject.cpp': [
        ('#include "CStageCarObject.hpp"\n', '#include "CStageCarObject.hpp"\n#include "../Core/DrawDistance.hpp"\n'
                                             'extern unsigned g_regionsInSight[8];   // JSRF/Files/StageBin.cpp\n'),
        ('					if (dist < 200.0f) {', '					if (dist < 200.0f * DrawScale()) {'),
        # collision and sound follow the stage's lists, not what is drawn
        ('''	case STATE_REST:
		if (this->handle != -1 && g_stageRegions.IsVisible(this->handle)) {''',
         '''	case STATE_REST:
		if (this->handle != -1 && (g_regionsInSight[this->handle >> 5] >> (this->handle & 31) & 1)) {'''),
    ],
    # Original bug: NT 3000 (YoyoB) uses Yoyo's voice file, and Yoyo went silent when NT 3000 was freed. Every disc
    # has pv_yoyob.dat, so give NT 3000 that as file 57.
    'JSRF/Files/PlayerFileLoaders.cpp': [
        # the next loops use this i after the for, which VC7 allowed
        ('		for (UINT i = 0; i < this->pendingCharacter->textureCount; i++) {',
         '		UINT i;\n		for (i = 0; i < this->pendingCharacter->textureCount; i++) {'),
        # readPlayer frees a .dat but keeps the address, and freePlayer could free it again after something else got
        # it. Online play hit this often.
        ('		VirtualFree(this->currentPlayerTempFileBuf, 0, MEM_RELEASE);\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPCMN;',
         '		VirtualFree(this->currentPlayerTempFileBuf, 0, MEM_RELEASE);\n		this->currentPlayerTempFileBuf = NULL;\n		this->nextCurrentCharReadSwitch = eREADPLAYERPROGRESS_READPCMN;'),
        # models with more than ten textures overflowed textureKeys
        # another player's model loads as character | k << 16 from A:\$net\k, without the cache
        ('		wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.bin", g_pczPlayerFileNameMap[this->characterId & 0xFF]);',
         '		if (this->characterId >> 16) wsprintf(pathBuf, "A:\\\\$net\\\\%u\\\\%s.bin", this->characterId >> 16, g_pczPlayerFileNameMap[this->characterId & 0xFF]);\n'
         '		else wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.bin", g_pczPlayerFileNameMap[this->characterId & 0xFF]);'),
        ('\t\twsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.dat", g_pczPlayerFileNameMap[this->characterId & 0xFF]);',
         '''		if (this->characterId >> 16) wsprintf(pathBuf, "A:\\\\$net\\\\%u\\\\%s.dat", this->characterId >> 16, g_pczPlayerFileNameMap[this->characterId & 0xFF]);
		else wsprintf(pathBuf, "D:\\\\Media\\\\Player\\\\%s.dat", g_pczPlayerFileNameMap[this->characterId & 0xFF]);'''),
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
         '		this->nextCurrentCharReadSwitch = eREADCURRENTPLAYERPROGRESS_PARSEPV;\n',
         'makeSoundEffectFilepath(g_PlayerSoundFileMap[charId]), &this->currentPlayerTempFileBuf)) {\n'
         '			if (this->readAttempts > 60) {\n				this->pendingCharacter->pvFileId = g_PlayerSoundFileMap[charId];\n'
         '				this->nextCurrentCharReadSwitch = eREADCURRENTPLAYERPROGRESS_ADDTOLINKEDLIST;\n			}\n'
         '			return FALSE;\n		}\n		this->nextCurrentCharReadSwitch = eREADCURRENTPLAYERPROGRESS_PARSEPV;\n'),
        ('		AddWavInfo(g_PlayerSoundFileMap[this->characterId & 0xFF], this->currentPlayerTempFileBuf);\n'
         '		virtualFree(this->currentPlayerTempFileBuf);\n		UINT charId = this->characterId & 0xFF;\n',
         '		AddWavInfo(VoiceFile(this->characterId), this->currentPlayerTempFileBuf);\n'
         '		virtualFree(this->currentPlayerTempFileBuf);\n		UINT charId = VoiceUser(this->characterId);\n'),
        ('		this->pendingCharacter->pvFileId = g_PlayerSoundFileMap[this->characterId & 0xFF];\n', ''),
        ('			UINT charId = this->pendingCharacter->charId;\n', '			UINT charId = VoiceUser(this->pendingCharacter->charId);\n'),
        ('			if (this->playerSoundUsers[this->pendingCharacter->charId] == 0) {', '			if (*users == 0) {'),
        ('eSFXFILE_PV_YOYO, eSFXFILE_PV_YOYO,',
         'eSFXFILE_PV_YOYO, (eSFXFILE)57,'),
        ('character->textureKeys[character->textureCount++]',
         'if (character->textureCount < 10) character->textureKeys[character->textureCount++]'),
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
    'CRI/mw_rna.c': [('''/* CRI's audio renderer (mwRna): mw_rna.obj of the CRI ADX library. A renderer is a 0xA4 byte slot of a 16 entry
   table; it drives a sound port (drv) from one SJ per channel. */
#include "cri_mwsnd.h"''', '''/* CRI's audio renderer (mwRna): mw_rna.obj of the CRI ADX library. A renderer is a 0xA4 byte slot of a 16 entry
   table; it drives a sound port (drv) from one SJ per channel. */
#define mwRnaEntryTmrFunc mwRnaSetupSnd_declared
#include "cri_mwsnd.h"
#undef mwRnaEntryTmrFunc''')],
    # List heads are native pointers and next is 32 bits, so `SJUNI_CK **link` can't walk both. Track the last chunk
    # instead.
    'CRI/sj_uni.c': [
        ('	for (link = &uni->list[id]; *link != 0; link = &(*link)->next)\n		last = *link;',
         '	for (node = uni->list[id]; node != 0; node = node->next)\n		last = node;\n	link = 0;'),
        ('			*link = node;', '			if (last != 0)\n				last->next = node;\n			else\n				uni->list[id] = node;'),
    ],
    # SJUNI's vtable with 32-bit pointers in static data, which clang won't do from a cast
    # Banks 57 (NT 3000's voice, above) and 60 to 83 (other players' voices, Sound/NetSounds.cpp) are ours
    'JSRF/Sound/SoundBankPlay.cpp': [
        ('\t\tif ((g_bankRecordTables[id][index].flags & SoundBankRecord::FLAG_NO_PLACE) == 0) {',
         '''		extern SoundBankRecord * BankRecords(UINT id);
		if ((BankRecords(id)[index].flags & SoundBankRecord::FLAG_NO_PLACE) == 0) {'''),
        ('CTrtSoundXbox::~CTrtSoundXbox() {\n', 'CTrtSoundXbox::~CTrtSoundXbox() {\n\textern void NetSoundsStop();\n\tNetSoundsStop();\n'),
    ],
    # The font's printf read its arguments off the stack, which only works on x86. Texture slot 500 means none, so
    # don't write past the table when full.
    'JSRF/Core/CTextureSlots.cpp': [
        ('			return node->slot;', '			return node->slot < 500 ? node->slot : -1;'),
        ('				this->slotUsed[node->slot] = FALSE;\n				g_pMGameGLInterface->FreeTextures(node->slot);',
         '				if (node->slot < 500) {\n					this->slotUsed[node->slot] = FALSE;\n					g_pMGameGLInterface->FreeTextures(node->slot);\n				}'),
    ],
    # Clutch's ear was drawn with the other class's pixel shader, which lays the graffiti sheet over it
    'JSRF/Mission/CPaintModel.cpp': [
        ('		if (vertex->SelectShader() >= 0) {\n			if (!constantsSet) {\n				D3DVECTOR4 extra;',
         '		if (pixel == g_lpMusashi->pixelShaders[5]) pixel = g_lpMusashi->pixelShaders[1];\n'
         '		if (vertex->SelectShader() >= 0) {\n			if (!constantsSet) {\n				D3DVECTOR4 extra;'),
    ],
    # the map shows R from the menu sheet, not a PlayStation R2 (host/textures.cpp)
    'JSRF/Hud/CityPausePanel.cpp': [
        ('#include "../Files/Files.hpp"\n', '#include "../Files/Files.hpp"\nextern "C" void HostPlainSheet(int plain);\n'),
        ('''
					this->stick->Draw(this->stickAnim, this->stickFrame);''',
         '''
					HostPlainSheet(1);
                    this->stick->Draw(this->stickAnim, this->stickFrame);
                    HostPlainSheet(0);'''),
    ],
    'JSRF/Hud/MissionPausePanel.cpp': [
        ('#include "../Files/Files.hpp"\n', '#include "../Files/Files.hpp"\nextern "C" void HostPlainSheet(int plain);\n'),
        ('''
				this->stick->Draw(this->stickAnim, this->stickFrame);''',
         '''
				HostPlainSheet(1);
                this->stick->Draw(this->stickAnim, this->stickFrame);
                HostPlainSheet(0);'''),
    ],
    'JSRF/Player/PlayerItems.cpp': [
        ('void CPlayer::die(int animation) {\n',
         'void CPlayer::die(int animation) {\n	extern void HostLog(const char * format, ...);\n'
         '	if (this->cameraActID > 0) HostLog("player: goes down at %.0f %.0f %.0f, %d health left", this->position.x, this->position.y, this->position.z, (int)this->stamina);\n'),
    ],
    'JSRF/Sound/TrtSoundXbox.cpp': [
        ('		this->entries = g_bankRecordTables[id];',
         '		extern SoundBankRecord * BankRecords(UINT id);\n		this->entries = BankRecords(id);'),
        ('\twsprintf(g_soundEffectFilepathBuf, "%s%s", g_soundEffectDir, g_pczSoundEffectFilenames[language][id]);',
         '\textern int VoiceOfOther(UINT id);\n\tint own = VoiceOfOther(id);\n'
         '\twsprintf(g_soundEffectFilepathBuf, "%s%s", own != id ? "A:\\\\$disc\\\\Media\\\\Sounds\\\\SE\\\\" : g_soundEffectDir, own == 57 ? "pv_yoyob.bin" : g_pczSoundEffectFilenames[language][own]);'),
        # other players' sounds too (Sound/NetSounds.cpp)
        ('\t\tthis->managers[id]->Release();\n', '\t\textern void NetSoundsRelease(UINT bank);\n\t\tNetSoundsRelease(id);\n\t\tthis->managers[id]->Release();\n'),
        ('BOOL PauseAllSounds(int paused) {\n', 'BOOL PauseAllSounds(int paused) {\n\textern void NetSoundsPause(BOOL paused);\n\tNetSoundsPause(paused);\n'),
        ('void StopAllSounds() {\n', 'void StopAllSounds() {\n\textern void NetSoundsStop();\n\tNetSoundsStop();\n'),
    ],
    # These advance animations while drawing, which now happens every tick. Frames step by g_drawStep, counters only
    # on g_draw60 (Core/TickRate.hpp).
    #
    # Also the online world's gangs in the graffiti menu (Hud/GangWar.cpp, Graffiti/NetGraffiti.cpp): cells, name, and
    # only your gang's graffiti.
    'JSRF/Graffiti/CGraffitiPicker.cpp': [
        # arrows and WASD act as the D-pad here (host/input.cpp HostCrossMenu)
        ('void CGraffitiPicker::Exec0Default() {\n', 'extern "C" void HostCrossMenu(void);\nvoid CGraffitiPicker::Exec0Default() {\n\tHostCrossMenu();\n'),
        ('''	state = this->state;
	if (state == STATE_PICK_CELL || state == STATE_LOAD_TAG || state == STATE_NOT_READ || state == STATE_SHOW_TAG || state == STATE_HIDE_TAG || state == STATE_ASK) {''',
         '''	state = this->state;
	extern void NetGangMenu(CGraffitiMenu * menu, BOOL board);
	if (menu->padState == 0 && state == 2) NetGangMenu(menu, FALSE);
	if (menu->padState == 0 && state == 3) NetGangMenu(menu, TRUE);
	if (state == STATE_PICK_CELL || state == STATE_LOAD_TAG || state == STATE_NOT_READ || state == STATE_SHOW_TAG || state == STATE_HIDE_TAG || state == STATE_ASK) {'''),
        ('\t\t\tif (!g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, menu->tagIndex)) {\n',
         '\t\t\textern BOOL NetGraffitiLocked(int tag);\n'
         '\t\t\textern void NetGraffitiBuy(int tag);\n'
         '\t\t\tif (NetGraffitiLocked(menu->tagType * 28 + menu->tagIndex)) NetGraffitiBuy(menu->tagType * 28 + menu->tagIndex);\n'
         '\t\t\tif (!g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, menu->tagIndex) || NetGraffitiLocked(menu->tagType * 28 + menu->tagIndex)) {\n'),
    ],
    'JSRF/Graffiti/GraffitiListModels.cpp': [
        ('g_listMotion2Frame += 1.0f;',
         '{ extern float g_drawStep; g_listMotion2Frame += g_drawStep; }'),
        ('g_okIconFrame += 1.0f;',
         '{ extern float g_drawStep; g_okIconFrame += g_drawStep; }'),
        ('g_backIconFrame += 1.0f;',
         '{ extern float g_drawStep; g_backIconFrame += g_drawStep; }'),
        ('\tif (g_cursorPulseRising == FALSE) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_cursorPulseRising == FALSE) {'),
    ],
    'JSRF/Graffiti/GraffitiMenu.cpp': [
        ('g_wallMotionFrame += 1.0f;',
         '{ extern float g_drawStep; g_wallMotionFrame += g_drawStep; }'),
    ],
    'JSRF/Graffiti/GraffitiMenuTypes.cpp': [
        ('g_cursorMotionFrame += 1.0f;',
         '{ extern float g_drawStep; g_cursorMotionFrame += g_drawStep; }'),
        ('menu->scroll += 1.0f;',
         '{ extern float g_drawStep; menu->scroll += g_drawStep; }'),
        ('\tif (g_pulseRising == 0) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_pulseRising == 0) {'),
    ],
    'JSRF/Graffiti/GraffitiTagEdit.cpp': [
        ('\tif (g_cursorBlinkRising == 0) {',
         '\textern BOOL g_draw60;\n\tif (!g_draw60) {\n\t} else if (g_cursorBlinkRising == 0) {'),
        ('\tg_cursorBlinkFrame = (g_cursorBlinkFrame + 1) & 0x3F;',
         '\tg_cursorBlinkFrame = (g_cursorBlinkFrame + (g_draw60 ? 1 : 0)) & 0x3F;'),
    ],
    'JSRF/Graffiti/GraffitiMenuEditor.cpp': [
        ('\tUINT t = (this->blink + 1) & 0x1F;\n\tthis->blink = t;\n\tif (t == 0x10) {',
         '\textern BOOL g_draw60;\n\tUINT t = (this->blink + (g_draw60 ? 1 : 0)) & 0x1F;\n\tthis->blink = t;\n\tif (t == 0x10 && g_draw60) {'),
    ],
    'JSRF/Graffiti/ColourPicker.cpp': [
        # the original writes corners 2 and 3 over the next array
        ('GraffitiVertex g_pickerCursorQuad[2] = {0};', 'GraffitiVertex g_pickerCursorQuad[4] = {0};'),
        ('\tif (++this->pickerBlink > 36) {',
         '''	extern BOOL g_draw60;
	if (g_draw60 && ++this->pickerBlink > 36) {'''),
    ],
    'JSRF/Menu/VersusModeSelect.cpp': [
        # labels from a European disc (src/JSRF/Files/Europe.cpp). These tables are function statics, so swap them
        # where they are used.
        ('kindLabels[this->kind + g_Language.Get() * 2]', 'EuropeFlat(EUROPE_kindLabels, kindLabels)[this->kind + g_Language.Get() * 2]'),
        ('gameLabels[g_Language.Get() * 5 + this->game]', 'EuropeFlat(EUROPE_gameLabels, gameLabels)[g_Language.Get() * 5 + this->game]'),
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
    'JSRF/Mission/CGizaModel.cpp': [
        ('\t\tthis->frame++;\n\t\tif (this->frame >= 3) {',
         '\t\t{ extern BOOL g_draw60; if (g_draw60) this->frame++; }\n\t\tif (this->frame >= 3) {'),
    ],
    'JSRF/Actor/CRibbon.cpp': [
    ],
    'JSRF/Stage/CPlacedBarricade.cpp': [
    ],
    'JSRF/Stage/CBarricade.cpp': [
    ],
    'JSRF/Actor/CSquadEnemy.cpp': [
    ],
    'JSRF/Actor/CPlacedEnemy.cpp': [
    ],
    # Contact functions take a float speed but are called through a table typed with int, which x64 passes in another
    # register.
    'JSRF/Player/CPlayer.hpp': [
        ('\tvoid GroundPlayerContact(int side, float hitSpeed);',
         '\tint GroundPlayerContact(int side, float hitSpeed);'),
        ('\tvoid AirPlayerContact(int side, float hitSpeed);',
         '\tint AirPlayerContact(int side, float hitSpeed);'),
        ('\tvoid GrindRammedContact(int side, float hitSpeed);',
         '\tint GrindRammedContact(int side, float hitSpeed);'),
        ('\tvoid GroundRammedContact(int side, float hitSpeed);',
         '\tint GroundRammedContact(int side, float hitSpeed);'),
        ('\tvoid AirRammedContact(int side, float hitSpeed);',
         '\tint AirRammedContact(int side, float hitSpeed);'),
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
        ('\tcvFsSeek(stm->fh, stm->base + off, 0);\n\treturn cvFsTell(stm->fh) - stm->base;',
         '\tSint32 pos;\n\tADXCRS_Lock();\n\tcvFsSeek(stm->fh, stm->base + off, 0);\n\tpos = cvFsTell(stm->fh) - stm->base;\n\tADXCRS_Unlock();\n\treturn pos;'),
        ('\tif (stm->size == 0) {\n\t\tstm->readBytes = 0;\n\t\tstm->startPos = 0;\n\t\tstm->stat = 3;\n\t\treturn 1;',
         '\tADXCRS_Lock();\n\tif (stm->size == 0) {\n\t\tstm->readBytes = 0;\n\t\tstm->startPos = 0;\n\t\tstm->stat = 3;\n\t\tADXCRS_Unlock();\n\t\treturn 1;'),
        ('\tstm->startPos = ADXSTM_Tell(stm);\n\tstm->rtryCnt = 0;\n',
         '\tstm->startPos = ADXSTM_Tell(stm);\n\tstm->rtryCnt = 0;\n\tADXCRS_Unlock();\n'),
        ('void ADXSTM_Stop(ADX_STM *stm)\n{\n\tstm->stat = 1;\n\tif (stm->busy == 1 && stm->fh != 0) {\n\t\tcvFsStopTr(stm->fh);\n\t\tstm->busy = 0;\n\t}\n',
         'void ADXSTM_Stop(ADX_STM *stm)\n{\n\tADXCRS_Lock();\n\tstm->stat = 1;\n\tif (stm->busy == 1 && stm->fh != 0) {\n\t\tcvFsStopTr(stm->fh);\n\t\tstm->busy = 0;\n\t}\n\tADXCRS_Unlock();\n'),
        ('''	ADXSTMF_SetupHandleMember(stm, fh, ofst, size, sj);
	return stm;
}

// Not in the image: unused, dropped by /OPT:REF.''',
         '''	ADXSTMF_SetupHandleMember(stm, fh, ofst, size, sj);
	ADXCRS_Unlock();
	return stm;
}

// Not in the image: unused, dropped by /OPT:REF.'''),
        ('\t\tADXSTM_Stop(stm);\n',
         '''		ADXCRS_Lock();
		ADXSTM_Stop(stm);
'''),
        ('\t\tADXSTMF_Destroy(stm);\n',
         '''		ADXSTMF_Destroy(stm);
		ADXCRS_Unlock();
'''),
    ],
    'CRI/adx_tlk.c': [
        ('void ADXT_Stop(ADXT adxt)\n{\n',
         'void ADXT_Stop(ADXT adxt)\n{\n\tADXCRS_Lock();\n'),
        ('''	ADXT_StopWithoutLsc(adxt);
}

// The linker folds it into ADXSTM_GetStat.
Sint32 ADXT_GetStat(ADXT adxt)
{
	return adxt->stat;
}

// Address: 0x0013A720''',
         '''	ADXT_StopWithoutLsc(adxt);
	ADXCRS_Unlock();
}

// The linker folds it into ADXSTM_GetStat.
Sint32 ADXT_GetStat(ADXT adxt)
{
	return adxt->stat;
}

// Address: 0x0013A720'''),
        ('\t\tahxdetachfunc(adxt);\n\tif (adxt->used == 1)',
         '\t\tahxdetachfunc(adxt);\n\tADXCRS_Lock();\n\tif (adxt->used == 1)'),
        ('\t\tLSC_Destroy(adxt->lsc);\n\tADXCRS_Lock();\n',
         '\t\tLSC_Destroy(adxt->lsc);\n'),
    ],
    # These forwarding functions didn't declare their arguments and results, and only worked if the registers
    # survived.
    'CRI/adx_rnas.c': [
        ('''extern void mwRnaInit(void);
extern void mwRnaFinish(void);
extern ADXRNA mwRnaCreate(SJ *sjo, Sint32 maxnch);''',
         '''extern ADXRNA mwRnaInit(void);
extern void mwRnaFinish(void);
extern ADXRNA mwRnaCreate(SJ *sjo, Sint32 maxnch);'''),
    ],
    'MUSASHI/ViewVolume.cpp': [
        ('\tg_worldMatrixPtr = this->m_lplpMMatrixCurrentMatrix;',
         '\tg_worldMatrixPtr = (float * *)this->m_lplpMMatrixCurrentMatrix;'),
    ],
    'MUSASHI/DeviceView.cpp': [
        ('''	this->nearZ = nearZ;
	this->fieldOfView = angle;''',
         '''	farZ *= DrawFarScale();
	this->nearZ = nearZ;
	this->fieldOfView = angle;'''),
        ('#include "MGameGL.hpp"\n',
         '''#include "MGameGL.hpp"
#include "../JSRF/Core/DrawDistance.hpp"
'''),
    ],
    'CRI/lsc_ini.c': [
    ],
    'MUSASHI/CMGameGLFont.cpp': [
        ('\twvsprintfA(g_buf, fmt, (char *)((&fmt) + 1));',
         '''	va_list arguments;
	va_start(arguments, fmt);
	wvsprintfA(g_buf, fmt, arguments);
	va_end(arguments);'''),
    ],
    'MUSASHI/Materials.cpp': [
        ('int __stdcall CMGameGL::setMaterial(UINT index) {',
         '''static MaterialSlot s_spareMaterial;
static MaterialSlot * Slot(UINT index) { return index < g_materialSlotCount ? &g_materialSlots[index] : &s_spareMaterial; }
int __stdcall CMGameGL::setMaterial(UINT index) {'''),
        ('''	g_material = &g_materialSlots[index].material;
	D3DDevice_SetMaterial(&g_materialSlots[index].material);''',
         '''	g_material = &Slot(index)->material;
	D3DDevice_SetMaterial(&Slot(index)->material);'''),
        ('\tMaterialSlot * slot = &g_materialSlots[index];',
         '\tMaterialSlot * slot = Slot(index);'),
        ('\tD3DMATERIAL8 * m = &g_materialSlots[index].material;',
         '\tD3DMATERIAL8 * m = &Slot(index)->material;'),
    ],
    'JSRF/Player/CRailSlider.cpp': [
    ],
    'JSRF/Player/PlayerParams.cpp': [
        ('''// The jump curve of the player
float ''',
         '''// The jump curve of the player
__declspec(align(16)) float '''),
        ('''// Address: 0x00215B60
float ''',
         '''// Address: 0x00215B60
__declspec(align(16)) float '''),
        ('''// Address: 0x00215C10
float ''',
         '''// Address: 0x00215C10
__declspec(align(16)) float '''),
    ],
    'JSRF/Event/CFadeManager.cpp': [
        ('#include "CEventCamera.hpp"\n',
         '''#include "CEventCamera.hpp"
#include "../Core/TickRate.hpp"
#include <string.h>
'''),
        ('void CFadeManager::Exec0Default() {\n',
         '''void CFadeManager::Exec0Default() {
	// steps on 60 Hz frames, so that a fade ends on the same frame at every rate, and shows the ticks in between
	TICK_EVERY(this);
	float * part = TickRest(this, 0);
	if (!g_frame) {
		*part += g_step;
		if (this->m_bFadeOver == 0) {
			float shown[4];
			memcpy(shown, this->m_fColour, sizeof(shown));
			for (int i = 0; i < 4; i++) {
				float * colour = &shown[i];
				float end = this->m_fEndColour[i];
				if (*colour < end) {
					*colour += this->m_fSpeed * *part;
					if (*colour > end) {
						*colour = end;
					}
				} else if (*colour > end) {
					*colour -= this->m_fSpeed * *part;
					if (*colour < end) {
						*colour = end;
					}
				}
			}
			this->m_dwCurrentColour = this->PackColour(shown);
		}
		return;
	}
	*part = 0.0f;
'''),
    ],
    'CRI/wxci_crs.c': [
        ('''	Uint32 n;
	for (n = 0; n >= 0; n++) {
''',
         '''	Sint32 n;
	// only while this thread holds it, or this could loop forever
	for (n = 0; adxm_lock_level > 0 && adxm_lock_owner == GetCurrentThreadId(); n++) {
'''),
        ('extern void SVM_Lock(void);\n',
         '''extern void SVM_Lock(void);
extern Sint32 adxm_lock_level;
extern volatile unsigned int adxm_lock_owner;
'''),
    ],
    'CRI/adx_tsvr.c': [
        ('''void ADXT_ExecErrChk(ADXT adxt)
{
	Sint32 stat = adxt->stat;
	if (stat == 3 && adxt->pause_flag == 0 && ADXSJD_GetStat(adxt->sjd) != stat) {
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
	if (stat >= 1 && stat <= 3 && adxt->pause_flag == 0 && ADXSJD_GetStat(adxt->sjd) != 3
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
	if (adxt->stm != 0 && ADXSTM_GetStat(adxt->stm) == 4) {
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
	if (stat == 3 && adxt->pause_flag == 0 && ADXSJD_GetStat(adxt->sjd) != stat) {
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
	if (stat >= 1 && stat <= 3 && adxt->pause_flag == 0 && ADXSJD_GetStat(adxt->sjd) != 3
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
	if (adxt->stm != 0 && ADXSTM_GetStat(adxt->stm) == 4) {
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
    'JSRF/Menu/CharacterPortraits.cpp': [
        ('\t\t\t\tif (menu->GetItemValue(ePAUSEPAGE_CHARACTERS, i) == 0) {\n',
         '''				extern BOOL NetCharacterMine(int character);
				if (menu->GetItemValue(ePAUSEPAGE_CHARACTERS, i) == 0 && NetCharacterMine(g_portraitCharIds[menu->GetItemId(ePAUSEPAGE_CHARACTERS, i)])) {
'''),
    ],
}

# Test hooks and PC-only fixes
HOOKS = {
    'JSRF/Mission/CMissionWindow.cpp': [
        ('''			case ePLAYERWORD_PORTRAIT:
				return g_charPortraitIds[player->charID];''',
         '''			case ePLAYERWORD_PORTRAIT: {
				extern int StatSource(UINT character);
				int source = player->controllerIndex == 0 ? StatSource(player->charID) : -1;
				return g_charPortraitIds[source >= 0 ? source : player->charID];
			}'''),
    ],
    # JSRF_AUTO=1 skips scenes and text boxes (host/start.cpp). Holding start also skips scenes (HostSkipEvent).
    'JSRF/Input/PadHost.hpp': [('extern int g_inputManagerRecreated;',
                                'extern int g_inputManagerRecreated;\nextern "C" int HostAutoSkip(void);\nextern "C" int HostSkipEvent(int startHeld);\n'
                                'extern "C" void HostScreen(const char * format, ...);')],
    # with JSRF_FAST the game outruns the sound, so don't show the disc error for a stream that waits (-2). x64 has
    # this in its own CTrtADXStreamManagerXbox.
    'JSRF/Sound/CTrtADXStreamManagerXbox.cpp': [
    ],
    # src/JSRF/Mission/CMission.cpp has its own copy
    'JSRF/Event/CEventPlayer.cpp': [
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
        ('void drawTextNow(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n',
         'void drawTextNow(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {\n'
         '	str = MenuKeyText(str);\n'),
        ('float TextStringWidth(float scaleFactor, char * text) {\n',
         'float TextStringWidth(float scaleFactor, char * text) {\n'
         '	text = MenuKeyText(text);\n'),
    ],
    # Inset glyph rows by half a texel so filtering doesn't bleed in the row above. Same as
    # src/JSRF/Hud/CTextRenderer.cpp.
    'JSRF/Hud/CTextBox.cpp': [
        ('''		if (this->canSkip != 0
			&& ((g_inputs[0].pressedButtonMask & ePAD_A) || (g_inputs[1].pressedButtonMask & ePAD_A)''', '''		if (this->canSkip != 0
			&& ((HostScreen("text:writing"), HostAutoSkip()) || (g_inputs[0].pressedButtonMask & ePAD_A) || (g_inputs[1].pressedButtonMask & ePAD_A)'''),
        ('''			if (g_inputs[0].pressedButtonMask & ePAD_A) {
				this->AdvanceLine();''', '''			HostScreen("text:written line=%d of=%d %.200s", this->line, this->lineCount, this->buffer);
			if (HostAutoSkip() || (g_inputs[0].pressedButtonMask & ePAD_A)) {
				this->AdvanceLine();'''),
    ],
    # Test scripts (JSRF_SCRIPT, host/script.cpp) need to know which screen reads the pad and what the cursor is on.
    # For the save menu: its list, saving or loading, and which saves are used.
    #
    # bars=0 in jsrf.ini hides the black bars in scenes and talks (host/window.cpp).
    'JSRF/Menu/ScreenBars.cpp': [
        ('\t\tthis->quads->SetDepth(this->depth, 0);\n\t\tif (this->quads->BeginBatch() >= 0) {',
         '\t\tthis->quads->SetDepth(this->depth, 0);\n\t\tif (HostCutsceneBars() && this->quads->BeginBatch() >= 0) {'),
        ('void CScreenBars::DrawListDefault(unsigned phase) {',
         'extern "C" int HostCutsceneBars(void);   // host/window.cpp\nvoid CScreenBars::DrawListDefault(unsigned phase) {'),
    ],
    'JSRF/Menu/CSaveMenu.cpp': [
        ('''		if (this->inputEnabled) {
			InputMenu();''', '''		if (this->inputEnabled) {
			HostScreen("save:%s mode=%s cursor=%d used=%d%d%d", this->current == 0 ? "devices" : this->current == 1 ? "slots" : "confirm",
			           this->mode == 0 ? "save" : "load", this->menus[this->current].cursor, this->slots[0].used == TRUE, this->slots[1].used == TRUE, this->slots[2].used == TRUE);
			InputMenu();'''),
    ],
    # the versus menu's pages, for tests
    'JSRF/Input/VersusModeSelectInput.cpp': [
        ('\t\tthis->MergePadButtons();\n\t\tswitch (this->step) {',
         '\t\tthis->MergePadButtons();\n\t\tHostScreen("versus:game step=%d kind=%d game=%d stage=%d", this->step, this->kind, this->game, this->stage);\n\t\tswitch (this->step) {'),
    ],
    'JSRF/Menu/VersusTagSelectSteps.cpp': [
        ('\t\t\tthis->StepPulse();\n\t\t\tfor (int i = 0; i < 4; i++) {',
         '\t\t\tthis->StepPulse();\n\t\t\tHostScreen("versus:graffiti state=%d type=%d tag=%d", this->players[0].state, this->players[0].type, this->players[0].tag);\n\t\t\tfor (int i = 0; i < 4; i++) {'),
    ],
    # the logos (coming in, shown, going out), then the legal screen, which can't be skipped for seven seconds
    'JSRF/Menu/CLogoScreen.cpp': [
        ('''void CLogoScreen::Exec0Default() {
	g_lpActMan->DrawChildren();''', '''void CLogoScreen::Exec0Default() {
	if (this->logoDisplayState < 12) HostScreen("logos logo=%d %s", (int)this->logoDisplayState / 3, this->logoDisplayState % 3 == 0 ? "in" : this->logoDisplayState % 3 == 1 ? "shown" : "out");
	else HostScreen("logos legal");
	g_lpActMan->DrawChildren();'''),
    ],
    'JSRF/Actor/CSysPortalManager.cpp': [
        ('#include "../Hud/Timer.hpp"\n', '#include "../Hud/Timer.hpp"\nextern "C" void HostScreen(const char * format, ...);   // host/script.cpp\n'),
        ('''	case STATE_READS_INPUT:
		if (this->controller >= 0) {
			this->CheckOwnerPadInput();''', '''	case STATE_READS_INPUT:
		HostScreen("message %s", this->message ? this->message : "");
		if (this->controller >= 0) {
			this->CheckOwnerPadInput();'''),
    ],
    # two-choice box, cursor 0 is Yes
    'JSRF/Menu/CChoiceBox.cpp': [
        # Quit to Desktop on the title uses this without a mission, and any pad answers
        ('		if (!this->ShowMissingPad() && mission != NULL) {\n			if (((CMission *)mission)->bin->multipleControllers == 0) {',
         '		if (mission == NULL) {\n			this->ReadChoiceAnyPad();\n		} else if (!this->ShowMissingPad()) {\n			if (((CMission *)mission)->bin->multipleControllers == 0) {'),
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
        ('				if (entry->size != 0) parseEventDatDialogue(info, (UINT *)(entry + 1), this->eventState.language);',
         '				if (entry->size != 0) HostEventDialogue(entry + 1, entry->size);\n'
         '				if (entry->size != 0) parseEventDatDialogue(info, (UINT *)(entry + 1), this->eventState.language);'),
    ],
    # Menu text from a European disc (src/JSRF/Files/Europe.cpp). Globals are set before the game starts, function
    # statics where they are used.
    'JSRF/Jet2.cpp': [
        ('#include "Event/Action.hpp"\n', '#include "Event/Action.hpp"\n#include "Files/Europe.hpp"\n'),
        ('\tg_lpActMan = new CActMan(NULL, 0);', '\tEuropeTexts();\n\tg_lpActMan = new CActMan(NULL, 0);'),
    ],
    'JSRF/Menu/CharacterGridMenu.cpp': [
        ('void CCharacterGrid::Exec0Default() {\n', 'extern "C" void HostScreen(const char * format, ...);   // host/script.cpp\nvoid CCharacterGrid::Exec0Default() {\n'),
        ('\tcase STATE_PICK:\n\t\tthis->ArePadsConnected();\n\t\tif', '\tcase STATE_PICK:\n\t\tHostScreen("versus:characters");\n\t\tthis->ArePadsConnected();\n\t\tif'),
        # an empty seat's cell is -1 in a DWORD, which only wraps around in 32 bits
        ('\t\t\t\t\tthis->cells[this->cursorCell[i]].picked = 0;', '\t\t\t\t\tif (this->cursorCell[i] != -1) this->cells[this->cursorCell[i]].picked = 0;'),
        ('\tcase STATE_CONFIRM: {\n\t\tthis->ArePadsConnected();', '\tcase STATE_CONFIRM: {\n\t\tHostScreen("versus:confirm choice=%d", this->choice);\n\t\tthis->ArePadsConnected();'),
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
        ('		strcat(path, filename);\n		if (this->BeginReadFromPath(path, (void **)&this->eventFileBuf)) {',
         '		strcat(path, HostTalkEventFile(filename));\n		if (this->BeginReadFromPath(path, (void **)&this->eventFileBuf)) {'),
        ('			parseTalkEvent((UINT *)this->eventFileBuf, *link, (eLANGUAGE)this->eventState.language);',
         '			parseTalkEvent((UINT *)this->eventFileBuf, *link, (eLANGUAGE)HostTalkEventLanguage(this->eventFileBuf, this->fileSize, this->eventState.language));'),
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
    ],
    # controller 4 reads g_inputs[4], which is g_activeControllerInput. host/globals.asm keeps them adjacent.
    'JSRF/Input/PadHost.cpp': [
        ('Inputs g_inputs[4] = { 0 };\n',
         '// g_inputs[4]: host/globals.asm\ntypedef char InputsSize[sizeof(Inputs) == 0x40];   // must match globals.asm\n'),
        ('Inputs g_activeControllerInput = { 0 };\n',
         '// g_activeControllerInput: host/globals.asm, right after g_inputs\n'),
    ],
    # accept saves signed by an Xbox or xemu (host/files.cpp HostSignatureCompare)
    'JSRF/Mission/CModel.cpp': [('#include "../../MUSASHI/CMGameGL.hpp"\n', '#include "../../MUSASHI/CMGameGL.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Menu/VersusTagSaves.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Files/FileManager.cpp': [
        # online arenas load versus missions (src/JSRF/Mission/NetDoors.cpp)
        ('\t\treadOk = this->BeginReadFromPath(missionBinPath, ', '\t\tNetDoorsPath(missionBinPath, this->missionId);\n\t\treadOk = this->BeginReadFromPath(missionBinPath, '),
        ('\t\treadOk = this->BeginReadFromPath(path, (void **)&this->missionDatFile);', '''		NetDoorsPath(path, this->missionDatId);
		readOk = this->BeginReadFromPath(path, (void **)&this->missionDatFile);'''),
        # pictures in mods/graffiti replace the player's graffiti (host/textures.cpp HostModGraffiti), except in
        # versus
        ('\tUINT n = 0;\n\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->tagImage.multiplayer)) {\n\t\tfor (UINT row = y * 32;',
         '\tUINT n = 0;\n\tstatic DWORD s_modTag[0x10000];\n\tif (gang == 0 && !this->tagImage.multiplayer && HostModGraffiti(size, s_modTag)) {\n'
         '\t\tfor (UINT row = y * 32; row < (y + h) * 32; row++)\n\t\t\tfor (UINT col = x * 128; col < (x + w) * 128; col++) g_combinedImage[row * 1024 + col] = s_modTag[n++];\n'
         '\t\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->tagImage.multiplayer)) VirtualFree(this->tagImage.file, 0, MEM_RELEASE), this->tagImage.file = NULL;\n'
         '\t\treturn;\n\t}\n'
         '\tif (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->tagImage.multiplayer)) {\n\t\tfor (UINT row = y * 32;'),
        # a new game copies the disc's finished sheet of graffiti, which can't have the player's pictures in it
        # the graffiti file was freed after each picture and again at the end
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002D950',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\tthis->tagImage.file = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002D950'),
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002D9D0',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\tthis->tagImage.file = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002D9D0'),
        ('\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\treturn TRUE;\n}\n\n// Address: 0x0002DA70',
         '\tCloseHandle(hFile);\n\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\tthis->tagImage.file = NULL;\n\treturn TRUE;\n}\n\n// Address: 0x0002DA70'),
        ('\t\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\t\treturn;\n\t}\n', '\t\tVirtualFree(this->tagImage.file, 0, MEM_RELEASE);\n\t\tthis->tagImage.file = NULL;\n\t\treturn;\n\t}\n'),
        ('#include "Language.hpp"\n', '#include "Language.hpp"\nvoid NetDoorsPath(char * path, UINT missionId);\nextern "C" int HostModGraffiti(int size, void * out);\nextern "C" int HostModGraffitiAny(void);\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    # names of the online doors (src/JSRF/Mission/NetDoors.cpp)
    'JSRF/Mission/MissionWindowInterface.cpp': [('\t\t\tif (entry < 23) {', '\t\t\tif (entry < 23 || entry >= 0x100) {')],
    'JSRF/Graffiti/GraffitiTagSave.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    # the save points' character page online: characters you don't own are dark, with the price at the bottom.
    # CPauseScreen::SelectItem does the buying.
    'JSRF/Menu/CharacterPortraits.cpp': [
        ('		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);\n',
         '		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);\n'
         '		extern void NetCharacterPrice(int character);\n'
         '		NetCharacterPrice(g_portraitCharIds[menu->GetItemId(1, menu->GetPageSelection(1))]);\n'),
    ],
    # Enemies without effects release file -1, which read zeros on the Xbox and another table here.
    'JSRF/Files/EffectAndStageObjFiles.cpp': [
        ('	if (!g_effectFileStates[id].loaded) return;', '	if (id < 0 || !g_effectFileStates[id].loaded) return;'),
    ],
    # JSRF_TRACE logs the first player once per 60 Hz frame to compare builds and tick rates: position, speeds,
    # angles, movement state and random number. 0 when there is no player.
    'JSRF/Player/Pickups.cpp': [],
}
