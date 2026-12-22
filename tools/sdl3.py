"""SDL3, the one version of it every system's Jet2 has, fetched from SDL's own release the first time a build wants it.

It is built from the one source for each: Windows' (.local/sdl3-windows) and macOS's (.local/sdl3-macos) here, Android's
by tools/android.py, and Linux's by tools/sdl3_linux.py on Linux. A release has it beside the programs.
To move to another version: VERSION and the source's SHA-256, which GitHub's page of the release says.
"""
import shutil
import subprocess
from pathlib import Path

import fetch

PORT = Path(__file__).resolve().parent.parent
VERSION = '3.4.22'
SOURCE_SHA256 = '60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427'
WINDOWS = PORT / '.local/sdl3-windows'
MACOS = PORT / '.local/sdl3-macos'


def archive(name, digest):
    """One of the release's files, in build/sdl3, checked."""
    return fetch.archive(f'https://github.com/libsdl-org/SDL/releases/download/release-{VERSION}/{name}', digest, PORT / 'build/sdl3')


def source(folder):
    """SDL's source, unpacked in a folder: the folder it is then in."""
    to = folder / f'SDL3-{VERSION}'
    if not to.exists():
        folder.mkdir(parents=True, exist_ok=True)
        fetch.unpack(archive(f'SDL3-{VERSION}.tar.gz', SOURCE_SHA256), folder, strip=0)
    return to


def current(folder):
    return fetch.current(folder, VERSION)


def done(folder):
    (folder / 'version').write_text(VERSION + '\n')


OPTIONS = ['-DSDL_SHARED=ON', '-DSDL_STATIC=OFF', '-DSDL_TESTS=OFF', '-DSDL_TEST_LIBRARY=OFF', '-DSDL_EXAMPLES=OFF', '-DSDL_INSTALL=OFF']


def windows():
    """include, SDL3.dll and libSDL3.dll.a, which programs are linked with."""
    def make(folder):
        work = PORT / 'build/sdl3'
        tree, build = source(work), work / f'windows-{VERSION}'
        fetch.build(tree, build, *fetch.for_windows(), *OPTIONS)
        shutil.copytree(tree / 'include', folder / 'include')
        for name in ('SDL3.dll', 'libSDL3.dll.a'):
            shutil.copy2(build / name, folder)
    return fetch.kept(WINDOWS, f'{VERSION} clang', make)


def macos():
    """Made here from SDL's source: include and libSDL3.0.dylib, which is named by where it is until a release has it."""
    def make(folder):
        work = PORT / 'build/sdl3'
        tree, build = source(work), work / f'macos-{VERSION}'
        fetch.build(tree, build, *fetch.for_mac(), *OPTIONS)
        shutil.copytree(tree / 'include', folder / 'include')
        library = folder / 'libSDL3.0.dylib'
        shutil.copy2((build / 'libSDL3.0.dylib').resolve(), library)
        (folder / 'libSDL3.dylib').symlink_to(library.name)
        subprocess.run(['install_name_tool', '-id', str(library), str(library)], check=True, capture_output=True)
        subprocess.run(['codesign', '--force', '--sign', '-', str(library)], check=True, capture_output=True)
    return fetch.kept(MACOS, f'{VERSION} {fetch.DEPLOYMENT}', make)
