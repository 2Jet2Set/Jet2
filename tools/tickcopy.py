"""tools/tickcopy.py JSRF/Dir/File.cpp ...: makes the port's copy (src/) of one of Jet2's files, to be changed there.

build.py applies x64/edits.py's changes (EDITS and HOOKS) to Jet2's files alone, so the copy is written with them
already made; the file's entries in x64/edits.py are then dead and are to be taken out of it.
"""
import pathlib
import sys

PORT = pathlib.Path(__file__).resolve().parent.parent


def main():
    scope = {}
    exec(compile((PORT / 'x64' / 'edits.py').read_text(encoding='utf-8'), 'x64/edits.py', 'exec'), scope)
    for rel in sys.argv[1:]:
        rel = rel.replace(chr(92), '/')
        source, to = PORT / 'Jet2Decomp' / 'src' / rel, PORT / 'src' / rel
        if not source.is_file():
            sys.exit(f'{rel}: not one of Jet2\'s files')
        if to.exists():
            print(f'{rel}: src/ has it already')
            continue
        text = source.read_bytes().decode('latin-1')
        edits = [*scope['EDITS'].get(rel, ()), *scope.get('HOOKS', {}).get(rel, ())]
        for old, new in edits:
            if text.count(old) != 1:
                sys.exit(f'{rel} has {text.count(old)} of {old!r}, not one')
            text = text.replace(old, new)
        to.parent.mkdir(parents=True, exist_ok=True)
        to.write_bytes(text.encode('latin-1'))
        print(f'{rel}: copied to src/' + (f', {len(edits)} of x64/edits.py\'s changes made in it' if edits else ''))


main()
