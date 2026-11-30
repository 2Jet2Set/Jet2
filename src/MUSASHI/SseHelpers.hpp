/* JSRF Decompilation: MUSASHI/SseHelpers.hpp
Declarations for SseHelpers.cpp (MUSASHI, 0x00186950-0x00186B9E): the SSE and x87 helpers of
the graphics library and the compiler's exception frame helper. The vector helpers are declared
where they are used (MGameGL.hpp: elementMul, ElementMulAdd, unpack3, unpack4, ReciprocalEstimate;
GraphicsInitialize.hpp: FloatPow; CDrawBuffer.hpp: TriangleNormal).
*/

#ifndef SSEHELPERS_HPP
#define SSEHELPERS_HPP

#include "CDrawBuffer.hpp"

extern float g_floatResults[8];     // [.data] 0x00264BB4 (MMath.cpp): the scratch cells of the float returning helpers

// The C++ exception frame helper (0x00186B80): called with the handler's address in eax and the
// frame's locals below the return address; it links the frame into the thread's exception list
// at fs:[0] (the compiler's own __EH_prolog; the callers are the STL's _Xlen and _Xran).
extern "C" void _EH_prolog();

#endif
