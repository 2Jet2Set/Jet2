// What test scripts see of the screens and the buttons they hold. Empty in a normal build.
#ifdef JET2_TESTS
#include "script.inc"
#else
extern "C" void HostScreen(const char *, ...) {}
const char * HostScriptButton() { return nullptr; }
void HostScriptTick() {}
#endif
