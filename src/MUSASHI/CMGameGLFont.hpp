/* JSRF Decompilation: MUSASHI/CMGameGLFont.hpp
The bitmap font of MUSASHI's graphics (MGameGL.hpp): the game draws its debug text with the instance
g_lpTimesNewRoman. */

#ifndef CMGAMEGLFONT_HPP
#define CMGAMEGLFONT_HPP

#include <xtl.h>

// One character of the font, from ' ' on: the texture coordinates of its corner and its width.
struct FontGlyph {
	float u;
	float v;
	float width;
	DWORD spare;
};

// The bitmap font: vtable 0x001E1248. The virtual methods are declared in slot order (the
// compiler emits the vtable); AddRef is the shared body 0x0014D4A0 (CBufferBase::AddRef, the
// count is at 0x20 in both), defined in MGameGL.cpp.
struct CMGameGLFont {
	D3DVECTOR4         rgba;                // 0x04
	FontGlyph *        glyphs;              // 0x14, 96 of them
	int                textureIndex;        // 0x18
	float              scale;               // 0x1C
	ULONG              refCnt;              // 0x20
	static const IID   iid;                 // 0x001E1340

	CMGameGLFont();
	~CMGameGLFont();
	void Delete_MAYBE();

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x00151AC0
	virtual ULONG   __stdcall AddRef();                                          // 0x0014D4A0 (shared body)
	virtual ULONG   __stdcall Release();                                         // 0x00151C40
	virtual void    __stdcall setSomeThings(int fixedScale, DWORD colour);          // 0x00151820
	virtual void    __stdcall draw(int x, int y, char * str);                    // 0x00151840
	virtual void    __stdcall drawDecimal(int x, int y, int val);                // 0x001519D0
	virtual void    __stdcall drawPaddedHex(int x, int y, UINT val);             // 0x00151A00
	virtual void    __stdcall drawUnknown(int x, int y, float val);              // 0x00151A30
	virtual void    __cdecl   drawFormat(int x, int y, char * fmt, ...);         // 0x00151A90
	HRESULT BuildFont(FontGlyph * dest, int index, BYTE * data);     // 0x001516D0
	int     Initialize(int index, char * source, int mode);              // 0x00151B00
};

extern CMGameGLFont * g_lpTimesNewRoman;

#endif
