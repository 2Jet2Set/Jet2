# How Smilebit wrote code

These are the habits of Smilebit's programmers as the matched source shows them. Each habit is a way of writing
something that gives the original's bytes where the obvious alternatives don't, which also makes this the first place
to look when replacing a stand-in. Where a habit and its opposite both occur, the signs that tell them apart are given.
The best guide is usually a matched function next door: copy its spelling first.

Addresses point at matched functions worth reading. Why each form gives the bytes it does is in
[How the compiler decides the bytes](compiler.md).

## What the image says about the source

The game and MUSASHI are C++, built with exceptions and vtables and without RTTI (apart from what the STL brings), under
the flags in [Flags](building.md#flags). A few objects have flags of their own, but very few. The game has no C files.

The XBE has no symbols for the game or MUSASHI, so every class and function name in those folders was chosen during
the decompilation, and `_MAYBE` marks a guess. CRI's names are real, because CRI's own SDK library keeps them, and so
are Microsoft's.

## Files and order

Each object is one `.cpp`, named after its class, and it's written the way people write files: constructor,
destructor, the operations, then the searches and getters those use. The compiler turns that order inside out, so the
order of functions in the XBE is never the order of the source ([Reading an object's order](layout.md#reading-an-objects-order)).

A small helper is an `inline` function in the `.cpp`, written just behind the function that calls it. The constructor
comes before the destructor.

Inline event slots such as `void Exec0Event() { Exec0Default(); }` are written in the class, in the header. They come
out in the file that defines the constructor, because that's where the vtable is emitted. The folded copies of
Exec0Event, Exec1Event, DrawListEvent, DrawListFreezeCam and DrawListUncoveredPause at 0xAECC0, 0xAEE80, 0xAE660 and
0xB3DE0 are of this kind.

## Classes

### The game's actions

Nearly every object in the game derives from `CActBase`, which holds its links in the exec tree, its draw lists, flags
and an id. A constructor passes `(lpParent, ActID, Flags)` to the base. Each mode of the game has a trio of virtual
slots, `Exec0X`, `Exec1X` and `DrawListX(unsigned phase)`, where X is Default, Event, CoveredPause, FreezeCam or
UncoveredPause.

- A child is created with `new X(this, id, flags)` and the pointer is thrown away, because the constructor links the
  child into the tree. An object ends itself with `SetDelete(this)`, which happens in 184 places.
- Singletons are looked up by their fixed id, as in `g_lpActMan->GetAction(eACTID_SOUNDMANAGER)`, cast to the class and
  tested for NULL (522 places). Global C functions wrap a manager's members this way: `AddWavInfo` (0x119670) looks up
  the sound manager, returns 0 if there isn't one, and forwards the call.
- An object's state is an `int state` member driven by a `switch` in `Exec0Default` or `Exec0Event`. Classes with
  multiple inheritance use a table of member function pointers instead, such as
  `SprayerState g_sprayerStates[11] = { &CSprayer::State0, ... }`, called as `(this->*g_sprayerStates[this->state])();`.
  These tables have 8-byte entries and a dynamic initializer, and they can hold functions nothing calls directly.
- A constructor that stores the base's vtable, constructs a sub-object and only then stores its own vtable has that
  sub-object as a second base class rather than a member. CSprayer is
  `struct CSprayer : CMissionComponent_MAYBE, SprayerFields, CSpray`. Members are constructed after the vtable store.
- A path node turned back into its object, `p ? p - 0x44 : 0`, is `static_cast<CPathThrower_MAYBE *>(node)` from the
  CPathNode base that follows CActBase; a pointer already tested gives the bare subtraction (0xE5030).
- A class that declares no destructor gets an implicit one. `~CDrawBase` (0x121D0) is nothing but `jmp ~CActBase`, and
  derived destructors call `~CActBase` directly. An empty destructor written by hand would store a vtable first.
- Empty virtual members are written inline. The linker folds all of them into one shared no-op at 0x11C90, which can
  also turn up as an entry of a member function table.
- An action's event, freeze and pause slots that only call its own default (`Exec0Event` calling `Exec0Default`,
  `DrawListFreezeCam` and `DrawListUncoveredPause` calling `DrawListDefault`) belong to each class; CActBase's are
  empty. About 120 are written in the class and about 160 as `inline` members at the end of the `.cpp`, which is where
  their object emits them. The linker folds them all (0xB3DE0, 0xAECC0, 0xAEE80).
- A member that ignores `this` is still a member. When a caller loads ecx before a call that otherwise looks like
  `__stdcall`, the callee is a `__thiscall` member, as with `CFlock::StopSoundHandle` and
  `CFlock::IsSoundHandlePlaying`. In 0xC62B0, 0xC6460 and 0xC5B50 only the caller gives it away, through a temporary
  that stays out of ecx before the call.
- A destructor that calls its own class's slots through the vtable it has just stored is calling an inline member,
  defined at that point, which makes those calls (`~CInputManager` and slot 16, 0x160C30). Calls written in the
  destructor itself are bound directly.

### MUSASHI's graphics objects

MGameGL, CDrawBuffer and CDrawFactory are shaped like COM objects without being COM. They have `virtual __stdcall`
methods in slot order, starting with `QueryInterface`, `AddRef` and `Release`, a plain `ULONG refCnt`, an empty inline
destructor, an inline constructor that only clears members, and the real set-up in a separate `Init`:

```cpp
ULONG __stdcall CQuadBatch::AddRef() {                    // 0x157CA0
	return ++this->refCnt;
}

ULONG __stdcall CQuadBatch::Release() {                   // 0x157DB0
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		ReleaseBuffer(this);
		delete this;
		count = 0;
	}
	return count;
}
```

The empty inline destructor is what gives both the constructor and `Release` a vtable store: `delete this` puts the
store ahead of the call to `operator delete`. A slot that points at another class's identical body, or at a body in
another object, is an inline virtual of this class with the same code (an `AddRef`, an `E_NOTIMPL` stub). A class in
the middle of a hierarchy that never stores its own vtable is declared `__declspec(novtable)`. A class with a real
vtable can be defined privately in its own unit while other units use a header's view of it (DirectInputWrapper).

### MUSASHI's sound, input and stream library

This part of MUSASHI is real COM. Its interfaces are `__declspec(novtable)` structs of pure `virtual __stdcall` slots.
`AddRef` and `Release` live in a novtable base and count with `_InterlockedIncrement`, `QueryInterface` is in the class,
and an `outer` object handles aggregation (CSoundSystem, CMemoryStream at 0x1753D0). The IID test is an inline helper
written exactly like this:

```cpp
return a == b ? true : !memcmp(a, b, sizeof(IID));
```

Writing it as `if (a == b) return true;` or with `||` gives another register, or folds the test into the jump.

Each class factory is two objects: the factory itself, and the object that makes the instances and holds the entry
points. Each server's class object defines its object count with its lock count right behind it, the `g_cObj` and
`g_cLock` pair that COM servers of the time declared. `LockServer` counts in a lock word of the factory object just
ahead of it, so the lock count is never referenced.

### Global objects

A global with an inline constructor is folded into `.data` at compile time, and a global whose class has only a
destructor gets an initializer that registers it with `atexit`
([Data inside an object](layout.md#data-inside-an-object)). The region managers share one inline constructor and the
same 0x14 bytes. A global whose class has an inline virtual destructor defined in the unit is the case to watch: the
compiler emits the scalar deleting destructor with that body expanded in it, and if the constructor isn't inline it
also emits a dynamic initializer for the vtable pointer, where the original has static data.

## Control flow

### MUSASHI: one result, one return

MUSASHI's library code keeps one `HRESULT hr` that every path assigns, and a single `return hr;` at the end. Every test
is nested with success as the then-branch and the failure in the `else`, and the work after an allocation sits behind a
test of the result:

```cpp
HRESULT __stdcall CBufferedFile::Open(const char * path) {        // 0x1766D0
	HRESULT hr;
	if (this->file != INVALID_HANDLE_VALUE) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (path != NULL) {
		this->file = CreateFile(path, 0x80000000, 1, NULL, 3, 0x80, NULL);
		if (this->file != INVALID_HANDLE_VALUE) {
			DWORD high;
			DWORD low = GetFileSize(this->file, &high);
			if (low != (DWORD)-1) {
				this->size.low = low;
				this->size.high = high;
				this->buffer = (BYTE *)HeapAlloc(GetProcessHeap(), 0, this->blockSize);
				if (this->buffer != NULL) {
					hr = S_OK;
				} else {
					hr = E_OUTOFMEMORY;
				}
				if (hr >= 0) {
					strncpy(this->path, path, sizeof(this->path));
				}
			} else {
				hr = HRESULT_FROM_WIN32(GetLastError());
			}
			if (hr < 0) {
				CloseHandle(this->file);
				this->file = INVALID_HANDLE_VALUE;
			}
		} else {
			hr = HRESULT_FROM_WIN32(GetLastError());
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}
```

An early `return`, a `goto done` or a `return` inside a loop would each move the pushes of the callee-saved registers
([Callee-saved push placement](compiler.md#callee-saved-push-placement)). Where the original leaves `hr` unset on a
path that can't happen, it stays unset here too.

The same shape decides more than the pushes. The single exit and an `if (r < 0) break;` in a loop fix how copies are
scheduled ahead of calls (0x178420, 0x178520). Identical `return hr;` tails are threaded to the last copy, while a single
exit sends the jump to the first (0x16FAD0). An explicit `else` on the last path keeps a shared return where it stands
(0x14DB70).

### The game: early returns

The game's code returns early: `if (x == NULL) return;`, `if (count >= 0x100) return 0;`, each guard an `if` of its
own. A BOOL function often opens with `if (active != 1) return FALSE;` (0x732D0). A loop is left with `break`, and the
function returns after it.

- A search is a counted `for` that returns on a hit, `for (i = 0; i < count; i++) if (a[i] == v) return i; return 0;`.
  Expanded inline it leaves its hit path out of line behind the fallback store, the shape of a `goto found` past
  `x = 0`: PlaceSelectedPlayer and IsSelectedAnimationDone expand FindSelectedSlot (0x4FC40). A test after a search
  loop reads the member bound again, as in `if (painted < tag->GMarkCnt)` (0x111900).
- A label inside an `if` body that several tests `goto` is a flag: each test sets `hit = TRUE` and the block is
  `if (hit) {...; break;}` (CTalkRegistry::calledDuringExec, 0x6C6E0); the compiler threads the flag back into
  the jumps.
- Two outcomes are often told apart by a flag and a second test rather than a `goto`. The flag is set where the query
  hits, then tested: `if (!found) {...} else {...}` (0x861A0), or `BOOL keep = TRUE; switch (...) {...} if (!keep) ...`
  (0xA71A0). 0x1626C0 sets flags `half` and `hat` in a chain and tests them behind it; 0xE6F70 and 0xF1480 do the same.
  Searches tried one after another set the flag on a hit and guard the next with `if (!found)`, and one block behind
  them acts on it; the compiler threads the flag into jumps that look like `goto found` into that block (0x8A1D0). A
  flag of call results is `BOOL rail = FALSE; if (A()) rail = TRUE; else if (B()) rail = TRUE;`: assigned from a call
  (`rail = B()`, `rail = A() || B()`) it is compared with the zero register (`cmp eax, ebx`) where the original tests
  eax, and the blocks move (0x8B3E0).
- A shared tail is written out in each case or state instead of being reached with `goto` (CClearScreen 0x72C00,
  0x73C20, 0xAB740, 0x100BB0). The compiler merges the copies itself.
- The same call or store is often written in each branch where one after the join would do. The compiler merges them
  back, but with other registers. How to tell is in
  [Duplicated statements](compiler.md#duplicated-statements-repeated-tests-and-the-merge-after-allocation).
- The way a test is written decides where its blocks go, because if/else arms and switch cases are laid out in source
  order:
  - `if (x) goto skip;` gives a plain `je skip`.
  - `if (a < b) { ... } else goto done;`, rather than `if (a >= b) goto done;`, keeps the `done` block ahead of the
    final return (0x36280).
  - `if (a) X; else if (f()) Y; else X;` lets the compiler cross-jump the two copies of X, and
    `if (a || !f()) X; else Y;` doesn't.
  - `if (c) {} else {...}` stops identical early-return calls from being cross-jumped where `if (!c) {...}` lets them
    (0x82FB0).
  - In a switch case, `if (x == 0) { ... } else { return TRUE; }` puts `return TRUE` out of line behind the shared
    `return FALSE`, and `if (x) return TRUE;` first keeps it inline (readPeople, 0x31160).
  - A case that ends in `break` keeps a tail shared with other cases, where a `return` would not (0x129180). A case
    whose test jumps to its own copy of the tail while other exits jump into it ends with an explicit
    `tail(); return;` (GraffitiTagEdit).
  - A `goto` into a shared label inside an `if` gives several throws one shared call tail (0x9C690).

### Switches

- A small set of values is handled with a `switch`, with the cases written in the order of the original's blocks
  (0x707C0 orders them by return value). The forms that one-case, nested and unsigned switches take in the bytes are in
  [Switch forms](compiler.md#switch-forms).
- A switch that an earlier guard makes exhaustive has no `default`, and a local assigned in every case is read unset
  on the path that can't happen (CheckFlagCondition, WriteStateFlag, ClearStateFlags). The original compiler would have
  warned about it with C4701 too. Under `/GX` that dead path loads the unset local from its stack home and has a second
  range check. `default: __assume(0)` would remove both, and assigning the local anywhere changes them.
- A range test after a switch on the same value is written as another `case`, not a second test (0x10B740, 0x10C2B0).
- The order cases are written in shows. With `case 8` written first, the dispatch is `sub eax, 7; je; dec eax; jne`,
  where an if/else gives `cmp; jne`. `cmp eax, 1; jbe X; cmp eax, 2; jne` with case 2's block laid out first is
  `switch (k) { case 0: case 1: ...; case 2: ...; }` (near 0x9D5E0).
- Skip counts are an if/else chain of summed calls, `f(2) + f(1) + f(0)` (0x15DCE0).

### Conditions

- A compound test is often kept in a BOOL local first: `BOOL shown = a == 1 || a == 2; if (shown) ...` (0xE8280,
  0xE8500, 0xE08A0, 0xDBBA0, 0xDBD80). The same goes for float `||` and `&&` (0x132BC0, 0x1BE50). It keeps the
  then-branch first: `if (a == 1 || a == 2) X; else if (a == 3) Y;` always lays Y out first, and the BOOL local is what
  puts X first.
- Two tests that return the same value are two `if`s rather than one `||` when the code behind them differs. In
  AIFF_GetInfo (0x144210) only the two `if`s read the top byte of the swapped size from the word's stack image.
- A flag chosen from `!(f & A) && !(f & B)` keeps its branches and merges them into one `test`. A single-mask `if`, a
  ternary or a switch on the same constants becomes a branch-free `and`, `neg`, `sbb` select, and so does
  `f(x, c > 1 ? K1 : K2)`, while a call in both arms of an if/else doesn't. `-(a < c) & M` gives `sbb; neg; neg; and`
  where `a < c ? M : 0` gives `sbb; and`.
- A yes-or-no result is usually a local set by an `if`:

  ```cpp
  BOOL r = FALSE;
  if (a == b) r = TRUE;
  return r;
  ```

  Writing `return a == b;` gives a `sete` instead. A value copied into eax behind its setcc instruction comes from an
  if/else, not from `?:`, and a flag loaded with `movzx` after the operation is an if/else of two constants (0x87430,
  0xCFB40).
- Clamping to a minimum or maximum is a ternary with its arms in the original's order (CMemoryStream::ReadToMemory,
  0x1754C0). `x = f() ? 3 : 4` gives `neg; sbb; add 4`. A select that looks like arithmetic in the code,
  `0xE + (x == 0xE) * 4`, was a ternary in the source (0xD1720).
- MUSASHI's file code asks about a Win32 failure first:
  `if (SetFilePointer(...) == (DWORD)-1) hr = ...; else if (ReadFile(...)) ...; else {...}` (0x176850). What that order
  does to the zero register is in [Zero and constant registers](compiler.md#zero-and-constant-registers).

## Loops

- Loops are plain. Anything that looks unrolled by hand was unrolled by the compiler
  ([Loops](compiler.md#loops-unrolling-and-rotation)). Constant stores to neighbouring fields in an odd order, or each
  with a fresh zero, are a small loop: `for (i = 0; i < 5; i++) (&f)[i] = 0;` in VersusModeSelect.
- The shape of an array or loop nest is the original's. A flat loop over 95 floats is `19 * 5`, and the item weights of
  0x4D460 are two nested loops over four rows of eight rather than one loop of 32.
- Arrays are indexed by the counter: `this->floors[i]`, `this->corners[i + 4]`, `feet[i]` (0xEF0E0), a list member
  indexed in the body as `&((T *)this->m)[i]` (0x9E910), `this->a[i * 3 + j]`. Walking pointers occur too, stepped in
  the `for` clause in the original's order (`meshes++, i++`, or `i++, stage++` in 0xCC390). `&entries[n]` with `n++`
  compiles differently from `entries++`
  ([Induction variables](compiler.md#induction-variables-and-strength-reduction)).
- A parameter that walks a buffer is advanced itself, `file = (BYTE *)file + 0x10` (0x36900, 0x36AF0, 0x36B50), and a
  section header is stepped over with `S * section = (S *)item++;` (0x38F10, FileTypeReaders).
- Zeroing is sometimes a counted loop, `for (i = 0; i < N; i++) p[i] = 0` (0x36760, 0x36050, 0x4B6A0), and sometimes
  `memset` of a range of members (the `lea` of the start comes first, 0x128DA0) or of a whole struct,
  `memset(p, 0, sizeof(*p))`. A pair zeroed in reverse order (`[edi+4]` before `[edi]`) is `a[0] = a[1] = 0`.
- The compiler's unrolling has a recognizable look: Reset's soul loops of 20 and 40 entries are unrolled by ten and
  step a byte offset by 0x28 with absolute table addressing. A soul id written `i * 32 + bit`, with `i` counting words,
  keeps `[(i + j) * 4 + table]` addressing, while a running id (`i += 32`) becomes a pointer (GetHeldSoulsInStage).
- A loop that assigns a variable over and over (`out = out << 1 | bit`) keeps the result at 32 bits and evaluates it
  where it's written. The same value as one expression, `(g << 27) | ... | g`, compiles to the same instructions but is
  substituted into its use and narrowed to byte operations, so only the loop gives the original's registers
  (SetTagCovered).
- A parameter that a loop advances is loaded after the test for zero trips. Where the original loads it first, the loop
  walks a local copy taken at the top, `BYTE * line = src;`, which also frees the parameter's slot for a later counter
  (0x14EAC0). Walking the parameter itself lets it take a register (0x157E80).
- A loop pointer kept in a stack slot and reloaded around each call is an out variable whose address is taken
  (`data += stride` after `lock(&data)`, 0x15B0B0). A loop-invariant mask computed after the zero-trip test and
  reloaded at the loop head was written inside the body (0x15D450).
- A list loop that reads the member again for its bottom test, and starts its walking register after the guard, is a
  `for` that indexes the member in the body (0x9E910). A walking pointer in a `do`/`while` hoists the invariant and can
  cost a later zero register.
- A second loop limit goes in the `for` condition (`i < n && found < 2`). As an early `return` in the body, the push of
  ebx moves from the loop path to the prologue (0x1ED60).
- A test after a search loop that reads the member bound again (`if (painted < tag->GMarkCnt)`) stops the compiler from
  threading the loop's exit past the test. With a local bound it knows `painted >= total` there and the test goes.
- A short loop whose index feeds byte-offset arithmetic has a `UINT` index, for the `jb` test with an `xor` zero.
  `this->a[i * 3 + j]` gives the original's registers where a walking pointer doesn't.
- The effect helpers 0x36900, 0x36AF0 and 0x36B50 write `file = (BYTE *)file + 0x10` with the right typed cast and
  advance the entry to its data before walking the record list. Saving the entry header before advancing it gives the
  reload of the next entry. The record copier 0x36880 advances separately over the count, the header and the payload,
  where one pointer with a constant stride would bring in a precomputed end.
- Indexing through a member that was just stored (`a[m->idx]` after `m->idx = k`) keeps the store ahead of the load.

## Bits and flags

- Flags are enums of shifted bits (`eACTFLAG_DELETE = 1 << 31`) tested with masks. The code each kind of sign test
  gives is in [Integer widths, constants and bit tests](compiler.md#integer-widths-constants-and-bit-tests).
- A mask of two bits is often tested a bit at a time, `(flags & 1) || (flags & 2)`. A flag is set with one `if` per
  case, `case 0: if (flags & M0) grey = TRUE; break;` (0x115030). A mask can be built in place:
  `(state & (7 << (k * 3))) == (7 << (k * 3))` (0x111900).
- A byte read into a `UINT` keeps its mask after the shift: `>> 4 & 0xF`.
- A flag word is sometimes updated in two steps, `|= x | 0x900;` and later `|= 0x100;`.
- `x > 0` on an unsigned value where the original has `jbe`, and `x != 0` where it has `je`. `count <= 2` where the
  constant 2 is shared with a later `state = 2`.
- Packed fields are built in loops: `for (i = 0; i < 10; i++) v = (v << 3) | g` (SetTagCovered), `out = out << 1 | bit`.

## Types, casts and pointers

- Win32 types are used throughout: `BOOL` (an int holding 0 or 1) for truth, `UINT` for counters, `DWORD` for raw
  words, `WORD` for parameters pushed as 16 bits, and `unsigned short` for locals where the code does 16-bit arithmetic
  (`imul r, r, 0xFFF6`, 0x2D480). 64-bit file values are `unsigned __int64` or `ULARGE_INTEGER`; an unused word in a
  frame can be the high half of a 64-bit output (0x16C6A0). A bound copied whole goes through a union's `QuadPart`
  (0x177E40).
- File data is walked by the offsets the file holds: `T * item = (T *)(base + off); S * section = (S *)item++;`
  (FileTypeReaders). Neighbouring fields are indexed as an array, `(&item.a)[j]` (0xB6ED0, PlayerFileLoaders), and a
  float array is copied as a struct, `*(D3DVECTOR *)arr = *p` (0x55DD0).
- The quads of the counters and the mission clock copy their floats as plain assignments. A `D3DVECTOR` is copied
  field by field where the original has pairs of `mov`, and by struct assignment where it copies through a pointer.
- `vCopy(out, v)` (MMath.hpp) is a macro that copies a vector as three words, `((DWORD *)(out))[0] =
  ((DWORD *)(v))[0]` and so on, x, y, z. Its sign is three integer `mov` pairs, each word loaded from its own address,
  ahead of x87 code that reads the copy back from memory: `vCopy(&this->sweepTo, &this->position);
  this->sweepTo.y += this->sweepTo.w;` (0xC8500), and the same in 0x15520, 0xCFCE0 and 0x8A1D0. Field by field, the
  compiler carries the float into the arithmetic (`fadd [source]`); a struct assignment copies through a `lea`; and
  an inline function holding the same three statements schedules the code around it differently (0xC8500), so it is a
  macro. Its siblings copy four words, `v4Copy` (a colour or a matrix row: Progress's draw modes, 0x48690), and
  sixteen, `mCopy` (a matrix: DeviceLights). Wherever the original copies floats as integer words with the address
  re-read before each store (the stores may alias the pointer they go through: 0x28A80 writes through a locked vertex
  pointer), one of the three gives it; a vertex buffer of runtime stride takes them on byte pointers (0x15D2E0).
  `vZero(v)` clears a vector the same way, three integer stores of a register that holds zero, where `0.0f` stores
  immediates and `memset` takes a zero register of its own (WriteSmoothNormals' sums, 0x15EB70).
- COM methods are `__stdcall`. MUSASHI's matrix stack is `__fastcall` (PopMatrix, PushMatrix 0x11EAF0). VC7 flushes
  deferred argument pops before a `__fastcall` call and not before a `__cdecl` one, which is how the convention shows.
- A caller that tests `al` after a helper returning BOOL converts the result to BYTE at the call (IsSameIID, 0x176170).
  The helper's two return paths prove it returns 0 or 1, and making it `bool` would change its own bytes.
- A frame word nobody seems to use can be the high half of an output. The stream's slot 7 writes a 64-bit length
  through 0x1773E0 to 0x178E00, and an `unsigned __int64` local with explicit DWORD conversions for the low-word
  compares gives all 658 instructions of 0x16C6A0. Check the callee before reaching for padding.
- A frame exactly 0x10 larger with equal code can be a larger `char` buffer (0x21830's is 0x100 bytes). Two structs
  sharing one stack block are a union (0x1734B0).
- Colour channels kept in an `int c[4]` (a, r, g, b) keep stack slots for the elements held in registers, which gives
  the original's larger frame (`sub esp, 0x14`). The tint is read into a `DWORD material` local, which the compiler puts
  in the dead argument slot, and the array is indexed with the parameter itself; a copy `int i = index` folds the array
  offset into the index register (0x11BE20, 0x11BF50, 0x11C630, 0x11CDE0, 0x11D5A0).
- A cast in place, `*(UINT *)&((P *)this->params)->x`, moves the thiscall's `mov ecx, [global]` in among the pushes as
  the original has it, where a local pointer doesn't (0xD6A00). A global read twice, into a local and in an argument,
  shares one load, and one local gives `mov edi, [g]` directly (0x125100).
- A value pushed after a member load (`mov edx, [..]; mov ecx, [g]; push edx`) comes from a named local declared before
  the call: `eACTID id = this->windows[kind]; ... GetAction(id)` (CMessageWindowManager).
- An out pointer is copied into a typed local before a call to keep it in a callee-saved register. Out values in dead
  parameter slots, with no frame, are block-scope locals, one block per call; if no new local lands in the dead slot,
  the parameter itself is the out variable (0x1591C0, 0x15AD10). A vtable read before the pushes, with the out
  parameter's NULL stored after them, is `const Vtbl * vtbl = obj->vtbl; T * out = NULL; vtbl->f(obj, &out, ...)`
  (0x15D1C0).
- `((T *)base)[i].field` written at each use makes the compiler form the element's address once (`lea r, [a+b]`) for
  several reads, where a pointer or value local folds it into the first load and adds afterwards (0x51780).
- Indexing `this->arr[i].field` makes a biased induction pointer (`lea ebp, [ecx+0x4c]`), and the bias is the second
  field referenced, so the order of the stores picks it. `graph->nodes + n` and `&graph->nodes[n]` put base and index
  the other way round. `this->arr[i]` lets the compiler hoist its `fld` above a struct copy, where
  `float * p = &this->arr[i]` keeps the load behind it.
- A pointer to a sub-field taken before a call (`T * s = &data->sub; call(); ... s ...`) gives an early `lea` held
  across the call.
- A null test after a dereference survives only when it tests the member (`this->owner != NULL`). Through a local
  pointer the compiler drops it.
- The game reaches Direct3D through the inline methods of `d3d8.h` (`Direct3D::CheckDeviceFormat`,
  `CheckDepthStencilMatch`, the deferred render state setter: 0x1549A0, 0x14F720, 0x1564B0) and DirectSound through the
  XDK's inline C++ methods (`buffer->Play(...)`, 0x16F4B0, 0x16CFF0). Calling the flat functions directly lays the code
  out differently: the method's `this` is a copy of the member, which the compiler keeps in the register of a dead
  pointer, where a flat call loads the member into a register of its own (`this->directSoundBuffer->Stop();
  return this->directSoundBuffer->SetCurrentPosition(0);`, 0x170C50, and CreateSoundBuffer in 0x170D60). A local
  copy of the interface ahead of a flat call is the sign of a method call.

## Floats

- Literals have enough digits to round to the original's bits: 182.04444885f (0x43360B60, which is 65536 / 360),
  1.388888836f, 2.7777777f. Angles are integers with 0x10000 to the full turn: `int angle = ASin(c) & 0xFFFF;`.
- Float locals hold intermediate values freely: `float s = rng.get(); v = s * v;`, `float length = vNorm(n);`. Each one
  fixes an evaluation order ([x87 operand order](compiler.md#x87-operand-order-and-evaluation)).
- Parentheses in float expressions are respected, and they often come from a macro: `((after * point[0].y) + ...)`,
  `c.t = (time - (float)rint(x));`. A `(float)` cast on a float product emits no code but stops `(x * c1) * c2` from
  folding into one constant, as in
  `#define grindSetting(s) ((float)(...getGraphicsSetting(s) * 10000.0f) * 4.6296295e-06f)` (PlayerEffects).
- A divisor is written out at each use (`/ (second - first)`), and sums go in their natural order. A `double` holds a
  value that is stored twice (0x131720), `float offset[2][2]` holds the differences of a cross product, assigned p[1]
  before p[0] and x before z (0xAD3A0), and `D3DVECTOR x[2]` is a from-and-to pair for a collision call.
- Float compares are written in the order the original loads them, since `a > b` loads `a` first. `if (f >= 0.0f) A
  else B` gives `test ah, 1; jne`, and `if (f < 0.0f) B else A` gives `test ah, 5; jp` with the blocks swapped.
  `if (!(f > c))` gives `test ah, 0x41; je` to the skipped block, where `if (f <= c)` gives `test ah, 0x41; jp`
  (CActBase::GetFadeInView).
- `a = a + (Sin(x) + 0.5f)` gives `fadd 0.5; fadd [a]`. Two constant multiplies in a row fold into one unless a float
  local sits between them, and a float local pinning the first product also keeps a product from being shared across
  an expression. A conversion written twice in an expression converts straight from memory, where a local would spill
  first.
- A float local that only copies a field (`float saved = p->f; ... p->f = saved;`) goes through a stack slot, shared
  with other block-scope locals, while a DWORD local takes a callee-saved register (0x111320). A float constant that
  goes through a slot (`mov [esp+X], const; mov eax, [esp+X]`) is a float local whose bits are copied through a
  `DWORD *` or `memcpy`, and one slot used for two values is one variable assigned twice.
- `D3DVECTOR p = entity->position;`, a local copy of a field, stops the compiler folding the field's offset into later
  loads, which a local pointer alone doesn't (0x231E0).
- Three fields loaded before any is stored are three assignments, not a struct copy. When the loads come in a fixed odd
  order and feed x87 arithmetic, they're float locals declared in load order (CPlayer, 0x9A170).
- A float local for a text y puts its `fadd` after the constant pushes of the draw call (0x115030), and a float local
  for a value passed into a macro can fix a single scheduling swap (0x82CA0).

## Macros and inline helpers

- Where the original computes an address again or reads a member again at every use, the source was a macro, not an
  inline function. PlayerEffects (0x94AB0) has two brace-block macros, called `keepEffect(effects, handle, active,
  wanted, type, ...)` and `speedEffectStrength(strength, player)` here, and
  `#define RELEASE(i) if (this->handles[i] >= 0) { effects->StopEmission(this->handles[i]); }`. A COM object reached
  through a global plus an offset is a macro read at each use (0xA2960).
- A helper is plain `inline`. 98 of the 138 helpers match that way. `__forceinline` is used only where the compiler
  would otherwise leave a helper out of line, and every forced one carries a stand-in mark, because no habit of the game
  explains it. The compiler expands a helper at the first calls in a function and calls it once that function's
  allowance is used up. So where the original has the body at a later call too, the body was written out there:
  BlendVector's fourth blend in MoveAlongBlendedTrack, the player lookups of CMission::runListenerCmds, and freeParticle
  in CParticleSystem::Exec0Default. The helper still needs one call that it expands, or its own copy is gone, and the
  linker's sort of identical functions counts that copy. For the same reason a forced helper isn't a macro: SetTexture
  in BatchDrawRecord::DrawBatch and SetDeletePart in the mission window give the function's bytes as macros, and the
  image loses the place of every later function, because their out-of-line copies are gone. An inline helper's arguments pass through stack slots (0x44F00, CLensFlare::ComputeFlareColours), and a
  struct temporary aligned to 4 in the frame is a helper's by-value parameter.
- Code that repeats a function of the same object is that function, defined `inline` in the `.cpp` and called. The
  compiler expands some calls and keeps the body for the others: deleteActionChild in the five recursiveExec1
  functions, and CPlayer's nine small members at 0x7E830.
- Several helpers of MUSASHI that are expanded once and also exist out of line, or are forced inline, have natural
  forms that give their functions' bytes in the unit: CheckMeshLayout as one `static inline` function, whose first
  call ConvertMeshVertices expands and whose second it calls (0x15DC20); the second vertex loop of
  CShadowList::MakeEntry with CopyVertex's copy written out by hand (0x158030); FileStream's read with one result and
  one return (0x1782A0); and DirectSound's own inline methods for the 3D setters of CSoundBuffer and CStreamSound.
  They change the unreferenced COMDATs the objects hand the linker: CheckMeshLayout alone, and the other three
  together, move the keepers of [the fold](layout.md#the-fold), so the stand-ins stay until that is made up some
  other way.
- A block that matches one arm of a same-object function taking a flag is that function called with a constant:
  `CHoverMember_MAYBE::SetSoundsPlaying(FALSE)` in a destructor, `CEffectSequence::SetEffectKind(x, TRUE)` (0xF2090).
- An inlined compare loop whose completion leaves the outer loop is a helper returning BOOL, forced inline (0x18920).
- Where a function that also exists out of line is expanded in the same object, the expanded copy is a helper with the
  same parameters. Written so, its parameter copies give the original's `mov reg, eax; push reg` and memory compares
  without a shared reload (0x108080, 0x108870).
- A call written in each arm with its own constant gives `push N; jmp common`. Assigning the constant to a variable per
  case and calling once gives something else.
- MGameGL writes Direct3D's texture state directly through a helper modelled on the XDK's setter, which updates
  `D3D__DirtyFlags` before the store (`setTextureState`, 0x14FEF0). With the store first, or one `|=` written per block, the compiler merges the updates. A
  `DWORD * dirty = &D3D__DirtyFlags` pointer keeps the masks apart.
- A local of one type reused across several groups of `if`s is one block-scope variable per group, and a helper's
  struct written once as a local at the top fixes the order its members are copied in (0xD87E0).
- `strlen` is the compiler's intrinsic (the `i` of `/Ogityb1`), called plainly from `<string.h>`. A hand-written loop gives the same loop but folds the start into `lea edx, [esp+N]` and sinks the subtraction past a
  following test (0xFA7E0, 0xFB5C0, 0xFB680). A byte-copy loop of the form `lea edx, [dst]; mov eax, src; sub edx, src;
  mov cl, [eax]; mov [edx+eax], cl; inc eax; test cl, cl` is the `strcpy` intrinsic. `memset` and `memcmp` occur as
  intrinsics too.
- A call to a function of the same object that was compiled earlier uses what the compiler learned about that
  function's registers. Where the original saves a register around such a call anyway, the callee was compiled after
  the caller, or lives in another object ([Callee register knowledge](compiler.md#callee-register-knowledge)).
- `__asm nop` occurs in game code. 0x7AF90 has a `test`/`je` over a single `nop`, and the asm block keeps `this` in a
  stack slot that is reloaded at every use.

## Statics, globals and tables

- Data used only by its own object is a file-scope `static`, so the compiler knows member stores can't alias it. A
  store sunk below later loads, or a global float kept on the FPU across an unrelated load, marks such a static, and
  tells you which object owns the data (0x12E240, 0x12F600, 0x2DA70, and 0x154C30's timers). Summing table entries in
  a loop keeps the compiler from moving the sum below a test (0x12DF40).
- Float literals are written plainly. The first object to use one defines it as its own `__real@` COMDAT, and
  functions that share an object's constant pool are compiled in one unit with all their users (CBouncingWalker).
- Globals are used directly or through a local pointer to a part: `sdData * lpSaved = &g_scratchPad.saveData`
  (SaveDataResetTestRun, SaveDataRestoreTestRun). The scratch pad and six tables are `__declspec(align(32))`, which gives
  every function that names them a frame pointer ([Frames with EBP](compiler.md#frames-with-ebp)).
- Function statics occur, such as the screen quad of 0x50690 and the Professor K table of 0x51780. Tables of 16-byte
  elements are arrays of `D3DVECTOR4`-sized records, read with a register for x and base-plus-offset for y and z.
- Drive paths are built as `char root[] = "X:\\"; root[0] = drive;`, which is an immediate store under `/GF`. Path
  buffers are `char path[304]` and scratch buffers `char buf[0x100]` (0x21830).

## Memory

- The game uses `new` and `delete` throughout. MUSASHI allocates buffers with `HeapAlloc(GetProcessHeap(), 0, n)` and
  aligned blocks with `AllocAligned16`.
- `delete p;` is written both bare (MGameGL 0x152270, where an `if (p)` guard would keep two identical branches apart)
  and guarded (`if (this->box.parts != NULL) delete this->box.parts;` in ~CTrackCar).
- A constructor clears ranges of members with `memset` (`CPlayerBase::CPlayerBase`), writes constant sizes and flags
  before copying fields, and stores runs into one struct in the header's member order (0x161B0, 0x15480).

## The STL

MUSASHI uses the compiler's real Dinkumware `<vector>` and `<list>`, version 3.10; the 3.09 headers break matching
functions. The game holds MUSASHI's objects through novtable interfaces.

- Element types are distinct where the code has distinct `_Incsize` instances, even when their layouts are equal
  (SilentRange and FillRange, the stream lists), and shared where the code folds (`vector<CSoundBuffer *>`).
- Loops are `for (it = l.begin(); it != l.end(); ++it)`, always with `++it`, and with `end()` read again on every pass.
  A null iterator is `iterator it;`. `resize(n, v)` is called with an explicit value. `clear()` is `_Tidy()` in this
  library. Each of these forms also affects function order
  ([The back end's walk](layout.md#the-back-ends-walk)).
- A bounds test is `first != NULL && i < vec.size()`. `(last - first) >> 2 == 0` folds to `test ecx, -4`, which a size
  helper with a NULL test doesn't (0x16F4B0).
- Template bodies are claimed with `// Symbol:` lines. Instances leave evidence: identical code folds inside one object
  but not across two, a `FuncInfo` with no handler is the table of a folded instance, and `.xdata$x` runs in object and
  function order. `_Insert_n` is instantiated where `push_back` is called, so a split between the two is a wrong object
  boundary.
- A controller's devices are a `vector<CInputDevice *>` and the input manager's `controllers` a
  `vector<CController *>`, and the methods that add to them take that element type (`AddDevice(CInputDevice *)`,
  `AddObject(CController *)`): `push_back` of the parameter itself pushes the address of its stack slot, where a
  converted pointer goes through a temporary. A converted pointer that is pushed is a local declared after `hr`, which
  then shares the slot of the `new` temporary (AddDeviceObject, 0x163820). A manager's
  sounds and a sound object's media share `vector<CSoundBuffer *>`, or their code wouldn't fold. The two range lists
  are `SilentRange` and `FillRange`, and the sound object's streams and a chunk's children have element types of their
  own.
- `copy` and `copy_backward` call the inline `_Copy_opt` and `_Copy_backward_opt(..., category)`. Through that inline
  layer the callee-saved registers are pushed first; written as one loop they'd be pushed after the empty-range test
  (0x16CF30, 0x17AB10).
- `_Insert_n` has two `try` blocks, and the helpers inside the first need C++ linkage. `_Ucopy` (0x16A570) is an inline
  member expanded at the first two calls, inside the `try`, and called out of line as `__thiscall` at the later ones.
  Iterator copies built inside an expanded inline body have no `mov [slot], esp` spill, and copies built in the caller
  do. The spill branch ends with `fill(pos, PtrIt(last) - count, value)`. The temporary that `copy_backward` returns
  sits in the dead `count` slot, `[ebp+0xC]`, because a caller that sees the body puts the discarded return there
  (0x161010, 0x163430).
- An expanded `std::list::erase` loads the next node ahead of the previous one everywhere in the image except the
  stream-update loop at 0x16CFF0, which writes its erase in two arms.
- `std::logic_error` has its inline `virtual ~logic_error() {}`, so `~length_error` folds with it (0x160860, 0x160E80).
  With an out-of-line `~logic_error`, every `throw std::length_error` fails at the destructor reference in its throw
  information. `_Xran` and `_Xlen` declare the string, `logic_error` and `length_error` instances that earlier MUSASHI
  objects already define, and name the real string destructor and `_EH_prolog` for their unwind calls.

## Error handling

`/GX` is on everywhere, but the game's code has almost no `try`. Its exceptions come from the STL (`_Xlen`, `_Xran`,
and the `catch (...) { throw; }` in `_Insert_n`). MUSASHI returns HRESULTs: `CO_E_ALREADYINITIALIZED`,
`CO_E_NOTINITIALIZED`, `E_INVALIDARG`, `E_OUTOFMEMORY`, `E_NOINTERFACE`, `HRESULT_FROM_WIN32(GetLastError())`, and
`0x80004001` for a slot that isn't implemented. Game functions return BOOL, 0 or 1, or -1, and check little. What the
compiler does with `/GX` is in [Exception handling](compiler.md#exception-handling).

## Flawed but real

The original has bugs and oddities, and the bytes prove each of these. They stay in the source as they are.

- An unsigned loop test that is always true: `for (n = 0; n >= 0; n++)` (CRI's wxCrsForceUnlock at 0x1437B0, and
  0x5DC90).
- A test that is never true, which still counts toward the compiler's inlining allowance and leaves a gap in CRI's
  numbering of its messages (cvFsOpen's `#2`).
- Locals read unset on paths that can't happen (`lpFlags`, `hr`). Initializing them changes the code.
- A store one past the end of an array into the next member, through a `for (int k ...)` counter that VC7's scope rule
  leaves at 16 after the fill loop (0xB4FD0, `childActions[16]`).
- A flag set again where it's already set: `ok = TRUE` at its declaration and again at the top of the turns (0xB8A60).
- Data built on first use and never marked as built (`planeMade` stays 0, 0x18260), and a dead `&plane->normal`.
- A failed read that leaves its file open (0x12D120), a normalized copy nobody uses (PlayerEffects), and buffers
  declared twice the size that's used (0x7AF90).
- A `new` the compiler finds dead, which leaves an unwind entry with no action (0x119590).
- A sum computed in the loop condition and again in the body, and a member read twice where it could have been kept.

## The library authors

### CRI

CRI's ADX library (`src/CRI`) is C, built with `/O2 /Gy` or `/O2 /Ob0 /Gy` per file. It uses CRI's own types
(`Sint32`, `Uint16`, `Sint8`) and passes objects as handles (`ADXB_OBJ *b`). The byte-level signs of its forms are in
[Library code](compiler.md#library-code).

- Byte order goes through macros. `CRI_BE16S(p)`, `(Uint16)((((Sint8 *)p)[0] << 8) | (((Sint8 *)p)[1] & 0xff))`, reads
  a big-endian short from signed bytes (`src/CRI/cri_be.h`), and `CRI_BE16` reads unsigned pairs. One 32-bit swap macro
  masks every byte, and a value is read into its destination and swapped there:
  `*sfreq = RD32(p); *sfreq = SWAP32(*sfreq); p += 4;`. The signedness of the destination decides the code.
- Small functions are called and left to the compiler to expand: accessors that report a NULL handle and return -1
  (`mwRnaGetTransSw`, `mwRnaGetPlaySw`), the error report `cvFsError`, `releaseCvFsHn`, `mwlRnaStartCopy`. A function
  the SDK library has but the image lacks was expanded everywhere it was called, so it is written `static` and called.
- A choice between two values is written arm by arm:
  `if (nch == 1) n = ck[0].len; else if (...) n = ck[0].len; else n = ck[1].len;` (mwlRnaStartTrans, 0x13E790). A
  factor is read through the handle at each use (`h->nch`, 0x141A00). Calls with shared arguments are a plain chain,
  `if (a) f1(p, s, n); else if (c) f2(p + 1, s, n); else f2(p, s, n);`. Clamps are ternaries on the member,
  `h->pos = (h->pos >= h->nsect) ? h->nsect : h->pos;` (0x13C600, 0x13F9E0, 0x142210), and a locked region has a single
  unlock at its end.
- Functions that are static in the SDK library are static here.
- `mwlRnaAddFlshPos` (0x13E730) assigns the wrapped position straight to the member,
  `flshPos = (flshPos + n) % bufSize`, which keeps the count update behind the division.
- The stereo ADX decoders (0x144F60, 0x145210) are plain code in one order. Both bytes are read and each one's high step
  goes into a local (`nx = x >> 4; ny = y >> 4;`). The pointer steps, then every sample is made in one temporary,
  clipped, and moved into its channel's history (`a1 = a0; a0 = t;`). The output is written from the history
  (`*dst0++ = (Sint16)a0;`), and the low steps come from the table into the same two locals. The mono mix writes both
  outputs in one statement, `*dst0++ = *dst1++ = (Sint16)m;`.
- `cvFsError` is the shared error report, and cvFsOpen's three `release; report; return` tails join behind the push of
  the message.

### Microsoft

The XDK's code (`src/XDK`) uses its macros as declared (`SET_FREELIST_BIT`, `USB_BUILD_CONTROL_TRANSFER`), `__inline`
functions in headers, `volatile` for hardware registers and push-buffer pointers, and debug blocks
(`if (DBG_CHECK(TRUE))`, XAPI's empty free-build `RIP`) that the retail macros empty out, since dead code still shapes
the code around it. RtlCreateHeap has an `if (Flags & HEAP_CREATE_ALIGN_16)` whose two arms compile to the same code.
The byte-level signs are in [Library code](compiler.md#library-code).

- Direct3D writes its push buffer through `volatile` `PPUSH` overloads with the real `PushCount` and `Push1` forms
  (InitializeKelvin, InitializeHardware, SetShaderConstantMode, the ambient and material path). The outer parentheses
  of the `D3DVAL` macro affect how channels are scheduled. `GpuGet`'s inline boundary shapes MakeRequestedSpace, and
  `IsCompressedD3DFORMAT` as a COMDAT of its own decides what EncodeFormat knows about its callee's registers.
- The inlined `KeGetCurrentPrcb` and `FlushCpuCache` asm helpers keep CDevice::Init's esp frame. The same asm written
  in the caller forces a frame pointer.
- CreateGrObject's switch has no `NV15_IMAGE_BLIT` case, and CreateTile writes its tile registers twice.
- XAPI's empty free-build `RIP` statement keeps the default fall-through blocks of SetFilePointer and SetFilePointerEx.
  The wait and priority wrappers pass their kernel arguments at full width.
- USB device-extension registers are `volatile`. The `/O1giy /Ob0 /Gz` objects define their inline accessors after
  their callers. URBs are set up with `USB_BUILD_CONTROL_TRANSFER` and its siblings, one macro per arm
  (USBHUB_PortStatusChange1). `OHCD_PoolTDFromPhysicalAddress` is expanded although OHCD is `/Ob0`. xid.cpp is `/Ob1`:
  `XID_AllocateHandle` is expanded, and its `retVal` is the second name that keeps `openDevice` in a stack slot and
  ebx saved late (XID_fOpenDevice).
- The XDK packs every XInput structure to one byte, so a structure declared by hand has to be packed the same way.
- Microsoft's C holds a value by computing it first, storing something else, then storing it:
  `n = size - initial; Flags = 1; TransferLength = n;` (0x1BEF77). A count local stepped with `while (n--)` and a size
  added as `n * sizeof(*p)` share one constant register (`mov edi, 0x80; add esi, edi ... dec edi`). A store through a
  recomputed address, `((PHEAP_ENTRY)SplitBlock + FreeSize)->PreviousSize`, is written that way even where a pointer
  local for the same address is live (RtlReAllocateHeap).
