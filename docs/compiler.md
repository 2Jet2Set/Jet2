# How the compiler decides the bytes

The compiler is VC7 of XDK 4361 (C1XX and C2.Dll 13.00.9254), `/Ogityb1`, esp frames. The rules for registers, operand
order, frames and block layout are read out of C2.Dll itself (addresses 0x10xxxxxx are C2.Dll's at its preferred base;
[Reading the compiler](#reading-the-compiler)); the others are measured on the matched corpus. Read the first difference
in `match.py UNIT --diff`, find its section by symptom, change the one thing in the source the rule says decides it, and
compare variants with `tryv.py`. A rule marked *unit-level* is not settled inside one function body: it needs a callee,
an object boundary, a header or a static.

## Reading a difference

Given `match.py --diff`, suspect in this order; the sections below give the rule behind each.

- Constants, offsets, call counts, float immediates differ: wrong source, before anything else.
- Every row after one point differs: a length change or a missing call; read the first hunk.
- Two values swapped between registers: a local to delete or add, a member read twice against a local, a tail to write
  in every arm, a statement once against in both arms, `UINT` against `int`.
- A walked pointer or hand-stepped offset in our source: index the array. Repeated stepped statements: a plain loop.
- Blocks in an order no nesting gives: a repeated test or flag threaded away, or a duplicated arm.
- A backward `jmp` into another arm: a `__forceinline` helper called in each arm.
- A register loaded before a compare that does not need it: a statement in both arms, hoisted late.
- A callee treated as clobbering ecx/edx that another caller trusts: another object.
- A value "never in a register": its uses are written with the variable it was copied from.
- A parameter reloaded from its home: a two-definition local, or a C4701 local homed in its slot.
- `add r8` for `sub r8`, a shift for a byte move: width and signedness of the destination.
- A frame pointer: an aligned global and a stack parameter. An unwind state missing or extra: `extern "C"`, `throw()`,
  `nothrow`, or an object edge.
- A slot difference: which assignment's live range overlaps it.
- One or two instructions left: permute the statements that set the result and its neighbours.

## Finding the wrong source behind a large score

- Constants and field offsets only one side has are source errors, since allocation leaves them alone (0x142940 reads
  `[ecx+0xf]`: it divides by bsize). Then call counts, pushed immediates, compares off by one.
- Count the original's instructions with no counterpart in ours, not differing lines, which jump when one instruction
  changes length: 209 differing lines in the stereo ADX decoders (0x144F60, 0x145210) hide an order 13 instructions from
  exact.
- Read the whole original as statements, to the end: two arguments swapped through a declaration (ADXPD_ExecHndl,
  0x143A20; a matching dispatch hides it), one store order (ADX_DecodeMono3 stores s0 before computing s1), a wrong
  branch target behind register noise (0xC1530), a return where the original falls into the next case (0x11EAF0).
- Write an open function as a matched one with similar mnemonics is written (0x31750 as 0x31560, 0xE24B0 as 0xD4860).
- Statement order: in 0x1C3685 each move lowers the difference by itself, so a climb of one statement over at most three
  items of its block, keeping the first improvement, works where random moves stall.
- Work on a toy of twenty lines with the same wrong bytes (0x176E30, 0x167180). A toy whose count of declared types
  differs from the real object's tests nothing (0xB46E0, 0xB4A70). A library structure declared by hand is checked
  against the XDK header first (XInput structures are packed to 1).

## Callee register knowledge

*Unit-level.* VC7 compiles a unit callee-first and allocates each caller's registers from the actual register use of the
same-unit callees compiled before it; a deferred function is compiled after its callees, wherever it stands in the file.
Calls to empty functions are left out. Only plain functions are known: an `inline` function that is called and not
expanded is unknown, like a function of another object. A static function gets a convention of the compiler's making:
the parameters its allocator kept whole in registers arrive in registers, the rest on the stack. So a wrong register
parameter is a wrong score in the callee. The caller loads register arguments in the order of the callee's parameter
list, and a register loaded early is taken from every value still live; a stack argument's push stands among the
register moves where its parameter stands in the list, counted from the end.

Symptom: prologue order of `push edi` / `mov esi, ecx`; a parameter in ebp where the original has ebx; `push esi; mov
esi, ecx; call; ...; pop esi` (callee unknown) against `mov edx, ecx; call` (callee known); register arguments of a call
to a static function loaded in another order. A callee treated as clobbering ecx and edx while another caller relies on
what it preserves is in another object, even within one class (0x3D370).

Levers: match same-unit callees first; put the function in the right object (split or join units); leave no empty or
partial stubs. `__declspec(noinline)` on a same-object callee that must not count as a leaf (0x68250); `#pragma
inline_depth(0)` to keep an empty base call (0xC2410). For a static helper, sweep the parameter orders that keep the
helper exact against its callers: stack parameters keep their order among themselves, the others are free.

- `CActBase::CActBase` and the `drawMany*` functions match only with `Action.cpp` split at 0x12210; 0x5D3B0 gates seven
  functions of KeyframeAnimation. The cubic curve's constructor 0x15F280 treats its base's 0x15F1C0 as unknown because
  the base ends the object at 0x15F1F0.
- Swizzle helper 0x14EE50: written `(flags, size, dst, src, depth)` both level loaders load source and destination first
  and their own conventions turn over; `SwizzleLevel(BYTE * dst, BYTE * src, UINT size, DWORD flags, UINT depth)` has
  the same code and the loaders load flags and width first, as the original. 60 of the 120 orders keep it exact.
- 0x5E620's helpers as `(base, node, out, layer)` push the node behind two register arguments, so the loop reads it from
  its slot at each call; 0x5E480's as `(aKeys, a, bKeys, b, node, out, t)`.

## Register assignment among variables

Symptom: same instructions, two values swapped among esi/edi/ebx/ebp, or scratch registers rotated by one.

Use counts do not decide it: occurrence ranking predicts esi > edi > ebx > ebp for 5,794 of 8,082 saved-register pairs
(2,361 matched functions) and reverses 1,724. The allocator (color.c in C2.Dll) works as follows.

**Webs and numbers.** A web is every value that could live in a register: a variable, a temporary, a constant used more
than once. Numbers: `this` and the parameters, then variables in the order first assigned (a declaration alone does not
count), then values the compiler names itself, common subexpressions among them.

**Score.** Per block, a web referenced there gains `cost x N x W`; a web only live through it loses `N x W`. `cost` sums
its references: 2 ordinary, 1 or 0 where the instruction takes memory or an immediate as cheaply (a constant compared or
stored); a second table behind a mode flag is unidentified. `N` is the number of webs referenced in the block, constants
that never get a register included. `W` is 1, 2 in a loop, 4 in a nested loop. So a score rises with every web sharing
its blocks, and a long-lived value pays for each crowded block it only crosses. Scores are taken before equal reads and
copied statements are merged.

**Order.** Descending score. A web whose plain sum of `cost x W` is zero or less gets no register. A web referenced only
inside memory operands is passed over at its turn and gets what is left at the end; `mov ecx, list` ahead of a call is a
plain use and gives it its turn (0x177E40, 0x175DC0).

**Choice** (0x1072D999). Free: no interfering web holds it and nothing in the web's range clobbers it (a call takes eax,
ecx, edx; an inline `rep movs` esi, edi, ecx). Each free register starts at 0; for each unassigned neighbour with a sum
above zero, each of its preferences adds its count to that register if still free for it, and a neighbour with exactly
one register left adds 100 x its sum. The web's own preferences are subtracted. Lowest wins; ties go to the first of
eax, ecx, edx, esi, edi, ebx, ebp. So a web passes over an eax a waiting neighbour wants (a pair's high half in ecx, low
half in eax, high half taken first), and of the webs limited to ebx or ebp the first in score order gets ebx.

**Preferences** (0x1072A477). While blocks are scored, a move or an address computation (op 0x12) between a web and
something that has a register gives the web that register as a preference, either way round (`index = object - 0x101`
prefers object's register; `mov eax, position` before `cdq` prefers eax). A base register in a `mov`'s memory operand
counts as the other side of a move. The first scoring precedes any assignment, so only fixed registers count (a call's
result, `this` in ecx, `cdq`'s eax). Blocks are scored again when an assignment leaves a neighbour with no free register
(0x1072DD67 returns it; the driver splits it and rescores). Webs taken before that take the first free register, those
after may follow the copy (`add ecx, -0x101` against `lea eax, [ecx - 0x101]`): lowering the web whose assignment ends
the round moves registers in arms that do not mention it.

**Splits.** A web with nothing free is split around what blocks it and its pieces are scored in a later round: a store
before and a reload after, from a slot or the parameter's home. An address off `this` is made again, not spilled.

- Where (0x1072C483; compare against 7 at 0x1072C864). When a web gets its register, its blocks are walked forward and
  each block's instructions backward, counting live webs with a register, the web itself, and register-less webs the
  instruction uses. At 7, every register-less web live there but not used by that instruction is cut around it (splitter
  0x10730C50). A value is cut only where it passes through a crowded instruction, never at one that uses it; a piece of
  a value from memory restarts with a load at its next use.
- Cost. A piece starts with a load (op 0x268; a store back is 0x269), each taking 2 x the block's weight off the piece's
  sum; at zero or less the piece gets no register.
- Reload order. Losers are split from the highest number down and the pieces numbered as they go; loads of pieces
  starting in one block come in piece order. Of two adjacent reloads, the value numbered later comes first.

**Scratch registers of temporaries** (0x10757EDC, choice in 0x1075667D). A value without a register is loaded at its use
(a home read, an address for a push, an indirect store's pointer). After allocation, in instruction order before block
moves, each such temporary takes the next of eax, ecx, edx after the last handed out, skipping what is busy. The
position starts at eax and is never reset; byte values have their own; a temporary copying a register takes it when
free, without a turn. One temporary more or fewer turns every scratch register behind it: two halves read first hold eax
and ecx, so later moves take edx (0x175DC0), and a rotation of three registers can be one statement pair (0x1BCD16).

**Split pass** (0x10756AD3, choice in 0x1075703E). Afterwards, per block backward from its end, each compare, push and
ALU instruction takes a turn and, if it has a memory operand to split, the next register of eax, ecx, edx, esi, edi,
ebx, ebp that the function already uses and that is free there. So the register of `mov r, [m]; or r, c; mov [m], r`
depends on what lies behind it in its block.

**What changes a score.**

- A member read twice counts twice. `int next = p->next[n];` gives one reference where two reads of `p->next[n]` give
  two: 0x110B40, 0x110330 keep the x table ahead of the digit pointer only with the local (otherwise 180 against 144).
  Sign: two loop pointers in each other's saved registers. Count the reads in the source, not the loads in the code.
- A mask tested bit by bit is one more value in its block: `(f & 1) || (f & 2)` (joined later into `test x, 3`). 0xB9D20
  needs it in its loop, and ahead of the loop `if ((f & 1) || (f & 2)) {...} if (f & 3) {...}`, the second threaded
  away. Sign: one `test cl, K` on a loaded register among memory tests of one mask.
- A store in every arm counts in every arm, though the code shows one. 0x165AB0, 0x1656D0 write `idle = false` per arm
  (`idle` in bl, the counts' pointer rebuilt with `lea`); 0xC0050 writes `if (node == goal) { list[kept] = node; kept++;
  } else if (cost < best) { list[kept] = node; kept++; }`; 0x16CFF0 erases from its `std::list` in two arms. Reverse:
  0xA71A0's tail is one store reached through a flag (`BOOL keep = TRUE; ... if (!keep) this->unk_0x74 = NULL;`) and a
  `goto`, where four written stores make `this` outscore the loop's node (199 against 193).
- A store written in both arms of a test counts in the test's block: 0x13C070 (adxstmf_stat_exec) stores `st` into
  `stm->unk_0x20` in each arm of `if (st <= 0)`; once ahead, the chunk's address scores 45 against 46 and loses ebx. A
  value spilled across a call while a pointer holds a callee-saved register wants the pointer a local with enough uses
  (0x13C070).
- A flag set again where set counts: 0xB8A60's second `ok = TRUE` puts it at 34 against 31 for the turn locals.
- A choice written arm by arm is more blocks: `if (!c) n = a; else if (a < b) n = a; else n = b;` is five blocks to `n =
  a; if (c && n >= b) n = b;`'s three, same instructions. 0x13E790 (mwlRnaStartTrans) needs the three arms so that
  `max`, made at entry, drops to 90 below the loop's cursor. Sign: a loop's registers differ, its instructions do not.
- A call shared behind a switch: 0x79520's case 3 ends with `break` into the call behind the switch; with its own
  `return` the page (28) loses ecx to the page pointer (31).
- Nesting decides where a long-lived web is cut: 0x54750 keeps `this` in ebx up to the 0x400 block when that test stands
  at top level behind the nest of `if (unk_0x264 == 0) {...}`; nested inside, `this` is cut at the outermost test.
- Piece loads in a loop: 0x14F340's format compared in a table search through a walking pointer has two loads in the
  loop (8) against references worth 8; as `for (i = 2; i < 8; i++) ... table[i]` the piece behind the loop takes esi.
  Sign: a parameter the original loads into a saved register right ahead of a call.
- The round-ending web: in 0x1626C0 a second test of `part` drops `hr` from 20 to 16 and the button indexes take eax.
  Sign: arms' index registers flip between eax and a parameter's register when an unrelated arm changes.
- The crowded point: 0x177E40 copies the node's start whole (`StreamPos start; start.QuadPart = it->start.QuadPart; ...
  it->end = start;`), keeping one more value live across the split, so the low half of `range->end` is cut there and the
  high half kept. Sign: one half of a 64-bit value reread just before its store.
- Numbering: 0x19970 tests `node->model` in place and assigns `model` behind the test, so the kept value is the
  compiler's subexpression, numbered after the vertex pointer, and the two reloads at the loop bottom come in the
  original's order. Declaration order does nothing.
- A 64-bit local read from a member is that read again at each use unless a store that may alias the member lies between
  (any store through a pointer; a local struct, even through an inline helper's pointer parameter, is none); then it is
  its own web, taken ahead of the tests' values, low half first.
- Copies at the top (`Sint16 *d = dst;`, `T * self = this;`) emit no code but renumber: an argument loaded at entry
  (0x141980, 0x1419C0), the stage-object constructors' base/index (0xA87E0, 0xAA180, 0xAB2A0), 0x13FBC0. The working
  subset differs between siblings.
- Smaller: declaration order of initialized locals (CheckFlagCondition); `int k = 0;` before a computation; a named
  local for a value pushed after a member load (`eACTID id = ...`); the parameter as the walking pointer; a pointer
  local for a copy (0x18260); `cmd->args[k]` against `calls[index].args[k]`; one-use float locals (0xB7870, 0xAFA90,
  0xB94B0); a statement duplicated into both arms (0x14CE0, 0x120180); the spelling of matched siblings (0x4FE50).

**What changes the rotation.**

- A statement written on several paths has a temporary in each copy, taking its turn before the merge: 0xDEE50 ends its
  state (`state = 0xB; owner->counter = 0;`) in three places; 0x1008E0 writes state 1's wait out in state 0. Sign:
  registers one turn off from some point on; a jump into the middle of a merged tail.
- A local for a value passed once is the allocator's and takes no turn; read it where it is passed (0x79BE0 draws in
  each arm with the string read in place).
- Arguments of a call through an inline wrapper are the allocator's: 0x14F720 and 0x1549A0 call
  `Direct3D::CheckDeviceFormat` and `CheckDepthStencilMatch` forced inline as d3d8.h has them (also 0x14D4C0).
- `c ? a : b` on a compare has the setcc zero as an int and takes a turn; a converted if/else has it as a byte and takes
  none (0x14F340: `bytes = (format == 0x30) ? 2 : 4;`).

## Zero and constant registers

A constant gets a register like any other web ([Register assignment](#register-assignment-among-variables); the zero
register's score is often negative, and it comes after the source variables). A later step (0x10757916) takes it back:
for each callee-saved register holding only constants it sums each reference's cost, shifted by loop depth, minus one
for loading the constant; cost 1 for a store of the constant to memory, 0 for a compare or a move into a register. Under
3, every constant there goes back to an immediate (0x1076B733). A zero living across a call (ebx if any store is a byte)
wants four stores outside a loop; a scratch register is free of the rule and two stores do. Two things add a store the
code does not show:

- The same store in both arms: merged into one ahead of the branch after the count. 0x13BF90 clears its byte count in
  each arm (`if (size == 0) { x = 0; ...; return 1; } x = 0; ...`); written once, the zero stays an immediate. Identical
  zero stores in both arms are hoisted and make a zero register; `and [mem], 0` per arm means they differed (0x1BE198).
- The final block copied into its predecessors before allocation (0x10721C9D): one or two statements (a returned value
  counts one), no call, predecessors x statements under 9. Two `return` statements end in an empty block and nothing is
  copied. A three-statement tail is copied only after allocation (phase 2 of the block move,
  [Block layout](#block-layout-tail-merging-and-cross-jumping)), too late to count. 0x142940's last clear counts twice
  so. The copies are also where one path reloads what the others hold: 0xDBFA0 ends with one store through `this->owner`
  behind `if (++counter > 0xB4) { if (yaw - owner->yaw == 0) state = 2; }`, no `return`.

Symptom: 0 or a small constant in a callee-saved register (`cmp reg, ebp`, `push ebp` for a zero argument) where ours
has immediates or `test`, or the reverse.

- When one path of several repeats a load, write the statement once at the very end of a function with no `return`.
- `= 0` alone can create the zero register; a named `zero` local is propagated away. A store written once after an
  if/else and copied into both return paths can create it, per path it gives immediates (0x9D5E0). A zero register only
  ours has points to an extra zero store (0x1585D0).
- `for (i = 0; ...)` with i unset before keeps a zero register (0x27F70); after a call, compares go back to test and
  immediates unless the zero is a live variable (0x27DC0).
- An extra variable live across a call moves the zero; a function-scope local spanning both arms can take its register,
  one block-scope local per arm frees it (0x8CB40).
- A call result stored and tested again is compared with the zero register (`cmp eax, edi`), one tested once gets `test
  eax, eax` (0x156E70, 0x15B0B0, 0x158030); `x = default; if (c) x = f(); if (x)` gives `cmp reg, zero-reg` (0x521B0). A
  switch bound in a register serves later stores of that value in code the switch dominates (0x129180).
- Other constants: the bound 0x12 stored once per test takes ebx ahead of the zero (0x73C20). A hoisted constant is
  split when its range has a long stretch where it is not live, counted in branch blocks (0x129180).
- A `for` loop zeroing an array gives ascending stores, no zero register (0x4B6A0); two adjacent zero words can be an
  8-byte `memset` (first store immediate, zero in a scratch register, 0x1439D0); a clamp on the member reads it back and
  keeps the store before it (0x140F00).
- Constants whose stores interleave in the source take different registers: 0xD15D0's `a = 1; axis[1] = 1.0f; b = 1;`
  puts 1.0f in ecx and 1 in edx, and the cleared rotation's zero finds ecx free ahead of them.
- The order of an if/else decides where a zero's piece ends. 0x176850 as `if (SetFilePointer(...) == (DWORD)-1) hr =
  ...; else if (ReadFile(...)) ...; else {clears; hr = ...;}` ends the zero at the clears in esi, hr follows, and the
  test is `test esi, esi`; success arms first carry it to the test in ebp. Where `cmp reg, zero-reg` stands for the
  original's `test`, sweep the arm orders of every test between the zero's first use and that compare.

## Values: locals, members, copies and temporaries

Copies are propagated before the webs are made, and user variables are allocated before compiler temporaries. A local
read once becomes a temporary; a local that only names a value holds a register for its whole block. Which variable a
value lives in moves registers in the whole function.

- Delete a local before trying anything else: 0xDA5B0 has no locals for tail and head (`for (index = this->tail; index
  != this->head; )`), 0xDA3E0 writes `this->head++; if (this->head >= 0x3C)`, 0xBE4E0 calls through the expression where
  a `vtbl` local holds a register. `w = w1; w /= blk;` and `w1 /= blk;` differ the same way.
- 0x659C0 disagrees with the rule that a local read once becomes a temporary: its rereads come from plain once-read
  locals (`UINT held = g[i].held; UINT start = g[i].start;`, the four mask statements, the down mask stored last), and
  taking out or forcing any one of them moves every register.
- Store the member, then read it back: `mov edx,[edi+0x18]; mov eax,edx` or `mov eax,ecx; mov eax,[eax+0xc]` is `this->m
  = file->m;` and a later read of `this->m` (0xCE9D0, 0xF08E0, 0xE0440, 0x31560).
- A member read twice is not a local read twice. A member loaded and copied register to register is read once into the
  local and once beside it, `start = position; end = (position + count < size) ? position + count : size;` (0x176850).
  `a->x + a->y` gives `lea eax, [ecx + edx]`, a local `add` (0x16CFF0). `mov eax, edx; mov cl, [eax]` is a pointer read
  from memory at both places. A head read through a second path is not reused (`streams.begin()` against
  `this->streamHead()`, 0x16CFF0). A factor read through the handle at both uses stays in a callee-saved register with
  the products ahead of the pushes (0x141A00).
- A local never in a register, read from its slot at every use, with a zero in the register it would have had: its uses
  beside the definition are written with the variable it was set from (0x178F40: `total = got1`, then `position + got1`;
  0x13E790).
- `offset += this->start` loads the parameter first; a local for the sum loads the member first (0x176E30). Masked tests
  on the member each time, `(x.wButtons & 0xf) == 1`, give the dword load; a `WORD` local the word load (0x167180).
- A local the paths leave unset (C4701) is homed in a dead parameter slot and loaded at the join (0xC1530, 0x2A640);
  `heading = param;` loads once at entry. A value in a dead parameter's slot is a local declared later, `float along =
  travelled + distance;` (0xC1820).
- A value with one use is put into its use, across blocks, and the constant of a `+`/`-` chain goes to its end, however
  spelt. Only an assignment between the two to a variable the value was made from stops it: `other = to + 0x8000; to -=
  from; other -= from;` (0x5D3B0; sign: a slot stored then changed in memory). A value set in both arms of an `if` or
  `?:` is not folded: `row = set + 1;` per arm gives `lea edx, [ebp + ebp*4 + 5]` where `DAT[entry + (set * 5 + 5) * 2]`
  folds the row into the displacement (0x1354C0).
- `x = a - b; ...; x--;` moves the subtraction down to the `x--` and spills its operand; write `x--` beside the
  definition. `this->current = 0; this->lists[this->current][0] = x;` stays behind the store, a literal index is
  scheduled ahead (0xC02D0).
- Aliasing: a load that must stay behind stores goes through a pointer (`float * gains = this->gains;`, 0x1162E0; `UINT
  * flags = &this->flags; *flags &= ~X;` for the in-memory `and`, 0x8E5A0, a stand-in). Fields of a
  sub-struct written through a pointer to it are not told apart from the parent's members (0x1BD50A). Read through such
  a pointer, a field is read again after a store through the parent (ADXB_EndDecode, 0x142BA0), and a field read through
  the pointer and again through the parent is two values, so the first keeps a register (ADXB_EvokeDecode, 0x142A40).
  Where the original rereads a member VC7 would merge, look for a struct inside the object and a pointer to it. A global reached
  as `*(T *)((BYTE *)&g + 8)` keeps every pointer store in order around it, plain statics do not (0xBE280); a cast of a
  member's address does not. A member updated on the member in each arm keeps the store before the join (0x666F0).
- Each store of a bitfield word the original keeps marks a read between two groups of field assignments, through another
  pointer or a read-modify-write of a byte local (0x1C3685, `dataToggle ^= 1`).
- Forced reads: `void * c = *(void * volatile *)&context;` loads a parameter at entry (0x1559D0, stand-in); `volatile`
  on a pointer parameter changes the mangled name, on a scalar it is safe. A forced read in a compare or divide stays a
  memory operand unless it goes through a `__forceinline` function (0x685E0, 0x688B0, 0xB46E0), and it stops plain reads
  from sharing.
- A float member declared as an integer and read through `*(float *)&` is scheduled differently (0xF1480, 0xCCAE0);
  declare it float. Where a cast does change a float read, it acts as parentheses, a float local, or an inline returning
  the member by value do (a reference return gives the plain read): 0xEF0E0, 0xDE0B0.
- Parentheses around a float read or product can turn operands and scheduler ties far behind it: `ATan(-(o.x), -(o.z))`
  and `(a * b) - (c * d)` (0xB99E0), `ATan((d.x * -1.0f), (d.z * -1.0f))` (0xB46E0, 0xB4A70), `if ((t += 1.0f) >
  299.0f)` (0x129180). Most change nothing.

## Callee-saved push placement

Callee-saved registers are pushed late, behind an early-exit test, only with one pop block. Each edge into the return
gets its own copy of the value only up to about 8 edges (0x10783FED). A direct `return` inside a block brings every push
back to entry. Smilebit's MUSASHI form for this is in [Control flow](smilebit.md#control-flow).

Symptom: `push esi/edi/ebx/ebp` at entry where the original pushes after an early-exit test, or the reverse; failure
epilogues at the end of the function.

- One result variable at function scope, assigned on every path, one `return hr;`, `break` out of loops (0x17BE70,
  0x17A3E0, 0xC29C0, 0x165130, 0x17B3E0, 0x171B50; partial versions look worse). Return after the loop, not inside it
  (0x164350). An explicit `else { return X; }` after a large then-block keeps that return in place (0x17A3E0).
- Success test as the then-branch, failure arms after success arms, one join after an if/else-if chain (0x164530,
  0x163CD0, 0x1641E0, 0x161E70, 0x151B00, 0x155A60). An `hr` left uninitialized on a dead path stays so (0x1646C0).
- The next step behind a threaded test of the result (`if (hr >= 0)`, MUSASHI's sound library: 0x1766D0, 0x178C40,
  0x174CB0, 0x16C310, 0x179C70, 0x174760, 0x161B00) gives `hr = S_OK` a block of its own and sets the registers. Signs:
  a success value crossing a call in a callee-saved register (`xor ebx, ebx; call strncpy; mov eax, ebx`), a failure
  constant carried across a call, an epilogue per path. A failure preset with a `break` out of a search loads it ahead
  of the loop (`mov eax, E_FAIL`, 0x179DB0).
- The return block is copied into its predecessors before allocation, so a function returning 0 with two different zeros
  (`mov eax, edx`, `xor eax, eax`) has one result and one return (0xB99E0).
- Separate `return -1;` statements keep pushes late, an `||` join moves them (0x651E0); a second loop limit in the `for`
  condition, not an early return (0x1ED60); a tail per case (three cases with a jcc each) sends the push to entry, one
  shared test after the switch does not.
- `if (r < 0) break; } if (r < 0) hr = r;` puts one push at entry and one behind the first test; `hr = r; break;` in the
  loop keeps both behind it; `return r;` brings both to entry (0x161A90).
- A variable in a callee-saved register in one region and reloaded from its slot elsewhere decides the placement
  (0x1C2F70, 0x1BE43B).

## Stack slots and frame size

Symptom: equal code with other `[esp+N]` offsets, or a frame 4, 8 or 0x10 bytes off. Pure slot differences are rare (one
of 340 measured near-misses, 0x170970).

The rule (0x1075A6D7; a model gives 0x18920's frame exactly):

- Count: every operand naming a frame symbol, in the code after allocation and the split pass, before threading,
  cross-jump and tail merge (a store in both arms counts twice). No loop or branch weight; dead stores do not count;
  temporaries sharing a spill slot are one symbol. A spilled `this` is probably counted before spill reloads are
  inserted.
- List: size ascending, count descending; of equal counts, the one that reached it first in code order, which is the one
  whose last reference comes first (0x107595C5). Declaration order and first use do not matter. The key places 1,289 of
  1,356 corpus slot pairs. Equal counts reloaded at one place stand in their pieces' number order
  ([Register assignment](#register-assignment-among-variables), splits).
- Bins (0x1076B3BA): in list order each local joins the most recent bin at least half its size holding nothing live with
  it (the bin takes the larger size and the summed count), or opens one. Address-taken locals share only across disjoint
  scopes (sibling blocks, if/else arms), never function scope with block scope; spilled candidates, float locals in
  memory and `tv` conversion temporaries share by liveness. The first bin gets the lowest address. A spill's slot
  follows live ranges (0x1C3685).
- Homes: parameter homes are tried first, in list order. A value whose life (first reference, not declaration) starts
  after a parameter's last use takes its home; of two, the one with more references; never a struct larger than the
  slot; a `new` temporary can. If a local took a home and the locals reach 0x70 bytes, bins are made again without
  homes. A byte parameter is the smallest symbol, so its home is tried first. An address-taken block local can land in a
  dead argument slot (0x120670, 0x120C70); loop indices go into dead argument slots only when loops share one index
  (0x88620).
- Over 0x80 bytes of bins (padding excluded): sorted by count x 1000 / size, highest first (0x1079C366), by a quicksort
  with middle pivot, not stable, so equal keys follow the order the bins were made in.
- Alignment: bins are placed top down, last bin first; a bin of a `__declspec(align(N))` local has size and distance
  from the top rounded up to N, so the local with a gap above it is the aligned one.
- A counter declared in its `for` is a symbol per loop; one reused counter is one symbol with all loops' references.
- Frame size is the sum of the slots; 4 bytes is `push ecx`; doubles and 8-byte arrays sort after words (`float v[2]` is
  an 8-byte slot after the 4-byte ones, 0xB99E0, frame 0x2C); an 8-byte local array forces an 8-aligned frame; an
  address-taken struct reserves its full size. Block-scope locals overlap slots and set the frame size (0xEF0E0,
  RtlReAllocateHeap 0x120), and declaration scope moves slots (0x105070, 0x162D80, 0x1BE50).

Levers: change the count or scope of the misplaced variable: one `return found` where two stand (0xA6510); give a reused
vector its own local (0xC3410); split a reused local into block locals (0x82FB0's spilled `this`); move a declaration
into its block (0x8C790). A switch-shared local counts every case (0x585E0: 4+2+2 beat 6). Keeping the arguments live
gives a `new` temporary a slot of its own (0xEB540).

- 0x170970: a result unset on one path takes the home of `BYTE flags`; `DWORD flags` puts it in the original's slot.
- 0x18920: `result` and a division temporary tie at 1000; the order needs `toCorner` one array for both loops and
  `hitOnEdge`, `corner`, `pieceBounds` each loop's.
- 0x15520 (`and esp, -32`, 0x94 bytes): the 16-byte `delta` is aligned, the bins are 0x74 bytes and keep list order; one
  `row` and `i`, a `column` per row loop. 0x101600: the aligned bin is `point`, the cosine and sine are one 8-byte
  local.
- 0xB4FD0: `type` and `childCount` tie at 10; `int child = ...children[k]; if (child != -1)` reloads `type` first and
  gives it a parameter's dead home. 0x54750: a local per block (`int bestPlayer = -1;`) shares one slot above `this`.
- Shapes: a pair of locals is one array (`T x[2]`: 0x16F40, 0x17220, 0x8A1D0, 0x81860's `pts[4]`); a frame a word larger
  means a struct member is missing or an array declared larger than used (16 entries, 8 used, 0x7AF90); a `D3DVECTOR4`
  whose w is never set (0x15520, 0x18920); `int c[4]` channels keep slots for register-held elements (0x11BE20,
  0x11FD60); 64-bit out values (0x168130, 0x16C6A0); a float local copying a field goes through a slot, a DWORD local
  takes a register (0x111320); shared locals reuse conversion slots (0x63BA0) and lock pointers (0x15E8D0).

## Frames with EBP

- A function referring to a symbol declared with an alignment over 4 (`__declspec(align(N))`) loses ebp as a register.
  If it also reads a stack parameter it gets a frame pointer, `push ebp; mov ebp, esp` or, with a large frame, `lea ebp,
  [esp - N]`; no `and esp`, which only an aligned local brings. Without a stack parameter ebp stays unused (0x15D90).
  The reference counts where the compiler first sees it, so one optimized away leaves the frame and no trace (0x6DBE0,
  0xC3A60, marked); it is to a global, since an aligned local brings `and esp` whatever becomes of it.
- The aligned symbols: `g_scratchPad` (`SaveData.hpp`; Decode, 0x14370, 0x47160, 0x47230, 0xA6DC0, 0xD27F0, 0xE45D0,
  0xEDC30), `g_fadeQuad` (0x23F20), `previewQuad` (0x50690), `g_identityMatrix` (0x154420), `g_textureTransform`
  (0x159890), `g_shadowScaleConstant` (0x15B240), `g_shaderConstants` (0x14DB70). All lie at multiples of 32 and each
  defining object's `.data` starts at one, so 32 is written; any value over 4 gives the same code.
- To find the symbol: the aligned one has no user that reads a stack parameter without a frame. Where several fit and no
  address tells them apart the function stays marked (0xA2960).
- `#pragma optimize("y", off)` gives the plain frame (a stand-in) and also catches what is written right behind the
  function, such as a `??_G` (0xEDB00, 0xE3720). `if (0) _alloca(0);` gives the biased frame and adds `lea esp,
  [ebp-0x1c]` before the pops. SEH frames keep locals in memory (heap.c). The XDK's asm helpers inlined keep an esp
  frame where the same asm written in the caller forces a biased one (CDevice::Init, 0x192090).

## Address operand order and commutative operands

Symptom: `[eax+ebx+2]` against `[ebx+eax+2]`; base and index of a loop address swapped; the two loads of a sum or of a
store in the other order.

VC7 orders `+` and `*` operands itself; source order only breaks ties.

- First sort: heavier tree first (an indexed load's product outweighs a member read); two plain variables by symbol
  number (a later-declared local first, a local before a parameter, the larger offset first from one base); earlier
  reads of the operands count. ebp is never the base.
- Second sort, after common subexpressions get variables: a hash in which a load through such a variable counts `(number
  & 3) * 0x4000`, the number being its place among the values the optimizer names in its first pass, one per arithmetic
  value in code order, folded ones included. An operation that leaves no code moves every later number: `this->reached =
  1 - this->current` behind `this->current = 0` is a store of 1 and one number more.
- Two members of one structure go by offset, higher first (with a hash of the base): `(p->pos - n + p->len)` loads `pos`
  (0x50) before `len` (0x28) in every spelling. Through a pointer parameter of an expanded function the base is its own
  and the order turns.
- Array elements of a record arrive as scaled trees (`objects + ((i*115 + j + 0x28) * 4)`, plain members `(i*0x1CC +
  objects) + off`); a reassociation pass sets their order (0x107113A1, under 0x107399E5).
- Loads in front of `array[index] = value`: non-candidates (globals, address-taken locals) first in ascending symbol
  number, then candidates left without a register. Symbols come in blocks of 32: parameters and locals 1 to 0x1F by
  first use, globals the next block at the first global, temporaries the one after, inline expansions behind the
  function's locals. A local leaving no code takes a number at first use, an unused one none, a struct local one per
  member read. The 32nd symbol and every later one numbers above all globals.
- Two observations on code that leaves nothing disagree. At 0x6CB20 the `[a+b+d]` order follows the count of earlier
  copy assignments, non-monotonically (5, 6 and 13 work, 7 to 12 do not); at 0x585E0 unused locals and declaration order
  do nothing, and elsewhere dead locals, empty ifs and dead casted reads move nothing.
- Types declared ahead count too: 0x1192E0 reloads two spilled parameters the other way for 16 of every 64 counts, so a
  header change can flip it.

Examples and levers:

- 0xC02D0 needs three folded values ahead of its walk: `count = 0; lists[current][count] = start; count++;
  lists[current][count] = -1;` and the other list as `1 - current`. Look for what a person writes that folds: a member
  read back after a constant store, an index kept in a counter.
- mwRnaAdjustBuf (0x13F0D0) loads the ring length ahead of the flush position because the position is moved back through
  a helper that takes its address.
- 0x14F720's stencil store loads the base first and its texture stores the value first: `stencil` is the 32nd symbol
  with a loop counter and source pointer per arm and the back buffer's width and height in locals. Sign: of several
  stores of one shape, the late ones load the base first.
- Temporaries renumber: a pointer local at one use flips a later reload (0x169EF0); a temporary in one loop fixes a
  later loop (0x6AF00); one `offset` local for the whole function fixes an unrolled copy (0x12C010); a two-element local
  array renumbers temporaries (0x75D00).
- 0x585E0: whether a case's local is its own or shared decides `[a+b]` at its use. 0x9E910's loops flip at different
  thresholds of one counter; a named offset local fixes them locally.
- `a->b.c` and flat `a->c` give the same code, not the same weights (0xAC0B0 needs about 30 flat reads, a stand-in;
  0x8B3E0 flips the other way). When a type change moves `[a+b]`, bisect it read by read.
- Inline `strcpy(path + strlen(path), src)` into a stack buffer is `sub eax, ecx; lea edx, [esp+eax+X]` only inside a
  loop, else `lea edx, [esp+eax+X]; sub edx, ecx`. The six copies (0x2D570, 0x12D120, 0x12D6C0, 0x12DC50, 0x135DF0,
  0x136070) stand in loops of one iteration (`for (int i = 0; i < 1; i++)`) that the compiler discards; `do/while(0)`
  does not do it. 0x12CCB0 keeps `end = path + strlen(path)` for a second strcpy and forms it with `lea` first.

## x87 operand order and evaluation

Symptom: `fld a; fadd b` swapped, `fld st(1)` against `fld st(0)`, a product folded or not, an `fstp` before or after
pushes.

- Sums evaluate right to left; natural source order (`x*x + y*y + z*z`) matches. The heavier tree loads first; a
  `(float)` cast on a product adds weight without code (0x84E80, 0x7F340). fmul operands of equal cost follow source
  order (0x81860).
- An add of two values on the x87 stack loads the operand mentioned later first. For `fld st(1); fadd st(1)` mention the
  half first: `float half = a - b; float middle = (c + d) * 0.5f; half *= 0.5f;` (0xD6D80, 0xE89C0). The first mention
  counts, not the spelling (0x120C70): `float half = 0.0f;` or `(void)half;` flips it, a bare declaration does not. Two
  float locals in a sum load the later-declared first, a local before a parameter (0xC1820).
- A float local pins the first product and stops two constants folding (`5.0f`, `182.04445f`); parentheses around a
  whole right-hand side move its `fstp` (0x19C90, 0x12C500); `float y = this->a; this->a = y + v;` loads `a` first. A
  local read twice gives `fld; fst [mem]; fsub st(1)`, two member reads an integer copy (0xC5EE0).
- `(float)(x * -K) + C` keeps the negative literal and `fadd`; uncast or cast around the sum gives a positive literal
  and `fsubr` (0x115A40); a float product local does the same. The cast also places the fill around a call's argument
  set-up (`p.x -= (float)(n.x * depth)`, 0x7F140, 0x82FB0).
- Member-first compares (`this->x < t`) keep `t` in its slot; `x < c` gives `test ah, 5; jp`, `<=`/`>=` `test ah, 0x41`.
  `!(v.y < 0.0f)` is `test ah, 5; jnp` (0x18920); `radius*radius >= sum` is `test ah, 0x41; jnp` (0xC42E0).
- Divisions by one float local become one reciprocal; the divisor written at each use keeps the `fdiv`s (0x1EFC0). A
  numerator in a local loads first, where a memory operand gives `fdivr`. A float argument pushed with `fld/fstp` comes
  from a float local.
- One float stored to two vertices (`fld st(1); fst [v0.x]`, later `fstp [v2.x]`) is a `double left = x;` declared just
  before its first store (0x131720); a float copy is propagated away, and a double through an inline helper folds back.
- `fxch/fmul/fxch/fmul/fsubp` with four differences kept on the stack comes from `float offset[2][2]` assigned p[1].x,
  p[1].z, p[0].x, p[0].z (0xAD3A0, no stores); 0x151DD0 gets it from scalars kept alive, so it proves no array.
- An order difference with an epilogue difference no spelling reaches can be a shared inline helper (0x84E80).

## Integer widths, constants and bit tests

Whether a constant is added or subtracted, and whether a shift by 8 is a shift, is decided at the width the source
computes in; a later pass narrows without asking again.

- The simplifier turns every integer `a - c` into `a + (-c)`, and a last walk turns an addition back into a subtraction
  when the constant is larger than its negation, both unsigned at the constant's width. On a byte `x - 0x7f` is `sub r8,
  0x7f`, `x - 0x81` is `add r8, 0x7f`, and 0x80, its own negation, stays `add r8, 0x80`. A byte cast narrows the sum
  ahead of the walk, so no byte spelling gives `sub r8, 0x80`. At 16 bits the constant is 0xFF80 and gives `x - 0x80`.
- A later pass narrows a 16-bit operation to a byte when only its low byte is used (a mask with 0xff or a byte read) and
  widens every other to 32 bits, keeping the operation: a subtraction chosen at 16 bits stays one and the load loses its
  `movzx`. It follows compiler temporaries only; a value through a named local is widened.
- A 16-bit `<< 8` into an unsigned destination is `xor r, r; mov rh, rl`; into a signed one a multiply by 0x100 that
  needs sixteen bits, `movzx r16, byte ptr; sub r32, 0x80; shl r32, 8`. So `Uint16 *dst; dst[i] = (Uint16)((src[i] -
  0x80) << 8);` is `mov dl, [src]; sub dl, 0x80; xor ebx, ebx; mov bh, dl; mov [dst], bx` (0x144890, ADXB's 8-bit WAVE
  converter); through `Sint16 *` the 16-bit form, with `(Uint8)` on the difference the `add`.
- At 32 bits: `add r, -c` for a local carried from an earlier block, `sub r, c` when the expression reads the member and
  the load is hoisted (0x1746E0).
- `*str & 0xFF | c << 8` gives `movzx cx, byte ptr [ecx]; mov ch, al`; `(BYTE)*str` gives `xor edx, edx; mov dh, al; mov
  dl, [ecx]`.
- A value picked by one bit of a member as if/else with two constants is made from the whole word: `if (flags & 0x10000)
  return TRUE; return FALSE;` is `mov eax, [flags]; shr eax, 16; and eax, 1`; `if (flags & 0x1000000) state = 7; else
  state = 6;` is `and edx, 0x1000000; or edx, 0x6000000; shr edx, 24`. Every other expression narrows to a byte load
  (0xC06D0, 0xDE9E0).
- Sign tests. `x & 0x80000000` gives `test/js`; at 0x65CB0 the same test on a member gives `cmp [mem], 0; jns`, and the
  two records are not reconciled. `(int)x < 0` gives `cmp/jge`. `x & 0x80` on a byte gives `test bl, bl; jns` where
  `(char)x < 0` gives `jge` (0xBAA30).
- Bitfields: two assignments folded into one `and` with a combined mask were adjacent. The xor merge `(y ^ x) & m ^ x`
  means x has another use and goes with `movzx`; `xor r, r; mov rl, [m]; and r, k` goes with the fold. An extra bit
  cleared in a combined update is another field assigned 0 in the same run (0x1C2F70).
- `shr 0xB; shl 0xB` is `(x / 2048) * 2048` (ADXT_Create); beside `and 0x7FF` it is `/ 0x800 * 0x800` and `% 0x800`.
- A float state is `FtoDW(1.0f)`, an inline returning the bits: its zeros are immediate stores where an integer 0 takes
  the zero register (0x1564B0).

## Block layout, tail merging and cross-jumping

Symptom: blocks in another order; a failure block inline where the original has it at the end; two copies of a tail for
one, or the reverse; a jump to the other of two identical blocks; a backward jcc to an exit.

**Initial order.** Reverse postorder of a depth-first walk taking each test's jump edge first, the edge that skips the
statement under the test (0x1070BE21, 0x1073A970). So arms and cases lie in source order, a block sits after its last
predecessor, and a `for` (test at the top) visits its exit first and lays it out last. A backward jcc to an exit comes
from a move or a tail merge.

**Passes.**

- If-conversion (0x1071DC55, end of 0x1073A28B): `jcc L2; d = a; jmp L3; L2: d = b; L3:`, one assignment per arm, L2
  reached only by that jcc, one `d`, becomes setcc. It precedes copy propagation, so a second name stops it (`UINT *
  state = &this->padState; ... *state = 1;`, 0x1274D0); a dead store, second test, inline setter or `self` copy do not.
  setne is formed before identical tails merge; two identical `return TRUE` arms keep two returns (0x2BFF0).
- Jump threading (0x107041FD; forward pass 0x107061FD): from each finished block it scans a successor's first
  instructions, allowing one assignment and pure tuples, then needs a compare (not a switch); a one-case switch does not
  thread. A flag set and tested again threads away after the list has its order. 0x178100's `mov edi, 0x800401F0; cmp
  edi, 1` is two copies ahead of the test, one too many: an inline helper's own result variable.
- After allocation, in order: split ([Register assignment](#register-assignment-among-variables); both halves get flag
  0x04), cross-jump, schedule ([Scheduling](#scheduling-of-loads-stores-and-pushes); anything issued with another
  instruction loses 0x04), fold (0x10753DE7, 0x10755BD9, backward: `mov r, [m]; op r` folds back only adjacent and both
  flagged). A split compare folds back only if its load issued alone.
- Cross-jump (0x107483D6, walk 0x107484EE): a jump is compared with the code in front of its target, walking back over
  labels and unconditional jumps up to 30 instructions or a conditional jump (speed). It matches through a dependency
  graph, taking equal instructions out of the middle of either side, over several rounds; an empty join block right
  before the label stops it (a nested `?:` leaves its outer arm unmerged). The survivor is in the walked region, usually
  the last arm's.
- Tail merge (0x10747812, 0x10784778; per label, per pair of jumps to it): a common tail of 20 bytes or less stays apart
  unless the predicate (0x10784B60) says yes. Given the first differing instruction X and the tail's jump Y: yes if X is
  `ret` or an unconditional jump, or a conditional jump without flag 8 targeting the label after Y while Y reaches the
  exit marker (op 0x2C6) in at most 7 unconditional hops with no conditional jump. Size optimization merges unasked.
  Equality is op, the low 12 bits of the word at +0xA, destinations and sources (0x10747514).
- Block move (0x1074DA86, after 0x107495E5). Phase 1: at `jmp L` or `jcc X; jmp L` followed by a label, with L forward
  and a barrier (`jmp`, table jump, `ret`) before L, the block from L to its first terminator (jcc excluded) moves
  behind the jump and the jump goes; if only the jcc's target qualifies, the jcc is inverted and that block moves. Phase
  2: an unconditional jump to a block of at most 20 bytes becomes a copy of it (every epilogue copy). A jcc takes no
  copy.
- Tail calls: a final call becomes a jump only when the caller takes as many parameter words as the call passes; a call
  and pop at the end of a function that ignores its parameters means an unused parameter (0x141940).

**Consequences and levers.**

- Tails merge after allocation: tails written out in full merge with the original's registers, a `goto` to a shared exit
  does not (0x100BB0); two identical blocks stay apart only with different registers (0x115E30). One store after a chain
  gives `x = 0; jmp end` copies (0x100780, 0x104EF0).
- Every arm returning keeps the first of identical exits, a shared tail the last (0x158490, 0x159890); identical case
  tails stay in the later case (0x158F00); an explicit `else` keeps a shared return in place (0x14DB70); `break` against
  `return` in a case decides a shared tail (0x129180). A two-element local array stops tail merging of duplicated switch
  arms (0x3B7E0).
- A merged tail is turned round: independent instructions of the survivor come out reversed (`a = 1; b = 2; c = 3;` in
  both arms stores c, b, a; `f(&local, p->m + K)` becomes `mov edx, [m]; lea ecx; add edx`). A mirror-image run with all
  around it right is a statement on both paths ahead of a join, however far (0x90CA0). A tail written once keeps order.
- Equal small blocks (0x1395F0): cases that break to code right behind the switch are each compared with the last arm of
  the last case and lose a shared store (`x = 1; y = 1` becomes `y = 1; x = y`); whole arms in the original put the join
  behind an if/else whose other arm ends in a loop. `mov r, 1; mov r2, r` stands only in a block nothing jumps into, so
  an immediate where a copy would do marks a join target.
- An arm behind the `ret` jumping back to the common end (0x861A0): `found = FALSE; if (query) {...; found = TRUE;} if
  (!found) { miss } else { hit } end` threads after the order `[query][miss][hit][end]` is set and the move gives
  `[query][hit][end; ret][miss; jmp end]`; the miss's first temporary is a turn ahead
  ([Register assignment](#register-assignment-among-variables), rotation).
- Two blocks behind a chain, each behind a flag (0x1626C0): both tests thread away and one move walks `[axis; jmp
  D][hat; jmp H][slider; jmp D][H][D]`, leaving the slider jumping back to D. The move needs a statement that stays (`hr
  = E`) between the last arm and the test, and the block behind the chain must not equal another arm's small tail behind
  a `jmp`.
- `if (mode == 0) { bounce } else { thrown; } if (mode != 0) return; knock over;` pulls the knock-over up behind the
  bounce: the thrown code is numbered first and laid out last (0xD34B0).
- One `return -1` behind a loop shows as two copies (0x6EA90: `jb loop; or eax, -1; ret` and `jge ok; or eax, -1; ret;
  ok:`): the loop's exit jump takes a phase-2 copy.
- A flag threaded after layout (`int clamp = 0; ... if (clamp == 0) return x;`) keeps the clamp last until threading
  takes away its second predecessor, then the move carries clamp and exit up (0x1EBE0); a `goto` cannot. A constant
  threaded past a test (`default: hr = E_NOINTERFACE; break; ... if (hr >= 0) hr = init();`) leaves a jump before it
  (0x162AB0, 0x178A00).
- Which copy a jump reaches follows where the tail was written: 0x129180's fade steps 2 and 1 `break` to one
  `DrawKeyboard(); return;` behind the switch (`default: return;`), step 0 keeps its own.
- A nested if testing the failure first against one `&&` chain changes registers (0x3D2D0). Separate `fld x; jmp join`
  copies ahead of a shared `fmul K; call ftol` are one conversion per arm (0x22AF0, 0x214C0). `sete` before a decrement
  is `f = a == b; a--; if (f)` (0x1C34CA).
- Smaller: a `switch` orders blocks where an if-chain cannot; a BOOL local for an `||` test keeps the then-branch first
  ([Control flow](smilebit.md#control-flow), conditions); separate early returns keep failure code inline, a combined test moves it
  to the end (0x42D80); threading skips an impossible second test on a local, not on a member read; `if (this != NULL) {
  ...; return; } break;` keeps a block last (0x7E180); arms computing the same value get it hoisted above the test
  (0x162BC0); a case that is all tail shows its label on another case's copy and still takes a rotation turn (0x56990);
  `mov ecx, [x]; jmp` into one `cmp eax, ecx` is a test written in each case, merged before the fold.
- A jump-target difference looks equal to an instruction-only count; check targets with `match.py`.

## Duplicated statements, repeated tests and the merge after allocation

Register weights are counted on the code as written; identical tails are merged, statements both arms begin with are
hoisted, and jumps are threaded through repeated tests after registers are assigned. A statement written in both arms
gives other registers than the same statement written once, and a layout no nesting gives comes from a repeated test or
a duplicated arm. Smilebit writes both often ([Control flow](smilebit.md#control-flow)).

- Hoisted late: a compare reading a register loaded before the moved statement, `mov eax,[m]; ...; cmp eax,2; mov
  eax,[n]; lea eax,...; jne`, is the statement written in both arms (0x142A40, 0x11DD10); written once ahead, the
  compare stays on memory. A store first in both arms gives `cmp [m], -1; mov edx, [table]; mov [v], edx; jne`, the
  fall-through arm keeping edx (0x10A750). A store hoisted between the compare and the jump is a store written once
  after the if/else (0x109FA0, 0x10A050). The hoist needs both arms to give the store's `lea` one register, which
  depends on where it sits in the second arm (0x118170). Loads between a test and its branch are reads written in each
  arm (0x86730).
- Shared tails: two values swapped between registers in a function whose switch or if/else arms share a tail: write the
  tail in every arm (0xF77F0: 640.0f wins edx from the switch value; 0x1247F0: the handle wins esi). The merge shows as
  one arm jumping into another's tail. `mov ecx, ebx; push ebx` in a block with several predecessors is two merged
  copies (0xAE6C0); `mov ecx, edi; mov edx, edi` is a rotate block written in both arms (0x85A60). Not always: 0x1008E0
  and 0xF1480 are worse with their tails written out.
- Calls: shared argument pushes above a test, or `push N; jmp common`, are the call written in each arm with its own
  constant (Progress 0x47410, 0x11E420, 0x21F30); a 1 or 0 pushed by a branch is the call written once per value; `mov
  ecx, this` ahead of a push both arms reach is the call written in each arm (0x1358B0); an argument pushed before the
  test is a call written in each branch (FAbs, 0xBFA20).
- Identical arms: a value reloaded and never used, or a branch where setcc would come, is an if/else with identical arms
  merged after allocation and if-conversion; a memory compare vanishes, a register compare leaves its dead load
  (0x130BA0, 0x130FD0, 0x2BFF0, 0x34830, stand-ins; identical-arm stores in 0xCA1C0, 0xCD390). A store that seems to
  need both arms can stand for a local of one: 0x3E230 and 0x425D0 store matrixCount once behind the kind test once
  `MeshDescription * model = node->model;` is read first, as their out-of-line sibling 0x40590 begins. Read the
  out-of-line sibling of an expanded block for the locals the block had.
- An `else` shared through a `&&` chain with a register loaded above the last jump is the test nested and the `else`
  written twice (0x10F670). `&&` lets a failed test thread into a shared else and reuse the earlier flags (0x1670B0).
- `test eax, eax; movzx eax, dl; je; shr eax, 3; jmp; shr eax, 2; and eax, 1` is `if (wall) { if (mask & 8) x = TRUE;
  else x = FALSE; } else { if (mask & 4) ... }`: each inner test becomes extension, shift and `and 1`, the `movzx` goes
  over the jump, the tails merge; `((BYTE)mask >> 3) & 1` keeps `xor r, r; mov rl, dl` per arm (0x18920). The CRT's
  `movzx` between a compare and its jump is `isspace` in both arms of the macro's `?:` (strtoxl).
- One `test 0xA` with wrong registers around it is `(m & 8) || (m & 2)` joined after allocation, so 0xA never competes
  for a register (0x134E00).
- `fst x; jmp` into a join behind its `fld x` is the join's first statement written at the end of every arm (0xC1820).
  `lea r, [x + K]; mov edx, r` in both arms is each arm copying a vector member into its own temporary, copied on behind
  the arms (0xC1B30). `or eax, 0x1200; or eax, 0x1000` ahead of a test is one render state set in both arms, its flag
  hoisted after constant folding (0x1564B0).
- Threading: `if (a != 0 && b != 0) X; else if (a == 0) Y; else Z;` lays out X, Y, Z with the first test's jumps going
  straight to Y and Z (0xC5EE0, 0xD34B0); nesting or `goto` pulls a single-predecessor block up next to its jump. A flag
  set in the arms and tested behind them is threaded and puts the path that sets nothing last: `int direction = 0; if
  (down) { ...; direction = 1; } else if (up) { ...; direction = 2; } if (direction != 0) ... else ...` (0x1358B0;
  signs: a flag slot with a constant stored per arm, early returns laid out behind everything). `distant = TRUE` with
  the near code under `if (!distant)` where a goto would stand (0xE6F70, 0xF1480).
- A test written twice, at the end of the first arm and behind the arm for both paths, loads its constant ahead of the
  branch (0xC42E0); written `else if`, the constant is loaded inside the first arm. `cmp ecx, ecx` is a repeated `kind
  == 1` with the 1 in a register (0x138290).
- `goto`: a label's block moves right behind the last `goto` to it, wherever written (0x176E30), so a kept first copy is
  no real goto. `je fail; jmp over` where `jne over; jmp fail` is expected is a real `goto fail` to a copy kept later
  (0x2DBE0). A goto into the first arm gives `if (A || (B && C))` with the then arm first (0xD17F0, 0xD9220).
- A search returning the index or nothing is an inline function returning the index from the loop and 0 behind it,
  tested `index != 0` with the success code under the test and the failure behind (0x14F340).
- `setne dl; dec edx; and edx, 0x102; mov eax, edx` is `if (c) x = 0; else x = 0x102;`; `x = c ? 0 : 0x102` computes in
  the variable's register (0x171B50). A negated test in a BOOL moves block layout (0xD4860, 0x1C08AB).

## Switch forms

- `switch` gives the `dec/dec/sub` chain where `if (x == 1)` gives `cmp`. A one-case switch is `sub eax, N; jne` or `mov
  r2, r1; dec r2; jne` with no test (0x69A70, 0x118170); inside `if (j == 0)` the compiler folds j, so where the
  original still indexes with j the test is `switch (j) { case 0: }` (0x2F7F0). `test eax, eax; je A; jbe B; cmp eax, 2;
  ja B` is a switch (0x66110: `case 1: case 2:` and `case 0:`). An enum or int state switched as `switch ((UINT)x)`
  gives the unsigned `jbe/ja` chain. A range test after a switch on the same value is a second switch (`case 5: case
  6:`, 0x10B740, 0x10C2B0). Explicit case ranges give pivot trees (the USB hub stages).
- Sparse compare trees are switches with the cases in the original's block order; a guard before one is `if (!x) break;`
  (0x158F00). Case order may be unnatural (6, 1, 0 in 0x78CC0); the jump table's first entry is the first case.
- A case sharing the default's code with its own table index has its own copy of the statements. `case 1: if (...)
  break; default:` gives `dec eax; jne`. A case with the same instructions as a branch ahead of the switch merges into
  it only when it does not stand right behind the table jump (0xFB680, 0xFA8A0).
- A switch filling a variable with a shared call tail and the failure last is `int id = -1; switch ...; if (id != -1) {
  return call; } return -1;`, cases in natural order (0xE3090); a return from `default:` copies the tail into every
  case. `return base + index;` behind the switch is copied into each case (0xF7BE0).
- A case jumping backward into another's tail has the tail written out, joined by the merge; a forward `goto` puts the
  shared block after its last predecessor (0x73C20). A flag set per case gives one `test [flags], imm` per case and a
  shared `je` (0x115030). `jp`/`jnp` polarity can need explicit returns per case (0x99FC0).
- A parameter read in the arms of a jump table is reloaded from its home in each arm, and a plain local copy is
  propagated away. A two-definition local, `UINT slot = index ? index : index;`, survives until the webs are built and
  then folds to nothing: one register across the table, no code (0xBAA30; a stand-in, and a general way to split a web).
  A parameter reread from its home in a default block is not a register candidate; `volatile` on it is the stand-in
  (0xBA800).

## Scheduling of loads, stores and pushes

Symptom: the right instructions slightly reordered: a store sunk below later loads, `mov ecx, this` between pushes, an
early `lea`, two neighbours swapped far down straight code.

The rule (0x1074EEF2):

- Regions: at most 81 list entries, from the last label or jump; a jump ends a region early, the next starts where it
  stopped (0x1074E31E; the limit is the byte at 0x1074E33B). Nothing crosses the cut. Entries without code count: a
  deleted user label (op 0x2CD), an unwind marker (0x2AA), a float conversion (0x267). The first region counts from
  behind `sub esp` when the first block stores to a stack variable, else from the first instruction (0x1074E83B).
- Priority (0x1074F1BE, 0x1074F646): height (longest dependency path with latencies to the region's end) plus the count
  of dependents, plus 32 for a load; a compare feeding the closing jump goes first once ready. One instruction issues
  per cycle to a port (0x1074F09C); equals stay in list order, so a tie the other way is never the scheduler's doing.
- Aliasing: a load that enters the ready list only after a store depends on it. A pointer read from memory inside the
  function may point at any address-taken local and its loads wait for that local's stores; a pointer parameter cannot.

Levers:

- Statement order sets hoisted loads and stores independently; for a short block try every order (0x8AEB0: one of 120).
- Arguments are evaluated last to first, and a same-unit callee's parameter order sets its callers' scheduling
  (0x5D3B0's out parameter first moves 0x5D6F0, 0x5D900, 0x5E880, 0x5E9B0).
- Float conversions move a cut: a float local taking a sum or member before it is passed or multiplied (`float reach =
  this->radius + 8.0f; TranslateZ(reach);`) leaves one, parentheses around a product or negation that more arithmetic
  follows one per pair (`float x = (p[0] * 10.0f);` two). A value used twice, only stored, or returned by an inline
  function leaves none. 0x10CA60 needs four per digit (also 0xEAFC0, 0x111DF0). Sign: the pair near entry 81 or 162. `x
  = (a - b);` can schedule differently from `x = a - b;` (0x1191D0).
- Two instructions feeding only one call keep list order (`mov edx, [m]; add edx, K; lea ecx, [local]`); the `lea` comes
  between only when earlier in the list: a first argument `this + K` used again gets a variable at the head of the
  statement (FindFreePlace 0x8BB60), or the call is in a merged tail (0x90CA0).
- 0x15D2E0 reads the vtable ahead of `data = NULL` because the code is `copyBlockBack(entry->buffer, entry)`, a
  `__forceinline` helper taking the object as a parameter (a plain `inline` that size stays a call under `/Ob1`). Signs
  (0x18920): a member read once across stores to locals and again after each call. What the helper holds moves registers
  outside it; its parameter order does not.
- A member read back right behind its store is the stored register copied to the next scratch register; the local it
  came from is pushed as is and joins allocation (0xDC290's `this->turn`).
- 0x6DBE0: a struct local passed by address, declared in a loop body, has a copy's loads scheduled three ahead of the
  stores, declared for the function each store precedes the next load; `int bucket = best & 0xFF;` as a local is made
  behind the table base's load, in the subscript ahead of it. A block-local struct at the top of a loop body changes
  copy order (0x22AF0).
- Floats copied as words (`*(DWORD *)&a.x = *(DWORD *)&b.x;`) are no float uses; their stores mix with the x87 code
  behind (0x15520). `volatile` stores keep source order and stop `rep stosd` (the XDK push-buffer pointer is `volatile
  DWORD*`); a pointer view for a store that may alias keeps a load next to its ALU op (0x4BF70).
- A three-int copy as an unrolled `for` schedules differently from statements (0x83F50, 0x836F0). A run of stores starts
  with the member read from a local structure (0x14F340).
- Smaller: `a = b = x` against separate statements; raw dword copies stop forwarding into a following `+=`; struct copy
  against per-field; a counted zeroing loop for `mov ecx, N` before the `lea` (0x36760); the `strlen`/`strcpy`
  intrinsics; a float local for a macro argument (0x82CA0); products before pushes need a float local and a float view
  (0xD79E0, 0xE93C0, 0xF0690); `int angle = ASin(c) & 0xFFFF;` as its own statement.
- A zero store before an eight-float zeroing loop gives `mov ecx, 8; xor eax, eax` and sinks behind the rep as an
  immediate; after the loop it makes eax first and shares the zero (0x14CAA0). No general order: of 219 such rep-stos
  sites, 35 load the count first and 184 the zero.
- A split compare not folded back (`fmul; mov eax, [x]; cmp eax, ebx; fstp` for `fmul; cmp [x], ebx; fstp`) shared a
  cycle. `(x * 1.0f) * k` leaves op 0x267 to take the slot, as do `(x + 0.0f) * k` and `(1.0f * x) * k`, so the spelling
  is no evidence of the wording; `x * 1.0f * k` does not match. The unfolded shape occurs nowhere in the XBE.

## Loops: unrolling and rotation

VC7 unrolls plain counted loops itself: fully for short constant trip counts, by 4 for 24 and 32 trips, by 5 for 25 and
95, by ten for 20 and 40; the array shape sets the factor (19*5 floats). One more real compare in the body stops full
unrolling (0x6FAC0); a loop counting down is not unrolled. `/O2` rotates a loop (test at the bottom); `/O1` jumps to a
test at the bottom. Symptom: repeated statements where the original has an unrolled loop or the reverse, an extra
counter in a slot, a test at the top. Write the plain loop.

- A hand-unrolled loop is a plain loop. Sign: a top test `last + 1 >= 4` and a bottom test `x + 3 < last` that disagree
  (0x120C70). Four written-out compares storing one field are a loop (0x10AF10). `k++, row--` keeps the flags for `dec;
  jns`.
- One copy of an unrolled body with its address sum the other way round (the fifth of eight `[eax + edx + d]`, the rest
  `[edx + eax + d]`) is two nested loops, `for (i < 4) for (j < 8) a[i * 8 + j] = b[i * 8 + j];` (0x4D460): the inner
  loop is unrolled whole, the outer index reduced to a step of 8, and the copies get temporaries numbered apart from the
  body, which sort the sum differently. Sign: one copy differs only in operand order, and copies times step is the
  bound. The records disagree on one point: 0x4D460's note says one loop of 32 reads through one temporary in all eight
  copies, while plain loops of 32 trips unroll by 4.
- A loop left unrotated (test at the top, `jmp` back at the bottom) where every `int` form rotates is an always-true
  test of an unsigned variable, `for (n = 0; n >= 0; n++)`, folded after the loop shape is decided (0x1437B0, 0x5DC90).
- A `for` with a `break` tested after it keeps an outer loop unrotated (0x52350). A loop that tests its list at the top,
  again behind the step, and reads it a third time for the body is `while (list[i] >= 0) { ...; i++; if (count >= K)
  break; }` with the list read through `this` each time (0xC0050); `for (...; count < K && list[i] >= 0; i++)` is not
  rotated and shares the read. A value loaded right before a test (`mov ebp, [...]; test ebp, ebp`) is a plain `while`,
  not `for (;;)` with `break` (0x79210).
- `goto` and `do` are reconstruction artifacts: a plain `for` over a list gives separate step and test blocks and the
  copy of the next node before the test (0xC40A0). A copy behind a guard's branch, not ahead of it, is a guarded `do`,
  `if (c > 0) { pointers; do { ... } while (c > 0); }` (0x11E420).
- `while (x--)` on a struct field decrements in memory at the top of the body and on the exit path (0x1C3161).
- A `jmp` over padding to an aligned label with no back edge (0x117060) is a loop whose back edge is taken away late:
  `do { ... } while (mgr == NULL);` with mgr known non-null (a stand-in). A one-trip counted loop and `do ... while (0)`
  go too early to leave it.
- Loop tops are aligned to 16 only for a small gap: 10 and 11 bytes are left unaligned, 9 gets a `jmp` over a 7-byte
  pad, 3 a plain pad. A missing pad is no sign of another loop form (0x14F340).
- `for (int k ...)` leaks into the enclosing scope (VC7's old rule): a later loop reusing the name is the same variable.
  A counter read behind its loop is folded by the front end into one sum before its final value is known:
  `this->items[i].childActions[k]` after `for (k = 0; k < 16; k++)` is `(i * 0x92 + k + 0x7E) * 4` and remakes the `i *
  0x248` a register holds; written with the member at that offset it uses the held product (0xB4FD0).
- A slot set ahead of a loop, stepped by the element size and never read (0x10FF20), is the pointer of an unrolled inner
  loop of self-assignments, `rows[i].shown[n] = rows[i].shown[n]; rows[i].next[n] = rows[i].next[n];`: it is made before
  the copies are discarded and stays. Its start is the loop's second reference (`next[0]`). Stepped-only pointers, empty
  loops, a single self-assignment or the loop counting down leave no slot.
- Loop-derived pointers (`keys[i] = keys[i-1] + size`, RacePathManager) and small zeroing loops match where `memset`
  does not. Increments in the for clause stand in the original's order. `while (n > 0)` for a walk (0xC02D0).

## Induction variables and strength reduction

VC7 makes walking pointers and counters from indexed loops itself, so a source that walks a pointer or steps an offset
by hand is suspect whatever the bytes look like. Index the arrays first: `placements[i]` (0xBAE10), `this->points[i]`
(0xD0410), `rects[7 + i]` (0x1387A0, 0x138290), `this->corners[i + 4]` and `feet[i]` (0xEF0E0), `points[index]` with
`index += step` (0xC1820), products `row * 0x80` in the loop heads where the source stepped `y0 += 0x80` (0x12DFC0).
Symptoms of a walked source: a pointer load or `lea` on the wrong side of the test, slots rotated between arguments, a
spill of `point + 1`, a zero hoisted into ebp, the step scaled at every use where the original keeps `step * size` in a
callee-saved register.

- What is reduced (0x12B530): `g * 24` in a loop over g becomes a variable stepping by 24 against a scaled bound, but a
  product of that variable is made where it stands, so `table[g * 24 + y][x - left]` makes `(g * 24 + y) * 24` per row
  with y in a register; a source variable stepping by 24 itself (`glyph += 0x18`) is reduced again and leaves y in
  memory. A variable is an induction variable only if it is stepped itself: `left += 0x18` makes `left * 4` a slot
  stepping by 0x60; `left = right` is a copy and the product is a `lea` per glyph. Read the original's steps and bounds
  back: a counter stepping by an element count to count times elements is an index the source scales by hand.
- The base of the reduced variables is their second reference: writing a member in both arms (`a[k+3] = 0` / `= 0xFF`,
  which becomes `sete/dec/and`) moves it (0x12DFC0).
- Pairing: the loop pass pairs basic induction variables whose increments have the same op, step, block and type (the
  type word does not tell `D3DVECTOR *` from `float *` or `BYTE *`). The one with more references in the loop (every
  instruction naming it, the increment included) is kept, a tie keeps the lower symbol number; the other becomes the
  kept one plus the difference of their starts, and strength reduction gives each derived use a pointer whose increment
  sits right behind the kept one's. So the loser's `add` follows the winner's whatever the source order. The pair is
  refused, and the for clause's order stands, when both are live after the loop, steps or types differ, the start
  difference is not loop-invariant (an address, a constant or a symbol the loop does not define passes; one made from a
  memory read or another stepped pointer does not), an instruction between the increments names the loser, or both
  incremented values are used after their stores. A loser whose start is no difference of two constant addresses (a
  stack array against `this->member`) is rebuilt by a `lea` that never folds back (`lea edx, [esp + ecx - 0x2fc]`).
  Indexing every array by the counter avoids the question (0xEF0E0).
- `int` counters are reduced where `UINT` ones are not: with `int` the row test of 0x1387A0 becomes a pointer compare.
  `test r, r; jbe` before a countdown is `for (UINT i = 0; i < n; i++)` with n in a local (0x138290).
- A multiplier `(float)(t + 1)` gets a counter of its own (0x63760). `switch (i - 1)` is the reduced slot starting at -1
  (readMap 0x35640). Records walked by byte offset through a struct view give `[idx + base + k]` and inner loops
  counting down (0x9E910). A search over `p->items[i]`, `i < p->count`, storing to locals only, loads both once and
  counts down with a walking pointer (0xC1B30).
- A pointer standing on the second member of an entry (`lea ebp, [ebx+0x378]`, entry at +0x374) is `axis =
  &this->axes[i]` in the body (0x167180). `add r, K; mov r, [r]` is a pointer to the field set ahead of the loop
  (0xDC1F0). A local holding `&array[i]` shares `i * 4` (`shl`, `[base + reg]`); indexed, the address is shared
  (0x62F50).
- Two pointers to one array with a copy at the latch and the entry edge (`mov esi, ecx` behind `add ecx, 2`): a pointer
  set by copying the other is folded into it before allocation, so both come from the base expression (0x11E420).
- A reload behind stores through the same pointer is the loop variable advanced itself (`step = step->next`); through a
  second variable it is hoisted (0xC02D0). `mov link, node; mov last, node; mov node, [link]` is a walk with no node
  variable, `for (link = &head; *link != 0; link = &(*link)->next) last = *link;` (0x142320).
- `p[j] = p[i]; i++; j++;` keeps `[ecx+eax*4+K]` and avoids `rep movsd` (0x120EA0). The low half of a 64-bit sum copied
  at the loop top and made at the bottom is the sum in the condition and the body, `while (start + total < end) { cur =
  start + total; ... }` (0x178F40). A member read in the loop where a local would be hoisted keeps the per-iteration
  recompute (0x14E600).

## Block copies and intrinsics

- `for (i = 0; i < 95; i++) trail[i] = place;` with a local `D3DVECTOR` becomes the first vector's stores and a forward
  overlapping `rep movsd` of 282 dwords (0xE69E0); `out[i] = *in` that may alias and `out[i] = out[0]` stay loops. Not
  every `rep movsd` is this: 0x466D0 is one aggregate copy, 0x47970 a matrix loop, 0xD27F0 explicit overlap.
- `memset` for one zero store (0x11CA00) keeps the store ahead of the next call's pushes. `memset(start, 0,
  sizeof(start))` gives `mov edx, esi; mov edi, esi` and an odd store order where separate stores give one `xor` each
  (0x1395F0). `memset(out, 0, sizeof(*out))` gives a zero in eax for one block where three 0.0f stores feed the
  function's zero register (0xC1B30). `x = 0.0f; memset(&y, 0, 8);` is the mixed immediate and register zero (0x666F0).
  CRI writes zero runs as an 8-byte `memset` (0x141EA0, 0x143810, 0x1439D0, 0xAD4B0).
- `memcmp(&a, &b, 4) != 0` loads the first block and compares the second in memory, and the block copy behind reloads it
  (`mov eax, [a]; cmp eax, [b]; ...; mov edx, [b]; mov [a], edx`); `a != b` keeps b in a register (0x167180).
- `mov al, [ecx]; inc ecx; mov [edx], al; inc edx; test al, al; jne` is the `strcpy` intrinsic; a hand-written loop
  reads the same but its destination has two more references (0xFB680).
- 64-bit (0x175DC0): a `ULARGE_INTEGER` read through `QuadPart` is one value shared with the same read in a test; the
  union assigned whole is a block copy, low then high half through one register, sharing nothing. A parameter an inline
  function takes by value is read where the call stands (both halves loaded at the top of the arm, stored at the end),
  since the body's stores may change its source. A 64-bit against 32-bit compare uses a zero register and `jb`; `test
  ecx, ecx; ja` is a 32-bit test of the high word (0x46B60).

## Inline expansion

- At `/O2` a callee is expanded at its calls in source order until an allowance for the caller is used up: four in
  cvFsOpen, five and not six in cvFsGetFileSize. A call the compiler later finds unreachable still counts: cvFsOpen
  expands its report at calls 1 and 3 and calls it at 4 to 6 because of a never-true test at 2. The decision is per call
  site; `__declspec(noinline)` fits where real calls follow inline-looking code (0x13E1A0).
- Under `/GX` a function needing an unwind state is not expanded, even inline: a base constructor from a derived one, a
  base destructor from `Release` (0x158C80 calls 0x158A70). Without `/GX` both are expanded.
- A block that is a same-unit function expanded is written as the call. CRI's later library calls `cvFsError`,
  `releaseCvFsHn`, `ADXSTM_Tell` where the game has the body: write the call (its `push reg` of a register known to be
  zero comes with it). Helpers the image lacks are static functions without an address, called (`mwlRnaStartCopy`,
  `mwlDsCopy`); a never-true test in one leaves its mark (`ret = n` in 0x13E790 and 0x13E920 is `ret =
  mwlRnaStartCopy(...)`, whose `if (n <= 0) return 0` is threaded away).
- `return` in a helper is a jump to the helper's exit. A `__forceinline` helper in the middle of a function gives direct
  returns with their own epilogues and a late push; one result and one return give the same (0x178C40, 0x178100).
- A stub that jumps backward into another arm (`push args; jmp`) is one `__forceinline` helper called in each arm
  (0x2DBE0, 0x22200, 0x162AB0). Written out, VC7 keeps the last copy; with a `goto` the second copy's weights are lost.
  Plain `inline` does not expand these.
- Calls written in a destructor are bound directly ([Class shape](smilebit.md#class-shape), `~CInputManager`). An `inline` member
  never called out of line is not emitted; `static __forceinline` leaves dead copies.

## Exception handling

- Under `/GX`, calls to `extern "C"` functions and to same-unit leaf definitions count as non-throwing and the try goes
  with its frame: declare undecompiled callees inside a try as C++. An `extern "C"` callee also makes a same-unit caller
  non-throwing (0x17A000 keeps its `catch (...) { throw; }` only with a C++ declaration of `std::_Uninit_fill_n`,
  0x17ABC0). XAPI functions declared in a C++ namespace count as throwing where the C functions do not: after a local
  with a destructor `XAPILIB::SetEvent` forces the -1 store unless `__declspec(nothrow)` (0x17A3E0).
- A callee declared `throw()` takes away the state store before an inlined member destructor (0x1743B0). A member
  destructor whose calls are proved nothrow sets no state; a call through a member pointer always does (0x16E7E0). The
  `-1` store before a base destructor is left out when the callee is in the same file and visibly does not throw, so a
  missing one means the hierarchy spans two objects (0xC2030; the scalar deleting destructor ending a class is a good
  edge).
- A `new` whose constructor is in another object gets a frame unless the constructor is `throw()`; with neither frame
  nor a visible constructor the object was built without `/GX` (CurveFactory). Two `new`s in an if/else keep their own
  states and share one hoisted `operator new` (0x62030).
- An unwind-map entry with no action is a `new` the compiler finds dead: it keeps its state number, loses its cleanup,
  and the live `new` stores the next state (0x119590). `if (0)`, `while (0)` and code after a return give it; a local
  with an empty destructor gets no state.
- Helpers ending in `catch (...) { throw; }` keep the caller's try (0x164C20). `_Insert_n` has two try blocks with
  `_Ucopy` expanded at the first calls and called later (0x161010, 0x163430). A C++ operator definition changes the
  unit's EH inference: 0x4A8F0 and 0x4A900 are `operator new` and `operator delete`.

## Literal pools, relocations and data

- The row diff hides one-bit float constants; compare float immediates (0xEF0E0 needs `2.7777778f`, and `2.7777f`
  differs in one bit). How many digits a literal carries: [Floats](smilebit.md#floats).
- A first difference at a literal's range or at `operator new+0x0` is usually an offset shifted by a missing or extra
  call earlier in the function.
- Constant data used together (IIDs) is defined in address order. Float literals an object defines first are its own
  `__real@` COMDATs. Functions sharing an object's constant pool are compiled in one unit with every user written
  (CBouncingWalker). A file-local static that explains the scheduling also tells which object owns the data.
- Data missing between two statics shows as `_DAT_x+0 is y, original z` with the bytes equal: add it, non-static when no
  code uses it, since an unreferenced static is discarded (0xE45D0).

## Library code

Per-unit flags of the libraries are in [Flags](building.md#flags); how CRI and Microsoft write is in
[The library authors](smilebit.md#the-library-authors).

- CRI big-endian shorts: `movzx r16, [p+1]; mov rh, [p]` with no `xor` is `CRI_BE16S(p)`; a signed byte masked with 0xff
  is never paired. Two unsigned bytes (`CRI_BE16`) give xor, mov high, mov low (measured on toys; 0x142750, 0x13F690,
  0x13F840, ADX_DecodeInfo).
- CRI 32-bit swaps (`*sfreq = RD32(p); *sfreq = SWAP32(*sfreq);`): an unsigned destination pairs the shifts and takes
  three registers; a signed one keeps the masks and reads bytes 2 and 3 from a stack image, two registers. A word
  "spilled" where ours keeps it is the signedness of an output. `shl copy; and word` is a dereference, `and copy; shl
  word` a local (0x143AC0, 0x13F6E0, 0x144210).
- CRI state bits, `xor ecx, ecx; mov cl, [esi + 1]; and ecx, 1; mov [esp + N], ecx; je`, are `mwRnaGetTransSw` or
  `mwRnaGetPlaySw` expanded: their NULL test returning -1 goes, and the two-source result keeps a stack home (0x13ECE0,
  0x13ED70, 0x13EE60, 0x13EF00). Setting a switch is `mwRnaSetPlaySw(rna, 1)` expanded.
- A locked region's one unlock at the end is copied into the arms. The ADX decoders' clamp `cmp x, hi; jg G; cmp x, lo;
  jge OK; mov x, lo; ...` is `if (x > 32767 || x < -32768) { if (x < -32768) x = -32768; else x = 32767; }` (0x144E00):
  the low side of `||` is threaded into a copy of the store, and the inner if/else gets no setcc since its low arm has
  two ways in.
- Two calls sharing their last arguments in the arms of a test push those ahead of the test, and one callee becomes one
  call with the first argument chosen by a branch, from the plain `if (a) f1(p, s, n); else if (c) f2(p + 1, s, n); else
  f2(p, s, n);`; a `?:` or a local for the first argument shares nothing (0x141A00).
- A static symbol in CRI's SDK library is static here ([CRI's own library](open.md#cris-own-library)); a static function's
  parameters live from entry.
- D3D: d3d8.h's inline `D3DDevice_SetRenderState`, one call a state; equal flags in a row become one `or` and the flags'
  load and store are shared (0x1564B0). DirectSound buffer calls through the XDK's inline methods and through the C
  functions lay out blocks differently (0x16F4B0, 0x16CFF0).
- Microsoft's C code (heap.c, the USB stack): macros as declared give slots a hand-made equivalent does not
  (`SET_FREELIST_BIT` with `ULONG _Index_, _Bit_`). A parameter kept in its home slot has a use the image does not show
  (RtlCreateHeap's merged arms). Code under `if (DBG_CHECK(TRUE))`, false in retail, still shapes the code (the dead
  `for (pRect = pRects, ...)` of D3DDevice_SetScissors gives `lea ebx, [ecx + edx - 4]`). An `__inline` function under
  `/Ob0` is emitted and called.
- The XDK 4361 debug libraries (`xapilibd.lib`, `d3d8d.lib`, `dsoundd.lib`, `xgraphicsd.lib`, `libcmtd.lib`) are the
  same code optimized, with CodeView: locals, slots, fields and functions retail only inlines (RtlAllocateHeap
  0x1497DC). The retail 4361 libraries keep their objects' emission order, the functions the linker discards and the
  data each object owns; 315 of 318 functions in both have the game's size.

## Reading the compiler

The rules read from the compiler come from running CL.Exe under the Windows debug API and reading `C2.Dll` (13.00.9254,
addresses at its preferred base) while it compiles two tiny files that differ in one behaviour, with the same
breakpoints on both. Functions are told apart by their locals' names; block lines are relative to the function's first
line.

- Method: dump the list at each pass entry and see between which two a block disappears; that names the routine. Change
  eip inside a predicate to see the code had it answered the other way, which tells whether source or layout is wrong
  before any source is written (0x6EA90). Where the allocator is the difference, change one block's count of competing
  webs by one (eax at 0x1072AAEC) and compare block by block: 0x13C070 closes with one more in any of the three blocks
  behind its clamps, 0x13E790's first two loops with one fewer in the entry block.
- Function record: 0x10894D14. `[[rec + 8]] + 0x1C` is the first instruction, `[[rec + 8] + 4] + 0x20` the last.
  0x10894D6C is 1 when optimizing for speed.
- Pass entries in order on a small function (each also below): 0x1073A28B, 0x1071C018, 0x107209F2, 0x10721415,
  0x107580AF, split 0x10756AD3, 0x1074BD9E, 0x107495E5 (twice; a mov of a constant becomes `or`/`xor`), cross-jump
  0x107483D6 and tail merge in turns, block move, 0x1074CD50, schedule 0x1074EEF2, fold 0x10753DE7, 0x1075511B.
- Between 0x1073A28B and 0x1071C018 the list is prepared for code generation: 0x1071B20B, register candidates
  0x1071B1B3, 0x1071B33B, the width pass 0x1071B2DD (per block 0x1071A490), 0x1071D6D4. Between 0x10721415 and
  0x107580AF the last block is copied into its predecessors (0x10721C9D) and registers are allocated; 0x10757916 then
  takes constants back out of callee-saved registers.
- Simplifier: `a - c` to `a + (-c)` at 0x1070E8DE; the walk back at 0x1070EB2F, asking 0x107110BC.
- Loops: loop pass 0x1077170F, per loop from 0x1076F306 inside the first optimizer pass; induction pairing 0x1076FD7E;
  strength reduction 0x10772D08; start-difference invariance 0x107924E2; the loser named between increments 0x10792980.
  A symbol's reference list is at +0x5C.
- Symbol: needed width at +0x35 (bits of a 32-bit register nobody reads), single definition at +0x14.
- Instruction: +0 next, +4 op, +8 kind, +9 flags, +0xA type (class in the high nibble: 1 signed, 2 unsigned, 4 float;
  size in bytes below), +0x10 previous, +0x28 sources, +0x2C destinations, +0x30 nonzero on a conditional jump.
- Kinds: 13 ordinary, 15 call, 16 ret, 18 jump, 21 return-value marker, 23 entry and exit markers (ops 0x2C5, 0x2C6), 26
  block marker, 27 label.
- Ops: 1 mov, 0xD push, 0xE call, 0xF jcc, 0x10 jmp, 0x12 address computation, 0x21 inc, 0x2F cmp, 0x30 or, 0x33 test,
  0x34 xor, 0x46 fmul, 0x60 fld, 0x63 fstp, 0xB9 and 0xBA restore and save of a callee-saved register, 0x267 float
  conversion (no bytes), 0x268 piece load, 0x269 piece store, 0x2AA unwind marker, 0x2C6 exit marker, 0x2CD deleted user
  label. Flag 0x04: a split instruction that may fold back.
- Register allocator: webs made at 0x107271D2 and 0x1072726E; block scoring 0x1072AAEC (eax the count of competing webs,
  multiplied by the block weight next; ebp weight; ebx and esi the two lists); per-reference cost 0x1072AECD; sort
  0x10731DFC; driver 0x10727C40 (the web in ebp at 0x10727CE3); register choice 0x1072D999 (order table 0x10851D4C);
  operands rewritten 0x107583FD.
- Web: +0x0C score, +0x10 register, +0x14 next, +0x18 cost in the block, +0x1C number, +0x20 free registers, +0x24
  references, +0x38 preferences, +0x40 sum of cost times weight.
- Register records: 0x60 bytes apiece from 0x1088E43C (eax) in encoding order; +0x38 the constant count, 0x1000000
  marking a register that holds a variable.
- The operand sorter ranks `[temp n + disp]` by `n & 3` of the address temporaries.

- Block order and layout: depth-first walk, jump edge first, and the reverse postorder list 0x1070BE21, 0x1073A970;
  if-conversion 0x1071DC55; final block copied into its predecessors 0x10721C9D; jump threading 0x107041FD, forward pass
  0x107061FD; reassociation of scaled array-element trees 0x107113A1 (under 0x107399E5); instruction equality for
  merging 0x10747514; tail merge 0x10747812, 0x10784778, its predicate 0x10784B60; cross-jump 0x107483D6, walk back
  0x107484EE; block move 0x107495E5, 0x1074DA86.
- Allocation: block scoring and preferences 0x1072A477; crowded-point walk 0x1072C483, compare against 7 at 0x1072C864
  (web `[esp+0x90]`, instruction `[esp+0x28]`, count ebx); 0x1072DD67 returns the neighbour left without a register,
  split and rescore follow; splitter 0x10730C50; split pass of memory operands 0x10756AD3, its choice 0x1075703E,
  0x107582CC; scratch registers of temporaries 0x10757EDC, choice 0x1075667D; constants taken back 0x10757916, threshold
  3 at 0x1076B733; return-value copies per edge (about 8) 0x10783FED.
- Scheduling and fold: scheduler 0x1074EEF2, region cut 0x1074E31E, limit byte (81) 0x1074E33B, first-region start
  0x1074E83B; priority 0x1074F1BE, 0x1074F646; issue and ties 0x1074F09C; fold of split loads 0x10753DE7, 0x10755BD9.
- Frame layout 0x1075A6D7; list order 0x107595C5; bins 0x1076B3BA; sort over 0x80 bytes 0x1079C366.
