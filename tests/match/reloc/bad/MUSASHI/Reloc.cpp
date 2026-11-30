// Fixture: 0x00152690 stores the vtable pointer 0x001E1290. The bytes equal the
// original, but the address is hard-coded: the original relocates that dword and
// this object does not, so match.py must reject the claim.
struct CSurface {
	const void * const * vtbl;
	void CallDestructor();
};

// Address: 0x00152690
// Status: matching
void CSurface::CallDestructor() {
	this->vtbl = (const void * const *)0x001E1290;
}
