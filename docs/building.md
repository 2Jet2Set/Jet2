# The build and the gate

Original media (ISO, XBE) is never modified and never committed; the pinned hashes are in `config/project.json`.
`.local/` holds everything local: the extracted XBE, the compilers, downloads, build output. Tools run from the
repository root with the project Python (`.local/venv-win/Scripts/python.exe`, 3.10+ with `capstone==5.0.6`). Worktrees
share the primary checkout's `.local` (`JSRF_LOCAL`) and build in `<LOCAL>/build/wt-<folder name>`.

## Identity of the build

- `default.xbe` from the USA disc (ISO image, XDVDFS partition at `0x18300000`): 2,281,472 bytes, SHA-256
  `fd19055756719893c466302809b433b785ecf5732df0441286f3f605f0f3ef9c`, title id `5345000a`, built 2002-01-28, every
  section digest valid, 120 kernel imports through the thunk table at `0x1C3F60`, entry `0x148023` (`mainCRTStartup`).
  PE path in the header: `D:\Jet2\Src\JetData\Jet2___Xbox_X_BOX_ReleasePresent\Jet2.exe`.
- Libraries: XAPILIB, D3D8, DSOUND, XBOXKRNL, LIBCMT, LIBCPMT, XGRAPHC, all 1.0.4134 (December 2001 XDK). CRI ADX is
  linked statically into `.text`; MUSASHI has its own `MMATRIX` section plus a range of `.text`.
- Sections: `.text` 0x11000-0x18CB30 (game, ADX, XAPI, MUSASHI, CRT, math, EH handlers `.text$x`, initializers
  `.text$yc`/`$yd`), `D3D`, `DSOUND`, `MMATRIX`, `XGRPH`, `XPP`, `.rdata` (with `.xdata$x`), `.data` (with `.CRT$X*`),
  `DOLBY`, `$$XTIMAGE`, `$$XSIMAGE`. What is code and what is data comes from the link map's section classes.
- C++ with exceptions (`/GX`) and vtables, no RTTI but the STL's. The 50 `.CRT$XCU` initializers give the link order of
  the units with global constructors (46 game and MUSASHI objects, then XPP, D3D, DSOUND).

## The compiler

The game's XDK 4134 compiler is not to hand; that of XDK 4361 (March 2002) is. Its `XDK/xbox/bin/vc7` holds C/C++
13.00.9254.1 (prerelease Visual C++ 7.0, files dated 2002-02-19) with linker 7.00.9290, beside the 4361 headers and
libraries. `match.py` uses it for every unit.

- The exact build of VC7 does not show in the code: 13.00.9210 (June 2001), 9254.1 and the retail VS.NET 2002 compiler
  (13.00.9466) give identical sections and relocations for the whole tree and for 78 probe functions (float to integer
  conversions, nested `try` with rethrow, every kind of `switch`, 64-bit arithmetic, x87 and SSE `__asm`, intrinsics,
  multiple inheritance, bit-fields, `fmod`).
- `@comp.id` names an object's compiler build: 4361's `xapilib.lib` and `d3d8.lib` say 0x2426 (9254), CRI SDK 1.13's
  `cri_adxx.lib` 0x24fa (9466), yet the game's older CRI revision matches under 9254.1.

## Flags

C++ `/Ogityb1 /GF /GX /Gy`, C `/O1giy /Gy` (`flags_cpp`, `flags_c` in `config/project.json`). No `/GL`: no link-time
code generation, so each function depends only on its unit.

- `/GF`, not `/Gf`: literals live in `.rdata`, and `char d[] = "X:\\"` in CLensFlare matches only as the immediate store
  `/GF` gives.
- `/Ob1`, not `/Ob0`: 0x55A80 (CCharacterSelect) holds an inlined constructor, which `/Ob0` never produces. Under `/Ob1`
  only `inline` and in-class functions are expanded, so a plain function needs no `noinline`.
- `/Gy` changes no bytes, only where functions land. Without it an object's COMDATs follow its plain `.text` and a
  scalar deleting destructor is generated with the vtable, so the functions before a `??_G` would reference that vtable;
  for 63 of 310 `??_G` they do not (`??_GCActRoot` at 0x131D0 would lie before 0x12C10).
- `// CompileFlags:` in a unit's first 20 lines is the unit's whole flag set, so it must say `/Gy` itself.
- Structure packing is 4 in the game and 8 in MUSASHI. The game gets it from the `#pragma pack(4)` that
  `JSRF/Event/Action.hpp` leaves open for everything behind it: without it 457 objects change. It stands for a `/Zp4`
  of the game's project, which one flag set for all C++ cannot say. MUSASHI is not `/Zp4`: CStreamSound keeps 8-byte
  members on 8-byte boundaries beside the 4-byte packed LockRegion, so the `#pragma pack(push, 4)` around its stream
  and file structures is the library's own.

No global flag is missing. `match.py --all-claims --extra-flags FLAG` appends one flag to every unit and verifies every
claim (from PowerShell, or with `MSYS_NO_PATHCONV=1`: Git Bash turns `/G5` into a path). Matching claims broken: `/Os`
5,283, `/G5` 4,582, `/Oa` 2,393, `/Ow` 1,799, `/Op` 757, `/Ob2` 53, `/J` 28; `/G6`, `/G7`, `/GB` give identical objects
(the default is the blend). Only two nonmatching functions match under one more flag, each a per-object fact: `/Ob2`
(below) and `/Ow` at 0x154C30, a register-pressure coincidence that breaks 24 claims of its unit.

Per-object overrides, with their evidence:

- `/Ogityb2 /GF /GX /Gy`: CLensFlare's object (CLensFlare, LightStack, FixedLightDirections, Progress) keeps all 87
  matching claims under `/Ob2` and its 0x4A6C0 (Progress's `??_G`) matches only so; ScatterEffect, whose empty
  destructor expanded by `??_G` stays in the object (0xC2470); PlayerHelpers.
- `/Ob2` in 16 MUSASHI units (InputManagerFactory and the input, sound and stream objects from DeviceObject on): a plain
  destructor expanded in the scalar deleting destructor leaves no copy, which CInputTracker, CGamepad, CWindowedStream,
  CInputClassFactory, SoundSystemFactory and StreamFactory need for their order.
- MUSASHI's graphics code (0x14B7A0-0x15FAEF) has no exception frame but is built with `/GX`: without it 18 claims of
  MGameGL, DeviceLights and CDrawBuffer break, where `/GX` keeps a destructor from being expanded or a `new` from having
  its null test threaded. `CurveFactory.cpp` has no `/GX`: its creators do not guard a `new` whose constructor is in
  another object.
- Libraries: D3D `/Ogityb1 /GF /GX /Gz /Gy`; XAPI and USB `/O1giy /Gz /Gy`; the CRT `/O1giy` with `/Ob0`-`/Ob2`, `/GF`,
  `/GX`, `/Gz` per file; CRI's 48 `.c` files `/O2 /Gy` or `/O2 /Ob0 /Gy`. Nearly every library object has one COMDAT per
  function. Library code goes in named sections (`D3D`, `DSOUND`, `XGRPH`, `.XPPCODE`, `.XPPCINIT`) whose objects carry
  their own linker directives (`/merge:D3D_RD=D3D`, `/section:D3D,ERW`; `segments.h` in each library folder): that makes
  the XBE's `D3D`, `DSOUND`, `XGRPH` and `XPP`.

`// Pch: HEADER` (first 20 lines) builds a unit as a library built with a precompiled header: HEADER first (`/Yc`), then
the unit (`/Yu`). D3D's `globals.cpp` and `vshader.cpp` use it, as the XDK's own objects show; what it does to
uninitialized data is in [`.bss` and commons](layout.md#bss-and-commons).

## The build drive

The front end keeps some lists in the order of its heap, and the lengths of the paths it sees move that order: its own
path, the include path, the source path (and whether it is relative), the working directory and TMP. CSoundSystem's two
groups of adjustor thunks come out in the original's order or the other by those lengths alone; the drive letter, the
environment block and the object path do not matter. So `match.py` compiles every unit from a drive letter mapped onto
`<BUILD>/drive` (`match.build_drive`: `subst` on Windows, a `dosdevices` link under Wine, untested), which holds the
junctions `src` and `local` (`<LOCAL>`), the TMP folder `DRIVE_TMP` and the precompiled headers. Every path the compiler
sees has the same length in every checkout. Units of another tree (`match.py --src`) use real paths.

The declarations a unit reads move the heap too, down to the lengths of names: renaming one member in the input
manager's header flips the thunks. The good lengths of the TMP name come in runs, and a rename moves the runs, so that
length is the one free setting: `DRIVE_TMP = 'temporary-files-in-order-of-source' + '-' * 55` (89 characters). After a
rename in a header CSoundSystem reads, try lengths: for each n, set `match.DRIVE_TMP` to n characters and run `match.py
MUSASHI/CSoundSystem.cpp`; n is good when it reports `"nonmatch": 0` and `"units_disordered": 0`. Take a length from the
middle of a run. The object cache is keyed on the name, so a new one rebuilds every unit, and the gate shows whether any
other unit depends on it.

The 2002 executables are 32-bit with no manifest, so Windows runs them under UAC file virtualization, whose driver
(`luafv.sys`, pool tag `Luaf`) keeps what it allocates per compile (2 GB of paged pool over a day of compiles); setup
writes an external `asInvoker` manifest beside each, leaving the exe bytes alone. CL's uniquely named temporary files
grow the filter manager's name cache (`FMfn`) in the user's temp folder; `DRIVE_TMP` lies under `<LOCAL>/build`, inside
the Defender exclusion.

## Setup and assembly units

`tools/build.ps1` creates the venv, copies `default.xbe` off the user's disc (`-Iso`, through `tools/disc.py`), the
XDK 4361's `vc7`, `include` and `lib` into `.local/xdk/4361` (`-Xdk`) and the assembler into `.local/tools/masm`
(`-Masm`), checks the three against pinned SHA-256s and writes the manifests. It then runs a whole-tree `match.py`
(its output in `<LOCAL>/build/match.log`), writes `<LOCAL>/build/default.xbe` with `xbewrite.py` and compares its
SHA-256 with the retail XBE's. `-SetupOnly` stops before the build. The tests are `tests/run_tests.py`.

`src/**/*.asm` is a translation unit like any `.cpp`: `match.py` assembles it with `ml /c /coff /Cx` and verifies it the
same way, with claims behind `;` (`; Address:`, `; Status:`, `; Symbol:`, `; CompileFlags:`). The XDK has no assembler;
the one used is Macro Assembler 6.15.8803, the `ml.exe` of the Visual C++ 6.0 Processor Pack, kept in
`.local/tools/masm` (a copy beside the compiler takes precedence). Every byte of every asm claim equals the XBE, the
only evidence it matches the 4134 libraries' assembler.

- The CRT files include `src/XDK/CRT/crtasm.inc` (`.model flat, C`: `_alldiv` becomes `__alldiv`; a `proc` with
  parameters gets the ebp prologue, `option prologue:none` turns it off). Labels in a `proc` are local; `::` exports
  one.
- The XDK linker has no `/alternatename`: a second name for one body is an `ALIAS` in `src/JSRF/aliases.asm` (`EXTERNDEF
  target:NEAR`, then `ALIAS <name> = <target>`).
- Code that was assembly in the original is a MASM unit, never `__asm` in C.

## The real link

A whole-tree `match.py` compiles every unit, then `tools/link.py` (`build`) builds a library from each component's
objects and links the game's objects against them, as the original was linked, into `<LOCAL>/build/truth` (`t.exe`,
`t.map`, `t.rsp`, the libraries, `link.log`, `unresolved.txt`):

```text
/nologo /machine:i386 /subsystem:xbox /nodefaultlib /incremental:no /opt:ref /filealign:32 /merge:.CRT=.data
/stub:<sized DOS stub> /out:t.exe /map:t.map
pull.obj  <D3D's encoding tables>  <the game's objects in order>
cri.lib xapilib.lib d3d8.lib dsound.lib xgraphics.lib xboxkrnl.lib sse.lib musashi.lib libcmt.lib libcpmt.lib uuid.lib
```

- The libraries follow the folders: `src/CRI` is cri, `src/XDK/Xapi`, `Usb` and `Xpp` xapilib, `D3D` d3d8, `DSound`
  dsound, `XGraphics` xgraphics, `src/MUSASHI` musashi, `src/XDK/CRT` libcmt but for xstring, the
  one member of libcpmt, and `Uuid` uuid. `xboxkrnl.lib` is the XDK's. `link.libraries` builds them with Lib.Exe.
- Link.Exe's library search. Every object of the command line is loaded before any library. The linker keeps one list
  of external names in the order it first meets them: each object of the command line in turn with its symbol table in
  order, then its default entry point (no `/entry` was given: `mainCRTStartup` stands behind the command line's names),
  then the names of each loaded member behind them. Each library in turn walks that list from the start, names appended
  during the walk included, and loads the member that defines each name still undefined. Rounds over the libraries
  repeat until one loads nothing. A model of this rule reproduces a real `/verbose` link's loads in their order.
- The image lies in the order the members were loaded, and shows the search: CRI, XAPI, D3D, DSound, the kernel,
  MUSASHI, the runtime, the C++ library and uuid, then a second round that brought XAPI's rect and process, XGraphics,
  the kernel's RtlUnwind and KeBugCheck, SseHelpers and the runtime's ehprolog. `_EH_prolog` closes `.text` because its
  first caller is the C++ library's xstring, searched behind the runtime: only the second round finds the name
  undefined. SseHelpers lies behind the runtime although MUSASHI's own members call it, so it was a library of its own
  named ahead of MUSASHI's (`sse.lib`).
- The pull object. The order in which the original's objects named things is not ours, and it decides the order
  members load in. `link.pull_object` writes an object with no section and one `EXTERN` line per name, first on the
  command line: the kernel imports in the order of `config/kernel_imports.txt` (the order of the import table), then
  one name of every library member in the order the image has the members (`link.order`). Each library's turn then
  loads its members in that order, and the object keeps nothing alive. A member the image has behind a library searched
  later belongs to the second round and is left to the search, which finds it as the original's did; so are the
  imports from RtlUnwind on. The device stands for the list of names the original's objects gave the linker
  ([The release link](open.md#the-release-link)).
- Where code calls a kernel function without `dllimport`, the linker writes a `jmp [__imp_X]` (`FF 25`) into `.text`
  where it loads the import from `xboxkrnl.lib`: five behind DSOUND's code and ahead of MUSASHI's, RtlUnwind's ahead of
  SseHelpers.
- `/OPT:REF` with the default code folding, not an explicit `/OPT:ICF`: explicit ICF also folds identical EH tables,
  leaving 469 `FuncInfo` records against the original's 654. REF was on: every one of the 5,827 game and MUSASHI
  functions is referenced from outside itself. Folding is on: the image has one plain `ret` against 41 functions with
  that body in the compile. rint (0x14C690) and ROUND (0x154C10) have the same two instructions and stay apart because
  rint's `ALIGN 16` filler is part of its body. Which copy the fold keeps: [The fold](layout.md#the-fold).
- `/subsystem:xbox` keeps only the import thunks (`.idata$5`) in `.rdata` and steps sections by 0x20 (`.text` ends at
  0x18CB30, `D3D` starts at 0x18CB40), as the original does. It ignores `/base`, so `rebase()` applies the relocations
  to move the image and its map to 0x10000, as the image builder does. The DOS stub is sized by relinking so the headers
  end at 0x1000 and every section lands where the XBE has it.
- Objects keep one order across all sections (code, `.rdata`, `.data`, `.bss`, `.CRT$XCU` at 0x1EB774). `link.order`
  places each object by its middle claim (its lowest can be a folded body far away), ignoring `.text$x` to `.text$yd`
  (0x186BA0-0x18CB30), which lands behind all of `.text`. The order is game, CRI with the XAPI objects among it, the USB
  stack right ahead of xapiinit, the libraries with sections of their own, MUSASHI, the runtime, with a dozen special
  cases that give their reasons in comments. A data-only object (`src/*/data_*.cpp`) follows the object whose data
  precedes it; an object holding only what the image discards names its successor with `// LinkBefore: UNIT`
  (the game's `fold_*` and `unwind_*` units; a library member includes its own as a header). The game's objects go on
  the command line in this order, and the libraries' members into the pull object.
- The Dolby DSP firmware is a build input, not part of the tree. `epdsp.cpp` defines its eight tables (the super
  executive, the loader and the six programs) in `DOLBY`, ahead of the encoder's configuration, as the 4361
  library's epdsp.obj holds them, each with its words in a file of its own that it includes between the braces. A
  unit with `// Include: xbe` in its first 20 lines gets those files from the build: `match.xbe_tables` writes each
  from the user's XBE, the words at the `// Address:` above the definition, as many as it declares, into the folder
  `xbe` of the build drive, which that unit's compile gets as an include directory. The compiler aligns each table on
  8 bytes.
- `.tls` is discardable: xapilib's xapitls.obj carries `/SECTION:.tls,D` among its linker directives, written in
  `xapitls.c` as a `#pragma comment(linker, ...)`. The linker lays out code sections first, then data, then what is
  discardable, each class in the order its sections were first seen, so `.tls` lies behind `DOLBY` and `INIT`
  whichever object brings thread data first. The image builder keeps the block's size in the TLS directory and
  leaves the section out of the XBE.
- A name nothing defines gets a dword in a stub object so the link finishes; `truth.py` reports it, `commit.py` refuses
  it.
- Duplicate definitions are errors: no `/force`. What the link still does that the original did not is in
  [The release link](open.md#the-release-link).

## Writing the XBE

`python tools/xbewrite.py --from <BUILD>/truth/t.exe --out OUT.xbe` writes the XBE from the linked sections; its SHA-256
equals the original's. The header comes from the section table and `config/xbe.json` (`--extract` writes it from the
pinned XBE, without signature, keys or art). What source cannot produce is read from the user's `default.xbe` at build
time and never committed: the RSA signature, the certificate keys, the logo bitmap, `$$XTIMAGE` and `$$XSIMAGE`. A
section's raw size is its contents without trailing zeros, in whole words; its SHA-1 digest is computed. `--check`
rebuilds the XBE from its own sections, byte-identical (also a test).

Reading the original: `tools/xdis.py 0xADDR`, and the last link's map `<LOCAL>/build/truth/t.map` (`link.Map`: name and
object at each address).

## Claims

- One `.cpp`, `.c` or `.asm` per original object under `src/<Module>/` (`JSRF`, `MUSASHI`, `XDK`, `CRI`). Every function
  definition has directly above it `// Address: 0x0007BC10` and, within the next three lines, `// Status: matching`
  (verified), `nonmatching` (believed equivalent, bytes differ; a comment says where) or `unimplemented` (stub).
- `// Quality: stand-in (why)` after `Status` marks a matching function in a form nobody would have written (a forced
  `volatile` read, `x ? x : x`, an empty arm, a per-function `#pragma`); `// Layout: stand-in (why)` marks what exists
  only to put bytes in place (an unused member, a data unit pinning an order, a padding macro, a game unit's own
  flags). MUSASHI's `/Ob2` units are whole components (input, sound, streams, events, threads and their factories) and
  MUSASHI reads as a library per component, each with flags of its own, so they carry no mark; one file with flags
  unlike its component's does. Hardware `volatile`,
  interlocked reference counts and asm the compiler cannot emit are not stand-ins. `truth.py --standins` lists them; the
  kinds are in [The stand-ins](open.md#the-stand-ins).
- `// Symbol: <decorated>` names a function the map cannot: one the compiler writes with no definition in the source, or
  one whose body the linker keeps in another object's copy. Action.cpp's three (`CActBase::DrawListDefault`,
  `Exec0Default`, `CDrawBase`'s scalar deleting destructor) are of the second kind.
- An `// Address:` with no `Status` under it, at 0x18CB40 or above, is a data definition, checked by content whether
  code reaches it or not: `data_match`, `data_nonmatch`, `data_absent` (no storage in the object), `data_common` (a
  tentative definition the linker allocates).
- Names live in the source alone. The claimed function is the map's symbol of the unit's own object at the claimed
  address; where the linker kept one copy of identical functions of an object, the definition below the claim picks the
  name. A run of some units reads the last whole-tree map, and a unit it does not know is named by its definition. Each
  row reports its `lookup`: `pin`, `map` or `source`.

## What match.py verifies

Per claim, our bytes against the XBE at the claimed address, byte for byte except relocated dwords (`DIR32`, `REL32`).
Each relocation must name the same thing as the original operand:

1. a claimed function in the same object: its claimed address plus addend;
2. a symbol in a section whose base this claim has pinned: base + value + addend (a disagreement where the original
   target holds identical code and our symbol is unclaimed is accepted as a fold, with a note);
3. an absolute CRT symbol (`__tls_array` = 4, `__except_list` = 0);
4. an undefined external: the address the map gives its decorated name;
5. any other symbol of the object: verified recursively by content at the implied address (literals, initialized data,
   vtables slot by slot, `.text$x` handlers, `.xdata$x` unwind data, funclets, jump tables, initializers and
   finalizers); the first such reference pins that section's base for the rest of the claim;
6. file-local `.bss`: accepted with a note when the operand lies in the image.

A SECREL fixup (`__declspec(thread)`, such as `__ptd_cur`) must land in `.tls`, inside the XBE's 12-byte zero-filled TLS
block, with one base for all references and no content of ours.

Conversely, where the original relocates a dword and our object does not (a hard-coded `(const XVtbl *)0x001E3828`), the
claim fails: it would not survive a relink. The XBE has no relocation table, so `AddressEvidence` infers the original's
relocations from what the map has at the value, never from the value alone:

- a vtable's address (`??_7`) is always an address;
- in code, a value pointing into the image outside code at the start of a data symbol, unless the instruction is bitwise
  (`test`, `and`, `or`, ...) or the value has at most two bits set;
- in data verified by content, an aligned dword holding the start of a data symbol other than a string literal.

Function addresses as code immediates are not inferred (constants such as 0x40300 coincide with entries). Tables whose
numbers equal addresses all the same (graffiti texture sizes, the DSP's default program) are in
`config/false-references.tsv`, one `from to reason` row or a whole `LO-HI * reason` table; listed dwords are still
compared, and a whole-tree run names any row that keeps nothing from failing. A missing relocation is fixed with a real
symbol: an `extern` table defined where the original has it, or a class with virtual methods in slot order so the
compiler emits the vtable.

Trailing `int3`/`nop` padding and VC7's alignment `lea`/`mov` forms are ignored; a function shorter than the original
fails, and real code after it that no verified symbol covers gets a note. Weak externals (vector deleting destructors
aliasing scalar ones) are followed to their alternate.

Results: `match`, `nonmatch` (first difference; `--diff` adds a side-by-side listing), `error` (no compile, no function
for the claim, claimed twice). A `nonmatching` claim is `skipped` but shows its first difference as a probe ("now
matches" when it does); `--all-claims` verifies it. `--unit-report UNIT` prints a line per claim. The counts carry
`units_disordered`, `functions_disordered` (a unit's functions minus its longest run in ascending original address, per
section name) and `data_units_disordered`. A whole-tree run writes `<LOCAL>/build/verify/match/report.json`, a run of
some units `report-partial.json`. Fixtures (overloads, folded copies, EH, relocations, assembly) are in `tests/match/`,
each tree with the map lines it needs.

## Acceptance and the commit

The tree is accepted when `match.py --compose PATH` reports zero nonmatch, error and failed units and `compose: ...
equals the original XBE`. `--compose` writes the original image with each matched function's compiled bytes (relocated
dwords keep the verified values): nothing outside the verified bytes is touched. The image linked from our objects alone
is `truth.py`'s; its headline, the share of the XBE's nonzero section bytes (embedded images left out) at the right
address, is 100%.

`python tools/commit.py "message"` takes the commit lock shared by all checkouts, rebases onto `origin/main` (stopping
if origin changed the same lines), then runs the gate, the tests and `truth.py --both`. It refuses on a `NONMATCH` or
`ERROR` row, a compile error, a composed image that differs, a failing test, an undefined name, or a steady row of
`truth.py` worse than `config/truth.json` (the last commit's numbers): bytes at their address, folded functions kept
elsewhere than the original, objects finished, functions that match, open functions and those of the wrong size,
functions out of order, the three rows of fakes, types defined more than once, symbols defined twice, globals stored at
several addresses. A right trade goes through with `--worse "why"`, carried in the message. It then writes
`config/truth.json` and the README's progress table, commits with `truth.py`'s line appended, and pushes. `--check` does
all but commit. A change to `.md` files alone is committed at once.

Compiler warnings are reported, never errors: the original's defects (reads of uninitialized locals) are reproduced.

## Working under the gate

- Every change: `match.py UNIT --diff`, then `commit.py`. Header changes, type merges and renames are commits of their
  own.
- Working on a stand-in: an object's functions, their order and its data change one another through the compiler and
  nothing outside it does, so a new form can move any of them. Read the first difference against the source (a note that
  disagrees with `--diff` is wrong), read the original with `xdis.py`, and try forms with `tryv.py UNIT ADDR FILE`:
  variants separated by `====` lines, each standing for the function up to the next `// Address:`, each reported as
  MATCH, a compile error or its first difference.
- Renaming: the definition and every use; the next whole-tree run takes the name from the link. A rename in a header
  CSoundSystem reads can turn its thunks round: retune `DRIVE_TMP` ([The build drive](#the-build-drive)).
- Review the source against the original, not only the bytes: initialization, field widths, signedness, x87 precision,
  literals, argument forwarding, return use, call and vtable targets.

## Limits

- The gate proves bytes, not wording: plausibility is review, and the count of stand-ins is a floor.
- `.bss` has no content: a static's address is accepted, not proved. Code immediates equal to a function's address are
  not checked as relocations.
