# Building and checking

This document covers the toolchain, the flags each part of the tree is built with, the link, how the XBE is written,
and how `match.py` decides that a function matches. The last sections are about changing the tree without losing a
byte.

## Terms

These words are used throughout the documents.

- **Object.** One source file and the `.obj` it compiles to. The tree has one source file per object of the original
  link, as far as the XBE shows where objects begin and end.
- **Claim.** The `// Address: 0x...` comment directly above a function, saying which function of the XBE it is. Every
  claim is checked byte for byte.
- **The gate.** `match.py` run over the whole tree, together with `commit.py`, which refuses any change that loses a
  byte.
- **Stand-in.** Code that gives the original's bytes but that nobody would have written. Each one carries a mark saying
  why it's there ([The stand-ins](open.md#the-stand-ins)).
- **The fold.** The linker merges identical functions and keeps one copy. Which copy survives depends on a sort over
  every function it was given, so reproducing the original's choice takes more than the right code
  ([The fold](layout.md#the-fold)).
- **Waiting.** The compiler doesn't always emit a function where it's defined. A function that refers to something
  defined further down the file is held back and emitted at the end, in passes. This decides the order of functions
  inside an object ([Where bytes land](layout.md)).

## The retail XBE

Everything is checked against `default.xbe` from the USA disc, which sits in the disc image's XDVDFS partition at
0x18300000. It is 2,281,472 bytes, SHA-256 `fd19055756719893c466302809b433b785ecf5732df0441286f3f605f0f3ef9c`. Its
title id is `5345000a`, it was built on 28 January 2002, every section digest in it is valid, its 120 kernel imports go
through the thunk table at 0x1C3F60, and its entry point is `mainCRTStartup` at 0x148023. The PE path left in the
header is `D:\Jet2\Src\JetData\Jet2___Xbox_X_BOX_ReleasePresent\Jet2.exe`.

The game was linked against the 1.0.4134 libraries of the December 2001 XDK: XAPILIB, D3D8, DSOUND, XBOXKRNL, LIBCMT,
LIBCPMT and XGRAPHC. CRI's ADX library is linked into `.text`. MUSASHI has a section of its own, `MMATRIX`, as well as a
range of `.text`.

The sections, in order:

| Section | Contents |
| --- | --- |
| `.text` (0x11000 to 0x18CB30) | the game, ADX, XAPI, MUSASHI, the C runtime and math, then exception handlers (`.text$x`) and initializers (`.text$yc`, `.text$yd`) |
| `D3D`, `DSOUND`, `MMATRIX`, `XGRPH`, `XPP` | Direct3D, DirectSound, MUSASHI's matrix code, XGraphics, the USB stack |
| `.rdata` | constants, strings, vtables, and the exception tables (`.xdata$x`) |
| `.data` | initialized data, the initializer tables (`.CRT$X*`), and `.bss` as its zero tail |
| `DOLBY`, `$$XTIMAGE`, `$$XSIMAGE` | the DSP firmware and the title images |

Whether a range is code or data comes from the section classes in the link map.

The game is C++ built with exceptions (`/GX`) and vtables. There's no RTTI apart from what the STL brings with it.
`.CRT$XCU`, the table of dynamic initializers, has 50 entries in link order: 46 initializers from 40 game and MUSASHI
objects (six of them have two), then the USB stack's `mu.cpp`, D3D's `d3dbase.cpp` and two from DirectSound's
`heap.cpp`. That gives the link order of every object with a global constructor.

The XBE and the disc image are never modified or committed. The hashes the tools check them against are in
`config/project.json`.

## The compiler

Smilebit built the game with the compiler of XDK 4134, which isn't to hand. XDK 4361's (March 2002) is, and it produces
the same code. Its `xbox/bin/vc7` folder holds C/C++ 13.00.9254.1, a prerelease of Visual C++ 7.0 with files dated 19
February 2002, and linker 7.00.9290. `match.py` builds every object with it, against the 4361 headers and libraries.

The exact build of VC7 makes no difference to the code. Compilers 13.00.9210 (June 2001), 13.00.9254.1 and the retail
Visual Studio .NET 2002 compiler, 13.00.9466, give identical sections and relocations for the whole tree. They also
agree on 78 probe functions written to hit the corners: float-to-integer conversion, nested `try` with rethrow, every
kind of `switch`, 64-bit arithmetic, x87 and SSE `__asm`, intrinsics, multiple inheritance, bit-fields and `fmod`.

Comparisons like this one compare sections and relocations rather than whole files, because the COFF timestamp always
differs. The only section that differs between compiler builds is `.debug$S`, which holds the version digits and debug
offsets.

Each object file records the build of the compiler that made it in its `@comp.id` symbol. XDK 4361's `xapilib.lib` and
`d3d8.lib` say 0x2426 (build 9254). CRI's SDK 1.13 library, `cri_adxx.lib`, says 0x24fa (9466), and the game's older
revision of CRI's code still matches under 9254.1.

The compiler is a 32-bit Windows program and runs natively on Windows 11. On Linux it would need Wine, which is
untested.

## Flags

The game's C++ is built with `/Ogityb1 /GF /GX /Gy`, and C with `/O1giy /Gy` (`flags_cpp` and `flags_c` in
`config/project.json`). There's no `/GL`, so there's no link-time code generation, and a function's code depends only
on its own object.

Each choice shows in the image:

- **`/GF`** puts pooled string literals in read-only `.rdata`. `char d[] = "X:\\"` in CLensFlare only matches as the
  immediate store that `/GF` produces.
- **`/Ob1`** expands only functions declared `inline` or defined inside their class. 0x55A80 (CCharacterSelect)
  contains an inlined constructor, which `/Ob0` would never produce: under `/Ob0` an `inline` function is emitted as a
  COMDAT and called, and even `__forceinline` is ignored. A plain function is never expanded under `/Ob1`, so it never
  needs `__declspec(noinline)`, and two functions in separate objects can't be explained away as one `inline` helper.
- **`/Gy`** gives every function a section of its own. It changes no bytes, only where functions land. Without it, an
  object's functions share one section in source order, and the compiler emits each scalar deleting destructor
  (`??_G`) together with its vtable, right behind the first function that stores that vtable. In the image, 63 of the
  310 `??_G` functions don't follow such a function: `??_GCActRoot` at 0x131D0, for example, would have to sit ahead of
  0x12C10.

A unit can set its own flags with `// CompileFlags:` in its first 20 lines. The line replaces the whole set, so it has
to repeat `/Gy`.

Structure packing is 4 in the game and 8 in MUSASHI. The game's project adds `/Zp4` (`flags_game`) to every C and C++
unit under `src/JSRF`, whatever `// CompileFlags:` says, and without it 457 objects change. MUSASHI isn't built with
`/Zp4`: CStreamSound keeps 8-byte members on 8-byte boundaries beside the 4-byte packed LockRegion, so the
`#pragma pack(push, 4)` around its stream and file structures is the library's own.

No global flag is missing. `match.py --all-claims --extra-flags FLAG` adds one flag to every unit and checks every
claim (run it from PowerShell, or with `MSYS_NO_PATHCONV=1`, because Git Bash turns `/G5` into a path). Every extra
flag breaks matching functions: `/Os` breaks 5,283, `/G5` 4,582, `/Oa` 2,393, `/Ow` 1,799, `/Op` 757, `/Ob2` 53 and
`/J` 28. `/G6`, `/G7` and `/GB` give identical objects, because the default already is the blended model. `/Ow` happens
to give one function, 0x154C30, its register choice, but it breaks 24 other claims of the same object, so it was not
that object's flag.

Some objects have flags of their own:

- **`/Ob2` in four game units.** `/Ob2` lets the compiler expand any function it likes, inline or not. Progress's
  `??_G` at 0x4A6C0 matches only with it; CLensFlare, LightStack and FixedLightDirections, which lie beside it, build
  with the project's flags. ScatterEffect expands an empty destructor into `??_G` and still
  keeps the destructor's own copy in the object (0xC2470), which only happens under `/Ob2`. FRNG's constructor is
  expanded into the initializer of its global, which then folds into zero storage
  ([`.bss` and commons](layout.md#bss-and-commons)). PlayerHelpers is the fourth. A game is normally built with one
  set of flags for the whole project, so each of these four carries a stand-in mark until something explains it.
- **`/Ob2` in 16 MUSASHI units:** InputManagerFactory and the input, sound and stream objects from DeviceObject on.
  Under `/Ob2` a plain destructor is expanded inside the scalar deleting destructor and leaves no copy of its own.
  CInputTracker, CGamepad, CWindowedStream, CInputClassFactory, SoundSystemFactory and StreamFactory need exactly that
  for their function order, and 0x1734B0 is a function whose own bytes match only under `/Ob2`. These units are whole components of MUSASHI (input, sound, streams, events, threads and
  their factories). MUSASHI reads as a set of libraries, one per component, each with its own flags, so these units
  carry no mark.
- **`/GX` in MUSASHI's graphics code** (0x14B7A0 to 0x15FAEF). This code has no exception frames, but without `/GX` 18
  claims in MGameGL, DeviceLights and CDrawBuffer break: `/GX` keeps a destructor from being expanded and keeps the
  null test after a `new` from being threaded. CurveFactory.cpp is the exception. It is built without `/GX`, because
  its creator functions don't guard a `new` whose constructor lives in another object, and it carries a mark because
  the rest of its component uses `/GX`.
- **The libraries.** D3D is built with `/Ogityb1 /GF /GX /Gz /Gy`, XAPI and USB with `/O1giy /Gz /Gy`, and the C
  runtime with `/O1giy` plus `/Ob0` to `/Ob2`, `/GF`, `/GX` and `/Gz` set per file. CRI's 48 `.c` files use `/O2 /Gy`
  or `/O2 /Ob0 /Gy`. Nearly every library object has one COMDAT per function. Library code goes into named sections
  (`D3D`, `DSOUND`, `XGRPH`, `.XPPCODE`, `.XPPCINIT`), and those objects carry linker directives of their own, such as
  `/merge:D3D_RD=D3D` and `/section:D3D,ERW`, from the `segments.h` in each library folder. That is where the XBE's
  `D3D`, `DSOUND`, `XGRPH` and `XPP` sections come from.

`// Pch: HEADER` in a unit's first 20 lines builds it the way a library with a precompiled header is built: HEADER
first with `/Yc`, then the unit with `/Yu`. D3D's `globals.cpp` and `vshader.cpp` are built this way, as the XDK's own
objects show. What that does to uninitialized data is in [`.bss` and commons](layout.md#bss-and-commons).

## The build drive

The compiler's front end keeps some internal lists in the order of its heap, and the lengths of the paths it sees
shift that order. The paths that count are the compiler's own, the include path, the source path (and whether it is
relative), the working directory and TMP. CSoundSystem's two groups of adjustor thunks come out in the original's order
or the other way round depending on those lengths alone. The drive letter, the environment block and the output path
make no difference.

So `match.py` compiles every unit from a drive letter mapped onto `<BUILD>/drive` (`match.build_drive`: `subst` on
Windows, a `dosdevices` link under Wine, which is untested). The drive holds the junctions `src` and `local` (which
points at `<LOCAL>`), the TMP folder `DRIVE_TMP` and the precompiled headers, so every path the compiler sees has the
same length in every checkout. Units of another tree (`match.py --src`) are compiled from their real paths.

The declarations a unit reads move the heap too, right down to the lengths of names: renaming one member in the input
manager's header is enough to flip the thunks. The TMP name is the one free setting. Good lengths come in runs of about
sixteen, and a rename shifts the runs. It's currently `'temporary-files-in-order-of-source' + '-' * 55`, 89
characters, in the middle of the run from 82 to 97 that the headers give as they stand. After a rename
in a header that CSoundSystem reads, set `match.DRIVE_TMP` to n characters for a range of n and run `match.py
MUSASHI/CSoundSystem.cpp` for each. A length is good when that reports `"nonmatch": 0` and `"units_disordered": 0`;
take one from the middle of a run. The object cache is keyed on the name, so a new length rebuilds every unit, and the
next whole-tree run shows whether any other unit cares.

The 2002 executables are 32-bit and have no manifest, so Windows runs them under UAC file virtualization. Its driver
(`luafv.sys`, pool tag `Luaf`) keeps what it allocates for each compile, about 2 GB of paged pool over a day of builds.
Setup writes an external `asInvoker` manifest beside each executable, which leaves the executables themselves
untouched. CL's uniquely named temporary files also grow the filter manager's name cache (`FMfn`) for whatever folder
TMP points at, which is why `DRIVE_TMP` lives under `<LOCAL>/build`, inside the Defender exclusion.

## Setup

`.local/` holds everything that isn't committed: the extracted XBE, the compiler, downloads and build output. The tools
run from the repository root with the project's Python, `.local/venv-win/Scripts/python.exe` (3.10 or later, with
`capstone==5.0.6`). A worktree shares the main checkout's `.local` through `JSRF_LOCAL` and builds in
`<LOCAL>/build/wt-<folder name>`.

`tools/build.ps1` does the whole job. It creates the venv, copies `default.xbe` off the user's disc image (`-Iso`,
through `tools/disc.py`), copies XDK 4361's `vc7`, `include` and `lib` into `.local/xdk/4361` (`-Xdk`) and the
assembler into `.local/tools/masm` (`-Masm`), checks all three against the SHA-256 hashes pinned in
`config/project.json` (`cl_sha256` and `ml_sha256` for the compiler and assembler), and writes the manifests. Then it runs `match.py` over the whole tree (the output goes to `<LOCAL>/build/match.log`), writes
`<LOCAL>/build/default.xbe` with `xbewrite.py` and compares its SHA-256 with the retail XBE's. `-SetupOnly` stops before
the build. The tests are in `tests/run_tests.py`.

## Assembly

The `.asm` files under `src/` are translation units like the `.cpp` files. `match.py` assembles them with `ml /c /coff
/Cx` and checks them the same way, with the claims written after `;` (`; Address:`, `; Status:`, `; Symbol:`, `;
CompileFlags:`). The XDK has no assembler of its own. The one used is Macro Assembler 6.15.8803, the `ml.exe` of the
Visual C++ 6.0 Processor Pack, kept in `.local/tools/masm` (a copy next to the compiler takes precedence). Every byte of
every assembly claim equals the XBE, and that is the evidence it matches the assembler the 4134 libraries were built
with.

- The C runtime's files include `src/XDK/CRT/crtasm.inc`. Its `.model flat, C` turns `_alldiv` into `__alldiv`, and a
  `proc` with parameters gets an ebp prologue unless `option prologue:none` turns it off. Labels inside a `proc` are
  local, and `::` exports one.
- The XDK linker has no `/alternatename`, so a second name for one body is an `ALIAS` in `src/JSRF/aliases.asm`
  (`EXTERNDEF target:NEAR`, then `ALIAS <name> = <target>`).
- Code that was assembly in the original is a MASM unit here, never `__asm` inside C.

## The link

A whole-tree `match.py` compiles every unit. Then `build` in `tools/link.py` makes a library out of each component's
objects and links the game's objects against them, the way the original was linked. The output goes to
`<LOCAL>/build/truth`: `t.exe`, `t.map`, `t.rsp`, the libraries, `link.log` and `unresolved.txt`. The command line is:

```text
/nologo /machine:i386 /subsystem:xbox /nodefaultlib /incremental:no /opt:ref /filealign:32 /merge:.CRT=.data
/stub:<sized DOS stub> /out:t.exe /map:t.map
pull.obj  <D3D's encoding tables>  <the game's objects in order>
cri.lib xapilib.lib d3d8.lib dsound.lib xgraphics.lib xboxkrnl.lib sse.lib musashi.lib libcmt.lib libcpmt.lib uuid.lib
```

### The libraries and the search

The libraries follow the source folders. `src/CRI` is cri.lib. `src/XDK/Xapi`, `Usb` and `Xpp` are xapilib, `D3D` is
d3d8, `DSound` dsound, `XGraphics` xgraphics, `src/MUSASHI` musashi, `Uuid` uuid, and `src/XDK/CRT` is libcmt, except
for xstring, which is the one member of libcpmt. `xboxkrnl.lib` is the XDK's own. `link.libraries` builds the rest
with Lib.Exe.

Link.Exe searches libraries like this:

- Every object on the command line is loaded before any library.
- The linker keeps one list of external names, in the order it first meets them. Each object of the command line comes
  in turn, with its symbol table in order. Then comes the default entry point: no `/entry` is given, so
  `mainCRTStartup` stands behind the command line's names. Then come the names of each member as it is loaded.
- Each library in turn walks that list from the start, including names added during the walk, and loads the member
  that defines each name still undefined.
- Rounds over the libraries repeat until one round loads nothing.

A model of this rule reproduces the loads of a real `/verbose` link in their order. The image lies in the order its
members were loaded, so it shows the original's search: CRI, XAPI, D3D, DSound, the kernel, MUSASHI, the runtime, the
C++ library and uuid, then a second round that brought in XAPI's rect and process, XGraphics, the kernel's RtlUnwind
and KeBugCheck, SseHelpers and the runtime's ehprolog. `_EH_prolog` closes `.text` because its first caller is the C++
library's xstring, which is searched behind the runtime, so only the second round finds the name undefined. SseHelpers
lies behind the runtime although MUSASHI's own members call it, so it was a library of its own named ahead of
MUSASHI's (`sse.lib` here).

Where code calls a kernel function without `dllimport`, the linker writes a `jmp [__imp_X]` (`FF 25`) into `.text` at
the point where it loads that import from `xboxkrnl.lib`. Five of them come out behind DSOUND's code and ahead of
MUSASHI's, and RtlUnwind's ahead of SseHelpers, as in the image.

### The pull object

Which member a library loads first depends on the order the objects named things, and the order the original's objects
named things isn't the tree's. `link.pull_object` writes an object with no sections and one `EXTERN` line per name, and
puts it first on the command line. It names the kernel imports in the order of `config/kernel_imports.txt` (the order
of the import table), then one name of every library member in the order the image has the members (`link.order`).
Each library's turn then loads its members in that order, and the object keeps nothing alive. A member that the image
has behind a library searched later belongs to the second round and is left to the search, which finds it as the
original's did; so are the imports from RtlUnwind on. The pull object stands for the list of names the original's
objects gave the linker, which is open ([The release link](open.md#the-release-link)).

### Order and placement

- **One order for every section.** An object's code, `.rdata`, `.data`, `.bss` and `.CRT$XCU` entries all follow the
  same object order. `link.order` places each object by the middle one of its claimed addresses (its lowest can be a
  folded body far away), leaving out 0x186BA0 to 0x18CB30 (`.text$x` to `.text$yd`), which lands behind all of
  `.text`. A dozen special cases give their reasons in comments. A data-only object (`data_*.cpp`) follows the object
  whose data comes before it. A game object holding only what the image discards (the game's `fold_*` and `unwind_*`
  units) names the object it goes in front of with `// LinkBefore: UNIT`; a library member includes its own as a
  header. The game's objects go on the command line in this order, and the libraries' members into the pull object.
- **Library objects lie in the order the original's linker loaded them,** so one library's objects can sit among
  another's. The USB stack is placed by three things: its `.bss`, xapitls' words (which lie between xid and usbd in
  `.bss` and between launch and xapiinit in `.rdata`), and mu's initializer, which comes ahead of d3dbase's in
  `.CRT$XCU`. Where objects go doesn't change the order of the sections themselves: with the USB objects ahead of
  D3D, the sections still come out `D3D`, `DSOUND`, `MMATRIX`, `XGRPH`, `XPP`.
- **`/OPT:REF` with its default folding.** The original was linked with `/OPT:REF`: every one of the 5,827 game and
  MUSASHI functions in the image is referenced from outside itself, and of the library functions only six aren't (the
  entry point, and code from assembly or outside COMDATs). Folding was on too, because the image has one plain
  `ret` where the compile has 41 functions with that body. An explicit `/OPT:ICF` would be wrong, since it also folds
  identical exception tables and leaves 469 `FuncInfo` records where the original has 654. `rint` (0x14C690) and
  `ROUND` (0x154C10) are the same two instructions but stay apart, because rint's `ALIGN 16` filler counts as part of
  its body. Which copy of a folded function survives is in [The fold](layout.md#the-fold).
- **`/subsystem:xbox`** keeps only the import thunks (`.idata$5`) in `.rdata` and starts each section on a 0x20
  boundary (`.text` ends at 0x18CB30 and `D3D` starts at 0x18CB40), as the original does. It ignores `/base`, so
  `rebase()` applies the relocations itself to move the image and its map to 0x10000, as the Xbox image builder does.
  The DOS stub is sized by linking twice, so that the headers end at 0x1000 and every section lands where the XBE has
  it.
- **`.tls` is discardable.** xapilib's xapitls.obj carries `/SECTION:.tls,D` among its linker directives, written in
  `xapitls.c` as a `#pragma comment(linker, ...)`. The linker lays out code sections first, then data, then what is
  discardable, each class in the order its sections were first seen, so `.tls` lies behind `DOLBY` and `INIT` whichever
  object brings thread data first. The image builder keeps the block's size in the TLS directory and leaves the section
  out of the XBE.
- **The DSP programs** are DSP56300 assembly in the tree. `epdsp.cpp` defines the Dolby encoder's eight tables (the
  super executive, the loader and the six programs) in `DOLBY`, ahead of the encoder's configuration, as the 4361
  library's epdsp.obj holds them, and `gpdsp.cpp` defines the global processor's `DefaultExec`. Each table includes its
  words between its braces from `NAME.h`. A unit with `// Include: dsp` in its first 20 lines has those files made by
  the build: `tools/dsp56k.py` assembles `NAME.asm`, which lies beside the unit, into the folder `dsp` of the build
  drive, and that unit's compile gets the folder as an include directory. The sources are no units of their own; what
  several of them share is in `.inc` files beside them, which they `include`. The compiler aligns each table on 8
  bytes.
- **Duplicate definitions are errors.** There is no `/force`. If a name is left undefined, a stub object gives it a
  dword so the link can finish; `truth.py` reports it and `commit.py` refuses it.

## Writing the XBE

`python tools/xbewrite.py --from <BUILD>/truth/t.exe --out OUT.xbe` writes the XBE from the linked sections, and its
SHA-256 equals the original's. The header comes from the section table and from `config/xbe.json` (`--extract` writes
that file from the pinned XBE, leaving out the signature, keys and art). Anything source can't produce is read from the
user's own `default.xbe` at build time and never committed: the RSA signature, the certificate keys, the logo bitmap,
`$$XTIMAGE` and `$$XSIMAGE`. A section's raw size is its contents without trailing zeros, rounded to whole words, and
its SHA-1 digest is computed. `--check` rebuilds the XBE from its own sections and confirms the result is
byte-identical (this is also a test).

To read the original, use `tools/xdis.py 0xADDR`, and the last link's map, `<LOCAL>/build/truth/t.map` (`link.Map`
gives the name and object at each address).

## Claims

- There is one `.cpp`, `.c` or `.asm` per original object, under `src/<Module>/` (`JSRF`, `MUSASHI`, `XDK`, `CRI`).
  Every function definition has `// Address: 0x0007BC10` directly above it, and within the next three lines a status:
  `// Status: matching` (checked on every run), `nonmatching` (believed equivalent, bytes differ, with a comment saying
  where) or `unimplemented` (a stub).
- `// Quality: stand-in (why)` after the status marks a matching function written in a form nobody would have written:
  a forced `volatile` read, `x ? x : x`, an empty arm, a `#pragma` around one function. `// Layout: stand-in (why)`
  marks something that exists only to put bytes in place: an unused member, a data unit that pins an order, a padding
  macro, a game unit with flags of its own. Hardware `volatile`, interlocked reference counts and assembly the compiler
  can't emit are real code, not stand-ins. `truth.py --standins` lists every mark, and the kinds are described in
  [The stand-ins](open.md#the-stand-ins).
- `// Symbol: <decorated name>` names a function the map can't name: one the compiler writes with no definition in the
  source, or one whose body the linker keeps in another object's copy. Action.cpp's three (`CActBase::DrawListDefault`,
  `Exec0Default` and `CDrawBase`'s scalar deleting destructor) are of the second kind.
- An `// Address:` with no status under it, at 0x18CB40 or above, is a data definition. It is checked by content,
  whether or not any code reaches it, and reported as `data_match`, `data_nonmatch`, `data_absent` (the object has no
  storage for it) or `data_common` (a tentative definition the linker allocates).
- Names live only in the source. A claimed function's name is the map's symbol for the unit's own object at the claimed
  address. Where the linker kept one copy of identical functions of one object, the definition under the claim picks the
  name. A run over some of the units reads the last whole-tree map, and a unit the map doesn't know yet is named by its
  definition. Each row of the report says where its name came from: `pin`, `map` or `source`.

## What match.py checks

For each claim, `match.py` compares our bytes with the XBE's at the claimed address, byte for byte, except for
relocated dwords (`DIR32`, `REL32`). Each relocation has to point at the same thing as the original operand, checked
in this order:

1. a claimed function of the same object: its claimed address plus the addend;
2. a symbol in a section whose base this claim has already pinned: base plus value plus addend. Where that disagrees,
   the original target holds identical code and our symbol is unclaimed, it's accepted as a fold, with a note;
3. an absolute runtime symbol (`__tls_array` is 4, `__except_list` is 0);
4. an undefined external: the address the map gives its decorated name;
5. any other symbol of the object: checked recursively by content at the address the operand implies. This covers
   literals, initialized data, vtables slot by slot, `.text$x` handlers, `.xdata$x` unwind data, funclets, jump tables,
   initializers and finalizers. The first such reference pins that section's base for the rest of the claim;
6. file-local `.bss`: accepted with a note when the operand lies inside the image.

A `SECREL` fixup (from `__declspec(thread)`, such as `__ptd_cur`) has to land in `.tls`, inside the XBE's 12-byte
zero-filled TLS block, with one base for all references and no content of ours.

The check also runs the other way. Where the original relocates a dword and our object doesn't, for example a
hard-coded `(const XVtbl *)0x001E3828`, the claim fails, because it wouldn't survive a relink. The XBE has no relocation
table, so `AddressEvidence` works out the original's relocations from what the map has at the value, never from the
value alone:

- a vtable's address (`??_7`) is always an address;
- in code, a value that points into the image outside code, at the start of a data symbol, is an address, unless the
  instruction is a bitwise one (`test`, `and`, `or` and so on) or the value has at most two bits set;
- in data that is checked by content, an aligned dword holding the start of a data symbol other than a string literal
  is an address.

Function addresses as code immediates aren't inferred, because constants such as 0x40300 coincide with function
entries. Tables whose numbers equal addresses by coincidence (the graffiti texture sizes, the DSP's default program)
are listed in `config/false-references.tsv`, as single `from to reason` rows or whole `LO-HI * reason` ranges. Listed
dwords are still compared, and a whole-tree run names any row that no longer keeps anything from failing. A missing
relocation is fixed with a real symbol: an `extern` table defined where the original has it, or a class with virtual
methods in slot order so that the compiler emits the vtable. `match.py` then checks the vtable slot by slot, and each
slot has to resolve to a claim, a name in the map, or an unclaimed definition checked by content. A call through a
hand-made vtable struct (`p->vtbl->Slot(p, ...)`) is written as the member call it was (`p->Slot(...)`), which gives the
same code.

Code the compiler writes itself and a claim reaches, such as exception funclets in `.text$x` and dynamic initializers
and finalizers, is checked by content like any other symbol. The report lists each such body under `verified_code`,
with its original address and the length compared. Generated functions carry no claim of their own in the source.

Trailing `int3` and `nop` padding, and the alignment forms of `lea` and `mov` that VC7 uses, are ignored. A function
shorter than the original fails, and real code after it that no checked symbol covers gets a note. Weak externals (a
vector deleting destructor aliasing the scalar one) are followed to their alternate.

Each claim ends as `match`, `nonmatch` (with its first difference; `--diff` adds a side-by-side listing) or `error`
(it doesn't compile, there's no function for the claim, or the function is claimed twice). A `nonmatching` claim is
reported as `skipped` but still shows its first difference, or "now matches" when it does; `--all-claims` checks it
fully. `--unit-report UNIT` prints a line per claim. The totals include `units_disordered`, `functions_disordered` (a
unit's functions minus its longest run in ascending original address, per section name) and `data_units_disordered`. A
whole-tree run writes `<LOCAL>/build/verify/match/report.json`, which `truth.py` reads, and a run over some units
writes `report-partial.json` and leaves `report.json` alone. Rows are sorted by address, then name. The report carries
`coverage_format` and `xbe_sha256`, and each matching claim lists its `coverage`, the code and data ranges actually
compared, plus the `.bss` declarations it saw, which prove neither content nor layout. Failed and nonmatching claims
list no ranges. `--notes` prints the notes behind each match (folds, unchecked static storage, continuations), `--out`
and `--json` choose the build folder and report path, and `--map` names claims from a given link map without linking,
which is what the test trees use. The exit status is 0 when `nonmatch`, `error` and `units_failed` are all zero and,
with `--compose`, the image equals the original.

Two things to know when reading a result. A wrong float literal doesn't show as an instruction difference: it shows as
an original range that "is not backed by the image", because the literal's address is checked by content. And the
first difference `match.py` prints lists relocation mismatches first, so it isn't always the earliest differing byte;
the side-by-side `--diff` is.

The fixtures in `tests/match/` (overloads, folded copies, exception handling, relocations, assembly) each come with the
map lines they need, and `tests/verify_match.py` runs them. The relocation fixture shows the same store matching
through a symbol and failing as an integer.

## The gate and committing

The tree passes when `match.py --compose PATH` reports no nonmatch, error or failed unit and prints `compose: ...
equals the original XBE`. `--compose` writes the original image with every matched function's compiled bytes put in
its place (relocated dwords keep the checked values), so nothing outside the checked bytes is touched. The image linked
from our objects alone is `truth.py`'s. Its headline is the share of the XBE's nonzero section bytes, leaving out the
embedded images, that sit at the right address, and it's 100%.

`python tools/commit.py "message"` takes a commit lock shared by every checkout and rebases onto `origin/main`,
stopping if origin changed the same lines. Then it runs the gate, the tests and `truth.py --both`, and refuses if any of
these happens:

- a `NONMATCH` or `ERROR` row, or a compile error;
- a composed image that differs from the original;
- a failing test or an undefined name;
- a steady row of `truth.py` worse than in `config/truth.json` (the last commit's numbers). The rows are bytes at their
  address, folded functions kept somewhere other than the original's copy, objects finished, functions that match, open
  functions and those of the wrong size, functions out of order, the three counts of stand-ins, types defined more than
  once, symbols defined twice, and globals stored at several addresses.

A trade that's right goes through with `--worse "why"`, and the reason is carried into the message. On success it
writes `config/truth.json` and the README's progress table, commits with `truth.py`'s summary line appended, and
pushes. `--check` does everything except commit. A change to `.md` files alone is committed straight away.

Compiler warnings are reported but never treated as errors. The original has its own defects, such as reads of
uninitialized locals, and matching source reproduces them. A warning is only worth fixing when the fix leaves the code
the same.

## Changing the tree

- For every change, run `match.py UNIT --diff`, then `commit.py`. Header changes, type merges and renames go in commits
  of their own.
- An object's functions, their order and its data all affect one another through the compiler, and nothing outside the
  object does. So a new form of one function can move any of them. Read the first difference against the source (a
  comment that disagrees with `--diff` is wrong), read the original with `xdis.py`, and try forms with `tryv.py UNIT
  ADDR FILE`. The file holds variants separated by `====` lines, each standing for the function up to the next
  `// Address:`, and each is reported as MATCH, a compile error or its first difference.
- To rename something, change the definition and every use; the next whole-tree run takes the new name from the link.
  A rename in a header CSoundSystem reads can turn its thunks round, in which case retune `DRIVE_TMP`
  ([The build drive](#the-build-drive)).
- Review the source against the original, not only the bytes: initialization, field widths, signedness, x87 precision,
  literals, how arguments are forwarded, whether a return value is used, and call and vtable targets.

When a change leaves an object unfinished, work through it in this order: whether it really is one object, then the
order of its functions, then the functions that don't match (those of the wrong size first), then its data.

- **One object or two.** The signs are in [Object boundaries](layout.md#object-boundaries). Splitting or joining a cut
  that isn't proven, while every claim still matches, is the test, and joining changes no byte. Two files are one
  object when functions of both push the same exception handler block, because the linker folds those blocks only
  inside an object. A table that then lands ahead of the object's strings was a `static const` inside the function
  that reads it.
- **Order.** Find a function that came out late and look at what it refers to that is defined behind it. If no order
  of the existing definitions gives the original's, the source needs a change of structure
  ([Reading an object's order](layout.md#reading-an-objects-order)). A unit with open functions can refuse the right
  order, because bytes move with definitions, so order and bodies are then one problem. Library units follow the order
  of the library's own file.
- **A function that doesn't match.** Check its comment against the diff, because comments go stale and the diff
  doesn't. If anything still differs once registers and stack slots are ignored, the source is wrong at that point,
  not unlucky. Then find the symptom in [How the compiler decides the bytes](compiler.md): two values in each other's
  registers is register assignment, a block or a return in another place is block layout, frame size or slot order is
  the slot rule, `[a+b]` against `[b+a]` is operand order, and a caller's registers come from what the callee really
  uses, so an open callee in the same unit comes first. When a function matches, its comment goes, and whatever solved
  it is tried at once on every other function with the same symptom.
- **Data.** Watch how far each symbol sits from its original address. A shift that changes for one symbol and comes
  back is one misplaced definition; a shift that stays means bytes are missing or added there. Definitions stand in
  address order within a unit, a table of 0x40 bytes or more at an address not divisible by 8 is two objects, and a
  zero run inside `.data` is padding or the tail of a larger table. Data between two objects, or first addressed by
  another unit's code, belongs elsewhere. In `.bss`, only an explicit zero (`= 0`, `= { 0 }`) keeps definition order,
  since a plain definition goes by a hash of its name. A `data_absent` definition has no storage in its object, so it
  is defined where the original's object has it. All of this is in [Where bytes land](layout.md).

## Limits

- The gate proves bytes, not wording. Whether code is plausible is a matter of review, and the count of stand-ins is a
  lower bound.
- `.bss` has no content, so a static's address is accepted but not proved. Code immediates that equal a function's
  address aren't checked as relocations.
