#!/usr/bin/env python3
"""List and extract entries from Homeland's all.bin archive.

all.bin has no header or names. Its index lives in main.dol .rodata
(see docs/disc_layout.md):
  - offset table: u32[N+1] file offsets at 0x800E52D4 (N = 0x3C0F entries)
  - group table:  {u16 first, u16 count}[2295] at 0x800E2EF8
    (first == 0xFFFF means an empty group)

Input is either the disc image (main.dol and all.bin are located via the FST)
or an already extracted main.dol + all.bin pair.

Usage:
  tools/allbin.py [--iso ISO | --dol DOL --allbin BIN] info
  tools/allbin.py [...] list [--csv]
  tools/allbin.py [...] extract OUTDIR [--raw | --split] [--ids 0-99,120]
  tools/allbin.py [...] repack REPLACE_DIR OUT_ALLBIN OUT_DOL
  tools/allbin.py --iso ISO build-iso REPLACE_DIR OUT_ISO [--file alone.rel=PATH ...]

extract writes one file per entry plus manifest.csv. COMP entries are
decompressed unless --raw is given. Files are named <id>.<ext>, where ext
comes from the (decompressed) content's magic; an unpacked COMP payload with
no known magic is written as <id>.unc. Every unpacked COMP payload seen so far
is a sub-archive (u32 count, u32 offsets[count + 1]); --split writes its
members as <id>/NNN.<ext> instead.

repack / build-iso rebuild all.bin with entries replaced by files in
REPLACE_DIR named <id>.<ext> (decimal id, e.g. 00086.cndy from cndy.py
insert). Each file is the entry exactly as stored: a COMP entry must be
replaced by COMP data (no compressor exists yet). The all.bin offset table in
main.dol is rewritten to match. build-iso copies the disc image, writes the
new all.bin in place if it fits (else into the free space before the first
file, or after the last one; a file may also grow into the padding before
the next), updates its FST entry and patches main.dol in
place.
"""

import argparse
import csv
import os
import shutil
import signal
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comp import decompress  # noqa: E402

DEFAULT_ISO = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "orig", "GHEE91", "homeland.iso",
)

OFFSET_TABLE = 0x800E52D4
ENTRY_COUNT = 0x3C0F
GROUP_TABLE = 0x800E2EF8
GROUP_COUNT = 2295

KINDS = [
    (b"COMP", "comp"),
    (b"CNDY", "cndy"),
    (b"\x00\x20\xaf\x30", "tpl"),
    (b"HVQM", "h4m"),
    (b"RIFF", "riff"),
]


def kind_of(data: bytes) -> str:
    for magic, name in KINDS:
        if data.startswith(magic):
            return name
    return "bin"


class Source:
    """Random access to main.dol and all.bin, from an ISO or loose files."""

    def __init__(self, iso=None, dol=None, allbin=None):
        if iso:
            self.f = open(iso, "rb")
            hdr = self._read(0, 0x440)
            dol_off, fst_off, fst_size = struct.unpack(">III", hdr[0x420:0x42C])
            self.dol_off, self.fst_off, self.fst_size = dol_off, fst_off, fst_size
            self.dol = self._read_dol(dol_off)
            self.allbin_off, self.allbin_size = self._fst_lookup(fst_off, fst_size, "all.bin")
        else:
            with open(dol, "rb") as fh:
                self.dol = fh.read()
            self.f = open(allbin, "rb")
            self.allbin_off = 0
            self.allbin_size = os.path.getsize(allbin)

    def _read(self, off, size):
        self.f.seek(off)
        return self.f.read(size)

    def _read_dol(self, off):
        hdr = self._read(off, 0x100)
        offs = struct.unpack(">18I", hdr[0x00:0x48])
        sizes = struct.unpack(">18I", hdr[0x90:0xD8])
        end = max(o + s for o, s in zip(offs, sizes) if s)
        return self._read(off, end)

    def _fst_lookup(self, fst_off, fst_size, name):
        fst = self._read(fst_off, fst_size)
        n = struct.unpack(">I", fst[8:12])[0]
        strtab = n * 12
        for i in range(1, n):
            e = fst[i * 12:i * 12 + 12]
            if e[0] != 0:
                continue  # directory
            name_off = int.from_bytes(e[1:4], "big")
            nm = fst[strtab + name_off:fst.index(b"\0", strtab + name_off)].decode("ascii", "replace")
            if nm == name:
                self.fst_entry = fst_off + i * 12
                self.first_file = min(
                    struct.unpack(">I", fst[k * 12 + 4:k * 12 + 8])[0]
                    for k in range(1, n) if fst[k * 12] == 0)
                return struct.unpack(">II", e[4:12])
        raise SystemExit(f"{name} not found in FST")

    def fst_files(self):
        """{path: (fst_entry_offset, data_offset, size)} for every file on the disc."""
        fst = self._read(self.fst_off, self.fst_size)
        n = struct.unpack(">I", fst[8:12])[0]
        strtab = n * 12
        out = {}
        dirs = [(n, "")]  # (end index, path prefix)
        for i in range(1, n):
            while dirs and i >= dirs[-1][0]:
                dirs.pop()
            e = fst[i * 12:i * 12 + 12]
            name_off = int.from_bytes(e[1:4], "big")
            nm = fst[strtab + name_off:fst.index(b"\0", strtab + name_off)].decode("ascii", "replace")
            prefix = dirs[-1][1] if dirs else ""
            a, b = struct.unpack(">II", e[4:12])
            if e[0]:
                dirs.append((b, prefix + nm + "/"))
            else:
                out[prefix + nm] = (self.fst_off + i * 12, a, b)
        return out

    def dol_offset(self, addr, size):
        """File offset in main.dol of the bytes at addr..addr+size."""
        offs = struct.unpack(">18I", self.dol[0x00:0x48])
        addrs = struct.unpack(">18I", self.dol[0x48:0x90])
        sizes = struct.unpack(">18I", self.dol[0x90:0xD8])
        for o, a, s in zip(offs, addrs, sizes):
            if s and a <= addr and addr + size <= a + s:
                return o + addr - a
        raise SystemExit(f"address {addr:#x} not in main.dol")

    def dol_bytes(self, addr, size):
        o = self.dol_offset(addr, size)
        return self.dol[o:o + size]

    def entry(self, off, size):
        return self._read(self.allbin_off + off, size)


def load_index(src: Source):
    raw = src.dol_bytes(OFFSET_TABLE, 4 * (ENTRY_COUNT + 1))
    offsets = struct.unpack(f">{ENTRY_COUNT + 1}I", raw)
    if any(b <= a for a, b in zip(offsets, offsets[1:])):
        raise SystemExit("offset table is not increasing; wrong main.dol?")
    if offsets[-1] > src.allbin_size:
        raise SystemExit("offset table runs past end of all.bin; wrong disc?")

    raw = src.dol_bytes(GROUP_TABLE, 4 * GROUP_COUNT)
    group_of = [None] * ENTRY_COUNT
    for g in range(GROUP_COUNT):
        first, count = struct.unpack(">HH", raw[g * 4:g * 4 + 4])
        if first == 0xFFFF:
            continue
        for i in range(first, first + count):
            group_of[i] = g
    return offsets, group_of


def split_pack(data: bytes):
    """Split an unpacked COMP payload: u32 count, u32 offsets[count + 1].

    offsets[0] is the header size and offsets[count] the payload size.
    Returns the member byte strings, or None if the header doesn't fit.
    """
    if len(data) < 8:
        return None
    n = struct.unpack(">I", data[:4])[0]
    hdr = 4 + 4 * (n + 1)
    if n == 0 or hdr > len(data):
        return None
    o = struct.unpack(f">{n + 1}I", data[4:hdr])
    if o[0] != hdr or o[-1] != len(data) or any(b < a for a, b in zip(o, o[1:])):
        return None
    return [data[a:b] for a, b in zip(o, o[1:])]


def parse_ids(spec, limit):
    ids = set()
    for part in spec.split(","):
        if "-" in part:
            a, b = part.split("-")
            ids.update(range(int(a, 0), int(b, 0) + 1))
        else:
            ids.add(int(part, 0))
    bad = [i for i in ids if not 0 <= i < limit]
    if bad:
        raise SystemExit(f"ids out of range: {sorted(bad)[:5]}")
    return sorted(ids)


def rows(src, offsets, group_of, ids):
    for i in ids:
        off, size = offsets[i], offsets[i + 1] - offsets[i]
        yield i, off, size, kind_of(src.entry(off, 4)), group_of[i]


def cmd_info(src, offsets, group_of, _args):
    counts = {}
    for _, _, size, kind, _ in rows(src, offsets, group_of, range(ENTRY_COUNT)):
        c = counts.setdefault(kind, [0, 0])
        c[0] += 1
        c[1] += size
    print(f"all.bin: {src.allbin_size:#x} bytes, {ENTRY_COUNT} entries, "
          f"{sum(g is not None for g in group_of)} in {GROUP_COUNT} groups")
    for kind, (n, size) in sorted(counts.items(), key=lambda kv: -kv[1][1]):
        print(f"  {kind:5} {n:6} entries {size / 2**20:9.1f} MiB")


def cmd_list(src, offsets, group_of, args):
    w = csv.writer(sys.stdout) if args.csv else None
    if w:
        w.writerow(["id", "offset", "size", "kind", "group"])
    for i, off, size, kind, g in rows(src, offsets, group_of, range(ENTRY_COUNT)):
        gs = "" if g is None else g
        if w:
            w.writerow([i, f"{off:#x}", size, kind, gs])
        else:
            print(f"{i:5} {off:#010x} {size:9} {kind:5} {gs}")


def cmd_extract(src, offsets, group_of, args):
    ids = parse_ids(args.ids, ENTRY_COUNT) if args.ids else range(ENTRY_COUNT)
    os.makedirs(args.outdir, exist_ok=True)
    errors = 0
    with open(os.path.join(args.outdir, "manifest.csv"), "w", newline="") as mf:
        w = csv.writer(mf)
        w.writerow(["id", "offset", "size", "kind", "group", "file", "unpacked_size"])
        for n, i in enumerate(ids):
            off, size = offsets[i], offsets[i + 1] - offsets[i]
            data = src.entry(off, size)
            kind = kind_of(data)
            unpacked = ""
            if kind == "comp" and not args.raw:
                try:
                    data = decompress(data)
                    unpacked = len(data)
                    kind = kind_of(data)
                    ext = kind if kind != "bin" else "unc"
                except ValueError as e:
                    print(f"{i}: COMP decode failed ({e}); writing raw", file=sys.stderr)
                    errors += 1
                    ext = "comp"
            else:
                ext = kind
            members = split_pack(data) if args.split and ext == "unc" else None
            if members is not None:
                name = f"{i:05d}"
                os.makedirs(os.path.join(args.outdir, name), exist_ok=True)
                for k, m in enumerate(members):
                    with open(os.path.join(args.outdir, name, f"{k:03d}.{kind_of(m)}"), "wb") as fh:
                        fh.write(m)
            else:
                name = f"{i:05d}.{ext}"
                with open(os.path.join(args.outdir, name), "wb") as fh:
                    fh.write(data)
            g = group_of[i]
            w.writerow([i, f"{off:#x}", size, kind_of(src.entry(off, 4)),
                        "" if g is None else g, name, unpacked])
            if n % 1000 == 999:
                print(f"  {n + 1}/{len(ids)}", file=sys.stderr)
    print(f"extracted {len(ids)} entries to {args.outdir}"
          + (f" ({errors} COMP errors)" if errors else ""))


def load_replacements(directory):
    repl = {}
    for fn in sorted(os.listdir(directory)):
        path = os.path.join(directory, fn)
        stem, ext = os.path.splitext(fn)
        if not os.path.isfile(path) or not stem.isdigit():
            continue
        if ext in (".unc", ".csv"):
            raise SystemExit(f"{fn}: replacements must be stored entries, not unpacked COMP data")
        i = int(stem)
        if not 0 <= i < ENTRY_COUNT:
            raise SystemExit(f"{fn}: id out of range")
        if i in repl:
            raise SystemExit(f"{fn}: more than one replacement for entry {i}")
        repl[i] = path
    return repl


def write_allbin(src, offsets, repl, out):
    """Stream the rebuilt all.bin to file object out; return new offsets."""
    new = []
    pos = 0
    for i in range(ENTRY_COUNT):
        off, size = offsets[i], offsets[i + 1] - offsets[i]
        if i in repl:
            with open(repl[i], "rb") as fh:
                data = fh.read()
            orig_comp = src.entry(off, 4) == b"COMP"
            if orig_comp and not data.startswith(b"COMP"):
                raise SystemExit(f"entry {i} is COMP-compressed; its replacement must be too")
            data += b"\0" * (-len(data) % 4)
        else:
            data = src.entry(off, size)
        new.append(pos)
        out.write(data)
        pos += len(data)
    new.append(pos)
    tail = src.allbin_size - offsets[-1]  # 4 zero bytes on the original disc
    out.write(b"\0" * tail)
    return new, pos + tail


def patched_dol(src, new_offsets, base=None):
    """main.dol (src's, or base bytes) with the all.bin offset table replaced."""
    dol = bytearray(src.dol if base is None else base)
    o = src.dol_offset(OFFSET_TABLE, 4 * (ENTRY_COUNT + 1))
    if base is not None:
        # A rebuilt main.dol (e.g. the full-source build) may have moved the
        # table: find it by its contents, not the original's address.
        table = src.dol[o:o + 4 * (ENTRY_COUNT + 1)]
        found = bytes(dol).find(table)
        if found >= 0:
            dol[found:found + len(table)] = struct.pack(f">{ENTRY_COUNT + 1}I", *new_offsets)
            return bytes(dol)
    if base is not None and dol[:0xE4] != bytearray(src.dol[:0xE4]):
        # header may differ (extra sections); the table's section must not move
        offs = struct.unpack_from(">18I", dol, 0)
        addrs = struct.unpack_from(">18I", dol, 0x48)
        sizes = struct.unpack_from(">18I", dol, 0x90)
        o = next(off + OFFSET_TABLE - a for off, a, sz in zip(offs, addrs, sizes)
                 if sz and a <= OFFSET_TABLE < a + sz)
    dol[o:o + 4 * (ENTRY_COUNT + 1)] = struct.pack(f">{ENTRY_COUNT + 1}I", *new_offsets)
    return bytes(dol)


def cmd_repack(src, offsets, _group_of, args):
    repl = load_replacements(args.replace_dir)
    with open(args.out_allbin, "wb") as fh:
        new, size = write_allbin(src, offsets, repl, fh)
    with open(args.out_dol, "wb") as fh:
        fh.write(patched_dol(src, new))
    print(f"replaced {len(repl)} entries; all.bin {src.allbin_size:#x} -> {size:#x} bytes")


def cmd_build_iso(src, offsets, _group_of, args):
    if not hasattr(src, "fst_entry"):
        raise SystemExit("build-iso needs --iso")
    files = src.fst_files()
    extra = []
    new_dol = None
    for spec in args.file or []:
        name, _, path = spec.partition("=")
        if name == "main.dol" and path:
            with open(path, "rb") as fh:
                new_dol = fh.read()
            continue
        if name not in files or not path:
            raise SystemExit(f"--file {spec}: expected DISC_PATH=LOCAL_PATH with a file on the disc")
        if name == "all.bin":
            raise SystemExit("all.bin is rebuilt from REPLACE_DIR; don't pass it with --file")
        extra.append((name, path))

    repl = load_replacements(args.replace_dir)
    tmp = args.out_iso + ".allbin.tmp"
    with open(tmp, "wb") as fh:
        new, size = write_allbin(src, offsets, repl, fh)
    jobs = [("all.bin", tmp, size)] + [(n, p, os.path.getsize(p)) for n, p in extra]

    # Grown files go into the free space between the FST and the first file.
    cursor = (src.fst_off + src.fst_size + 0x7FFF) & ~0x7FFF
    dol_bytes = patched_dol(src, new, new_dol)
    dol_where = src.dol_off
    if len(dol_bytes) > src.fst_off - src.dol_off:
        dol_where = cursor
        cursor = (cursor + len(dol_bytes) + 0x7FFF) & ~0x7FFF
    # When that is full (a translated disc may have used it), the space after
    # the last file, up to the end of the image.
    tail = (max(o + s for _, o, s in files.values()) + 0x7FFF) & ~0x7FFF
    disc_end = os.path.getsize(src.f.name)
    plan = []
    for name, path, nsize in jobs:
        entry, off, osize = files[name]
        nxt = min([o for _, o, _ in files.values() if o > off] + [disc_end])
        if nsize <= osize or off + nsize <= nxt:  # the padding before the next file is free
            where = off
        elif (cursor + nsize + 0x7FFF) & ~0x7FFF <= src.first_file:
            where = cursor
            cursor = (cursor + nsize + 0x7FFF) & ~0x7FFF
        elif tail + nsize <= disc_end:
            where = tail
            tail = (tail + nsize + 0x7FFF) & ~0x7FFF
        else:
            raise SystemExit(f"{name} ({nsize:#x} bytes) doesn't fit in the disc's free space")
        plan.append((name, path, nsize, entry, off, osize, where))
    try:
        shutil.copyfile(src.f.name, args.out_iso)
        with open(args.out_iso, "r+b") as iso:
            for name, path, nsize, entry, off, osize, where in plan:
                with open(path, "rb") as fh:
                    iso.seek(where)
                    shutil.copyfileobj(fh, iso, 1 << 22)
                iso.seek(entry + 4)
                iso.write(struct.pack(">II", where, nsize))
                how = "in place" if where == off else f"moved to {where:#x}"
                print(f"  {name}: {osize:#x} -> {nsize:#x} bytes ({how})")
            iso.seek(dol_where)
            iso.write(dol_bytes)
            if dol_where != src.dol_off:
                iso.seek(0x420)
                iso.write(struct.pack(">I", dol_where))
            if new_dol is not None:
                how = "in place" if dol_where == src.dol_off else f"moved to {dol_where:#x}"
                print(f"  main.dol: {len(src.dol):#x} -> {len(dol_bytes):#x} bytes ({how})")
    finally:
        os.remove(tmp)
    nfiles = len(extra) + (new_dol is not None)
    print(f"replaced {len(repl)} all.bin entries and {nfiles} disc files; wrote {args.out_iso}")


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--iso", help=f"disc image (default {DEFAULT_ISO})")
    p.add_argument("--dol", help="extracted main.dol (use with --allbin)")
    p.add_argument("--allbin", help="extracted all.bin (use with --dol)")
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("info", help="summary by entry kind")
    lp = sub.add_parser("list", help="one line per entry")
    lp.add_argument("--csv", action="store_true")
    ep = sub.add_parser("extract", help="write entries to a directory")
    ep.add_argument("outdir")
    ep.add_argument("--raw", action="store_true", help="don't decompress COMP entries")
    ep.add_argument("--split", action="store_true",
                    help="split unpacked COMP sub-archives into <id>/NNN.<ext> folders")
    ep.add_argument("--ids", help="e.g. 0-99,120")
    rp = sub.add_parser("repack", help="write a rebuilt all.bin and main.dol")
    rp.add_argument("replace_dir")
    rp.add_argument("out_allbin")
    rp.add_argument("out_dol")
    bp = sub.add_parser("build-iso", help="write a disc image with all.bin rebuilt")
    bp.add_argument("replace_dir")
    bp.add_argument("out_iso")
    bp.add_argument("--file", action="append", metavar="DISC_PATH=LOCAL_PATH",
                    help="also replace a disc file, e.g. alone.rel=new/alone.rel or "
                         "main.dol=new/main.dol (repeatable)")
    args = p.parse_args()
    if hasattr(signal, "SIGPIPE"):
        signal.signal(signal.SIGPIPE, signal.SIG_DFL)  # quiet `| head`

    if bool(args.dol) != bool(args.allbin):
        p.error("--dol and --allbin go together")
    if args.dol and args.iso:
        p.error("use either --iso or --dol/--allbin")
    src = Source(iso=None if args.dol else (args.iso or DEFAULT_ISO),
                 dol=args.dol, allbin=args.allbin)
    offsets, group_of = load_index(src)
    {"info": cmd_info, "list": cmd_list, "extract": cmd_extract,
     "repack": cmd_repack, "build-iso": cmd_build_iso}[args.cmd](
        src, offsets, group_of, args)


if __name__ == "__main__":
    main()
