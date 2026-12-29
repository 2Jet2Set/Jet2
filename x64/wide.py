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
    'MUSASHI/InputEntryPoints.cpp': [
        ('DirectInput8Create(DWORD instance, DWORD version,',
         'DirectInput8Create(void * instance, DWORD version,'),
        # the struct is 0x20 bytes with a native pointer. With 0x18, SetDataFormat fails and there is no pad input.
        ('const DIDataFormat g_joystickDataFormat = { 0x18,',
         'const DIDataFormat g_joystickDataFormat = { sizeof(DIDataFormat),'),
    ],
    'MUSASHI/Curves.hpp': [
        ('DirectInput8Create(DWORD instance, DWORD version,',
         'DirectInput8Create(void * instance, DWORD version,'),
    ],
    'MUSASHI/CDirectInput8Factory.hpp': [
        ('DirectInput8Create(DWORD instance, DWORD version,',
         'DirectInput8Create(void * instance, DWORD version,'),
    ],
    'MUSASHI/CDirectInput8.hpp': [
        ('Initialize(DWORD instance, DWORD version) = 0;',
         'Initialize(void * instance, DWORD version) = 0;'),
        ('Initialize(DWORD instance, DWORD version);',
         'Initialize(void * instance, DWORD version);'),
        ('DWORD instance;                      // 0x10',
         'void * instance;                    // 0x10'),
    ],
    'MUSASHI/CDirectInput8.cpp': [
        ('CDirectInput8::Initialize(DWORD instance, DWORD version) {',
         'CDirectInput8::Initialize(void * instance, DWORD version) {'),
    ],
    'JSRF/Files/CResourceManager.hpp': [
        ('union OffPtr {\n\tvoid * p;\n\tUINT   o;\n};',
         'struct OffPtr {   // built from the file (WideFiles.hpp)\n\tvoid * p;\n};'),
    ],
    'MUSASHI/CGamepad.cpp': [
        ('this->instance.guidInstance.Data1 = (DWORD)this->manager;',
         '((GamepadId *)&this->instance.guidInstance)->manager = this->manager;'),
        ('CGamepad::Initialize(DWORD hinst, DWORD version,',
         'CGamepad::Initialize(void * hinst, DWORD version,'),
    ],
    'MUSASHI/CGamepad.hpp': [
        ('struct GamepadId {\n\tvoid * manager;\n\tWORD  index;       // the port plus one\n\tWORD  unused;\n\tDWORD pad_0x08[2];\n};',
         '#include <stddef.h>\nstruct GamepadId {   // overlays a GUID: Data1, Data2 (index), Data3, Data4 (manager)\n\tDWORD pad_0x00;\n\tWORD  index;       // the port plus one\n\tWORD  unused;\n\tvoid * manager;    // 0x08\n};\nstatic_assert(offsetof(GamepadId, index) == 4 && offsetof(GamepadId, manager) == 8, "GamepadId: the layout of the GUID it is laid over");'),
        ('Initialize(DWORD hinst, DWORD version,',
         'Initialize(void * hinst, DWORD version,'),
    ],
    'MUSASHI/AsyncFile.cpp': [
        ('hr = (HRESULT)((DWORD)g_failedFileName | 0x80000000);',
         'hr = E_FAIL;   // the name is in g_failedFileName'),
    ],
    'MUSASHI/InputManager.cpp': [
        ('CreateInputManager(DWORD instance, DWORD window, DWORD unused, IInputManager * * out, IUnknown * outer) {',
         'CreateInputManager(void * instance, HWND window, DWORD unused, IInputManager * * out, IUnknown * outer) {'),
    ],
    'MUSASHI/DirectInputWrapper.hpp': [
        ('BYTE pad_0x04[0x24]; int offset;',
         'BYTE pad_0x04[0x28]; int offset;'),
        ('SetCooperativeLevel)(IDirectInputDevice8 * self, DWORD hwnd, DWORD flags);',
         'SetCooperativeLevel)(IDirectInputDevice8 * self, HWND hwnd, DWORD flags);'),
        ('RunControlPanel)(IDirectInputDevice8 * self, DWORD hwnd, DWORD flags);',
         'RunControlPanel)(IDirectInputDevice8 * self, HWND hwnd, DWORD flags);'),
        ('RunControlPanel)(IDirectInput8 * self, DWORD hwnd, DWORD flags);',
         'RunControlPanel)(IDirectInput8 * self, HWND hwnd, DWORD flags);'),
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
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Menu/CEndingPictures.cpp': [
        ('\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_ENDING, 0, 2, index >> 1));',
         '\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_ENDING, 0, 2, index >> 1));'),
    ],
    'JSRF/Hud/SoulNumber.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/SpeedGauge.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/TrickCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CTotalCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_FONT,3,0,0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT,3,0,0));'),
    ],
    'JSRF/Hud/CStaminaGauge.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CLapCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CRacePlace.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CScoreCounter.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CResultCounters.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_FONT,3,0,0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT,3,0,0));'),
    ],
    'JSRF/Hud/CPlayerBadges.cpp': [
        ('\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/ComboScore.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CNumberPair.cpp': [
        ('\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\t\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Hud/CCanCounter.cpp': [
        ('\tthis->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));',
         '\tthis->texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));'),
    ],
    'JSRF/Menu/SaveMenu.cpp': [
        ("SaveGame('U', this->m_lpvSaveData, (DWORD)g_saveFileName)",
         "SaveGame('U', this->m_lpvSaveData, (size_t)g_saveFileName)"),
        ("LoadGame('U', data, (DWORD)g_saveFileName)",
         "LoadGame('U', data, (size_t)g_saveFileName)"),
    ],
    'JSRF/Mission/CModel.cpp': [
        ('BOOL CXboxSaveManager::LoadGame(char cDriveLetter, void * lpvFileBuffer, DWORD unused) {',
         'BOOL CXboxSaveManager::LoadGame(char cDriveLetter, void * lpvFileBuffer, size_t unused) {'),
        ('BOOL CXboxSaveManager::SaveGame(char cDriveLetter, void * lpvSaveData, DWORD unused) {',
         'BOOL CXboxSaveManager::SaveGame(char cDriveLetter, void * lpvSaveData, size_t unused) {'),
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
        ('\tcase 1: return (void *)g_effectFileStates[id].textures[z];',
         '\tcase 1: return (void *)(size_t)g_effectFileStates[id].textures[z];'),
    ],
    'JSRF/Menu/VersusTagDraw.cpp': [
        ('\tif (g_backgroundQuad->BeginBatch() >= 0) {\n\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\tif (g_backgroundQuad->BeginBatch() >= 0) {\n\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
        ('\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
        ('\t\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 4));',
         '\t\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 4));'),
    ],
    'JSRF/Menu/VersusModeSelect.cpp': [
        ('\t\t\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));',
         '\t\t\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 2));'),
        ('\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
        ('\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));',
         '\t\t\ttexIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 2));'),
        ('\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));',
         '\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 2));'),
        ('\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\t\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
    ],
    'JSRF/Menu/CLogoScreen.cpp': [
        ('\tthis->logosTexKey = (int)FileGet(eFILETYPE_LOGO, 0, 0, 0);',
         '\tthis->logosTexKey = (int)(size_t)FileGet(eFILETYPE_LOGO, 0, 0, 0);'),
        ('\tthis->legalTexKey = (int)FileGet(eFILETYPE_LOGO, 1, 0, 0);',
         '\tthis->legalTexKey = (int)(size_t)FileGet(eFILETYPE_LOGO, 1, 0, 0);'),
    ],
    'JSRF/Menu/CharacterGridMenu.cpp': [
        ('\tif (this->quads[0]->BeginBatch() >= 0) {\n\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\tif (this->quads[0]->BeginBatch() >= 0) {\n\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
        ('\t\tint texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));',
         '\t\tint texIndex = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_GARAGE, 1, 1, 3));'),
    ],
    'JSRF/Stage/CSysColiManager.cpp': [
        ('void CSysColiManager::RelocateTree(CollisionTreeNode * node, int offset) {',
         '#if 0   // see WideStage.cpp\nvoid CSysColiManager::RelocateTree(CollisionTreeNode * node, int offset) {'),
        ('}\n\n// Address: 0x000197E0',
         '}\n#endif\n\n// Address: 0x000197E0'),
    ],
    'JSRF/Actor/CPlacedEnemy.hpp': [
        ('struct PlacedEnemyRecords {\n\tBYTE                 pad_0x00[0x0C];\n',
         'struct PlacedEnemyRecords {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
    ],
    'JSRF/Event/PlayerCameraModes.hpp': [
        ('\tint          sections;     // 0x08, arguments of g_routeSectionManager.AddSectionRegion\n',
         '\tstruct SectionSource * sections; // 0x08, arguments of g_routeSectionManager.AddSectionRegion\n'),
    ],
    'JSRF/Stage/CSysTagManager.hpp': [
        ('\tUINT tagData;     // a TagData * for kind 0\n',
         '\tvoid * tagData;   // a TagData * for kind 0\n'),
    ],
    'CRI/lsc_ini.c': [
        ('extern void LSC_CallErrFunc(const char *msg, ...);', 'extern void LSC_CallErrFunc(const char *msg, ...);\nextern void LSC_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj);'),
    ],
    'MUSASHI/CAlertableThread.cpp': [
        ('CAlertableThread::StartThread(void * extra, AlertCallback callback, DWORD param, DWORD flags) {', 'CAlertableThread::StartThread(void * extra, AlertCallback callback, void * param, DWORD flags) {'),
    ],
    'MUSASHI/ThreadEntryPoints.cpp': [
        ('StartAlertableThread(void * extra, AlertCallback callback, DWORD param, DWORD flags, IUnknown * * out, IUnknown * outer) {', 'StartAlertableThread(void * extra, AlertCallback callback, void * param, DWORD flags, IUnknown * * out, IUnknown * outer) {'),
    ],
    'MUSASHI/ThreadFactory.hpp': [
        ('StartAlertableThread(void * extra, AlertCallback callback, DWORD param, DWORD flags, IUnknown * * out, IUnknown * outer);', 'StartAlertableThread(void * extra, AlertCallback callback, void * param, DWORD flags, IUnknown * * out, IUnknown * outer);'),
    ],
    'JSRF/Graffiti/GraffitiMenuPictures.cpp': [
        # one line each, since src/'s copy has CRLF line ends
        ('void CGraffitiMenu::CopyFilePicture(int index) {', '// FileManager::markTexFile, the file whose address getMarkTex returns\nstruct MarkTexView { void * file; };\nvoid CGraffitiMenu::CopyFilePicture(int index) {'),
        ('\tDWORD ** file = (DWORD **)FileGet(eFILETYPE_MARKTEX, 0, 0, 0);', '\tMarkTexView * file = (MarkTexView *)FileGet(eFILETYPE_MARKTEX, 0, 0, 0);'),
        ('(BYTE *)*file + 0x12', '(BYTE *)file->file + 0x12'),
    ],
    'JSRF/Mission/CProgressObject.hpp': [
        ('DWORD                unused_0x08;', 'CModel *            sprite2_MAYBE;'),
    ],
    'JSRF/Menu/CTitleScreen.hpp': [
        ('DWORD                 pad_0x04[5];', 'UINT                  modelCount;\n\tvoid *                binA;\n\tUINT                  binACount;\n\tDWORD *               textures;\n\tUINT                  textureCount;'),
    ],
    'JSRF/Files/CCacheBuilder.cpp': [
        ('(UINT)this->cacheTablePaths[this->pathIndex]', '(size_t)this->cacheTablePaths[this->pathIndex]'),
    ],
    'JSRF/Files/Files.hpp': [
        ('BOOL   FileCheck(enum eFILETYPE fileType, UINT id);', 'BOOL   FileCheck(enum eFILETYPE fileType, size_t id);'),
        ('void   FileFree(enum eFILETYPE fileType, UINT id);', 'void   FileFree(enum eFILETYPE fileType, size_t id);'),
        ('void * FileGet(enum eFILETYPE fileType, UINT id, UINT y, UINT z);', 'void * FileGet(enum eFILETYPE fileType, size_t id, UINT y, UINT z);'),
        ('BOOL   FileQueue(enum eFILETYPE fileType, UINT id);', 'BOOL   FileQueue(enum eFILETYPE fileType, size_t id);'),
    ],
    'JSRF/Actor/CHeli.hpp': [
        ('\tBYTE    pad_0x0C[0x8];',
         '\tMotion * pad_0x0C[2];'),
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Actor/CHayashi.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Actor/CBenz.hpp': [
        ('BYTE          pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE          pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Actor/CTrain.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE                   pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Stage/CTower.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Player/CManikin.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Mission/CNoiseTank.hpp': [
        ('struct NoiseTankRecords {\n\tBYTE                 pad_0x00[0x0C];\n',
         'struct NoiseTankRecords {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
        ('BYTE          pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Actor/CSearchLight.hpp': [
        ('struct PathRecords {\n\tBYTE             pad_0x00[0x0C];\n',
         'struct PathRecords {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
        ('BYTE          pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE          pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Stage/CBarricade.hpp': [
        ('struct PlacementList {\n\tBYTE                    pad_0x00[0x0C];\n',
         'struct PlacementList {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
        ('BYTE          pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE          pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Player/CRailSlider.hpp': [
        ('BYTE           pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Actor/CFireKaijin.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
    ],
    'JSRF/Graffiti/CPlacedRobo.hpp': [
        ('struct PlacedRoboRecords {\n\tBYTE     pad_0x00[0x0C];\n',
         'struct PlacedRoboRecords {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
        ('BYTE           pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE           pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Graffiti/CRobo.hpp': [
        ('BYTE          pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE          pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Graffiti/CSwitch.hpp': [
        ('struct SwitchRecords {\n\tBYTE                 pad_0x00[0x0C];\n',
         'struct SwitchRecords {\n\tUINT kind_; int testIndex_; void * region_;   // start of a MissionRecord (MissionObjectManager.hpp)\n'),
        ('BYTE           pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE           pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Actor/CTank.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE                   pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Actor/CHarrier.hpp': [
        ('BYTE                   pad_0x04[0x14];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('BYTE                   pad_0x1C[4];', 'UINT animationCount;'),
    ],
    'JSRF/Actor/CHomingTrail.hpp': [
        ('\tBYTE   pad_0x00[0x64];',
         '\tvoid * pad_0x00[25];   // the 26th animation'),
        ('BYTE                pad_0x04[0x0C];', 'UINT modelCount; void * partTextures; UINT partTexturesCount;'),
        ('BYTE                pad_0x14[4];', 'UINT textureCount;'),
    ],
    'JSRF/Event/EventPlayerTypes.hpp': [
        ('BYTE     pad_0x24[0x34 - 0x24];', 'UINT    spanCnt_; void * spanIds_; void * spanStart_; void * spanEnd_;'),
        ('BYTE     pad_0x50[0x54 - 0x50];', 'void *  animationUnused_;'),
        ('BYTE     pad_0x5C[0x60 - 0x5C];', 'void *  sceneIds_;'),
        ('DWORD     unused_0x14;', 'void *    unused_0x14;'),
        ('DWORD    unused_0x118;', 'void *   unused_0x118;'),
        ('BYTE    pad_0x20[0x24 - 0x20];', 'UINT    pathCnt_;'),
        ('BYTE    pad_0x3C[0x44 - 0x3C];', 'UINT    idCnt_; void * ids_;'),
        ('BYTE    pad_0x48[0x60 - 0x48];', 'UINT    extraResourceCnt_; void * names_; void * fetched_; void * unusedA_; void * unusedB_; void * headers_;'),
        ('BYTE    pad_0x84[0x88 - 0x84];', 'void *  kindUnusedA_;'),
        ('BYTE    pad_0x90[0x94 - 0x90];', 'void *  kindUnusedB_;'),
        ('BYTE    pad_0xA4[0xBC - 0xA4];', 'UINT    clothCnt_; void * clothModels_; void * clothGrids_; UINT lookModelCnts_[3];'),
        ('BYTE    pad_0xC8[0xD0 - 0xC8];', 'UINT    sceneAnimCnt_; void * sceneAnimNames_;'),
        ('BYTE    pad_0xD4[0xE8 - 0xD4];', 'UINT    textureCnt_; void * textures_; DWORD unused_0xDC_; void * modelData_; void * binData_;'),
        ('BYTE    pad_0x1A8[4];', 'UINT    effectFileCnt_;'),
        ('BYTE  pad_0x04[0x18 - 0x04];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('struct EventEffectFile {\n\tint file;\n\tint unused_0x04;\n',
         'struct EventEffectFile {\n\tvoid * file;          // the head of an EventEffectList\n\tvoid * unused_0x04;   // its tail\n'),
    ],
    'JSRF/Player/CPeopleShared.hpp': [
        ('BYTE        pad_0x04[0x18 - 0x04];', 'UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;'),
        ('DWORD       unused_0x1C;', 'UINT animationCount;'),
    ],
    'JSRF/Files/FileTypeReaders.cpp': [
        ('memset(&this->titleModels, 0, 10 * sizeof(DWORD));',
         'memset(&this->titleModels, 0, (BYTE *)&this->titleLoaded + sizeof(this->titleLoaded) - (BYTE *)&this->titleModels);'),
        ('memset(&this->ending, 0, 7 * sizeof(DWORD));',
         'memset(&this->ending, 0, (BYTE *)&this->ending.read + sizeof(this->ending.read) - (BYTE *)&this->ending);'),
        ('memset(this->progressModels, 0, 5 * sizeof(DWORD));',
         'memset(this->progressModels, 0, (BYTE *)&this->progressRead + sizeof(this->progressRead) - (BYTE *)this->progressModels);'),
        ('memset(this->markFiles, 0, 16 * sizeof(DWORD));',
         'memset(this->markFiles, 0, (BYTE *)&this->markRead + sizeof(this->markRead) - (BYTE *)this->markFiles);'),
        ('memset(&this->markTexFile, 0, 3 * sizeof(DWORD));',
         'memset(&this->markTexFile, 0, (BYTE *)&this->markTexIndex + sizeof(this->markTexIndex) - (BYTE *)&this->markTexFile);'),
        ('memset(&this->tagFile, 0, 3 * sizeof(DWORD));',
         'memset(&this->tagFile, 0, (BYTE *)&this->multiplayer + sizeof(this->multiplayer) - (BYTE *)&this->tagFile);'),
        ('memset(&this->markDefaultFile, 0, 3 * sizeof(DWORD));',
         'memset(&this->markDefaultFile, 0, (BYTE *)&this->markDefaultIndex + sizeof(this->markDefaultIndex) - (BYTE *)&this->markDefaultFile);'),
        ('memset(&this->file27File, 0, 3 * sizeof(DWORD));',
         'memset(&this->file27File, 0, (BYTE *)&this->file27Index + sizeof(this->file27Index) - (BYTE *)&this->file27File);'),
        ('memset(&this->file28File, 0, 3 * sizeof(DWORD));',
         'memset(&this->file28File, 0, (BYTE *)&this->file28Index + sizeof(this->file28Index) - (BYTE *)&this->file28File);'),
        ('#include "../Event/ActSequence.hpp"\n', '#include "../Event/ActSequence.hpp"\n#include "../Menu/CTitleScreen.hpp"\n#include "../Mission/CProgressObject.hpp"\n#include "../Menu/CUncoveredPauseMenu.hpp"\n#include "../Actor/CHeli.hpp"\n#include "../Actor/CHayashi.hpp"\n#include "../Actor/CBenz.hpp"\n#include "../Actor/CTrain.hpp"\n#include "../Actor/CHomingTrail.hpp"\n#include "../Event/EventPlayerTypes.hpp"\n#include "../Stage/CTower.hpp"\n#include "../Player/CManikin.hpp"\n#include "../Mission/CNoiseTank.hpp"\n#include "../Actor/CSearchLight.hpp"\n#include "../Player/CPeopleShared.hpp"\n#include "../Stage/CBarricade.hpp"\n#include "../Player/CRailSlider.hpp"\n#include "../Actor/CFireKaijin.hpp"\n#include "../Graffiti/CPlacedRobo.hpp"\n#include "../Graffiti/CRobo.hpp"\n#include "../Graffiti/CSwitch.hpp"\n#include "../Actor/CTank.hpp"\n#include "../Actor/CHarrier.hpp"\n\n// Structures cast onto FileGet\'s results. Their members must match FileManager\'s (MIRROR_RUN) or PeopleRecord\'s\n// (MIRROR_RECORD) one for one.\n#include <stddef.h>\n#define MIRROR_RUN(View, vm, first, member) static_assert(offsetof(View, vm) == offsetof(FileManager, member) - offsetof(FileManager, first), #View "::" #vm " is not FileManager::" #member)\n#define MIRROR_RECORD(View, vm, rm) static_assert(offsetof(View, vm) == offsetof(PeopleRecord, rm), #View "::" #vm " is not PeopleRecord::" #rm)\n// getTitle kind 0: titleModels to titleMotions\nMIRROR_RUN(TitleFile, sprites, titleModels, titleModels);\nMIRROR_RUN(TitleFile, modelCount, titleModels, titleModelCount);\nMIRROR_RUN(TitleFile, binA, titleModels, titlePartTextures);\nMIRROR_RUN(TitleFile, binACount, titleModels, titlePartTexturesCount);\nMIRROR_RUN(TitleFile, textures, titleModels, titleTextures);\nMIRROR_RUN(TitleFile, textureCount, titleModels, titleTextureCount);\nMIRROR_RUN(TitleFile, animation, titleModels, titleMotions);\n// getProgress: progressModels[3] and progressMotion\nMIRROR_RUN(ProgressFile, sprite0, progressModels, progressModels[0]);\nMIRROR_RUN(ProgressFile, sprite1, progressModels, progressModels[1]);\nMIRROR_RUN(ProgressFile, sprite2_MAYBE, progressModels, progressModels[2]);\nMIRROR_RUN(ProgressFile, frames, progressModels, progressMotion);\n// getTitle kind 1 (playdemo), getEnding kind 1 (ending, from count)\nMIRROR_RUN(DemoFile, count, playdemo.count, playdemo.count);\nMIRROR_RUN(DemoFile, missionCode, playdemo.count, playdemo.chapterAndMission);\nMIRROR_RUN(DemoFile, charIds, playdemo.count, playdemo.charId0);\nMIRROR_RUN(DemoFile, entries, playdemo.count, playdemo.entries);\nMIRROR_RUN(DemoFile, count, ending.count, ending.count);\nMIRROR_RUN(DemoFile, missionCode, ending.count, ending.chapterAndMission);\nMIRROR_RUN(DemoFile, charIds, ending.count, ending.charIds);\nMIRROR_RUN(DemoFile, entries, ending.count, ending.entries);\n// getEnemy and getPeople\nMIRROR_RECORD(HeliFile, models, models);\nMIRROR_RECORD(HeliFile, modelCount, modelCount);\nMIRROR_RECORD(HeliFile, partTextures, partTextures);\nMIRROR_RECORD(HeliFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(HeliFile, textureKeys, textureKeys);\nMIRROR_RECORD(HeliFile, textureCount, textureCount);\nMIRROR_RECORD(HeliFile, animations, animations);\nMIRROR_RECORD(HayashiFile, models, models);\nMIRROR_RECORD(HayashiFile, modelCount, modelCount);\nMIRROR_RECORD(HayashiFile, partTextures, partTextures);\nMIRROR_RECORD(HayashiFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(HayashiFile, textureKeys, textureKeys);\nMIRROR_RECORD(HayashiFile, textureCount, textureCount);\nMIRROR_RECORD(HayashiFile, animations, animations);\nMIRROR_RECORD(CarFile, models, models);\nMIRROR_RECORD(CarFile, modelCount, modelCount);\nMIRROR_RECORD(CarFile, partTextures, partTextures);\nMIRROR_RECORD(CarFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(CarFile, textureKeys, textureKeys);\nMIRROR_RECORD(CarFile, textureCount, textureCount);\nMIRROR_RECORD(CarFile, animations, animations);\nMIRROR_RECORD(CarFile, animationCount, animationCount);\nMIRROR_RECORD(CarFile, collisions, collisions);\nMIRROR_RECORD(TrainFile, models, models);\nMIRROR_RECORD(TrainFile, modelCount, modelCount);\nMIRROR_RECORD(TrainFile, partTextures, partTextures);\nMIRROR_RECORD(TrainFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(TrainFile, textureKeys, textureKeys);\nMIRROR_RECORD(TrainFile, textureCount, textureCount);\nMIRROR_RECORD(TrainFile, animations, animations);\nMIRROR_RECORD(TrainFile, animationCount, animationCount);\nMIRROR_RECORD(TrainFile, collisions, collisions);\nMIRROR_RECORD(EventEnemyFile, objects, models);\nMIRROR_RECORD(EventEnemyFile, modelCount, modelCount);\nMIRROR_RECORD(EventEnemyFile, partTextures, partTextures);\nMIRROR_RECORD(EventEnemyFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(EventEnemyFile, textureKeys, textureKeys);\nMIRROR_RECORD(EventEnemyFile, textureCount, textureCount);\nMIRROR_RECORD(EventEnemyFile, list, animations);\nMIRROR_RECORD(TowerFile, models, models);\nMIRROR_RECORD(TowerFile, modelCount, modelCount);\nMIRROR_RECORD(TowerFile, partTextures, partTextures);\nMIRROR_RECORD(TowerFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(TowerFile, textureKeys, textureKeys);\nMIRROR_RECORD(TowerFile, textureCount, textureCount);\nMIRROR_RECORD(TowerFile, animations, animations);\nMIRROR_RECORD(ManikinFile, models, models);\nMIRROR_RECORD(ManikinFile, modelCount, modelCount);\nMIRROR_RECORD(ManikinFile, partTextures, partTextures);\nMIRROR_RECORD(ManikinFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(ManikinFile, textureKeys, textureKeys);\nMIRROR_RECORD(ManikinFile, textureCount, textureCount);\nMIRROR_RECORD(ManikinFile, animations, animations);\nMIRROR_RECORD(NoiseTankFile, models, models);\nMIRROR_RECORD(NoiseTankFile, modelCount, modelCount);\nMIRROR_RECORD(NoiseTankFile, partTextures, partTextures);\nMIRROR_RECORD(NoiseTankFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(NoiseTankFile, textureKeys, textureKeys);\nMIRROR_RECORD(NoiseTankFile, textureCount, textureCount);\nMIRROR_RECORD(NoiseTankFile, animations, animations);\nMIRROR_RECORD(SearchLightFile, models, models);\nMIRROR_RECORD(SearchLightFile, modelCount, modelCount);\nMIRROR_RECORD(SearchLightFile, partTextures, partTextures);\nMIRROR_RECORD(SearchLightFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(SearchLightFile, textureKeys, textureKeys);\nMIRROR_RECORD(SearchLightFile, textureCount, textureCount);\nMIRROR_RECORD(SearchLightFile, animation, animations);\nMIRROR_RECORD(SearchLightFile, animationCount, animationCount);\nMIRROR_RECORD(SearchLightFile, collision, collisions);\nMIRROR_RECORD(PeopleFileHeader, objects, models);\nMIRROR_RECORD(PeopleFileHeader, modelCount, modelCount);\nMIRROR_RECORD(PeopleFileHeader, partTextures, partTextures);\nMIRROR_RECORD(PeopleFileHeader, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(PeopleFileHeader, textureKeys, textureKeys);\nMIRROR_RECORD(PeopleFileHeader, textureCount, textureCount);\nMIRROR_RECORD(PeopleFileHeader, variantAnimations, animations);\nMIRROR_RECORD(PeopleFileHeader, animationCount, animationCount);\nMIRROR_RECORD(PeopleFileHeader, sharedAnimations, collisions);\nMIRROR_RECORD(BarricadeFile, models, models);\nMIRROR_RECORD(BarricadeFile, modelCount, modelCount);\nMIRROR_RECORD(BarricadeFile, partTextures, partTextures);\nMIRROR_RECORD(BarricadeFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(BarricadeFile, textureKeys, textureKeys);\nMIRROR_RECORD(BarricadeFile, textureCount, textureCount);\nMIRROR_RECORD(BarricadeFile, animations, animations);\nMIRROR_RECORD(BarricadeFile, animationCount, animationCount);\nMIRROR_RECORD(BarricadeFile, collisions, collisions);\nMIRROR_RECORD(RailSliderFile, models, models);\nMIRROR_RECORD(RailSliderFile, modelCount, modelCount);\nMIRROR_RECORD(RailSliderFile, partTextures, partTextures);\nMIRROR_RECORD(RailSliderFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(RailSliderFile, textureKeys, textureKeys);\nMIRROR_RECORD(RailSliderFile, textureCount, textureCount);\nMIRROR_RECORD(RailSliderFile, animation, animations);\nMIRROR_RECORD(RouteFile, models, models);\nMIRROR_RECORD(RouteFile, modelCount, modelCount);\nMIRROR_RECORD(RouteFile, partTextures, partTextures);\nMIRROR_RECORD(RouteFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(RouteFile, textureKeys, textureKeys);\nMIRROR_RECORD(RouteFile, textureCount, textureCount);\nMIRROR_RECORD(RouteFile, animations, animations);\nMIRROR_RECORD(PlacedRoboFile, models, models);\nMIRROR_RECORD(PlacedRoboFile, modelCount, modelCount);\nMIRROR_RECORD(PlacedRoboFile, partTextures, partTextures);\nMIRROR_RECORD(PlacedRoboFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(PlacedRoboFile, textureKeys, textureKeys);\nMIRROR_RECORD(PlacedRoboFile, textureCount, textureCount);\nMIRROR_RECORD(PlacedRoboFile, animation, animations);\nMIRROR_RECORD(PlacedRoboFile, animationCount, animationCount);\nMIRROR_RECORD(PlacedRoboFile, collisions, collisions);\nMIRROR_RECORD(RoboFile, models, models);\nMIRROR_RECORD(RoboFile, modelCount, modelCount);\nMIRROR_RECORD(RoboFile, partTextures, partTextures);\nMIRROR_RECORD(RoboFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(RoboFile, textureKeys, textureKeys);\nMIRROR_RECORD(RoboFile, textureCount, textureCount);\nMIRROR_RECORD(RoboFile, animations, animations);\nMIRROR_RECORD(RoboFile, animationCount, animationCount);\nMIRROR_RECORD(RoboFile, collisions, collisions);\nMIRROR_RECORD(SwitchFile, models, models);\nMIRROR_RECORD(SwitchFile, modelCount, modelCount);\nMIRROR_RECORD(SwitchFile, partTextures, partTextures);\nMIRROR_RECORD(SwitchFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(SwitchFile, textureKeys, textureKeys);\nMIRROR_RECORD(SwitchFile, textureCount, textureCount);\nMIRROR_RECORD(SwitchFile, animation, animations);\nMIRROR_RECORD(SwitchFile, animationCount, animationCount);\nMIRROR_RECORD(SwitchFile, collisions, collisions);\nMIRROR_RECORD(TankFile, models, models);\nMIRROR_RECORD(TankFile, modelCount, modelCount);\nMIRROR_RECORD(TankFile, partTextures, partTextures);\nMIRROR_RECORD(TankFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(TankFile, textureKeys, textureKeys);\nMIRROR_RECORD(TankFile, textureCount, textureCount);\nMIRROR_RECORD(TankFile, animations, animations);\nMIRROR_RECORD(TankFile, animationCount, animationCount);\nMIRROR_RECORD(TankFile, collisions, collisions);\nMIRROR_RECORD(HarrierFile, models, models);\nMIRROR_RECORD(HarrierFile, modelCount, modelCount);\nMIRROR_RECORD(HarrierFile, partTextures, partTextures);\nMIRROR_RECORD(HarrierFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(HarrierFile, textureKeys, textureKeys);\nMIRROR_RECORD(HarrierFile, textureCount, textureCount);\nMIRROR_RECORD(HarrierFile, animations, animations);\nMIRROR_RECORD(HarrierFile, animationCount, animationCount);\nMIRROR_RECORD(HarrierFile, collisions, collisions);\nMIRROR_RECORD(EnemyFile, models, models);\nMIRROR_RECORD(EnemyFile, modelCount, modelCount);\nMIRROR_RECORD(EnemyFile, partTextures, partTextures);\nMIRROR_RECORD(EnemyFile, partTexturesCount, partTexturesCount);\nMIRROR_RECORD(EnemyFile, data, textureKeys);\nMIRROR_RECORD(EnemyFile, textureCount, textureCount);\nMIRROR_RECORD(EnemyFile, animation, animations);\nMIRROR_RECORD(EventPartFile, list, models);\nMIRROR_RECORD(EventPartFile, count, modelCount);\n'),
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
        ('EffectRecord * record = (EffectRecord *)operator new(0x66C);', 'EffectRecord * record = (EffectRecord *)operator new(sizeof(EffectRecord));'),
        ('memset(record, 0, 0x66C);', 'memset(record, 0, sizeof(EffectRecord));'),
        ('this->stageObjPending->partTextures = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->partTextures = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->partTextures));'),
        ('this->stageObjPending->motions = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->motions = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->motions));'),
        ('this->stageObjPending->collisionTrees = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->collisionTrees = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->collisionTrees));'),
        ('this->stageObjPending->recordTables = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->recordTables = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->recordTables));'),
        ('this->stageObjPending->pathsAndChildren = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->pathsAndChildren = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->pathsAndChildren));'),
        ('this->stageObjPending->boxParts = (void * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->boxParts = (void * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->boxParts));'),
        ('this->stageObjPending->models = (CModel * __ptr32 *)operator new(section->count << 2);',
         'this->stageObjPending->models = (CModel * __ptr32 *)operator new(section->count * sizeof(*this->stageObjPending->models));'),
        ('\tcase 2:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->stageObjFileBuf);\n'
         '\t\t\tthis->stageObjEntry = (FileSectionEntry *)((BYTE *)this->stageObjFileBuf + 0x10);\n'
         '\t\t\tthis->stageObjState = 4;',
         '\tcase 2:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->stageObjEntry = (FileSectionEntry *)((BYTE *)this->stageObjFileBuf + 0x10);\n'
          '\t\t\tthis->stageObjState = 4;'),
        ('\tcase 5:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 5:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->partTextures[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->partTextures[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->partTexturesCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->partTexturesCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 8:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 8:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->motions[i] = (void *)entry->offset;\n'
         '\t\t\t\t\tRelocateMotion(this->stageObjPending->motions[i]);',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->motions[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t\tRelocateMotion(this->stageObjPending->motions[i]);'),
        ('\t\t\t\tthis->stageObjPending->motionCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->motionCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0xB:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 0xB:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->collisionTrees[i] = (void *)entry->offset;\n'
         '\t\t\t\t\tg_collisionManager.RelocateTree((CollisionTreeNode *)this->stageObjPending->collisionTrees[i], (int)this->stageObjPending->collisionTrees[i]);',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->collisionTrees[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t\tg_collisionManager.RelocateTree((CollisionTreeNode *)this->stageObjPending->collisionTrees[i], (int)this->stageObjPending->collisionTrees[i]);'),
        ('\t\t\t\tthis->stageObjPending->collisionTreeCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->collisionTreeCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0xE:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 0xE:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->recordTables[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->recordTables[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->recordTableCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->recordTableCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x11:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tthis->stageObjCurrentSection = this->stageObjSection;',
         '\tcase 0x11:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjCurrentSection = this->stageObjSection;'),
        ('\t\t\t\t\tcase 2:\n'
         '\t\t\t\t\t\tif (i <= 4) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);\n'
         '\t\t\t\t\t\tbreak;\n'
         '\t\t\t\t\tcase 3:\n'
         '\t\t\t\t\t\tif (i >= 7 && i <= 0x12) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);\n'
         '\t\t\t\t\t}\n'
         '\t\t\t\t\tthis->stageObjPending->pathsAndChildren[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\t\tcase 2:\n'
          '\t\t\t\t\t\tif (i <= 4) g_collisionManager.AddIfNonZero((int *)SectionData(this->stageObjSection, entry), (int)(size_t)SectionData(this->stageObjSection, entry));\n'
          '\t\t\t\t\t\tbreak;\n'
          '\t\t\t\t\tcase 3:\n'
          '\t\t\t\t\t\tif (i >= 7 && i <= 0x12) g_collisionManager.AddIfNonZero((int *)SectionData(this->stageObjSection, entry), (int)(size_t)SectionData(this->stageObjSection, entry));\n'
          '\t\t\t\t\t}\n'
          '\t\t\t\t\tthis->stageObjPending->pathsAndChildren[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->pathsAndChildrenCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->pathsAndChildrenCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x14:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 0x14:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->boxParts[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->boxParts[i] = (void *)SectionData(this->stageObjSection, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->boxPartCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->boxPartCount++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x17:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->stageObjFileBuf);\n'
         '\t\t\tthis->stageObjEntry = (FileSectionEntry *)((BYTE *)this->stageObjFileBuf + 0x10);\n'
         '\t\t\tthis->stageObjState = 0x19;',
         '\tcase 0x17:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->stageObjEntry = (FileSectionEntry *)((BYTE *)this->stageObjFileBuf + 0x10);\n'
          '\t\t\tthis->stageObjState = 0x19;'),
        ('\tcase 0x1A:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 0x1A:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(this->stageObjSection, entry));\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->textures1Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->textures1Count++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x1D:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tentry = &this->stageObjSection->first;',
         '\tcase 0x1D:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tentry = &this->stageObjSection->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tthis->stageObjPending->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tthis->stageObjPending->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(this->stageObjSection, entry));\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\tthis->stageObjPending->textures2Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\tthis->stageObjPending->textures2Count++;\n'
          '\t\t\t\tentry = SectionNext(this->stageObjSection, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x20:\n'
         '\t\tthis->stageObjSection = (FileSection *)this->stageObjEntry->offset;\n'
         '\t\tthis->stageObjEntry = (FileSectionEntry *)this->stageObjEntry->next;\n'
         '\t\tRelocateSection(this->stageObjSection);\n'
         '\t\tsection = this->stageObjSection;',
         '\tcase 0x20:\n'
          '\t\tthis->stageObjSection = (FileSection *)SectionData((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tthis->stageObjEntry = SectionNext((FileSection *)this->stageObjFileBuf, this->stageObjEntry);\n'
          '\t\tsection = this->stageObjSection;'),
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
         '\t\t\t\tvoid * nodes = (void *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((void *)entry->offset, nodes);\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tvoid * nodes = (void *)((BYTE *)SectionData(this->stageObjSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((void *)SectionData(this->stageObjSection, entry), nodes);\n'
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
        ('\t\t\t\t\tswitch (this->stageObjPending->fileNumber) {\n'
         '\t\t\t\t\tcase 2:\n'
         '\t\t\t\t\t\tif (i <= 4) g_collisionManager.AddIfNonZero((int *)SectionData(this->stageObjSection, entry), (int)(size_t)SectionData(this->stageObjSection, entry));\n'
         '\t\t\t\t\t\tbreak;\n'
         '\t\t\t\t\tcase 3:\n'
         '\t\t\t\t\t\tif (i >= 7 && i <= 0x12) g_collisionManager.AddIfNonZero((int *)SectionData(this->stageObjSection, entry), (int)(size_t)SectionData(this->stageObjSection, entry));\n'
         '\t\t\t\t\t}\n'
         '\t\t\t\t\tthis->stageObjPending->pathsAndChildren[i] = (void *)SectionData(this->stageObjSection, entry);',
         '\t\t\t\t\tthis->stageObjPending->pathsAndChildren[i] = (void *)SectionData(this->stageObjSection, entry);\n'
         '\t\t\t\t\tif (GrindPathEntryIsBuilt(this->stageObjPending->fileNumber, i)) this->stageObjPending->pathsAndChildren[i] = (void *)LoadGrindPathRecord(this->stageObjPending->pathsAndChildren[i], entry->size);'),
        ('if (this->stageObjPending->pathsAndChildren != NULL) { operator delete(this->stageObjPending->pathsAndChildren);',
         'FreeGrindPathRecords(this->stageObjPending->pathsAndChildren, this->stageObjPending->pathsAndChildrenCount, this->stageObjPending->fileNumber); if (this->stageObjPending->pathsAndChildren != NULL) { operator delete(this->stageObjPending->pathsAndChildren);'),
        ('if (this->stageObjPending->collisionTrees != NULL) { operator delete(this->stageObjPending->collisionTrees);',
         'FreeLoadedRecords(this->stageObjPending->collisionTrees, this->stageObjPending->collisionTreeCount); if (this->stageObjPending->collisionTrees != NULL) { operator delete(this->stageObjPending->collisionTrees);'),
        ('if (file->pathsAndChildren != NULL) { operator delete(file->pathsAndChildren);',
         'FreeGrindPathRecords(file->pathsAndChildren, file->pathsAndChildrenCount, file->fileNumber); if (file->pathsAndChildren != NULL) { operator delete(file->pathsAndChildren);'),
        ('if (file->collisionTrees != NULL) { operator delete(file->collisionTrees);',
         'FreeLoadedRecords(file->collisionTrees, file->collisionTreeCount); if (file->collisionTrees != NULL) { operator delete(file->collisionTrees);'),
        ('RelocateMotion((BYTE *)entry);\n\t\tfor (EffectRecord * p = records; p != NULL; p = p->next) if (p->modelIndex == i) p->sprites = (BYTE *)entry;',
         'BYTE * sprites = (BYTE *)WideLoadMotion((const MotionDisc *)entry);\n\t\tfor (EffectRecord * p = records; p != NULL; p = p->next) if (p->modelIndex == i) p->sprites = sprites;'),
        ('this->stageObjPending->motions[i] = (void *)SectionData(this->stageObjSection, entry);\n\t\t\t\t\tRelocateMotion(this->stageObjPending->motions[i]);',
         'this->stageObjPending->motions[i] = (void *)WideLoadMotion((const MotionDisc *)SectionData(this->stageObjSection, entry));'),
        ('\t\t\t\tRelocateModel((void *)SectionData(this->stageObjSection, entry), nodes);\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built((void *)SectionData(this->stageObjSection, entry), nodes);\n'
         '\t\t\t\tnodes = (void *)built.nodes;\n'
         '\t\t\t\tthis->stageObjPending->models[i] = new CModel;'),
        ('\t\tcase 0: return (void *)file->textures1[z];',
         '\t\tcase 0: return (void *)(size_t)file->textures1[z];'),
        ('\t\tcase 1: return (void *)file->textures2[z];',
         '\t\tcase 1: return (void *)(size_t)file->textures2[z];'),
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
        ('reader.cur->tracks = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->tracks = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->tracks));'),
        ('reader.cur->partTextures1 = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->partTextures1 = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->partTextures1));'),
        ('reader.cur->partTextures2 = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->partTextures2 = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->partTextures2));'),
        ('reader.cur->colliders = (CollisionTreeNode * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->colliders = (CollisionTreeNode * __ptr32 *)operator new(section->count * sizeof(*reader.cur->colliders));'),
        ('reader.cur->tags = (TagData * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->tags = (TagData * __ptr32 *)operator new(section->count * sizeof(*reader.cur->tags));'),
        ('reader.cur->recordTables = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->recordTables = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->recordTables));'),
        ('reader.cur->boxParts = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->boxParts = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->boxParts));'),
        ('reader.cur->models1 = (CModel * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->models1 = (CModel * __ptr32 *)operator new(section->count * sizeof(*reader.cur->models1));'),
        ('reader.cur->models2 = (CModel * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->models2 = (CModel * __ptr32 *)operator new(section->count * sizeof(*reader.cur->models2));'),
        ('\tbinHeld:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)reader.file);\n'
         '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
         '\t\t\treader.state = 4;',
         '\tbinHeld:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
          '\t\t\treader.state = 4;'),
        ('\tcase 5:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 5:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->tracks[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->tracks[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->trackCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->trackCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 8:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 8:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->partTextures1[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->partTextures1[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->partTextures1Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->partTextures1Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0xB:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 0xB:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->partTextures2[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->partTextures2[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->partTextures2Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->partTextures2Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x11:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x11:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->colliders[i] = (CollisionTreeNode *)entry->offset;\n'
         '\t\t\t\t\tg_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->colliders[i] = (CollisionTreeNode *)SectionData(reader.section, entry);\n'
          '\t\t\t\t\tg_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);'),
        ('\t\t\t\treader.cur->colliderCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->colliderCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x14:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 0x14:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->tags[i] = (TagData *)entry->offset;\n'
         '\t\t\t\t\tRelocateTagRecord(reader.cur->tags[i]);',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->tags[i] = (TagData *)SectionData(reader.section, entry);\n'
          '\t\t\t\t\tRelocateTagRecord(reader.cur->tags[i]);'),
        ('\t\t\t\treader.cur->tagCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->tagCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x17:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 0x17:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->recordTables[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->recordTables[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->recordTableCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->recordTableCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x1A:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 0x1A:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->boxParts[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->boxParts[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->boxPartCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->boxPartCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tdatHeld:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)reader.file);\n'
         '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
         '\t\t\treader.state = 0x1F;',
         '\tdatHeld:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
          '\t\t\treader.state = 0x1F;'),
        ('\tcase 0x20:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x20:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->textures1Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->textures1Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x23:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x23:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->textures2Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->textures2Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x26:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x26:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tdata = (BYTE *)entry->offset + 0x10;\n'
         '\t\t\t\t\tRelocateModel((void *)entry->offset, data);\n'
         '\t\t\t\t\treader.cur->models1[i] = new CModel;',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tdata = (BYTE *)SectionData(reader.section, entry) + 0x10;\n'
          '\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
          '\t\t\t\t\treader.cur->models1[i] = new CModel;'),
        ('\t\t\t\treader.cur->models1Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->models1Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x29:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x29:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tdata = (BYTE *)entry->offset + 0x10;\n'
         '\t\t\t\t\tRelocateModel((void *)entry->offset, data);\n'
         '\t\t\t\t\treader.cur->models2[i] = new CModel;',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tdata = (BYTE *)SectionData(reader.section, entry) + 0x10;\n'
          '\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
          '\t\t\t\t\treader.cur->models2[i] = new CModel;'),
        ('\t\t\t\treader.cur->models2Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->models2Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('BOOL FileManager::checkCacheTableEntry(char * id) {', 'BOOL FileManager::checkCacheTableEntry(size_t id) {'),
        ('void * FileManager::getCacheTableEntry(char * id, UINT y, UINT z) {', 'void * FileManager::getCacheTableEntry(size_t id, UINT y, UINT z) {'),
        ('BOOL FileManager::initCacheTableEntry(char * path) {', 'BOOL FileManager::initCacheTableEntry(size_t path) {'),
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('g_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);',
         'reader.cur->colliders[i] = (CollisionTreeNode *)LoadCollisionTree(reader.cur->colliders[i], entry->size);'),
        ('RelocateTagRecord(reader.cur->tags[i]);',
         'reader.cur->tags[i] = LoadTagRecord(reader.cur->tags[i], entry->size);'),
        ('operator delete(reader.cur->tags);',
         'FreeLoadedRecords(reader.cur->tags, reader.cur->tagCount);\n\t\t\toperator delete(reader.cur->tags);'),
        ('operator delete(reader.cur->colliders);',
         'FreeLoadedRecords(reader.cur->colliders, reader.cur->colliderCount);\n\t\t\toperator delete(reader.cur->colliders);'),
        ('operator delete(obj->tags);',
         'FreeLoadedRecords(obj->tags, obj->tagCount);\n\t\t\toperator delete(obj->tags);'),
        ('operator delete(obj->colliders);',
         'FreeLoadedRecords(obj->colliders, obj->colliderCount);\n\t\t\toperator delete(obj->colliders);'),
        ('\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\treader.cur->models1[i] = new CModel;',
         '\t\t\t\t\tModelNodes built((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\treader.cur->models1[i] = new CModel;'),
        ('\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\treader.cur->models2[i] = new CModel;',
         '\t\t\t\t\tModelNodes built((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\treader.cur->models2[i] = new CModel;'),
        ('\tEndingFile * demo = (EndingFile *)file;',
         '\tDemoFileDisc * demo = (DemoFileDisc *)file;'),
        ('\tthis->ending.entries = demo->entries;\n\tfor (UINT i = 0; i < this->ending.count; i++) {\n\t\tfor (UINT k = 0; k < 4; k++) {\n\t\t\tif (this->ending.entries[i].players[k] != NULL) {\n\t\t\t\tthis->ending.entries[i].players[k] = (EndingPlayer *)((BYTE *)this->ending.entries[i].players[k] + (UINT)demo);\n\t\t\t\tthis->ending.entries[i].players[k]->inputRecord = &this->ending.entries[i].players[k]->firstInput;\n\t\t\t}\n\t\t}\n\t\tif (this->ending.entries[i].cameras != NULL) {\n\t\t\tthis->ending.entries[i].cameras = (EndingCamera *)((BYTE *)this->ending.entries[i].cameras + (UINT)demo);\n\t\t\tfor (UINT t = 0; t < this->ending.entries[i].cameraCount; t++) {\n\t\t\t\tif (this->ending.entries[i].cameras[t].keys != NULL) {\n\t\t\t\t\tthis->ending.entries[i].cameras[t].keys = (BYTE *)this->ending.entries[i].cameras[t].keys + (UINT)demo;\n\t\t\t\t\tRelocateCameraMotion(this->ending.entries[i].cameras[t].keys);\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n\n',
         '\tthis->ending.entries = WideLoadDemo(demo);\n}\n\n'),
        ('\t\treturn (void *)obj->textures1[z];',
         '\t\treturn (void *)(size_t)obj->textures1[z];'),
        ('\t\t\treturn (void *)this->ending.textures[z];',
         '\t\t\treturn (void *)(size_t)this->ending.textures[z];'),
    ],
    'JSRF/Files/FontGarageFiles.cpp': [
        ('reader.cur->partTextures = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->partTextures = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->partTextures));'),
        ('reader.cur->animations = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->animations = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->animations));'),
        ('reader.cur->tables = (void * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->tables = (void * __ptr32 *)operator new(section->count * sizeof(*reader.cur->tables));'),
        ('reader.cur->models = (CModel * __ptr32 *)operator new(section->count * 4);',
         'reader.cur->models = (CModel * __ptr32 *)operator new(section->count * sizeof(*reader.cur->models));'),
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
        ('\tcase 2:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)reader.file);\n'
         '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
         '\t\t\treader.state = 4;',
         '\tcase 2:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
          '\t\t\treader.state = 4;'),
        ('\tcase 5:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 5:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->partTextures[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->partTextures[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->partTexturesCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->partTexturesCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 8:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 8:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->animations[i] = (void *)entry->offset;\n'
         '\t\t\t\t\tRelocateMotion(reader.cur->animations[i]);',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->animations[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t\tRelocateMotion(reader.cur->animations[i]);'),
        ('\t\t\t\treader.cur->animationCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->animationCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 11:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 11:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->tables[i] = (void *)entry->offset;\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->tables[i] = (void *)SectionData(reader.section, entry);\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->tableCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->tableCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0xE:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)reader.file);\n'
         '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
         '\t\t\treader.state = 0x10;',
         '\tcase 0xE:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\treader.entry = &((FileSection *)reader.file)->first;\n'
          '\t\t\treader.state = 0x10;'),
        ('\tcase 17:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tentry = &reader.section->first;',
         '\tcase 17:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tentry = &reader.section->first;'),
        ('\t\t\tdo {\n'
         '\t\t\t\treader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\treader.cur->textures1Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\tdo {\n'
          '\t\t\t\treader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));\n'
          '\t\t\t\treader.cur->textures1Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 20:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 20:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\treader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t\t} else {',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\treader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)SectionData(reader.section, entry));\n'
          '\t\t\t\t} else {'),
        ('\t\t\t\treader.cur->textures2Count++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->textures2Count++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('\tcase 0x17:\n'
         '\t\treader.section = (FileSection *)reader.entry->offset;\n'
         '\t\treader.entry = (FileSectionEntry *)reader.entry->next;\n'
         '\t\tRelocateSection(reader.section);\n'
         '\t\tsection = reader.section;',
         '\tcase 0x17:\n'
          '\t\treader.section = (FileSection *)SectionData((FileSection *)reader.file, reader.entry);\n'
          '\t\treader.entry = SectionNext((FileSection *)reader.file, reader.entry);\n'
          '\t\tsection = reader.section;'),
        ('\t\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\t\tdata = (BYTE *)entry->offset + 0x10;\n'
         '\t\t\t\t\tRelocateModel((void *)entry->offset, data);\n'
         '\t\t\t\t\treader.cur->models[i] = new CModel;',
         '\t\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\t\tdata = (BYTE *)SectionData(reader.section, entry) + 0x10;\n'
          '\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
          '\t\t\t\t\treader.cur->models[i] = new CModel;'),
        ('\t\t\t\treader.cur->modelCount++;\n'
         '\t\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t\t\ti++;',
         '\t\t\t\treader.cur->modelCount++;\n'
          '\t\t\t\tentry = SectionNext(reader.section, entry);\n'
          '\t\t\t\ti++;'),
        ('RelocateMotion(reader.cur->animations[i]);',
         'reader.cur->animations[i] = WideLoadMotion((const MotionDisc *)reader.cur->animations[i]);'),
        ('\t\t\t\t\tRelocateModel((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\treader.cur->models[i] = new CModel;',
         '\t\t\t\t\tModelNodes built((void *)SectionData(reader.section, entry), data);\n'
         '\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\treader.cur->models[i] = new CModel;'),
        ('\t\t\tcase 0: return (void *)obj->textures1[z];',
         '\t\t\tcase 0: return (void *)(size_t)obj->textures1[z];'),
        ('\t\t\tcase 1: return (void *)obj->textures2[z];',
         '\t\t\tcase 1: return (void *)(size_t)obj->textures2[z];'),
    ],
    'JSRF/Files/IconAndSprNormLoaders.cpp': [
        ('this->sprNormPending->partTextures = (void * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->partTextures = (void * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->partTextures));'),
        ('this->sprNormPending->motions = (void * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->motions = (void * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->motions));'),
        ('this->sprNormPending->models = (CModel * __ptr32 *)operator new(section->count << 2);',
         'this->sprNormPending->models = (CModel * __ptr32 *)operator new(section->count * sizeof(*this->sprNormPending->models));'),
        ('BOOL FileManager::readCharIcon() {\n'
         '\tchar path[256];\n'
         '\tFileSection * section;\n'
         '\tFileSectionEntry * entry;\n'
         '\tswitch (this->iconReadState) {\n'
         '\tcase 0:\n'
         '\t\tthis->iconReadState = 1;\n'
         '\tcase 1:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 2;\n'
         '\tcase 2:\n'
         '\t\tfor (UINT j = 0; j < 2; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->textureKeys[j] = 0;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 3;\n'
         '\t\tbreak;\n'
         '\tcase 3:\n'
         '\t\tthis->iconReadState = 4;\n'
         '\tcase 4:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 5;\n'
         '\tcase 5:\n'
         '\t\tfor (UINT j = 0; j < 3; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->pendingIcon->partTextures[j] = operator new(entry->size * 4);\n'
         '\t\t\t\tmemcpy(this->pendingIcon->partTextures[j], (void *)entry->offset, entry->size);\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->partTextures[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 6;\n'
         '\t\tbreak;\n'
         '\tcase 6:\n'
         '\t\tthis->iconReadState = 7;\n'
         '\tcase 7:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 8;\n'
         '\tcase 8:\n'
         '\t\tfor (UINT j = 0; j < 3; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tvoid * node = (void *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((void *)entry->offset, node);\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);',
         'BOOL FileManager::readCharIcon() {\n'
          '\tchar path[256];\n'
          '\tFileSection * section;\n'
          '\tFileSectionEntry * entry;\n'
          '\tswitch (this->iconReadState) {\n'
          '\tcase 0:\n'
          '\t\tthis->iconReadState = 1;\n'
          '\tcase 1:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 2;\n'
          '\tcase 2:\n'
          '\t\tfor (UINT j = 0; j < 2; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)SectionData(this->iconSection, entry));\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->textureKeys[j] = 0;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 3;\n'
          '\t\tbreak;\n'
          '\tcase 3:\n'
          '\t\tthis->iconReadState = 4;\n'
          '\tcase 4:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 5;\n'
          '\tcase 5:\n'
          '\t\tfor (UINT j = 0; j < 3; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->pendingIcon->partTextures[j] = operator new(entry->size * 4);\n'
          '\t\t\t\tmemcpy(this->pendingIcon->partTextures[j], (void *)SectionData(this->iconSection, entry), entry->size);\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->partTextures[j] = NULL;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 6;\n'
          '\t\tbreak;\n'
          '\tcase 6:\n'
          '\t\tthis->iconReadState = 7;\n'
          '\tcase 7:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 8;\n'
          '\tcase 8:\n'
          '\t\tfor (UINT j = 0; j < 3; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tvoid * node = (void *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((void *)SectionData(this->iconSection, entry), node);\n'
          '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
          '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
          '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
          '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 9;\n'
          '\t\tbreak;\n'
          '\tcase 9:\n'
          '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
          '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
          '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
          '\t\tthis->pendingIcon = NULL;\n'
          '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);'),
        ('\tcase 0xB:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->iconFileBuf);\n'
         '\t\t\tthis->iconNextSection = &((FileSection *)this->iconFileBuf)->first;\n'
         '\t\t\tthis->iconReadState = 0;',
         '\tcase 0xB:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->iconNextSection = &((FileSection *)this->iconFileBuf)->first;\n'
          '\t\t\tthis->iconReadState = 0;'),
        ('BOOL FileManager::readCurrentCharIcon() {\n'
         '\tchar path[256];\n'
         '\tFileSection * section;\n'
         '\tFileSectionEntry * entry;\n'
         '\tswitch (this->iconReadState) {\n'
         '\tcase 0:\n'
         '\t\tthis->iconReadState = 1;\n'
         '\tcase 1:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 2;\n'
         '\tcase 2:\n'
         '\t\tfor (UINT j = 0; j < 2; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->textureKeys[j] = 0;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 3;\n'
         '\t\tbreak;\n'
         '\tcase 3:\n'
         '\t\tthis->iconReadState = 4;\n'
         '\tcase 4:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 5;\n'
         '\tcase 5:\n'
         '\t\tfor (UINT j = 0; j < 3; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->pendingIcon->partTextures[j] = operator new(entry->size * 4);\n'
         '\t\t\t\tmemcpy(this->pendingIcon->partTextures[j], (void *)entry->offset, entry->size);\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->partTextures[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 6;\n'
         '\t\tbreak;\n'
         '\tcase 6:\n'
         '\t\tthis->iconReadState = 7;\n'
         '\tcase 7:\n'
         '\t\tentry = this->iconNextSection;\n'
         '\t\tthis->iconSection = (FileSection *)entry->offset;\n'
         '\t\tthis->iconNextSection = (FileSectionEntry *)entry->next;\n'
         '\t\tRelocateSection(this->iconSection);\n'
         '\t\tsection = this->iconSection;\n'
         '\t\tentry = &section->first;\n'
         '\t\tthis->iconReadState = 8;\n'
         '\tcase 8:\n'
         '\t\tfor (UINT j = 0; j < 3; j++) {\n'
         '\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tvoid * node = (void *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((void *)entry->offset, node);\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);',
         'BOOL FileManager::readCurrentCharIcon() {\n'
          '\tchar path[256];\n'
          '\tFileSection * section;\n'
          '\tFileSectionEntry * entry;\n'
          '\tswitch (this->iconReadState) {\n'
          '\tcase 0:\n'
          '\t\tthis->iconReadState = 1;\n'
          '\tcase 1:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 2;\n'
          '\tcase 2:\n'
          '\t\tfor (UINT j = 0; j < 2; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)SectionData(this->iconSection, entry));\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->textureKeys[j] = 0;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 3;\n'
          '\t\tbreak;\n'
          '\tcase 3:\n'
          '\t\tthis->iconReadState = 4;\n'
          '\tcase 4:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 5;\n'
          '\tcase 5:\n'
          '\t\tfor (UINT j = 0; j < 3; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->pendingIcon->partTextures[j] = operator new(entry->size * 4);\n'
          '\t\t\t\tmemcpy(this->pendingIcon->partTextures[j], (void *)SectionData(this->iconSection, entry), entry->size);\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->partTextures[j] = NULL;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 6;\n'
          '\t\tbreak;\n'
          '\tcase 6:\n'
          '\t\tthis->iconReadState = 7;\n'
          '\tcase 7:\n'
          '\t\tentry = this->iconNextSection;\n'
          '\t\tthis->iconSection = (FileSection *)SectionData((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tthis->iconNextSection = SectionNext((FileSection *)this->iconFileBuf, entry);\n'
          '\t\tsection = this->iconSection;\n'
          '\t\tentry = &section->first;\n'
          '\t\tthis->iconReadState = 8;\n'
          '\tcase 8:\n'
          '\t\tfor (UINT j = 0; j < 3; j++) {\n'
          '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tvoid * node = (void *)((BYTE *)SectionData(this->iconSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((void *)SectionData(this->iconSection, entry), node);\n'
          '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
          '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
          '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
          '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
          '\t\t\t} else {\n'
          '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
          '\t\t\t}\n'
          '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
          '\t\t}\n'
          '\t\tthis->iconReadState = 9;\n'
          '\t\tbreak;\n'
          '\tcase 9:\n'
          '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
          '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
          '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
          '\t\tthis->pendingIcon = NULL;\n'
          '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);'),
        ('\tcase 0xC:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->iconFileBuf);\n'
         '\t\t\tthis->iconNextSection = &((FileSection *)this->iconFileBuf)->first;\n'
         '\t\t\tthis->iconReadState = 0;',
         '\tcase 0xC:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->iconNextSection = &((FileSection *)this->iconFileBuf)->first;\n'
          '\t\t\tthis->iconReadState = 0;'),
        ('\tcase 2:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->sprNormFileBuf);\n'
         '\t\t\tthis->sprNormNextSection = &((FileSection *)this->sprNormFileBuf)->first;\n'
         '\t\t\tthis->sprNormReadState = 4;',
         '\tcase 2:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->sprNormNextSection = &((FileSection *)this->sprNormFileBuf)->first;\n'
          '\t\t\tthis->sprNormReadState = 4;'),
        ('\tcase 5:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tentry = &this->sprNormSection->first;',
         '\tcase 5:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tentry = &this->sprNormSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->sprNormPending->partTextures[j] = (void *)entry->offset;\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->sprNormPending->partTextures[j] = (void *)SectionData(this->sprNormSection, entry);\n'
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
          '\t\tthis->sprNormSection = (FileSection *)SectionData((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tentry = &this->sprNormSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->sprNormPending->motions[j] = (void *)entry->offset;\n'
         '\t\t\t\tRelocateMotion(this->sprNormPending->motions[j]);',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->sprNormPending->motions[j] = (void *)SectionData(this->sprNormSection, entry);\n'
          '\t\t\t\tRelocateMotion(this->sprNormPending->motions[j]);'),
        ('\t\t\tthis->sprNormPending->motionCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->sprNormPending->motionCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('\tcase 0xB:\n'
         '\t\tif (this->FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->sprNormFileBuf);\n'
         '\t\t\tthis->sprNormNextSection = &((FileSection *)this->sprNormFileBuf)->first;\n'
         '\t\t\tthis->sprNormReadState = 0xD;',
         '\tcase 0xB:\n'
          '\t\tif (this->FinishRead()) {\n'
          '\t\t\tthis->sprNormNextSection = &((FileSection *)this->sprNormFileBuf)->first;\n'
          '\t\t\tthis->sprNormReadState = 0xD;'),
        ('\tcase 0xE:\n'
         '\t\tthis->sprNormSection = (FileSection *)this->sprNormNextSection->offset;\n'
         '\t\tthis->sprNormNextSection = (FileSectionEntry *)this->sprNormNextSection->next;\n'
         '\t\tRelocateSection(this->sprNormSection);\n'
         '\t\tentry = &this->sprNormSection->first;',
         '\tcase 0xE:\n'
          '\t\tthis->sprNormSection = (FileSection *)SectionData((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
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
          '\t\tthis->sprNormSection = (FileSection *)SectionData((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
          '\t\tthis->sprNormNextSection = SectionNext((FileSection *)this->sprNormFileBuf, this->sprNormNextSection);\n'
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
         '\t\t\t\tvoid * nodes = (void *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((void *)entry->offset, nodes);\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tvoid * nodes = (void *)((BYTE *)SectionData(this->sprNormSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((void *)SectionData(this->sprNormSection, entry), nodes);\n'
          '\t\t\t\tthis->sprNormPending->models[i] = new CModel;'),
        ('\t\t\tthis->sprNormPending->modelCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->sprNormPending->modelCount++;\n'
          '\t\t\tentry = SectionNext(this->sprNormSection, entry);\n'
          '\t\t}'),
        ('RelocateMotion(this->sprNormPending->motions[j]);',
         'this->sprNormPending->motions[j] = WideLoadMotion((const MotionDisc *)this->sprNormPending->motions[j]);'),
        ('\t\t\t\tRelocateModel((void *)SectionData(this->iconSection, entry), node);\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);\n'
         '\t\tthis->iconFileBuf = NULL;\n'
         '\t\tthis->iconReadState = 0xC;',
         '\t\t\t\tModelNodes built((void *)SectionData(this->iconSection, entry), node);\n'
         '\t\t\t\tnode = (void *)built.nodes;\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);\n'
         '\t\tthis->iconFileBuf = NULL;\n'
         '\t\tthis->iconReadState = 0xC;'),
        ('\t\t\t\tRelocateModel((void *)SectionData(this->iconSection, entry), node);\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);\n'
         '\t\tthis->iconFileBuf = NULL;\n'
         '\t\tthis->iconReadState = 10;',
         '\t\t\t\tModelNodes built((void *)SectionData(this->iconSection, entry), node);\n'
         '\t\t\t\tnode = (void *)built.nodes;\n'
         '\t\t\t\tthis->pendingIcon->models[j] = new CModel;\n'
         '\t\t\t\tthis->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)node);\n'
         '\t\t\t\tthis->pendingIcon->models[j]->partTextures = (UINT *)this->pendingIcon->partTextures[j];\n'
         '\t\t\t\tthis->pendingIcon->models[j]->flags &= ~1;\n'
         '\t\t\t} else {\n'
         '\t\t\t\tthis->pendingIcon->models[j] = NULL;\n'
         '\t\t\t}\n'
         '\t\t\tentry = SectionNext(this->iconSection, entry);\n'
         '\t\t}\n'
         '\t\tthis->iconReadState = 9;\n'
         '\t\tbreak;\n'
         '\tcase 9:\n'
         '\t\tthis->pendingIcon->ptrToNextOfPrev = this->ptrToNextOfLastIcon;\n'
         '\t\t*this->ptrToNextOfLastIcon = this->pendingIcon;\n'
         '\t\tthis->ptrToNextOfLastIcon = &this->pendingIcon->next;\n'
         '\t\tthis->pendingIcon = NULL;\n'
         '\t\tVirtualFree(this->iconFileBuf, 0, MEM_RELEASE);\n'
         '\t\tthis->iconFileBuf = NULL;\n'
         '\t\tthis->iconReadState = 10;'),
        ('\t\t\t\tRelocateModel((void *)SectionData(this->sprNormSection, entry), nodes);\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built((void *)SectionData(this->sprNormSection, entry), nodes);\n'
         '\t\t\t\tnodes = (void *)built.nodes;\n'
         '\t\t\t\tthis->sprNormPending->models[i] = new CModel;'),
        ('\t\t\treturn (void *)files->textures[z];',
         '\t\t\treturn (void *)(size_t)files->textures[z];'),
    ],
    'JSRF/Files/MapStageLoaders.cpp': [
        ('this->mapPending->partTextures = (void * __ptr32 *)operator new(section->count * 4);',
         'this->mapPending->partTextures = (void * __ptr32 *)operator new(section->count * sizeof(*this->mapPending->partTextures));'),
        ('this->mapPending->motions = (void * __ptr32 *)operator new(section->count * 4);',
         'this->mapPending->motions = (void * __ptr32 *)operator new(section->count * sizeof(*this->mapPending->motions));'),
        ('this->mapPending->tables = (void * __ptr32 *)operator new(section->count * 4);',
         'this->mapPending->tables = (void * __ptr32 *)operator new(section->count * sizeof(*this->mapPending->tables));'),
        ('this->mapPending->models = (CModel * __ptr32 *)operator new(section->count * 4);',
         'this->mapPending->models = (CModel * __ptr32 *)operator new(section->count * sizeof(*this->mapPending->models));'),
        ('\tcase 2:\n'
         '\t\tif (FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->mapFile);\n'
         '\t\t\tthis->mapNextSection = &((FileSection *)this->mapFile)->first;\n'
         '\t\t\tthis->mapState = 4;',
         '\tcase 2:\n'
          '\t\tif (FinishRead()) {\n'
          '\t\t\tthis->mapNextSection = &((FileSection *)this->mapFile)->first;\n'
          '\t\t\tthis->mapState = 4;'),
        ('\tcase 5:\n'
         '\t\tthis->mapSection = (FileSection *)this->mapNextSection->offset;\n'
         '\t\tthis->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;\n'
         '\t\tRelocateSection(this->mapSection);\n'
         '\t\tentry = &this->mapSection->first;',
         '\tcase 5:\n'
          '\t\tthis->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tentry = &this->mapSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->partTextures[i] = (void *)entry->offset;\n'
         '\t\t\t} else {',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->partTextures[i] = (void *)SectionData(this->mapSection, entry);\n'
          '\t\t\t} else {'),
        ('\t\t\tthis->mapPending->partTexturesCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->partTexturesCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('\tcase 8:\n'
         '\t\tthis->mapSection = (FileSection *)this->mapNextSection->offset;\n'
         '\t\tthis->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;\n'
         '\t\tRelocateSection(this->mapSection);\n'
         '\t\tentry = &this->mapSection->first;',
         '\tcase 8:\n'
          '\t\tthis->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tentry = &this->mapSection->first;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tthis->mapPending->motions[i] = (void *)entry->offset;\n'
         '\t\t\t\tRelocateMotion(this->mapPending->motions[i]);',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tthis->mapPending->motions[i] = (void *)SectionData(this->mapSection, entry);\n'
          '\t\t\t\tRelocateMotion(this->mapPending->motions[i]);'),
        ('\t\t\tthis->mapPending->motionCount++;\n'
         '\t\t\tentry = (FileSectionEntry *)entry->next;\n'
         '\t\t}',
         '\t\t\tthis->mapPending->motionCount++;\n'
          '\t\t\tentry = SectionNext(this->mapSection, entry);\n'
          '\t\t}'),
        ('\tcase 0xB:\n'
         '\t\tthis->mapSection = (FileSection *)this->mapNextSection->offset;\n'
         '\t\tthis->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;\n'
         '\t\tRelocateSection(this->mapSection);\n'
         '\t\tentry = &this->mapSection->first;',
         '\tcase 0xB:\n'
          '\t\tthis->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tentry = &this->mapSection->first;'),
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
        ('\tcase 0xE:\n'
         '\t\tif (FinishRead()) {\n'
         '\t\t\tRelocateSection((FileSection *)this->mapFile);\n'
         '\t\t\tthis->mapNextSection = &((FileSection *)this->mapFile)->first;\n'
         '\t\t\tthis->mapState = 0x10;',
         '\tcase 0xE:\n'
          '\t\tif (FinishRead()) {\n'
          '\t\t\tthis->mapNextSection = &((FileSection *)this->mapFile)->first;\n'
          '\t\t\tthis->mapState = 0x10;'),
        ('\tcase 0x11:\n'
         '\t\tthis->mapSection = (FileSection *)this->mapNextSection->offset;\n'
         '\t\tthis->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;\n'
         '\t\tRelocateSection(this->mapSection);\n'
         '\t\tentry = &this->mapSection->first;',
         '\tcase 0x11:\n'
          '\t\tthis->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tentry = &this->mapSection->first;'),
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
        ('\tcase 0x14:\n'
         '\t\tthis->mapSection = (FileSection *)this->mapNextSection->offset;\n'
         '\t\tthis->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;\n'
         '\t\tRelocateSection(this->mapSection);\n'
         '\t\tthis->mapCurrentSection = this->mapSection;',
         '\tcase 0x14:\n'
          '\t\tthis->mapSection = (FileSection *)SectionData((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapNextSection = SectionNext((FileSection *)this->mapFile, this->mapNextSection);\n'
          '\t\tthis->mapCurrentSection = this->mapSection;'),
        ('\t\t\tif (entry->size != 0) {\n'
         '\t\t\t\tvoid * nodes = (void *)(entry->offset + 0x10);\n'
         '\t\t\t\tRelocateModel((void *)entry->offset, nodes);\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;',
         '\t\t\tif (entry->size != 0) {\n'
          '\t\t\t\tvoid * nodes = (void *)((BYTE *)SectionData(this->mapSection, entry) + 0x10);\n'
          '\t\t\t\tRelocateModel((void *)SectionData(this->mapSection, entry), nodes);\n'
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
        ('\t\t\t\tRelocateModel((void *)SectionData(this->mapSection, entry), nodes);\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;',
         '\t\t\t\tModelNodes built((void *)SectionData(this->mapSection, entry), nodes);\n'
         '\t\t\t\tnodes = (void *)built.nodes;\n'
         '\t\t\t\tthis->mapPending->models[i] = new CModel;'),
        ('\t\tcase 0: return (void *)p->textures[z];',
         '\t\tcase 0: return (void *)(size_t)p->textures[z];'),
    ],
    'JSRF/Files/TitleFiles.cpp': [
        ('this->titleMotions = (void * __ptr32 *)operator new(this->titleMotionCount * 4);',
         'this->titleMotions = (void * __ptr32 *)operator new(this->titleMotionCount * sizeof(*this->titleMotions));'),
        ('this->titlePartTextures = (void * __ptr32 *)operator new(this->titlePartTexturesCount * 4);',
         'this->titlePartTextures = (void * __ptr32 *)operator new(this->titlePartTexturesCount * sizeof(*this->titlePartTextures));'),
        ('this->titleModels = (CModel * __ptr32 *)operator new(this->titleModelCount * 4);',
         'this->titleModels = (CModel * __ptr32 *)operator new(this->titleModelCount * sizeof(*this->titleModels));'),
        ('RelocateMotion(this->titleMotions[i]);',
         'this->titleMotions[i] = WideLoadMotion((const MotionDisc *)this->titleMotions[i]);'),
        ('\t\t\t\tRelocateModel((BYTE *)section + entry->offset, data);\n'
         '\t\t\t\tthis->titleModels[i] = new CModel;',
         '\t\t\t\tModelNodes built((BYTE *)section + entry->offset, data);\n'
         '\t\t\t\tdata = (BYTE *)built.nodes;\n'
         '\t\t\t\tthis->titleModels[i] = new CModel;'),
        ('\tthis->playdemo.entries = (EndingEntry *)(demo + 6);\n\tfor (UINT i = 0; i < this->playdemo.count; i++) {\n\t\tfor (UINT k = 0; k < 4; k++) {\n\t\t\tif (this->playdemo.entries[i].players[k] != NULL) {\n\t\t\t\tthis->playdemo.entries[i].players[k] = (EndingPlayer *)((BYTE *)this->playdemo.entries[i].players[k] + (UINT)demo);\n\t\t\t\tthis->playdemo.entries[i].players[k]->inputRecord = &this->playdemo.entries[i].players[k]->firstInput;\n\t\t\t}\n\t\t}\n\t\tif (this->playdemo.entries[i].cameras != NULL) {\n\t\t\tthis->playdemo.entries[i].cameras = (EndingCamera *)((BYTE *)this->playdemo.entries[i].cameras + (UINT)demo);\n\t\t\tfor (UINT t = 0; t < this->playdemo.entries[i].cameraCount; t++) {\n\t\t\t\tif (this->playdemo.entries[i].cameras[t].keys != NULL) {\n\t\t\t\t\tthis->playdemo.entries[i].cameras[t].keys = (BYTE *)this->playdemo.entries[i].cameras[t].keys + (UINT)demo;\n\t\t\t\t\tRelocateCameraMotion(this->playdemo.entries[i].cameras[t].keys);\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n\n',
         '\tthis->playdemo.entries = WideLoadDemo((const DemoFileDisc *)demo);\n}\n\n'),
    ],
    'JSRF/Files/FileManagerEnemies.cpp': [
        ('record->collisions = (void * __ptr32 *)operator new(count * 4);',
         'record->collisions = (void * __ptr32 *)operator new(count * sizeof(*record->collisions));'),
        ('record->partTextures = (UINT * __ptr32 *)operator new(count << 2);',
         'record->partTextures = (UINT * __ptr32 *)operator new(count * sizeof(*record->partTextures));'),
        ('record->animations = (void * __ptr32 *)operator new(count << 2);',
         'record->animations = (void * __ptr32 *)operator new(count * sizeof(*record->animations));'),
        ('record->models = (CModel * __ptr32 *)operator new(count << 2);',
         'record->models = (CModel * __ptr32 *)operator new(count * sizeof(*record->models));'),
        ('(EnemyRecordFrame *)((BYTE *)&reader + id * 0x30 - 0x6F8)', '(EnemyRecordFrame *)((BYTE *)&this->enemyRecords[id] - offsetof(EnemyRecordFrame, record))'),
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('g_collisionManager.RelocateTree((CollisionTreeNode *)record->collisions[i], (int)record->collisions[i]);',
         'record->collisions[i] = (void *)LoadCollisionTree(record->collisions[i], item->size);'),
        ('RelocateMotion(record->animations[k]);',
         'record->animations[k] = WideLoadMotion((const MotionDisc *)record->animations[k]);'),
        ('\t\t\t\t\tRelocateModel(section + item->offset, data);\n'
         '\t\t\t\t\tif ((this->enemyReader.modelFlags[i] & 8) != 0) {',
         '\t\t\t\t\tModelNodes built(section + item->offset, data);\n'
         '\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\tif ((this->enemyReader.modelFlags[i] & 8) != 0) {'),
    ],
    'JSRF/Files/FileManager.cpp': [
        ('this->missionDatReading->recordHeads = (MissionDatRecordHead * __ptr32 *)operator new(this->missionDatReading->count * 4);',
         'this->missionDatReading->recordHeads = (MissionDatRecordHead * __ptr32 *)operator new(this->missionDatReading->count * sizeof(*this->missionDatReading->recordHeads));'),
        ('memset(this->missionDatReading->recordHeads, 0, this->missionDatReading->count * 4);',
         'memset(this->missionDatReading->recordHeads, 0, this->missionDatReading->count * sizeof(*this->missionDatReading->recordHeads));'),
        ('this->missionDatReading->drawRecords = (BatchDrawRecord * __ptr32 *)operator new(this->missionDatReading->count * 4);',
         'this->missionDatReading->drawRecords = (BatchDrawRecord * __ptr32 *)operator new(this->missionDatReading->count * sizeof(*this->missionDatReading->drawRecords));'),
        ('memset(this->missionDatReading->drawRecords, 0, this->missionDatReading->count * 4);',
         'memset(this->missionDatReading->drawRecords, 0, this->missionDatReading->count * sizeof(*this->missionDatReading->drawRecords));'),
        ('*out = data;\n\t\t\t\tRelocateMotion(data);',
         '*out = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(menu->cameraDat1);',
         'menu->cameraDat1 = WideLoadCamera((const CameraDisc *)menu->cameraDat1);'),
        ('RelocateMotion(data);\n\t\t\t\t\t\t\t\t*out = data;',
         '*out = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(data);\n\t\t\t\t\t\t\t\t*out = data;',
         '*out = WideLoadCamera((const CameraDisc *)data);'),
        ('\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\tmenu->listModels[i] = new CModel;',
         '\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tmenu->listModels[i] = new CModel;'),
        ('\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\tmenu->models[i] = new CModel;',
         '\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tmenu->models[i] = new CModel;'),
        ('\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\tmenu->wallModels[i] = new CModel;',
         '\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tmenu->wallModels[i] = new CModel;'),
        ('\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\tmenu->keyboard[i] = new CModel;',
         '\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tmenu->keyboard[i] = new CModel;'),
        ('\t\t\t\tRelocateModel(section, data);\n'
         '\t\t\t\tmenu->font1Models[i] = new CModel;',
         '\t\t\t\tModelNodes built(section, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tmenu->font1Models[i] = new CModel;'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->models[j] = new CModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->models[j] = new CModel;'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->gizaModels[j] = new CGizaModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->gizaModels[j] = new CGizaModel;'),
        ('\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->shadowModels[j] = new CShadowModel;',
         '\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\tthis->miscFilesLoading->shadowModels[j] = new CShadowModel;'),
        ('\t\t\t\t\t\tRelocateModel(mesh, &mesh->first);\n'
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
    ],
    'JSRF/Files/EventFiles.cpp': [
        # two pointers per list
        ('		info->effectFiles = (EventEffectList *)operator new(info->effectFileCnt * 8);\n		memset(info->effectFiles, 0, info->effectFileCnt * 8);',
         '		info->effectFiles = (EventEffectList *)operator new(info->effectFileCnt * sizeof(EventEffectList));\n		memset(info->effectFiles, 0, info->effectFileCnt * sizeof(EventEffectList));'),
        ('eventInfo->pathPoints = (void * __ptr32 *)operator new(eventInfo->pathCnt * 4);',
         'eventInfo->pathPoints = (void * __ptr32 *)operator new(eventInfo->pathCnt * sizeof(*eventInfo->pathPoints));'),
        ('eventInfo->pathValues = (void * __ptr32 *)operator new(eventInfo->pathCnt * 4);',
         'eventInfo->pathValues = (void * __ptr32 *)operator new(eventInfo->pathCnt * sizeof(*eventInfo->pathValues));'),
        ('eventInfo->curves = (void * __ptr32 *)operator new(eventInfo->pathCnt * 4);',
         'eventInfo->curves = (void * __ptr32 *)operator new(eventInfo->pathCnt * sizeof(*eventInfo->curves));'),
        ('memset(eventInfo->curves, 0, eventInfo->pathCnt * 4);',
         'memset(eventInfo->curves, 0, eventInfo->pathCnt * sizeof(*eventInfo->curves));'),
        ('eventInfo->motionNames = (char * __ptr32 *)operator new(eventInfo->motionFileCnt * 4);',
         'eventInfo->motionNames = (char * __ptr32 *)operator new(eventInfo->motionFileCnt * sizeof(*eventInfo->motionNames));'),
        ('eventInfo->motionHeaders = (void * __ptr32 *)operator new(eventInfo->motionFileCnt * 4);',
         'eventInfo->motionHeaders = (void * __ptr32 *)operator new(eventInfo->motionFileCnt * sizeof(*eventInfo->motionHeaders));'),
        ('eventInfo->kindNames = (char * __ptr32 *)operator new(eventInfo->kindCnt * 4);',
         'eventInfo->kindNames = (char * __ptr32 *)operator new(eventInfo->kindCnt * sizeof(*eventInfo->kindNames));'),
        ('eventInfo->sceneAnimationNames = (char * __ptr32 *)operator new(eventInfo->sceneAnimationCnt * 4);',
         'eventInfo->sceneAnimationNames = (char * __ptr32 *)operator new(eventInfo->sceneAnimationCnt * sizeof(*eventInfo->sceneAnimationNames));'),
        ('info->pageFrames[i] = (UINT * __ptr32 *)operator new(info->lineCounts[i] * 4);',
         'info->pageFrames[i] = (UINT * __ptr32 *)operator new(info->lineCounts[i] * sizeof(*info->pageFrames[i]));'),
        ('info->texts = (char * __ptr32 *)operator new(info->lineCounts[lang] * 4);',
         'info->texts = (char * __ptr32 *)operator new(info->lineCounts[lang] * sizeof(*info->texts));'),
        ('info->parts = (CModel * __ptr32 * __ptr32 *)operator new(info->kindCnt * 4);',
         'info->parts = (CModel * __ptr32 * __ptr32 *)operator new(info->kindCnt * sizeof(*info->parts));'),
        ('memset(info->parts, 0, info->kindCnt * 4);',
         'memset(info->parts, 0, info->kindCnt * sizeof(*info->parts));'),
        ('info->shadowModels = (CShadowModel * __ptr32 *)operator new(info->kindCnt * 4);',
         'info->shadowModels = (CShadowModel * __ptr32 *)operator new(info->kindCnt * sizeof(*info->shadowModels));'),
        ('memset(info->shadowModels, 0, info->kindCnt * 4);',
         'memset(info->shadowModels, 0, info->kindCnt * sizeof(*info->shadowModels));'),
        ('case 2: models = info->lookModels[2] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;',
         'case 2: models = info->lookModels[2] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * sizeof(*info->lookModels[2])); memset(info->clothModels, 0, info->clothCnt * sizeof(*info->clothModels)); break;'),
        ('case 1: models = info->lookModels[1] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;',
         'case 1: models = info->lookModels[1] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * sizeof(*info->lookModels[1])); memset(info->clothModels, 0, info->clothCnt * sizeof(*info->clothModels)); break;'),
        ('case 0: models = info->lookModels[0] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;',
         'case 0: models = info->lookModels[0] = (CModel * __ptr32 *)operator new(info->lookModelCnts[kind] * sizeof(*info->lookModels[0])); memset(info->clothModels, 0, info->clothCnt * sizeof(*info->clothModels)); break;'),
        ('info->clothModels = (CModel * __ptr32 *)operator new(info->clothCnt * 4);\n\t\tmemset(info->clothModels, 0, info->clothCnt * 4);',
         'info->clothModels = (CModel * __ptr32 *)operator new(info->clothCnt * sizeof(*info->clothModels));\n\t\tmemset(info->clothModels, 0, info->clothCnt * sizeof(*info->clothModels));'),
        ('info->clothGrids = (CClothGrid * __ptr32 *)operator new(info->clothCnt * 4);\n\t\tmemset(info->clothModels, 0, info->clothCnt * 4);',
         'info->clothGrids = (CClothGrid * __ptr32 *)operator new(info->clothCnt * sizeof(*info->clothGrids));\n\t\tmemset(info->clothModels, 0, info->clothCnt * sizeof(*info->clothModels));'),
        ('if (info->kindCnt != 0) info->partTextures = (UINT * __ptr32 *)operator new(info->kindCnt * 4);',
         'if (info->kindCnt != 0) info->partTextures = (UINT * __ptr32 *)operator new(info->kindCnt * sizeof(*info->partTextures));'),
        ('if (info->motionFileCnt != 0) info->motions = (void * __ptr32 *)operator new((info->motionFileCnt + info->extraMotionCnt) * 4);',
         'if (info->motionFileCnt != 0) info->motions = (void * __ptr32 *)operator new((info->motionFileCnt + info->extraMotionCnt) * sizeof(*info->motions));'),
        ('if (info->sceneAnimationCnt != 0) info->sceneAnimations = (void * __ptr32 *)operator new(info->sceneAnimationCnt * 4);',
         'if (info->sceneAnimationCnt != 0) info->sceneAnimations = (void * __ptr32 *)operator new(info->sceneAnimationCnt * sizeof(*info->sceneAnimations));'),
        ('memset(info->partTextures, 0, info->kindCnt * 4);',
         'memset(info->partTextures, 0, info->kindCnt * sizeof(*info->partTextures));'),
        ('memset(info->motions, 0, info->motionFileCnt * 4);',
         'memset(info->motions, 0, info->motionFileCnt * sizeof(*info->motions));'),
        ('memset(info->sceneAnimations, 0, info->sceneAnimationCnt * 4);',
         'memset(info->sceneAnimations, 0, info->sceneAnimationCnt * sizeof(*info->sceneAnimations));'),
        ('#include "FileTypeReaders.hpp"', '#include "FileTypeReaders.hpp"\n#include "WideStage.hpp"'),
        ('operator delete(record->collisions);',
         'FreeLoadedRecords(record->collisions, record->collisionCount);\n\t\toperator delete(record->collisions);'),
        ('RelocateMotion(info->motions[i]);',
         'info->motions[i] = (BYTE *)WideLoadMotion((const MotionDisc *)info->motions[i]);'),
        ('RelocateCameraMotion(info->sceneAnimations[i]);',
         'info->sceneAnimations[i] = (BYTE *)WideLoadCamera((const CameraDisc *)info->sceneAnimations[i]);'),
        ('\t\t\t\tRelocateModel((BYTE *)(entry - 1), entry);\n'
         '\t\t\t\tinfo->partCount[i]++;',
         '\t\t\t\tModelNodes built((BYTE *)(entry - 1), entry);\n'
         '\t\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tinfo->partCount[i]++;'),
        ('\t\t\t\tRelocateModel((BYTE *)(entry - 1), entry);\n'
         '\t\t\t\tinfo->shadowModels[i] = new CShadowModel;',
         '\t\t\t\tModelNodes built((BYTE *)(entry - 1), entry);\n'
         '\t\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tinfo->shadowModels[i] = new CShadowModel;'),
        ('\t\t\tRelocateModel((BYTE *)(entry - 1), entry);\n'
         '\t\t\tmodels[i] = new CModel;',
         '\t\t\tModelNodes built((BYTE *)(entry - 1), entry);\n'
         '\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\tmodels[i] = new CModel;'),
        ('\t\t\tRelocateModel((BYTE *)(entry - 1), entry);\n'
         '\t\t\tinfo->clothModels[i] = new CModel;',
         '\t\t\tModelNodes built((BYTE *)(entry - 1), entry);\n'
         '\t\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\t\tinfo->clothModels[i] = new CModel;'),
        ('\t\tstrcpy(eventInfo->motionNames[i], name);\n\t\tfilePos = (UINT *)((BYTE *)filePos + length);\n\t\tUINT rest = (UINT)filePos & 3;',
         '\t\tstrcpy(eventInfo->motionNames[i], name);\n\t\tfilePos = (UINT *)((BYTE *)filePos + length);\n\t\tUINT rest = (UINT)((size_t)filePos & 3);'),
        ('\t\tUINT rest = (UINT)filePos & 3;',
         '\t\tUINT rest = (UINT)((size_t)filePos & 3);'),
    ],
    'JSRF/Input/PlayerRumble.cpp': [
        ('// Address: 0x000A1C50\n// Status: matching\nint CPlayer::StartTiredLoop() {\n\treturn playSound((UINT)this->playerSfxFileID, 15, &this->position);\n}', '// Address: 0x000A1C50\n// Status: matching\nint CPlayer::StartTiredLoop() {\n\treturn playSound(this->playerSfxFileID, 15, &this->position);\n}'),
        ('// Address: 0x000A1C70\n// Status: matching\nvoid CPlayer::StartFallVoice() {\n\tif (this->fallVoice < 0) {\n\t\tthis->fallVoice = playSound((UINT)this->playerSfxFileID, 0x17, &this->position);\n\t}\n}', '// Address: 0x000A1C70\n// Status: matching\nvoid CPlayer::StartFallVoice() {\n\tif (this->fallVoice < 0) {\n\t\tthis->fallVoice = playSound(this->playerSfxFileID, 0x17, &this->position);\n\t}\n}'),
    ],
    'JSRF/Effect/CLensFlare.hpp': [
        ('\tvoid *             layer1Texture;', '\tUINT               layer1Texture;'),
        ('\tvoid *             layer2Texture;', '\tUINT               layer2Texture;'),
    ],
    'JSRF/Player/CPlayer.hpp': [
        ('void  SetModelColour(struct ModelMesh * mesh,', 'void  SetModelColour(struct ModelMesh * mesh,'),
        ('\tvoid *    commonSfxFileID;', '\tUINT      commonSfxFileID;'),
        ('\tvoid *    playerSfxFileID;', '\tUINT      playerSfxFileID;'),
        # folded with Language::Get, which reads only 4 bytes of this pointer
        ("GraffitiSoulNode * GetHead(); // the body is Language::Get's, folded with it",
         "GraffitiSoulNode * GetHead() { return this->head; }   // not the alias, which reads 4 bytes"),
    ],
    # read through the Disc layouts (ModelNodes in WideFiles.cpp)
    'JSRF/Files/PeopleFiles.cpp': [
        ('\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\trec->models[j] = new CModel;',
         '\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\trec->models[j] = new CModel;'),
        ('RelocateMotion(rec->collisions[j]);',
         'rec->collisions[j] = WideLoadMotion((const MotionDisc *)rec->collisions[j]);'),
        ('RelocateMotion(rec->animations[j]);',
         'rec->animations[j] = WideLoadMotion((const MotionDisc *)rec->animations[j]);'),
    ],
    'JSRF/Files/PlayerFileLoaders.cpp': [
        ('\t\t\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\t\t\tcharacter->models[j] = new CLayeredModel;',
         '\t\t\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\t\t\tcharacter->models[j] = new CLayeredModel;'),
        ('\t\t\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\t\t\t(&character->gizaModel)[j] = new CGizaModel;',
         '\t\t\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\t\t\t(&character->gizaModel)[j] = new CGizaModel;'),
        ('\t\t\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\t\t\t(&character->shadowModel)[j] = new CShadowModel;',
         '\t\t\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\t\t\t(&character->shadowModel)[j] = new CShadowModel;'),
        ('\t\t\t\t\t\t\t\tRelocateModel(sub, data);\n'
         '\t\t\t\t\t\t\t\tcharacter->clothModels[j] = new CLayeredModel;',
         '\t\t\t\t\t\t\t\tModelNodes built(sub, data);\n'
         '\t\t\t\t\t\t\t\tdata = (void *)built.nodes;\n'
         '\t\t\t\t\t\t\t\tcharacter->clothModels[j] = new CLayeredModel;'),
        ('RelocateMotion(data);\n\t\t\t\t\t\tanims->motions[j] = data;',
         'anims->motions[j] = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(data);\n\t\t\t\t\t\tanims->cameraMotions[j] = data;',
         'anims->cameraMotions[j] = WideLoadCamera((const CameraDisc *)data);'),
        ('RelocateMotion(data);\n\t\t\t\t\t\tcharacter->binMotions[j] = data;',
         'character->binMotions[j] = WideLoadMotion((const MotionDisc *)data);'),
        ('RelocateCameraMotion(data);\n\t\t\t\t\t\tcharacter->binCameraMotions[j] = data;',
         'character->binCameraMotions[j] = WideLoadCamera((const CameraDisc *)data);'),
        # offsets in the first and fourth sections are read in WidePeople.cpp
        ('\t\t\t\t\tPlayerStatsBlock * stats = anims->stats;\n'
         '\t\t\t\t\tif (stats->colliderParts != 0) {\n'
         '\t\t\t\t\t\tstats->colliderParts += (UINT)stats;\n'
         '\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerStatsBlock * stats = (PlayerStatsBlock *)character->binStats;\n'
         '\t\t\t\t\tif (stats->colliderParts != 0) {\n'
         '\t\t\t\t\t\tstats->colliderParts += (UINT)stats;\n'
         '\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerTables * tables = anims->tables;\n'
         '\t\t\t\t\tif (tables->count != 0) {\n'
         '\t\t\t\t\t\tfor (UINT k = 0; k < tables->count; k++) {\n'
         '\t\t\t\t\t\t\tif (tables->entries[k].offset != 0) {\n'
         '\t\t\t\t\t\t\t\ttables->entries[k].offset += (UINT)tables;\n'
         '\t\t\t\t\t\t\t}\n'
         '\t\t\t\t\t\t}\n'
         '\t\t\t\t\t}\n', ''),
        ('\t\t\t\t\tPlayerTables * tables = (PlayerTables *)character->binTables;\n'
         '\t\t\t\t\tif (tables->count != 0) {\n'
         '\t\t\t\t\t\tfor (UINT k = 0; k < tables->count; k++) {\n'
         '\t\t\t\t\t\t\tif (tables->entries[k].offset != 0) {\n'
         '\t\t\t\t\t\t\t\ttables->entries[k].offset += (UINT)tables;\n'
         '\t\t\t\t\t\t\t}\n'
         '\t\t\t\t\t\t}\n'
         '\t\t\t\t\t}\n', ''),
        ('\t\treturn (void *)(&ch->textureKey)[z];',
         '\t\treturn (void *)(size_t)(&ch->textureKey)[z];'),
        ('\t\treturn (void *)ch->pvFileId;',
         '\t\treturn (void *)(size_t)ch->pvFileId;'),
    ],
    'JSRF/Files/ProgressFileLoaders.cpp': [
        ('\t\t\t\tRelocateModel(file + entry->offset, data);\n'
         '\t\t\t\tthis->progressModels[i] = new CModel;',
         '\t\t\t\tModelNodes built(file + entry->offset, data);\n'
         '\t\t\t\tdata = (FileSectionEntry *)built.nodes;\n'
         '\t\t\t\tthis->progressModels[i] = new CModel;'),
        ('this->progressMotion = operator new(size);\n\t\t\t\tmemcpy(this->progressMotion, file + entry->offset, size);\n\t\t\t\tRelocateMotion(this->progressMotion);',
         'this->progressMotion = WideLoadMotionCopy(file + entry->offset, size);'),
    ],
    'JSRF/Files/StageBin.cpp': [
        ('\t\t\t\t\t\t\tRelocateModel(data, data + 0x10);\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k] = new CModel;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags &= ~2;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags &= ~8;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags |= 8;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->Create(g_pMGameGLInterface, g_drawFactory, (ModelNode *)(data + 0x10));',
         '\t\t\t\t\t\t\tModelNodes built(data, data + 0x10);\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k] = new CModel;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags &= ~2;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags &= ~8;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->flags |= 8;\n'
         '\t\t\t\t\t\t\tthis->backdropModels[n][k]->Create(g_pMGameGLInterface, g_drawFactory, built.nodes);'),
        ('\t\t\tRelocateModel(header, node);\n'
         '\t\t\tif (node->textures != NULL) {',
         '\t\t\tModelNodes built(header, node);\n'
         '\t\t\tnode = (ModelNode *)built.nodes;\n'
         '\t\t\tif (node->textures != NULL) {'),
        ('RelocateMotion(data);\n\t\t\t\t\tthis->backdropMotions[i][k] = (short *)data;',
         'this->backdropMotions[i][k] = (short *)WideLoadMotion((const MotionDisc *)data);'),
        (
         '\tthis->collisions = (StageCollisions *)((BYTE *)stgBinBuf + this->fileBuf->collisions);\n'
         '\tif (this->collisions->sets.o != 0) {\n'
         '\t\tthis->collisions->sets.o += (UINT)this->collisions;\n'
         '\t\tfor (i = 0; i < this->collisions->count; i++) {\n'
         '\t\t\tUINT groups = ((CollisionSet *)this->collisions->sets.p)[i].groups.o;\n'
         '\t\t\tif (groups != 0) {\n'
         '\t\t\t\t((CollisionSet *)this->collisions->sets.p)[i].groups.p = (BYTE *)this->collisions + groups;\n'
         '\t\t\t\tfor (UINT j = 0; j < ((CollisionSet *)this->collisions->sets.p)[i].groupCount; j++) {\n'
         '\t\t\t\t\tUINT offset = ((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].vertices.o;\n'
         '\t\t\t\t\tif (offset != 0) {\n'
         '\t\t\t\t\t\tCollisionGroup * groupList = (CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p;\n'
         '\t\t\t\t\t\tgroupList[j].vertices.p = (BYTE *)this->collisions + offset;\n'
         '\t\t\t\t\t}\n'
         '\t\t\t\t\toffset = ((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].edges.o;\n'
         '\t\t\t\t\tif (offset != 0) {\n'
         '\t\t\t\t\t\t((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].edges.p = (BYTE *)this->collisions + offset;\n'
         '\t\t\t\t\t}\n'
         '\t\t\t\t}\n'
         '\t\t\t}\n'
         '\t\t}\n'
         '\t}\n'
         '\tthis->fileRails = (StageRails *)((BYTE *)stgBinBuf + this->fileBuf->rails);\n'
         '\tthis->fileRails->lists.o += (UINT)this->fileRails;\n'
         '\tfor (i = 0; i < 0x400; i++) {\n'
         '\t\tUINT offset = ((RailList *)this->fileRails->lists.p)[i].items.o;\n'
         '\t\tif (offset != 0) {\n'
         '\t\t\t((RailList *)this->fileRails->lists.p)[i].items.p = (BYTE *)this->fileRails + offset;\n'
         '\t\t\tOffPtr * items = (OffPtr *)((RailList *)this->fileRails->lists.p)[i].items.p;\n'
         '\t\t\tfor (UINT j = 0; j < ((RailList *)this->fileRails->lists.p)[i].count; j++) {\n'
         '\t\t\t\titems[j].o += (UINT)this->fileRails;\n'
         '\t\t\t\tOffPtr * item = (OffPtr *)items[j].p;\n'
         '\t\t\t\tif (item->o < this->fileBuf->railOffsetLimit) {\n'
         '\t\t\t\t\tRELOCATE(item, this->fileRails);\n'
         '\t\t\t\t}\n'
         '\t\t\t}\n'
         '\t\t}\n'
         '\t}\n'
         '\tthis->fileVisuals = (StageVisuals *)((BYTE *)stgBinBuf + this->fileBuf->visuals);\n'
         '\tthis->fileVisuals->groups.o += (UINT)this->fileVisuals;\n'
         '\tthis->fileVisuals->regions.o += (UINT)this->fileVisuals;\n'
         '\tfor (i = 0; i < this->fileVisuals->count; i++) {\n'
         '\t\t((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].subs.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].visible.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].directionZones.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].colourZones.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].colourZones2.o += (UINT)this->fileVisuals;\n'
         '\t\tREGIONS(this->fileVisuals)[i].lightZones.o += (UINT)this->fileVisuals;\n'
         '\t}\n',
         '\tthis->built = new StageBuilt(stgBinBuf);\n'
         '\tthis->collisions = this->built->collisions;\n'
         '\tthis->fileRails = &this->built->railLists;\n'
         '\tthis->fileVisuals = this->built->visuals;\n'),
        ('\tif (this->modelSets != NULL) {\n\t\toperator delete(this->modelSets);\n\t}\n}\n',
         '\tif (this->modelSets != NULL) {\n\t\toperator delete(this->modelSets);\n\t}\n\tdelete this->built;\n}\n'),
        ('// Turns an offset from base into a pointer\n#define RELOCATE(field, base) ((field)->p = (BYTE *)(base) + (field)->o)\n',
         ''),
    ],
    # read through the Disc layouts (JSRF/Files/WideFiles.hpp)
    'JSRF/Core/CTextureSlots.cpp': [
        ('// A texture record of the files: the key, then the description, then the data\nstruct TextureRecord {\n\tUINT        key;\n\tDWORD       unused_0x04[3];\n\tTextureDesc desc;   // 0x10\n};\n',
         '#include "../Files/WideFiles.hpp"   // TextureRecordDisc\n'),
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
    ],
    'JSRF/Core/CTextureSlots.hpp': [
        ('UINT LoadFixedKeyTexture(int index, UINT texture);', 'UINT LoadFixedKeyTexture(int index, void * texture);'),
        ('DWORD ParseTextureList(void * records);', 'UINT * ParseTextureList(void * records);'),
        ('void ReleaseTextureList(DWORD handle);', 'void ReleaseTextureList(UINT * handle);'),
    ],
    'JSRF/Files/MarkDefaultFiles.cpp': [
        ('LoadFixedKeyTexture(0, (int)this->markDefaultFile)', 'LoadFixedKeyTexture(0, this->markDefaultFile)'),
        ('LoadFixedKeyTexture(1, (int)this->markDefaultFile)', 'LoadFixedKeyTexture(1, this->markDefaultFile)'),
    ],
    'JSRF/Mission/RacePathManager.hpp': [
        ('\tStageModelList * list;\n\tDWORD                handle;\n', '\tStageModelList * list;\n\tUINT *               handle;   // the keys of ParseTextureList\n'),
        ('void __stdcall RelocateModel(void * table, void * models);\n',
         'void __stdcall RelocateModel(void * table, void * models);\n'
         '#include "../Files/WideFiles.hpp"   // ModelNodes\n'),
        ('void __stdcall RelocateMotion(void * file);',
         'void __stdcall RelocateMotion(void * file);\n#include "../Files/WideFiles.hpp"'),
        ('// Collision data (StageBin::collisions)\n'
         'struct CollisionGroup {\n'
         '\tBYTE   pad_0x00[0x58];\n'
         '\tOffPtr vertices; // 0x58\n'
         '\tDWORD  unused_0x5C;\n'
         '\tOffPtr edges;    // 0x60\n'
         '\tBYTE   pad_0x64[0x0C];\n'
         '};\n'
         'struct CollisionSet {\n'
         '\tBYTE   pad_0x00[0x18];\n'
         '\tOffPtr groups;     // 0x18, CollisionGroup[]\n'
         '\tUINT   groupCount; // 0x1C\n'
         '};\n'
         'struct StageCollisions {\n'
         '\tOffPtr sets;  // CollisionSet[]\n'
         '\tUINT   count;\n'
         '};\n'
         '\n'
         '// Rails (StageBin::fileRails): 0x400 lists of offsets to items\n'
         'struct RailList {\n'
         '\tOffPtr items; // OffPtr[]\n'
         '\tUINT   count;\n'
         '};\n'
         'struct StageRails {\n'
         '\tOffPtr lists; // RailList[0x400]\n'
         '};\n',
         "// The stage file's layout is in WideFiles.hpp. StageBuilt converts it: collisions to Collisions, rails to a\n"
         '// GrindPathGroup per cell (CSysColiManager.hpp), visuals to the structures below. A StagePointer points to an\n'
         '// array of plain numbers in the file.\n'
         'struct Collisions;\n'
         'struct GrindPathGroup;\n'
         'struct StagePointer {\n'
         '\tvoid * p;\n'
         '};\n'),
        ('\tOffPtr objects; // StageObject[]\n', '\tStagePointer objects; // StageObject[]\n'),
        ('\tOffPtr    subs;           // 0x90, 0x90 bytes each\n', '\tStagePointer subs;        // 0x90, 0x90 bytes each\n'),
        ('\tOffPtr    visible;        // 0x98, UINT[]: regions visible from here\n', '\tStagePointer visible;     // 0x98, UINT[]: regions visible from here\n'),
        ('\tOffPtr    directionZones; // 0xF0, DirectionZone[]\n', '\tStagePointer directionZones; // 0xF0, DirectionZone[]\n'),
        ('\tOffPtr    colourZones;    // 0xF8, ColourZone[]\n', '\tStagePointer colourZones; // 0xF8, ColourZone[]\n'),
        ('\tOffPtr    colourZones2;   // 0x100, ColourZone[]\n', '\tStagePointer colourZones2; // 0x100, ColourZone[]\n'),
        ('\tOffPtr    lightZones;     // 0x108, LightZone[]\n', '\tStagePointer lightZones;  // 0x108, LightZone[]\n'),
        ('\tOffPtr groups;  // StageObjectGroup[count]\n\tOffPtr regions; // StageVisual[count]\n',
         '\tStagePointer groups;  // StageObjectGroup[count]\n\tStagePointer regions; // StageVisual[count]\n'),
        ('\tStageCollisions * collisions;   // 0x08\n', '\tCollisions *      collisions;   // 0x08, StageBuilt::collisions\n'),
        ('\tStageRails *      fileRails;    // 0x0C\n', '\tGrindPathGroup * * fileRails;   // 0x0C, the address of StageBuilt::railLists\n'),
        ('\tStageBinFile *    fileBuf;           // 0xC48\n',
         '\tStageBinFile *    fileBuf;           // 0xC48\n\tstruct StageBuilt * built;           // WideFiles.hpp\n'),
        ('\tStageCollisions * GetCollisions() { return this->collisions; }', '\tCollisions * GetCollisions() { return this->collisions; }'),
        ('\tStageRails * GetRails() { return this->fileRails; }', '\tGrindPathGroup * __ptr32 * GetRails() { return this->fileRails; }'),
    ],
    'JSRF/Files/EffectModels.cpp': [
        ('#include "EffectAndStageObjFiles.hpp"\n', '#include "EffectAndStageObjFiles.hpp"\n#include "WideFiles.hpp"   // EFFECT_FILE_STRIDE, EFFECT_FILE_DATA\n'),
        ('\t\tmemcpy(record, p, sizeof(EffectRecord));\n\t\tp = (DWORD *)((BYTE *)p + sizeof(EffectRecord));\n',
         '\t\tmemcpy(record, p, EFFECT_FILE_DATA);\n\t\tmemset((BYTE *)record + EFFECT_FILE_DATA, 0, sizeof(EffectRecord) - EFFECT_FILE_DATA);\n\t\tp = (DWORD *)((BYTE *)p + EFFECT_FILE_STRIDE);\n'),
        ('\t\tRelocateModel(entry - 1, entry);\n'
         '\t\tfor (EffectRecord * p = records; p != NULL; p = p->next) {',
         '\t\tModelNodes built(entry - 1, entry);\n'
         '\t\tentry = (FileSectionEntry *)built.nodes;\n'
         '\t\tfor (EffectRecord * p = records; p != NULL; p = p->next) {'),
    ],
    'JSRF/Files/EffectAndStageObjFiles.hpp': [
        ('\tEffectRecord * next;\n};\n',
         '\tEffectRecord * next;\n};\nstatic_assert(offsetof(EffectRecord, texture) == 0x658, "EffectRecord: the run-time slots of ptcl*.dat start at 0x658");\n'),
        ('\tDWORD unused_0x10[2];\n',
         '\tstruct { DWORD word; void * list; } unused_0x10;   // list: g_unusedEffectParams. Unused.\n'),
    ],
    'JSRF/Files/FileTypeReaders.hpp': [
        ('\tEventEffect * next; // 0x668\n};\n',
         '\tEventEffect * next; // 0x668\n};\nstatic_assert(offsetof(EventEffect, textureKey) == 0x658, "EventEffect: the run-time slots of ptcl*.dat start at 0x658");\n'),
        ('// The preset of a player of the ending (a PlayerStart of playdemo01.dat,\n// handed to the mission through globals 0x14D to 0x150, followed by the record of its\n// input, that its +0x2C points to)\nstruct EndingPlayer {\n\tBYTE   pad_0x00[0x2C];\n\tvoid * inputRecord;   // 0x2C, set to &firstInput\n\tBYTE   pad_0x30[4];\n\tBYTE   firstInput;    // 0x34\n};\n// A camera of an entry (0x30 bytes, the layout of DemoCamEntry)\nstruct EndingCamera {\n\tBYTE   pad_0x00[0xC];\n\tvoid * keys;      // 0x0C, an offset, then a pointer, relocated by RelocateCameraMotion\n\tBYTE   pad_0x10[0x30 - 0x10];\n};\n// An entry of playdemo01.dat (0x1C bytes, DemoEntry); the pointers are offsets from\n// the start of the file until KeepEndingPlayDemo relocates them\nstruct EndingEntry {\n\tUINT                frames;       // 0x00, how long the entry plays\n\tEndingPlayer *    players[4];   // 0x04\n\tEndingCamera * cameras;      // 0x14\n\tUINT                cameraCount;  // 0x18\n};\n// The start of playdemo01.dat (DemoFile)\nstruct EndingFile {\n\tUINT   count;\n\tDWORD  chapterAndMission;         // 0x04, mission digits 3-4 in the low byte, the chapter in the next\n\tint    charIds[4];                // 0x08, character id + 1 of players 1-4\n\tEndingEntry entries[1];       // 0x18\n};\n\n',
         '// DemoEntry (WideDemo.hpp) is the demo file in memory\n#include "WideDemo.hpp"\n\n'),
    ],
    'MUSASHI/DeviceSetup.cpp': [
        ('void * window = (void *)this->window;', 'void * window = this->window;'),
    ],
    'MUSASHI/MGLCLASS.hpp': [
        ('DWORD window;', 'HWND__ * window;'),
    ],
    'JSRF/CMusashi.hpp': [
        ('UINT           window; ', 'HWND__ *       window; '),
        ('int Init(UINT * instance, UINT window);', 'int Init(UINT * instance, HWND window);'),
    ],
    'JSRF/Sound/SoundBankPlay.cpp': [
        ('descs[0].moduleOrFormat = (DWORD)&g_pcmStereo22050_16;', 'descs[0].moduleOrFormat = (void *)&g_pcmStereo22050_16;'),
        ('desc->nameOrData = (DWORD)wav->formats[j];', 'desc->nameOrData = wav->formats[j];'),
        ('} list = { 0xC, total + 1, descs };', '} list = { sizeof(list), total + 1, descs };'),
    ],
    'MUSASHI/RiffReader.cpp': [
        ('OpenStream(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, IFileStream * * out, DWORD f);', 'OpenStream(DWORD a, const char * b, const char * c, DWORD d, DWORD e, IFileStream * * out, DWORD f);'),
        ('CMRIFFFile::Open(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) {', 'CMRIFFFile::Open(DWORD a, size_t b, size_t c, DWORD d, DWORD e) {'),
        ('CWave::OpenWave(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) {', 'CWave::OpenWave(DWORD a, size_t b, size_t c, DWORD d, DWORD e) {'),
        ('const char * c, DWORD d, DWORD e, IFileStream * * out, DWORD f);', 'const char * c, DWORD d, DWORD e, IFileStream * * out, IUnknown * f);'),
        ('OpenStream(a, b, c, d, e, &this->stream, 0);', 'OpenStream(a, (const char *)b, (const char *)c, d, e, &this->stream, 0);'),
    ],
    'MUSASHI/RiffEntryPoints.cpp': [
        ('OpenWave(DWORD a, void * b, void * c, DWORD d, DWORD e, WaveStream * * out,', 'OpenWave(DWORD a, size_t b, size_t c, DWORD d, DWORD e, WaveStream * * out,'),
        ('->OpenWave(a, (DWORD)b, (DWORD)c, d, e);', '->OpenWave(a, b, c, d, e);'),
    ],
    'MUSASHI/CStreamSound.cpp': [
        ('this->bufferDesc.dwFlags = this->description.bufferOrFlags;', 'this->bufferDesc.dwFlags = (DWORD)(size_t)this->description.bufferOrFlags;'),
        ('OpenWave(0, &block->source, &block->fileName, 0, 0xC, &block->stream, 0)', 'OpenWave(0, (size_t)&block->source, (size_t)&block->fileName, 0, 0xC, &block->stream, 0)'),
        ('OpenWave(block->source, (void *)block->typeOrSize, (void *)block->resourceName, block->language, 1,', 'OpenWave((DWORD)(size_t)block->source, (size_t)block->typeOrSize, (size_t)block->resourceName, block->language, 1,'),
        ('OpenWave(0, NULL, (void *)block->source, block->typeOrSize, 2,', 'OpenWave(0, 0, (size_t)block->source, (DWORD)(size_t)block->typeOrSize, 2,'),
    ],
    'MUSASHI/SoundBufferPlayback.cpp': [
        ('this->bufferDesc.lpwfxFormat = format;\n\t\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\t\tthis->bufferDesc.dwFlags = this->creation.bufferOrFlags;', 'this->bufferDesc.lpwfxFormat = format;\n\t\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\t\tthis->bufferDesc.dwFlags = (DWORD)(size_t)this->creation.bufferOrFlags;'),
        ('format;\n\t\t\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\t\t\tthis->bufferDesc.dwFlags = this->creation.bufferOrFlags;', 'format;\n\t\t\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\t\t\tthis->bufferDesc.dwFlags = (DWORD)(size_t)this->creation.bufferOrFlags;'),
        ('first->format;\n\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\tthis->bufferDesc.dwFlags = this->creation.bufferOrFlags;', 'first->format;\n\t\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\t\tthis->bufferDesc.dwFlags = (DWORD)(size_t)this->creation.bufferOrFlags;'),
        ('(this->creation.bufferOrFlags & 1) != 0) {\n\t\thr = S_OK;\n\t\tthis->bufferDesc.dwFlags = this->creation.bufferOrFlags;', '((size_t)this->creation.bufferOrFlags & 1) != 0) {\n\t\thr = S_OK;\n\t\tthis->bufferDesc.dwFlags = (DWORD)(size_t)this->creation.bufferOrFlags;'),
        ('this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);\n\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\tthis->bufferDesc.dwFlags = this->creation.bufferOrFlags;', 'this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);\n\t\tif ((this->creation.flags & 2) != 0) {\n\t\t\tthis->bufferDesc.dwFlags = (DWORD)(size_t)this->creation.bufferOrFlags;'),
        ('OpenWave(0, &block->source, &block->fileName, 0, 4, &block->stream, 0)', 'OpenWave(0, (size_t)&block->source, (size_t)&block->fileName, 0, 4, &block->stream, 0)'),
        ('OpenWave(block->source, (void *)block->typeOrSize, (void *)block->resourceName, block->language, 1,', 'OpenWave((DWORD)(size_t)block->source, (size_t)block->typeOrSize, (size_t)block->resourceName, block->language, 1,'),
        ('OpenWave(0, NULL, (void *)block->source, block->typeOrSize, 2,', 'OpenWave(0, 0, (size_t)block->source, (DWORD)(size_t)block->typeOrSize, 2,'),
    ],
    'MUSASHI/SoundCreationEntry.hpp': [
        ('DWORD moduleOrFormat;', 'void * moduleOrFormat;'),
        ('DWORD typeOrDir;', 'void * typeOrDir;'),
        ('DWORD nameOrData;', 'void * nameOrData;'),
    ],
    'MUSASHI/CSoundBuffer.hpp': [
        ('\t\t};\n\t};\n\tBYTE           pad_0x20[0xF4];', '\t\t};\n\t\tchar           name_0x10[0x104];   // the creation record\'s name\n\t};'),
        ('DWORD          bufferOrFlags;', 'void *         bufferOrFlags;'),
        ('DWORD          source;          // 0x010', 'void *         source;          // 0x010'),
        ('DWORD          typeOrSize;', 'void *         typeOrSize;'),
        ('DWORD          resourceName;', 'void *         resourceName;'),
        ('OpenWave(DWORD a, void * b, void * c, DWORD d,', 'OpenWave(DWORD a, size_t b, size_t c, DWORD d,'),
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
    'MUSASHI/DeviceLights.cpp': [
        ('CDeviceLights::SetLightProperty(UINT index, UINT what, DWORD data) {', 'CDeviceLights::SetLightProperty(UINT index, UINT what, size_t data) {'),
    ],
    'MUSASHI/CVertexShader.hpp': [
        ('DWORD                    declaration;', 'void *                   declaration;'),
        ('HRESULT LoadShader(DWORD declaration, DWORD * function, DWORD mode);', 'HRESULT LoadShader(size_t declaration, DWORD * function, DWORD mode);'),
    ],
    'JSRF/Musashi.cpp': [
        ('g_inputManager->FindDevice((void *)4, (BYTE)connectedIndex, &device)', 'g_inputManager->FindDevice(4, (BYTE)connectedIndex, &device)'),
        ('int CMusashi::Init(UINT * instance, UINT window) {', 'int CMusashi::Init(UINT * instance, HWND window) {'),
        ('CreateInputManager((UINT)this->instance, this->window,',
         'CreateInputManager(this->instance, this->window,'),
    ],
    'MUSASHI/ControllerItemTypes.hpp': [
        ('DWORD key;           // the first argument of slot 6 of the device source', 'void * key;          // name, product id or type number, for slot 6 of the device source'),
    ],
    'JSRF/Graffiti/GraffitiTagSave.cpp': [
        ('g_pMGameGLInterface->LoadTexture((UINT)out, &desc);', 'g_pMGameGLInterface->LoadTexture((size_t)out, &desc);'),
    ],
    'JSRF/Files/MotionFile.cpp': [
        ('\tvoid * block = operator new(size + 0x14);\n\tif (block != NULL) {\n\t\tvoid * aligned = (void *)(((DWORD)block + 0x13) & ~0xF);\n\t\t((void **)aligned)[-1] = block;\n\t\tresult = aligned;',
         '\tvoid * block = operator new(size + 0x10 + sizeof(void *));\n\tif (block != NULL) {\n\t\tvoid * aligned = (void *)(((size_t)block + sizeof(void *) + 0xF) & ~(size_t)0xF);\n\t\tmemcpy((char *)aligned - sizeof(void *), &block, sizeof(void *));\n\t\tresult = aligned;'),
        ('\toperator delete(((void **)block)[-1]);', '\tvoid * original;\n\tmemcpy(&original, (char *)block - sizeof(void *), sizeof(void *));\n\toperator delete(original);'),
        ('void __stdcall RelocateModel(void * table, void * nodes) {',
         '#if 0   // see ModelNodes (WideFiles.cpp)\nvoid __stdcall RelocateModel(void * table, void * nodes) {'),
        ('}\n\n// Address: 0x0006EA40',
         '}\n#endif\n\n// Address: 0x0006EA40'),
        ('void __stdcall RelocateMotion(void * data) {',
         '#if 0   // see WideLoadMotion\nvoid __stdcall RelocateMotion(void * data) {'),
        ('}\n\n// Address: 0x0006EA90',
         '}\n#endif\n\n// Address: 0x0006EA90'),
        ('void __stdcall RelocateCameraMotion(void * data) {',
         '#if 0   // see WideLoadMotion\nvoid __stdcall RelocateCameraMotion(void * data) {'),
        ('}\n\n// Address: 0x0006EBB0',
         '}\n#endif\n\n// Address: 0x0006EBB0'),
    ],
    'JSRF/Musashi.hpp': [
        ('typedef char ParticleParams_size_check[sizeof(ParticleParams) == 0x66C ? 1 : -1];\n',
         'typedef char ParticleParams_size_check[sizeof(ParticleParams) == 0x66C ? 1 : -1];\nstatic_assert(offsetof(ParticleParams, textureKey) == 0x658, "ParticleParams: the run-time slots of ptcl*.dat start at 0x658");\n'),
        ('CreateSoundSystem(DWORD window, IUnknown', 'CreateSoundSystem(HWND window, IUnknown'),
    ],
    'MUSASHI/DrawObjects.cpp': [
        ('(((DWORD)this + 0x13) & 0xFFFFFFF0)', '(((size_t)this + 0x13) & ~(size_t)0xF)'),
        ('(((DWORD)this->stateStorage + 15) & ~15)', '(((size_t)this->stateStorage + 15) & ~(size_t)15)'),
        ('SetWorld1Matrix(DWORD matrix) {\n\tg_drawGraphics->setTransform(7, (D3DMATRIX *)matrix);', 'SetWorld1Matrix(D3DMATRIX * matrix) {\n\tg_drawGraphics->setTransform(7, matrix);'),
        ('CBufferEntryList::SetMemory(DWORD vertexData, DWORD indexData) {', 'CBufferEntryList::SetMemory(void * vertexData, void * indexData) {'),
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
    'MUSASHI/ShadowVolumes.cpp': [
        ('(((DWORD)g_lightVectorStorage + 15) & ~15)', '(((size_t)g_lightVectorStorage + 15) & ~(size_t)15)'),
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
        ('mapped = *(DWORD *)(entry + mapping);\n     value = values[offset];', 'mapped = *(DWORD *)(mapping + entry);\n     value = values[offset];'),
        ('mapped = *(DWORD *)(entry + mapping);\n     value = *(DWORD *)(values + offset);', 'mapped = *(DWORD *)(mapping + entry);\n     value = *(DWORD *)(values + offset);'),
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
        ('if (key != NULL) {\n\t\t\t\t\tif ((BYTE)(kindAndIndex >> 8) == 1) {', 'if (key != 0) {\n\t\t\t\t\tif ((BYTE)(kindAndIndex >> 8) == 1) {'),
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
        ('DWORD bufferFlags;         // 0x0C', 'union { DWORD bufferFlags; void * bufferSlot_; };   // 0x0C, SoundDesc::bufferOrFlags'),
        ('MakeCopy(DWORD a) = 0;', 'MakeCopy(IUnknown * * a) = 0;'),
        ('MakeCopy(SoundObject * item, DWORD out);', 'MakeCopy(SoundObject * item, IUnknown * * out);'),
        ('CreateSoundSystem(DWORD window, IUnknown', 'CreateSoundSystem(HWND window, IUnknown'),
        ('CreateDirectSound(DWORD window);', 'CreateDirectSound(HWND window);'),
        ('DWORD window;                     // 0x10', 'HWND window;                      // 0x10'),
        ('DWORD moduleOrData;', 'void * moduleOrData;'),
        ('DWORD typeOrSize;', 'void * typeOrSize;'),
        ('DWORD nameOrData;', 'void * nameOrData;'),
        ('DWORD format;', 'void * format;'),
        ('OpenStream(DWORD a, DWORD b, const char * path, DWORD d, DWORD e, IFileStream * * file, DWORD g);', 'OpenStream(DWORD a, const char * b, const char * path, DWORD d, DWORD e, IFileStream * * file, IUnknown * g);'),
    ],
    'MUSASHI/ISoundSystem.hpp': [
        ('CreateDirectSound(DWORD window) = 0;', 'CreateDirectSound(HWND window) = 0;'),
    ],
    'MUSASHI/CStreamSound.hpp': [
        ('MakeCopy(DWORD a) { return E_NOTIMPL; }', 'MakeCopy(IUnknown * * a) { return E_NOTIMPL; }'),
    ],
    'MUSASHI/SoundManager.cpp': [
        ('HRESULT __stdcall CSoundManager::CreateSound(SoundCreationEntry * desc) {', '// the record the manager builds is the object'+chr(39)+'s description, whatever the size of a pointer\ntemplate<int A, int B> struct Probe { static_assert(A == B, "probe"); }; Probe<sizeof(SoundCreationRecord), sizeof(SoundDesc)> probe1; Probe<offsetof(SoundCreationRecord, fileName), offsetof(SoundDesc, fileName)> probe2; Probe<offsetof(SoundCreationRecord, format), offsetof(SoundDesc, format)> probe3; static_assert(sizeof(SoundCreationRecord) == sizeof(SoundDesc), "SoundCreationRecord is not SoundDesc");\nstatic_assert(offsetof(SoundCreationRecord, fileName) == offsetof(SoundDesc, fileName), "SoundCreationRecord::name2");\nstatic_assert(offsetof(SoundCreationRecord, format) == offsetof(SoundDesc, format), "SoundCreationRecord::streamFormat");\nstatic_assert(offsetof(SoundCreationRecord, copyCount) == offsetof(SoundDesc, copyCount), "SoundCreationRecord::loopStart");\nHRESULT __stdcall CSoundManager::CreateSound(SoundCreationEntry * desc) {'),
        ('CSoundManager::MakeCopy(SoundObject * item, DWORD out) {', 'CSoundManager::MakeCopy(SoundObject * item, IUnknown * * out) {'),
        ('record.typeOrSize = desc->sizeOrLanguage;', 'record.typeOrSize = (void *)(size_t)desc->sizeOrLanguage;'),
        ('desc->size == 0x38 &&', 'desc->size == sizeof(SoundCreationEntry) &&'),
        ('setup->size != 0xC)', 'setup->size != sizeof(SoundSetup))'),
    ],
    'MUSASHI/CMGameSound8.cpp': [
        ('CreateSoundSystem(DWORD window, IUnknown', 'CreateSoundSystem(HWND window, IUnknown'),
        ('CMGameSound8::CreateDirectSound(DWORD window) {', 'CMGameSound8::CreateDirectSound(HWND window) {'),
        ('DWORD level = this->window;', 'HWND level = this->window;'),
        ('(HWND)level, 3);', 'level, 3);'),
        ('manager->MakeCopy(item, (DWORD)&copy);', 'manager->MakeCopy(item, &copy);'),
    ],
    'MUSASHI/AsyncFile.hpp': [
        ('MakeEventGroup(DWORD attributes, DWORD manualReset, DWORD initialState, DWORD eventName, CEventGroup', 'MakeEventGroup(void * attributes, DWORD manualReset, DWORD initialState, const char * eventName, CEventGroup'),
        ('const char * eventName, CEventGroup * * out, DWORD e);', 'const char * eventName, CEventGroup * * out, IUnknown * e);'),
    ],
    'MUSASHI/CAlertableThread.hpp': [
        ('MakeEventGroup(DWORD attributes, DWORD manualReset, DWORD initialState, DWORD eventName, void * * out', 'MakeEventGroup(void * attributes, DWORD manualReset, DWORD initialState, const char * eventName, void * * out'),
        ('AlertCallback)(CAlertableThread * self, DWORD index, DWORD param);', 'AlertCallback)(CAlertableThread * self, DWORD index, void * param);'),
        ('StartThread(void * extra, AlertCallback callback, DWORD param, DWORD flags);', 'StartThread(void * extra, AlertCallback callback, void * param, DWORD flags);'),
        ('DWORD param;                       // 0x1C', 'void * param;                      // 0x1C'),
    ],
    'MUSASHI/EventEntryPoints.cpp': [
        ('MakeEventGroup(DWORD attributes, DWORD manualReset, DWORD initialState, DWORD eventName, IUnknown * * out, IUnknown * outer);', 'MakeEventGroup(void * attributes, DWORD manualReset, DWORD initialState, const char * eventName, IUnknown * * out, IUnknown * outer);'),
        ('MakeEventGroup(DWORD attributes, DWORD manualReset, DWORD initialState, DWORD eventName, IUnknown * * out, IUnknown * outer) {', 'MakeEventGroup(void * attributes, DWORD manualReset, DWORD initialState, const char * eventName, IUnknown * * out, IUnknown * outer) {'),
        ('MakeEvent((void *)attributes, manualReset, initialState, (const char *)eventName);', 'MakeEvent(attributes, manualReset, initialState, eventName);'),
    ],
    'MUSASHI/FileStream.hpp': [
        ('SetLength(DWORD a) = 0;', 'SetLength(ULONGLONG * a) = 0;'),
        ('SetLength(DWORD a);', 'SetLength(ULONGLONG * a);'),
        ('StartAlertableThread(ISyncObject * sync, int (__stdcall * callback)(DWORD, DWORD, CFileStream *), CFileStream * param, DWORD zero, ISyncObject * * out, DWORD zero2);', 'StartAlertableThread(ISyncObject * sync, int (__stdcall * callback)(void *, DWORD, CFileStream *), CFileStream * param, DWORD zero, ISyncObject * * out, IUnknown * zero2);'),
        ('MakeEventGroup(DWORD attributes, DWORD manualReset, DWORD initialState, DWORD eventName, ISyncObject * * out, DWORD e);', 'MakeEventGroup(void * attributes, DWORD manualReset, DWORD initialState, const char * eventName, ISyncObject * * out, IUnknown * e);'),
    ],
    'MUSASHI/FileStream.cpp': [
        ('CFileStream::SetLength(DWORD a) {', 'CFileStream::SetLength(ULONGLONG * a) {'),
        ('SetLength((ULONGLONG *)a);', 'SetLength(a);'),
        ('int __stdcall ReadStep(DWORD a, DWORD b, CFileStream * self) {', 'int __stdcall ReadStep(void * a, DWORD b, CFileStream * self) {'),
    ],
    'MUSASHI/CWave.hpp': [
        ('SetLength(DWORD a) = 0;', 'SetLength(ULONGLONG * a) = 0;'),
        ('SetLength(DWORD a) { if (stream != NULL)', 'SetLength(ULONGLONG * a) { if (stream != NULL)'),
        ('SetLength(DWORD a) { if (reader != NULL)', 'SetLength(ULONGLONG * a) { if (reader != NULL)'),
        ('Open(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e);', 'Open(DWORD a, size_t b, size_t c, DWORD d, DWORD e);'),
        ('OpenWave(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e);', 'OpenWave(DWORD a, size_t b, size_t c, DWORD d, DWORD e);'),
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
        ('	float * keyDataEnd[4];', '	UINT    keyDataEnd[4];'),
    ],
    'JSRF/Files/FileManager.hpp': [
        ('\tDWORD eventFiles[300];', '\tvoid * eventFiles[300];'),
        ('\tDWORD effectFileBuf;', '\tvoid * effectFileBuf;'),
        ('\tFileSectionEntry first; // 0x10\n'
         '};\n',
         '\tFileSectionEntry first; // 0x10\n'
          '};\n'
          "// An entry's data and the next entry. Offsets are from the start of the section.\n"
          'inline void * SectionData(FileSection * section, FileSectionEntry * entry) { return (BYTE *)section + entry->offset; }\n'
          'inline FileSectionEntry * SectionNext(FileSection * section, FileSectionEntry * entry) { return (FileSectionEntry *)((BYTE *)section + entry->next); }\n'),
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
        ('void resolveMissionBinPtrs(MissionBin * mssn);\n',
         'void resolveMissionBinPtrs(MissionBin * mssn);\nMissionBin * WideLoadMission(void * block);   // src/JSRF/Files/WideMission.cpp\n'),
        ('struct EndingEntry;\n',
         'struct DemoEntry;\n'),
        ('\tEndingEntry * entries; // 0x1794',
         '\tDemoEntry * entries; // 0x1794'),
        ('\tEndingEntry * entries; // 0x17D8',
         '\tDemoEntry * entries; // 0x17D8'),
    ],
    'JSRF/Files/IconAndSprNormLoaders.hpp': [
        ('\tDWORD          entryList;  ', '\tCBufferEntryList * entryList;'),
    ],
    'MUSASHI/MGameGL.hpp': [
        ('extern DWORD          g_device;', 'extern D3DDevice *   g_device;'),
        ('SetLightProperty(UINT index, UINT what, DWORD data);', 'SetLightProperty(UINT index, UINT what, size_t data);'),
    ],
    'MUSASHI/MGameGL.cpp': [
        ('extern DWORD g_device;', 'extern D3DDevice * g_device;'),
        ('D3DResource_Register(vertexBuffer, (PVOID)desc->vertexMemory);', 'D3DResource_Register(vertexBuffer, desc->vertexMemory);'),
        ('indexBuffer->Data = desc->indexMemory;', 'indexBuffer->Data = (size_t)desc->indexMemory;'),
        ('(BYTE *)(((DWORD)mem + 0x1F) & 0xFFFFFFE0);\n\t\t\t\tReadBytes((HANDLE)desc->data, aligned, size);\n\t\t\t\tSwizzleLevel((BYTE *)rect', '(BYTE *)(((size_t)mem + 0x1F) & ~(size_t)0x1F);\n\t\t\t\tReadBytes((HANDLE)desc->data, aligned, size);\n\t\t\t\tSwizzleLevel((BYTE *)rect'),
        ('(BYTE *)(((DWORD)mem + 0x1F) & 0xFFFFFFE0);\n\t\t\tReadBytes((HANDLE)desc->data, aligned, size);\n\t\t\tSwizzleLevel((BYTE *)box', '(BYTE *)(((size_t)mem + 0x1F) & ~(size_t)0x1F);\n\t\t\tReadBytes((HANDLE)desc->data, aligned, size);\n\t\t\tSwizzleLevel((BYTE *)box'),
        ('(BYTE *)(((UINT)mem + 0x1F) & 0xFFFFFFE0);', '(BYTE *)(((size_t)mem + 0x1F) & ~(size_t)0x1F);'),
        ('CMGameGL::setTextureOps(UINT stage, DWORD setting) {', 'CMGameGL::setTextureOps(UINT stage, size_t setting) {'),
        ('CMGameGL::SetMaterialPart(int index, UINT what, UINT data) {', 'CMGameGL::SetMaterialPart(int index, UINT what, size_t data) {'),
        ('CMGameGL::CreateVertexShader(DWORD declaration, DWORD * function,', 'CMGameGL::CreateVertexShader(size_t declaration, DWORD * function,'),
        ('CMGameGL::LoadTexture(UINT slot, TextureDesc * desc) {', 'CMGameGL::LoadTexture(size_t slot, TextureDesc * desc) {'),
        ('} else if (slot & 0xFFFF0000) {', '} else if (slot & ~(size_t)0xFFFF) {'),
        ('HRESULT CVertexShader::LoadShader(DWORD declaration, DWORD * function, DWORD mode) {', 'HRESULT CVertexShader::LoadShader(size_t declaration, DWORD * function, DWORD mode) {'),
        ('this->declaration = declaration;\n\tif (declaration & 0xFFFF0000) {', 'this->declaration = (void *)declaration;\n\tif (declaration & ~(size_t)0xFFFF) {'),
        ('this->sub.GetVertexSize(declaration);', 'this->sub.GetVertexSize((DWORD)declaration);'),
        ('if (mode == 1) {\n\t\tDWORD handle = this->declaration;', 'if (mode == 1) {\n\t\tDWORD handle = (DWORD)(size_t)this->declaration;'),
        ('ReadBytes(hFile, mem, size);\n\t\t\t\tDWORD handle = this->declaration;', 'ReadBytes(hFile, mem, size);\n\t\t\t\tDWORD handle = (DWORD)(size_t)this->declaration;'),
        ('DWORD value = this->declaration;\n\t\tif (value & 0xFFFF0000) {', 'size_t value = (size_t)this->declaration;\n\t\tif (value & ~(size_t)0xFFFF) {'),
        ('this->sub.WriteVertexDeclaration(value, declaration,', 'this->sub.WriteVertexDeclaration((DWORD)value, declaration,'),
    ],
    'MUSASHI/GraphicsInitialize.cpp': [
        ('DWORD g_device = 0;', 'D3DDevice * g_device = 0;'),
        ('D3DDevice_AddRef(); return g_device;', 'D3DDevice_AddRef(); return (DWORD)g_device;'),
        ('DWORD __stdcall CMGameGL::GetProperty(UINT type, void * outOrIndex) {', 'size_t __stdcall CMGameGL::GetProperty(UINT type, size_t outOrIndex) {'),
        ('case 0: return (DWORD)g_direct3D;', 'case 0: return (size_t)g_direct3D;'),
        ('D3DDevice_AddRef(); return (DWORD)g_device;', 'D3DDevice_AddRef(); return (size_t)g_device;'),
        ('return (DWORD)surface;\n\tcase 3:', 'return (size_t)surface;\n\tcase 3:'),
        ('return (DWORD)surface;\n\tcase 4:', 'return (size_t)surface;\n\tcase 4:'),
        ('if ((UINT)outOrIndex < g_textureCount) {\n\t\t\tD3DTexture * texture = g_textures[(UINT)outOrIndex];', 'if (outOrIndex < g_textureCount) {\n\t\t\tD3DTexture * texture = g_textures[outOrIndex];'),
        ('return (DWORD)texture;', 'return (size_t)texture;'),
        ('case 5: if (outOrIndex != NULL) *(D3DLIGHT8 *)outOrIndex = g_sceneLighting.light; return (DWORD)&g_sceneLighting.light;', 'case 5: if (outOrIndex != 0) *(D3DLIGHT8 *)outOrIndex = g_sceneLighting.light; return (size_t)&g_sceneLighting.light;'),
        ('case 6: if (outOrIndex != NULL) *(D3DMATERIAL8 *)outOrIndex = *g_material; return (DWORD)g_material;', 'case 6: if (outOrIndex != 0) *(D3DMATERIAL8 *)outOrIndex = *g_material; return (size_t)g_material;'),
        ('case 7: if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction; return (DWORD)&g_sceneLighting.direction;', 'case 7: if (outOrIndex != 0) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction; return (size_t)&g_sceneLighting.direction;'),
        ('case 8: if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector; return (DWORD)&g_sceneLighting.halfVector;', 'case 8: if (outOrIndex != 0) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector; return (size_t)&g_sceneLighting.halfVector;'),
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
    'JSRF/Mission/TalkCharLive.cpp': [
        ('g_lpActMan->SetGlobal((eGLOBAL)(j + eGLOBAL_PLAYERSTART_BASE), (DWORD)&this->records[i]);',
         'g_lpActMan->SetGlobalPointer((eGLOBAL)(j + eGLOBAL_PLAYERSTART_BASE), &this->records[i]);'),
    ],
    # the state hash only notes whether a pointer global is set
    'JSRF/Player/Pickups.cpp': [
        ('		DWORD value = g_lpActMan->GetGlobal((eGLOBAL)g);',
         '		DWORD value = g_lpActMan->GetGlobalPointer((eGLOBAL)g) ? 1 : g_lpActMan->GetGlobal((eGLOBAL)g);'),
    ],
    # CRI keeps pointers in integers
    'CRI/adx_baif.c': [
        ('data = (Uint8 *)ofst + (Uint32)p;', 'data = p + ofst;'),
    ],
    # the ring's handle is a pointer. Entries stay 16 bytes.
    'CRI/adx_fs.c': [
        ('	Sint32 a;\n	Sint32 b;\n	Sint32 c;\n} ADXF_HSTRY;', '	void *a;\n	Sint32 b;\n	Sint32 c;\n} ADXF_HSTRY;'),
        ('void adxf_SetCmdHstry(Sint32 cmd, Sint32 phase, Sint32 a, Sint32 b, Sint32 c)', 'void adxf_SetCmdHstry(Sint32 cmd, Sint32 phase, void *a, Sint32 b, Sint32 c)'),
        ('adxf_SetCmdHstry(5, 0, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(5, 0, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(5, 1, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(5, 1, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(3, 0, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(3, 0, adxf, -1, -1);'),
        ('adxf_SetCmdHstry(3, 1, (Sint32)adxf, -1, -1);', 'adxf_SetCmdHstry(3, 1, adxf, -1, -1);'),
    ],
    'CRI/adxf_ini.c': [
        ('	Sint32 a;\n	Sint32 b;\n	Sint32 c;\n} ADXF_HSTRY;', '	void *a;\n	Sint32 b;\n	Sint32 c;\n} ADXF_HSTRY;'),
    ],
    # function pointers and their objects, which are the first argument
    'CRI/adx_sjd.c': [
        ('n = ADXPD_GetNumBlk(sjd->adxb);', 'n = sjd->adxb->smplblk;   // the accessor ADXPD_GetNumBlk is folded with the decoder'+chr(39)+'s own in the original, both read +0x10'),
        ('return ADXPD_GetNumBlk(sjd->adxb);', 'return sjd->adxb->smplblk;   // +0x10, like ADXPD_GetNumBlk'),
        ('typedef struct {\n	Sint8 used;\n	Sint8 stat;\n	Sint8 maxNch;',
         'typedef void (*ADXSJD_TRAPFUNC)(void *obj);\ntypedef void (*ADXSJD_FLTFUNC)(void *obj, Sint32 ch, Sint8 *data, Sint32 len);\n\ntypedef struct {\n	Sint8 used;\n	Sint8 stat;\n	Sint8 maxNch;'),
        ('	// Layout: stand-in (the trap and filter callbacks are kept as Sint32 words and cast to function types at each call)\n	Sint32 trapFunc;\n	Sint32 trapObj;\n	Sint32 fltFunc[2];',
         '	ADXSJD_TRAPFUNC trapFunc;\n	void *trapObj;\n	ADXSJD_FLTFUNC fltFunc;\n	void *fltObj_MAYBE;'),
        ('extern Sint32 ADXB_GetPcmBuf(ADXB_OBJ *adxb);', 'extern Sint8 *ADXB_GetPcmBuf(ADXB_OBJ *adxb);'),
        ('extern void ADXB_EntryGetWrFunc(ADXB_OBJ *adxb, Sint32 (*func)(ADX_SJD *, Sint32 *, Sint32 *, Sint32 *), ADX_SJD *obj);',
         'extern void ADXB_EntryGetWrFunc(ADXB_OBJ *adxb, Sint8 *(*func)(ADX_SJD *, Sint32 *, Sint32 *, Sint32 *), ADX_SJD *obj);'),
        ('Sint32 adxsjd_get_wr(ADX_SJD *sjd, Sint32 *p, Sint32 *n, Sint32 *total)', 'Sint8 *adxsjd_get_wr(ADX_SJD *sjd, Sint32 *p, Sint32 *n, Sint32 *total)'),
        ('		if (sjd->fltFunc[0] != 0)\n			((void (*)(Sint32, Sint32, Sint8 *, Sint32))sjd->fltFunc[0])(sjd->fltFunc[1], i, x.data, x.len);',
         '		if (sjd->fltFunc != 0)\n			sjd->fltFunc(sjd->fltObj_MAYBE, i, x.data, x.len);'),
        ('sjd->trapFunc != 0)\n		((void (*)(Sint32))sjd->trapFunc)(sjd->trapObj);', 'sjd->trapFunc != 0)\n		sjd->trapFunc(sjd->trapObj);'),
        ('void ADXSJD_EntryTrapFunc(ADX_SJD *sjd, Sint32 func, Sint32 obj)', 'void ADXSJD_EntryTrapFunc(ADX_SJD *sjd, void (*func)(void *obj), void *obj)'),
        ('	sjd->fltFunc[0] = 0;\n	sjd->fltFunc[1] = 0;', '	sjd->fltFunc = 0;\n	sjd->fltObj_MAYBE = 0;'),
    ],
    'CRI/adx_tlk.c': [
        ('wk = (Sint8 *)(((Uint32)work + 63) & 0xffffffc0);', 'wk = (Sint8 *)(((P32_SIZE)work + 63) & ~(P32_SIZE)63);'),
        ('remain = worksize - ((Sint32)wk - (Sint32)work);', 'remain = worksize - (Sint32)(wk - (Sint8 *)work);'),
    ],
    # address of the work directory string
    'CRI/adx_tlk2.c': [
        ('void ADXXB_SetupDvdFs(Sint32 *sprmd)', 'void ADXXB_SetupDvdFs(char **sprmd)'),
    ],
    'JSRF/Sound/MusicAndVoiceLines.hpp': [
        ('extern "C" void ADXXB_SetupDvdFs(UINT * sprmd);', 'extern "C" void ADXXB_SetupDvdFs(char ** sprmd);'),
        ('ADXM_SetupThrd(int tprm);', 'ADXM_SetupThrd(void * tprm);'),
    ],
    'CRI/adx_xb.c': [
        ('void ADXXB_SetupSound(Sint32 ds)', 'void ADXXB_SetupSound(void *ds)'),
    ],
    'CRI/cri_ext.h': [
        ('extern Sint32 cvFsAddDev(const char *name, void (*func)(), void *arg);', 'extern void cvFsAddDev(char *name, void *(*func)(void), void *arg);'),
        ('extern void cvFsSetDefDev(const char *name);', 'extern void cvFsSetDefDev(char *name);'),
        ('extern void mfCiGetInterface();\nextern void wxCiGetInterface();', 'extern void *mfCiGetInterface(void);\nextern void *wxCiGetInterface(void);'),
        ('extern void wxCiSetRootDir(Sint32 buf);', 'extern void wxCiSetRootDir(char *s);'),
        ('extern void mwRnaSetupSnd(Sint32 a, Sint32 b);', 'struct MWRNA_LIB_IF;\nextern void mwRnaSetupSnd(struct MWRNA_LIB_IF *iface, void *arg);'),
    ],
    # read buffers are pointers
    'CRI/cri_cvfs.c': [
        ('	Sint32 (*reqrd)(void *obj, Sint32 a, Sint32 b);', '	Sint32 (*reqrd)(void *obj, Sint32 nsct, void *buf);'),
        ('Sint32 cvFsReqRd(CVFS_HANDLE *h, Sint32 a, Sint32 b)', 'Sint32 cvFsReqRd(CVFS_HANDLE *h, Sint32 nsct, void *buf)'),
        ('ret = h->vtbl->reqrd(h->obj, a, b);', 'ret = h->vtbl->reqrd(h->obj, nsct, buf);'),
        ('void cvFsAddDev(const char *name, CVFS_DEVIF *(*func)(void), void *unused)', 'void cvFsAddDev(char *name, CVFS_DEVIF *(*func)(void), void *unused)'),
    ],
    'CRI/adx_stmc.c': [
        ('extern Sint32 cvFsReqRd(void *fh, Sint32 nsect, Sint8 *buf);', 'extern Sint32 cvFsReqRd(void *fh, Sint32 nsect, void *buf);'),
    ],
    'CRI/adx_rnas.c': [
        ('extern void mwRnaSetStmHdInfo(ADXRNA rna, Sint32 b, Sint32 *out);', 'extern void mwRnaSetStmHdInfo(ADXRNA rna, void *b, Sint32 *out);'),
        ('Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, Sint32 b)', 'Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, void *b)'),
    ],
    'CRI/lsc.c': [
        ('extern void LSC_CallErrFunc(const char *msg, ...);', 'extern void LSC_CallErrFunc(const char *msg, ...);\nextern void ADXSTM_Close(void *stm);'),
        ('extern void LSC_EntryErrFunc(void *func, void *obj);', 'extern void LSC_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);'),
    ],
    'CRI/mw_rna.c': [
        ('	void (*setExPrm)(void *drv, Sint32 a, Sint32 b, Sint32 c);', '	void (*setExPrm)(void *drv, Sint32 a, void *b, Sint32 c);'),
        ('mwg_sndlib_vtbl = &mwg_dmylib_vtbl;', 'mwg_sndlib_vtbl = (struct MWRNA_LIB_IF *)mwg_dmylib_vtbl;'),
        ('extern void mwRnaErrEntryFunc(Sint32 a, Sint32 b);', 'extern void mwRnaErrEntryFunc(void (*func)(void *obj, Char8 *msg), void *obj);'),
        ('void mwRnaSetStmHdInfo(MWRNA *mwrna, Sint32 a, Sint32 *b)', 'void mwRnaSetStmHdInfo(MWRNA *mwrna, void *a, Sint32 *b)'),
        ('	Sint32 i;\n	Sint32 buf;\n	if (n < rna->bufSize - rna->flshPos)', '	Sint32 i;\n	P32_SIZE buf;\n	if (n < rna->bufSize - rna->flshPos)'),
        ('buf = (Sint32)mwg_rna_zero_adpcm;', 'buf = (P32_SIZE)mwg_rna_zero_adpcm;'),
        ('buf = (Sint32)mwg_rna_zero;', 'buf = (P32_SIZE)mwg_rna_zero;'),
        ('buf = (buf + 0x20) & ~0x1f;', 'buf = (buf + 0x20) & ~(P32_SIZE)0x1f;'),
    ],
    'CRI/mw_snd.c': [
        ('	// Layout: stand-in (the locked pointer is kept as a Sint32 word)\n	Sint32 bufPtr;', '	void *bufPtr;'),
        ('	void *buf = 0;\n	WAVEFORMATEX wfx;', '	LPDIRECTSOUNDBUFFER buf = 0;\n	WAVEFORMATEX wfx;'),
        ('	Sint64 t0, t1;\n	Uint32 status;', '	Sint64 t0, t1;\n	DWORD status;'),
        ('	void *p1, *p2;\n	Uint32 len1, len2;\n	if (IDirectSoundBuffer_Lock(', '	void *p1, *p2;\n	DWORD len1, len2;\n	if (IDirectSoundBuffer_Lock('),
        ('h->bufPtr = (Sint32)p1;', 'h->bufPtr = p1;'),
        ('	Uint32 play, write;', '	DWORD play, write;'),
        ('	void *p1, *p2;\n	Uint32 len1, len2;\n	void *dsb;', '	void *p1, *p2;\n	DWORD len1, len2;\n	void *dsb;'),
    ],
    # TalkEventFile must match FileManager's TalkEventNode (EffectAndStageObjFiles.hpp): 0x5C has ten pointers, lineCounts and
    # lineWaits
    'JSRF/Mission/CTalkEvent.hpp': [
        ('	DWORD               lineUnused[10];   // 0x5C',
         '	UINT *              lineUnused[10];   // 0x5C, the node\'s lineCounts and lineWaits'),
        # a CameraAnim, whose length is after a pointer
        ('struct TalkEventAnim {\n\tDWORD headerUnused;', 'struct TalkEventAnim {\n\tvoid * path;'),
    ],
    'JSRF/Files/TalkEventFiles.cpp': [
        ('RelocateCameraMotion((*link)->anims[i]);',
         '(*link)->anims[i] = (BYTE *)WideLoadCamera((const CameraDisc *)(*link)->anims[i]);'),
    ],
    'JSRF/Hud/Timer.hpp': [
        ('void  __stdcall RelocateCameraMotion(void * data);',
         'void  __stdcall RelocateCameraMotion(void * data);\n#include "../Files/WideFiles.hpp"'),
    ],
    'JSRF/Menu/CUncoveredPauseMenu.hpp': [
        ('// One entry of the demo file (0x1C bytes)\nstruct DemoEntry {\n\tUINT  frames;      // 0x00\n\tDWORD globals[4];  // 0x04, globals 0x14D-0x150\n\tvoid * cameraEntries;\n\tDWORD cameraCount;\n};\n',
         '#include "../Files/WideDemo.hpp"   // DemoEntry, DemoCamEntry\n\n'),
        ('// Animation of the camera of an entry (read by SampleCameraAnim)\nstruct DemoCamKeys {\n\tDWORD unused_0x00;\n\tUINT  count;        // 0x04, number of frames\n};\n// One entry of the camera path (0x30 bytes), see CDemoCamera::Exec0Default\nstruct DemoCamEntry {\n\tUINT             frames;   // 0x00, frames to stay on this entry\n\tUINT             flags;    // 0x04\n\tUINT             mode;     // 0x08, below 4: attached to that player\n\tDemoCamKeys * keys;    // 0x0C, animation of the camera, or NULL\n\tD3DVECTOR        eye;      // 0x10\n\tD3DVECTOR        target;   // 0x1C\n\tDWORD            fov;              // 0x28\n\tDWORD            roll;        // 0x2C\n};\n\n',
         ''),
    ],
    'MUSASHI/CollisionPlane.hpp': [
        # the triangle's second and third corners are pointers. The structure stays 0x30 bytes.
        ('	void *    cornerB;      // second and third point (MakeTriangle)\n	void *    cornerC;\n	DWORD     pad_0x28[2];',
         '	union {\n		struct {\n			float * cornerB;   // second and third corners (MakeTriangle)\n			float * cornerC;\n		};\n		DWORD reserved_0x20[4];   // two 8-byte pointers\n	};'),
    ],
}
