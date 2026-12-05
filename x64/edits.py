"""Small changes to Jet2's sources for x64 (and the port's test hooks), by file: each (old, new) must occur exactly once in the file as Jet2
has it, so a change upstream that moves the text stops the build instead of passing unpatched. build.py applies
them to build/src. Changes of a function written in assembly are whole functions in x64/<path> instead, and
changes that fit every file are X64_REWRITES of build.py."""

EDITS = {
    # Getters the Xbox's linker folded into one body of another class, which build.py's x64_aliases would link to that
    # body again: it reads a member of CCarriedBall (or CSaveData), whose vtable pointer is eight bytes on x64, so it
    # reads four bytes further on than the other class has its member. Each has a body of its own here.
    'JSRF/Mission/CTalkRegistry.hpp': [('	TalkCharacterNode * GetCharacters();   // the body is CCarriedBall::GetFirstDWORDMember\'s, folded with it',
                                        '	TalkCharacterNode * GetCharacters() { return this->characters; }')],
    'JSRF/Mission/RacePathManager.hpp': [('	StageCollisions * GetCollisions();   // the body is CCarriedBall::GetSecondDWORDMember\'s, folded with it',
                                          '	StageCollisions * GetCollisions() { return this->collisions; }'),
                                         # CSaveData::GetSpawnPosIndex's body reads 0x0C on the Xbox, behind CSaveData's vtable pointer
                                         ("	StageRails * GetRails();             // the body is CSaveData::GetSpawnPosIndex's, folded with it",
                                          '	StageRails * GetRails() { return this->fileRails; }')],
    # the second DWORD of g_Language (videoMode): Language has no vtable, so it does not move on x64
    'JSRF/Files/Language.hpp': [("	UINT GetId_MAYBE(); // the body is CCarriedBall::GetFirstDWORDMember's, folded with it",
                                 '	UINT GetId_MAYBE() { return ((UINT *)this)[1]; }')],
    # A 32-bit pointer to a base cast straight to the class that has the base further on than its start
    # (CActBase, CPathNode): the current compiler drops the assignment in a loop (the members' walk drew the first
    # one forever, mission 6,15) or fails outright. Through a native pointer first, it is a plain cast.
    'JSRF/Mission/CObjectiveTarget.cpp': [('				member = (CObjectiveTarget *)member->next;',
                                           '				member = (CObjectiveTarget *)(CPathNode *)member->next;')],
    'JSRF/Effect/ShadowVolumes.cpp': [('			node = static_cast<CPathThrower_MAYBE *>(node->next);',
                                       '			node = static_cast<CPathThrower_MAYBE *>((CPathNode *)node->next);')],
    # ADXB keeps its callbacks among its members, so tools/x64rewrite.py leaves its pointers native; but the decoder's
    # ADXPD_GetNumBlk, which the Xbox's linker folded with ADXB's getter of the samples of a block, is called on the
    # ADXB too (ADXSJD_GetBlkSmpl), and reads 0x10 for both. With pd 32-bit, smplblk is at 0x10 again: before it, the
    # format bytes were read as the samples of a block, and no ADX stream (music, voice) ever began to play.
    'CRI/cri_adxb.h': [('	void *pd;', '	void * __ptr32 pd;')],
    # A view of CChaseWalker_MAYBE (whose PoseModel it calls on itself): its first word is the walker's vtable pointer
    'JSRF/Core/AnimationMachine.hpp': [('	BYTE                pad_0x00[4];\n	CFlock *', '	void *              vtable_MAYBE;   // the walker\'s vtable pointer\n	CFlock *')],
    # The walker's parts (Progress *) seen as an AnimationFile: models[2] is the first part's meshes (Progress, 0x08),
    # four bytes further on behind Progress's eight-byte vtable pointer
    'JSRF/Core/AnimationMachine.cpp': [
        ('PoseTreeBlend(this->file->models[2], (Motion *)pose', 'PoseTreeBlend(this->file->models[2 + (sizeof(void *) - 4) / 4], (Motion *)pose'),
        ('PoseTreeAtTime(this->file->models[2]', 'PoseTreeAtTime(this->file->models[2 + (sizeof(void *) - 4) / 4]'),
        ('PoseTree(this->file->models[2]', 'PoseTree(this->file->models[2 + (sizeof(void *) - 4) / 4]'),
        ('PoseTreeBlend(this->file->models[2], this->pose1', 'PoseTreeBlend(this->file->models[2 + (sizeof(void *) - 4) / 4], this->pose1'),
    ],
    # CFillBar (the speed gauge) reads entries 4 and 5 of these four, which on the Xbox were the table after them,
    # g_fillBarPlaces_MAYBE: the bottom right. The current compiler does not keep the globals in that order, and the
    # gauge was drawn at the top in the middle. The two are entries of the table of their own here.
    'JSRF/Hud/NumberCounter.cpp': [('float g_gaugeOffsets[4][2] = { { 395.0f, 42.0f }, { 395.0f, 42.0f }, { 329.0f, 29.0f }, { 436.0f, 422.0f } };',
                                    'float g_gaugeOffsets[6][2] = { { 395.0f, 42.0f }, { 395.0f, 42.0f }, { 329.0f, 29.0f }, { 436.0f, 422.0f }, { 436.0f, 422.0f }, { 436.0f, 422.0f } };')],
    # The sound objects' creation record is copied whole into a SoundBlock (CSoundBuffer::AddBlock, StreamSoundOpen),
    # whose directSound is a DWORD: in the record and its SoundDesc view it is an LPDIRECTSOUND, which
    # tools/x64rewrite.py does not see as a pointer (the star is in the typedef), so it stayed eight bytes and
    # everything after it reached the block four bytes early. The sounds of every bank were opened at the address
    # of their flags, and the game had no sound effects. A 32-bit pointer here, as the block has it.
    'MUSASHI/SoundSystemFactory.hpp': [('	LPDIRECTSOUND directSound; // 0x08', '	IDirectSound * directSound; // 0x08')],
    'MUSASHI/CSoundBuffer.hpp': [('	LPDIRECTSOUND  directSound;  // 0x008', '	IDirectSound *  directSound;  // 0x008')],
    # A view of the part models (Progress): Progress's drawEntry and drawEntryRange, at 0x64 and 0x68, are pointers to
    # member functions, eight bytes each on x64, so what follows them is eight bytes further on
    'JSRF/Event/EventPlayerTypes.hpp': [('	BYTE  pad_0x60[0x74 - 0x60];', '	BYTE  pad_0x60[0x74 - 0x60 + 8];   // x64: the two member function pointers of Progress')],
    # The libraries' export blocks are the globals that follow the version word, read as a structure: the current
    # compiler does not keep separate globals in that order, so the block is a structure of its own here.
    'MUSASHI/MMath.cpp': [
        ('''	g_scratchStateCopy_MAYBE = g_scratchState_MAYBE;
	return &g_dwMMathVersion;''', '''	g_scratchStateCopy_MAYBE = g_scratchState_MAYBE;
	static SMMathExport block;
	block.version.m_dwVersion = g_dwMMathVersion;
	block.m_lpSinCosTable = g_lpSinCosTable;
	return (unsigned int *)&block;'''),
        # the address of the identity matrix, kept as the look-at pointer (the matrix code reads it as a float *)
        ('float** g_lpMMatrixLookAt = (float* *)&g_identityFloats;', 'float** g_lpMMatrixLookAt = (float* *)(void *)&g_identityFloats;'),
    ],
    'MUSASHI/MMatrix.cpp': [
        ('''	g_lpMatrixStackBaseExported  = g_lpMatrixStackBase;
	return &g_MMatrixVersion;''', '''	g_lpMatrixStackBaseExported  = g_lpMatrixStackBase;
	static SMMatrixExport block;
	block.m_Version = g_MMatrixVersion;
	block.m_lplpCurrentMatrix = (float * __ptr32 *)g_lplpCurrentMatrixExported;   // a native slot: see DeviceLights
	block.m_lpMatrixStack = g_lpMatrixStackBaseExported;
	return &block.m_Version;'''),
        ('			g_lplpCurrentMatrix = lpState->m_lplpCurrentMatrix;', '			g_lplpCurrentMatrix = (float * *)lpState->m_lplpCurrentMatrix;'),
    ],
    # The pointer members are 32 bits (tools/x64rewrite.py). What follows says so where the code takes their
    # address in a way the generated fixes (x64/ptr32_fixes.py) do not cover.
    # BeginReadFromPath keeps the address of the member it reads the file into, and writes it when the read is done
    'JSRF/Files/FileManager.hpp': [
        ('BOOL BeginReadFromPath(char * filePath, void ** buf);', 'BOOL BeginReadFromPath(char * filePath, void * __ptr32 * buf);'),
    ],
    'JSRF/Files/FileTypeReaders.cpp': [
        ('BOOL FileManager::BeginReadFromPath(char * filePath, void ** buf) {',
         'BOOL FileManager::BeginReadFromPath(char * filePath, void * __ptr32 * buf) {'),
    ],
    # the lock event is made into a native pointer, then kept in the member
    'MUSASHI/CAlertableThread.cpp': [
        ('			void * * slot = (void * *)&this->lock;', '			void * lockOut = NULL;\n			void * * slot = &lockOut;'),
        ('			hr = MakeNamedEvent(0, 1, 1, 0, slot, NULL);', '			hr = MakeNamedEvent(0, 1, 1, 0, slot, NULL);\n			this->lock = (CEventGroup *)lockOut;'),
    ],
    # the lists' ends are the addresses of 32-bit links
    'JSRF/Stage/CSysColiManager.cpp': [
        ('	this->objectGrindPathListEnds[bucket] = (void * *)&rail->bucketNext;', '	this->objectGrindPathListEnds[bucket] = (void * __ptr32 *)&rail->bucketNext;'),
        ('	this->objectGrindPathsEnd = (void * *)&rail->next;', '	this->objectGrindPathsEnd = (void * __ptr32 *)&rail->next;'),
        ('	this->objectCollisionListEnds[bucket] = (void * *)&node->bucketNext;', '	this->objectCollisionListEnds[bucket] = (void * __ptr32 *)&node->bucketNext;'),
        ('	this->objectCollisionsEnd = (void * *)&node->next;', '	this->objectCollisionsEnd = (void * __ptr32 *)&node->next;'),
        # the entries compared are 32-bit pointers
        ('inline BOOL SameEntries(void * * a, void * * b, UINT count) {', 'inline BOOL SameEntries(void * __ptr32 * a, void * __ptr32 * b, UINT count) {'),
        ('				if (SameEntries((void * *)&candidates->stageGrindPathResults[i], (void * *)&candidates->stageGrindPathResults[k], 1)) {',
         '				if (SameEntries((void * __ptr32 *)&candidates->stageGrindPathResults[i], (void * __ptr32 *)&candidates->stageGrindPathResults[k], 1)) {'),
    ],
    # the matrix slot is a native float * (g_lpMatrixStackHead): a 32-bit view of it reads and writes it whole,
    # its upper half being zero below 2 GB
    'MUSASHI/DeviceLights.cpp': [
        ('	g_worldMatrixPtr = this->m_lplpMMatrixCurrentMatrix;', '	g_worldMatrixPtr = (float * *)this->m_lplpMMatrixCurrentMatrix;'),
        # the draw distance (src/JSRF/Core/DrawDistance.hpp): the far plane, of the picture and of the visibility tests
        ('#include "fold_DeviceLights.h"\n', '#include "fold_DeviceLights.h"\n#include "../JSRF/Core/DrawDistance.hpp"\n'),
        ('	this->nearZ = nearZ;\n	this->fieldOfView = angle;', '	farZ *= DrawFarScale();\n	this->nearZ = nearZ;\n	this->fieldOfView = angle;'),
    ],
    'JSRF/Files/EventFiles.cpp': [
        ('	if (info->lookModelCnts[kind] > 0) {\n		Progress ** models;', '	if (info->lookModelCnts[kind] > 0) {\n		Progress * __ptr32 * models;'),
    ],
    # The shared records are indexed past the 25 Jet2 declares (to 38 at least): on the Xbox they run on into the
    # 0x380 bytes behind them, which Jet2 has as g_effectScratch_MAYBE. Here they have that room themselves.
    'JSRF/Effect/EffectTables.cpp': [
        ('EffectRecordList g_effectSharedRecords[25] = { 0 };', 'EffectRecordList g_effectSharedRecords[25 + 0x380 / 8] = { 0 };'),
    ],
    'JSRF/Effect/EffectView.hpp': [
        ('extern EffectRecordList g_effectSharedRecords[25];', 'extern EffectRecordList g_effectSharedRecords[25 + 0x380 / 8];'),
    ],
    # Past the last logo (logoIndex 5, while the opening hands over) no case sets the buffer: the original then
    # draws what the slot held from the frame before, the legal screen's, which here it does on purpose.
    'JSRF/Menu/Opening.cpp': [
        ('	const void * logoBuf;\n	switch (logoIndex) {', '	const void * logoBuf = legalLogoBufs[this->language];\n	switch (logoIndex) {'),
    ],
    # the mesh slot is a file entry's first word, a 32-bit pointer
    'JSRF/Core/CBatchBuffer.hpp': [
        ('MeshDescription ** meshSlot', 'MeshDescription * __ptr32 * meshSlot'),
    ],
    'JSRF/Core/CBatchBuffer.cpp': [
        ('MeshDescription ** meshSlot', 'MeshDescription * __ptr32 * meshSlot'),
    ],
    'JSRF/Files/FileManager.cpp': [
        ('(MeshDescription **)&mesh->first);', '(MeshDescription * __ptr32 *)&mesh->first);'),
    ],
    # Arrays of native pointers the libraries allocate at four bytes a pointer
    'MUSASHI/GraphicsInitialize.cpp': [
        ('	UINT size = params->textureSlots * 9;', '	UINT size = params->textureSlots * (2 * sizeof(void *) + 1);   // the textures, the depth buffers, a byte'),
        ('	void ** allocation = (void **)GlobalAlloc(0x40, 0x800);', '	void ** allocation = (void **)GlobalAlloc(0x40, 0x200 * sizeof(void *));'),
        ('		allocation = (void **)GlobalAlloc(0x40, g_resourceCount * 4 + 0x800);',
         '		allocation = (void **)GlobalAlloc(0x40, (g_resourceCount + 0x200) * sizeof(void *));'),
        ('		memcpy(allocation, g_resources, g_resourceCount * 4);',
         '		memcpy(allocation, g_resources, g_resourceCount * sizeof(void *));'),
    ],
    'MUSASHI/QuadDrawing.cpp': [
        ('			grown = (void * *)GlobalAlloc(0x40, g_registryCapacity * 4 + 0x800);',
         '			grown = (void * *)GlobalAlloc(0x40, (g_registryCapacity + 0x200) * sizeof(void *));'),
        ('			memcpy(grown, g_registry, g_registryCapacity * 4);',
         '			memcpy(grown, g_registry, g_registryCapacity * sizeof(void *));'),
        ('			void * * registry = (void * *)GlobalAlloc(0x40, 0x800);', '			void * * registry = (void * *)GlobalAlloc(0x40, 0x200 * sizeof(void *));'),
    ],
    # the sprite twelve words before the alpha: a 32-bit member
    'JSRF/Mission/Countdown.cpp': [
        ('                Progress *&sprite = *(Progress **)((BYTE *)alpha - 0x30);',
         '                Progress * __ptr32 &sprite = *(Progress * __ptr32 *)((BYTE *)alpha - 0x30);'),
    ],
    'MUSASHI/Thread.cpp': [('			hr = MakeEvent(1, 1, slot, NULL);', '			hr = MakeEvent(1, 1, OUTP() * slot, NULL);')],
    'JSRF/Effect/SkinShaders.cpp': [('		source->CreateList(modelCount, 1, device);', '		source->CreateList(modelCount, 1, OUTP() * device);')],
    'MUSASHI/CurveBase.hpp': [
        # the key descriptor is all pointers: at a 32-byte boundary it needs 31 bytes and its own size
        ('BYTE       keyBuffer[0x40];', 'BYTE       keyBuffer[0x20 + sizeof(CurveKeys)];'),
    ],

    # The draw distance (src/JSRF/Core/DrawDistance.hpp): every distance past which something is left out or faded,
    # times DrawScale(), 1 as on the Xbox. The far plane is MUSASHI/DeviceLights.cpp's above (DrawFarScale), fog
    # host/device.cpp's.
    # What decides by distance in play (an enemy off screen, 0x1000000; an effect sequence at rest past 300) is left.
    # The stage's visibility regions (what can be seen from where, not a distance): the stage's lists, made for the
    # original's reach and wrong in places even at it, are drawn as they are until DrawAll(), then every region; the game's
    # logic keeps to the lists (g_regionsInSight, for a stage car's collision and sound); with the camera in no region (an
    # event shot from far away shows no stage), none, as the original
    'JSRF/Files/StageBin.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\nunsigned g_regionsInSight[8];\n'),
        ('\t\tthis->visible[b] = 0;\n', '\t\tthis->visible[b] = 0;\n\t\tg_regionsInSight[b] = 0;\n'),
        ('\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n\t\t\t\treturn;\n',
         '\t\t\t\t\tthis->visible[id >> 5] |= 1 << (id & 0x1F);\n\t\t\t\t}\n'
         '\t\t\t\tfor (int b = 0; b < 8; b++) g_regionsInSight[b] = this->visible[b];\n'
         '\t\t\t\tif (DrawAll())\n'
         '\t\t\t\t\tfor (int b = 0; b < 8; b++) this->visible[b] = 0xFFFFFFFF;\n'
         '\t\t\t\treturn;\n'),
    ],
    # stage objects, cars, doors, shards, sparks: whole to 400, faded to 500
    'JSRF/Stage/StageObjectHelpers.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('		if (*out <= 400.0f) {', '		if (*out <= 400.0f * DrawScale()) {'),
        ('		if (*out < 500.0f) {', '		if (*out < 500.0f * DrawScale()) {'),
        ('		if (*out > 500.0f) {', '		if (*out > 500.0f * DrawScale()) {'),
        ('	float fade = 1.0f - (value - 400.0f) * 0.01f;', '	float fade = 1.0f - (value - 400.0f * DrawScale()) * (0.01f / DrawScale());'),
    ],
    # walkers, cops, enemies, birds, objective targets: their near, fade and far (the outline goes at the fade)
    'JSRF/Mission/CMissionGeometry.cpp': [
        ('#include "CMissionGeometry.hpp"\n', '#include "CMissionGeometry.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	float depth = position->z;\n	if (!(depth > farLimit)',
         '	float depth = position->z;\n	nearLimit *= DrawScale();\n	fadeStart *= DrawScale();\n	farLimit *= DrawScale();\n	if (!(depth > farLimit)'),
    ],
    # pickups, graffiti souls, tapes: faded from 450 to 500
    'JSRF/Player/CPlayer.cpp': [
        ('#include "CPlayer.hpp"\n', '#include "CPlayer.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	if (!(v.z > 500.0f)) {', '	if (!(v.z > 500.0f * DrawScale())) {'),
        ('			if (v.z < 450.0f) {', '			if (v.z < 450.0f * DrawScale()) {'),
        ('			*out = (500.0f - v.z) * 0.02f;', '			*out = (500.0f * DrawScale() - v.z) * (0.02f / DrawScale());'),
    ],
    # flags: faded from 300 to 400
    'JSRF/Files/CFlagListAllocated.cpp': [
        ('#include "CFlagListAllocated.hpp"\n', '#include "CFlagListAllocated.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	if (!(v.z > 400.0f)) {', '	if (!(v.z > 400.0f * DrawScale())) {'),
        ('			if (v.z < 300.0f) {', '			if (v.z < 300.0f * DrawScale()) {'),
        ('			*out = (400.0f - v.z) * 0.01f;', '			*out = (400.0f * DrawScale() - v.z) * (0.01f / DrawScale());'),
    ],
    # scattered litter and the like: faded from 300 to 400
    'JSRF/Effect/ScatterEffect.cpp': [
        ('#include "CScatterEffect_MAYBE.hpp"\n', '#include "CScatterEffect_MAYBE.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('			object->alphaOverride = (400.0f - this->cameraDistance) * 0.01f;',
         '			object->alphaOverride = (400.0f * DrawScale() - this->cameraDistance) * (0.01f / DrawScale());'),
        ('	if (depth < 400.0f) {', '	if (depth < 400.0f * DrawScale()) {'),
        ('				if (this->cameraDistance < 300.0f) {', '				if (this->cameraDistance < 300.0f * DrawScale()) {'),
    ],
    # the effect elements run and draw to 400, their second pass to 50
    'JSRF/Effect/CEffectList.cpp': [
        ('#include "CEffectList.hpp"\n', '#include "CEffectList.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('		if (element->cameraDistance < 400.0f) {', '		if (element->cameraDistance < 400.0f * DrawScale()) {'),
        ('		if (element->cameraDistance <= 400.0f && ', '		if (element->cameraDistance <= 400.0f * DrawScale() && '),
        ('element->cameraDistance <= 50.0f) {', 'element->cameraDistance <= 50.0f * DrawScale()) {'),
    ],
    # particles: faded from 800 to 1200
    'JSRF/Effect/CParticleSystem.cpp': [
        ('#include "../Musashi.hpp"\n', '#include "../Musashi.hpp"\n#include "../Core/DrawDistance.hpp"\n'),
        ('	this->fadeNear = 800.0f;\n	this->fadeFar = 1200.0f;', '	this->fadeNear = 800.0f * DrawScale();\n	this->fadeFar = 1200.0f * DrawScale();'),
    ],
    # sprayers' outlines to 600 (Draw's first, then DrawEvent_MAYBE's, the one left)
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
    # graffiti tags' marks spread out within 200
    'JSRF/Stage/CSysTagManager.cpp': [
        ('#include <string.h>\n', '#include <string.h>\n#include "../Core/DrawDistance.hpp"\n'),
        ('			if (view->distance < 200.0f) {', '			if (view->distance < 200.0f * DrawScale()) {'),
    ],
    'JSRF/Actor/CStageCarObject.cpp': [
        ('#include "CStageCarObject.hpp"\n', '#include "CStageCarObject.hpp"\n#include "../Core/DrawDistance.hpp"\n'
                                             'extern unsigned g_regionsInSight[8];   // JSRF/Files/StageBin.cpp\n'),
        ('					if (dist < 200.0f) {', '					if (dist < 200.0f * DrawScale()) {'),
        # its collision and sound go by the stage's own lists, as the original, whatever is drawn
        ('	case 1:\n		if (this->handle != -1 && g_stageRegions.IsRegionMarked(this->handle)) {',
         '	case 1:\n		if (this->handle != -1 && (g_regionsInSight[this->handle >> 5] >> (this->handle & 31) & 1)) {'),
    ],
    # Yoyo and NT 3000 (YoyoB) share one voice file, pv_yoyo.dat (both 0x13), counted by character: when NT 3000 goes
    # (after the chapter 7 garage) the bank goes with him and Yoyo is silent, and NT 3000 speaks with Yoyo's voice.
    # Every release has NT 3000's own, pv_yoyob.dat: it is file 57, past the table (Authentic keeps the original's).
    'JSRF/Files/PlayerFileLoaders.cpp': [
        ('UINT g_PlayerSoundFileMap[24] = { 0xb, 0xd, 0xc, 0xe, 0x11, 0x14, 0x13, 0x13,',
         'UINT g_PlayerSoundFileMap[24] = { 0xb, 0xd, 0xc, 0xe, 0x11, 0x14, 0x13, 57,'),
    ],
    'JSRF/Sound/TrtSoundXbox.cpp': [
        ('\twsprintf(g_soundEffectFilepathBuf, "%s%s", g_soundEffectDir, g_pczSoundEffectFilenames[language][id]);',
         '\twsprintf(g_soundEffectFilepathBuf, "%s%s", g_soundEffectDir, id == 57 ? "pv_yoyob.dat" : g_pczSoundEffectFilenames[language][id]);'),
    ],
}

# The port's own hooks in Jet2's sources, for both builds (x64 and tools/build_x86.py): what a test needs, and the fixes
# a PC needs whatever the mode (a thing the Xbox, with one core and its own addresses, never ran into).
HOOKS = {
    # The port's test hook, host/start.cpp: with JSRF_AUTO=1 the event scenes end at once and the text boxes that a
    # press moves on are moved on, as if A were pressed each tick (tools/test.py). The scenes also end when start is held
    # (HostSkipEvent: the x64 build's hold to skip; Authentic's host keeps to the original's press).
    'JSRF/Input/PadHost.hpp': [('extern int g_controllerReconnected_MAYBE;',
                                'extern int g_controllerReconnected_MAYBE;\nextern "C" int HostAutoSkip(void);\nextern "C" int HostSkipEvent(int startHeld);')],
    # A test that runs faster than the sound plays (JSRF_FAST) sees an ADX stream wait five seconds of its ticks for
    # room (error -2): the disc error is not shown for it (the x64 build has this in its own CTrtADXStreamManagerXbox)
    'JSRF/Sound/CTrtADXStreamManagerXbox.cpp': [
        ('#include <string.h>\n', '#include <string.h>\nextern "C" int HostFast(void);   // host/device.cpp\n'),
        ('			this->errorCode = err;\n			ShowProblemWithDisc();', '			this->errorCode = err;\n			if (!HostFast()) ShowProblemWithDisc();'),
    ],
    # (the x64 build has this one in its own src/JSRF/Mission/CMission.cpp; Jet2's is the x86 build's)
    'JSRF/Mission/CMission.cpp': [
        ('				if (g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '				if (HostSkipEvent(g_activeControllerInput_MAYBE.heldButtonMask & 1) || g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    'JSRF/Event/CEventPlayer.cpp': [
        ('		if (g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '		if (HostSkipEvent(g_activeControllerInput_MAYBE.heldButtonMask & 1) || g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    'JSRF/Hud/CTextBox.cpp': [
        ('''		if (this->canSkip != 0
			&& ((g_inputs[0].pressedButtonMask & 4)''', '''		if (this->canSkip != 0
			&& (HostAutoSkip() || (g_inputs[0].pressedButtonMask & 4)'''),
        ('''			if (g_inputs[0].pressedButtonMask & 4) {
				this->AdvanceLine();''', '''			if (HostAutoSkip() || (g_inputs[0].pressedButtonMask & 4)) {
				this->AdvanceLine();'''),
    ],
    # The fixes a PC needs in both builds: on the Xbox they could not happen, or did nothing.
    # A cubic curve's point at 0 is a copy of 16 bytes at its key descriptor (the descriptor's addresses, read as
    # floats): on the Xbox, whose addresses are below 64 MB, that is 0 to within 1e-36; on a PC an address can be any
    # float, and the first frame of a jump (AirborneState) or a blend took it as a point. The origin, as the Xbox's.
    'MUSASHI/LinearCurve.cpp': [
        ('\t\tCopyVector16((float *)out, (const float *)this->keys);',
         '\t\tstatic const __declspec(align(16)) float origin[4] = { 0 };\n\t\tCopyVector16((float *)out, origin);'),
    ],
    # Suspend stops the thread where it is, which can be inside the heap (host/threads.cpp HostSuspendThread)
    'MUSASHI/CAlertableThread.hpp': [
        ('#include "CEventGroup.hpp"\n', '#include "CEventGroup.hpp"\nextern "C" void __stdcall HostSuspendThread(HANDLE thread);   // host/threads.cpp\n'),
        ('\t\t\tSuspendThread(this->thread);\n\t\t\treturn S_OK;',
         '\t\t\tHostSuspendThread(this->thread);\n\t\t\treturn S_OK;'),
    ],
    # The error of a stream that recovers by itself is set and cleared again in the same check, which on one core
    # nothing saw between; on several the game's thread reads it there (CTrtADXStreamManagerXbox::Exec0Default) and
    # shows the damaged disc screen. The check works on a copy and stores what it ends with.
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
		if (stat < 1 || stat > 3)
			goto clear;
	}
	if (adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != 3) {
		if (adxt->sji != 0 && adxt->sji->vtbl->GetNumData(adxt->sji, 1) >= 0x40)
			goto clear;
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
				goto clear;
			}
		}
	} else {
clear:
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
		if (stat < 1 || stat > 3)
			goto clear;
	}
	if (adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != 3) {
		if (adxt->sji != 0 && adxt->sji->vtbl->GetNumData(adxt->sji, 1) >= 0x40)
			goto clear;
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
				goto clear;
			}
		}
	} else {
clear:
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
    # A player of controller 4 (someControllerMapping) reads g_inputs[4], which in the Xbox's image is
    # g_activeControllerInput_MAYBE, right after the array. The two are host/globals.asm's (host/x86/globals.asm's),
    # one after the other, rather than wherever the compiler puts them.
    'JSRF/Input/PadHost.cpp': [
        ('Inputs g_inputs[4] = { 0 };\n',
         '// g_inputs[4]: host/globals.asm\ntypedef char InputsSize[sizeof(Inputs) == 0x40];   // as the assembly has it\n'),
        ('Inputs g_activeControllerInput_MAYBE = { 0 };\n',
         '// g_activeControllerInput_MAYBE: host/globals.asm, right after g_inputs\n'),
    ],
    # A save signed by an Xbox or xemu is not refused for its signature (host/files.cpp HostSignatureCompare): every
    # memcmp of these is of a stored signature and a computed one.
    'JSRF/Mission/Progress.cpp': [('#include "../../MUSASHI/CMGameGL.hpp"\n', '#include "../../MUSASHI/CMGameGL.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Menu/VersusTagSaves.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Files/FileManager.cpp': [('#include "Language.hpp"\n', '#include "Language.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
    'JSRF/Graffiti/GraffitiTagSave.cpp': [('#include "../Input/PadHost.hpp"\n', '#include "../Input/PadHost.hpp"\n#define memcmp(a, b, n) HostSignatureCompare(a, b, n)   // host/files.cpp\nextern "C" int __cdecl HostSignatureCompare(const void * a, const void * b, size_t bytes);\n')],
}
