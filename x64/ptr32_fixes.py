"""Fixes for 32-bit pointer members (tools/x64rewrite.py), by file. Each old line must match exactly once."""

FIXES = {
    'JSRF/Actor/CMissionObject.cpp': [
        ('\t\tMissionObjectNode ** link = &g_missionPlayer->lists[this->kind];',
         '\t\tMissionObjectNode * __ptr32 * link = &g_missionPlayer->lists[this->kind];'),
    ],
    'JSRF/Actor/ArmKaijinStates.cpp': [
        ('\t\tMotion * * table = this->animations;',
         '\t\tMotion * __ptr32 * table = this->animations;'),
        ('\t\tMotion * * entry = table;',
         '\t\tMotion * __ptr32 * entry = table;'),
    ],
    # markTex in JSRF/Graffiti/GraffitiMenuPictures.cpp is in x64/wide.py
    'JSRF/Actor/CHomingTrail.cpp': [
        ('\tCHomingTrailStrip * * slot = this->strips;',
         '\tCHomingTrailStrip * __ptr32 * slot = this->strips;'),
    ],
    'JSRF/Effect/CParticleSystem.cpp': [
        ('\tthis->particles = new Particle *[this->params.count];',
         '\tthis->particles = new Particle __ptr32 *[this->params.count];'),
    ],
    'JSRF/Core/ClothGrid.cpp': [
        ('\tModelMesh * * chain = &this->model->meshes->child->child;',
         '\tModelMesh * __ptr32 * chain = &this->model->meshes->child->child;'),
    ],
    'JSRF/Effect/RibbonTrail.cpp': [
        ('\tTrailEntry * * slot = &this->live[index];',
         '\tTrailEntry * __ptr32 * slot = &this->live[index];'),
        ('\tTrailEntry * * slot = &this->dying[index];',
         '\tTrailEntry * __ptr32 * slot = &this->dying[index];'),
    ],
    'JSRF/Effect/ModelShaders.cpp': [
        ('\t\tCShadowVolumeList * * device = &this->meshList;',
         '\t\tCShadowVolumeList * __ptr32 * device = &this->meshList;'),
    ],
    'JSRF/Event/CEventPlayer.cpp': [
        ('\tMotion ** table = this->data->motions;',
         '\tMotion * __ptr32 * table = this->data->motions;'),
    ],
    'JSRF/Files/CacheCarEndingFiles.cpp': [
        ('\t\tSCacheTable * fbuf = this->dmCacheTableBuffer;\n\t\tfbuf->paths = (char **)((int)fbuf->paths + (int)fbuf);',
         '\t\tSCacheTable * fbuf = this->dmCacheTableBuffer;\n\t\tfbuf->paths = (char * __ptr32 *)((int)fbuf->paths + (int)fbuf);'),
        ('\t\tSCacheTable * fbuf = this->cacheTableFileBuf;\n\t\tfbuf->paths = (char **)((int)fbuf->paths + (int)fbuf);',
         '\t\tSCacheTable * fbuf = this->cacheTableFileBuf;\n\t\tfbuf->paths = (char * __ptr32 *)((int)fbuf->paths + (int)fbuf);'),
    ],
    'JSRF/Files/EventFiles.cpp': [
        ('\t\tentry++;\n\t\tCModel ** models;',
         '\t\tentry++;\n\t\tCModel * __ptr32 * models;'),
    ],
    'JSRF/Files/FileManager.cpp': [
        ('\t\tUINT ** out = menu->modelKeys;',
         '\t\tUINT * __ptr32 * out = menu->modelKeys;'),
        ('\t\tUINT ** out = menu->wallKeys;',
         '\t\tUINT * __ptr32 * out = menu->wallKeys;'),
        ('\t\tUINT ** out = menu->keyboardKeysA;',
         '\t\tUINT * __ptr32 * out = menu->keyboardKeysA;'),
        ('\t\tUINT ** out = menu->keyboardKeysB;',
         '\t\tUINT * __ptr32 * out = menu->keyboardKeysB;'),
        ('\t\tUINT ** out = menu->font1Keys;',
         '\t\tUINT * __ptr32 * out = menu->font1Keys;'),
        ('\t\tMotion ** out = menu->motionDat;',
         '\t\tMotion * __ptr32 * out = menu->motionDat;'),
        ('\t\t\t\t\tMotion ** out = misc->motions;',
         '\t\t\t\t\tMotion * __ptr32 * out = misc->motions;'),
        ('\t\t\t\t\tCameraAnim ** out = misc->cameraMotions;',
         '\t\t\t\t\tCameraAnim * __ptr32 * out = misc->cameraMotions;'),
        ('\t\tUINT ** out = menu->listKeys;',
         '\t\tUINT * __ptr32 * out = menu->listKeys;'),
    ],
    'JSRF/Files/IconAndSprNormLoaders.cpp': [
        ('\t\tthis->sprNormPending->partTextures = (UINT **)operator new(section->count << 2);',
         '\t\tthis->sprNormPending->partTextures = (UINT * __ptr32 *)operator new(section->count << 2);'),
        ('\t\tthis->sprNormPending->motions = (Motion **)operator new(section->count << 2);',
         '\t\tthis->sprNormPending->motions = (Motion * __ptr32 *)operator new(section->count << 2);'),
        ('\t\tthis->sprNormPending->models = (CModel **)operator new(section->count << 2);',
         '\t\tthis->sprNormPending->models = (CModel * __ptr32 *)operator new(section->count << 2);'),
    ],
    'JSRF/Files/PlayerFileLoaders.cpp': [
        ('''		case 0:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT ** out;''',
         '''		case 0:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT * __ptr32 * out;'''),
        ('''		case 2:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT ** out;''',
         '''		case 2:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT * __ptr32 * out;'''),
        ('''		case 4:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT ** out;''',
         '''		case 4:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT * __ptr32 * out;'''),
        ('''		case 6:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT ** out;''',
         '''		case 6:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				j = 0;
				UINT * __ptr32 * out;'''),
    ],
    'JSRF/Files/TalkEventFiles.cpp': [
        ('BOOL FileManager::checkTalkEvent(UINT id) {\n\tTalkEventNode ** link = &this->talkEvents;',
         'BOOL FileManager::checkTalkEvent(UINT id) {\n\tTalkEventNode * __ptr32 * link = &this->talkEvents;'),
        ('''TalkEventNode * FileManager::getTalkEvent(UINT id, BOOL y, DWORD z) {
	TalkEventNode ** link = &this->talkEvents;''',
         '''TalkEventNode * FileManager::getTalkEvent(UINT id, BOOL y, DWORD z) {
	TalkEventNode * __ptr32 * link = &this->talkEvents;'''),
        ('void FileManager::freeTalkEvent(UINT id) {\n\tTalkEventNode ** link = &this->talkEvents;',
         'void FileManager::freeTalkEvent(UINT id) {\n\tTalkEventNode * __ptr32 * link = &this->talkEvents;'),
        ('\tTalkEventNode * previous = NULL;\n\tTalkEventNode ** link = &this->talkEvents;',
         '\tTalkEventNode * previous = NULL;\n\tTalkEventNode * __ptr32 * link = &this->talkEvents;'),
    ],
    'JSRF/Menu/CharacterPortraits.cpp': [
        ('\t\t\tCModel ** portrait = &this->portraits[i];',
         '\t\t\tCModel * __ptr32 * portrait = &this->portraits[i];'),
    ],
    'JSRF/Menu/VersusModeSelect.cpp': [
        ('void CVersusModeSelect::DrawButtonHighlights(float z) {\n\tCQuadBatch ** quad = &this->quads[30];',
         'void CVersusModeSelect::DrawButtonHighlights(float z) {\n\tCQuadBatch * __ptr32 * quad = &this->quads[30];'),
        ('void CVersusModeSelect::DrawButtonShades(float z) {\n\tCQuadBatch ** quad = &this->quads[30];',
         'void CVersusModeSelect::DrawButtonShades(float z) {\n\tCQuadBatch * __ptr32 * quad = &this->quads[30];'),
    ],
    'JSRF/Mission/CGizaModel.cpp': [
        ('\tCVertexShader ** contexts;',
         '\tCVertexShader * __ptr32 * contexts;'),
    ],
    'JSRF/Mission/CTalkEvent.cpp': [
        ('\t\tthis->lineStrings = new char *[this->count];',
         '\t\tthis->lineStrings = new char __ptr32 *[this->count];'),
    ],
    'JSRF/Mission/CPaintModel.cpp': [
        ('''	SET_LIGHTING(FALSE);
	SET_TEXTURE(2, g_textureSlots.getTexIndex(this->stage2Key));
	CVertexShader ** row = g_lpMusashi->paintShaders[this->shaderIndex];''',
         '''	SET_LIGHTING(FALSE);
	SET_TEXTURE(2, g_textureSlots.getTexIndex(this->stage2Key));
	CVertexShader * __ptr32 * row = g_lpMusashi->paintShaders[this->shaderIndex];'''),
        ('\tModelMeshPart * part = this->wholeMesh->parts;\n\tCVertexShader ** row = g_lpMusashi->paintShaders[this->shaderIndex];',
         '\tModelMeshPart * part = this->wholeMesh->parts;\n\tCVertexShader * __ptr32 * row = g_lpMusashi->paintShaders[this->shaderIndex];'),
        ('\t}\n\tCVertexShader ** row = g_lpMusashi->layeredShaders[this->shaderIndex];',
         '\t}\n\tCVertexShader * __ptr32 * row = g_lpMusashi->layeredShaders[this->shaderIndex];'),
        ('\tModelMeshPart * part = this->wholeMesh->parts;\n\tCVertexShader ** row = g_lpMusashi->layeredShaders[this->shaderIndex];',
         '\tModelMeshPart * part = this->wholeMesh->parts;\n\tCVertexShader * __ptr32 * row = g_lpMusashi->layeredShaders[this->shaderIndex];'),
    ],
    'JSRF/Mission/CModel.cpp': [
        ('''	LoadMatrix(&this->matrices[0]);
	if (IsMeshVisible(this->flags, this->wholeMesh)) {
		CVertexShader ** contexts = g_lpMusashi->modelShaders[this->shaderIndex];''',
         '''	LoadMatrix(&this->matrices[0]);
	if (IsMeshVisible(this->flags, this->wholeMesh)) {
		CVertexShader * __ptr32 * contexts = g_lpMusashi->modelShaders[this->shaderIndex];'''),
        ('\t\tBOOL constantsSet = FALSE;\n\t\tModelMeshPart * part = this->wholeMesh->parts;\n\t\tCVertexShader ** contexts = g_lpMusashi->modelShaders[this->shaderIndex];',
         '\t\tBOOL constantsSet = FALSE;\n\t\tModelMeshPart * part = this->wholeMesh->parts;\n\t\tCVertexShader * __ptr32 * contexts = g_lpMusashi->modelShaders[this->shaderIndex];'),
        ('''	SET_LIGHTING(FALSE);
	LoadMatrix(&other->matrices[0]);
	if (IsMeshVisible(this->flags, this->wholeMesh)) {
		CVertexShader ** contexts = g_lpMusashi->modelShaders[this->shaderIndex];''',
         '''	SET_LIGHTING(FALSE);
	LoadMatrix(&other->matrices[0]);
	if (IsMeshVisible(this->flags, this->wholeMesh)) {
		CVertexShader * __ptr32 * contexts = g_lpMusashi->modelShaders[this->shaderIndex];'''),
        ('\tif (IsMeshVisible(this->flags, this->wholeMesh)) {\n\t\tModelMeshPart * part = this->wholeMesh->parts;\n\t\tCVertexShader ** contexts = g_lpMusashi->modelShaders[this->shaderIndex];',
         '\tif (IsMeshVisible(this->flags, this->wholeMesh)) {\n\t\tModelMeshPart * part = this->wholeMesh->parts;\n\t\tCVertexShader * __ptr32 * contexts = g_lpMusashi->modelShaders[this->shaderIndex];'),
    ],
    'JSRF/Mission/ModelMeshDraw.cpp': [
        ('\t\tCVertexShader ** contexts = g_lpMusashi->plainShaders;',
         '\t\tCVertexShader * __ptr32 * contexts = g_lpMusashi->plainShaders;'),
    ],
    'JSRF/Sound/TrtSoundXbox.cpp': [
        ('\tthis->formats = (BYTE * *)operator new(this->count * sizeof(BYTE *));',
         '\tthis->formats = (BYTE * __ptr32 *)operator new(this->count * sizeof(BYTE *));'),
        ('\t\tWavInfo ** slot = &this->wavInfoArrs[i];',
         '\t\tWavInfo * __ptr32 * slot = &this->wavInfoArrs[i];'),
    ],
    'JSRF/Stage/CSysColiManager.cpp': [
        ('\tthis->grindPathQueryResults = new GrindPath *[600];',
         '\tthis->grindPathQueryResults = new GrindPath * __ptr32[4800];'),   # 4800: see x64/edits.py
        ('\t\t\t\t\t\t\t\t\tGrindPath * * slot = &this->grindPathQueryResults[this->stageGrindPathResultCnt];',
         '\t\t\t\t\t\t\t\t\tGrindPath * __ptr32 * slot = &this->grindPathQueryResults[this->stageGrindPathResultCnt];'),
    ],
}
