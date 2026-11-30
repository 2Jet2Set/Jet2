/* JSRF Decompilation: MUSASHI/EventFactory.cpp
MUSASHI, from 0x00179350: the class factory of vtable 0x001E40C4 with the functions that make
its two classes; see EventFactory.hpp.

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
