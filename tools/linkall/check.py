#!/usr/bin/env python3
# check.py: a smoke check for the full-source (--link-all) build, to run
# before booting it (docs/full_source_build.md).
#
# Reports:
#   1. link-all traps (src/linkall/*_manual.s, "link-all trap NN"): which
#      linked objects reference each one. A referenced trap can be reached;
#      if the game crashes at 0xDEAD00NN, that trap was. A reference known to
#      be guarded is marked "# link-all expected-ref SYM: reason" in the .s.
#   2. m2c leftovers in the sources the link-all build compiles (M2C_
#      macros, "unknown" markers, saved_reg_ names): code m2c
#      could not express, likely wrong at runtime. A saved_reg_ line marked
#      "uninitialized in the original" has been reviewed.
#   3. stack buffers read or written past their declared size
#      (`u8 spXX[N]` accessed at `spXX + off` with off >= N): m2c sizes a
#      buffer by the accesses it saw, so a struct copy or a call can run past
#      it (the bug fixed in 37603422).
#   4. main.dol objects of 0x200+ bytes that were 32-byte aligned in the
#      original but aren't in this build (textures, DMA and card buffers).
#   5. REL data copied from the original (src/linkall/<m>_auto.s) although
#      its unit is built from source and has its own object at that place:
#      two objects where the original had one. Typically a source defines it
#      as a static (`static LocalMessage sMessage;`) while another source
#      names it by its label (`lbl_2_bss_2954`); each side then uses its own
#      copy (the alone ZoneSound::PlayMusic crash). Fix: give the source's
#      object the label's name (or make the users name the source's object).
#      Read-only data (.rodata, .sdata2) is left out: a copy of it is harmless.
#
# usage: python3 tools/linkall/check.py   (after tools/linkall/regen.sh)
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build" / "GHEE91"
NM = str(BUILD.parent / "binutils" / "powerpc-eabi-nm")


def nm_undefined(obj):
    out = subprocess.run([NM, str(obj)], capture_output=True, text=True).stdout
    return {l.split()[-1] for l in out.splitlines() if l.split()[:1] == ["U"]}


def expected_refs():
    # "# link-all expected-ref SYM: why it's referenced but unreachable"
    exp = {}
    for f in (ROOT / "src" / "linkall").glob("*_manual.s"):
        module = f.name.split("_")[0]
        for m in re.finditer(r"link-all expected-ref (\S+): (.*)", f.read_text()):
            exp[(module, m.group(1))] = m.group(2).strip()
    return exp


def traps():
    found = []
    for f in sorted((ROOT / "src" / "linkall").glob("*_manual.s")):
        module = f.name.split("_")[0]
        for m in re.finditer(r"link-all trap (\w+): a crash at (0x\w+) means (\S+) was reached", f.read_text()):
            found.append((module, m.group(1), m.group(2), m.group(3)))
    return found


def check_traps():
    print("== 1. link-all traps")
    objs = list((BUILD / "src").rglob("*.o"))
    refs = {}
    for o in objs:
        for sym in nm_undefined(o):
            refs.setdefault(sym, []).append(o)
    bad = 0
    exp = expected_refs()
    for module, tid, addr, sym in traps():
        users = [o for o in refs.get(sym, []) if f"/src/{module}/" in str(o) or "/src/shared/" in str(o)]
        if users and (module, sym) in exp:
            print(f"  expected    {module} trap {tid} ({addr}) {sym}: {exp[(module, sym)]}")
        elif users:
            bad += 1
            names = ", ".join(sorted({o.stem for o in users})[:6])
            print(f"  REFERENCED  {module} trap {tid} ({addr}) {sym}: from {names}")
        else:
            print(f"  ok          {module} trap {tid} ({addr}) {sym}: not referenced by name")
    print("  (vtable slots are referenced through the vtable, not by name: a trap there can")
    print("   still be reached by a virtual call.)")
    return bad


def linked_sources():
    # every source configure.py builds (link-all links them all)
    cfg = (ROOT / "configure.py").read_text()
    srcs = set()
    for m in re.finditer(r'Object\(\w+,\s*"([^"]+)"(?:,\s*source="([^"]+)")?', cfg):
        p = ROOT / "src" / (m.group(2) or m.group(1))
        if p.exists():
            srcs.add(p)
            # follow one level of wrapper includes ("shared/X.cpp")
            for inc in re.findall(r'#include "((?:shared|game|avetcp)/[^"]+\.(?:cpp|c|inc))"', p.read_text(errors="replace")):
                q = ROOT / "src" / inc
                if q.exists():
                    srcs.add(q)
    return sorted(srcs)


LEFTOVER = re.compile(r"\bM2C_\w+|/\*\s*unknown\b|\bsaved_reg_\w+|\bMIPS2C_\w+|\?\s*/\*")


def check_leftovers(srcs):
    print("== 2. m2c leftovers")
    n = 0
    for p in srcs:
        for i, line in enumerate(p.read_text(errors="replace").splitlines(), 1):
            if LEFTOVER.search(line) and not line.lstrip().startswith("//") and "uninitialized in the original" not in line:
                n += 1
                print(f"  {p.relative_to(ROOT)}:{i}: {line.strip()[:100]}")
    if not n:
        print("  none")
    return n


BUF = re.compile(r"\bu8\s+(sp[0-9A-Fa-f]+)\[(0x[0-9A-Fa-f]+|\d+)\]")


def check_buffers(srcs):
    print("== 3. stack buffers used past their size")
    n = 0
    for p in srcs:
        text = p.read_text(errors="replace")
        # per function: split at top-level definitions
        for fm in re.finditer(r"\n([^\n;{}]+\([^;{}]*\)\s*\{)(.*?)\n\}", text, re.S):
            body = fm.group(2)
            for bm in BUF.finditer(body):
                name, size = bm.group(1), int(bm.group(2), 0)
                for am in re.finditer(r"\b%s\s*\+\s*(0x[0-9A-Fa-f]+|\d+)" % re.escape(name), body):
                    off = int(am.group(1), 0)
                    if off >= size:
                        n += 1
                        line = text[: fm.start(2) + am.start()].count("\n") + 1
                        print(f"  {p.relative_to(ROOT)}:{line}: {name}[{size:#x}] used at +{off:#x}")
    if not n:
        print("  none")
    return n


def check_alignment():
    # Large objects 32-byte aligned in the original but not here: GX textures,
    # DMA buffers and the card work area need it, and the original often has
    # it only by placement (memory_card_driver.cpp's sWorkArea broke saving).
    print("== 4. main.dol objects that lost 32-byte alignment")
    orig = {}
    for l in (ROOT / "config" / "GHEE91" / "symbols.txt").read_text().splitlines():
        m = re.match(r"(\S+) = \.(?:bss|data|sbss|sdata|rodata):0x([0-9A-F]+); // type:object size:0x([0-9A-F]+)", l)
        if m:
            orig[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    out = subprocess.run([NM, str(BUILD / "main.elf")], capture_output=True, text=True).stdout
    now = {}
    for l in out.splitlines():
        p = l.split()
        if len(p) == 3:
            now.setdefault(p[2], int(p[0], 16))
    n = 0
    for name, (a, size) in sorted(orig.items()):
        if a % 32 == 0 and size >= 0x200 and name in now and now[name] % 32:
            n += 1
            print(f"  {name} (size {size:#x}): {a:#x} -> {now[name]:#x}")
    if not n:
        print("  none")
    return n


REL_DATA = (".data", ".bss", ".sdata", ".sbss")


def original_objects(mod):
    # name -> (unit, section, unit offset, size) of the module's asm data objects
    objs = {}
    for f in sorted((BUILD / mod / "asm").rglob("*.s")):
        unit = str(f.relative_to(BUILD / mod / "asm"))[:-2]
        pending = None
        for line in f.read_text().splitlines():
            m = re.match(r"^# (\.\w+):0x([0-9A-F]+) \| 0x[0-9A-F]+ \| size: 0x([0-9A-F]+)", line)
            if m:
                pending = (m.group(1), int(m.group(2), 16), int(m.group(3), 16))
                continue
            m = re.match(r'^\.obj ("[^"]+"|[^,\s]+),', line.strip())
            if m and pending:
                if pending[0] in REL_DATA:
                    objs.setdefault(m.group(1).strip('"'), (unit,) + pending)
                pending = None
    return objs


def object_data_symbols(obj):
    # (section, offset) -> [(name, size)] of an object's data symbols
    out = subprocess.run([NM.replace("-nm", "-objdump"), "-t", str(obj)], capture_output=True, text=True).stdout
    syms = {}
    for line in out.splitlines():
        m = re.match(r"^([0-9a-f]{8}) (.{7}) (\.\w+)\s+([0-9a-f]{8}) (\S+)$", line)
        if m and m.group(3) in REL_DATA and "O" in m.group(2):
            syms.setdefault((m.group(3), int(m.group(1), 16)), []).append((m.group(5), int(m.group(4), 16)))
    return syms


def check_duplicates():
    print("== 5. REL data copied from the original beside the source's own object")
    n = 0
    for mod in ("alone", "client", "server"):
        auto = ROOT / "src" / "linkall" / f"{mod}_auto.s"
        if not auto.exists():
            continue
        copied = {c.strip('"') for c in re.findall(r'^\.obj ("[^"]+"|[^,\s]+),', auto.read_text(), re.M)}
        objs = original_objects(mod)
        cache = {}
        for name in sorted(copied):
            if name not in objs:
                continue
            unit, sect, off, size = objs[name]
            obj = BUILD / "src" / f"{unit}.o"
            if not obj.exists():
                continue  # the unit is linked from the original: the copy is the only one
            if obj not in cache:
                cache[obj] = object_data_symbols(obj)
            here = [s for (sec, o), xs in cache[obj].items() if sec == sect and off <= o < off + size for s in xs]
            if here:
                n += 1
                has = ", ".join(f"{s} ({sz:#x})" for s, sz in here[:3])
                print(f"  {mod} {name} ({sect} size {size:#x}): {unit} has {has}")
    if not n:
        print("  none")
    return n


def main():
    if not (ROOT / "src" / "linkall").exists():
        sys.exit("no src/linkall: run tools/linkall/regen.sh first")
    srcs = linked_sources()
    a = check_traps()
    b = check_leftovers(srcs)
    c = check_buffers(srcs)
    d = check_alignment()
    e = check_duplicates()
    print(f"\n{a} referenced trap(s), {b} m2c leftover line(s), {c} buffer overrun(s), "
          f"{d} misaligned object(s), {e} duplicated object(s)")
    sys.exit(1 if a + b + c + d + e else 0)


if __name__ == "__main__":
    main()
