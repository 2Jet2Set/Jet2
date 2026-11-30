// Fixture: the same store through a real symbol; the relocation resolves to the
// data symbol the tree's map has at 0x001E1290, so the claim matches.
extern "C" const void * const CSurface_vtable[];

struct CSurface {
	const void * const * vtbl;
	void CallDestructor();
};

// Address: 0x00152690
// Status: matching
void CSurface::CallDestructor() {
	this->vtbl = CSurface_vtable;
}
