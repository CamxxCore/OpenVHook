"""Compare the project's authoritative IDC names with the pinned Kerosene table."""
import argparse
from collections import Counter
import json
from pathlib import Path
import runpy


CATALOG = Path(__file__).resolve().parents[1] / "kerosene" / "tables" / "natives.json"
NAMES = Path("C:/Game Dumps/IDC/GTA6/natives/names.py")


def joined(names_file=NAMES):
    source = runpy.run_path(str(names_file))
    primary = {}
    for address, _, comment in source["idc_entries"]():
        match = source["NATIVE"].match(comment)
        if match:
            primary[int(match[2], 16)] = (address - source["BASE"], match[1])
    table = json.loads(CATALOG.read_text(encoding="utf-8"))
    keys = [c["key"] for c in table["columns"]]
    for cells in table["rows"]:
        row = dict(zip(keys, cells))
        native = primary.get(int(row["id"], 16))
        name = row["name"]
        if not native:
            status = "unknown-id"
        elif native[0] != int(row["rva"], 16):
            status = "rva-conflict"
        elif native[1].lower() == name.lower():
            status = "same"
        elif name.lower().startswith("_0x"):
            status = "local-name-only"
        elif native[1].lower().startswith("_0x"):
            status = "catalog-name-only"
        else:
            status = "name-disagreement"
        yield dict(id=row["id"], rva=row["rva"], local=native[1] if native else None,
                   catalog=name, confidence=row["confidence"], status=status)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--names", type=Path, default=NAMES)
    parser.add_argument("--differences", action="store_true", help="print differing rows as JSON lines")
    args = parser.parse_args()
    counts = Counter()
    for row in joined(args.names):
        counts[row["status"]] += 1
        if args.differences and row["status"] != "same":
            print(json.dumps(row, sort_keys=True))
    print(json.dumps(counts, sort_keys=True))
