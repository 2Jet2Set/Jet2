/* The port's fold.h, for x64: Jet2's stand-ins for the unused functions of the original objects (docs/layout.md,
   "The fold") are sized naked functions in x86 inline assembly, which only matter to the matching build's linker.
   Nothing calls them, and the x64 compiler has no inline assembly, so here each is an empty function. */
#ifdef __cplusplus
#define FOLD_C extern "C"
#else
#define FOLD_C
#endif
#define UNUSED(n) FOLD_C void fold_##n(void) {
#define REL(n)
#define NOP1
#define NOP2
#define NOP4
#define NOP8
#define NOP16
#define NOP32
#define NOP64
#define NOP128
#define NOP256
#define NOP512
#define END }
#define STOP }
#define RAW(n) FOLD_C void fold_##n(void) {
#define BYTE(b)
