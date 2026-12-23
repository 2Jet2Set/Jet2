"""Builds the Android app: game and launcher in one APK (arm64, Android 13+, Vulkan 1.1). Runs on a Mac.

  python3 tools/android.py                 dist/Jet2-vV-android.apk
  python3 tools/android.py --install       and install it with adb

Also leaves android.apk in the repository root. Desktop releases include it for the launcher's Make Android App
(launch/apk.h).

Needs Google's SDK in ~/Library/Android/sdk or ANDROID_HOME, with sdkmanager's
  "ndk;29.0.14206865" "platforms;android-36" "build-tools;36.0.0"
Everything else comes from tools/fetch.py. The first run builds SDL3, DirectXShaderCompiler and libarchive in
.local/android.

The app is signed with .local/android/jet2.keystore, made on the first run. Keep it: Android only installs updates
signed with the same key.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

PORT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(PORT))
from build import ANDROID, ANDROID_SDK, ANDROID_WORK, NDK, OUT   # noqa: E402
import fetch   # noqa: E402  (tools/, which build.py puts in reach)
import sdl3   # noqa: E402


def run(*args, **kw):
    r = subprocess.run([str(a) for a in args], text=True, **kw)
    if r.returncode:
        sys.exit(f'{Path(str(args[0])).name} failed' + (':\n' + (r.stdout or '')[-4000:] + (r.stderr or '')[-4000:] if kw.get('capture_output') else ''))
    return r.stdout


def newest(folder):
    found = [p for p in folder.glob('*') if re.search(r'\d', p.name) and 'rc' not in p.name and 'beta' not in p.name]
    if not found:
        sys.exit(f'{folder} is empty: install it with sdkmanager (see tools/android.py)')
    return max(found, key=lambda p: [int(n) for n in re.findall(r'\d+', p.name)])


def libraries():
    """Builds SDL3, the HLSL compiler and libarchive."""
    sdl = ANDROID_WORK / 'sdl'
    if not sdl3.current(sdl):
        shutil.rmtree(sdl, ignore_errors=True)
        shutil.rmtree(ANDROID_WORK / 'sdl-build', ignore_errors=True)
        sdl3.source(ANDROID_WORK).rename(sdl)
        sdl3.done(sdl)
    cross = [f'-DCMAKE_TOOLCHAIN_FILE={NDK.parents[3] / "build/cmake/android.toolchain.cmake"}', '-DANDROID_ABI=arm64-v8a',
             '-DANDROID_PLATFORM=android-33']
    fetch.libarchive(cross)
    if not (ANDROID_WORK / 'sdl-build/libSDL3.so').exists():
        fetch.build(sdl, ANDROID_WORK / 'sdl-build', *cross, '-DSDL_SHARED=ON', '-DSDL_STATIC=OFF', '-DSDL_TESTS=OFF', '-DSDL_EXAMPLES=OFF')
    if not (ANDROID_WORK / 'dxc-build/lib/libdxcompiler.so').exists():
        tools = fetch.dxc().parents[1] / 'bin'
        fetch.build(fetch.DXC_SOURCE, ANDROID_WORK / 'dxc-build', *fetch.DXC_OPTIONS, *cross, '-DANDROID_STL=c++_static',
                    f'-DLLVM_TABLEGEN={tools / "llvm-tblgen"}', f'-DCLANG_TABLEGEN={tools / "clang-tblgen"}',
                    '-DLLVM_HOST_TRIPLE=aarch64-linux-android33', targets=('dxcompiler',))


def classes(work, tools, platform):
    """Compiles SDL's and our Java code to classes.dex."""
    java = work / 'java'
    shutil.rmtree(java, ignore_errors=True)
    shutil.copytree(ANDROID_WORK / 'sdl/android-project/app/src/main/java', java)
    shutil.copytree(PORT / 'android/java', java, dirs_exist_ok=True)
    # give SDL's thread, which runs the game, a main-thread-sized stack
    activity = java / 'org/libsdl/app/SDLActivity.java'
    text = activity.read_text()
    old = 'new Thread(new SDLMain(), "SDLThread")'
    if text.count(old) != 1:
        sys.exit('SDLActivity.java does not start its thread as it did')
    activity.write_text(text.replace(old, 'new Thread(null, new SDLMain(), "SDLThread", 16 << 20)'))
    out = work / 'classes'
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir()
    run('javac', '-nowarn', '--release', '17', '-cp', platform / 'android.jar', '-d', out, *java.rglob('*.java'), capture_output=True)
    run(tools / 'd8', '--release', '--min-api', '33', '--lib', platform / 'android.jar', '--output', work, *out.rglob('*.class'), capture_output=True)
    return work / 'classes.dex'


def pack(hd):
    tools, platform = newest(ANDROID_SDK / 'build-tools'), newest(ANDROID_SDK / 'platforms')
    version = (PORT / 'VERSION').read_text().strip()
    numbers = ([int(n) for n in re.findall(r'\d+', version)] + [0, 0, 0])[:3]
    work = OUT / 'apk'
    work.mkdir(parents=True, exist_ok=True)
    run(tools / 'aapt2', 'compile', '--dir', PORT / 'android/res', '-o', work / 'res.zip')
    base = work / 'base.apk'
    run(tools / 'aapt2', 'link', '-o', base, '-I', platform / 'android.jar', '--manifest', PORT / 'android/AndroidManifest.xml',
        '--version-code', numbers[0] * 10000 + numbers[1] * 100 + numbers[2], '--version-name', version, work / 'res.zip')
    dex = classes(work, tools, platform)
    built = OUT / f'host-{ANDROID}'
    with zipfile.ZipFile(base, 'a', zipfile.ZIP_DEFLATED) as apk:
        apk.write(dex, 'classes.dex')
        for path in sorted(hd.glob('*.png')):
            apk.write(path, f'assets/hd/{path.name}', zipfile.ZIP_STORED)
        for lib in (built / 'libJet2.so', built / 'liblauncher.so', ANDROID_WORK / 'sdl-build/libSDL3.so', ANDROID_WORK / 'dxc-build/lib/libdxcompiler.so'):
            stripped = work / lib.name
            run(NDK / 'bin/llvm-strip', '--strip-unneeded', '-o', stripped, lib)
            apk.write(stripped, f'lib/arm64-v8a/{lib.name}', zipfile.ZIP_STORED)   # page-aligned (-P 16) and mapped
																				   # straight from the APK
    key = ANDROID_WORK / 'jet2.keystore'
    if not key.exists():
        run('keytool', '-genkeypair', '-keystore', key, '-storepass', 'jet2jet2', '-alias', 'jet2', '-keyalg', 'RSA', '-keysize', '3072',
            '-validity', '20000', '-dname', 'CN=Jet2', capture_output=True)
    dist = PORT / 'dist'
    dist.mkdir(exist_ok=True)
    apk = dist / f'Jet2-v{version}-android.apk'
    run(tools / 'zipalign', '-f', '-P', '16', '4', base, apk)
    run(tools / 'apksigner', 'sign', '--ks', key, '--ks-pass', 'pass:jet2jet2', apk)
    (dist / (apk.name + '.idsig')).unlink(missing_ok=True)
    shutil.copy2(apk, PORT / 'android.apk')
    print(f'{apk} ({apk.stat().st_size / 1e6:.1f} MB)')
    return apk


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--hd', type=Path, default=PORT / 'hd', help='the hd folder of redrawn pictures')
    parser.add_argument('--install', action='store_true', help='install it on the device adb has')
    args = parser.parse_args()
    if not NDK:
        sys.exit('There is no NDK in the Android SDK (see tools/android.py)')
    if not (args.hd / '6fd1bba934f5c9ee_font0.png').exists():
        sys.exit(f'{args.hd} has no font pages: it is not the hd folder')
    os.environ['JAVA_HOME'] = str(fetch.jdk())
    os.environ['PATH'] = f'{fetch.jdk() / "bin"}:{os.environ["PATH"]}'
    libraries()
    run(sys.executable, PORT / 'build.py', '--target', ANDROID)
    apk = pack(args.hd)
    if args.install:
        adb = ANDROID_SDK / 'platform-tools/adb'
        run(adb, 'install', '-r', apk)


if __name__ == '__main__':
    main()
