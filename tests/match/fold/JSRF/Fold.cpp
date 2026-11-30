/* JSRF Decompilation fixture: functions the linker keeps in one copy share an address in the
link map. The definition below a claim says which one it is, so a pin there is redundant; a
claim with no definition below it needs the pin. Addresses are outside the XBE on purpose:
the claims are nonmatching and only resolution is tested.
*/
class CFold {
public:
	void Exec0Default();
	void Exec0Other();
	void Other();
};
// Address: 0x00910000
// Status: nonmatching
void CFold::Exec0Default() {}
// Address: 0x00910000
// Status: nonmatching
// Symbol: ?Exec0Other@CFold@@QAEXXZ
void CFold::Exec0Other() {}
// Address: 0x00910000
// Status: nonmatching
// No definition here says which of the two this is.

// Address: 0x00910100
// Status: nonmatching
void CFold::Other() {}
