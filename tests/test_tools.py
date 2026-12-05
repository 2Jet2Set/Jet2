"""The measure, the variant tool, and the rules the source has to keep."""
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import truth  # noqa: E402
import tryv  # noqa: E402


def test_standins():
    with tempfile.TemporaryDirectory() as td:
        (Path(td) / 'a.cpp').write_text('// Quality: stand-in (why)\nint x; // Layout: stand-in (why)\n', encoding='utf-8')
        (Path(td) / 'b.asm').write_text('; Layout: stand-in (why)\n', encoding='utf-8')
        (Path(td) / 'c.txt').write_text('// Layout: stand-in\n', encoding='utf-8')
        rows = truth.standins(td)
    assert sorted(r[0] for r in rows) == ['Layout', 'Layout', 'Quality']
    assert {(r[1].name, r[2]) for r in rows} == {('a.cpp', 1), ('a.cpp', 2), ('b.asm', 1)}
    fold = [('Layout', Path('fold_x.cpp'), 1, ''), ('Layout', Path('unwind_y.cpp'), 1, '')]
    assert truth.standin_counts(rows + fold) == {'faked': 1, 'steering': 2, 'fake_layout': 2}


def test_doubled_globals():
    assert truth.doubled_globals({'?g@@3PAUA@@A': 1, '?g@@3PAUB@@A': 2, '?h@@3HA': 3}) == 1
    # aliases of one definition are one global, and a function is not a global
    assert truth.doubled_globals({'?g@@3PAUA@@A': 1, '?g@@3PAUB@@A': 1, '?f@@YAXXZ': 9}) == 0


def test_object_ledger():
    # the shift may be anything; an object is in order when it is the same for all of its data
    assert truth.inner_steps([(0x10, 0x110), (0x20, 0x120), (0x30, 0x130)]) == 0
    assert truth.inner_steps([(0x30, 0x134), (0x10, 0x110), (0x20, 0x120)]) == 1
    assert truth.inner_steps([]) == 0
    # a function alone in its section is padded by the linker, one packed against the next is not
    assert truth.room(0x1AD, 16, False) == 0x1B0 and truth.room(0x1AD, 16, True) == 0x1AD
    done = {'open': 0, 'order': 0, 'notes': 0, 'data': 0, 'resize': 0}
    assert truth.is_finished(done) and not truth.is_finished(dict(done, order=1))
    t = truth.totals([dict(done), dict(done, open=2, resize=1), dict(done, data=3)])
    assert (t['finished'], t['objects'], t['open'], t['objects_open'], t['resize'], t['objects_data']) == (1, 3, 2, 1, 1, 1)


def test_qsort():
    # msvcr70's qsort: sorted keys, and equal keys left in an order that is not the input's (it is unstable)
    keys = [(i * 7919) % 13 for i in range(200)]
    order = truth.qsort_order(keys)
    assert sorted(order) == list(range(200))
    assert [keys[i] for i in order] == sorted(keys)
    runs = [[i for i in order if keys[i] == k] for k in set(keys)]
    assert any(run != sorted(run) for run in runs)
    # a run of at most eight is sorted by selection, from the top down
    assert truth.qsort_order([1, 0, 1, 0]) == [1, 3, 2, 0]


def test_fold_listing():
    text = ('    Selected symbol:\n'
            '        ?Exec@CA@@QAEXXZ from JSRF__A.cpp.obj\n'
            '    Replaced symbol(s):\n'
            '        ?Exec@CB@@QAEXXZ from JSRF__B.cpp.obj\n'
            '        "public: void __thiscall CC::Exec(void)" (?Exec@CC@@QAEXXZ) from JSRF__C.cpp.obj\n'
            '        ?Exec@CD@@QAEXXZ from musashi.lib(MUSASHI__D.cpp.obj)\n'
            '    ICF total 1\n')
    assert truth.fold_groups(text) == [{'sel': ('?Exec@CA@@QAEXXZ', 'JSRF__A.cpp.obj'),
                                        'rep': [('?Exec@CB@@QAEXXZ', 'JSRF__B.cpp.obj'), ('?Exec@CC@@QAEXXZ', 'JSRF__C.cpp.obj'),
                                                ('?Exec@CD@@QAEXXZ', 'MUSASHI__D.cpp.obj')]}]


def test_steady_rows():
    before = {'finished': 10, 'matched': 100, 'open': 5, 'resize': 2, 'disordered': 3, 'faked': 1, 'types': 0, 'right': 900,
              'fold_wrong': 0}
    assert truth.worse(before, dict(before)) == []
    assert truth.worse(before, dict(before, right=901, finished=11, open=4)) == []
    # the image is the original's: a byte lost is a row made worse
    assert [w[0] for w in truth.worse(before, dict(before, right=899))] == ['bytes at their address']
    assert [w[0] for w in truth.worse(before, dict(before, finished=9, open=6))] == ['objects finished', 'open functions']
    assert [w[0] for w in truth.worse(before, dict(before, fold_wrong=1))] == ['folded functions kept elsewhere than the original']
    # a row the baseline does not have yet cannot be worse
    assert truth.worse({}, before) == []


def test_variant_span():
    src = ('// Address: 0x00001000\n// Status: nonmatching\n// a note\nint f() {\n    return 1;\n}\n\n'
           '// Address: 0x00002000\nint g() { return 2; }\n')
    start, end = tryv.span(src, 0x1000)
    assert src[start:end] == 'int f() {\n    return 1;\n}\n\n'


def test_dsp56k_round_trip():
    # every word of the two DSP programs disassembles to text that assembles to the same words
    import struct
    import dsp56k
    from binary import Image
    image = Image()
    for address, count in ((0x27E080, 6987), (0x1BA0A0, 371)):
        words = [w & 0xFFFFFF for w in struct.unpack(f'<{count}I', bytes(image.read(address, 4 * count)))]
        for pc, got, text in dsp56k.listing(words):
            if not text.startswith('dc '):
                assert dsp56k.assemble(text, pc)[0] == got, (hex(pc), text)


def test_dsp56k_labels():
    import dsp56k
    # a branch takes its short form until its label is too far away, and a local label belongs to the label before it
    with tempfile.TemporaryDirectory() as td:
        src = Path(td) / 'p.asm'
        src.write_text('\torg\tp:$100\nStart\tbra\t_far\n_near\tdo\t#3,_near\n\tdc\t' + ','.join(['0'] * 300)
                       + '\n_far\tjsr\t>Start\n\tbne\t_near\nNext\n_near\trts\n', encoding='utf-8')
        words = dsp56k.Program(src).assemble()
    assert words[:2] == [0x0D10C0, 304] and words[2:4] == [0x060380, 0x101]
    assert words[304:306] == [0x0BF080, 0x100] and words[306:308] == [0x0D1042, (0x102 - 0x232) & 0xFFFFFF]


def test_no_dates_in_source():
    # comments say why, not when
    found = []
    for p in (ROOT / 'src').rglob('*'):
        if p.suffix.lower() in ('.cpp', '.c', '.h', '.hpp', '.inl', '.asm'):
            text = p.read_text(encoding='utf-8', errors='replace')
            found += [f'{p.name}:{i}' for i, l in enumerate(text.splitlines(), 1) if re.search(r'\b20[12]\d-\d\d-\d\d\b', l)]
    assert not found, found[:10]


def main():
    for name, fn in sorted(globals().items()):
        if name.startswith('test_'):
            fn()
    print('test_tools: ok')


if __name__ == '__main__':
    main()
