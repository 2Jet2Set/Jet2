"""lobbylist.py: the list of public games (Multiplayer > Find a public game). One small program somebody runs where
the internet can reach it; the games' own traffic never passes through it.

    python tools/lobbylist.py --port 52280            # then, in jsrf.ini:  lobby=http://that.machine:52280

A game that is hosted as public tells the list its invitation code, how many players it has and its name, every few
seconds; a listing not heard of for 30 seconds is gone. A player who wants in leaves a knock (their own address, as
a reply code) which the host is handed with its next announcement, so that both sides send to each other and the
routers between them let them through. Nothing else is kept, and nothing is written to disk.

    POST /host    "code<TAB>players<TAB>name"     ->  "ok", then one knock (a reply code) a line
    POST /unhost  "code"
    POST /knock   "code<TAB>reply code"
    GET  /list                                    ->  "code<TAB>players<TAB>most<TAB>name" a line

What it refuses: a code or reply whose internet address is not the sender's own (nobody lists or knocks for someone
else's address), names that are not plain text, more than one game an address, more than a request a second from an
address, more than 300 games. Behind a reverse proxy, --forwarded takes the sender from X-Forwarded-For.
"""
import argparse, socket, struct, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ALPHABET = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'
INVITATION, REPLY = 22, 14
MOST_PLAYERS, MOST_GAMES, GONE_AFTER, KNOCK_FOR = 8, 300, 30, 30

games = {}        # sender's address -> {'code', 'players', 'name', 'at', 'knocks': {reply: time}}
last = {}         # sender's address -> the time of its last request
lock = threading.Lock()
args = None


def decode(text, size):
    """The bytes of a code, or None: the game's own letters, its check byte right."""
    bits = count = 0
    out = bytearray()
    for c in text.upper():
        if c == '-':
            continue
        at = ALPHABET.find(c)
        if at < 0:
            return None
        bits = (bits << 5 | at) & 0xFFFFFFFF
        count += 5
        if count >= 8:
            out.append(bits >> (count - 8) & 255)
            count -= 8
        if len(out) > size:
            return None
    if len(out) != size:
        return None
    h = 2166136261
    for b in out[:-1]:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return bytes(out) if (h ^ h >> 8 ^ h >> 16 ^ h >> 24) & 255 == out[-1] else None


def public_address(data):
    """The internet address a code carries (after its first letter)."""
    return socket.inet_ntoa(data[1:5])


def clean_name(name):
    name = ''.join(c for c in name if ' ' <= c <= '~' and c != '$')[:24].strip()
    return name or 'JSRF'


class Handler(BaseHTTPRequestHandler):
    server_version = 'Jet2PC-list'
    protocol_version = 'HTTP/1.0'

    def log_message(self, *a):
        pass

    def sender(self):
        if args.forwarded and self.headers.get('X-Forwarded-For'):
            return self.headers['X-Forwarded-For'].split(',')[-1].strip()
        return self.client_address[0]

    def answer(self, status, text=''):
        body = text.encode('ascii', 'replace')
        self.send_response(status)
        self.send_header('Content-Type', 'text/plain')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def hurried(self, who):
        now = time.time()
        with lock:
            if len(last) > 20000:
                last.clear()
            if now - last.get(who, 0) < 1 and not args.unhurried:
                return True
            last[who] = now
        return False

    def do_GET(self):
        who = self.sender()
        if self.path != '/list':
            return self.answer(404)
        if self.hurried(who):
            return self.answer(429)
        now = time.time()
        with lock:
            for key in [k for k, g in games.items() if now - g['at'] > GONE_AFTER]:
                del games[key]
            lines = [f"{g['code']}\t{g['players']}\t{MOST_PLAYERS}\t{g['name']}" for g in games.values()]
        self.answer(200, '\n'.join(lines[:100]) + '\n')

    def do_POST(self):
        who = self.sender()
        try:
            length = int(self.headers.get('Content-Length', '0'))
        except ValueError:
            length = -1
        if length < 0 or length > 400:
            return self.answer(400)
        if self.hurried(who):
            return self.answer(429)
        fields = self.rfile.read(length).decode('ascii', 'replace').strip().split('\t')
        code = decode(fields[0], INVITATION) if fields else None
        if not code or code[0:1] != b'I':
            return self.answer(400, 'not a code')
        now = time.time()
        if self.path == '/host':
            if public_address(code) != who and not args.anyone:
                return self.answer(403, 'the code is not of your address')
            try:
                players = max(1, min(MOST_PLAYERS, int(fields[1])))
            except (IndexError, ValueError):
                players = 1
            with lock:
                if who not in games and len(games) >= MOST_GAMES:
                    return self.answer(503, 'full')
                game = games.get(who)
                if not game or game['code'] != fields[0]:
                    game = games[who] = {'code': fields[0], 'knocks': {}}
                game.update(players=players, name=clean_name(fields[2] if len(fields) > 2 else ''), at=now)
                knocks = [k for k, at in game['knocks'].items() if now - at < KNOCK_FOR]
                game['knocks'] = {k: game['knocks'][k] for k in knocks}
            return self.answer(200, 'ok\n' + ''.join(k + '\n' for k in knocks[:16]))
        if self.path == '/unhost':
            with lock:
                if who in games and games[who]['code'] == fields[0]:
                    del games[who]
            return self.answer(200, 'ok\n')
        if self.path == '/knock':
            reply = decode(fields[1], REPLY) if len(fields) > 1 else None
            if not reply or reply[0:1] != b'R':
                return self.answer(400, 'not a reply code')
            if public_address(reply) != who and not args.anyone:
                return self.answer(403, 'the reply is not of your address')
            with lock:
                for game in games.values():
                    if game['code'] == fields[0] and len(game['knocks']) < 16:
                        game['knocks'][fields[1]] = now
            return self.answer(200, 'ok\n')
        self.answer(404)


def main():
    global args
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--port', type=int, default=52280)
    ap.add_argument('--bind', default='0.0.0.0')
    ap.add_argument('--forwarded', action='store_true', help='behind a reverse proxy: the sender is X-Forwarded-For')
    ap.add_argument('--anyone', action='store_true', help="a test's: codes of any address are taken")
    ap.add_argument('--unhurried', action='store_true', help="a test's: no limit of a request a second")
    args = ap.parse_args()
    server = ThreadingHTTPServer((args.bind, args.port), Handler)
    print(f'the list of public games, on port {args.port}', flush=True)
    server.serve_forever()


if __name__ == '__main__':
    main()
