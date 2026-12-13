# Homeland decompilation

A work-in-progress matching decompilation of **Homeland** (Chunsoft, 2005) for the Nintendo GameCube,
built on [decomp-toolkit](https://github.com/encounter/decomp-toolkit) via
[dtk-template](https://github.com/encounter/dtk-template) (see `docs/dtk-template.md`).

## Target

| Version | Disc ID | Notes |
|---------|---------|-------|
| English fan translation "r3" | `GHEE91` rev 1 | Current target. Patched from Japanese retail (`GHEJ91`); code touched by the translation patch may never match. |

| File | SHA-1 |
|------|-------|
| `sys/main.dol` | `09172009944c6dd4e3678dc87cbc5a7c366347fd` |
| `files/start.rel` | `8e169672fb16cc44a208f8b6cfda5cf4bad977ff` |
| `files/alone.rel` | `f1515edd344f14d37d23e8dfbce4cd447db22de2` |
| `files/client.rel` | `facfb1527bb84c9eb4e8fa342387f24312b14355` |
| `files/server.rel` | `7858f9b3ec59e6511ab37ed5eb2acb36fffd19dd` |

Code layout: `main.dol` holds the Dolphin SDK, MSL/runtime and network stack; game code lives in
four RELs — `start` (boot), `alone` (single player), `client` and `server` (online play).
Each REL links only against the DOL.

## Building

Requirements: Python 3.8+, [ninja](https://ninja-build.org/). On Linux/macOS, `wibo` is fetched
automatically to run the Windows compilers.

1. Place your disc image in `orig/GHEE91/` (any of ISO / GCM / RVZ / NKit).
   **Never commit game files** — `orig/` is gitignored.
2. `python3 configure.py`
3. `ninja`

The build splits the original binaries, relinks them, and verifies every output against
`config/GHEE91/build.sha1`.

To work on the decompilation, start with [`docs/workflow.md`](docs/workflow.md): how units,
shared sources and the landing gate (`python3 tools/gate.py`) work, and which tools exist.

## Status

As of 2026-12-12 (`f56e8153`), counting only byte-exact functions and fully matching units (data: 58.3% matched):

| Module | Code matched | Functions | Units complete |
|--------|-------------:|----------:|---------------:|
| `main.dol` | 78.11% | 3,580 / 3,976 | 370 / 442 |
| `start.rel` | 83.35% | 265 / 280 | 27 / 33 |
| `alone.rel` | 77.03% | 8,471 / 9,199 | 521 / 680 |
| `client.rel` | 71.80% | 3,921 / 4,361 | 270 / 378 |
| `server.rel` | 78.16% | 6,267 / 6,760 | 355 / 473 |
| **Total** | **76.76%** | **22,504 / 24,576** | **1,543 / 2,006** |

- The matching build reproduces all five binaries byte for byte.
- **Full-source build:** `python3 configure.py --non-matching --link-all && ninja` links every
  object from C/C++, including the units that don't match yet. The result boots in Dolphin to the
  title screen. See `docs/full_source_build.md`.
- The Dolphin SDK, MSL/runtime and MusyX libraries are mostly matched (see `docs/sdk.md`,
  `docs/runtime.md`, `docs/musyx.md`). Every unit of the AVE-TCP network stack has source and is
  being polished toward a match (`docs/avetcp.md`).
- Open near-misses and what has been tried on them are kept in `NONMATCHING` comments in the
  source and in `docs/main_dol_status.md`. Techniques that closed functions are in `docs/permuter.md`.

## Progress

After `ninja`, `python3 tools/progress.py` prints matched code, functions and complete units per
module (`--units` lists the complete units). To log a commit, build it and run
`python3 tools/progress.py --record`; this updates `progress/history.json`, which is committed.
`--export DIR` writes `history.csv`, `modules.csv` and `units.csv` for the dashboard.

## Layout

- `config/GHEE91/` — `config.yml`, plus per-module `symbols.txt` / `splits.txt`
- `src/`, `include/` — decompiled source (as it's written)
- `build/GHEE91/<module>/asm/` — generated disassembly for reference / decomp.me
