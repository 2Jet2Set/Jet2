"""Turns pointers the game keeps in 32-bit integers into real pointers. Each (old, new) must match exactly once after
x64/edits.py and x64/ptr32_fixes.py. Files in src/ are changed directly.
"""

WIDE = {
    # moved four bytes per slot
    'JSRF/Sound/TrtSoundXbox.cpp': [
        ('(this->wavInfoArrCount - i) * 4 - 4);', '(this->wavInfoArrCount - i - 1) * sizeof(*slot));'),
    ],
    'JSRF/Player/PlayerHelpers.hpp': [
        ('\tvoid *    texFile;',
         '\tUINT      texFile;'),
    ],
    'MUSASHI/CDirectInput8.hpp': [
        ('RunControlPanel(DWORD hwndOwner,',
         'RunControlPanel(HWND hwndOwner,'),
        ('Initialize(DWORD instance, DWORD version);',
         'Initialize(void * instance, DWORD version);'),
        ('DWORD instance;                      // 0x10',
         'void * instance;                    // 0x10'),
    ],
    'MUSASHI/CDirectInput8.cpp': [
        ('CDirectInput8::Initialize(DWORD instance, DWORD version) {',
         'CDirectInput8::Initialize(void * instance, DWORD version) {'),
    ],
    'MUSASHI/CGamepad.cpp': [
        ('this->instance.guidInstance.Data1 = (DWORD)this->manager;',
         '((GamepadId *)&this->instance.guidInstance)->manager = this->manager;'),
        ('CGamepad::Initialize(DWORD hinst, DWORD version,',
         'CGamepad::Initialize(void * hinst, DWORD version,'),
        ('HRESULT __stdcall CGamepad::SetCooperativeLevel(DWORD',
         'HRESULT __stdcall CGamepad::SetCooperativeLevel(HWND'),
        ('HRESULT __stdcall CGamepad::RunControlPanel(DWORD',
         'HRESULT __stdcall CGamepad::RunControlPanel(HWND'),
    ],
    'MUSASHI/CGamepad.hpp': [
        ('''struct GamepadId {
	void * manager;
	WORD  index;       // of the port, from 1
	WORD  unused;
	DWORD unused_0x08[2];
};''',
         '''#include <stddef.h>
struct GamepadId {   // overlays a GUID: Data1, Data2 (index), Data3, Data4 (manager)
	DWORD unused_0x00;
	WORD  index;       // of the port, from 1
	WORD  unused;
	void * manager;    // 0x08
};
static_assert(offsetof(GamepadId, index) == 4 && offsetof(GamepadId, manager) == 8, "GamepadId: the layout of the GUID it is laid over");'''),
        ('Initialize(DWORD hinst, DWORD version,',
         'Initialize(void * hinst, DWORD version,'),
        ('\tvirtual HRESULT __stdcall SetCooperativeLevel(DWORD',
         '\tvirtual HRESULT __stdcall SetCooperativeLevel(HWND'),
        ('\tvirtual HRESULT __stdcall RunControlPanel(DWORD',
         '\tvirtual HRESULT __stdcall RunControlPanel(HWND'),
    ],
    'MUSASHI/AsyncFile.cpp': [
        ('hr = (HRESULT)((DWORD)g_failedFileName | 0x80000000);',
         'hr = E_FAIL;   // the name is in g_failedFileName'),
    ],
    'CRI/mfci.c': [
        ('Uint32 mfci_get_adr_size(const char *name, Uint32 *size)\n{\n\tchar *endp;\n\tUint32 addr;\n',
         'size_t mfci_get_adr_size(const char *name, Uint32 *size)\n{\n\tchar *endp;\n\tsize_t addr;\n'),
        ('\taddr = strtoul(name, &endp, 16);\n',
         "\taddr = 0;   // strtoul only reads 32 bits\n\tfor (endp = (char *)name; (*endp >= '0' && *endp <= '9') || ((*endp | 0x20) >= 'a' && (*endp | 0x20) <= 'f'); endp++)\n\t\taddr = addr * 16 + (*endp <= '9' ? *endp - '0' : (*endp | 0x20) - 'a' + 10);\n"),
        ('\tSint32 base;\n\tif (h == 0) {',
         '\tsize_t base;\n\tif (h == 0) {'),
    ],
    'JSRF/Mission/MissionClock.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Menu/CEndingPictures.cpp': [
        ('''		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_ENDING, 0, eENDINGDATA_TEXTURE, index >> 1));
		SET_TEXTURE(0, texIndex);
		SET_TEXTURE(1, -1);''',
         '''		int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_ENDING, 0, eENDINGDATA_TEXTURE, index >> 1));
		SET_TEXTURE(0, texIndex);
		SET_TEXTURE(1, -1);'''),
    ],
    'JSRF/Hud/SoulNumber.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/SpeedGauge.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/TrickCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CTotalCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_FONT,3,0,0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT,3,0,0));'),
    ],
    'JSRF/Hud/CStaminaGauge.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CLapCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CRacePlace.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CScoreCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CResultCounters.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_FONT,3,0,0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT,3,0,0));'),
    ],
    'JSRF/Hud/CPlayerBadges.cpp': [
        ('\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/ComboScore.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CNumberPair.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Hud/CCanCounter.cpp': [
        ('\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));',
         '\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));'),
    ],
    'JSRF/Menu/SaveMenu.cpp': [
        ("SaveGame('U', this->m_lpvSaveData, (DWORD)g_saveFileName)",
         "SaveGame('U', this->m_lpvSaveData, (size_t)g_saveFileName)"),
        ("LoadGame('U', data, (DWORD)g_saveFileName)",
         "LoadGame('U', data, (size_t)g_saveFileName)"),
    ],
    'JSRF/Files/CXboxSaveManager.hpp': [
        ('BOOL LoadGame(char cDriveLetter, void* lpvFileBuffer, DWORD unused);',
         'BOOL LoadGame(char cDriveLetter, void* lpvFileBuffer, size_t unused);'),
        ('BOOL SaveGame(char cDriveLetter, void* lpvSaveData, DWORD unused);',
         'BOOL SaveGame(char cDriveLetter, void* lpvSaveData, size_t unused);'),
    ],
    'JSRF/Menu/MissionStartWindow.cpp': [
        ('} while ((int)connected < (int)&g_activeControllerInput.connected);',
         '} while (connected < &g_activeControllerInput.connected);'),
    ],
    'JSRF/Menu/CSaveMenu.cpp': [
        ('\t\t\t\t\tg_XboxSaveManager.Nop3Arg(header, (int)this->headers[header].saveName, name);',
         '\t\t\t\t\tg_XboxSaveManager.Nop3Arg(header, (int)(size_t)this->headers[header].saveName, name);'),
    ],
    'JSRF/Files/LogoFiles.cpp': [
        ('\t\treturn (void *)this->logoTextures[id];',
         '\t\treturn (void *)(size_t)this->logoTextures[id];'),
    ],
    'JSRF/Files/FileManagerPlayerGet.cpp': [
        ('\t\treturn (void *)ch->pvFileId;',
         '\t\treturn (void *)(size_t)ch->pvFileId;'),
    ],
    'JSRF/Files/EffectTables.cpp': [
        ('\tcase eEFFECTDATA_TEXTURE: return (void *)g_effectFileStates[id].textures[z];',
         '\tcase eEFFECTDATA_TEXTURE: return (void *)(size_t)g_effectFileStates[id].textures[z];'),
    ],
    'JSRF/Menu/VersusTagDraw.cpp': [
        ('''	if (g_backgroundQuad->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);''',
         '''	if (g_backgroundQuad->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);'''),
        ('''		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);''',
         '''		int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);'''),
        ('''				int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 4));
				SET_TEXTURE(0, texIndex);''',
         '''				int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 4));
				SET_TEXTURE(0, texIndex);'''),
    ],
    'JSRF/Menu/VersusModeSelect.cpp': [
        ('''					int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));
					SET_TEXTURE(0, texIndex);''',
         '''					int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));
					SET_TEXTURE(0, texIndex);'''),
        ('\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));',
         '\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));'),
        ('\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));',
         '\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));'),
        ('''			int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));
			SET_TEXTURE(0, texIndex);''',
         '''			int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 2));
			SET_TEXTURE(0, texIndex);'''),
        ('''			int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
			SET_TEXTURE(0, texIndex);''',
         '''			int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
			SET_TEXTURE(0, texIndex);'''),
    ],
    'JSRF/Menu/CLogoScreen.cpp': [
        ('\tthis->logosTexKey = (int)FileGet(eFILETYPE_LOGO, 0, 0, 0);',
         '\tthis->logosTexKey = (int)(size_t)FileGet(eFILETYPE_LOGO, 0, 0, 0);'),
        ('\tthis->legalTexKey = (int)FileGet(eFILETYPE_LOGO, 1, 0, 0);',
         '\tthis->legalTexKey = (int)(size_t)FileGet(eFILETYPE_LOGO, 1, 0, 0);'),
    ],
    'JSRF/Menu/CharacterGridMenu.cpp': [
        ('''	if (this->quads[0]->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);''',
         '''	if (this->quads[0]->BeginBatch() >= 0) {
		int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);'''),
        ('''		int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);''',
         '''		int texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, eGARAGEDATA_TEXTURE2, 3));
		SET_TEXTURE(0, texIndex);'''),
    ],
    'JSRF/Stage/CSysColiManager.cpp': [
        ('void CSysColiManager::RelocateTree(CollisionTreeNode * node, int offset) {',
         '#if 0   // see WideStage.cpp\nvoid CSysColiManager::RelocateTree(CollisionTreeNode * node, int offset) {'),
        ('}\n\n// Address: 0x000197E0',
         '}\n#endif\n\n// Address: 0x000197E0'),
    ],
    'JSRF/Actor/CPlacedEnemy.hpp': [
        ('''struct PlacedEnemyRecords {
	DWORD                unused_0x00[3];
''',
         '''struct PlacedEnemyRecords {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Event/PlayerCameraModes.hpp': [
    ],
    'JSRF/Stage/CSysTagManager.hpp': [
    ],
    'CRI/lsc_ini.c': [
        ('extern void LSC_CallErrFunc(const char *msg, ...);', 'extern void LSC_CallErrFunc(const char *msg, ...);\nextern void LSC_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj);'),
    ],
    'JSRF/Graffiti/GraffitiMenuPictures.cpp': [
        # one line each, since src/'s copy has CRLF line ends
        ('void CGraffitiMenu::CopyFilePicture(int index) {', '// FileManager::markTex, the file whose address getMarkTex returns\nstruct MarkTexView { void * file; };\nvoid CGraffitiMenu::CopyFilePicture(int index) {'),
        ('\tDWORD ** file = (DWORD **)FileGet(eFILETYPE_MARKTEX, 0, 0, 0);', '\tMarkTexView * file = (MarkTexView *)FileGet(eFILETYPE_MARKTEX, 0, 0, 0);'),
        ('(BYTE *)*file + 0x12', '(BYTE *)file->file + 0x12'),
    ],
    'JSRF/Files/CCacheBuilder.cpp': [
        ('(UINT)this->cacheTablePaths[this->pathIndex]', '(size_t)this->cacheTablePaths[this->pathIndex]'),
    ],
    'JSRF/Files/PlayerFile.hpp': [
        ('\tColliderSphere      collider;            // 0xB40\n',
         '\tBYTE                collider[0x18];      // 0xB40, as on the disc; WideBuildPlayerSphere makes the real one\n'),
        ('\tPlayerPart          parts[10];           // 0x1648\n};\n',
         '\tPlayerPart          parts[10];           // 0x1648\n};\n#include <stddef.h>\nstatic_assert(offsetof(PlayerStatsBlock, animationParts) == 0xB58 && offsetof(PlayerStatsBlock, parts) == 0x1648 && sizeof(PlayerPart) == 0x250, "PlayerStatsBlock is not as on the disc");\n'),
        ('\tFrameFlagLists frameFlagLists;     // 0x900\n};\n',
         '\tFrameFlagLists frameFlagLists;     // 0x900, WideBuildFrameFlags makes the real one\n};\nstatic_assert(offsetof(PlayerTables, frameFlagLists) == 0x900, "PlayerTables is not as on the disc");\n'),
    ],
    'JSRF/Effect/ParticleParams.hpp': [
        ('\tParticleParams * next;              // 0x668, the settings of the system linked after this one\n};\n',
         '\tParticleParams * next;              // 0x668, the settings of the system linked after this one\n};\n#include <stddef.h>\nstatic_assert(offsetof(ParticleParams, textureKey) == 0x658, "ParticleParams is not as in ptcl*.dat");\n'),
    ],
    'JSRF/Files/Files.hpp': [
        ('BOOL   FileCheck(enum eFILETYPE fileType, UINT id);', 'BOOL   FileCheck(enum eFILETYPE fileType, size_t id);'),
        ('void   FileFree(enum eFILETYPE fileType, UINT id);', 'void   FileFree(enum eFILETYPE fileType, size_t id);'),
        ('void * FileGet(enum eFILETYPE fileType, UINT id, UINT y, UINT z);', 'void * FileGet(enum eFILETYPE fileType, size_t id, UINT y, UINT z);'),
        ('BOOL   FileQueue(enum eFILETYPE fileType, UINT id);', 'BOOL   FileQueue(enum eFILETYPE fileType, size_t id);'),
    ],
    'JSRF/Mission/CNoiseTank.hpp': [
        ('''struct NoiseTankRecords {
	DWORD                unused_0x00[3];
''',
         '''struct NoiseTankRecords {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Actor/CSearchLight.hpp': [
        ('''struct PathRecords {
	DWORD            unused_0x00[3];
''',
         '''struct PathRecords {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Stage/CBarricade.hpp': [
        ('''struct PlacementList {
	DWORD                   unused_0x00[3];
''',
         '''struct PlacementList {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Graffiti/CPlacedRobo.hpp': [
        ('''struct PlacedRoboRecords {
	DWORD    unused_0x00[3];
''',
         '''struct PlacedRoboRecords {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Graffiti/CSwitch.hpp': [
        ('''struct SwitchRecords {
	DWORD                unused_0x00[3];
''',
         '''struct SwitchRecords {
	UINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)
'''),
    ],
    'JSRF/Files/FileTypeReaders.cpp': [
        ('BOOL FileQueue(eFILETYPE fileType, UINT id) {', 'BOOL FileQueue(eFILETYPE fileType, size_t id) {'),
        ('BOOL FileCheck(eFILETYPE fileType, UINT id) {', 'BOOL FileCheck(eFILETYPE fileType, size_t id) {'),
        ('void * FileGet(eFILETYPE fileType, UINT id, UINT y, UINT z) {', 'void * FileGet(eFILETYPE fileType, size_t id, UINT y, UINT z) {'),
        ('void FileFree(eFILETYPE fileType, UINT id) {', 'void FileFree(eFILETYPE fileType, size_t id) {'),
        ('BOOL FileManager::QueueFile(eFILETYPE FileType, UINT dwFileId) {', 'BOOL FileManager::QueueFile(eFILETYPE FileType, size_t dwFileId) {'),
        ('UINT id = this->currentFileId;', 'size_t id = this->currentFileId;'),
        ('void RelocateSection(FileSection * file) {',
         '#if 0   // not needed\nvoid RelocateSection(FileSection * file) {'),
        ('}\n\n// Address: 0x00025310',
         '}\n#endif\n\n// Address: 0x00025310'),
    ],
    'JSRF/Files/EffectAndStageObjFiles.cpp': [
        ('''	case eREADSTAGEOBJPROGRESS_OPENPARTTEXTURES:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENPARTTEXTURES:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->partTextures[i] = (UINT *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				this->stageObjPending->partTextures[i] = (UINT *)SectionData(this->stageObjSection, entry);
			} else {'''),
        ('''			this->stageObjPending->partTexturesCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->partTexturesCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENMOTIONS:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENMOTIONS:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->motions[i] = (Motion *)entry->offset;
				RelocateMotion(this->stageObjPending->motions[i]);''',
         '''			if (entry->size != 0) {
				this->stageObjPending->motions[i] = (Motion *)SectionData(this->stageObjSection, entry);
				RelocateMotion(this->stageObjPending->motions[i]);'''),
        ('''			this->stageObjPending->motionCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->motionCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENCOLLISIONTREES:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENCOLLISIONTREES:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->collisionTrees[i] = (void *)entry->offset;
				g_collisionManager.RelocateTree((CollisionTreeNode *)this->stageObjPending->collisionTrees[i], (int)this->stageObjPending->collisionTrees[i]);''',
         '''			if (entry->size != 0) {
				this->stageObjPending->collisionTrees[i] = (void *)SectionData(this->stageObjSection, entry);
				g_collisionManager.RelocateTree((CollisionTreeNode *)this->stageObjPending->collisionTrees[i], (int)this->stageObjPending->collisionTrees[i]);'''),
        ('''			this->stageObjPending->collisionTreeCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->collisionTreeCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENRECORDTABLES:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENRECORDTABLES:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->recordTables[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				this->stageObjPending->recordTables[i] = (void *)SectionData(this->stageObjSection, entry);
			} else {'''),
        ('''			this->stageObjPending->recordTableCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->recordTableCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENPATHSANDCHILDREN:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		this->stageObjCurrentSection = this->stageObjSection;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENPATHSANDCHILDREN:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjCurrentSection = this->stageObjSection;'''),
        ('''			this->stageObjPending->pathsAndChildrenCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->pathsAndChildrenCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENBOXPARTS:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENBOXPARTS:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->boxParts[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				this->stageObjPending->boxParts[i] = (void *)SectionData(this->stageObjSection, entry);
			} else {'''),
        ('''			this->stageObjPending->boxPartCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->boxPartCount++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENTEXTURES1:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENTEXTURES1:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {''',
         '''			if (entry->size != 0) {
				this->stageObjPending->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(this->stageObjSection, entry));
			} else {'''),
        ('''			this->stageObjPending->textures1Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->textures1Count++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENTEXTURES2:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		entry = &this->stageObjSection->first;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENTEXTURES2:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		entry = &this->stageObjSection->first;'''),
        ('''			if (entry->size != 0) {
				this->stageObjPending->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {''',
         '''			if (entry->size != 0) {
				this->stageObjPending->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(this->stageObjSection, entry));
			} else {'''),
        ('''			this->stageObjPending->textures2Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			this->stageObjPending->textures2Count++;
			entry = SectionNext(this->stageObjSection, entry);'''),
        ('''	case eREADSTAGEOBJPROGRESS_OPENMODELS:
		this->stageObjSection = (FileSection *)this->stageObjEntry->offset;
		this->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;
		RelocateSection(this->stageObjSection);
		section = this->stageObjSection;''',
         '''	case eREADSTAGEOBJPROGRESS_OPENMODELS:
		this->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		this->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);
		section = this->stageObjSection;'''),
        ('\t\t\tif (sized->size != 0) {\n'
         '\t\t\t\ttotal += ((FileSection *)sized->offset)->count;\n'
         '\t\t\t}\n'
         '\t\t\tsized = (FileSectionEntry *)sized->next;\n'
         '\t\t}',
         '\t\t\tif (sized->size != 0) {\n'
          '\t\t\t\ttotal += ((FileSection *)SectionData(this->stageObjSection, sized))->count;\n'
          '\t\t\t}\n'
          '\t\t\tsized = SectionNext(this->stageObjSection, sized);\n'
          '\t\t}'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tModelNode * nodes = (ModelNode *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((FileSection *)entry->offset, nodes);\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tModelNode * nodes = (ModelNode *)((BYTE *)SectionData(this->stageObjSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((FileSection *)SectionData(this->stageObjSection, entry), nodes);\n'
          '\t\t\t\tthis->stageObjPending->models[i] = new CModel;'),
        ('\t\t\tthis->stageObjPending->modelCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->stageObjPending->modelCount++;\n'
          '\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t}'),
        ('#include "EffectAndStageObjFiles.hpp"', '#include "EffectAndStageObjFiles.hpp"\n#include "WideStage.hpp"'),
        ('g_collisionManager.RelocateTree((CollisionTreeNode *)this->stageObjPending->collisionTrees[i], (int)this->stageObjPending->collisionTrees[i]);',
         'this->stageObjPending->collisionTrees[i] = (void *)LoadCollisionTree(this->stageObjPending->collisionTrees[i], entry->size);'),
        ('RelocateMotion((Motion *)entry);\n\t\tfor (ParticleParams * p = records; p != NULL; p = p->next) if (p->meshIndex == i) p->meshFrames = (Motion *)entry;',
         'Motion * meshFrames = (Motion *)WideLoadMotion((const MotionDisc *)entry);\n\t\tfor (ParticleParams * p = records; p != NULL; p = p->next) if (p->meshIndex == i) p->meshFrames = meshFrames;'),
        ('\t\t\t\tRelocateModel((FileSection *)SectionData(this->stageObjSection, entry), nodes);\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built(SectionData(this->stageObjSection, entry), nodes);\n'
         '\t\t\t\tnodes = built.nodes;\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;'),
        ('\t\tcase eSTAGEOBJDATA_TEXTURE1: return (void *)file->textures1[z];',
         '\t\tcase eSTAGEOBJDATA_TEXTURE1: return (void *)(size_t)file->textures1[z];'),
        ('\t\tcase eSTAGEOBJDATA_TEXTURE2: return (void *)file->textures2[z];',
         '\t\tcase eSTAGEOBJDATA_TEXTURE2: return (void *)(size_t)file->textures2[z];'),
        ('''	case eREADSTAGEOBJPROGRESS_WAITBIN:
		if (this->FinishRead()) {
			RelocateSection(this->stageObjFileBuf);
			this->stageObjEntry = &this->stageObjFileBuf->first;''',
         '''	case eREADSTAGEOBJPROGRESS_WAITBIN:
		if (this->FinishRead()) {
			this->stageObjEntry = &this->stageObjFileBuf->first;'''),
        ('''	case eREADSTAGEOBJPROGRESS_WAITDAT:
		if (this->FinishRead()) {
			RelocateSection(this->stageObjFileBuf);
			this->stageObjEntry = &this->stageObjFileBuf->first;''',
         '''	case eREADSTAGEOBJPROGRESS_WAITDAT:
		if (this->FinishRead()) {
			this->stageObjEntry = &this->stageObjFileBuf->first;'''),
        ('SAFE_DELETE_ARRAY(this->stageObjPending->pathsAndChildren);',
         '''FreeGrindPathRecords(this->stageObjPending->pathsAndChildren, this->stageObjPending->pathsAndChildrenCount, this->stageObjPending->fileNumber);
		SAFE_DELETE_ARRAY(this->stageObjPending->pathsAndChildren);'''),
        ('SAFE_DELETE_ARRAY(file->pathsAndChildren);',
         '''FreeGrindPathRecords(file->pathsAndChildren, file->pathsAndChildrenCount, file->fileNumber);
		SAFE_DELETE_ARRAY(file->pathsAndChildren);'''),
        ('SAFE_DELETE_ARRAY(this->stageObjPending->collisionTrees);',
         '''FreeLoadedRecords(this->stageObjPending->collisionTrees, this->stageObjPending->collisionTreeCount);
		SAFE_DELETE_ARRAY(this->stageObjPending->collisionTrees);'''),
        ('SAFE_DELETE_ARRAY(file->collisionTrees);',
         '''FreeLoadedRecords(file->collisionTrees, file->collisionTreeCount);
		SAFE_DELETE_ARRAY(file->collisionTrees);'''),
        ('''this->stageObjPending->motions[i] = (Motion *)SectionData(this->stageObjSection, entry);
				RelocateMotion(this->stageObjPending->motions[i]);''',
         'this->stageObjPending->motions[i] = WideLoadMotion((const MotionDisc *)SectionData(this->stageObjSection, entry));'),
        ('''				switch (this->stageObjPending->fileNumber) {
				case 2:
					if (i <= 4) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);
					break;
				case 3:
					if (i >= 7 && i <= 0x12) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);
				}
				this->stageObjPending->pathsAndChildren[i] = (void *)entry->offset;
			} else {''',
         '''				this->stageObjPending->pathsAndChildren[i] = (void *)SectionData(this->stageObjSection, entry);
				if (GrindPathEntryIsBuilt(this->stageObjPending->fileNumber, i)) this->stageObjPending->pathsAndChildren[i] = (void *)LoadGrindPathRecord(this->stageObjPending->pathsAndChildren[i], entry->size);
			} else {'''),
    ],
    'JSRF/Files/CacheCarEndingFiles.cpp': [
        ('BOOL FileManager::readCacheTable() {\n\tchar pathBuf[260];\n',
         '#include "WideFiles.hpp"   // CacheTableDisc\n'
         '// Built from the file, which stays loaded since the paths point into it\n'
         'static SCacheTable g_cacheTable;\nstatic SCacheTable g_dmCacheTable;\n'
         'static void FreeCacheTable(SCacheTable * table) {\n\tif (table->paths != NULL) {\n\t\toperator delete(table->paths);\n\t}\n\ttable->paths = NULL;\n\ttable->count = 0;\n}\n'
         'static void BuildCacheTable(SCacheTable * table, void * block) {\n'
         '\tconst CacheTableDisc * disc = (const CacheTableDisc *)block;\n'
         '\tconst UINT * offsets = (const UINT *)((BYTE *)block + disc->paths);\n'
         '\tFreeCacheTable(table);\n'
         '\ttable->count = disc->count;\n'
         '\ttable->paths = (decltype(table->paths))operator new(disc->count * sizeof(*table->paths));\n'
         '\tfor (UINT i = 0; i < disc->count; i++) {\n\t\ttable->paths[i] = (char *)block + offsets[i];\n\t}\n}\n'
         'BOOL FileManager::readCacheTable() {\n\tchar pathBuf[260];\n'),
        ('\t\tSCacheTable * fbuf = this->cacheTableFileBuf;\n\t\tfbuf->paths = (char * __ptr32 *)((int)fbuf->paths + (int)fbuf);\n\t\tfor (UINT i = 0; i < this->cacheTableFileBuf->count; i++) {\n\t\t\tUINT * path = (UINT *)&this->cacheTableFileBuf->paths[i];\n\t\t\t*path = *path + (UINT)fbuf;\n\t\t}\n',
         '\t\tBuildCacheTable(&g_cacheTable, this->cacheTableFileBuf);\n'),
        ('\t\tSCacheTable * fbuf = this->dmCacheTableBuffer;\n\t\tfbuf->paths = (char * __ptr32 *)((int)fbuf->paths + (int)fbuf);\n\t\tfor (UINT i = 0; i < this->dmCacheTableBuffer->count; i++) {\n\t\t\tUINT * path = (UINT *)&this->dmCacheTableBuffer->paths[i];\n\t\t\t*path = *path + (UINT)fbuf;\n\t\t}\n',
         '\t\tBuildCacheTable(&g_dmCacheTable, this->dmCacheTableBuffer);\n'),
        ('\t\treturn this->cacheTableFileBuf;\n', '\t\treturn this->cacheTableFileBuf != NULL ? &g_cacheTable : NULL;\n'),
        ('\t\treturn this->dmCacheTableBuffer;\n', '\t\treturn this->dmCacheTableBuffer != NULL ? &g_dmCacheTable : NULL;\n'),
        ('BOOL FileManager::initCacheTable(int id) {\n', 'BOOL FileManager::initCacheTable(int id) {\n\tFreeCacheTable(&g_cacheTable);\n'),
        ('void FileManager::freeCacheTable(UINT id) {\n', 'void FileManager::freeCacheTable(UINT id) {\n\tFreeCacheTable(&g_cacheTable);\n'),
        ('BOOL FileManager::initDmCacheTable(int id) {\n', 'BOOL FileManager::initDmCacheTable(int id) {\n\tFreeCacheTable(&g_dmCacheTable);\n'),
        ('void FileManager::freeDmCacheTable(int id) {\n', 'void FileManager::freeDmCacheTable(int id) {\n\tFreeCacheTable(&g_dmCacheTable);\n'),
        ('''	case eREADCAROBJPROGRESS_OPENTRACKS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->tracks = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLTRACKS;
	case eREADCAROBJPROGRESS_FILLTRACKS:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENTRACKS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->tracks = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLTRACKS;
	case eREADCAROBJPROGRESS_FILLTRACKS:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->tracks[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->tracks[i] = (void *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->trackCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->trackCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENPARTTEXTURES1:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures1 = new UINT *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLPARTTEXTURES1;
	case eREADCAROBJPROGRESS_FILLPARTTEXTURES1:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENPARTTEXTURES1:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures1 = new UINT *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLPARTTEXTURES1;
	case eREADCAROBJPROGRESS_FILLPARTTEXTURES1:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->partTextures1[i] = (UINT *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->partTextures1[i] = (UINT *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->partTextures1Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->partTextures1Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENPARTTEXTURES2:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures2 = new UINT *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLPARTTEXTURES2;
	case eREADCAROBJPROGRESS_FILLPARTTEXTURES2:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENPARTTEXTURES2:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures2 = new UINT *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLPARTTEXTURES2;
	case eREADCAROBJPROGRESS_FILLPARTTEXTURES2:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->partTextures2[i] = (UINT *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->partTextures2[i] = (UINT *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->partTextures2Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->partTextures2Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENCOLLIDERS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADCAROBJPROGRESS_OPENCOLLIDERS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				reader.cur->colliders[i] = (CollisionTreeNode *)entry->offset;
				g_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);''',
         '''			if (entry->size != 0) {
				reader.cur->colliders[i] = (CollisionTreeNode *)SectionData(reader.section, entry);
				g_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);'''),
        ('''			reader.cur->colliderCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->colliderCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENTAGS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->tags = new TagData *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLTAGS;
	case eREADCAROBJPROGRESS_FILLTAGS:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENTAGS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->tags = new TagData *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLTAGS;
	case eREADCAROBJPROGRESS_FILLTAGS:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->tags[i] = (TagData *)entry->offset;
				RelocateTagRecord(reader.cur->tags[i]);''',
         '''			if (entry->size != 0) {
				reader.cur->tags[i] = (TagData *)SectionData(reader.section, entry);
				RelocateTagRecord(reader.cur->tags[i]);'''),
        ('''			reader.cur->tagCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->tagCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENRECORDTABLES:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->recordTables = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLRECORDTABLES;
	case eREADCAROBJPROGRESS_FILLRECORDTABLES:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENRECORDTABLES:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->recordTables = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLRECORDTABLES;
	case eREADCAROBJPROGRESS_FILLRECORDTABLES:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->recordTables[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->recordTables[i] = (void *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->recordTableCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->recordTableCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENBOXPARTS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->boxParts = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLBOXPARTS;
	case eREADCAROBJPROGRESS_FILLBOXPARTS:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADCAROBJPROGRESS_OPENBOXPARTS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->boxParts = new void *[section->count];
		reader.state = eREADCAROBJPROGRESS_FILLBOXPARTS;
	case eREADCAROBJPROGRESS_FILLBOXPARTS:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->boxParts[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->boxParts[i] = (void *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->boxPartCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->boxPartCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENTEXTURES1:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADCAROBJPROGRESS_OPENTEXTURES1:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));
			} else {'''),
        ('''			reader.cur->textures1Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->textures1Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENTEXTURES2:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADCAROBJPROGRESS_OPENTEXTURES2:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				reader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));
			} else {'''),
        ('''			reader.cur->textures2Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->textures2Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENMODELS1:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADCAROBJPROGRESS_OPENMODELS1:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				data = (ModelNode *)(entry->offset + 0x10);
				RelocateModel((FileSection *)entry->offset, data);
				reader.cur->models1[i] = new CModel;''',
         '''			if (entry->size != 0) {
				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(reader.section, entry), data);
				reader.cur->models1[i] = new CModel;'''),
        ('''			reader.cur->models1Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->models1Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADCAROBJPROGRESS_OPENMODELS2:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADCAROBJPROGRESS_OPENMODELS2:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				data = (ModelNode *)(entry->offset + 0x10);
				RelocateModel((FileSection *)entry->offset, data);
				reader.cur->models2[i] = new CModel;''',
         '''			if (entry->size != 0) {
				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(reader.section, entry), data);
				reader.cur->models2[i] = new CModel;'''),
        ('''			reader.cur->models2Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->models2Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('BOOL FileManager::checkCacheTableEntry(char * id) {', 'BOOL FileManager::checkCacheTableEntry(size_t id) {'),
        ('void * FileManager::getCacheTableEntry(char * id, UINT y, UINT z) {', 'void * FileManager::getCacheTableEntry(size_t id, UINT y, UINT z) {'),
        ('BOOL FileManager::initCacheTableEntry(char * path) {', 'BOOL FileManager::initCacheTableEntry(size_t path) {'),
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('g_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);',
         'reader.cur->colliders[i] = (CollisionTreeNode *)LoadCollisionTree(reader.cur->colliders[i], entry->size);'),
        ('RelocateTagRecord(reader.cur->tags[i]);',
         'reader.cur->tags[i] = LoadTagRecord(reader.cur->tags[i], entry->size);'),
        ('\tthis->endingDemo.entries = file->entries;\n\tfor (UINT i = 0; i < this->endingDemo.count; i++) {\n\t\tfor (UINT k = 0; k < 4; k++) {\n\t\t\tif (this->endingDemo.entries[i].players[k] != NULL) {\n\t\t\t\tthis->endingDemo.entries[i].players[k] = (PlayerStart *)((BYTE *)this->endingDemo.entries[i].players[k] + (UINT)file);\n\t\t\t\tthis->endingDemo.entries[i].players[k]->inputRecord = (DWORD *)(this->endingDemo.entries[i].players[k] + 1);\n\t\t\t}\n\t\t}\n\t\tif (this->endingDemo.entries[i].cameras != NULL) {\n\t\t\tthis->endingDemo.entries[i].cameras = (DemoCamEntry *)((BYTE *)this->endingDemo.entries[i].cameras + (UINT)file);\n\t\t\tfor (UINT t = 0; t < this->endingDemo.entries[i].cameraCount; t++) {\n\t\t\t\tif (this->endingDemo.entries[i].cameras[t].keys != NULL) {\n\t\t\t\t\tthis->endingDemo.entries[i].cameras[t].keys = (CameraAnim *)((BYTE *)this->endingDemo.entries[i].cameras[t].keys + (UINT)file);\n\t\t\t\t\tRelocateCameraMotion(this->endingDemo.entries[i].cameras[t].keys);\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n\n',
         '\tthis->endingDemo.entries = WideLoadDemo((const DemoFileDisc *)file);\n}\n\n'),
        ('\t\treturn (void *)obj->textures1[z];',
         '\t\treturn (void *)(size_t)obj->textures1[z];'),
        ('\t\t\treturn (void *)this->ending.textures[z];',
         '\t\t\treturn (void *)(size_t)this->ending.textures[z];'),
        ('''	binHeld:
		if (this->FinishRead()) {
			RelocateSection(reader.file);
			reader.entry = &reader.file->first;''',
         '''	binHeld:
		if (this->FinishRead()) {
			reader.entry = &reader.file->first;'''),
        ('''	datHeld:
		if (this->FinishRead()) {
			RelocateSection(reader.file);
			reader.entry = &reader.file->first;''',
         '''	datHeld:
		if (this->FinishRead()) {
			reader.entry = &reader.file->first;'''),
        ('SAFE_DELETE_ARRAY(reader.cur->tags);',
         '''FreeLoadedRecords(reader.cur->tags, reader.cur->tagCount);
		SAFE_DELETE_ARRAY(reader.cur->tags);'''),
        ('SAFE_DELETE_ARRAY(obj->tags);',
         '''FreeLoadedRecords(obj->tags, obj->tagCount);
		SAFE_DELETE_ARRAY(obj->tags);'''),
        ('SAFE_DELETE_ARRAY(reader.cur->colliders);',
         '''FreeLoadedRecords(reader.cur->colliders, reader.cur->colliderCount);
		SAFE_DELETE_ARRAY(reader.cur->colliders);'''),
        ('SAFE_DELETE_ARRAY(obj->colliders);',
         '''FreeLoadedRecords(obj->colliders, obj->colliderCount);
		SAFE_DELETE_ARRAY(obj->colliders);'''),
        ('''				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(reader.section, entry), data);
				reader.cur->models1[i] = new CModel;''',
         '''				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				ModelNodes built(SectionData(reader.section, entry), data);
				data = built.nodes;
				reader.cur->models1[i] = new CModel;'''),
        ('''				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(reader.section, entry), data);
				reader.cur->models2[i] = new CModel;''',
         '''				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				ModelNodes built(SectionData(reader.section, entry), data);
				data = built.nodes;
				reader.cur->models2[i] = new CModel;'''),
    ],
    'JSRF/Files/FontGarageFiles.cpp': [
        ('\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->fonts.file);\n'
         '\t\t\tFileSectionEntry * entry = &((FileSection *)this->fonts.file)->first;\n'
         '\t\t\tDWORD * out = this->fonts.textures;\n'
         '\t\t\tfor (int n = 6; n != 0; n--) {\n'
         '\t\t\t\t*out = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\tout++;',
         '\t\tif (this->FinishRead()) {\n'
          '\t\t\tFileSectionEntry * entry = &((FileSection *)this->fonts.file)->first;\n'
          '\t\t\tDWORD * out = this->fonts.textures;\n'
          '\t\t\tfor (int n = 6; n != 0; n--) {\n'
          '\t\t\t\t*out = g_textureSlots.ParseTexture((void *)SectionData((FileSection *)this->fonts.file, entry));\n'
          '\t\t\t\tentry = SectionNext((FileSection *)this->fonts.file, entry);\n'
          '\t\t\t\tout++;'),
        ('''	case eREADGARAGEPROGRESS_OPENPARTTEXTURES:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures = new UINT *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLPARTTEXTURES;
	case eREADGARAGEPROGRESS_FILLPARTTEXTURES:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADGARAGEPROGRESS_OPENPARTTEXTURES:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->partTextures = new UINT *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLPARTTEXTURES;
	case eREADGARAGEPROGRESS_FILLPARTTEXTURES:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->partTextures[i] = (UINT *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->partTextures[i] = (UINT *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->partTexturesCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->partTexturesCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADGARAGEPROGRESS_OPENANIMATIONS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->animations = new Motion *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLANIMATIONS;
	case eREADGARAGEPROGRESS_FILLANIMATIONS:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADGARAGEPROGRESS_OPENANIMATIONS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->animations = new Motion *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLANIMATIONS;
	case eREADGARAGEPROGRESS_FILLANIMATIONS:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->animations[i] = (Motion *)entry->offset;
				RelocateMotion(reader.cur->animations[i]);''',
         '''			if (entry->size != 0) {
				reader.cur->animations[i] = (Motion *)SectionData(reader.section, entry);
				RelocateMotion(reader.cur->animations[i]);'''),
        ('''			reader.cur->animationCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->animationCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADGARAGEPROGRESS_OPENTABLES:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->tables = new void *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTABLES;
	case eREADGARAGEPROGRESS_FILLTABLES:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADGARAGEPROGRESS_OPENTABLES:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->tables = new void *[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTABLES;
	case eREADGARAGEPROGRESS_FILLTABLES:
		for (i = 0; i < section->count; i++) {'''),
        ('''			if (entry->size != 0) {
				reader.cur->tables[i] = (void *)entry->offset;
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->tables[i] = (void *)SectionData(reader.section, entry);
			} else {'''),
        ('''			reader.cur->tableCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->tableCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADGARAGEPROGRESS_OPENTEXTURES1:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &(section = reader.section)->first;
		reader.cur->textures1 = new DWORD[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTEXTURES1;
	case eREADGARAGEPROGRESS_FILLTEXTURES1:
		for (i = 0; i < section->count; i++) {''',
         '''	case eREADGARAGEPROGRESS_OPENTEXTURES1:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		entry = &(section = reader.section)->first;
		reader.cur->textures1 = new DWORD[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTEXTURES1;
	case eREADGARAGEPROGRESS_FILLTEXTURES1:
		for (i = 0; i < section->count; i++) {'''),
        ('''		entry = &(section = reader.section)->first;
		reader.cur->textures1 = new DWORD[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTEXTURES1;
	case eREADGARAGEPROGRESS_FILLTEXTURES1:
		for (i = 0; i < section->count; i++) {
			reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			reader.cur->textures1Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''		entry = &(section = reader.section)->first;
		reader.cur->textures1 = new DWORD[section->count];
		reader.state = eREADGARAGEPROGRESS_FILLTEXTURES1;
	case eREADGARAGEPROGRESS_FILLTEXTURES1:
		for (i = 0; i < section->count; i++) {
			reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));
			reader.cur->textures1Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADGARAGEPROGRESS_OPENTEXTURES2:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADGARAGEPROGRESS_OPENTEXTURES2:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				reader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {''',
         '''			if (entry->size != 0) {
				reader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));
			} else {'''),
        ('''			reader.cur->textures2Count++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->textures2Count++;
			entry = SectionNext(reader.section, entry);'''),
        ('''	case eREADGARAGEPROGRESS_OPENMODELS:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;''',
         '''	case eREADGARAGEPROGRESS_OPENMODELS:
		reader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);
		reader.entry = SectionNext((FileSection *)reader.file, reader.entry);
		section = reader.section;'''),
        ('''			if (entry->size != 0) {
				data = (ModelNode *)(entry->offset + 0x10);
				RelocateModel((FileSection *)entry->offset, data);
				reader.cur->models[i] = new CModel;''',
         '''			if (entry->size != 0) {
				data = (ModelNode *)((BYTE *)SectionData(reader.section, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(reader.section, entry), data);
				reader.cur->models[i] = new CModel;'''),
        ('''			reader.cur->modelCount++;
			entry = (FileSectionEntry *)entry->next;''',
         '''			reader.cur->modelCount++;
			entry = SectionNext(reader.section, entry);'''),
        ('RelocateMotion(reader.cur->animations[i]);',
         'reader.cur->animations[i] = WideLoadMotion((const MotionDisc *)reader.cur->animations[i]);'),
        ('\t\t\tcase eGARAGEDATA_TEXTURE1: return (void *)obj->textures1[z];',
         '\t\t\tcase eGARAGEDATA_TEXTURE1: return (void *)(size_t)obj->textures1[z];'),
        ('\t\t\tcase eGARAGEDATA_TEXTURE2: return (void *)obj->textures2[z];',
         '\t\t\tcase eGARAGEDATA_TEXTURE2: return (void *)(size_t)obj->textures2[z];'),
        ('''	case eREADGARAGEPROGRESS_WAITBIN:
		if (this->FinishRead()) {
			RelocateSection(reader.file);
			reader.entry = &reader.file->first;''',
         '''	case eREADGARAGEPROGRESS_WAITBIN:
		if (this->FinishRead()) {
			reader.entry = &reader.file->first;'''),
        ('''	case eREADGARAGEPROGRESS_WAITDAT:
		if (this->FinishRead()) {
			RelocateSection(reader.file);
			reader.entry = &reader.file->first;''',
         '''	case eREADGARAGEPROGRESS_WAITDAT:
		if (this->FinishRead()) {
			reader.entry = &reader.file->first;'''),
        ('\t\t\t\tRelocateModel((FileSection *)SectionData(reader.section, entry), data);',
         '''				ModelNodes built(SectionData(reader.section, entry), data);
				data = built.nodes;'''),
    ],
    'JSRF/Files/IconAndSprNormLoaders.cpp': [
        ('this->sprNormPending->partTextures = (UINT * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->partTextures = (UINT * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->partTextures));'),
        ('this->sprNormPending->motions = (Motion * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->motions = (Motion * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->motions));'),
        ('this->sprNormPending->models = (CModel * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->models = (CModel * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->models));'),
        ('''BOOL FileManager::readCharIcon() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (this->iconReadState) {
	case eREADCHARICONPROGRESS_STARTTEXTURES:
		this->iconReadState = eREADCHARICONPROGRESS_OPENTEXTURES;
	case eREADCHARICONPROGRESS_OPENTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLTEXTURES;
	case eREADCHARICONPROGRESS_FILLTEXTURES:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				this->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				this->pendingIcon->textureKeys[j] = 0;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCHARICONPROGRESS_STARTPARTTEXTURES;
		break;
	case eREADCHARICONPROGRESS_STARTPARTTEXTURES:
		this->iconReadState = eREADCHARICONPROGRESS_OPENPARTTEXTURES;
	case eREADCHARICONPROGRESS_OPENPARTTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLPARTTEXTURES;
	case eREADCHARICONPROGRESS_FILLPARTTEXTURES:
		for (UINT j = 0; j < 3; j++) {
			// a defect: four times the size that is copied
			if (entry->size != 0) {
				this->pendingIcon->partTextures[j] = new UINT[entry->size];
				memcpy(this->pendingIcon->partTextures[j], (void *)entry->offset, entry->size);
			} else {
				this->pendingIcon->partTextures[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCHARICONPROGRESS_STARTMODELS;
		break;
	case eREADCHARICONPROGRESS_STARTMODELS:
		this->iconReadState = eREADCHARICONPROGRESS_OPENMODELS;
	case eREADCHARICONPROGRESS_OPENMODELS:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLMODELS;
	case eREADCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)(entry->offset + 0x10);
				RelocateModel((FileSection *)entry->offset, node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];
				SET_MODEL_FLAG(this->pendingIcon->models[j], eMODELFLAG_LIT, FALSE);
			} else {
				this->pendingIcon->models[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCHARICONPROGRESS_ADDTOLINKEDLIST;
		break;
	case eREADCHARICONPROGRESS_ADDTOLINKEDLIST:
		this->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;
		*this->ptrToNextOfLastIcon = this->pendingIcon;
		this->ptrToNextOfLastIcon = &this->pendingIcon->next;
		this->pendingIcon = NULL;
		VirtualFree(this->iconFileBuf, 0, MEM_RELEASE);''',
         '''BOOL FileManager::readCharIcon() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (this->iconReadState) {
	case eREADCHARICONPROGRESS_STARTTEXTURES:
		this->iconReadState = eREADCHARICONPROGRESS_OPENTEXTURES;
	case eREADCHARICONPROGRESS_OPENTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLTEXTURES;
	case eREADCHARICONPROGRESS_FILLTEXTURES:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				this->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)SectionData(this->iconSection, entry));
			} else {
				this->pendingIcon->textureKeys[j] = 0;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCHARICONPROGRESS_STARTPARTTEXTURES;
		break;
	case eREADCHARICONPROGRESS_STARTPARTTEXTURES:
		this->iconReadState = eREADCHARICONPROGRESS_OPENPARTTEXTURES;
	case eREADCHARICONPROGRESS_OPENPARTTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLPARTTEXTURES;
	case eREADCHARICONPROGRESS_FILLPARTTEXTURES:
		for (UINT j = 0; j < 3; j++) {
			// a defect: four times the size that is copied
			if (entry->size != 0) {
				this->pendingIcon->partTextures[j] = new UINT[entry->size];
				memcpy(this->pendingIcon->partTextures[j], (void *)SectionData(this->iconSection, entry), entry->size);
			} else {
				this->pendingIcon->partTextures[j] = NULL;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCHARICONPROGRESS_STARTMODELS;
		break;
	case eREADCHARICONPROGRESS_STARTMODELS:
		this->iconReadState = eREADCHARICONPROGRESS_OPENMODELS;
	case eREADCHARICONPROGRESS_OPENMODELS:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCHARICONPROGRESS_FILLMODELS;
	case eREADCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(this->iconSection, entry), node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];
				SET_MODEL_FLAG(this->pendingIcon->models[j], eMODELFLAG_LIT, FALSE);
			} else {
				this->pendingIcon->models[j] = NULL;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCHARICONPROGRESS_ADDTOLINKEDLIST;
		break;
	case eREADCHARICONPROGRESS_ADDTOLINKEDLIST:
		this->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;
		*this->ptrToNextOfLastIcon = this->pendingIcon;
		this->ptrToNextOfLastIcon = &this->pendingIcon->next;
		this->pendingIcon = NULL;
		VirtualFree(this->iconFileBuf, 0, MEM_RELEASE);'''),
        ('''	case eREADCHARICONPROGRESS_WAIT:
		if (this->FinishRead()) {
			RelocateSection(this->iconFileBuf);
			this->iconNextSection = &(this->iconFileBuf)->first;
			this->iconReadState = eREADCHARICONPROGRESS_STARTTEXTURES;''',
         '''	case eREADCHARICONPROGRESS_WAIT:
		if (this->FinishRead()) {
			this->iconNextSection = &(this->iconFileBuf)->first;
			this->iconReadState = eREADCHARICONPROGRESS_STARTTEXTURES;'''),
        ('''BOOL FileManager::readCurrentCharIcon() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (this->iconReadState) {
	case eREADCURRENTCHARICONPROGRESS_STARTTEXTURES:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_OPENTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_FILLTEXTURES:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				this->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				this->pendingIcon->textureKeys[j] = 0;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTPARTTEXTURES;
		break;
	case eREADCURRENTCHARICONPROGRESS_STARTPARTTEXTURES:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENPARTTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_OPENPARTTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLPARTTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_FILLPARTTEXTURES:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				this->pendingIcon->partTextures[j] = new UINT[entry->size];
				memcpy(this->pendingIcon->partTextures[j], (void *)entry->offset, entry->size);
			} else {
				this->pendingIcon->partTextures[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTMODELS;
		break;
	case eREADCURRENTCHARICONPROGRESS_STARTMODELS:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENMODELS;
	case eREADCURRENTCHARICONPROGRESS_OPENMODELS:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)entry->offset;
		this->iconNextSection = (FileSectionEntry *)entry->next;
		RelocateSection(this->iconSection);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLMODELS;
	case eREADCURRENTCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)(entry->offset + 0x10);
				RelocateModel((FileSection *)entry->offset, node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];
				SET_MODEL_FLAG(this->pendingIcon->models[j], eMODELFLAG_LIT, FALSE);
			} else {
				this->pendingIcon->models[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_ADDTOLINKEDLIST;
		break;
	case eREADCURRENTCHARICONPROGRESS_ADDTOLINKEDLIST:
		this->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;
		*this->ptrToNextOfLastIcon = this->pendingIcon;
		this->ptrToNextOfLastIcon = &this->pendingIcon->next;
		this->pendingIcon = NULL;
		VirtualFree(this->iconFileBuf, 0, MEM_RELEASE);''',
         '''BOOL FileManager::readCurrentCharIcon() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (this->iconReadState) {
	case eREADCURRENTCHARICONPROGRESS_STARTTEXTURES:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_OPENTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_FILLTEXTURES:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				this->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)SectionData(this->iconSection, entry));
			} else {
				this->pendingIcon->textureKeys[j] = 0;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTPARTTEXTURES;
		break;
	case eREADCURRENTCHARICONPROGRESS_STARTPARTTEXTURES:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENPARTTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_OPENPARTTEXTURES:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLPARTTEXTURES;
	case eREADCURRENTCHARICONPROGRESS_FILLPARTTEXTURES:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				this->pendingIcon->partTextures[j] = new UINT[entry->size];
				memcpy(this->pendingIcon->partTextures[j], (void *)SectionData(this->iconSection, entry), entry->size);
			} else {
				this->pendingIcon->partTextures[j] = NULL;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTMODELS;
		break;
	case eREADCURRENTCHARICONPROGRESS_STARTMODELS:
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_OPENMODELS;
	case eREADCURRENTCHARICONPROGRESS_OPENMODELS:
		entry = this->iconNextSection;
		this->iconSection = (FileSection *)SectionData(this->iconFileBuf, entry);
		this->iconNextSection = SectionNext(this->iconFileBuf, entry);
		section = this->iconSection;
		entry = &section->first;
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_FILLMODELS;
	case eREADCURRENTCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(this->iconSection, entry), node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];
				SET_MODEL_FLAG(this->pendingIcon->models[j], eMODELFLAG_LIT, FALSE);
			} else {
				this->pendingIcon->models[j] = NULL;
			}
			entry = SectionNext(this->iconSection, entry);
		}
		this->iconReadState = eREADCURRENTCHARICONPROGRESS_ADDTOLINKEDLIST;
		break;
	case eREADCURRENTCHARICONPROGRESS_ADDTOLINKEDLIST:
		this->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;
		*this->ptrToNextOfLastIcon = this->pendingIcon;
		this->ptrToNextOfLastIcon = &this->pendingIcon->next;
		this->pendingIcon = NULL;
		VirtualFree(this->iconFileBuf, 0, MEM_RELEASE);'''),
        ('''	case eREADCURRENTCHARICONPROGRESS_WAIT:
		if (this->FinishRead()) {
			RelocateSection(this->iconFileBuf);
			this->iconNextSection = &(this->iconFileBuf)->first;
			this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTTEXTURES;''',
         '''	case eREADCURRENTCHARICONPROGRESS_WAIT:
		if (this->FinishRead()) {
			this->iconNextSection = &(this->iconFileBuf)->first;
			this->iconReadState = eREADCURRENTCHARICONPROGRESS_STARTTEXTURES;'''),
        ('\tcase 2:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection(this->sprNormFileBuf);\n'
         '\t\t\tthis->sprNormNextSection = &(this->sprNormFileBuf)->first;\n'
         '\t\t\tthis->sprNormReadState = 4;',
         '\tcase 2:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->sprNormNextSection = &(this->sprNormFileBuf)->first;\n'
          '\t\t\tthis->sprNormReadState = 4;'),
        ('\tcase 5:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tentry = &this->sprNormSection->first;',
         '\tcase 5:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tentry = &this->sprNormSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->sprNormPending->partTextures[j] = (UINT *)entry->offset;\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->sprNormPending->partTextures[j] = (UINT *)SectionData(this->sprNormSection, entry);\n'
          '\t\t\t} else {'),
        ('\t\t\tthis->sprNormPending->partTexturesCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->sprNormPending->partTexturesCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('\tcase 8:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tentry = &this->sprNormSection->first;',
         '\tcase 8:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tentry = &this->sprNormSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->sprNormPending->motions[j] = (Motion *)entry->offset;\n'
         '\t\t\t\tRelocateMotion(this->sprNormPending->motions[j]);',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->sprNormPending->motions[j] = (Motion *)SectionData(this->sprNormSection, entry);\n'
          '\t\t\t\tRelocateMotion(this->sprNormPending->motions[j]);'),
        ('\t\t\tthis->sprNormPending->motionCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->sprNormPending->motionCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('\tcase 0xB:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection(this->sprNormFileBuf);\n'
         '\t\t\tthis->sprNormNextSection = &(this->sprNormFileBuf)->first;\n'
         '\t\t\tthis->sprNormReadState = 0xD;',
         '\tcase 0xB:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->sprNormNextSection = &(this->sprNormFileBuf)->first;\n'
          '\t\t\tthis->sprNormReadState = 0xD;'),
        ('\tcase 0xE:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tentry = &this->sprNormSection->first;',
         '\tcase 0xE:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tentry = &this->sprNormSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->sprNormPending->textures[j] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t}\n'
         '\t\t\tthis->sprNormPending->textureCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->sprNormPending->textures[j] = g_textureSlots.ParseTexture((void *)SectionData(this->sprNormSection, entry));\n'
          '\t\t\t}\n'
          '\t\t\tthis->sprNormPending->textureCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('\tcase 0x11:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tsection = this->sprNormSection;',
         '\tcase 0x11:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext(this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tsection = this->sprNormSection;'),
        ('\t\t\tif (sized->size != 0) {\n'
         '\t\t\t\tFileSection * model = (FileSection *)sized->offset;\n'
         '\t\t\t\ttotal += model->count;\n'
         '\t\t\t}\n'
         '\t\t\tsized = (FileSectionEntry *)sized->next;\n'
         '\t\t}',
         '\t\t\tif (sized->size != 0) {\n'
          '\t\t\t\tFileSection * model = (FileSection *)SectionData(this->sprNormSection, sized);\n'
          '\t\t\t\ttotal += model->count;\n'
          '\t\t\t}\n'
          '\t\t\tsized = SectionNext(this->sprNormSection, sized);\n'
          '\t\t}'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tModelNode * nodes = (ModelNode *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((FileSection *)entry->offset, nodes);\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tModelNode * nodes = (ModelNode *)((BYTE *)SectionData(this->sprNormSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((FileSection *)SectionData(this->sprNormSection, entry), nodes);\n'
          '\t\t\t\tthis->sprNormPending->models[i] = new CModel;'),
        ('\t\t\tthis->sprNormPending->modelCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->sprNormPending->modelCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('RelocateMotion(this->sprNormPending->motions[j]);',
         'this->sprNormPending->motions[j] = WideLoadMotion((const MotionDisc *)this->sprNormPending->motions[j]);'),
        ('\t\t\t\tRelocateModel((FileSection *)SectionData(this->sprNormSection, entry), nodes);\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built(SectionData(this->sprNormSection, entry), nodes);\n'
         '\t\t\t\tnodes = built.nodes;\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;'),
        ('\t\t\treturn (void *)files->textures[z];',
         '\t\t\treturn (void *)(size_t)files->textures[z];'),
        ('''	case eREADCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(this->iconSection, entry), node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];''',
         '''	case eREADCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				ModelNodes built(SectionData(this->iconSection, entry), node);
				node = built.nodes;
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];'''),
        ('''	case eREADCURRENTCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				RelocateModel((FileSection *)SectionData(this->iconSection, entry), node);
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];''',
         '''	case eREADCURRENTCHARICONPROGRESS_FILLMODELS:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ModelNode * node = (ModelNode *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);
				ModelNodes built(SectionData(this->iconSection, entry), node);
				node = built.nodes;
				this->pendingIcon->models[j] = new CModel;
				this->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, node);
				this->pendingIcon->models[j]->partTextures = this->pendingIcon->partTextures[j];'''),
    ],
    'JSRF/Files/MapStageLoaders.cpp': [
        ('''	case eREADMAPPROGRESS_OPENPARTTEXTURES:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;''',
         '''	case eREADMAPPROGRESS_OPENPARTTEXTURES:
		this->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);
		this->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);
		entry = &this->mapSection->first;'''),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->partTextures[i] = (UINT *)entry->offset;\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->partTextures[i] = (UINT *)SectionData(this->mapSection, entry);\n'
          '\t\t\t} else {'),
        ('\t\t\tthis->mapPending->partTexturesCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->partTexturesCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('''	case eREADMAPPROGRESS_OPENMOTIONS:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;''',
         '''	case eREADMAPPROGRESS_OPENMOTIONS:
		this->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);
		this->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);
		entry = &this->mapSection->first;'''),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->motions[i] = (Motion *)entry->offset;\n'
         '\t\t\t\tRelocateMotion(this->mapPending->motions[i]);',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->motions[i] = (Motion *)SectionData(this->mapSection, entry);\n'
          '\t\t\t\tRelocateMotion(this->mapPending->motions[i]);'),
        ('\t\t\tthis->mapPending->motionCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->motionCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('''	case eREADMAPPROGRESS_OPENTABLES:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;''',
         '''	case eREADMAPPROGRESS_OPENTABLES:
		this->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);
		this->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);
		entry = &this->mapSection->first;'''),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->tables[i] = (void *)entry->offset;\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->tables[i] = (void *)SectionData(this->mapSection, entry);\n'
          '\t\t\t} else {'),
        ('\t\t\tthis->mapPending->tableCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->tableCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('''	case eREADMAPPROGRESS_OPENTEXTURES:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;''',
         '''	case eREADMAPPROGRESS_OPENTEXTURES:
		this->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);
		this->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);
		entry = &this->mapSection->first;'''),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->textures[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->textures[i] = g_textureSlots.ParseTexture((void *)SectionData(this->mapSection, entry));\n'
          '\t\t\t} else {'),
        ('\t\t\tthis->mapPending->textureCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->textureCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('''	case eREADMAPPROGRESS_OPENMODELS:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		this->mapCurrentSection = this->mapSection;''',
         '''	case eREADMAPPROGRESS_OPENMODELS:
		this->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);
		this->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);
		this->mapCurrentSection = this->mapSection;'''),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tModelNode * nodes = (ModelNode *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((FileSection *)entry->offset, nodes);\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tModelNode * nodes = (ModelNode *)((BYTE *)SectionData(this->mapSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((FileSection *)SectionData(this->mapSection, entry), nodes);\n'
          '\t\t\t\tthis->mapPending->models[i] = new CModel;'),
        ('\t\t\tthis->mapPending->modelCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->modelCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('void FileManager::freeStage1(char * path) {', 'void FileManager::freeStage1(size_t id) {'),
        ('p->stageId != (UINT)path', 'p->stageId != (UINT)id'),
        ('RelocateMotion(this->mapPending->motions[i]);',
         'this->mapPending->motions[i] = WideLoadMotion((const MotionDisc *)this->mapPending->motions[i]);'),
        ('\t\t\t\tRelocateModel((FileSection *)SectionData(this->mapSection, entry), nodes);\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built(SectionData(this->mapSection, entry), nodes);\n'
         '\t\t\t\tnodes = built.nodes;\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;'),
        ('\t\tcase eMAPDATA_TEXTURE: return (void *)p->textures[z];',
         '\t\tcase eMAPDATA_TEXTURE: return (void *)(size_t)p->textures[z];'),
        ('''	case eREADMAPPROGRESS_WAITBIN:
		if (FinishRead()) {
			RelocateSection(this->mapFile);
			this->mapNextSection = &this->mapFile->first;''',
         '''	case eREADMAPPROGRESS_WAITBIN:
		if (FinishRead()) {
			this->mapNextSection = &this->mapFile->first;'''),
        ('''	case eREADMAPPROGRESS_WAITDAT:
		if (FinishRead()) {
			RelocateSection(this->mapFile);
			this->mapNextSection = &this->mapFile->first;''',
         '''	case eREADMAPPROGRESS_WAITDAT:
		if (FinishRead()) {
			this->mapNextSection = &this->mapFile->first;'''),
    ],
    'JSRF/Files/TitleFiles.cpp': [
        ('RelocateMotion(this->title.motions[i]);',
         'this->title.motions[i] = WideLoadMotion((const MotionDisc *)this->title.motions[i]);'),
        ('\tthis->playdemo.entries = file->entries;\n\tfor (UINT i = 0; i < this->playdemo.count; i++) {\n\t\tfor (UINT k = 0; k < 4; k++) {\n\t\t\tif (this->playdemo.entries[i].players[k] != NULL) {\n\t\t\t\tthis->playdemo.entries[i].players[k] = (PlayerStart *)((BYTE *)this->playdemo.entries[i].players[k] + (UINT)file);\n\t\t\t\tthis->playdemo.entries[i].players[k]->inputRecord = (DWORD *)(this->playdemo.entries[i].players[k] + 1);\n\t\t\t}\n\t\t}\n\t\tif (this->playdemo.entries[i].cameras != NULL) {\n\t\t\tthis->playdemo.entries[i].cameras = (DemoCamEntry *)((BYTE *)this->playdemo.entries[i].cameras + (UINT)file);\n\t\t\tfor (UINT t = 0; t < this->playdemo.entries[i].cameraCount; t++) {\n\t\t\t\tif (this->playdemo.entries[i].cameras[t].keys != NULL) {\n\t\t\t\t\tthis->playdemo.entries[i].cameras[t].keys = (CameraAnim *)((BYTE *)this->playdemo.entries[i].cameras[t].keys + (UINT)file);\n\t\t\t\t\tRelocateCameraMotion(this->playdemo.entries[i].cameras[t].keys);\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n\n',
         '\tthis->playdemo.entries = WideLoadDemo((const DemoFileDisc *)file);\n}\n\n'),
        ('\t\t\t\tRelocateModel(SECTION_DATA(FileSection, section, entry), data);',
         '''				ModelNodes built(SECTION_DATA(FileSection, section, entry), data);
				data = built.nodes;'''),
    ],
    'JSRF/Files/FileManagerEnemies.cpp': [
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('g_collisionManager.RelocateTree(record->collisions[i], (int)record->collisions[i]);',
         'record->collisions[i] = (CollisionTreeNode *)LoadCollisionTree(record->collisions[i], item->size);'),
        ('RelocateMotion(record->animations[k]);',
         'record->animations[k] = WideLoadMotion((const MotionDisc *)record->animations[k]);'),
        ('\t\t\t\tRelocateModel(SECTION_DATA(FileSection, section, item), data);',
         '''				ModelNodes built(SECTION_DATA(FileSection, section, item), data);
				data = built.nodes;'''),
    ],
    'JSRF/Files/FileManager.cpp': [
        ('memset(this->missionDatReading->recordHeads, 0, this->missionDatReading->count * 4);',
         'memset(this->missionDatReading->recordHeads, 0, this->missionDatReading->count * sizeof(*this->missionDatReading->recordHeads));'),
        ('memset(this->missionDatReading->drawRecords, 0, this->missionDatReading->count * 4);',
         'memset(this->missionDatReading->drawRecords, 0, this->missionDatReading->count * sizeof(*this->missionDatReading->drawRecords));'),
        ('*out = data;\n\t\t\t\tRelocateMotion(data);',
         '*out = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(menu->cameraDat1);',
         'menu->cameraDat1 = WideLoadCamera((const CameraDisc *)menu->cameraDat1);'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->models[j] = new CModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->models[j] = new CModel;'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->gizaModels[j] = new CGizaModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->gizaModels[j] = new CGizaModel;'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->shadowModels[j] = new CShadowModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->shadowModels[j] = new CShadowModel;'),
        ('\t\t\t\t\t\tRelocateModel(mesh, (ModelNode *)&mesh->first);\n'
         '\t\t\t\t\t\tthis->missionDatReading->drawRecords[record->index] = new BatchDrawRecord;\n'
         '\t\t\t\t\t\tAppendBatchMesh(this->missionDatReading->drawRecords[record->index], record->index, g_pMGameGLInterface, g_drawFactory, (MeshDescription * __ptr32 *)&mesh->first);',
         '\t\t\t\t\t\tModelNodes built(mesh, &mesh->first);\n'
         '\t\t\t\t\t\tthis->missionDatReading->drawRecords[record->index] = new BatchDrawRecord;\n'
         '\t\t\t\t\t\tAppendBatchMesh(this->missionDatReading->drawRecords[record->index], record->index, g_pMGameGLInterface, g_drawFactory, (MeshDescription * __ptr32 *)&built.nodes->model);'),
        ('resolveMissionBinPtrs(this->pendingMissionBin->buf);',
         'this->pendingMissionBin->built = WideLoadMission(this->pendingMissionBin->buf);'),
        ('\t\tif (mission->id == id && y == 0) {\n\t\t\treturn mission->buf;',
         '\t\tif (mission->id == id && y == 0) {\n\t\t\treturn mission->built;'),
        ('\t\t\treturn (void *)misc->textureKeysFirst[z];',
         '\t\t\treturn (void *)(size_t)misc->textureKeysFirst[z];'),
        ('''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			RelocateModel(sub, data);
			menu->listModels[i] = new CModel;''',
         '''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			ModelNodes built(sub, data);
			data = built.nodes;
			menu->listModels[i] = new CModel;'''),
        ('''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			RelocateModel(sub, data);
			menu->models[i] = new CModel;''',
         '''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			ModelNodes built(sub, data);
			data = built.nodes;
			menu->models[i] = new CModel;'''),
        ('''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			RelocateModel(sub, data);
			menu->wallModels[i] = new CModel;''',
         '''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			ModelNodes built(sub, data);
			data = built.nodes;
			menu->wallModels[i] = new CModel;'''),
        ('''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			RelocateModel(sub, data);
			menu->keyboard[i] = new CModel;''',
         '''			ModelNode * data = (ModelNode *)&SECTION_DATA(FileSection, file, cur)->first;
			ModelNodes built(sub, data);
			data = built.nodes;
			menu->keyboard[i] = new CModel;'''),
        ('\t\t\tRelocateModel(section, data);',
         '''			ModelNodes built(section, data);
			data = built.nodes;'''),
        ('''RelocateMotion(data);
							*out = data;''',
         '*out = WideLoadMotion((const MotionDisc *)data);'),
        ('''RelocateCameraMotion(data);
							*out = data;''',
         '*out = WideLoadCamera((const CameraDisc *)data);'),
        ('#include "FileManager.hpp"\n',
         '''#include "FileManager.hpp"
#include "WideMission.hpp"
'''),
    ],
    'JSRF/Files/EventFiles.cpp': [
        # two pointers per list
        ('memset(eventInfo->curves, 0, eventInfo->pathCount * 4);',
         'memset(eventInfo->curves, 0, eventInfo->pathCount * sizeof(*eventInfo->curves));'),
        ('memset(info->parts, 0, info->kindCount * 4);',
         'memset(info->parts, 0, info->kindCount * sizeof(*info->parts));'),
        ('memset(info->shadowModels, 0, info->kindCount * 4);',
         'memset(info->shadowModels, 0, info->kindCount * sizeof(*info->shadowModels));'),
        ('memset(info->partTextures, 0, info->kindCount * 4);',
         'memset(info->partTextures, 0, info->kindCount * sizeof(*info->partTextures));'),
        ('memset(info->motions, 0, info->motionFileCount * 4);',
         'memset(info->motions, 0, info->motionFileCount * sizeof(*info->motions));'),
        ('memset(info->sceneAnimations, 0, info->sceneAnimationCount * 4);',
         'memset(info->sceneAnimations, 0, info->sceneAnimationCount * sizeof(*info->sceneAnimations));'),
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('RelocateMotion(info->motions[i]);',
         'info->motions[i] = WideLoadMotion((const MotionDisc *)info->motions[i]);'),
        ('RelocateCameraMotion(info->sceneAnimations[i]);',
         'info->sceneAnimations[i] = WideLoadCamera((const CameraDisc *)info->sceneAnimations[i]);'),
        ('\t\t\t\tRelocateModel((FileSection *)(entry - 1), (ModelNode *)entry);\n'
         '\t\t\t\tinfo->partCount[i]++;',
         '\t\t\t\tModelNodes built(entry - 1, entry);\n'
         '\t\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tinfo->partCount[i]++;'),
        ('\t\t\t\tRelocateModel((FileSection *)(entry - 1), (ModelNode *)entry);\n'
         '\t\t\t\tinfo->shadowModels[i] = new CShadowModel;',
         '\t\t\t\tModelNodes built(entry - 1, entry);\n'
         '\t\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tinfo->shadowModels[i] = new CShadowModel;'),
        ('\t\t\tRelocateModel((FileSection *)(entry - 1), (ModelNode *)entry);\n'
         '\t\t\tmodels[i] = new CModel;',
         '\t\t\tModelNodes built(entry - 1, entry);\n'
         '\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\tmodels[i] = new CModel;'),
        ('\t\t\tRelocateModel((FileSection *)(entry - 1), (ModelNode *)entry);\n'
         '\t\t\tinfo->clothModels[i] = new CModel;',
         '\t\t\tModelNodes built(entry - 1, entry);\n'
         '\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\tinfo->clothModels[i] = new CModel;'),
        ('\t\tstrcpy(eventInfo->motionNames[i], name);\n\t\tfilePos = (UINT *)((BYTE *)filePos + length);\n\t\tUINT rest = (UINT)filePos & 3;',
         '\t\tstrcpy(eventInfo->motionNames[i], name);\n\t\tfilePos = (UINT *)((BYTE *)filePos + length);\n\t\tUINT rest = (UINT)((size_t)filePos & 3);'),
        ('\t\tUINT rest = (UINT)filePos & 3;',
         '\t\tUINT rest = (UINT)((size_t)filePos & 3);'),
        ('SAFE_DELETE_ARRAY(record->collisions);',
         '''FreeLoadedRecords(record->collisions, record->collisionCount);
	SAFE_DELETE_ARRAY(record->collisions);'''),
        ('\t\tcase 2: models = info->lookModels[2] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * 4)',
         '\t\tcase 2: models = info->lookModels[2] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * sizeof(*info->clothModels))'),
        ('\t\tcase 1: models = info->lookModels[1] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * 4)',
         '\t\tcase 1: models = info->lookModels[1] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * sizeof(*info->clothModels))'),
        ('\t\tcase 0: models = info->lookModels[0] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * 4)',
         '\t\tcase 0: models = info->lookModels[0] = new CModel *[info->lookModelCounts[kind]]; memset(info->clothModels, 0, info->clothCount * sizeof(*info->clothModels))'),
        ('''		info->clothModels = new CModel *[info->clothCount];
		memset(info->clothModels, 0, info->clothCount * 4);''',
         '''		info->clothModels = new CModel *[info->clothCount];
		memset(info->clothModels, 0, info->clothCount * sizeof(*info->clothModels));'''),
        ('''		// fills every one of those later
		memset(info->clothModels, 0, info->clothCount * 4);''',
         '''		// fills every one of those later
		memset(info->clothModels, 0, info->clothCount * sizeof(*info->clothModels));'''),
        ('info->effectFileCount * 8)',
         'info->effectFileCount * sizeof(EffectRecordList))'),
    ],
    'JSRF/Input/PlayerRumble.cpp': [
        ('''// Address: 0x000A1C50
// Status: matching
int CPlayer::StartTiredLoop() {
	return playSound((UINT)this->playerSfxFileID, ePLAYERVOICE_TIREDLOOP, &this->position);
}''', '''// Address: 0x000A1C50
// Status: matching
int CPlayer::StartTiredLoop() {
	return playSound(this->playerSfxFileID, ePLAYERVOICE_TIREDLOOP, &this->position);
}'''),
        ('''// Address: 0x000A1C70
// Status: matching
void CPlayer::StartFallVoice() {
	if (this->fallVoice < 0) {
		this->fallVoice = playSound((UINT)this->playerSfxFileID, ePLAYERVOICE_FALL, &this->position);
	}
}''', '''// Address: 0x000A1C70
// Status: matching
void CPlayer::StartFallVoice() {
	if (this->fallVoice < 0) {
		this->fallVoice = playSound(this->playerSfxFileID, ePLAYERVOICE_FALL, &this->position);
	}
}'''),
    ],
    'JSRF/Effect/CLensFlare.hpp': [
        ('\tvoid *             layer1Texture;', '\tUINT               layer1Texture;'),
        ('\tvoid *             layer2Texture;', '\tUINT               layer2Texture;'),
    ],
    'JSRF/Player/CPlayer.hpp': [
        ('\tvoid *    commonSfxFileID;', '\tUINT      commonSfxFileID;'),
        ('\tvoid *    playerSfxFileID;', '\tUINT      playerSfxFileID;'),
        # folded with Language::Get, which reads only 4 bytes of this pointer,
        ('GraffitiSoulNode * GetHead();',
         'GraffitiSoulNode * GetHead() { return this->head; }   // not the alias, which reads 4 bytes'),
    ],
    # read through the Disc layouts (ModelNodes in WideFiles.cpp)
    'JSRF/Files/PeopleFiles.cpp': [
        ('\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\trec->models[j] = new CModel;',
         '\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\tdata = built.nodes;\n'
         '\t\t\t\t\trec->models[j] = new CModel;'),
        ('RelocateMotion(rec->sharedAnimations[j]);',
         'rec->sharedAnimations[j] = WideLoadMotion((const MotionDisc *)rec->sharedAnimations[j]);'),
        ('RelocateMotion(rec->variantAnimations[j]);',
         'rec->variantAnimations[j] = WideLoadMotion((const MotionDisc *)rec->variantAnimations[j]);'),
    ],
    'JSRF/Files/PlayerFileLoaders.cpp': [
        ('RelocateMotion(data);\n\t\t\t\t\t\tanims->motions[j] = data;',
         'anims->motions[j] = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(data);\n\t\t\t\t\t\tanims->cameraMotions[j] = data;',
         'anims->cameraMotions[j] = WideLoadCamera((const CameraDisc *)data);'),
        ('RelocateMotion(data);\n\t\t\t\t\t\tcharacter->binMotions[j] = data;',
         'character->binMotions[j] = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(data);\n\t\t\t\t\t\tcharacter->binCameraMotions[j] = data;',
         'character->binCameraMotions[j] = WideLoadCamera((const CameraDisc *)data);'),
        # offsets in the first and fourth sections are read in WidePeople.cpp
        ('\t\t\t\t\tPlayerStatsBlock * stats = anims->stats;\n\t\t\t\t\tif (stats->collider.parts != NULL) {\n\t\t\t\t\t\tstats->collider.parts = (ColliderSpherePart *)((BYTE *)stats->collider.parts + (UINT)stats);\n\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerStatsBlock * stats = character->binStats;\n\t\t\t\t\tif (stats->collider.parts != NULL) {\n\t\t\t\t\t\tstats->collider.parts = (ColliderSpherePart *)((BYTE *)stats->collider.parts + (UINT)stats);\n\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerTables * tables = anims->tables;\n\t\t\t\t\tif (tables->frameFlagLists.count != 0) {\n\t\t\t\t\t\tfor (UINT k = 0; k < tables->frameFlagLists.count; k++) {\n\t\t\t\t\t\t\tif (tables->frameFlagLists.lists[k].flags != NULL) {\n\t\t\t\t\t\t\t\ttables->frameFlagLists.lists[k].flags += (UINT)tables;\n\t\t\t\t\t\t\t}\n\t\t\t\t\t\t}\n\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerTables * tables = character->binTables;\n\t\t\t\t\tif (tables->frameFlagLists.count != 0) {\n\t\t\t\t\t\tfor (UINT k = 0; k < tables->frameFlagLists.count; k++) {\n\t\t\t\t\t\t\tif (tables->frameFlagLists.lists[k].flags != NULL) {\n\t\t\t\t\t\t\t\ttables->frameFlagLists.lists[k].flags += (UINT)tables;\n\t\t\t\t\t\t\t}\n\t\t\t\t\t\t}\n\t\t\t\t\t}\n', ''),
        ('\t\treturn (void *)ch->ribbonTextureKeys[z];',
         '\t\treturn (void *)(size_t)ch->ribbonTextureKeys[z];'),
        ('\t\treturn (void *)ch->pvFileId;',
         '\t\treturn (void *)(size_t)ch->pvFileId;'),
        ('''						ModelNode * data = (ModelNode *)&sub->first;
						RelocateModel(sub, data);
						character->models[j] = new CLayeredModel;''',
         '''						ModelNode * data = (ModelNode *)&sub->first;
						ModelNodes built(sub, data);
						data = built.nodes;
						character->models[j] = new CLayeredModel;'''),
        ('''						ModelNode * data = (ModelNode *)&sub->first;
						RelocateModel(sub, data);
						character->gizaModels[j] = new CGizaModel;''',
         '''						ModelNode * data = (ModelNode *)&sub->first;
						ModelNodes built(sub, data);
						data = built.nodes;
						character->gizaModels[j] = new CGizaModel;'''),
        ('''						ModelNode * data = (ModelNode *)&sub->first;
						RelocateModel(sub, data);
						character->shadowModels[j] = new CShadowModel;''',
         '''						ModelNode * data = (ModelNode *)&sub->first;
						ModelNodes built(sub, data);
						data = built.nodes;
						character->shadowModels[j] = new CShadowModel;'''),
        ('''						ModelNode * data = (ModelNode *)&sub->first;
						RelocateModel(sub, data);
						character->clothModels[j] = new CLayeredModel;''',
         '''						ModelNode * data = (ModelNode *)&sub->first;
						ModelNodes built(sub, data);
						data = built.nodes;
						character->clothModels[j] = new CLayeredModel;'''),
    ],
    'JSRF/Files/ProgressFileLoaders.cpp': [
        ('\t\t\t\tRelocateModel(SECTION_DATA(FileSection, file, entry), data);',
         '''				ModelNodes built(SECTION_DATA(FileSection, file, entry), data);
				data = built.nodes;'''),
        ('''this->progress.motion = (Motion *)operator new(size);
				memcpy(this->progress.motion, SECTION_DATA(void, file, entry), size);
				RelocateMotion(this->progress.motion);''',
         'this->progress.motion = WideLoadMotionCopy(SECTION_DATA(void, file, entry), size);'),
    ],
    'JSRF/Files/StageBin.cpp': [
        ('''							RelocateModel(data, (ModelNode *)&data->first);
							this->backdropModels[n][k] = new CModel;
							SET_MODEL_FLAG(this->backdropModels[n][k], eMODELFLAG_SKINNED, FALSE);
							SET_MODEL_FLAG(this->backdropModels[n][k], eMODELFLAG_CULLED, TRUE);
							this->backdropModels[n][k]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)&data->first);''',
         '''							ModelNodes built(data, &data->first);
							this->backdropModels[n][k] = new CModel;
							SET_MODEL_FLAG(this->backdropModels[n][k], eMODELFLAG_SKINNED, FALSE);
							SET_MODEL_FLAG(this->backdropModels[n][k], eMODELFLAG_CULLED, TRUE);
							this->backdropModels[n][k]->Create(g_pMGameGLInterface, g_drawFactory, built.nodes);'''),
        ('RelocateMotion(data);\n\t\t\t\t\tthis->backdropMotions[i][k] = data;',
         'this->backdropMotions[i][k] = WideLoadMotion((const MotionDisc *)data);'),
        ('\t\t\tRelocateModel(section, node);',
         '''			ModelNodes built(section, node);
			node = built.nodes;'''),
        ('''	this->collisions = (Collisions *)((BYTE *)stgBinBuf + this->fileBuf->collisions);
	if (this->collisions->groups != NULL) {
		RELOCATE(CollisionModelGroup, this->collisions->groups, this->collisions);
		for (i = 0; i < this->collisions->groupCnt; i++) {
			UINT offset = (UINT)this->collisions->groups[i].models;
			if (offset != 0) {
				this->collisions->groups[i].models = (CollisionModel *)((BYTE *)this->collisions + offset);
				for (UINT j = 0; j < this->collisions->groups[i].modelCnt; j++) {
					UINT offset = (UINT)this->collisions->groups[i].models[j].vertices;
					if (offset != 0) {
						CollisionModel * models = this->collisions->groups[i].models;
						models[j].vertices = (D3DVECTOR4 *)((BYTE *)this->collisions + offset);
					}
					offset = (UINT)this->collisions->groups[i].models[j].triangles;
					if (offset != 0) {
						this->collisions->groups[i].models[j].triangles = (CollisionTriangle *)((BYTE *)this->collisions + offset);
					}
				}
			}
		}
	}
	this->fileRails = (GrindPathGroup **)((BYTE *)stgBinBuf + this->fileBuf->rails);
	RELOCATE(GrindPathGroup, *this->fileRails, this->fileRails);
	for (i = 0; i < 0x400; i++) {
		if ((*this->fileRails)[i].grindPaths != NULL) {
			RELOCATE(GrindPath *, (*this->fileRails)[i].grindPaths, this->fileRails);
			GrindPath ** paths = (*this->fileRails)[i].grindPaths;
			for (UINT j = 0; j < (*this->fileRails)[i].cnt; j++) {
				RELOCATE(GrindPath, paths[j], this->fileRails);
				GrindPath * path = paths[j];
				if ((UINT)path->nodes < this->fileBuf->railOffsetLimit) {
					RELOCATE(GrindPathNode, path->nodes, this->fileRails);
				}
			}
		}
	}
	this->fileVisuals = (StageVisuals *)((BYTE *)stgBinBuf + this->fileBuf->visuals);
	RELOCATE(StageObjectGroup, this->fileVisuals->groups, this->fileVisuals);
	RELOCATE(StageVisual, this->fileVisuals->regions, this->fileVisuals);
	for (i = 0; i < this->fileVisuals->count; i++) {
		RELOCATE(StageObject, this->fileVisuals->groups[i].objects, this->fileVisuals);
		RELOCATE(Volume, this->fileVisuals->regions[i].subs, this->fileVisuals);
		RELOCATE(UINT, this->fileVisuals->regions[i].visible, this->fileVisuals);
		RELOCATE(DirectionZone, this->fileVisuals->regions[i].directionZones, this->fileVisuals);
		RELOCATE(ColourZone, this->fileVisuals->regions[i].colourZones, this->fileVisuals);
		RELOCATE(ColourZone, this->fileVisuals->regions[i].colourZones2, this->fileVisuals);
		RELOCATE(LightZone, this->fileVisuals->regions[i].lightZones, this->fileVisuals);
	}
''',
         '''	this->built = new StageBuilt(stgBinBuf);
	this->collisions = this->built->collisions;
	this->fileRails = &this->built->railLists;
	this->fileVisuals = this->built->visuals;
'''),
        ('''		delete[] this->modelSets;
	}
}
''',
         '''		delete[] this->modelSets;
	}
	delete this->built;
}
'''),
    ],
    # read through the Disc layouts (JSRF/Files/WideFiles.hpp)
    'JSRF/Core/CTextureSlots.cpp': [
        ('\tTextureRecord * record = (TextureRecord *)texData;\n',
         '\tconst TextureRecordDisc * record = (const TextureRecordDisc *)texData;\n'),
        ('\tTextureDesc * header = &record->desc;\n', ''),
        ('\t\tTextureDesc desc = *header;\n\t\tdesc.data = header + 1;\n',
         '\t\tTextureDesc desc;\n\t\tdesc.data = (BYTE *)record + sizeof(TextureRecordDisc);\n\t\tdesc.width = record->width;\n\t\tdesc.height = record->height;\n\t\tdesc.flags = record->flags;\n\t\tdesc.levels = record->levels;\n'),
        ('UINT CTextureSlots::LoadFixedKeyTexture(int index, UINT texture) {',
         'UINT CTextureSlots::LoadFixedKeyTexture(int index, void * texture) {'),
        ('\tdesc.data = (void *)texture;\n', '\tdesc.data = texture;\n'),
        ('DWORD CTextureSlots::ParseTextureList(void * records) {',
         'UINT * CTextureSlots::ParseTextureList(void * records) {'),
        ('\treturn (DWORD)block;\n', '\treturn block;\n'),
        ('void CTextureSlots::ReleaseTextureList(DWORD handle) {\n\tUINT * block = (UINT *)handle;\n',
         'void CTextureSlots::ReleaseTextureList(UINT * handle) {\n\tUINT * block = handle;\n'),
        ('#include "CTextureSlots.hpp"\n',
         '''#include "CTextureSlots.hpp"
#include "../Files/WideFiles.hpp"
'''),
    ],
    'JSRF/Core/CTextureSlots.hpp': [
        ('UINT LoadFixedKeyTexture(int index, UINT texture);', 'UINT LoadFixedKeyTexture(int index, void * texture);'),
        ('DWORD ParseTextureList(void * records);', 'UINT * ParseTextureList(void * records);'),
        ('void ReleaseTextureList(DWORD handle);', 'void ReleaseTextureList(UINT * handle);'),
    ],
    'JSRF/Files/MarkDefaultFiles.cpp': [
        ('LoadFixedKeyTexture(0, (int)this->markDefault.file)', 'LoadFixedKeyTexture(0, this->markDefault.file)'),
        ('LoadFixedKeyTexture(1, (int)this->markDefault.file)', 'LoadFixedKeyTexture(1, this->markDefault.file)'),
    ],
    'JSRF/Mission/RacePathManager.hpp': [
        ('\tStageModelList * list;\n\tDWORD                handle;\n', '\tStageModelList * list;\n\tUINT *               handle;   // the keys of ParseTextureList\n'),
        ('\tStageBinFile *    fileBuf;           // 0xC48\n',
         '\tStageBinFile *    fileBuf;           // 0xC48\n\tstruct StageBuilt * built;           // WideFiles.hpp\n'),
    ],
    'JSRF/Files/EffectModels.cpp': [
        ('#include "EffectAndStageObjFiles.hpp"\n', '#include "EffectAndStageObjFiles.hpp"\n#include "WideFiles.hpp"   // EFFECT_FILE_STRIDE, EFFECT_FILE_DATA\n'),
        ('\t\tRelocateModel((FileSection *)(entry - 1), (ModelNode *)entry);',
         '''		ModelNodes built(entry - 1, entry);
		entry = (FileSectionEntry *)built.nodes;'''),
        ('''		memcpy(record, filePos, sizeof(ParticleParams));
		filePos += sizeof(ParticleParams) / sizeof(UINT);
''',
         '''		memcpy(record, filePos, EFFECT_FILE_DATA);
		memset((BYTE *)record + EFFECT_FILE_DATA, 0, sizeof(ParticleParams) - EFFECT_FILE_DATA);
		filePos += EFFECT_FILE_STRIDE / sizeof(UINT);
'''),
    ],
    'MUSASHI/DeviceSetup.cpp': [
        ('void * window = (void *)this->window;', 'void * window = this->window;'),
    ],
    'MUSASHI/MGLCLASS.hpp': [
        ('DWORD window;', 'HWND__ * window;'),
    ],
    'JSRF/CMusashi.hpp': [
        ('\tUINT           window;', '\tHWND__ *       window;'),
        ('int Init(UINT * instance, UINT window);', 'int Init(UINT * instance, HWND window);'),
    ],
    'JSRF/Sound/SoundBankPlay.cpp': [
        ('\t\tfor (copy = 0; copy < wav->copies; copy++) {',
         '\t\tfor (UINT copy = 0; copy < wav->copies; copy++) {'),
        ('descs[0].moduleOrFormat = (DWORD)&g_pcmStereo22050_16;', 'descs[0].moduleOrFormat = (void *)&g_pcmStereo22050_16;'),
        ('desc->nameOrData = (DWORD)wav->formats[j];', 'desc->nameOrData = wav->formats[j];'),
        ('} list = { 0xC, total + 1, descs };', '} list = { sizeof(list), total + 1, descs };'),
    ],
    'MUSASHI/SoundCreationEntry.hpp': [
        ('DWORD moduleOrFormat;', 'void * moduleOrFormat;'),
        ('DWORD typeOrDir;', 'void * typeOrDir;'),
        ('DWORD nameOrData;', 'void * nameOrData;'),
    ],
    # a pointer for some selectors and a number for others, so size_t
    'MUSASHI/DeviceCaps.cpp': [
        ('DWORD __stdcall CBufferBase::GetBufferProperty(UINT query) {', 'size_t __stdcall CBufferBase::GetBufferProperty(UINT query) {'),
        ('return (DWORD)this->vertexBuffer;', 'return (size_t)this->vertexBuffer;'),
        ('return (DWORD)this->indexBuffer;', 'return (size_t)this->indexBuffer;'),
    ],
    'MUSASHI/CVertexBuffer.hpp': [
        ('virtual DWORD   __stdcall GetBufferProperty(UINT query);', 'virtual size_t  __stdcall GetBufferProperty(UINT query);'),
    ],
    'MUSASHI/CVertexShader.hpp': [
        ('DWORD                    declaration;', 'void *                   declaration;'),
        ('HRESULT LoadShader(DWORD declaration, DWORD * function, DWORD mode);', 'HRESULT LoadShader(size_t declaration, DWORD * function, DWORD mode);'),
    ],
    'JSRF/Musashi.cpp': [
        ('int CMusashi::Init(UINT * instance, UINT window) {', 'int CMusashi::Init(UINT * instance, HWND window) {'),
        ('CreateInputManager((UINT)this->instance, this->window,',
         'CreateInputManager(this->instance, this->window,'),
        ('FindDevice((void *)DIDEVTYPE_JOYSTICK,',
         'FindDevice(DIDEVTYPE_JOYSTICK,'),
    ],
    'MUSASHI/ControllerItemTypes.hpp': [
        ('DWORD key;          ',
         'size_t key;         '),
    ],
    'JSRF/Graffiti/GraffitiTagSave.cpp': [
        ('g_pMGameGLInterface->LoadTexture((UINT)out, &desc);', 'g_pMGameGLInterface->LoadTexture((size_t)out, &desc);'),
    ],
    'JSRF/Files/MotionFile.cpp': [
        ('\tvoid * block = operator new(size + 0x14);\n\tif (block != NULL) {\n\t\tvoid * aligned = (void *)(((DWORD)block + 0x13) & ~0xF);\n\t\t((void **)aligned)[-1] = block;\n\t\tresult = aligned;',
         '\tvoid * block = operator new(size + 0x10 + sizeof(void *));\n\tif (block != NULL) {\n\t\tvoid * aligned = (void *)(((size_t)block + sizeof(void *) + 0xF) & ~(size_t)0xF);\n\t\tmemcpy((char *)aligned - sizeof(void *), &block, sizeof(void *));\n\t\tresult = aligned;'),
        ('\toperator delete(((void **)block)[-1]);', '\tvoid * original;\n\tmemcpy(&original, (char *)block - sizeof(void *), sizeof(void *));\n\toperator delete(original);'),
        ('void __stdcall RelocateModel(FileSection * section, ModelNode * nodes) {',
         '#if 0   // see ModelNodes (WideFiles.cpp)\nvoid __stdcall RelocateModel(FileSection * section, ModelNode * nodes) {'),
        ('}\n\n// Address: 0x0006EA40',
         '}\n#endif\n\n// Address: 0x0006EA40'),
        ('void __stdcall RelocateMotion(Motion * motion) {',
         '#if 0   // see WideLoadMotion\nvoid __stdcall RelocateMotion(Motion * motion) {'),
        ('}\n\n// Address: 0x0006EA90',
         '}\n#endif\n\n// Address: 0x0006EA90'),
        ('void __stdcall RelocateCameraMotion(CameraAnim * anim) {',
         '#if 0   // see WideLoadMotion\nvoid __stdcall RelocateCameraMotion(CameraAnim * anim) {'),
        ('}\n\n// Address: 0x0006EBB0',
         '}\n#endif\n\n// Address: 0x0006EBB0'),
    ],
    'JSRF/Musashi.hpp': [
        ('CreateSoundSystem(DWORD window, IUnknown', 'CreateSoundSystem(HWND window, IUnknown'),
    ],
    'MUSASHI/CBufferEntryList.hpp': [
        ('SetWorld1Matrix(DWORD matrix);', 'SetWorld1Matrix(D3DMATRIX * matrix);'),
        ('SetMemory(DWORD vertexData, DWORD indexData);', 'SetMemory(void * vertexData, void * indexData);'),
        ('DWORD vertexMemory;  ', 'void * vertexMemory;'),
        ('DWORD indexMemory;  ', 'void * indexMemory;'),
    ],
    'MUSASHI/CMGameGL.hpp': [
        ('DWORD vertexMemory;', 'void * vertexMemory;'),
        ('DWORD indexMemory;', 'void * indexMemory;'),
        ('virtual DWORD   __stdcall GetProperty(UINT type, void * outOrIndex);', 'virtual size_t  __stdcall GetProperty(UINT type, size_t outOrIndex);'),
        ('LoadTexture(UINT slot, TextureDesc * desc);', 'LoadTexture(size_t slot, TextureDesc * desc);'),
        ('CreateVertexShader(DWORD declaration, DWORD * function,', 'CreateVertexShader(size_t declaration, DWORD * function,'),
        ('setTextureOps(UINT stage, DWORD setting);', 'setTextureOps(UINT stage, size_t setting);'),
        ('SetMaterialPart(int index, UINT what, UINT data);', 'SetMaterialPart(int index, UINT what, size_t data);'),
        ('DWORD                          window;', 'HWND__ *                       window;'),
    ],
    'MUSASHI/CShadowList.cpp': [
        ('(((DWORD)g_lightVectorStorage + 15) & ~15)', '(((size_t)g_lightVectorStorage + 15) & ~(size_t)15)'),
    ],
    'MUSASHI/dinput.h': [
        ('DirectInput8Create(DWORD hinst,',
         'DirectInput8Create(void * hinst,'),
        ('''	virtual HRESULT __stdcall RunControlPanel(DWORD hwndOwner, DWORD dwFlags) = 0;
	virtual HRESULT __stdcall Initialize(DWORD hinst, DWORD dwVersion, REFGUID rguid) = 0;''',
         '''	virtual HRESULT __stdcall RunControlPanel(HWND hwndOwner, DWORD dwFlags) = 0;
	virtual HRESULT __stdcall Initialize(void * hinst, DWORD dwVersion, REFGUID rguid) = 0;'''),
        ('\tvirtual HRESULT __stdcall RunControlPanel(DWORD hwndOwner, DWORD dwFlags) = 0;\n\tvirtual HRESULT __stdcall Initialize(DWORD hinst, DWORD dwVersion) = 0;\n',
         '\tvirtual HRESULT __stdcall RunControlPanel(HWND hwndOwner, DWORD dwFlags) = 0;\n\tvirtual HRESULT __stdcall Initialize(void * hinst, DWORD dwVersion) = 0;\n'),
        ('SetCooperativeLevel(DWORD hwnd,',
         'SetCooperativeLevel(HWND hwnd,'),
    ],
    'MUSASHI/CInputDevice.hpp': [
        ('Initialize(DWORD manager, DWORD window,', 'Initialize(void * manager, HWND window,'),
        ('DWORD                 manager;', 'void *                manager;'),
        ('ApplyCooperativeLevel(DWORD hwnd, DWORD flags)',
         'ApplyCooperativeLevel(HWND hwnd, DWORD flags)'),
        ('DWORD                 window;      // 0x10',
         'HWND__ *              window;      // 0x10'),
    ],
    'MUSASHI/CInputDevice.cpp': [
        ('CInputDevice::Initialize(DWORD manager, DWORD window,', 'CInputDevice::Initialize(void * manager, HWND window,'),
        ('DWORD mapping = (DWORD)data.held;', 'BYTE * mapping = (BYTE *)data.held;'),
        ('''					mapped = *(DWORD *)(entry + mapping);
					value = values[offset];''', '''					mapped = *(DWORD *)(mapping + entry);
					value = values[offset];'''),
        ('''					mapped = *(DWORD *)(entry + mapping);
					value = *(DWORD *)(values + offset);''', '''					mapped = *(DWORD *)(mapping + entry);
					value = *(DWORD *)(values + offset);'''),
        ('CInputDevice::ApplyCooperativeLevel(DWORD hwnd, DWORD flags)',
         'CInputDevice::ApplyCooperativeLevel(HWND hwnd, DWORD flags)'),
    ],
    'MUSASHI/InputInterfaces.hpp': [
        ('Initialize(DWORD manager, DWORD window, IDirectInputDevice8 * device) = 0;', 'Initialize(void * manager, HWND window, IDirectInputDevice8 * device) = 0;'),
        ('CreateController(void * entry, DWORD * out) = 0;', 'CreateController(void * entry, CController * * out) = 0;'),
        ('FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out) = 0;', 'FindDevice(size_t key, UINT kindAndIndex, IInputDevice * * out) = 0;'),
        ('Initialize(DWORD instance, DWORD window, DWORD unused) = 0;',
         'Initialize(void * instance, HWND window, DWORD unused) = 0;'),
        ('ApplyCooperativeLevel(DWORD hwnd, DWORD flags) = 0;',
         'ApplyCooperativeLevel(HWND hwnd, DWORD flags) = 0;'),
        ('CreateInputManager(DWORD instance, DWORD window, DWORD unused, IInputManager * * out',
         'CreateInputManager(void * instance, HWND window, DWORD unused, IInputManager * * out'),
    ],
    'MUSASHI/CMGameInput8.hpp': [
        ('CreateController(void * entry, DWORD * out);', 'CreateController(void * entry, CController * * out);'),
        ('FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out);', 'FindDevice(size_t key, UINT kindAndIndex, IInputDevice * * out);'),
        ('Initialize(DWORD instance, DWORD window, DWORD unused);',
         'Initialize(void * instance, HWND window, DWORD unused);'),
        ('DWORD                 window;     // 0x10',
         'HWND__ *              window;     // 0x10'),
        ('DWORD                 instance;   // 0x0C',
         'void *                instance;   // 0x0C'),
    ],
    'MUSASHI/CMGameInput8.cpp': [
        ('object->Initialize((DWORD)con, con->window, lower);', 'object->Initialize(con, con->window, lower);'),
        ('CMGameInput8::CreateController(void * entry, DWORD * out) {', 'CMGameInput8::CreateController(void * entry, CController * * out) {'),
        ('*out = (DWORD)object;', '*out = object;'),
        ('this->CreateController(&setup->entries[i],(DWORD *)&this->controllers[i]);', 'this->CreateController(&setup->entries[i], &this->controllers[i]);'),
        ('CMGameInput8::FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out) {', 'CMGameInput8::FindDevice(size_t key, UINT kindAndIndex, IInputDevice * * out) {'),
        ('''				if (key != NULL) {
					if ((BYTE)(kindAndIndex >> 8) == FIND_DEVICE_BY_NAME) {''', '''				if (key != 0) {
					if ((BYTE)(kindAndIndex >> 8) == FIND_DEVICE_BY_NAME) {'''),
        ('CMGameInput8::Initialize(DWORD instance, DWORD window, DWORD unused) {',
         'CMGameInput8::Initialize(void * instance, HWND window, DWORD unused) {'),
    ],
    'MUSASHI/CController.hpp': [
        ('DWORD           manager;', 'IUnknown *      manager;'),
        ('GetDevice(DWORD key, UINT kindAndIndex, CInputDevice * * out);', 'GetDevice(size_t key, UINT kindAndIndex, CInputDevice * * out);'),
    ],
    'MUSASHI/Controller.cpp': [
        ('this->manager = (DWORD)source;', 'this->manager = source;'),
        ('CController::GetDevice(DWORD key, UINT kindAndIndex, CInputDevice * * out) {', 'CController::GetDevice(size_t key, UINT kindAndIndex, CInputDevice * * out) {'),
        ('FindDevice((void *)g->key, g->kindAndIndex,', 'FindDevice((size_t)g->key, g->kindAndIndex,'),
    ],
    'MUSASHI/SoundSystemFactory.hpp': [
        ('CreateSoundSystem(DWORD window, IUnknown', 'CreateSoundSystem(HWND window, IUnknown'),
        ('CreateDirectSound(DWORD window);', 'CreateDirectSound(HWND window);'),
        ('DWORD window;                     // 0x10', 'HWND window;                      // 0x10'),
    ],
    'MUSASHI/ISoundSystem.hpp': [
        ('CreateDirectSound(DWORD window) = 0;', 'CreateDirectSound(HWND window) = 0;'),
    ],
    'MUSASHI/SoundManager.cpp': [
        ('record.module = desc->moduleOrFormat;',
         'record.module = (DWORD)(size_t)desc->moduleOrFormat;'),
        ('record.type = desc->typeOrDir;',
         'record.type = (DWORD)(size_t)desc->typeOrDir;'),
        ('record.name = desc->nameOrData;',
         'record.name = (DWORD)(size_t)desc->nameOrData;'),
        ('setup->size != 0xC)', 'setup->size != sizeof(SoundSetup))'),
    ],
    'MUSASHI/CMGameSound8.cpp': [
        ('CMGameSound8::CreateDirectSound(DWORD window) {', 'CMGameSound8::CreateDirectSound(HWND window) {'),
        ('DWORD level = this->window;', 'HWND level = this->window;'),
    ],
    'JSRF/Mission/CMission.hpp': [
        ('	DWORD * portalsAllocated;', '	struct Portal ** portalsAllocated;'),
        ('	DWORD * planeRegionsAllocated;', '	struct PlaneRegion ** planeRegionsAllocated;'),
        ('	DWORD * boxRegionListsAllocated;', '	struct BoxArea ** boxRegionListsAllocated;'),
        ('	DWORD * exitNameRegionsAllocated;', '	void ** exitNameRegionsAllocated;'),
        ('	DWORD * racePathListsAllocated;', '	struct RacePath ** racePathListsAllocated;'),
        ('	DWORD * cameraRegionsAllocated;', '	struct CameraRegion ** cameraRegionsAllocated;'),
        ('	DWORD * deathWarpsAllocated;', '	struct DeathWarp ** deathWarpsAllocated;'),
        ('	DWORD * teleportersAllocated;', '	struct Teleporter ** teleportersAllocated;'),
        ('	DWORD * challengeRegionListsAllocated;', '	struct ChallengeRegion ** challengeRegionListsAllocated;'),
    ],
    'JSRF/Files/FileSection.hpp': [
        ('\tFileSectionEntry first; // 0x10\n};\n',
         '\tFileSectionEntry first; // 0x10\n};\n// An entry\'s data and the next entry. Offsets are from the start of the section.\n'
         'inline void * SectionData(FileSection * section, FileSectionEntry * entry) { return (BYTE *)section + entry->offset; }\n'
         'inline FileSectionEntry * SectionNext(FileSection * section, FileSectionEntry * entry) { return (FileSectionEntry *)((BYTE *)section + entry->next); }\n'),
    ],
    'JSRF/Files/MotionFile.hpp': [
        ('#include "FileSection.hpp"\n', '#include "FileSection.hpp"\n#include "WideFiles.hpp"\n'),
    ],
    'JSRF/Files/FileManager.hpp': [
        ('typedef BOOL   (FileManager::*FileInitializer)(UINT id);', 'typedef BOOL   (FileManager::*FileInitializer)(size_t id);'),
        ('typedef BOOL   (FileManager::*FileChecker)(UINT id);', 'typedef BOOL   (FileManager::*FileChecker)(size_t id);'),
        ('typedef void * (FileManager::*FileGetter)(UINT id, UINT y, UINT z);', 'typedef void * (FileManager::*FileGetter)(size_t id, UINT y, UINT z);'),
        ('typedef void   (FileManager::*FileFreer)(UINT id);', 'typedef void   (FileManager::*FileFreer)(size_t id);'),
        ('UINT currentFileId; // 0x4C', 'size_t currentFileId; // a path pointer for eFILETYPE_CACHETABLEENTRY'),
        ('BOOL QueueFile(eFILETYPE FileType, UINT dwFileId);', 'BOOL QueueFile(eFILETYPE FileType, size_t dwFileId);'),
        ('BOOL checkCacheTableEntry(char * id);', 'BOOL checkCacheTableEntry(size_t id);'),
        ('void * getCacheTableEntry(char * id, UINT y, UINT z);', 'void * getCacheTableEntry(size_t id, UINT y, UINT z);'),
        ('BOOL initCacheTableEntry(char * path);', 'BOOL initCacheTableEntry(size_t path);'),
        ('void freeStage1(char * path);', 'void freeStage1(size_t id);'),
        ('\tMissionBin *        buf;\n',
         '\tMissionBin *        buf;       // the file, freed by the game\n\tMissionBin *        built;     // from WideLoadMission, returned by getMissionBin\n'),
    ],
    'JSRF/Files/IconAndSprNormLoaders.hpp': [
        ('\tDWORD          entryList;  ', '\tCBufferEntryList * entryList;'),
    ],
    'MUSASHI/MGameGL.hpp': [
        ('SetLightProperty(UINT index, UINT what, DWORD data);', 'SetLightProperty(UINT index, UINT what, size_t data);'),
    ],
    'MUSASHI/GraphicsInitialize.cpp': [
        ('DWORD __stdcall CMGameGL::GetProperty(UINT type, void * outOrIndex) {', 'size_t __stdcall CMGameGL::GetProperty(UINT type, size_t outOrIndex) {'),
        ('\tcase ePROPERTY_DIRECT3D: return (DWORD)g_direct3D;', '\tcase ePROPERTY_DIRECT3D: return (size_t)g_direct3D;'),
        ('D3DDevice_AddRef(); return (DWORD)g_device;', 'D3DDevice_AddRef(); return (size_t)g_device;'),
        ('''		return (DWORD)surface;
	case ePROPERTY_DEPTHBUFFER:''', '''		return (size_t)surface;
	case ePROPERTY_DEPTHBUFFER:'''),
        ('''		return (DWORD)surface;
	case ePROPERTY_TEXTURE:''', '''		return (size_t)surface;
	case ePROPERTY_TEXTURE:'''),
        ('if ((UINT)outOrIndex < g_textureCount) {\n\t\t\tD3DTexture * texture = g_textures[(UINT)outOrIndex];', 'if (outOrIndex < g_textureCount) {\n\t\t\tD3DTexture * texture = g_textures[outOrIndex];'),
        ('return (DWORD)texture;', 'return (size_t)texture;'),
        ('''	case ePROPERTY_LIGHT:
		if (outOrIndex != NULL) *(D3DLIGHT8 *)outOrIndex = g_sceneLighting.light;
		return (DWORD)&g_sceneLighting.light;
	case ePROPERTY_MATERIAL:
		if (outOrIndex != NULL) *(D3DMATERIAL8 *)outOrIndex = *g_material;
		return (DWORD)g_material;
	case ePROPERTY_LIGHTDIRECTION:
		if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction;
		return (DWORD)&g_sceneLighting.direction;
	case ePROPERTY_HALFVECTOR:
		if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector;
		return (DWORD)&g_sceneLighting.halfVector;
	case ePROPERTY_LIGHTCOLOUR: return this->PackColourRGB((D3DVECTOR *)&g_sceneLighting.diffuse);
	case ePROPERTY_AMBIENT:
		vProd((D3DVECTOR *)&doubled, (D3DVECTOR *)&g_sceneLighting.ambient, 2.0f);
		return this->PackColourRGB((D3DVECTOR *)&doubled);
	case ePROPERTY_NEARZ: *(float *)outOrIndex = this->nearZ; break;
	case ePROPERTY_FARZ: *(float *)outOrIndex = this->farZ; break;
	case ePROPERTY_FOCALLENGTH: *(float *)outOrIndex = this->focalLength; break;
	case ePROPERTY_FIELDOFVIEW: return this->fieldOfView;''', '''	case ePROPERTY_LIGHT:
		if (outOrIndex != 0) *(D3DLIGHT8 *)outOrIndex = g_sceneLighting.light;
		return (size_t)&g_sceneLighting.light;
	case ePROPERTY_MATERIAL:
		if (outOrIndex != NULL) *(D3DMATERIAL8 *)outOrIndex = *g_material;
		return (DWORD)g_material;
	case ePROPERTY_LIGHTDIRECTION:
		if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction;
		return (DWORD)&g_sceneLighting.direction;
	case ePROPERTY_HALFVECTOR:
		if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector;
		return (DWORD)&g_sceneLighting.halfVector;
	case ePROPERTY_LIGHTCOLOUR: return this->PackColourRGB((D3DVECTOR *)&g_sceneLighting.diffuse);
	case ePROPERTY_AMBIENT:
		vProd((D3DVECTOR *)&doubled, (D3DVECTOR *)&g_sceneLighting.ambient, 2.0f);
		return this->PackColourRGB((D3DVECTOR *)&doubled);
	case ePROPERTY_NEARZ: *(float *)outOrIndex = this->nearZ; break;
	case ePROPERTY_FARZ: *(float *)outOrIndex = this->farZ; break;
	case ePROPERTY_FOCALLENGTH: *(float *)outOrIndex = this->focalLength; break;
	case ePROPERTY_FIELDOFVIEW: return this->fieldOfView;'''),
        ('\t\treturn (DWORD)g_material;',
         '\t\treturn (size_t)g_material;'),
        ('\t\treturn (DWORD)&g_sceneLighting.direction;',
         '\t\treturn (size_t)&g_sceneLighting.direction;'),
        ('\t\treturn (DWORD)&g_sceneLighting.halfVector;',
         '\t\treturn (size_t)&g_sceneLighting.halfVector;'),
        ('\t\tif (outOrIndex != NULL) *(D3DMATERIAL8 *)outOrIndex = *g_material;',
         '\t\tif (outOrIndex != 0) *(D3DMATERIAL8 *)outOrIndex = *g_material;'),
        ('\t\tif (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction;',
         '\t\tif (outOrIndex != 0) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction;'),
        ('\t\tif (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector;',
         '\t\tif (outOrIndex != 0) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector;'),
    ],
    # globals that hold pointers get their own table (SetGlobalPointer, GetGlobalPointer)
    'JSRF/Event/Action.hpp': [
        ('	unsigned     m_renderTargetKey1;\n\n	CActMan(unsigned *, unsigned);',
         '	unsigned     m_renderTargetKey1;\n	void *        m_GlobalPointers[GLOBAL_CNT];   // SetGlobalPointer. Last, to keep the other offsets.\n\n	CActMan(unsigned *, unsigned);'),
        ('	DWORD GetGlobal(eGLOBAL Index);\n',
         '	DWORD GetGlobal(eGLOBAL Index);\n	void  SetGlobalPointer(eGLOBAL Index, void * p);\n	void * GetGlobalPointer(eGLOBAL Index);\n'),
        ('unsigned     m_musashiWindow;', 'HWND__ *     m_musashiWindow;'),
        ('CActMan(unsigned *, unsigned);', 'CActMan(unsigned *, HWND);'),
    ],
    'JSRF/Stage/CFallingStageObjects.cpp': [
        ('PlayerStart * src = (PlayerStart *)g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + i));',
         'PlayerStart * src = (PlayerStart *)g_lpActMan->GetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + i));'),
        ('D3DVECTOR * target = (D3DVECTOR *)g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + i));',
         'D3DVECTOR * target = (D3DVECTOR *)g_lpActMan->GetGlobalPointer((eGLOBAL)(eGLOBAL_ENDPOS + i));'),
        ('PlayerStart * src = (PlayerStart *)g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + k));',
         'PlayerStart * src = (PlayerStart *)g_lpActMan->GetGlobalPointer((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + k));'),
    ],
    # the state hash only notes whether a pointer global is set
    'JSRF/Player/Pickups.cpp': [
        ('DWORD value = g_lpActMan->GetGlobal((eGLOBAL)g);',
         'DWORD value = g_lpActMan->GetGlobalPointer((eGLOBAL)g) ? 1 : g_lpActMan->GetGlobal((eGLOBAL)g);'),
    ],
    # CRI keeps pointers in integers
    'CRI/adx_baif.c': [
        ('data = (Uint8 *)ofst + (Uint32)p;', 'data = p + ofst;'),
    ],
    # the ring's handle is a pointer. Entries stay 16 bytes.
    'CRI/adx_fs.c': [
        ('void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm0, Sint32 prm1, Sint32 prm2)', 'void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, void *prm0, Sint32 prm1, Sint32 prm2)'),
        ('adxf_SetCmdHstry(5, 0, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(5, 0, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(5, 1, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(5, 1, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(3, 0, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(3, 0, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(3, 1, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(3, 1, adxf, -1, -1);'),
    ],
    # function pointers and their objects, which are the first argument
    'CRI/adx_sjd.c': [
        ('return ADXB_GetBlkSmpl(sjd->adxb);', 'return sjd->adxb->smplblk;   // +0x10, like ADXPD_GetNumBlk'),
        ('typedef struct {\n	Sint8 used;\n	Sint8 stat;\n	Sint8 maxNch;',
         'typedef void (*ADXSJD_TRAPFUNC)(void *obj);\ntypedef void (*ADXSJD_FLTFUNC)(void *obj, Sint32 ch, Sint8 *data, Sint32 len);\n\ntypedef struct {\n	Sint8 used;\n	Sint8 stat;\n	Sint8 maxNch;'),
        ('extern Sint32 ADXB_GetPcmBuf(ADXB_OBJ *adxb);', 'extern Sint8 *ADXB_GetPcmBuf(ADXB_OBJ *adxb);'),
        ('extern void ADXB_EntryGetWrFunc(ADXB_OBJ *adxb, Sint32 (*func)(ADX_SJD *, Sint32 *, Sint32 *, Sint32 *), ADX_SJD *obj);',
         'extern void ADXB_EntryGetWrFunc(ADXB_OBJ *adxb, Sint8 *(*func)(ADX_SJD *, Sint32 *, Sint32 *, Sint32 *), ADX_SJD *obj);'),
        ('Sint32 adxsjd_get_wr(ADX_SJD *sjd, Sint32 *p, Sint32 *n, Sint32 *total)', 'Sint8 *adxsjd_get_wr(ADX_SJD *sjd, Sint32 *p, Sint32 *n, Sint32 *total)'),
    ],
    'CRI/adx_tlk.c': [
        ('wk = (Sint8 *)(((Uint32)work + 63) & 0xffffffc0);', 'wk = (Sint8 *)(((P32_SIZE)work + 63) & ~(P32_SIZE)63);'),
        ('remain = worksize - ((Sint32)wk - (Sint32)work);', 'remain = worksize - (Sint32)(wk - (Sint8 *)work);'),
    ],
    # address of the work directory string
    'JSRF/Sound/MusicAndVoiceLines.hpp': [
        ('extern "C" void ADXXB_SetupDvdFs(UINT * sprmd);', 'extern "C" void ADXXB_SetupDvdFs(char ** sprmd);'),
        ('ADXM_SetupThrd(int tprm);', 'ADXM_SetupThrd(void * tprm);'),
    ],
    'CRI/cri_ext.h': [
    ],
    # read buffers are pointers
    'CRI/cri_cvfs.c': [
    ],
    'CRI/adx_stmc.c': [
        ('extern Sint32 cvFsReqRd(void *fh, Sint32 nsect, Sint8 *buf);', 'extern Sint32 cvFsReqRd(void *fh, Sint32 nsect, void *buf);'),
    ],
    'CRI/lsc.c': [
        ('extern void LSC_CallErrFunc(const char *msg, ...);', 'extern void LSC_CallErrFunc(const char *msg, ...);\nextern void ADXSTM_Close(void *stm);'),
    ],
    'CRI/mw_rna.c': [
        ('extern void mwRnaErrEntryFunc(Sint32 a, Sint32 b);', 'extern void mwRnaErrEntryFunc(void (*func)(void *obj, Char8 *msg), void *obj);'),
        ('	Sint32 i;\n	Sint32 buf;\n	if (n < rna->bufSize - rna->flshPos)', '	Sint32 i;\n	P32_SIZE buf;\n	if (n < rna->bufSize - rna->flshPos)'),
        ('buf = (Sint32)mwg_rna_zero_adpcm;', 'buf = (P32_SIZE)mwg_rna_zero_adpcm;'),
        ('buf = (Sint32)mwg_rna_zero;', 'buf = (P32_SIZE)mwg_rna_zero;'),
        ('buf = (buf + 0x20) & ~0x1f;', 'buf = (buf + 0x20) & ~(P32_SIZE)0x1f;'),
    ],
    'CRI/mw_sdds.c': [
        ('	Sint64 t0, t1;\n	Uint32 status;', '	Sint64 t0, t1;\n	DWORD status;'),
        ('	void *p1, *p2;\n	Uint32 len1, len2;\n	if (IDirectSoundBuffer_Lock(', '	void *p1, *p2;\n	DWORD len1, len2;\n	if (IDirectSoundBuffer_Lock('),
        ('	Uint32 play, write;', '	DWORD play, write;'),
        ('''	void *p1, *p2;
	Uint32 len1, len2;
	LPDIRECTSOUNDBUFFER dsb;''', '''	void *p1, *p2;
	DWORD len1, len2;
	LPDIRECTSOUNDBUFFER dsb;'''),
    ],
    # TalkEventNode must match FileManager's TalkEventNode (EffectAndStageObjFiles.hpp): 0x5C has ten pointers, lineCounts and
    # lineWaits
    'JSRF/Files/TalkEventFiles.cpp': [
        ('RelocateCameraMotion((*link)->anims[i]);',
         '(*link)->anims[i] = WideLoadCamera((const CameraDisc *)(*link)->anims[i]);'),
    ],
    'JSRF/Menu/CUncoveredPauseMenu.hpp': [
        ('struct CameraAnim;\n',
         '#include "../Files/WideDemo.hpp"\nstruct CameraAnim;\n'),
    ],
    'MUSASHI/CDirectInput8Factory.cpp': [
        ('HRESULT __stdcall DirectInput8Create(DWORD instance, DWORD version, REFIID riid, void * * out, IUnknown * outer) {',
         'HRESULT __stdcall DirectInput8Create(void * instance, DWORD version, REFIID riid, void * * out, IUnknown * outer) {'),
    ],
    'MUSASHI/InputManagerFactory.cpp': [
        ('HRESULT __stdcall CreateInputManager(DWORD instance, DWORD window, DWORD unused, IInputManager * * out, IUnknown * outer) {',
         'HRESULT __stdcall CreateInputManager(void * instance, HWND window, DWORD unused, IInputManager * * out, IUnknown * outer) {'),
    ],
    'JSRF/Files/CXboxSaveManager.cpp': [
        ('BOOL CXboxSaveManager::LoadGame(char cDriveLetter, void * lpvFileBuffer, DWORD unused) {',
         'BOOL CXboxSaveManager::LoadGame(char cDriveLetter, void * lpvFileBuffer, size_t unused) {'),
        ('BOOL CXboxSaveManager::SaveGame(char cDriveLetter, void * lpvSaveData, DWORD unused) {',
         'BOOL CXboxSaveManager::SaveGame(char cDriveLetter, void * lpvSaveData, size_t unused) {'),
    ],
    'MUSASHI/CDeviceLights.cpp': [
        ('HRESULT __stdcall CDeviceLights::SetLightProperty(UINT index, UINT what, DWORD data) {',
         'HRESULT __stdcall CDeviceLights::SetLightProperty(UINT index, UINT what, size_t data) {'),
    ],
    'MUSASHI/CTextQuad.cpp': [
        ('\tthis->bitRows = (WORD (*)[8])(((DWORD)this + 0x13) & 0xFFFFFFF0);',
         '\tthis->bitRows = (WORD (*)[8])(((size_t)this + 0x13) & ~(size_t)0xF);'),
    ],
    'MUSASHI/CLineBuffer.cpp': [
        ('\tthis->texCoords = (float *)(((DWORD)this->stateStorage + 15) & ~15);',
         '\tthis->texCoords = (float *)(((size_t)this->stateStorage + 15) & ~(size_t)15);'),
    ],
    'MUSASHI/CBufferEntryList.cpp': [
        ('''void __stdcall CBufferEntryList::SetWorld1Matrix(DWORD matrix) {
	g_drawGraphics->setTransform(D3DTS_WORLD1, (D3DMATRIX *)matrix);''',
         '''void __stdcall CBufferEntryList::SetWorld1Matrix(D3DMATRIX * matrix) {
	g_drawGraphics->setTransform(D3DTS_WORLD1, matrix);'''),
        ('SetMemory(DWORD vertexData, DWORD indexData)',
         'SetMemory(void * vertexData, void * indexData)'),
    ],
    'MUSASHI/SoundSystemFactory.cpp': [
        ('HRESULT __stdcall CreateSoundSystem(DWORD window, IUnknown * * out, IUnknown * outer) {',
         'HRESULT __stdcall CreateSoundSystem(HWND window, IUnknown * * out, IUnknown * outer) {'),
    ],
    'MUSASHI/CVertexBuffer.cpp': [
        ('\t\t\tindexBuffer->Data = desc->indexMemory;',
         '\t\t\tindexBuffer->Data = (size_t)desc->indexMemory;'),
    ],
    'MUSASHI/TextureStages.cpp': [
        ('HRESULT __stdcall CMGameGL::setTextureOps(UINT stage, DWORD setting) {',
         'HRESULT __stdcall CMGameGL::setTextureOps(UINT stage, size_t setting) {'),
    ],
    'MUSASHI/Materials.cpp': [
        ('HRESULT __stdcall CMGameGL::SetMaterialPart(int index, UINT what, UINT data) {',
         'HRESULT __stdcall CMGameGL::SetMaterialPart(int index, UINT what, size_t data) {'),
    ],
    'MUSASHI/CVertexShader.cpp': [
        ('HRESULT __stdcall CMGameGL::CreateVertexShader(DWORD declaration, DWORD * function, DWORD mode, CVertexShader * * out) {',
         'HRESULT __stdcall CMGameGL::CreateVertexShader(size_t declaration, DWORD * function, DWORD mode, CVertexShader * * out) {'),
        ('HRESULT CVertexShader::LoadShader(DWORD declaration, DWORD * function, DWORD mode) {',
         'HRESULT CVertexShader::LoadShader(size_t declaration, DWORD * function, DWORD mode) {'),
        ('''	this->declaration = declaration;
	if (declaration & 0xFFFF0000) {''',
         '''	this->declaration = (void *)declaration;
	if (declaration & ~(size_t)0xFFFF) {'''),
        ('\t\tthis->vertexSize = this->sub.GetVertexSize(declaration);',
         '\t\tthis->vertexSize = this->sub.GetVertexSize((DWORD)declaration);'),
        ('''	if (mode == eLOAD_MEMORY) {
		DWORD handle = this->declaration;''',
         '''	if (mode == eLOAD_MEMORY) {
		DWORD handle = (DWORD)(size_t)this->declaration;'''),
        ('''				ReadFromFile(hFile, mem, size);
				DWORD handle = this->declaration;''',
         '''				ReadFromFile(hFile, mem, size);
				DWORD handle = (DWORD)(size_t)this->declaration;'''),
        ('''		DWORD value = this->declaration;
		if (value & 0xFFFF0000) {''',
         '''		size_t value = (size_t)this->declaration;
		if (value & ~(size_t)0xFFFF) {'''),
        ('\t\t\thr = this->sub.WriteVertexDeclaration(value, declaration, this->streamCount);',
         '\t\t\thr = this->sub.WriteVertexDeclaration((DWORD)value, declaration, this->streamCount);'),
    ],
    'MUSASHI/Textures.cpp': [
        ('HRESULT __stdcall CMGameGL::LoadTexture(UINT slot, TextureDesc * desc) {',
         'HRESULT __stdcall CMGameGL::LoadTexture(size_t slot, TextureDesc * desc) {'),
        ('\t\t\t} else if (slot & 0xFFFF0000) {',
         '\t\t\t} else if (slot & ~(size_t)0xFFFF) {'),
        ('''			if (mem != NULL) {
				BYTE * aligned = (BYTE *)(((DWORD)mem + 31) & ~31);
				ReadFromFile((HANDLE)desc->data, aligned, size);
				SwizzleLevel((BYTE *)rect.pBits, aligned, desc->dimensions >> level, desc->flags, 0);
''',
         '''			if (mem != NULL) {
				BYTE * aligned = (BYTE *)(((size_t)mem + 31) & ~(size_t)31);
				ReadFromFile((HANDLE)desc->data, aligned, size);
				SwizzleLevel((BYTE *)rect.pBits, aligned, desc->dimensions >> level, desc->flags, 0);
'''),
        ('''			if (mem != NULL) {
				BYTE * aligned = (BYTE *)(((DWORD)mem + 31) & ~31);
				ReadFromFile((HANDLE)desc->data, aligned, size);
				SwizzleLevel((BYTE *)box.pBits, aligned, width, desc->flags, depth);
''',
         '''			if (mem != NULL) {
				BYTE * aligned = (BYTE *)(((size_t)mem + 31) & ~(size_t)31);
				ReadFromFile((HANDLE)desc->data, aligned, size);
				SwizzleLevel((BYTE *)box.pBits, aligned, width, desc->flags, depth);
'''),
    ],
    'JSRF/Mission/TalkTriggers.cpp': [
        ('\t\t\t\t\tg_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_PLAYERSTART_BASE), (DWORD)&this->records[i]);',
         '\t\t\t\t\tg_lpActMan->SetGlobalPointer((eGLOBAL)(j + eGLOBAL_PLAYERSTART_BASE), &this->records[i]);'),
    ],
    'MUSASHI/CMGameGLFont.cpp': [
        ('\t\tBYTE * pix = (BYTE *)(((UINT)mem + 31) & ~31);\n',
         '\t\tBYTE * pix = (BYTE *)(((size_t)mem + 31) & ~(size_t)31);\n'),
    ],
}
