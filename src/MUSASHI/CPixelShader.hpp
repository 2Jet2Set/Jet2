/* JSRF Decompilation: MUSASHI/CPixelShader.hpp
The pixel shader object of the graphics library.
*/

#ifndef CPIXELSHADER_HPP
#define CPIXELSHADER_HPP

#include <xtl.h>

// The pixel shader object: vtable 0x001E1328, created by CMGameGL slot 0xE0 (0x001539B0).
// The virtual methods are declared in slot order so that the compiler emits the vtable.
struct CPixelShader {
	DWORD                    handle;     // 0x04, the pixel shader of the device
	ULONG                    refCount;   // 0x08

	CPixelShader() : handle(0), refCount(0) {}
	~CPixelShader() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x001537C0
	virtual ULONG   __stdcall AddRef();                                         // 0x001537B0
	virtual ULONG   __stdcall Release();                                        // 0x00153850
	virtual HRESULT __stdcall SelectPixelShader();                                   // 0x00153760
	virtual void    __stdcall DeselectPixelShader();                                   // 0x00153780
	virtual HRESULT __stdcall SetPixelShaderConstant(DWORD reg, void * data, DWORD count);   // 0x00153790
	HRESULT CreatePixelShader(DWORD * out, DWORD * data);                            // 0x00153800
	HRESULT LoadPixelShader(DWORD * data, int mode);                               // 0x00153890
};

#endif
