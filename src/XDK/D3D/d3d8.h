/* The Direct3D 8 (Xbox) resources of the XDK's d3d8.h, as the Direct3D
library (device.h and the units that do not include it) uses them: 0x0C bytes of resource header, 0x14 for
the textures and 0x18 for a surface. */
#ifndef D3D8_H
#define D3D8_H

#include "../D3D.h"

// Layout: stand-in (a cut-down hand-made copy of the SDK header's resource types)
struct D3DResource {
	DWORD Common;
	DWORD Data;
	DWORD Lock;
	ULONG __stdcall AddRef();
	ULONG __stdcall Release();
};
struct D3DPixelContainer : D3DResource {
	DWORD Format;
	DWORD Size;
};
struct D3DBaseTexture : D3DPixelContainer {
};
struct D3DTexture : D3DBaseTexture {
};
struct D3DVolumeTexture : D3DBaseTexture {
};
struct D3DSurface : D3DPixelContainer {
	D3DBaseTexture * Parent;
};
struct D3DVertexBuffer : D3DResource {
};
struct D3DIndexBuffer : D3DResource {
};

#endif
