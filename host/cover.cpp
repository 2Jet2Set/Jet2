// Line coverage of the game's own source, for tests: a build of its own (build.py --cover, clang's
// -fprofile-instr-generate). Its counters go to LLVM_PROFILE_FILE, which a test names in continuous mode (%c), so a run
// that crashes keeps them too; otherwise they are written as the game ends.
#include <stdlib.h>
#include <string.h>
#ifdef JET2_COVER
extern "C" int __llvm_profile_write_file(void);
void HostCoverWrite() {
	const char * file = getenv("LLVM_PROFILE_FILE");
	if (!(file && strstr(file, "%c"))) __llvm_profile_write_file();
}
#else
void HostCoverWrite() {}
#endif
