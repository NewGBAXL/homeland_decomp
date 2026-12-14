# Code generation for wrapper-style units

Tools that turn simple wrapper functions into C++ straight from the
assembly. They were used for the host script APIs (`src/shared/WorldApi13689C.cpp`,
`HostApi13CB64.cpp`, `ZoneApi132450.cpp`, `ScriptApi131E50.cpp`).

- `show.sh <mod>/<unit>` prints a unit's asm without frame boilerplate.
- `genwrap.py` simulates registers for functions that are call chains:
  parameters, getter calls, casts, `!= 0`, field loads, member offsets,
  virtual calls (through generated `VT<offset>` classes), global reads, and
  one `if ((u8)call) { ... }` that runs to the end of the function. Other
  functions are skipped.
- `wrapdrive.py <alone unit> <server unit> <prefix> <source> <comment>` runs
  it on both modules. It pairs callees and data labels with the server twin,
  adds rows to `config/GHEE91/script_callees.tsv` (functions and `DATA`),
  writes `src/shared/<source>.cpp` (server bodies under `#ifdef
  MODULE_SERVER` where they differ), and renames the generated functions in
  both symbols.txt files by alone address (`<prefix><address>`).
- `rerun.sh` (same arguments) resets symbols and the callee table to HEAD,
  runs the driver, builds, and prints per-module results. Commit after each
  unit, because the next run resets uncommitted config.
- `land.sh "<message>"` commits, rebases onto main, rebuilds, requires all five
  files OK and fast-forwards main (worktree workflow).
- `pairrename.py <unit> <mod> <orig asm>` pairs a compiled object's
  functions with the original's in order and renames them (skipping weak
  ScriptValue ctor copies). It's for hand-written units where share_unit's
  count check fails.

Callees are never renamed: sources call `SBC_<alone address>(...)` and
read data as `SBD_<alone address>`, and `tools/gen_script_callees.py`
(run by configure.py) maps those to the current names in symbols.txt.
Temporary files go to `build/codegen` (or `$CODEGEN_TMP`).

Rules found while matching: inline a call's result only when it is the first
argument of the next call (otherwise the original used a named local); a
`!= 0` result is returned as `bool`; casts of comparisons need parentheses.

## m2c drafts

`m2cdrive.py <alone unit> <server unit> <prefix> <source>` (after a
`rerun.sh` of the same pair, with its result committed) drafts every
alone function still named `fn_2_*` with m2c (`--valid-syntax`) and its server
twin. Calls go through `SBC_<address>` with arguments cast to the callee
table's types (new callees get rows from m2c's prototypes, paired with the
server by call order); globals go through `SBD_<address>`. Drafts go to
`src/shared/<source>.m2c.inc`; ones that don't compile are dropped, the
rest are built, and only functions matching 100% in at least one module are
kept (and renamed in both symbols.txt files). wrapdrive.py includes the file
and skips its functions. m2c is a git clone at `build/m2c` (or `$M2C`); its
pycparser comes from `build/permuter-venv` (or `$M2C_PYTHON`).

- `posrename.py <module> <unit> <start> <end>`: after hand-writing a unit, renames its functions in one module by position to the names our object has (works when the twins have different function counts). Rebuild the object first.
- `addrrename.py <module> <addr>=<name> ...`: renames functions by .text address in one module.
- `addrow.py "<alone>\t<server>\t<ret>\t<params>" ...`: adds or replaces callee-table rows, keeping the file's CRLF line endings (sed patterns ending in `$` miss them).

## String literals in data-table units

- `inline_strings.py <source>... | --all`: replaces pointer tables of named string objects
  (`extern char lbl_..[] = "..."` plus `{(void*)&lbl_.., ...}`) with string literals, where the
  result still compiles to the same bytes under `-str reuse` (see the file header for the
  checks). Japanese text comes out as UTF-8.
- `litnames.py <unit>...`: then renames those units' string symbols in symbols.txt to the
  compiler's `@N` names so objdiff's data score stays at 100%.
