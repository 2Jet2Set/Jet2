/* JSRF Decompilation: JSRF/Files/MotionFile.cpp
The object after Timer: the order the compiler emits Timer in ends there.
*/

#include <string.h>
#include "../Hud/Timer.hpp"
#include "../Event/CFadeManager.hpp"
#include "FileManager.hpp"
#include "../Input/PadHost.hpp"

extern UINT g_glHandleRefs[0x1000];
// One entry of EntryFile (0x10 bytes); the three offsets follow its first dword
struct EntryRecord {
	DWORD unused_0x00;
	DWORD offset[3];
};

// A file relocated by RelocateEntries: its entries are at the offset in +4
struct EntryFile {
	BYTE          unused_0x00;
	BYTE          count;      // 0x01
	WORD          unused_0x02;
	EntryRecord * entries;    // 0x04, an offset until relocated
};

// One entry of a model's entries (0x20 bytes); its last dword is an offset
struct RelocEntry {
	DWORD   pad_0x00[7];
	DWORD   offset;   // 0x1C, -1 or 0xCDCDCDCD when unset
};

// One model of a loaded file relocated by RelocateModels (0x80 bytes)
struct RelocModel {
	DWORD * header;   // its first and fifth dwords are offsets too
	DWORD   ptr04_MAYBE;
	DWORD   pad_0x08[22];
	DWORD   ptr60_MAYBE;
	DWORD   ptr64_MAYBE;
	DWORD   pad_0x68[2];
	RelocEntry * entries;   // entryCount entries of 0x20 bytes
	UINT    entryCount;
	DWORD   pad_0x78[2];
};

// Address: 0x0006E970
// Status: matching
// Turns the offsets of table's models (count at +4) at models into
// pointers; offsets -1 and 0xCDCDCDCD (unset) in the 0x20-byte entries become
// null.
void __stdcall RelocateModels(void * table, void * models) {
	DWORD base = (DWORD)models;
	RelocModel * model = (RelocModel *)models;
	FileSection * section = (FileSection *)table;
	for (UINT i = 0; i < section->count; model++, i++) {
		if (model->header != NULL) {
			DWORD * header = (DWORD *)((DWORD)model->header + base);
			model->header = header;
			header[0] += base;
			header[4] += base;
		}
		if (model->ptr04_MAYBE != 0) {
			model->ptr04_MAYBE += base;
		}
		if (model->ptr60_MAYBE != 0) {
			model->ptr60_MAYBE += base;
		}
		if (model->ptr64_MAYBE != 0) {
			model->ptr64_MAYBE += base;
		}
		if (model->entries != NULL) {
			model->entries = (RelocEntry *)((DWORD)model->entries + base);
			for (UINT j = 0; j < model->entryCount; j++) {
				DWORD * offset = &model->entries[j].offset;
				if (*offset == 0xFFFFFFFF) {
					*offset = 0;
				} else if (*offset == 0xCDCDCDCD) {
					*offset = 0;
				} else if (*offset != 0) {
					*offset += base;
				}
			}
		}
	}
}

// Address: 0x0006EA40
// Status: matching
// Relocates a file whose byte 1 counts 16-byte entries at the offset in +4;
// each entry holds three offsets after its first dword.
void __stdcall RelocateEntries(void * data) {
	EntryFile * file = (EntryFile *)data;
	DWORD base = (DWORD)file;
	EntryRecord * entry = (EntryRecord *)((DWORD)file->entries + base);
	file->entries = entry;
	for (UINT i = 0; i < file->count; i++, entry++) {
		entry->offset[0] += base;
		entry->offset[1] += base;
		entry->offset[2] += base;
	}
}

// Address: 0x0006EA90
// Status: matching
// Makes a CMGameGL handle from material in the first free index; returns it, or -1.
// There is one return of -1, behind the loop: the loop runs out into it and a failed handle breaks to it.
// VC7 lays it out behind the test of the handle, and the loop's own way out, an unconditional jump to a
// block that small, takes a copy.
int __stdcall CreateGLHandle(void * material) {
	UINT i = 0;
	do {
		if (g_glHandleRefs[i] != 0) {
			continue;
		}
		int handle = g_pMGameGLInterface->StoreMaterial(i, (float *)material, 0);
		if (handle < 0) {
			break;
		}
		g_glHandleRefs[handle]++;
		return handle;
	} while (++i < 0x1000);
	return -1;
}

// Address: 0x0006EAE0
// Status: matching
// Drops a reference to a handle of CreateGLHandle; the last one frees it.
void __stdcall ReleaseGLHandle(UINT handle) {
	if (handle < 0x1000 && g_glHandleRefs[handle] > 0) {
		if ((int)--g_glHandleRefs[handle] <= 0) {
			g_pMGameGLInterface->FreeMaterials(handle);
			g_glHandleRefs[handle] = 0;
		}
	}
}

// A camera motion file (version 0x1C1 at +8): offset of a header
struct MotionKey {
	float position[3];
	float fourth;    // negated on load
};
struct MotionHeader {
	MotionKey * keys;    // 0x00
	MotionKey * keys2;   // 0x04
	DWORD           ptr08_MAYBE; // offset
	DWORD           ptr0C_MAYBE; // offset
	UINT            count;   // 0x10
	UINT            count2;  // 0x14
};
struct MotionFile {
	MotionHeader * header;
	DWORD              unused_0x04;
	short              version; // 0x08
};

// Address: 0x0006EB20
// Status: matching
// Relocates a camera motion file (version 0x1C1) and negates the fourth value
// of its keys; other versions print a debug message ("only 4-parameter camera
// motions are supported").
// The keys pointer is relocated first in the source: relocated last, the loop
// counter and the key pointer swap esi and edx.
void __stdcall RelocateCameraMotion(void * data) {
	MotionFile * file = (MotionFile *)data;
	if (file->version == 0x1C1) {
		DWORD base = (DWORD)file;
		MotionHeader * header = (MotionHeader *)((DWORD)file->header + base);
		file->header = header;
		header->keys = (MotionKey *)((DWORD)header->keys + base);
		header->keys2 = (MotionKey *)((DWORD)header->keys2 + base);
		header->ptr08_MAYBE += base;
		header->ptr0C_MAYBE += base;
		UINT i;
		MotionKey * key;
		for (i = 0, key = header->keys; i < header->count; i++, key++) {
			key->fourth *= -1.0f;
		}
		for (i = 0, key = header->keys2; i < header->count2; i++, key++) {
			key->fourth *= -1.0f;
		}
		return;
	}
	OutputDebugStringA("\202S\203p\203\211\203\201\201[\203^\203J\203\201\203\211\203\202\201[\203V\203\207\203\223\202\314\202\335\221\316\211\236\202\265\202\304\202\242\202\334\202\267");
}

// Address: 0x0006EBB0
// Status: matching
// Allocates size bytes aligned to 16; the block pointer is kept before them.
// The zero result initialized before operator new and the single return keep
// the zero in esi across the call, as the original does (an early return in
// the block, or a separate result alone, returns xor eax, eax instead).
void * __stdcall AllocAligned16(UINT size) {
	void * result = NULL;
	void * block = operator new(size + 0x14);
	if (block != NULL) {
		void * aligned = (void *)(((DWORD)block + 0x13) & ~0xF);
		((void **)aligned)[-1] = block;
		result = aligned;
	}
	return result;
}

// Address: 0x0006EBE0
// Status: matching
// Frees a block of AllocAligned16.
void __stdcall FreeAligned16(void * block) {
	operator delete(((void **)block)[-1]);
}

// CMessageBox ///////////////////////////////////////////////////////////

// Address: 0x0006F200
// Status: matching
// Copies the message; unless flag 0x80000 is set, takes the box sprites. The
// screen fades to 0xAA000000 without them.
CMessageBox::CMessageBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, char * message, int timeout, UINT flags, int controller) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->m_dwZSort = 0xF;
	this->message = NULL;
	UINT size = strlen(message) + 1;
	this->message = (char *)operator new(size);
	memcpy(this->message, message, size);
	this->sprites[0] = NULL;
	this->sprites[1] = NULL;
	this->sprites[2] = NULL;
	this->anim = NULL;
	this->timeout = timeout;
	this->flags = flags;
	this->controller = controller;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer = 0;
	if (!(flags & 0x80000)) {
		this->sprites[0] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFA);
		this->sprites[1] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x69);
		this->sprites[2] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6A);
		this->anim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x11);
		this->frame = 0.0f;
	}
	if (this->sprites[0] == NULL) {
		SetFadeEndColour(0xAA000000, 1.0f / 60.0f);
	}
}

// Address: 0x0006EC00
// Status: matching
CMessageBox::~CMessageBox() {
	if (this->sprites[0] == NULL) {
		SetFadeEndColour(0, 1.0f / 60.0f);
	}
	if (this->message != NULL) {
		delete this->message;
	}
}

// Address: 0x0006EC80
// Status: matching
// Phase 7 sets the sort depth; phase 0x13 draws the box, the button sprites
// (flags 0x1000000, 0x800000) and the message, centred with flag 0x2000000;
// flag 0x400000 then stops the game (CActMan::Fatal).
void CMessageBox::DrawListDefault(unsigned phase) {
	D3DRECT viewport;
	viewport.x1 = 0;
	viewport.y1 = 0;
	viewport.x2 = 640;
	viewport.y2 = 480;
	g_pMGameGLInterface->SetDepthBias(0.0f);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
	D3DCOLOR colour = 0xFF000000;
	switch (phase) {
	case 7:
		this->m_fZ = 1.0f;
		break;
	case 0x13: {
		g_pMGameGLInterface->SetDepthBias(-28.5f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord((float *)&this->position);
		if (this->sprites[0] != NULL) {
			this->sprites[0]->Draw(NULL, 0.0f);
		} else {
			colour = 0xFFFFFFFF;
		}
		if (this->flags & 0x1000000) {
			PushMatrix();
			SetTranslateTransformed(45.0f, -33.5f, -19.0f);
			if (this->sprites[1] != NULL) {
				this->sprites[1]->Draw(this->anim, this->frame);
			}
			PopMatrix();
		}
		if (this->flags & 0x800000) {
			PushMatrix();
			SetTranslateTransformed(48.0f, -33.5f, -19.0f);
			if (this->sprites[2] != NULL) {
				this->sprites[2]->Draw(this->anim, this->frame);
			}
			PopMatrix();
		}
		float position[2];
		position[0] = 128.0f;
		position[1] = 140.0f;
		if (this->flags & 0x2000000) {
			position[0] = 320.0f - TextStringWidth(1.0f, this->message) * 0.5f;
			position[1] = 227.0f;
		}
		drawTextEx(position[0], position[1], 1.0f, colour, 1.0f, 1.0f, this->message);
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		if (this->flags & 0x400000) {
			g_lpActMan->Fatal();
		}
		break;
	}
	}
}

// Address: 0x0006EE90
// Status: matching
// Any controller: B (flag 0x8000000) or A (0x20000000) closes the box, as
// does any connected controller with flag 0x200000; with bit 31, X or Y go to
// the dashboard (XLaunchNewImageA, reason 2).
void CMessageBox::CheckAnyPadInput() {
	if (((g_inputs[0].pressedButtonMask & 4) || (g_inputs[1].pressedButtonMask & 4) ||
	     (g_inputs[2].pressedButtonMask & 4) || (g_inputs[3].pressedButtonMask & 4)) &&
	    (this->flags & 0x8000000)) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if (((g_inputs[0].pressedButtonMask & 1) || (g_inputs[1].pressedButtonMask & 1) ||
	     (g_inputs[2].pressedButtonMask & 1) || (g_inputs[3].pressedButtonMask & 1)) &&
	    (this->flags & 0x20000000)) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if (this->flags & 0x200000) {
		for (int i = 0; i < 4; i++) {
			if (g_inputs[i].connected) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
				return;
			}
		}
	}
	if (((g_inputs[0].pressedButtonMask & 8) || (g_inputs[1].pressedButtonMask & 8) ||
	     (g_inputs[2].pressedButtonMask & 8) || (g_inputs[3].pressedButtonMask & 8)) &&
	    (this->flags & 0x80000000)) {
		LD_LAUNCH_DASHBOARD launch;
		memset(&launch, 0, sizeof(launch));
		launch.dwReason = 2;
		XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
	} else if (((g_inputs[0].pressedButtonMask & 2) || (g_inputs[1].pressedButtonMask & 2) ||
	            (g_inputs[2].pressedButtonMask & 2) || (g_inputs[3].pressedButtonMask & 2)) &&
	           (this->flags & 0x80000000)) {
		LD_LAUNCH_DASHBOARD launch;
		memset(&launch, 0, sizeof(launch));
		launch.dwReason = 2;
		XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
	}
}

// Address: 0x0006EFF0
// Status: matching
// As CheckAnyPadInput for the box's controller; with flag 0x100000 a connecting
// controller becomes the active one.
void CMessageBox::CheckOwnerPadInput() {
	int controller = this->controller;
	UINT pressed = g_inputs[controller].pressedButtonMask;
	if ((pressed & 4) && (this->flags & 0x8000000)) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if ((pressed & 1) && (this->flags & 0x20000000)) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if ((this->flags & 0x200000) && g_inputs[controller].connected) {
		if (this->flags & 0x100000) {
			g_activeController_MAYBE = controller;
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	if ((pressed & 8) && (this->flags & 0x80000000)) {
		LD_LAUNCH_DASHBOARD launch;
		memset(&launch, 0, sizeof(launch));
		launch.dwReason = 2;
		XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
	} else if ((pressed & 2) && (this->flags & 0x80000000)) {
		LD_LAUNCH_DASHBOARD launch;
		memset(&launch, 0, sizeof(launch));
		launch.dwReason = 2;
		XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
	}
}

// Address: 0x0006F100
// Status: matching
void CMessageBox::setMessage(char * msg, int timeout, UINT flags, int controller) {
	if (this->message != NULL) {
		delete this->message;
	}
	this->message = NULL;
	UINT size = strlen(msg) + 1;
	this->message = (char *)operator new(size);
	memcpy(this->message, msg, size);
	this->timeout = timeout;
	this->flags = flags;
	this->controller = controller;
}

// Address: 0x0006F190
// Status: matching
// TRUE when no message box exists.
BOOL IsMessageBoxAbsent() {
	return g_lpActMan->GetAction(eACTID_MESSAGEBOX) == NULL;
}

// Address: 0x0006F1B0
// Status: matching
// Checks and signs the save; on failure sets eGLOBAL_SAVELOADERR (1: headers,
// 2: signing) and returns FALSE.
BOOL CheckSaveIntegrity() {
	g_lpActMan->SetGlobal(eGLOBAL_SAVELOADERR, 0);
	if (!g_XboxSaveManager.CheckHeadersSigned(NULL)) {
		g_lpActMan->SetGlobal(eGLOBAL_SAVELOADERR, 1);
		return FALSE;
	}
	if (g_XboxSaveManager.SignSave() < 0) {
		g_lpActMan->SetGlobal(eGLOBAL_SAVELOADERR, 2);
		return FALSE;
	}
	return TRUE;
}

// Address: 0x0006F380
// Status: matching
// CMessageBox::`scalar_deleting_destructor', generated with the vtable
// by the constructor.

// Slots 4, 7, 10 and 13 are folded into 0x000AECC0, slots 6, 9, 12 and 15
// into 0x000B3DE0 (other objects' identical bodies)
inline void CMessageBox::Exec0Event() {
	this->Exec0Default();
}

inline void CMessageBox::DrawListEvent(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMessageBox::Exec0CoveredPause() {
	this->Exec0Default();
}

inline void CMessageBox::DrawListCoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMessageBox::Exec0FreezeCam() {
	this->Exec0Default();
}

inline void CMessageBox::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CMessageBox::Exec0UncoveredPause() {
	this->Exec0Default();
}

inline void CMessageBox::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

