/* JSRF Decompilation: MUSASHI/CSurface.hpp
The surface classes of the graphics object (MGameGL.cpp, which includes this where it defines them). The game
draws its graffiti into such surfaces. */

#ifndef CSURFACE_HPP
#define CSURFACE_HPP

#include <xtl.h>

// The surface objects: the image surface (vtable 0x001E1298), a texture of the texture array
// (0x001E12B8) and the back buffer (0x001E12D8), created by CMGameGL::CreateSurface. Their slots:
// QueryInterface 0x00152360 (all three IIDs), AddRef 0x0014E1F0, Release, the size and format
// 0x001526A0, lock, unlock, copy and fill.
// The vtable 0x001E1290 has only the first two slots: it is the vtable of the base class
// CSurface (stored by the out of line destructor copy 0x00152690 and by the inline
// destructors on the failure paths of CreateSurface). The slots from 2 on are declared by
// CSurfaceBase between the base and the three classes; no code stores a vtable of that class, so it
// is __declspec(novtable) (its constructor and destructor store nothing, as in the original).
struct CSurface {
	D3DSurface *       surface;     // 0x04 (the linear copy of the texture for 0x001E12B8)
	UINT               width;       // 0x08
	UINT               height;      // 0x0C
	DWORD              format;      // 0x10
	ULONG              refCount;    // 0x14

	CSurface();
	~CSurface();
	void Delete_MAYBE();

	virtual HRESULT __stdcall GetInterface(IID * riid, void * * ppvObject);                       // 0x00 0x00152360, QueryInterface
	virtual ULONG   __stdcall AddRef();                                                           // 0x04 0x0014E1F0 (shared body)
	void    FillBits(void * dest, int pitch, DWORD value);                                    // 0x001523D0
	void    CallDestructor();                                                                       // 0x00152690
	HRESULT CreateImageSurface(UINT width, UINT height, DWORD format);                                  // 0x001526E0
};

struct __declspec(novtable) CSurfaceBase : CSurface {
	CSurfaceBase();
	~CSurfaceBase();

	virtual ULONG   __stdcall Release() = 0;                                                      // 0x08
	virtual HRESULT __stdcall GetDesc(DWORD * out);                                          // 0x0C 0x001526A0, the size and format
	virtual HRESULT __stdcall Lock(void * * bits, int * pitch, DWORD flags) = 0;              // 0x10 lock
	virtual void    __stdcall Unlock() = 0;                                                     // 0x14 unlock
	virtual HRESULT __stdcall CopyTo(CSurface * dest, POINT * destPoint, RECT * srcRect);   // 0x18 0x001526D0, copy (not implemented)
	virtual HRESULT __stdcall Fill(DWORD value) = 0;                                          // 0x1C fill
};

#endif
