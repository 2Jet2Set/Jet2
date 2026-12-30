// The parts of the Xbox's Direct3D 8 the game uses. Included by xtl.h. The device's functions are plain functions
// (host/d3d8.cpp), and host/xd3d.h is the host's side.
#pragma once

typedef struct Direct3D Direct3D;
typedef struct D3DDevice D3DDevice;
typedef struct D3DResource D3DResource;
typedef struct D3DBaseTexture D3DBaseTexture;
typedef struct D3DTexture D3DTexture;
typedef struct D3DVolumeTexture D3DVolumeTexture;
typedef struct D3DVertexBuffer D3DVertexBuffer;
typedef struct D3DIndexBuffer D3DIndexBuffer;
typedef struct D3DSurface D3DSurface;
typedef Direct3D IDirect3D8;
typedef D3DDevice IDirect3DDevice8;
typedef DWORD D3DCOLOR, D3DPOOL, D3DMULTISAMPLE_TYPE, D3DBACKBUFFER_TYPE, D3DSHADERCONSTANTMODE;

// constants

#define D3DPOOL_DEFAULT 0x0
#define D3DUSAGE_DEPTHSTENCIL 0x2
#define D3DUSAGE_WRITEONLY 0x8
#define D3DUSAGE_POINTS 0x40
#define D3DUSAGE_DYNAMIC 0x200
#define D3DFVF_POSITION_MASK 0xE
#define D3DUSAGE_RENDERTARGET 0x1
#define D3DMULTISAMPLE_NONE 0x11
#define D3DBACKBUFFER_TYPE_MONO 0x0
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x40
#define D3DFVF_DIFFUSE 0x40
#define D3DFVF_XYZRHW 0x4
#define D3DTA_CURRENT 0x1
#define D3DTA_DIFFUSE 0x0
#define D3DTA_TEXTURE 0x2
#define D3D_SDK_VERSION 0
#define D3DADAPTER_DEFAULT 0
#define D3DFVF_XYZ 0x2
#define D3DFVF_XYZB1 0x6
#define D3DFVF_XYZB2 0x8
#define D3DFVF_XYZB3 0xA
#define D3DFVF_XYZB4 0xC
#define D3DFVF_NORMAL 0x10
#define D3DFVF_SPECULAR 0x80
#define D3DFVF_TEXCOUNT_MASK 0xF00
#define D3DFVF_TEX0 0x0
#define D3DFVF_TEX1 0x100
#define D3DFVF_TEX2 0x200
#define D3DFVF_TEX3 0x300
#define D3DFVF_TEX4 0x400
#define D3DFVF_TEXTUREFORMAT1 3
#define D3DFVF_TEXTUREFORMAT2 0
#define D3DFVF_TEXTUREFORMAT3 1
#define D3DFVF_TEXTUREFORMAT4 2
#define D3DFVF_TEXCOORDSIZE1(n) (D3DFVF_TEXTUREFORMAT1 << ((n) * 2 + 16))
#define D3DFVF_TEXCOORDSIZE2(n) D3DFVF_TEXTUREFORMAT2
#define D3DFVF_TEXCOORDSIZE3(n) (D3DFVF_TEXTUREFORMAT3 << ((n) * 2 + 16))
#define D3DFVF_TEXCOORDSIZE4(n) (D3DFVF_TEXTUREFORMAT4 << ((n) * 2 + 16))
#define D3DVSD_STREAM(n) (0x20000000 | (n))
#define D3DVSD_REG(n, type) (0x40000000 | (type) << 16 | (n))
#define D3DVSD_END() 0xFFFFFFFF
#define D3DVSDT_FLOAT1 0x12
#define D3DVSDT_FLOAT2 0x22
#define D3DVSDT_FLOAT3 0x32
#define D3DVSDT_FLOAT4 0x42
#define D3DVSDT_D3DCOLOR 0x40
#define D3DVSDT_PBYTE4 0x44
#define D3DVSDE_VERTEX (-1)
#define D3DVSDE_DIFFUSE 3
#define D3DVSDE_SPECULAR 4
#define D3DVSDE_TEXCOORD0 9
#define D3DVS_VERSION(major, minor) (0xFFFE0000 | (major) << 8 | (minor))
#define D3DPS_VERSION(major, minor) (0xFFFF0000 | (major) << 8 | (minor))
#define D3DLOCK_NOOVERWRITE 0x20
#define D3DCLEAR_ZBUFFER 0x1
#define D3DCLEAR_STENCIL 0x2
#define D3DCLEAR_TARGET 0xF0
#define D3DSWAP_DEFAULT 0
#define D3DSWAP_BYPASSCOPY 2
#define D3DSWAP_FINISH 4
#define D3DPRESENT_INTERVAL_ONE 1
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000
#define D3DPRESENTFLAG_WIDESCREEN 0x10
#define D3DPRESENTFLAG_INTERLACED 0x20
#define D3DPRESENTFLAG_PROGRESSIVE 0x40
#define D3DPRESENTFLAG_10X11PIXELASPECTRATIO 0x100
#define D3DTSS_TCI_CAMERASPACENORMAL 0x10000
#define D3DTSS_TCI_CAMERASPACEPOSITION 0x20000
#define D3DTILE_ALIGNMENT 0x4000
#define D3DTILE_FLAGS_Z16BITS 0x0
#define D3DTILE_FLAGS_Z32BITS 0x4000000
#define D3DTILE_FLAGS_ZBUFFER 0x1
#define D3DTILE_FLAGS_ZCOMPRESS 0x80000000
#define D3DDIRTYFLAG_COMBINERS 0x800
#define D3DDIRTYFLAG_LIGHTS 0x1000
#define D3DDIRTYFLAG_POINTPARAMS 0x100
#define D3DDIRTYFLAG_SHADER_STAGE_PROGRAM 0x4000
#define D3DDIRTYFLAG_SPECFOG_COMBINER 0x2000
#define D3DDIRTYFLAG_TEXTURE_STATE 0xf
#define D3DDIRTYFLAG_TEXTURE_STATE_0 0x1
#define D3DDIRTYFLAG_TEXTURE_TRANSFORM 0x400
#define D3DDIRTYFLAG_TRANSFORM 0x200

typedef enum _D3DDEVTYPE {
	D3DDEVTYPE_HAL = 1
} D3DDEVTYPE;
typedef enum _D3DRESOURCETYPE {
	D3DRTYPE_SURFACE = 1, D3DRTYPE_TEXTURE = 3, D3DRTYPE_VOLUMETEXTURE
} D3DRESOURCETYPE;
typedef enum _D3DSWAPEFFECT {
	D3DSWAPEFFECT_DISCARD = 1, D3DSWAPEFFECT_COPY = 3
} D3DSWAPEFFECT;
typedef enum _D3DFORMAT {
	D3DFMT_UNKNOWN = 0xFFFFFFFF, D3DFMT_L8 = 0, D3DFMT_A1R5G5B5 = 2, D3DFMT_X1R5G5B5, D3DFMT_A4R4G4B4, D3DFMT_R5G6B5,
	D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_DXT1 = 0xC, D3DFMT_DXT2 = 0xE, D3DFMT_DXT3 = 0xE, D3DFMT_DXT4 = 0xF,
	D3DFMT_DXT5 = 0xF, D3DFMT_LIN_A1R5G5B5, D3DFMT_LIN_R5G6B5, D3DFMT_LIN_A8R8G8B8, D3DFMT_LIN_L8,
	D3DFMT_LIN_X1R5G5B5 = 0x1C, D3DFMT_LIN_A4R4G4B4, D3DFMT_LIN_X8R8G8B8, D3DFMT_L6V5U5 = 0x27, D3DFMT_V8U8,
	D3DFMT_LIN_D24S8 = 0x2E, D3DFMT_LIN_D16 = 0x30, D3DFMT_VERTEXDATA = 0x64, D3DFMT_INDEX16
} D3DFORMAT;
typedef enum _D3DPRIMITIVETYPE {
	D3DPT_POINTLIST = 1, D3DPT_LINELIST, D3DPT_LINESTRIP = 4, D3DPT_TRIANGLELIST, D3DPT_TRIANGLESTRIP,
	D3DPT_QUADLIST = 8
} D3DPRIMITIVETYPE;
typedef enum _D3DTRANSFORMSTATETYPE {
	D3DTS_VIEW, D3DTS_PROJECTION, D3DTS_TEXTURE0, D3DTS_WORLD = 6, D3DTS_WORLD1, D3DTS_WORLD2, D3DTS_WORLD3
} D3DTRANSFORMSTATETYPE;
typedef enum _D3DLIGHTTYPE {
	D3DLIGHT_POINT = 1, D3DLIGHT_DIRECTIONAL = 3
} D3DLIGHTTYPE;
typedef enum _D3DRENDERSTATETYPE {
	D3DRS_ZFUNC = 57, D3DRS_ALPHAFUNC, D3DRS_ALPHABLENDENABLE, D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF, D3DRS_SRCBLEND, D3DRS_DESTBLEND,
	D3DRS_ZWRITEENABLE, D3DRS_DITHERENABLE, D3DRS_SHADEMODE, D3DRS_STENCILZFAIL = 68, D3DRS_STENCILPASS, D3DRS_STENCILFUNC,
	D3DRS_STENCILREF, D3DRS_STENCILMASK, D3DRS_STENCILWRITEMASK, D3DRS_BLENDOP, D3DRS_SIMPLE_MAX = 82, D3DRS_FOGENABLE = 82, D3DRS_FOGTABLEMODE, D3DRS_FOGSTART, D3DRS_FOGEND,
	D3DRS_FOGDENSITY, D3DRS_RANGEFOGENABLE, D3DRS_LIGHTING = 92, D3DRS_SPECULARENABLE, D3DRS_LOCALVIEWER,
	D3DRS_COLORVERTEX, D3DRS_SPECULARMATERIALSOURCE = 100, D3DRS_DIFFUSEMATERIALSOURCE, D3DRS_AMBIENTMATERIALSOURCE,
	D3DRS_EMISSIVEMATERIALSOURCE, D3DRS_AMBIENT = 105, D3DRS_POINTSIZE, D3DRS_POINTSIZE_MIN, D3DRS_POINTSPRITEENABLE,
	D3DRS_POINTSCALEENABLE, D3DRS_POINTSCALE_A, D3DRS_POINTSCALE_B, D3DRS_POINTSCALE_C, D3DRS_POINTSIZE_MAX,
	D3DRS_DEFERRED_MAX = 117, D3DRS_PSTEXTUREMODES = 117, D3DRS_VERTEXBLEND, D3DRS_FOGCOLOR, D3DRS_FILLMODE,
	D3DRS_BACKFILLMODE, D3DRS_TWOSIDEDLIGHTING, D3DRS_NORMALIZENORMALS, D3DRS_ZENABLE, D3DRS_STENCILENABLE,
	D3DRS_STENCILFAIL, D3DRS_FRONTFACE, D3DRS_CULLMODE, D3DRS_TEXTUREFACTOR, D3DRS_ZBIAS, D3DRS_LOGICOP,
	D3DRS_EDGEANTIALIAS, D3DRS_MULTISAMPLEANTIALIAS, D3DRS_MULTISAMPLEMASK, D3DRS_MULTISAMPLEMODE,
	D3DRS_MULTISAMPLERENDERTARGETMODE, D3DRS_SHADOWFUNC, D3DRS_LINEWIDTH, D3DRS_DXT1NOISEENABLE, D3DRS_YUVENABLE,
	D3DRS_OCCLUSIONCULLENABLE, D3DRS_STENCILCULLENABLE, D3DRS_ROPZCMPALWAYSREAD, D3DRS_ROPZREAD,
	D3DRS_DONOTCULLUNCOMPRESSED
} D3DRENDERSTATETYPE;
typedef enum _D3DTEXTURESTAGESTATETYPE {
	D3DTSS_ADDRESSU, D3DTSS_ADDRESSV, D3DTSS_ADDRESSW, D3DTSS_MAGFILTER, D3DTSS_MINFILTER, D3DTSS_MIPFILTER, D3DTSS_MIPMAPLODBIAS, D3DTSS_COLORKEYOP = 9,
	D3DTSS_DEFERRED_TEXTURE_STATE_MAX = 12, D3DTSS_COLOROP = 12, D3DTSS_COLORARG1 = 14, D3DTSS_COLORARG2,
	D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1 = 18, D3DTSS_ALPHAARG2, D3DTSS_TEXTURETRANSFORMFLAGS = 21, D3DTSS_DEFERRED_MAX,
	D3DTSS_BUMPENVMAT00 = 22, D3DTSS_BUMPENVMAT01, D3DTSS_BUMPENVMAT11, D3DTSS_BUMPENVMAT10, D3DTSS_BUMPENVLSCALE,
	D3DTSS_BUMPENVLOFFSET, D3DTSS_TEXCOORDINDEX, D3DTSS_BORDERCOLOR, D3DTSS_COLORKEYCOLOR
} D3DTEXTURESTAGESTATETYPE;

// state values
enum {
	D3DBLEND_ZERO = 0, D3DBLEND_ONE, D3DBLEND_SRCCOLOR = 0x300, D3DBLEND_INVSRCCOLOR, D3DBLEND_SRCALPHA,
	D3DBLEND_INVSRCALPHA, D3DBLEND_DESTALPHA, D3DBLEND_INVDESTALPHA, D3DBLEND_DESTCOLOR, D3DBLEND_INVDESTCOLOR
};
enum {
	D3DCMP_NEVER = 0x200, D3DCMP_LESS, D3DCMP_EQUAL, D3DCMP_LESSEQUAL, D3DCMP_GREATER, D3DCMP_NOTEQUAL,
	D3DCMP_GREATEREQUAL, D3DCMP_ALWAYS
};
enum {
	D3DSTENCILOP_KEEP = 0x1e00, D3DSTENCILOP_ZERO = 0, D3DSTENCILOP_REPLACE = 0x1e01, D3DSTENCILOP_INCRSAT,
	D3DSTENCILOP_DECRSAT, D3DSTENCILOP_INVERT = 0x150a, D3DSTENCILOP_INCR = 0x8507, D3DSTENCILOP_DECR
};
enum {
	D3DCULL_NONE = 0, D3DCULL_CW = 0x900, D3DCULL_CCW
};
enum {
	D3DFILL_POINT = 0x1b00, D3DFILL_WIREFRAME, D3DFILL_SOLID
};
enum {
	D3DBLENDOP_ADD = 0x8006, D3DVBF_DISABLE = 0, D3DMCS_MATERIAL = 0, D3DMCS_COLOR1, D3DMCS_COLOR2
};
enum {
	D3DTADDRESS_WRAP = 1, D3DTADDRESS_MIRROR, D3DTADDRESS_CLAMP
};
enum {
	D3DTTFF_DISABLE = 0, D3DTTFF_COUNT2 = 2, D3DTTFF_COUNT3, D3DTTFF_PROJECTED = 0x100, D3DTCOLORKEYOP_DISABLE = 0
};
enum {
	D3DSHADE_FLAT = 0x1d00, D3DSHADE_GOURAUD
};
enum {
	D3DFOG_NONE = 0, D3DFOG_LINEAR = 3
};
enum {
	D3DTOP_DISABLE = 1, D3DTOP_SELECTARG1, D3DTOP_SELECTARG2, D3DTOP_MODULATE, D3DTOP_MODULATE2X, D3DTOP_MODULATE4X,
	D3DTOP_ADD, D3DTOP_ADDSIGNED, D3DTOP_ADDSIGNED2X, D3DTOP_SUBTRACT, D3DTOP_ADDSMOOTH, D3DTOP_BLENDDIFFUSEALPHA,
	D3DTOP_BLENDTEXTUREALPHA = 14, D3DTOP_BLENDFACTORALPHA, D3DTOP_BLENDTEXTUREALPHAPM, D3DTOP_BLENDCURRENTALPHA = 13,
	D3DTOP_PREMODULATE = 17, D3DTOP_MODULATEALPHA_ADDCOLOR, D3DTOP_MODULATECOLOR_ADDALPHA,
	D3DTOP_MODULATEINVALPHA_ADDCOLOR, D3DTOP_MODULATEINVCOLOR_ADDALPHA, D3DTOP_DOTPRODUCT3, D3DTOP_MULTIPLYADD,
	D3DTOP_LERP, D3DTOP_BUMPENVMAP, D3DTOP_BUMPENVMAPLUMINANCE
};
enum {
	D3DTEXF_NONE = 0, D3DTEXF_POINT, D3DTEXF_LINEAR
};

// D3DCAPS8
enum {
	D3DCAPS2_FULLSCREENGAMMA = 0x20000
};
enum {
	D3DDEVCAPS_HWTRANSFORMANDLIGHT = 0x10000, D3DDEVCAPS_NPATCHES = 0x1000000
};
enum {
	D3DPBLENDCAPS_DESTALPHA = 0x40, D3DPBLENDCAPS_DESTCOLOR = 0x100, D3DPBLENDCAPS_INVDESTALPHA = 0x80,
	D3DPBLENDCAPS_INVDESTCOLOR = 0x200, D3DPBLENDCAPS_INVSRCALPHA = 0x20, D3DPBLENDCAPS_INVSRCCOLOR = 0x8,
	D3DPBLENDCAPS_ONE = 0x2, D3DPBLENDCAPS_SRCALPHA = 0x10, D3DPBLENDCAPS_SRCCOLOR = 0x4, D3DPBLENDCAPS_ZERO = 0x1
};
enum {
	D3DPCMPCAPS_ALWAYS = 0x80, D3DPCMPCAPS_EQUAL = 0x4, D3DPCMPCAPS_GREATER = 0x10, D3DPCMPCAPS_GREATEREQUAL = 0x40,
	D3DPCMPCAPS_LESS = 0x2, D3DPCMPCAPS_LESSEQUAL = 0x8, D3DPCMPCAPS_NEVER = 0x1, D3DPCMPCAPS_NOTEQUAL = 0x20
};
enum {
	D3DPMISCCAPS_CULLCCW = 0x40, D3DPMISCCAPS_CULLCW = 0x20, D3DPMISCCAPS_CULLNONE = 0x10, D3DPMISCCAPS_MASKZ = 0x2
};
enum {
	D3DPRASTERCAPS_DITHER = 0x1, D3DPRASTERCAPS_FOGTABLE = 0x100, D3DPRASTERCAPS_WBUFFER = 0x40000
};
enum {
	D3DPTADDRESSCAPS_CLAMP = 0x4, D3DPTADDRESSCAPS_INDEPENDENTUV = 0x10, D3DPTADDRESSCAPS_MIRROR = 0x2,
	D3DPTADDRESSCAPS_WRAP = 0x1
};
enum {
	D3DPTEXTURECAPS_ALPHA = 0x4, D3DPTEXTURECAPS_CUBEMAP = 0x800, D3DPTEXTURECAPS_MIPMAP = 0x4000,
	D3DPTEXTURECAPS_PROJECTED = 0x400, D3DPTEXTURECAPS_VOLUMEMAP = 0x2000
};
enum {
	D3DPTFILTERCAPS_MAGFAFLATCUBIC = 0x8000000, D3DPTFILTERCAPS_MAGFGAUSSIANCUBIC = 0x10000000,
	D3DPTFILTERCAPS_MAGFLINEAR = 0x2000000, D3DPTFILTERCAPS_MAGFPOINT = 0x1000000,
	D3DPTFILTERCAPS_MIPFLINEAR = 0x20000, D3DPTFILTERCAPS_MIPFPOINT = 0x10000
};
enum {
	D3DSTENCILCAPS_DECR = 0x80, D3DSTENCILCAPS_DECRSAT = 0x10, D3DSTENCILCAPS_INCR = 0x40,
	D3DSTENCILCAPS_INCRSAT = 0x8, D3DSTENCILCAPS_INVERT = 0x20, D3DSTENCILCAPS_KEEP = 0x1,
	D3DSTENCILCAPS_REPLACE = 0x4, D3DSTENCILCAPS_ZERO = 0x2
};
enum {
	D3DTEXOPCAPS_ADD = 0x40, D3DTEXOPCAPS_ADDSIGNED = 0x80, D3DTEXOPCAPS_ADDSIGNED2X = 0x100,
	D3DTEXOPCAPS_ADDSMOOTH = 0x400, D3DTEXOPCAPS_BLENDCURRENTALPHA = 0x8000, D3DTEXOPCAPS_BLENDDIFFUSEALPHA = 0x800,
	D3DTEXOPCAPS_BLENDFACTORALPHA = 0x2000, D3DTEXOPCAPS_BLENDTEXTUREALPHA = 0x1000,
	D3DTEXOPCAPS_BLENDTEXTUREALPHAPM = 0x4000, D3DTEXOPCAPS_BUMPENVMAP = 0x200000,
	D3DTEXOPCAPS_BUMPENVMAPLUMINANCE = 0x400000, D3DTEXOPCAPS_DISABLE = 0x1, D3DTEXOPCAPS_DOTPRODUCT3 = 0x800000,
	D3DTEXOPCAPS_LERP = 0x2000000, D3DTEXOPCAPS_MODULATE = 0x8, D3DTEXOPCAPS_MODULATE2X = 0x10,
	D3DTEXOPCAPS_MODULATE4X = 0x20, D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR = 0x20000,
	D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA = 0x40000, D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR = 0x80000,
	D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA = 0x100000, D3DTEXOPCAPS_MULTIPLYADD = 0x1000000,
	D3DTEXOPCAPS_PREMODULATE = 0x10000, D3DTEXOPCAPS_SELECTARG1 = 0x2, D3DTEXOPCAPS_SELECTARG2 = 0x4,
	D3DTEXOPCAPS_SUBTRACT = 0x200
};
enum {
	D3DVTXPCAPS_DIRECTIONALLIGHTS = 0x8, D3DVTXPCAPS_MATERIALSOURCE7 = 0x2, D3DVTXPCAPS_POSITIONALLIGHTS = 0x10,
	D3DVTXPCAPS_TEXGEN = 0x1, D3DVTXPCAPS_TWEENING = 0x40
};

// structures

typedef struct _D3DVECTOR { float x, y, z; } D3DVECTOR;
typedef struct _D3DCOLORVALUE { float r, g, b, a; } D3DCOLORVALUE;
typedef struct _D3DRECT { LONG x1, y1, x2, y2; } D3DRECT;
typedef struct _D3DBOX { UINT Left, Top, Right, Bottom, Front, Back; } D3DBOX;
typedef struct _D3DMATRIX {
	union {
		struct {
			float _11, _12, _13, _14;
			float _21, _22, _23, _24;
			float _31, _32, _33, _34;
			float _41, _42, _43, _44;
		};
		float m[4][4];
	};
} D3DMATRIX;
typedef struct _D3DVIEWPORT8 { DWORD X, Y, Width, Height; float MinZ, MaxZ; } D3DVIEWPORT8;
typedef struct _D3DMATERIAL8 { D3DCOLORVALUE Diffuse, Ambient, Specular, Emissive; float Power; } D3DMATERIAL8;
typedef struct _D3DLIGHT8 {
	D3DLIGHTTYPE Type;
	D3DCOLORVALUE Diffuse, Specular, Ambient;
	D3DVECTOR Position, Direction;
	float Range, Falloff, Attenuation0, Attenuation1, Attenuation2, Theta, Phi;
} D3DLIGHT8;
typedef struct _D3DDISPLAYMODE { UINT Width, Height, RefreshRate; DWORD Flags; D3DFORMAT Format; } D3DDISPLAYMODE;
typedef struct _D3DPRESENT_PARAMETERS_ {
	UINT BackBufferWidth, BackBufferHeight;
	D3DFORMAT BackBufferFormat;
	UINT BackBufferCount;
	D3DMULTISAMPLE_TYPE MultiSampleType;
	D3DSWAPEFFECT SwapEffect;
	HWND hDeviceWindow;
	BOOL Windowed, EnableAutoDepthStencil;
	D3DFORMAT AutoDepthStencilFormat;
	DWORD Flags;
	UINT FullScreen_RefreshRateInHz, FullScreen_PresentationInterval;
	D3DSurface * BufferSurfaces[3];
	D3DSurface * DepthStencilSurface;
} D3DPRESENT_PARAMETERS;
typedef struct _D3DGAMMARAMP { BYTE red[256], green[256], blue[256]; } D3DGAMMARAMP;
typedef struct _D3DSURFACE_DESC {
	D3DFORMAT Format;
	D3DRESOURCETYPE Type;
	DWORD Usage;
	UINT Size;
	D3DMULTISAMPLE_TYPE MultiSampleType;
	UINT Width, Height;
} D3DSURFACE_DESC;
typedef struct _D3DLOCKED_RECT { INT Pitch; void * pBits; } D3DLOCKED_RECT;
typedef struct _D3DLOCKED_BOX { INT RowPitch, SlicePitch; void * pBits; } D3DLOCKED_BOX;
typedef struct _D3DRASTER_STATUS { BOOL InVBlank; UINT ScanLine; } D3DRASTER_STATUS;
typedef struct _D3DVBLANKDATA { DWORD VBlank, Swap, Flags; } D3DVBLANKDATA;
typedef void (* D3DVBLANKCALLBACK)(D3DVBLANKDATA * data);
typedef struct _D3DTILE { DWORD Flags; void * pMemory; DWORD Size, Pitch, ZStartTag, ZOffset; } D3DTILE;
typedef struct _D3DPixelShaderDef {   // NV2A combiner registers, in D3DRS_PS* order
	DWORD PSAlphaInputs[8];
	DWORD PSFinalCombinerInputsABCD, PSFinalCombinerInputsEFG;
	DWORD PSConstant0[8], PSConstant1[8];
	DWORD PSAlphaOutputs[8];
	DWORD PSRGBInputs[8];
	DWORD PSCompareMode;
	DWORD PSFinalCombinerConstant0, PSFinalCombinerConstant1;
	DWORD PSRGBOutputs[8];
	DWORD PSCombinerCount, PSTextureModes, PSDotMapping, PSInputTexture;
	DWORD PSC0Mapping, PSC1Mapping, PSFinalCombinerConstants;
} D3DPIXELSHADERDEF;
typedef struct _D3DCAPS8 {
	D3DDEVTYPE DeviceType;
	UINT AdapterOrdinal;
	DWORD Caps, Caps2, Caps3, PresentationIntervals, CursorCaps, DevCaps, PrimitiveMiscCaps, RasterCaps, ZCmpCaps;
	DWORD SrcBlendCaps, DestBlendCaps, AlphaCmpCaps, ShadeCaps, TextureCaps, TextureFilterCaps, CubeTextureFilterCaps;
	DWORD VolumeTextureFilterCaps, TextureAddressCaps, VolumeTextureAddressCaps, LineCaps;
	DWORD MaxTextureWidth, MaxTextureHeight, MaxVolumeExtent, MaxTextureRepeat, MaxTextureAspectRatio, MaxAnisotropy;
	float MaxVertexW, GuardBandLeft, GuardBandTop, GuardBandRight, GuardBandBottom, ExtentsAdjust;
	DWORD StencilCaps, FVFCaps, TextureOpCaps, MaxTextureBlendStages, MaxSimultaneousTextures, VertexProcessingCaps;
	DWORD MaxActiveLights, MaxUserClipPlanes, MaxVertexBlendMatrices, MaxVertexBlendMatrixIndex;
	float MaxPointSize;
	DWORD MaxPrimitiveCount, MaxVertexIndex, MaxStreams, MaxStreamStride;
	DWORD VertexShaderVersion, MaxVertexShaderConst, PixelShaderVersion;
	float MaxPixelShaderValue;
} D3DCAPS8;

// device state, which the game reads and writes directly (host/globals.cpp)

#ifdef __cplusplus
extern "C" {
#endif

extern DWORD D3D__RenderState[146];
extern DWORD D3D__TextureState[4][32];
extern DWORD D3D__DirtyFlags;
extern WORD * D3D__IndexData;

// Dirty flags per state: render states from D3DRS_SIMPLE_MAX, texture states from 0
__declspec(selectany) extern const DWORD D3DDIRTYFROMRENDERSTATE[] = {
	0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000,   // fog
	0xF, 0xF, 0xF, 0xF,                               // wrap
	0x1200, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,   // light
	0x100, 0x100, 0x900, 0x100, 0x100, 0x100, 0x100, 0x100,   // points
	0, 0, 0
};
__declspec(selectany) extern const DWORD D3DDIRTYFROMTEXTURESTATE[] = {
	0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF,
	0x480F, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x400
};
// NV2A register (and 0x40000, one value) for each render state below D3DRS_SIMPLE_MAX
__declspec(selectany) extern const DWORD D3DSIMPLERENDERSTATEENCODE[] = {
	0x40260, 0x40264, 0x40268, 0x4026C, 0x40270, 0x40274, 0x40278, 0x4027C, 0x40288, 0x4028C, 0x40A60, 0x40A64,
	0x40A68, 0x40A6C, 0x40A70, 0x40A74, 0x40A78, 0x40A7C, 0x40A80, 0x40A84, 0x40A88, 0x40A8C, 0x40A90, 0x40A94,
	0x40A98, 0x40A9C, 0x40AA0, 0x40AA4, 0x40AA8, 0x40AAC, 0x40AB0, 0x40AB4, 0x40AB8, 0x40ABC, 0x40AC0, 0x40AC4,
	0x40AC8, 0x40ACC, 0x40AD0, 0x40AD4, 0x40AD8, 0x40ADC, 0x417F8, 0x41E20, 0x41E24, 0x41E40, 0x41E44, 0x41E48,
	0x41E4C, 0x41E50, 0x41E54, 0x41E58, 0x41E5C, 0x41E60, 0x41D90, 0x41E74, 0x41E78, 0x40354, 0x4033C, 0x40304,
	0x40300, 0x40340, 0x40344, 0x40348, 0x4035C, 0x40310, 0x4037C, 0x40358, 0x40374, 0x40378, 0x40364, 0x40368,
	0x4036C, 0x40360, 0x40350, 0x4034C, 0x409F8, 0x40384, 0x40388, 0x40330, 0x40334, 0x40338
};

// functions

Direct3D * Direct3DCreate8(UINT);
UINT Direct3D_GetAdapterModeCount(UINT);
void Direct3D_SetPushBufferSize(DWORD, DWORD);
HRESULT Direct3D_EnumAdapterModes(UINT, UINT, D3DDISPLAYMODE *);
HRESULT Direct3D_CheckDeviceFormat(UINT, D3DDEVTYPE, D3DFORMAT, DWORD, D3DRESOURCETYPE, D3DFORMAT);
HRESULT Direct3D_CheckDepthStencilMatch(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT);
HRESULT Direct3D_GetDeviceCaps(UINT, D3DDEVTYPE, D3DCAPS8 *);
HRESULT Direct3D_CreateDevice(UINT, D3DDEVTYPE, void *, DWORD, D3DPRESENT_PARAMETERS *, D3DDevice **);

ULONG D3DDevice_AddRef();
ULONG D3DDevice_Release();
HRESULT D3DDevice_Reset(D3DPRESENT_PARAMETERS *);
void D3DDevice_GetBackBuffer(INT, D3DBACKBUFFER_TYPE, D3DSurface **);
void D3DDevice_GetRasterStatus(D3DRASTER_STATUS *);
void D3DDevice_SetGammaRamp(DWORD, const D3DGAMMARAMP *);
void D3DDevice_GetGammaRamp(D3DGAMMARAMP *);
HRESULT D3DDevice_CreateTexture(UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, D3DTexture **);
HRESULT D3DDevice_CreateVolumeTexture(UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, D3DVolumeTexture **);
HRESULT D3DDevice_CreateVertexBuffer(UINT, DWORD, DWORD, D3DPOOL, D3DVertexBuffer **);
HRESULT D3DDevice_CreateIndexBuffer(UINT, DWORD, D3DFORMAT, D3DPOOL, D3DIndexBuffer **);
HRESULT D3DDevice_CreateImageSurface(UINT, UINT, D3DFORMAT, D3DSurface **);
void D3DDevice_CopyRects(D3DSurface *, const RECT *, UINT, D3DSurface *, const POINT *);
void D3DDevice_SetRenderTarget(D3DSurface *, D3DSurface *);
HRESULT D3DDevice_GetDepthStencilSurface(D3DSurface **);
void D3DDevice_Clear(DWORD, const D3DRECT *, DWORD, D3DCOLOR, float, DWORD);
void D3DDevice_SetTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX *);
void D3DDevice_GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *);
void D3DDevice_SetViewport(const D3DVIEWPORT8 *);
void D3DDevice_SetMaterial(const D3DMATERIAL8 *);
HRESULT D3DDevice_SetLight(DWORD, const D3DLIGHT8 *);
HRESULT D3DDevice_LightEnable(DWORD, BOOL);
void D3DDevice_GetTexture(DWORD, D3DBaseTexture **);
void D3DDevice_SetTexture(DWORD, D3DBaseTexture *);
void D3DDevice_DrawVertices(D3DPRIMITIVETYPE, UINT, UINT);
void D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE, UINT, const WORD *);
void D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE, UINT, const void *, UINT);
void D3DDevice_DrawIndexedVerticesUP(D3DPRIMITIVETYPE, UINT, const void *, const void *, UINT);
HRESULT D3DDevice_CreateVertexShader(const DWORD *, const DWORD *, DWORD *, DWORD);
void D3DDevice_SetVertexShader(DWORD);
void D3DDevice_DeleteVertexShader(DWORD);
void D3DDevice_SetVertexShaderConstant(INT, const void *, DWORD);
void D3DDevice_SetShaderConstantMode(D3DSHADERCONSTANTMODE);
void D3DDevice_SetStreamSource(UINT, D3DVertexBuffer *, UINT);
void D3DDevice_SetIndices(D3DIndexBuffer *, UINT);
void D3DDevice_CreatePixelShader(const D3DPIXELSHADERDEF *, DWORD *);
void D3DDevice_SetPixelShader(DWORD);
void D3DDevice_DeletePixelShader(DWORD);
void D3DDevice_SetPixelShaderConstant(DWORD, const void *, DWORD);
void D3DDevice_SetVerticalBlankCallback(D3DVBLANKCALLBACK);
void D3DDevice_BlockUntilVerticalBlank();
void D3DDevice_SetVertexData2f(INT, float, float);
void D3DDevice_SetVertexData4f(INT, float, float, float, float);
void D3DDevice_Begin(D3DPRIMITIVETYPE);
void D3DDevice_End();
void D3DDevice_SetTile(DWORD, const D3DTILE *);
void D3DDevice_GetTile(DWORD, D3DTILE *);
DWORD D3DDevice_Swap(DWORD);

void D3DDevice_SetRenderState_Simple(DWORD, DWORD);
void D3DDevice_SetRenderState_PSTextureModes(DWORD);
void D3DDevice_SetRenderState_VertexBlend(DWORD);
void D3DDevice_SetRenderState_FogColor(DWORD);
void D3DDevice_SetRenderState_FillMode(DWORD);
void D3DDevice_SetRenderState_BackFillMode(DWORD);
void D3DDevice_SetRenderState_TwoSidedLighting(DWORD);
void D3DDevice_SetRenderState_NormalizeNormals(DWORD);
void D3DDevice_SetRenderState_ZEnable(DWORD);
void D3DDevice_SetRenderState_StencilEnable(DWORD);
void D3DDevice_SetRenderState_StencilFail(DWORD);
void D3DDevice_SetRenderState_CullMode(DWORD);
void D3DDevice_SetRenderState_FrontFace(DWORD);
void D3DDevice_SetRenderState_TextureFactor(DWORD);
void D3DDevice_SetRenderState_ZBias(DWORD);
void D3DDevice_SetRenderState_LogicOp(DWORD);
void D3DDevice_SetRenderState_EdgeAntiAlias(DWORD);
void D3DDevice_SetRenderState_MultiSampleAntiAlias(DWORD);
void D3DDevice_SetRenderState_MultiSampleMask(DWORD);
void D3DDevice_SetRenderState_MultiSampleMode(DWORD);
void D3DDevice_SetRenderState_MultiSampleRenderTargetMode(DWORD);
void D3DDevice_SetRenderState_ShadowFunc(DWORD);
void D3DDevice_SetRenderState_LineWidth(DWORD);
void D3DDevice_SetRenderState_Dxt1NoiseEnable(DWORD);
void D3DDevice_SetRenderState_YuvEnable(DWORD);
void D3DDevice_SetRenderState_OcclusionCullEnable(DWORD);
void D3DDevice_SetRenderState_StencilCullEnable(DWORD);
void D3DDevice_SetRenderState_RopZCmpAlwaysRead(DWORD);
void D3DDevice_SetRenderState_RopZRead(DWORD);
void D3DDevice_SetRenderState_DoNotCullUncompressed(DWORD);

void D3DDevice_SetTextureState_BumpEnv(DWORD, D3DTEXTURESTAGESTATETYPE, DWORD);
void D3DDevice_SetTextureState_TexCoordIndex(DWORD, DWORD);
void D3DDevice_SetTextureState_BorderColor(DWORD, DWORD);
void D3DDevice_SetTextureState_ColorKeyColor(DWORD, DWORD);

ULONG D3DResource_AddRef(D3DResource *);
ULONG D3DResource_Release(D3DResource *);
D3DRESOURCETYPE D3DResource_GetType(D3DResource *);
void D3DResource_Register(D3DResource *, void *);
void D3DTexture_GetLevelDesc(D3DTexture *, UINT, D3DSURFACE_DESC *);
HRESULT D3DTexture_GetSurfaceLevel(D3DTexture *, UINT, D3DSurface **);
void D3DTexture_LockRect(D3DTexture *, UINT, D3DLOCKED_RECT *, const RECT *, DWORD);
void D3DVolumeTexture_LockBox(D3DVolumeTexture *, UINT, D3DLOCKED_BOX *, const D3DBOX *, DWORD);
void D3DVertexBuffer_Lock(D3DVertexBuffer *, UINT, UINT, BYTE **, DWORD);
void D3DSurface_GetDesc(D3DSurface *, D3DSURFACE_DESC *);
void D3DSurface_LockRect(D3DSurface *, D3DLOCKED_RECT *, const RECT *, DWORD);

// The SDK's inline setters. Simple states go to the device at once, deferred ones with the next draw.
#ifdef __cplusplus
static inline void D3DDevice_SetRenderState(D3DRENDERSTATETYPE state, DWORD value) {
	if (state < D3DRS_SIMPLE_MAX) {
		D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[state], value);
		D3D__RenderState[state] = value;
		return;
	}
	if (state < D3DRS_DEFERRED_MAX) {
		D3D__DirtyFlags |= D3DDIRTYFROMRENDERSTATE[state - D3DRS_SIMPLE_MAX];
		D3D__RenderState[state] = value;
		return;
	}
	switch (state) {
	case D3DRS_PSTEXTUREMODES: D3DDevice_SetRenderState_PSTextureModes(value); return;
	case D3DRS_VERTEXBLEND: D3DDevice_SetRenderState_VertexBlend(value); return;
	case D3DRS_FOGCOLOR: D3DDevice_SetRenderState_FogColor(value); return;
	case D3DRS_FILLMODE: D3DDevice_SetRenderState_FillMode(value); return;
	case D3DRS_BACKFILLMODE: D3DDevice_SetRenderState_BackFillMode(value); return;
	case D3DRS_TWOSIDEDLIGHTING: D3DDevice_SetRenderState_TwoSidedLighting(value); return;
	case D3DRS_NORMALIZENORMALS: D3DDevice_SetRenderState_NormalizeNormals(value); return;
	case D3DRS_ZENABLE: D3DDevice_SetRenderState_ZEnable(value); return;
	case D3DRS_STENCILENABLE: D3DDevice_SetRenderState_StencilEnable(value); return;
	case D3DRS_STENCILFAIL: D3DDevice_SetRenderState_StencilFail(value); return;
	case D3DRS_FRONTFACE: D3DDevice_SetRenderState_FrontFace(value); return;
	case D3DRS_CULLMODE: D3DDevice_SetRenderState_CullMode(value); return;
	case D3DRS_TEXTUREFACTOR: D3DDevice_SetRenderState_TextureFactor(value); return;
	case D3DRS_ZBIAS: D3DDevice_SetRenderState_ZBias(value); return;
	case D3DRS_LOGICOP: D3DDevice_SetRenderState_LogicOp(value); return;
	case D3DRS_EDGEANTIALIAS: D3DDevice_SetRenderState_EdgeAntiAlias(value); return;
	case D3DRS_MULTISAMPLEANTIALIAS: D3DDevice_SetRenderState_MultiSampleAntiAlias(value); return;
	case D3DRS_MULTISAMPLEMASK: D3DDevice_SetRenderState_MultiSampleMask(value); return;
	case D3DRS_MULTISAMPLEMODE: D3DDevice_SetRenderState_MultiSampleMode(value); return;
	case D3DRS_MULTISAMPLERENDERTARGETMODE: D3DDevice_SetRenderState_MultiSampleRenderTargetMode(value); return;
	case D3DRS_SHADOWFUNC: D3DDevice_SetRenderState_ShadowFunc(value); return;
	case D3DRS_LINEWIDTH: D3DDevice_SetRenderState_LineWidth(value); return;
	case D3DRS_DXT1NOISEENABLE: D3DDevice_SetRenderState_Dxt1NoiseEnable(value); return;
	case D3DRS_YUVENABLE: D3DDevice_SetRenderState_YuvEnable(value); return;
	case D3DRS_OCCLUSIONCULLENABLE: D3DDevice_SetRenderState_OcclusionCullEnable(value); return;
	case D3DRS_STENCILCULLENABLE: D3DDevice_SetRenderState_StencilCullEnable(value); return;
	case D3DRS_ROPZCMPALWAYSREAD: D3DDevice_SetRenderState_RopZCmpAlwaysRead(value); return;
	case D3DRS_ROPZREAD: D3DDevice_SetRenderState_RopZRead(value); return;
	case D3DRS_DONOTCULLUNCOMPRESSED: D3DDevice_SetRenderState_DoNotCullUncompressed(value); return;
	default: return;
	}
}
static inline void D3DDevice_GetRenderState(D3DRENDERSTATETYPE state, DWORD * out) { *out = D3D__RenderState[state]; }
static inline void D3DDevice_SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value) {
	if (type < D3DTSS_DEFERRED_TEXTURE_STATE_MAX) {
		D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
		D3D__TextureState[stage][type] = value;
	} else if (type < D3DTSS_DEFERRED_MAX) {
		D3D__DirtyFlags |= type != D3DTSS_COLOROP || value >= D3DTOP_BUMPENVMAP ? D3DDIRTYFROMTEXTURESTATE[type] : D3DDIRTYFLAG_COMBINERS;
		D3D__TextureState[stage][type] = value;
	} else if (type == D3DTSS_TEXCOORDINDEX) {
		D3DDevice_SetTextureState_TexCoordIndex(stage, value);
	} else if (type == D3DTSS_BORDERCOLOR) {
		D3DDevice_SetTextureState_BorderColor(stage, value);
	} else if (type == D3DTSS_COLORKEYCOLOR) {
		D3DDevice_SetTextureState_ColorKeyColor(stage, value);
	} else {
		D3DDevice_SetTextureState_BumpEnv(stage, type, value);
	}
}
static inline void D3DDevice_GetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD * out) { *out = D3D__TextureState[stage][type]; }
#endif

void * D3D_AllocContiguousMemory(DWORD, DWORD);
void D3D_FreeContiguousMemory(void *);

#ifdef __cplusplus
}
#endif

// Resource headers. Data is a memory address, or an offset until the resource is registered. It is pointer-sized
// (XResource in host/xd3d.h).

#ifdef __cplusplus
struct D3DResource {
	DWORD Common;
	SIZE_T Data;
	DWORD Lock;

	ULONG AddRef() { return D3DResource_AddRef(this); }
	ULONG Release() { return D3DResource_Release(this); }
	D3DRESOURCETYPE GetType() { return D3DResource_GetType(this); }
	void Register(void * base) { D3DResource_Register(this, base); }
};
struct D3DPixelContainer : D3DResource { DWORD Format, Size; };
struct D3DBaseTexture : D3DPixelContainer {};
struct D3DTexture : D3DBaseTexture {
	HRESULT LockRect(UINT level, D3DLOCKED_RECT * locked, const RECT * rect, DWORD flags) { D3DTexture_LockRect(this, level, locked, rect, flags); return S_OK; }
	HRESULT GetLevelDesc(UINT level, D3DSURFACE_DESC * description) { D3DTexture_GetLevelDesc(this, level, description); return S_OK; }
	HRESULT GetSurfaceLevel(UINT level, D3DSurface ** surface) { return D3DTexture_GetSurfaceLevel(this, level, surface); }
};
struct D3DVolumeTexture : D3DBaseTexture {
	HRESULT LockBox(UINT level, D3DLOCKED_BOX * locked, const D3DBOX * box, DWORD flags) { D3DVolumeTexture_LockBox(this, level, locked, box, flags); return S_OK; }
};
struct D3DSurface : D3DPixelContainer {
	D3DBaseTexture * Parent;

	HRESULT GetDesc(D3DSURFACE_DESC * description) { D3DSurface_GetDesc(this, description); return S_OK; }
	HRESULT LockRect(D3DLOCKED_RECT * locked, const RECT * rect, DWORD flags) { D3DSurface_LockRect(this, locked, rect, flags); return S_OK; }
};
struct D3DVertexBuffer : D3DResource {
	HRESULT Lock(UINT offset, UINT bytes, BYTE ** data, DWORD flags) { D3DVertexBuffer_Lock(this, offset, bytes, data, flags); return S_OK; }
};
struct D3DIndexBuffer : D3DResource {};

struct D3DDevice {
	static HRESULT CreateVertexBuffer(UINT bytes, DWORD usage, DWORD format, D3DPOOL pool, D3DVertexBuffer ** out) { return D3DDevice_CreateVertexBuffer(bytes, usage, format, pool, out); }
	static HRESULT CreateIndexBuffer(UINT bytes, DWORD usage, D3DFORMAT format, D3DPOOL pool, D3DIndexBuffer ** out) { return D3DDevice_CreateIndexBuffer(bytes, usage, format, pool, out); }
};

struct Direct3D {
	static UINT GetAdapterModeCount(UINT adapter) { return Direct3D_GetAdapterModeCount(adapter); }
	static HRESULT EnumAdapterModes(UINT adapter, UINT mode, D3DDISPLAYMODE * out) { return Direct3D_EnumAdapterModes(adapter, mode, out); }
	static HRESULT GetDeviceCaps(UINT adapter, D3DDEVTYPE type, D3DCAPS8 * caps) { return Direct3D_GetDeviceCaps(adapter, type, caps); }
	static HRESULT SetPushBufferSize(DWORD bytes, DWORD kickOff) { Direct3D_SetPushBufferSize(bytes, kickOff); return S_OK; }
	static HRESULT CreateDevice(UINT adapter, D3DDEVTYPE type, void * window, DWORD flags, D3DPRESENT_PARAMETERS * parameters, D3DDevice ** out) {
		return Direct3D_CreateDevice(adapter, type, window, flags, parameters, out);
	}
	static HRESULT CheckDeviceFormat(UINT adapter, D3DDEVTYPE type, D3DFORMAT adapterFormat, DWORD usage, D3DRESOURCETYPE resource, D3DFORMAT format) {
		return Direct3D_CheckDeviceFormat(adapter, type, adapterFormat, usage, resource, format);
	}
	static HRESULT CheckDepthStencilMatch(UINT adapter, D3DDEVTYPE type, D3DFORMAT adapterFormat, D3DFORMAT target, D3DFORMAT depth) {
		return Direct3D_CheckDepthStencilMatch(adapter, type, adapterFormat, target, depth);
	}
};
#endif
