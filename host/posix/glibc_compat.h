// Force-included in every Linux unit (target_flags in build.py), and in SDL3's (tools/sdl3_linux.py). The sysroot's
// glibc 2.43 has new versions of these libm functions that older systems lack, so this names the old ones (2.2.5),
// which compute the same. The game then runs on glibc 2.38 and up (Ubuntu 24.04, Debian 13, Fedora 39, SteamOS 3.5).
// tools/package.py refuses a release that needs more.
#pragma once
#if defined(__linux__) && defined(__x86_64__) && !defined(__ASSEMBLER__)
__asm__(".symver acosf,acosf@GLIBC_2.2.5");
__asm__(".symver asinf,asinf@GLIBC_2.2.5");
__asm__(".symver atan2f,atan2f@GLIBC_2.2.5");
__asm__(".symver log10f,log10f@GLIBC_2.2.5");
__asm__(".symver sqrtf,sqrtf@GLIBC_2.2.5");
#endif
