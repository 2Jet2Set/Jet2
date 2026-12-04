/* JSRF Decompilation: JSRF/Menu/SaveMenu.cpp
The object after Rumble: the order the compiler emits Rumble in ends there.
*/

#include <string.h>
#include "../Mission/RacePathManager.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Input/PadHost.hpp"

extern UINT g_objectCount;

// The vertex shader contexts of CMusashi used by the model drawing code

// Layout: stand-in (a macro nothing uses)
#define ANY_STICK(field, cond) ((g_inputs[0].field cond) || (g_inputs[1].field cond) || 	(g_inputs[2].field cond) || (g_inputs[3].field cond))
// Address: 0x00067850
// Status: matching
int CSaveMenu::GetHeaderIndex(int item) {
	return g_saveMenuHeaderIndices[item];
}

// Address: 0x00067860
// Status: matching
void CSaveMenu::SetSlotsUsed(int source) {
	SaveFile * data = this->m_lpvSaveData;
	switch (source) {
	case 1:
		for (int i = 0; i < 3; i++) {
			this->slots[i].used = FALSE;
		}
		break;
	case 0:
		this->slots[0].used = data->slots[0].used;
		this->slots[1].used = data->slots[1].used;
		this->slots[2].used = data->slots[2].used;
		break;
	}
}

// Address: 0x000678B0
// Status: matching
BOOL CSaveMenu::Save() {
	return g_XboxSaveManager.SaveGame('U', this->m_lpvSaveData, (DWORD)g_saveFileName) != FALSE;
}

// Address: 0x000678D0
// Status: matching
BOOL CSaveMenu::RecordSlot(int slot) {
	SaveFile * data = this->m_lpvSaveData;
	SSaveDescription desc;
	g_SaveData.Encode(this->keys[slot]);
	data->slots[slot].used = TRUE;
	g_SaveData.GetSaveDescription(&desc);
	data->slots[slot].chapter = desc.m_dwChapter;
	data->slots[slot].playtime = desc.m_dwPlaytimeSeconds;
	return TRUE;
}

// Address: 0x00067940
// Status: matching
BOOL CSaveMenu::DecodeKey(UINT keyIndex) {
	return g_SaveData.Decode(this->keys[keyIndex]) != FALSE;
}

// Address: 0x00067960
// Status: matching
SaveSlot * CSaveMenu::GetSlots() {
	if (this->m_lpvSaveData != NULL) {
		return this->m_lpvSaveData->slots;
	}
	return NULL;
}

// Address: 0x00067B60
// Status: matching
CSaveMenu::CSaveMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, SXboxSaveInfoHeader * headers) :
	CDrawBase(lpParent, ActID, ActFlag) {
	g_lpActMan->SetGlobal((eGLOBAL)0x1B1, 0);
	this->mode = mode;
	if (headers != NULL) {
		memcpy(this->headers, headers, sizeof(this->headers));
	} else {
		g_XboxSaveManager.ReadSaveHeaders(this->headers);
	}
	this->inputEnabled_MAYBE = TRUE;
	this->pendingMenu_MAYBE = -1;
	this->m_lpvSaveData = NULL;
	this->slots[0].used = FALSE;
	this->slots[1].used = FALSE;
	this->slots[2].used = FALSE;
	this->state = 0;
	this->counter = 0;
	memset(this->lists, 0, sizeof(this->lists));
	this->menus = (SaveMenuList *)operator new(3 * sizeof(SaveMenuList));
	InitMenus();
	this->lists[0] = (SaveMenuItem *)operator new(this->menus[0].count * sizeof(SaveMenuItem));
	if (this->lists[0] != NULL) {
		memcpy(this->lists[0], g_saveMenuItemTemplate, sizeof(g_saveMenuItemTemplate));
		switch (this->mode) {
		case 1:
			if (this->headers[8].signState > 0) {
				this->lists[0][0].enabled = TRUE;
			}
			break;
		case 0:
			if (this->headers[8].spaceAvailable == TRUE || this->headers[8].signState > 0) {
				this->lists[0][0].enabled = TRUE;
			}
			break;
		}
	}
	this->lists[1] = (SaveMenuItem *)operator new(this->menus[1].count * sizeof(SaveMenuItem));
	this->menus[0].cursor = 0;
	this->current = 1;
	this->menus[1].cursor = 0;
	if (this->headers[g_saveMenuHeaderIndices[0]].signState > 0) {
		this->noSaveFile = 0;
		AllocSaveFile(0);
	} else {
		this->noSaveFile = 1;
		SetSlotsUsed(1);
	}
	FillSlotMenu(this->noSaveFile);
	if (this->mode == 1) {
		while (this->lists[1][this->menus[this->current].cursor].enabled == FALSE) {
			this->menus[this->current].cursor++;
		}
	}
	int i;
	for (i = 0; i < 10; i++) {
		this->repeat[i].count = 0;
		this->repeat[i].delay = 15;
	}
	this->repeat[4].count = -1;
	this->repeat[5].count = -1;
	for (i = 0; i < 3; i++) {
		this->children[i] = (eACTID)0;
	}
	ShowMenu(this->current, TRUE);
	LightSettings light;
	memset(&light, 0, sizeof(light));
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.SetBasePart(&light);
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
	this->m_dwZSort = 0x14;
}

// Address: 0x00067980
// Status: matching
// Quality: stand-in (the free type of VirtualFree is the number 0x8000)
CSaveMenu::~CSaveMenu() {
	if (this->menus != NULL) {
		operator delete(this->menus);
	}
	for (int i = 0; i < 3; i++) {
		if (this->lists[i] != NULL) {
			operator delete(this->lists[i]);
		}
	}
	if (this->m_lpvSaveData != NULL) {
		VirtualFree(this->m_lpvSaveData, 0, 0x8000);
	}
}

// Address: 0x00067A20
// Status: matching
SXboxSaveInfoHeader * CSaveMenu::GetHeader(int item) {
	return &this->headers[g_saveMenuHeaderIndices[item]];
}

// Address: 0x00067A40
// Status: matching
// Quality: stand-in (the header's size is the number 0x4C and the keys start at that raw offset; the VirtualAlloc flags are numbers)
// (Re)allocates the save file buffer: source 0 reads the file from the
// memory unit, 1 starts an empty one.
BOOL CSaveMenu::AllocSaveFile(int source) {
	DWORD size = g_SaveData.GetSaveDataSize();
	DWORD total = size * 3 + 0x4C;
	if (this->m_lpvSaveData != NULL) {
		VirtualFree(this->m_lpvSaveData, 0, 0x8000);
	}
	int i;
	SaveFile * data = (SaveFile *)VirtualAlloc(NULL, total, 0x3000, 4);
	this->m_lpvSaveData = data;
	if (data == NULL) {
		return FALSE;
	}
	switch (source) {
	case 1:
		memset(data, 0, total);
		this->keys[0] = (BYTE *)this->m_lpvSaveData + 0x4C;
		for (i = 1; i < 3; i++) {
			this->keys[i] = this->keys[i - 1] + size;
		}
		data->magic[0] = 'J';
		data->magic[1] = 'S';
		data->magic[2] = 'R';
		data->magic[3] = 'F';
		for (i = 0; i < 3; i++) {
			data->slots[i].used = FALSE;
		}
		break;
	case 0:
		if (!g_XboxSaveManager.CreateSave('U', data, (DWORD)g_saveFileName)) {
			return FALSE;
		}
		this->keys[0] = (BYTE *)this->m_lpvSaveData + 0x4C;
		for (i = 1; i < 3; i++) {
			this->keys[i] = this->keys[i - 1] + size;
		}
		SetSlotsUsed(0);
		break;
	}
	return TRUE;
}

// Address: 0x00067E70
// Status: matching
// CSaveMenu::`scalar_deleting_destructor', generated here.
