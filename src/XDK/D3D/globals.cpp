// CompileFlags: /Ogityb1 /GF /GX /Gz /Gy
// Pch: segments.h
/* The globals titles may name: the render and texture state, the dirty flags, the index pointer, the null hardware
   switch and its get and put words, the GPU register base and the AV info. The names are the ones
   the rest of the library uses here. D3D was built with a precompiled header
   (precomp.hpp, which opens with the pragmas of segments.h), and with one the uninitialized data comes
   out in the reverse of its definition order, as the image and the XDK's own globals.obj have it. */
#include "segments.h"
#include "../Win32.h"

namespace D3D8 {

extern "C" {

// Address: 0x0019E0E0
DWORD D3D__RenderState[82];

// Address: 0x0019DEE0
DWORD D3D__TextureState[4][32];

// Address: 0x0019DED8
DWORD D3D__DirtyFlags;

// Address: 0x0019DED4
WORD * D3D__IndexData;

// Address: 0x0019DED0
DWORD D3D__NullHardware;

}

}

namespace D3D {

// Address: 0x0019DEC8
DWORD g_NullHardwareGetPut[2];

}

namespace D3D8 {

// Address: 0x0019DEC4
DWORD D3D__GpuReg;

// Address: 0x0019DEC0
DWORD D3D__AvInfo;

}
