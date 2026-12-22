"""Load independently verified function contracts for the Scarlett label/type passes."""
import runpy
from pathlib import Path


def contracts():
    functions = {}
    placeholders = {}
    for family in ("clock", "motion", "camera", "entity_members", "vehicle_damage"):
        path = Path(__file__).with_name("vi_" + family + "_fundamentals.py")
        data = runpy.run_path(str(path))
        for rva, name, prototype, note in data["FUNCTIONS"]:
            if rva in functions:
                raise ValueError(f"Duplicate fundamentals record at {rva:#x}")
            functions[rva] = (name, prototype, note)
        placeholders.update(data.get("PLACEHOLDERS", {}))
    return functions, placeholders
