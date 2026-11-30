// CompileFlags: /Ogityb0 /GX
/* JSRF Decompilation fixture: a function with try/catch, so the object carries the EH
frame (__except_list references, handler stub in .text$x, unwind data in .xdata$x).
No original EH function is available to match, so the claim is nonmatching; the test
checks that the unit compiles and the comparison of its relocations completes.
*/

void Thrower(void);

class CEh {
public:
	void Run();
};


// Address: 0x00920000
// Status: nonmatching
void CEh::Run() {
	try {
		Thrower();
	} catch (...) {
	}
}
