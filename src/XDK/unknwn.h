/* JSRF Decompilation: XDK/unknwn.h
IUnknown of the XDK's unknwn.h: the three slots every COM object starts with, which the Direct3D library calls. */

#ifndef UNKNWN_H
#define UNKNWN_H

struct IUnknown {
	virtual HRESULT __stdcall QueryInterface(const IID & riid, void ** ppvObject) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
};

#endif
