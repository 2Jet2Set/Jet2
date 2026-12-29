// Force-included in every Linux unit (target_flags in build.py), SDL3's (tools/sdl3_linux.py) and the HLSL compiler's
// (tools/fetch.py). The sysroot's glibc 2.43 has new versions of these functions that older systems lack, so this names
// the old ones. Everything then runs on glibc 2.35 and up (Ubuntu 22.04, Debian 12, Fedora 36, SteamOS 3.5).
// tools/package.py refuses a release that needs more. The sysroot's libc++.a had its __isoc23_ names
// changed to the same old ones with llvm-objcopy --redefine-sym.
#pragma once
#if defined(__linux__) && defined(__x86_64__) && !defined(__ASSEMBLER__)
__asm__(".symver acosf,acosf@GLIBC_2.2.5");
__asm__(".symver asinf,asinf@GLIBC_2.2.5");
__asm__(".symver atan2f,atan2f@GLIBC_2.2.5");
__asm__(".symver log10f,log10f@GLIBC_2.2.5");
__asm__(".symver sinhf,sinhf@GLIBC_2.2.5");
__asm__(".symver coshf,coshf@GLIBC_2.2.5");
__asm__(".symver sqrtf,sqrtf@GLIBC_2.2.5");
__asm__(".symver fmod,fmod@GLIBC_2.2.5");
__asm__(".symver fmodf,fmodf@GLIBC_2.2.5");
// C23's, which also read binary numbers
__asm__(".symver __isoc23_strtol,strtol@GLIBC_2.2.5");
__asm__(".symver __isoc23_strtoll,strtoll@GLIBC_2.2.5");
__asm__(".symver __isoc23_strtoul,strtoul@GLIBC_2.2.5");
__asm__(".symver __isoc23_strtoull,strtoull@GLIBC_2.2.5");
__asm__(".symver __isoc23_strtoll_l,strtoll_l@GLIBC_2.3");
__asm__(".symver __isoc23_strtoull_l,strtoull_l@GLIBC_2.3");
__asm__(".symver __isoc23_wcstol,wcstol@GLIBC_2.2.5");
__asm__(".symver __isoc23_wcstoll,wcstoll@GLIBC_2.2.5");
__asm__(".symver __isoc23_wcstoul,wcstoul@GLIBC_2.2.5");
__asm__(".symver __isoc23_wcstoull,wcstoull@GLIBC_2.2.5");
__asm__(".symver __isoc23_sscanf,__isoc99_sscanf@GLIBC_2.7");
__asm__(".symver __isoc23_fscanf,__isoc99_fscanf@GLIBC_2.7");
__asm__(".symver __isoc23_vsscanf,__isoc99_vsscanf@GLIBC_2.7");
__asm__(".symver __isoc23_swscanf,__isoc99_swscanf@GLIBC_2.7");
#endif
