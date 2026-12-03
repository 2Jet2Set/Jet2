# What is open

The image is the original byte for byte. What is open is how the tree gets there: the link, the stand-ins, two names in
CRI, and the files.

## The release link

The tree links as the original did: the game's objects against one library per component, with no `/force`,
`/include` or `/entry` ([The real link](building.md#the-real-link)). Five things in that link are still ours:

1. The pull object. It gives the linker the order in which the original's objects named things, which the image shows
   only as the order of the loaded members. Without it 218 of the 355 library objects load in the image's order; the
   rest wait on what the tree does not yet say as the original did:
   - Functions credited to the object that keeps a folded twin. ADXT_GetStat
     ([Two CRI functions under the wrong name](#two-cri-functions-under-the-wrong-name)) is defined in adx_stmc.c, so
     the game's calls of it pull adx_stmc in ahead of its place.
   - The order of MUSASHI's members inside each component. MUSASHI looks like one library per component of its own
     (math, graphics, curves, input, sound, streams, events, threads), each with its factory first; only SseHelpers is
     split off.
   - Members nothing references: `src/CRI/lsc_held.c` and `src/XDK/Xapi/compstr.c`, and the members that hold only
     unused functions (XAPI's lcompat; the runtime's vswprint, vsnprint, wcsicmp, wcscat, towlower, iswctype), which
     stand by `// LinkBefore:` at places inside their library's run chosen for the fold.
2. CRI's and XAPI's commons, each library's in one object (`src/CRI/data_00269A40.asm`,
   `src/XDK/Usb/data_0027DBC0.asm`). They are tentative definitions of the members that own them, as the runtime's
   are written ([`.bss` and commons](layout.md#bss-and-commons)): CRI's names and owners are in its SDK library, and the
   USB stack's two belong to pool and ohcd, which are C in the library and C++ here (as are the other six files of the
   OHCI driver). Two words of XAPI's run (0x27DCD0, 0x27DCE4) have no owner known. A library's commons move to its
   members in one step: a member's are laid out where it is read, so one object that holds the rest cannot stand in
   the right place for all of them. CRI's owners load in the order the run needs (adx_tlk first, adx_xpnd last), and
   the compiler orders a member's commons by their names alone (adx_mwin's come out in the SDK object's order from our
   source). The image has that order in every member but two: adx_mwin's eight thread words and adxf_ini's
   `adxf_flno` lie elsewhere, so some of their names in the game's revision are not the SDK's.
3. D3D's encoding tables (`src/XDK/D3D/data_001C4160.cpp`) stand on the command line, since they open `.rdata` ahead
   of the game's constants; the other data-only units of D3D and the runtime (`data_0019E228.cpp`,
   `src/XDK/CRT/data_002653C4.c`) are members by themselves. All three need the objects they belong to.
4. The order of the game's objects comes from their claimed addresses (`link.order`: an object's middle function, with
   special cases for the USB stack, the matrix library and the data units), where a project file has it as a list.
5. `sse.lib` is the name we give the library SseHelpers came from.

## The stand-ins

`python tools/truth.py` counts the fakes in three rows, each with target 0; `--standins` lists them with file, line
and reason.

- Fakematched functions: `// Quality: stand-in` marks on functions that match only through a form nobody wrote.
- Fake files steering the linker: the `fold_*` and `unwind_*` files (212 fold, 5 unwind).
- Other fake layout: `// Layout: stand-in` marks on anything else that only puts bytes in place.

**Fold and unwind files.** Build scaffolding standing in for functions Smilebit compiled but never called. Each
`fold_<object>.cpp` of the game holds unused functions linked ahead of its object so that the linker's sort of identical
functions keeps the original's copy ([The fold](layout.md#the-fold)); a library member includes its own as
`fold_<object>.h`; `XDK/DSound/fold_i3dl2.h` goes into `DSOUND`; the `unwind_*` files do the same for exception handler
blocks ([Exception handler blocks](layout.md#exception-handler-blocks)).
The original's array held what the image cannot show: the unused functions of every library member pulled in, and the
game's and MUSASHI's unreferenced out-of-line copies of inline helpers. The files shrink only as such real functions
are found; for CRI its SDK library names candidates ([CRI's own library](#cris-own-library)).

**Real forms that cost a fold re-solve.** Several stand-ins have a known real form that adds one function to the
linker's sort: MeshLists 0x15D1C0 (a `static __forceinline` helper taking the buffer, as `copyBlockBack` beside it; it
still emits a COMDAT of its own), mw_rna.c's mwRnaFlush (behind E1205), lsc.c's LSC_EntryFname (behind E0004),
svm.c's SVM_ItoA (whose buffer is the unread `.bss`). One entry more changes the kept copy of many groups, and no
single fold stand-in removed in its place restores them all; each needs the fold solved again.

**Forced inlining (`__forceinline`, `__declspec(noinline)`).** A helper that gives the bytes as plain `inline` is
declared so. The marked ones do not. The `static __forceinline` helpers have a form no habit of the game shows
([Macros and inline helpers](smilebit.md#macros-and-inline-helpers)): the original was likely a macro, a loop or the
body written out in a shape not yet found. MUSASHI's wrappers of the 3D sound calls are forced where the SDK's
`dsound.h` has `__inline`. `__declspec(noinline)` keeps one call each in cri_cvfs.c (`toUpperStr`) and D3D's
mphal.cpp.

**A dead `new` (AddWavInfo).** The unwind map has one state more than the live code gives; a `new` the compiler removes
as dead keeps it. What the original wrote there is not known.

**Flags of one unit.** A game project is built with one set of flags, so each JSRF unit under `/Ob2` is marked, as is
MUSASHI's CurveFactory.cpp, built without `/GX`. A helper declared `inline`, or the real form behind its inlining,
may let a unit build as the rest do.

**`volatile` that is no hardware.** Each forces a reread, a stack home or an early load. Matched code gets the same
sign from: a struct inside the object reached through a pointer (CRI's `ADXB_DEC`, 0x142A40 and 0x142BA0: a field read
through the pointer and again through the parent is two values); a small function expanded in place whose result
keeps a stack home (`mwRnaGetTransSw`); a use the image does not show that keeps a parameter in its home slot (dead
code, a debug block, identical arms: RtlCreateHeap); a member read twice, or through two struct types (0x16E040); a
separate local or statement that renumbers the temporaries (CCarGroup's `readFloat`).

**Identical arms behind an invented test (0x12CB40, 0x12D120, 0x12D6C0, 0x34830).** The compiler merges equal arms
after giving registers. The original had a real test whose arms became equal, as RtlCreateHeap's alignment test does;
in 0x34830 it leaves `test; je; mov eax, 1; ret` where every single test gives `setne`. A store that seems to need
both arms can stand for a local the original read first: the Progress siblings 0x3E230 and 0x425D0 store once behind
the kind test once `MeshDescription * model = node->model;` is read as their out-of-line sibling 0x40590 reads it.

**Pointer barriers and views (0x8E5A0, 0xAC0B0's flat views, 0xF0DE0's `tag[4]`, `x ? x : x` in 0xBAA30).** A store
through a pointer keeps an order or an in-memory `and`; a copy copy propagation cannot remove keeps a web of its own.
Matched code writes the same barrier naturally (`DWORD * dst; dst[0] = k;` 0x4BF70); interleaved copies of adjacent
members are an unrolled `for (i < 3)` over `(&v.x)[i]` (0xAD7C0); a dead store keeps an otherwise empty arm
(`result = 2;`, 0x8FE10). The real form is likely a macro, a loop or the original's struct type.

**Frames from an aligned global (0xC3A60 under `#pragma optimize("y", off)`, 0xA2960, 0x6DBE0).** The real form is the
statement that named the scratch pad or an aligned table ([Frames with EBP](compiler.md#frames-with-ebp)). 0xA2960's
alignment is exactly 8, and only g_boostBumpMatrix, g_boostBlendVertices or g_fadeOverlayVertices can carry it.

**Single cases.** StartJingle (0x117060): a back edge optimized away leaves an aligned label; something made it a loop
head. 0x170A50 (CStreamSound's FinishRegion): a read's result reused on the way out that folds to `S_OK`.

**Order without code.** The placement `new` templates (Controller and CSoundBuffer records, the global one in
DirectInputWrapper.hpp) make `_Construct`'s users wait a pass; CRouteWalkerBase_MAYBE, an empty class, sends the
constructor 0xCC620 one pass late; CSoundBuffer has one more for `size()`. Each stands for a declaration that leaves
no code (a header arrangement of `<new>`, a class or member between base and walker, a member the link discards).

**Data.** `.bss` gaps of 4 to 16 bytes no code reads, each defined in the object ahead of or behind it; an unused
`static int x = 0;` keeps its slot where `static int x;` is dropped, so these were most likely statics declared and
never used. Data pinned by address because its object is unknown (the commons of [The release link](#the-release-link),
`data_002653C4.c`). Constants of a function the link discards, held by an unreferenced select-any pointer (lsc.c's
E0004, mw_rna.c's E1205, "%s %d", 0.1f, 3.0f with a third; [Data inside an object](layout.md#data-inside-an-object));
DSound's two ADPCM block shapes in format.cpp, which nothing refers to. `fill N` in two assembly units where the
original assembler had `ALIGN 16`: ML 6.15 fills with `05 00 00 00 00` and `lea` chains, the image has `jmp short`
fills, which a later MASM writes.

## Two CRI functions under the wrong name

- 0x13BF30, `return adxt->stat;`, is named ADXT_GetStat in `src/CRI/adx_stmc.c` and lies among adx_stmc's functions.
  CRI's SDK library has ADXT_GetStat in adx_tlk and ADXSTM_GetStat in adx_stmc. The body is most likely ADXSTM_GetStat,
  with ADXT_GetStat folded into it: a library link of the tree pulls adx_stmc in ahead of its place through the game's
  calls of ADXT_GetStat. In the tree adx_fs.c calls it with an ADX stream and adx_tsvr.c with an ADXSJD handle.
- 0x143A10, `return pd->nblk;`, is named ADXPD_GetNumBlk in `src/CRI/adx_xpnd.c` and has the bytes of ADXB_GetBlkSmpl
  too. adx_sjd.c calls it as `ADXPD_GetNumBlk(sjd->adxb)` in ADXSJD_GetBlkSmpl (0x13BA80) and in adxsjd_decexec_end,
  where the SDK calls ADXB_GetBlkSmpl; those two calls are ADXB_GetBlkSmpl.
- What to do: check each against the two bodies, write both functions in their own objects with the callers using the
  SDK's names, and carry the fold so the linker keeps the copy the image has.

## Files

- System headers. The game and MUSASHI take the runtime's functions from the runtime's headers, and the Windows, XAPI,
  Direct3D 8, XGraphics and DirectSound types and functions from `<xtl.h>` and `<xgraphics.h>`; `XDK/Win32.h`,
  `XDK/D3D.h`, `XDK/unknwn.h` and `XDK/DSound/dsound.h` are the library units' alone. Still by hand in the game and
  MUSASHI:
  - d3d8.h's render and texture state setters written out (DeviceSetup.cpp, MGameGL.cpp). A unit that calls the real
    `D3DDevice_SetRenderState` or `D3DDevice_SetTextureStageState` keeps a static copy of it (464 bytes and 36
    relocations, 176 and 11), which the fold's stand-ins are not solved with.
  - The 3D listener and buffer of DirectSound (`DS3DListenerData`, `DS3DBufferData`). `DS3DLISTENER` and `DS3DBUFFER`
    hold `D3DXVECTOR3`, whose constructors add copies to the unit and change its code.
  - MUSASHI's two inline buffer wrappers and two texture releases (MGameGL.cpp, layout stand-ins), and the
    declaration of `D3DDevice_GetTexture2`, which d3d8.h does not declare.
  - Many `extern` declarations in `.cpp` files that belong in headers.
- Data kept as words: `g_playerParams` (data_00215790, integers and float bit patterns side by side, which need the
  player parameters' struct), `g_effectRecordList_MAYBE` (data_001FA1D8, whose words carry tag bits) and
  SkinShaders.cpp's words, which may be real shader constants.

- The `data_XXXXXXXX` files hold data with no code. Some are proven data-only objects (CXboxSaveManager's global in
  `data_001F97A8.cpp`, the trick name tables in `data_0021C9E0.cpp`); most are tables used from several objects, between
  the data of two others, whose object is not known. `data_00257C64.cpp` (the counter of CPlayerInput::SearchGraph)
  belongs to one of the units between PlayerLandState and HalfpipeSkate; whether CharacterGridMenu's move tables
  (`data_0020CC6C.cpp`) have code is open. The object of `src/XDK/D3D/data_0019E228.cpp` (the deferred render states) is
  not known.
- Object cuts not proven: files split from the one ahead where the emitted order seems to end. A cut is proven only by a
  call forward across it, a shared exception handler block, or an order one file cannot give
  ([Object boundaries](layout.md#object-boundaries)). Lowest first: CacheCarEndingFiles and EventFiles, PeopleFiles, SaveMenu and
  CSaveMenu, TalkTriggers, MotionFile and CSysPortalManager, PlayerHalfpipe, PlayerPartPose, PlayerSkate,
  PlayerSkateFrame and PlayerRumble, on to MUSASHI's AlertableThreadEvents. RiffReader's three classes each begin with
  their Release and are probably three objects; only the edge to the chunk's constructor is proven.
- `_MAYBE` marks a name the code does not settle, in identifiers and file names. Each goes when evidence settles it.
- `src/JSRF/aliases.asm` gives second names to bodies the linker folded, which the units declare apart. Each has a
  reason: the folded getters (GetFirst/SecondDWORDMember, the Nop*Arg family, the QueryInterface copies,
  `_CallMemberFunction0`), resetDiffuseVertexData (its caller pushes an argument the definition does not take),
  SetWindowEffectState, and heap.c's Rtl critical section pointers (the dllimport form changes RtlAllocateHeap).

## Evidence from outside the image

Anything may serve as evidence; the pinned XBE ([Identity of the build](building.md#identity-of-the-build)) decides. A name comes
from a library only when the library function's bytes equal the image's with the relocation fields masked and every
relocation's target agrees by name; a function reached only through a call takes the name the library calls when its
body is no fold of several library functions.

### CRI's own library

CRI's library is decompiled from the image. The CRI ADX SDK 1.13 for Xbox (`mwlib/xb/lib/cri_adxx.lib`) is a later
revision of it (ADXT 8.40 against the game's 7.49), built with 13.00.9466 (`@comp.id` 0x24fa). Its objects keep their
COFF symbols: the real name of every function and table, which are static, the object each belongs to, and each
function's frame record (`.debug$F`: parameter words, saved registers, whether ebp is allocated). It confirms:

- Names, statics and object boundaries. A function static there is static here, which changes what the allocator keeps
  (AU_GetInfo's buffer in ebp).
- Shapes. Where a function did not change, its code is the game's byte for byte (ADX_DecodeInfo, AIFF_GetInfo, the
  stereo decoders; AU_GetInfo differs by one signed division), so a shape that survives both compilers is the source.
- Helpers the game's build expands (`cvFsError`, `releaseCvFsHn`, `ADXSTM_Tell`, `mwRnaGetTransSw`, `mwRnaSetPlaySw`,
  `mwlRnaStartCopy`) and functions the link discards (LSC_EntryFname in lsc.obj).
- Data: adx_crs.obj has adxcrs_msk behind adxcrs_lvl.

- Idioms. Each library's initialization reads its `_build` pointer to the version string and drops the value
  (`mov eax, [_cvfs_build]` in cvFsInit and cvFsAddDev, likewise mfCiGetInterface, mwRnaInit, LSC_Init and others),
  so the `(void)x_build;` of a `volatile` pointer is CRI's own and carries no mark.

Its members are `/Gy`, with about 390 more than ours; which of them the game's older library had is not known. The
per-file `/Ob0`-`/Ob2` flags of CRI's units, and of the runtime's, are unmarked, since a vendor's library has its own
makefiles, but they are unproven: some of CRI's files build with `/O2 /Ob0`, the others with `/O2`.

### The XDK's libraries

The XDK 4361 libraries (`.local/xdk/4361/lib`) are a later build of the ones the game linked (March 2002 against
4134's), and their objects keep the compiler's symbol and line records. An object's symbol table says, for every
function it defines:

- The file it was written in and the line it starts on: each `.file` record names a source file, and the `.bf` record
  behind a function has its first line. A function credited to the header is defined in the class; one credited to the
  `.cpp` is defined there, at that place among the others. That is the order to write the file in, whatever order the
  image has the functions in.
- Its access and calling convention, in the decorated name (`SG` a public static, `CG` a private one).
- Which data is the file's own: a static has storage class 3 and a plain `_name`, and the statics of a section are
  listed last defined first.

Line records are in 36 of dsound's 42 members, 35 of d3d8's 40, 66 of xapilib's 83, 35 of xgraphics' 38, 439 of
libcmt's 613 and 74 of libcpmt's 80. The library is not the game's revision: a file's functions and their order hold
where the image agrees, and its line numbers are its own.

`src/XDK/DSound/epdsp.cpp` is written from them: the firmware's tables and the encoder's configuration are statics at
the top of the file, AC3GetSuperExec, AC3GetLoader and AC3GetInitialConfigTable are public and defined in the `.cpp`
between AC3GetTotalScratchSize and AC3GetProgram, and the constructor, destructor and Initialize follow. Its object's
symbol table then equals the library's name for name and in order, but for what the library's headers add (the build
number in `.XBLD$V`, d3d8.h's tables). The other library files have not been checked against their records.

The libraries' objects each carry their library's version in `.XBLD$V` (`_DSoundBuildNumber` in every member of
dsound); ours carry none, and the XBE's table of library versions is written from `config/xbe.json`.
