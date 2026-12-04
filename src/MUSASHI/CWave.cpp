/* JSRF Decompilation: MUSASHI/CWave.cpp
MUSASHI, object 0x00173010-0x00174C11: the wave file reader of the sound library; see
CWave.hpp. This file holds the file reader CRiffFile, the wave CWave, the chunk
class CRiffChunk, the class factory CMemoryStreamFactory of the next object and the entry points that
construct that factory.

The functions of the file reader that forward to the file object (+0x0C) or to the chunk tree
(+0x10) return CO_E_NOTINITIALIZED when the pointer is not set. The chunk class keeps its children
in a std::list.
*/

#include "fold_CWave.h"
#include "CWave.hpp"

HRESULT __stdcall BuildChunkTree(CRiffFile * reader);
// Layout: stand-in (a declaration written here with unnamed words for parameters; the function's own header gives it)
extern "C" HRESULT __stdcall OpenStream(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, IFileStream * * out, DWORD f);

// ---- the file reader CRiffFile ----

// Address: 0x00173010
// Status: matching
// Slot 2, Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CRiffFile::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00173040
// Status: matching
// Builds the chunk tree of the reader: a chunk with no outer object reads the reader itself
// (the reader has the slots of the file object) and is kept in +0x10.
HRESULT __stdcall BuildChunkTree(CRiffFile * reader) {
	CRiffChunk * root = new CRiffChunk(NULL);
	if (root == NULL) {
		return E_OUTOFMEMORY;
	}
	HRESULT hr = root->ReadChunk((IFileStream *)reader, NULL);
	if (hr >= 0) {
		root->AddRef();
		reader->chunks = root;
	}
	root->Release();
	return hr;
}
