# Network layer notes

What the decompilation has established so far about Homeland's networking.
Each claim cites the source that shows it; anything not yet decompiled is
marked as such. Names in *italics* are placeholders (no RTTI).

## Modules

| Module | Role |
|---|---|
| `client.rel` | Joins a world hosted elsewhere. |
| `server.rel` | Hosts a world on this console (the GameCube is the server). |
| `alone.rel` | Offline play. Links much of the client code with the network parts stubbed. |

## Layers (bottom to top)

1. **Middleware library ("mt"/"mps").** In client it is one unsplit 42 KB
   block (`client/mtStreamOutputBuffer.cpp`, 0xA1D68-0xAC32C), with no static
   initializers to split on. Its RTTI names the classes:
   `mtDynamicMemoryManager`, `mtStaticMemoryManager`, `mtStreamInputBuffer`,
   `mtStreamOutputBuffer`, `mtNetStreamInputBuffer`,
   `mtNetStreamOutputBuffer`, `mtCipherModule`, `mtBlowfishCipherModule`,
   `mpsCipherManager`, `mpsCommunicationModule`, `mpsSendBuffer`,
   `mpsReceiveBuffer` and `mpsPingManager`, plus a DHCP client and MSL
   `basic_string`. The game-side wrapper is `mpsClientCipherManager`
   (`client/mpsClientCipherManager.cpp`). *Neither is decompiled yet; the
   facts below come from reading the assembly.*
2. **Messages (`NetMessage`, placeholder name).** A byte buffer with a
   cursor. Values are big-endian (client writes native order; main.dol's
   `mpsStream` writes byte by byte, high byte first). Strings are
   NUL-terminated. The session API takes 1-based session handles:
   `mpsBeginSend(session)` returns the outgoing message, and
   `mpsEndSend(session)` queues it.
3. **`SocketBase`** (`src/shared/SocketBase.inc`, all three modules). Base of
   the sockets. It formats IPv4 addresses as dotted strings before calling the
   transport's `Connect`. It shows the error dialog (`NetErrorFrame`) after an
   optional delay (`gSocketErrorDelay` = 60 frames; `gSocketRetryWait` = 30
   frames is used by the subclasses), and manages the "please wait" frame. When
   the error dialog is dismissed, the socket's `OnError(0x3EE)` runs.
4. **Client socket `CSocketPS`** and **server sockets `SSocketMS*`.** *Not
   decompiled yet*; `CSocketPS.cpp` is about 32 KB and is expected to hold the
   per-message handlers.
5. **Outgoing message API, *`NetMsg`*** (`src/shared/NetMsg.inc`, alone and
   client):

   ```c
   if (NetMsgBegin(id)) {          // fails if not connected or closing
       NetMsgWriteU32(x); ...      // S8 U8 S16 U16 S32 U32 Float Vec2 Data U16Array
       NetMsgEnd();                // sends
   }
   ```

   `NetMsgBegin` writes the 16-bit message ID as the first field. Raw data
   lengths are 16-bit (`NetMsgWriteData` truncates the size to `u16`).
6. **Large messages, `ManualMsgSender`** (`src/alone/ManualMsgSender.cpp`,
   draft; `src/shared/CManualMsgSender.inc`; `src/{alone,server}/SManualMsgSender.cpp`).
   A message is built in a 4 KiB buffer and then sent:
   - if `size + 4 <= 0x1EC`: one message with the real ID, holding `u32 size` then the data;
   - otherwise: a **head** message containing `u16 realId`, then **chunk**
     messages each holding `u32 len` and up to 0x1E8 bytes, then an empty
     **tail** message.

   | Sender | head | chunk | tail |
   |---|---|---|---|
   | `CManualMsgSender` (client) | 0x100 | 0x101 | 0x102 |
   | `SManualMsgSender` (server) | 0x16B | 0x16C | 0x16D |

   The client's global instance is `gManualMsgSender` (in `NetMsg.cpp`).
7. **Reading large messages, `ManualMsgRecver`** (`src/shared/CManualMsgRecver.inc`,
   `src/{alone,server}/SManualMsgRecver.cpp`): `ReadU16(&out)`,
   `ReadU32(&out)` and `ReadData(out, size)` read fields of the current
   incoming message, from the client's message buffer or the server's stream
   object.

## Encryption

- The cipher is **Blowfish with modified constants**. The P-array and
  S-boxes are stored XOR 0xB2 and decoded on first use. The decoded tables
  are the standard Blowfish constants with **every byte incremented by 1**
  (P[0] = 0x25406B89 instead of 0x243F6A88). A stock Blowfish
  implementation will not interoperate.
- `mpsClientCipherManager` holds an `mpsCipherManager` (+0x4) and three
  `mtBlowfishCipherModule`s (+0x34, +0x48, +0x5C).
- **Handshake key.** `CNetStartupTask` passes `mpsClientCipherManager`'s init
  a config whose key is the main.dol string **"abcdefgh"** (0x800E2E10, 8
  bytes; a second copy at 0x800E2E1C is also passed). It is set on module
  +0x34.
- **Cipher mode.** ECB. The plaintext is zero-padded to a multiple of 8
  bytes, and each 32-bit half of a block is byte-swapped before and after the
  block cipher (the little-endian convention common in PC Blowfish code). The
  key schedule looks standard; byte order inside it is not yet verified.
- **Key storage.** `mtCipherModule` keeps its key XOR 0x17 in memory.
  `SetKey` (vtable 0x10) stores it that way and `GetKey` (0x14) returns the
  plain bytes.
- **Modules** (from `mpsCipherManager`'s init):

  | Field | `mpsClientCipherManager` member | Key |
  |---|---|---|
  | +0x4 handshake | +0x34 | "abcdefgh" |
  | +0x8 client key | +0x5C | 16 bytes chosen by the client (RNG seeded from `OSGetTime`) |
  | +0xC session key | +0x48 | 16 bytes received from the server |

## Packets

All multi-byte fields are big-endian. Every packet starts with a 16-bit
**checksum**: XOR all 32-bit big-endian words of the bytes after the
checksum (each leftover byte when the length is not a multiple of 4 is
XORed into the top byte of the accumulator),
fold to 16 bits (`hi ^ lo`), then byte-swap.

- **Client hello** (`mpsCipherManager` vtable 0xC, `fn_3_A6894`), encrypted
  with the handshake key:
  `u16 checksum | u16 n | n bytes client key | u32 sequence` (the sequence
  starts at 1).
- **Server reply** (handled by vtable 0x14, `fn_3_A5DC4`), decrypted with the
  handshake key:
  `u16 checksum | u16 n1 | n1 bytes (must equal the client key) | u16 n2 |
  n2 bytes session key | u32 sequence`. The session key is set on the
  session-key module.
- **Data packet out** (vtable 0x1C, `fn_3_A588C`), encrypted with the
  **client key**:
  `u16 checksum | u32 sequence | u16 length | length bytes payload`. The
  sequence increments per packet; past 0x80000000 a wrap flag is set.
- **Rekey (payload 0x31).** When the wrap flag is set, the next send
  (`mpsClientCipherManager::EndSend`) follows the data with a packet whose
  payload is `u16 0x31` + 16 random bytes, still under the old key. The
  sender then switches its send key to those bytes and restarts its sequence
  at 1; the receiver (`Receive` -> `SetRecvKey`) installs them as its receive
  key and resets its last accepted sequence to 0. Either side can do this
  (the host's link cipher has the same flag). This is an inner message, not
  an outer frame type; older notes here called it "random filler".
- **Data packet in** (vtable 0x20, `fn_3_A55DC`), decrypted with the
  **session key**, same layout. Packets whose sequence is not greater than
  the last accepted one are dropped (replay protection), as are bad
  checksums and lengths.

The payload is a message as written by `NetMsg` (see above): `u16 id`, then
the fields.

- **Message-ID registry.** The init config also carries a table of 486
  message IDs (client .rodata 0x4A7A0): 0x100-0x102, 0x104, 0x106-0x16E,
  0x171-0x179 and 0x17B-0x2EA. It becomes a bitmap over [min, max]. The
  table includes both senders' large-message IDs, so it lists the valid
  game message IDs; whether the bitmap selects encryption or validity is
  still open.

## Framing

Established from the mps library (client `mtStreamOutputBuffer.cpp` and
`mpsClientCipherManager.cpp`); implemented by `tools/msserver.py`.

- **Transport:** TCP. `fn_3_A7244` sends from the session's send ring and
  `fn_3_A6EFC` receives into its receive ring, at most 0x2000 bytes per call.
- **Frames:** `u16 length` (big-endian) then `length` bytes of body
  (`fn_3_A81F4` writes them, `fn_3_A7DCC` reads them; a length of 0 or above
  the buffer size is an error).
- **Body:** a per-session header of `+0x80` bytes (config field +0x10: 2 for
  the world-host session, 0 for the master-server session), then a
  `u16 outer id`:

  | Outer ID | Direction | Content |
  |---|---|---|
  | 0x34 | client -> server | hello, encrypted with the handshake key |
  | 0x35 | server -> client | handshake reply, handshake key |
  | 0x36 | client -> server | confirm: `u16 checksum, u16 n, n bytes session key`, handshake key |
  | 0x30 | both | encrypted data packet (client key outgoing, session key incoming) |
    | registered game IDs | both | **sent unencrypted**: `mpsEndSend` (`fn_3_A0B54`) skips encryption when the message ID is in the registered-ID bitmap |

  The 0x35 reply's checksum covers `n1, key1, n2, key2, seq`. The client
  checks the echoed key, installs the session key, sets its last accepted
  sequence to `seq - 1`, and answers with 0x36.
- **World-host session, observed (2026-11-17, `tools/psserver.py`):** the
  handshake frames carry no header in either direction. Client -> host game
  messages carry none either: a registered ID arrives as a bare `u16 id` +
  fields (the keepalive is the 2-byte frame `01 08`), others (0x103, 0x105:
  they carry the password) as 0x30 packets with `u16 id` + fields inside.
  Host -> client: the client's receive (`fn_3_A06F4`) skips the 2-byte
  per-session header to read the outer ID, then hands `CSocketPS::OnMessage`
  the frame from its start, which reads the header as the `u16` value and
  then the ID; for 0x30 packets the inner ID is read at the same offset.
- **Which traffic is encrypted:** both sessions have encryption enabled
  (config byte +0x00 = 1, main.dol `0x804D9564` and `0x804D956C`). Only the
  world-host session has the 486-ID table, so in-game messages with those
  IDs travel in plain text. Everything on the master-server session is
  wrapped in 0x30.
- **Keepalive:** the communication module also queues a raw 2-byte body
  (`u16 2`, `fn_3_A6DE4` via `fn_3_ABAB4`) on a timer, outside the cipher.
- **Tables:** the decoded Blowfish tables equal the standard pi-derived
  constants with every byte +1 (mod 256), checked against the client's data;
  `tools/msserver.py` computes them, so it needs no game files.

Master-server reply layouts the stub relies on:

| ID | Reply fields (client handler) |
|---|---|
| 0x2000 | s8 result, s32, data[16], u8, s8 status, s32 len + string, s32 len + string (`7EF4C`; host `fn_4_6F588`). The u8 is stored at `SSocketMS`+0x144 and used x30 (`fn_4_700E0`). Status: in the host's world-creation login (`unk_0E1864` `fn_4_E2D90`) result 0 with status 1 fails with internal error 1049; otherwise (result 0 or 23, i.e. 0x17: "account information OK" in HomeLandServer's codes) the host moves to waiting for 0x2010. In the other login path (`fn_4_E2044` -> `fn_4_E2670`) a non-zero status shows the strings as an announcement. Send 0. |
| 0x2002 | s8 result, s8 world count (stored at +0x19C; 0 completes at once), u32 (`7F288`); then one 0x2003 per world, at most about 50 |
| 0x2006 | s8 result, u32 host IPv4, u32 (`7F568`) |
| 0x2009 | s8 result, u32 IPv4, u16 port (`7F058`): the **matching server** to use. The connect sequence (`unk_089E14` `fn_3_8A36C` -> `fn_3_8A474`) stores them, drops the connection and calls `SocketBase::ConnectTo(ip, port)`. So port 12417 is a directory server that redirects. |
| 0x2010 | master -> host, unprompted: s8, s32, u16. After a host logs in, its connect sequence (`unk_0E1864` `fn_4_E2E34`) waits up to 10 s (main.dol `0x804D9580`) for this, polling `ISocketMS` slot 0x24 (`fn_4_700F0`, "0x2010 received"); without it the host fails with internal error 1050 and world creation returns to the room. The host echoes the s32 and u16 back as 0x2010. |
| 0x7000 | (client -> server, library-level, `fn_3_AC234`) u16 len + data, twice; sent before some requests (4 zero bytes each on first contact). The client ignores 0x7001 and 0x701D, and no reply is needed. |

### Library-level messages

These belong to the network library (the mps layer), not to Homeland, so
the same IDs appear in other games built on it (see "Other games on the
same library" below).

| ID | Direction | Fields | Homeland code |
|---|---|---|---|
| 0x0040 | server -> client | u16 value | `CSocketMS::OnPing` reads it (`mpsReadPing`) and echoes it |
| 0x0041 | client -> server | u16 value (the echo) | `mpsSendPing` (`mpsPing.cpp`) |
| 0x7000 | client -> server | u16 len + data, twice (logon / auth) | `mpsSendAuth`; the host sends it too (`mpsAuth.inc`) |
| 0x7001 | server -> client | logon accepted; .hack//fragment's server sends a u16 player ID | ignored by client and host |
| 0x701C | server -> client | a message relayed from another player (per .hack//fragment) | not handled |
| 0x701D | server -> host | s16 kind, s32 len, text (at most 0x100 bytes) | client ignores it; the host (`SSocketMS::OnNotice`) passes the text to its notice callback, so the master server can send announcements to world hosts |

The master server does not have to ping: the client's only timeout is for a
request whose reply never comes (`CSocketMS`, error 0x41A).

Strings sent by the master server are an s32 length followed by
NUL-terminated bytes. Strings written by the GameCube (`mtNetStream`
slot 0x2C) are NUL-terminated with no length.

## Endpoints

| What | Address | Used by |
|---|---|---|
| Master server (Chunsoft lobby) | `njzbnpup.chunsoft.co.jp`, port **12417** (main.dol 0x800E2D10 / 0x804D9530) | client `unk_089E14.cpp`; server `SModeStateConnectTest.cpp`, `unk_0E1864.cpp` |
| World host (a player's GameCube running `server.rel`) | its IP address, port **9003** (main.dol 0x804D9532) | client `CModeStateLoginServer`, `CModeStateWorldIn`; server `SNetStartupTask` |

The socket class names fit this: `CSocketMS`/`SSocketMS` (Master Server)
and `CSocketPS` (presumably Play Server, the world host). The TCP/IP stack
is ACCESS's AVE-TCP from Nintendo's GameCube Network SDK ("avetcp.a
Ver.1.27"), linked into main.dol, with PPP (modem) support alongside
Ethernet. Its functions are not named yet, but the mps code shuts sockets
down (modes 1 and 2) and checks connection states, so the transport is
**TCP** (see "Framing" below).

## Master-server messages (client side)

From `client/CSocketMS.cpp` (**decompiled, matching**: `src/client/CSocketMS.cpp`;
the request API, reply structs and world-list layout are declared in
`include/game/CSocket.h`). Field meanings beyond the types are partly open. IDs 0x2000-0x201B
are separate from the in-game range. A reply carries the same ID as its
request; `CSocketMS` keeps the outstanding request ID at +0x150 and clears it
when the reply arrives.

| ID | Client sends (`fn_3_...`) | Client receives (handler) |
|---|---|---|
| 0x0040 | - | `7EF04` (ping: echoed as 0x0041) |
| 0x2000 | `7E8D8`: s32, data, u8 (0), s8 | `7EF4C`: s8, u32, data, s8, s8, u32, string, u32, string |
| 0x2002 | `7EDF0`: s16, s8, string, s8 x5 | `7F288`: s8, s8, u32 |
| 0x2003 | - | `7F350`: u32, u32, u32, string, string, u16, s16, u32, u32, string, u32, string, s8, s8, u32, s8, u16; formats an IPv4 address (probably one world-list entry) |
| 0x2005 | `7EBF8`: s8 | `7F13C`: s8 |
| 0x2006 | `7EA90`: s32, u16 | `7F568`: s8, u32, u32; formats an IPv4 address |
| 0x2007 | `7EB3C`: s32, s32, u16 | `7F0E0`: s8 |
| 0x2009 | `7E9DC`: (empty) | `7F058`: s8, u32, u16 |
| 0x2011 | `7EC94`: s32, u8, s32, u8, u8 | `7F1A0`: s8 |
| 0x2012 | `7ED60`: (empty) | `7F1C8`: s8, u8, u32, u8, u8 |
| 0x7001, 0x701D | - | ignored |

`u32` here also covers floats: the read function is the same 4-byte copy.
The leading `s8` in most replies looks like a result code.

## Master-server messages (host side)

From `server/SSocketMS_2.cpp` (server REL, `fn_4_...`). The host talks to
the same master server over the same session layer. It writes through the
virtual `mtNetStreamOutputBuffer` interface rather than the client's
`NetMessage` wrappers, so its field types come from vtable slots:

| Slot | Output | Input |
|---|---|---|
| 0x0C | u8 | u8 |
| 0x10 | u16 | u16 |
| 0x14 | u32 | u32 |
| 0x18 | f32 | s8 |
| 0x1C | f64 | s16 |
| 0x20 | s8 | s32 |
| 0x24 | s16 | f32 |
| 0x28 | s32 | f64 |
| 0x2C | string | string |

`fn_4_EFD3C` writes raw data. A send is `fn_4_F60FC` (reset), then the ID
stored at +4, then `fn_4_F61C0` (open stream), the fields, and `fn_4_F616C`
(close). It sets the pending ID at `SSocketMS`+0x18 and the send time
(`OSGetTime`) at +0x20, the same scheme as the client. Incoming messages
are dispatched by `fn_4_6E188`; IDs it doesn't list are dropped.

| ID | Host sends | Host receives (handler) |
|---|---|---|
| 0x2000 | `6E76C`: s32, data[16], u8 = **1**, s8 | `6F588`: s8, s32, s8, s8, s32, s32 |
| 0x2001 | `6EE58`: see below | `6FC28`: s8 |
| 0x2004 | `6F160`: s8, s8 | `6FD08`: s8 |
| 0x2005 | `6EBA8`: s8 | `6FA88`: s8 |
| 0x2006 | `6E994`: s32, s16 | `6F908`: s8, u32, u32; formats an IPv4 address |
| 0x2007 | `6EA9C`: s32, s32, s16 | `6FA18`: s8 |
| 0x2008 | `6F250`: (empty) | `6FD78`: s8, s8, s32 |
| 0x2009 | `6E8C0`: (empty) | `6F854`: s8, u32, u16 |
| 0x200F | `6F050`: s32, s8, s8 | `6FC98`: s8 |
| 0x2010 | `6F740`: s32, u16 (only as the answer below) | `6F740`: s8, s32, u16, then immediately sends 0x2010 back with the s32 and u16 |
| 0x2011 | `6EC78`: s32, u8, s32, u8, u8 | `6FAF8`: s8 |
| 0x2012 | `6EDB0`: (empty) | `6FB2C`: s8, u8, s32, u8, u8 |
| 0x2013 | - | `6FEF4`: s8, s32 |
| 0x2014 | `6F3E0`: u32 | `6FE84`: s8 |
| 0x2015 | `6F2EC`: s8, s32 | `6FF80`: s8 |
| 0x2016 | - | `70070`: s8 |
| 0x201B | `6F4D8`: string | `6F9E4`: s8 |
| 0x701D | - | `6FFB4`: s16 kind, s32 len + text: a notice for the host (see library-level messages) |
| 0x7001, other | - | ignored |

What this shows about the protocol:

- **Login (0x2000) is shared.** The host and the client send the same
  layout. The u8 after the 16-byte data block is 0 from a client and 1 from
  a host, so it marks the role. The last s8 comes from main.dol
  `fn_800214EC`, which returns 6 or 2 depending on a byte set at boot
  (`lbl_804D6D59`); probably a version or region code.
- **Some messages are common to both roles:** 0x2005, 0x2006, 0x2007,
  0x2009, 0x2011 and 0x2012 have the same request layouts on the host and
  the client.
- **Only the client uses** 0x2002 and 0x2003 (the world list).
- **Only the host uses** 0x2001 (world registration), 0x2004, 0x2008,
  0x200F, 0x2010 and 0x2013-0x201B.
- **0x2010 is the only exchange the master server starts.** The host echoes
  the s32 and u16 back without setting a pending ID. It looks like a
  keepalive or a "player is joining" notice; it is the one message a
  replacement master server must send unprompted.

### 0x2001: world registration

The host sends this when it creates a world (`SModeStateServerWorldCreate`)
or resumes one (`SModeStateWorldContinue`). The settings come from the
world-creation menu (`MenuWorldCreateStrategy`), which stores them in a
0x80-byte world record at main.dol `0x8017C690`:

| Offset | Type | Menu item | Meaning |
|---|---|---|---|
| +0x00 | s16 | しょざいち (location) | where the host's GameCube is: index into a 2942-entry town table (`fn_4_E0308`), which maps to one of 49 prefecture names (`fn_4_E02A0`, `fn_4_E0340`); 5000 = unset |
| +0x02 | char[0x11] | あいことば (password) | up to 8 characters; empty means none. "Only people who know this password can enter your Homeland." |
| +0x13 | char[0x65] | コメント (comment) | up to 50 characters; "your Homeland's self-introduction" |
| +0x78 | s32 | スタート (start) | delay before adventures can begin: 0 = right away, 1-6 = 10-60 minutes |
| +0x7C | u8 | くりかえし (repeat) | when the adventure ends, immediately create a new Homeland and start again (なし/あり = no/yes) |

Message fields:

| # | Type | Value |
|---|---|---|
| 1 | s8 | 0 = new world, 1 = continued world |
| 2 | u32 | the host's own IPv4 address (mps global `lbl_4_bss_BD8A8`, also formatted as `a.b.c.d` by `fn_4_F40DC`) |
| 3 | string | host player name (main.dol `0x8017CCD0`, 16 bytes; shown as なまえ on the world-status screen; the default is built from "ホームランド") |
| 4 | s16 | location (+0x00) |
| 5 | s8 | start delay (+0x78) |
| 6 | string | password (+0x02), sent to the master server in clear inside the session cipher |
| 7 | string | comment (+0x13) |
| 8 | s8 | registered player count (`fn_4_145F4` counts every player entry; `fn_4_14688` counts only connected ones, and the status screen shows connected/registered) |
| 9 | s32 | main.dol `0x804D6DB8`, shown as みちびきすう ("guidance count") on the world-status screen |
| 10 | s8 | repeat flag (+0x7C != 0) |
| 11 | u8 | `fn_800214EC` (same byte as in login) |

Field 2 being the host's own address suggests the master server hands that
address to clients as-is, which would break behind NAT; a replacement
server should substitute the address it sees the connection come from.

### 0x2003: world-list entry (client side)

`fn_3_7F350` (client `CSocketMS.cpp`) reads one entry per 0x2003 message
into a 0xA0-byte slot (`CSocketMS`+0x1A4 + i * 0xA0). When the count at
+0x20E8 reaches the expected total (+0x19C, presumably from the 0x2002
reply), it calls a completion callback and clears the list. Each string is
preceded by an s32 length that the client range-checks (it hangs if the
length is too large), followed by NUL-terminated bytes.

| Slot offset | Wire | Meaning (from `CModeStateSelectWorld` drawing code, `fn_3_5F828`) |
|---|---|---|
| +0x00 | s32 | world or entry ID |
| +0x04 | u32 | host IPv4 address (formatted `%d.%d.%d.%d`) |
| +0x08 | s32 len (max 13) + string | host player name (drawn as the row title) |
| +0x16 | u16 | join token: not drawn, sent back with the world ID in the 0x2006 join request |
| +0x18 | s16 | location (drawn via `fn_3_847AC`, the town-name lookup) |
| +0x1C | s32 | minutes since the adventure started; negative = starts in that many minutes ("かいし%2d分まえ", otherwise "%2d：%2dけいか") |
| +0x20 | s32 len (max 0x11) + string | password; "0" is stored as empty. A non-empty password shows a lock icon and makes the client ask for it (8 characters) before joining. |
| +0x31 | s32 len (max 0x101) + string | comment (shown for the highlighted world, 0x33 bytes per line) |
| +0x96 | s8 | players, first number of "%2d／%2d人" |
| +0x97 | s8 | players, second number; the client refuses to join when it is >= 35 ("this Homeland is full") |
| +0x98 | s32 | guidance count, "みちびきすう%5d人" |
| +0x9C | s8, stored as (value == 1) | repeat flag (draws an icon) |
| +0x9E | u16 | host latency in ms. `fn_3_8BC50` takes the larger of this and the client's own value (`+0x1F4C` of the list state) and `fn_3_8BC88` picks a signal icon: < 200, < 500, < 1000, worse |

Mapping to 0x2001: +0x96/+0x97 are probably connected/registered counts
(the host's own status screen shows connected/registered, and registration
only sends the registered count, so the master server must count
connections itself or get them later). The latency most likely comes from
the 0x2010 echo, which lets the master server time a round trip to the
host.

The password reaches every client in the world list, so the check happens
on the client or the host, not on the master server.

### HomeLandServer's message names

HomeLandServer (see "History of online play") names every master-server
message. The names are its authors', not Chunsoft's: they come from
watching traffic, not from symbols. They are listed here as meanings only.
Its field layouts match the decomp's tables above, field for field, except
where noted below.

| ID | HomeLandServer name | Meaning, and what it adds |
|---|---|---|
| 0x2000 | AccountInfo | login. The reply's u8 after the 16-byte key is a "heartbeat mode" (it sends 0xFF), and the s8 is a message type (it sends 2) for the two strings, which are shown to the player. Retail discs expect result 0x17 (account info OK); test discs expect 0. New accounts get an ID from 1,000,000,000 up, shown to the player as letters (digit d -> letter A + d, skipping I) |
| 0x2001 | HomeLandCreate | world registration. The server then tries a TCP connection back to the host on port 9003 and answers 0x08 if it fails. After the reply it also sends 0x2016 with value 1 |
| 0x2002 / 0x2003 | HomeLandSearch / SearchResult | search request: u16 location, u8 distance, name, u8 players, u8 time, u8 has-password, u8 order, u8 version. Reply: s8 result, u8 count sent (at most 50), u32 total matches. Their entry layout is the decomp's 0x2003 table (their +0x9C is "is most recent"; the decomp's drawing code shows it as the repeat icon) |
| 0x2004 | HomeLandUpdateUserCnt | u8 registered players, u8 max players |
| 0x2005 | HomeLandDestroy | the host removes its world |
| 0x2006 | HomeLandGetIp | join: u32 world ID, u16 (the decomp's join token; HomeLandServer ignores it). Reply s8 result + u32 host address. **It sends no second u32**, but the client and host both read one (`7F568`, `6F908`) |
| 0x2007 | HomeLandMascotWithdraw | take back a mascot left in a world (the "seated mascot" from the official pages) |
| 0x2008 | HomeLandGetPendingWithdraws | reply s8 result, s8 count, s32; HomeLandServer always answers 0 |
| 0x2009 | GetMatchingServer | it answers address 0 and port 12417 (0x3081) |
| 0x200F | HomeLandActivate | s32 countdown, u8 registered, u8 max: the world's start countdown and counts. Countdown 0 marks the world started |
| 0x2010 | Echo | the server sends `s8 1, s32 2, u16 3` right after the login reply; the host echoes it |
| 0x2011 | LoginReady | answered with `s8 1` |
| 0x2012 | (unnamed) | - |
| 0x2013 | PlayerWithdrawFromHomeLand | server -> host |
| 0x2014 | FirewallCheck | u32 the host's address. The server connects to it on port 9003 within 5 s and answers 0 or 0x0B |
| 0x2015 | HomeLandPlayerJoined | host -> server |
| 0x2016 | HL2016Response | server -> host, s8; meaning unknown to them too |
| 0x201B | HomeLandUpdateComment | string; answered 0x0E if the world is not published |
| 0x701D | UrgentAnnouncement | **their sample sends the text alone**, but the host's handler (`6FFB4`) reads s16 kind and s32 length first, so that sample would not display |

Result codes (the s8 that starts most replies). main.dol `fn_800214A8`
(`src/game/unk_800214A8.cpp`) maps each to a network error, and the error
texts (`src/shared/ErrorTexts.inc`) give the game's own meaning. The player
sees 20000 + the error. HomeLandServer's code list matches this table.

| Code | Error shown | The game's text (summarised) |
|---|---|---|
| 0x00 | - | OK |
| 0x01 | 21049 | the request to the matching server failed |
| 0x02 | 21052 | the matching server is under maintenance; see the official site |
| 0x03 | 21034 | no such account on the matching server |
| 0x04 | 21035 | the matching server's accounts are full; contact user support |
| 0x06 | 21053 | the matching service is still being prepared |
| 0x07 | 21036 | publishing the Homeland failed; destroy it at home and create it again |
| 0x08 | 21037 | publishing the Homeland failed; check the router and firewall settings |
| 0x09 | 21038 | as 0x07 |
| 0x0A | 21039 | publishing failed; a Homeland can't be republished until an hour after it was destroyed |
| 0x0B | 21042 | you can't become a god; check the router and firewall settings |
| 0x0C | 21040 | this Homeland is stopped at the moment (the client's join code handles it apart: `MsConnect::OnJoin`) |
| 0x0D | 21041 | the Homeland you were in is gone; withdraw your mascot at home and choose a new one |
| 0x0E | 21043 | system error: updated an unpublished Homeland |
| 0x0F | 21044 | system error: updated an unpublished lobby |
| 0x10 | 21045 | tried to destroy a Homeland that isn't published; contact user support |
| 0x11 | 21046 | tried to destroy a published Homeland |
| 0x12 | 21047 | no matching server to connect to; wait and try again |
| 0x16 | 21048 | please wait for the beta test |
| other | 21054 | unknown matching-server error |

0x17 (23) is not in the table: the host's login code (`fn_4_E2D90`) accepts
0 and 23 as success. A request whose reply never comes (`CSocketMS`, 0x41A)
shows as 21050, "disconnected from the matching server".

Other facts from it:

- **Version byte** (the last field of login, registration and search;
  `fn_800214EC`): the retail game always sends 6 (its init sets
  `lbl_804D6D59` to 2), otherwise 2, a test disc according to
  HomeLandServer. It also treats 3 and 7 as overseas, which the translation uses, and then maps the location
  index 0-8 onto world regions 2933-2941 (the end of the decomp's
  2942-entry location table). 5000 = any location.
- **World states:** 0 = waiting to start, 1 = running, 2 = dormant (the
  host disconnected), 3 = removed. Search lists states 0 and 1.
- **Text** is Shift-JIS (its database stores it as cp932).
- It never sends 0x7001; the client and host ignore it anyway.

### Joining a world (client)

`CModeGameInit` takes the selected entry (`GetSelectedWorld`) into
`CModeStateWorldIn`, which copies the entry's ID (+0x00), address (+0x04),
token (+0x16) and password (+0x20). It then starts the master-server
sequence (`fn_3_7FB4C` -> `fn_3_89FD8`, client `unk_089E14.cpp`). After
logging in, that sequence calls `ISocketMS` slot 0x10 with the world ID and
token, which is message **0x2006** (`fn_3_7EA90`: s32, u16). The reply
(`7F568`: s8 result, u32, u32, formatted as an IPv4 address) gives the
client the host's address, which it then connects to (port 9003,
`CSocketPS`).

`ISocketMS` vtable order on the client (thunks `fn_3_7F704`-`7F73C`):

| Slot | Message |
|---|---|
| 0x08 | 0x2000 login |
| 0x0C | 0x2009 |
| 0x10 | 0x2006 join world |
| 0x14 | 0x2007 |
| 0x18 | 0x2005 |
| 0x1C | 0x2011 |
| 0x20 | 0x2012 |
| 0x24 | stub returning 0 (`fn_3_7EDE8`); 0x2002 (`fn_3_7EDF0`) is called directly from `fn_3_7F8E4`-area code in `CSocketMS_2.cpp` |

## Client network objects

`client/CNetStartupTask.cpp` owns the client's network globals in one static
block (`.bss` 0x54B80). Its `__sinit` constructs, in order:

| Offset | Object | Notes |
|---|---|---|
| +0x60 | `gSocketPS` (`CSocketPS`, 0x11B0 bytes) | `CSocket` base (vptr +0x14); a `CManualMsgRecver` base at +0x150 that embeds a 4 KiB reassembly buffer, a stream object (+0x1150) and its vptr (+0x1164) |
| +0x1210 | network config (0x44 bytes) | copied from the saved network settings (main.dol 0x8017C848, 0x428 bytes) by `fn_3_746F8`; addressing mode 1-3 picks what is copied |
| +0x1260 | `CNetStartupTask` (vptr +0x1C) | derives from `NetStartupTask`; its virtuals forward to the mps library with the config above |
| +0x1280 | connect task | `fn_3_88DC8` ctor; started by `fn_3_74820(ctx, callback)` |
| +0x12A8 | `gSocketMS` (`CSocketMS`, 0x2100 bytes) | `CSocket` base; an `ISocketMS` interface at +0x150 whose methods are the master-server requests |

At startup (`fn_3_74380`) it fills the mps init config (buffer sizes from
main.dol globals, the "abcdefgh" key, the message-ID table) and brings up
the stack. `fn_3_74310` then initialises `gSocketPS` and `gSocketMS`, and
each frame `fn_3_74918` updates the connect task, the startup task and both
sockets.

## Connecting

- `CModeGameInit` (client) starts the network startup task, then shows either
  the world list (`CModeStateSelectWorld`) or a server-IP entry screen
  (`CModeStateInputServerIP`). Which one depends on a main.dol flag
  (`lbl_804D6DCC`, wrapped as `IsDirectIPMode()` in
  `src/client/CModeGameInit.cpp`). Joining a world then goes through
  `CModeStateWorldIn`.

### Direct-IP mode

The game can run with no master server at all. `lbl_804D6DCC` (main.dol,
`src/game/unk_80005D38.cpp`) is the connection mode: 0 = through the master
server, 1 = direct IP.

- It is saved with the game (`WriteU8`/`ReadU8` in the save code), and
  changing it (`fn_80005FE0`) clears the world data (`ClearWorld`). This is
  the in-game connection switch (接続切替) that players used after the
  official service ended; the 2010 community guide warns that switching
  loses the saved world.
- **Client:** shows the IP entry screen (`CModeStateInputServerIP`) instead
  of the world list, then connects straight to the host on port 9003.
- **Host:** skips registering with the master server
  (`SModeStateServerWorldCreate::Enter` jumps to step 6) and skips
  withdrawing the world (`SModeStateWorldDestroy`).
- **Joining:** the host refuses a client whose mode differs from its own
  (`StateClientCreateAccount`, error 0x3F1). It checks the master-server
  join token only when not in direct-IP mode (error 0x3F3).

So two GameCubes, or two Dolphin instances that can accept incoming
connections, can play without `msserver.py`. That makes direct-IP mode the
shortest path to testing the world-host protocol (`psserver.py` and the
port-9003 session).
- `CModeStateInit` waits for the connect sequence (*`NetConnectTask`*) to
  report success or failure.

## Tested against the real client (2026-11-16)

`tools/msserver.py` in WSL, with the English r3 ISO in Dolphin (built-in
broadband adapter). The master-server host name was replaced in memory with
the server's IP (a Dolphin patch writing "172.25.235.176" over main.dol
`0x800E2D10`; the resolver `fn_3_A9C38` accepts dotted IPs without DNS).
Observed sequence for "search for a Homeland":

1. Connect to port 12417; handshake 0x34/0x35/0x36 succeeds.
2. `0x7000` (two 4-byte zero blobs), then `0x2009`. The reply's IP and port
   are the matching server; the client disconnects and reconnects there.
3. On the second connection: `0x7000`, then login `0x2000` with account
   `-1` and 16 zero bytes, role 0, version byte 6. The stub's echo reply is
   accepted.
4. `0x2002` world-list request (`s16 0, s8 0, ... 06`); the reply plus two
   `0x2003` entries showed up as selectable worlds.
5. Choosing a world sends `0x2006` (world ID, token). The reply's address
   is used for the world-host connection (port 9003), which failed as
   expected for a fake world, and the client returned to the search screen.

Hosting ("god play" -> create a Homeland), confirmed the same day with a
second Dolphin instance:

1. Redirect via `0x2009` as above, then login `0x2000` with role 1.
2. The server sends `0x2010` (s8 0, s32 token, u16 0); the host echoes it.
   The login status byte must be 0 (1 fails with internal error 1049).
3. The host sends `0x2001` (registration; the world showed up with the
   host's name, location 5000 = unset, its LAN address 192.168.1.224) and
   then `0x2004` (two zero bytes), answered with `s8 0`.
4. It stays connected, sending the `0x0002` keepalive every 5 s.

Joining the hosted world from a second instance: the world appeared in
the list next to the fake ones, and the client sent `0x2006` with the right
world ID and token. The stub answered with the host's address and port
9003, and the connection to the host failed (error 9989). Windows showed no
listening socket on 9003: the host instance used Dolphin's built-in (HLE)
broadband adapter, which did not expose the game's listening socket. The
next step is a network mode that accepts incoming connections (TAP mode, a
second PC or real hardware), not further master-server work.

Error codes seen while getting here: **21000** (internal 1000, host name
could not be resolved) and **9989** (10000 + AVE-TCP error -11, the
connection broke; here because the 0x2009 reply pointed at a dead address).
The display code is `20000 + n` for n >= 1000 and `10000 + n` for the
library's negative codes (`fn_3_3308`).

## Other games on the same library

.hack//fragment (PS2, 2005) uses the same network library. Its community
server, PSRewired/FragmentServer (GPL-3.0; facts only, no code copied),
documents the same framing (0x30 data, 0x34/0x35/0x36 key exchange), the
same packet layout (u16 checksum, u32 sequence, u16 length, u16 ID), the
same XOR checksum and the same Blowfish variant (its P[0] is 0x25406B89:
the standard 0x243F6A88 with each byte +1). Differences: its handshake key
is "hackOnline" where Homeland's is "abcdefgh", and it encrypts every
message. Two rules from its notes that our code also follows: a new key
takes effect only after the confirm (0x36), and one read can hold several
frames, which must be handled one at a time. Its strings are CP932
(Microsoft Shift-JIS); Homeland's text is Shift-JIS too, and CP932 is
unchecked. Homeland's own messages (0x2000 range, in-world 0x100-0x2EA) are
not in Fragment.

## History of online play

From the official site and player sources:

- **Official service:** free, with the game; matching ended on 2007-04-30
  (the official site), with fan posts giving 2007-05-07. The official FAQ
  gives communication port 9003 for god play (神さまプレイ): a host is
  reachable from the internet if that port is open at its global IP, and
  two GameCubes on one LAN can connect by local IP. Up to 35 players per
  world were planned. The FAQ also lists DHCP, PPPoE and static IP, and no
  dial-up.
- **After the shutdown:** players kept playing with direct-IP mode (above).
  A 5ch thread (2010-2011, "HOMELAND 24人目【ｵﾝﾗｲﾝ可】", online possible)
  explains the method: switch the connection mode, type the host's IP, and
  the host opens its port.
- **Fan "matching server":** kamisaba.info ("HOMELAND Matching Server by
  はやぽん", 2010 onward) was a web page listing the IPs of player-hosted
  worlds, for typing into the game. It was not a replacement master server:
  the game never talked to it, and no DNS redirect was involved. The page
  was still up in 2026 with an empty list.
- **HomeLandServer (2025-2026).** DOL-Translations/HomeLandServer
  (GPL-3.0; facts only here, no code copied) is a working replacement master
  server by NewGBAXL and Sierron, built on the .hack//fragment server
  (PSRewired/FragmentServer). It covers login and accounts, world search,
  registration, joining, and the port-9003 firewall check, and keeps worlds
  in a database. Its welcome text calls it a beta test. The translation
  (DOL-Translations/homeland, `tools/patch_server.py`) writes the server's
  host name over the original at file offset 0x100010 of the disc image.
  No public host name is in either repo. Its message names and result codes
  are in "HomeLandServer's message names" below. `tools/msserver.py` is a
  test stub for checking the decomp's reading of the protocol, not a server
  for play.

## Open questions

- The world-host connection (port 9003) between two instances: blocked by
  Dolphin's built-in adapter not accepting incoming connections (see
  "Tested against the real client").
- Login reply semantics (the meaning of the s32, the 16-byte block and the
  two strings), and the result codes the client accepts.
- 0x2012 and 0x2016 (unknown to HomeLandServer too), and the 0x2006
  reply's second u32 (see "HomeLandServer's message names"). Other field
  meanings, and whether the host or client stalls without a real answer.
- 0x2010 (the one message the master server starts): when it is expected,
  and what its s32 and u16 are.
- The join token (+0x16 of a world-list entry) and the second u32 of the
  0x2006 reply.
- Whether the comm-level keepalive (`u16 2`) must be answered.
- The world-host session (port 9003): the 2-byte per-frame header. The
  message tables (formats and handler classes) are in `PROTOCOL_PS.md`;
  their meanings are mostly open.
