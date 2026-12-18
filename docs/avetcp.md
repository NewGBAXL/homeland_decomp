# AVE-TCP 1.27 in main.dol

ACCESS's AVE-TCP/IP stack from Nintendo's GameCube Network SDK
(`"<< Network SDK - avetcp.a  Ver.1.27 build:May 18 2004 15:21:00>>"`),
0x80071F20–0x800A5970 (211 KB, 768 functions). It has TCP/UDP, PPP, DNS,
DHCP, a dial-script interpreter ("dix") and IPv6. There is no public
source. The SDK MDM and ETH code that follows it (0x800A5970–0x800AC970) is not
covered here: it is src/dolphin/eth/eth.c (Matching) and src/dolphin/mdm/mdm.c (99.8%), with
include/dolphin/eth/eth.h (host lane, 9aea23ae). ether.c calls ETH by its SDK names
(ETHInit, ETHSetMACAddr, ETHSendAsync, ...) with eth.h's signatures.

## Compiler and flags

**GC/1.2.5 with the SDK's flags** (`cflags_avetcp = cflags_dolphin`, C).

These functions were written in C and compared instruction by instruction,
operands included, against the original:

- fn_80071F20, fn_80071F24, fn_80071F2C, fn_80071F98
- fn_80071F9C, fn_80072044, fn_80072090, fn_80072098
- fn_80072544, fn_8007261C

| Compiler | Result |
|---|---|
| GC/1.2.5 | all exact |
| GC/1.0, GC/1.1 | also exact on every function tried; the earliest versions, so 1.2.5 is the likelier toolchain for a 2004 SDK |
| GC/1.2.5n (the Dolphin SDK's) | fails `fn_80071F2C`: it schedules the epilogue's `addi r1` before `mtlr`, the original after |
| GC/1.3, GC/1.3.2, GC/2.x | fail several functions badly (different code size) |

- **Optimisation:** `-O4,p` and `-O4,s` both fit. `-O3`, `-O2` and `-schedule off` don't.
- **Older-compiler traits to expect:**
  - The prologue saves LR before `stwu`.
  - `addi rX, rY, 0` is used for register moves.
  - Many functions use `stmw`/`lmw`.
  - **Every named local gets its own stack slot:** `fn_8007261C` needed two extra named locals (`free`, `end`) to reach the original's 0x30-byte frame.
- **Tool:** `build/scratch/` has no checked-in comparator for this. The one used here compiled a C file and diffed its normalised `objdump -dr` against the dtk asm, function by function. That loop is quicker than a full build for a first fit, but the build's report.json is the reference.

## Unit split

There's no map, no padding between functions, and few strings. The units come
from data use instead:

1. Collect, for every function, the `.bss`/`.sbss`/`.data`/`.sdata`/`.rodata`/`.sdata2` symbols it references.
2. Take each symbol's range of referencing functions. Drop symbols referenced over more than 0x4000 bytes of code; those are treated as globals.
3. Merge the overlapping ranges. A file-local static can't be referenced from another object, so a range can't contain a unit boundary.
4. Start a unit at each merged range's start. Ranges under 0x300 bytes join the previous unit, to keep the split coarse.
5. Add one boundary by hand at `route4_add` (0x8009D1D0), where the socket API functions start.

That gives 33 `.text`-only units, `avetcp/*.c` in `config/GHEE91/splits.txt`.
They're named after the API they contain (`ppp`, `dix`, `dns`, `avetcp_init`,
`api`, `dhcp`, `ether`) or `unk_<address>`. Their data stays in the auto data
blocks; give a unit its data ranges once its statics are known.

The split is approximate:
- **Too coarse:** a unit may hold several original files.
- **Wrong boundary:** if a function's statics turn out to live with its neighbour, move the boundary.

Splitting a unit further, or moving a boundary, costs nothing while the unit is asm. Once a unit is Matching, its boundaries are confirmed.

| Unit | Bytes | Unit | Bytes |
|---|---|---|---|
| unk_80071F20 | 0x7C | unk_80084800 | 0xC1C |
| unk_80071F9C | 0x468 | dns | 0x28EC |
| unk_80072404 | 0xAF8 | unk_80087D08 | 0x1224 |
| unk_80072EFC | 0x7C4 | unk_80088F2C | 0x1328 |
| unk_800736C0 | 0x16B4 | unk_8008A254 | 0x1168 |
| unk_80074D74 | 0xC88 | unk_8008B3BC | 0x562C |
| ppp | 0x4670 | unk_800909E8 | 0x2F90 |
| unk_8007A06C | 0x16FC | unk_80093978 | 0x6B58 |
| unk_8007B768 | 0x1EAC | unk_8009A4D0 | 0x478 |
| unk_8007D614 | 0x1410 | unk_8009A948 | 0x1A58 |
| unk_8007EA24 | 0x808 | avetcp_init | 0xE30 |
| unk_8007F22C | 0xE08 | api | 0x22B0 |
| unk_80080034 | 0x13E4 | dhcp | 0x2258 |
| unk_80081418 | 0x874 | unk_800A16D8 | 0x794 |
| unk_80081C8C | 0x1A98 | ether | 0x20A0 |
| dix | 0x10DC | unk_800A3F0C | 0x894 |
| | | unk_800A47A0 | 0x11D0 |

## Done so far

- **`avetcp/unk_80071F20.c`:** a name-to-value table lookup and three stubs. 4 of 4, **Matching**.
- **`avetcp/unk_80071F9C.c`:** the default configuration tables (buffer pools carved out of one static area, `lbl_80488848`), small accessors and the timer task start/stop. 16 of 17, 95.9%.
  - **The miss:** `fn_800720D4` (89%) is register allocation. The original keeps the pool base in r10 and the eight name strings in r26–r31; ours gives the base r26.
  - **The strings:** they're short literals in `.sdata2`, declared here as small `extern const char[]` arrays so they get `sda21` addressing.
  - **Branch shape:** `fn_800723A0` needed `if (a < 0 || b < 0) return;`. Nested ifs, `goto`, `break` and empty-else forms all compile to a different branch shape.

- **`avetcp/unk_8009A4D0.c`:** handing received TCP data to the user (copies from the receive ring into the user's buffer in up to two pieces, then calls back; a closing connection reports -7 or -11). 2 of 2, **Matching**. It owns the two jump tables at .data 0x80176478-0x801764D8 (added to splits.txt).
- **`avetcp/unk_800A16D8.c`:** the buffer allocator, a Fibonacci buddy system (block header 0x20 bytes, six free lists `AvailList`, level sizes `BufSize`). 5 of 9, 77%. Free/alloc/init/split are 64-87%: the original hoists the list base and size table differently; macros, list-pointer locals and auto-inlined helpers were tried (index-local macros are best so far; static helpers get emitted as extra functions).
- **`avetcp/unk_80081418.c`:** buffer cursors (`BufCursor`: an address plus a kind; kind 2 is a packet-buffer handle resolved through `lbl_804A2320`), the Internet checksum over an `IoList` of pieces (`fn_8008150C`, 92%; one address computation's load order) and a table of 0x9C-byte work slots. 9 of 12, .text 90.5% (`fn_8008190C` 83%, `fn_80081840` 89%).
- **`avetcp/unk_800A3F0C.c`:** PPPoE sessions (one, 0xE18 bytes, `lbl_804A82F0`): find by discovery cookie or session ID, the receive dispatch (`fn_800A4114`, 99.2%: the original gives each address-taken u16 a 4-byte slot), session open (`fn_800A45AC`, 95.4%), the session header for outgoing frames (ethertype 0x8864), close, module start/stop. 6 of 12, .text 96.7%.
- **`avetcp/unk_8007EA24.c`:** Van Jacobson TCP/IP header decompression (RFC 1144, the BSD `sl_uncompress_tcp` design), with `GETBYTE`/`DECODE` macros for the inlined byte reader. 96.5%: the two parameters get r27/r28 where the original has r30/r31.
- **`avetcp/unk_80072EFC.c`:** the stack's memory layout (`AveConfig`, the size it needs, carving the caller's block) and each module's default-settings fill function. 28 of 33, .text 99.1%; the fills were generated from the asm (`tools/avetcp/fillgen.py`: each store in order with its width), the rest differ only in temporary registers.
- **`avetcp/unk_80084800.c`:** the network interfaces (`IfEntry`, 0x34 bytes: flags, MTU, the driver's `IfOps`): add, remove, the checked calls into the operations, the flag tests and the MTU. 18 of 24, .text 98.5%.
- **`avetcp/api.c`:** the socket API, all 34 functions written: routes, raw IP and UDP sockets (`udp_open`, `udp_send` and the receive callbacks), TCP (`tcp_create/bind/listen/connect/accept/send/receive/cancel/abort/delete` and their completion callbacks), and `if_up/down/config`. 12 of 34, .text 95.2%. The blocking calls share one pattern: a `TcbWait` (busy, sleeping, done, called back synchronously) in the connection, a timeout in 100 ms ticks, then sleep on the wait's thread queue. Misses: frame size where a named result costs a stack slot (`fn_8009E4F0`/`E58C`, 99.5%), one register the original reuses (`fn_8009D594`, `fn_8009DB58`), and the completion callbacks (`fn_8009DCDC`, `fn_8009EB78`) whose parameter types aren't settled.
- **`avetcp/dns.c`:** the resolver, all 33 written (2 exact, .text 88.4%). Forward lookups (A/AAAA, `dns_open_addr`/`dns_get_addr`, results to a callback or a waiting thread) and reverse ones (PTR) over UDP port 53, retried by the per-second tick across the servers (`dns_set_server`), and a cache of names (`DnsName`, 0x20C bytes, with their canonical name and records) whose records (`DnsRecord`, 0x28 bytes) expire by TTL. `DnsQuery` (0x3C bytes) has a union at 0x20: `DnsResult` (forward) or `DnsRevResult` (reverse). The weakest left: dns_open_addr 81%, fn_80086220 73%, fn_80086AD8 77%, fn_80086740/80086800 80%, fn_80087A60 80%; mostly registers and the frame size.
- **`avetcp/dhcp.c`:** the DHCP client, all 24 written (3 exact, .text 88.2%): the state machine (discover 1, request 2, bound 3, renew 4, rebind 5, inform 6) run by a 80 ms timer task, the message builders into `lbl_804A2538` (tx at 0, the saved ACK at 0x5DC, rx at 0xBB8, the host name at 0x1294, the extra parameters at 0x1394), the option finder and the 12-entry option table `dhcp_inf_tbl` (`DhcpOption`). Weakest: DHCP_init 64% (the original's unrolled clear loop), fn_8009F480 83%.
- **`avetcp/avetcp_init.c`:** really the UDP layer plus the stack's start/stop: the control blocks (`Ucb`, 0x44 bytes, tagged "UCB", in `UdpState` `AT_UdpParam`), bind/connect/close, send (header and sum), receive (matching addresses and ports), the ephemeral port picker, `some_if_init` (the MTU), `avetcp_init`/`avetcp_term`, the lock wrappers fn_8009D014/fn_8009CFE4 and the timer-task API. 8 of 18 exact, .text 93.0%. Weakest: fn_8009C528 (receive) 73%.
- **`avetcp/ether.c` (batch 6):** the Ethernet glue over the SDK's ETH library and PPPoE discovery, all 37 written (9 exact, .text 93.0%). Frames to send go as descriptors (`EtherDesc`: length at 4, frame at 0x18, from `fn_800A1C10`) to a send thread through `EtherQueues` (`lbl_804A3A10`: send, receive and send-done queues, then the interface `EtherIf` at 0x4088 = `lbl_804A7A98`); received frames are dispatched by the registered ethertypes (`EtherProto`, kind 1 IP to `fn_8008398C`, kind 2 PPPoE discovery to the receive queue) and the destination (own MAC, broadcast, or a joined `EtherMulti`); the link state is polled by a 100 ms timer task. Then PPPoE discovery on `PppoeSession`: building PADI/PADR/PADT (`fn_800A30B4`, its tag builders), the discovery timer (`fn_800A36AC`) and the PADO/PADS/PADT handlers with their tag parsers. Weakest: fn_800A30B4 85% (the original keeps the inlined end tag's pointer and zero in saved registers and doesn't fold its `len < 0`), fn_800A2E14, fn_800A31EC, fn_800A36AC, fn_800A33F4 (80-87%).
- **`avetcp/unk_80093978.c` (batch 7):** the IP and TCP core, all 75 functions written and compiling (15 exact, .text 66.8%). It's still mostly m2c output (`--valid-syntax`), converted by the batch-7 converter (now `tools/avetcp/m2cconv.py`): fields are reached through a local `FIELD(expr, type*, offset)` macro, and the typed helpers get casting shims. The unit holds several subsystems and may be several original files: IP fragment reassembly (entries tagged "FPK" at `lbl_804A2360`, pieces "FRG"), the IP input thread and its message handlers (`IpMsg`, 12 bytes; three `IpMsgSlot` handlers at `lbl_804A2378 + 0x14`), the ones' complement checksum (`fn_80094760`, 92%), the timer tasks (`fn_80094C80` cancel, `fn_80094D08` add, by function pointer), then TCP: output/retransmission (`fn_80095930`, 52%), input (`fn_80096910`, 6 KB, 51%; it copies the header into a `TcpHdr`), and the per-call entry points that check a connection number (`fn_8009A268` etc.). Weakest: the big functions' frames are far too large, because every m2c temporary is a named local and costs a slot (fn_80096910: 0xD8 against 0x78); they need rewriting with few locals.
- **Shared header additions (batch 7):** `AT_TcpParam` is a `TcpState` struct (the connection table pointer first, its size at 4), and `gTcbTable` is its `mTable` (api.c and unk_8009A4D0 unchanged; still Matching). `Tcb` gains `mUsed` (u16 at 4).
- **`avetcp/unk_8008B3BC.c` (batch 8):** all 57 functions written and compiling with the whole-unit pipeline below (11 exact, .text 69.7%). It's the IPv6 side: neighbour/router state at `lbl_804A22F8` (`NdState`, local to the file: `mAgeCount` at 0x14, the 0x16-byte `AgeEntry` table at 0x24), address prefix and scope tests (`fn_8008FEA0` multicast, `fn_8008FEBC` unspecified, `fn_8008F86C` the scope of an address), and the packet-buffer table setup (`fn_8009058C`, 91%; `fn_8009054C` clears it). Still m2c-shaped; the call sites marked `/* arity */` or `TODO: r4..r7` were settled from the asm only partly. Weakest: `fn_8008D6C0` 21%, `fn_8008BA90` 32%, `fn_8008EB9C` 38%, `fn_8008B408` 42%, `fn_8008ECAC`/`B4A8`/`D0F4`/`C4F0`/`C21C` 43-48% (big frames and m2c control flow).
- **`unk_800909E8` (batch 8, not landed):** its pipeline draft is in `build/avetcp_m2c/unk_800909E8.draft.c` with 24+ errors left (undefined stack sub-fields such as `sp3A`/`sp40` from structs on the stack, temporaries autofix over-converted to `u8 *` that are really `s16` returns, `fn_80074960` called with 4 arguments). It isn't in `src/` because a source that doesn't compile breaks the build.
- **Header additions (batch 8):** `PktTable` gains `mBufSize` (s16 at 2) and `mPool` (u32 at 8); offsets unchanged.
- **Shared header additions (batch 6):** `PppoeConfig`/`PppoeSession` moved from unk_800A3F0C.c (scores unchanged), with the fields discovery uses: the service/AC-name match flags at 0x20/0x22, the AC cookie (0x28/0x2C) and relay ID (0x30/0x34) tags as pointers, the received frame `mRx` at 0x82A and its length at 0xE14; `PPPOE_AC_NAME`/`PPPOE_SERVICE` name the two strings in `mConfig`.
- **Shared header additions (batch 5):** `AveAddr`, `UserPiece`, `RecvInfo`/`RecvCallback` and `UdpRecvInfo` moved from api.c to `include/avetcp/avetcp.h` (api.c unchanged in score).
- **Flags (batch 5):** `cflags_avetcp` now adds `-inline noauto`: the original never auto-inlines (avetcp_term calls fn_8009C3A0, the DHCP callback calls the option finder). `-inline on` does not stop it; `noauto` does. No other AVE-TCP function changed.
- **Shared header additions (batch 4):** `IoVec`/`IoList` (moved from unk_80081418.c), `TcbWait`, and `Tcb` fields for the waits (0x2A4-0x2C8), `m1FC`, and the timeouts and their tick counts (0x544-0x558).
- **Shared header:** `include/avetcp/avetcp.h` has `BufCursor`, `PktBuf`/`PktTable` (`gPktTable`), `Tcb` (a TCP connection, 0x55C bytes, `gTcbTable`) and the copy/cursor helpers.

### Patterns learned (batch 2)

- **m2c needs labels for main.dol's jump tables:** dtk writes them as `fn+0xNN` with no label in the text. `tools/avetcp/prep.py` adds `.L_<addr>` labels at the targets and rewrites the tables; `tools/avetcp/m2cunit.sh <unit>` then drafts every function of a unit into `build/avetcp_m2c/`.
- **Small data vs .bss:** an `extern T* x;` of 4 bytes gets `sda21` addressing; when the original uses `@ha/@l` (the object is in .bss), declare it unsized (`extern T* x[];`) and use `x[0]`. Arrays with a known small size in .sdata need their size (`extern u8 t[8];`) to get `sda21`.
- **Switch trees:** list the do-nothing cases explicitly (`case 1: break;`, `case 4: break;`); the comparison tree follows the full case set.
- **Duplicated case bodies:** where the original repeats a body per case (no shared block), write the cases separately.
- **Loops:** the order of the `for` step matters (`s++, i++` vs `i++, s++`), and so does the declaration order of the loop variables (it decides the registers).
- **One variable per value:** with this compiler a named local keeps its own register; reuse a variable where the original does (`p += n` rather than a second pointer), and use a separate local where it copies a value (`n = count > len ? len : count` into a signed `n`).
- **Busy-wait loops** written as "call; while (flag) { call; }" match where `do/while` doesn't.

### Patterns learned (batch 3)

- **A `beq` to the code followed by a `b` past it is a one-case `switch`** (`switch (flags) { case 1: ...; default: ... }`); `if`/`else` in either order gives `bne`.
- **Named locals and the frame:** an address-taken local gets a stack slot, and so does each inline function's local; plain locals in registers don't. When the frame is too big, look for a local only used to hold a value (fn_8008150C's `PktBuf* e`); when too small, the original has another address-taken local or a 4-byte slot per u16.
- **A value held in a local becomes `lwz r0` + `mr r12`:** call a function-pointer field directly (`e->mOps.op(...)`) rather than through `IfOp f = e->mOps.op`.
- **Pass-through arguments:** when a wrapper's temporaries avoid r3-r6, the call forwards the wrapper's own arguments (`fn_80085090(n, a, b, c)` calls `op(n, a, b, c)`).
- **Struct copies:** a run of `lwz`/`lwz`/`stw`/`stw` pairs is a struct assignment (`*(Words40*)dst = *(Words40*)src`).
- **Sign of a halfword load follows the destination:** to get `lha` from a `u16` global, store it into an `s16` field (`*(s16*)(p + 4) = (s16)g`).
- **Pool addresses past 64 KB:** one `u8* hi = pool + 0x10000` and offsets from it reproduce the single `addis`.

## How to continue

**Whole-unit pipeline (batch 8):**
1. `tools/avetcp/m2cconv.py <unit>`: runs `m2cunit.sh <unit> --valid-syntax` if `build/avetcp_m2c/<unit>.vs.m2c.c` is missing, then writes `src/avetcp/<unit>.c` (unknown data `extern u8 x[]`, the unit's functions forward-declared with their signatures and pointer parameters as `u8 *`, other externs K&R, `FIELD(expr, type*, off)` for fields, `saved_reg_rN` as 0). `--force` overwrites.
2. `tools/avetcp/arity.py <unit>` and `tools/avetcp/autofix.py <unit>`, alternately, until they stop fixing: arity settles argument-count mismatches (extra arguments give the callee unused parameters; missing ones get the caller's own parameter at that position), autofix retypes temporaries used as pointers/integers, casts `&spNN` to `u8 *` and casts arguments on error lines to the callee's parameter types. Stop when a round fixes the same few lines again (it can oscillate).
3. `tools/avetcp/cc.sh <unit>` shows all errors (it takes the real flags from build.ninja, or api.o's before configure has seen the file). Fix the rest by hand against the asm: switch `case` labels m2c puts outside their switch (move them in), `void` forwards that really return the callee's value (`return f(n);` with `s32` types, no `extsh`), arguments m2c invented or lost (check which argument registers the callee reads), and data that m2c took for a scalar (`lbl = 0` → the typed field store).
4. `python3 configure.py && ninja`, then hand-fix the cheapest functions.


1. Pick the next unit by size or by API interest. Small ones: unk_8009A4D0 (a TCP receive path, 0x478), unk_800A16D8, unk_8007EA24, unk_80081418 and unk_800A3F0C.
2. Draft with m2c from `build/GHEE91/asm/avetcp/<unit>.s`, as C. Then fix types against the original's register use and `extsh`/`extsb` patterns.
3. Shared structures will emerge: the socket table, the pool area at `lbl_80488848`, and the lock/thread wrappers fn_800741A8 (lock), fn_80074188 (unlock), fn_80074528 and fn_800745A8 (thread resume/start). Put them in an `include/avetcp/` header as they become clear.
4. **Name functions** where the API name is known. The 53 already-named APIs keep their names; game code calls them.
5. **Flag a unit Matching** only after `rm -f build/GHEE91/ok` and a clean "5 files OK". Then give the unit its data ranges in splits.txt if it has statics.

### Patterns learned (batch 4)

- **The handle mask:** the API wrappers mask the handle in place (`h &= ~0xC00;`), not into a new local; the masked handle then gets the lowest saved register. Where the masked value is computed before a second argument check, put it right after the first check.
- **No separate result local** where the original keeps the result in the register it frees (`h = fn(h, ...); UNLOCK(); return h;`); a named local costs a stack slot with this compiler even when it lives in a register.
- **int numbers compared as s16:** a number returned from an allocator and passed on without `extsh` but compared with `extsh.` is an `s32` variable compared as `(s16)n < 0`, from an `s32`-returning function.
- **Callback types:** a callback that receives a connection number and a result without extra `extsh` takes `s32` parameters.
- **m2c misreads leftover argument registers:** check calls whose argument came straight from an incoming parameter register (fn_8009DAB0's first copy is from its second parameter, not a constant).

### Patterns learned (batch 5)

- **No automatic inlining:** see the flags note above; write small helpers the original inlines as `static inline` functions (the DNS buffer/query lookups, the UDP port check).
- **Volatile state:** the DHCP state `lbl_804D6AEC` is reloaded before every comparison: declare it `volatile` (it's written by the receive callback).
- **A base register for a big buffer:** when the original keeps `&lbl_804A2538` in a saved register and reaches several parts from it, use a local `u8* g = lbl_804A2538;` and offsets from it (the message builders, the DHCP callback). The same for a state struct reached through a pointer (`UdpState* st = &gUdp;`, `u16* p = &st->mNextPort`).
- **Unused leading parameters:** m2c numbers arguments by register; `arg1` with no `arg0` means the first parameter is unused (DHCP_get_dns, DHCP_request_nb, fn_800A0FD4 take a leading unused one).
- **Calls with fewer arguments than the prototype:** where the original leaves an argument register unset (fn_80086AD8's first name skip passes no output pointer), call through a cast to a shorter prototype.
- **Fall-through into a case inside an if:** the DHCP steps put `case 1:` inside step 0's success branch; write it that way.

### Patterns learned (batch 6)

- **An original bug to keep:** fn_800A2410 clears the unused ethertype slots with `e->mTypes[n] = 0` inside a loop over `i` (the same slot every time; the compiler unrolls it by 8 onto one address).
- **Loop bodies with an early `continue`:** `if (p->mKind != 0) { if (p->mType != type) continue; break; } else { insert; return 0; }` gives the original's bne/b order where `if (p->mKind == 0) {...} if (p->mType == type) break;` doesn't.
- **A value computed before an unrelated check:** where the original loads an address before a flag test (fn_800A2AF8, fn_800A2E14, fn_800A2EF0), assign it to a local first (`mac = gEth.mMac; if (!started) return ...;`).
- **A struct behind two symbols:** the interface is a member of the queues struct (`lbl_804A3A10 + 0x4088`) and also has its own symbol (`lbl_804A7A98`); functions that reach it through the base (fn_800A28B0) use the member, the others the symbol.
- **Drain loops** are `for (;;) { if (OSReceiveMessage(q, &d, 0) == 0) break; ...; }` (the test at the top), not `while (...)`.
- **Argument width:** a `u16` that arrives as an int and is narrowed in the prologue (`clrlwi` into a saved register) is an `int` parameter copied into a `u16` local (fn_800A2784).
- **Pointer-typed globals load into r3:** a thread handle tested and then passed (`lbl_804D8CC4`) is a pointer, so the test loads it straight into the argument register.

### Patterns learned (batch 8)

- **Struct access on a global avoids a hoisted field address.** `FIELD(lbl, s16 *, 0x14)` in a loop test made the compiler hoist `&lbl + 0x14` into a register; a typed struct over the global (`gNdState.mAgeCount`) loads `0x14(base)` like the original (fn_8008D098 85% → 100%). The same goes for an array of entries: `AgeEntry* e; e++` instead of `u8* e; e += 0x16`.
- **A `goto` loop from m2c with the test at the bottom is a plain `for` loop.**
- **Forwards:** `s32 f(s32 n) { return g(n); }` with `g` declared to return `s32`; an `s16` anywhere in the chain adds `extsh`.

### Patterns learned (batch 7)

- **m2c's valid-syntax mode** gives compilable drafts for a whole unit at once (`tools/avetcp/m2cunit.sh <unit> --valid-syntax`); declare unknown data as `extern u8 x[]`, the unit's functions with their definitions' signatures, and other externs K&R-style (`T f();`). Then fix arity by the asm: m2c misses pass-through parameters (an argument register used without a move) and invents extra arguments from leftover registers.
- **Field access on an indexed table:** `*(u16*)((u8*)&table[i] + 4)` folds the field offset into an indexed load (`addi` + `lhzx`); a typed member (`table[i].mUsed`) gives the original's `mulli`, `add`, `lhz 4`. Took fn_8009A268 from 93.5% to 100%.
- **Not solved:** where the original loads the table pointer straight from the TCP state (`lwz r31, AT_TcpParam@l(r3)`), ours computes the address first (`addi`, then `lwz 0`); a struct declaration, `mTable + i` and `&mTable[i]` give the same. (fn_80099818 93%.)

### Batch 9 (unk_800909E8, ppp)

- **unk_800909E8:** all 32 written (1 exact, .text 71%). The draft's 25 compile errors were fixed by hand: fn_80092C18, fn_800937E0 take fewer arguments than m2c saw (fn_800937E0 takes none: its r8 is set inside), fn_80091890 takes six (r6/r7 unused), stack buffers (fn_800916C4's 0x18-byte header copy, fn_80092190's 0x20-byte option and 8-byte MTU buffers), and temporaries m2c merged across a pointer and a result code (cast at the test). Rewritten by hand: fn_800916C4 (98%), fn_800917D0 (99%), fn_80092764 (93%; the option walks are `while (len >= 8)` with the advance duplicated in both arms).
- **ppp:** all 73 written (20 exact, .text 78%). ppp_start and ppp_stop are 100%: a `for (t = 0; t < 300000; t += 200)` poll of ppp_stat with a 0x38-byte status buffer (state at +4), fn_80075FA0 returns s16. The PPP lock is `void *AT_PppTaskParam[]`, passed as `AT_PppTaskParam[0]` (m2c passed its address). The fn_800781F4 call at the end of fn_80079AAC keeps a `TODO`: its r3 comes from before the table copies.
- **Pipeline additions** (run after autofix):
  - `m2cconv.py` keeps m2c's scalar type for small-data globals (`extern s16 lbl_804D8B58;`) instead of `extern u8 x[]` (they're assigned and compared as scalars); it removed ~90 of ppp's errors.
  - `tools/avetcp/stackbuf.py <unit>`: m2c names the fields of a stack buffer a call fills (`fn(&sp14, 0x14)`, then `sp15`, `sp1A`...) without declaring them; this makes the base `u8 spYY[N]` and each field `*(T *)(spYY + off)` (T from the FIELD it's stored to, else u8/u16 by offset parity).
  - `tools/avetcp/ptrfix.py <unit>`: stores of a function or label through `s32 (**)()`/`s32 **` fields become `FIELD(x, void **, o) = (void *)name;`.
  - Order: m2cconv, then arity/autofix rounds, then stackbuf, then ptrfix, then cc.sh for the rest by hand.

### Batch 10 (unk_80072404, unk_80074D74, unk_8007F22C, dix, unk_8008A254, unk_800A47A0)

All six units are written whole and compile (before this batch they were asm):

| Unit | Functions exact | .text |
|---|---|---|
| unk_80072404 (the timer/receive thread pair, a byte ring) | 5 of 18 | 91% |
| unk_80074D74 (PPP option building and parsing) | 0 of 9 | 64% |
| unk_8007F22C (VJ TCP/IP header compression; the free list) | 4 of 13 | 74% |
| dix (the Ethernet II/DIX layer) | 0 of 14 | 63% |
| unk_8008A254 | 8 of 19 | 61% |
| unk_800A47A0 (the configuration-string parser) | 3 of 12 | 71% |

- **Hand-fixed:** `fn_8007FBCC` (free-list append, 100%), `fn_8007F94C` (VJ `sl_compress_init`: receive states at +0x38, send states at +0x8F8, 16 of 0x8C bytes; 98%, a register swap), `dix_term` (95.6%).
- **Guessed and marked:** in `fn_8007F22C` (VJ compress), the final copy `fn_80074960(var_r3_6, lbl_804A0E20 + 0x11B8, n)` gets its destination from the header cursor; m2c had lost it.
- **Pipeline addition:** `autofix.py` now handles "pointer/array required" on `*(FIELD(x, s32 *, o) + idx)` (m2c typed a pointer field as s32): it casts the base to `u8 *` and reads a byte under a `(u8)` cast, else an s32. Check the width against the asm (unk_800A47A0's atoi result is a halfword store, `sthx`).
- **Stack structs m2c splits into names:** when `stackbuf.py` sizes a buffer too short (the next buffer's start is the real end), widen it and turn the stray `spNN` names into `*(T *)(base + off)` with T from the asm's `lbz/lhz/lwz 0xNN(r1)`; bare `base` in a comparison is its first word (unk_8007F22C's `sp28`/`sp68`, two headers being compared).
- **Irregular switches:** where m2c leaves `case N:` labels outside the switch (on a block reached by `goto`), put `case N: goto block_XX;` inside the switch and drop the stray labels.
- **A typed global can hurt:** `dix_term` scored 95.6% with `extern u8 lbl_804A2220[]` and a `(DixState*)` local, but 83% with `extern DixState lbl_804A2220` (the compiler folds the first field access into an `lhau`).

### Batch 11 (the last nine units)

Every AVE-TCP unit now has a source; none is left as asm.

| Unit | Written | Exact | .text |
|---|---|---|---|
| unk_80087D08 | 15 of 15 | 2 | 80.6% |
| unk_80088F2C | 12 of 12 | 1 | 45.3% |
| unk_80080034 | 8 of 8 | 0 | 72.8% |
| unk_8007D614 | 25 of 25 | 7 | 75.9% |
| unk_800736C0 | 48 of 48 | 22 | 65.2% |
| unk_8007A06C | 18 of 18 | 4 | 48.9% |
| unk_8009A948 | 9 of 9 | 0 | 51.0% |
| unk_80081C8C | 26 of 26 | 3 | 72.2% |
| unk_8007B768 | 25 of 25 | 6 | 55.5% |

- **The libc wrappers are in unk_800736C0:** fn_80074920 = `memcmp`, fn_80074940 = `memset`, fn_80074960 = `memcpy`, each a one-call forward (m2c drafts them with no parameters; write them with the real ones). fn_800736C0's third parameter is an end pointer, not a count.
- **The big-endian helpers are in unk_8007B768:** fn_8007D590 (get16), fn_8007D5B0 (get32), fn_8007D5DC (put16) and fn_8007D5F0 (put32). The put helpers are `*p++ = v >> N; ... return p;` (100%). The get helpers aren't matched: the original's get16 shifts by a register (`li r3, 8; slw`) and its get32 builds the first halfword with an `rlwimi`.
- **Pipeline fix (`stackbuf.py`):** a declared pointer `spYY` (e.g. `u8 *sp14` that `fn_800830D0(&sp14)` fills) is no longer turned into a byte buffer; the undeclared `spXX` above it become their own `u8 *` locals, declared after it.
- **A byte at offset 0 of a bss struct:** m2c's `PP_ppp_str = 0/1` is a `stb` to its first byte: `FIELD(PP_ppp_str, u8 *, 0) = 0;`.
- **The TCB index:** m2c's `(arg - AT_TcpParam) / 1372` is `TCB_INDEX((Tcb *) arg)` (avetcp.h).
- **Argument counts settled from the asm:** fn_80089518 takes five (the caller sets r3–r7), fn_800817EC's count comes from r4 at the call (unk_80088F2C), fn_8008364C returns its pick (`u8 *`), and the `fn_80074960`/`fn_8008190C` calls m2c gave an extra argument take three.

## Polish pass 1 (patterns)

- **Byte-wise big-endian reads** are written one byte at a time with a
  running shift: `u16 v = *p++; v <<= 8; return v | *p;` gives the original's
  `li r3,8; slw` (a register shift) in fn_8007D590, and the u32 form
  (`v = *p++; v <<= 8; v |= *p++; ...`) gives fn_8007D5B0's `rlwimi` then
  `slwi`/`or` pairs. Shifts written as `(p[0] << 8) | p[1]` fold into
  `rlwimi` chains instead. Both are 100% now.
- **Address-taken parameters**: when the original stores a parameter to the
  stack at entry (`stw r5, 0x10(r1)`), pass `&param` instead of copying it
  to a local; the copy costs a saved register (fn_8007A504).
- **A struct type for a context pointer** stops MWCC from hoisting
  `ctx + 0x74` into a saved register when the field is used several times;
  FIELD() offsets get CSE'd (fn_8007A504: `PppOptCtx`).
- **m2c's flag variables are real**: `inRange = 0; if (...) inRange = 1;
  if (inRange) ...` reproduces the original's `li r0,0 / li r0,1 / cmpwi`;
  folding it into the condition loses it. Likewise a decrement through a
  temporary (`n = arg0[6]; if (n) arg0[6] = n - 1;`).
- Register assignment for saved registers did not follow declaration order
  in fn_8007A504 (all six orders tried score the same); it's left at 91%.

## Polish pass 2

Hand rewrites from the asm (functions that were 0% or m2c-shaped):

| Function | Before | After | What it is |
|---|---|---|---|
| unk_8007A06C `fn_8007A690` | 0% | 97.7% | IPCP option parser (addresses 1/3, VJ compression 2, DNS 0x81/0x83) |
| unk_80088F2C `fn_80089A10` | 0% | 94.2% | IP output: header, checksum, fragmentation over an IoList |
| unk_80088F2C `fn_80089010` | 30.9% | 94.8% | IP input: checks, reassembly, protocol dispatch, raw sockets, ICMP unreachable |
| unk_80088F2C `fn_80089EC8` | 25.3% | 100% | pseudo-header checksum |
| unk_80088F2C `fn_80089F7C` | 78% | 100% | checksum of an IoList |
| unk_80088F2C `fn_80088F74` | 43.8% | 94.2% | IP init (tags the raw-socket slots "IP4"+n) |
| unk_80088F2C `fn_8008A1D4` | 65.8% | 100% | raw-socket slot allocation |
| unk_80088F2C `fn_8008A0B0` | 74.6% | 99.3% | raw-socket bind |
| unk_80088F2C `fn_80089944` | 87.8% | 99.2% | raw-socket send |
| unk_8009A948 `fn_8009B4E4` | 40.3% | 100% | insert an out-of-order range |
| unk_8009A948 `fn_8009B588` | 46.5% | 100% | drop SACK blocks below rcv.nxt |
| unk_8009A948 `fn_8009B618` | 44.0% | 100% | report the newest range as a SACK block, drop contained ones |
| unk_80093978 `fn_8009436C` | 0% | 95.2% | remove a reassembly entry |
| unk_80093978 `fn_80098334` | 0% | 99.8% | update the timed segments after a send |

Header (`include/avetcp/avetcp.h`), offsets unchanged: `TcbRange`, `TcbTimed`; `Tcb` gains `mOooBytes`/`mOooCount`/`mOooLast`/`mOoo[32]` (0xF4–0x1FC), `mRcvNext` (0x228), `mNow` (0x238), `mSentBytes` (0x2EC), `mSack[5]` (0x2F8), `mTimedCount` (0x320), `mTimed[4]` (0x328).

Patterns:
- **The ones'-complement fold:** `sum = (sum >> 16) + (sum & 0xFFFF); sum += sum >> 16;` gives the original's `clrlwi`/`srwi`/`add r3,r0,r3` (neither `(sum >> 16) + sum` nor its swap does).
- **Frame padding:** when our frame is short by a few words just below the address-taken locals, unused named locals (`s32 pad0;`) declared after them fill it (fn_80089A10, fn_80089010).
- **Typed parameters** instead of casting into locals remove an `addi`/`mr` copy (fn_80089A10's IoList, fn_80089944's u8 arguments; no conversions at the call).
- **Range fields are unsigned** (`cmplw` on equality tests) but compared through `(s32)(a - b)`.
- **Two scalars, not a struct temporary,** for a saved range: a struct copy goes to the stack.
- **A one-case switch** reproduces `beq` into code + `b` past (fn_8007A690's `mProto == 0x2D` with a default branch; fn_80089010's `rc == -2`).
- Not solved: fn_8007A690's `type < 8` mapping (`bge`/`b`, as in fn_8007A504); folding a struct member offset into each displacement when the original walks two pointers from the struct base (fn_80098334).

## Polish pass 3

Twelve functions rewritten by hand from the asm (no drops elsewhere): fn_80095930 (tcp_output) 52 → 98.8%, fn_8009BB54 (send gather) 19.5 → 93%, fn_800739C0 11 → 83%, fn_8008D6C0 (IPv6 interface removal) 21 → 95%, fn_8008BA90 (IPv6 forward) 32 → 91%, fn_80092190 (RA options) 0 → 91%, fn_80093630 (default routers) 0 → 98%, and in unk_8008A254 fn_8008A6CC, A47C, A538, ADD0, B19C (18–56% → 96–99%).

Patterns:
- **The biggest one: no `FIELD()` on a hot base pointer.** `FIELD(t, T*, off)` is pointer arithmetic, so the compiler hoists each field's address into its own saved register and spills the rest (tcp_output had a 0x118 frame against 0x80). Real struct members address as base+displacement. A local typed overlay (`TcpCb`, `Nd6State`, `In4State`, …, members by offset) took tcp_output from 65% to 96% with no logic change. (An array-index `FIELD` was not enough, and the m2c-shaped TCP input function stays oversized because of its ~100 temporaries.)
- **Locals are laid out in reverse declaration order** (the first declared gets the highest address). Declare the stack buffers from the original's highest offset down.
- **Unused named locals still take a slot** (two leftover pointer locals shifted every offset by 8). A frame a few words short can be filled with an unused array declared first, but the compiler drops it when never referenced.
- **Don't reuse one variable for two values**: reusing `err` for an early call result put a value in two registers and cost a saved register.
- **`MIN(field, call)` assigned to an s16** gives the original's single extsh at the assignment; testing a separate `if (a < b) b = a` extends at each use instead.
- **Unsigned compares against `sizeof`**: `cmplwi` on a sign-extended length means the source compared with `sizeof(buffer)`.
- **A `default:` placed first** in the switch matches the original's block order; the advance repeated in every case (not after the switch) matches its size.
- **Index loops over arrays of structs** (`out->mVecs[i]`) give the original's strength-reduced `base + i*size` with folded displacements; explicit pointer walking adds an `addi` per pointer.
- **A struct kept in memory** (load, decrement, store of a byte field) needs `volatile`; otherwise it lives in a register.
- **Leftover argument registers at a call are usually real arguments**: `fn_80098334(t, una + off, una + off + len)` (the batch-7 guess of `0, 0` was wrong).
- **A precedence bug in the original**: `if (!r->mFlags & 4)` (cntlzw then a test of bit 2, always false) reproduces fn_8008ADD0 exactly.
- **Jump tables**: a unit whose switch tables sit in an unsplit data block scores its switch functions oddly; unk_8007B768, unk_8007F22C, unk_80087D08, unk_8008B3BC and unk_8009A948 now own their jump-table `.data` ranges (splits.txt). Their `.data` still scores 0 until the switch functions match.

Still to do: fn_80096910 (TCP input, 6 KB, 50%: needs a full rewrite with few temporaries and a typed Tcb), fn_8007BDA8 (LCP options, 0%), fn_8007CA9C (64%), fn_8008B4A8 (44%), and the 60–80% functions listed by bytes missing.

## Polish pass 4: FIELD() forms and overlays

Result: 53 functions up, none down (all units); no unit Matching yet. Finding: the mechanical levers are used up; the remaining gains need hand rewrites.

- **`FIELD` is now an indexed access** in every unit: `#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])`. A constant index compiles as base+displacement like a struct member (all FIELD offsets are multiples of their type's size; `tools/avetcp/overlay.py <unit> --align` checks). 53 functions rose; the 15 that scored lower keep m2c's byte form through `FIELD_B` (`tools/avetcp/fieldform.py <unit> <fn>...` switches functions).
- **Overlays add nothing on top of that.** Typing every hot base pointer per function (`tools/avetcp/fnover.py <unit> <fn>`: a typedef'd overlay struct per base, accesses rewritten as `((Ov *)(base))->mXX`) compiles identically to the indexed FIELD in every function that uses it; on the FIELD_B functions it was 1 up, 8 down (kept only for ppp fn_800761B8, 75.8 -> 77.1%). Pass 3's tcp_output jump came with its hand rewrite, not the overlay alone.
- **Typing a global as a struct didn't help** either (`tools/avetcp/globover.py`; TcpState's 83 accesses in unk_80093978: 1 up, 2 down, reverted). The original's `lwz @l` table load is still unexplained.
- **Unused locals:** only the deliberate frame fillers remain (`tools/avetcp/unusedlocals.py <unit>`).
- **m2c `--reg-vars saved`** gives more locals, not fewer (TCP input: 149 vs 114), so re-drafting doesn't fix the oversized frames.
- **What's left is hand work:** rewrite the m2c-shaped functions with few temporaries, biggest first (fn_80096910 TCP input 6 KB 51%, fn_8007BDA8 LCP options 0%, fn_8008B4A8 44%, fn_8007CA9C 64%, then the 60–80% functions).

Tools added: overlay.py (FIELD accesses grouped by base, `--align`), fieldform.py (per-function FIELD/FIELD_B), fnover.py (per-function overlays), globover.py + structgen.py (global struct overlays), unusedlocals.py.

## Polish pass 5 (hand rewrites)

Eleven functions rewritten from the asm, none dropped: fn_8007BDA8 (LCP option check) 0 -> 100%, fn_8007C680 (read from a piece list) 65 -> 100%, fn_8007B768 55 -> 98.7%, fn_8007B8C4 69 -> 94.8%, fn_8007BBBC 18 -> 93%, fn_8007520C 23 -> 90.8%, fn_800753EC (IPCP option check) 82.5 -> 98.5%, fn_80090C08 (IPv6 neighbour send) 41.5 -> 97.5%, fn_80083C08 (DIX output) 42 -> 95.6%. Units: unk_8007B768 57 -> 78.7%, unk_80074D74 64 -> 77.5%, unk_800909E8 78.5 -> 82.2%, dix 63 -> 70.9%.

Patterns:
- **Short returns:** GC/1.2.5 doesn't sign-extend a `short` return in the callee; the caller does. A function every caller `extsh`es after the call returns `s16`, even though its body ends in a plain `mr r3`. Declare it `s16` in prototype and definition (fn_8007C680, fn_8007BDA8). If that costs the callee a little, rewrite the callee rather than casting at the call: a `(s16)` cast at the call site extends immediately and reshuffles the caller's registers.
- **min():** `n = (a < b) ? a : b;` reproduces the original's load-then-conditional-move; `n = b; if (a < n) n = a;` adds a copy.
- **Option getters:** the LCP/IPCP readers are one macro each: `fn_8007C680(cur, &buf, N) != N ? -1 : value` (16-bit: `(u16)fn_8007D590(&buf)`, 32-bit: `fn_8007D5B0(&buf)` with 0 on failure, 8-bit: `(s16)byte`).
- **One variable, two roles:** where the original reuses one saved register for two values (fn_8007B768's last option type and inner counter), it's one s16 variable in the source; m2c splits it in two.
- **Register numbers follow declaration order** in these functions: the first-declared local gets the highest saved register. Stack slots don't follow it reliably (several orders score the same).
- **Signed compare of a byte:** `(s32)p[0x30] == 5` gives `cmpwi`; `p[0x30] == 5` gives `cmplwi`.
- **Duplicated blocks with their own stack slots** (fn_80090C08's drop-and-report, twice) are a `static inline` helper: each inlined copy gets its own locals.

Left, by missing bytes: fn_80096910 (TCP input, 6 KB, 50.6%; ~1660 lines of asm, needs a section-by-section rewrite of its own), fn_8007CA9C (2.8 KB, 64%), fn_8008B4A8 (IPv6 extension headers, 1.5 KB, 44%), fn_800762BC (73%), fn_8007F22C (73%), fn_80078758 (83%), fn_8009A948 (62%), fn_80098520 (72%), fn_8008100C (61%), fn_80080034 (56%), fn_8008C21C (48%), fn_80091890 (70%).

## Polish pass 6 (hand rewrites of the three biggest gaps)

| Function | What it is | Before | After |
|---|---|---|---|
| fn_80096910 (unk_80093978) | TCP input (BSD tcp_input), 6 KB | 50.6% | 98.1% (frame 0x78 as the original) |
| fn_8007CA9C (unk_8007B768) | MD5Transform (RFC 1321) | 63.9% | 99.4% (size exact; only the Decode loop's registers differ) |
| fn_8008B4A8 (unk_8008B3BC) | IPv6 input: extension headers, reassembly, dispatch | 44.0% | 91.4% |

Units: unk_80093978 73.4 -> 83.7%, unk_8007B768 78.7 -> 91.4%, unk_8008B3BC 76.1 -> 79.4%.

Patterns:
- **Write recognised code from its reference.** tcp_input follows BSD's
  structure (findpcb loop, LISTEN/SYN_SENT cases, trimthenstep6, the trim,
  RST/ACK processing, step6, dodata, FIN, dropafterack/dropwithreset);
  fn_8007CA5C/fn_8007CA9C are MD5Init/MD5Transform written with the RFC's
  F/G/H/I and FF..II macros and its Decode loop inline. Writing the whole
  function this way took both from ~50-60% to 94-99% in one step.
- **A pointer to a stack struct kept in a register** (`TcpHdr *th = &hdr;`,
  used for the pointer arguments and the seq/ack byte-swap copies) is what
  makes the original hold `&hdr` in a saved register: 95.8 -> 97.5%.
- **Labels inside a switch place the code there:** tcp_input's
  `trimthenstep6:` block sits at the end of the SYN_SENT case, ending in
  `goto step6`; moving it there took 93.8 -> 95.8%.
- **`x = MIN(x + y, c)` then store** (the clamp assigned back to its
  variable) gives the original's `bge; b; mr` shape; the ternary inside the
  store expression doesn't.
- **Return types the caller tests as `s16` should be `s16` in the
  prototype and the definition** (fn_80098304, fn_80096358, fn_8008BA90,
  fn_8008BE08, fn_8008FEA0, fn_8008FEBC, fn_80090004): a `(s16)` cast on an
  `s32` return adds a second `extsh`. Check the callee's own score after the
  change: fn_8008EB7C dropped 100 -> 87.5% with an `s16` return and was put
  back.
- **u16 parameters:** fn_80096358's port arguments are loaded `lhz` and
  passed raw by both callers, so its parameters are `u16`; this also raised
  its other caller fn_80095628.
- **Checksum returns u16:** fn_80088AB4 is the checksum; declared `u16` its
  test becomes the original's `clrlwi.`.
- **A switch over a sparse set compiles to a jump table only with enough
  explicit cases:** listing the delivered protocols (6, 0x11, 0x3A) next to
  `default` in fn_8008B4A8's extension-header switch gave the table.
- **A shared exit block placed where the original has it:** in fn_8008B4A8,
  `done:` inside `if (delivered == 1) { ... }` right after the raw-socket
  loop (87.7 -> 91.4%).
- **Not solved:** which of tcp_input's low-use locals is spilled (the
  original spills the saved flags to sp2C and keeps needoutput in r14; ours
  the reverse; declaration order, `register`, `volatile` and a stack struct
  didn't move it); fn_8008FBCC's argument (the original calls it without a
  prototype, so the int goes in raw; a cast makes an indirect call);
  fn_80093B3C's ninth argument on the stack with r9/r10 untouched.

## Polish pass 7

Six functions rewritten by hand; none dropped anywhere.

| Function | Unit | Before → after | What it is |
|---|---|---|---|
| fn_8007E6FC | unk_8007D614 | 27.4 → 99.8% | PPP link config from the settings (fills a 0x28-byte struct for fn_80072D04) |
| fn_80074A08 | unk_800736C0 | 39.4 → 89.3% | IPV6CP FSM definition setup |
| fn_8007B0A8 | unk_8007A06C | 41.0 → 89.0% | LCP FSM definition setup |
| fn_8008C21C | unk_8008B3BC | 48.5 → 89.1% | IPv6 fragmentation |
| fn_80079AAC | ppp | 37.8 → 83.1% | IPCP FSM definition setup |
| fn_8008398C | dix | 56.5 → 74.6% | Ethernet II receive (protocol lookup, receive slots) |

Patterns:
- **A struct whose only use is `&local`:** m2c drafts it as separate locals, and the compiler then drops the stores it can't see used (fn_8007E6FC compiled to 116 of 404 bytes). Declare one struct local.
- **Unused leading parameter:** if the asm takes its arguments from r4/r5, the function has an unused first parameter (check the callers: ppp.c already passed three).
- **Value chains:** `x == 0 ? 0 : x == 1 ? 1 : 0` ternaries match the original's compare chains better than if/else with a shared temporary (98.9 → 99.8%).
- **FSM definitions** (LCP lbl_804A0BE8, IPCP lbl_804A0B10, IPV6CP lbl_804A06A0): `{ void *mName; u16 mProto; s16 mMaxCode; s8 m8..mB; s32 mTimeout; void *mFuncs[11]; OptSet mLocal, mPeer; }`, with `OptSet { s16 mCount; Tmpl mWant, mAllow; }` and the template copied by struct assignment. The protocol field is unsigned (`lis 1; subi` builds 0x8021/0x8057/0xC021). The name is a small `.sdata2` string: declaring it with its size (`extern const char x[8]`) gives the original's `li r0, x@sda21`. For IPCP, though, the sized declaration lost the `stwu` store and scored worse (71 against 50%), so ppp.c keeps `extern u8 lbl_804D9F28[]`.
- **Lists walked with a trailing pointer:** the original indexes `(u8 *)list + i * 12` and reads at +0xC, i.e. `((IoVec *)((u8 *)list + i * 12))[1]` (fn_8008C21C 87.6 → 89.1%).
- **Stack object order:** swapping two struct locals' declarations swapped their slots (fn_8008C21C).
- **A duplicated lookup loop:** in fn_8008398C a `static inline` helper scored best (74.5%) even though its locals shift the stack by 4. The inline goto form gets the size exact and the stack right but scores 73.5%. The rest is register assignment.

## Polish pass 8: near-misses to 100%

Aim: exact matches (progress counts only 100% functions). Worked from the
90–99.99% list, highest first. Patterns that closed functions:

- **`0xFF` byte constants:** a store of 0xFF through an `s8*` compiles to
  `li rX, -1`; the original's `li rX, 0xff` needs the store through `u8*`.
- **Frame size and slot position:** GC/1.2.5 gives each named local a slot,
  so an unused `s32 unused;` declared *before* an address-taken local moves
  that local up by 4 and grows the frame by 8; declared after, it fills the
  frame below. `tools/avetcp/framefit.py <unit> <fn>...` tries one or two
  fillers at the top or bottom of the declarations (and dropping unused
  locals), keeping the best. A buffer passed to a status call can be bigger
  than one word (`s32 sp8[7]` gave a 0x28 frame).
- **A table's address kept in a saved register:** where the original loads
  `lis/addi r31, lbl@...` before a call and reuses r31 after, the source read
  the global through a local: `u8 *st = lbl_X;` declared first.
  `tools/avetcp/localbase.py <unit> <fn>...` tries this per global.
- **Two-statement pointer arithmetic:** `u = &table[n];` as
  `u = table; u += n;`, `p = mem + k;` as `p = mem; p += k;`, and
  `a + b + c` as `t = a + b; t += c;` reproduce the original's register use
  (the destination loaded first, then accumulated).
  `tools/avetcp/splitassign.py <unit> <fn>...` tries these one assignment at
  a time.
- **Lost or invented arguments (m2c):** "unused" parameters are often passed
  straight through (memcmp's two pointers in fn_80090004; a callback called
  with the caller's argument, not the object it was loaded from); a call
  written `f(x, x)` is usually `f(x)` (fn_80077B3C); the IP queue send takes
  three arguments. Check the call's r3–r8 against the asm.
- **Store widths:** `*(u16 *)p = 0`, `*(u32 *)p = OSGetTick()` where m2c wrote
  a byte store.
- **Return types:** a function whose original doesn't truncate its result
  returns the callee's type (fn_80088AB4 is u16 like the checksums it
  returns).
- **Walking from a struct's base:** a pointer that starts at the struct and
  stores at a fixed offset (`t = (u16*)e; t[0x26] = ...; t++`) where the
  original's stores are `sth r0, 0x4c(r6)`.

Resisted (register allocation the levers above don't move): constant
registers in fn_800A0FD4/DHCP_request_nb/fn_800A254C, the r3 vs r4 temp in
fn_80088C80/fn_800A1F7C, the ent/dev and spill choices noted in earlier
passes, fn_8007E6FC's struct slot (it sits 4 bytes higher than the
original's; reordering and widening didn't move it), fn_80085090/8008510C's
separate sign-extended index (a separate index variable and an s32 parameter
both failed).

## Polish pass 9

Six more functions exact (fn_80084F54, fn_800A3574, fn_8007261C, fn_80087644, fn_800A2B58, fn_800A2BFC), 21 up, none down. No unit became Matching: the closest (unk_80084800, unk_800A3F0C) still have 3–5 functions at 93–99% held by register choice.

- **New tool `tools/avetcp/slotfit.py <unit> <fn>...`:** searches orders of a function's leading plain declarations (cast initializers allowed, no calls) plus up to two fillers (`s16`/`s32`), keeping the best score. It found the layouts for four of the six (slot and frame misses the order rules don't predict). Run it on any function whose diff is only stack offsets or the frame size.
- **A call through a generic `s32 (*)()` op whose result the original leaves unextended** is an `s16`-returning call: cast at the call, `((s16 (*)(s16))e->mOps.mMtu)(kind)` (fn_80084F54). Combined with a ternary min inside `if (x != 0)` it reproduces the `beq`/`bge`/`b`/`mr` tail.
- **`if (a < 0 || !(a < count)) return;`** gives the `blt`-into-code + `b` past shape (fn_80084800, 93.8 → 96.7%).
- **One variable, two roles (again):** fn_800A4318 reuses `hdr` for `s->mMac` (`hdr = s->mMac;` before the peer copy), which fixes its saved-register order (90.2 → 95.2%).
- **The pass-8 tools (splitassign/localbase/framefit) are spent:** a sweep over 4 units changed 5 functions by 1–2 points and none to 100%; it was stopped early.
- Resisted: fn_8009E58C/fn_8009E4F0 (frame 8 bytes bigger than the original's with no named locals; a result local, param reuse and an extra local didn't shrink it), fn_8008489C/fn_800848F0 (the final `total == stored` clamp's `beq`/`b`), fn_800A400C (the table base goes through r0), fn_800A4318's two load placements, fn_8007F94C (r5 vs r7), fn_8008A47C.

## Polish pass 10

Three more functions exact (fn_80085090, fn_8008510C in unk_80084800; fn_800A3F0C in unk_800A3F0C), three up from a slotfit sweep (fn_80087154 98.3%, fn_8008ADD0 98.0%, fn_8009436C 97.7%), none down. No unit became Matching.

- **slotfit coverage:** pass 10 ran slotfit on the 33 functions at 95–99.99% that pass 9 hadn't (all units). Three improved, none to 100%; seven have no plain declaration block for it to reorder.
- **A pass-through call that forwards an `s16` unextended:** the op takes an `s16` first parameter. With a generic `s32 (*)()` op the default promotion sign-extends `n` into r3 and the index then reuses r3; casting the op to `s32 (*)(s16, s32, s32, s32)` keeps r3 raw and puts the extended index in its own register (fn_80085090, fn_8008510C, 99.5 → 100%).
- **A parameter in the middle of the saved-register order is a local copy:** fn_800A3F0C's `tags` sits between the locals (r28) while `len` stays lowest (r25); `u8* tags = tagsIn;` declared between `found` and `i`, with `s` before `found`, gives the original's order (98.1 → 100%).
- **objdiff vs report.json disagree on small gains:** fn_800A4114 at 99.64% in odiff (frame fixed by dropping `unused0` and moving `result` before `payload`) reads 99.22% in report.json against 99.3% before, so it was reverted. Check report.json before keeping a near-100 change.
- Resisted (register colouring, nothing above moved them): fn_8008489C/fn_800848F0's total-vs-len registers (the `(total != stored) ? total : stored` form fixes the branch shape but not the colours), fn_80084800's pkt copy (r9 vs r4), fn_800A4114's `result` sharing `s`'s register, fn_800A45AC's table base through r0 (seven forms), fn_800A4464's argument load order (`&s->mFrame[0]`, a byte offset and an unprototyped call all the same), fn_8007EA24 (its parameters land in r27/r28 not r30/r31: K&R definition, parameter copies and orders, a chained `have = ok = 0` in GETBYTE all unchanged; the original keeps `have = ok` as a register copy), fn_8008190C (register order inside PKT_RESOLVE).

## Polish pass 11

Fifteen more functions exact, 26 up in all, none down (report.json against a baseline built on main 9aea23ae): if_config, fn_8009CC5C, fn_800A1F7C, fn_800A2FE0, fn_800A3B84, fn_80076E60, fn_80077CFC, fn_80077DF0, fn_80072ECC, fn_8007D8B4, fn_80088B20, fn_80088E50, fn_80090F04, fn_80090FB8, fn_8009976C. No new unit is Matching (the closest, unk_8007EA24, is one function at 96.5%).

- **The pass-8 tools, finished:** splitassign/localbase/framefit over every unit's 90–99.99% functions. Only fn_80072ECC reached 100% (and three rose); the tools are spent.
- **New `tools/avetcp/rmwfit.py <unit>...`:** rewrites m2c's byte read-modify-writes `FIELD(p, u8 *, o) = (u8) (FIELD(p, u8 *, o) | c);` as `FIELD(p, u8 *, o) |= c;` one at a time, keeping each only if its function doesn't fall. The plain form lets the compiler fold the address into an update load (`lbzu`); the compound form indexes the base like the original. Run over all six units that had the form: fn_80076E60, fn_8007D8B4 and fn_8009976C went to 100%, fn_80076E88 42 -> 75%.
- **Calls with a lost argument:** a callee whose registers are all shifted by one, or a value compared and then left in the next argument register, is a call m2c gave too few arguments (if_config's fn_8008E154 takes the prefix it just range-checked; fn_80088B20 passes the field it tested; ETHSendAsync takes the length).
- **Real parameter lists:** a function that reads its data from r5 or r6 has unused leading parameters (fn_80077DF0 takes three, fn_80077CFC four; m2c's `arg2`/`arg3` names were the hint).
- **A value read once, used twice:** the original reads a field into one register and both adds it and passes it; ours re-read it. A block-local `u8 *buf = ...;` reproduces it.
- **Local copies of parameters set the saved-register order:** `u8 *p = tags;` (fn_800A3B84), `u8 *f = frame;` (fn_800A2FE0), `s32 len = d->mLen;` (fn_800A1F7C).
- **Frames 0x18–0x20 too small:** a real stack buffer (fn_80090F04's two buffers are 0x10 and 0x18 bytes) or an unused one declared first (fn_80090FB8: `u8 pad[0x18];`).
- **s16 results:** a local or a function that holds an s16 call result without `extsh` is itself s16 (fn_80090F04 returns s16; fn_80088B20 returns s16, as its callers declare); conversely the original compares an s16 global loaded into r3 with `extsh.` when written `(s16)(s32) lbl` (fn_80072404/fn_80072C28 to 99.8%, r3 vs r0 left).
- **Unextended callee results:** when the original compares an `extsh`ed copy but subtracts from the raw r3, the callee is declared s32 and the test casts: `s32 t = f(); if ((s16) t < 0x28) ...; return t - 0x28;` (fn_80088E50).
- **Case blocks follow source order:** fn_80072404's switch lists its cases 1..5 in order.
- **Increment in place:** `(*p)++` (or `*p += 1`) reloads the halfword like the original where `*p = *p + 1` reused the compared value (fn_8009CC5C).
- **odiff vs report.json:** in several units odiff scores some untouched functions lower than report.json does (fn_800882E4, fn_8007275C, fn_80072544, fn_80072D04 read the same on the pre-pass file). Judge drops by report.json, not by odiff.

Also from the host lane's ETH/MDM landing: ether.c's ETHSetMACAddr passes the configured MAC (`lbl_804D8CD4`), and ETHSendAsync has eth.h's three parameters (the length through a local, which keeps fn_800A1F7C at 100%).

## Polish pass 12

31 functions newly exact, 98 up, none down (report.json, against the start-of-pass baseline). No unit became Matching.

**Tools** (all keep a change only if no function in the unit drops; judge the result by report.json):
- `rmwfit.py` now takes every integer field type and `| & ^ + -`: the six 56-byte `ppp` option setters (fn_80079D14…fn_80079E2C) went 91.3 -> 100% from `FIELD(p, s16 *, 4) |= 0x800`.
- New `protofit.py <unit>...`: replaces unprototyped `s32 fn_X();` declarations with the definition's real signature when it has short parameters or a short return. Unprototyped calls promote short arguments (an extra extsh before the call).
- New `retfit.py <unit>...`: tries `s16` for each `s32`-returning definition (and the unit's own prototypes). A function the original compiled without an extsh before its return returns `s16` (the caller extends). fn_80088CF8, fn_80088D58, dns_set_server, fn_800873DC.
- New `sdafit.py <unit>...`: gives unsized small-data externs (`extern u8 lbl_804DXXXX[];`) their size from symbols.txt, which switches them to r13-relative addressing and changes register use (fn_80072544 87.6 -> 100%).
- All four score a whole unit with one `objdiff-cli diff` run (every symbol's `match_percent` is in its JSON), so a unit takes seconds.

**Patterns that closed functions:**
- **m2c drops arguments already in r3.** A value tested and then passed on (`if (g) fn(g)`, `x = g; if (x < 0) …; fn(x)`) shows as `lha r3, g` / `extsh. r0, r3` before the call: pass it explicitly (fn_80072404, fn_80072C28, fn_80072BB4, fn_800A254C, fn_80088C80, fn_80089FB8).
- **Arguments the original never sets.** When the original call sets only r5 (or only r4–r6), the callee's leading parameters are whatever the registers hold: pass uninitialized locals (fn_8007E528 → `fn_800770E4(user, passwd, p)`).
- **Missing parameters in our own definitions.** A function that reads its last argument from r6 has an unused third parameter (fn_8009269C, fn_800920B8). Its stack buffers then follow from the m2c names (`sp28` = 0x28): size them as arrays (`u32 sp28[2]`).
- **Pass-through short parameters.** An `s16` parameter passed on to an `s16` parameter goes unextended only if both are `s16` (fn_800920B8 → fn_80092190, fn_80092390).
- **A typed struct pointer instead of FIELD() on the parameter** keeps the base in the saved register; FIELD() makes the compiler hoist the field address (`addi r31, r3, 0xcc`): fn_8009A2B8, fn_8009A308, fn_80079F90, fn_80072D04.
- **A global's address held in a local** gives the original's `addi r0, …` / `mr r3, r0` (fn_800A2D80, fn_800A2F2C: `EtherIf* e = &gEth;`).
- **Compare through the local.** `temp = fn(...); if (temp != g)` gives `cmpw r3, r0` where `fn(...) != g` (either order) gives `cmpw r0, r3` (fn_80072B1C).
- **OSGetTime divides:** `s64 t = OSGetTime(); *(u32 *)p = t / (bus >> 2);` (fn_80073DB4, fn_80073DF8: the divisor is `(bus >> 2) / 1000`, not `bus / 4000`).
- **Byte buffers m2c typed as words:** dns's `m1C` is the name buffer (`s8 m1C[0x100]`, cleared with `[0] = 0`).
- **Unsigned divide by a constant** (`mulhwu`) means the dividend is unsigned (fn_8007B5D8's `u32 spC`).

**Tried without effect:** a struct or a separate return copy for fn_8007C79C's `addi r3, r5, 0`; declaration orders for fn_80099BAC's r4/r5 swap; `AT_TcpParam.mCount` for `FIELD(&AT_TcpParam, s16 *, 4)` (0 of 24 kept); an inline accessor or one shared variable for the `lha r3` tests (before the dropped-argument fix); the ternary min in fn_800966A8/fn_8007C570 (lower); the `bge`/`b` empty-if shape in fn_800753EC (still unsolved).

## Polish pass 13

7 functions newly exact, 38 up, none down (report.json, against the start-of-pass baseline). No unit became Matching.

**Tools:** the pass-12 tools (sdafit, protofit, retfit) over every unit kept nothing (0 kept everywhere): they're used up. Two new searches over a function's leading plain declarations, both scored with `tools/codegen/odiff.py`:
- `tools/avetcp/permfit.py <unit> <fn> [nfixed]`: every order of the last five declarations (or all after the first `nfixed`). fn_80093630 97.8 -> 100%, fn_8009CB7C 94.2 -> 100%, plus 18 raised.
- `tools/avetcp/swapfit.py <unit> <fn>`: pairwise-swap hill-climb, any number of declarations. fn_8008B19C (98.9 -> 100%), fn_80086410 (94.8 -> 100%), plus 13 raised.
Saved registers are given out by declaration order (first-declared highest), so a diff that's only a permutation of r23–r31 is usually closed by one of these. Both are generalized as `tools/codegen/declfit.py <unit> <symbol> [--perm N] [--dry]` (any module, C or C++, wrappers and `source=` shared files followed; see docs/main_dol_status.md). Volatile registers (r3–r12) and byte temporaries don't follow declaration order: fn_8008ADD0, fn_8008F86C and fn_8008A0B0's sock/n swap resisted every order.

**By hand:**
- **fn_8008A538:** the loop locals' order k, n, a (the target's r25, r24, r23).
- **fn_80089944:** using the `gIp` macro directly instead of copying it to a local keeps the table address in the `lis` register (`addi r10, r10, …`). The same change made fn_8008A0B0 worse (90%), and a sweep of every `T *v = (T *)lbl_X;` copy kept nothing.
- **fn_80086DE0:** the compression-pointer offset written as `((c & ~0xC0) << 8) | (p[1] & 0xFF)` (high byte first) and `p += c + 1;` placed between `n = n + c;` and `n += 1;`.
- **fn_8008A0B0:** `for (i = 0; i < n; i++, e++)` instead of `e++` in the body (99.29 -> 99.59%).
- **fn_8007B768:** the cursor is the address-taken parameter `&arg2`, not a local copy, then slotfit for the frame (98.70 -> 98.74%).

**Tried without effect:** inline `In6*` predicates for fn_8008F86C's scope chain (61%: the m2c flag form is the original's shape); fn_8008489C's tail as if/assign, switch, or with s16 ternary arms (all worse); `c` reloaded at fn_80086EBC's loop head (81%); `k` as s32/u8/s8/u16 in fn_8007B768.

## Polish pass 14 (mid band, 60-90%)

28 functions made exact by hand from the asm; 40 up in all, 0 down (report.json). No new unit Matching.

Patterns that closed them:
- **Forwarding wrappers take their callee's real parameters** (m2c drafted them with no parameters and passed zeros): `s32 fn_80082254(s16 a, s32 b) { return fn_80082AFC(a, b); }`. Use the callee's exact types (an `s16` stays unextended), and return its result. Same for fn_80082274/344/364, fn_8008AC64, fn_8008E6E0.
- **Unused leading parameters:** if the body reads r4 first, the function has an unused first parameter (fn_80074BAC).
- **Callers show the real signature:** `DHCP_get_gateway` is `(s32 unused, void *addr)`, as the game's mpsNetwork.inc calls it. fn_80088A30 takes six parameters `(list, to, from, opt, b, proto)`, as its callers pass them. Grep the callers before trusting m2c's parameter list.
- **Counted searches are `for` loops with an int index:** a u16-count `mtctr`/`bdnz` loop comes from `for (i = 0; i < count; i++) { ... break; }` (fn_800738A0, fn_800738D8, fn_800741C8, where the compiler unrolled 8 entries). m2c's goto/decrement form doesn't give `bdnz`.
- **Bottom-tested loops** (`b` to the test, body, test at the end) are `while (n > 0) {...}` or `while (n != 0) {...}` (fn_8008364C, fn_8007E154).
- **Volatile scratch registers follow assignment order** for loop pointers and indices. Swapping two assignments closed fn_800738D8; `tools/avetcp/asgfit.py <unit> <fn> "<stmt>" ...` tries all orders of a run of assignments.
- **Stores the original keeps before a load:** `DHCP_get_gateway`/`DHCP_get_dns` write the error global through a volatile access (`DHCP_ERR_V`) only in those two functions; making the global itself volatile lowered DHCP_init.
- **A typed struct pointer stops the field-address hoist** (fn_800744C0, fn_8007FC5C, fn_8009C314). A one-bit flag at 0x204 read with `extrwi` and cleared with `rlwimi` is a `u8 m : 1` bitfield.
- **Duplicated tests are an inlined helper:** fn_8007FC5C inlines fn_8007FC38, and fn_8009C314's `flag ? a : b + a` is an inline returning the pending bytes.
- **Local base pointers** to a global's address (`DnsState *d = &gDns;`) for dns_close, dns_term, fn_80086398, fn_80093978 and fn_800821D4; in dns_term the table load also moves after the call.
- **Reuse the parameter as the cursor:** fn_800868BC advances `dst` itself instead of a separate `out`.
- **Six paired `lwz`/`stw` are one struct assignment** (fn_8007B6C4: `*(LcpOptBlock *)(t + 0x1C) = *(LcpOptBlock *)(t + 4)`).
- **Frame and slot fillers:** an unused local fixes an 8-byte-short frame (fn_800821D4); `s32 spC; s32 fill;` in that order puts spC at 0xC (fn_800724A8).
- **Block order of a retry loop:** `if (A) goto retry; if (B == 1) goto receive; retry: ...; goto loop; receive:` gives the original's placement (fn_800724A8).
- **A min written as a ternary** into one `s16` local (fn_8007C570, fn_800966A8).
- **A counted multiply-accumulate as separate `r +=` statements** gives the original's add order (fn_80073840).

Resisted this pass: fn_800745C8/fn_800746F8 (98%, base and loop pointer swapped, no declaration or assignment order fixes it); fn_80086740/fn_80086800 (91%, the compiler folds `n + 0xC` back into `n` and keeps `n` live); fn_8007E058 (88%, the string lengths need an int-returning fn_800748E0 declaration, which would change other functions); fn_80088A30 (97%, an `extsh` after fn_8008BF48 whose `s16` declaration the rest of the file needs); fn_80083E78 (92%), fn_8009DCDC (97%), fn_80073E7C (92%), DHCP_hostname (96%).

## Polish pass 15 (IPCP/LCP twins, DIX, neighbour tables)

unk_80074D74 (IPCP) and unk_8007A06C (LCP) are near-identical twins: fix a function once, then port it with the offset (0x1C vs 0x28), scratch byte (`PP_tpp_c`, a file-local static in each: 0x804D8B4C vs 0x804D8B84) and callee names changed.

- **The option-kind mapping is an inline function with early returns** (`OptKind`): `if (k < 8) return k; ok = 0; if (k >= 0x80 && k < 0x90) ok = 1; if (ok) return k - 0x78; return 0;` on a `u32` k. An inlined early `return` is what gives the original's `bge`/`b` shape; the same block written as statements or a macro gives `blt`. The reverse mapping (`OptCode`: `< 8` as is, `< 0x20` plus 0x78, else 0) is the same kind of helper.
- **A function inlined into its neighbour:** fn_80075638 contains fn_80075734's body (it even reuses the condition register of its own null test). Both call one `static inline` helper (`OptAddAll`); the helper's parameter evaluation order (the mask read before the null test) only comes out right as a helper, not as a statement macro.
- **`&arg2` instead of a local copy** of a cursor parameter, plus a slotfit filler, fixed the frame of fn_80074D74/fn_8007A06C.
- **Callee parameter types follow the caller's extensions:** fn_800757FC/fn_8007AE44 take `s32` kind and length (the caller passes values up to 0x97 unextended, and the callee uses them without `extsh`/`clrlwi`). Declaring them `s8` made every caller add an `extsb`.
- **Loops that jump to their test first are `for`/`while` loops,** and `cur`-driven reads as the loop condition (`while ((c = READ8(&cur)) != -1)`) give the rotated shape of fn_800750C0.
- **One temporary copied to two variables:** `init = x; min1 = init; min2 = init;` gives `lha r0; mr; mr`, where `min1 = min2 = x` loads straight into one of them (fn_800933D8, 98.4 → 100%).
- **Stores through a typed struct pointer stop the field-address hoist** (`addi rX, base, off; sth r0, 0(rX)`): fn_800938A8 80 → 100% with only an `Nd6Params *`.
- **Declaration order moves scratch registers too,** not only saved ones (fn_80083F0C, 99.3 → 100%).
- **OSDisableInterrupts' result goes to OSRestoreInterrupts** (m2c drops it); **driver callbacks get the key and type** already in r3/r4.
- **DIX state:** lbl_804A2220 is one block (`DixAll` in dix.c: driver/entry/protocol/slot counts at 0x0–0x6, their tables at 0x8–0x14); DixDriver has mInit 0x0, mClose 0x8, mJoin 0xC, mLeave 0x10, mGetMac 0x14.
- **A buffer cursor on the stack is 8 bytes** (`u32 sub[2]`, the fn_800818FC/fn_8008190C sub-cursor). With 16 bytes fn_80091404 was 99.9%; with 8 it is exact.
- **The ND option walkers** (fn_80091574, fn_80091E54, fn_80092764) share one loop: `while (len >= 8) { o = fn_80081840(cur); if (o[1] == 0) return -0x10E; n = o[1] * 8; if ((len -= n) < 0) return -0x10E; ... }`. The `(len -= n) < 0` form gives `subf.`; `(s32)o[0] != 1` gives `cmpwi`.
- **A neighbour lookup as an inline helper** (`Nd6FindByRouter`, `Nd6FindByAddr`) and a typed queue (`Nd6Queue`, entries of 0xC bytes) give fn_800937E0/fn_800931D8 their shapes. `Nd6Neigh` in unk_800909E8.c describes the 0x48-byte neighbour entry.

Resisted: the in-place `extsh r3, r3` of an `s16` index parameter in fn_800841EC/800842DC/800843CC/80083FB8 (ours extends into a new register; an `s32` parameter with casts, direct global use and index forms all failed); the `bne`/`b` empty-then in fn_800750C0/fn_8007A3B8 (98.7%); a saved-register swap with a compiler address temporary in fn_800758FC (99.3%); dix_init's base pointer (96%). Also: the `s16` interface argument of the ND callers (fn_80091D60 → fn_80091E54 → fn_800931D8, and fn_8009269C → fn_80092764) is passed without `extsh` all the way down, so the original had `s16` throughout, including the callees in other units (fn_8008F3BC, fn_80091F24); changing only this unit lowers the callers, so fn_80091E54/fn_80092764/fn_80091574 keep one `extsh r6`. The argument order of `fn_800931D8(addr, opt + 2, n - 2, ifn)` (ours moves the plain arguments first) is still open, as are the r30/r31 swap in fn_80092C18/fn_80092D5C (96%) and the `bne`/`b` null test in fn_800931D8 (99.1%).

**Tool fix:** tools/avetcp/repfn.py matched calls inside an `if (...) {` as definitions and could replace the wrong code; it now requires a definition at column 0.

## Polish pass 16

Newly exact: fn_800745C8, fn_800746F8, fn_8008364C, fn_80092C18, fn_80092D5C, fn_80088A30, fn_8009D258, fn_800A4B40.

- **K&R callees for "short passed unextended" chains.** When every caller passes an `s16` value without `extsh` into a callee that uses it as `short`, the callee is an old-style (K&R) definition: callers see `T f();` and pass the promoted int, the definition converts. fn_800931D8 (the neighbour-cache insert) and fn_80092390 are now K&R; fn_80092764 94.5 → 98.1, fn_80091574 97.5 → 98.1. Callers that the original *did* prototype get a block-scope prototype (`{ extern u8 *fn_800931D8(u32, u32, s16, s16); ... }`), which keeps their old codegen (fn_80091E54). Pass-through interface parameters that are never used as `short` are plain `s32` (fn_80092190, fn_800920B8).
- **K&R does not explain the DIX entry points' in-place `extsh r3, r3`** (fn_80083FB8/800841EC/800842DC/800843CC): K&R definitions compile identically to prototyped ones there, and an `s32` parameter with `(s16)` at each use is worse. Still open.
- **Indexed loops, not walked pointers.** m2c turns `base[i].field` loops into a pointer it bumps by the stride; the original's code is the compiler's own strength reduction of the indexed form. Writing the loop over a typed array (`AveThreadSlot base[]`, `list->mVecs[i]`) closed fn_800745C8, fn_800746F8 and fn_8009D258, and lifted fn_80087D08 92.7 → 95.7 (its source pointer is `(IoVec *)(arg0 + count * sizeof(IoVec))`, reusing the parameter's register).
- **Declaration order matters for scratch registers too** in small leaf functions (fn_8008364C: one swap). declfit over all 85–99.99% functions after pass 15 closed fn_80092C18/fn_80092D5C (the r30/r31 swap) and lifted 11 more; one of its kept orders lowered fn_8008CAB4 in report.json and was reverted, so always confirm with report.json.
- **s16 returns, both ends.** fn_80089A10 returns `s16` (fn_80088A30 to 100%); its caller fn_8008801C then also returns `s16`, or its result gets an `extsh`.
- **The PPP lock as `[0]`** in unk_800A47A0 too (fn_800A4B40 to 100%, fn_800A5788 79 → 83%); in unk_80080034 and unk_8007D614 the address form scores better, so those keep it.
- **Still unexplained:** the direct `lwz rN, AT_TcpParam@l` table load in fn_80099878/fn_800993A4 (a `*(Tcb **)&AT_TcpParam` form compiles the same as the member); fn_8007C640's scratch-register choice (four orders and forms).

## Polish pass 17 (K&R sweep, mid band)

Newly exact: fn_80074794, fn_800791B8, fn_8008B250, fn_80093B3C, DHCP_hostname. Raised 23 more, among them fn_8009A158 31.7 → 99.97, fn_8008D0F4 47.4 → 99.3, fn_8007975C 46.8 → 98.8, fn_8009964C 34.7 → 98.5, fn_8007FE90 45.3 → 98.3, fn_80094D08 45.0 → 93.5, fn_800A4C08 61.1 → 93.0, fn_800A5298 58.6 → 92.9 and fn_8008AEF8 65.6 → 90.6.

- **tools/avetcp/krfit.py** automates the pass-16 K&R finding: `krfit.py fn [fn ...] [--param=N]` tries the definition as K&R (all prototypes become `T fn();`), then each integer parameter as `s16`, across every unit that names the function (and avetcp.h, scoring every unit that includes it). It keeps a change only if nothing in those units drops and something rises. The sweep kept fn_8008190C, fn_800A15C0, fn_8008FBCC and fn_8008D0F4 as K&R. Confirm with report.json, since krfit scores per unit with objdiff.
- **m2c's `(u32)(x + 0x10000) == -1U` means `x == 0xFFFFFFFF`** (`addis rN, rX, 1; cmplwi rN, 0xFFFF`). The m2c form is also wrong as C. Fixed in 11 places (unk_8007A06C, unk_8008A254, unk_8008B3BC, unk_800A47A0).
- **s16 returns propagate:** after fn_8009964C returns `s16`, its caller fn_8009976C must too (api.c already had it that way).
- **strlen (fn_800748E0) returns int.** With `s32 fn_800748E0();` in unk_800A47A0, four of its functions rose. In ether.c the same change makes fn_800A35EC exact but lowers fn_800A33F4 (its frame is rebuilt), so ether keeps `s16` for now.
- **Header builders** (fn_8007975C IPv4, fn_8007FE90 TCP): a local anonymous struct for the header plus `hp = (u8 *)&h`, a clamp written as a ternary (`n = (n < 0x2C) ? n : 0x2C`), and an `u8 fill[0xC]` filler for the frame size. fn_8007C640 gets a block-scope prototype in ppp.c.
- **Fields of a global through a typed cast** (`#define DIAL ((struct DialState *)lbl_804A9118)`) give the original's hoisted field addresses (`addi r28, r30, 0x30`). A typed *local* pointer for the tail of the same function gave the base register the original keeps. A loop whose test sits at the bottom with the entry block after the return is a `while` with the result set after it (fn_800A4C08).
- **Inline helpers where m2c shows `bne X; b found`:** fn_800A5298's space skip (`CfgSkipSpaces`), fn_8009A158's port-in-use scan (`TcpPortInUse`), fn_8008D0F4's link-local test and three-way compare, and fn_8008AEF8's two interface searches (`IfFindByAddr`/`IfFindByNet`, taking the shared list pointer). A version of fn_8008AEF8 with plain `goto` loops was worse.
- **Indexed loop over the macro table** (`DIAL_MACROS[i]`), not a walked pointer, gives the `li r23, 0; slwi; add` strength-reduction prologue (as in pass 16).
- **Still open:** fn_8009A158's stack slot (0xC vs 0x8), fn_8009964C's `t` copy, fn_80094D08's and fn_8008A040's register choice, fn_8008D0F4's arg0/oldE swap, fn_8007FE90's `clrlwi.` merge (a `u16` option length is worse), fn_8008AEF8's count hoist, and the DIX in-place `extsh` (fn_8008437C).

## Polish pass 18 (krfit sweep, the IPv6 address-lookup family, unit data)

Newly exact (13): fn_8007E6FC, fn_8008D0F4, fn_8008EB9C, fn_8008ECAC, fn_8008EDE4, fn_8008EF50, fn_8008F0BC, fn_8008F228, fn_8008F3BC, fn_8008F540, fn_8008F6C8, fn_80090204, fn_800903A8. Raised: fn_80092EA4 73.6 → 99.0, fn_8008FA84 71.2 → 96.7, fn_80093054 65.6 → 93.6, fn_8008F9B4 81.7 → 89.4, plus krfit gains (fn_8008150C, fn_8008A310, fn_8008B4A8, udp_open, fn_8009C528, fn_8008C4F0).

- **krfit over every function with an `s16` parameter** (203 candidates) kept 15 changes (fn_8007E6FC to 100%).
- **The IPv6 address-lookup family (unk_8008B3BC, fn_8008EB9C–fn_8008F6C8)** is one template: `st = lbl_804A22F8;` as a local base, the interface lookup written out (`ifp = *(u8 **)(st + 0x1C); ifp += idx * 0x30;` as two statements, `ifp = NULL` on failure), the three-way compare through `Ip6CmpMtu`, and the alias walk as a `for (a = ..., j = 0; a != NULL && j < count; a = next, j++)` loop. Declarations `st, ifp, j, a` in that order. Address-class tests are inline helpers returning a `s16` set in if/else (`Ip6IsMcast`, `Ip6IsLinkLocal`). fn_8008F540 needs an extra unused local for its frame.
- **Bit-prefix helpers** (fn_80090204/fn_800903A8 compare `bits` of two addresses; fn_8008F6C8 counts common prefix bits): a `while (n > 0)` byte loop, then a `switch (bits % 8)` with one masked compare per case and no `case 0` (it falls to the final `return 0`); declare `n` before `rem`. fn_8008F6C8 is two nested `for` loops (16 bytes, 8 bits) over a `switch (k)`, with `i, k` declared before the `s32` count.
- **unk_8008B3BC's .data objects now have the original's order and sizes** (report.json still scores the section 0%) once fn_8008CAB4's switch has a `case 12: break;` (the original's table has 13 entries, 8/11/12 to the default) and a zero word sits between the first two jump tables: `#pragma explicit_zero_data on` + `__declspec(section ".data") static s32 sIp6Pad = 0;` before fn_8008CAB4. With that layout the three switch functions above lost their last difference (the jump-table label).
- **ND message builders (unk_800909E8 fn_80092EA4, fn_80093054)**: parameter copies declared in reverse register order (`link, ifx, src, tgt, q`), local structs for the ICMPv6 header and the link-layer option, and a block-scope prototype `s32 fn_800818FC(void *, void *, s16)` so the option length passes unextended. Still open: the constant length of the second append (`li r5, 0x18` shared with the `sth`) and fn_80093054's zero register (r28 in the original).
- **Still open:** fn_8009A158 (now exact in report.json), fn_8007975C's `lbz` straight into r5 (six clamp forms), fn_8008A040's index/base register swap (98.9%), fn_8009964C's `t` copy, fn_8008F9B4's parameter-copy order, fn_8008FA84's un-folded `a + 1` in the link-local test.

## Polish pass 19

Two more exact (fn_80099818, fn_80099878), 11 up, none down in report.json.

- **The folded table load.** The original loads the TCB table pointer with one `lis rH, AT_TcpParam@ha; lwz rX, AT_TcpParam@l(rH)`, where ours did `lis; addi; lwz 0(r)`. Tested on small files with GC/1.2.5 (and 1.1–2.0, all the same): every one-expression form of the indexed address (`&gTcbTable[n]`, `gTcbTable + n`, struct members, incomplete arrays, defined or `__declspec` globals) gives the `addi` form. The fold happens only when the table pointer is loaded into a local first and indexed in a second statement:
  `Tcb *t = gTcbTable; t += n;` (or a block `{ Tcb *t_ = gTcbTable; t_ += n; p = (u8 *)t_; }` for a byte-pointer local).
  `tools/avetcp/tcbfit.py <unit> <file>` rewrites each `x = TCB(n);` / `x = ((u8*)&gTcbTable[n]);` site to the two-step form and keeps it if the function's odiff score rises. It closed fn_80099818 and fn_80099878 and raised several others. Check report.json afterwards: two odiff "kept" sites (tcp_receive, tcp_accept) dropped in report.json and were reverted.
  fn_800993A4 doesn't fold in any form (its next statement is a null test that the scheduler interleaves).
- **fn_8009DFD8 / fn_8009E410** (the receive/send completion callbacks, 94.6% → 99.3%): the folded table load, plus calling the callback as `((void (*)(s16, s32))cb)(result, n)`. The original passes `result` raw (s16 on both sides) and `n` extended. Left: `n` is extended into r6 instead of in place in r3 (declfit, K&R and other callback types all tried).
- **Tried, no gain:** fn_80092EA4's shared 0x18 register (a `len` variable, an inline `IoListAdd`, an assignment as the argument); fn_8007FE90's `cmplwi`/`ble` test (`olen` as u16 scored 89%); fn_8007B768's r4/r29 copy (using `k` in the tests: 92–95%).

## Polish pass 20 (the 50–90% band by missing bytes)

Four more exact (fn_80099EB8, fn_8008AC98, fn_800881AC, fn_800888DC), 9 up, none down in report.json. tcbfit.py found no uncovered sites. The band was ranked by size × (100 − score) and rewritten from the asm.

- **TcpState.mNext (0x6)** is where fn_80099EB8's free-entry search starts. The function copies `mNext`, `mCount` and `mTable` into locals, wraps `next` with `if (count <= next) next = 0;` and keeps the oldest TIME_WAIT entry (state 0xA, flag 0x80, the smaller 0x262) as a fallback. m2c had dropped the memset's first argument.
- **Declaration order picks the scratch registers too** (fn_8008AC98, fn_80082384): run declfit with every initializer moved into a statement (it skips declarations that have initializers), and give each loop its own variables instead of reusing one. A helper local that only aliases a global (`st = lbl_804A21F8`) has to stay when the original keeps the global in a register. Using the global directly dropped fn_80082384 from 95% to 76%.
- **ICMPv6 handlers (unk_80087D08)**:
  - `switch (code) { case 0: ...; break; default: return -1; }` gives the original's `beq X; b Y`. An `if` does not.
  - Cases that share the default (`case 3: default: return -1;`) still appear in the compare tree.
  - The order of the source cases sets the order of the blocks. In fn_800882E4 the order is 0x80, 1, 2, 0x85–0x89, `default`, then `case 3: case 4: case 0x81: break;`.
  - Stack slots follow the struct sizes. The 4-byte ICMP header is declared as `{u8 type; s8 code; s16 sum; u32 next;}` (8 bytes) where the original reserved 8.
  - The echo reply reuses `arg0` as the backward source pointer, so the original's register sharing comes out.
- **Inline helpers block reassociation** (ppp.c fn_800779F4, 62% → 99.8%): `lbl + (u16)strlen(s) + 1 + len` was reassociated around the `+ 1`. Writing it as `static inline u16 PppStrSize(void *s) { return (u16)fn_800748E0(s) + 1; }` keeps the original's order.
- **An unsigned constant into a signed field**: `*(u16 *)&def->mProto = 0xC223;` gives the `li` the original has without retyping `mProto`. Retyping it as u16 raised fn_80076D20 but dropped fn_80079AAC (83 → 79 in report.json). PppOptTmpl, PppOptSet and PppFsmDef now sit at the top of ppp.c.
- **odiff vs report.json**: odiff showed fn_80079AAC at 71% at HEAD where report.json has 83%. Judge only by report.json.
- **Still open:**
  - fn_800886D4 (99.97%): `addr[16]` sits one slot off.
  - fn_800779F4: an r3/r4 swap.
  - fn_800882E4 (97.3%): the frame is 0x80 where the original's is 0x78.
  - fn_80082384 (95.6%): an `mr r30, r0`, and `n4` is in r27 instead of r31.
  - fn_80076D20 (~89%): the timer/fsm order.

## Polish pass 21 (fn_8007E890, routing and ARP rewrites)

Newly exact: fn_8007E890 (60 → 100), fn_8008E714 (→ 100). Raised: fn_8007FCEC 69 → 96.3,
fn_8008D508 61 → 96.6, fn_80082DBC 68 → 97.0, fn_800824DC 64 → 97.45. No unit newly Matching.

Patterns:

- **Record tables are struct copies.** fn_8007E890's two unrolled copies into the table entry
  are `e->rec = rec; e->state = state;` with a 0x40-byte record (unrolled) and a 0x44-byte
  state (looped). Size the structs to get the right copy shape.
- **Keep an index in a local** (`idx = rec.mIdx;`) when the original doesn't reload it after
  a store that could alias.
- **Statement order drives scheduling.** fn_8007FCEC matched further once
  `flags = hdr.mFlags; hlen = ...` moved right after the ack store.
- **Filler local for a short frame.** `s32 fill;` gave fn_8008E714 its missing word.
- **K&R definition plus an s16 prototype at the callee** passes short params through raw.
  When a callee becomes K&R/unprototyped, its existing pass-through wrapper (fn_80082364)
  picks up extsh/extsb; fix it by making the wrapper K&R with s32/u32 params.
- **Inline helper with an early `return e`** gives the "bne + b" loop shape for table
  searches (ArpFind, ArpFindAddr, Rt6IsLinkLocal).
- **A running pointer** (`p = ...; p += len`) builds chained field addresses (ARP sha/spa/tha/tpa).

Left over (register assignment only, unaffected by declaration permutations):
fn_8008D508 (params in r22–r25 in the original), fn_800824DC (h/e/pkt rotated among
r28–r30; a late copy of pkt didn't change it), fn_80082DBC. fn_800886D4 and fn_800779F4
were tried again without gain.

## Polish pass 22 (small functions, the local-base copy)

30 functions up, 25 newly exact, no drops: fn_800727C8, fn_80072840, fn_80074D04,
fn_80077BBC, fn_80078104, fn_8007C45C, fn_8007C640, fn_8007F944, fn_80082384,
fn_80083338, fn_800836B0, dix_init, fn_8008437C, fn_80087B3C, fn_80088F74,
fn_8008B408, fn_8008FBCC, fn_80093AD4, fn_800945E8, fn_80094B04, fn_80094C80,
fn_80094F64, fn_80094FD4, fn_80098254, fn_800984C0. No unit newly complete
(unk_80072404 is down to fn_80072D04 at 98.6%).

- **The local-base copy (`addi r0,…@l; mr rN,r0`) is solved.** When a local takes a
  global's address before an early-return test, write the first use after the test
  as the global itself, not the local: `st = lbl; if (fn(4)) return -9;
  fn_80073514(lbl_804A21F8); … st->…`. The original computes the address straight
  into the saved register. It worked for fn_80082384, fn_80077BBC, dix_init,
  fn_80088F74 (first use a call argument) and fn_80094C80/fn_80094FD4 (first use
  `p = lbl;`). It doesn't work when the first use is `lbl + off` or sits in only
  one branch (fn_80072D04, fn_80094D08); dix_term then gets `lhau`. Scan for
  candidates: an `addi r0, …@l` on our side of an odiff `!` line (~30 functions).
- **Base then `e += i * N` as its own statement** gives `add` + `lha 0(e)` instead of a
  folded `lhax` (fn_8008437C, fn_8008FBCC; FBCC also wanted an s16 load, not a u8).
- **m2c's "irregular" switch with a goto into a shared tail** is a plain switch with
  `break`s and the tail after it; check the asm for a dropped parameter (fn_800727C8
  takes a pointer in r3 that it passes through). With an explicit `case 0:` next to
  `default:`, the compare tree matches (fn_80072840).
- **Struct copies:** typedef `struct { s32 w[6]; }` copies emit the paired lwz/stw
  runs; copy the last two words as two s32 stores when the original interleaves them
  (fn_80074D04).
- **Small expression grids pay:** fn_80087B3C was exact only for
  `for (…; n += c + 1)` with `return --n;` and `n + c + 1 <= 0xFF`; 20 combinations
  went from 70% to 100% in one run.
- **`if (x == 0) { return; }` with an empty body** keeps the `cmplwi` (fn_8007F944).
- **An `if/else` around a whole tail** fixes return-block order where m2c's
  `goto block_N` put `return 0` mid-function (fn_80072D04 97.6 → 98.6%).

Unsolved: the `bne; blr` shape of a nested null check (fn_8007FC38, fn_8007C760:
eight forms tried); an `addi r3,rX,0` return copy of a pointer (fn_8007C79C);
register colouring in fn_80099BAC and fn_8008489C; fn_800882E4's frame (8 bytes too
big; removing v/d/r/val or udp doesn't change it, and 0x8–0x1C holds no referenced
slot); dhcp fn_800A0FD4 schedules `li r3,6` before the first store.

## Polish pass 23 (the mid band)

7 functions up, 1 newly exact (fn_80090850), no drops. Raised: fn_8008C7E4
75 → 99.2%, fn_80082838 63 → 97.3%, fn_80086AD8 77 → 95.3%, fn_80082C34 67 → 87.6%,
fn_80084498 64 → 85.4%, fn_800A4F88 76 → 82.6%. No unit newly complete.

- **Use indexed slot access (`b->mSlot[k].f`), not a slot pointer.** With typed
  structs in place of FIELD() offsets, MWCC strength-reduces the index the way the
  original did. A `PktSlot *s` cursor doesn't (fn_80090850, now exact).
- **Write inline search helpers as bottom-tested `for` loops with two exit
  conditions**, e.g. `for (r = head, i = 0; r && i < max; r = r->mNext, i++)`. This
  reproduces the original `b` to the test (dns FindRecord, arp ArpCacheFind,
  fn_8008C7E4).
- **Declare the callee as `s16`** when the caller does `extsh` on the result. A
  `s32 fn()` declaration plus an `s16` local adds an extra extsh (fn_80084B30 in
  fn_80082838).
- **`switch` with one real case** gives the `beq`/`b` shape where `if (x == 1)` gives
  `bne`. A `case 3:` that m2c rendered as a fall-through into `case 2:` was really a
  duplicated body plus `break` (fn_8008C7E4: 87.8 → 98.1% for both). After that, the
  local declaration order still decides the saved-register colouring. 4! orders are
  cheap to brute-force.
- **Mix a local base with direct global access.** fn_800A4F88 reads most fields
  through `g = &CFG` but the template straight from `CFG.mTmpl`. m2c also passed the
  wrong argument to fn_80075B6C there (it's `arg0`). Check call arguments against
  the asm.
- **Still unsolved: the copy pattern (`addi r0,…@l; mr rN,r0`).** There are about 12
  real cases (scan for both instructions on our side). tools/avetcp/globfit.py
  automates pass 22's rule (`python3 tools/avetcp/globfit.py <unit> <fn>`: for each
  `x = lbl…;` local, it substitutes the global at the first use after the first
  `return`). It kept nothing. For fn_80072D04 (98.6%), the following all failed:
  moving the assignment, initialising at the declaration, indexed forms, the global
  everywhere, and reordering statements. dix_term shows the pattern without any early
  return, so the pass-22 rule isn't the whole story.

## Original names and file layout (PR #1)

NewGBAXL's PR #1 gave AVE-TCP, NETCFG and MDM their original symbol names and split AVE-TCP into
its original files (`tcp.c`, `ppp_fsm.c`, `dhcp.c`, ...), with the `.bss` blobs divided into the
original objects. The code is ours, renamed. Merging it into main needed:

- **Definitions moved below their users.** The PR defined several `.bss` objects (`MboxInfo`,
  `AlarmInfo`, `AT_NdpParam`, `AT_ReasmParam`, `AT_PppTaskParam`) above the functions that use
  them, and MWCC then addresses them from the section base (`...bss.0`) instead of one `lis` per
  symbol. Each file now declares them `extern` at the top and defines them at the end.
- **Struct arguments by address.** With `AT_PppTaskParam` typed as `TimerTask`, a few calls
  passed the struct by value; they pass `&AT_PppTaskParam` or its `mLock`.
- **ethif's queues.** The original addresses `gPppoeRecvQueue`, `gEthSendQueue` and `Dcb` as
  their own symbols in some functions and through `gSendQueue` in others, so `ethif.h` declares
  them separately as well as the `EtherQueues` struct.
- Main's later changes (the `AvtGlobals` struct in `task.c`, the pragmas on `PP_fsm_init` and
  `PP_qdata`) were carried over to the new files.

Left over: `avetcp_init` (96.9% -> 94.6%: `cmplwi` for the build-string test and a changed
`extsh` of `AT_TASK_Init`'s result) and `timeoutproc` (83.5% -> 82.7%, frame size) are slightly
lower than before the merge. Moving the build string and `call_count_461` below `avetcp_init`
didn't help; `call_count_461` is probably a function-local static in the original.
