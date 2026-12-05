/* JSRF Decompilation: MUSASHI/CMGameGL.hpp
The graphics object of MUSASHI (MGameGL.hpp): the game calls it through g_pMGameGLInterface. */

#ifndef CMGAMEGL_HPP
#define CMGAMEGL_HPP

#include <xtl.h>
#include "SGraphicsPerformanceCounters.hpp"
#include "MMatrix.hpp"
#include "MGLCLASS.hpp"

struct CMGameGLFont;
struct GraphicsCOMChild;
struct MGLCaps;
struct CVertexBuffer;
struct CWrappedBuffer;
struct CVertexShader;
struct CSurface;
struct CDeviceLights;
struct CPixelShader;
struct TextureDesc;
struct ViewDesc;

// Members of a helper class of the library (0x00156xxx) that ignore this: an empty base of the
// light object (at offset 4, behind the vtable), and called on offset 4 of the graphics object.
struct CColourPacker {
	DWORD PackColour(D3DVECTOR4 * v);                 // 0x00156050
	DWORD scalePack(D3DVECTOR * v);                     // 0x001560C0
};

// The description WrapBuffers reads: the vertex and index memory with their counts.
struct WrapDescription {
	DWORD vertexMemory;
	DWORD format;
	UINT vertexCount;
	DWORD indexMemory;
	UINT indexCount;
	DWORD reserved;
};

// 0xE4 bytes. The global 0x002650D8 holds the one instance. The virtual methods are declared
// in the order of the vtable 0x001E0F00 (121 slots), so the compiler emits it. Slots that the
// original fills with the body of another slot or of another object (the stubs 0x0014D080,
// 0x001504B0 and 0x00150FD0 twice each, the E_NOTIMPL stub 0x00167CB0) are separate
// virtual functions with the same body, defined in MGameGL.cpp.
struct CMGameGL {
	union {
		SGraphicsPerformanceCounters perfCounters;         // 0x04
		// Layout: stand-in (a made-up helper class laid over the counters in a union, so the packing functions are called with this at offset 4)
		CColourPacker              sub;                    // the packing helpers are called on it
	};
	UINT                           cumulativeTriangleCount; // 0x1C
	float                          perfFreq;               // 0x20
	D3DSurface *                   someRenderTarget;       // 0x24
	D3DSurface *                   someZStencil;           // 0x28
	DWORD                          window;                 // 0x2C, the window of the device (params->window), given to CreateDevice
	int                            viewportWidth;          // 0x30
	int                            viewportHeight;         // 0x34
	DWORD                          backBufferFormat;       // 0x38
	DWORD                          depthStencilFormat;     // 0x3C
	float                          nearZ;                  // 0x40
	float                          farZ;                   // 0x44
	int                            fieldOfView;            // 0x48
	float                          depthBias;              // 0x4C
	float                          focalLength;            // 0x50, half the viewport width over halfFovTangent
	float                          halfFovTangent;         // 0x54, tangent of half the field of view
	float                          depthScale;             // 0x58, farZ / (farZ - nearZ)
	float                          inverseFarZ;            // 0x5C
	float                          pixelAspect;            // 0x60, vertical over horizontal scale of a pixel
	float * *                      m_lplpMMatrixCurrentMatrix; // 0x64, the world matrix is *m_lplpMMatrixCurrentMatrix
	DWORD                          vertexStride;           // 0x68, the stride of the vertices drawn by the Draw*UP slots
	int                            textureArrayIndex;      // 0x6C
	RECT                           viewportCorners;        // 0x70
	BOOL                           includeStencilForClearing; // 0x80
	DWORD                          maxStreams;             // 0x84, the streams of the device, 1 at least
	DWORD                          pointSizeSupported;     // 0x88, MaxPointSize above 1
	DWORD                          vertexShadersSupported; // 0x8C, vertex shader version 1.0 or above
	DWORD                          pixelShadersSupported;  // 0x90, pixel shader version 1.0 or above
	DWORD                          indexedVertexBlendSupported; // 0x94, MaxVertexBlendMatrixIndex of 2 or more
	DWORD                          bumpMapSupported;       // 0x98, TextureOpCaps has BUMPENVMAP or BUMPENVMAPLUMINANCE
	DWORD                          volumeTextureSupported; // 0x9C, TextureCaps has VOLUMEMAP
	DWORD                          projectedTextureSupported; // 0xA0, TextureCaps has PROJECTED
	DWORD                          tableFogSupported;      // 0xA4, RasterCaps has FOGTABLE
	MGLCLASS                       savedParams;            // 0xA8, a copy of the MGLCLASS given to Initialize or SetDisplayMode
	ULONG                          refCnt;                 // 0xE0

	CMGameGL() throw();
	~CMGameGL() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00 0x0014CF20
	virtual ULONG   __stdcall AddRef();                                         // 0x04 0x0014CF00
	virtual ULONG   __stdcall Release();                                        // 0x08 0x0014CF80
	virtual MGLCaps * __stdcall getCapabilities(DWORD unused);                  // 0x0C 0x00155A60
	virtual void    __stdcall releaseSomething(void * allocation);              // 0x10 0x00155540
	virtual UINT    __stdcall QueryCaps(D3DCAPS8 * caps, UINT query, UINT value);   // 0x14 0x00155560
	virtual HRESULT __stdcall Initialize(MGLCLASS * params);                    // 0x18 0x00155380
	virtual HRESULT __stdcall ImportLibrary(UINT which, void * library);        // 0x1C 0x00154D70
	virtual void *  __stdcall ExportLibrary(UINT which);                        // 0x20 0x00154DC0
	virtual DWORD   __stdcall getManyThings(UINT type, void * outOrIndex);      // 0x24 0x00155150
	virtual HRESULT __stdcall SetDisplayMode(MGLCLASS * params, BOOL recreate);   // 0x28 0x00155050
	virtual UINT    __stdcall getPerfCounters(SGraphicsPerformanceCounters * out);   // 0x2C 0x00154CF0
	virtual void    __stdcall WaitForVBlank(UINT mode);                          // 0x30 0x00154BB0
	virtual BOOL    __stdcall isTextureFormatSupported(UINT index);                 // 0x34 0x001548E0
	virtual HRESULT __stdcall LoadTexture(UINT slot, TextureDesc * desc);  // 0x38 0x0014F720, loads a texture into a slot
	virtual void    __stdcall freeOneOrAllOfSomeTextureArray(int index);        // 0x3C 0x0014F6D0
	virtual UINT    __stdcall StoreMaterial(UINT index, float * data, UINT flags);   // 0x40 0x00150A70
	virtual HRESULT __stdcall FreeMaterials(int index);                          // 0x44 0x00150C00
	virtual int     __stdcall setMaterial(UINT index);                          // 0x48 0x00150C70
	virtual HRESULT __stdcall SetLight(D3DVECTOR * direction, D3DCOLOR colour);   // 0x4C 0x0014FA40
	virtual HRESULT __stdcall setLightDirection(D3DVECTOR * direction);         // 0x50 0x0014FB20
	virtual HRESULT __stdcall setLightColour(D3DCOLOR colour);                  // 0x54 0x0014FBB0
	virtual void    __stdcall setAmbient(D3DCOLOR colour);                      // 0x58 0x0014FDB0
	virtual HRESULT __stdcall ComputeVertexLighting(DWORD * out, float * position, float * normal, DWORD * colours);   // 0x5C 0x00154560
	virtual void    __stdcall setClearColour(D3DCOLOR colour);                  // 0x60 0x0014D020
	virtual HRESULT __stdcall clear(DWORD flags);                               // 0x64 0x0014D030
	virtual UINT    __stdcall getTransform(UINT type, D3DMATRIX * out, BOOL transposed);   // 0x68 0x001542A0
	virtual UINT    __stdcall setTransform(UINT type, D3DMATRIX * matrix);      // 0x6C 0x00154420
	virtual UINT    __stdcall setWorldTransform(UINT index, D3DMATRIX * matrix);   // 0x70 0x00154520
	virtual UINT    __stdcall setTextureTransform(UINT index, D3DMATRIX * matrix); // 0x74 0x00154540
	virtual HRESULT __stdcall setViewport(D3DRECT * region);                    // 0x78 0x00153E30
	virtual HRESULT __stdcall SetProjection(int angle, float nearZ, float farZ); // 0x7C 0x00153FE0
	virtual HRESULT __stdcall SetViewDesc(ViewDesc * desc);                // 0x80 0x001540A0
	virtual HRESULT __stdcall SetDepthBias(float value);                        // 0x84 0x001540D0
	virtual float   __stdcall ProjectDepth(float z);                            // 0x88 0x001540F0
	virtual float   __stdcall ProjectRhw(float x);                            // 0x8C 0x00154110
	virtual void    __stdcall projectHomogeneous(float * out, D3DVECTOR * v);   // 0x90 0x00154130
	virtual void    __stdcall UnprojectHomogeneous(float * out, float * position, float size);   // 0x94 0x00154180
	virtual UINT    __stdcall PointVisibility(D3DVECTOR4 * point);                 // 0x98 0x00153DB0
	virtual UINT    __stdcall SphereVisibility(D3DVECTOR4 * sphere);                // 0x9C 0x00153C50
	virtual UINT    __stdcall WorldPointVisibility(D3DVECTOR4 * point);                 // 0xA0 0x00153DF0
	virtual UINT    __stdcall WorldSphereVisibility(D3DVECTOR4 * sphere);                // 0xA4 0x00153CA0
	virtual HRESULT __stdcall setRenderTargetFromArray(int index);              // 0xA8 0x0014D340
	virtual HRESULT __stdcall getTextureArrayIndex(int * out);                  // 0xAC 0x0014D0F0
	virtual HRESULT      __stdcall return0();                                   // 0xB0 0x0014D080
	virtual HRESULT      __stdcall ReturnZeroAlt();                                  // 0xB4 0x0014D080 (same body)
	virtual HRESULT __stdcall swapDefault();                                    // 0xB8 0x0014D090
	virtual HRESULT __stdcall SetVertexShader(DWORD shader, DWORD stride);       // 0xBC 0x0014D1E0
	virtual HRESULT __stdcall DrawTriangleStrip(PVOID vertices, UINT vertexCount);        // 0xC0 0x0014D200
	virtual HRESULT __stdcall DrawTriangleList(PVOID vertices, UINT vertexCount);        // 0xC4 0x0014D230
	virtual HRESULT __stdcall DrawIndexedTriangleList(PVOID vertices, DWORD unused, PVOID indices, UINT indexCount);   // 0xC8 0x0014D270
	virtual HRESULT __stdcall DrawLineStrip(PVOID vertices, UINT vertexCount);        // 0xCC 0x0014D2B0
	virtual HRESULT __stdcall DrawLineList(PVOID vertices, UINT vertexCount);        // 0xD0 0x0014D2E0
	virtual HRESULT __stdcall DrawPoints(PVOID vertices, UINT vertexCount);        // 0xD4 0x0014D310
	virtual HRESULT __stdcall CreateBuffers(DWORD format, UINT vertexCount, UINT indexCount, DWORD flags, struct CVertexBuffer * * out);   // 0xD8 0x0014D800
	virtual HRESULT __stdcall CreateVertexShader(DWORD declaration, DWORD * function, DWORD mode, CVertexShader * * out);   // 0xDC 0x0014E430
	virtual HRESULT __stdcall CreatePixelShader(DWORD * data, int mode, struct CPixelShader * * out);   // 0xE0 0x001539B0
	virtual HRESULT __stdcall CreateLights(UINT count, CDeviceLights * * out);   // 0xE4 0x001536E0
	virtual HRESULT __stdcall CreateSurface(UINT width, UINT height, DWORD format, int type, CSurface * * out);   // 0xE8 0x00152BC0
	virtual HRESULT __stdcall NotSupportedPair_MAYBE(DWORD a, DWORD b);                       // 0xEC 0x00167CB0 (E_NOTIMPL, a body of another object)
	virtual HRESULT __stdcall createChild(GraphicsCOMChild * * out);            // 0xF0 0x00152270
	virtual HRESULT __stdcall CreateFont(int index, char * fontPath, int mode, CMGameGLFont * * out);   // 0xF4 0x00151CA0
	virtual HRESULT __stdcall setRenderState(int state, DWORD val);             // 0xF8 0x001504D0
	virtual HRESULT __stdcall getRenderState(int state, DWORD * out);           // 0xFC 0x001507C0
	virtual HRESULT __stdcall SetFillMode(int mode);                           // 0x100 0x001503F0
	virtual HRESULT __stdcall SetSmoothShading(BOOL value);                         // 0x104 0x001507E0
	virtual HRESULT __stdcall SetCullMode(int mode);                           // 0x108 0x00150440
	virtual HRESULT __stdcall SetDitherEnable(DWORD value);                        // 0x10C 0x00150810
	virtual HRESULT __stdcall setSpecularEnable(BOOL value);                    // 0x110 0x00150830
	virtual HRESULT __stdcall SetEdgeAntiAlias(DWORD value);                        // 0x114 0x00150480
	virtual HRESULT __stdcall IgnoreSetting_MAYBE(DWORD unused);                      // 0x118 0x00150490
	virtual HRESULT __stdcall setLighting(BOOL value);                          // 0x11C 0x00150850
	virtual HRESULT __stdcall SetColorVertex(DWORD value);                        // 0x120 0x00150870
	virtual HRESULT __stdcall setAlphaBlendEnabled(BOOL value);                 // 0x124 0x00150890
	virtual HRESULT __stdcall SetBlendFunc(DWORD src, DWORD dst);       // 0x128 0x001508B0
	virtual HRESULT __stdcall SetTextureFactor(DWORD factor);                       // 0x12C 0x0014FE50
	virtual HRESULT __stdcall SetDepthWriteEnable(DWORD value);                        // 0x130 0x00150910
	virtual HRESULT __stdcall SetDepthFunc(DWORD value);                        // 0x134 0x00150930
	virtual HRESULT __stdcall setFogEnable(BOOL value);                         // 0x138 0x00150950
	virtual HRESULT __stdcall SetFogColour(D3DCOLOR colour);                    // 0x13C 0x001504A0
	virtual HRESULT __stdcall SetFogTable(DWORD start, DWORD end, float density);   // 0x140 0x00150970
	virtual HRESULT __stdcall setTextureByIndex(UINT stage, int index);         // 0x144 0x0014FDE0
	virtual HRESULT __stdcall setTextureOps(UINT stage, DWORD setting);         // 0x148 0x0014FEF0
	virtual HRESULT __stdcall setTexCoordIndex(DWORD stage, DWORD value);       // 0x14C 0x0014FE30
	virtual HRESULT __stdcall SetTexCoordGen(DWORD stage, DWORD value);           // 0x150 0x00150130
	virtual HRESULT __stdcall SetAddressMode(UINT stage, UINT value);             // 0x154 0x00150170
	virtual HRESULT __stdcall SetTextureFilter(UINT stage, UINT value);             // 0x158 0x001501F0
	virtual HRESULT __stdcall SetMipFilterPoint(UINT stage, BOOL value);             // 0x15C 0x00150240
	virtual HRESULT __stdcall SetMipFilterLinear(UINT stage, BOOL value);             // 0x160 0x00150280
	virtual HRESULT __stdcall SetVertexBlend(int value);                          // 0x164 0x00150FB0
	virtual HRESULT __stdcall NotSupported_MAYBE(DWORD unused);                      // 0x168 0x001504B0
	virtual HRESULT __stdcall NotSupportedAlt_MAYBE(DWORD unused);                          // 0x16C 0x001504B0 (same body)
	virtual HRESULT __stdcall SetNormalizeNormals(DWORD value);                        // 0x170 0x001504C0
	virtual HRESULT __stdcall SetBumpEnvMatrix(DWORD stage, DWORD * matrix);        // 0x174 0x0014FE60
	virtual HRESULT __stdcall setStencilEnable(BOOL value);                     // 0x178 0x00151120
	virtual HRESULT __stdcall setStencilSettings(DWORD pass, DWORD func, DWORD ref);   // 0x17C 0x001511B0
	virtual HRESULT __stdcall setDiffuseVertexData(DWORD packed);               // 0x180 0x00151160
	virtual HRESULT __stdcall setReverseCull(DWORD value);                      // 0x184 0x00151180
	virtual HRESULT __stdcall DrawScreenQuad(RECT * rect);                        // 0x188 0x00151330
	virtual HRESULT __stdcall SetAlphaBlendState();                                   // 0x18C 0x00151200
	virtual HRESULT __stdcall SetStencilDecrementState();                                   // 0x190 0x001512E0
	virtual HRESULT __stdcall EnableStencil();                                   // 0x194 0x001511A0
	virtual HRESULT __stdcall SetTranslucent();                                   // 0x198 0x00151670
	virtual HRESULT __stdcall SetStencilReplaceState();                                   // 0x19C 0x00151520
	virtual HRESULT __stdcall SetTranslucentDepth(int mode);                           // 0x1A0 0x001515D0
	virtual HRESULT __stdcall SetLineWidth(DWORD value);                        // 0x1A4 0x00150FA0
	virtual HRESULT __stdcall EnablePointSprites(float pointSize);                      // 0x1A8 0x00150FE0
	virtual HRESULT __stdcall ResetStage3();                                   // 0x1AC 0x001510D0
	virtual HRESULT __stdcall NotSupportedNoArgs_MAYBE();                                   // 0x1B0 0x00150FD0
	virtual HRESULT __stdcall NotSupportedNoArgsAlt_MAYBE();                                      // 0x1B4 0x00150FD0 (same body)
	virtual HRESULT __stdcall SetMaterialPart(int index, UINT what, UINT data);    // 0x1B8 0x00150CA0
	virtual HRESULT __stdcall GetMaterialPart(int index, UINT what, DWORD * out);  // 0x1BC 0x00150D90
	virtual HRESULT __stdcall SetTextureState(DWORD stage, int type, DWORD value); // 0x1C0 0x001502F0
	virtual HRESULT __stdcall SetAlphaTestEnable(DWORD value);                        // 0x1C4 0x001508F0
	virtual HRESULT __stdcall setMipMapLODBias(UINT stage, float value);        // 0x1C8 0x001502C0
	virtual HRESULT __stdcall EnableLight(BOOL enable);                        // 0x1CC 0x0014FDA0
	virtual UINT    __stdcall TextureDataSize(TextureDesc * desc);             // 0x1D0 0x0014E600
	virtual HRESULT __stdcall setShaderConstantMode(DWORD mode);                // 0x1D4 0x0014D9D0
	virtual HRESULT __stdcall WrapBuffers(WrapDescription * desc, struct CWrappedBuffer * * out);   // 0x1D8 0x0014D8E0
	virtual HRESULT __stdcall SwapBuffers(UINT * out, DWORD unused);          // 0x1DC 0x0014D110
	virtual void    __stdcall swapFinish();                                     // 0x1E0 0x0014D0D0

	// The members outside the vtable
	DWORD   ResetSelectedShader_MAYBE(MGLCLASS * params);                                 // 0x0014D9B0
	void    ClearVertexShaderHandle();                                                  // 0x0014D9C0
	HRESULT ChooseTextureFormats(DWORD slot, TextureDesc * desc, int * memoryFormat, int * surfaceFormat);   // 0x0014E730
	void    freeFromSomeTextureArray(UINT index);                            // 0x0014F640
	HRESULT ResetLighting(void * unused);                                    // 0x0014FC20
	void    ClearLight();                                                  // 0x0014FD70
	void    ReleaseStateBlocks_MAYBE();                                    // empty in this build, folded with CActBase's empty Exec
	HRESULT FreeMaterial(UINT index);                                        // 0x00150BB0
	HRESULT AllocMaterials(MGLCLASS * params);                                      // 0x00150EE0
	HRESULT __stdcall resetDiffuseVertexData();                              // 0x00151130
	// Layout: stand-in (a second declaration of one function with another signature, for one caller's push)
	HRESULT resetDiffuseVertexData(MGLCLASS * params);                       // 0x00151130, as SetDefaultState calls it: this in ecx and the object it initializes on the stack; the body ignores both
	HRESULT SaveGammaRamp(MGLCLASS * params);                                 // 0x00152170
	void    setSomeGlobals();                                                // 0x00153A90
	HRESULT UpdateProjection();                                                  // 0x00153EC0
	void    SetDefaultViewport(MGLCLASS * params);                                    // 0x001541E0
	void    ReleaseCaches_MAYBE();                                                    // 0x001564A0

	// the code after this object
	DWORD FormatFromIndex(DWORD format, BOOL flag);                             // 0x00154900
	BOOL  IsFormatListed(DWORD format);                                        // 0x00154970
	UINT  IndexFromFormat(DWORD format);                                        // 0x00154930
	BOOL  someTextureArrayItemIsVolumeTexture(UINT index);                   // 0x00154B00
	void  GetTransposedCurrentMatrix(float * out);                                         // 0x00154360
	HRESULT AddResource(void * object);                                       // 0x00154EE0, registers a resource object
	HRESULT RemoveResource(void * object);                                       // 0x00154F80, unregisters it
	HRESULT ReleaseDevice();
	void  calculatePerformance();
	void  resetPerfCounters();

	void freeSomeTextureArray();
	void FreeMaterialSlots();                                                       // 0x00150F70, does not use this
	HRESULT InitializeLibraries(MGLCLASS * params);
	HRESULT AllocTextureArrays(MGLCLASS * params, DWORD format);
	HRESULT StoreParams(MGLCLASS * params);
	HRESULT AllocResourceTable(MGLCLASS * params);
	void ReleaseResources();
	int FindDisplayFormat(MGLCLASS * params);
	int FindDepthFormat(MGLCLASS * params, DWORD format, BOOL * stencil);
	HRESULT CreateOrResetDevice(MGLCLASS * params, BOOL create);
	HRESULT SetDefaultState(MGLCLASS * params);

	static const IID iid;                                  // 0x001E13E0
};

extern CMGameGL * g_pMGameGLInterface;

#endif
