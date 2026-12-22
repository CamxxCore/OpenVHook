"""Look up one immediate operand or one data item in an offline VI table."""
from pathlib import Path
import csv
import runpy

import ida_bytes
import ida_kernwin
import ida_ua
import idc


PACKAGE = Path(__file__).resolve().parents[1] / "kerosene"


def exact_matches(value, table, column):
    if table == "reference-class-ids":
        if column != "stored_u32":
            raise ValueError("Class-ID lookup uses the stored_u32 column.")
        with Path(__file__).with_name("reference-class-ids.tsv").open(encoding="ascii") as source:
            return [dict(row, build="GTA V master PDB reference") for row in csv.DictReader(source, delimiter="\t")
                    if row["stored_u32"] and int(row["stored_u32"], 16) == value]
    load = runpy.run_path(str(PACKAGE / "lookup.py"))["load"]
    catalog = load(PACKAGE / "catalog.json")
    dataset = next((obj for obj in catalog["datasets"] if obj["id"] == table), None)
    if dataset is None:
        raise ValueError("Unknown dataset: " + table)
    rows = load(PACKAGE / dataset["file"])
    keys = [col["key"] for col in rows["columns"]]
    if column not in keys:
        raise ValueError("Unknown column. Available: " + ", ".join(keys))
    index = keys.index(column)
    matched = []
    for row in rows["rows"]:
        field = row[index]
        if isinstance(field, str):
            try:
                field = int(field, 0)
            except ValueError:
                continue
        if type(field) is int and field == value:
            matched.append(dict(zip(keys, row)))
    return matched


def lookup(table, column, ea=None, operand=None, width=None):
    """Read exactly one immediate or fixed-width data literal. Return all exact matches."""
    if (operand is None) == (width is None):
        raise ValueError("Choose an instruction operand index or a data width in bytes.")
    ea = ida_kernwin.get_screen_ea() if ea is None else ea
    if operand is not None:
        insn = ida_ua.insn_t()
        if (not ida_ua.decode_insn(insn, ea) or not 0 <= operand < len(insn.ops)
                or idc.get_operand_type(ea, operand) != ida_ua.o_imm):
            raise ValueError("The chosen operand is not an immediate.")
        operand_bytes = ida_ua.get_dtype_size(insn.ops[operand].dtype)
        if operand_bytes not in (1, 2, 4, 8):
            raise ValueError("Cannot determine this integer operand's logical width.")
        # IDA can sign-extend a four-byte immediate to ea_t after enum formatting.
        value = idc.get_operand_value(ea, operand) & ((1 << (operand_bytes * 8)) - 1)
    else:
        if width not in (1, 2, 4, 8):
            raise ValueError("Choose a data width of 1, 2, 4 or 8 bytes.")
        raw = ida_bytes.get_bytes(ea, width)
        if raw is None or not all(ida_bytes.is_loaded(ea + offset) for offset in range(width)):
            raise ValueError("The data literal is not loaded.")
        value = int.from_bytes(raw, "little")
    matches = exact_matches(value, table, column)
    print("%#x: %#x in %s.%s: %d exact matches" % (ea, value, table, column, len(matches)))
    return matches
