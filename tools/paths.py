#!/usr/bin/env python3
"""Shared project paths, valid from the primary checkout and from any git worktree.

ROOT is the checkout this file belongs to. LOCAL is the shared, gitignored data
folder: $JSRF_LOCAL, else the .local folder next to the git common directory
(the primary checkout's). Worktrees have no .local of their own.

Run directly to print every path as JSON.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
CONFIG = json.loads((ROOT / 'config/project.json').read_text(encoding='utf-8'))


def _git_common_dir():
    git = ROOT / '.git'
    if git.is_dir():
        return git
    if git.is_file():
        text = git.read_text().strip()
        if text.startswith('gitdir:'):
            gitdir = Path(text[len('gitdir:'):].strip())
            if not gitdir.is_absolute():
                gitdir = ROOT / gitdir
            commondir = gitdir / 'commondir'
            if commondir.is_file():
                return (gitdir / commondir.read_text().strip()).resolve()
            return gitdir.resolve()
    result = subprocess.run(['git', '-C', str(ROOT), 'rev-parse', '--path-format=absolute',
                             '--git-common-dir'], capture_output=True, text=True, check=True)
    return Path(result.stdout.strip())


PRIMARY = _git_common_dir().resolve().parent
LOCAL = Path(os.environ['JSRF_LOCAL']).resolve() if os.environ.get('JSRF_LOCAL') else PRIMARY / '.local'
IS_PRIMARY = ROOT == PRIMARY


def project_path(value):
    """Resolve a config/project.json path: '.local/...' maps into LOCAL, the rest into ROOT."""
    value = value.replace('\\', '/')
    if value == '.local' or value.startswith('.local/'):
        return LOCAL / value[len('.local/'):]
    return ROOT / value


# Original compiler: XDK 4361's vc7 (cl 13.00.9254.1).
VC7 = project_path(CONFIG['compiler']['dir'])
CL = VC7 / 'CL.Exe'
LINK = VC7 / 'Link.Exe'
LIB = VC7 / 'Lib.Exe'


def _find_ml():
    """MASM for .asm units: ml.exe beside the XDK compiler, else the one under tools/masm."""
    for candidate in (VC7 / 'ml.exe', XDK / 'bin' / 'ml.exe', LOCAL / 'tools/masm/ml.exe'):
        if candidate.is_file():
            return candidate
    return VC7 / 'ml.exe'


XDK = project_path(CONFIG['xdk']['staged'])
XDK_INCLUDE = XDK / 'include'
XDK_LIB = XDK / 'lib'
ML = _find_ml()
WINE = Path(os.environ['JSRF_WINE']) if os.environ.get('JSRF_WINE') else LOCAL / 'tools/wine-10.0-amd64-wow64/bin/wine'
WINEPREFIX = LOCAL / 'wineprefix'

XBE = project_path(CONFIG['xbox']['xbe'])
XBE_SHA256 = CONFIG['xbox']['xbe_sha256']

# A worktree builds, links and measures in a folder of its own, so checkouts can work side by side.
BUILD = LOCAL / 'build' if IS_PRIMARY else LOCAL / 'build' / f'wt-{ROOT.name}'
VERIFY = BUILD / 'verify'


def verify_dir():
    VERIFY.mkdir(parents=True, exist_ok=True)
    return VERIFY


def xbe_bytes():
    """Read the pinned original XBE and check its SHA-256."""
    data = XBE.read_bytes()
    if hashlib.sha256(data).hexdigest() != XBE_SHA256:
        raise ValueError(f'Wrong reference XBE SHA-256: {XBE}')
    return data


def as_dict():
    return {name: str(value) for name, value in globals().items()
            if name.isupper() and isinstance(value, (Path, bool, str)) and name != 'CONFIG'}


if __name__ == '__main__':
    print(json.dumps(as_dict(), indent=2))
