"""Check the VR solid tree trunks (src/pc_tree3d.c_inc), without ROMs.

vr_tree3d.c builds trunk, stump, falling-piece and canopy lists in the game's
own command format, under its own tree table (vr_tree3d_kinds.c_inc), and
checks the VR lists. The converter parses 32-bit display-list words, so
the test is built for a 32-bit target: by default the host MinGW gcc; with
--device it is cross-built with the NDK for armeabi-v7a and run on the headset
over adb (in /data/local/tmp, removed afterwards; the app is not touched).
"""
import argparse
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
FLAGS = ['-std=gnu99', '-DTARGET_PC', '-D_LANGUAGE_C', '-DF3DEX_GBI_2', '-DPC_ENHANCEMENTS', '-DVERSION=0',
         '-Iinclude', '-Iinclude/PR', '-w']
SOURCES = ['pc/tests/vr_tree3d.c', 'pc/src/pc_gbi_runtime.c']


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--cc', default='C:/msys64/mingw32/bin/gcc.exe')
    parser.add_argument('--device', action='store_true', help='cross-build with the NDK and run over adb')
    parser.add_argument('--ndk-cc', default='C:/Quest/AnimalCrossing/toolchain/sdk/ndk/27.3.13750724/toolchains/'
                        'llvm/prebuilt/windows-x86_64/bin/armv7a-linux-androideabi29-clang.cmd')
    parser.add_argument('--adb', default='C:/Quest/AnimalCrossing/toolchain/sdk/platform-tools/adb.exe')
    parser.add_argument('--serial')
    args = parser.parse_args()

    out = ROOT / 'pc/build32/vr-tree3d'
    out.mkdir(parents=True, exist_ok=True)
    if args.device:
        exe = out / 'vr_tree3d'
        subprocess.run([args.ndk_cc, *FLAGS, '-o', str(exe), *SOURCES, '-lm'], cwd=ROOT, check=True)
        adb = [args.adb] + (['-s', args.serial] if args.serial else [])
        remote = '/data/local/tmp/vr_tree3d'
        subprocess.run(adb + ['push', str(exe), remote], check=True, stdout=subprocess.DEVNULL)
        result = subprocess.run(adb + ['shell', f'chmod 755 {remote} && {remote}; r=$?; rm -f {remote}; exit $r'])
        return result.returncode

    exe = out / 'vr_tree3d.exe'
    cc = Path(args.cc)
    env = dict(os.environ, PATH=str(cc.parent) + os.pathsep + os.environ['PATH'])
    subprocess.run([str(cc), '-m32', *FLAGS, '-o', str(exe), *SOURCES, '-lm'], cwd=ROOT, env=env, check=True)
    return subprocess.run([str(exe)], cwd=ROOT).returncode


if __name__ == '__main__':
    raise SystemExit(main())
