/* Pixel format table and helpers. */
#ifndef D3D_PIXELCONT_H
#define D3D_PIXELCONT_H
#include "device.h"
namespace D3D {
#define FMT_BITSPERPIXEL 0x3c
#define max(a,b) (((a) > (b)) ? (a) : (b))
#define D3DFORMAT_FORMAT_MASK 0xff00
#define D3DFORMAT_FORMAT_SHIFT 8
#define D3DFORMAT_USIZE_MASK 0xf00000
#define D3DFORMAT_USIZE_SHIFT 20
#define D3DFORMAT_VSIZE_MASK 0xf000000
#define D3DFORMAT_VSIZE_SHIFT 24
#define D3DSIZE_WIDTH_MASK 0xfff
#define D3DSIZE_HEIGHT_MASK 0xfff000
#define D3DSIZE_HEIGHT_SHIFT 12
#define D3DSIZE_PITCH_MASK 0xff000000
#define D3DSIZE_PITCH_SHIFT 24
#define D3DTEXTURE_PITCH_ALIGNMENT 64
extern const BYTE g_TextureFormat[];
bool IsCompressedD3DFORMAT(DWORD Format);
inline DWORD BitsPerPixelOfD3DFORMAT(DWORD Format)
{
    return g_TextureFormat[Format] & FMT_BITSPERPIXEL;
}
#define FMT_SWIZZLED 0x01
inline BOOL IsSwizzledD3DFORMAT(DWORD Format)
{
    return g_TextureFormat[Format] & FMT_SWIZZLED;
}
inline DWORD MinimumTextureSizeOfD3DFORMAT(DWORD Format)
{
    return IsCompressedD3DFORMAT(Format) ? 2 : 0;
}
namespace PixelJar {
inline D3DFORMAT GetFormat(D3DPixelContainer *p)
{
    return (D3DFORMAT)((p->Format & D3DFORMAT_FORMAT_MASK) >> D3DFORMAT_FORMAT_SHIFT);
}
inline DWORD GetLogWidth(D3DPixelContainer *p)
{
    return (p->Format & D3DFORMAT_USIZE_MASK) >> D3DFORMAT_USIZE_SHIFT;
}
inline DWORD GetLogHeight(D3DPixelContainer *p)
{
    return (p->Format & D3DFORMAT_VSIZE_MASK) >> D3DFORMAT_VSIZE_SHIFT;
}
inline DWORD GetBitsPerPixel(D3DPixelContainer *p)
{
    return BitsPerPixelOfD3DFORMAT(GetFormat(p));
}
__forceinline DWORD PitchFromSize(DWORD Size)
{
    return (((Size & D3DSIZE_PITCH_MASK) >> D3DSIZE_PITCH_SHIFT) + 1) * D3DTEXTURE_PITCH_ALIGNMENT;
}
inline DWORD GetLinearPitch(D3DPixelContainer *p)
{
    return PitchFromSize(p->Size);
}
inline DWORD GetLinearWidth(D3DPixelContainer *p)
{
    return (p->Size & D3DSIZE_WIDTH_MASK) + 1;
}
inline DWORD GetLinearHeight(D3DPixelContainer *p)
{
    return ((p->Size & D3DSIZE_HEIGHT_MASK) >> D3DSIZE_HEIGHT_SHIFT) + 1;
}
__forceinline DWORD GetWidth(D3DPixelContainer *p)
{
    DWORD Size = p->Size;
    if (!Size)
        return (1 << GetLogWidth(p));
    else
        return GetLinearWidth(p);
}
__forceinline DWORD GetHeight(D3DPixelContainer *p)
{
    DWORD Size = p->Size;

    if (!Size)
    {
        return (1 << GetLogHeight(p));
    }
    else
    {
        return GetLinearHeight(p);
    }
}
DWORD GetPitch(D3DPixelContainer *pPixels);
DWORD GetSlice(D3DPixelContainer *pPixels);
}
}
#endif
