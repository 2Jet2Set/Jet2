"""europe.py: where a European disc's executable keeps its texts, for src/JSRF/Files/EuropeTables.inc.

    python tools/europe.py USA.xbe EUROPE.xbe [EUROPE2.xbe ...]     writes src/JSRF/Files/EuropeTables.inc
    python tools/europe.py USA.xbe EUROPE.xbe --show                prints every table's texts in each language instead

Jet2 is the USA game, whose menus are written in Japanese and English: its French, German and Spanish rows are
placeholders ("Continue?(FR)"). The European game has the same tables with those three languages written out and a
sixth, Italian. The game reads them from the player's own European default.xbe when it starts (src/JSRF/Files/
Europe.cpp), and for that it needs each table's address in that executable, which this finds: a table is looked for by
the Japanese and English texts it has in the USA executable, at the addresses the decompilation gives (TABLES below).
An executable is known by its link time, the dword at 0x114 of its header; one line of addresses is written for each.

The kinds of table:
  rows    six pointers, one a language, each to a row of n texts                       (char ** t[5] in the USA game)
  flat    the texts themselves, k a language, after `first` that belong to none        (char * t[5 * k])
  local   a flat table that is a function's static: the game reaches it where it is used (EuropeFlat)
  radio   six pointers to rows of n DJKTransmissionInfo, the DJ's and the radio's lines
  labels  a list of (language, [owner,] text) that ends with a language of -1
"""
import argparse, difflib, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'src' / 'JSRF' / 'Files' / 'EuropeTables.inc'

# name, kind, the table's address in the USA executable, then n (rows, radio), k and first (flat, local) or the size of
# an entry (labels)
TABLES = [
    ('airTrickNames', 'rows', 0x0021CFCC), ('charNames', 'rows', 0x0021BC60), ('g_backHintTexts', 'rows', 0x00227BA8),
    ('g_entryHintTexts', 'rows', 0x00227DE8), ('g_eraseWarningTexts', 'rows', 0x00227E18),
    ('g_lpszTestRunRankNames', 'rows', 0x0021C624), ('g_mainPageHints', 'rows', 0x00225618),
    ('g_modeTextsByLanguage', 'rows', 0x00221738), ('g_okHintTexts', 'rows', 0x00227B78),
    ('g_optionsPageNames', 'rows', 0x002256CC), ('g_pageCaptionRows', 'rows', 0x002280D0),
    ('g_pausePanelTexts', 'rows', 0x002219E0), ('g_pressStart', 'rows', 0x002250F8),
    ('g_saveFileItemNames', 'rows', 0x001F9754), ('g_saveHintTexts', 'rows', 0x00227C50),
    ('g_saveScreenTitles', 'rows', 0x002259D8), ('g_saveSettingsNames', 'rows', 0x00225B04),
    ('g_screenDescriptions', 'rows', 0x00227FE0), ('g_stageListModeNames', 'rows', 0x0022567C),
    ('g_stagePanelTexts', 'rows', 0x00221A30), ('g_tagBoardHints', 'rows', 0x00227BF0),
    ('g_tagSizeHintTexts', 'rows', 0x00227B48), ('g_tutorialLabels', 'rows', 0x002257E4),
    ('g_uncoveredMenuTexts', 'rows', 0x0020D2A4), ('graffitiMenuStrings', 'rows', 0x00227B18),
    ('grindTrickNames', 'rows', 0x0021D554), ('invertTrickNames', 'rows', 0x0021D5A4), ('ioMessages', 'rows', 0x001FBCA8),
    ('reconnectController', 'rows', 0x0022C6CC), ('saveScreenMessages', 'rows', 0x001FBB68),
    ('stageNames', 'rows', 0x0021BA68), ('statNames', 'rows', 0x0022549C), ('tutorialNames', 'rows', 0x002258FC),
    ('g_pauseStrings', 'pause', 0x0022220C, 84),
    ('g_backLineTexts', 'flat', 0x002221F8, 1, 0), ('g_pressAButtonTexts', 'flat', 0x00221940, 1, 0),
    ('g_readyTexts', 'flat', 0x00221954, 1, 0), ('g_retryPrompts', 'flat', 0x0020D240, 1, 0),
    ('hasJoinedYou', 'flat', 0x0021C570, 1, 0), ('whichIsChosen', 'flat', 0x0021D5B8, 1, 0),
    ('g_continueTexts', 'flat', 0x0020CFA8, 1, 1),
    ('backLabels', 'local', 0x0022D7A0, 1, 0), ('choiceLabels', 'local', 0x0022D898, 5, 0),
    ('g_choiceMenuTexts', 'local', 0x0020CDA4, 3, 0), ('kindLabels', 'local', 0x0022D8FC, 2, 0),
    ('playerCountLabels', 'local', 0x0022D7B4, 2, 0), ('stageLabels', 'local', 0x0022D7E0, 9, 0),
    ('g_djkTransmissionInfo', 'radio', 0x0021FBC4, 97),
    ('g_padPromptLabels', 'labels', 0x0020CC90, 12), ('noticeLines', 'labels', 0x0022DA28, 8),
]
LANGUAGES = ('Japanese', 'English', 'French', 'German', 'Spanish', 'Italian')


class Xbe:
    """An Xbox executable: its sections, and what is at an address of it."""
    def __init__(self, path):
        self.path = Path(path)
        self.b = b = self.path.read_bytes()
        if b[:4] != b'XBEH':
            sys.exit(f'{path}: not an Xbox executable')
        self.base, = struct.unpack_from('<I', b, 0x104)
        self.time, = struct.unpack_from('<I', b, 0x114)
        count, at = struct.unpack_from('<II', b, 0x11C)
        self.sections = []
        for i in range(count):
            flags, va, vsize, raw, rawsize, name = struct.unpack_from('<6I', b, at - self.base + i * 0x38)
            name = b[name - self.base:b.index(b'\0', name - self.base)].decode()
            self.sections.append((name, va, raw, rawsize))
        self.data = [(va, raw, size) for name, va, raw, size in self.sections if name in ('.rdata', '.data')]
        # every aligned dword of the data, by its address
        self.words = {}
        for va, raw, size in self.data:
            for o in range(0, size - 3, 4):
                self.words[va + o] = struct.unpack_from('<I', b, raw + o)[0]

    def off(self, va):
        for v, raw, size in self.data:
            if v <= va < v + size:
                return raw + va - v
        return None

    def text(self, va):
        o = self.off(va) if va else None
        return None if o is None else self.b[o:self.b.index(b'\0', o)]

    def at(self, va):
        """the text a pointer at va points at"""
        return self.text(self.words.get(va, 0))

    def texts(self, va, n):
        return [self.at(va + 4 * i) for i in range(n)]


def alike(a, b):
    if a is None or b is None:
        return 0.0
    if a == b:
        return 1.0
    return difflib.SequenceMatcher(None, a, b).ratio() if abs(len(a) - len(b)) < 40 else 0.0


def like(x, va, want):
    """how much the texts pointed at from va are those wanted, 0 to 1"""
    return sum(alike(x.at(va + 4 * i), w) for i, w in enumerate(want)) / len(want)


def row_length(usa, rows):
    """the texts of a row of the USA table: up to where the next row begins"""
    starts = sorted(set(rows))
    step = min(b - a for a, b in zip(starts, starts[1:])) // 4
    n = 0
    while n < step and usa.at(rows[0] + 4 * n) is not None and usa.at(rows[1] + 4 * n) is not None:
        n += 1   # (a row can end with a null: the trick names)
    assert n, 'a row that is not texts'
    return n


def find(usa, eur, name, kind, va, *shape):
    """the table's address in the European executable and the numbers of its line"""
    if kind in ('rows', 'pause'):
        rows = [usa.words[va + 4 * i] for i in range(5)]
        n = shape[0] if shape else row_length(usa, rows)
        ja, en = usa.texts(rows[0], n), usa.texts(rows[1], n)
        best = []
        for at, w in eur.words.items():
            w1 = eur.words.get(at + 4)
            if w in eur.words and w1 in eur.words:
                if eur.at(w) == ja[0] or eur.at(w1) == en[0]:
                    score = like(eur, w, ja) + like(eur, w1, en)
                    if score > 1.5:
                        best.append((score, at))
        best.sort(reverse=True)
        assert best and (len(best) == 1 or best[0][0] > best[1][0]), f'{name}: {best[:3]}'
        at = best[0][1]
        for language in range(6):   # six rows of n texts each
            assert all(t is not None for t in eur.texts(eur.words[at + 4 * language], n)), f'{name}: row {language}'
        return at, (n,)
    if kind in ('flat', 'local'):
        k, first = shape
        want = usa.texts(va, first + 2 * k)
        best = sorted(((like(eur, at, want), at) for at in eur.words if eur.at(at + 4 * first) == want[first]), reverse=True)
        # the same texts twice over (a table of one "Back" a language): the one that has the game's other tables
        # around it, as the USA executable has
        best = [b for b in best if b[0] > 0.8]
        assert best, name
        if len(best) > 1 and best[0][0] == best[1][0]:
            near = usa.at(va + 4 * (first + 5 * k + 1)) if usa.at(va + 4 * (first + 5 * k)) is not None else None
            tied = [at for score, at in best if score == best[0][0]]
            tied = [at for at in tied if all(eur.at(at + 4 * i) is not None for i in range(first + 6 * k))]
            assert len(tied) >= 1, name
            # the table after it in the USA executable follows it in the European one too
            after = usa.at(va + 4 * (first + 5 * k))
            pick = [at for at in tied if eur.at(at + 4 * (first + 6 * k)) == after]
            assert len(pick) == 1, f'{name}: {[hex(t) for t in tied]}'
            return pick[0], (k, first)
        at = best[0][1]
        assert all(t is not None for t in eur.texts(at, first + 6 * k)), name
        return at, (k, first)
    if kind == 'radio':
        n, = shape
        english = usa.words[va + 4]
        want = [usa.at(english + 20 * i + 16) for i in range(n)]
        best = sorted(((sum(1 for i in range(n) if eur.at(at + 20 * i + 16) == want[i]), at) for at in eur.words
                       if eur.at(at + 16) == want[0] and eur.words[at] == usa.words[english]), reverse=True)
        assert best and best[0][0] > n * 0.8, name
        tops = [at - 4 for at, w in eur.words.items() if w == best[0][1]]
        assert len(tops) == 1, name
        for language in range(6):
            row = eur.words[tops[0] + 4 * language]
            assert all((row + 20 * i + 16) in eur.words for i in range(n)), name
            # the numbers of a line are the same in every language: only its text differs
            assert all(eur.words[row + 20 * i + j] == usa.words[english + 20 * i + j] for i in range(n) for j in (0, 4, 8, 12)), name
        return tops[0], (n,)
    if kind == 'labels':
        size, = shape
        entries = labels(usa, va, size)
        english = [text for language, owner, text in entries if language == 1]
        best = [at for at in eur.words if eur.words[at] == 0 and eur.at(at + size - 4) == entries[0][2]]
        best = [at for at in best if [t for l, o, t in labels(eur, at, size) if l == 1] == english]
        assert len(best) == 1, f'{name}: {best}'
        got = labels(eur, best[0], size)
        assert {l for l, o, t in got} == set(range(6)), name
        return best[0], (size,)
    sys.exit(f'{name}: no kind {kind}')


def labels(x, va, size):
    """a list of labels: (language, owner or None, text), to the entry whose language is -1"""
    out = []
    while x.words.get(va) not in (None, 0xFFFFFFFF) and len(out) < 64:
        out.append((x.words[va], x.words[va + 4] if size == 12 else None, x.at(va + size - 4)))
        va += size
    return out


def show(eur, name, kind, at, shape):
    print(f'{name} ({kind}) at {at:#x}')
    for language in range(2, 6):
        if kind in ('rows', 'pause'):
            texts = eur.texts(eur.words[at + 4 * language], shape[0])
        elif kind in ('flat', 'local'):
            texts = eur.texts(at + 4 * (shape[1] + language * shape[0]), shape[0])
        elif kind == 'radio':
            texts = [eur.at(eur.words[at + 4 * language] + 20 * i + 16) for i in range(shape[0])]
        else:
            texts = [t for l, o, t in labels(eur, at, shape[0]) if l == language]
        print(f'  {LANGUAGES[language]}: ' + ' | '.join((t or b'').decode('latin-1') for t in texts[:6]) + (' ...' if len(texts) > 6 else ''))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('usa', help="the USA disc's default.xbe")
    ap.add_argument('europe', nargs='+', help="a European disc's default.xbe (the double pack's SegaJSRF.xbe)")
    ap.add_argument('--show', action='store_true', help='print the texts found, write nothing')
    a = ap.parse_args()
    usa = Xbe(a.usa)
    builds = {}
    for path in a.europe:
        eur = Xbe(path)
        if eur.time in builds:
            print(f'{path}: the executable of {builds[eur.time][0].path}, linked at {eur.time:#x}')
            continue
        found = [(name, kind, *find(usa, eur, name, kind, va, *shape)) for name, kind, va, *shape in TABLES]
        builds[eur.time] = (eur, found)
        if a.show:
            for name, kind, at, shape in found:
                show(eur, name, kind, at, shape)
    if a.show:
        return
    times = sorted(builds)
    lines = ['// tools/europe.py wrote this: where a European disc\'s executable keeps each table of texts that the game reads',
             '// from it (src/JSRF/Files/Europe.cpp), one address for each executable known, in the order of EUROPE_BUILD\'s',
             '// link times. The numbers before the addresses: the texts of a row; or the texts a language and those before',
             '// the first language\'s; or the bytes of a label.',
             'EUROPE_BUILD(' + ', '.join(f'{t:#010x}' for t in times) + ')']
    macro = {'rows': 'EUROPE_ROWS', 'pause': 'EUROPE_PAUSE', 'flat': 'EUROPE_FLAT', 'local': 'EUROPE_LOCAL',
             'radio': 'EUROPE_RADIO', 'labels': 'EUROPE_LABELS'}
    for i, (name, kind, va, *shape) in enumerate(TABLES):
        shapes = {builds[t][1][i][3] for t in times}
        assert len(shapes) == 1, f'{name}: {shapes}'
        numbers = ', '.join(str(n) for n in shapes.pop())
        lines.append(f'{macro[kind]}({name}, {numbers}, ' + ', '.join(f'{builds[t][1][i][2]:#010x}' for t in times) + ')')
    OUT.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')
    print(f'{OUT.relative_to(ROOT)}: {len(TABLES)} tables, {len(times)} executable(s)')


if __name__ == '__main__':
    main()
