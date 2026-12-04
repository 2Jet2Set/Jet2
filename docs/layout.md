# Where bytes land

Once every function and table has its bytes, their addresses come from the order the compiler emits an object's
functions and data in, which copy of identical functions the linker keeps, and how `.data`, `.bss` and commons are laid
out. Everything here is measured with the original compiler and linker or read out of them.

## Reading an object's order

The address order of an object's functions is what the compiler made of the source. A function that refers to something
defined behind it waits, and waiting functions come out at the end of the unit in source order, in passes. An object
reads as a first run of functions that use nothing behind them, then one block per pass; a file written from the top
down (constructor, destructor, Exec, what Exec calls, small members last) comes out bottom first in three or four blocks
(0x6FA70; 0x432E0-0x4493D: fifteen functions in place, fifteen more through four passes). Signs:

- `??_G` first in its class: the destructor is in the class body. Move it out, `inline`, behind the constructor.
- `??_G` mid-run with members behind it heads the waiting functions: those members were defined ahead of something they
  call (`registerTag` and the unregister ahead of `CSysTagManager::TransformTag` and the chain search).
- A late member with a search or helper written out by hand called an inline one defined after it. Lines several late
  functions share are one such helper (0xDC9F0: six states, one inline body, both orders of the x87 operands); a sibling
  class that calls a member where another writes the lines out shows it (0x3E230 against 0x41400); a plain store in a
  late constructor may be a setter (0x3E5F0, `setColour`).
- A late member that only allocates: `new T` with a compiler-written constructor makes the caller wait.
- `??_G` last although its constructor is first: its destructor is itself waiting. A constructor and destructor together
  mid-run with `??_G` far behind: `??_G` follows the constructor in the list, waits for the destructor, and comes out a
  pass after both.
- A class's first functions behind another class's: the source began with the constructor.
- States written in vtable order: those that call something come out late in a block, the rest in front (0xC7240,
  0xF4C80, 0xDC9F0); states calling a helper that itself waits make a third block.
- A function calling a waiting function waits with it: count only the functions that need a reason of their own, and
  prefer the reading where those are the ones with a helper written out in them (0x5F6B0).
- `??_G` with an EBP frame behind the constructor and none behind the destructor (0xEDB00, 0xE3720) lies inside a
  `#pragma optimize("y", off)` around the constructor; the frame has another cause.

## The front end's list

The front end hands the back end the bodies in one order:

- A function sits at its definition; in-class bodies at the end of the class in declaration order; an out-of-class
  `inline` at its definition.
- The `??_G` of a class with a virtual destructor sits right behind the first constructor or destructor of its class
  that has a body. One written in the class counts, used or not, and puts `??_G` at the class, ahead of the `.cpp`:
  CPopupSprite's action constructor, unused but written in the class as CTouchTrigger's is, holds `??_G` behind the
  destructor its `.cpp` defines first.
- A constructor or destructor only the compiler writes sits right behind its first user (`??_G` first, then the implicit
  destructor); later users find it made. A member whose type has a constructor gives every struct holding it one:
  `D3DXVECTOR3() {}` (d3dx8math.h) gives `DS3DLISTENER` and `DS3DLISTENERPARAMS` implicit constructors, each waiting for
  the next, so `CDirectSoundSettings`' constructor comes out two passes late (dsapi). `/OPT:REF` discards them. A
  derived constructor in place although first in its file says the base's is written in the class (0xF2710).
- The `??_G` of a class without a virtual destructor sits behind the first parsed function that deletes one;
  `this->~T(); operator delete(this);` counts the same (CDrawFactory::Release). A deleter that is compiled waits a pass
  for that `??_G` wherever it stands, so what keeps a `Release` or factory in place is a deleter the object never
  compiles: MUSASHI's graphics classes each have an inline `Delete_MAYBE` that nothing calls. A virtual destructor
  places `??_G` too but adds a vtable slot, and the vtables are full. Bases nothing deletes (CMeshList, CDrawBuffer,
  CVectorBuffer) need none.
- An inline member defined ahead of its caller is also emitted out of line, in the class or the `.cpp`,
  `__forceinline` and `static __forceinline` too, and that COMDAT takes a place in the fold's sort for the whole image;
  defined behind, its caller waits.
- Template instances sit at the end of the unit, in waves: the members the unit's code names, then those their bodies
  use, and so on; within a wave each class's in-class members in declaration order, then out-of-class members and
  function templates by first use. `??_9` thunks come last.
- Adjustor-thunk groups come in an order set by the lengths of the paths given to the compiler (CSoundSystem), so every
  unit is built from the build drive ([The build drive](building.md#the-build-drive)).

## The back end's walk

1. A function is compiled at its place if every function of the unit its body refers to is compiled; otherwise it waits.
   References are the source's: an inlined or optimised-away call counts, a call inside `__asm` does not.
2. At the end of the unit the waiting functions are passed over in order, again and again, each compiled when ready. A
   member comes out in the pass after its last callee; a callee standing behind it in the list costs a pass more.
3. A function the object need not define (static, inline, in-class, an unnamed template instance, anything
   compiler-written) is compiled only if needed: reached through bodies from the functions it must define or from plain
   data (tables, initializer lists), or through a vtable once a compiled function stores it. A function ready but not
   needed is set aside and compiled right behind the first compiled function whose code or vtable refers to it, several
   in the order set aside, each followed by what it brings. Inlined with no reference left, it is never compiled: an
   inline destructor expanded into `??_G` leaves no copy, yet `??_G` waited for it.
4. Recursion is cut first: a depth-first walk of the call graph from the last function backwards, callees in call order;
   a call reaching a function on the walk's stack holds nobody back. In a ring the free call is the one closing the ring
   on that walk, decided by which function entering the ring is defined last (0x6FA70: `CCharacterGrid::SearchCellDir2`
   last frees `SearchCellDir3`'s call to `SearchNextRow`).
5. Without `/Gy` the plain functions share one section where the first was compiled, and `??_G`, thunks and inline
   functions come out behind all of them; units keep `/Gy`.

The form of a call moves the order without changing a byte: `resize(n)`, forwarding to `resize(n, T())`, waits a pass
longer than `resize(n, v)` (Thread, CInputManager::CreateControllers, 0x16F8F0); `*(v.begin() + i)` does not wait for
`operator[]` (0x169E90); `it++` waits a pass longer than `++it` (CInputManager); a loop over a const list names `begin()
const`, which pulls the const iterator's constructor into the second wave and readies every walker a pass sooner
(RiffReader's const enumeration 0x174060 puts `erase` 0x1741E0 behind the walkers); `iterator it(NULL)` costs that pass
again, `iterator it;` nothing (0x174760); a static inline helper defined behind its first user makes it wait. Placement
`operator new(size_t, void *)` decides the vector helpers of Controller, CSoundBuffer, CInputManager, Thread and
SoundManager: a `std::list`'s `_Buynode` names it waves ahead of the vector's `_Construct`, so `_Construct` does not
wait. Its place is not moved by defining it at the end, `__forceinline`, `static`, `throw()`, `/Ob2`, `/Zi`, `/Gm`, an
STL precompiled header or the 9210 and 9466 compilers. Padding unused declarations after a unit's includes moves no
function.

## What follows from the rule

- A caller never lies below a callee of its own object, so a forward call proves an object edge. Exceptions: calls in
  `__asm` (MMatrix `RotateCoord`), `??_G` ahead of an inline destructor, and a call bound to another declaration. D3D
  declares its API globally (`d3d8.h`) and defines it in `namespace D3D`, so a call to a function defined further down
  finds only the global declaration and does not wait (`D3DDevice_Reset`, `SetRenderTarget`, `SetViewport`, as in the
  XDK's d3dbase.obj); a declaration repeated in the namespace breaks that. Any library defining `extern "C"` entry
  points in a namespace behaves so.
- A backward call proves an edge when the caller neither expands a small callee nor knows its registers: it has not seen
  it compiled (the curves: objects start at 0x15F1F0 and 0x15F390).
- Users of a template instance, a `??_9` thunk or `new T` with a compiler-written constructor wait to the end of the
  unit: an original with such users in place did not use the template there.
- The `??_9` thunks of a table of member pointers stand at the end of the first pass: amid one class's run they say one
  object and where pass one ends (0xCBCD0-0xCD1DF); a function behind them waited (`MakeFlock` 0xD4F40).
- An `inline` member held late is an ordinary member defined ahead of something it calls (0x86FA0). A function the
  object both expands and holds out of line is an `inline` defined behind its callers, which wait for it (CPlayer
  0x7E830; 0x827B0's arctangents); a forced-inline copy wrapped by the real function hides the reference. `/Ob2` gives
  the same shape; an empty destructor `??_G` expands survives under `/Ob2` (0xC2470) and not as `inline` under `/Ob1`.
- Under `/Ob2` (MUSASHI's sound and input library) a plain destructor is expanded in `??_G` and its copy discarded by
  the link, leaving only the order: compiled at its place and first to store the vtable, it puts `??_G` right behind it
  (0x176D30; behind `Release` in the factories 0x1664D0, 0x167E70, 0x176150); behind the constructor it makes `??_G`
  wait a pass (0x1655A0, 0x166CA0). In the class or `inline` it is compiled behind `??_G` and not expanded.
- A class leaving its destructor to the compiler has `??_G` waiting, then that destructor; several such classes give
  `??_G`, destructor, `??_G`, destructor, and identical pairs fold. A compiler-written destructor that is a jump to the
  base's lies in another object than the base, where it would be expanded (0xC23D0).
- A virtual member between the destructor and `??_G` is inline, set aside until the destructor stores the vtable
  (QueryInterface 0x173370, 0x173A40).
- A MUSASHI COM class derives from a `novtable` interface whose constructor the compiler writes: the class's constructor
  waits a pass with `??_G` behind it (0x1667D0, 0x1766A0, 0x1772C0, 0x178C40); a member making an object of its own
  class comes out later still (0x1663E0).
- Nothing of an object follows a `??_G` that waited for a plain destructor unless it waited too: a function calling
  nothing there with a next-object member's code is the next object's first, the earlier copy folded into it (`Release`
  0x165570, the handle getter 0x179A20).
- An empty destructor folded into a twin elsewhere still places `??_G`: defined behind the constructor it puts `??_G`
  last (0xCD890). A kept empty destructor behind a waiting function was compiler-made behind the first function storing
  the vtable (0xE7EB0).

## Fixing an object's order

Suspect in this order: the destructor's place and in-class bodies; a helper written out by hand that was an inline
function defined later (try the block as an inline member and keep the form that gives the bytes); compiler-written
constructors and destructors; which overload or iterator form a call names; the object's end. The walk can be replayed
by hand from the front end's list and each body's references; moving one entry or leaving out one reference and
replaying names the single change that puts a function in place (CSoundBuffer: constructor ahead of destructor). Bytes
move with definitions (symbol numbers, callee order), so with open functions order and bodies are one problem.

- A library unit takes its library object's order, its declarations where the library headers have them. A header
  `__inline` function is inline in our shared header too, and each unit calling it unexpanded keeps a copy ahead of its
  own functions (mcpbuf's GetStatus, BytesToSamples). A constructor the library defines but the image lacks was
  `__inline` at its place, sending `??_G` to the waiting functions there (dsapi's settings). DSound's precompiled header
  does not order its code.
- A copy several units carry is claimed in the unit whose functions lie around the kept address (hrtf's FloatToLong);
  the others keep unaddressed copies where their callers need to wait. Members of two classes with one body: the kept
  copy is the class's around it, defined there (CAlertableThread's slots 5 and 8, 0x17B840 and 0x17B6D0). Template
  instances with the same code: the place names the instance (`erase` 0x16E2C0 the queue list's, `fill` 0x179B60 the
  children vector's, CInputManager's `??_G` length_error's and `_Xlen` the device vector's). A kept `??_G` behind the
  kept destructor of a pair run is a later class's twin, claimed by `// Symbol:` (0x862B0, 0xC4CF0, 0xC6B90). Correct
  claims before reading order.

## Object boundaries

A `unit_XXXXXXXX` file is a range not proved to be one object. A cut is shown by a late function (waiting ends with the
unit: the object ends behind the last waiting function, and a function calling nothing behind the last block starts the
next, 0xDF1F0); a caller below its callee or treating it as unseen; identical code not merging inside; an order one file
cannot give (CStreamSound at 0x1710E0); table strings behind another run of function constants (FileManager's readers;
CRI's adx_tlk2, adx_xb, adx_baif, adx_bwav, adx_bsps, lsc_crs, lsc_err, lsc_svr, mw_rnatm, sj_utl); interface ids right
behind one vtable (RiffReader, Event, Thread). One object is shown by members of a class on both sides; a caller whose
registers match only with the callee in its unit; one exception handler pushed from both (CMission, 0x4A910-0x5BCDF, by
0x1872E8 and 0x18744B); a function claimed in one file lying among the other's, nearly always a waiting `??_G`
(CLensFlare, CTrailWalker, CSoundSources: join constructor and destructor first). Joining an unproven cut changes no
byte (30 pairs measured): bytes do not decide a cut.

## The fold

Every game function is its own COMDAT (`/Gy`); the link is `/OPT:REF` with its default folding. In Link.Exe 7.00.9290:

- One array per section name (`.text`, `.text$x`, `DSOUND`, `.XPPCODE`, ...), appended COMDAT by COMDAT as objects are
  read in link order, each in its emission order. A public name an earlier object defined stays out (so the first object
  keeps it in every build), `_$E` names and empty sections too; static COMDATs stay in. Library members bring every
  COMDAT, used or not.
- The fold (`0x4487D0`, run by `/OPT:REF`) makes up to two passes over the arrays of code (`0x49342C` holds 2); in a
  pass an array is sorted and folded again while the last round folded something, twice at most. The sort is `msvcr70`'s
  `qsort` by (relocation count, size) alone. Sizes include padding, so game functions step by 16 and keys are few (1,480
  for 8,638 entries; 1,277 entries of 240 bodies under (0,16)).
- `0x4496B0` folds a run of equal keys: each entry live (`0x2000` in its contribution's flags) and not folded (`0x4000`)
  takes every later live twin. `0x449790` compares size, flags, the COMDAT checksum when both have one, bytes and
  relocations, a relocation's targets compared the same way with marks against cycles. From the second pass each entry
  gets a hash of what its relocations reach (`0x448700`, `.debug` and `.pdata` left out), and only equal hashes are
  compared.
- The survivor is the first live twin in sorted order. Dead entries, discarded by `/OPT:REF` afterwards, move others in
  the sort but never take a live twin's references. A body kept in the place of an object that never calls it is that
  object's external definition, not a folded static (ds_alog: called only in i3dl2, kept at 0x1A27AE in dsmath's place).
- Nothing outside the twins' keys and places matters. Swapping neighbours or lengthening a function moves almost no
  keeper; one COMDAT more or fewer anywhere moves about 40 of 123, because it moves every midpoint. A count of extra
  entries alone gives nothing (0 to 900, anywhere: no peak over noise).

qsort leaves an all-equal range as it is, so a run's order comes only from swaps made while it still shares a partition
with other keys. A partition takes its pivot from the range's first, middle and last slots (the top one clamped between
the keys of the array's first and last entries) and is a two-pointer pass: the i-th entry above the pivot counting up
from the bottom trades with the i-th at or below it counting down from the top. The entries below a crossing receive a
descending stream from just under the previous crossing, lowest slots first; a run's front is the heads of those
streams, so a keeper is usually the highest twin below some boundary, rarely the array's first; a stream swapped at two
levels comes back ascending. Keepers give the crossings (MGameGL's seven from 0x14D080 to 0x1532F0 agree on index 6150
to 6254). A partition asks only whether an entry is at most its pivot, so a range solves alone: an entry keyed inside
the interval a range was handed and standing in its span stays on its side of every pivot above, unless a pivot sample
of a range above lies among them. In the stubs' range (0,16) the stubs behind the count of stubs pour into larger
functions' slots ahead of it, last first; then the smaller functions leave in stages, each pivot the larger key of the
two rightmost left, each stub in the first slots trading with one behind; a stub past the last stage's slots stays.

A system header's inline functions come out at the top of a unit, in the header's order, wherever the unit uses them.
Their places count: with d3d8.h's two buffer methods and two texture releases at the top of MGameGL's list the image's
keepers move in five other places, so the unit has copies of its own further down (a stand-in); the places of the two
`Direct3D::Check` methods do not matter there.

An object can move in the load order without the sort being solved again. The result of the sort is the same as long
as every partition sees the same pattern of smaller and larger keys slot by slot: the object's entries land on a run of
stand-ins between two objects of its new neighbourhood, and the slots they leave stay, as stand-ins of the same keys.
An entry that lands on another key costs the classes under the deepest partition both keys go through; a stand-in
elsewhere whose key goes the entry's way takes the displaced key, chosen so that the classes resting on one sample (the
copy that reaches its place only as a partition's middle element, 0x3E210) keep it, and a search over the remaining
stand-ins repairs the rest. One object at a time: seven members that hold only unused functions were moved from the
array's end into their libraries' runs this way. The array's last slot is a sample of the first partition and keeps its
key: the stand-ins behind SseHelpers' entries (`fold_SseHelpers_end.h`, included last) hold those slots.

To check a model, break Link.Exe at the qsort in `0x4487D0` and read the array before and after; a `/verbose` link lists
each fold with the survivor first and names a folded `??_G` by its `??_E` alias (`/verbose:icf` is a syntax error).

The original's array held unused functions the image cannot show: every pulled member's unused COMDATs, and one
unreferenced copy of every used `inline` function of the game and MUSASHI (1,255 entries of ours). Declaring a helper
`static` keeps its copy in the sort as a static COMDAT; only an unreferenced non-inline function vanishes when `static`.
The library units define their members' unused functions in member order (xapilib, libcmt, xgraphics); a member holding
only discarded code is a unit standing ahead of a neighbour (compstr.c). XAPI's lcompat and the runtime's vswprint,
vsnprint, wcsicmp, wcscat, towlower and iswctype are such members, pulled in by XAPI's unused code: a library search
loads each among its library's other members, the image does not show where, and each stands where the sort keeps the
original's copies (lcompat as the last of XAPI's).
The rest are stand-ins
([The stand-ins](open.md#the-stand-ins)): `src/<group>/fold_<object>.cpp`, unused naked functions one per line with
`src/fold.h` (a unique `mov ecx`, one `mov eax, OFFSET self` per relocation, nops to size, `ret`; under six bytes
without the `ret`, under five raw), marked `// Layout: stand-in`, with `// LinkBefore: UNIT` in their first lines:
`tools/link.py` places such a unit right ahead of that object, several in the order of their names, and one can stand
ahead of another. Compiled and linked for real they give the array as modelled and the modelled keepers.

A library member's stand-ins are part of the member, as its unused functions were: `fold_<object>.h` beside the member,
which the member includes ahead of everything else, so a library search that loads the member loads them. The header
ends with `src/foldend.h`, which takes back fold.h's names and the size optimization fold.h turns on: a member built
for speed (CRI's `/O2`, MUSASHI's `/Ogityb1`) pads each function to 16 bytes, and the sort counts the padded size.
`DSOUND`'s array takes `XDK/DSound/fold_i3dl2.h`, compiled into that section through segments.h.

- Aliases measure, they do not solve: an `ALIAS` of the kept copy for every unwanted one leaves nothing to choose but
  takes written functions out of the source, cannot cover what the compiler writes (template instances, `??_G`, implicit
  destructors, adjustor thunks: 43 groups) or a member expanded or waited for, and a static with a folded body still
  competes, unseen in the map.
- Twins of one name never reach the sort: the first object to define a public name keeps it. A twin defined right behind
  the other in one object lands in place whatever the sort keeps (CPathEnemy slots 36 and 38).
- The `??_G`/destructor pairs of classes made in turn are two sets of twins, picked apart: the kept destructor can be
  another class's than the kept `??_G` (ThrownObject keeps CThrownKind2's, 0xC5800 and 0xC5820). Only the array changes
  that.
- `??_9` thunks are named by vtable offset alone (`??_9@$BLI@AE` is 0xB8), so the first object's is kept by name: a lone
  thunk is the one slot its object's tables use that no earlier object's do (0xF5E60, slot 46, puts CFlockMember's
  tables at the end of HoverMember_MAYBE).

## Exception handler blocks

A function with unwind actions gets an associated `.text$x` COMDAT: the funclets, then `mov eax, offset funcinfo; jmp
__CxxFrameHandler`, which its prolog pushes; the funcinfo (`.xdata$x`) points back. `.text$x` has its own array in each
object's emission order (a block goes with its function even when an earlier object defined its name). Blocks reach
different funcinfos, which never fold, so twins fold in the first sort of the first pass or never, and only inside one
object (135 groups fold; none of 38 cross-object sets). Each block kept apart costs `.text` its 0x20 slot. Keys are few
((2,10) 14 times, (3,18) 351, (3,21) 167, a tail to (15,153)): one entry more or fewer ahead of the middle turns the
first pivot from (3,21) to (3,18) and every (3,21) pair behind the crossing round.

The original's kept copy is read from the funcinfo its block loads, not the block's place: funcinfos are laid out in
emission order, so the `mov eax` operand names the twin. Its extra entries can only be unused functions with unwind
code; no single entry or pair gives every set. `src/*/unwind_*.cpp` hold naked functions of the needed keys in section
`.text$x`, with `// LinkBefore:`: (3,18) and (3,22) ahead of ActMan, (3,27) CopSpawnView, (4,32) BestScoreRow, (3,25)
GraffitiEditor; MemStreamEntryPoints, a library member, includes its (3,25) as `unwind_MemStreamEntryPoints.h`. The June 2001 linker keeps the same copies. An entry swapped for a nameless one
is no twin, and its set falsely looks solved.

## Data inside an object

Objects keep one order across sections, so data addresses rise with code addresses; data used everywhere with no code is
a data-only object (`src/*/data_*.cpp`). `match.py` checks every `// Address:` definition.

- `.data` is contiguous and in definition order; a symbol a little off is a gap in that object. All-zero initializers go
  to `.bss`, so a zero run in `.data` is padding or a table's tail.
- Data of 0x40 bytes or more is aligned to 8 whatever its type, and so is its object's `.data`. Such a table at an
  address not divisible by 8 is two objects; small definitions ahead of it that do not fit are another object's, the gap
  padding (0x20CC6C). A step of 4 in the shift ahead of such a table, or one starting on 8 in a run not aligned to 8,
  opens the next object (0x221A48, 0x2259B0, 0x1F7088, 0x1FA1D8). An object whose `.bss` holds such a table starts its
  `.bss` on 8: svm.obj's opens at 0x2615E8 behind mw_snd.obj's single word, its 0xE0-byte table 0x10 in.
- A definition inside another's extent is a member read as a global (`g_fontSheets[0].cellHeight`); overlapping
  definitions are one table of the wider type; a loop's end pointer (`cmp edi, 0x2259ac`) is a use.
- An inline constructor folds into `.data`, leading constant stores before a call included; a vtable pointer in `.data`
  means one (`g_SaveData`, the region managers). `#pragma bss_seg(".data")` stops the fold and is wrong for
  uninitialized storage. Such a global comes last in its object's plain `.data`, followed by function statics, each a
  COMDAT made when its function compiles (g_ResourceManager 0x1FA05C, then 0x50690's and 0x51780's).
- A global whose class has a destructor and no constructor, an aggregate zero or a zero-only inline constructor gets an
  initializer of `push; call atexit`; an empty destructor makes both 16-byte stubs and leaves an unreferenced `??1`
  COMDAT in `.text` (g_unusedObject_MAYBE; g_XboxSaveManager). `.CRT$XCU` lists objects: pair initializers by what their
  finalizers touch.
- The linker starts each group of a section on the largest alignment any object contributes to it: the `align(32)`
  scratch pad puts g_lpActMan, first of `.bss`, at 0x22FCE0. An assembly unit cannot give its segment that alignment, so
  such data is C++. An empty section still aligns what follows: MASM's `.model flat` gives every object `.text` and
  `.data` aligned by the processor directive then in force (`.386`: 4; `.486` and later: 16). In code the linker fills
  the gap behind a contribution with `int3`, but behind an empty one it leaves zeros: the six bytes between the kernel
  jumps and MUSASHI's first function are all `int3`, so MatrixStack, loaded there, has no empty `.text` and declares
  only its own segment.
- D3D's initialized data is plain `.data` (d3dver.h ends with `#pragma data_seg()`), its uninitialized globals D3D_URW
  as plain definitions, defined qualified in namespaces `D3D8` and `D3D`.

`.rdata` comes out in the order the back end compiles what puts it out:

- A constant or string with its first user; a vtable with the first function storing it, so vtables among constants show
  where constructors and destructors compiled. A class defined ahead of the code puts its vtable ahead of all of it,
  classes in definition order (MGameGL.cpp includes the surface classes' header where they stand; CPixelShader has a
  header of its own to follow CDeviceLights). Under `/Ob2` a plain destructor stores it at its place (CPlayerHolder's
  vtable). A compiler-written `novtable` base constructor delays the derived vtable: give the base an empty constructor
  and destructor.
- Global data comes out last definition first, each initializer's strings last first, ahead of the functions' constants;
  a string two definitions share is made by the first naming it, so two tables' strings can interleave as two objects
  cannot (data_0020CF20.cpp).
- A function's statics come out when it compiles, ahead of its constants, in reverse of the order its code names them (a
  table naming others puts those first), their `.data` likewise behind the plain data. A table behind an object's
  constants is a static of the function compiled just before (getVoiceLinePath's) or the next object's data (0x12C9D0,
  0x132D60); `.data` tells which.
- A constant ahead of an earlier function's constants was first used by an `inline` helper's own copy, compiled at its
  place when needed and discarded by the link (CBall::Spin's 546.0f); one later than the helper would put it is not in
  it.
- The first object to define a constant keeps it, used or not: one kept where no function uses it was held by a function
  the link discarded, and is held by a marked stand-in function or, for a string, by an unreferenced `extern
  __declspec(selectany) const char * const name = "...";` (declspec first), whose string stays among the object's global
  strings, first if the pointer is defined last ("%s %d" 0x1CA3DC, lsc.c's E0004 in lsc_held.c).
- `extern const __declspec(selectany)` tables are a COMDAT each, out in reverse definition order ahead of the plain
  data, a string literal right behind the definition naming it (adxf_ini.c); only the link shows their order.
- A class factory's registration names and interface ids head its object's `.rdata` ahead of the factory's vtable and
  their three-pointer table opens its `.data`. Library data files say which object owns a datum (0x22F150 nlsdata1/2,
  0x22F198 winxfltr, 0x22EE68 util.c). A vertex shader's header 0xNNNN2078 gives its length, 8 + NNNN * 16.

## `.bss` and commons

- The XBE has no `.bss` section: it is the zero tail of `.data`.
- A plain `T x;` in C++ goes by a hash of its name: reordering changes nothing, renaming does (the four state tables
  order only as `g_<class>StateList` and `g_<class>AnimationStates`). An explicit zero (`= 0`, `= { 0 }`, `static` too)
  keeps definition order; a class with a constructor cannot take it; a global made by a dynamic initializer comes behind
  its object's explicit zeros. Two zeroed `BYTE x[22]` lie 24 apart. A global with only an empty destructor gets no
  `.data`.
- Under a precompiled header (`/Yu`) plain definitions come out in reverse definition order whatever their names,
  0x40-byte tables still on 8 (D3D's globals.cpp, vshader.cpp: `// Pch: segments.h`, [Flags](building.md#flags)).
- A static places its object's `.bss` up to the next object's static or alignment (0x264C14: MGameGL's three words,
  DeviceLights on 32 with g_worldMatrixPtr, GraphicsInitialize from its two statics).
- A tentative definition in a `.c` file is COMMON. Link.Exe puts commons behind every object's `.bss`, one run per
  library in search order (the command line's objects make one run ahead of them), each run in the reverse of the
  order the definitions were read: the member loaded last first, each member's commons in the reverse of its symbol
  table, where the compiler writes them in an order of its own that depends on the names. A common is aligned on the
  smallest power of two that holds it, 32 at most. `/OPT:REF` drops one no live code names (crt0dat's
  `__env_initialized`), and a name another object defines with a value is no common (crt0dat's `_FPinit`). The
  librarian does not list commons: a member comes in for its other names. A C++ unit cannot make a common.
- The image's runs follow it: CRI's in the reverse of its members' load order, xapilib's from pool.obj to thread.obj,
  libcmt's from `__piob` to `__ptd_glob`. The runtime's are written where the 4361 library's members have them:
  `__ptd_glob` in tidtable, `__mbctype_initialized`, `__onexitbegin` and `__onexitend` in crt0dat (mbctype and onexit
  only use them), `__active_heap` in heapinit, `__pioinfo` and `_nhandle` in ioinit, the multibyte tables in mbctype,
  `__piob` and `_nstream` in file. CRI's and XAPI's stand in one object per library, `COMM` lines last address first
  ([The release link](open.md#the-release-link)).
- CRI's object-local variables lie in each object's `.bss` in link order (0x25ED30 to 0x261794), written `= {0}`; the
  SDK library's objects name them and say which are static (svm.obj's lock, unlock, server table and callbacks).
- The game's globals from 0x251DD8 are the `.bss` of the objects behind CParticleSystem: PadHost's four (explicit
  zeros, since the hash of their names gives another order), CProgressObject's, FRNG's and Rumble's. g_fRng has no
  initializer although FRNG has a constructor: FRNG.cpp is `/Ob2`, so the constructor defined above it is expanded into
  the initializer, which folds into zero storage, and is still compiled out of line for SparksUpdate's
  g_stageObjectRng.
- An unused `static int x = 0;` keeps its `.bss` slot in definition order; an unused `static int x;` is dropped.
- A library object keeps data no code reads: read a gap off its own object's symbol table (adx_crs.obj's adxcrs_msk,
  hub.obj's 0x188-byte GLOBAL_HubInfo). Unread bytes between two objects that show no owner are an unread definition of
  their size, marked, on one side (data_002653C4.c). A data-only library member follows its user (constpow behind
  tenpow).
