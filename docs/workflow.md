# How this repo works

A guide for anyone (human or agent) picking up the decompilation. `README.md` covers
building; this page covers the day-to-day loop: what the pieces are, how to make a
function match, how to land it, and which tools exist. Details live in the linked pages.

## The pieces

- **Five binaries:** `main.dol` (game core, SDK, runtime, MusyX, network stack), `start.rel`
  (boot and title), and three game modules that share most of their code:
  `alone.rel` (offline), `client.rel` (online client) and `server.rel` (the built-in host).
- **Units:** `config/GHEE91/<module>/splits.txt` cuts each binary into translation units;
  `symbols.txt` names every symbol. `configure.py` lists each unit as
  `Object(Matching | NonMatching, "<module>/<Unit>.cpp", ...)`. A **Matching** unit is linked
  from our compiled object; a NonMatching one is linked from the original's split asm, so
  the build always reproduces the original binaries byte for byte.
- **Shared sources:** the same class usually appears in two or three modules.
  `Object(..., source="shared/X.cpp")` compiles one source for each module, with
  `-DMODULE_ALONE`, `-DMODULE_CLIENT` or `-DMODULE_SERVER`. Some units are thin wrappers
  (`src/alone/unk_X.cpp` containing `#include "../shared/Y.cpp"`). A change to a shared
  source affects every module that builds it: check all of them.
- **Prefix headers:** game code is compiled with a precompiled prefix
  (`include/prefix.pch++`, and `prefix_rel.pch++` for RELs). It reproduces the per-unit
  header statics (`COLOR_*`, `VEC*_ZERO`, and the REL-only `sUnkRelPrefixData`), so nothing
  matches without it. REL units that lack the extra static use `cflags_rel_bare`.
- **Compiler:** MWCC GC/2.6, `-O4,s -inline on -fp_contract off -RTTI on`. Some units carry
  their own pragmas or flags; follow what the surrounding code does.
- **Progress:** `build/GHEE91/report.json` (objdiff) scores every function. A function counts
  only at 100%; a unit counts as complete only when it is Matching and every section matches.

## Making a function match

1. Pick work: `python3 tools/progress.py --units` for module totals, or read
   `report.json` for non-exact functions. Near-misses (98%+) in units that are one function
   short of complete are the best value.
2. Read the unit's `NONMATCHING` comment first: it records what was tried.
3. Compare with `python3 tools/permuter/fs.py <module> <Unit> [function]` (left: original,
   right: ours).
   `python3 tools/permuter/regdiag.py <module> <Unit> <function>` says what kind of miss it
   is and hints at the usual cause.
4. Try known source tricks. `tools/permuter/ptry.py <source> 'old' 'new'` scores an edit in
   every module without touching the tree (`|||` separates alternatives).
   `tools/permuter/tricks.py <source-regex>` tries the whole trick library on every
   non-exact function in parallel. `docs/permuter.md` lists the tricks, explains how MWCC
   allocates registers and stack slots, and gives the decomp-permuter recipe for the rest.
5. When every function of a unit is at 100%, flip it: change `NonMatching` to `Matching` in
   `configure.py`, run `python3 configure.py`, and delete the unit's `NONMATCHING` comment.
   objdiff ignores relocations and data order, so 100% everywhere can still fail the
   checksum. `docs/weak_vtables.md` covers the usual causes: weak copies, RTTI order, and
   data owned by the wrong unit.

## Landing (the gate)

```sh
python3 tools/gate.py               # rebuild, 5/5 sha1, no function worse than the baseline
git commit ...                      # only if the gate passed
python3 tools/gate.py --save-baseline   # after landing: new baseline (build/scratch/rb.json)
```

Rules the history has settled on:

- Land only with every checksum OK and no function dropped.
- Never commit game data (the ISO, `.dol`, `.rel`, anything under `orig/`).
- No fake matches: no do-nothing code added only to force a score.
- Don't add new `.data`/`.rodata` objects that the original doesn't have.
- Prefer file-local fixes over changes to shared headers. A header change can move code in
  dozens of units. When a header must differ for one unit (a weak copy the original kept
  elsewhere), use a per-file switch (`#define X_OWN_DTOR` before the include) rather than
  per-module `#ifdef` reorderings.
- After flipping units, run `python3 tools/datasync.py --write` (data symbols for complete
  units) and `python3 tools/nmlint.py` (stale `NONMATCHING` comments).
- Log progress for a landed commit with `python3 tools/progress.py --record`.

## Parallel sessions

Several sessions have worked at once, each in its own git worktree and branch, landing by
fast-forwarding `main` (`git merge --ff-only <branch>`). Agree on who owns which units and
shared headers before editing someone else's. Rebase onto `main` before landing.

## Tools

| Tool | Does |
|---|---|
| `tools/gate.py` | The landing gate (above). |
| `tools/progress.py` | Progress per module; `--record` logs history, `--export` writes dashboard CSVs. Warns when the report is older than the sources. |
| `tools/datasync.py` | Rewrites data symbols in `symbols.txt` from our objects for complete units whose bytes already match (bookkeeping: lets objdiff pair data). |
| `tools/codemap.py` | Regenerates `docs/code_index.md` (`--check` reports if it is stale). |
| `tools/nmlint.py` | Lists `NONMATCHING` comments in sources whose units are all Matching. |
| `tools/permuter/` | Matching tools: `fs.py`, `ptry.py`, `tricks.py`, `pscore.py`, `autowrap.py`, `dbgvar.py` and more. See `docs/permuter.md`. |
| `tools/share_unit.py`, `tools/share_client_unit.py` | Turn a matched unit into a shared source for another module. |
| `tools/fix_rtti_splits.py`, `fix_rodata_splits.py`, `fix_sinit_dtor_splits.py` | Repair common splitter mistakes. |
| `configure.py --non-matching --link-all` | The full-source build: links every object from C/C++ (`docs/full_source_build.md`). |

## Further reading

- `docs/code_map.md`: where each game system lives; `docs/code_index.md` (from
  `tools/codemap.py`): every source file in one line.
- `docs/permuter.md`: register allocation, stack slots, tricks, decomp-permuter.
- `docs/weak_vtables.md`: link-level mismatches when every function is at 100%.
- `docs/main_dol_status.md`: open main.dol near-misses.
- `docs/splits.md`, `docs/symbols.md`: the config files.
- `docs/NETWORK.md`, `docs/PROTOCOL_PS.md`: the online protocol.
