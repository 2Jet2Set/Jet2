// <dxcapi.h> for every system: the part of the DirectX Shader Compiler's interface the host uses.
//
// The interfaces are COM's as on Windows, starting with IUnknown's three functions, with the same GUIDs. The
// library's types have other widths than our windows.h's (its LONG and ULONG are the system's long, its BOOL a bool),
// so these declarations use the library's.
#pragma once
#include <windows.h>
#undef __uuidof   // mingw's macro. clang has the keyword.

struct __declspec(uuid("00000000-0000-0000-C000-000000000046")) IUnknown;
struct __declspec(uuid("8BA5FB08-5195-40e2-AC58-0D989C3A0102")) IDxcBlob;
struct __declspec(uuid("7241d424-2646-4191-97c0-98e96e42fc68")) IDxcBlobEncoding;
struct __declspec(uuid("A3F84EAB-0FAA-497E-A39C-EE6ED60B2D84")) IDxcBlobWide;
struct __declspec(uuid("3DA636C9-BA71-4024-A301-30CBF125305B")) IDxcBlobUtf8;
struct __declspec(uuid("CEDB484A-D4E9-445A-B991-CA21CA157DC2")) IDxcOperationResult;
struct __declspec(uuid("58346CDA-DDE7-4497-9461-6F87AF5E0659")) IDxcResult;
struct __declspec(uuid("228B4687-5A6A-4730-900C-9702B2203F54")) IDxcCompiler3;
struct IDxcIncludeHandler;

struct IUnknown {
	virtual HRESULT QueryInterface(const GUID & iid, void ** object) = 0;
	virtual unsigned long AddRef() = 0;
	virtual unsigned long Release() = 0;
};

// A buffer with its size
struct IDxcBlob : IUnknown {
	virtual void * GetBufferPointer() = 0;
	virtual size_t GetBufferSize() = 0;
};

struct IDxcBlobEncoding : IDxcBlob {
	virtual HRESULT GetEncoding(bool * known, UINT32 * codePage) = 0;
};

// UTF-8 with a zero after it, for the compiler's errors
struct IDxcBlobUtf8 : IDxcBlobEncoding {
	virtual const char * GetStringPointer() = 0;
	virtual size_t GetStringLength() = 0;
};

struct IDxcOperationResult : IUnknown {
	virtual HRESULT GetStatus(HRESULT * status) = 0;
	virtual HRESULT GetResult(IDxcBlob ** result) = 0;
	virtual HRESULT GetErrorBuffer(IDxcBlobEncoding ** errors) = 0;
};

// What a result can hold. We only ask for the object and the errors.
typedef enum DXC_OUT_KIND {
	DXC_OUT_NONE = 0,
	DXC_OUT_OBJECT = 1,
	DXC_OUT_ERRORS = 2,
	DXC_OUT_PDB = 3,
	DXC_OUT_SHADER_HASH = 4,
	DXC_OUT_DISASSEMBLY = 5,
	DXC_OUT_HLSL = 6,
	DXC_OUT_TEXT = 7,
	DXC_OUT_REFLECTION = 8,
	DXC_OUT_ROOT_SIGNATURE = 9,
	DXC_OUT_EXTRA_OUTPUTS = 10,
	DXC_OUT_REMARKS = 11,
	DXC_OUT_TIME_REPORT = 12,
	DXC_OUT_TIME_TRACE = 13,
	DXC_OUT_FORCE_DWORD = 0xFFFFFFFF
} DXC_OUT_KIND;

struct IDxcResult : IDxcOperationResult {
	virtual bool HasOutput(DXC_OUT_KIND kind) = 0;
	virtual HRESULT GetOutput(DXC_OUT_KIND kind, const GUID & iid, void ** object, IDxcBlobWide ** name) = 0;
	virtual UINT32 GetNumOutputs() = 0;
	virtual DXC_OUT_KIND GetOutputByIndex(UINT32 index) = 0;
	virtual DXC_OUT_KIND PrimaryOutput() = 0;
};

#define DXC_CP_ACP 0
#define DXC_CP_UTF8 65001
typedef struct DxcBuffer {
	const void * Ptr;
	size_t Size;
	UINT Encoding;
} DxcBuffer;

struct IDxcCompiler3 : IUnknown {
	virtual HRESULT Compile(const DxcBuffer * source, const wchar_t ** arguments, UINT32 count, IDxcIncludeHandler * includes,
	                        const GUID & iid, void ** result) = 0;
	virtual HRESULT Disassemble(const DxcBuffer * object, const GUID & iid, void ** result) = 0;
};

// The library's only entry point
typedef HRESULT (* DxcCreateInstanceProc)(const GUID & clsid, const GUID & iid, void ** object);

static const GUID CLSID_DxcCompiler = { 0x73e22d93, 0xe6ce, 0x47f3, { 0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0 } };
