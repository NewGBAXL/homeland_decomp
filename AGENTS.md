# Notes for AI agents

This repository is a matching decompilation, worked on mostly by AI agents under one
maintainer. Read [`docs/workflow.md`](docs/workflow.md) first: it explains units, shared
sources, the tools, and how to land work. This file lists the rules that matter most.

## What counts as done

- A function is done only when objdiff scores it 100% (`build/GHEE91/report.json`, rewritten
  by every `ninja`). Check scores there or with `tools/permuter/fs.py`; don't claim a match from
  compiler output alone.
- A unit is flipped to `Matching` only when every function and section matches, and the
  full build still reproduces all five binaries.

## Landing

- Run `python3 tools/gate.py` before every commit. Land only if it passes: 5/5 SHA-1 OK and no
  function scoring lower than the baseline.
- Never modify the gate, `config/GHEE91/build.sha1`, objdiff, or the compilers to make work
  pass. If the checker seems wrong, stop and report it.
- Work in your own git worktree and branch; land with `git merge --ff-only`. Other sessions
  may be editing `main` at the same time: stage only your own changes, and never restore whole
  files such as `configure.py` or `symbols.txt` from a snapshot.

## Source rules

- **No fake matches.** No do-nothing code, dead stores or meaningless casts added only to steer
  the compiler. If a function only matches that way, leave it NonMatching and record what was
  tried in its `NONMATCHING` comment.
- **Keep behaviour.** Automated rewrites (statement swaps, tricks.py, rsearch.py) can change
  what non-matching code does. Review every kept change in a function that isn't exact yet.
- **Don't force data.** No new `.data`/`.rodata` objects the original doesn't have.
- Prefer file-local fixes to shared-header changes; a header change moves code in many units.
- **Write constants inline.** Use `printf("text")` and `x * 0.5f`, not `printf(lbl_...)` or an
  `extern f32 lbl_...`, wherever the string or float sits in the unit's own pool. Keep the extern only
  when the original really loads a pointer variable, or the data belongs to another unit or binary.
  If so, say which in a comment. For data-table units, `tools/codegen/inline_strings.py` does this.

## Names

- Use a real name only with evidence: game strings, RTTI, SDK headers, a symbol map, or a
  clear match with a known library. Say where it came from in the commit message.
- Otherwise keep the placeholder (`fn_`, `unk_`, `lbl_`), or pick a plainly descriptive name and
  don't present it as original.

## Outside material

- Never commit game data: no ISO, `.dol`, `.rel`, or anything under `orig/`.
- Import outside source code only if its licence allows it (CC0, MIT or similar). Code with no
  licence is out, however useful.
- State in the commit message where outside symbol names came from.

## Writing

- Commit messages say what changed and why, plainly. Record dead ends where the next person
  will look: in the unit's `NONMATCHING` comment or the matching `docs/` page.
