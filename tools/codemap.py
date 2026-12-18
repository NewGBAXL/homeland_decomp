#!/usr/bin/env python3
"""Write docs/code_index.md: every source file with its size and the first
sentence of its header comment, by directory. Shared sources also list the
module units that build them (configure.py's source= and the thin wrapper files
that #include them).

    python3 tools/codemap.py           # rewrite docs/code_index.md
    python3 tools/codemap.py --check   # exit 1 if the index is out of date

The hand-written overview is docs/code_map.md. Matching status is left out on
purpose (it changes with every flipped unit; see build/GHEE91/report.json).
"""
import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "code_index.md")
EXTS = (".c", ".cpp", ".inc")
# Directories that are imported libraries: listed by count only.
LIBS = {"MSL_C", "Runtime.PPCEABI.H", "TRK_MINNOW_DOLPHIN", "dolphin", "musyx", "linkall"}
ORDER = ["shared", "game", "alone", "client", "server", "start", "avetcp", "eth", "mdm",
         "netcfg", "hvqm4"]
DIR_NOTE = {
    "shared": "Sources compiled for more than one module (`-DMODULE_ALONE/CLIENT/SERVER`).",
    "game": "main.dol's game code: the engine the RELs run on.",
    "alone": "alone.rel only (offline play; the host runs in the same process).",
    "client": "client.rel only (online play against a host).",
    "server": "server.rel only (the built-in host and the god view).",
    "start": "start.rel: boot, title and the save-file screens.",
    "avetcp": "The AVE-TCP network stack in main.dol (C). See docs/avetcp.md.",
    "eth": "The broadband adapter driver (main.dol).",
    "mdm": "The modem driver (main.dol).",
    "netcfg": "Reading the system's network configuration (main.dol).",
    "hvqm4": "The HVQM4 movie player (start.rel).",
}


def header(path):
    """The first sentence of the file's leading // comment ('' if none)."""
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError:
        return "", 0
    text = []
    for line in lines[:40]:
        s = line.strip()
        if s.startswith("//"):
            body = s[2:].strip()
            if body.startswith("NONMATCHING"):
                if text:
                    break
                continue
            text.append(body)
        elif s.startswith("/*") and not text and "*/" in s and "0x" not in s[:8]:
            text.append(s[2:s.index("*/")].strip())
            break
        elif text or (s and not s.startswith("#")):
            break
    t = " ".join(text)
    t = re.sub(r"^main\.dol 0x[0-9A-Fa-f]+(-0x[0-9A-Fa-f]+)?[:.]\s*", "", t)
    t = first_sentence(t)
    if len(t) > 170:
        t = t[:167].rsplit(" ", 1)[0] + "..."
    return t.replace("|", "\\|"), len(lines)


def first_sentence(t):
    """Up to the first full stop outside parentheses, at least 40 characters in."""
    depth = 0
    for i, ch in enumerate(t):
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth = max(0, depth - 1)
        elif ch == "." and depth == 0 and i >= 40 and (i + 1 == len(t) or t[i + 1] == " "):
            if not re.search(r"\b(e\.g|i\.e|etc|vs|cf)$", t[:i]):
                return t[:i + 1]
    return t


def is_wrapper(path):
    try:
        lines = [l.strip() for l in open(path, errors="replace") if l.strip()]
    except OSError:
        return None
    code = [l for l in lines if not l.startswith("//")]
    inc = [l for l in code if l.startswith("#include")]
    if inc and len(code) <= 4:
        m = re.search(r'"(?:\.\./)*(?:src/)?(shared/[^"]+)"', inc[-1])
        if m:
            return m.group(1)
    return None


def builders():
    """shared/X -> sorted list of 'module/Unit' that build it."""
    out = collections.defaultdict(set)
    cfg = open(os.path.join(ROOT, "configure.py")).read()
    for m in re.finditer(r'Object\(\s*\w+,\s*"([^"]+)"\s*,\s*source="([^"]+)"', cfg):
        out[m.group(2)].add(os.path.splitext(m.group(1))[0])
    for mod in ("alone", "client", "server", "start"):
        d = os.path.join(ROOT, "src", mod)
        for f in os.listdir(d):
            try:
                text = open(os.path.join(d, f), errors="replace").read()
            except OSError:
                continue
            for m in re.finditer(r'^\s*#include\s+"(?:\.\./)*(?:src/)?(shared/[^"]+)"', text, re.M):
                out[m.group(1)].add(mod + "/" + os.path.splitext(f)[0])
    # A shared file included by another shared file inherits its builders.
    cfg_inc = {}
    sd = os.path.join(ROOT, "src", "shared")
    for f in os.listdir(sd):
        try:
            text = open(os.path.join(sd, f), errors="replace").read()
        except OSError:
            continue
        cfg_inc["shared/" + f] = re.findall(r'^\s*#include\s+"(?:\.\./shared/|shared/)?([^"/]+\.(?:inc|cpp))"', text, re.M)
    for _ in range(3):
        for parent, kids in cfg_inc.items():
            for k in kids:
                out["shared/" + k] |= out.get(parent, set())
    return out


def build():
    by = builders()
    src = os.path.join(ROOT, "src")
    lines = [
        "# Source index",
        "",
        "Generated by `tools/codemap.py`; don't edit by hand. Each file's size and the first",
        "sentence of its header comment. The overview by game system is",
        "[code_map.md](code_map.md). Thin wrapper files (a single `#include` of a shared",
        "source) are not listed; the shared source names the units that build it.",
        "",
    ]
    dirs = [d for d in ORDER if os.path.isdir(os.path.join(src, d))]
    dirs += sorted(d for d in os.listdir(src)
                   if os.path.isdir(os.path.join(src, d)) and d not in dirs and d not in LIBS)
    libs = []
    for d in sorted(LIBS):
        p = os.path.join(src, d)
        if os.path.isdir(p):
            n = sum(1 for r, _, fs in os.walk(p) for f in fs if f.endswith(EXTS))
            libs.append(f"`{d}` ({n})")
    lines.append("Imported libraries, not listed: " + ", ".join(libs) + ".")
    lines.append("")
    for d in dirs:
        root = os.path.join(src, d)
        files = sorted(os.path.relpath(os.path.join(r, f), root)
                       for r, _, fs in os.walk(root) for f in fs if f.endswith(EXTS))
        rows = []
        for rel in files:
            p = os.path.join(root, rel)
            if d in ("alone", "client", "server", "start") and is_wrapper(p):
                continue
            text, n = header(p)
            used = ""
            if d == "shared":
                u = sorted(by.get("shared/" + rel.replace(os.sep, "/"), ()))
                used = ", ".join(u)
            rows.append((rel, n, used, text))
        lines.append(f"## src/{d} ({len(rows)} files)")
        lines.append("")
        if d in DIR_NOTE:
            lines.append(DIR_NOTE[d])
            lines.append("")
        if d == "shared":
            lines.append("| File | Lines | Built as | What it is |")
            lines.append("|---|---|---|---|")
            for rel, n, used, text in rows:
                lines.append(f"| `{rel}` | {n} | {used} | {text} |")
        else:
            lines.append("| File | Lines | What it is |")
            lines.append("|---|---|---|")
            for rel, n, used, text in rows:
                lines.append(f"| `{rel}` | {n} | {text} |")
        lines.append("")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true", help="fail if docs/code_index.md is stale")
    a = ap.parse_args()
    text = build()
    if a.check:
        old = open(OUT).read() if os.path.exists(OUT) else ""
        if old != text:
            print("docs/code_index.md is out of date: run python3 tools/codemap.py")
            sys.exit(1)
        print("docs/code_index.md is up to date")
        return
    open(OUT, "w").write(text)
    print(f"wrote {os.path.relpath(OUT, ROOT)} ({text.count(chr(10)) + 1} lines)")


if __name__ == "__main__":
    main()
