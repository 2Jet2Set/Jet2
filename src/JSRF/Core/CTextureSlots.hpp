/* JSRF Decompilation: JSRF/Core/CTextureSlots.hpp
Texture slots by key (g_textureSlots).
*/

#ifndef CTEXTURESLOTS_HPP
#define CTEXTURESLOTS_HPP

#include <xtl.h>

// A texture key and the CMGameGL texture slot it holds (TextureSlot,
// 0x18 bytes; pool of 0x400 in CTextureSlots)
struct TextureSlot {
	UINT                     key;      // 0x00
	int                      refCount; // 0x04
	UINT                     slot;     // 0x08, index into slotUsed
	TextureSlot * * prev;     // 0x0C, bucket link
	TextureSlot *   next;     // 0x10, bucket link
	TextureSlot *   freeNext; // 0x14
};
// Texture slots by key (global 0x00252790, 0x1040 bytes): keys hash by their
// low byte; each key takes a node of the pool and one of 500 slots that
// CMGameGL loads.
struct CTextureSlots {
	TextureSlot *   pool;             // 0x04, 0x400 nodes
	TextureSlot *   freeHead;         // 0x08
	TextureSlot *   freeTail;         // 0x0C
	int                      freeCount;        // 0x10
	TextureSlot *   buckets[256];     // 0x14
	TextureSlot * * bucketTails[256]; // 0x414
	BOOL                     slotUsed[500];    // 0x814
	UINT                     key100Index;        // index into key100Handles (key 0x100)
	UINT                     key101Index;        // index into key101Handles (key 0x101)
	UINT                     key100Handles[10];
	UINT                     key101Handles[10];
	UINT                     lastKey;          // 0x103C, keys made by CreateDepthBufferKey_MAYBE

	CTextureSlots();
	virtual ~CTextureSlots();
	void Link(TextureSlot * node, UINT key, UINT bucket);
	void Free(TextureSlot * node);

	void ReleaseTexture(UINT key);
	int getTexIndex(UINT key);
	// Called by LightStack::ApplyPartLights (CLensFlare); a free function,
	// called with g_textureSlots in ecx
	void SetKey100Index(UINT index);
	void SetKey101Index(UINT index);
	UINT CreateDepthBufferKey_MAYBE(UINT size);
	UINT CreateRenderTargetKey(UINT size);
	UINT LoadFixedKeyTexture(int index, UINT texture);
	// Called by StageBin (RacePathManager); a free function, called with
	// g_textureSlots in ecx
	void SetKey100Handle(UINT index, DWORD handle);
	void SetKey101Handle(UINT index, DWORD handle);
	DWORD ParseTexture(void * texData);
	DWORD ParseTextureList(void * records);
	void ReleaseTextureList(DWORD handle);
};
extern CTextureSlots g_textureSlots;

#endif
