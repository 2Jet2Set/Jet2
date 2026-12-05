# What is open

The linked image is the original byte for byte. What's still open is how the tree gets there: a few things in the
link that are ours rather than the original's, the stand-ins, the two DSP programs, the library files checked against
the libraries' own objects, two CRI functions under the wrong name, and some files.

## The release link

The tree links the way the original did: the game's objects against one library per component, with no `/force`,
`/include` or `/entry` ([The link](building.md#the-link)). Five things in that link are still ours.

1. **The pull object.** It hands the linker the order in which the original's objects named things, which the image
   shows only as the order of the loaded members. Without it, 218 of the 355 library objects load in the image's
   order. The rest wait on things the tree doesn't yet say the way the original did:
   - Functions credited to the object that keeps a folded twin. ADXT_GetStat
     ([Two CRI functions under the wrong name](#two-cri-functions-under-the-wrong-name)) is defined in adx_stmc.c, so
     the game's calls of it pull adx_stmc in ahead of its place.
   - The order of MUSASHI's members inside each component. MUSASHI looks like one library per component of its own
     (math, graphics, curves, input, sound, streams, events, threads), each with its factory first. Only SseHelpers is
     split off so far.
   - Members that nothing references: `src/CRI/lsc_held.c` and `src/XDK/Xapi/compstr.c`, and the members that hold
     only unused functions (XAPI's lcompat, and the runtime's vswprint, vsnprint, wcsicmp, wcscat, towlower and
     iswctype). These stand by `// LinkBefore:` at places inside their library's run that were chosen for the fold.
2. **CRI's and XAPI's commons,** each library's in one object (`src/CRI/data_00269A40.asm`,
   `src/XDK/Usb/data_0027DBC0.asm`). They should be tentative definitions in the members that own them, the way the
   runtime's are written ([`.bss` and commons](layout.md#bss-and-commons)). CRI's SDK library gives their names and
   owners. The USB stack's two belong to pool and ohcd, which are C in the library and C++ here, as are the other six
   files of the OHCI driver. Two words of XAPI's run (0x27DCD0 and 0x27DCE4) have no known owner. A library's commons
   have to move to their members all at once, because a member's commons are laid out where that member is read, so a
   single object holding the rest can't stand in the right place for all of them. CRI's owners load in the order the
   run needs (adx_tlk first, adx_xpnd last), and the compiler orders a member's commons by their names alone, so
   adx_mwin's come out in the SDK object's order from the tree's source. The image has that order in every member but
   two: adx_mwin's eight thread words and adxf_ini's `adxf_flno` lie elsewhere, so some of their names in the game's
   revision aren't the SDK's.
3. **D3D's encoding tables** (`src/XDK/D3D/data_001C4160.cpp`) stand on the command line, because they open `.rdata`
   ahead of the game's constants. The other data-only units of D3D and the runtime (`data_0019E228.cpp` and
   `src/XDK/CRT/data_002653C4.c`) are library members on their own. All three belong in objects that aren't known yet.
4. **The order of the game's objects** comes from their claimed addresses (`link.order` takes an object's middle
   function, with special cases for the USB stack, the matrix library and the data units). A project file would have
   it as a written list.
5. **`sse.lib`** is the tree's name for the library SseHelpers came from.

## The stand-ins

`python tools/truth.py` counts the stand-ins in three rows, each with a target of zero, and `--standins` lists every one
with its file, line and reason.

- **Fakematched functions:** `// Quality: stand-in` marks on functions that match only through a form nobody wrote.
- **Fake files steering the linker:** the `fold_*` and `unwind_*` files (212 fold files and 5 unwind files).
- **Other fake layout:** `// Layout: stand-in` marks on anything else that only puts bytes in place.

### Fold and unwind files

These are build scaffolding standing in for functions Smilebit compiled but never called. Each `fold_<object>.cpp` of
the game holds unused functions linked ahead of its object, so that the linker's sort of identical functions keeps the
original's copy ([The fold](layout.md#the-fold)). A library member includes its own as `fold_<object>.h`, and
`XDK/DSound/fold_i3dl2.h` does the same inside `DSOUND`. The `unwind_*` files do the same for exception handler blocks
([Exception handler blocks](layout.md#exception-handler-blocks)).

The original's array held what the image can't show: the unused functions of every library member the link pulled
in, and the unreferenced out-of-line copies of the game's and MUSASHI's inline helpers. The files shrink only as such
real functions are found. For CRI, its SDK library names candidates ([CRI's own library](#cris-own-library)). For the
XDK's libraries, the 4361 members of libcpmt's string (43 unused functions), ieeemisc and winsig haven't been checked.

### Forms that cost a fold re-solve

Several stand-ins have a more natural form that adds one function to the linker's sort:

- InterpolateEntries in MeshLists (0x15D1C0) reads the vertex buffer's vtable through a view before clearing `data`,
  which no form of a method call does. A helper that takes the buffer and makes the call, as `copyBlockBack` beside it
  does, gives the same bytes but emits a COMDAT of its own.
- mw_rna.c's E1205 is held behind the version string for mwRnaFlush, and lsc.c's E0004 for LSC_EntryFname, two
  functions the link dropped. svm.c's unread buffer belongs to SVM_ItoA, dropped the same way.

One entry more changes the kept copy of many sets of twins, and no single fold stand-in removed in its place restores
them all, so each of these needs the fold solved again.

### Views, casts and written-out headers

Most of the marks are about types rather than code. The code's bytes are right, but it reaches a member through a cast
to a view struct, a raw byte offset or a float zeroed as a DWORD, because the class the original used isn't written
yet. The files that reach the file manager's, the stage managers' or the player's members this way, and the menus cast
to `CCharacterGrid`, are the largest groups. Each one goes when the real class is written and the code compiles the
same through it. A cast made only to call a member whose body ignores `this` goes when the caller's class declares the
member itself and aliases.asm names the body the fold kept, as `CGraffitiMenu::PlayMenuSound` does.

The library units, and some of the game's files, write out types, macros, prototypes and constants of the SDK's
headers, or of their library's own, in the file. In the game and MUSASHI, d3d8.h's state setters are also expanded by
hand into their dirty flags and state array ([Files](#files)). These go when the unit compiles the same with the real
header included.

### Forced inlining

A helper that gives the bytes as plain `inline` is declared that way. The ones marked `__forceinline` don't, and no
habit of the game explains forcing, so the original was likely a macro, a loop, or the body written out in a shape not
yet found ([Macros and inline helpers](smilebit.md#macros-and-inline-helpers)). A macro is ruled out where the helper's
out-of-line copy counts in the fold: CBatchBuffer's `SetTexture` written as a macro gives the function's bytes, but
the missing COMDAT moves the keepers of the whole image, so the original had an inline function there. `copyBlockBack` is one of 16 `static
__forceinline` helpers. MUSASHI's wrappers of the 3D sound calls are forced where the SDK's `dsound.h` has `__inline`.
`__declspec(noinline)` keeps one call each in cri_cvfs.c (`toUpperStr`) and in D3D's mphal.cpp.

### Flags of one unit

A game project is built with one set of flags, so each JSRF unit built with `/Ob2` is marked, and so is MUSASHI's
CurveFactory.cpp, built without `/GX`. A helper declared `inline`, or whatever real form its inlining stands for, may let
a unit build with the same flags as the rest.

### `volatile` that is no hardware

Each one forces a reread, a stack home or an early load. Matched code gets the same effects in natural ways, which
point at the real forms:

- a struct inside the object reached through a pointer (CRI's `ADXB_DEC`, 0x142A40 and 0x142BA0: a field read through
  the pointer and again through the parent counts as two values);
- a small function expanded in place whose result keeps a stack home (`mwRnaGetTransSw`). Several of CRI's
  `volatile`s have this as their real form: helpers the image lacks because they're expanded everywhere, written as
  static functions and called;
- a use the image doesn't show that keeps a parameter in its home slot (dead code, a debug block, identical arms, as in
  RtlCreateHeap);
- a member read twice, or through two struct types (0x16E040);
- a separate local or statement that renumbers the temporaries (CCarGroup's `readFloat`).

The flags of 0x30F20 and ParsePlayerDat are read ahead of a test and cleared in one arm. A small test function gives
the original's code with `old = flags; if (c) { flags = old & ~4; flags |= 4; } else { flags = old; }`, but what a
person wrote that amounts to this isn't known. A setter macro that clears in both arms leaves the clear in the `else`.

### Identical arms behind an invented test

0x12CB40, 0x12D120, 0x12D6C0 and 0x34830 test something only to have two equal arms. The compiler merges equal arms
after giving out registers, so the original had a real test whose arms became equal, as RtlCreateHeap's alignment test
does. In 0x34830 it leaves `test; je; mov eax, 1; ret` where every single test gives `setne`. A store that seems to need
both arms can stand for a local the original read first: the Progress siblings 0x3E230 and 0x425D0 store once behind
the kind test when `MeshDescription * model = node->model;` is read first, as their out-of-line sibling 0x40590 reads
it.

### Pointer barriers and views

0x8E5A0, 0xAC0B0's flat views, 0xF0DE0's `tag[4]` and `x ? x : x` in 0xBAA30 all use a store through a pointer to keep
an order or an in-memory `and`, or a copy that copy propagation can't remove to keep a web of its own. Matched code gets
the same barrier naturally: `DWORD * dst; dst[0] = k;` (0x4BF70), interleaved copies of neighbouring members as an
unrolled `for (i = 0; i < 3; i++)` over `(&v.x)[i]` (0xAD7C0), or a dead store that keeps an otherwise empty arm
(`result = 2;`, 0x8FE10). The real form is likely a macro, a loop or the original's struct type.

### Frames from an aligned global

0xC3A60 (under `#pragma optimize("y", off)`), 0xA2960 and 0x6DBE0 have frame pointers that only an aligned global
explains ([Frames with EBP](compiler.md#frames-with-ebp)). The real form is a statement that named the scratch pad or an
aligned table and was optimized away. 0xA2960's alignment is exactly 8, and only g_boostBumpMatrix,
g_boostBlendVertices or g_fadeOverlayVertices can carry it.

### Single cases

- StartJingle (0x117060): a back edge optimized away leaves an aligned label, so something made it the head of a loop.
- CStreamSound's FinishRegion (0x170A50): a read's result is used again on the way out and folds to `S_OK`. It matches
  with `return hr == 0x8000000A ? S_OK : hr;`. A test that the compiler removes only late still counts in the
  allocator and leaves no code, whereas a test of a local under a test of the same local is removed early.

### Order without code

The placement `new` templates (the Controller and CSoundBuffer records, and the global one in DirectInputWrapper.hpp)
make `_Construct`'s users wait a pass. CRouteWalkerBase_MAYBE, an empty class, sends the constructor 0xCC620 one pass
late, and ObjectiveGroup has the same base. CSoundBuffer has one more for `size()`: `size()` at 0x16BA70 lies behind
0x16B9F0 like the template tail of an object that ends there, and only `_Insert_n` at 0x16EB90 calls it, but the image
holds nothing of an object there. MUSASHI's graphics classes have a `Delete_MAYBE` member that nothing calls, which
places the deleting destructor ([The front end's list](layout.md#the-front-ends-list)). Each stands for a declaration
that leaves no code: an arrangement of `<new>` in the headers, a base or member whose constructor only the compiler
writes, or a function the link drops.

### Data

- `.bss` gaps of 4 to 16 bytes that no code reads, each defined in the object ahead of or behind it. An unused
  `static int x = 0;` keeps its slot where `static int x;` is dropped, so these were most likely statics declared and
  never used. The unread word behind each MUSASHI COM object count is one of these.
- Data in a file named by its address, because the object that defines it isn't known: the commons of
  [The release link](#the-release-link), `data_002653C4.c`, and the game's `data_XXXXXXXX` files ([Files](#files)).
- Constants of a function the link throws away, held by an unreferenced select-any pointer: lsc.c's E0004, mw_rna.c's
  E1205, "%s %d", and 0.1f, 3.0f with a third ([Data inside an object](layout.md#data-inside-an-object)). DSound's two
  ADPCM block shapes in format.cpp, which nothing refers to.
- `fill N` in two assembly units where the original's assembler had `ALIGN 16`. ML 6.15 fills with `05 00 00 00 00`
  and `lea` chains, and the image has `jmp short` fills, which a later MASM writes.
- d3d8.h defines `D3DDIRTYFROMRENDERSTATE` and four more state tables in the header, as constants every object gets a
  copy of, and the linker keeps one. The tree declares them `extern` with one definition in
  `XDK/D3D/data_001C4160.cpp`, so DeviceSetup reads a marked copy; the header's own definition would move the kept copy.
  lazy.cpp's and vshader.cpp's `selectany` tables (`g_MinFilter`) are the same kind, where the original keeps another
  object's copy, and `g_TextureFormat` is kept from D3D where the original keeps XGRPH's. These are problems of link
  order, not of any one object.

## The DSP programs

DirectSound carries two programs for the sound chip's signal processors, and both are DSP56300 assembly in
`src/XDK/DSound`, one file per table, assembled by `tools/dsp56k.py` and checked word for word by the gate.

- **The Dolby Digital encoder,** for the encode processor: eight tables in `DOLBY` (0x27E080 to 0x284DB8), 6,987
  words, defined in `epdsp.cpp`.

  | Table | Words | Lies in the scratch memory at |
  | --- | --- | --- |
  | AC3SuperExec | 200 | word 0 |
  | AC3Loader | 352 | word 0x180 |
  | AC3Dolby1 to AC3Dolby6 | 691, 2,116, 1,618, 1,747, 125, 138 | word 0x300 on, one behind the other |

  The loader's table of the programs is at word 0x100. The encoder's configuration (24 words) and a heap of 8,192
  words follow the last program. Each of the six programs opens with a four-word header: `D01B40`, its length in
  words, a word with its number on top (`010160`, then `020150` to `060150`), and a word that makes the program's words
  sum to zero. The configuration words 0xBC1 to 0xBC3 choose program 1 (Dolby Surround), programs 2 to 4 (the AC-3
  encode) and program 5 or 6 (the downmix).
- **`DefaultExec`,** the global processor's default program: 371 words in `gpdsp.cpp` (0x1BA0A0 to 0x1BA66C).

Each 32-bit word holds one 24-bit instruction word in its low bits. The original uses the long form of an operand in
many places where the short one would fit, and the source says so with `>`.

The sources name what the code does. The executives' frame loops, the loader's commands and DMA nodes and the
processors' registers have names; the AC-3 encoder's stages are named after A/52 wherever the standard names them.
Program 2 filters the input, detects transients, windows and transforms each channel (pre-twiddle, FFT,
post-twiddle) and extracts the exponents and their strategy; program 3 groups the exponents and runs the bit
allocation (the masking curve, the bap tables, the search for the SNR offset); program 4 quantises the mantissas,
packs the frame and keeps both CRCs. Program 1 matrixes the channels into Dolby Surround through cascades of
second-order filters, and programs 5 and 6 mix down to mono and stereo. Two include files hold what several programs
share: `AC3Config.inc` the configuration's words by offset (the `DOLBY_CONFIG_TABLE` of `epdsp.cpp`), and
`AC3Encoder.inc` the AC-3 passes' frame state in X memory and the constant tables they read from Y memory (the
window, the transforms' twiddles, A/52's bit-allocation tables, the CRC tables). No program in the image loads
those tables, so their names come from how the code reads them.

The names ending `_MAYBE` are guesses: the timer registers and an interrupt enable, the Dolby Surround filters'
rate code, the frame sizes table, and a few of the frame's state words (the output's size, the carried word, the
auxiliary and side-information counts, where crc1 goes). The local labels inside a stage follow its control flow;
program 2's exponent limiter, transient detector and FFT are the ones whose inner steps are named least closely.
The DMA nodes of `DefaultExec` are still filled by numbered word offsets.
`config/false-references.tsv` lists both programs, because many of their words read as addresses in the image.

## The library files against the libraries' objects

The XDK 4361 libraries' objects record, for every function, the file and line it was written at, and for every name,
whether it is the file's own ([The XDK's libraries](#the-xdks-libraries)). One file is written from them so far,
`src/XDK/DSound/epdsp.cpp`. They settle what the image can't: which tables are the file's own, which functions are
defined in the class and which in the `.cpp`, their access, and the order they were written in. With the data where the
original had it, a size the code returns can be written as the sum it is (AC3GetTotalScratchSize).

- Every other file of `src/XDK` (DSound, D3D, Xapi, Usb, Xpp, XGraphics, CRT) is unchecked. For each, our object's
  symbol table is compared with the member's (names, order, static or external, and the access and convention in the
  decorated names), and the functions are put in the order of the member's line records, in the header or the `.cpp`
  as recorded. What the library has and the image disagrees with belongs to the later revision and stays out.
- CRI's SDK library has no line records (none in its 107 members). Its symbol tables give each object's functions and
  statics ([CRI's own library](#cris-own-library)), and `src/CRI` hasn't been compared with them file by file either.
- **Version stamps.** Members of an XDK library carry its version in `.XBLD$V`: `_DSoundBuildNumber` in 41 of dsound's
  42, `___CrtBuildNumberMT` in 454 of libcmt's 613, `_XapiBuildNumber` in 5 of xapilib's 83, `_XGraphicsBuildNumber`
  in 6 of xgraphics' 38, and `_D3D8BuildNumber` in one of d3d8's 40. The XBE's table of library versions was most
  likely made from those records. The tree's objects carry none, and `xbewrite.py` writes the table from
  `config/xbe.json`.
- **Headers.** The library's members hold what the real headers bring in (d3d8.h's state tables in dsound's
  epdsp.obj), where the tree's library units include its own `XDK/Win32.h`, `XDK/D3D.h`, `XDK/unknwn.h` and
  `XDK/DSound/dsound.h` ([Files](#files)).

## Two CRI functions under the wrong name

- 0x13BF30, `return adxt->stat;`, is named ADXT_GetStat in `src/CRI/adx_stmc.c` and lies among adx_stmc's functions.
  CRI's SDK library has ADXT_GetStat in adx_tlk and ADXSTM_GetStat in adx_stmc. The body is most likely ADXSTM_GetStat,
  with ADXT_GetStat folded into it, and the library link pulls adx_stmc in ahead of its place through the game's calls
  of ADXT_GetStat. In the tree, adx_fs.c calls it with an ADX stream and adx_tsvr.c with an ADXSJD handle.
- 0x143A10, `return pd->nblk;`, is named ADXPD_GetNumBlk in `src/CRI/adx_xpnd.c` and has the bytes of ADXB_GetBlkSmpl
  too. adx_sjd.c calls it as `ADXPD_GetNumBlk(sjd->adxb)` in ADXSJD_GetBlkSmpl (0x13BA80) and in adxsjd_decexec_end,
  where the SDK calls ADXB_GetBlkSmpl, so those two calls are ADXB_GetBlkSmpl.
- The fix is to check each against the two bodies, write both functions in their own objects with the callers using
  the SDK's names, and carry the fold so the linker keeps the copy the image has.

## Files

- **System headers.** The game and MUSASHI take the runtime's functions from the runtime's headers, and the Windows,
  XAPI, Direct3D 8, XGraphics and DirectSound types and functions from `<xtl.h>` and `<xgraphics.h>`. `XDK/Win32.h`,
  `XDK/D3D.h`, `XDK/unknwn.h` and `XDK/DSound/dsound.h` are only for the library units. Still written by hand in the
  game and MUSASHI:
  - d3d8.h's render and texture state setters (DeviceSetup.cpp, MGameGL.cpp). A unit that calls the real
    `D3DDevice_SetRenderState` or `D3DDevice_SetTextureStageState` keeps a static copy of it (464 bytes with 36
    relocations, and 176 with 11), which the fold's stand-ins aren't solved with.
  - DirectSound's 3D listener and buffer (`DS3DListenerData`, `DS3DBufferData`). `DS3DLISTENER` and `DS3DBUFFER` hold
    `D3DXVECTOR3`, whose constructors add copies to the unit and change its code.
  - MUSASHI's two inline buffer wrappers and two texture releases (MGameGL.cpp, layout stand-ins), and the declaration
    of `D3DDevice_GetTexture2`, which d3d8.h doesn't declare.
  - Many `extern` declarations in `.cpp` files that belong in headers.
- **Types the image doesn't show.** The sound items' classes differ in five slots, so a shared interface would need
  types the image doesn't show. MUSASHI's DirectInput views can't include the lower library's headers (the wrapper
  units define IsEqualIID behind its first user, for their order). The event resource object's word at 0x84 is an
  integer where PlayerModel has a float vector. g_soundCOM_MAYBE is three game views of MUSASHI's sound system whose
  slots are DWORD forwarders.
- **Data kept as words:** `g_playerParams` (data_00215790, integers and float bit patterns side by side, which need the
  player parameters' struct), `g_effectRecordList_MAYBE` (data_001FA1D8, whose words carry tag bits) and SkinShaders.cpp's
  words, which may be real shader constants.
- **Data-only files.** The `data_XXXXXXXX` files hold data with no code. Some are proven data-only objects
  (CXboxSaveManager's global in `data_001F97A8.cpp`, the trick name tables in `data_0021C9E0.cpp`). Most are tables used
  from several objects and lying between the data of two others, whose object isn't known. `data_00257C64.cpp` (the
  counter of CPlayerInput::SearchGraph) belongs to one of the units between PlayerLandState and HalfpipeSkate. Whether
  CharacterGridMenu's move tables (`data_0020CC6C.cpp`) have code is open, and the object of
  `src/XDK/D3D/data_0019E228.cpp` (the deferred render states) isn't known. Nothing reads g_effectQuads' padding and
  g_spareBuffer_MAYBE (0x20 bytes), and they have no known owner.
- **Object cuts that aren't proven.** Some files are split from the one ahead where the emitted order seems to end. A
  cut is proven only by a call forward across it, a shared exception handler block, or an order one file can't give
  ([Object boundaries](layout.md#object-boundaries)). From the lowest address: CacheCarEndingFiles and EventFiles,
  PeopleFiles, SaveMenu and CSaveMenu, TalkTriggers, MotionFile and CSysPortalManager, PlayerHalfpipe, PlayerPartPose,
  PlayerSkate, PlayerSkateFrame and PlayerRumble, on to MUSASHI's AlertableThreadEvents. RiffReader's three classes each
  begin with their Release (0x173010, 0x173480, 0x173B80) and are probably three objects, but only the edge to the
  chunk's constructor is proven (0x173040 calls 0x174310 forward).
- **Names.** `_MAYBE` marks a name the code doesn't settle, in identifiers and file names. Each goes when evidence
  settles it.
- **Aliases.** `src/JSRF/aliases.asm` gives second names to bodies the linker folded, which the units declare
  separately, each for a reason: the folded getters (GetFirstDWORDMember and GetSecondDWORDMember), the empty and
  one-instruction bodies that each caller's class declares as its own member (the managers' SetMember* functions,
  CDrawFactory's empty parts, CMGameGL::ReleaseStateBlocks_MAYBE, CPathEnemy::CanStand_MAYBE, IsInRange_MAYBE, `_NoOp`),
  the QueryInterface copies of the class factories, `_CallMemberFunction0`, the `std::string` and `logic_error` names,
  AddCarToGroup, Clear, CGridCursor::SetState, resetDiffuseVertexData (its caller pushes an
  argument the definition doesn't take), SetWindowEffectState (its third argument runs into
  CMissionWindow::SetEffectPart), and heap.c's Rtl critical section pointers (the `dllimport` form changes
  RtlAllocateHeap). 0x113E90 reaches the graffiti soul list's head through 0x43700, which lies in the list's own object
  and is called with ecx holding the list, so it is probably the list's getter, kept by the fold.

## Evidence from outside the image

Anything can serve as evidence, and the pinned XBE ([The retail XBE](building.md#the-retail-xbe)) decides. A name comes
from a library only when the library function's bytes equal the image's with the relocation fields masked, and every
relocation's target agrees by name. A function reached only through a call takes the name the library calls, as long
as its body isn't a fold of several library functions.

### CRI's own library

CRI's library in the tree is decompiled from the image. The CRI ADX SDK 1.13 for Xbox (`mwlib/xb/lib/cri_adxx.lib`)
is a later revision of it (ADXT 8.40 against the game's 7.49), built with 13.00.9466 (`@comp.id` 0x24fa). Its objects
keep their COFF symbols: the real name of every function and table, which of them are static, the object each belongs
to, and each function's frame record (`.debug$F`: parameter words, saved registers, whether ebp is allocated). It
confirms:

- **Names, statics and object boundaries.** A function that is static there is static here, which changes what the
  allocator keeps (AU_GetInfo's buffer in ebp).
- **Shapes.** Where a function didn't change between the revisions, its code is the game's byte for byte
  (ADX_DecodeInfo, AIFF_GetInfo, the stereo decoders; AU_GetInfo differs by one signed division), so a shape that
  survives both compilers is the source.
- **Helpers the game's build expands** (`cvFsError`, `releaseCvFsHn`, `ADXSTM_Tell`, `mwRnaGetTransSw`,
  `mwRnaSetPlaySw`, `mwlRnaStartCopy`) and functions the link throws away (LSC_EntryFname in lsc.obj).
- **Data.** adx_crs.obj has adxcrs_msk behind adxcrs_lvl.
- **Idioms.** Each library's initialization reads its `_build` pointer to the version string and drops the value
  (`mov eax, [_cvfs_build]` in cvFsInit and cvFsAddDev, likewise mfCiGetInterface, mwRnaInit, LSC_Init and others), so
  the `(void)x_build;` of a `volatile` pointer is CRI's own and carries no mark.

Its members are `/Gy`, with about 390 more functions than ours, and which of them the game's older library had isn't
known. The per-file `/Ob0` to `/Ob2` flags of CRI's units, and of the runtime's, carry no mark, since a vendor's library
has makefiles of its own, but they're unproven: some of CRI's files build with `/O2 /Ob0`, the others with `/O2`.

### The XDK's libraries

The XDK 4361 libraries (`.local/xdk/4361/lib`) are a later build of the ones the game linked (March 2002, against
4134's December 2001), and their objects keep the compiler's symbol and line records. An object's symbol table says,
for every function it defines:

- The file it was written in and the line it starts on. Each `.file` record names a source file, and the `.bf` record
  behind a function has its first line. A function credited to the header is defined in the class, and one credited to
  the `.cpp` is defined there, at that place among the others. That is the order to write the file in, whatever order
  the image has the functions in.
- Its access and calling convention, in the decorated name (`SG` is a public static, `CG` a private one).
- Which data is the file's own. A static has storage class 3 and a plain `_name`, and the statics of a section are
  listed last defined first.

Line records are in 36 of dsound's 42 members, 35 of d3d8's 40, 66 of xapilib's 83, 35 of xgraphics' 38, 439 of
libcmt's 613 and 74 of libcpmt's 80. The library isn't the game's revision: a file's functions and their order hold
where the image agrees, and its line numbers are its own.

`src/XDK/DSound/epdsp.cpp` is written from these records. The firmware's tables and the encoder's configuration are
statics at the top of the file. AC3GetSuperExec, AC3GetLoader and AC3GetInitialConfigTable are public and defined in
the `.cpp` between AC3GetTotalScratchSize and AC3GetProgram, and the constructor, destructor and Initialize follow. Its
object's symbol table then equals the library's name for name and in order, apart from what the library's headers add
(the build number in `.XBLD$V`, and d3d8.h's tables).
