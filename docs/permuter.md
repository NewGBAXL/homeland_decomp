# Closing register-allocation near-misses with decomp-permuter

Most units that are 1–3 functions short of Matching miss because of register
or stack-slot choices: the instructions are right, but two values sit in each
other's registers. Hand-written variants rarely find the fix. Batches 56–58 of
the host lane ran [decomp-permuter](https://github.com/simonlindholm/decomp-permuter)
on standalone copies of such functions (and, from batch 58, searched the real
source with autowrap.py) and flipped 29 module-units in three batches. This
page is the recipe, plus the source tricks it keeps finding.

## Setup (once)

```sh
git clone https://github.com/simonlindholm/decomp-permuter build/decomp-permuter
python3 -m venv build/permuter-venv
build/permuter-venv/bin/pip install pycparser toml Levenshtein   # see its README for the current list
```

Both live under `build/`, so git ignores them. The scripts below find the repo
root with `git rev-parse` (override with `HOMELAND_ROOT=`), so they also work
in worktrees that link `build/` tools in.

## Tools (`tools/permuter/`)

| Script | Does |
|---|---|
| `fs.py <mod> <Unit> [fn-prefix]` | Rebuilds one unit and prints objdiff's per-function match, with the differing instructions for one function. Same scoring as report.json (`functionRelocDiffs=none`). |
| `vrun.py <variants.py>` | Scores a list of source variants for one function in the real file, then restores the file. The variants file sets `MOD`, `UNIT`, `FN`, `PATH`, `START`/`END` (the text region to replace) and `VARIANTS = [(name, text)]`. `SHOW=1` prints the diffs. |
| `compile_cpp.sh` | The permuter's compile script: compiles the permuter's C **as C++** inside `extern "C"` with the game's GC/2.6 flags, so codegen matches the real source. |
| `mktarget.sh <asm-symbol> <module> <name>` | Builds `target.o` in the current directory from the original's dtk asm, renamed to the name `base.c` uses. |
| `mktgt.py base.o target.o 'N:asm' ...` | Builds a target by patching instructions in *our* object (Nth instruction of .text) to the original's. Use it with a minimal harness (see below). |
| `odiff.sh a.o b.o` | Instruction diff with symbol names masked. |
| `autowrap.py <path> <signature-start> <fn-prefix> <mod[,mod]> <unit> [--pairs]` | Searches automatically **on the real C++ source**, no harness needed. It wraps each member read, implicit member and call argument of one function in a tiny template inline (by reference, by value, const return), one at a time (and with `--pairs`, two at a time), and scores each variant in every module (~0.3 s each). Restores the file. It found two batch 58 fixes on its own. |
| `dbgvar.py <variants.py> <name\|-> <mangled-fn>` | Applies one `vrun.py` variant (or `-` for the file as is), runs `tools/mwcc_debug.sh`, and prints the vreg → register order with neighbour counts and each vreg's defining PCode line. `FPR=1` for floats. Output goes to `build/permuter/`. |
| `vall.py <variants.py>` | Like `vrun.py`, but prints every function of the unit under 100% (and the summed loss) per variant: for changes to a helper several functions share. |
| `diffkind.py <tsv>` | Classifies each function's diff (TSV of unit, symbol, %, size, as `lanefns.py` prints) as `slot` (only `r1` offsets differ), `reg` (only registers) or `other`. Finds stack-layout misses, which the rules below can often fix by hand. |
| `pscore.py` (library) | Compiles a source variant in a temp directory with each sharing unit's own ninja command and scores every function with objdiff, **without touching the tree or ninja**, so many variants run at once (10 two-module scorings in ~2.5 s on 12 cores). `Source(path).score(text)` returns `{unit: {symbol: %}}`; `compare(base, var)` gives gains, losses and new exact functions. Use it for any new search tool instead of editing the real file. |
| `tricks.py [-j N] [--apply] [--only t1,t2] [--keep-gains] [--min PCT] <source-regex>...` | Applies the trick library (ternary returns, `!x` vs `x == 0`, swapped comparison operands, compound assignment, widened or const locals, `for` declarations, swapped declarations, split `&&`, naming a call argument, wrapping a call, member read or argument in an identity inline) at every site in every non-exact function, in parallel, across all modules sharing the source. Keeps a variant only if a function becomes exact and nothing drops; greedy over several rounds. Report-only unless `--apply`; results in `build/scratch/tricks_last.json`. Winners from `name_arg` use `__typeof__`: write the real type in before landing. Still run the full gate afterwards. Add new tricks as functions in `TRICKS`. Added 2026-12-17 from the AVE-TCP sweep: `split_index` (`p = &a[i]` as `p = a; p += i`), `incr_order` (the order of two loop steps) and `minus_one` (`== -1` as `== 0xFFFFFFFF`). `--min PCT` limits it to functions at PCT% or better. |
| `regdiag.py <mod> <Unit> <mangled-fn> [--no-debug] [--fpr]` | Diagnoses one near-miss. Classifies it as `reg` (a register permutation), `mixed`, `slot`, `sched` (same instructions, other order) or `other` (structural). For structural misses it prints each opcode hunk with the usual cause (an extra `mr` = a named temp or hidden argument, `extsh`/`clrlwi` = a type width, an extra `b` = a `case N: break;`, ...). For register misses it runs `mwcc_debug.sh` and names the virtual registers (variable, source line, colouring position, neighbours) that got the wrong register, and which rival took it. Run it first: it says which kind of fix to try. |
| `census.py [--min P] [--max P] [--top N]` | regdiag's classifier over every non-exact function (about 20 s, no compiles); shared sources count once, weighted by module copies. Prints bytes by class (`reg-gpr`/`reg-fpr`/`mixed`/`slot`/`sched`/`struct-eq`/`struct-len`), by tag (one per small opcode hunk, e.g. `orig+mr`, plus `frame` and `const-pool`) and the single-cause structural misses; writes `build/scratch/census.json`. Use it to pick a cause or a file, then group the work by it. 2026-12-14: 82% of the unmatched bytes are structural, 18% register/order only; half sit in 25 files, several with one signature across most functions. |
| `rsearch.py [-j N] [--iters N] [--min P] [--max P] [--classes ...] [--src RE] [--limit K]` | A permuter on the **real source**, no harness: random hill-climbing with the tricks.py library. For each census target (default: the register/order-only classes at 97%+), it applies a random trick at a random site of the current body, scores the target in one module with pscore, and keeps the variant if the score is at least as good (ties with probability 1/2), so tricks stack. At 100% it scores every module sharing the source and keeps the result only if nothing else gets worse. Winners go to `build/scratch/rsearch/*.diff` (nothing is applied): minimise and clean them (`__typeof__`, identity wrappers) before landing. About 0.2-0.6 s per variant. |
| `rmin.py <rsearch winner .json>...` | Minimises an rsearch winner: strips the identity wrappers one call at a time, then reverts each remaining line hunk (largest first, to a fixpoint), keeping an undo only if the same functions stay exact everywhere and nothing gets worse. Writes `<stem>.min.diff`. Then translate what is left into natural code (a wrapper around a call result usually means a real inline helper: CMyPlayer_2's `EquipSlot`) and confirm with ptry; don't land identity wrappers. First run (2026-12-14): rsearch found 5 winners in 255 targets (38 min, 8 workers); 3 translated to natural code (6 functions exact), 2 needed wrappers and were left. |
| (rsearch results, 2026-12-14) | Run 2, the structural classes at 98%+: 0 wins in 239 (48 min), so random trick combinations reach some register/order misses but not structural ones. rsearch now saves the first 100%-in-one-module variant that fails verification as `*.partial.diff/json` with what it costs: in Req147768 (ShowText, AskRecord), SAccountPlayer Recv132, SBackpack BagTake and SMonsterLeft the change matches one module and breaks the copy already exact in the other, so those copies were built from slightly different source. |
| (rsearch run 3, 2026-12-14) | `--iters 1500 --min 93` on 11 player/zone/menu sources: 1 win of 60 (21 min; most targets stop near 580 tries at the per-target time cap). The win, CMyPlayer_2 fn_3_30244, was a by-value copy of one float; written naturally it is the camera target built with Vec3's constructor. Before it, `tricks.py --only pragma,pragma_alt` over 10 of those sources found nothing (13 min): their scheduling-only misses are not a missing optimizer pragma. |
| `pragma_audit.py [paths] [--json out]` | For each `#pragma push` block that sets optimizer pragmas, scores the file without them and calls the block `needed` (a function gets worse), `unneeded` (nothing changes), `harmful` (something gets better) or `mixed`. First run (2026-12-13): 182 needed, 23 unneeded, 3 harmful, 1 mixed (SPlayer `fn_2_BC9A4`, whose body already differs by module: the server copy is built without the pragma, so it is now `#ifndef MODULE_SERVER`). The unneeded and harmful blocks were removed, except mtx.c's SDK `#if DEBUG` one. Since the pragmas are genuine, `tricks.py --only pragma` wraps a near-miss without one in each of 11 optimizer pragmas (exact-only): first run, 10 functions exact; a second run with 5 pragma pairs from the needed blocks, down to 75%, 2 more. |
| `inlinedup.py [files...]` | Finds function bodies that repeat an inline helper the file can see (a member defined in a class body, or an `inline` function in the file or its headers), by token similarity over windows of each non-exact function. Each hit is a lead to try with `ptry.py`. First run (2026-12-14, 36 hits): AppearanceCCreature (KeyHeap::Reset) and CAbio_2 fn_3_DFF8 exact, CAbio_2 fn_3_DC14 (FaceActor), SPlayer FindFollower/EraseFollower (FollowerIndex) and CMyPlayer_2 fn_3_2D5DC (SendPlayerMsg) up. Calling the helper can also lower an exact function: try it, don't apply it blindly. Second run, `MIN=0.76` (82 hits, mostly false positives): CPlayer fn_3_36F14/fn_3_3702C exact (an open-coded `IsMyPlayerType` flag followed by `if (flag) local = cast`, where the original has one `cond ? cast : 0`); CCreature's EffectPtr::Set sites (same code). |
| `semdiff.py [--mod M] [--src RE] [--min P] [--kinds ...] [--calibrate] [--json out]` | Hunts behaviour bugs, not codegen: reduces each non-exact function, original and ours, to a multiset of tokens that survive register allocation and scheduling (call count, field offset + width + signedness, immediates, compare kinds, float ops, width conversions, and the **values** of constants read from read-only data, following base registers and `addi` struct offsets) and prints the tokens one side has more of, ranked. Registers, order, branches and stack slots don't count; `--calibrate` checks that exact functions show nothing (0 of 18,740 on 2026-12-14). Read the hits with `regdiag.py`'s side-by-side: most are harmless (a reload, a struct copied as floats, an argument's sign extension), but a store, call or compare only one side has is worth reading. `--where FUNC` prints the instruction behind each differing token of one function. A callee that differs at equal call counts (`NAME:` tokens) is usually a per-module alias (see `src/linkall/*_alias.s`) but is worth one look: it found MsConnect::OnRelogin (572deb59). First run: SPlayer MeetBoth (fell through to MeetBeside after a failed Meet; the original returns 0) and CanEscape (missing monster-kind range check), 2e7aa037. |
| `ptry.py <source> 'old' 'new' [--apply]` | Scores one edit in every module sharing the source with pscore (tree untouched) and prints the functions that changed. Separate alternatives in `new` with `\|\|\|` to score several at once. |
| `pvar.py [-j N] <source> <variants.py> ...` | Scores a list of hand-written variants at once with pscore: `vrun.py` without touching the tree, so it can run beside ninja or another search. The variants file sets `VARS = [(name, old, new)]` (lists for several edits) and optionally `FN`. |
| `near.py [--min P] [--max-lines N] <unit-regex>` | Lists the non-exact functions of the same length as the original that differ in at most N instructions (default 6), with those instructions. The cheapest ones to finish, so start here: many of the AVE-TCP functions made exact on 2026-12-16 and 17 came from such a list plus `pvar.py`. |
| `declorder.py [-j N] [-n MAX] [--min P] [--apply] <source>[:<function>] ...` | Permutes the uninitialised declarations a function opens with (up to MAX orders each, where `swap_decl` in tricks.py only swaps neighbours) and keeps the best order that lowers nothing in any module. Worth a pass once the instructions match and only registers differ, and again after any structural fix: go_dial got to 97.8% this way while its loop was wrong, and to 100% once the loop was right. |
| `argscan.py [--selftest] [--min P] [unit-regex]` | Hunts two behaviour bugs from the built objects: a call that drops an argument the original passes, and a wrong stack buffer. `--callee NAME...` shows which argument registers a function reads. `--selftest` checks that it still flags three real bugs in the versions before their fixes. Hits are leads: the ones read so far were scratch registers or locals in another order. 2026-12-17: 70 functions with args hits and 25 with stack hits, not all of them read. |

## What the near-misses are (census, 2026-12-12)

`regdiag.py`'s classifier over the 846 functions at 97-99.99%: 504 structural (431 of them
one or two opcode hunks: an extra or missing `mr`, `addi`, `li`, `b`, or an `extsh`/`extsb`/`clrlwi`
type width), 204 mixed (registers plus a copy or propagation difference), 77 pure GPR and 22 pure
FPR permutations, 36 scheduling only, 3 stack slots only. So most near-misses are small source
shape or type differences, not register luck: read the hunk hints before reaching for the
permuter. Example (CAbio_2 fn_3_EA78, 97.4% -> 100%): `extsh` hint -> declare the callees with
`int` frames (as CPlayer.cpp does); extra `mr` hint -> name the `GetEquipped` result; then swap
two adjacent assignments. tricks.py has these as `decl_widen`, `name_arg` and `swap_stmt`; run
them with `--keep-gains` so fixes can chain over rounds.

Two single-hunk hints that turned out to be source shape (2026-12-14):

- `mr rX,rY | li rX,0` ("a variable reused for the value") in a loop: look for an inline
  helper the code open-codes. AppearanceCCreature's ResetAll/SyncModel repeated the loop of
  `KeyHeap::Reset()`; calling it gave the `mr` (i copied into the offset register). Matching
  the locals' types or initialising them differently did not (BmiRingEscape::IsEnabled and
  SPlayer::NotifyBinders, same hint, are still open).
- An extra `lwz` in the original ("reloads a value"): check for a cached local pointer to
  a global. mpsRemoveReceive/SendCallback stored through `s16* sockets = sSockets` where the
  original writes `sSockets[i]` again.
- `bgt .+8; b end | ble end` (a conditional jump over an unconditional one) at an early
  exit: in exact functions it comes from switch range checks and from a return whose value
  is already in place (`CreatureMover::Speed`). In void functions (SPlayer V134 and four
  message handlers) no form tried reproduces it: see SPlayer.cpp's NONMATCHING note.

## Workflow per function

1. **Read the unit's `NONMATCHING` comment.** Don't repeat recorded failures.
2. **Cheap tricks first**, with `vrun.py` (list below). Declaration order alone
   closed several functions.
3. **Make a case directory** (anywhere under `build/scratch/`):
   - `base.c`: the function as C. Declare callees as plain C functions; use
     fixed-width typedefs. Keep it as close to the real source as possible.
   - `compile.sh`: a copy of `tools/permuter/compile_cpp.sh`. Optional
     `prelude.hpp` beside it holds real C++ classes and inlines:
     - write a virtual call as `V_Class_method(obj, args)` and declare it as a
       C function; the script rewrites it to `((Class*)(obj))->method(args)`;
     - functions named `P_name` are defined in the prelude (the real inline
       helpers); their C declarations in `base.c` are dropped.
   - `target.o`: from `mktarget.sh`, or from `mktgt.py` for a minimal harness.
   - `settings.toml`:
     ```toml
     func_name = "Retreat"
     compiler_type = "mwcc"
     objdump_command = "build/binutils/powerpc-eabi-objdump -dr -EB -mpowerpc -M broadway"
     ```
     (use an absolute objdump path if you run the permuter from elsewhere).
4. **Check fidelity before running.** Compile `base.c` and run
   `odiff.sh base.o target.o`. The diff must be *exactly* the real near-miss (the
   same swapped registers as in `fs.py`'s output). If the harness differs
   elsewhere (e.g. C can't reproduce a C++ constructor or placement new), fix the
   prelude or don't run it: the permuter will optimise the wrong problem.
5. **Run**, bounded:
   ```sh
   build/permuter-venv/bin/python build/decomp-permuter/permuter.py <case-dir> \
       --stop-on-zero --best-only -j4
   ```
   under `timeout 15m`. Several cases in parallel are fine on 12 cores. For
   stack-slot misses add `--stack-diffs`.
6. **Minimise the winner** before translating. Permuter zeros often carry odd
   constructs (`unsigned long long` casts, `& 0xFF`, a variable reused as a
   constant). Remove pieces until the score leaves zero; keep the smallest form.
7. **Translate to the real C++**, confirm with `fs.py`, then `ninja` must say
   **"5 files OK"** before flipping the unit to Matching. objdiff ignores
   relocations, so a unit at 100% can still fail the SHA check (batch 56: a
   `0.0f` that should have been `0.5f`). Run `tools/linkall/floatconsts.py`
   too. For shared sources, check that the other module doesn't regress.

### Minimal harness for big functions

When the real function is large but the miss is local, write only the relevant
tail as `base.c`, compile it, and build `target.o` by patching *that* object's
differing instructions to the original's with `mktgt.py`. The permuter then
searches a tiny function. This found the STechniqueFeatRetreat fix in seconds.

## How MWCC allocates registers (worked out with mwcc_debug)

Knowing this turns guessing into steering; check a variant with `dbgvar.py`.

- **Numbering:** parameters first, then named locals, then frontend temps in
  *reverse* creation order, then backend temps in code order.
- **Colouring:** within a pass, the highest vreg number is coloured first. Each
  value takes the lowest free register already in use, otherwise a new saved
  register from r31 down.
- **Neighbours:** a value with more than 28 interference neighbours moves to a
  later pass and is coloured earlier. `& 0xFFFF` and extra temps add neighbours.
- **Inlines:** inline locals and parameters are frontend temps. Inlines expand
  one depth level at a time, in statement order within each level, so wrapping
  a block in an inline, nesting it one level deeper, or reading one value
  through a getter moves allocation in a controlled way.
- **Floats:** for a constant times a load (`5.0f * radius`), reading the load
  through an inline swaps which gets f0 and which f1. Passing a value through an
  `f32` inline fixes similar swaps.
- **Level 0 fingerprint:** an unused saved r31 plus an argument spilled to
  `0x8(r1)` and reloaded means `optimization_level 0` with `scheduling off`.
- **Named local vs inline result:** a named local assigned from an inline's
  return (`u8* data = w.Begin();`) merges into the inline's temporary and is
  numbered with the temps. Assigned from a plain field read
  (`u8* data = w.mBegin;`), it stays a named local, numbered low, so it is
  coloured later (StateHit, batch 59).

## Stack slots (worked out in batch 59)

- Function-scope locals take slots from the top of the frame down, in
  declaration order.
- An inline's locals and the by-value argument copies of a call go below them.
  Within one inline expansion, the first one created gets the *lowest* slot;
  earlier expansions sit above later ones.
- So if the original has a copy *below* an inline's locals (e.g.
  `Angle d = AngleTo(...)` where `d` sits under the inline's `a` and `v`), the
  original wrote the inline out by hand in the function: declare `a`, `v`,
  then `d` as function locals (WorldApi13689C's facing functions).
- GC/1.2.5n (the SDK's MDM driver): a local that is assigned but never read
  still gets a stack slot, which changes the frame size.
- By-value struct arguments follow the same rule (batch 61, the menu
  DrawItems): a `TextColor` passed straight to `GXSetChanMatColor` gets a
  function-level copy slot, one passed through `SetColor(const TextColor&)`
  gets its copy below those, and one passed through an inline that calls
  `SetColor` (two levels deep) gets the lowest. When a later call's copy (the
  mark colour) sits *above* earlier ones in the original, route the earlier
  calls through the inline; when one copy is lowest of all, nest it a level
  deeper (`SetItemColor(frame)`).

## Tricks that closed functions

- **`bool`, not `u8`, for a 0/1 result the callee doesn't mask** (2026-12-16, 7f538cc2). If the callee computes a comparison and returns it with no `clrlwi`, but callers test it with `clrlwi.`, the type is `bool`: with `u8` MWCC adds a `clrlwi` in the callee. Retype every declaration and the locals/parameters that carry the result (a `u8` local or parameter fed from a `bool` gains a `clrlwi`). Creature V74/V78: 8 functions.
- **A zero-extended `0xFFFF` means a `u16` store** (2d46d65f). `lis rX,1; subi rX,rX,1` before an `sth` is the u16 constant 0x0000FFFF; an `s16` destination gives `li rX,-1`. Use the field's u16 view.
- **Switch pivot: list the excluded case on the assert arm** (2d46d65f). MWCC's binary search pivots on the case values; `case 3: default: while (true) {}` (mode 3 already rejected above) moved the pivot from 1 to 2 as in the original.
- **Name an array index to stop the -1 being folded** (2d46d65f). `int i = level - 1; return t[kind - 1][i];` keeps `subi; slwi` like the original, where `t[kind - 1][level - 1]` folds the -1 into the displacement.


Each of these changes the compiler's virtual-register numbering, which decides
who gets r31, r30, … Most were found by the permuter, then reused by hand.

- **Declaration order:** declare every local at the top in a particular order
  and assign later. Different orders score differently; sweep them with
  `vrun.py`.
- **Mask a load:** `u16 x = *(u16*)p & 0xFFFF;` — no new instructions, but a
  new temp that renumbers registers. Loading the two values in the other
  order can matter too.
- **Odd-typed copies:** an `s32` copy of a parameter; a `u64` cast in an
  address (`*(u16*)(u64)p`); an `s64` temporary (`s64 w; s32 x = w = (s32)v;`).
- **`char` vs `s8`:** a plain `char` local gives `lbz r0` then `extsb`; `s8` or
  `int` loads straight into the target register.
- **Tiny getter inlines:** wrapping a call or a field read in a
  `static inline` fixed about ten swaps across batches 57–58 (`autowrap.py`
  automates the search). An inline returning `volatile u32` flipped the add
  operand order in table indexing; one returning `const u8` (not plain `u8`)
  matched where nothing else did.
- **Message blocks as inlines:** moving a `BeginHostMsg … EndHostMsg` block into
  an inline (or nesting it one level deeper) reorders its temporaries.
- **Switch shape:** listing `case N: return;` first emits the extra `b` after
  the compare tree.
- **Bool and narrowing:** `bool r = X != 0; return r;`, `(u8)(x != 0)`, keep
  values `int` and narrow with `(u8)` only at the compare/return.
- **Getter return type:** a getter returning `int` for a `u16` field, stored
  into a `u16` local, gives `lhz r0` + `clrlwi rN,r0,16` where a `u16` return
  loads straight into rN (STechniqueFeatAbsorb).
- **Multiply in place:** `x = a; x *= b;` puts the product in `a`'s register,
  where `x = a * b;` gives it `x`'s (HVQM4PlayerExCreate).
- **A stance read through a getter plus a plain-field named local** together
  reordered four saved registers in StateHit; neither alone did.
- **Subtract in place for floats:** `dx -= c; pan = k * (dx / d);` keeps the
  difference in `dx`'s FPR, where `k * ((dx - c) / d)` gives it a new one
  (sound_3d.cpp, batch 60). The float twin of "multiply in place".
- **A const cast as a call argument:** `F((const u8)mIndex, ...)` adds a temp
  like a getter inline and fixed an epilogue restore order
  (TFHFCurveObjectPolygonBlendWeight).
- **`(bool)x` vs `x != 0`:** for a `u8` argument, `(bool)(s8)b` gives
  `subic`/`subfe` + `clrlwi` where `!= 0` gives `neg`/`or`/`srwi`. Check for
  a leftover `#pragma optimize_for_size off` first: it changed the result too
  (GodCreature::Show).
- **Struct arguments by value without a copy:** if the original passes a
  local `TextColor`/`GXColor` straight from its own slot (no `lwz`/`stw` copy
  to an argument slot), the callee takes it by `const T&` (the same ABI for
  structs). A by-value argument copied straight from `.rodata` is
  `*(const T*)sTable`, not a named local. Function-scope `static const`
  colours are read in place; plain `const` locals are copied from templates
  (FrameGodNameText).
- **`c = test ? c : 0` vs `if (!test) c = 0`:** the ternary gives the
  original's `beq; b; li 0` shape (FrameGodNameText).
- **A temporary that sits below another and is stored late** was built
  inside an inline callee: a constructor overload that makes the zero size
  itself (`MenuFrame(pos, menu, strategy, font, animate)`) put it at 0x8 under
  the position at 0xC (MenuGodTargetSelect).
- **Read a twice-used global pointer once:** `View* v = gList.mState;
  v->mFlag = 1; v->Show();` when the original doesn't reload it after the
  store.
- **No `self` copy of `this`:** `T* self = (T*)this;` adds a copy vreg that
  let the scheduler put the vptr load before `mr r3`; calling through
  `((T*)this)->F()` each time matched (MenuShopSellStrategy::DrawItem).
- **Bounds-checked index by reference:** `ItemNameOf(const u16& id)` (check,
  then `gItemNames[id]`) kept the table address after the scaled index, where
  a by-value `u16` or a local scheduled it first (MenuShopBuyStrategy).
- **Raw s16 in a saved register:** `int frame = CurFrame();` with `(s16)frame`
  at each use gives the original's raw `lha` into a saved register plus an
  `extsh` per use; `s16 frame = ...` normalises once.
- **No reassociation:** `t = travel + 6; t = (s16)frame + t;` as separate
  statements keeps `+ 6` on travel; `frame + (travel + 6)` is reassociated.
- **A callee's return type** can be the whole difference: the permuter
  matched SpellFire's GetHitFrame by declaring `MotionPlayer::GetFrame` as
  returning `short`. Before proposing such a header change, measure it on
  every caller with an include overlay (`-i overlay/` ahead of `include`;
  batch 61's `impact.py`): here it closed four functions and moved ten.

## Copies that match in one module only

A shared source builds one copy per module. When one copy is exact and
another is far off, the cause is usually behaviour, not codegen: the
original modules really differ, or the source wrongly compiles something
out of one. Pair copies by name (methods keep their names across modules)
or by aligning each unit's function-size sequence (for `fn_` names), and
list the pairs where exactly one copy is at 100%. In December 2026 this
found three: TargetFilterProvideExp::Collect (the server copy adds no one),
fn_3_B3A4 (offline, the timeout runs only while fn_3_2D8F8 holds) and
CameraField::Release (the server copy frees the follow model too). The
copies still left on that list are register-only, or differ in size
between modules.


- **Inline destructor of the wrapper class:** a `Menu` subclass whose
  destructor sits at the very end of `.text` in the original, after the
  strategy's functions, had it defined inline in the class
  (`virtual ~MenuShopBuy() {}`). That also emits the strategy's RTTI and
  vtable before the menu's in `.data`, as in the original; out of line, the
  menu's vtable came first and the REL link failed its SHA check.
- A weak vtable our object emits that the original unit lacks
  (`__vt__18MyBackpackObserver`) is dropped at link and does not block the
  SHA check, though objdiff's `.data` score shows it.

## Gotchas

- Don't run two ninja-based `vrun.py` jobs in the same checkout at once.
- A watcher loop using `pgrep -f permuter.py` matches itself and never exits;
  use `pgrep -x` or a pid file, and kill leftovers before removing a worktree.
- The permuter parses C only; everything C++ goes through `compile_cpp.sh`'s
  `V_`/`P_` rewriting and the prelude.
- Argument-order scheduling misses (e.g. PsOn_0171) are not reachable by the
  permuter's rewrites; 122k iterations found nothing.
- Case directories contain objects built from the original game; keep them
  under `build/` (git-ignored), never commit them.
