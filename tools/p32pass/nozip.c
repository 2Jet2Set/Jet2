/* LLVM's support library names zlib and zstd, for compressed sections and profiles, which its Windows package does
   not come with. p32pass reads and writes plain LLVM assembly and never calls them: these stand in at the link. */
#include <stddef.h>

int compress2(unsigned char * to, unsigned long * toBytes, const unsigned char * from, unsigned long bytes, int level) { return -1; }
unsigned long compressBound(unsigned long bytes) { return 0; }
unsigned long crc32(unsigned long crc, const unsigned char * data, unsigned bytes) { return 0; }
int uncompress(unsigned char * to, unsigned long * toBytes, const unsigned char * from, unsigned long bytes) { return -1; }
size_t ZSTD_CCtx_setParameter(void * context, int parameter, int value) { return (size_t)-1; }
size_t ZSTD_compress2(void * context, void * to, size_t toBytes, const void * from, size_t bytes) { return (size_t)-1; }
size_t ZSTD_compressBound(size_t bytes) { return 0; }
void * ZSTD_createCCtx(void) { return 0; }
size_t ZSTD_decompress(void * to, size_t toBytes, const void * from, size_t bytes) { return (size_t)-1; }
size_t ZSTD_freeCCtx(void * context) { return 0; }
const char * ZSTD_getErrorName(size_t code) { return "zstd is not linked"; }
unsigned ZSTD_isError(size_t code) { return 1; }
