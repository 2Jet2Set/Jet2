"""Downloads the build's tools and libraries into .local, at fixed versions. Nothing is installed on the system.

  llvm()           .local/llvm          clang, lld and LLVM's tools
  cmake(), ninja() .local/cmake, ninja  for the libraries below and SDL3 (tools/sdl3.py)
  jdk()            .local/jdk           for the Android app (tools/android.py)
  mingw()          .local/mingw         mingw-w64's headers and libraries, libc++ and llvm-rc
  headers()        .local/headers       sse2neon and Vulkan
  spirv_cross()    .local/spirv-cross   static libraries for gpu_metal.mm
  dxc()            .local/dxc-src       libdxcompiler.dylib in build/lib, and the source for Android's
  libarchive()     .local/android/archive   unpacks .zip, .7z and .rar mods on Android

To update one, change its version and SHA-256 (or commit) here.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

PORT = Path(__file__).resolve().parent.parent
LOCAL = PORT / '.local'
WORK = PORT / 'build/fetch'
# Oldest supported macOS, the first with Metal 4. Everything in a release is built for it (checked by
# tools/package.py).
DEPLOYMENT = '26.0'

LLVM = '23.1.5'
LLVM_SHA256 = 'aba592b4a15e8f90c634c5367b51ec8418b8bcd2829865db331a17dc9418dcff'
MINGW = '20261104'   # llvm-mingw with the same LLVM version, for its sysroot and llvm-rc
MINGW_SHA256 = '66cbd5178c4a71b0d473e68ede172f8eb7d15d023e67f39201d0a69e21f6bf3c'
MINGW_WINDOWS_SHA256 = '552191b5754c49a5a20723276a6fc56541ea1922c4c50b7b669022333fc1b40f'   # the compiler itself on Windows
CMAKE = '4.5.2'
CMAKE_SHA256 = '55d0cc30ab949dfa074a84cce5b90b45554ed035e032cd6470bc8dae09e86778'
CMAKE_WINDOWS_SHA256 = '146cb18047db605762c0ac1297fc52236d6d03ac0b866a40bbd680534d96d01d'
NINJA = '1.13.2'
NINJA_SHA256 = 'c99048673aa765960a99cf10c6ddb9f1fad506099ff0a0e137ad8960a88f321b'
NINJA_WINDOWS_SHA256 = '07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65'
JDK = '25.0.5.1+2'
JDK_SHA256 = '248353ea41be39d5d2c1c67c7ce0ae4d1668966aacd0c5308464bc1be42f677b'
SSE2NEON = ('https://github.com/DLTcollab/sse2neon', '92f6de174717aef09033ad21568d5bb9e5470404')   # 1.9.1
VULKAN_HEADERS = ('https://github.com/KhronosGroup/Vulkan-Headers', '6802bb4733b63ed5efd3adb308a6c885ef180ea1')   # 1.4.363
SPIRV_CROSS = ('https://github.com/KhronosGroup/SPIRV-Cross', 'f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7')   # 1.4.363
DXC = ('https://github.com/microsoft/DirectXShaderCompiler', 'b106a961d09221b3c5bdb37be45b679257da08b8')
LIBARCHIVE = '3.8.11'
LIBARCHIVE_SHA256 = 'a3dc0872b1b39da34dc18ef1b944f0f11ffd37425d70ae04be679279f1cf43d2'
XZ = '5.8.5'
XZ_SHA256 = '753b33d20371fc0765e202763ef7771000b255fcb0b73951cf8c2baa86be47d2'
DXC_SOURCE = LOCAL / 'dxc-src'
HEADERS = LOCAL / 'headers/include'
EXE = '.exe' if os.name == 'nt' else ''


def programs(system):
    """Where a system's programs go: the repository root for this machine's, build/SYSTEM for others."""
    return PORT if system == ('macos' if sys.platform == 'darwin' else 'windows') else PORT / 'build' / system


# keep this machine's paths out of the binaries
RELATIVE = [f'-ffile-prefix-map={PORT}=.', f'-ffile-prefix-map={(LOCAL / "llvm").resolve()}=.local/llvm']


def run(*args):
    # minimal PATH, since cmake uses whatever it finds there
    env = {**os.environ, 'PATH': os.environ['SystemRoot'] + r'\System32' if EXE else '/usr/bin:/bin:/usr/sbin:/sbin'}
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True, errors='replace', env=env)
    if r.returncode:
        sys.exit(f'{" ".join(str(a) for a in args[:4])} failed:\n' + (r.stdout + r.stderr)[-4000:])
    return r.stdout


def archive(url, digest, folder=WORK):
    """Downloads a release file to build/fetch and checks its hash."""
    path = folder / url.rsplit('/', 1)[1]
    if not path.exists():
        folder.mkdir(parents=True, exist_ok=True)
        print('downloading', url, flush=True)
        partial = path.with_name(path.name + '.partial')
        urllib.request.urlretrieve(url, partial)
        partial.replace(path)
    sha = hashlib.sha256()
    with open(path, 'rb') as f:
        while block := f.read(1 << 22):
            sha.update(block)
    if sha.hexdigest() != digest:
        sys.exit(f'{path} is not the file it should be (its SHA-256 differs): delete it, and look at where its version is set')
    return path


def current(folder, version):
    """Whether the folder's "version" file matches."""
    stamp = folder / 'version'
    return stamp.exists() and stamp.read_text().strip() == version


def kept(folder, version, make):
    """Returns the folder, rebuilding it with make(folder) if the version differs."""
    if not current(folder, version):
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
        make(folder)
        (folder / 'version').write_text(version + '\n')
    return folder


def unpack(path, folder, *members, strip=1):
    run('tar', '-xf', path, '-C', folder, '--strip-components', strip, *members)


def checkout(source, folder):
    """Checks out a project at a commit, with submodules."""
    url, commit = source
    run('git', 'init', '-q', folder)
    run('git', '-C', folder, 'fetch', '-q', '--depth', '1', url, commit)
    run('git', '-C', folder, 'checkout', '-q', '--detach', commit)
    run('git', '-C', folder, 'submodule', 'update', '-q', '--init', '--recursive', '--depth', '1')


def mingw_archive():
    kind, digest = ('ucrt-x86_64.zip', MINGW_WINDOWS_SHA256) if EXE else ('ucrt-macos-universal.tar.xz', MINGW_SHA256)
    top = f'llvm-mingw-{MINGW}-{kind}'
    return archive(f'https://github.com/mstorsjo/llvm-mingw/releases/download/{MINGW}/{top}', digest), top.removesuffix('.zip').removesuffix('.tar.xz')


def llvm():
    def make(folder):
        if EXE:   # LLVM's own Windows release needs Visual C++, so use llvm-mingw's
            path, top = mingw_archive()
            unpack(path, folder, f'{top}/bin', f'{top}/lib/clang')
            return
        top = f'LLVM-{LLVM}-macOS-ARM64'
        # only what the build runs, out of 10 GB. Leave out its libc++ headers, the SDK's know which macOS has what.
        programs = ['clang', 'clang++', f'clang-{LLVM.split(".")[0]}', 'lld', 'ld64.lld', 'ld.lld', 'llvm-objcopy', 'llvm-nm', 'llvm-cxxfilt',
                    'llvm-undname', 'llvm-profdata', 'llvm-cov']
        path = archive(f'https://github.com/llvm/llvm-project/releases/download/llvmorg-{LLVM}/{top}.tar.xz', LLVM_SHA256)
        unpack(path, folder, *[f'{top}/bin/{p}' for p in programs], f'{top}/lib/clang')
        path.unlink()   # (1.5 GB)
    return kept(LOCAL / 'llvm', LLVM, make)


def mingw():
    """The Windows sysroot: include, lib, clang's runtime in clang/, and extra programs in bin."""
    def make(folder):
        path, top = mingw_archive()
        if EXE:
            unpack(path, folder, f'{top}/include')
        else:
            unpack(path, folder, f'{top}/generic-w64-mingw32/include', strip=2)
        unpack(path, folder, f'{top}/x86_64-w64-mingw32/lib', strip=2)
        unpack(path, folder, f'{top}/lib/clang/{LLVM.split(".")[0]}/lib/windows/libclang_rt.builtins-x86_64.a',
               f'{top}/lib/clang/{LLVM.split(".")[0]}/lib/windows/libclang_rt.profile-x86_64.a',
               f'{top}/lib/clang/{LLVM.split(".")[0]}/lib/windows/libclang_rt.ubsan_standalone-x86_64.a', strip=5)
        if not EXE:
            unpack(path, folder, f'{top}/bin/llvm-rc', f'{top}/bin/llvm-ar', f'{top}/lib/libLLVM.{LLVM.rsplit(".", 1)[0]}.dylib')
            (folder / 'bin/llvm-ranlib').symlink_to('llvm-ar')
        # a -resource-dir like .local/llvm's, with the Windows runtime
        (folder / 'clang/lib').mkdir(parents=True)
        shutil.copytree((llvm() / 'lib/clang' / LLVM.split('.')[0] / 'include').resolve(), folder / 'clang/include')
        (folder / 'windows').rename(folder / 'clang/lib/windows')
        path.unlink()
    return kept(LOCAL / 'mingw', f'{MINGW} {LLVM} rc', make)


def for_windows():
    """cmake flags for a Windows library."""
    root = mingw().as_posix()
    clang = (llvm() / 'bin/clang').as_posix()
    tools = (llvm() / 'bin').as_posix() if EXE else f'{root}/bin'
    flags = f'--sysroot={root} -resource-dir={root}/clang'
    link = '-fuse-ld=lld -rtlib=compiler-rt -unwindlib=libunwind -static'
    return ['-DCMAKE_SYSTEM_NAME=Windows', '-DCMAKE_SYSTEM_PROCESSOR=AMD64', f'-DCMAKE_C_COMPILER={clang}{EXE}', f'-DCMAKE_CXX_COMPILER={clang}++{EXE}',
            '-DCMAKE_C_COMPILER_TARGET=x86_64-w64-windows-gnu', '-DCMAKE_CXX_COMPILER_TARGET=x86_64-w64-windows-gnu',
            f'-DCMAKE_C_FLAGS={flags}', f'-DCMAKE_CXX_FLAGS={flags} -stdlib=libc++', f'-DCMAKE_SHARED_LINKER_FLAGS={link}', f'-DCMAKE_EXE_LINKER_FLAGS={link}',
            f'-DCMAKE_RC_COMPILER={tools}/llvm-rc{EXE}', f'-DCMAKE_RC_FLAGS=-I{root}/include', f'-DCMAKE_AR={tools}/llvm-ar{EXE}', f'-DCMAKE_RANLIB={tools}/llvm-ranlib{EXE}',
            f'-DCMAKE_FIND_ROOT_PATH={root}', '-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER', '-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY', '-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY']


def cmake():
    def make(folder):
        if EXE:
            unpack(archive(f'https://github.com/Kitware/CMake/releases/download/v{CMAKE}/cmake-{CMAKE}-windows-x86_64.zip', CMAKE_WINDOWS_SHA256), folder)
            return
        unpack(archive(f'https://github.com/Kitware/CMake/releases/download/v{CMAKE}/cmake-{CMAKE}-macos-universal.tar.gz', CMAKE_SHA256), folder)
    return kept(LOCAL / 'cmake', CMAKE, make) / ('bin/cmake.exe' if EXE else 'CMake.app/Contents/bin/cmake')


def ninja():
    def make(folder):
        with zipfile.ZipFile(archive(f'https://github.com/ninja-build/ninja/releases/download/v{NINJA}/ninja-{"win" if EXE else "mac"}.zip', NINJA_WINDOWS_SHA256 if EXE else NINJA_SHA256)) as z:
            z.extract('ninja' + EXE, folder)
        (folder / ('ninja' + EXE)).chmod(0o755)
    return kept(LOCAL / 'ninja', NINJA, make) / ('ninja' + EXE)


def jdk():
    """Returns JAVA_HOME."""
    def make(folder):
        name = f'OpenJDK{JDK.split(".")[0]}U-jdk_aarch64_mac_hotspot_{JDK.replace("+", "_")}.tar.gz'
        unpack(archive(f'https://github.com/adoptium/temurin{JDK.split(".")[0]}-binaries/releases/download/jdk-{JDK.replace("+", "%2B")}/{name}', JDK_SHA256), folder)
    return kept(LOCAL / 'jdk', JDK, make) / 'Contents/Home'


def build(source, folder, *options, targets=()):
    """Builds a cmake project in release mode."""
    run(cmake(), '-S', source, '-B', folder, '-G', 'Ninja', f'-DCMAKE_MAKE_PROGRAM={ninja()}', '-DCMAKE_BUILD_TYPE=Release', *options)
    run(ninja(), '-C', folder, *targets)


def for_mac():
    """cmake flags for a Mac library, ignoring package managers' folders."""
    return [f'-DCMAKE_OSX_DEPLOYMENT_TARGET={DEPLOYMENT}', '-DCMAKE_OSX_ARCHITECTURES=arm64', '-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local']


def headers():
    def make(folder):
        include = folder / 'include'   # "version" is also a C++ header name, so keep it out of the include path
        include.mkdir()
        work = WORK / 'headers'
        shutil.rmtree(work, ignore_errors=True)
        checkout(SSE2NEON, work / 'sse2neon')
        checkout(VULKAN_HEADERS, work / 'vulkan')
        shutil.copy2(work / 'sse2neon/sse2neon.h', include)
        for name in ('vulkan', 'vk_video'):
            shutil.copytree(work / 'vulkan/include' / name, include / name)
    return kept(LOCAL / 'headers', f'{SSE2NEON[1]} {VULKAN_HEADERS[1]}', make)


def spirv_cross():
    def make(folder):
        work = WORK / 'spirv-cross'
        shutil.rmtree(work, ignore_errors=True)
        checkout(SPIRV_CROSS, work)
        build(work, work / 'build', *for_mac(), f'-DCMAKE_INSTALL_PREFIX={folder}', '-DSPIRV_CROSS_CLI=OFF', '-DSPIRV_CROSS_ENABLE_TESTS=OFF',
              '-DSPIRV_CROSS_SHARED=OFF', targets=('install',))
    return kept(LOCAL / 'spirv-cross', f'{SPIRV_CROSS[1]} {DEPLOYMENT}', make)


def libarchive(cross):
    """Static libarchive, with liblzma for .7z."""
    def make(folder):
        work = WORK / 'libarchive'
        shutil.rmtree(work, ignore_errors=True)
        for name, url, digest in (('xz', f'https://github.com/tukaani-project/xz/releases/download/v{XZ}/xz-{XZ}.tar.xz', XZ_SHA256),
                                  ('libarchive', f'https://github.com/libarchive/libarchive/releases/download/v{LIBARCHIVE}/libarchive-{LIBARCHIVE}.tar.xz', LIBARCHIVE_SHA256)):
            (work / name).mkdir(parents=True)
            unpack(archive(url, digest), work / name)
        static = [*cross, '-DBUILD_SHARED_LIBS=OFF', f'-DCMAKE_INSTALL_PREFIX={folder}']
        build(work / 'xz', work / 'xz-build', *static, '-DBUILD_TESTING=OFF', '-DXZ_NLS=OFF', targets=('install',))
        off = ('TEST', 'TAR', 'CPIO', 'CAT', 'UNZIP', 'OPENSSL', 'MBEDTLS', 'NETTLE', 'LIBB2', 'LZ4', 'LZO', 'ZSTD', 'BZip2', 'LIBXML2', 'EXPAT',
               'PCREPOSIX', 'PCRE2POSIX', 'ICONV', 'ACL', 'XATTR', 'WERROR')
        build(work / 'libarchive', work / 'libarchive-build', *static, *[f'-DENABLE_{name}=OFF' for name in off],
              f'-DLIBLZMA_INCLUDE_DIR={folder / "include"}', f'-DLIBLZMA_LIBRARY={folder / "lib/liblzma.a"}', targets=('install',))
    return kept(LOCAL / 'android/archive', f'{LIBARCHIVE} {XZ}', make)


def dxc_source():
    if not (DXC_SOURCE / 'CMakeLists.txt').exists():
        print('fetching', DXC[0], flush=True)
        checkout(DXC, DXC_SOURCE)
    return DXC_SOURCE


# LLVM 3.7 specializes a trait newer libraries forbid, and asks for an ancient cmake
DXC_OPTIONS = ['-C', DXC_SOURCE / 'cmake/caches/PredefinedParams.cmake', '-DHLSL_INCLUDE_TESTS=OFF', '-DSPIRV_BUILD_TESTS=OFF',
               '-DLLVM_INCLUDE_TESTS=OFF', '-DCLANG_INCLUDE_TESTS=OFF', '-DLLVM_DEFAULT_TARGET_TRIPLE=dxil-ms-dx',
               '-DCMAKE_POLICY_VERSION_MINIMUM=3.5', f'-DCMAKE_C_FLAGS={" ".join(RELATIVE)}', f'-DCMAKE_CXX_FLAGS={" ".join(RELATIVE)} -Wno-invalid-specialization']


def dxc():
    """Builds Microsoft's HLSL compiler, which has no macOS release. Android's cross build uses the programs in
    build/bin.
    """
    def make(folder):
        print('building libdxcompiler.dylib', flush=True)
        build(DXC_SOURCE, folder, *DXC_OPTIONS, *for_mac(), targets=('dxcompiler', 'llvm-tblgen', 'clang-tblgen'))
    dxc_source()
    return kept(DXC_SOURCE / 'build', f'{DXC[1]} {DEPLOYMENT} relative', make) / 'lib/libdxcompiler.dylib'


def for_linux():
    """cmake flags for a Linux library that runs on old systems (host/posix/glibc_compat.h)."""
    root, clang = LOCAL / 'sysroot-linux-x64', llvm() / 'bin/clang'
    flags = f'--sysroot={root} -include {PORT / "host/posix/glibc_compat.h"}'
    tools = mingw() / 'bin'
    return ['-DCMAKE_SYSTEM_NAME=Linux', '-DCMAKE_SYSTEM_PROCESSOR=x86_64', f'-DCMAKE_C_COMPILER={clang}', f'-DCMAKE_CXX_COMPILER={clang}++',
            '-DCMAKE_C_COMPILER_TARGET=x86_64-linux-gnu', '-DCMAKE_CXX_COMPILER_TARGET=x86_64-linux-gnu',
            f'-DCMAKE_C_FLAGS={flags} {" ".join(RELATIVE)}', f'-DCMAKE_CXX_FLAGS={flags} {" ".join(RELATIVE)} -Wno-invalid-specialization -stdlib=libc++',
            '-DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld -static-libstdc++ -static-libgcc -Wl,-s', '-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld',
            f'-DCMAKE_AR={tools / "llvm-ar"}', f'-DCMAKE_RANLIB={tools / "llvm-ranlib"}',
            f'-DCMAKE_FIND_ROOT_PATH={root}', '-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER', '-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY', '-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY']


def dxc_linux():
    """Microsoft's own Linux release needs glibc 2.38."""
    def make(folder):
        print('building libdxcompiler.so', flush=True)
        tools = dxc().parents[1] / 'bin'
        build(DXC_SOURCE, folder / 'build', *DXC_OPTIONS, *for_linux(), f'-DLLVM_TABLEGEN={tools / "llvm-tblgen"}', f'-DCLANG_TABLEGEN={tools / "clang-tblgen"}',
              '-DLLVM_HOST_TRIPLE=x86_64-linux-gnu', '-DHAVE_DECL_ARC4RANDOM=0', targets=('dxcompiler',))
        shutil.copy2((folder / 'build/lib/libdxcompiler.so').resolve(), folder)
        shutil.rmtree(folder / 'build')
    return kept(LOCAL / 'dxc-linux-2.35', DXC[1], make) / 'libdxcompiler.so'
