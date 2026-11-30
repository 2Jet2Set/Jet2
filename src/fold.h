/* Stand-ins for the unused functions of the original objects (docs/layout.md, "The fold"). /OPT:REF drops them from
   the image, but the linker's sort of identical functions counts them by their relocations and size, so each is a
   naked function of exactly that size: a mov that makes its bytes unique, one mov of its own address per relocation,
   nops, ret. Nothing runs them, so the smallest end without the ret (STOP), and one of fewer than five bytes is its
   bytes alone (RAW). */
#define UNUSED(n) extern "C" __declspec(naked) void fold_##n(void) { __asm mov ecx, 0x7C000000 + n
#define REL(n) __asm mov eax, OFFSET fold_##n
#define NOP1 __asm _emit 0x90
#define NOP2 NOP1 NOP1
#define NOP4 NOP2 NOP2
#define NOP8 NOP4 NOP4
#define NOP16 NOP8 NOP8
#define NOP32 NOP16 NOP16
#define NOP64 NOP32 NOP32
#define NOP128 NOP64 NOP64
#define NOP256 NOP128 NOP128
#define NOP512 NOP256 NOP256
#define END __asm _emit 0xC3 }
#define STOP }
#define RAW(n) extern "C" __declspec(naked) void fold_##n(void) {
#define BYTE(b) __asm _emit b
