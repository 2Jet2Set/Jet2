/* JSRF Decompilation: MUSASHI/VertexFormat.hpp
The size of a vertex of a flexible vertex format (DeviceSetup.cpp), an empty base of the buffers (CVertexBuffer.hpp,
at offset 4 behind the vtable) and of the shader's declaration (CVertexShader.hpp): it ignores this. */

#ifndef VERTEXFORMAT_HPP
#define VERTEXFORMAT_HPP

#include <xtl.h>

struct VertexFormat {
	DWORD   GetVertexSize(DWORD format);                                   // 0x001563A0
};

#endif
