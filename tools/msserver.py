#!/usr/bin/env python3
# Minimal Homeland master-server ("MS", njzbnpup.chunsoft.co.jp:12417) stub.
#
# A test tool for the decomp's reading of the protocol. For a full server
# (accounts, a world database, the firewall check) see DOL-Translations/
# HomeLandServer (GPL-3.0; docs/NETWORK.md lists the facts taken from it).
#
# Implements the wire protocol documented in docs/NETWORK.md:
#   TCP stream of frames: u16 length (big-endian) + body
#   body: u16 outer id + data
#     0x34  C->S  hello,   Blowfish(handshake key)
#     0x35  S->C  reply,   Blowfish(handshake key)
#     0x36  C->S  confirm, Blowfish(handshake key)
#     0x30  both  data,    Blowfish(client key) C->S / Blowfish(session key) S->C
#   decrypted data packet: u16 checksum | u32 seq | u16 len | payload
#   payload 0x31 + key bytes: rekey; later packets use the new key, with the
#   sequence starting again (mpsClientCipherManager::EndSend, SetRecvKey)
#   payload: u16 message id + fields (big-endian)
#
# The Blowfish variant uses the standard pi-derived tables with every byte
# incremented by one, ECB with each 32-bit half byte-swapped. The tables are
# computed here, so no game data is needed.
#
# Message handling is a best guess from the client and host code (field
# meanings in docs/NETWORK.md); everything received is logged decoded and in
# hex so the remaining fields can be filled in from real traffic.
#
# usage:
#   python3 tools/msserver.py [--host 0.0.0.0] [--port 12417] [--worlds worlds.json]
#   python3 tools/msserver.py --selftest
import argparse, asyncio, json, os, random, socket, struct, sys, time

HANDSHAKE_KEY = b'abcdefgh'
KEY_LEN = 16
PORT = 12417
WORLD_PORT = 9003

# ---------------------------------------------------------------- cipher


def _pi_words(n):
    bits = n * 32 + 64

    def arctan_inv(x):
        s = t = (1 << bits) // x
        x2, k, sign = x * x, 1, -1
        while t:
            t //= x2
            s += sign * (t // (2 * k + 1))
            sign, k = -sign, k + 1
        return s

    frac = 4 * (4 * arctan_inv(5) - arctan_inv(239)) - (3 << bits)
    return [(frac >> (bits - 32 * (i + 1))) & 0xFFFFFFFF for i in range(n)]


def _plus_one(w):
    return int.from_bytes(bytes((b + 1) & 0xFF for b in w.to_bytes(4, 'big')), 'big')


_TABLES = [_plus_one(w) for w in _pi_words(18 + 1024)]
assert _TABLES[0] == 0x25406B89


class Blowfish:
    def __init__(self, key):
        self.P = list(_TABLES[:18])
        self.S = [list(_TABLES[18 + 256 * i:18 + 256 * (i + 1)]) for i in range(4)]
        for i in range(18):
            w = 0
            for k in range(4):
                w = (w << 8) | key[(4 * i + k) % len(key)]
            self.P[i] ^= w
        l = r = 0
        for i in range(0, 18, 2):
            l, r = self._enc(l, r)
            self.P[i], self.P[i + 1] = l, r
        for s in self.S:
            for i in range(0, 256, 2):
                l, r = self._enc(l, r)
                s[i], s[i + 1] = l, r

    def _f(self, x):
        S = self.S
        return (((S[0][x >> 24] + S[1][(x >> 16) & 0xFF]) & 0xFFFFFFFF) ^ S[2][(x >> 8) & 0xFF]) + S[3][x & 0xFF] & 0xFFFFFFFF

    def _enc(self, l, r):
        P = self.P
        for i in range(16):
            l ^= P[i]
            r ^= self._f(l)
            l, r = r, l
        l, r = r, l
        r ^= P[16]
        l ^= P[17]
        return l, r

    def _dec(self, l, r):
        P = self.P
        for i in range(17, 1, -1):
            l ^= P[i]
            r ^= self._f(l)
            l, r = r, l
        l, r = r, l
        r ^= P[1]
        l ^= P[0]
        return l, r

    def _run(self, data, fn):
        out = bytearray()
        for i in range(0, len(data), 8):
            l, r = struct.unpack('<II', data[i:i + 8])
            l, r = fn(l, r)
            out += struct.pack('<II', l, r)
        return bytes(out)

    def encrypt(self, data):
        data = bytes(data) + b'\0' * (-len(data) % 8)
        return self._run(data, self._enc)

    def decrypt(self, data):
        if len(data) % 8:
            raise ValueError('ciphertext not a multiple of 8')
        return self._run(data, self._dec)


def checksum(data):
    acc = 0
    n4 = len(data) & ~3
    for i in range(0, n4, 4):
        acc ^= int.from_bytes(data[i:i + 4], 'big')
    for b in data[n4:]:
        acc ^= b << 24
    f = (acc >> 16) ^ (acc & 0xFFFF)
    return ((f & 0xFF) << 8) | (f >> 8)


def seal(body):
    """Prefix the checksum to a packet body (the bytes after the checksum)."""
    return struct.pack('>H', checksum(body)) + body


def unseal(plain, body_len):
    body = plain[2:2 + body_len]
    if len(body) != body_len or struct.unpack('>H', plain[:2])[0] != checksum(body):
        raise ValueError('bad checksum')
    return body

# ---------------------------------------------------------------- messages


class Writer:
    def __init__(self, msg_id):
        self.b = bytearray(struct.pack('>H', msg_id))

    def s8(self, v): self.b += struct.pack('>b', v); return self
    def u8(self, v): self.b += struct.pack('>B', v); return self
    def s16(self, v): self.b += struct.pack('>h', v); return self
    def u16(self, v): self.b += struct.pack('>H', v); return self
    def s32(self, v): self.b += struct.pack('>i', v); return self
    def u32(self, v): self.b += struct.pack('>I', v); return self
    def data(self, v): self.b += bytes(v); return self

    def string(self, v):
        # master-server strings: s32 length, then the NUL-terminated bytes
        raw = v.encode('shift_jis') if isinstance(v, str) else bytes(v)
        self.b += struct.pack('>i', len(raw) + 1) + raw + b'\0'
        return self


class Reader:
    def __init__(self, b):
        self.b, self.i = b, 0

    def _take(self, fmt):
        v = struct.unpack_from(fmt, self.b, self.i)[0]
        self.i += struct.calcsize(fmt)
        return v

    def s8(self): return self._take('>b')
    def u8(self): return self._take('>B')
    def s16(self): return self._take('>h')
    def u16(self): return self._take('>H')
    def s32(self): return self._take('>i')
    def u32(self): return self._take('>I')

    def data(self, n):
        v = self.b[self.i:self.i + n]
        self.i += n
        return v

    def cstr(self):
        # strings written by the GameCube: NUL-terminated, no length
        j = self.b.index(0, self.i) if 0 in self.b[self.i:] else len(self.b)
        v = self.b[self.i:j]
        self.i = j + 1
        return v.decode('shift_jis', 'replace')

    def rest(self):
        return self.b[self.i:]


def ip_str(v):
    return socket.inet_ntoa(struct.pack('>I', v))

# ---------------------------------------------------------------- session


class Session:
    """Server side of one mps connection."""

    def __init__(self, send_frame, log):
        self.send_frame = send_frame
        self.log = log
        self.hs = Blowfish(HANDSHAKE_KEY)
        self.client = None      # decrypts client data (client key)
        self.server = None      # encrypts our data (session key)
        self.session_key = None
        self.client_key = None
        self.out_seq = random.randint(1, 0x10000)
        self.in_seq = None
        self.ready = False

    def on_frame(self, body):
        if len(body) < 2:
            self.log(f'short frame {body.hex()}')
            return []
        oid = struct.unpack('>H', body[:2])[0]
        data = body[2:]
        if oid == 0x34:
            self._hello(data)
        elif oid == 0x36:
            self._confirm(data)
        elif oid == 0x30:
            payload = self._data(data)
            return [payload] if payload is not None else []
        else:
            self.log(f'outer id 0x{oid:04X} ignored: {data.hex()}')
        return []

    def _hello(self, data):
        p = self.hs.decrypt(data)
        n = struct.unpack('>H', p[2:4])[0]
        body = unseal(p, 2 + n + 4)
        self.client_key = body[2:2 + n]
        seq = struct.unpack('>I', body[2 + n:6 + n])[0]
        self.client = Blowfish(self.client_key)
        self.session_key = os.urandom(KEY_LEN)
        self.server = Blowfish(self.session_key)
        self.log(f'hello: client key {self.client_key.hex()} seq {seq}')
        reply = (struct.pack('>H', n) + self.client_key + struct.pack('>H', KEY_LEN)
                 + self.session_key + struct.pack('>I', self.out_seq))
        self.send_frame(struct.pack('>H', 0x35) + self.hs.encrypt(seal(reply)))

    def _confirm(self, data):
        p = self.hs.decrypt(data)
        n = struct.unpack('>H', p[2:4])[0]
        body = unseal(p, 2 + n)
        ok = body[2:2 + n] == self.session_key
        self.log(f'confirm: session key {"ok" if ok else "MISMATCH"}')
        self.ready = ok

    def _data(self, data):
        p = self.client.decrypt(data)
        seq, n = struct.unpack('>IH', p[2:8])
        body = unseal(p, 6 + n)
        if self.in_seq is not None and seq <= self.in_seq:
            raise ValueError(f'replayed seq {seq}')
        self.in_seq = seq
        payload = body[6:6 + n]
        if payload[:2] == b'\x00\x31':
            # The client's send sequence passed 0x80000000: take its new key.
            self.client = Blowfish(payload[2:])
            self.in_seq = 0
            self.log(f'rekey: client key {payload[2:].hex()}')
            return None
        return payload

    def send(self, payload):
        body = struct.pack('>IH', self.out_seq, len(payload)) + bytes(payload)
        self.out_seq += 1
        self.send_frame(struct.pack('>H', 0x30) + self.server.encrypt(seal(body)))

# ---------------------------------------------------------------- lobby


class Lobby:
    def __init__(self, worlds_path=None):
        self.worlds = {}        # id -> dict
        self.next_id = 1
        if worlds_path:
            for w in json.load(open(worlds_path, encoding='utf-8')):
                self.add(w)

    def add(self, w):
        w = dict(w)
        if isinstance(w.get('ip'), str):
            w['ip'] = struct.unpack('>I', socket.inet_aton(w['ip']))[0]
        w.setdefault('id', self.next_id)
        self.next_id = max(self.next_id, w['id'] + 1)
        self.worlds[w['id']] = w
        return w

    def entry(self, w):
        m = Writer(0x2003)
        m.s32(w['id']).u32(w['ip']).string(w.get('name', ''))
        m.u16(w.get('token', 0)).s16(w.get('location', 5000)).s32(w.get('minutes', 0))
        m.string(w.get('password', '') or '0').string(w.get('comment', ''))
        m.s8(w.get('connected', 0)).s8(w.get('registered', 0)).s32(w.get('guidance', 0))
        m.s8(1 if w.get('repeat') else 0).u16(w.get('latency', 50))
        return bytes(m.b)


def handle(lobby, conn, payload):
    """Return a list of reply payloads for one client message."""
    r = Reader(payload)
    mid = r.u16()
    log = conn.log
    out = []
    if mid == 0x2000:
        acct, blob, role, ver = r.s32(), r.data(16), r.u8(), r.s8()
        conn.role = 'host' if role else 'client'
        log(f'login role={conn.role} acct={acct} data={blob.hex()} ver={ver}')
        # The s8 after the u8 is a status byte. In the host's world-creation
        # sequence (unk_0E1864 fn_4_E2D90) result 0 with status 1 is an error
        # (internal 1049); anything else moves on to wait for 0x2010. In the
        # host's other login path (fn_4_E2044 -> fn_4_E2670) a non-zero status
        # shows the two strings as an announcement. So send 0.
        status = 0
        out.append(Writer(0x2000).s8(0).s32(acct).data(blob).u8(0).s8(status).string('').string('').b)
        if role:
            # After login the host waits up to 10 s (main.dol 0x804D9580) for
            # the master server to send 0x2010 (unk_0E1864 fn_4_E2E34 polls
            # ISocketMS slot 0x24 = "0x2010 received"); otherwise error 1050.
            # It echoes the s32 and u16 back.
            conn.ping_token = random.randint(1, 0x7FFFFFFF)
            out.append(Writer(0x2010).s8(0).s32(conn.ping_token).u16(0).b)
    elif mid == 0x2001:
        cont, ip, name, loc, delay = r.s8(), r.u32(), r.cstr(), r.s16(), r.s8()
        pw, comment, players, guidance, rep, ver = r.cstr(), r.cstr(), r.s8(), r.s32(), r.s8(), r.u8()
        w = lobby.add({'ip': conn.peer_ip, 'claimed_ip': ip_str(ip), 'name': name,
                       'location': loc, 'minutes': -10 * delay, 'password': pw,
                       'comment': comment, 'registered': players, 'guidance': guidance,
                       'repeat': rep, 'token': random.randint(0, 0xFFFF)})
        conn.world = w['id']
        log(f'register world {w["id"]}: {w}')
        out.append(Writer(0x2001).s8(0).b)
    elif mid == 0x2002:
        log(f'world list request: {r.rest().hex()}')
        ws = list(lobby.worlds.values())[:50]
        out.append(Writer(0x2002).s8(0).s8(len(ws)).u32(0).b)
        out += [lobby.entry(w) for w in ws]
    elif mid == 0x2009:
        # "which matching server?": the client stores the u32/u16 and calls
        # SocketBase::ConnectTo(ip, port) with them (unk_089E14 fn_3_8A36C ->
        # fn_3_8A474), then drops this connection. Point it back at ourselves.
        log(f'matching-server request -> {ip_str(conn.local_ip)}:{conn.local_port}')
        out.append(Writer(0x2009).s8(0).u32(conn.local_ip).u16(conn.local_port).b)
    elif mid == 0x2010:
        tok, val = r.s32(), r.u16()
        ok = tok == getattr(conn, 'ping_token', None)
        log(f'0x2010 echo from host: {tok} {val} ({"matches" if ok else "unexpected"}), no reply')
    elif mid == 0x0002:
        # keepalive the host sends when its connection is idle
        # (mpsPlayerServerSystem fn_4_ECD4C); answer in kind
        out.append(Writer(0x0002).b)
    elif mid == 0x7000:
        # mps-level message sent before some requests: u16 len + data, twice.
        # The client ignores 0x7001/0x701D, so no reply is sent.
        n1 = r.u16(); d1 = r.data(n1); n2 = r.u16(); d2 = r.data(n2)
        log(f'0x7000 blobs: {d1.hex()} / {d2.hex()} (no reply)')
    elif mid == 0x2006:
        wid, token = r.s32(), r.u16()
        w = lobby.worlds.get(wid)
        log(f'join world {wid} token {token}: {"found" if w else "unknown"}')
        if w:
            out.append(Writer(0x2006).s8(0).u32(w['ip']).u32(WORLD_PORT).b)
        else:
            out.append(Writer(0x2006).s8(1).u32(0).u32(0).b)
    else:
        log(f'message 0x{mid:04X} (no handler, replying s8 0): {r.rest().hex()}')
        out.append(Writer(mid).s8(0).b)
    return [bytes(o) for o in out]


class Conn:
    def __init__(self, lobby, reader, writer):
        self.lobby, self.reader, self.writer = lobby, reader, writer
        peer = writer.get_extra_info('peername') or ('?', 0)
        self.name = f'{peer[0]}:{peer[1]}'
        try:
            self.peer_ip = struct.unpack('>I', socket.inet_aton(peer[0]))[0]
        except OSError:
            self.peer_ip = 0
        self.peer_port = peer[1]
        local = writer.get_extra_info('sockname') or ('0.0.0.0', PORT)
        self.local_ip = struct.unpack('>I', socket.inet_aton(local[0]))[0]
        self.local_port = local[1]
        self.role = '?'
        self.world = None
        self.session = Session(self.send_frame, self.log)

    def log(self, msg):
        print(f'[{time.strftime("%H:%M:%S")} {self.name}] {msg}', flush=True)

    def send_frame(self, body):
        self.writer.write(struct.pack('>H', len(body)) + body)

    async def run(self):
        self.log('connected')
        try:
            while True:
                n = struct.unpack('>H', await self.reader.readexactly(2))[0]
                body = await self.reader.readexactly(n)
                for payload in self.session.on_frame(body):
                    self.log(f'recv {payload.hex()}')
                    for reply in handle(self.lobby, self, payload):
                        self.log(f'send {reply.hex()}')
                        self.session.send(reply)
                await self.writer.drain()
        except asyncio.IncompleteReadError:
            pass
        except Exception as e:
            self.log(f'error: {e!r}')
        finally:
            if self.world is not None:
                self.lobby.worlds.pop(self.world, None)
                self.log(f'world {self.world} removed')
            self.writer.close()
            self.log('closed')

# ---------------------------------------------------------------- self-test


def selftest():
    # Blowfish round trip and key schedule sanity
    bf = Blowfish(b'abcdefgh')
    pt = bytes(range(16))
    assert bf.decrypt(bf.encrypt(pt)) == pt
    # Emulate the client side of the handshake and one request.
    lobby = Lobby()
    lobby.add({'ip': 0x0A000002, 'name': 'test', 'comment': 'hello', 'registered': 3})
    frames = []
    srv = Session(frames.append, lambda m: print('  srv:', m))
    hs = Blowfish(HANDSHAKE_KEY)
    ckey = os.urandom(16)
    hello = struct.pack('>H', 16) + ckey + struct.pack('>I', 1)
    srv.on_frame(struct.pack('>H', 0x34) + hs.encrypt(seal(hello)))
    p = hs.decrypt(frames.pop()[2:])
    n1 = struct.unpack('>H', p[2:4])[0]
    assert p[4:4 + n1] == ckey
    n2 = struct.unpack('>H', p[4 + n1:6 + n1])[0]
    skey = p[6 + n1:6 + n1 + n2]
    seq0 = struct.unpack('>I', p[6 + n1 + n2:10 + n1 + n2])[0]
    unseal(p, 2 + n1 + 2 + n2 + 4)
    srv.on_frame(struct.pack('>H', 0x36) + hs.encrypt(seal(struct.pack('>H', n2) + skey)))
    assert srv.ready
    cbf, sbf = Blowfish(ckey), Blowfish(skey)
    req = Writer(0x2002).s16(0).s8(0).b
    body = struct.pack('>IH', 2, len(req)) + req

    class C:
        peer_ip, peer_port, role, world = 0x7F000001, 1234, '?', None
        local_ip, local_port = 0x7F000001, PORT
        log = staticmethod(lambda m: print('  conn:', m))
    for payload in srv.on_frame(struct.pack('>H', 0x30) + cbf.encrypt(seal(body))):
        for reply in handle(lobby, C, payload):
            srv.send(reply)
    last = seq0 - 1
    for f in frames:
        assert f[:2] == b'\x00\x30'
        p = sbf.decrypt(f[2:])
        seq, n = struct.unpack('>IH', p[2:8])
        unseal(p, 6 + n)
        assert seq > last
        last = seq
        print('  client got', p[8:8 + n].hex())
    # Rekey: 0x31 + a new key under the old one, then the sequence restarts.
    nkey = os.urandom(16)
    rk = struct.pack('>H', 0x31) + nkey
    body = struct.pack('>IH', 3, len(rk)) + rk
    assert srv.on_frame(struct.pack('>H', 0x30) + cbf.encrypt(seal(body))) == []
    body = struct.pack('>IH', 1, len(req)) + req
    assert srv.on_frame(struct.pack('>H', 0x30) + Blowfish(nkey).encrypt(seal(body))) == [req]
    print('selftest ok')


MASTER_HOST = b'njzbnpup.chunsoft.co.jp'


class DnsResponder(asyncio.DatagramProtocol):
    """Answers A queries for the master-server name with a fixed address.

    Every other name gets NXDOMAIN (logged, so we learn what else the game
    looks up)."""

    def __init__(self, answer_ip):
        self.answer = socket.inet_aton(answer_ip)

    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, q, addr):
        try:
            qid, flags, qd = struct.unpack('>HHH', q[:6])
            i, labels = 12, []
            while q[i]:
                labels.append(q[i + 1:i + 1 + q[i]])
                i += 1 + q[i]
            qtype = struct.unpack('>H', q[i + 1:i + 3])[0]
            question = q[12:i + 5]
            name = b'.'.join(labels).lower()
        except (IndexError, struct.error):
            return
        hit = name == MASTER_HOST and qtype == 1
        print(f'[dns] {addr[0]} asks {name.decode(errors="replace")} type {qtype}: '
              f'{"-> " + socket.inet_ntoa(self.answer) if hit else "NXDOMAIN"}', flush=True)
        rflags = 0x8180 if hit else 0x8183
        resp = struct.pack('>HHHHHH', qid, rflags | (flags & 0x0100), 1, 1 if hit else 0, 0, 0) + question
        if hit:
            resp += struct.pack('>HHHIH', 0xC00C, 1, 1, 60, 4) + self.answer
        self.transport.sendto(resp, addr)


async def watch_and_reload():
    """Re-exec the server when this file changes, so fixes take effect
    without a manual restart (open connections are dropped)."""
    path = os.path.abspath(__file__)
    mtime = os.path.getmtime(path)
    while True:
        await asyncio.sleep(1)
        try:
            m = os.path.getmtime(path)
        except OSError:
            continue
        if m != mtime:
            await asyncio.sleep(0.5)    # let the write finish
            try:
                compile(open(path).read(), path, 'exec')
            except SyntaxError as e:
                print(f'[reload] not reloading, syntax error: {e}', flush=True)
                mtime = m
                continue
            print('[reload] msserver.py changed, restarting', flush=True)
            os.execv(sys.executable, [sys.executable, path] + sys.argv[1:])


def lan_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(('192.0.2.1', 9))   # no packet is sent; picks the outgoing interface
        return s.getsockname()[0]
    except OSError:
        return '127.0.0.1'
    finally:
        s.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--host', default='0.0.0.0')
    ap.add_argument('--port', type=int, default=PORT)
    ap.add_argument('--worlds', help='JSON list of fake worlds to advertise')
    ap.add_argument('--dns', nargs='?', const='auto', metavar='IP',
                    help='also run a DNS server on UDP 53 that resolves the master-server '
                         'name to IP (default: this machine\'s LAN address)')
    ap.add_argument('--dns-port', type=int, default=53)
    ap.add_argument('--dns-bind', metavar='IP',
                    help='address for the DNS server to listen on (default: the --dns answer '
                         'address; binding 0.0.0.0 clashes with systemd-resolved on port 53)')
    ap.add_argument('--local-world', metavar='NAME',
                    help='advertise a world hosted on this machine (run tools/psserver.py '
                         'for its port 9003)')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--no-reload', action='store_true',
                    help='do not restart automatically when this script changes')
    args = ap.parse_args()
    if args.selftest:
        selftest()
        return
    lobby = Lobby(args.worlds)
    if args.local_world:
        ip = lan_ip()
        w = lobby.add({'ip': ip, 'name': args.local_world, 'comment': 'tools/psserver.py',
                       'connected': 1, 'registered': 1})
        print(f'local world {w["id"]} "{args.local_world}" at {ip}:{WORLD_PORT}', flush=True)

    async def serve():
        if args.dns:
            ip = lan_ip() if args.dns == 'auto' else args.dns
            await asyncio.get_running_loop().create_datagram_endpoint(
                lambda: DnsResponder(ip), local_addr=(args.dns_bind or ip, args.dns_port))
            print(f'dns on {args.dns_bind or ip}:{args.dns_port}: {MASTER_HOST.decode()} -> {ip}', flush=True)
        server = await asyncio.start_server(
            lambda r, w: Conn(lobby, r, w).run(), args.host, args.port)
        print(f'listening on {args.host}:{args.port}', flush=True)
        if not args.no_reload:
            asyncio.get_running_loop().create_task(watch_and_reload())
        async with server:
            await server.serve_forever()
    asyncio.run(serve())


if __name__ == '__main__':
    main()
