/* JSRF Decompilation: MUSASHI/CWave.cpp
MUSASHI, object 0x00173010-0x00174C11: the wave file reader of the sound library; see
CWave.hpp. This file holds the file reader CRiffFile, the wave CWave, the chunk
class CRiffChunk, the class factory CMemoryStreamFactory of the next object and the entry points that
construct that factory.

Evidence for the edges. The three classes are one object: their vtables 0x001E3D30 (22 slots),
0x001E3D88 (23) and 0x001E3DE4 (14) follow each other in .rdata, and the wave constructs the
file reader (0x001734B1 calls the constructor 0x00173440), which constructs the chunk class
(0x00173040 calls 0x00174310). The slots 10 to 17 and the forwarders of the wave and the
file reader are the same bodies (one copy, 0x00173210-0x001732F0, serves both vtables), and
slots 5 to 9 are the folded forwarders 0x001773A0-0x001775E0.

The real range is 0x00173010-0x00174C11 (the name of the file stays 001730E0 for now). Start:
0x00172EA0, 0x00172F20 and 0x00172FA0 (DllGetClassObject, CoCreateInstance and the entry point
of the wave library) belong to the previous object, CStreamSound: 0x00172EA0 is the only place
that constructs the factory CStreamSoundFactory (vtable store at 0x00172EDD), and the factory's scalar
deleting destructor 0x00172C70 sits in that object, so the vtable is emitted there; this object
starts with the file reader's Release 0x00173010. End: the same layout repeats. The factory
CMemoryStreamFactory (vtable 0x001E3E80: destructor 0x00174960, CreateInstance 0x00174980 with its helper
0x001749F0, LockServer 0x00174A90) makes the object of the next unit (0x00175BC0 constructs the
0x78 byte object of the vtables 0x001E3EA8 and 0x001E3E98), and the three entry points that
construct that factory, 0x00174AC0, 0x00174B40 and 0x00174BC0, end the object at 0x00174C11;
0x00174C20 starts the next one.

The functions of the file reader that forward to the file object (+0x0C) or to the chunk tree
(+0x10) return CO_E_NOTINITIALIZED when the pointer is not set. The chunk class keeps its children
in a std::list.
*/

#include "CWave.hpp"

HRESULT __stdcall BuildChunkTree(CRiffFile * reader);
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
