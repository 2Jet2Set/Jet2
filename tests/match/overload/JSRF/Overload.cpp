/* JSRF Decompilation fixture: two overloads of one name need no // Symbol: pin: the link map
names each at its own address.
Addresses are outside the XBE on purpose: the claims are nonmatching and only resolution is tested.
*/

class COv {
public:
	void Set(int v);
	void Set(float v);
};


// Address: 0x00900000
// Status: nonmatching
void COv::Set(int v) {}


// Address: 0x00900010
// Status: nonmatching
void COv::Set(float v) {}
