# Code scope

What makes up the code in `main.dol` and the RELs, and how the English patch affects matching. This was surveyed on 2026-11-16. Byte counts come from `splits.txt` and `symbols.txt`. Library boundaries and dedup figures are **estimates**.

## The translation patch only changes data

The target is the English fan translation, r3 ([DOL-Translations/homeland](https://github.com/DOL-Translations/homeland/releases/tag/r3), originally by krom). It is applied by a `bass` script that overwrites bytes at fixed ISO offsets in the Japanese **Rev 1** image:

- It only rewrites text in place, writing strings and padding the rest with zeros. There are no code hooks, branches, appended code or relocation edits.
- It writes one extra byte, the `E` of `GHEE91`, at disc offset 3.
- None of the 637 patch writes touch `.text`. **Every function should be matchable.**

The units below contain patched strings. Their code can match, but their data sections will differ from retail. The original Japanese bytes were zero-filled, so they can't be recovered from this disc. Counts are patch writes per unit.

| Module | Units (writes) |
|---|---|
| main | `game/memory_card_driver.cpp` (19), `game/KtieEditor.cpp` (14), `game/disc_system.cpp` (5), `game/unk_80016D5C` (3), `game/MenuYesNo.cpp` (2), `game/ktie_editor_digits.cpp` (2), `game/memory_card.cpp` (1) |
| start | `unk_0062EC` (6), `unk_006200` (5), `ModeStartSelectPlayData` (5), `ModeStartCreatePlayData` (5), `ModeStartLoadPlayData` (3), `FramePlayDataInfo_2` (2) |
| alone | `SerLoader_2` (56), `MenuStrategyStatusMy` (15), `unk_001F0C` (12), `CAbio` (7), `MenuStatusSub_Strategy` (5), `Item` (3), `MenuLevelUp_Strategy` (3), `TakeBackBalloon` (3), `unk_002BC8` (3), `FrameEquipStatChange` (2), `FrameMenuShopMoney` (2), `CMoneyItem`, `CMyPlayer_2`, `unk_115430`, `CModeGameFigure` (1 each) |
| client | `FrameEquipStatChange` (28), `unk_001C90` (12), `MenuStrategyStatusMy` (7), `MenuStatusSub_Strategy` (5), `CAbio_2` (4), `Creature` (3), `MenuLevelUp_Strategy` (3), `FrameMenuShopMoney` (2), `Item` (2), `CMoneyItem` (1) |
| server | `unk_001920` (12), `MenuGodTechChaseStrategy` (4), `unk_00C160` (2), `TState_GodSystem` (1) |

**Retargeting to retail is feasible.** You need GHEJ91 **Rev 1**: [Redump 40960](http://redump.org/disc/40960/), SHA-1 `5e74644701364263bdd016d2d54d25dee1436345`. Rev 0 ([Redump 2285](http://redump.org/disc/2285/)) may differ. Every byte outside the patched ranges is already retail, so the splits and symbols should carry over unchanged. Nobody publishes per-file hashes for the DOL or RELs.

Later translation builds (r19+, Discord only) rely on Gecko codes at runtime. They don't change what is on disc.

## main.dol (906 KB of code)

| Region | Bytes | Notes |
|---|---|---|
| Homeland game/engine code, 0x800056A0–0x8004B0CC | 285 KB | The only split part (183 units, nearly all `unk_`). Contains Color, Angle, Frame, mpsCipher, MsgWriter and the Menu/Frame UI framework. |
| Dolphin SDK, 0x8004B0CC–0x80071F20 | 159 KB | The "4-20-2004" SDK (doldecomp/dolsdk2004, matching in TTYD), with OS/GX rebuilt Nov 2004. 96% named; see [sdk.md](sdk.md). |
| ACCESS AVE-TCP 1.27 (May 18 2004), 0x80071F20–0x800A5970 | 214 KB | TCP/IP stack with PPP, IPv6, DNS and modem dial scripts. No public source; 39 API functions named from Nintendont signatures. |
| SDK MDM (modem) + ETH (broadband adapter), 0x800A5970–0x800AC970 | 44 KB | ETH matches (ported from mkdd's `eth.c`). MDM is written from asm, at 99.8%. |
| MusyX 2.0.3 (Factor 5 sound library), 0x800AC970–0x800CD370 | 130 KB | 348 functions in 23 units. Matching sources exist (Pokémon XD / AxioDL musyx); see [musyx.md](musyx.md). |
| Runtime / MSL_C / OdemuExi2 | 63 KB | Identified; matching sources exist (pikmin2, mkgp2). See [runtime.md](runtime.md). |
| MetroTRK | 23 KB | Identified; see [runtime.md](runtime.md). |

**Library names applied (2026-11-17):** 1,088 library functions in `config/GHEE91/symbols.txt` were renamed from `sdk_map.tsv`, `runtime_map.tsv` and `musyx_map.tsv`. Guesses, ambiguous rows and duplicate static names (e.g. `AlarmHandler`) were left as `fn_`. The build still matches.

**Reuse outlook:**
- MSL, Runtime and TRK should come from existing dtk projects.
- The SDK should mostly come from a 2004-era SDK decomp. Expect minor revision diffs.
- AVE-TCP, MDM and ETH (~256 KB) have no public matching source.

## Library code inside the game ranges

A scan on 2026-11-17 compared these ranges against 18 reference symbol maps. It also compiled all of dolsdk2004 with both the game's flags and the SDK's flags and compared masked opcodes. The results are in [`library_scan.tsv`](library_scan.tsv), with guesses marked `GUESS`.

- **`OSAlloc` in main: `game/OSAlloc.cpp`, 0x80017894–0x80017D84. Matching, 12/12 functions (0x4F0 bytes).**
  - It is one game TU, not a library object: it has the per-TU header statics and `__sinit` (0x80017CB8) like every other game unit, so the old `unk_80017894` became this unit whole. It also owns `__OSCurrHeap` (.sdata 0x804D56B8).
  - 8 functions are dolsdk2004 `os/OSAlloc.c` (doldecomp, MIT) release bodies, built with the **game's** flags (GC/2.6, `-O4,s`) as C++ with C linkage. A ninth, `OSDestroyHeap` (0x80017CA4), is the older SDK body that only sets `size = -1`.
  - 2 are game additions, used only by `heaps.cpp`: `OSReferentCellSize` (whole cell size) and `OSAllocFromHeapTail` (searches the free list from its end and carves from the top of the cell). The names are guesses.
- **HVQM4 1.5 in `start.rel` (was `unk_007DC4`).** Sources are based on ShulkMaster/mk-da `src/hvqm4` (CC0-1.0, commit 3d6f177), the same code that SomeJakeGuy/lm-decomp `libs/hvqm4` (from projectPiki/pikmin, CC0) and ellierocks767/lsw1-decomp carry. They build with GC/1.3.2 and mk-da's SDK-style flags (`-O4,p`, `-fp_contract off`) plus the REL's `-sdata 0 -sdata2 0` (`cflags_hvqm4`). `HVQM4Pcm16` matches with GC/1.3.2 but not with GC/1.2.5 or GC/2.6. GC/1.3.2–2.7 score the same on the decoder.
  - **`hvqm4/hvqm4dec.c`** (0x7DC4–0xD584, 22 KB): NonMatching, **27/36 functions, 0x3C04/0x57C0 bytes**. Homeland's build is a variant of 1.5:
    - `VideoState` is 0x81A0 bytes, with two more 70×38 tables `nestMin`/`nestMax` built by the new `MakeNestMinMax`. `GetAotBasis`/`GetAotSumOne` read the basis range from them instead of scanning the 16 samples.
    - `IntraAotBlock`, `GetAotSum`, `GetMCAotSum` and `GetMCAotSumOne` are out-of-line functions again. `GetAotSum` needs an old-style definition to reproduce how `IntraAotBlock` passes `nbasis`.
    - The four `_MotionComp_xx` copies are hand-written word-wise assembly (written as `asm` functions).
    - `MCBlockDecMCNest` picks the nest window by orientation.
    - `spread_PB_descMap` needs a volatile read in `initMCBproc`/`initMCBtype` to reload the stream pointer.
    - Not matching yet (all equivalent apart from register allocation or scheduling): `IpicDcvDec` (0.20), `GetAotBasis` (0.83), `GetAotSumOne` (0.64), `IpicPlaneDec` (0.52, two extra register copies), `PrediAotBlock` (0.41), `MCBlockDecMCNest` (0.58), `MCBlockDecDCNest` (0.44), `HVQM4InitDecoder` (0.88), `HVQM4SetBuffer` (0.96, a u8 mask on the `h_shift` compare).
  - **Sound decoders** (0xD584–0xDE88), four TUs as in mk-da:
    - `HVQM4Pcm16.c` and `HVQM4DecSnd.c` are **Matching** (2/2 and 3/3).
    - `HVQM4DecSnd` allocates a 0x24-byte context through `HVQM4Alloc`/`HVQM4Free` (0x10BFC/0x10C28, hooks at the end of the player code; the names are guesses) and keeps a copy of the format byte at +0x20.
    - `HVQM4Adpcm.c` (0/2) and `HVQM4Adp8x.c` (0/1) are mk-da's source, NonMatching on register allocation.
  - **Player** (0xDE88–0x10C54, ~11 KB), five TUs built with `-inline auto,deferred` (their functions come out in reverse source order; mk-da's player is an older version):
    - `HVQM4PlayerEx.c` (0xDE88–0xF73C), the player thread and its API. `HVQM4Dvd.c` (0xFE54–0x10BAC), the streaming DVD reader (in place of mk-da's SeqFile).
    - `HVQM4Bufa.c` and `HVQM4Bufv.c` (mk-da's, plus a queued-node count) and `HVQM4Mem.c` (the `HVQM4Alloc`/`HVQM4Free` hooks, default OS heap 3, not deferred) are **Matching**.
- **Minor:** `Font.cpp` (`Font.cpp`) contains a near-copy of DEMOPuts `LoadSheet` (0x8002D390).
- **Nothing else.** The TFH* model/f-curve system and TCellArray are Chunsoft's own code. The alone, client and server RELs contain no library code.

## RELs

- **Overlap:** alone is essentially client ∪ server. By unit name, alone shares 224 units with client and 227 with server. 29 units appear in all three.
- **Dedup:** comparing function bodies with relocations masked, 539 of client's 718 KB is identical to alone, and 558 of server's 1031 KB. Most of the rest is the same classes compiled with `#ifdef` differences.
- **Unique code:** estimated at 1.3–1.7 MB in the RELs, plus 285 KB in main. That makes **~1.6–2.0 MB of real game code**, against the 4.06 MB headline. This is why shared code goes in `src/shared/*.inc` and is matched in every module at once.
- **HVQM4:** the decoder, sound decoders and video player ("HVQM4 1.5") are in `start.rel`. See [Library code inside the game ranges](#library-code-inside-the-game-ranges).

## Symbol quality

There is no map file and there are almost no assert strings. Unit and class names come from RTTI (e.g. `TMenuStrategyFix<void, MenuGray>`), but method names have to be worked out from vtables and behaviour.

| Module | Named functions | Auto-named (`fn_`) |
|---|---|---|
| main | 335 (mostly SDK/MSL/TRK) | 3644 |
| start | 52 | 228 |
| alone | 132 | 9099 |
| client | 120 | 4249 |
| server | 78 | 6704 |

These counts are as of 2026-11-16.

## Largest subsystems (unique bytes)

| Subsystem | Size | Difficulty |
|---|---|---|
| `S*` server simulation (SPlayer, SCreature, SZone, SMonster…) | 396 KB / 136 units | Hard: huge classes |
| `C*` client side (CCreature, CSocketPS, CMyPlayer…) | 247 KB / 41 units | Hard: float/GX math |
| main game framework/UI | 285 KB | Medium; other code depends on its headers |
| `Menu*` | 110 KB / 53 units | Medium; a repetitive strategy pattern |
| `MotionState*` | 95 KB / 103 units | Easy: small state classes |
| `Phenomenon*` | 58 KB / 62 units | Easy |
| mtStream / NetStream | 48 KB / 2 units | Probably easy, but large |
| `State*`, `mps*`, `Effect*`, Ser loaders | 31–43 KB each | |
| `unk_120990` (alone) / `unk_0B4B10` (server) | 70 KB | Probably hard |

## Suggested order

1. Import MSL, Runtime and TRK, then the SDK, from existing decomps. Import MusyX following [musyx.md](musyx.md).
2. The main game framework, starting with its small units.
3. The small REL class families as shared `.inc` files, matched in alone, client and server together: MotionState, Phenomenon, State, MoveAlgorithm, TargetFilter, Effect, Menu.
4. Mid-size units: Ser loaders, mt streams, Appearance, God*.
5. The big `S*` / `C*` classes, CSocketPS and the 70 KB monolith.
6. Last, or left as asm: AVE-TCP, MDM, ETH and HVQM4PlayerEx.

See also [disc_layout.md](disc_layout.md) for the non-code contents of the disc.
