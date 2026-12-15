# main.dol game code: status and open problems

This is where main.dol's game code (0x800056A0–0x8004B0CC) stood on 2026-11-19, after 16 batches of decompilation. **65.7% of main.dol's code matches** (600 KB of 914 KB), and the whole game is at 27.1%. All the off-the-shelf libraries are imported and matching; see [sdk.md](sdk.md), [musyx.md](musyx.md), [runtime.md](runtime.md) and [code_scope.md](code_scope.md). The batches stopped because the remaining units were costing a lot for little progress: three of the last four batches matched only 1–2 units each.

## Units still NonMatching (30 after batch 60)

### Can never match on this disc
- `MenuRingYesNo.cpp` (MenuRingYesNo) and `ktie_editor_digits.cpp`: the r3 translation patch overwrote bytes inside their compiler-generated RTTI. MenuRingYesNo is already 100% in code and data. Both would match against a retail GHEJ91 disc.

### Data only
- `unk_800210A4` and `unk_800215D0`: they hold only orphan `.sdata2` constants.

### Drafted, being polished (2026-11-28)
- `KtieEditor.cpp` (KtieEditor): 18 KB, the chat word list and the soft-keyboard tables. 67/96 exact (50 before batch 45); `__sinit` matches. The rest are m2c-derived drafts: look for implicit arguments (calls the original makes with r3 left over, e.g. fn_8001E0EC takes none and fn_8001E628 takes the editor), wrong pointer widths, and leaf-function declaration order.
- `unk_80036870`: the 14 KB TFH renderer, 36/59. Its globals (gTFHCamera, gTFHViewMtx, gTFHMaterial and others) and its helper signatures are known. fn_80037130/800373BC/80037A88 (99.9%) differ only in the stack slots of TCellArray::PushBack's temporaries.
- `MenuFrameRing.cpp` (MenuFrameRing): 13/15. Input (96%) uses one more saved register (the ItemShown inline's `shown` locals don't share a register with a later call result as in the original); fn_800124D8 is at 92%.

### Near-misses
These differ only in register allocation or scheduling unless noted.

| Unit | What it is | State |
|---|---|---|
| `draw_2d.cpp` | 2D drawing on the GX FIFO | 34/35; fn_8002F674 differs only in temporary registers |
| `FrameSystemMessage.cpp` | FrameSystemMessage | 12/14; AddLine epilogue scheduling (`addi r11,r1,32` placed earlier in ours) |
| `memory_card_driver.cpp` | memory card driver | 32/33; r30/r31 swap from a hoisted `&sFileInfo.fileNo` |
| `menu_stack.cpp` | MenuStack | 19/20; prologue order in fn_80015AAC |
| `MenuFrameScroll.cpp` | MenuFrameScroll | Input: `row` is CSE'd, so `mLines - 1` gets r3 first |
| `MenuFrame.cpp`, `MenuFrameWorldCreate.cpp` | MenuFrame, MenuFrameWorldCreate | DrawWindow (99.6%, both): the arrow's `y + mArrowFrame` gets r7 instead of r4 (mwcc_debug: it is coloured after the four argument temps; batch 60's tries are in MenuFrame.cpp's note). MenuFrameWorldCreate::Draw and MenuFrameRowCol (MenuFrameRowCol.cpp, Matching) were closed in batch 60 by reading the bar's x through an inline (`LeftOf(this)`). MenuFrame.cpp's `__sinit` (96%): its sdata2 colour is named `sFocusedColor` now; the rest is that load scheduled one slot earlier in ours |
| `TFHFCurveMaterialTexture{Offset,Tiling}{U,V}` | TFH curves | 99.4%: the second virtual call loads `mIndex` after the vtable in ours (a local target pointer, a named Evaluate temporary, `(const u32)mIndex`, autowrap and a 15-minute permuter run didn't help). BlendWeight matched in batch 60 with `(const u8)mIndex` |
| `sound.cpp` | MusyX sound groups, music channels, effect slots | 55/57, .text 100% (2026-11-26: two buffers as one `char buf[2][0x40]` array; volume passed inline as a call argument instead of through a local). fn_80028AA8 (99.8% since batch 60: only &sGroups's register) and fn_80029A78: regalloc, see the unit's note. Its statics are addressed from `lbl_8033D020` (+0x10 into the unit) in the original but from the section start in ours; enlarging `sUnused` to 0x40 and dropping `sChannels`' 32-byte alignment lines the offsets up but scores worse (anchor names still differ), so that layout is not used |
| `comp_decompress.cpp` | COMP decompressor | one `li`/`lwz` pair scheduled differently |
| `loading_screen.cpp` | loading screen | a callee-saved permutation from strength-reduced temporaries |
| `message_log.cpp` | message log | regalloc in 3 functions |
| `Font.cpp` | Font.cpp | 14/22; mostly regalloc, plus structural differences in fn_8002D9D8, fn_8002DD7C and fn_8002E5A0 |
| `color.cpp`, `catmull_rom.cpp` | colour lerp, spline point | float register and scheduling differences (sound_3d.cpp matched in batch 60: `dx -= c` in place keeps the offset's FPR) |
| `TFHSubstNodeMaterial.cpp`, `TFHSubstNodeMaterialStandard.cpp`, `TFHSubstNodeMaterialEx.cpp`, `TFHSubstNodeObjectPolygon.cpp`, `TFHSubstNodeTransform.cpp` | TFH material, transform and polygon substances | the Vfunc18 link-binding loop keeps link fields in compiler temporaries in the original |

## Lessons

The details are in the commit messages (`git log -- src/game include/game/main`).

### How mwcc allocates registers
Found with `tools/mwcc_debug.sh`:
- **Coloring order:** named variables first, then temporaries from the highest virtual register down. Values the front end's CSE reused are colored last.
- **CSE'd values:** a swap involving a CSE'd value needs a source change that stops the CSE. Reordering declarations won't fix it.
- **Leaf functions:** the first-declared local gets the lowest volatile register.
- **Declaration-order search (2026-11-27):** `tools/codegen/declfit.py <unit> <symbol> [--perm N] [--dry]` reorders a function's leading plain declarations (swap hill-climb, or every order of the last N) and keeps the best odiff score. It works for any module's unit and follows wrappers and `source=` to the shared file; it skips declarations whose initializer calls a function. Run on 163 near-misses (90–99.99%) in main.dol, the server god units and the shared SerLoader/FieldDiscLoader/Host115628 sources: only 21 had two or more reorderable declarations. TFH renderer `fn_800388C8` (98.75 -> 100%) and `fn_80039CDC` (98.33 -> 100%) became exact; KtieEditor `fn_8001D22C` and `fn_8001E3A0` rose slightly. The other 17 (FrameSystemMessage::Draw, fn_80025928, fn_80029A78, GodAreaTile::Draw, CastSummon/CastBox, OnHeader, ...) are not declaration-order misses.

### Codegen patterns from batch 45 (2026-11-28)
- `c == 0x814A || c == 0x814B` is merged into a range check by our compiler but not in the original: compare `(u32)c`.
- An int times float constant with the conversion first (`fmuls conv, k`): write `t / 4.0f` instead of `t * 0.25f`.
- A field loaded before an earlier store (MenuFrameRing::Init's layout radius) means a `const` pointer parameter.
- A global `Color` initialized from a constructed temporary with one `lwz/stw` from the stack slot: a non-POD word type whose constructor takes `const Color&` and copies the word (KtieEditor's `KColorWord`).
- `x = y = v` stores in the other order from `y = x = v`; try both.
- An unreferenced `static Color` in a unit's `.sbss` right after the common colours shows up only as an extra constructor call in the `__sinit`.

### Functions emitted at the end of the TU
Each of these moves a function to the end of the translation unit:
- an implicit `operator=`;
- an implicit copy constructor, including copying a Color or a MsgWriter;
- an inline member of a class template that hasn't been instantiated yet.

Use user-declared special members or macro-generated plain classes instead.

### Pooled-list Find/Erase
- The iterator must be trivially copyable.
- `Erase` takes it by value.
- Removal goes through an inline `bool Remove(const T& v) { return Erase(Find(v)); }`.

See `include/game/main/MenuList.h` and `PoolList.inc`.

### Splits
- A unit's `.data` runs from the end of the previous unit's vtable to the end of its own.
- A constructor that a `__sinit` calls out of line, sitting right after that `__sinit`, is the first function of the NEXT unit, not an inline copy (GameSettings, StatLog, DiscQueue). Define it non-inline there; MWCC always inlines a same-TU inline ctor into the `__sinit`. disc_system.cpp matched this way (2026-11-28), with its unreferenced image block `lbl_800FFF00` in `force_active:`.
- `__sinit`-only units go in FORCEFILES (`config/GHEE91/ldscript.lcf`).
- Unreferenced functions that must survive go in `force_active:` in `config.yml`, because dtk strips the flag from `symbols.txt`.

### Don't trust objdiff alone
objdiff can show 100% for a function while the DOL still differs, because of weak inline placement. Only the SHA check proves a match.

## Coordination with the REL work

REL code calls many main.dol functions by their `fn_`/`lbl_` names. Before renaming a main.dol symbol, grep `src/` and `include/`. A name shared with the RELs is changed in one commit that renames the symbol and updates the REL sources together (as with `__nw__FUli`, the MenuRing constructor and MemReader).
