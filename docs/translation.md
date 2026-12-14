# Translation map

This page lists where Homeland's player-facing Japanese text lives, how much there is, and what is needed to change each kind. It is based on surveys of the GHEE91 (r3) disc made on 2026-11-16. The work it planned is done: see [Status](#status) for what was translated and how to build the English disc. Disc formats are described in [disc_layout.md](disc_layout.md).

## Summary

| Where | Amount (unique) | r3 coverage | Status |
|---|---|---|---|
| CNDY event scripts in `all.bin` (NPC/event dialogue) | 42,408 strings | ~200 lines | **Translated** (all 599 scripts) |
| Code module data, RELs: names, descriptions, menus, messages | 5,380 strings | ~157 strings (3%) | **Translated** |
| Code module data, `main.dol`: chat words, system/connect messages | ~335 strings / 6 KB | ~42 | **Translated** |
| Textures with drawn-in Japanese | ~178 images (~135 unique) | none | **Translated**, except the name-entry keyboard |
| Movies (`movie/*.h4m`) | unknown | none | Not translated; no public HVQM4 encoder |
| `netcfg.dol` (Nintendo network setup app) | ~174 strings | none | Not translated |
| Rest of `all.bin` (11,409 raw entries + 2,319 COMP archives) | **none** | | Nothing to do |

Every raw entry and every COMP archive member was scanned for Shift-JIS text, and none was found. Apart from the scripts, `all.bin` holds no text. `opening.bnr` is already in English.

## Code modules

The full per-string listing came from a survey run with these columns: module, address, unit, storage, category and r3 status. Counts below are unique strings, because alone, client and server share most of them.

| Category | Strings | KB | Storage |
|---|---|---|---|
| Real-world city list for picking a world's location (`unk_01C748` / `unk_084644` / `unk_0E0210`, identical in the 3 RELs) | 2,845 | 36.7 | `char*` table |
| Creature/NPC names | 534 | 7.8 | struct pointer field |
| Battle/action messages | 416 | 11.0 | `char*` table |
| Technique names + descriptions | 412 | 7.4 | struct pointer |
| Item names | 325 | 4.7 | `char*` table |
| Item descriptions | 323 | 11.5 | struct pointer |
| Area/zone names | 302 | 5.4 | mixed; 154 in fixed `char[0x30]` (server `GodStateHandler`) |
| Chat word list (main `KtieEditor.cpp`) | 160 | 1.6 | `char*` table |
| God-mode/hosting UI | 148 | 4.3 | mixed |
| Accessory/costume names | 120 | 3.5 | struct pointer |
| Network error messages | 88 | 5.5 | fixed `char[0x104]` (~60 bytes used) |
| System messages (memory card, disc) | 64 | 4.0 | `char*` table |

**97% of these strings are reached through a pointer**: 15,319 of 15,765 references. In the RELs every such pointer has a REL relocation entry, and in `main.dol` the pointers are plain addresses. A tool can therefore put longer English strings in new space and repoint the references, with no code changes and no decompilation needed. Only the 446 fixed-array strings have hard length limits. The network messages already have room to spare, so the 48-byte zone-name slots are the real limit.

### Damage left by r3

r3 overwrote strings in place. About 14 of its English strings ran past their slot and clobbered the start of the next string, so the following string now displays as garbage. One example is client `0x11AFA` `"　Ｄａｍａｇｅ"` running into 「たしかな てごたえ！」. Others are in `SerLoader_2` and `unk_001F0C`. The Japanese originals of r3's ~255 strings are gone from this disc. Recovering them needs retail GHEJ91 Rev 1, see [code_scope.md](code_scope.md).

### Text input

Name entry and chat use a phone-style multi-tap soft keyboard with four modes: 123, かな, カナ and ABC. Each key's cycle is a list of 2-byte characters ending in a zero unit, reached through pointer tables in `main.dol` (0x800E2C58 and a similar one at 0x800E2C98). ABC mode already types upper-case full-width letters. The build repoints the first table's letter keys so they continue into lower case (ＡＢＣａｂｃ). That is **not yet confirmed in game**. The key cycles are not text and must never be translated; `relstr.py` skips them.

## Textures

All 993 TPL files (1,005 images) were decoded and classified. About 178 contain Japanese:

- **Area-name banners:** 137 images (113 unique), IA4, height 24. Examples: entries 00956, 03388, 07280, 12253.
- **Minimap tiles with place labels:** 34 images (13 unique), CMPR 320×200. Examples: 00954, 01033, 05409.
- **UI atlases:**
  - equipment screen: 14789, 14791, 15184, 15186
  - HUD (`そうび`): 15175 image 3
  - name-entry keyboard: 15175 image 4

No TPL appears inside COMP archives, so edited textures can be stored raw at the same size. The tools needed are a TPL encoder (IA4 and CMPR) and `allbin.py build-iso`.

## Fonts

- **IPL ROM font:** main `Font.cpp` (`fn_8002D31C`) loads the Shift-JIS ROM font through `OSInitFont` into a 0x120F00-byte buffer. That font includes half-width ASCII, and r3's ASCII strings display, so Latin text works here.
- **Speech-balloon bitmap font:** entry 15175 image 12, IA4 512×281, made of 18×18 glyph cells on a 20 px grid, 25 per row. It has symbols, full-width digits and letters, hiragana and katakana in Shift-JIS order.
  - Its lookup, `fn_8002E5A0`, only handled two-byte characters and drew single bytes as blanks. A patch in the new `main.dol` section maps ASCII to the full-width cells.
  - The caller (`fn_8002E2DC`) advances single-byte characters by half a cell. `tools/balloonfont.py` therefore redraws the cells ASCII uses as narrow glyphs in the left half, so English is spaced correctly.
- **Icon strip:** entry 15175 image 11 holds inline icon glyphs.

## Status

Everything a player normally reads is in English. The data is in `translation/` (see its README) and the tools are in `tools/`.

**Building the English disc** takes one command, about 2½ minutes:

```
tools/build_english.py OUT.iso [--iso orig/GHEE91/homeland.iso]
```

It runs these steps:
- `cndy.py insert` for the scripts;
- `relstr.py insert` for the code modules, which also applies the `main.dol` patches (string section, heap move, balloon-font ASCII and lower-case keyboard);
- `banner.py`, `maplabels.py`, `uitext.py` and `balloonfont.py` for the textures;
- `allbin.py build-iso` to write the disc.

Re-running it on the same disc gives a byte-identical result.

**Not translated:**
- the name-entry keyboard picture, whose kana must match what the code types;
- the movies;
- `netcfg.dol`;
- about 139 script lines of monster glyph-speech, left as is on purpose.

**Still to check in game:**
- that ABC-mode lower case appears in name entry;
- messages the game assembles from fragments (prices, counts, names), where the join order was guessed.
