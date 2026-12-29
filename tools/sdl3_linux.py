"""Builds .local/sdl3-linux/libSDL3.so.0 for the Linux release. Runs on Linux.

  python3 tools/sdl3_linux.py

SDL loads X11, Wayland, PulseAudio, PipeWire, ALSA etc. at run time, so the library only links the C library and works
on any desktop and SteamOS. Uses host/posix/glibc_compat.h to run on glibc 2.35. Needs the headers of each part. On
Ubuntu or Debian:

  sudo apt install build-essential cmake ninja-build libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev \
    libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev \
    libpulse-dev libasound2-dev libpipewire-0.3-dev libdrm-dev libgbm-dev libegl-dev libudev-dev libdbus-1-dev
"""
import shutil
import subprocess
import sys
from pathlib import Path

PORT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(PORT / 'tools'))
import sdl3   # noqa: E402
WORK = PORT / 'build/sdl3-linux'
OUT = PORT / '.local/sdl3-linux'
# Parts SDL must have found. cmake silently skips a part when its headers are missing.
WANTED = ['SDL_VIDEO_DRIVER_X11', 'SDL_VIDEO_DRIVER_X11_DYNAMIC', 'SDL_VIDEO_DRIVER_WAYLAND',
          'SDL_VIDEO_DRIVER_WAYLAND_DYNAMIC', 'SDL_VIDEO_DRIVER_KMSDRM', 'SDL_VIDEO_VULKAN',
          'SDL_AUDIO_DRIVER_PIPEWIRE', 'SDL_AUDIO_DRIVER_PULSEAUDIO', 'SDL_AUDIO_DRIVER_ALSA', 'SDL_JOYSTICK_HIDAPI']


def run(*args, **kw):
    print('+', ' '.join(map(str, args)))
    subprocess.run(args, check=True, **kw)


def main():
    if not sys.platform.startswith('linux'):
        sys.exit('this builds the Linux SDL3: run it on Linux')
    for tool in ('cmake', 'ninja', 'cc'):
        if not shutil.which(tool):
            sys.exit(f'no {tool}: see this file\'s first lines for what to install')
    WORK.mkdir(parents=True, exist_ok=True)
    source = sdl3.source(WORK)
    build = WORK / 'build'
    shutil.rmtree(build, ignore_errors=True)
    compat = PORT / 'host/posix/glibc_compat.h'
    run('cmake', '-S', source, '-B', build, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
        '-DSDL_SHARED=ON', '-DSDL_STATIC=OFF', '-DSDL_TESTS=OFF', '-DSDL_TEST_LIBRARY=OFF', '-DSDL_EXAMPLES=OFF',
        '-DSDL_INSTALL=OFF', '-DSDL_DEPS_SHARED=ON', f'-DCMAKE_C_FLAGS=-include {compat}',
        *[f'-DLIBC_HAS_{name}=0' for name in ('STRLCPY', 'STRLCAT', 'WCSLCPY', 'WCSLCAT')],   # glibc 2.38's
        '-DCMAKE_SHARED_LINKER_FLAGS=-Wl,--as-needed')
    config = '\n'.join(f.read_text() for f in build.rglob('SDL_build_config.h'))
    missing = [w for w in WANTED if f'#define {w} ' not in config]
    if missing:
        sys.exit(f'SDL left out {", ".join(missing)}: their headers are missing (see this file\'s first lines)')
    run('cmake', '--build', build)
    library = build / 'libSDL3.so.0'
    OUT.mkdir(parents=True, exist_ok=True)
    shutil.copy2(library.resolve(), OUT / 'libSDL3.so.0')
    sdl3.done(OUT)
    from package import elf_needs, SYSTEM_LIBRARIES, GLIBC_FLOOR
    needed, newest = elf_needs(OUT / 'libSDL3.so.0')
    extra = [n for n in needed if n not in SYSTEM_LIBRARIES]
    print(f'{OUT / "libSDL3.so.0"}: links {", ".join(needed)}; glibc {newest[0]}.{newest[1]}')
    if extra or newest > GLIBC_FLOOR:
        sys.exit(f'not portable: links {extra}, glibc {newest}')


if __name__ == '__main__':
    main()
