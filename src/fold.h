/* Stand-ins for unused functions of the original library objects (docs/layout.md, "The fold"). Nothing calls them, so
each is an empty function here. */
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
