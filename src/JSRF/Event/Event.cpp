/* JSRF Decompilation: JSRF/Event/Event.cpp
Object 0x00024240-0x000243EF: Event (vtable 0x001C4CD0, id of the event
action; every slot is the base one) and the four wrappers of Win32 calls that
follow its destructor (ReadFile, FlushFileBuffers and CloseHandle, VirtualAlloc,
VirtualFree), which the file and save code call.

Evidence. In this order the compiled unit has the original layout (constructor,
destructor, wrappers, then the generated scalar deleting destructor at
0x000243D0) and the constructor, which makes CEventCamera (CEventCamera) and
CEventPlayer (EventPlayerTypes), is not deferred. The wrappers have no EH block
of their own and are called from elsewhere; they are put in this object
because the scalar deleting destructor at 0x000243D0 comes after them.
*/

#include "CEventCamera.hpp"

// Address: 0x00024240
// Status: matching
// Quality: stand-in (the members cleared by a memset from the first of them with a counted size of 8 words)
Event::Event(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int eventId) :
	CActBase(lpParent, ActID, ActFlag) {
	memset(&this->reserved_MAYBE, 0, 8 * sizeof(DWORD));
	g_lpActMan->setEventNextFrame(TRUE);
	new CEventCamera(this, eACTID_EVENTCHILD1, eACTFLAG_CAMERA, eventId);
	this->eventId = eventId;
	if (eventId >= 0) {
		g_ownsEventFile_MAYBE = 0;
		new CEventPlayer(this, eACTID_EVENTCHILD2, (eACTFLAG)0x5100, this->eventId);
	}
}

// Address: 0x00024330
// Status: matching
Event::~Event() {
}

// Address: 0x000243D0
// Status: matching
// Event::`scalar_deleting_destructor', generated with the vtable of the
// constructor.

// Address: 0x00024340
// Status: matching
// Reads from a file and returns the number of bytes read.
DWORD ReadBytes(HANDLE hFile, void * lpBuffer, DWORD nNumberOfBytesToRead) {
	DWORD read = 0;
	ReadFile(hFile, lpBuffer, nNumberOfBytesToRead, &read, NULL);
	return read;
}

// Address: 0x00024370
// Status: matching
void CloseFile(HANDLE hFile) {
	FlushFileBuffers(hFile);
	CloseHandle(hFile);
}

// Address: 0x00024390
// Status: matching
// Quality: stand-in (MEM_COMMIT | MEM_RESERVE and PAGE_READWRITE written as numbers)
void * AllocVirtual(DWORD size) {
	return VirtualAlloc(NULL, size, 0x3000, 4);
}

// Address: 0x000243B0
// Status: matching
// Quality: stand-in (MEM_RELEASE written as a number)
void virtualFree(void * ptr) {
	VirtualFree(ptr, 0, 0x8000);
}
