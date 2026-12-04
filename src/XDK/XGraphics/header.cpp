// CompileFlags: /O1giy /GF /GX /Gz /Gy
/* Copyright (C) Microsoft Corporation. All Rights Reserved.
   Resource header construction; claims checked against the 4134 XBE.
   The 4134 library keeps its own copy of the format table and of
   EncodeFormat; IsCompressedD3DFORMAT and MinimumTextureSizeOfD3DFORMAT
   stay out of line here (unlike the D3D unit) and the debug validation is
   absent. */
#include "segments.h"
#include "../Win32.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef enum _D3DFORMAT {
    D3DFMT_A8R8G8B8 = 6,
    D3DFMT_X8R8G8B8 = 7,
    D3DFMT_R5G6B5 = 5,
    D3DFMT_X1R5G5B5 = 3,
    D3DFMT_A1R5G5B5 = 2,
    D3DFMT_D16 = 0x2c,
    D3DFMT_D24S8 = 0x2a,
    D3DFMT_F16 = 0x2d,
    D3DFMT_F24S8 = 0x2b,
    D3DFMT_DXT1 = 0x0c,
    D3DFMT_DXT2 = 0x0e,
    D3DFMT_DXT4 = 0x0f,
    D3DFMT_LIN_A8R8G8B8 = 0x12,
    D3DFMT_LIN_X8R8G8B8 = 0x1e,
    D3DFMT_LIN_R5G6B5 = 0x11,
    D3DFMT_LIN_X1R5G5B5 = 0x1c,
    D3DFMT_LIN_A1R5G5B5 = 0x10,
    D3DFMT_LIN_D16 = 0x30,
    D3DFMT_LIN_D24S8 = 0x2e,
    D3DFMT_LIN_F16 = 0x31,
    D3DFMT_LIN_F24S8 = 0x2f,
    D3DFMT_LIN_L8 = 0x13,
    D3DFMT_LIN_G8B8 = 0x17
} D3DFORMAT;
typedef enum _D3DCUBEMAP_FACES {
    D3DCUBEMAP_FACE_POSITIVE_X = 0,
    D3DCUBEMAP_FACE_NEGATIVE_X = 1,
    D3DCUBEMAP_FACE_POSITIVE_Y = 2,
    D3DCUBEMAP_FACE_NEGATIVE_Y = 3,
    D3DCUBEMAP_FACE_POSITIVE_Z = 4,
    D3DCUBEMAP_FACE_NEGATIVE_Z = 5
} D3DCUBEMAP_FACES;
#include "../D3D/d3d8.h"
#define D3DFORMAT_FORMAT_MASK 0xff00
#define D3DFORMAT_FORMAT_SHIFT 8
#define D3DFORMAT_MIPMAP_MASK 0xf0000
#define D3DFORMAT_MIPMAP_SHIFT 16
#define D3DFORMAT_USIZE_MASK 0xf00000
#define D3DFORMAT_USIZE_SHIFT 20
#define D3DFORMAT_VSIZE_MASK 0xf000000
#define D3DFORMAT_VSIZE_SHIFT 24
#define D3DFORMAT_PSIZE_MASK 0xf0000000
#define D3DFORMAT_PSIZE_SHIFT 28
#define D3DFORMAT_DIMENSION_SHIFT 4
#define D3DFORMAT_DMACHANNEL_A 1
#define D3DFORMAT_DMACHANNEL_B 2
#define D3DFORMAT_BORDERSOURCE_COLOR 8
#define D3DSIZE_WIDTH_MASK 0xfff
#define D3DSIZE_HEIGHT_MASK 0xfff000
#define D3DSIZE_HEIGHT_SHIFT 12
#define D3DSIZE_PITCH_MASK 0xff000000
#define D3DSIZE_PITCH_SHIFT 24
#define D3DTEXTURE_PITCH_ALIGNMENT 64
#define D3DTEXTURE_CUBEFACE_ALIGNMENT 128
#define DBG_CHECK(x) 0
#define DXGRIP(x) ((void)0)
#define ASSERT(x) ((void)0)
#define NODEFAULT(x) __assume(0)

// NV097 surface format field values.
enum {
    SURFACE_COLOR_X1R5G5B5 = 1,
    SURFACE_COLOR_R5G6B5 = 3,
    SURFACE_COLOR_X8R8G8B8 = 4,
    SURFACE_COLOR_A8R8G8B8 = 8,
    SURFACE_COLOR_B8 = 9,
    SURFACE_COLOR_G8B8 = 10,
    SURFACE_ZETA_16 = 0x10,
    SURFACE_ZETA_24S8 = 0x20,
    SURFACE_TYPE_PITCH = 0x100,
    SURFACE_TYPE_SWIZZLE = 0x200
};
#define D3DZ_MAX_D16 65535.0
#define D3DZ_MAX_D24S8 16777215.0
#define D3DZ_MAX_F16 511.9375
#define D3DZ_MAX_F24S8 1.0e30
#define ARRAYSIZE(x) (sizeof(x)/sizeof((x)[0]))
#define max(a,b) (((a) > (b)) ? (a) : (b))
#define FMT_RENDERTARGET 0x80
#define FMT_DEPTHBUFFER 0x40
#define FMT_BITSPERPIXEL 0x3c
#define FMT_LINEAR 0x02
#define FMT_SWIZZLED 0x01
#define FMT_32BPP 0x20
#define FMT_16BPP 0x10
#define FMT_8BPP 0x08
#define FMT_4BPP 0x04
#define WINAPI __stdcall
namespace XGRAPHICS {
// Address: 0x001BC778
extern const __declspec(selectany) BYTE g_TextureFormat[] =
{
    FMT_8BPP  |                    FMT_SWIZZLED,  // 0x00 D3DFMT_L8                   
    FMT_8BPP  |                    FMT_SWIZZLED,  // 0x01 D3DFMT_AL8                  
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x02 D3DFMT_A1R5G5B5             
    FMT_16BPP | FMT_RENDERTARGET | FMT_SWIZZLED,  // 0x03 D3DFMT_X1R5G5B5             
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x04 D3DFMT_A4R4G4B4             
    FMT_16BPP | FMT_RENDERTARGET | FMT_SWIZZLED,  // 0x05 D3DFMT_R5G6B5               
    FMT_32BPP | FMT_RENDERTARGET | FMT_SWIZZLED,  // 0x06 D3DFMT_A8R8G8B8             
    FMT_32BPP | FMT_RENDERTARGET | FMT_SWIZZLED,  // 0x07 D3DFMT_X8R8G8B8/D3DFMT_X8L8V8U8
    0,                                            // 0x08
    0,                                            // 0x09
    0,                                            // 0x0A
    FMT_8BPP  |                    FMT_SWIZZLED,  // 0x0B D3DFMT_P8                   
    FMT_4BPP,                                     // 0x0C D3DFMT_DXT1                 
    0,                                            // 0x0D
    FMT_8BPP,                                     // 0x0E D3DFMT_DXT2/D3DFMT_DXT3
    FMT_8BPP,                                     // 0x0F D3DFMT_DXT4/D3DFMT_DXT5
    FMT_16BPP |                    FMT_LINEAR,    // 0x10 D3DFMT_LIN_A1R5G5B5         
    FMT_16BPP | FMT_RENDERTARGET | FMT_LINEAR,    // 0x11 D3DFMT_LIN_R5G6B5           
    FMT_32BPP | FMT_RENDERTARGET | FMT_LINEAR,    // 0x12 D3DFMT_LIN_A8R8G8B8         
    FMT_8BPP  |                    FMT_LINEAR,    // 0x13 D3DFMT_LIN_L8               
    0,                                            // 0x14
    0,                                            // 0x15
    FMT_16BPP |                    FMT_LINEAR,    // 0x16 D3DFMT_LIN_R8B8             
    FMT_16BPP |                    FMT_LINEAR,    // 0x17 D3DFMT_LIN_G8B8             
    0,                                            // 0x18
    FMT_8BPP  |                    FMT_SWIZZLED,  // 0x19 D3DFMT_A8                   
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x1A D3DFMT_A8L8                 
    FMT_8BPP  |                    FMT_LINEAR,    // 0x1B D3DFMT_LIN_AL8              
    FMT_16BPP | FMT_RENDERTARGET | FMT_LINEAR,    // 0x1C D3DFMT_LIN_X1R5G5B5         
    FMT_16BPP |                    FMT_LINEAR,    // 0x1D D3DFMT_LIN_A4R4G4B4         
    FMT_32BPP | FMT_RENDERTARGET | FMT_LINEAR,    // 0x1E D3DFMT_LIN_X8R8G8B8         
    FMT_8BPP  |                    FMT_LINEAR,    // 0x1F D3DFMT_LIN_A8               
    FMT_16BPP |                    FMT_LINEAR,    // 0x20 D3DFMT_LIN_A8L8             
    0,                                            // 0x21
    0,                                            // 0x22
    0,                                            // 0x23
    FMT_32BPP,                                    // 0x24 D3DFMT_UYVY                 
    FMT_32BPP,                                    // 0x25 D3DFMT_YUY2                 
    0,                                            // 0x26
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x27 D3DFMT_R6G5B5/D3DFMT_L6V5U5
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x28 D3DFMT_G8B8/D3DFMT_V8U8
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x29 D3DFMT_R8B8                 
    FMT_32BPP | FMT_DEPTHBUFFER |  FMT_SWIZZLED,  // 0x2A D3DFMT_D24S8                
    FMT_32BPP | FMT_DEPTHBUFFER |  FMT_SWIZZLED,  // 0x2B D3DFMT_F24S8                
    FMT_16BPP | FMT_DEPTHBUFFER |  FMT_SWIZZLED,  // 0x2C D3DFMT_D16_LOCKABLE/D3DFMT_D16
    FMT_16BPP | FMT_DEPTHBUFFER |  FMT_SWIZZLED,  // 0x2D D3DFMT_F16                  
    FMT_32BPP | FMT_DEPTHBUFFER |  FMT_LINEAR,    // 0x2E D3DFMT_LIN_D24S8            
    FMT_32BPP | FMT_DEPTHBUFFER |  FMT_LINEAR,    // 0x2F D3DFMT_LIN_F24S8            
    FMT_16BPP | FMT_DEPTHBUFFER |  FMT_LINEAR,    // 0x30 D3DFMT_LIN_D16              
    FMT_16BPP | FMT_DEPTHBUFFER |  FMT_LINEAR,    // 0x31 D3DFMT_LIN_F16              
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x32 D3DFMT_L16                  
    FMT_32BPP |                    FMT_SWIZZLED,  // 0x33 D3DFMT_V16U16               
    0,                                            // 0x34
    FMT_16BPP |                    FMT_LINEAR,    // 0x35 D3DFMT_LIN_L16              
    0,                                            // 0x36
    FMT_16BPP |                    FMT_LINEAR,    // 0x37 D3DFMT_LIN_R6G5B5           
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x38 D3DFMT_R5G5B5A1             
    FMT_16BPP |                    FMT_SWIZZLED,  // 0x39 D3DFMT_R4G4B4A4             
    FMT_32BPP |                    FMT_SWIZZLED,  // 0x3A D3DFMT_A8B8G8R8/D3DFMT_Q8W8V8U8             
    FMT_32BPP |                    FMT_SWIZZLED,  // 0x3B D3DFMT_B8G8R8A8             
    FMT_32BPP |                    FMT_SWIZZLED,  // 0x3C D3DFMT_R8G8B8A8             
    FMT_16BPP |                    FMT_LINEAR,    // 0x3D D3DFMT_LIN_R5G5B5A1         
    FMT_16BPP |                    FMT_LINEAR,    // 0x3E D3DFMT_LIN_R4G4B4A4         
    FMT_32BPP |                    FMT_LINEAR,    // 0x3F D3DFMT_LIN_A8B8G8R8         
    FMT_32BPP |                    FMT_LINEAR,    // 0x40 D3DFMT_LIN_B8G8R8A8         
    FMT_32BPP |                    FMT_LINEAR,    // 0x41 D3DFMT_LIN_R8G8B8A8         
    0,                                            // 0x42
    0,                                            // 0x43
};

inline bool __stdcall IsCompressedD3DFORMAT(DWORD Format);
DWORD __fastcall Log2(DWORD Value);
inline DWORD BitsPerPixelOfD3DFORMAT(DWORD Format)
{
    return g_TextureFormat[Format] & FMT_BITSPERPIXEL;
}
inline BOOL IsValidDepthBufferD3DFORMAT(DWORD Format)
{
    return g_TextureFormat[Format] & FMT_DEPTHBUFFER;
}
inline BOOL IsSwizzledD3DFORMAT(D3DFORMAT Format)
{
    return g_TextureFormat[Format] & FMT_SWIZZLED;
}
inline DWORD CalcPitch(DWORD Width, DWORD TexelSize)
{
    return (Width * TexelSize / 8 + D3DTEXTURE_PITCH_ALIGNMENT - 1) & ~(D3DTEXTURE_PITCH_ALIGNMENT - 1);
}

// Address: 0x001BBAC0
// Status: matching
// Inline in the platform header (header.h) but emitted out of line here. Declared
// inline: VC7 then does not rely on the registers this COMDAT body leaves
// alone, and EncodeFormat keeps LogDepth in esi across MinimumTextureSizeOfD3DFORMAT
// as the original does (with a plain definition it keeps it in edx).
inline bool __stdcall IsCompressedD3DFORMAT(
    DWORD Format
    )
{
    switch(Format)
    {
    case D3DFMT_DXT1:
    case D3DFMT_DXT2:  // DXT3
    case D3DFMT_DXT4:  // DXT4
        return true;
    }

    return false;
}

// Address: 0x001BBADC
// Status: matching
DWORD __fastcall Log2(DWORD Value)
{
    __asm bsf eax, Value
}

// Address: 0x001BBAE8
// Status: matching
DWORD __stdcall MinimumTextureSizeOfD3DFORMAT(DWORD Format)
{
    return IsCompressedD3DFORMAT(Format) ? 2 : 0;
}

// The extra bool before isCubeMap selects DMA channel A or B in the format
// word (XGSetSurfaceHeader passes true).
// Address: 0x001BBAFB
// Status: matching
DWORD __stdcall EncodeFormat(
        DWORD Width,
        DWORD Height,
        DWORD Depth,
        DWORD Levels,
        D3DFORMAT D3DFormat,
        DWORD Pitch,
        bool DmaChannelB,
        bool isCubeMap,
        bool isVolume,
        DWORD *pFormat,
        DWORD *pSize
        )
    {
        if (DBG_CHECK(TRUE))
        {
            if (!Width || !Height || !Depth)
            {
                DXGRIP("PixelJar::EncodeFormat - All texture dimensions must be at least 1 texel.");
            }

            if (IsSwizzledD3DFORMAT(D3DFormat) || IsCompressedD3DFORMAT(D3DFormat))
            {
                if (Depth > 1)
                {
                    if (Width > 512)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Volume texture width is larger than the 512 texel maximum.");
                    }

                    if (Height > 512)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Volume texture height is larger than the 512 texel maximum.");
                    }

                    if (Depth > 512)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Volume texture depth is larger than the 512 texel maximum.");
                    }

                    if (isCubeMap)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Volume textures cannot be cube mapped.");
                    }

                    if (IsValidDepthBufferD3DFORMAT(D3DFormat))
                    {
                        DXGRIP("PixelJar::EncodeFormat - Volume textures cannot have a depth format.");
                    }
                }
                else
                {
                    if (Width > 4096)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Texture width is larger than the 4096 texel maximum.");
                    }

                    if (Height > 4096)
                    {
                        DXGRIP("PixelJar::EncodeFormat - Texture height is larger than the 4096 texel maximum.");
                    }
                }

                if ((Width & (Width - 1)) || (Height & (Height - 1)) || (Depth & (Depth - 1)))
                {
                    DXGRIP("PixelJar::EncodeFormat - Each dimension of a swizzled texture must be a power of 2.");
                }

                if (Levels > 16)
                {
                    DXGRIP("PixelJar::EncodeFormat - Texture mipmap level count is larger than the 16 level maximum.");
                }

                if (isCubeMap && IsValidDepthBufferD3DFORMAT(D3DFormat))
                {
                    DXGRIP("PixelJar::EncodeFormat - Depth format textures cannot be cube mapped.");
                }

                if (isCubeMap && Width != Height)
                {
                    DXGRIP("PixelJar::EncodeFormat - Cube maps must be square (width == height).");
                }
            }
            else
            {
                if (Depth != 1)
                {
                    DXGRIP("PixelJar::EncodeFormat - Non swizzled and non compressed textures cannot be a volume texture.");
                }

                if (Width > 4096)
                {
                    DXGRIP("PixelJar::EncodeFormat - Texture width is larger than the 4096 texel maximum.");
                }

                if (Height > 4096)
                {
                    DXGRIP("PixelJar::EncodeFormat - Texture height is larger than the 4096 texel maximum.");
                }

                if (Levels > 1)
                {
                    DXGRIP("PixelJar::EncodeFormat - Non swizzled and non compressed textures cannot be mip mapped.");
                }

                if (isCubeMap)
                {
                    DXGRIP("PixelJar::EncodeFormat - Non swizzled and non compressed textures cannot be cube mapped.");
                }
            }
        }

        DWORD TexelSize = BitsPerPixelOfD3DFORMAT(D3DFormat);
        DWORD Size = 0;

        DWORD LogWidth;
        DWORD LogHeight;
        DWORD LogDepth;
        DWORD SizeWidth;
        DWORD SizeHeight;

        // Swizzed and compressed textures are always power-of-2.  Linear textures are always
        // treated a non power-of-2.
        //
        if (IsSwizzledD3DFORMAT(D3DFormat) || IsCompressedD3DFORMAT(D3DFormat))
        {
            LogWidth = Log2(Width);
            LogHeight = Log2(Height);
            LogDepth = Log2(Depth);
            SizeWidth = 0;
            SizeHeight = 0;

            DWORD LogMin = MinimumTextureSizeOfD3DFORMAT(D3DFormat);

            if (Levels == 0)
            {
                Levels = max(LogWidth, max(LogHeight, LogDepth)) + 1;
            }
            else if (DBG_CHECK(Levels > max(LogWidth, max(LogHeight, LogDepth)) + 1))
            {
                DXGRIP("PixelJar::EncodeFormat - too many mip levels were specified for this texture.");
            }

            // Figure out the total size of the texture.
            DWORD CurrentLevel;
            DWORD CurrentWidth = LogWidth;
            DWORD CurrentHeight = LogHeight;
            DWORD CurrentDepth = LogDepth;
            DWORD LogSize;

            for (CurrentLevel = Levels; CurrentLevel; CurrentLevel--)
            {
                LogSize = max(CurrentWidth, LogMin) + max(CurrentHeight, LogMin) + CurrentDepth;

                Size += (1 << LogSize) * TexelSize / 8;

                if (CurrentWidth > 0)
                {
                    CurrentWidth--;
                }

                if (CurrentHeight > 0)
                {
                    CurrentHeight--;
                }

                if (CurrentDepth > 0)
                {
                    CurrentDepth--;
                }
            }

            if (isCubeMap)
            {
                Size = (Size + D3DTEXTURE_CUBEFACE_ALIGNMENT - 1)
                         & ~(D3DTEXTURE_CUBEFACE_ALIGNMENT - 1);

                Size *= 6;
            }
        }

        // Non Power-of-2 texture.
        else
        {
            // What should these be set to for one of these?
            LogWidth = LogHeight = LogDepth = 0;

            // Just set the level appropriately.  We don't support mipmaps on non-swizzled
            // textures so just set it to 1.
            //
            if (Levels == 0)
            {
                Levels = 1;
            }

            if (Pitch == 0)
            {
                Pitch = CalcPitch(Width, TexelSize);
            }

            SizeWidth = Width;
            SizeHeight = Height;

            Size = Pitch * Height;
        }

        // Build the format.
        *pFormat =    (isCubeMap ? 0x00000004 : 0)
                    | (isVolume ? 3 : 2) << D3DFORMAT_DIMENSION_SHIFT /* UNDONE: verify */
                    | D3DFormat << D3DFORMAT_FORMAT_SHIFT
                    | Levels << D3DFORMAT_MIPMAP_SHIFT
                    | LogWidth << D3DFORMAT_USIZE_SHIFT
                    | LogHeight << D3DFORMAT_VSIZE_SHIFT
                    | LogDepth << D3DFORMAT_PSIZE_SHIFT
                    | (DmaChannelB ? D3DFORMAT_DMACHANNEL_B : D3DFORMAT_DMACHANNEL_A)
                    | D3DFORMAT_BORDERSOURCE_COLOR;

        if (SizeWidth)
        {
            *pSize   =    (SizeWidth - 1)
                        | (SizeHeight - 1) << D3DSIZE_HEIGHT_SHIFT
                        | ((Pitch  / D3DTEXTURE_PITCH_ALIGNMENT) - 1) << D3DSIZE_PITCH_SHIFT;

            // Make sure we didn't overflow/underflow.
            ASSERT((*pSize & D3DSIZE_WIDTH_MASK) + 1 == SizeWidth);
            ASSERT(((*pSize & D3DSIZE_HEIGHT_MASK) >> D3DSIZE_HEIGHT_SHIFT) + 1 == SizeHeight);
        }
        else
        {
            *pSize = 0;
        }

        return Size;
    }

struct IDirect3DSurface8 : D3DPixelContainer
{
    DWORD Parent;
};
struct IDirect3DResource8 : D3DResource {};

}

#define D3DCOMMON_TYPE_SURFACE 0x00050000

// Address: 0x001BBCA5
// Status: matching
extern "C"
void WINAPI XGSetSurfaceHeader(
    UINT Width,
    UINT Height,
    D3DFORMAT Format,
    XGRAPHICS::IDirect3DSurface8* pSurface,
    UINT Data,
    UINT Pitch
    )
{
    XGRAPHICS::EncodeFormat(Width,
                            Height,
                            1,
                            1,
                            Format,
                            Pitch,
                            true,
                            false,
                            false,
                            &pSurface->Format,
                            &pSurface->Size);

    pSurface->Common  = /* initial refcount */ 1 | D3DCOMMON_TYPE_SURFACE;
    pSurface->Lock    = 0;
    pSurface->Data    = Data;
    pSurface->Parent  = 0;
}

// Address: 0x001BBCE8
// Status: matching
extern "C"
void WINAPI XGSetVertexBufferHeader(
    UINT Length,
    DWORD Usage,
    DWORD FVF,
    DWORD Pool,
    XGRAPHICS::IDirect3DResource8 *pBuffer,
    UINT Data
    )
{
    pBuffer->Common = /* initial refcount */ 1 | 0;
    pBuffer->Data = Data;
    pBuffer->Lock = 0;
}

// Address: 0x001BBD00
// Status: matching
extern "C"
void WINAPI XGSetIndexBufferHeader(
    UINT Length,
    DWORD Usage,
    DWORD Format,
    DWORD Pool,
    XGRAPHICS::IDirect3DResource8 *pBuffer,
    UINT Data
    )
{
    pBuffer->Common = /* initial refcount */ 1 | 0x00010000;
    pBuffer->Data = Data;
    pBuffer->Lock = 0;
}
