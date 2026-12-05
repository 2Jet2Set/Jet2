r"""The x64 build's rewrite of Jet2's structures: every pointer member of a struct, class or union becomes a pointer of
32 bits (MSVC's `T * __ptr32`), so the game's structures keep the layout they have on the Xbox.

The game reads its files into memory and uses them in place as its structures, relocating the offsets in them to
pointers of 32 bits; Smilebit's assembly reads structures at fixed offsets; and the game's code counts on the x86
sizes in places. With its pointers kept to 32 bits, a structure without virtual functions has the same layout as
on the Xbox (a class with them has a vtable pointer of 8 bytes, four more than there). The x64 build links with
/LARGEADDRESSAWARE:NO, so every address fits.

What is left alone: function pointers and pointers to arrays (MSVC calls through and indexes a 32-bit one of
those wrong), members in templates, static members, typedefs, references, and declarations with parentheses."""
import re

KEYWORDS_SKIP = re.compile(r'^(static|typedef|friend|using|virtual|enum|template|extern|operator|return|goto|case|default)\b')
ACCESS = re.compile(r'^\s*(public|private|protected)\s*:')


def mask(text):
    """The text with comments, strings, characters and preprocessor lines blanked (same length), for scanning."""
    out = list(text)
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start and c in ' \t':
            i += 1
            continue
        if line_start and c == '#':
            # a preprocessor line, with its continuations
            j = i
            while j < n:
                k = text.find('\n', j)
                if k < 0:
                    k = n
                if k > 0 and text[k - 1] == '\\':
                    j = k + 1
                    continue
                break
            for m in range(i, k):
                if out[m] != '\n':
                    out[m] = ' '
            i = k
            continue
        line_start = c == '\n'
        if text.startswith('//', i):
            k = text.find('\n', i)
            k = n if k < 0 else k
            for m in range(i, k):
                out[m] = ' '
            i = k
            continue
        if text.startswith('/*', i):
            k = text.find('*/', i + 2)
            k = n if k < 0 else k + 2
            for m in range(i, k):
                if out[m] != '\n':
                    out[m] = ' '
            i = k
            continue
        if c in '"\'':
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            for m in range(i + 1, min(j, n)):
                if out[m] != '\n':
                    out[m] = ' '
            i = j + 1
            continue
        i += 1
    return ''.join(out)


def member_stars(stmt):
    """The positions in a member declaration (masked) after which __ptr32 goes; [] when it is left alone."""
    s = stmt
    # access specifiers ahead of the declaration
    while True:
        m = ACCESS.match(s)
        if not m:
            break
        s = ' ' * m.end() + s[m.end():]
    body = s.strip()
    if not body or '*' not in body:
        return []
    if re.search(r'vtbl|vtable', body, re.I):
        return []   # a vtable pointer, as the compiler's objects have it
    if KEYWORDS_SKIP.match(body) or '(' in body or '<' in body or '&' in body or '__ptr32' in body or '[' in body.split('=')[0] and '(*' in body:
        return []
    decl_end = s.find('=')
    decl = s if decl_end < 0 else s[:decl_end]
    stars, depth = [], 0
    for i, c in enumerate(decl):
        depth += {'[': 1, ']': -1}.get(c, 0)
        if c == '*' and depth == 0:   # not a product in an array's size
            stars.append(i + 1)
    # `T * const p`: leave it
    for p in stars:
        if re.match(r'\s*const\b', decl[p:]):
            return []
    return stars


FUNCTION_POINTER = re.compile(r'\(\s*(?:__\w+\s+)?\*')


def ptr32_members(text):
    """text with __ptr32 after the stars of the pointer members of its structures. A structure with a function
    pointer among its members is a vtable or a table of callbacks, laid out as the compiler's: it is left alone."""
    code = mask(text)
    inserts = []
    stack = []          # per open brace: [kind, typedef, inserts, has a function pointer]; kind 'S' a structure
                        # body, 'O' other code, 'T' namespace or extern "C"
    last = 0            # where the statement in front of the scanner began
    skip_next = False   # the declarators after a typedef'd structure's body
    for i, c in enumerate(code):
        if c == '{':
            prefix = code[last:i]
            p = re.sub(r'__declspec\s*\((?:[^()]|\([^()]*\))*\)', '', prefix)
            p = re.sub(r'\[\[[^\]]*\]\]', '', p).strip()
            if re.search(r'\b(namespace\b[^;{}]*|extern\s*)$', p):
                stack.append(['T', False, [], False])
            elif re.search(r'\b(struct|class|union)\b[^;{}()=]*$', p) and not re.search(r'\benum\b', p):
                stack.append(['S', bool(re.search(r'\btypedef\b', p)), [], False])
            else:
                stack.append(['O', False, [], False])
            last = i + 1
        elif c == '}':
            kind = stack.pop() if stack else ['T', False, [], False]
            if kind[0] == 'S' and not kind[3]:
                inserts.extend(kind[2])
            skip_next = kind[0] == 'S' and kind[1]
            last = i + 1
        elif c == ';':
            if stack and stack[-1][0] == 'S' and not skip_next:
                stmt = code[last:i]
                if FUNCTION_POINTER.search(stmt) and not re.search(r'\boperator\b', stmt) and '(' in stmt.split('=')[0]:
                    # a member `R (cc * name)(...)`, not a method `R name(...)`
                    if re.search(r'\(\s*(?:__\w+\s+)?\*\s*\w+\s*\)\s*\(', stmt):
                        stack[-1][3] = True
                for p in member_stars(stmt):
                    stack[-1][2].append(last + p)
            skip_next = False
            last = i + 1
    if not inserts:
        return text
    out, prev = [], 0
    for p in sorted(inserts):
        out.append(text[prev:p])
        out.append(' __ptr32 ')
        prev = p
    out.append(text[prev:])
    return ''.join(out)


CAST = re.compile(r'\(\s*((?:const\s+|struct\s+|unsigned\s+)?[A-Za-z_][\w:]*)((?:\s*\*(?:\s*(?:const|volatile)\b)*){2,})\s*\)')


def deref_casts(text):
    """A cast to a pointer to pointer that is read through at once, *(T **)e or ((T **)e)[i], is the game reading
    pointers it keeps in 32 bits (its files, its structures): the levels under the outermost become 32-bit,
    (T * __ptr32 *)e. Read through it, a native pointer slot gives the same (its upper half is zero below 2 GB)."""
    code = mask(text)
    edits = []
    for m in CAST.finditer(code):
        before = code[:m.start()].rstrip()
        deref = before.endswith('*') and not re.search(r'[\w)\]]\s*\*$', before)
        indexed = False
        if before.endswith('('):
            # ((T **)e)[i]: the parenthesis around the cast and its operand, then an index
            depth, i = 1, m.end()
            while i < len(code) and depth:
                depth += {'(': 1, ')': -1}.get(code[i], 0)
                i += 1
            indexed = code[i:].lstrip().startswith('[')
        if not (deref or indexed):
            continue
        stars = m.group(2).count('*')
        edits.append((m.start(2), m.end(2), ' * __ptr32' * (stars - 1) + ' *'))
    for s, e, new in sorted(edits, reverse=True):
        text = text[:s] + new + text[e:]
    return text


def call_arguments(code, open_paren):
    """The (start, end) of each argument of the call whose '(' is at open_paren, and the index of its ')'."""
    i, depth, start = open_paren + 1, 1, open_paren + 1
    args = []
    while i < len(code) and depth:
        c = code[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                if code[start:i].strip():
                    args.append((start, i))
                return args, i
        elif c == ',' and depth == 1:
            args.append((start, i))
            start = i + 1
        i += 1
    return args, i


def postfix_start(code, i):
    """Where the postfix expression ending in the name at i begins: `this->buffer->` of this->buffer->Lock."""
    j = i
    while True:
        k = j - 1
        while k >= 0 and code[k] in ' \t\r\n':
            k -= 1
        if code[k - 1:k + 1] in ('->', '::'):
            k -= 2
        elif code[k] == '.':
            k -= 1
        else:
            return j
        while k >= 0 and code[k] in ' \t\r\n':
            k -= 1
        while True:
            if code[k] in ')]':
                close, depth = code[k], 0
                while k >= 0:
                    depth += {')': 1, ']': 1, '(': -1, '[': -1}.get(code[k], 0)
                    if depth == 0:
                        break
                    k -= 1
                j = k
                k -= 1
                while k >= 0 and code[k] in ' \t\r\n':
                    k -= 1
                if k >= 0 and (code[k].isalnum() or code[k] == '_' or code[k] in ')]'):
                    continue   # a call or an index: its own operand goes on
                break
            if code[k].isalnum() or code[k] == '_':
                while k >= 0 and (code[k].isalnum() or code[k] == '_'):
                    k -= 1
                j = k + 1
                break
            return j


def out_arguments(text, names, keep=False):
    """The calls of the functions `names`, whose arguments `&x` (or `(T **)&x`, PPCAST) may be a 32-bit member's
    address (ptr32.h):

    keep=False, functions that write through the argument before they return: the call becomes
    OUT32_CALL(&x, [&](auto o) { return f(..., o, ...); }), which writes the member as soon as f returns.
    keep=True, functions that keep the address to write later: the argument becomes P32P() * &x."""
    if not names:
        return text
    call = re.compile(r'\b(?:' + '|'.join(map(re.escape, names)) + r')\s*\(')
    if keep:
        code = mask(text)
        edits = []
        for m in call.finditer(code):
            args, _ = call_arguments(code, m.end() - 1)
            for a, _ in args:
                j = a
                while j < len(code) and code[j] in ' \t\r\n':
                    j += 1
                if code.startswith('&', j) and not code.startswith('&&', j):
                    edits.append((j, 0, 'P32P() * '))
                elif code.startswith('PPCAST<', j):
                    k = code.index('() * &', j)
                    edits.append((j, k + len('() * ') - j, 'P32P() * '))
        for pos, n, ins in sorted(edits, reverse=True):
            text = text[:pos] + ins + text[pos + n:]
        return text
    counter = 0
    while True:
        code = mask(text)
        best = None
        for m in call.finditer(code):
            args, close = call_arguments(code, m.end() - 1)
            outs = []
            for a, e in args:
                j = a
                while j < e and code[j] in ' \t\r\n':
                    j += 1
                if code.startswith('&', j) and not code.startswith('&&', j):
                    outs.append((j, e, None))
                elif code.startswith('PPCAST<', j):
                    k = code.index('() * &', j)
                    outs.append((k + len('() * '), e, text[j + len('PPCAST<'):k - 1]))
            if outs and (best is None or m.start() > best[0]):
                best = (m.start(), m.end() - 1, close, outs)
        if best is None:
            return text
        name_start, open_paren, close, outs = best
        start = postfix_start(code, name_start)
        body = text[start:close + 1]
        wrappers = []
        for slot_start, slot_end, cast in reversed(outs):
            counter += 1
            o = f'_o{counter}'
            slot = text[slot_start:slot_end].strip()
            arg_start = slot_start if cast is None else text.rindex('PPCAST<', 0, slot_start)
            rel_s, rel_e = arg_start - start, slot_end - start
            body = body[:rel_s] + (o if cast is None else f'({cast}){o}') + body[rel_e:]
            wrappers.append((slot, o, 'OUT32_CALL' if cast is None else 'OUT32_CALLP'))
        for slot, o, wrapper in wrappers:
            body = f'{wrapper}({slot}, [&](auto {o}) {{ return {body}; }})'
        text = text[:start] + body + text[close + 1:]


if __name__ == '__main__':
    import sys
    print(ptr32_members(open(sys.argv[1], encoding='latin-1').read()))
