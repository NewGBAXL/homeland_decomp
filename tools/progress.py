#!/usr/bin/env python3
"""Summarize decomp progress from objdiff's report.json and keep a history.

Usage:
    python tools/progress.py            # print a per-module summary
    python tools/progress.py --record   # also append a snapshot to progress/history.json
    python tools/progress.py --units    # also list every complete unit
    python tools/progress.py --export DIR  # write history/modules/units CSVs from history.json

Run `ninja` (or `ninja build/GHEE91/report.json`) first so the report is current.
A snapshot is keyed by commit; recording again on the same commit replaces it.
Snapshots taken with uncommitted changes in src/ are flagged "dirty".
"""

import argparse
import os
import datetime
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REPORT = ROOT / "build" / "GHEE91" / "report.json"
HISTORY = ROOT / "progress" / "history.json"
MODULES = ["main", "start", "alone", "client", "server"]


def git(*args: str) -> str:
    return subprocess.run(
        ["git", *args], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout.strip()


def measures(m: dict) -> dict:
    """Normalize an objdiff measures block (u64 fields are JSON strings)."""
    def i(k: str) -> int:
        return int(m.get(k, 0) or 0)

    return {
        "total_code": i("total_code"),
        "matched_code": i("matched_code"),
        "fuzzy_match_percent": round(float(m.get("fuzzy_match_percent", 0) or 0), 4),
        "total_data": i("total_data"),
        "matched_data": i("matched_data"),
        "total_functions": i("total_functions"),
        "matched_functions": i("matched_functions"),
        "total_units": i("total_units"),
        "complete_units": i("complete_units"),
    }


def add(a: dict, b: dict) -> dict:
    out = {k: a.get(k, 0) + b[k] for k in b if k != "fuzzy_match_percent"}
    return out


def summarize(report: dict) -> dict:
    modules: dict = {}
    complete = []
    for unit in report["units"]:
        mod = unit.get("metadata", {}).get("module_name", "?")
        m = measures(unit.get("measures", {}))
        modules[mod] = add(modules.get(mod, {}), m)
        if m["complete_units"]:
            complete.append(
                {
                    "name": unit["name"],
                    "functions": m["total_functions"],
                    "code": m["total_code"],
                }
            )
    return {
        "overall": measures(report["measures"]),
        "categories": {
            c["id"]: measures(c["measures"]) for c in report.get("categories", [])
        },
        "modules": modules,
        "complete_units": sorted(complete, key=lambda u: u["name"]),
    }


def pct(n: int, d: int) -> str:
    return f"{100 * n / d:6.2f}%" if d else "   n/a"


def print_summary(s: dict, list_units: bool) -> None:
    o = s["overall"]
    print(
        f"Overall: {pct(o['matched_code'], o['total_code'])} code "
        f"({o['matched_code']:,} / {o['total_code']:,} bytes), "
        f"{o['matched_functions']:,} / {o['total_functions']:,} functions, "
        f"{o['complete_units']} / {o['total_units']} units complete"
    )
    print()
    print(f"{'module':<8} {'code':>8} {'bytes':>21} {'functions':>13} {'units':>9}")
    order = MODULES + sorted(set(s["modules"]) - set(MODULES))
    for mod in order:
        m = s["modules"].get(mod)
        if not m:
            continue
        print(
            f"{mod:<8} {pct(m['matched_code'], m['total_code']):>8} "
            f"{m['matched_code']:>9,} / {m['total_code']:>9,} "
            f"{m['matched_functions']:>5} / {m['total_functions']:>5} "
            f"{m['complete_units']:>3} / {m['total_units']:>4}"
        )
    if list_units:
        print()
        print("Complete units:")
        for u in s["complete_units"]:
            print(f"  {u['name']:<32} {u['functions']:>4} fn {u['code']:>6} B")


def record(s: dict, rev: str = "HEAD") -> dict:
    # Only a HEAD snapshot can reflect uncommitted work.
    dirty = rev == "HEAD" and bool(
        git("status", "--porcelain", "--", "src", "include", "config")
    )
    snap = {
        "commit": git("rev-parse", "--short", rev),
        "subject": git("log", "-1", "--format=%s", rev),
        "commit_date": git("log", "-1", "--format=%cI", rev),
        "recorded": datetime.datetime.now().astimezone().isoformat(timespec="seconds"),
        "dirty": dirty,
        **s,
    }
    history = json.loads(HISTORY.read_text()) if HISTORY.exists() else []
    history = [h for h in history if h["commit"] != snap["commit"]]
    history.append(snap)
    history.sort(key=lambda h: h["commit_date"])
    HISTORY.parent.mkdir(exist_ok=True)
    HISTORY.write_text(json.dumps(history, indent=1) + "\n")
    return snap


def export(out: Path) -> None:
    """Write the dashboard's CSVs from progress/history.json."""
    import csv

    history = json.loads(HISTORY.read_text())
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "history.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["commit", "date", "subject", "dirty", "matched_code", "total_code",
                    "code_percent", "matched_functions", "total_functions",
                    "complete_units", "total_units"])
        for h in history:
            o = h["overall"]
            w.writerow([h["commit"], h["commit_date"][:10], h["subject"], int(h["dirty"]),
                        o["matched_code"], o["total_code"],
                        round(100 * o["matched_code"] / o["total_code"], 4) if o["total_code"] else 0,
                        o["matched_functions"], o["total_functions"],
                        o["complete_units"], o["total_units"]])
    latest = history[-1]
    with open(out / "modules.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["module", "matched_code", "total_code", "code_percent",
                    "matched_functions", "total_functions", "complete_units", "total_units"])
        order = MODULES + sorted(set(latest["modules"]) - set(MODULES))
        for mod in order:
            m = latest["modules"].get(mod)
            if m:
                w.writerow([mod, m["matched_code"], m["total_code"],
                            round(100 * m["matched_code"] / m["total_code"], 4) if m["total_code"] else 0,
                            m["matched_functions"], m["total_functions"],
                            m["complete_units"], m["total_units"]])
    first_seen = {}
    for h in history:
        for u in h["complete_units"]:
            first_seen.setdefault(u["name"], h["commit"])
    with open(out / "units.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["unit", "module", "functions", "code_bytes", "first_commit"])
        for u in latest["complete_units"]:
            w.writerow([u["name"], u["name"].split("/")[0], u["functions"], u["code"],
                        first_seen[u["name"]]])
    print(f"Wrote history.csv, modules.csv, units.csv to {out}")


def warn_if_stale(report: Path) -> None:
    """Warn when a source, header or config file is newer than the report."""
    t = report.stat().st_mtime
    for top in ("src", "include", "config"):
        for dp, _, files in os.walk(ROOT / top):
            for f in files:
                if os.path.getmtime(os.path.join(dp, f)) > t:
                    print(f"WARNING: {os.path.join(dp, f)} is newer than {report}; "
                          "run `ninja` for current numbers.\n", file=sys.stderr)
                    return


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--record", action="store_true", help="append to progress/history.json")
    p.add_argument("--units", action="store_true", help="list complete units")
    p.add_argument("--commit", default="HEAD",
                   help="commit the report was built from, for backfilling (default: HEAD)")
    p.add_argument("--export", type=Path, metavar="DIR", help="write dashboard CSVs to DIR")
    p.add_argument("--report", type=Path, default=REPORT, help="path to report.json")
    args = p.parse_args()

    if args.export and not args.record and not args.report.exists():
        export(args.export)
        return
    if not args.report.exists():
        sys.exit(f"{args.report} not found; run `ninja` first")
    warn_if_stale(args.report)
    s = summarize(json.loads(args.report.read_text()))
    print_summary(s, args.units)
    if args.record:
        snap = record(s, args.commit)
        flag = " (dirty working tree)" if snap["dirty"] else ""
        print(f"\nRecorded snapshot for {snap['commit']}{flag} in {HISTORY.relative_to(ROOT)}")
    if args.export:
        export(args.export)


if __name__ == "__main__":
    main()
