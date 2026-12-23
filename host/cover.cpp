// Line coverage for tests (build.py --cover). Counters go to LLVM_PROFILE_FILE, and survive a crash if it has %c.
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
