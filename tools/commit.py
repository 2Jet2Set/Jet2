"""Gate, tests and real link, then commit and push only if all are clean.

    commit.py "message"                 staged files plus whatever changed in the tracked folders and top-level files
    commit.py --check                   everything but the commit
    commit.py "message" --worse "why"   commit although a steady row got worse, with the reason in the message

Refuses a commit if the gate has a problem, the composed image differs, a test fails or a name is left undefined. It also
refuses one that makes a steady row of truth.py worse than the last commit left it (bytes at their address, objects
finished, functions that match, open functions and those of the wrong size, functions out of order, stand-ins, doubled
types, symbols and globals): `config/truth.json` holds the last commit's numbers.
The README's progress table is written from the same numbers.
A trade that is right, such as reopening a function that only matched under a wrong definition order, goes through
with --worse and its reason, which the message then carries.
The commit message ends with truth.py's line, which is what the project is measured by.
A change to documents alone (`.md` files) is committed at once, without any of that.
A commit holds a lock shared by every checkout of the tree and starts from origin/main, so worktrees can commit side by
side: each one's gate measures the tree it pushes. Where origin/main changed the same lines as the checkout, it stops
before anything is measured, so no conflict marker is ever committed.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import paths  # noqa: E402

PY = sys.executable
BASELINE = ROOT / 'config' / 'truth.json'
README = ROOT / 'README.md'


def progress(n):
    """The README's progress table, from truth.py's numbers."""
    rows = [('Objects finished', f"{n['finished']} of {n['objects']} ({100 * n['finished'] / n['objects']:.1f}%)"),
            ('Functions matched', f"{n['matched']:,} of {n['functions']:,} ({100 * n['matched'] / n['functions']:.1f}%)"),
            ('Fakematched functions', f"{n['faked']}"),
            ('Other fake layout', f"{n['fake_layout']}"),
            ('Linked XBE bytes matched', f"{n['right']:,} of {n['total']:,} ({100 * n['right'] / n['total']:.1f}%)")]
    return ''.join(f'| {label} | {value} |\n' for label, value in [('', 'Now'), ('---', '---:'), *rows])


def run(args, log=None):
    r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True, errors='replace')
    if log:
        (paths.BUILD / log).write_text(r.stdout + r.stderr, encoding='utf-8')
    return r


def lock():
    """Wait for the commit lock in the shared .local folder; it is held until the process ends."""
    fd = os.open(paths.LOCAL / 'commit.lock', os.O_RDWR | os.O_CREAT)
    waited = False
    while True:
        try:
            if os.name == 'nt':
                import msvcrt
                msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return fd
        except OSError:
            if not waited:
                print('waiting for another checkout to finish its commit')
                waited = True
            time.sleep(15)


def documents_only():
    """Whether nothing changed but hand-written documents, which cannot move a byte or a test."""
    changed = run(['git', 'diff', '--name-only', 'HEAD']).stdout + run(['git', 'ls-files', '--others', '--exclude-standard']).stdout
    changed = [name for name in changed.splitlines() if name]
    return bool(changed) and all(name.endswith('.md') for name in changed)


def publish(message):
    """Commit the staged files and whatever changed in what the tree tracks, then push."""
    tracked = run(['git', 'ls-tree', '--name-only', 'HEAD']).stdout.splitlines()
    run(['git', 'add', '-A', '--', *[name for name in tracked if not name.startswith('.') and (ROOT / name).exists()]])
    done = run(['git', 'commit', '-q', '-m', message])
    if done.returncode:
        print(done.stdout + done.stderr)
        return 1
    for step in (['git', 'pull', '-q', '--rebase', 'origin', 'main'], ['git', 'push', '-q', 'origin', 'HEAD:main']):
        r = run(step)
        if r.returncode:
            print(r.stdout + r.stderr)
            return 1
    print(run(['git', 'log', '--oneline', '-1']).stdout.strip())
    return 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('message', nargs='?')
    p.add_argument('--check', action='store_true')
    p.add_argument('--worse', metavar='WHY', help='why a steady row may get worse in this commit')
    args = p.parse_args()
    if not args.check and not args.message:
        p.error('a message, or --check')
    if not args.check:
        lock()
        r = run(['git', 'pull', '-q', '--rebase', '--autostash', 'origin', 'main'])
        if r.returncode:
            print(r.stdout + r.stderr)
            print('NOT COMMITTED: bringing in origin/main failed')
            return 1
        # git reports a conflict between origin/main and the uncommitted changes without failing, and leaves its markers
        unmerged = run(['git', 'diff', '--name-only', '--diff-filter=U']).stdout.split()
        if unmerged:
            print('NOT COMMITTED: origin/main changed the same lines as this checkout in ' + ', '.join(unmerged)
                  + '. Resolve the markers there, git add the files, and run again')
            return 1
    if args.message and documents_only():
        return publish(args.message)
    composed = paths.BUILD / 'verify' / 'composed.xbe'
    gate = run([PY, 'tools/match.py', '--compose', str(composed)], 'gate.log')
    text = gate.stdout + gate.stderr
    problems = [l for l in text.splitlines() if re.match(r'^(ERROR|NONMATCH)\b', l) or re.search(r'error [CA]\d', l)]
    equal = 'equals the original' in text
    print(text.strip().splitlines()[-1][:280] if text.strip() else 'no gate output')
    print(f'gate problems {len(problems)}, composed equal {equal}')
    for l in problems[:6]:
        print(' ', l[-150:])
    tests = run([PY, 'tests/run_tests.py'], 'tests.log')
    print('tests', tests.returncode)
    truth = run([PY, 'tools/truth.py', '--both'], 'truth.log')
    print(truth.stdout)
    undefined = sum(int(m) for m in re.findall(r'names nothing defines\s+(\d+)', truth.stdout))
    if problems or not equal or tests.returncode or undefined:
        print(f'NOT COMMITTED (undefined names {undefined}); logs in {paths.BUILD}')
        return 1
    import truth as measure
    now = json.loads((paths.BUILD / 'truth' / 'last.json').read_text(encoding='utf-8'))
    before = json.loads(BASELINE.read_text(encoding='utf-8')) if BASELINE.exists() else {}
    worse = measure.worse(before, now)
    for label, was, is_now in worse:
        print(f'worse: {label} {was} -> {is_now}')
    if worse and not args.worse:
        print('NOT COMMITTED: a steady row got worse. Fix it, or say why it is right with --worse "why"')
        return 1
    if args.check:
        return 0
    line = truth.stdout.strip().splitlines()[-1]
    if worse:
        line += '\nWorse: ' + '; '.join(f'{label} {was} -> {is_now}' for label, was, is_now in worse) + f'. {args.worse}'
    BASELINE.write_text(json.dumps(now, indent=1) + '\n', encoding='utf-8')
    README.write_text(re.sub(r'(<!-- progress[^>]*-->\n).*?(<!-- /progress -->)',
                             lambda m: m.group(1) + progress(now) + m.group(2),
                             README.read_text(encoding='utf-8'), flags=re.S), encoding='utf-8', newline='\n')
    return publish(f'{args.message}\n\n{line}')


if __name__ == '__main__':
    sys.exit(main())
