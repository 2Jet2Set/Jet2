#!/usr/bin/env python3
"""tools/xbewrite.py: the XBE rebuilt from its own sections is byte-identical; changed input is not."""
import hashlib
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import paths  # noqa: E402
import xbewrite  # noqa: E402


def main():
    xbe = paths.xbe_bytes()
    cfg = json.loads(xbewrite.CONFIG.read_text(encoding='utf-8'))
    # nothing only the user's XBE has may be in the repository
    text = xbewrite.CONFIG.read_text(encoding='utf-8')
    inputs = xbewrite.build_inputs(xbe)
    for secret in (inputs['signature'], inputs['certificate_keys'], inputs['logo']):
        assert secret.hex() not in text
    assert 'signature' not in cfg and 'logo' not in cfg
    contents = xbewrite.own_sections(xbe, cfg)
    built = xbewrite.write(cfg, inputs, contents)
    assert hashlib.sha256(built).digest() == hashlib.sha256(xbe).digest(), 'not byte-identical'
    # a changed byte changes the section digest as well as the byte
    changed = dict(contents)
    text_section = bytearray(changed['.text'])
    text_section[0x100] ^= 1
    changed['.text'] = bytes(text_section)
    other = xbewrite.write(cfg, inputs, changed)
    assert other != xbe and other[0x348 + 36:0x348 + 56] != xbe[0x348 + 36:0x348 + 56]
    print('test_xbewrite: ok (byte-identical from its own sections; a changed byte changes the digest)')


if __name__ == '__main__':
    main()
