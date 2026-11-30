/* JSRF Decompilation: MUSASHI/EventFactory.cpp
MUSASHI, from 0x00179350: the class factory of vtable 0x001E40C4 with the functions that make
its two classes; see EventFactory.hpp.

Evidence for the edges. The vtable 0x001E40C4 holds QueryInterface 0x00179350 (the first
function after the asynchronous file object, whose scalar deleting destructor ends at 0x0017934D),
AddRef 0x00177FE0, Release 0x001664D0, CreateInstance 0x00179400, LockServer 0x001795E0 and the
scalar deleting destructor 0x001793E0. CreateInstance calls 0x001794A0 and 0x00179540 (forward
calls), which make the 0x10 and 0x3C byte objects; the LockServer at 0x001795E0 is the next
function; it is slot 4 of the same vtable, followed by the entry points 0x00179610 (the class
factory for the class id 0x001E40FC, whose construction emits the scalar deleting destructor),
0x00179690 (CoCreateInstance) and the creation entry points 0x00179710 and 0x00179770. The next
function, 0x001797E0, is slot 3 of the vtable 0x001E410C (Event.cpp). The object
therefore holds 0x00179350-0x001797DF.
*/

#include "EventFactory.hpp"

// Address: 0x00179350
// Status: matching
// Symbol: ?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z
// QueryInterface of the class factory: IUnknown and IClassFactory give the factory itself; any
// other interface goes to the outer object (the one at +4) if there is one. The body is the one
// that every class factory of the library shares (the first user in the image is this
// factory's vtable).
HRESULT __stdcall CEventFactory::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IClassFactory)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else {
		IUnknown * outer = this->outer;
		if (outer != NULL) {
			hr = outer->QueryInterface(*riid, ppvObject);
		} else {
			*ppvObject = NULL;
			hr = E_NOINTERFACE;
		}
	}
	return hr;
}
