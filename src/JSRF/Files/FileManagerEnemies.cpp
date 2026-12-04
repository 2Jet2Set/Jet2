/* JSRF Decompilation: JSRF/Files/FileManagerEnemies.cpp
The enemy files of FileManager (init, check, get and read) with the tables of the enemies. In the image the
enemy names come out right behind CacheCarEndingFiles's ending paths and ahead of the enemy paths, as an object's
own data comes out ahead of its functions' constants. readEnemy calls SetHorizontalNormals, which follows it in the
image though readEnemy is not held back: so freeEnemy and the initializers are the next object's.
*/
#include "FileTypeReaders.hpp"
#include "../Event/ActSequence.hpp"
#include "../Core/CTextureSlots.hpp"

// Layout: stand-in (the enemy records are a DWORD array viewed as records through a cast)
#define ENEMIES ((PeopleRecord *)this->enemyRecords)

#define ENEMY_FLAGS (((EnemyReader *)&this->enemyReader[0])->modelFlags)

// Address: 0x00027CD0
// Status: matching
// Quality: stand-in (the first test through a BOOL local and the 0x2000 case written out as a third copy of the first branch, for the argument registers)
// VC7 gives a static function register arguments, chosen from its body: the original takes the
// flags in eax and the Progress in ecx. That needs the test of 0x41 through a BOOL local and the
// 0x2000 case written out as a third copy of the first branch (with `result = 4` before the
// stores); one `0x41 || 0x2000` test swaps the registers.
// The texture stage 1 operation of a model from the flags of its record.
static UINT ChooseStage1Operation(UINT flags, Progress * progress) {
	UINT result;
	BOOL first = (flags & 0x41) != 0;
	if (first) {
		if ((flags & 0x800) != 0) {
			result = 5;
		} else if ((flags & 0x200) != 0) {
			result = 3;
		} else {
			progress->stage1Colour.y = progress->stage1Colour.x = 0.25f;
			progress->stage1Colour.z = progress->stage1Colour.w = 0.0f;
			result = 4;
		}
	} else if ((flags & 0x2000) == 0) {
		if ((flags & 0x800) != 0) {
			result = 2;
		} else if ((flags & 0x200) != 0) {
			result = 0;
		} else {
			progress->stage1Colour.y = progress->stage1Colour.x = 0.25f;
			progress->stage1Colour.z = progress->stage1Colour.w = 0.0f;
			result = 1;
		}
	} else {
		if ((flags & 0x800) != 0) {
			result = 5;
		} else if ((flags & 0x200) != 0) {
			result = 3;
		} else {
			result = 4;
			progress->stage1Colour.y = progress->stage1Colour.x = 0.25f;
			progress->stage1Colour.z = progress->stage1Colour.w = 0.0f;
		}
	}
	return result;
}

// Address: 0x00027D40
// Status: matching
// Quality: stand-in (the reader is a byte member viewed as a struct through a cast, and the state written as the mask arithmetic of a compiled conditional)
// Starts the read of an enemy: the table of initializers prepares it (its
// sections are read by the loaders that follow).
BOOL FileManager::initEnemy(UINT id) {
	EnemyReader & reader = *(EnemyReader *)&this->enemyReader[0];
	reader.enemyId = id;
	reader.state = (g_EnemySoundFileMap[id] != -1) - 1 & 2;
	(this->*enemyInitializers[id])();
	return TRUE;
}

// Address: 0x00027D70
// Status: matching
// Quality: stand-in (the enemy records are a DWORD array viewed as records through a cast)
BOOL FileManager::checkEnemy(UINT id) {
	return ENEMIES[id].present;
}

// Address: 0x00027D90
// Status: matching
// Quality: stand-in (the enemy records are a DWORD array viewed as records through a cast)
void * FileManager::getEnemy(UINT id, UINT y, UINT z) {
	if (ENEMIES[id].present != 0) {
		return &ENEMIES[id];
	}
	return NULL;
}

// Address: 0x00027DC0
// Status: matching
// Quality: stand-in (the record reached at the raw offset this + id * 0x30 + 0x278, and the reader through a cast over a byte member)
// Each section loop counts with its own variable declared in its for statement (i, j, k):
// VC7 then keeps the 0 of the whole function in ebp (the outer count test, the switch, the
// count tests and NULL stores of every case, and case 0's compares after operator new) and
// gives the counters of cases 2 and 1 that register, so the zero is set again at the top of
// the section loop. One i declared in the section loop and counted by do/while loops (the
// earlier form) gives i its own register and the immediates in case 0.
// The mov ebx, edi; add edi, 0x10 pair (section copied out of the register that becomes the
// entry) is `item = (FileSectionEntry *)(file + offset); section = (FileSection *)item++;`.
// Reads the sections of the enemy's .bin file (sections of the file at 0, 1 and 2) into
// its record: the first section's entries are kept as they are, those of the second are
// relocated by RelocateEntries, the third's by the collision manager.
void FileManager::ReadEnemySections(void * file) {
	PeopleRecord * record = (PeopleRecord *)((BYTE *)this + ((EnemyReader *)&this->enemyReader[0])->enemyId * 0x30 + 0x278);
	FileSectionEntry * entry = &((FileSection *)file)->first;
	UINT n = 0;
	UINT count;
	if (((FileSection *)file)->count > 0) {
		do {
			FileSectionEntry * item = (FileSectionEntry *)((BYTE *)file + entry->offset);
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
			FileSection * section = (FileSection *)item++;
			switch (n) {
			case 2:
				count = section->count;
				record->extraCount_MAYBE = count;
				if (count > 0) {
					record->extras_MAYBE = (void **)operator new(count * 4);
					for (UINT i = 0; i < record->extraCount_MAYBE; i++) {
						if (item->size > 0) {
							record->extras_MAYBE[i] = (BYTE *)section + item->offset;
							g_collisionManager.RelocateTree((RelocNode *)record->extras_MAYBE[i], (int)record->extras_MAYBE[i]);
						} else {
							record->extras_MAYBE[i] = NULL;
						}
						item = (FileSectionEntry *)((BYTE *)section + item->next);
					}
				} else {
					record->extras_MAYBE = NULL;
				}
				break;
			case 0:
				count = section->count;
				record->modelDataCount = count;
				if (count > 0) {
					record->modelData = (UINT **)operator new(count << 2);
					for (UINT j = 0; j < record->modelDataCount; j++) {
						if (item->size > 0) {
							record->modelData[j] = (UINT *)((BYTE *)section + item->offset);
						} else {
							record->modelData[j] = NULL;
						}
						item = (FileSectionEntry *)((BYTE *)section + item->next);
					}
				} else {
					record->modelData = NULL;
				}
				break;
			case 1:
				count = section->count;
				record->animationCount = count;
				if (count > 0) {
					record->animations = (void **)operator new(count << 2);
					for (UINT k = 0; k < record->animationCount; k++) {
						if (item->size > 0) {
							record->animations[k] = (BYTE *)section + item->offset;
							RelocateEntries(record->animations[k]);
						} else {
							record->animations[k] = NULL;
						}
						item = (FileSectionEntry *)((BYTE *)section + item->next);
					}
				} else {
					record->animations = NULL;
				}
				break;
			}
			n++;
		} while (n < ((FileSection *)file)->count);
	}
}

// Address: 0x00027F70
// Status: matching
// Quality: stand-in (the record reached at the raw offset this + id * 0x30 + 0x278, the reader through a cast over a byte member, and one flag byte read through a BYTE cast)
// One section pointer serves both sections (`section = (BYTE *)item++;`, see ReadEnemySections):
// the model section then shares the texture section's stack slot as in the original. The
// texture keys are `new DWORD[count]`: with operator new(count * 4) VC7 loads the file into
// eax before the pushes and keeps the count in edx; the array new gives the original's
// prologue (file in ecx, modelsOffsetOffset read first) and registers.
// The texture loop is a plain for with i uninitialized before it: that is what keeps the zero in ebx for the count test and the
// NULL store of the else.
// Reads the textures and the models of an enemy's model file into its record. The
// class of each model follows the flags of the enemy (modelFlags): the skinned model
// (8), the larger model (0x10), the two shader models (0x40 and 0x2000) or the plain
// Progress, and the flags set what they draw.
void FileManager::ReadEnemyModels(void * file) {
	EnemyModelFile * header = (EnemyModelFile *)file;
	FileSectionEntry * item = (FileSectionEntry *)((BYTE *)file + header->texturesOffset);
	PeopleRecord * record = (PeopleRecord *)((BYTE *)this + ((EnemyReader *)&this->enemyReader[0])->enemyId * 0x30 + 0x278);
	UINT i;
	BYTE * section = (BYTE *)item++;
	UINT f;
	UINT count = ((FileSection *)section)->count;
	UINT * modelsOffset = (UINT *)((BYTE *)file + header->modelsOffsetOffset);
	record->textureCount = count;
	if (count > 0) {
		record->textureKeys = new DWORD[count];
		for (i = 0; i < record->textureCount; i++) {
			if (item->size > 0) {
				record->textureKeys[i] = g_textureSlots.ParseTexture(section + item->offset);
			} else {
				record->textureKeys[i] = (DWORD)-1;
			}
			item = (FileSectionEntry *)(section + item->next);
		}
	} else {
		record->textureKeys = NULL;
	}
	item = (FileSectionEntry *)((BYTE *)file + *modelsOffset);
	section = (BYTE *)item++;
	count = ((FileSection *)section)->count;
	record->modelCount = count;
	if (count > 0) {
		record->models = (Progress **)operator new(count << 2);
		i = 0;
		if (record->modelCount > 0) {
			do {
				if (item->size > 0) {
					void * data = section + item->offset + 0x10;
					RelocateModels(section + item->offset, data);
					if ((ENEMY_FLAGS[i] & 8) != 0) {
						CSkinProgress * skin = new CSkinProgress;
						skin->flags &= ~2;
						skin->flags |= (ENEMY_FLAGS[i] & 1) << 1;
						skin->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						record->models[i] = skin;
					} else if ((ENEMY_FLAGS[i] & 0x10) != 0) {
						CGizaProgress_MAYBE * big = new CGizaProgress_MAYBE;
						big->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						record->models[i] = big;
					} else if ((ENEMY_FLAGS[i] & 0x40) != 0) {
						CLayeredProgress_MAYBE * shaded = new CLayeredProgress_MAYBE;
						shaded->flags &= ~4;
						shaded->flags |= ENEMY_FLAGS[i] & 4;
						f = ENEMY_FLAGS[i];
						if (!((BYTE)f & 0x80)) {
							f = f >> 8 & 1;
						} else {
							f = (f & 0x100 | 0x200) >> 8;
						}
						shaded->shaderIndex = f;
						shaded->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						shaded->drawMode = ChooseStage1Operation(ENEMY_FLAGS[i], shaded);
						shaded->stage23Key = 0x102;
						record->models[i] = shaded;
					} else if ((ENEMY_FLAGS[i] & 0x2000) != 0) {
						CWeightedProgress_MAYBE * shaded = new CWeightedProgress_MAYBE;
						shaded->flags &= ~4;
						shaded->flags |= ENEMY_FLAGS[i] & 4;
						f = ENEMY_FLAGS[i];
						if (!((BYTE)f & 0x80)) {
							f = f >> 8 & 1;
						} else {
							f = (f & 0x100 | 0x200) >> 8;
						}
						shaded->shaderIndex = f;
						shaded->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						shaded->drawMode = ChooseStage1Operation(ENEMY_FLAGS[i], shaded);
						shaded->stage2Key = 0x102;
						record->models[i] = shaded;
					} else {
						record->models[i] = new Progress;
						record->models[i]->flags &= ~2;
						record->models[i]->flags |= (ENEMY_FLAGS[i] & 1) << 1;
						record->models[i]->flags &= ~4;
						record->models[i]->flags |= ENEMY_FLAGS[i] & 4;
						f = ENEMY_FLAGS[i];
						if (!((BYTE)f & 0x80)) {
							f = f >> 8 & 1;
						} else {
							f = (f & 0x100 | 0x200) >> 8;
						}
						record->models[i]->shaderIndex = f;
						record->models[i]->flags &= ~0x40;
						record->models[i]->flags |= ENEMY_FLAGS[i] >> 9 & 0x40;
						record->models[i]->flags &= ~0x10;
						record->models[i]->flags |= (ENEMY_FLAGS[i] & 2) << 3;
						record->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						record->models[i]->drawMode = ChooseStage1Operation(ENEMY_FLAGS[i], record->models[i]);
					}
					record->models[i]->flags &= ~0x80;
					record->models[i]->flags |= ENEMY_FLAGS[i] >> 1 & 0x80;
					record->models[i]->flags &= ~8;
					record->models[i]->flags |= ENEMY_FLAGS[i] >> 0xB & 8;
					record->models[i]->flags &= ~0x10;
					record->models[i]->flags |= (ENEMY_FLAGS[i] & 2) << 3;
					if (!(((BYTE *)&ENEMY_FLAGS[i])[2] & 1)) {
						record->models[i]->stage1Key = TextureKeyForKind(0);
					} else {
						record->models[i]->stage1Key = TextureKeyForKind(1);
					}
					record->models[i]->flags &= ~1;
					record->models[i]->flags |= ENEMY_FLAGS[i] >> 0xC & 1;
				} else {
					record->models[i] = NULL;
				}
				item = (FileSectionEntry *)(section + item->next);
				i++;
			} while (i < record->modelCount);
		}
	} else {
		record->models = NULL;
	}
}

// Address: 0x00028500
// Status: matching
// Quality: stand-in (the record frame computed back from the reader's address by the raw offset 0x6F8, and the reader through a cast over a byte member)
// The record's frame (this + id * 0x30, the table offset 0x278 kept in each field access) is
// computed from the reader's address (this + 0x6F8): only that form gives the original's
// prologue (lea ecx; shl ecx, 4; lea edi, [ecx+esi] before the state load) and its register
// choices in every case. Built from `this` it loads the state first and shifts every
// temporary; pointing at the record itself folds 0x278 out of the field offsets.
// Reads the files of an enemy, one step per call: the sound effects (g_enemyEffectFiles
// holds the index of its sound bank, -1 for none; two files), then
// D:\Media\Enemy\<name>.dat (the models) and .bin (the collision and the tables).
// Returns 1 when everything is read. The enemy with the id 12 also normalizes the
// directions of a light through SetHorizontalNormals.
BOOL FileManager::readEnemy() {
	char path[256];
	EnemyReader & reader = *(EnemyReader *)&this->enemyReader[0];
	UINT id = reader.enemyId;
	EnemyRecordFrame * record = (EnemyRecordFrame *)((BYTE *)&reader + id * 0x30 - 0x6F8);
	switch (reader.state) {
	case 0:
		if (this->BeginReadFromPath(makeSoundEffectFilepath(g_EnemySoundFileMap[id]), &reader.file)) {
			reader.state = 1;
		}
		break;
	case 1:
		if (this->CacheHeldFile()) {
			AddWavInfo(g_EnemySoundFileMap[reader.enemyId], reader.file);
			virtualFree(reader.file);
			reader.state = 2;
			return FALSE;
		}
		break;
	case 2:
		if (g_enemyEffectFiles[id] == -1) {
			reader.state = 6;
			return FALSE;
		}
		if (this->BeginReadFromPath(EffectFilePath(g_enemyEffectFiles[id], 0), &reader.file)) {
			reader.state = 3;
			return FALSE;
		}
		break;
	case 3:
		if (this->CacheHeldFile()) {
			LoadEffects(g_enemyEffectFiles[reader.enemyId], &reader.file);
			reader.state = 4;
			return FALSE;
		}
		break;
	case 4:
		if (this->BeginReadFromPath(EffectFilePath(g_enemyEffectFiles[id], 1), &reader.file)) {
			reader.state = 5;
			return FALSE;
		}
		break;
	case 5:
		if (this->CacheHeldFile()) {
			RetainEffectBin(g_enemyEffectFiles[reader.enemyId], &reader.file);
			reader.state = 6;
			return FALSE;
		}
		break;
	case 6:
		if (record->record.present == 0) {
			wsprintf(path, "D:\\Media\\Enemy\\%s.dat", enemyFilenames[id]);
			if (!this->BeginReadFromPath(path, &reader.file)) {
				break;
			}
			reader.state = 7;
		} else {
			return TRUE;
		}
	case 7:
		if (!this->CacheHeldFile()) {
			break;
		}
		this->ReadEnemyModels(reader.file);
		virtualFree(reader.file);
		reader.file = NULL;
		reader.state = 8;
	case 8:
		wsprintf(path, "D:\\Media\\Enemy\\%s.bin", enemyFilenames[reader.enemyId]);
		if (!this->BeginReadFromPath(path, &record->record.file)) {
			break;
		}
		reader.state = 9;
	case 9:
		if (!this->CacheHeldFile()) {
			break;
		}
		this->ReadEnemySections(record->record.file);
		reader.state = 10;
	case 10:
		for (UINT i = 0; i < record->record.modelCount; i++) {
			if (i < record->record.modelDataCount) {
				record->record.models[i]->partTextures = (UINT *)record->record.modelData[i];
			} else {
				record->record.models[i]->partTextures = NULL;
			}
		}
		if (reader.enemyId == 12) {
			this->SetHorizontalNormals();
		}
		record->record.present = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x001EC310
char * enemyFilenames[24] = {
	"Keikan",
	"Hayashi",
	"Patcar",
	"Zako",
	"Armed",
	"Kigurumi",
	"Heli",
	"Harrier",
	"Tank",
	"Benz",
	"Fire",
	"Arm",
	"Robo",
	"Train",
	0,
	"Noise",
	"Light",
	"Barricad",
	"Effect",
	"Akumu",
	"LastStage",
	"Tower",
	"Switch",
	"Manikin"
};


// Address: 0x001EC370
EnemyInitializer enemyInitializers[24] = {
	&FileManager::SetKeikanModelFlags,
	&FileManager::SetHayashiModelFlags,
	&FileManager::SetPatcarModelFlags,
	&FileManager::SetZakoModelFlags,
	&FileManager::SetArmedModelFlags,
	&FileManager::SetKigurumiModelFlags,
	&FileManager::SetHeliModelFlags,
	&FileManager::SetHarrierModelFlags,
	&FileManager::SetTankModelFlags,
	&FileManager::SetBenzModelFlags,
	&FileManager::SetFireModelFlags,
	&FileManager::SetArmModelFlags,
	&FileManager::SetRoboModelFlags,
	&FileManager::SetTrainModelFlags,
	0,
	&FileManager::SetNoiseModelFlags,
	&FileManager::SetLightModelFlags,
	&FileManager::SetBarricadModelFlags,
	&FileManager::SetEffectModelFlags,
	&FileManager::SetAkumuModelFlags,
	&FileManager::SetLastStageModelFlags,
	&FileManager::SetTowerModelFlags,
	&FileManager::SetSwitchModelFlags,
	&FileManager::SetManikinModelFlags
};

// Address: 0x001EC3D0
int g_EnemySoundFileMap[24] = {
	0x23, 0x25, 0x28, 0x27, 0x23, 0x27, 0x29, 0x2a,
	0x2b, 0x28, 0x2e, 0x2f, 0x2c, 0x30, -1, 0x2d,
	0x24, 0x22, 0x22, 0x31, -1, -1, -1, -1
};


// Address: 0x001EC430
int g_enemyEffectFiles[24] = { 7, 0xd, 0xc, 7, 8, 8, 9, 0x12, 0xa, 0x13, 0x14, 0x15, 0xe, 0x16, -1, 0x10, 0xb, 0xf, 0x11, 0x17, -1, -1, 0x18, 0 };


extern CDrawFactory * g_drawFactory;
