/* JSRF Decompilation: MUSASHI/CVertexShader.hpp
The shader objects of the graphics object (MGameGL.cpp): vertex shaders (CVertexShader) and pixel shaders
(CPixelShader). The game keeps its own in CMusashi and sets them, and their constants, while it draws. */

#ifndef CVERTEXSHADER_HPP
#define CVERTEXSHADER_HPP

#include <xtl.h>

// An object at offset 4 of the shader (its first field is the shader handle): the members called
// on it ignore this.
struct VertexDeclaration {
	DWORD handle;
	VertexDeclaration() : handle(0) {}
	HRESULT WriteVertexDeclaration(DWORD format, DWORD * out, DWORD streams);   // 0x00156190
	DWORD   GetVertexSize(DWORD format);                                   // 0x001563A0
};

// Vtable 0x001E1220 (a vertex shader), created by CreateVertexShader (CMGameGL slot 0xDC). The device
// keeps a list of the shaders (AddResource adds one, RemoveResource removes it). The virtual
// methods are declared in slot order (the compiler emits the vtable).
struct CVertexShader {
	VertexDeclaration        sub;    // 0x04, the shader handle of the device
	DWORD                    declaration;  // 0x08 the declaration (a handle, or the address of a vertex declaration)
	DWORD                    vertexSize;   // 0x0C, the bytes of one vertex of the declaration (0 when it is an address)
	int                      streamCount;  // 0x10 1, or the count given in bits 8-11 of the mode
	int                      refCount;  // 0x14

	CVertexShader() : declaration(0), vertexSize(0), streamCount(1), refCount(0) {
	}
	~CVertexShader() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(const IID * iid, void * * out);   // 0x0014E200
	virtual ULONG   __stdcall AddRef();                                        // 0x0014E1F0
	virtual ULONG   __stdcall Release();                                       // 0x0014E2B0
	virtual HRESULT __stdcall SelectShader();                                  // 0x0014D9F0
	virtual void    __stdcall ClearShaderHandle();                                  // 0x0014DA20
	virtual HRESULT __stdcall SetShaderConstant(INT Register, const void * pConstantData, DWORD mode);   // 0x0014DB70
	HRESULT CreateVertexShader(DWORD * out, DWORD * function);              // 0x0014E240
	HRESULT LoadShader(DWORD declaration, DWORD * function, DWORD mode);   // 0x0014E2F0
};

#endif
