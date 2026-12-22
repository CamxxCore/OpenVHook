"""Export static class ID symbols from the matching GTA V executable and PDB."""

import argparse
import csv
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import uuid


HERE = Path(__file__).resolve().parent
FIELDS = ("owner", "member", "rva", "stored_u32", "owner_joaat", "owner_matches",
          "member_suffix_joaat", "suffix_matches", "storage", "section", "raw_offset",
          "same_storage_symbols", "same_value_owners", "sources", "mangled")


def joaat(name):
    h = 0
    for byte in name.lower().encode("ascii"):
        h = ((h + byte) * 1025) & 0xffffffff
        h ^= h >> 6
    h = (h * 9) & 0xffffffff
    return ((h ^ (h >> 11)) * 32769) & 0xffffffff


def hex32(value):
    return f"0x{value:08X}" if value is not None else ""


def symbol_records(path):
    # MSF 7 can use several directory-block map pages on older large PDBs.
    # The installed LLVM reader rejects this source with "Too many directory blocks".
    data = path.read_bytes()
    if not data.startswith(b"Microsoft C/C++ MSF 7.00\r\n\x1aDS"):
        raise ValueError("Expected an MSF 7.00 PDB")
    block, _, blocks, directory_size = struct.unpack_from("<4I", data, 32)
    if block not in (512, 1024, 2048, 4096) or blocks * block > len(data):
        raise ValueError("Invalid MSF superblock")

    def length(n):
        return (n + block - 1) // block

    def stream(pages, size):
        if any(p >= blocks for p in pages):
            raise ValueError("Invalid MSF block reference")
        return b"".join(data[p * block:(p + 1) * block] for p in pages)[:size]

    dir_pages = length(directory_size)
    map_pages = struct.unpack_from(f"<{length(4 * dir_pages)}I", data, 52)
    directory = stream(struct.unpack(f"<{dir_pages}I", stream(map_pages, 4 * dir_pages)), directory_size)
    n = struct.unpack_from("<I", directory)[0]
    sizes = struct.unpack_from(f"<{n}I", directory, 4)
    offset = 4 + 4 * n
    pages = []
    for size in sizes:
        count = length(size) if size != 0xffffffff else 0
        pages.append(struct.unpack_from(f"<{count}I", directory, offset))
        offset += 4 * count
    dbi = stream(pages[3], sizes[3])
    symbols = struct.unpack_from("<H", dbi, 20)[0]
    records = stream(pages[symbols], sizes[symbols])
    offset = 0
    while offset < len(records):
        size, kind = struct.unpack_from("<HH", records, offset)
        if size < 2 or offset + size + 2 > len(records):
            raise ValueError("Invalid CodeView record size")
        if kind in (0x110e, 0x110c, 0x110d):  # S_PUB32, S_LDATA32, S_GDATA32
            displacement, segment = struct.unpack_from("<IH", records, offset + 8)
            name = records[offset + 14:offset + size + 2].split(b"\0", 1)[0]
            if b"ms_ClassId_" in name:
                yield kind, segment, displacement, name.decode("ascii")
        offset += size + 2


class Image:
    def __init__(self, path):
        self.data = path.read_bytes()
        self.sections = []
        pe = struct.unpack_from("<I", self.data, 0x3c)[0]
        if self.data[pe:pe + 4] != b"PE\0\0":
            raise ValueError("Invalid PE signature")
        machine, count = struct.unpack_from("<HH", self.data, pe + 4)
        optional = pe + 24
        if machine != 0x8664 or struct.unpack_from("<H", self.data, optional)[0] != 0x20b:
            raise ValueError("Expected an AMD64 PE32+ image")
        self.base = struct.unpack_from("<Q", self.data, optional + 24)[0]
        section = optional + struct.unpack_from("<H", self.data, pe + 20)[0]
        for i in range(count):
            name, size, rva, raw_size, raw = struct.unpack_from("<8sIIII", self.data, section + 40 * i)
            self.sections.append((name.rstrip(b"\0").decode(), size, rva, raw_size, raw))
        debug_rva, size = struct.unpack_from("<II", self.data, optional + 112 + 8 * 6)
        offset, _, _ = self.resolve(debug_rva, size)
        if offset is None or size % 28:
            raise ValueError("Unmapped PE debug directory")
        for i in range(offset, offset + size, 28):
            kind, length, _, raw = struct.unpack_from("<IIII", self.data, i + 12)
            if kind == 2 and length >= 24 and self.data[raw:raw + 4] == b"RSDS":
                self.guid = uuid.UUID(bytes_le=self.data[raw + 4:raw + 20])
                self.age = struct.unpack_from("<I", self.data, raw + 20)[0]
                return
        raise ValueError("Missing CodeView RSDS identity")

    def resolve(self, value, length):
        for name, size, rva, raw_size, raw in self.sections:
            delta = value - rva
            if 0 <= delta and delta + length <= (size or raw_size):
                if delta + length > raw_size or not raw:
                    return None, name, "virtual_only"
                if raw + delta + length > len(self.data):
                    raise ValueError(f"Truncated section {name}")
                return raw + delta, name, "initialized"
        return None, "", "unmapped"


def read_dia(pdb, vs, image):
    indexed = defaultdict(lambda: defaultdict(set))
    for kind, section, offset, name in symbol_records(pdb):
        if not 1 <= section <= len(image.sections):
            raise ValueError(f"Invalid indexed section {section}: {name}")
        rva = image.sections[section - 1][2] + offset
        indexed[rva]["P" if kind == 0x110e else "D"].add(name)
    sdk = vs / "DIA SDK"
    compiler = vs / "VC/Tools/Llvm/x64/bin/clang-cl.exe"
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        subprocess.run([compiler, "/nologo", "/std:c++17", "/EHsc", "/I" + str(sdk / "include"),
                        HERE / "reference_class_symbols.cpp", sdk / "lib/amd64/diaguids.lib",
                        "ole32.lib", "oleaut32.lib", "advapi32.lib", "/Fe:class_ids.exe"],
                       cwd=root, check=True)
        result = subprocess.check_output([root / "class_ids.exe", sdk / "bin/amd64/msdia140.dll",
                                          pdb, "{" + str(image.guid) + "}", str(image.age)],
                                         input="".join(f"{rva:x}\n" for rva in sorted(indexed)).encode())
    lines = result.decode("ascii").splitlines()
    for line in lines:
        kind, address, name, _, _ = line.split("\t")
        names = indexed[int(address, 16)][kind]
        if name not in names:
            raise ValueError(f"Indexed name disagrees with DIA: {name}, expected {names}")
        names.remove(name)
    if any(names for kinds in indexed.values() for names in kinds.values()):
        raise ValueError("DIA left one or more indexed records unaccounted for")
    return lines


def collect(image, symbols):
    identities = defaultdict(lambda: {"sources": set(), "mangled": set()})
    rejected = Counter()
    source_counts = Counter()
    for line in symbols:
        kind, rva, name, pretty, type_name = line.split("\t")
        source_counts[kind] += 1
        rva = int(rva, 16)
        if kind == "P":
            if not name.startswith("?ms_ClassId_"):
                rejected["other_public_match"] += 1
                continue
            qualified = pretty
        else:
            if type_name != "rage::atHashValue":
                rejected["other_data_type"] += 1
                continue
            qualified = name
        owner, sep, member = qualified.rpartition("::")
        if not sep or not owner or not re.fullmatch(r"ms_ClassId_[\w]+", member):
            rejected["unresolved_qualification"] += 1
            continue
        record = identities[(owner, member, rva)]
        record["sources"].add(kind)
        if kind == "P":
            record["mangled"].add(name)

    rows = []
    for (owner, member, rva), evidence in identities.items():
        if evidence["sources"] != {"P", "D"}:
            raise ValueError(f"Missing typed data/public pair for {owner}::{member}")
        value = None
        raw, section, status = (None, "", "no_rva") if rva is None else image.resolve(rva, 4)
        if raw is not None:
            value = struct.unpack_from("<I", image.data, raw)[0]
            if value == 0:
                status = "zero_on_disk"
        owner_hash = joaat(owner)
        suffix_hash = joaat(member.removeprefix("ms_ClassId_"))
        rows.append(dict(owner=owner, member=member, rva=hex32(rva), stored_u32=hex32(value),
                         owner_joaat=hex32(owner_hash), member_suffix_joaat=hex32(suffix_hash),
                         owner_matches="" if value is None else int(value == owner_hash),
                         suffix_matches="" if value is None else int(value == suffix_hash),
                         storage=status, section=section, raw_offset=hex32(raw),
                         sources="".join(sorted(evidence["sources"])),
                         mangled="|".join(sorted(evidence["mangled"]))))
    by_address = Counter(row["rva"] for row in rows if row["rva"])
    by_value = defaultdict(set)
    for row in rows:
        if row["storage"] == "initialized":
            by_value[row["stored_u32"]].add(row["owner"])
    for row in rows:
        row["same_storage_symbols"] = by_address.get(row["rva"], 0)
        row["same_value_owners"] = len(by_value.get(row["stored_u32"], ()))
    return sorted(rows, key=lambda r: (r["owner"], r["member"], r["rva"])), source_counts, rejected


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("executable", type=Path)
    cli.add_argument("pdb", type=Path)
    cli.add_argument("--vs", type=Path, default=Path("C:/Program Files/Microsoft Visual Studio/18/Professional"))
    cli.add_argument("--output", type=Path, default=HERE / "reference-class-ids.tsv")
    args = cli.parse_args()
    image = Image(args.executable)
    rows, counts, rejected = collect(image, read_dia(args.pdb.resolve(), args.vs.resolve(), image))
    if not rows:
        raise ValueError("No typed static class ID records found")
    with args.output.open("w", newline="", encoding="ascii") as output:
        writer = csv.DictWriter(output, FIELDS, delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print(json.dumps(dict(guid=str(image.guid), age=image.age, image_base=hex(image.base),
                          image_sha256=hashlib.sha256(image.data).hexdigest(),
                          pdb_sha256=hashlib.sha256(args.pdb.read_bytes()).hexdigest(),
                          records=len(rows), dia_matches=counts, excluded=rejected,
                          storage=dict(Counter(row["storage"] for row in rows)),
                          owner_matches=sum(r["owner_matches"] == 1 for r in rows)), indent=2))


if __name__ == "__main__":
    main()
