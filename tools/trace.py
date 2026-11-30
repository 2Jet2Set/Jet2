"""trace.py EXE PATTERN... : runs the (32-bit) executable under the debugger and prints each call of a symbol of its map
whose decorated name contains a pattern, and what the call returned (eax)."""
import ctypes as c, ctypes.wintypes as w, re, struct, sys, time
from pathlib import Path
k = c.windll.kernel32
exe = Path(sys.argv[1]).resolve()
patterns = sys.argv[2:]
text = exe.with_suffix('.map').read_text(errors='replace')
preferred = int(re.search(r'Preferred load address is ([0-9a-f]+)', text).group(1), 16)
wanted = {}
for line in text.splitlines():
    p = line.split()
    if len(p) > 3 and re.fullmatch('[0-9a-f]{8}', p[2]) and ' f ' in line and any(s in p[1] for s in patterns):
        wanted.setdefault(int(p[2], 16) - preferred, p[1])

class SI(c.Structure):
    _fields_ = [('cb', w.DWORD), ('r', c.c_byte * 100)]
class PI(c.Structure):
    _fields_ = [('hProcess', w.HANDLE), ('hThread', w.HANDLE), ('pid', w.DWORD), ('tid', w.DWORD)]
class CONTEXT(c.Structure):
    _fields_ = [('ContextFlags', w.DWORD), ('Dr', w.DWORD * 6), ('Float', c.c_byte * 112), ('SegGs', w.DWORD),
                ('SegFs', w.DWORD), ('SegEs', w.DWORD), ('SegDs', w.DWORD), ('Edi', w.DWORD), ('Esi', w.DWORD),
                ('Ebx', w.DWORD), ('Edx', w.DWORD), ('Ecx', w.DWORD), ('Eax', w.DWORD), ('Ebp', w.DWORD),
                ('Eip', w.DWORD), ('SegCs', w.DWORD), ('EFlags', w.DWORD), ('Esp', w.DWORD), ('SegSs', w.DWORD),
                ('Ext', c.c_byte * 512)]
si, pi = SI(), PI()
si.cb = c.sizeof(si)
k.CreateProcessW(str(exe), None, None, None, False, 2, None, str(exe.parent), c.byref(si), c.byref(pi))
event = (c.c_byte * 256)()
saved, threads, returns = {}, {}, {}
base = None
def read(a, n):
    b = (c.c_char * n)(); k.ReadProcessMemory(pi.hProcess, c.c_void_p(a), b, n, None); return b.raw
def write(a, d):
    k.WriteProcessMemory(pi.hProcess, c.c_void_p(a), d, len(d), None); k.FlushInstructionCache(pi.hProcess, c.c_void_p(a), len(d))
def arm(a):
    if a not in saved:
        saved[a] = read(a, 1); write(a, b'\xcc')
stepping = {}
start, count = time.time(), 0
while time.time() - start < 20 and count < 400:
    if not k.WaitForDebugEvent(c.byref(event), 500):
        continue
    raw = bytes(event)
    code, pid, tid = struct.unpack_from('<III', raw)
    off = 16 if c.sizeof(c.c_void_p) == 8 else 12
    status = 0x00010002
    if code == 3:
        hfile, hproc, hthread, imagebase = struct.unpack_from('<QQQQ', raw, off)
        base = imagebase; threads[tid] = hthread
        for rva in wanted:
            arm(base + rva)
    elif code == 2:
        threads[tid] = struct.unpack_from('<Q', raw, off)[0]
    elif code == 1:
        exc = struct.unpack_from('<I', raw, off)[0]
        address = struct.unpack_from('<Q', raw, off + 16)[0]
        ctx = CONTEXT(); ctx.ContextFlags = 0x10007
        k.Wow64GetThreadContext(c.c_void_p(threads[tid]), c.byref(ctx))
        if exc in (0x80000003, 0x4000001F) and address in saved:
            write(address, saved.pop(address))
            ctx.Eip = address
            if base and address - base in wanted:
                ret = struct.unpack('<I', read(ctx.Esp, 4))[0]
                args = struct.unpack('<4I', read(ctx.Esp + 4, 16))
                print('call %s(%x, %x, %x, %x) ecx=%x' % ((wanted[address - base],) + args + (ctx.Ecx,)))
                returns.setdefault(ret, []).append(wanted[address - base]); arm(ret); count += 1
            if address in returns:
                print('   -> %s returned %08x' % (returns[address].pop(), ctx.Eax))
                if not returns[address]: del returns[address]
            ctx.EFlags |= 0x100; stepping[tid] = address
            k.Wow64SetThreadContext(c.c_void_p(threads[tid]), c.byref(ctx))
        elif exc in (0x80000004, 0x4000001E) and tid in stepping:
            a = stepping.pop(tid)
            if (base and a - base in wanted) or a in returns: arm(a)
        elif exc in (0x80000003, 0x4000001F):
            pass
        else:
            status = 0x80010001
            if exc == 0xC0000005:
                print('access violation at', hex(address)); break
    elif code == 5:
        print('process exited'); break
    k.ContinueDebugEvent(pid, tid, status)
k.TerminateProcess(pi.hProcess, 0)
