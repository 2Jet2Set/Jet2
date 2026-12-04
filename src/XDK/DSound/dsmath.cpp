// CompileFlags: /O1giy /Ob1 /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound math helpers, checked against the 4134
   XBE. The game calls only NormalizeVector3(pdst) and RatioToPitch; the others
   are the library's, compiled to the sizes the XDK 4361 dsmath.obj has, and
   /OPT:REF drops them after they have taken their places in the linker's sort
   of DSOUND's identical functions. NormalizeDouble and NormalizeFloat are left
   out: they call the CRT's _fpclass, whose member (ieeemisc.obj) the tree does
   not have. */
#include "segments.h"
#include "../Win32.h"
#include "../D3D.h"
#include "../D3D/d3d8types.h"

// Layout: stand-in (FLT_MAX, sqrt, VECTOR4 and the Math namespace are declared by hand in the file, standing for float.h, math.h and the library's header)
#define FLT_MAX 3.402823466e+38F

extern "C" double __cdecl sqrt(double);

typedef struct _VECTOR4 {
    float x;
    float y;
    float z;
    float w;
} VECTOR4;

namespace DirectSound
{
    namespace Math
    {
        double NormalizeVector3(D3DVECTOR *pdst, double x, double y, double z);
        float NormalizeVector3(D3DVECTOR *pdst, const D3DVECTOR *psrc);
        float NormalizeVector3(D3DVECTOR *pdst);

        double NormalizeVector2(D3DVECTOR *pdst, double x, double z);
        float NormalizeVector2(D3DVECTOR *pdst, const D3DVECTOR *psrc);
        float NormalizeVector2(D3DVECTOR *pdst);

        long RatioToPitch(float flRatio);

        VECTOR4* Vec3Transform( VECTOR4 *pOut, const D3DVECTOR *pV, const D3DMATRIX *pM );
        D3DMATRIX* MatrixRotationAxis( D3DMATRIX *pOut, const D3DVECTOR *pV, float angle );

        __inline double MagnitudeVector3(double x, double y, double z)
        {
            return sqrt((x * x) + (y * y) + (z * z));
        }

        // Defined in hrtf.cpp: the XBE keeps its first COMDAT copy there. Because
        // it is outside this unit the compiler cannot see its register use, which
        // is why NormalizeVector3 keeps pdst in esi across the call.
        // Layout: stand-in (declared without a body, unlike its inline neighbours, so that the copy in another file is the one kept)
        float MagnitudeVector3(const D3DVECTOR *p);

        __inline double MagnitudeVector2(double x, double z)
        {
            return sqrt((x * x) + (z * z));
        }

        __inline float MagnitudeVector2(const D3DVECTOR *p)
        {
            return (float)sqrt((p->x * p->x) + (p->z * p->z));
        }
    }
}

using namespace DirectSound::Math;

// 10^x on the x87. The gain converter in i3dl2.cpp is its only caller,
// but the image has the body in this object's place, ahead of NormalizeVector3: an external function defined here.
// Address: 0x001A27AE
// Status: matching
float ds_alog(const float x)
{
    float y;
    float scale = 3.321928f;
    float one = 1;
    float dummy;
    float n;

    __asm {
    fld scale;
    fmul x;
    frndint;
    fst n;
    fwait;
    fld1;
    fscale;
    fxch;
    fstp dummy;

    fld scale;
    fmul x;
    fsub n;
    f2xm1;
    fadd one;
    fmulp st(1),st;
    fstp y;

    fwait;
    }
    return y;
}

double DirectSound::Math::NormalizeVector3(D3DVECTOR *pdst, double x, double y, double z)
{
    double magnitude;

    if(!x && !y && !z)
    {
        pdst->x = 0.0f;
        pdst->y = 0.0f;
        pdst->z = 0.0f;

        return 0.0f;
    }
    else if((FLT_MAX == x) || (FLT_MAX == y) || (FLT_MAX == z))
    {
        pdst->x = (float)x;
        pdst->y = (float)y;
        pdst->z = (float)z;

        return FLT_MAX;
    }

    magnitude = MagnitudeVector3(x, y, z);

    pdst->x = (float)(x / magnitude);
    pdst->y = (float)(y / magnitude);
    pdst->z = (float)(z / magnitude);

    return magnitude;
}

float DirectSound::Math::NormalizeVector3(D3DVECTOR *pdst, const D3DVECTOR *psrc)
{
    float magnitude;

    if(!psrc->x && !psrc->y && !psrc->z)
    {
        pdst->x = 0.0f;
        pdst->y = 0.0f;
        pdst->z = 0.0f;

        return 0.0f;
    }
    else if((FLT_MAX == psrc->x) || (FLT_MAX == psrc->y) || (FLT_MAX == psrc->z))
    {
        pdst->x = psrc->x;
        pdst->y = psrc->y;
        pdst->z = psrc->z;

        return FLT_MAX;
    }

    magnitude = MagnitudeVector3(psrc);

    pdst->x = psrc->x / magnitude;
    pdst->y = psrc->y / magnitude;
    pdst->z = psrc->z / magnitude;

    return magnitude;
}

// Address: 0x001A27F0
// Status: matching
// Symbol: ?NormalizeVector3@Math@DirectSound@@YGMPAUD3DVECTOR@@@Z
float DirectSound::Math::NormalizeVector3(D3DVECTOR *pdst)
{
    float magnitude;

    if(!pdst->x && !pdst->y && !pdst->z)
    {
        return 0.0f;
    }
    else if((FLT_MAX == pdst->x) || (FLT_MAX == pdst->y) || (FLT_MAX == pdst->z))
    {
        return FLT_MAX;
    }

    magnitude = MagnitudeVector3(pdst);

    pdst->x = pdst->x / magnitude;
    pdst->y = pdst->y / magnitude;
    pdst->z = pdst->z / magnitude;

    return magnitude;
}

double DirectSound::Math::NormalizeVector2(D3DVECTOR *pdst, double x, double z)
{
    double magnitude;

    pdst->y = 0.0f;

    if(!x && !z)
    {
        pdst->x = 0.0f;
        pdst->z = 0.0f;

        return 0.0f;
    }
    else if((FLT_MAX == x) || (FLT_MAX == z))
    {
        pdst->x = (float)x;
        pdst->z = (float)z;

        return FLT_MAX;
    }

    magnitude = MagnitudeVector2(x, z);

    pdst->x = (float)(x / magnitude);
    pdst->z = (float)(z / magnitude);

    return magnitude;
}

float DirectSound::Math::NormalizeVector2(D3DVECTOR *pdst, const D3DVECTOR *psrc)
{
    float magnitude;

    pdst->y = 0.0f;

    if(!psrc->x && !psrc->z)
    {
        pdst->x = 0.0f;
        pdst->z = 0.0f;

        return 0.0f;
    }
    else if((FLT_MAX == psrc->x) || (FLT_MAX == psrc->z))
    {
        pdst->x = psrc->x;
        pdst->z = psrc->z;

        return FLT_MAX;
    }

    magnitude = MagnitudeVector2(psrc);

    pdst->x = psrc->x / magnitude;
    pdst->z = psrc->z / magnitude;

    return magnitude;
}

float DirectSound::Math::NormalizeVector2(D3DVECTOR *pdst)
{
    float magnitude;

    pdst->y = 0.0f;

    if(!pdst->x && !pdst->z)
    {
        return 0.0f;
    }
    else if((FLT_MAX == pdst->x) || (FLT_MAX == pdst->z))
    {
        return FLT_MAX;
    }

    magnitude = MagnitudeVector2(pdst);

    pdst->x = pdst->x / magnitude;
    pdst->z = pdst->z / magnitude;

    return magnitude;
}

// log2(ratio) * 4096: the pitch value for a frequency ratio.
// Address: 0x001A2861
// Status: matching
long DirectSound::Math::RatioToPitch(float flRatio)
{
    const float fl4096 = 4096.0f;
    long lPitch;

    __asm
    {
        fld fl4096
        fld flRatio
        fyl2x
        fistp lPitch
    }

    return lPitch;
}

//
// sincosf - Compute the sin and cos of an angle at the same time
//

static inline void
sincosf(float angle, float *psin, float *pcos)
{
#define fsincos __asm _emit 0xd9 __asm _emit 0xfb
    __asm {
        mov eax, psin
        mov edx, pcos
        fld angle
        fsincos
        fstp DWORD ptr [edx]
        fstp DWORD ptr [eax]
    }
#undef fsincos
}

D3DMATRIX* DirectSound::Math::MatrixRotationAxis(D3DMATRIX *pOut, const D3DVECTOR *pV, float angle)
{
    float s, c;
    sincosf(angle, &s, &c);
    float c1 = 1 - c;

    D3DVECTOR v = *pV;
    NormalizeVector3(&v, &v);

    float xyc1 = v.x * v.y * c1;
    float yzc1 = v.y * v.z * c1;
    float zxc1 = v.z * v.x * c1;

    pOut->_11 = v.x * v.x * c1 + c;
    pOut->_12 = xyc1 + v.z * s;
    pOut->_13 = zxc1 - v.y * s;
    pOut->_14 = 0.0f;

    pOut->_21 = xyc1 - v.z * s;
    pOut->_22 = v.y * v.y * c1 + c;
    pOut->_23 = yzc1 + v.x * s;
    pOut->_24 = 0.0f;

    pOut->_31 = zxc1 + v.y * s;
    pOut->_32 = yzc1 - v.x * s;
    pOut->_33 = v.z * v.z * c1 + c;
    pOut->_34 = 0.0f;

    pOut->_41 = 0.0f;
    pOut->_42 = 0.0f;
    pOut->_43 = 0.0f;
    pOut->_44 = 1.0f;

    return pOut;
}

VECTOR4* DirectSound::Math::Vec3Transform(VECTOR4 *pOut, const D3DVECTOR *pV, const D3DMATRIX *pM)
{
    __asm {
        mov     eax, pV
        mov     ecx, pM
        movss   xmm2, [eax]             // pV->x
        shufps  xmm2, xmm2, 0           // Fill xmm2 with x
        mulps   xmm2, [ecx]             // x*pM->_11, x*pM->_12, x*pM->_13, x*pM->_14

        movss   xmm1, [eax+4]           // pV->y
        shufps  xmm1, xmm1, 0           // Fill xmm1 with y
        mulps   xmm1, [ecx+16]          // y*pM->_21, y*pM->_22, y*pM->_23, y*pM->_24

        movss   xmm3, [eax+8]
        shufps  xmm3, xmm3, 0           // Fill xmm3 with z
        mulps   xmm3, [ecx+32]          // z*pM->_31, z*pM->_32, z*pM->_33, z*pM->_34

        addps   xmm2, [ecx + 48]        // Add the last row of the matrix
        mov     eax,  pOut
        addps   xmm2, xmm1
        addps   xmm2, xmm3
        movups  [eax], xmm2             // Output result
    }
}
