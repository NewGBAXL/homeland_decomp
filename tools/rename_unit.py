#!/usr/bin/env python3
"""Rename a translation unit's source file everywhere the build and the docs name it.

    python3 tools/rename_unit.py game/unk_800168CC.cpp MenuRing.cpp [more pairs...]
    python3 tools/rename_unit.py --dry-run ...

For each pair it:
  - git-mvs src/<old> to src/<dir>/<new>;
  - rewrites the unit path in configure.py and the module's splits.txt;
  - renames the file-derived symbols in symbols.txt (__sinit_<old>_cpp);
  - rewrites references in src/, include/, docs/, tools/ and config.yml: "<old>.cpp" and the bare
    "<old>" (whole word, so linkall/<old>_data.c keeps its name).
Then run python3 configure.py, rebuild and check that every function scores as before:
the gate keys functions by unit name and skips renamed units, so compare by address
(tools/rename_unit.py --verify <baseline report> compares build/GHEE91/report.json).
"""
import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = os.path.join(ROOT, "config", "GHEE91")
MODULE_DIRS = {"alone": "alone", "client": "client", "server": "server", "start": "start"}
TEXT_DIRS = ["src", "include", "docs", "tools"]
TEXT_EXT = (".c", ".cpp", ".h", ".inc", ".md", ".py", ".s", ".txt", ".tsv", ".sh")


def module_cfg(unit):
    top = unit.split("/")[0]
    if top in MODULE_DIRS:
        return os.path.join(CFG, top)
    return CFG  # main.dol units


def sub_file(path, pairs, dry):
    try:
        text = open(path, encoding="utf-8", newline="").read()
    except (OSError, UnicodeDecodeError):
        return 0
    new = text
    for a, b in pairs:
        new = re.sub(a, b, new, flags=re.M)
    if new != text:
        if not dry:
            open(path, "w", encoding="utf-8", newline="").write(new)
        return 1
    return 0


def rename(old_unit, new_name, dry):
    d = os.path.dirname(old_unit)
    old_base = os.path.splitext(os.path.basename(old_unit))[0]
    new_base = os.path.splitext(new_name)[0]
    new_unit = f"{d}/{new_base}.cpp" if d else f"{new_base}.cpp"
    src_old = os.path.join(ROOT, "src", old_unit)
    src_new = os.path.join(ROOT, "src", new_unit)
    if not os.path.exists(src_old):
        sys.exit(f"no such file: src/{old_unit}")
    if os.path.exists(src_new):
        sys.exit(f"already exists: src/{new_unit}")
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", new_base):
        sys.exit(f"bad name: {new_name}")
    print(f"src/{old_unit} -> src/{new_unit}")
    if not dry:
        subprocess.run(["git", "mv", src_old, src_new], cwd=ROOT, check=True)
    mcfg = module_cfg(old_unit)
    changed = 0
    changed += sub_file(os.path.join(ROOT, "configure.py"),
                        [(re.escape(f'"{old_unit}"'), f'"{new_unit}"')], dry)
    changed += sub_file(os.path.join(mcfg, "splits.txt"),
                        [(rf"^{re.escape(old_unit)}:", f"{new_unit}:")], dry)
    changed += sub_file(os.path.join(mcfg, "symbols.txt"),
                        [(rf"\b(__sinit|__sterm)_{re.escape(old_base)}_cpp\b", rf"\1_{new_base}_cpp")], dry)
    refs = [(rf"\b{re.escape(old_base)}\.cpp\b", f"{new_base}.cpp"),
            (rf"(?<![A-Za-z0-9_]){re.escape(old_base)}(?![A-Za-z0-9_])", f"{new_base}.cpp")]
    changed += sub_file(os.path.join(CFG, "config.yml"), refs, dry)
    for top in TEXT_DIRS:
        for r, ds, fs in os.walk(os.path.join(ROOT, top)):
            ds[:] = [x for x in ds if x not in ("__pycache__",)]
            for f in fs:
                if f.endswith(TEXT_EXT) and f != "rename_unit.py":
                    changed += sub_file(os.path.join(r, f), refs, dry)
    print(f"  {changed} files rewritten")


def verify(base_path):
    def load(p):
        out = {}
        for u in json.load(open(p))["units"]:
            for f in u.get("functions", []):
                a = f.get("metadata", {}).get("virtual_address")
                key = (u["name"].split("/")[0], a, f["name"])
                out[key] = f.get("fuzzy_match_percent") or 0
        return out
    a = load(base_path)
    b = load(os.path.join(ROOT, "build", "GHEE91", "report.json"))
    bad = 0
    for k, s in a.items():
        s2 = b.get(k)
        if s2 is None:
            # A renamed file-local symbol (__sinit_<old>_cpp): look it up by address.
            alt = [v for kk, v in b.items() if kk[0] == k[0] and kk[1] == k[1]]
            s2 = alt[0] if len(alt) == 1 else None
        if s2 is None or s2 < s - 1e-6:
            print(f"CHANGED {k}: {s} -> {s2}")
            bad += 1
    print(f"verify: {len(a)} functions, {bad} lower or missing")
    return bad == 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("pairs", nargs="*", help="old unit path and new file name, repeated")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--verify", metavar="BASELINE_REPORT")
    a = ap.parse_args()
    if a.verify:
        sys.exit(0 if verify(a.verify) else 1)
    if not a.pairs or len(a.pairs) % 2:
        ap.error("give old/new pairs")
    for i in range(0, len(a.pairs), 2):
        rename(a.pairs[i], a.pairs[i + 1], a.dry_run)


if __name__ == "__main__":
    main()
