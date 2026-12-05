# How the compiler decides the bytes

This document explains why VC7 turns a piece of source into exactly the instructions it does: which register a value
gets, where the callee-saved registers are pushed, how large the frame is, what order the blocks and operands come in,
and when a loop is unrolled. The compiler is the one in XDK 4361's `vc7` folder, front end C1XX and back end C2.Dll,
both 13.00.9254, run with `/Ogityb1` and esp-based frames ([The compiler](building.md#the-compiler)).

The rules for register assignment, operand order, frame layout, block layout and scheduling were read out of C2.Dll
itself, by running the compiler in a debugger and watching the routine that makes each decision. Addresses of the form
0x10xxxxxx are C2.Dll's, at its preferred base, and [Reading the compiler](#reading-the-compiler) lists them along with
the layout of its data structures. The rest was measured on the matched source, thousands of functions whose source
and bytes are both known.

To use it, run `match.py UNIT --diff`, read the first difference, and find the section that describes that symptom.
Each section explains the mechanism first, then what it looks like in a diff, then the source forms that change it.
Change the one thing the rule says decides the difference, and compare several forms at once with `tryv.py`. A rule
marked *unit-level* can't be settled inside one function body, because it depends on a callee, an object boundary, a
header or a static.

A few words come up everywhere. A **web** is everything the register allocator treats as one value. Its **score** is the
number the allocator sorts webs by. A **split** cuts a web that found no register into **pieces**, each of which can
get a register of its own. A **temporary** is a value the compiler names itself, such as an intermediate result or an
address. [Register assignment](#register-assignment-among-variables) defines each of them properly.

## Reading a difference

Given a `match.py --diff` listing, suspect these causes in this order. The sections below give the rule behind each.

- **Constants, field offsets, the number of calls or float immediates differ.** The source is wrong. This comes before
  anything else.
- **Every row after one point differs.** Something changed length or a call is missing, so read the first hunk.
- **Two values are swapped between registers.** Look for a local to delete or add, a member read twice where the
  original reads it once into a local (or the reverse), a tail to write out in every arm, a statement written once where
  the original writes it in both arms, or `UINT` where the original has `int`.
- **Our source walks a pointer or steps an offset by hand.** Index the array instead. Repeated statements that step
  something are a plain loop.
- **Blocks come in an order that no nesting of the source gives.** A repeated test or a flag was threaded away, or an
  arm was duplicated.
- **A backward `jmp` goes into another arm.** That is a `__forceinline` helper called in each arm.
- **A register is loaded before a compare that doesn't need it.** A statement written in both arms was hoisted late.
- **A callee is treated as clobbering ecx and edx where another caller trusts it not to.** The callee is in another
  object.
- **A value never gets a register.** Its uses are written with the variable it was copied from.
- **A parameter is reloaded from its home slot.** The value is a local with two definitions, or a local that some path
  leaves unset (warning C4701) and that is homed in the parameter's slot.
- **`add r8` stands where the original has `sub r8`, or a shift where it has a byte move.** Check the width and
  signedness of the destination.
- **The function has a frame pointer the original lacks, or the reverse.** It names an aligned global and reads a stack
  parameter.
- **An unwind state is missing or extra.** Check `extern "C"`, `throw()`, `nothrow`, or an object boundary.
- **An `add esp` stands somewhere else than in the original.** A callee is declared with the wrong calling convention.
- **Only a stack slot differs.** Ask which assignment's live range overlaps it.
- **One or two instructions are left.** Permute the statements that set the result and their neighbours.

`match.py` reports relocation mismatches before instruction mismatches, so the first difference it names is not
always the earliest byte that differs. A difference reported as a literal's range that the image doesn't back is a
float literal with the wrong bits: 182.04445f is 0x43360B61, where the original's 0x43360B60 is 182.04444885f.

## Finding the wrong source behind a large score

A large difference usually hides a mistake in the source, and the allocator only makes it look bigger.

- **Constants and offsets.** A constant or field offset that only one side has is a source error, because register
  allocation never changes one. 0x142940 reads `[ecx+0xf]` because it divides by `bsize`. Call counts, pushed
  immediates and compares off by one come next.
- **Count unmatched instructions, not differing lines.** The number of differing lines jumps whenever one instruction
  changes length. The stereo ADX decoders (0x144F60, 0x145210) show 209 differing lines while being 13 instructions
  from exact. The number of the original's instructions with no counterpart in ours goes down steadily as the source
  gets closer, where the line count can stay at the same value for every form (286 for every form of 0x14EF20). In
  MUSASHI's sound library this count singles out the one-result form, since every other form costs 30 to 40 unmatched
  instructions (0x1766D0, 0x178C40).
- **Read the whole original as statements, to the end.** Two arguments can be swapped through a declaration where
  passing the values through works either way, so a matching dispatch hides it (ADXPD_ExecHndl, 0x143A20, through a
  prototype and three decoders). One store can be in another order (ADX_DecodeMono3 stores s0 before it computes s1). A
  wrong branch target hides behind register noise, so read where each of the original's jumps lands before reading
  registers (0xC1530). A `return` can stand where the original only skips a statement and falls into the next case,
  with an `add esp` from a callee's convention hiding it (0x11EAF0). Case 19 of 0xD4470 is `id = 0x1D; break;` and not
  a return, as the matched 0xE1B00 shows. When two rows look like a swap, follow the values.
- **Block structure before spelling.** The hardest functions each come down to one change of block structure that no
  rewording of their expressions reaches: two `if`s for an `||` that returns (AIFF_GetInfo), an inline `list::erase`
  written in both arms with the kept item stepped in an `else` (0x16CFF0), a helper that takes a member's address so
  that the operand sorter sees another base (mwRnaAdjustBuf), the statements behind a test written in both of its arms
  and cases that `break` to one tail behind a switch (0x129180), and a big-endian short read from signed bytes
  (ADX_DecodeInfo). Before reading the allocator, read the function against the original for the shapes that decide
  the most: a walking pointer or hand-made counter where the original indexes, a pointer local where the original
  rereads through `this`, a hand-written loop where the original has `strcpy`, a local left unset on a path, a statement
  written in every arm, the order of switch cases, a clamp that asks "out of range" first.
- **Copy a matched sibling.** Write a function the way a matched function with similar instructions is written (0x31750
  as 0x31560, 0xE24B0 as 0xD4860, the spelling of 0x4FE50's siblings).
- **Search statement order as a climb.** Move one statement up or down over at most three items of its own block, and
  keep the first move that lowers the count of unmatched instructions. In 0x1C3685 every right move lowers the count by
  itself, so the climb reaches the exact order where random reorderings stall. A climb is a way of reading, though, and
  it can settle on a form further from the real one than the plain code: 0x10A750's real form writes each of its three
  glyph quads out whole, in vertex order, which no sequence of swaps passes through.
- **Search the right space.** A sweep over forms finds the answer only when it varies the thing that matters. Where the
  copies of a shared tail stand is a dimension of its own (0x1395F0), and so is which block a web's reference sits in:
  sweep a statement by one and two blocks either way before deciding where a web is missing (mwlRnaStartTrans).
- **Generate forms for one instruction.** For a difference of one instruction, compiling thousands of random short
  statement sequences over one temporary and its output, then reducing the hits, finds forms nobody would guess. That is
  how `(src[i] - 0x80) << 8` without a `(Uint8)` cast (0x144890) and the byte pairs of CRI's header reads turn up.
- **Code that leaves nothing usually moves nothing.** Dead locals, empty `if`s and dead casted reads, inserted at every
  statement boundary of 81 functions, change none of them. Parentheses are the code-free construct that does move
  things ([x87 operand order](#x87-operand-order-and-evaluation)), and symbol numbering has exceptions
  ([Address operand order](#address-operand-order-and-commutative-operands)).
- **Use a toy.** A toy of twenty lines that gives the same wrong bytes tests an idea quickly (0x176E30, 0x167180). Vary
  one way a value can be written at a time: the sum made in the parameter itself, a test on the masked member every
  time, a pointer to the loop's entry. A toy declaring a different number of types from the real object tests nothing,
  because declarations move symbol numbers (0xB46E0, 0xB4A70).
- **Check hand-declared library structures first.** A structure of the XDK declared by hand must match the XDK's
  header, packing included: the XInput structures are packed to 1 byte, and only with that packing do the thumb sticks
  of 0x167180 load as in the original.

Some readings recur often enough to list:

- `neg; sbb; and; add` is `c ? a : b`.
- One store behind an if/else is a store the original writes once, not once per path (0x13B610).
- A `goto fail` with a direct return after the loop (0x174550).
- A union for bounds copied whole (0x177E40), and a pointer local for a struct copy (0x856D0).
- A `-1` default with one test after a switch (0xCD8B0).
- A call written in each arm (0x11E420).
- A dead register reused for a result (`lea eax, [eax*4+0xe]`, `movsx eax, [eax+2]`) where ours takes a fresh one
  means the expression tree has the wrong shape, not the operands the wrong order.

## Callee register knowledge

*Unit-level.* VC7 compiles a unit callee first. When it assigns registers in a caller, it uses the actual register use of
the same-unit callees compiled before it, so a caller can keep a value in ecx or edx across a call it knows leaves them
alone. A function that is held back ([waiting](layout.md#the-back-ends-walk)) is compiled after its callees, wherever it
stands in the file. Calls to empty functions are left out altogether.

Only plain functions are known this way. An `inline` function that is called and not expanded counts as unknown, just
like a function of another object. With a constructor that calls its base's constructor, a known base gives `mov edx,
ecx; call` and an unknown one `push esi; mov esi, ecx; call; ...; pop esi`. A callee body that calls an external
function or can throw restores the unknown form, and a leaf body doesn't. The effect doesn't depend on the number or
size of unrelated functions between caller and callee (up to 1,000 were measured), on taking the callee's address, or
on a call cycle through the callee. Under `/Ob0` a `__forceinline` callee is still a call, and an inline one is hidden
as a COMDAT; under `/Ob1` an inline one is expanded.

A static function gets a calling convention of the compiler's own making. The parameters its allocator kept whole in
registers arrive in registers, and the rest come on the stack: MGameGL's level loaders take the description in eax and
the texture in edx. Two things follow.

- The convention comes out of the callee's own allocation, so a wrong register parameter is a wrong score inside the
  callee. A parameter that the original loads from the stack and reloads after the first call lost there, so look at
  what outscored it in the callee before looking at the caller.
- The caller loads register arguments in the order of the callee's parameter list, and a register loaded early is taken
  away from every value still live. A stack argument's push stands among the register moves where its parameter stands
  in the list, counted from the end.

**Symptoms.** The prologue differs only in the order of `push edi` and `mov esi, ecx`. A parameter sits in ebp where
the original has ebx. `push esi; mov esi, ecx; call; ...; pop esi` (an unknown callee) stands against `mov edx, ecx;
call` (a known one). The register arguments of a call to a static function are loaded in another order. A callee that
one caller treats as clobbering ecx and edx while another relies on it preserving them is in another object, even
within one class (0x3D370).

**What changes it.**

- Match the same-unit callees first, and leave no empty or partial stub in a unit, since a stub is a known callee with
  the wrong register use.
- Put the function in the right object. `CActBase::CActBase` gives the original bytes alone, but differs at +0x06 as
  soon as `CActMan::InsertActionExecList`, a small leaf, is defined anywhere in the same unit, before it or after it. The
  `drawMany*` functions behave the same way with `CActMan::initSortDrawList`. That is why `Action.cpp` ends at 0x12210
  and CActMan has an object of its own. 0x5D3B0 likewise decides seven functions of KeyframeAnimation. The cubic curve's
  constructor at 0x15F280 treats its base's constructor at 0x15F1C0 as unknown, because the base ends its object at
  0x15F1F0.
- A callee that is compiled after its caller counts as unknown even in the same object. CSaveMenu's GetHeaderIndex
  (0x67850) is defined in its class, so it is compiled late and ConfirmItem reloads ecx after calling it.
  `__declspec(noinline)` on a same-object callee has the same effect, and `#pragma inline_depth(0)` keeps a call to an
  empty base function that would otherwise be left out.
- For a static helper, sweep its parameter orders, keep those that leave the helper exact, and choose among them by its
  callers. Stack parameters keep their order among themselves, and the others are free. The swizzle helper at 0x14EE50
  shows how much this matters. Written `(flags, size, dst, src, depth)`, it makes both level loaders load the source
  into edi and the destination into ebx ahead of the width and the flags, which pushes the description out of ebx and
  the width out of edi and turns the loaders' own conventions over. Written
  `SwizzleLevel(BYTE * dst, BYTE * src, UINT size, DWORD flags, UINT depth)` the helper has the same code, and the
  loaders load the flags and the width first, as the original does. 60 of the 120 orders keep the helper exact.
- The position of the stack argument counts too. 0x5E620's helpers, as `(base, node, out, layer)` with the result first
  for the rotation helper, push the node behind two register arguments, so the loop reads it from its slot at each
  call. 0x5E480's three helpers are `(aKeys, a, bKeys, b, node, out, t)`.
- Once the conventions are right, the shape of the caller decides the rest. The MGameGL level loaders (0x14EF20,
  0x14F1E0) need a member read once into a local ahead of its first use (`DWORD flags = desc->flags;` ahead of the width
  puts the flags in the saved register and leaves the level without one), one `return` behind an if/else-if chain for
  the arms whose paths end alike, the ends written out in each arm where the original has an epilogue per path, and the
  original's order for the two statements whose shifts share a count.

**Calling conventions and returns.** VC7 flushes deferred argument pops (`add esp, n`) before a call to a `__fastcall`
function and not before a `__cdecl` one. PopMatrix takes no arguments and has the same bytes either way, but
PushMatrix's callers pop `rint`'s argument ahead of the call (0x11EAF0), so both are `__fastcall`. PushIdentityMatrix's
convention doesn't show, since no caller changes by a byte either way. A caller that loads ecx before a call that
otherwise looks `__stdcall` is calling a `__thiscall` member that ignores `this`
([Classes](smilebit.md#classes)). A callee declared `void` or global where the original's callers use a return value
or `this` changes allocation too (CharacterGridMenu's cursor functions return the neighbouring cell).

Which callees a caller knows follows the order the unit is compiled in ([The back end's walk](layout.md#the-back-ends-walk)).
Because identical functions are folded at link time, a call target in the image can also be the surviving copy of a
function defined in the caller's own object, so a caller can have known a callee that seems to live elsewhere.

## Register assignment among variables

**Symptom:** the same instructions, but two values swapped among esi, edi, ebx and ebp, or the scratch registers rotated
by one.

Counting uses doesn't decide it. Ranking webs by their number of occurrences predicts the order esi, edi, ebx, ebp for
5,794 of 8,082 pairs of saved registers in 2,361 matched functions, and gets 1,724 the wrong way round. Weighting uses
inside loops by 2 per level gives 5,933 right, 482 tied and 1,667 wrong, and larger weights do worse. The allocator
(color.c in C2.Dll) works as follows.

### Webs and their numbers

A web is everything that could live in one register: a variable, a temporary, or a constant used more than once. Webs
are numbered. `this` and the parameters come first, then variables in the order they are first assigned (a declaration
alone doesn't count), then the values the compiler names itself, common subexpressions among them. The numbers break
ties and decide several orders later on.

### Scores

For each block a web is referenced in, the web's score gains `cost × N × W`. For each block it is only live through, it
loses `N × W`. Here `cost` sums the web's references in the block: 2 for an ordinary reference, and 1 or 0 where the
instruction can take memory or an immediate just as cheaply, as with a constant that is compared or stored. A second
cost table is used behind a mode flag and isn't identified. `N` is the number of webs referenced in the block,
including constants that never get a register, and `W` is 1 outside loops, 2 inside a loop and 4 inside a nested loop.

So a web's score rises with every web that shares its blocks, and a long-lived value pays for each crowded block it only
passes through. Scores are taken before equal reads and copied statements are merged, which is why the way the source
is written matters even when the final code is the same.

### Order

Webs get registers in descending order of score. A web whose plain sum of `cost × W` is zero or less gets none. A web
referenced only inside memory operands is passed over at its turn and gets whatever is left at the end. `mov ecx, list`
ahead of a call is a plain use and gives it its turn (0x177E40, 0x175DC0).

### Choosing a register (0x1072D999)

A register is free for a web when no interfering web holds it and nothing in the web's range clobbers it: a call
clobbers eax, ecx and edx, and an inline `rep movs` clobbers esi, edi and ecx. Each free register starts at 0. For each
neighbour that has no register yet and whose sum is above zero, each of the neighbour's preferences adds its count to
that register, if the register is still free for the neighbour, and a neighbour with exactly one register left adds 100
times its sum. The web's own preferences are subtracted. The lowest total wins, and ties go to the first of eax, ecx,
edx, esi, edi, ebx, ebp.

So a web passes over an eax that a waiting neighbour wants. A 64-bit pair has its high half in ecx and its low half in
eax, because the high half is taken first. Of the webs limited to ebx or ebp, the first in score order gets ebx.

### Preferences (0x1072A477)

While blocks are scored, a move or an address computation (op 0x12) between a web and something that has a register
gives the web that register as a preference, in either direction. `index = object - 0x101` prefers the register of
`object`, and `mov eax, position` before `cdq` prefers eax. A base register in the memory operand of a `mov` counts as
the other side of a move, while that register is free.

The first scoring comes before any assignment, so only fixed registers count then: a call's result, `this` in ecx,
`cdq`'s eax. Blocks are scored again when an assignment leaves a neighbour with no free register (0x1072DD67 returns
that neighbour, and the driver splits it and rescores). Webs assigned before that take the first free register, and
webs assigned after it may follow a copy, giving `add ecx, -0x101` against `lea eax, [ecx - 0x101]`. So lowering the
score of the web whose assignment ends a round moves registers in arms that never mention it.

### Splits

A web with nothing free is split around whatever is in its way, and its pieces are scored in a later round. Each piece
begins with a reload from a stack slot or from the parameter's home, and a store goes before it where needed. An address
based on `this` is computed again instead of being spilled.

- **Where a web is cut** (0x1072C483, with the compare against 7 at 0x1072C864). When a web gets its register, its
  blocks are walked forward and each block's instructions backward. At each instruction the allocator counts the live
  webs that have a register, the web itself, and the register-less webs the instruction uses. When the count reaches 7,
  every register-less web that is live there but not used by that instruction is cut around it (the splitter is
  0x10730C50). A value is only cut where it passes through a crowded instruction, never at one that uses it, and a
  piece of a value from memory starts again with a load at its next use.
- **What a piece costs.** A piece starts with a load (op 0x268; a store back is op 0x269), and each load takes 2 × the
  block's weight off the piece's sum. At zero or less the piece gets no register.
- **Reload order.** Webs are split from the highest number down, and their pieces are numbered as they go. The loads of
  pieces that start in one block come in piece order, so of two adjacent reloads, the value numbered later comes first.

### Scratch registers of temporaries (0x10757EDC, choice in 0x1075667D)

A value without a register is loaded where it is used: a read of a home slot, an address for a push, the pointer of an
indirect store. After allocation, in instruction order and before blocks are moved, each such temporary takes the next
of eax, ecx and edx after the last one handed out, skipping registers that are busy. The position starts at eax and is
never reset. Byte values have a rotation of their own, and a temporary that copies a register takes that register when
it is free, without using a turn.

So one temporary more or fewer turns every scratch register behind it. Two halves read first hold eax and ecx, so later
moves take edx (0x175DC0), and a rotation of three registers can come down to the order of one pair of statements
(0x1BCD16). The rotation runs on across switch cases in code order, so one extra load early in a function shifts every
later case by one register and decides which copies of a write can be shared (0x585E0). The first temporary that is a
register off from the original marks the place where the original has one temporary more or fewer.

### The split pass (0x10756AD3, choice in 0x1075703E)

After that, each block is walked backward from its end, and each compare, push and ALU instruction with a memory operand
to split takes the next of eax, ecx, edx, esi, edi, ebx, ebp that the function already uses and that is free at that
point. So the register in `mov r, [m]; or r, c; mov [m], r` depends on what follows it in its block.

### What changes a score

- **A member read twice counts twice.** `int next = p->next[n];` is one reference where two reads of `p->next[n]` are
  two. 0x110B40 and 0x110330 keep the x table ahead of the digit pointer only with the local (180 against 144). The sign
  is two loop pointers sitting in each other's saved registers. Count the reads in the source, not the loads in the
  code.
- **A mask tested bit by bit is one more value in its block.** `(f & 1) || (f & 2)` becomes `test x, 3` later, but is
  scored as two tests. 0xB9D20 needs that form in its loop, and ahead of the loop
  `if ((f & 1) || (f & 2)) {...} if (f & 3) {...}`, with the second test threaded away. Written once, in either
  spelling, the flags score 16 against `out`'s 20 and `out` is taken first. The sign is a `test cl, K` on a loaded
  register among memory tests of the same mask: the test reads memory where no scratch register holds the mask, and
  `mov ecx, [...]; test cl, 3` where one does.
- **A store written in every arm counts in every arm**, even though the code ends up showing one. 0x165AB0 and 0x1656D0
  write `idle = false` in each arm, which puts `idle` in bl and makes the pointer to the counts be rebuilt with `lea`;
  with a single store, `idle` scores -106 against -90 and stays in memory. 0xC0050 writes
  `if (node == goal) { list[kept] = node; kept++; } else if (cost < best) { list[kept] = node; kept++; }`; with `||`
  and one arm, the count (32) loses edx to the strength-reduced list offset (76). 0x16CFF0 erases from its `std::list`
  in two arms. It also works the other way: 0xA71A0's tail is one store reached through a flag and a `goto`
  (`BOOL keep = TRUE; ... if (!keep) this->unk_0x74 = NULL;`), scoring 191, where four written-out stores make `this`
  outscore the loop's node (199 against 193).
- **A store written in both arms of a test counts in the test's block.** 0x13C070 (adxstmf_stat_exec) stores `st` into
  `stm->unk_0x20` in each arm of `if (st <= 0)`; written once ahead of the test, the chunk's address scores 45 against
  46 and loses ebx. A value spilled across a call while a pointer holds a callee-saved register needs that pointer to
  be a local with enough uses (0x13C070). In 0x13B610 the state is set once behind the if/else, which keeps `sji` and
  the header size across the copy and reloads `sjd`; set in both arms, `sjd` scores 41 against the size's 24.
- **A flag set again where it is already set still counts.** 0xB8A60's second `ok = TRUE` leaves no code but raises
  `ok` from 31 to 34 against the turn locals, so `ok` takes edi and shares it with the 1 that state 0 stores. The order
  of state 0's statements then sets the numbering of its reads: with the state set first and the angles ahead of the
  velocity, one `lea` and the order of `fld position.z; fadd velocity.z` come out as in the original. Write such a
  statement where the original's references are, and let the compiler thread the repeated test away.
- **A choice written arm by arm is more blocks.** `if (!c) n = a; else if (a < b) n = a; else n = b;` is five blocks,
  where `n = a; if (c && n >= b) n = b;` is three, with the same instructions. 0x13E790 (mwlRnaStartTrans) needs the
  three arms, mono taking its one chunk's length and stereo the shorter of two, so that `max`, made at entry, drops to
  90, below the first loop's cursor at 91. The cursor then takes edi, `i` takes ebp, and `max` is split around the
  loop. The sign is a loop whose registers differ while its instructions don't. This function's original allocation
  also appears with one web fewer in the entry block, two fewer in a block of the clamp, or one more in each loop, so
  the point where the allocator decides is a few points wide.
- **A call shared behind a switch.** 0x79520's case 3 ends with `break` into the call behind the switch. With a
  `return` of its own, the page (28) loses ecx to the page pointer (31).
- **Nesting decides where a long-lived web is cut.** 0x54750 keeps `this` in ebx up to the 0x400 block when that test
  stands at the top level behind the nest of `if (unk_0x264 == 0) {...}`. Nested inside it, `this` is cut at the
  outermost test.
- **Piece loads inside a loop are expensive.** In 0x14F340 the format, compared in a table search through a walking
  pointer, has two loads in the loop at 2 × weight 2 each, 8 in all, against references worth 8. The piece gets nothing,
  and the zero keeps its register to the end of the function. Written as `for (i = 2; i < 8; i++) ... table[i]`, the
  piece behind the loop takes esi. The sign is a parameter that the original loads into a saved register right ahead of
  a call.
- **The web whose assignment ends a round.** In 0x1626C0 a second test of `part` drops `hr` from 20 to 16, below the
  button indexes (20, 20 and 18), and the button indexes take eax. A flag that takes one of the two `hr = S_OK` out of
  the arms drops it to 10. The sign is the arms' index registers flipping between eax and a parameter's register when
  an unrelated arm changes.
- **The crowded point.** 0x177E40 copies the node's start whole
  (`StreamPos start; start.QuadPart = it->start.QuadPart; ... it->end = start;`), which keeps one more value live
  across the split, so the low half of `range->end` is cut there and the high half kept. The sign is one half of a
  64-bit value read again just before it is stored.
- **Numbering.** 0x19970 tests `node->model` in place and assigns `model` behind the test, so the kept value is the
  compiler's own subexpression, numbered after the vertex pointer, and the two reloads at the bottom of the loop come in
  the original's order. Declaration order makes no difference.
- **64-bit values.** A 64-bit local read from a member is that member read again at each use, unless a store that may
  alias the member comes in between. Any store through a pointer counts as such a store, and a store to a local struct,
  even through an inline helper's pointer parameter, doesn't. When it is a web of its own, it is taken ahead of the
  tests' values, low half first, because its two references stand in one crowded block, and the copy gives the test's
  value a preference for the same register that the others pass over. Reads through a helper's node or iterator
  parameter aren't shared with the caller's `it->` reads, while reads through a parameter that is the caller's own
  pointer are.
- **By-value parameters of an inline helper.** In one arm of 0x175DC0, two of the three 64-bit copies run low half then
  high half through one register, and the third has both halves loaded at the top of the arm into two registers and
  stored at the end. None of the three uses the halves the tests have just loaded, although the other arms' tests do.
  That is `splitRange(&*it, &copy, range, it->start)` with the three copies inside the helper: a parameter taken by
  value is read where the call stands. A local for that parameter is moved down to its use, and a `ULONGLONG` passed by
  value is the test's value again.
- **Inline copies.** A value kept across an inline copy is one of the two best webs for ebx and ebp, and the other webs
  are reloaded after the copy.
- **Copies at the top.** `Sint16 *d = dst;` or `T * self = this;` at the start of a function emit no code but renumber
  the webs. They show up as an argument loaded at entry (0x141980, 0x1419C0), the base and index of the stage-object
  constructors (0xA87E0, 0xAA180, 0xAB2A0), and in 0x13FBC0. Which of them a function needs differs even between
  siblings. An extra local copy of a parameter, `UINT rest = value;`, keeps it in the register it is loaded into at
  entry (WriteDigits).
- **Declaration order of initialized locals.** CheckFlagCondition and WriteStateFlag compute three locals from one
  parameter. Declaring `bCondition` first puts `this` in edi and uses one more register; declaring it after `dwIndex`
  and `dwList` puts `this` in esi and the flag in edi behind `push edi`. Both also need `dwIndex & 0x1f` for the shift
  rather than `(dwCond >> 3) & 0x1f` computed again. The order of two zero initializations decides which variable lives
  in a dead argument's slot and which in a register (`ActFlag = 0;` before `absent = 0`, 0x10C2B0).
- **Naming a value used once.** A local read once, or a quotient named against written in both arms, changes the
  assignment (0x13CB20, 0x13CE30).
- **How a value is reached.** `if (call(&found))` with the found pointer copied inside each branch hoists the load and
  tests eax, where one copy before the `if` compares with a zero register. Of three `|=` stores to different arrays at
  one index, the order decides which array is loaded early into a register (the spawned, collected and held arrays of
  Reset).
- **Pointer locals in sibling loops.** One function-scope pointer, against a block local in each loop, changes how other
  spill temporaries pack (0x1BE50, where the frame goes from 0x138 to 0x134; try the combinations loop by loop). An
  address-taken temporary vector declared as a block local in each branch changes slot order against a vector with the
  same count (0x1BE50's `delta` and `projTo`). A BOOL local for a float `&&` or `||` continue test, with nested `if`s,
  sets the registers of that function's whole loop head.
- **Smaller effects.** `int k = 0;` written before a computation; a named local for a value pushed after a member load
  (`eACTID id = ...`); the parameter used as the walking pointer; a pointer local for a copy (0x18260);
  `cmd->args[k]` against `calls[index].args[k]`, which read the same memory but number temporaries differently (the
  original mixes both spellings); float locals used once (0xB7870, 0xAFA90, 0xB94B0); a statement duplicated into both
  arms (0x14CE0, 0x120180).

### What changes the rotation

- **A statement written on several paths** has a temporary in each copy, and each takes its turn before the copies are
  merged. 0xDEE50 ends its state (`state = 0xB; owner->counter = 0;`) in three places, and 0x1008E0 writes state 1's wait
  out in state 0. The sign is registers that are one turn off from some point on, and a jump into the middle of a
  merged tail.
- **A local for a value passed once** belongs to the allocator and takes no turn, so read the value where it is passed.
  0x79BE0 draws in each arm with its string read in place. A string chosen in two arms and passed behind them gives
  the code one temporary more.
- **Arguments of a call through an inline wrapper** are the allocator's too. 0x14F720 and 0x1549A0 call
  `Direct3D::CheckDeviceFormat` and `CheckDepthStencilMatch` through d3d8.h's inline methods (0x14D4C0 does the
  same). Only the wrapper methods that are called need declaring; the device methods that take addresses of locals make
  no difference.
- **`c ? a : b` on a compare** makes the setcc's zero an int that takes a turn, while an if/else converted to setcc has
  it as a byte and takes none (0x14F340, `bytes = (format == 0x30) ? 2 : 4;`).

## Zero and constant registers

A constant used more than once is a web like any other ([Register assignment](#register-assignment-among-variables)).
The zero's score is often negative, and it comes after the source's variables. A later step (0x10757916) takes constants
back out of callee-saved registers. For each callee-saved register that holds only constants, it sums the cost of each
reference, shifted by loop depth, and subtracts one for loading the constant. A store of the constant to memory costs 1,
and a compare or a move into a register costs 0. When the sum is under 3, every constant in that register goes back to
being an immediate (0x1076B733).

So a zero that lives across a call (in ebx if any of its stores is a byte store) needs four stores outside a loop to
keep its register, while a zero in a scratch register isn't subject to the rule and two stores are enough. Stores
count and compares don't. Two things add a store the code doesn't show:

- **The same store in both arms.** It is merged into one store ahead of the branch, but only after the count. 0x13BF90
  clears its byte count in each arm (`if (size == 0) { x = 0; ...; return 1; } x = 0; ...`); written once, the zero
  stays an immediate. Identical zero stores in both arms are hoisted and make a zero register, so `and [mem], 0` in each
  arm means the two stores differed (0x1BE198).
- **The final block copied into its predecessors** before allocation (0x10721C9D). This happens when the last block has
  one or two statements (a returned value counts as one) and no call, and the number of predecessors times statements
  is under 9. Two `return` statements end in an empty block, and then nothing is copied. A tail of three statements is
  copied only after allocation, in phase 2 of the block move
  ([Block layout](#block-layout-tail-merging-and-cross-jumping)), which is too late to count. 0x142940's last clear
  counts twice this way. The copies are also where one path reloads what the others hold: 0xDBFA0 ends with one store
  through `this->owner` behind `if (++counter > 0xB4) { if (yaw - owner->yaw == 0) state = 2; }`, with no `return`. The
  store is copied to the three paths, two of which use the owner loaded for the test, while the path that took the
  unequal branch reads it again.

**Symptom:** 0 or a small constant in a callee-saved register (`cmp reg, ebp`, or `push ebp` for a zero argument)
where ours has immediates or `test`, or the reverse.

**What changes it.**

- When one path of several repeats a load, write the statement once at the very end of a function with no `return`.
- `= 0` alone can create the zero register, while a local named `zero` is propagated away. A store written once after
  an if/else and copied into both return paths can create it for the whole function, and the same store written in
  each path with early returns gives immediates (0x9D5E0). A zero register that only ours has points to an extra zero
  store (0x1585D0).
- `for (i = 0; ...)` with `i` not set before keeps a zero register (0x27F70). After a call, compares go back to `test`
  and immediates unless the zero is a live variable (0x27DC0).
- An extra variable live across a call moves the zero. A function-scope local spanning both arms can take its register,
  where one block-scope local per arm frees it (0x8CB40).
- A call's result stored and tested again is compared with the zero register (`cmp eax, edi`), and one tested once
  gets `test eax, eax` (0x156E70, 0x15B0B0, 0x158030). `x = default; if (c) x = f(); if (x)` gives
  `cmp reg, zero-reg` (0x521B0). A switch bound held in a register serves later stores of that value in code the switch
  dominates (0x129180).
- The zero register is shared between uses in the same block, such as `new != NULL` and the exception state store,
  or `i = 0` and a following `count > 0` when `i` comes from a dominating block.
- The zero register is decided over the whole function, so one zero test spelt differently elsewhere (a member test
  plus a helper against a macro) can move it and rotate the registers of an unrelated loop (0x4DB30).
- The search form `for (n = 0; n < count; n++) if (a[n] == v) { x = n; goto found; } x = 0; found:` puts the zero only
  on the not-found path (PlaceSelectedPlayer). A hand-written guard with a `do`/`while`, or `x = 0` before the search,
  keeps a zero in a callee-saved register instead.
- Other constants work the same way. The bound 0x12, stored once per test, takes ebx ahead of the zero (0x73C20). A
  hoisted constant is split, and loses its register to a later constant, when its range has a long stretch where it
  isn't live. That stretch is counted in branch blocks, not in calls or stores: in 0x129180, 25 to 31 extra branch
  blocks in states 4, 5 and 2 decide it.
- A `for` loop zeroing an array gives ascending stores and no zero register (0x4B6A0). Two neighbouring zero words can
  be an 8-byte `memset`, which stores the first as an immediate with the zero in a scratch register (0x1439D0). A clamp
  on a member reads it back and keeps the store before it (0x140F00).
- Constants whose stores interleave in the source take different registers. 0xD15D0's
  `a = 1; axis[1] = 1.0f; b = 1;` puts 1.0f in ecx and 1 in edx, and the zero of the cleared rotation finds ecx free
  ahead of them. With the ones written first, the 1 takes ecx.
- Stores that end both arms of an `if` are lifted above the branch in reverse source order, so to get A then B, write B
  then A in each arm (0x9DBD0).
- The order of an if/else decides where a zero's piece ends. 0x176850, written
  `if (SetFilePointer(...) == (DWORD)-1) hr = ...; else if (ReadFile(...)) ...; else { clears; hr = ...; }`, ends the
  zero at the clears in esi, `hr` follows, and the test is `test esi, esi`; with the success arms first the zero is
  carried to the test in ebp. Where `cmp reg, zero-reg` stands for the original's `test`, try the arm orders of every
  test between the zero's first use and that compare.
- In 0x1766D0 the success web scores 16 against the argument's 15 when `hr = S_OK` stands in the arm. Behind the test
  of the result it scores 10 against 11, so the argument takes edi and the success value ebx. There the -1 stays in ebx
  with a constant sum of 1: the "under 3" rule only applies to a register holding nothing but constants.
- A BOOL local for an `x & 0x80` test keeps `test al, al; jns`, where the mask written in two tests of one condition
  hoists `mov al, 0x80`.

## Values: locals, members, copies and temporaries

Copies are propagated before the webs are made, and user variables are allocated before the compiler's temporaries. A
local that is read once becomes a temporary, and a local that only names a value holds a register for its whole block.
So which variable a value lives in moves registers throughout the function.

- **Delete a local before trying anything else.** 0xDA5B0 has no locals for tail and head
  (`for (index = this->tail; index != this->head; )`); a copy appearing after propagation gives `mov edx, ebx;
  cmp edx, ebp`, with the reads at the bottom of the loops staying memory operands. 0xDA3E0 writes
  `this->head++; if (this->head >= 0x3C)`, which gives `inc edx; mov eax, edx; cmp eax, 0x3c; mov [esi+0x5c], edx`.
  0xBE4E0 calls through the expression where a `vtbl` local would hold a register. `w = w1; w /= blk;` and `w1 /= blk;`
  differ the same way.
- 0x659C0 is an exception to the rule that a local read once becomes a temporary. Its rereads come from plain locals
  read once (`UINT held = g[i].held; UINT start = g[i].start;`, the four mask statements, the down mask stored last), and
  taking out or forcing any one of them moves every register.
- **A member stored and read back.** `mov edx, [edi+0x18]; mov eax, edx` or `mov eax, ecx; mov eax, [eax+0xc]` is
  `this->m = file->m;` followed by a read of `this->m` (0xCE9D0, 0xF08E0, 0xE0440, 0x31560).
- **A member read twice is not a local read twice.** A member loaded and then copied register to register was read once
  into the local and once beside it: `start = position; end = (position + count < size) ? position + count : size;`
  (0x176850). `a->x + a->y` gives `lea eax, [ecx + edx]`, where a local gives `add` (0x16CFF0). `mov eax, edx;
  mov cl, [eax]` is a pointer read from memory in both places. A list head read through a second path is not reused
  (`streams.begin()` against `this->streamHead()`, 0x16CFF0). A factor read through the handle at both uses stays in a
  callee-saved register, with the products computed ahead of the pushes (0x141A00). The reverse matters too: a member
  read into a local and used twice is not the same as the member written twice, so sweep each such local on and off.
- **A local that never gets a register**, read from its slot at every use while the register it would have had holds a
  zero, has the uses beside its definition written with the variable it was set from (0x178F40: `total = got1`, then
  `position + got1`; 0x13E790).
- **Which operand is loaded first.** `offset += this->start` loads the parameter first, and a local for the sum loads
  the member first (0x176E30). Masked tests on the member each time, `(x.wButtons & 0xf) == 1`, give a dword load, and a
  `WORD` local gives a word load (0x167180). `if (++n > limit)` loads `limit` before the increment.
- **Width of a compare.** `x == 7 || x == 7` keeps a dword compare where a single `x == 7` narrows to a byte compare.
- **A local some path leaves unset** (C4701) is homed in a dead parameter slot and loaded at the join (0xC1530,
  0x2A640), where `heading = param;` loads once at entry. A value in a dead parameter's slot is a local declared later,
  `float along = travelled + distance;` (0xC1820). A parameter's address kept outside its struct
  (`T * in = src->keys; f(&in, &cursor)`) also goes into a dead argument's slot.
- **A value with one use is put into its use**, across blocks, and the constant of a chain of `+` and `-` goes to its
  end however the source spells it. Only an assignment in between, to a variable the value was made from, stops that:
  `other = to + 0x8000; to -= from; other -= from;` (0x5D3B0; the sign is a slot stored and then changed in memory). A
  value set in both arms of an `if` or `?:` is not folded: `row = set + 1;` in each arm gives
  `lea edx, [ebp + ebp*4 + 5]`, where `DAT[entry + (set * 5 + 5) * 2]` folds the row into the displacement (0x1354C0).
- **Holding a value.** To compute a value early and store it late, compute it, store something else, then store it:
  `n = size - initial; Flags = 1; TransferLength = n;` (0x1BEF77). `x = a - b; ...; x--;` moves the subtraction down to
  the `x--` and spills its operand, so write `x--` beside the definition. `this->current = 0;
  this->lists[this->current][0] = x;` stays behind the store, where a literal index is scheduled ahead (0xC02D0).
- **Two fields from one load**, with the second store sunk (`mov r2, [m]; mov r1, r2`), is `a = x; ...; b = a;` written
  after the resets in between. A chained `a = b = x` loads once into one register (the CPlayer constructor, 0x84200).
- **A call argument formed in eax after `||`** was assigned inside the condition, `(t = expr, f(t))` (0xD3B30). A BOOL
  local for a range test keeps an earlier load ahead of it (0x4AF30).
- **Aliasing.** A load that must stay behind stores goes through a pointer: `float * gains = this->gains;` (0x1162E0),
  and `float gain0 = gains[0]; gain0 * gain0` gives `fld st(0); fmulp`. `UINT * flags = &this->flags; *flags &= ~X;`
  gives the in-memory `and`, and a store through a pointer to a member keeps stores in order in each arm where VC7
  would otherwise merge two of them above the test (0x8E5A0, a stand-in). Fields of a sub-struct written through a pointer to it aren't told
  apart from the parent's members (0x1BD50A). Read through such a pointer, a field is read again after a store through
  the parent (ADXB_EndDecode, 0x142BA0), and a field read through the pointer and again through the parent is two
  values, so the first keeps a register (ADXB_EvokeDecode, 0x142A40). Where the original reads a member again that VC7
  would merge, look for a struct inside the object and a pointer to it. A global reached as
  `*(T *)((BYTE *)&g + 8)` keeps every pointer store in order around it, where plain statics don't (0xBE280), and a
  cast of a member's address doesn't either. A member updated in place in each arm keeps the store before the join
  (0x666F0).
- **Struct views and copies.** A struct copy written as a pointer-view store (`DWORD * dst; dst[0] = k;`) lets a member
  load stay next to its ALU operation and fold (0x4BF70). `*(D3DVECTOR *)arr = *p;` copies a float array through ecx,
  edx and eax (0x55DD0). Which of several word members gets a dword load depends on the struct's packing (0x167180).
- **Block-scope locals and hoisting.** A block-scope array that is `memset` and then has its address taken lets the
  compiler hoist unrelated loads above the zero stores; declared at function scope it doesn't (0x21B20, 0x22010). An
  address-taken struct local behaves the same way: at block scope the loads move above its stores, at function scope the
  stores come first and the loads are read again (0x128C00). A struct local at the top of a function fixes the copy
  order of its members (0xD87E0).
- **Shared locals.** Two branches that compute the same kind of value before an inline helper can share one local
  declared outside both: a single `DWORD trailColour` assigned before each call lets the compiler reuse the
  float-to-integer conversion slot and reproduces the frame (0x63BA0). A short call ending each branch of an if/else
  chain (`vNormalized(&v, &v)`) is merged into one call, which fixes both the order of the argument `lea`s and the
  frame order of address-taken locals (0x62520). An if/else whose state store should be the tail shared with an earlier
  branch lists that branch last (0xC31B0).
- **Bitfields.** Each store of a bitfield word that the original keeps marks a read between two groups of field
  assignments, through another pointer or a read-modify-write of a byte local (0x1C3685, `dataToggle ^= 1`).
- **Forced reads.** `void * c = *(void * volatile *)&context;` loads a parameter at entry (0x1559D0, a stand-in).
  `volatile` on a pointer parameter changes the mangled name, and on a scalar it is safe. A forced read in a compare or
  divide stays a memory operand unless it goes through a `__forceinline` function, and it stops plain reads of the same
  value from sharing (0x685E0, 0x688B0).
- **Float members.** A float member declared as an integer and read through `*(float *)&` is scheduled differently
  (0xF1480, 0xCCAE0), so declare it `float`. Where a cast does change a float read, it acts as parentheses, a float
  local, or an inline function returning the member by value would; returning a reference gives the plain read (0xEF0E0,
  0xDE0B0).
- **Parentheses** around a float read or product can turn operands and scheduler ties far behind them:
  `ATan(-(o.x), -(o.z))` and `(a * b) - (c * d)` (0xB99E0), `ATan((d.x * -1.0f), (d.z * -1.0f))` (0xB46E0, 0xB4A70),
  `if ((t += 1.0f) > 299.0f)` (0x129180). Most parentheses change nothing.

## Callee-saved push placement

VC7 pushes a callee-saved register only where the path that needs it starts, so an early-exit test can come before
`push ebp` or `push edi`. That shrink-wrapping needs a single block of pops. A direct `return` inside a block brings
every push back to the entry. Each edge into the return gets its own copy of the return value only up to about 8 edges
(0x10783FED). Smilebit's MUSASHI code is written in the form that keeps pushes late
([Control flow](smilebit.md#control-flow)).

**Symptom:** `push esi`, `edi`, `ebx` or `ebp` at entry where the original pushes after an early-exit test, or the
reverse; failure epilogues at the end of the function.

**What changes it.**

- **One result and one return.** One result variable at function scope, assigned on every path, one `return hr;`, and
  `break` out of loops (0x17BE70, 0x17A3E0, 0xC29C0, 0x165130, 0x17B3E0, 0x171B50). Partial versions of this form look
  worse than none. Return after a loop rather than inside it (0x164350). An explicit `else { return X; }` after a large
  then-block keeps that return in place (0x17A3E0). Written as the `else` of the test it stands in, rather than as a
  `return` inside the test's block, the result leaves ebx saved behind the first tests (0x171B50).
- **Success first.** The success test is the then-branch, failure arms come after success arms, and an if/else-if chain
  has one join (0x164530, 0x163CD0, 0x1641E0, 0x161E70, 0x151B00, 0x155A60). An `hr` the original leaves unset on a path
  that can't happen stays unset (0x1646C0). A test whose failure returns right behind it in the code has the failure as
  its then-arm.
- **The next step behind a test of the result.** In MUSASHI's sound library, the work after an allocation sits behind
  `if (hr >= 0)`, which gives `hr = S_OK` a block of its own and sets the registers (0x1766D0, 0x178C40, 0x174CB0,
  0x16C310, 0x179C70, 0x174760, 0x161B00). 0x174CB0 is
  `if (data != NULL) hr = S_OK; else hr = E_OUTOFMEMORY; if (hr >= 0) { capacity = size; length = capacity; state = 3; }`;
  with the stores in the allocation's own arm, the zero of the high word is a second `xor`. The signs are a success value
  crossing a call in a callee-saved register (`xor ebx, ebx; call strncpy; mov eax, ebx`), a failure constant carried
  across a call (`mov edi, 0x8007000E; call CloseHandle; mov eax, edi`), and an epilogue per path. A failure preset
  with a `break` out of a search loads it ahead of the loop (`mov eax, E_FAIL`, 0x179DB0).
- **Where each result is set.** 0x16C310 has one result in the caller around the inline seek, and its seek is
  `(format->nBlockAlign > 0x40) ? format->nBlockAlign : 0x40` with the end as the member, since a local for either
  value moves the registers of one copy and keeps two copies from merging. 0x179C70 sets `*out = NULL; found = 0;
  hr = E_FAIL;` ahead of its search and leaves it with `break`. 0x174760 sets the not-found code ahead of its search,
  `hr = S_OK` ahead of the `AddRef`, and declares the iterators in the case that needs them. 0x161B00 sets `hr = S_OK`
  right ahead of the `resize` whose failure it then becomes, leaves its loop with `break`, and releases or undoes by the
  result behind it.
- **One return value.** The return block is copied into its predecessors before allocation, so a function returning 0
  with two different zeros (`mov eax, edx` and `xor eax, eax`) has one result and one return (0xB99E0).
- **Joins and limits.** Separate `return -1;` statements keep pushes late, and an `||` join moves them (0x651E0). A
  second loop limit belongs in the `for` condition rather than in an early return (0x1ED60). A tail per case (three
  cases with a jcc each) sends the push to the entry, and one shared test after the switch does not.
- **Loops that fail.** `if (r < 0) break; } if (r < 0) hr = r;` puts one push at the entry and one behind the first
  test, `hr = r; break;` inside the loop keeps both behind it, and `return r;` brings both to the entry. In 0x161A90 the
  stack order esi, edi, ebx with edi saved in the entry block means the loop breaks only on a device that fails, and
  `hr` takes the result in a test of its own behind the loop.
- **Split values.** A variable that is in a callee-saved register in one region and reloaded from its slot elsewhere
  decides the placement (0x1C2F70, 0x1BE43B). A push that follows one value's live range inside an inner block (0xB7FE0,
  ebx for one call) is register assignment, not placement, and no spelling of the returns moves it.
- **Push order.** VC7 pushes in a fixed order. A function that saves ebx, esi, edi, ebp in that order, the reverse of
  the compiler's, is hand-written assembly (0x15AB50).

## Stack slots and frame size

**Symptom:** the same code with other `[esp+N]` offsets, or a frame 4, 8 or 0x10 bytes off. Pure slot differences are
rare: of 340 near-misses measured, one differed only in slots (0x170970), and 31 had a different frame size.

VC7 lays the frame out as follows (0x1075A6D7). A model of the rule gives 0x18920's frame exactly.

- **The count.** Every operand that names a frame symbol is counted, in the code after allocation and the split pass,
  and before threading, cross-jumping and tail merging, so a store written in both arms counts twice. There is no
  weighting for loops or branches, dead stores don't count, and temporaries that share a spill slot are one symbol. A
  spilled `this` is probably counted before its reloads are inserted.
- **The list.** Symbols are listed by size ascending, then count descending. Of equal counts, the first is the one
  reached first in code order, which is the one whose last reference comes first (0x107595C5). Declaration order and
  first use make no difference. This key places 1,289 of 1,356 pairs of slots in the matched code, and 297 of 327
  functions come out in full list order. Reference count alone gets 63%, and breaking ties by first reference gets 42 of
  71 ties right where last reference gets 66. Size goes first, so an `int[3]` with 16 references stays above an `int`
  with 1. Equal counts reloaded at one place stand in the numbering order of their pieces
  ([Splits](#splits)).
- **Bins** (0x1076B3BA). In list order, each local joins the most recent bin at least half its size that holds nothing
  live at the same time as it (the bin then takes the larger size and the summed count), or else opens a new bin.
  Address-taken locals share a bin only across disjoint scopes, such as sibling blocks or the two arms of an if/else,
  and never a function-scope local with a block local. Spill candidates, float locals in memory and `tv` conversion
  temporaries share by liveness. The first bin gets the lowest address. A spill's slot follows live ranges (0x1C3685). A
  shared slot sits where its heaviest member would: 240 of 258 pairs agree with the best member's key, and 216 with the
  summed counts.
- **Parameter homes** are tried first, in list order. A value whose life (from its first reference, not its
  declaration) starts after a parameter's last use takes that parameter's home; of two candidates, the one with more
  references wins. A struct larger than the slot never takes it, and a `new` temporary can. If a local took a home and
  the locals reach 0x70 bytes, the bins are made again without homes. A byte parameter is the smallest symbol, so its
  home is tried first. An address-taken block local can land in a dead argument slot (0x120670, 0x120C70), and loop
  indices go into dead argument slots only when the loops share one index (0x88620).
- **Over 0x80 bytes** of bins, padding not counted, the bins are sorted by count × 1000 / size, highest first
  (0x1079C366), with a quicksort on the middle element that isn't stable, so equal keys follow the order the bins were
  made in. The pairs that break the list key (about 5%) are mostly large arrays with many references placed below
  smaller locals, in frames over this size (0x45450's `m[16]` in a frame of 0x94, 0x8F070's `points`, 0x90640).
- **Alignment.** Bins are placed top down, last bin first. A bin holding a `__declspec(align(N))` local has its size
  and its distance from the top rounded up to N, so the local with a gap above it is the aligned one.
- **Counters.** A counter declared in its `for` is a symbol per loop, and one counter reused by several loops is one
  symbol with all their references.
- **Size.** The frame is the sum of the slots, and 4 bytes is a `push ecx`. Doubles and 8-byte arrays sort after words
  (`float v[2]` is an 8-byte slot after the 4-byte ones, 0xB99E0, frame 0x2C). An 8-byte local array forces an
  8-aligned frame. An address-taken struct reserves its full size even when some members are never written, so a frame
  a word larger than ours with otherwise equal code means a struct is a member short (an animation cursor with an
  `int kind` that only one caller sets) or an array is declared larger than it is used (16 entries with 8 used, 0x7AF90;
  a `char` buffer 0x10 larger, 0x21830; `size[3]`). Block-scope locals overlap slots and set the frame size (0xEF0E0,
  RtlReAllocateHeap 0x120), and the scope of a declaration moves slots (0x105070, 0x162D80, 0x1BE50).

**What changes it.** Change the count or the scope of the misplaced variable.

- One `return found` where two stand (0xA6510). A reused vector given its own local (0xC3410). A reused local split
  into block locals (0x82FB0, where a spilled `this` sorts above a local with fewer references until the local is split
  into independent block-scope webs, which lower each count and still share one slot). A declaration moved into its
  block (0x8C790). A function-scope counter or length shared by many loops moves to the original's slot (0x28C60), and
  one shared function-scope local instead of one per loop shrinks the frame (0x64170). Splitting a reused variable and
  declaring a loop counter in each branch lets them share slots as the original does (0x132600).
- A local shared by several switch cases counts every case's references. In 0x585E0 a member with 6 references beats a
  slot with 4, and only when the slot is shared with other cases for 4 + 2 + 2 does the slot win; 4 + 2, equal to the
  member, still loses.
- Keeping the arguments live gives a `new` temporary a slot of its own (0xEB540).
- 0x170970: a result left unset on one path takes the home of `BYTE flags`, and `DWORD flags` puts it in the original's
  slot.
- 0x18920: `result` and a division temporary tie at 1000. The order needs `toCorner` as one array for both loops, and
  `hitOnEdge`, `corner` and `pieceBounds` as each loop's own.
- 0x15520 (`and esp, -32`, 0x94 bytes): the 16-byte `delta` is the aligned local, the bins come to 0x74 bytes and keep
  list order, with 32 bytes of padding between `delta` and `rotation`. A frame that looks too large for plain list
  order is an alignment gap like this one. There is one `row` and one `i`, and a `column` per row loop, the link loop's
  sharing the slot of phase and length. 0x101600 (`and esp, -16`): the 16-byte gap lies above the bin that the cosine
  and sine, one 8-byte local, share with the curve point, so the aligned bin is `point`; `screen` is declared for the
  whole function.
- 0xB4FD0: `type` and `childCount` tie at 10, and `int child = ...children[k]; if (child != -1)` reloads `type` first
  and gives it a parameter's dead home. 0x54750: a local per block (`int bestPlayer = -1;`) shares one slot above
  `this`.
- 0x1C3685: a spilled pointer takes the dead argument slot until a byte local packed in that slot goes live across the
  spill, and `dataToggle = 2` written before the reload moves `setupBuffer` to the slot it shares with `currentVa`.
  When only a slot differs, ask which assignment overlaps it; its store may be scheduled far from where the source
  writes it.
- Shapes. A pair of locals of one type used together is one array, `T x[2]`, which gets the original's slot order
  (0x16F40, 0x17220, 0x8A1D0, and 0x81860's `pts[4]`). A `D3DVECTOR4` whose w is never set (0x15520, 0x18920). `int
  c[4]` channels keep slots for the elements held in registers (0x11BE20, 0x11FD60). 64-bit out values (0x168130,
  0x16C6A0). A float local copying a field goes through a slot where a `DWORD` local takes a register (0x111320). Shared
  locals reuse conversion slots (0x63BA0) and lock pointers (0x15E8D0). In FillTextGlyph the glyph records are 0x30
  bytes and the glyph and text buffers are function-scope locals, while a block-scope `char text[3]` reuses the
  argument's slot (0x110B40, 0x110330). A pointer used in two loops and declared block-scope in each goes after the
  function-scope counters in the frame (0x1B5C0).

## Frames with EBP

A function that refers to a symbol declared with an alignment over 4 (`__declspec(align(N))`) loses ebp as a register.
If it also reads a stack parameter, it gets a frame pointer: `push ebp; mov ebp, esp`, or with a large frame
`lea ebp, [esp - N]`. There is no `and esp`, which only an aligned local brings. Without a stack parameter, ebp just
stays unused (0x15D90).

The reference counts where the compiler first sees it, so a reference that is later optimized away leaves the frame and
no trace in the code (0x6DBE0, 0xC3A60, both marked). Such a reference is to a global, because an aligned local brings
`and esp` whatever becomes of it, even a float kept on the x87 stack or an int kept in a register. An aligned local that
is never read at all is dropped before the compiler looks.

- **The aligned symbols** are `g_scratchPad` (declared in `SaveData.hpp`; used by Decode, 0x14370, 0x47160, 0x47230,
  0xA6DC0, 0xD27F0, 0xE45D0 and 0xEDC30), `g_fadeQuad` (0x23F20), `previewQuad` (0x50690), `g_identityMatrix`
  (0x154420), `g_textureTransform` (0x159890), `g_shadowScaleConstant` (0x15B240) and `g_shaderConstants` (0x14DB70).
  All lie at multiples of 32 and each defining object's `.data` starts on one, so 32 is the alignment written, although
  any value over 4 gives the same code.
- **Finding the symbol.** The aligned symbol has no user that reads a stack parameter without a frame, so a symbol with
  such a user is ruled out (`g_boostQuadVertices` would give 0xA2960 its frame but take the frame away from a
  constructor that has none). Where several fit and no address tells them apart, the function stays marked (0xA2960).
- **`#pragma optimize("y", off)`** gives the plain frame. It is a stand-in (0xC3A60), and it also catches what the
  compiler writes right behind the function, so a `??_G` behind a constructor under the pragma gets the frame too
  (0xEDB00, 0xE3720). `if (0) _alloca(0);` gives the biased frame and adds `lea esp, [ebp-0x1c]` before the pops. SEH
  frames keep locals in memory (heap.c). The XDK's asm helpers, inlined, keep an esp frame where the same asm written in
  the caller forces a biased one (CDevice::Init, 0x192090).

## Address operand order and commutative operands

**Symptom:** `[eax+ebx+2]` against `[ebx+eax+2]`, the base and index of a loop address swapped, or the two loads of a
sum or of a store in the other order.

VC7 orders the operands of `+` and `*` itself, and the order in the source only breaks ties.

- **The first sort** puts the heavier tree first, so an indexed load's product outweighs a member read. Two plain
  variables go by symbol number: a later-declared local first, a local before a parameter, and the larger offset first
  from one base. Earlier reads of the operands count. ebp is never the base.
- **The second sort** comes after common subexpressions get variables. It uses a hash in which a load through such a
  variable counts `(number & 3) * 0x4000`, where the number is the value's place among the values the optimizer names in
  its first pass: one per arithmetic value in code order, folded ones included. So an operation that leaves no code
  moves every later number. `this->reached = 1 - this->current` behind `this->current = 0` becomes a store of 1 and
  one number more.
- **Two members of one structure** go by offset, higher first (with a hash of the base). `(p->pos - n + p->len)` loads
  `pos` (0x50) before `len` (0x28) in every spelling. Through a pointer parameter of an expanded function the base is
  the helper's own, and the order turns round.
- **Array elements of a record** arrive as scaled trees (`objects + ((i*115 + j + 0x28) * 4)`, and plain members as
  `(i*0x1CC + objects) + off`), and a reassociation pass sets their order (0x107113A1, under 0x107399E5).
- **A load that goes into `[a + b]` directly** sorts behind the other operand, and one through a named local sorts by
  the local's number (0x162BC0).
- **Loads in front of `array[index] = value`** come in this order: symbols that can't have a register (globals,
  address-taken locals) first, in ascending symbol number, then candidates left without a register. Symbols are
  numbered in blocks of 32. Parameters and locals take 1 to 0x1F by first use, globals take the next block from the
  first global, temporaries the block after that, and inline expansions come behind the function's locals. A local that
  leaves no code takes a number at its first use, an unused one takes none, and a struct local takes one per member
  read. The 32nd symbol and every later one is numbered above all globals.
- **Code that leaves nothing.** At 0x6CB20 the `[a+b+d]` order follows the count of earlier copy assignments, and not
  steadily: 5, 6 and 13 give the original's order, 7 to 12 don't. At 0x585E0 unused locals and declaration order do
  nothing (up to 16 unused locals and 120 declaration orders), and only used locals count: the object lists follow how
  many `child` locals are merged across the cases.
- **Types declared ahead count too.** 0x1192E0 reloads two spilled parameters the other way round for 16 of every 64
  type counts, so a header change can flip it. After a header change, compile every unit that includes it, and where a
  function flips, keep the unit's declaration order by including the new header where the type stood.

**Examples.**

- When one `[a+b]` is the only difference left, count the function's symbols first. 0x14F720's stencil store loads the
  base first and its texture stores load the value first, because `stencil` is the 32nd symbol when every arm has its
  own loop counter and source pointer and the back buffer's width and height are read into locals; with a shared counter
  and pointer it is the 27th. The sign is that of several stores of one shape, the late ones load the base first. The
  source is then short of locals rather than wrong in shape.
- 0xC02D0 needs three folded values ahead of its walk:
  `count = 0; lists[current][count] = start; count++; lists[current][count] = -1;`, and the other list as
  `1 - current`. Three operations at the head that fold away move the number of the walk's common index by three, and
  with it the order of one sum. Look for what a person would write that folds: a member read back after a constant
  store, or an index kept in a counter. The sign is two sums of the same shape, one with its registers swapped and
  nothing else different. The entry test's jump past the tail is the compiler's (as in 0xC0050), and a route end written
  in both arms of the last test counts the 0 and the 4 into registers of their own.
- mwRnaAdjustBuf (0x13F0D0) loads the ring length ahead of the flush position because the position is moved back
  through a helper that takes its address. With the write position one line down, written out, it keeps the offset
  order and a store the compiler can sink behind later loads.
- Temporaries renumber. A pointer local at one use flips a later reload (0x169EF0), a temporary in one loop fixes a
  later loop (0x6AF00), one `offset` local for the whole function fixes an unrolled copy (0x12C010), and a two-element
  local array renumbers temporaries (0x75D00).
- In 0x585E0, whether a case's local is its own or shared decides `[a+b]` at its use. 0x9E910's loops flip at different
  thresholds of one counter, and a named offset local fixes them one at a time.
- `a->b.c` and the flat `a->c` give the same code but not the same weights. 0xAC0B0 needs about 30 flat reads (a
  stand-in), and 0x8B3E0 flips the other way. When a type change moves `[a+b]`, bisect the old type against the new one
  read by read, testing casts and members apart. An anonymous union lets one definition serve both spellings of a
  nested member.
- A written-out mask `(state & (7 << (k * 3))) == (7 << (k * 3))` in a plain `for` loop gives one operand order for the
  `and`; a mask variable or a stepped bit offset reverses it.
- Inline `strcpy(path + strlen(path), src)` into a stack buffer is `sub eax, ecx; lea edx, [esp+eax+X]` only inside a
  loop. Outside one, VC7 always emits `lea edx, [esp+eax+X]; sub edx, ecx`, whatever the spelling, the casts, the index
  forms, the locals, helpers or flags, and with the 9210 and 9466 compilers too. A one-iteration counted loop,
  `for (int i = 0; i < 1; i++)`, or `while (n--)` entered with 1, is removed late enough to leave the loop order. The
  six copies (0x2D570, 0x12D120, 0x12D6C0, 0x12DC50, 0x135DF0, 0x136070) stand in such loops. `do`/`while (0)`,
  `for (;;) { ...; break; }` and a loop elsewhere in the function don't do it. 0x12CCB0 keeps
  `end = path + strlen(path)` for a second `strcpy` and forms it with `lea` first.

## x87 operand order and evaluation

**Symptom:** `fld a; fadd b` swapped, `fld st(1)` against `fld st(0)`, a product folded or not, or an `fstp` before or
after the pushes of a call.

- **Sums** evaluate right to left, and the natural order of the source (`x*x + y*y + z*z`) matches. The heavier tree
  loads first, and a `(float)` cast on a product adds weight without adding code (0x84E80, 0x7F340). The operands of an
  `fmul` of equal cost follow source order (0x81860).
- **An add of two values on the x87 stack** loads the operand mentioned later first. For `fld st(1); fadd st(1)`,
  mention the half first: `float half = a - b; float middle = (c + d) * 0.5f; half *= 0.5f;` (0xD6D80, 0xE89C0). The
  first mention is what counts, not the spelling (0x120C70): `float half = 0.0f;` or `(void)half;` placed first flips
  it, while `float half;` declared bare doesn't. Two float locals in a sum load the later-declared one first, and a
  local before a parameter (0xC1820). Locals `float fy = ...; float fx = ...; dst[(int)(fy + fx)]` fix an add order
  (0x120C70).
- **Float locals** pin the first product and stop two constants folding (`5.0f`, `182.04445f`). Parentheses around a
  whole right-hand side move its `fstp`: `c.t = (time - (float)rint(x));` stores after the next call's argument pushes,
  and without the parentheses before or between them (0x19C90, 0x12C500, and the 0x5D3B0 object). `(a * k) + c` and
  `a * k + c` compute the same but schedule the pushes of a following call differently among the stores (0x12C500,
  most likely a macro in the original). `float y = this->a; this->a = y + v;` loads `a` first. A local read twice
  gives `fld; fst [mem]; fsub st(1)`, and two member reads give an integer copy (0xC5EE0).
- **Ties are coupled across a function.** One change can flip two distant sites. Float locals used once
  (`float degrees = this->data.angles[j];`, `float length = vNorm(n);`) renumber temporaries and can flip x87 and
  `[a+b]` operand order or move store scheduling far from the local (0xB7870, 0xAFA90, 0xB94B0). When an operand-order
  difference ignores edits at the difference itself, try a float local used once at each earlier read.
- **Negative constants.** `(float)(x * -K) + C` keeps the negative literal and an `fadd`, while the product uncast, or a
  cast around the whole sum, gives a positive literal and `fsubr` (0x115A40, measured on eight controlled functions,
  with products of variable sign unaffected). A float product local does the same. Parentheses around the product of
  a compound assignment, with no cast, place the fill around a call's argument set-up (`p.x -= (n.x * depth)`,
  0x7F140, 0x82FB0) and order its loads (`sum.y += (n.y * depth)`, 0x7F340): try them wherever a `(float)` cast on a
  float product only schedules.
- **Constant chains.** `x * K1 * K2` folds the two constants into one `fmul`; `(x * K1) * K2` keeps both, as the
  original does for the grind settings of the player's effects (`grindSetting`, 0x94AB0).
- **Compares.** A compare with the member first (`this->x < t`) keeps `t` in its slot. `x < c` gives `test ah, 5; jp`,
  and `<=` or `>=` give `test ah, 0x41`. `!(v.y < 0.0f)` is `test ah, 5; jnp` (0x18920), and `radius*radius >= sum` is
  `test ah, 0x41; jnp` (0xC42E0). A float member tested for equality with a constant, `this->blend != 1.0f`, is an
  integer `cmp dword [mem], 0x3F800000` with no x87 code (0xD79E0, 0xE93C0).
- **Divisions.** Divisions by one float local become one reciprocal, and the divisor written out at each use keeps the
  `fdiv`s (0x1EFC0). A numerator in a local loads first, where a memory operand gives `fdivr`. A float argument pushed
  with `fld` and `fstp` comes from a float local.
- **Doubles.** One float stored to two vertices (`fld st(1); fst [v0.x]`, later `fstp [v2.x]`) is
  `double left = x;` declared just before its first store (0x131720), so each store narrows the double and the narrowed
  copy stays on the x87 stack for the second vertex. The far-edge values can be float locals or written out with the
  same code. Declaring both doubles ahead of the stores, or making `x` the double, gives the copies in the wrong order,
  spilled, or turns the constants into qwords. A float copy is propagated away, and a double passed through an inline
  helper's parameters folds back to float.
- **Quad corners.** Plain float copies between corners (`v[1].y = v[0].y`) become integer `mov`s or x87 `fst`s
  depending on which corner the statement order finishes first, so a copy that comes out on the wrong side is fixed by
  ordering the corners, not by casting. Corner by corner, x then y (`v[1].x`, `v[1].y`, `v[2].x`, `v[2].y`, `v[3].x`,
  `v[3].y`), gives the integer copies of `v[2].x` and `v[1].y` scheduled ahead of the `fstp` of `v[0].y` (0x10DC60).
  The glyph and label quads of 0x10EC10 are plain copies too, the glyph's after its `glyph[2].y` store and the
  label's after `label[1].x`.
- **Arrays of differences.** `fxch; fmul; fxch; fmul; fsubp` with four differences kept on the stack comes from
  `float offset[2][2]` assigned `p[1].x`, `p[1].z`, `p[0].x`, `p[0].z` in that order (0xAD3A0, no stores). Assigned in
  another order, the differences are still staged on the stack but the `fxch` and `fmul` operands change, and scalar
  locals or direct expressions multiply each pair early. 0x151DD0 gets the same shape from scalars kept alive, so the
  shape alone proves no array.
- **A shared inline helper.** An order difference together with an epilogue difference that no spelling reaches can be
  a shared inline helper (0x84E80).
- **Multiplying by one.** `x * 1.0f * k` and `1.0f * x * k` give another shape than `(x * 1.0f) * k`
  ([Scheduling](#scheduling-of-loads-stores-and-pushes)).

## Integer widths, constants and bit tests

Whether a constant is added or subtracted, and whether a shift by 8 is a shift, is decided at the width the source
computes in. A later pass narrows the operation without deciding again.

- **Add or subtract.** The simplifier turns every integer `a - c` into `a + (-c)` (0x1070E8DE), and a last walk
  (0x1070EB2F) turns an addition back into a subtraction when the constant is larger than its negation, both taken
  unsigned at the constant's width. On a byte, `x - 0x7f` is `sub r8, 0x7f`, `x - 0x81` is `add r8, 0x7f`, and 0x80,
  which is its own negation, stays `add r8, 0x80`. A byte cast narrows the sum before the walk, so no byte spelling
  gives `sub r8, 0x80`. At 16 bits the constant is 0xFF80, which gives `x - 0x80`.
- **Narrowing.** A later pass narrows a 16-bit operation to a byte when only its low byte is used (a mask with 0xff or
  a byte read), and widens every other one to 32 bits while keeping the operation, so a subtraction chosen at 16 bits
  stays one and its load loses the `movzx`. It follows the compiler's temporaries only; a value passed through a named
  local is widened. A byte of a 32-bit member taken by shift and mask, `(pad->buttonsB >> 16) & 0xFF`, becomes a byte
  load and a mask, `mov cl, [eax+2]; and ecx, 0xff`, where a `BYTE` member gives `movzx` (0x659C0).
- **Shifts by 8.** A 16-bit `<< 8` into an unsigned destination is `xor r, r; mov rh, rl`, and into a signed one it is a
  multiply by 0x100 that needs sixteen bits, `movzx r16, byte ptr; sub r32, 0x80; shl r32, 8`. So
  `Uint16 *dst; dst[i] = (Uint16)((src[i] - 0x80) << 8);` is `mov dl, [src]; sub dl, 0x80; xor ebx, ebx; mov bh, dl;
  mov [dst], bx` (0x144890, ADXB's 8-bit WAVE converter, which writes through `Uint16 *` as its AU sibling does).
  Through `Sint16 *` it takes the 16-bit form, and with `(Uint8)` on the difference it takes the `add`.
- **At 32 bits**, a local carried in from an earlier block gives `add r, -c`, and `sub r, c` comes when the expression
  reads the member and the load is hoisted (0x1746E0). A signed index in a strength-reduced pointer step gives
  `add reg, -N` where an unsigned one gives `sub reg, N`, and giving two switch arms different index types keeps the
  compiler from merging them.
- **Halves of a word in memory.** `(m >> 16) & 0xFFFF` of a 32-bit member is `movzx r, word ptr [m+2]`, where `m >> 16`
  and `HIWORD(m)` are a load and `shr` (0x110EE0). `m & 0xFFFF` stays a load and an `and`.
- **Byte loops.** A loop that clears a byte array of a size that is a multiple of four is `rep stosd` with the count in
  words, as a word loop is (0x1346F0). Where a `memset` puts its `lea edi` behind the `xor eax, eax`, the loop puts it
  in front.
- **Bytes into words.** `*str & 0xFF | c << 8` gives `movzx cx, byte ptr [ecx]; mov ch, al`, and `(BYTE)*str` gives
  `xor edx, edx; mov dh, al; mov dl, [ecx]`.
- **One bit picked as a value.** A value chosen by one bit of a member, written as an if/else of two constants, is made
  from the whole word: `if (flags & 0x10000) return TRUE; return FALSE;` is `mov eax, [flags]; shr eax, 16; and eax, 1`,
  and `if (flags & 0x1000000) state = 7; else state = 6;` is `and edx, 0x1000000; or edx, 0x6000000; shr edx, 24`.
  Every other expression narrows to a byte load (0xC06D0, 0xDE9E0).
- **A bit test in each arm.** `test eax, eax; movzx eax, dl; je; shr eax, 3; jmp; shr eax, 2; and eax, 1` is
  `if (wall) { if (mask & 8) x = TRUE; else x = FALSE; } else { if (mask & 4) ... }`: each inner test becomes extension,
  shift and `and 1`, the `movzx` goes above the jump, and the tails merge. `((BYTE)mask >> 3) & 1` in each arm keeps a
  `xor r, r; mov rl, dl` that can't move, and with the `& 1` written once behind the `if`, the constant 1 takes a
  register and the flag's slot loses two references (0x18920).
- **Sign tests.** `x & 0x80000000` gives `test` and `js`, while at 0x65CB0 the same test on a member gives
  `cmp [mem], 0; jns`, and the two cases aren't explained by one rule yet. `(int)x < 0` gives `cmp` and `jge`.
  `x & 0x80` on a byte gives `test bl, bl; jns` where `(char)x < 0` gives `jge` (0xBAA30).
  `if (!(f & 0x8000)) {A} else {B}` puts B out of line behind the `js`.
- **Signedness of compares.** A `jb` where the original has `jl` is a field declared unsigned that should be signed
  (0x16CFF0).
- **Bitfields.** Two assignments folded into one `and` with a combined mask were next to each other in the source. The
  xor merge `(y ^ x) & m ^ x` means x has another use and goes with a `movzx`, while `xor r, r; mov rl, [m]; and r, k`
  goes with the fold. An extra bit cleared in a combined update is another field assigned 0 in the same run (0x1C2F70).
- **Division by a power of two.** `shr 0xB; shl 0xB` is `(x / 2048) * 2048` (ADXT_Create), and beside an
  `and 0x7FF` it is `/ 0x800 * 0x800` with `% 0x800`.
- **Float states.** A float render state is `FtoDW(1.0f)`, an inline function returning the bits, and its zeros are
  immediate stores where an integer 0 takes the zero register (0x1564B0). An immediate 0 stored while a register already
  holds 0 marks a float field (`= 0.0f`).
- **Parameter widths.** An `unsigned char` shift count loads with `movzx`, and a 32-bit parameter loads with `mov` and is
  used through `cl` (`CActMan::SortListSub` takes a 32-bit count, and the `movzx` also moves its loop's alignment
  padding). 16-bit arithmetic means an `unsigned short` local (0x2D480). A 16-bit push without `movzx` means a `WORD`
  parameter (CTextRenderer). The original tests `al` after a BOOL helper through an explicit byte conversion at the
  call (0x176170).
- **Base pointers.** A base pointer pushed as the first stack argument with no null test is the `this` of a
  `__stdcall` member of that base, while a function taking the base pointer gets the derived-to-base null test
  (0x15F0F0). A second base of a new object reached with no null test is a call of the base's member on the object,
  `member->AddToPath(prev, owner, i); prev = member;`: the call proves the pointer and the assignment behind it is not
  tested either (0xECF50, 0xEDA30). A member called with `this + 4` on a class whose vtable it introduces, where 4 is
  its first member, is the member of an empty base: the compiler places that base behind the vtable and the first
  member on it (VertexFormat under CBufferBase, 0x14D4C0).
- **Two tests returning the same value** are two `if`s rather than one `||` when the code behind them differs and the
  tests don't. In AIFF_GetInfo (0x144210), only the two `if`s read the top byte of the swapped FORM size from the word's
  stack image (`movzx eax, byte ptr [esp+0x13]`); with `||` it is reloaded and shifted (`mov eax, [esp+0x10];
  shr eax, 0x18`).

## Block layout, tail merging and cross-jumping

Symptoms: blocks in another order, a failure block inline where the original has it at the end, two copies of a tail
where the original has one (or the reverse), a jump to the other of two identical blocks, or a backward conditional jump
to an exit.

### The initial order

Blocks start out in the reverse postorder of a depth-first walk that takes each test's jump edge first, which is the
edge that skips the statement under the test (0x1070BE21, 0x1073A970). So arms and cases lie in source order, a block
sits behind its last predecessor, and a `for`, whose test is at the top, visits its exit first and lays it out last. A
backward conditional jump to an exit comes from a later move or tail merge, never from this order.

### The passes

- **If-conversion** (0x1071DC55, at the end of 0x1073A28B) turns `jcc L2; d = a; jmp L3; L2: d = b; L3:` into a
  `setcc` when each arm is one assignment to the same `d` and L2 is reached only by that jump. It runs before copy
  propagation, so a second name for the destination stops it (`UINT * state = &this->padState; ... *state = 1;`,
  0x1274D0), where a dead store, a second test, an inline setter or a `self` copy don't. `setne` is formed before
  identical tails merge, so two identical `return TRUE` arms keep two returns (0x2BFF0).
- **Jump threading** (0x107041FD, with a forward pass at 0x107061FD) scans the first instructions of each finished
  block's successor. It allows one assignment and instructions with no effect, and then needs a compare; a switch,
  even a one-case switch, doesn't thread. A flag that is set and tested again threads away after the block list has
  its order. In 0x178100, `mov edi, 0x800401F0; cmp edi, 1` is two copies ahead of the test, one too many to thread:
  that is an inline helper's own result variable.
- **After register allocation**, the passes run in this order: the split
  ([Register assignment](#register-assignment-among-variables)), which marks both halves with flag 0x04; cross-jumping;
  scheduling ([Scheduling](#scheduling-of-loads-stores-and-pushes)), where anything issued together with another
  instruction loses flag 0x04; and the fold (0x10753DE7, 0x10755BD9), which walks backward and folds `mov r, [m]; op r`
  back into one instruction only when the two are adjacent and both flagged. So a split compare folds back only if its
  load was issued alone.
- **Cross-jumping** (0x107483D6, with the walk at 0x107484EE) compares a jump with the code in front of its target,
  walking back over labels and unconditional jumps for up to 30 instructions or until a conditional jump (this is the
  speed setting). It matches through a dependency graph, taking equal instructions out of the middle of either side,
  over several rounds. An empty join block right before the label stops it, which is why a nested `?:` leaves its outer
  arm unmerged. The copy that survives is the one in the walked region, usually the last arm's.
- **Tail merging** (0x10747812 and 0x10784778, per label and per pair of jumps to it) leaves a common tail of 20 bytes
  or less apart unless a predicate (0x10784B60) says yes. Take X, the first instruction where the two differ, and Y, the
  tail's jump. The answer is yes if X is a `ret` or an unconditional jump, or if X is a conditional jump without flag 8
  that targets the label after Y while Y reaches the exit marker (op 0x2C6) in at most seven unconditional hops with no
  conditional jump. Optimizing for size merges without asking. Two instructions are equal when their op, the low 12 bits
  of the word at +0xA, their destinations and their sources are (0x10747514).
- **The block move** (0x1074DA86, after 0x107495E5) has two phases. In the first, at a `jmp L` or `jcc X; jmp L`
  followed by a label, with L forward and a barrier (`jmp`, table jump or `ret`) before L, the block from L to its first
  terminator (not counting conditional jumps) moves behind the jump and the jump goes. If only the conditional jump's
  target qualifies, the condition is inverted and that block moves instead. In the second phase, an unconditional jump
  to a block of at most 20 bytes becomes a copy of that block, which is where every copy of an epilogue comes from. A
  conditional jump never takes a copy.
- **Tail calls.** A final call becomes a jump only when the caller takes as many parameter words as the call passes. A
  call and pop at the end of a function that ignores its parameters means it has an unused parameter (0x141940).

### What follows, and the source forms that change it

- Tails merge after allocation. Tails written out in full merge with the original's registers, and a `goto` to a shared
  exit doesn't (0x100BB0). Two identical blocks stay apart only when their registers differ (0x115E30). One store after
  a chain of tests gives copies of `x = 0; jmp end` (0x100780, 0x104EF0).
- Which copy of identical exits survives depends on how the arms end. When every arm returns, the first copy is kept,
  and with a shared tail the last (0x158490, 0x159890). Identical case tails stay in the later case (0x158F00). An
  explicit `else` keeps a shared return in place (0x14DB70). `break` against `return` in a case decides a shared tail
  (0x129180). A two-element local array stops the tails of duplicated switch arms from merging (0x3B7E0).
- A merged tail comes out turned round: the survivor's independent instructions are reversed. `a = 1; b = 2; c = 3;`
  in both arms stores c, b, a, and `f(&local, p->m + K)` becomes `mov edx, [m]; lea ecx; add edx`. So a mirror-image
  run with everything around it right is a statement written on both paths ahead of a join, however far up (0x90CA0). A
  tail written once keeps its order.
- Equal small blocks are compared too (0x1395F0). Cases that break to code right behind the switch are each compared
  with the last arm of the last case and lose a shared store (`x = 1; y = 1` becomes `y = 1; x = y`). Whole arms in
  the original put the join behind an if/else whose other arm ends in a loop. `mov r, 1; mov r2, r` stands only in a
  block that nothing jumps into, so an immediate where a copy would do marks a join target.
- An arm behind the `ret` that jumps back to the common end (0x861A0) is `found = FALSE; if (query) { ...; found =
  TRUE; } if (!found) { miss } else { hit } end`. The flag threads after the order `[query][miss][hit][end]` is set, and
  the move gives `[query][hit][end; ret][miss; jmp end]`. The miss's first temporary is one turn ahead in the rotation
  ([Register assignment](#register-assignment-among-variables)).
- Two blocks behind a chain of tests, each behind a flag (0x1626C0): both tests thread away and one move walks
  `[axis; jmp D][hat; jmp H][slider; jmp D][H][D]`, leaving the slider jumping back to D. The move needs a statement that
  stays (`hr = E`) between the last arm and the test, and the block behind the chain must not equal another arm's small
  tail behind a `jmp`.
- `if (mode == 0) { bounce } else { thrown; } if (mode != 0) return; knock over;` pulls the knock-over up behind the
  bounce: the thrown code is numbered first and laid out last (0xD34B0).
- One `return -1` behind a loop shows as two copies (0x6EA90: `jb loop; or eax, -1; ret` and `jge ok; or eax, -1; ret;
  ok:`), because the loop's exit jump takes a second-phase copy.
- A flag threaded after layout (`int clamp = 0; ... if (clamp == 0) return x;`) keeps the clamp last until threading
  takes away its second predecessor, and then the move carries the clamp and the exit up (0x1EBE0). A `goto` can't do
  that. A constant threaded past a test (`default: hr = E_NOINTERFACE; break; ... if (hr >= 0) hr = init();`) leaves a
  jump ahead of it (0x162AB0, 0x178A00).
- Which copy a jump reaches follows where the tail was written. In 0x129180 the fade steps 2 and 1 `break` to one
  `DrawKeyboard(); return;` behind the switch (`default: return;`), and step 0 keeps its own.
- A nested `if` that tests the failure first, against one `&&` chain, changes registers (0x3D2D0). Separate
  `fld x; jmp join` copies ahead of a shared `fmul K; call ftol` are one conversion written in each arm (0x22AF0,
  0x214C0). A `sete` before a decrement is `f = a == b; a--; if (f)` (0x1C34CA).
- A `switch` can order blocks in ways an if-chain can't, and a BOOL local for an `||` test keeps the then-branch first
  ([Conditions](smilebit.md#conditions)). Separate early returns keep failure code inline, where a combined test moves
  it to the end (0x42D80). Threading skips an impossible second test of a local but not of a member read.
  `if (this != NULL) { ...; return; } break;` keeps a block last (0x7E180). Arms that compute the same value get it
  hoisted above the test (0x162BC0). A case that is all tail shows its label on another case's copy and still takes a
  rotation turn (0x56990). `mov ecx, [x]; jmp` into one `cmp eax, ecx` is a test written in each case, merged before
  the fold.
- A difference in a jump target looks the same as a difference in instructions only, so check targets with `match.py`.

## Duplicated statements, repeated tests and the merge after allocation

The allocator weighs registers on the code as written. Identical tails are merged, statements that both arms begin
with are hoisted, and jumps are threaded through repeated tests only after registers are assigned. So a statement
written in both arms gets other registers than the same statement written once, and a block layout that no nesting
gives comes from a repeated test or a duplicated arm. Smilebit writes both often ([Control flow](smilebit.md#control-flow)).

- **Hoisted late.** A compare that reads a register loaded before the moved statement (`mov eax, [m]; ...; cmp eax, 2;
  mov eax, [n]; lea eax, ...; jne`) is that statement written in both arms (0x142A40, 0x11DD10). Written once ahead of
  the test, the compare stays on memory. A store first in both arms gives `cmp [m], -1; mov edx, [table]; mov [v], edx;
  jne`, and the fall-through arm keeps edx (0x10A750). A store hoisted between the compare and the jump is a store
  written once after the if/else (0x109FA0, 0x10A050). The hoist needs both arms to give the store's `lea` the same
  register, which depends on where the store sits in the second arm (0x118170). Loads between a test and its branch are
  reads written in each arm (0x86730).
- **Shared tails.** When two values are swapped between registers in a function whose switch or if/else arms share a
  tail, write the tail out in every arm (0xF77F0, where 640.0f wins edx from the switch value; 0x1247F0, where the
  handle wins esi). The merge shows as one arm jumping into another's tail. `mov ecx, ebx; push ebx` in a block with
  several predecessors is two merged copies (0xAE6C0), and `mov ecx, edi; mov edx, edi` is a rotate block written in
  both arms (0x85A60). It isn't always so: 0x1008E0 and 0xF1480 are worse with their tails written out.
- **Calls.** Shared argument pushes above a test, or `push N; jmp common`, are the call written in each arm with its own
  constant (Progress 0x47410, 0x11E420, 0x21F30). A 1 or 0 pushed by a branch is the call written once per value.
  `mov ecx, this` ahead of a push that both arms reach is the call written in each arm (0x1358B0), and an argument
  pushed before the test is a call written in each branch (FAbs, 0xBFA20).
- **Identical arms.** A value reloaded and never used, or a branch where a `setcc` would be expected, is an if/else with
  identical arms, merged after allocation and if-conversion. A compare against memory vanishes, and a compare of a
  register leaves its dead load (0x130BA0, 0x130FD0, 0x2BFF0, 0x34830, all stand-ins; identical-arm stores in 0xCA1C0
  and 0xCD390). A store that seems to need both arms can stand for a local of one: 0x3E230 and 0x425D0 store
  matrixCount once behind the kind test once `MeshDescription * model = node->model;` is read first, as their
  out-of-line sibling 0x40590 begins. The out-of-line sibling of an expanded block shows the locals the block had.
- An `else` shared through a `&&` chain, with a register loaded above the last jump, is the test nested and the `else`
  written twice (0x10F670). `&&` lets a failed test thread into a shared `else` and reuse the earlier flags (0x1670B0).
- `test eax, eax; movzx eax, dl; je; shr eax, 3; jmp; shr eax, 2; and eax, 1` is
  `if (wall) { if (mask & 8) x = TRUE; else x = FALSE; } else { if (mask & 4) ... }`. Each inner test becomes an
  extension, a shift and `and 1`, the `movzx` goes above the jump, and the tails merge. `((BYTE)mask >> 3) & 1` keeps a
  `xor r, r; mov rl, dl` in each arm (0x18920). The runtime's `movzx` between a compare and its jump is `isspace` in
  both arms of the macro's `?:` (strtoxl).
- A single `test 0xA` with the wrong registers around it is `(m & 8) || (m & 2)`, joined after allocation, so 0xA never
  competed for a register (0x134E00).
- `fst x; jmp` into a join behind its `fld x` is the join's first statement written at the end of every arm (0xC1820).
  `lea r, [x + K]; mov edx, r` in both arms is each arm copying a vector member into a temporary of its own, copied on
  behind the arms (0xC1B30). `or eax, 0x1200; or eax, 0x1000` ahead of a test is one render state set in both arms, its
  flag hoisted after constant folding (0x1564B0).
- **Threading.** `if (a != 0 && b != 0) X; else if (a == 0) Y; else Z;` lays out X, Y, Z with the first test's jumps
  going straight to Y and Z (0xC5EE0, 0xD34B0); nesting or a `goto` pulls a block with one predecessor up next to its
  jump. A flag set in the arms and tested behind them is threaded, and puts the path that sets nothing last:
  `int direction = 0; if (down) { ...; direction = 1; } else if (up) { ...; direction = 2; } if (direction != 0) ...
  else ...` (0x1358B0). The signs are a flag slot with a constant stored in each arm, and early returns laid out behind
  everything. `distant = TRUE`, with the near code under `if (!distant)`, stands where a `goto` might be expected
  (0xE6F70, 0xF1480).
- A test written twice, once at the end of the first arm and once behind the arm for both paths, loads its constant
  ahead of the branch (0xC42E0). Written as `else if`, the constant is loaded inside the first arm. `cmp ecx, ecx` is a
  repeated `kind == 1` with the 1 in a register (0x138290).
- **`goto`.** A label's block moves right behind the last `goto` to it, wherever it was written (0x176E30), so a first
  copy that is kept in place isn't a real `goto`. `je fail; jmp over`, where `jne over; jmp fail` is expected, is a real
  `goto fail` to a copy kept later (0x2DBE0). A `goto` into the first arm gives `if (A || (B && C))` with the then-arm
  first (0xD17F0, 0xD9220).
- A search that returns the index or nothing is an inline function that returns the index from inside the loop and 0
  behind it, tested with `index != 0`, with the success code under the test and the failure behind it (0x14F340).
- `setne dl; dec edx; and edx, 0x102; mov eax, edx` is `if (c) x = 0; else x = 0x102;`, while `x = c ? 0 : 0x102`
  computes in the variable's own register (0x171B50). A negated test stored in a BOOL moves the block layout (0xD4860,
  0x1C08AB).

## Switch forms

- A `switch` gives the `dec/dec/sub` chain where `if (x == 1)` gives a `cmp`. A one-case switch is `sub eax, N; jne`, or
  `mov r2, r1; dec r2; jne` with no test (0x69A70, 0x118170). Inside `if (j == 0)` the compiler folds j to 0, so where
  the original still indexes with j, the test was `switch (j) { case 0: }` (0x2F7F0). `test eax, eax; je A; jbe B;
  cmp eax, 2; ja B` is a switch too (0x66110: `case 1: case 2:` and `case 0:`). An enum or int state switched as
  `switch ((UINT)x)` gives the unsigned `jbe/ja` chain. A range test behind a switch on the same value is a second
  switch (`case 5: case 6:`, 0x10B740, 0x10C2B0). Explicit case ranges give trees of pivots (the USB hub's stages).
- A sparse tree of compares is a switch with its cases in the original's block order, and a guard before one is
  `if (!x) break;` (0x158F00). Case order can be unnatural (6, 1, 0 in 0x78CC0). A jump table's first entry is the
  first case.
- A case that shares the default's code but has its own table index has its own copy of the statements.
  `case 1: if (...) break; default:` gives `dec eax; jne`. A case with the same instructions as a branch ahead of the
  switch merges into it only when it doesn't stand right behind the table jump (0xFB680, 0xFA8A0).
- A switch that fills a variable, with a shared call as its tail and the failure last, is `int id = -1; switch ...;
  if (id != -1) { return call; } return -1;`, with the cases in natural order (0xE3090). A return from `default:` copies
  the tail into every case. `return base + index;` behind the switch is copied into each case (0xF7BE0).
- A case jumping backward into another's tail has the tail written out and joined by the merge. A forward `goto` puts
  the shared block behind its last predecessor (0x73C20). A flag set per case gives one `test [flags], imm` per case and
  a shared `je` (0x115030). The polarity of `jp` or `jnp` can need explicit returns in each case (0x99FC0).
- A parameter read in the arms of a jump table is reloaded from its home slot in each arm, and a plain local copy of it
  is propagated away. A local with two definitions, `UINT slot = index ? index : index;`, survives until the webs are
  built and then folds to nothing, leaving one register across the table and no code (0xBAA30). That is a stand-in, but
  it is also a general way to split a web. A parameter reread from its home in a default block isn't a register
  candidate, and `volatile` on it is the stand-in (0xBA800).

## Scheduling of loads, stores and pushes

Symptoms: the right instructions slightly reordered, such as a store sunk below later loads, `mov ecx, this` between
pushes, an early `lea`, or two neighbours swapped far down a run of straight code.

### The rule (0x1074EEF2)

- The scheduler works on regions of at most 81 list entries, counted from the last label or jump. A jump ends a region
  early, and the next one starts where it stopped (0x1074E31E; the limit is the byte at 0x1074E33B). Nothing crosses the
  cut. Entries that produce no code still count: a deleted user label (op 0x2CD), an unwind marker (0x2AA) and a float
  conversion (0x267). The first region counts from behind `sub esp` when the first block stores to a stack variable, and
  from the first instruction otherwise (0x1074E83B).
- An instruction's priority (0x1074F1BE, 0x1074F646) is its height (the longest path of dependencies, with latencies, to
  the region's end) plus its number of dependents, plus 32 for a load. A compare that feeds the closing jump goes first
  once it is ready. One instruction issues per cycle to a port (0x1074F09C), and equals stay in list order, so a tie
  resolved the other way is never the scheduler's doing.
- A load that enters the ready list only after a store depends on that store. A pointer read from memory inside the
  function may point at any local whose address is taken, so its loads wait for that local's stores; a pointer
  parameter can't.

### Source forms that move it

- Statement order sets hoisted loads and stores independently. For a short block, try every order (0x8AEB0 needed one
  of 120).
- Arguments are evaluated last to first, and the order of a same-unit callee's parameters sets its callers' scheduling
  (putting 0x5D3B0's out parameter first moves 0x5D6F0, 0x5D900, 0x5E880 and 0x5E9B0).
- Float conversions move a cut. A float local that takes a sum or a member before it is passed or multiplied
  (`float reach = this->radius + 8.0f; TranslateZ(reach);`) leaves one conversion entry, and parentheses around a
  product or negation that more arithmetic follows leave one per pair (`float x = (p[0] * 10.0f);` leaves two). A value
  used twice, only stored, or returned by an inline function leaves none. 0x10CA60 needs four per digit (as do 0xEAFC0
  and 0x111DF0). The sign is a swapped pair near entry 81 or 162. `x = (a - b);` can schedule differently from
  `x = a - b;` (0x1191D0).
- Two instructions that feed only one call keep list order (`mov edx, [m]; add edx, K; lea ecx, [local]`). The `lea`
  comes between them only when it is earlier in the list: a first argument `this + K` that is used again gets a variable
  at the head of the statement (FindFreePlace, 0x8BB60), or the call is in a merged tail (0x90CA0).
- 0x15D2E0 reads the vtable ahead of `data = NULL` because the code is `copyBlockBack(entry->buffer, entry)`, a
  `__forceinline` helper that takes the object as a parameter (a plain `inline` helper of that size stays a call under
  `/Ob1`, so this is a marked stand-in). The sign (also in 0x18920) is a member read once across stores to locals and
  again after each call. What the helper holds moves registers outside it; the order of its parameters doesn't.
- A member read back right behind its store is the stored register copied to the next scratch register. The local it
  came from is pushed as is and joins allocation (0xDC290's `this->turn`).
- In 0x6DBE0, a struct local passed by address and declared in a loop body has a copy's loads scheduled three ahead of
  the stores; declared for the whole function, each store precedes the next load. `int bucket = best & 0xFF;` as a
  local is made behind the table base's load, and written in the subscript it is made ahead of it. A struct local at the
  top of a loop body changes the order of copies (0x22AF0).
- Floats copied as words (`vCopy`, docs/smilebit.md) aren't float uses, and their stores mix with the x87 code behind
  them (0x15520): the copy isn't carried into the arithmetic after it, which reads the destination from memory. `volatile` stores keep source order and prevent `rep stosd` (the XDK's push-buffer pointer is a
  `volatile DWORD *`). A pointer view for a store that may alias keeps a load next to its ALU operation (0x4BF70).
- A copy of three ints as an unrolled `for` schedules differently from three statements (0x83F50, 0x836F0). A run of
  stores starts with the member read from a local structure (0x14F340).
- Smaller levers: `a = b = x` against separate statements; raw dword copies, which stop forwarding into a following
  `+=`; a struct copy against copies per field; a counted zeroing loop, which puts `mov ecx, N` before the `lea`
  (0x36760); the `strlen` and `strcpy` intrinsics; a float local for a macro argument (0x82CA0); products before pushes,
  which need a float local and a float view (0xD79E0, 0xE93C0, 0xF0690); and `int angle = ASin(c) & 0xFFFF;` as a
  statement of its own.
- A zero store before a loop that zeroes eight floats gives `mov ecx, 8; xor eax, eax` and sinks behind the `rep` as an
  immediate. After the loop, it makes eax first and shares the zero (0x14CAA0). There's no general order: of 219 such
  `rep stos` sites, 35 load the count first and 184 the zero.
- A split compare that isn't folded back (`fmul; mov eax, [x]; cmp eax, ebx; fstp` where the original has
  `fmul; cmp [x], ebx; fstp`) shared a cycle with another instruction. `(x * 1.0f) * k` leaves a conversion entry (op
  0x267) to take the slot, and so do `(x + 0.0f) * k` and `(1.0f * x) * k`, so the spelling is no evidence of the
  wording; `x * 1.0f * k` doesn't match. The unfolded shape occurs nowhere in the XBE.

## Loops: unrolling and rotation

VC7 unrolls plain counted loops by itself: fully for short constant trip counts, by 4 for 24 and 32 trips, by 5 for 25
and 95, and by 10 for 20 and 40. The array's shape sets the factor (19 times 5 floats). One more real compare in the
body stops full unrolling (0x6FAC0), and a loop counting down isn't unrolled. `/O2` rotates a loop, putting its test at
the bottom; `/O1` jumps to a test at the bottom. The symptoms are repeated statements where the original has an unrolled
loop or the reverse, an extra counter in a stack slot, or a test at the top. Write the plain loop.

- A loop unrolled by hand is a plain loop. The sign is a top test `last + 1 >= 4` and a bottom test `x + 3 < last` that
  disagree (0x120C70). Four compares written out that store one field are a loop (0x10AF10). `k++, row--` keeps the
  flags for `dec; jns`.
- One copy of an unrolled body with its address sum the other way round (the fifth of eight `[eax + edx + d]`, the
  rest `[edx + eax + d]`) is two nested loops, `for (i < 4) for (j < 8) a[i * 8 + j] = b[i * 8 + j];` (0x4D460). The
  inner loop is unrolled whole, the outer index is reduced to a step of 8, and the copies get temporaries numbered apart
  from the body's, which sort the sum differently. The sign is one copy that differs only in operand order, with the
  number of copies times the step equal to the bound.
- A loop left unrotated (test at the top, `jmp` back at the bottom) where every `int` form rotates is an always-true
  test of an unsigned variable, `for (n = 0; n >= 0; n++)`, folded only after the loop's shape is decided (0x1437B0,
  0x5DC90).
- A `goto` from one arm into the tail of another, where the shared tail is the end of a loop body, is `continue` in a
  `for` whose step clause holds the increments: the arm that skips the tail `continue`s, and the tail is written once
  (0x139F40, `for (index = 0, shift = 0; shift < 0x20; index++, shift += 8)`). Writing the tail in both arms instead
  leaves the cross-jumped copy with its own loads.
- A `for` with a `break` tested after it keeps an outer loop unrotated (0x52350). A loop that tests its list at the top,
  again behind the step, and reads it a third time for the body is `while (list[i] >= 0) { ...; i++; if (count >= K)
  break; }` with the list read through `this` each time (0xC0050), whereas
  `for (...; count < K && list[i] >= 0; i++)` isn't rotated and shares the read. A value loaded right before a test
  (`mov ebp, [...]; test ebp, ebp`) is a plain `while`, not `for (;;)` with a `break` (0x79210).
- A plain `for` over a list gives separate step and test blocks, with the copy of the next node before the test
  (0xC40A0); a `goto` or `do` there doesn't. A copy behind a guard's branch rather than ahead of it is a guarded `do`,
  `if (c > 0) { pointers; do { ... } while (c > 0); }` (0x11E420).
- `while (x--)` on a struct field decrements it in memory at the top of the body and again on the exit path
  (0x1C3161).
- A `jmp` over padding to an aligned label with no back edge (0x117060) is a loop whose back edge was taken away late:
  `do { ... } while (mgr == NULL);` with `mgr` known to be non-null (a stand-in). A one-trip counted loop and
  `do ... while (0)` are removed too early to leave it.
- Loop tops are aligned to 16 only when the gap is small: gaps of 10 and 11 bytes are left unaligned, 9 gets a `jmp`
  over a 7-byte pad, and 3 a plain pad. A missing pad is no sign of another loop form (0x14F340).
- `for (int k ...)` leaks into the enclosing scope (VC7's old rule), so a later loop reusing the name is the same
  variable. A counter read behind its loop is folded by the front end into one sum before its final value is known:
  `this->items[i].childActions[k]` after `for (k = 0; k < 16; k++)` is `(i * 0x92 + k + 0x7E) * 4`, which remakes the
  `i * 0x248` a register already holds. Written with the member at that offset, it uses the held product (0xB4FD0).
- A stack slot set ahead of a loop, stepped by the element size and never read (0x10FF20), is the pointer of an
  unrolled inner loop of self-assignments, `rows[i].shown[n] = rows[i].shown[n]; rows[i].next[n] = rows[i].next[n];`.
  The pointer is made before the copies are thrown away, and it stays. Its start is the loop's second reference
  (`next[0]`). Pointers that are only stepped, empty loops, a single self-assignment or a loop counting down leave no
  slot.
- Pointers derived in the loop (`keys[i] = keys[i-1] + size`, RacePathManager) and small zeroing loops match where
  `memset` doesn't. Increments in the `for` clause stand in the original's order. A walk is `while (n > 0)` (0xC02D0).

## Induction variables and strength reduction

VC7 makes walking pointers and counters out of indexed loops by itself, so a source that walks a pointer or steps an
offset by hand is suspect whatever the bytes look like. Index the arrays first: `placements[i]` (0xBAE10),
`this->points[i]` (0xD0410), `rects[7 + i]` (0x1387A0, 0x138290), `this->corners[i + 4]` and `feet[i]` (0xEF0E0),
`points[index]` with `index += step` (0xC1820), and products `row * 0x80` in the loop heads where the source stepped
`y0 += 0x80` (0x12DFC0). The symptoms of a source that walks by hand are a pointer load or `lea` on the wrong side of the
test, stack slots rotated between arguments, a spill of `point + 1`, a zero hoisted into ebp, or the step scaled at every
use where the original keeps `step * size` in a callee-saved register.

- **What is reduced** (0x12B530). `g * 24` in a loop over g becomes a variable stepping by 24 against a scaled bound,
  but a product of that variable is made where it stands, so `table[g * 24 + y][x - left]` makes `(g * 24 + y) * 24`
  for each row with y in a register. A source variable that steps by 24 itself (`glyph += 0x18`) is reduced again and
  leaves y in memory. A variable is an induction variable only if it is stepped itself: `left += 0x18` makes `left * 4`
  a slot stepping by 0x60, while `left = right` is a copy and the product is a `lea` per glyph. Read the original's
  steps and bounds back from this: a counter stepping by an element count up to count times elements is an index the
  source scales by hand.
- The base of the reduced variables is their second reference, so writing a member in both arms (`a[k+3] = 0` and
  `= 0xFF`, which becomes `sete/dec/and`) moves it (0x12DFC0).
- **Pairing.** The loop pass pairs basic induction variables whose increments have the same operation, step, block and
  type (the type word doesn't tell `D3DVECTOR *` from `float *` or `BYTE *`). The one with more references in the loop
  (every instruction that names it, the increment included) is kept, and a tie keeps the lower symbol number. The other
  becomes the kept one plus the difference of their starts, and strength reduction gives each derived use a pointer
  whose increment sits right behind the kept one's. So the loser's `add` follows the winner's whatever the source order
  is. The pair is refused, and the `for` clause's order stands, when both are live after the loop, their steps or types
  differ, the difference of their starts isn't invariant in the loop (an address, a constant or a symbol the loop
  doesn't define passes; one made from a memory read or another stepped pointer doesn't), an instruction between the
  increments names the loser, or both incremented values are used after their stores. A loser whose start isn't the
  difference of two constant addresses (a stack array against `this->member`) is rebuilt by a `lea` that never folds
  back (`lea edx, [esp + ecx - 0x2fc]`). Indexing every array by the counter avoids the question (0xEF0E0).
- `int` counters are reduced where `UINT` ones aren't: with `int`, the row test of 0x1387A0 becomes a pointer compare.
  A pointer over a global array tested against its end with `jl` is `for (int i = 0; i < n; i++)` on `array[i]`: the
  reduced pointer keeps the counter's signed compare (0x1205A0, 0x132550).
  `test r, r; jbe` before a countdown is `for (UINT i = 0; i < n; i++)` with n in a local (0x138290).
- A multiplier `(float)(t + 1)` gets a counter of its own (0x63760). `switch (i - 1)` is the reduced slot starting at
  -1 (readMap, 0x35640). Records walked by byte offset through a struct view give `[idx + base + k]` and inner loops
  counting down (0x9E910). A search over `p->items[i]` with `i < p->count` that stores only to locals loads both once
  and counts down with a walking pointer (0xC1B30).
- A pointer standing on the second member of an entry (`lea ebp, [ebx+0x378]`, with the entry at +0x374) is
  `axis = &this->axes[i]` in the body (0x167180). `add r, K; mov r, [r]` is a pointer to the field set up ahead of the
  loop (0xDC1F0). A local holding `&array[i]` shares `i * 4` (`shl`, then `[base + reg]`), and indexed, the address is
  shared (0x62F50).
- Two pointers into one array with a copy at the latch and on the entry edge (`mov esi, ecx` behind `add ecx, 2`): a
  pointer set by copying the other is folded into it before allocation, so both come from the base expression
  (0x11E420).
- A reload behind stores through the same pointer is the loop variable advancing itself (`step = step->next`); through
  a second variable it is hoisted (0xC02D0). `mov link, node; mov last, node; mov node, [link]` is a walk with no node
  variable, `for (link = &head; *link != 0; link = &(*link)->next) last = *link;` (0x142320).
- `p[j] = p[i]; i++; j++;` keeps `[ecx+eax*4+K]` and avoids `rep movsd` (0x120EA0). The low half of a 64-bit sum copied
  at the loop's top and made at its bottom is the sum written in both the condition and the body,
  `while (start + total < end) { cur = start + total; ... }` (0x178F40). A member read in the loop, where a local would
  be hoisted, keeps the recomputation in every iteration (0x14E600).

## Block copies and intrinsics

- `for (i = 0; i < 95; i++) trail[i] = place;` with a local `D3DVECTOR` becomes the first vector's stores followed by a
  forward, overlapping `rep movsd` of 282 dwords (0xE69E0). `out[i] = *in` that may alias, and `out[i] = out[0]`, stay
  loops. Not every `rep movsd` is this: 0x466D0 is one aggregate copy, 0x47970 a matrix loop, and 0xD27F0 an explicit
  overlap.
- `memset` for one zero store (0x11CA00) keeps the store ahead of the next call's pushes. `memset(start, 0,
  sizeof(start))` gives `mov edx, esi; mov edi, esi` and an odd order of stores, where separate stores give one `xor`
  each (0x1395F0). `memset(out, 0, sizeof(*out))` gives a zero in eax for one block, where three `0.0f` stores feed the
  function's zero register (0xC1B30). `x = 0.0f; memset(&y, 0, 8);` is the mix of an immediate and a register zero
  (0x666F0). CRI writes runs of zeros as an 8-byte `memset` (0x141EA0, 0x143810, 0x1439D0, 0xAD4B0).
- `memcmp(&a, &b, 4) != 0` loads the first block and compares the second in memory, and the block copy behind it
  reloads it (`mov eax, [a]; cmp eax, [b]; ...; mov edx, [b]; mov [a], edx`), whereas `a != b` keeps b in a register
  (0x167180).
- `mov al, [ecx]; inc ecx; mov [edx], al; inc edx; test al, al; jne` is the `strcpy` intrinsic. A loop written by hand
  reads the same, but its destination has two more references (0xFB680).
- 64-bit values (0x175DC0): a `ULARGE_INTEGER` read through `QuadPart` is one value, shared with the same read in a
  test, while the union assigned whole is a block copy, low half then high half through one register, sharing nothing. A
  parameter that an inline function takes by value is read where the call stands (both halves loaded at the top of the
  arm and stored at its end), since the body's stores might change its source. A compare of a 64-bit value against a
  32-bit one uses a zero register and `jb`, and `test ecx, ecx; ja` is a 32-bit test of the high word (0x46B60).

## Inline expansion

- At `/O2` a callee is expanded at its calls in source order until an allowance for the caller is used up: four calls in
  cvFsOpen, five and not six in cvFsGetFileSize. A call that the compiler later finds unreachable still counts: cvFsOpen
  expands its report at calls 1 and 3 and calls it at 4 to 6, because of a never-true test at call 2. The decision is
  made per call site, and `__declspec(noinline)` fits where real calls follow code that looks inlined (0x13E1A0).
- Under `/GX`, a function that needs an unwind state isn't expanded, even when it's inline: a base constructor called
  from a derived one, or a base destructor called from `Release` (0x158C80 calls 0x158A70). Without `/GX`, both are
  expanded.
- A block that is a same-unit function expanded in place is written as the call. CRI's later library calls
  `cvFsError`, `releaseCvFsHn` and `ADXSTM_Tell` where the game has their bodies, so write the call; its `push reg` of a
  register known to hold zero comes with it. Helpers the image lacks are static functions without an address, called
  (`mwlRnaStartCopy`, `mwlDsCopy`), and a never-true test in one leaves its mark: `ret = n` in 0x13E790 and 0x13E920 is
  `ret = mwlRnaStartCopy(...)`, whose `if (n <= 0) return 0` is threaded away.
- A `return` in a helper is a jump to the helper's exit. A `__forceinline` helper in the middle of a function gives
  direct returns with epilogues of their own and a late push; one result and one return give the same (0x178C40,
  0x178100).
- A stub that jumps backward into another arm (`push args; jmp`) is one `__forceinline` helper called in each arm
  (0x2DBE0, 0x22200, 0x162AB0). Written out by hand, VC7 keeps the last copy, and with a `goto` the second copy's
  weights are lost. Plain `inline` doesn't expand these.
- Calls written in a destructor are bound directly ([Classes](smilebit.md#classes), `~CInputManager`). An `inline`
  member that is never called out of line isn't emitted, while a `static __forceinline` one leaves dead copies.

## Exception handling

- Under `/GX`, calls to `extern "C"` functions and to leaf functions defined in the same unit count as non-throwing,
  and the `try` goes away with its frame. So declare callees that aren't decompiled yet inside a `try` as C++. An
  `extern "C"` callee also makes a same-unit caller non-throwing: 0x17A000 keeps its `catch (...) { throw; }` only with
  a C++ declaration of `std::_Uninit_fill_n` (0x17ABC0). XAPI functions declared in a C++ namespace count as throwing
  where the C functions don't: after a local with a destructor, `XAPILIB::SetEvent` forces the store of -1 unless it is
  `__declspec(nothrow)` (0x17A3E0).
- A callee declared `throw()` takes away the state store before an inlined member destructor (0x1743B0). A member
  destructor whose calls are proved not to throw sets no state, but a call through a member pointer always does
  (0x16E7E0). The store of -1 before a base destructor is left out when the callee is in the same file and visibly
  doesn't throw, so a missing one means the class hierarchy spans two objects (0xC2030). The scalar deleting destructor
  that ends a class is a good place to look for that edge.
- A `new` whose constructor is in another object gets a frame unless the constructor is `throw()`. With neither a frame
  nor a visible constructor, the object was built without `/GX` (CurveFactory). Two `new`s in an if/else keep their own
  states and share one hoisted `operator new` (0x62030).
- An entry in the unwind map with no action is a `new` the compiler finds dead: it keeps its state number but loses its
  cleanup, and the live `new` stores the next state (0x119590). `if (0)`, `while (0)` and code after a return all give
  it. A local with an empty destructor gets no state at all.
- Helpers that end in `catch (...) { throw; }` keep the caller's `try` (0x164C20). `_Insert_n` has two `try` blocks,
  with `_Ucopy` expanded at the first calls and called at later ones (0x161010, 0x163430). A C++ operator definition
  changes what the unit infers about exceptions: 0x4A8F0 and 0x4A900 are `operator new` and `operator delete`.

## Literal pools, relocations and data

- The row diff hides float constants that differ in one bit, so compare float immediates (0xEF0E0 needs `2.7777778f`,
  and `2.7777f` differs in one bit). How many digits a literal carries is in [Floats](smilebit.md#floats).
- A first difference at a literal's range, or at `operator new+0x0`, is usually an offset shifted by a missing or extra
  call earlier in the function.
- Constant data used together (interface ids) is defined in address order. Float literals that an object defines first
  are its own `__real@` COMDATs. Functions that share an object's constant pool are compiled in one unit with every
  user written (CBouncingWalker). A file-local static that explains the scheduling also tells which object owns the
  data.
- Data missing between two statics shows as `_DAT_x+0 is y, original z` with the bytes equal. Add it, and make it
  non-static when no code uses it, since an unreferenced static is thrown away (0xE45D0).

## Library code

The libraries' per-unit flags are in [Flags](building.md#flags), and how CRI and Microsoft write code is in
[The library authors](smilebit.md#the-library-authors).

- **CRI's big-endian shorts.** `movzx r16, [p+1]; mov rh, [p]` with no `xor` is `CRI_BE16S(p)`, and a signed byte
  masked with 0xff is never paired. Two unsigned bytes (`CRI_BE16`) give `xor`, a move of the high byte, then a move of
  the low byte (measured on test files; 0x142750, 0x13F690, 0x13F840, ADX_DecodeInfo).
- **CRI's 32-bit swaps** (`*sfreq = RD32(p); *sfreq = SWAP32(*sfreq);`). An unsigned destination pairs the shifts and
  takes three registers, and a signed one keeps the masks and reads bytes 2 and 3 from an image of the word on the
  stack, using two registers. So a word that looks spilled where ours keeps it in a register is a matter of the
  output's signedness. `shl copy; and word` is a dereference, and `and copy; shl word` a local (0x143AC0, 0x13F6E0,
  0x144210).
- **CRI's state bits.** `xor ecx, ecx; mov cl, [esi + 1]; and ecx, 1; mov [esp + N], ecx; je` is `mwRnaGetTransSw` or
  `mwRnaGetPlaySw` expanded. Their NULL test returning -1 goes away, and the result, with its two sources, keeps a
  stack home (0x13ECE0, 0x13ED70, 0x13EE60, 0x13EF00). Setting a switch is `mwRnaSetPlaySw(rna, 1)` expanded.
- A locked region's one unlock at the end is copied into the arms. The ADX decoders' clamp,
  `cmp x, hi; jg G; cmp x, lo; jge OK; mov x, lo; ...`, is
  `if (x > 32767 || x < -32768) { if (x < -32768) x = -32768; else x = 32767; }` (0x144E00). The low side of the `||`
  is threaded into a copy of the store, and the inner if/else gets no `setcc` because its low arm has two ways in.
- Two calls in the arms of a test that share their last arguments push those ahead of the test, and when it's one
  callee it becomes one call with the first argument chosen by a branch. That comes from the plain
  `if (a) f1(p, s, n); else if (c) f2(p + 1, s, n); else f2(p, s, n);`, while a `?:` or a local for the first argument
  shares nothing (0x141A00).
- A symbol that is static in CRI's SDK library is static here ([CRI's own library](open.md#cris-own-library)), and a
  static function's parameters are live from its entry.
- **D3D.** d3d8.h's inline `D3DDevice_SetRenderState` is one call per state. Equal flags in a row become one `or`, and
  the flags' load and store are shared (0x1564B0). DirectSound buffer calls made through the XDK's inline methods and
  through the C functions lay out blocks differently (0x16F4B0, 0x16CFF0).
- **Microsoft's C code** (heap.c, the USB stack). Macros as they were declared give stack slots that an equivalent
  written by hand doesn't (`SET_FREELIST_BIT`, with its `ULONG _Index_, _Bit_`). A parameter kept in its home slot has a
  use the image doesn't show (RtlCreateHeap's merged arms). Code under `if (DBG_CHECK(TRUE))`, which is false in the
  retail build, still shapes the code: the dead `for (pRect = pRects, ...)` of D3DDevice_SetScissors gives
  `lea ebx, [ecx + edx - 4]`. An `__inline` function under `/Ob0` is emitted and called.
- **The XDK 4361 debug libraries** (`xapilibd.lib`, `d3d8d.lib`, `dsoundd.lib`, `xgraphicsd.lib`, `libcmtd.lib`) are
  the same code, optimized and with CodeView records, so they show locals, stack slots, fields, and functions that the
  retail build only inlines (RtlAllocateHeap, 0x1497DC). The retail 4361 libraries keep their objects' emission order,
  the functions the linker throws away, and the data each object owns; 315 of the 318 functions found in both have the
  game's size.

## Reading the compiler

The rules read from the compiler come from running CL.Exe under the Windows debug API and reading C2.Dll (13.00.9254,
at its preferred base) while it compiles two tiny files that differ in one behaviour, with the same breakpoints on both.
Functions are told apart by the names of their locals, and block lines are counted from the function's first line.

### Method

Dump the instruction list at each pass's entry and see between which two passes a block disappears; that names the
routine. Changing eip inside a predicate shows what the code would be had it answered the other way, which tells
whether the source or the layout is wrong before any source is written (0x6EA90). Where the allocator makes the
difference, change one block's count of competing webs by one (eax at 0x1072AAEC) and compare block by block. 0x13C070
closes with one more in any of the three blocks behind its clamps, and 0x13E790's first two loops with one fewer in the
entry block.

### The passes

- The function record is at 0x10894D14. `[[rec + 8]] + 0x1C` is the first instruction and `[[rec + 8] + 4] + 0x20` the
  last. 0x10894D6C is 1 when optimizing for speed.
- Pass entries, in order, on a small function: 0x1073A28B, 0x1071C018, 0x107209F2, 0x10721415, 0x107580AF, the split
  at 0x10756AD3, 0x1074BD9E, 0x107495E5 (twice; here a `mov` of a constant becomes `or` or `xor`), cross-jumping at
  0x107483D6 and tail merging in turns, the block move, 0x1074CD50, scheduling at 0x1074EEF2, the fold at 0x10753DE7,
  and 0x1075511B.
- Between 0x1073A28B and 0x1071C018 the list is prepared for code generation: 0x1071B20B, register candidates at
  0x1071B1B3, 0x1071B33B, the width pass at 0x1071B2DD (per block at 0x1071A490), and 0x1071D6D4. Between 0x10721415
  and 0x107580AF the last block is copied into its predecessors (0x10721C9D) and registers are allocated, and then
  0x10757916 takes constants back out of callee-saved registers.
- The simplifier turns `a - c` into `a + (-c)` at 0x1070E8DE, with the walk back at 0x1070EB2F asking 0x107110BC.
- Loops: the loop pass is at 0x1077170F, run per loop from 0x1076F306 inside the first optimizer pass; induction
  pairing at 0x1076FD7E; strength reduction at 0x10772D08; the invariance test of start differences at 0x107924E2; and
  the check for the loser named between increments at 0x10792980.
- Block order and layout: the depth-first walk with the jump edge first, and the reverse postorder list, at 0x1070BE21
  and 0x1073A970; if-conversion at 0x1071DC55; the final block copied into its predecessors at 0x10721C9D; jump
  threading at 0x107041FD, with its forward pass at 0x107061FD; reassociation of scaled array-element trees at
  0x107113A1 (under 0x107399E5); instruction equality for merging at 0x10747514; tail merging at 0x10747812 and
  0x10784778, with its predicate at 0x10784B60; cross-jumping at 0x107483D6, with its walk back at 0x107484EE; and the
  block move at 0x107495E5 and 0x1074DA86.
- Allocation: webs are made at 0x107271D2 and 0x1072726E. Block scoring is at 0x1072AAEC (eax holds the count of
  competing webs, multiplied by the block weight next; ebp is the weight; ebx and esi are the two lists), together with
  the preferences at 0x1072A477. The cost per reference is at 0x1072AECD, the sort at 0x10731DFC, and the driver at
  0x10727C40 (the web is in ebp at 0x10727CE3). The register choice is at 0x1072D999, with its order table at
  0x10851D4C, and operands are rewritten at 0x107583FD. The walk over crowded points is at 0x1072C483, with the compare
  against 7 at 0x1072C864 (web at `[esp+0x90]`, instruction at `[esp+0x28]`, count in ebx). 0x1072DD67 returns the
  neighbour left without a register, and the split and rescoring follow; the splitter is at 0x10730C50. The split pass
  of memory operands is at 0x10756AD3, with its choice at 0x1075703E and 0x107582CC. Scratch registers of temporaries
  are at 0x10757EDC, with the choice at 0x1075667D. Constants are taken back at 0x10757916, with the threshold of 3 at
  0x1076B733. Copies of the return value per edge (about 8) are at 0x10783FED.
- Scheduling and the fold: the scheduler is at 0x1074EEF2, the region cut at 0x1074E31E, the limit byte (81) at
  0x1074E33B, the start of the first region at 0x1074E83B, the priority at 0x1074F1BE and 0x1074F646, issue and ties at
  0x1074F09C, and the fold of split loads at 0x10753DE7 and 0x10755BD9.
- Frames: the frame layout is at 0x1075A6D7, the list order at 0x107595C5, the bins at 0x1076B3BA, and the sort over
  0x80 bytes at 0x1079C366.

### Data structures

- A symbol keeps its needed width at +0x35 (the bits of a 32-bit register that nobody reads), its single definition at
  +0x14, and its reference list at +0x5C.
- An instruction has the next instruction at +0, its op at +4, its kind at +8, flags at +9, and its type at +0xA (the
  class in the high nibble, 1 signed, 2 unsigned and 4 float, and the size in bytes below it). The previous instruction
  is at +0x10, the sources at +0x28, the destinations at +0x2C, and +0x30 is nonzero on a conditional jump.
- Kinds: 13 ordinary, 15 call, 16 ret, 18 jump, 21 the return-value marker, 23 the entry and exit markers (ops 0x2C5 and
  0x2C6), 26 a block marker and 27 a label.
- Ops: 1 `mov`, 0xD `push`, 0xE `call`, 0xF a conditional jump, 0x10 `jmp`, 0x12 an address computation, 0x21 `inc`,
  0x2F `cmp`, 0x30 `or`, 0x33 `test`, 0x34 `xor`, 0x46 `fmul`, 0x60 `fld`, 0x63 `fstp`, 0xB9 and 0xBA the restore and
  save of a callee-saved register, 0x267 a float conversion (no bytes), 0x268 a piece load, 0x269 a piece store, 0x2AA
  an unwind marker, 0x2C6 the exit marker and 0x2CD a deleted user label. Flag 0x04 marks a split instruction that may
  fold back.
- A web has its score at +0x0C, its register at +0x10, the next web at +0x14, its cost in the block at +0x18, its number
  at +0x1C, its free registers at +0x20, its references at +0x24, its preferences at +0x38, and the sum of cost times
  weight at +0x40.
- Register records are 0x60 bytes each, from 0x1088E43C (eax) in encoding order. +0x38 is the count of constants, and
  0x1000000 marks a register that holds a variable.
- The operand sorter ranks `[temp n + disp]` by `n & 3` of the address temporaries.
