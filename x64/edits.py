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
}

# The port's own hooks in Jet2's sources, for both builds (x64 and tools/build_x86.py): what a test needs.
HOOKS = {
    # The port's test hook, host/start.cpp: with JSRF_AUTO=1 the event scenes end at once and the text boxes that a
    # press moves on are moved on, as if A were pressed each tick (tools/test.py).
    'JSRF/Input/PadHost.hpp': [('extern int g_controllerReconnected_MAYBE;', 'extern int g_controllerReconnected_MAYBE;\nextern "C" int HostAutoSkip(void);')],
    # A test that runs faster than the sound plays (JSRF_FAST) sees an ADX stream wait five seconds of its ticks for
    # room (error -2): the disc error is not shown for it (the x64 build has this in its own CTrtADXStreamManagerXbox)
    'JSRF/Sound/CTrtADXStreamManagerXbox.cpp': [
        ('#include <string.h>\n', '#include <string.h>\nextern "C" int HostFast(void);   // host/device.cpp\n'),
        ('			this->errorCode = err;\n			ShowProblemWithDisc();', '			this->errorCode = err;\n			if (!HostFast()) ShowProblemWithDisc();'),
    ],
    # (the x64 build has this one in its own src/JSRF/Mission/CMission.cpp; Jet2's is the x86 build's)
    'JSRF/Mission/CMission.cpp': [
        ('				if (g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '				if (HostAutoSkip() || g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    'JSRF/Event/CEventPlayer.cpp': [
        ('		if (g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {',
         '		if (HostAutoSkip() || g_SaveData.GetEventSeen(this->eventId) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {'),
    ],
    'JSRF/Hud/CTextBox.cpp': [
        ('''		if (this->canSkip != 0
			&& ((g_inputs[0].pressedButtonMask & 4)''', '''		if (this->canSkip != 0
			&& (HostAutoSkip() || (g_inputs[0].pressedButtonMask & 4)'''),
        ('''			if (g_inputs[0].pressedButtonMask & 4) {
				this->AdvanceLine();''', '''			if (HostAutoSkip() || (g_inputs[0].pressedButtonMask & 4)) {
				this->AdvanceLine();'''),
    ],
}
