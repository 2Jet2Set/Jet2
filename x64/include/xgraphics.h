// <xgraphics.h> for the game: the functions of the Xbox's graphics library that its units use (host/d3d8.cpp).
#pragma once
#include <xtl.h>

#ifdef __cplusplus
extern "C" {
#endif
HRESULT XGCompressRect(void *, D3DFORMAT, DWORD, DWORD, DWORD, void *, D3DFORMAT, DWORD, FLOAT, DWORD);
void XGSetSurfaceHeader(UINT, UINT, D3DFORMAT, D3DSurface *, UINT, UINT);
void XGSetVertexBufferHeader(UINT, DWORD, DWORD, D3DPOOL, D3DVertexBuffer *, UINT);
void XGSetIndexBufferHeader(UINT, DWORD, D3DFORMAT, D3DPOOL, D3DIndexBuffer *, UINT);
#ifdef __cplusplus
}
#endif
