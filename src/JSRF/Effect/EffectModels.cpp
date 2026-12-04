/* JSRF Decompilation: JSRF/Effect/EffectModels.cpp
Effect-file copy and model creation helpers, 0x36880-0x36AEF. The model builder's
EH block is distinct from the following object's EH block at 0x1870D6.
*/
#include <string.h>
#include "EffectView.hpp"
#include "../Core/CTextureSlots.hpp"

// Address: 0x00036880
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Copies each fixed-size record, allocating the linked successors.
FileSection * CopyEffectRecords(FileSection * file, EffectRecord * record) {
	file = (FileSection *)((DWORD *)file + 1);
	UINT count = *(UINT *)file;
	file = (FileSection *)((DWORD *)file + 1);
	for (UINT i = 0; i < count; i++) {
		file = (FileSection *)((DWORD *)file + 1);
		memcpy(record, file, 0x66C);
		file = (FileSection *)((BYTE *)file + 0x66C);
		if (i < count - 1) {
			record->next = (EffectRecord *)operator new(0x66C);
			record = record->next;
		}
	}
	return file;
}

// Address: 0x00036900
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Assigns the texture of each section to the records referring to its index.
void AssignEffectTextures(EffectRecord * records, FileSection * file) {
	file = (FileSection *)((BYTE *)file + 0x10);
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		FileSectionEntry * previous = entry;
		entry = (FileSectionEntry *)((BYTE *)entry + 0x10);
		for (EffectRecord * p = records; p != NULL; p = p->next) {
			if (p->textureIndex == i) p->texture = g_textureSlots.ParseTexture((BYTE *)entry);
		}
		entry = (FileSectionEntry *)((BYTE *)file + previous->next);
	}
}

// Address: 0x00036970
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Creates the Progress model for records that refer to each model section.
// Each section is a 0x10-byte entry, a 0x10-byte model header and the nodes: the
// cursor itself is stepped to the nodes (entry += 2; VC7 then keeps one register
// for both, as the original). The `|= 2` written in both arms is merged back by VC7
// after the load of textured_MAYBE, which gives the original's order (written once
// before the if, the test folds into cmp [mem] and the flag store comes first).
void CreateEffectModels(EffectRecord * records, FileSection * file) {
	file = (FileSection *)((BYTE *)file + 0x10);
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		FileSectionEntry * previous = entry;
		entry += 2;
		RelocateModels(entry - 1, entry);
		for (EffectRecord * p = records; p != NULL; p = p->next) {
			if (p->modelIndex == i) {
				Progress * model = new Progress;
				p->model = model;
				model->stage1Colour.y = 0.25f;
				model->stage1Colour.x = 0.25f;
				model->stage1Colour.w = 0.0f;
				model->stage1Colour.z = 0.0f;
				if (p->textured_MAYBE == 0) {
					model->flags |= 2;
					model->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
					if (model->secondMesh != NULL) {
						model->drawMode = 3;
						model->shaderIndex = 1;
					} else {
						model->drawMode = 0;
					}
				} else {
					model->flags |= 2;
					if (p->secondBuffer_MAYBE == 1) {
						model->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
					} else {
						model->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
					}
					model->stage1Key = TextureKeyForKind(0);
					if (model->secondMesh != NULL) {
						model->drawMode = 4;
						model->shaderIndex = 1;
					} else {
						model->drawMode = 1;
					}
				}
			}
		}
		entry = (FileSectionEntry *)((BYTE *)file + previous->next);
	}
}
