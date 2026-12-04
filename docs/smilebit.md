# How Smilebit wrote code

What follows is read off the source that matches: each habit is a form that gives the original's bytes where the
plausible alternatives do not. Addresses name matched functions to copy from. Where a habit and its opposite both occur,
the signs in the original that tell them apart are given; copy the spelling of a matched sibling first. What each form
does to the bytes, and the signs that point to it, are in
[how the compiler decides the bytes](compiler.md).

## What is known of the original source

- The game and MUSASHI are C++ built with exceptions, vtables and no RTTI but the STL's, under the flags of
  [Flags](building.md#flags); per-unit flags are real and rare. The game has no C unit of its own.
- The image carries no symbols for the game or MUSASHI. Class and function names in the tree are the decompilers'
  (`_MAYBE` marks a guess). CRI's names are real (its SDK library keeps them), and so are Microsoft's.

## Files and order

- One `.cpp` per object, named after its class. A file is written the way a person writes it: constructor, destructor,
  the operations, then the searches and getters they use. The compiler turns that order inside out; address order is
  never source order ([reading an object's order](layout.md#reading-an-objects-order)).
- A small helper stands behind its caller as an `inline` function of the `.cpp`, and is called. The constructor stands
  ahead of the destructor.
- Inline event slots (`void Exec0Event() { Exec0Default(); }`) are written in the class in the header and come out in
  the file that defines the constructor, where the vtable is emitted.

## Class shape

**The game's actions.** Nearly every game object derives from `CActBase` (exec tree links, draw lists, flags, id). The
constructor passes `(lpParent, ActID, Flags)` to the base, and each mode of the game has a trio of slots (`Exec0X`,
`Exec1X`, `DrawListX(unsigned phase)` for Default, Event, CoveredPause, FreezeCam, UncoveredPause).

- A child is created with `new X(this, id, flags)` and the pointer not kept: the constructor links it into the tree. An
  object ends itself with `SetDelete(this)` (184 places).
- Singletons are found by their fixed id, `g_lpActMan->GetAction(eACTID_SOUNDMANAGER)`, cast to the class and tested for
  NULL (523 places). Global C functions wrap a manager's member this way (`AddWavInfo` 0x119670 looks up the sound
  manager, returns 0 without one, and forwards).
- State is an `int state` member driven by a `switch` in `Exec0Default` or `Exec0Event`. Classes with multiple
  inheritance keep a table of member pointers: `SprayerState g_sprayerStates[11] = { &CSprayer::State0, ... }`, called
  as `(this->*g_sprayerStates[this->state])();`. Such tables have 8-byte entries and a dynamic initializer, and can hold
  functions nothing calls directly.
- A constructor that stores the base vtable, constructs a sub-object, then stores its own vtable has that sub-object as
  a second base, not a member (CSprayer: `struct CSprayer : CMissionComponent_MAYBE, SprayerFields, CSpray`). Members
  are constructed after the vtable store.
- A class that declares no destructor gets an implicit one: `~CDrawBase` (0x121D0) is only `jmp ~CActBase`, and derived
  destructors call `~CActBase` directly. An empty user-declared destructor would store a vtable first.
- Empty virtual members are written inline; the linker folds them into one shared no-op (0x11C90), which can also serve
  as a member-function table entry.
- An action's event, freeze and pause slots that only call its own default (`Exec0Event` calling `Exec0Default`,
  `DrawListFreezeCam` and `DrawListUncoveredPause` calling `DrawListDefault`) are each class's own: CActBase's are
  empty. Some 120 are written in the class and some 160 as `inline` members at the end of the `.cpp`, which is where
  their object emits them; the linker folds them all (0xB3DE0, 0xAECC0, 0xAEE80).
- A member that ignores `this` is still a member: a caller that loads ecx before a call that looks `__stdcall` calls a
  `__thiscall` member (`CFlock::StopSoundHandle`, `CFlock::IsSoundHandlePlaying`; also 0xC62B0, 0xC6460, 0xC5B50, where
  only the caller shows it, by a temporary that avoids ecx before the call).
- A destructor that calls its own class's slots through the vtable it has just stored calls an inline member, defined at
  its place, that makes those calls (`~CInputManager` and slot 16, 0x160C30). Calls written in a destructor itself are
  bound directly.

**MUSASHI's graphics objects** (MGameGL, CDrawBuffer, CDrawFactory) are COM-shaped without COM: `virtual __stdcall`
methods in slot order starting with `QueryInterface`, `AddRef`, `Release`, a plain `ULONG refCnt`, an empty inline
destructor, an inline constructor that only clears members, and the real set-up in a separate `Init`:

```cpp
ULONG __stdcall CQuadBatch::AddRef() { return ++this->refCnt; }                       // 0x157CA0
	ULONG count = this->refCnt - 1;                                               // Release, 0x157DB0
	this->refCnt = count;
	if (count == 0) { ReleaseBuffer(this); delete this; count = 0; }
	return count;
```

`delete this` puts the vtable store ahead of `operator delete`. A slot that points at another class's identical body is
an inline virtual of this class. A middle class with no vtable store is `__declspec(novtable)`.

**MUSASHI's sound, input and stream library** is real COM: interfaces as `__declspec(novtable)` structs of pure `virtual
__stdcall` slots, `AddRef` and `Release` in a novtable base (`_InterlockedIncrement` on the count), `QueryInterface` in
the class, an `outer` object for aggregation (CSoundSystem, CMemoryStream 0x1753D0). The IID test is an inline helper in
exactly this form:

```cpp
return a == b ? true : !memcmp(a, b, sizeof(IID));
```

`if (a == b) return true;` or `||` give another register or fold the test into the jump. Each class factory is two
objects: the factory, and what makes the objects with the entry points. Each server's class object defines its object
count with its lock count behind it, the `g_cObj`/`g_cLock` pair COM servers of the time declared; `LockServer` counts
in a lock word of the factory object just ahead, so the lock count is never referenced.

**Global objects.** Globals with inline constructors are folded into `.data` and globals with only a destructor get an
`atexit` initializer ([data inside an object](layout.md#data-inside-an-object)). The region managers share one inline constructor
and the same 0x14 bytes.

## Control flow

**One result, one return (MUSASHI).** The library is written with one `HRESULT hr`, assigned on every path, a single
`return hr;` at the end, every test nested with the success as the then-branch and the failure in the `else`, and the
work after an allocation behind a test of the result:

```cpp
HRESULT __stdcall CBufferedFile::Open(const char * path) {               // 0x1766D0
	HRESULT hr;
	if (this->file != INVALID_HANDLE_VALUE) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (path != NULL) {
		...		if (this->buffer != NULL) { hr = S_OK; } else { hr = E_OUTOFMEMORY; }
				if (hr >= 0) { strncpy(this->path, path, sizeof(this->path)); }
		...
	} else { hr = E_INVALIDARG; }
	return hr;
}
```

Early returns, `goto done` or a `return` inside a loop each move the callee-saved pushes
([callee-saved push placement](compiler.md#callee-saved-push-placement)). An `hr` the original leaves unset on a dead path stays
unset.

**The game** returns early: `if (x == NULL) return;`, `if (count >= 0x100) return 0;`, each guard its own `if`; a BOOL
function opens with `if (active != 1) return FALSE;` (0x732D0). A loop leaves with `break` and the function returns
after it.

- A search is a counted `for` that jumps out on a hit: `for (n = 0; n < count; n++) if (a[n] == v) { x = n; goto found;
  } x = 0; found:` (PlaceSelectedPlayer). A test after a search loop rereads the member bound (`if (painted <
  tag->GMarkCnt)`, 0x111900).
- Two outcomes are often told apart by a flag and a second test rather than a `goto`: `found` set where the query hits,
  then `if (!found) {...} else {...}` (0x861A0); `BOOL keep = TRUE; switch (...) {...} if (!keep) ...` (0xA71A0); flags
  `half` and `hat` set in a chain and tested behind it (0x1626C0); 0xE6F70, 0xF1480.
- Shared tails are written out in each case or state, not reached by `goto` (CClearScreen 0x72C00, 0x73C20, 0xAB740,
  0x100BB0). The compiler merges the copies itself.
- The same call or store is often written in each branch where one after the join would do; the compiler merges them
  back with other registers. The signs are in
  [duplicated statements](compiler.md#duplicated-statements-repeated-tests-and-the-merge-after-allocation).

**Switches.**

- A small set of values is a `switch`, and the cases are written in the original's block order (0x707C0 orders them by
  return value). The byte forms of one-case, nested and unsigned switches are in [switch forms](compiler.md#switch-forms).
- A switch an earlier guard makes exhaustive has no `default`, and a local assigned in every case is read unset on the
  dead path (CheckFlagCondition, WriteStateFlag, ClearStateFlags; compiler warning C4701 in the original too).
- Skip counts are an if/else chain with summed calls, `f(2) + f(1) + f(0)` (0x15DCE0).

**Conditions.**

- A compound test is often held in a BOOL local: `BOOL shown = a == 1 || a == 2; if (shown) ...` (0xE8280, 0xE8500,
  0xE08A0, 0xDBBA0, 0xDBD80); also for float `||` and `&&` (0x132BC0, 0x1BE50). It keeps the then-branch first.
- A flag result is a local set by an if: `BOOL r = FALSE; if (a == b) r = TRUE; return r;`. `return a == b` gives
  `sete`. A value copied into eax behind its setcc is set in an if/else, not by `?:`; a flag loaded with `movzx` after
  the operation is an if/else of constants (0x87430, 0xCFB40).
- Min/max clipping is a ternary in the original's arm order (CMemoryStream::ReadToMemory 0x1754C0); `x = f() ? 3 : 4`
  gives `neg; sbb; add 4`; a select written as arithmetic (`0xE + (x == 0xE) * 4`) is a ternary (0xD1720).
- In the MUSASHI file code a Win32 failure is asked first: `if (SetFilePointer(...) == (DWORD)-1) hr = ...; else if
  (ReadFile(...)) ...; else {...}` (0x176850; what the order does to the zero register is in
  [zero and constant registers](compiler.md#zero-and-constant-registers)).

## Loops

- Loops are plain; what looks hand-unrolled is the compiler's unrolling
  ([loops: unrolling and rotation](compiler.md#loops-unrolling-and-rotation)). Constant stores to adjacent fields in an odd order
  or each with a fresh zero are a small loop (`for (i < 5) (&f)[i] = 0;`, VersusModeSelect).
- The shape of the array or the loop nest is the original's: a flat 95-float loop is `19 * 5`; the item weights of
  0x4D460 are two nested loops of four rows of eight, not one of 32.
- Arrays are indexed by the counter: `this->floors[i]`, `this->corners[i + 4]`, `feet[i]` (0xEF0E0); a list member
  indexed in the body, `&((T *)this->m)[i]` (0x9E910); `this->a[i * 3 + j]`. Walking pointers occur too, stepped in the
  `for` clause in the original's order (`meshes++, i++`; `i++, stage++` 0xCC390); `&entries[n]` with `n++` differs from
  `entries++` ([induction variables](compiler.md#induction-variables-and-strength-reduction)).
- A parameter that walks a buffer is advanced itself: `file = (BYTE *)file + 0x10` (0x36900, 0x36AF0, 0x36B50); a
  section header is stepped over with `S * section = (S *)item++;` (0x38F10, FileTypeReaders).
- Zeroing is sometimes a counted loop (`for (i < N) p[i] = 0`, 0x36760, 0x36050, 0x4B6A0) and sometimes `memset` of a
  member range (the `lea reg` first, 0x128DA0) or of a struct (`memset(p, 0, sizeof(*p))`).

## Bits and flags

- Flags are enums of shifted bits (`eACTFLAG_DELETE = 1 << 31`) and tested with masks; the code each sign test gives is
  in [integer widths, constants and bit tests](compiler.md#integer-widths-constants-and-bit-tests).
- A mask of two bits is often tested bit by bit, `(flags & 1) || (flags & 2)`; one `if` per case sets a flag (`case 0:
  if (flags & M0) grey = TRUE; break;`, 0x115030); a mask built in place, `(state & (7 << (k * 3))) == (7 << (k * 3))`
  (0x111900).
- A byte read into a `UINT` keeps its mask after the shift (`>> 4 & 0xF`).
- A flag word updated in two steps: `|= x | 0x900; ... |= 0x100;`.
- `x > 0` on an unsigned value where the original has `jbe`, `x != 0` where it has `je`; `count <= 2` where the constant
  2 is shared with a later `state = 2`.
- Packed fields are built in loops: `for (i < 10) v = (v << 3) | g` (SetTagCovered); `out = out << 1 | bit`.

## Types, casts and pointers

- Win32 types throughout: `BOOL` (an int, 0 or 1) for truth, `UINT` counters, `DWORD` raw words, `WORD` parameters (a
  16-bit push), `unsigned short` locals where the code does 16-bit arithmetic (`imul r, r, 0xFFF6`, 0x2D480), `unsigned
  __int64`/`ULARGE_INTEGER` for 64-bit file values (an unused frame word is a 64-bit output's high half, 0x16C6A0). A
  bound copied whole goes through a union's `QuadPart` (0x177E40).
- File data is walked by the offsets in the file: `T * item = (T *)(base + off); S * section = (S *)item++;`
  (FileTypeReaders). Adjacent fields are indexed as an array, `(&item.a)[j]` (0xB6ED0, PlayerFileLoaders); a float array
  is copied as a struct, `*(D3DVECTOR *)arr = *p` (0x55DD0).
- Floats are copied as raw dwords between vertices: `*(DWORD *)&a = *(DWORD *)&b`, as separate statements in the
  original's store order (CounterWindow, DigitCounter). A `D3DVECTOR` is copied field by field where the original has
  `mov`/`mov` pairs and by struct assignment where it has the pointer copy.
- COM methods are `__stdcall`, MUSASHI's matrix stack `__fastcall` (PopMatrix, PushMatrix 0x11EAF0).
- The game reaches D3D through d3d8.h's inline methods (`Direct3D::CheckDeviceFormat`, `CheckDepthStencilMatch`, the
  deferred render state setter: 0x1549A0, 0x14F720, 0x1564B0) and DirectSound through the XDK's inline C++ methods
  (`buffer->Play(...)`, 0x16F4B0, 0x16CFF0). Calls written flat lay out differently.

## Floats

- Literals carry enough digits to round to the original bits: 182.04444885f (0x43360B60, 65536 / 360), 1.388888836f,
  2.7777777f. Angles are integers with 0x10000 to the turn: `int angle = ASin(c) & 0xFFFF;`.
- Float locals are used freely for intermediate values: `float s = rng.get(); v = s * v;`, `float length = vNorm(n);`.
  Each one fixes an evaluation order ([x87 operand order](compiler.md#x87-operand-order-and-evaluation)).
- Parentheses in float expressions are respected and are often a macro's: `((after * point[0].y) + ...)`, `c.t = (time -
  (float)rint(x));`. A `(float)` cast on a float product emits no code but stops `(x * c1) * c2` folding: `#define
  grindSetting(s) ((float)(...getGraphicsSetting(s) * 10000.0f) * 4.6296295e-06f)` (PlayerEffects).
- A divisor is written out at each use (`/ (second - first)`), sums in natural order; a `double` holds a value stored
  twice (0x131720), `float offset[2][2]` the differences of a cross product (0xAD3A0), `D3DVECTOR x[2]` a from/to pair
  for a collision call.

## Macros and inline helpers

- Where the original recomputes an address or rereads a member at every use, the source was a macro, not an inline
  function. PlayerEffects (0x94AB0) has, under our names, `keepEffect(effects, handle, active, wanted, type, ...)` and
  `speedEffectStrength(strength, player)` as brace-block macros, and `#define RELEASE(i) if (this->handles[i] >= 0) {
  effects->StopEmission(this->handles[i]); }`. A COM object reached through a global plus an offset is a macro read at
  each use (0xA2960).
- A helper is plain `inline`; `__forceinline` only where the compiler leaves it out of line (98 of 138 helpers match as
  `inline`), and a forced one carries a stand-in mark. The compiler expands a helper at the first calls in a function
  and calls it once that function's allowance is used up, so where the original has the body at a later call too, the
  body was written out there: BlendVector's fourth blend in MoveAlongBlendedTrack, the player lookups of
  CMission::runListenerCmds, freeParticle in CParticleSystem::Exec0Default. The helper still needs one call that it
  expands, or its own copy, which the linker's sort of identical functions counts, is gone. Never `static __forceinline`. An inline helper's arguments go through stack slots (0x44F00,
  CLensFlare::ComputeFlareColours); a struct temporary 4-aligned in the frame is a helper's by-value parameter.
- Code that duplicates a function of the same object is that function, defined `inline` in the `.cpp` and called: the
  compiler expands some calls and keeps the body for the others (deleteActionChild in the five recursiveExec1 functions,
  CPlayer's nine small members 0x7E830).
- A block that is one arm of a same-object function taking a flag is that function called with a constant:
  `CHoverMember_MAYBE::SetSoundsPlaying(FALSE)` in a destructor, `CEffectSequence::SetEffectKind(x, TRUE)` (0xF2090).
- An inlined compare loop whose completion leaves the outer loop is a forced-inline helper returning BOOL (0x18920).
- Intrinsics: `strlen` and `strcpy` loops (0xFA7E0, 0xFB5C0, 0xFB680, FileTypeReaders), `memset`, `memcmp`.
- `__asm nop` occurs in game code: 0x7AF90 has `test/je` over one `nop`, and the asm block keeps `this` in a stack slot
  reloaded at every use.

## Statics, globals and tables

- Data used only by its own object is a file-scope `static`; the compiler then knows member stores cannot alias it. A
  store sunk below later loads, or a global float kept on the FPU across an unrelated load, marks such a static and
  names the object that owns the data (0x12E240, 0x12F600, 0x2DA70; 0x154C30's timers).
- Globals are reached directly or through a local pointer to a part: `sdData * lpSaved = &g_scratchPad.saveData`
  (SaveDataResetTestRun, SaveDataRestoreTestRun). The scratch pad and six tables are `__declspec(align(32))`, which
  gives the functions naming them a frame ([frames with EBP](compiler.md#frames-with-ebp)).
- Function statics occur (the screen quad of 0x50690, the professor K table of 0x51780). Tables of 16-byte elements are
  arrays of `D3DVECTOR4`-sized records (a read through a register for x and base+offset for y and z).
- `char root[] = "X:\\"; root[0] = drive;` builds drive paths (an immediate store under `/GF`); path buffers are `char
  path[304]`, scratch buffers `char buf[0x100]` (0x21830).

## Memory

- `new` and `delete` throughout the game; MUSASHI allocates buffers with `HeapAlloc(GetProcessHeap(), 0, n)` and aligned
  blocks with `AllocAligned16`.
- `delete p;` is written both bare (MGameGL 0x152270, where an `if (p)` guard would keep identical branches apart) and
  guarded (`if (this->box.parts != NULL) delete this->box.parts;`, ~CTrackCar).
- A constructor clears member ranges with `memset` (`CPlayerBase::CPlayerBase`), writes constant size and flag stores
  before field copies, and stores runs to one struct in header member order (0x161B0, 0x15480).

## The STL

MUSASHI uses the compiler's real Dinkumware `<vector>` and `<list>`, version 3.10 (the 3.09 headers break matching
functions); the game holds MUSASHI's objects through novtable interfaces.

- Element types are distinct where the code has distinct `_Incsize` instances, even with equal layouts (SilentRange and
  FillRange, the stream lists); shared where code folds (`vector<CSoundBuffer *>`).
- Loops are `for (it = l.begin(); it != l.end(); ++it)`, always `++it`, with `end()` reread each pass. `iterator it;`
  for a null iterator. `resize(n, v)` with an explicit value. `clear()` is `_Tidy()` in this library. Each of these
  forms also decides order ([the back end's walk](layout.md#the-back-ends-walk)).
- A bounds test is `first != NULL && i < vec.size()`.
- `std::logic_error` has its inline `virtual ~logic_error() {}`, so `~length_error` folds with it (0x160860, 0x160E80).

## Error handling

`/GX` is on everywhere, but game code has almost no `try`; exceptions come from the STL (`_Xlen`, `_Xran`, `_Insert_n`'s
`catch (...) { throw; }`). MUSASHI returns HRESULTs (`CO_E_ALREADYINITIALIZED`, `CO_E_NOTINITIALIZED`, `E_INVALIDARG`,
`E_OUTOFMEMORY`, `E_NOINTERFACE`, `HRESULT_FROM_WIN32(GetLastError())`, `0x80004001` for an unimplemented slot). Game
functions return BOOL, 0/1 or -1 and check little. What the compiler makes of `/GX` is in
[exception handling](compiler.md#exception-handling).

## Flawed but real

The bytes prove these. Write them as they are.

- An unsigned loop test that is always true: `for (n = 0; n >= 0; n++)` (CRI, wxCrsForceUnlock 0x1437B0; 0x5DC90).
- A test that is never true still counts toward the compiler's inline allowance and leaves a gap in CRI's message
  numbers (cvFsOpen's `#2`).
- Locals read unset on dead paths (`lpFlags`, `hr`): initializing them changes the code.
- A store one past an array into the next member, through a `for (int k ...)` counter that VC7's scope rule leaves at 16
  after the fill loop (0xB4FD0, `childActions[16]`).
- A flag set again where it is already set: `ok = TRUE` at its declaration and again at the top of the turns (0xB8A60).
- Data built on first use and never marked built (`planeMade` stays 0, 0x18260), and a dead `&plane->normal`.
- A failed read that leaves its file open (0x12D120); a dead normalized copy (PlayerEffects); buffers declared twice the
  size used (0x7AF90).
- A `new` the compiler finds dead, leaving an unwind entry with no action (0x119590).
- A sum computed in the loop condition and again in the body; a member read twice where it could have been held.

## The library authors

**CRI** (ADX, `src/CRI`) is C, `/O2 /Gy` or `/O2 /Ob0 /Gy` per file, with CRI's own types (`Sint32`, `Uint16`, `Sint8`)
and objects passed as handles (`ADXB_OBJ *b`). The byte signs of its forms are in [library code](compiler.md#library-code).

- Byte order goes through macros: `CRI_BE16S(p)`, `(Uint16)((((Sint8 *)p)[0] << 8) | (((Sint8 *)p)[1] & 0xff))`, for
  big-endian shorts from signed bytes (`src/CRI/cri_be.h`); `CRI_BE16` for unsigned pairs; one 32-bit swap macro masked
  on every byte, read into the destination and swapped there (`*sfreq = RD32(p); *sfreq = SWAP32(*sfreq); p += 4;`). The
  destination's signedness decides the code.
- Small functions are called and expanded by the compiler: accessors that report a NULL handle and return -1
  (`mwRnaGetTransSw`, `mwRnaGetPlaySw`), the error report `cvFsError`, `releaseCvFsHn`, `mwlRnaStartCopy`. A function
  the SDK library has and the image lacks is expanded everywhere: write it static and call it.
- A choice of two values is written arm by arm (`if (nch == 1) n = ck[0].len; else if (...) n = ck[0].len; else n =
  ck[1].len;`, mwlRnaStartTrans 0x13E790); a factor is read through the handle at each use (`h->nch`, 0x141A00); calls
  with shared arguments are a plain chain `if (a) f1(p, s, n); else if (c) f2(p + 1, s, n); else f2(p, s, n);`. Clamps
  are ternaries on the member, `h->pos = (h->pos >= h->nsect) ? h->nsect : h->pos;` (0x13C600, 0x13F9E0, 0x142210), and
  a locked region has one unlock at its end.
- Functions that are static in the SDK library are static here.

**Microsoft** (XDK, `src/XDK`) writes macros as declared (`SET_FREELIST_BIT`, `USB_BUILD_CONTROL_TRANSFER`), `__inline`
header functions, `volatile` hardware registers and push-buffer pointers, and debug blocks (`if (DBG_CHECK(TRUE))`,
XAPI's empty free-build `RIP`) that the retail macros empty, since what is dead still shapes the code. RtlCreateHeap has
an `if (Flags & HEAP_CREATE_ALIGN_16)` whose two arms compile to the same code. The byte signs are in
[Library code](compiler.md#library-code).
