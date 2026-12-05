#!/usr/bin/env python3
"""tools/match.py must accept the good fixture and reject the bad one, name overloads and
functions the linker keeps in one copy from the link map, compare a try/catch unit, and
print a deterministic unit table.

good/JSRF/Jet2.cpp is the accepted main() (one claim, must match, composed image equal);
bad/JSRF/Jet2.cpp changes one constant and must be reported as nonmatch. probe/ holds a
nonmatching claim that differs (Differs.cpp) and one that now matches (Same.cpp).
switch/ holds 0x707C0 with its case blocks in the right order (good) and reordered (bad).
reloc/ holds a vtable store written through a symbol (good) and as a hard-coded address (bad).
Each tree brings the lines of a link map its claims need (link.map in the tree or beside it).
overload/, fold/ and eh/ sit outside the XBE, so they test resolution and report shape, not
byte identity."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import paths  # noqa: E402
import match  # noqa: E402

TESTS = ROOT / 'tests/match'


def tree_map(src):
    return next(p for p in (src / 'link.map', src.parent / 'link.map') if p.exists())


def run(src, extra=(), out=None):
    out = out or paths.verify_dir() / ('test-' + src.name)
    cmd = [sys.executable, str(ROOT / 'tools/match.py'), '--src', str(src), '--out', str(out),
           '--map', str(tree_map(src)), *extra]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    report = json.loads((out / 'report.json').read_text(encoding='utf-8'))
    return proc.returncode, report, proc.stdout + proc.stderr


def fixture(name):
    return ['--all-claims']


def check_good_and_bad():
    code, report, text = run(TESTS / 'good', ['--compose', str(paths.verify_dir() / 'test-good.xbe')])
    assert code == 0, f'good fixture failed:\n{text}'
    assert report['counts']['match'] == 1 and report['counts']['nonmatch'] == 0, report['counts']
    assert report.get('compose_equal') is True, 'composed image must equal the original'
    code, report, text = run(TESTS / 'bad')
    assert code != 0 and report['counts']['nonmatch'] == 1, f'bad fixture must be rejected:\n{text}'
    assert '+0x' in report['functions'][0]['detail'], report['functions'][0]


def check_overloads():
    code, report, text = run(TESTS / 'overload', fixture('overload'))
    rows = report['functions']
    assert report['counts']['error'] == 0, f'overloads must resolve without a pin:\n{text}'
    assert [r['symbol'] for r in rows] == ['?Set@COv@@QAEXH@Z', '?Set@COv@@QAEXM@Z'], rows
    assert all(r['lookup'] == 'map' for r in rows), rows
    assert all(r['status'] == 'nonmatch' for r in rows), rows


def check_folded_body():
    code, report, text = run(TESTS / 'fold', fixture('fold'))
    by_line = {r['line']: r for r in report['functions']}
    named = by_line[12]
    assert named['symbol'] == '?Exec0Default@CFold@@QAEXXZ' and named['lookup'] == 'map', named
    pinned = by_line[15]
    assert pinned['symbol'] == '?Exec0Other@CFold@@QAEXXZ' and pinned['lookup'] == 'pin', pinned
    assert pinned['pin_redundant'] is True, 'the definition names it: the pin is redundant'
    bare = by_line[19]
    assert bare['status'] == 'error' and 'pin' in bare['detail'] and bare['symbol'] is None, bare
    plain = by_line[23]
    assert plain['symbol'] == '?Other@CFold@@QAEXXZ' and plain['lookup'] == 'map', plain


def check_eh_unit():
    code, report, text = run(TESTS / 'eh', fixture('eh'))
    row = report['functions'][0]
    assert row['status'] == 'nonmatch' and 'did not compile' not in row['detail'], f'EH unit:\n{text}'


def check_ordering_and_table():
    first = (TESTS / 'overload', fixture('overload'))
    run(*first)
    text_a = (paths.verify_dir() / 'test-overload' / 'report.json').read_text(encoding='utf-8')
    run(*first)
    text_b = (paths.verify_dir() / 'test-overload' / 'report.json').read_text(encoding='utf-8')
    assert text_a == text_b, 'report.json must be byte-identical across runs'
    rows = json.loads(text_a)['functions']
    keys = [(int(r['address'], 16), r['name'], r['unit'], r['line']) for r in rows]
    assert keys == sorted(keys), 'report rows must be sorted by address, then name'
    proc = subprocess.run([sys.executable, str(ROOT / 'tools/match.py'), '--unit-report', 'Overload.cpp',
                           '--src', str(TESTS / 'overload'), '--out', str(paths.verify_dir() / 'test-table'),
                           '--map', str(tree_map(TESTS / 'overload')), *fixture('overload')], capture_output=True, text=True)
    lines = proc.stdout.splitlines()
    assert lines[1].startswith('ADDRESS') and lines[4] == 'JSRF/Overload.cpp: compiled ok', proc.stdout
    assert lines[2].startswith('0x00900000') and ' map ' in lines[2] and 'COv::Set' in lines[2], lines[2]


def check_nonmatch_probe():
    # probe/ holds two nonmatching claims at the XBE's main: Differs.cpp changes a constant,
    # Same.cpp keeps the original code. Both stay skipped (gate unchanged); the probe
    # reports the first difference or that the claim now matches.
    code, report, text = run(TESTS / 'probe', ['--diff'])
    rows = {r['unit']: r for r in report['functions']}
    differs, same = rows['JSRF/Differs.cpp'], rows['JSRF/Same.cpp']
    assert differs['status'] == same['status'] == 'skipped', rows
    assert differs['probe'].startswith('differs at +0x'), differs
    assert same['probe'] == 'match', same
    assert 'diff' in differs and 'diff' not in same, rows
    assert report['counts']['nonmatch'] == 0 and report['counts']['error'] == 0, report['counts']
    assert report['counts']['skipped'] == 2 and code == 0, (code, report['counts'], text)
    proc = subprocess.run([sys.executable, str(ROOT / 'tools/match.py'), '--unit-report', 'Differs.cpp',
                           '--src', str(TESTS / 'probe'), '--out', str(paths.verify_dir() / 'test-probe-table'),
                           '--map', str(tree_map(TESTS / 'probe'))],
                          capture_output=True, text=True)
    assert 'differs at +0x' in proc.stdout and 'nonmatching' in proc.stdout, proc.stdout
    proc = subprocess.run([sys.executable, str(ROOT / 'tools/match.py'), '--unit-report', 'Same.cpp',
                           '--src', str(TESTS / 'probe'), '--out', str(paths.verify_dir() / 'test-probe-table'),
                           '--map', str(tree_map(TESTS / 'probe'))],
                          capture_output=True, text=True)
    assert 'now matches: update the claim to matching' in proc.stdout, proc.stdout


def check_switch_tables():
    """switch/good is 0x707C0 with its case blocks in the original order; switch/bad has the
    same blocks in another order, so its jump table points elsewhere. A case label is not an
    /OPT:ICF fold candidate, and a function's extent does not end at its first $L label."""
    code, report, text = run(TESTS / 'switch' / 'good', out=paths.verify_dir() / 'test-switch-good')
    assert code == 0 and report['counts']['match'] == 1, f'switch/good must match:\n{text}'
    code, report, text = run(TESTS / 'switch' / 'bad', out=paths.verify_dir() / 'test-switch-bad')
    assert code != 0 and report['counts']['nonmatch'] == 1, f'switch/bad must be rejected:\n{text}'


def check_asm_unit():
    """A .asm unit is assembled with MASM and verified like a compiled one: asm/good is
    _aullshr (matches, composed image equal), asm/bad has one operand changed."""
    code, report, text = run(TESTS / 'asm' / 'good', ['--compose', str(paths.verify_dir() / 'test-asm-good.xbe')],
                             out=paths.verify_dir() / 'test-asm-good')
    assert code == 0 and report['counts']['match'] == 1, f'asm/good must match:\n{text}'
    assert report.get('compose_equal') is True, 'composed image must equal the original'
    code, report, text = run(TESTS / 'asm' / 'bad', out=paths.verify_dir() / 'test-asm-bad')
    assert code != 0 and report['counts']['nonmatch'] == 1, f'asm/bad must be rejected:\n{text}'


def check_hard_coded_address():
    """reloc/ holds 0x152690, a store of the vtable pointer 0x1E1290. bad/ writes the address
    as an integer: equal bytes, but the original relocates that dword and the object does
    not, so the claim fails. good/ stores a symbol (named in the tree's map) and matches."""
    code, report, text = run(TESTS / 'reloc' / 'good', out=paths.verify_dir() / 'test-reloc-good')
    assert code == 0 and report['counts']['match'] == 1, f'reloc/good must match:\n{text}'
    code, report, text = run(TESTS / 'reloc' / 'bad', out=paths.verify_dir() / 'test-reloc-bad')
    row = report['functions'][0]
    assert code != 0 and row['status'] == 'nonmatch', f'reloc/bad must be rejected:\n{text}'
    assert 'original relocation' in row['detail'] and '0x1e1290' in row['detail'], row


def check_template_scopes():
    # Real VC7 vector declarations: nested UDT terminators and pointer qualifiers
    # must not become namespace separators or match a different specialization.
    cases = {
        '?_Insert_n@?$vector@K@std@@QAEXU?$PtrIt@K@@IAAK@Z':
            'std::vector<unsigned long>::_Insert_n',
        '?empty@?$vector@UDIDeviceInstance@@@std@@QAE_NXZ':
            'std::vector<DIDeviceInstance>::empty',
        '?insert@?$vector@PAUIUnknown@@@std@@QAEXXZ':
            'std::vector<IUnknown *>::insert',
        '??0?$vector@K@std@@QAE@XZ':
            'std::vector<unsigned long>::vector<unsigned long>',
        '?push_back@?$vector@KV?$allocator@K@std@@@std@@QAEXAAK@Z':
            'std::vector<unsigned long>::push_back',
        '?insert@?$vector@PAUIUnknown@@V?$allocator@PAUIUnknown@@@std@@@std@@QAEXXZ':
            'std::vector<IUnknown *>::insert',
    }
    # An allocator that is not the default stays in the name.
    other = '?f@?$vector@KV?$allocator@H@std@@@std@@QAEXXZ'
    assert 'allocator' in match.coff.undecorate(other)[0], other
    for decorated, name in cases.items():
        assert match.coff.undecorate(decorated) == (name, 'cxx'), decorated


def main():
    check_loaded_data()
    check_dsp_tables()
    check_template_scopes()
    check_good_and_bad()
    check_overloads()
    check_folded_body()
    check_eh_unit()
    check_ordering_and_table()
    check_nonmatch_probe()
    check_switch_tables()
    check_asm_unit()
    check_hard_coded_address()
    print('verify_match: ok')
    return 0


def check_dsp_tables():
    # A DSP program is an include between the braces of a definition, named for its source beside the unit.
    directive = '// Include: dsp\n'
    tables = ('// Address: 0x0027E080\nextern const ULONG AC3SuperExec[] =\n{\n#include "AC3SuperExec.h"\n};\n\n'
              'static const float f[] =\n{\n#include "table.flt"\n};\n')
    assert match.DSP_INCLUDE.search(directive + tables) and not match.DSP_INCLUDE.search(tables)
    assert match.DSP_TABLE.findall(tables) == ['AC3SuperExec']
    with tempfile.TemporaryDirectory() as td:
        folder = Path(td)
        (folder / 'a.cpp').write_text(directive + tables, encoding='utf-8')
        (folder / 'b.cpp').write_text('const ULONG b[] =\n{\n#include "Other.h"\n};\n', encoding='utf-8')
        assert match.dsp_sources(folder) == {folder / 'AC3SuperExec.asm'}


def check_loaded_data():
    # The XBE loader maps the raw prefix and zeroes only the virtual tail.
    # Bytes following the section on disk must never leak into that tail.
    image = match.Image.__new__(match.Image)
    image.data = b'abcdNONZERO_NEXT_SECTION'
    image.sections = [{'virtual_address': 0x1000, 'virtual_size': 8,
                       'file_offset': 0, 'file_size': 4}]
    assert image.read_loaded_data(0x1002, 6) == b'cd\0\0\0\0'
    assert image.read_loaded_data(0x1004, 4) == bytes(4)
    assert image.read_loaded_data(0x1000, 4) == b'abcd'
    assert not image.backed(0x1002, 6), 'code still requires file-backed bytes'
    # Exercise the real initialized-symbol comparison, including a nonzero
    # corruption precisely in the loader-zeroed part of the object.
    obj = match.coff.Coff.__new__(match.coff.Coff)
    sym = match.coff.Symbol(0, '_table', 0, 1, 0, 2, b'')
    obj.symbols = [sym]
    obj.by_index = {0: sym}
    obj.sections = [match.coff.Section(1, '.data', b'cd\0\0\0\0',
                                      match.coff.IMAGE_SCN_CNT_INITIALIZED_DATA, [], 6)]
    comparer = match.Comparer(image, match.link.Map(None))
    context = match.UnitContext(obj, {})
    assert comparer.compare_claim(context, {'address': 0x1002}, sym)[0] == 'match'
    obj.sections[0].data = b'cd\0\0\0\1'
    status, detail, _ = comparer.compare_claim(context, {'address': 0x1002}, sym)
    assert status == 'nonmatch' and '0x1007' in detail, (status, detail)
    obj.sections[0].data = b'cd\0\0\0\0'
    assert comparer.compare_claim(context, {'address': 0x1003}, sym)[0] == 'nonmatch'
    for address, size in ((0xFFF, 1), (0x1007, 2), (0x1000, -1), (0x1009, 0)):
        try:
            image.read_loaded_data(address, size)
        except ValueError:
            pass
        else:
            raise AssertionError(f'unmapped range accepted: {address:#x}+{size}')


if __name__ == '__main__':
    sys.exit(main())
