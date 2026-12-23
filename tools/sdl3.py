"""Downloads and builds SDL3, the same version for every system: Windows (.local/sdl3-windows) and macOS
(.local/sdl3-macos) here, Android in tools/android.py, Linux in tools/sdl3_linux.py.

To update, change VERSION and the SHA-256 from GitHub's release page.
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
    """Downloads a release file to build/sdl3 and checks its hash."""
    return fetch.archive(f'https://github.com/libsdl-org/SDL/releases/download/release-{VERSION}/{name}', digest, PORT / 'build/sdl3')


def source(folder):
    """Unpacks SDL's source and returns its folder."""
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
    """Returns the folder with include, SDL3.dll and libSDL3.dll.a."""
    def make(folder):
        work = PORT / 'build/sdl3'
        tree, build = source(work), work / f'windows-{VERSION}'
        fetch.build(tree, build, *fetch.for_windows(), *OPTIONS)
        shutil.copytree(tree / 'include', folder / 'include')
        for name in ('SDL3.dll', 'libSDL3.dll.a'):
            shutil.copy2(build / name, folder)
    return fetch.kept(WINDOWS, f'{VERSION} clang', make)


def macos():
    """Builds include and libSDL3.0.dylib from source."""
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
