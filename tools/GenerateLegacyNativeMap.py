"""Generates OpenVHook/Scripting/LegacyNativeMap.cpp.

Pairs each Grand Theft Auto V native in SDK/inc/natives.h with the Grand Theft Auto VI native whose hash is one of
its hashes with the halves swapped and the bits inverted, else the one whose name hashes to the V native's 32-bit
hash, else the one of the same name or of a rename listed in docs/gta6-port/sdk-convergence.json or
tools/LegacyNativeAliases.json, and works out how the V argument slots become the VI ones. A pair is kept only when
every V argument has a type-compatible VI slot in the same order and the result converts; a last flag or number
that VI has no slot for is dropped.

Run from anywhere: python tools/GenerateLegacyNativeMap.py [--report unmapped.tsv]
"""

import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NATIVES = ROOT / "SDK" / "inc" / "natives.h"
ALIASES = ROOT / "tools" / "LegacyNativeAliases.json"
CONVERGENCE = ROOT / "docs" / "gta6-port" / "sdk-convergence.json"
HANDLERS = ROOT / "docs" / "gta6-port" / "research" / "native-naming" / "inputs" / "gta6-native-hashes.json"
HASH_MAP = ROOT / "OpenVHook" / "Scripting" / "NativeHashMap.cpp"
OUTPUT = ROOT / "OpenVHook" / "Scripting" / "LegacyNativeMap.cpp"

MAX_SLOTS_VI = 64
MAX_REFERENCES = 8

# Step kinds and result kinds; LegacyNativeMap.h declares the same values.
SLOT, ENTITY, VECTOR, HASH, REF_ENTITY, REF_VECTOR, REF_HASH, ZERO, PLAYER_PED = range(9)
RESULT_RAW, RESULT_ENTITY, RESULT_VECTOR, RESULT_HASH = range(4)
RESULT_NAMES = ("Raw", "Entity", "Vector", "Hash")

DECLARATION = re.compile(
    r"^\s*static\s+(.+?)\s*\b(\w+)\(\s*(.*?)\s*\)\s*\{.*?invoke<\s*[\w\*\s]+?\s*>\(\s*(0x[0-9A-Fa-f]+)")

V_ENTITY = {"Entity", "Ped", "Vehicle", "Object"}
VI_GUID = {"Entity", "Ped", "Vehicle", "Object", "ScrGuid"}
VI_INT = {"int", "BOOL", "Player", "Cam", "Volume", "Prompt", "ScrHandle", "Blip", "Interior", "ItemSet", "AnimScene",
          "FireId", "Pickup", "Hash32"}
# The 32-bit hash a V native had before its 64-bit one, which is the Jenkins hash of its name.
NAME_HASH = re.compile(r"// 0x[0-9A-F]{16} 0x([0-9A-F]{8})\s*$")
PLACEHOLDER = re.compile(r"^(p|any|ref|f|b|i|vec|ped|entity|vehicle|object|hash|unk)?\d+$", re.IGNORECASE)


def parse(text):
    natives = []
    for line in text.splitlines():
        if "invoke<" not in line:
            continue
        match = DECLARATION.match(line)
        if not match:
            sys.exit("unparsed declaration: " + line.strip()[:120])
        result, name, parameters, native_hash = match.groups()
        params = []
        for parameter in (p.strip() for p in parameters.split(",")):
            if parameter:
                kind, label = re.match(r"(.+?)\s*(\w+)$", parameter).groups()
                params.append((kind.replace(" ", "").replace("const", ""), label))
        name_hash = NAME_HASH.search(line)
        natives.append({"name": name, "result": result.replace(" ", "").replace("const", ""), "params": params,
                        "hash": int(native_hash, 16), "name_hash": int(name_hash.group(1), 16) if name_hash else None})
    return natives


# Stands for a VI native the game has and SDK/inc/natives.h does not declare.
UNDECLARED = object()


def swap_invert(native_hash):
    return (((native_hash & 0xFFFFFFFF) << 32) | (native_hash >> 32)) ^ 0xFFFFFFFFFFFFFFFF


def joaat(text):
    value = 0
    for byte in text.lower().encode("ascii"):
        value = (value + byte) & 0xFFFFFFFF
        value = (value + (value << 10)) & 0xFFFFFFFF
        value ^= value >> 6
    value = (value + (value << 3)) & 0xFFFFFFFF
    value ^= value >> 11
    return (value + (value << 15)) & 0xFFFFFFFF


def match_step(v_type, vi_type):
    """The step that turns one V argument into a VI argument, and whether the types agree exactly; None if they cannot."""
    exact = v_type == vi_type
    pointer_vi = vi_type.endswith("*")

    if v_type.endswith("*"):
        pointee = v_type[:-1]
        if pointee == "char":
            return (SLOT, vi_type == "char*") if vi_type in ("char*", "Any", "Any*", "void*") else None
        if not pointer_vi:
            return (SLOT, False) if v_type == "Any*" and vi_type == "Any" else None
        if pointee in V_ENTITY:
            return (REF_ENTITY, False) if vi_type in ("Any*", "void*") or vi_type[:-1] in VI_GUID else None
        if pointee == "Vector3":
            return (REF_VECTOR, exact) if vi_type in ("Vector3*", "Any*") else None
        if pointee == "Hash":
            return (SLOT, False) if vi_type in ("int*", "Hash32*") else (REF_HASH, exact)
        if pointee == "Any":
            return SLOT, exact
        return (SLOT, exact) if vi_type in (v_type, "Any*", "void*") else None

    if pointer_vi or vi_type == "char*":
        return None
    if vi_type in VI_GUID:
        if v_type in V_ENTITY:
            return ENTITY, True
        if v_type == "Player":
            return PLAYER_PED, False
        return (ENTITY, False) if v_type in ("Any", "int") else None
    if vi_type == "Vector3":
        return None
    if v_type in V_ENTITY:
        return None
    if vi_type == "Hash":
        return (HASH, exact) if v_type in ("Hash", "Any", "int") else None
    if v_type == "float":
        return (SLOT, exact) if vi_type in ("float", "Any") else None
    if vi_type == "float":
        return (SLOT, False) if v_type == "Any" else None
    if vi_type == "Any" or vi_type in VI_INT:
        return SLOT, exact
    return None


def same_name(v_label, vi_label):
    return v_label.lower() == vi_label.lower() and not PLACEHOLDER.match(v_label)


def align(v_params, vi_params):
    """Best in-order assignment of the V arguments to the VI slots; VI slots left over are zero-filled.

    Returns (steps, zero_filled, dropped) or None. Fewer zero-filled slots win, then agreeing names and types, then
    zero fills as late as possible. Only the last V argument can be dropped, when it is a flag or a number and
    nothing is zero-filled.
    """
    count_v, count_vi = len(v_params), len(vi_params)
    best = [[None] * (count_vi + 1) for _ in range(count_v + 1)]
    best[0][0] = ((0, 0, 0), [])

    def offer(i, j, score, steps):
        if best[i][j] is None or score > best[i][j][0]:
            best[i][j] = (score, steps)

    for j in range(count_vi):
        for i in range(count_v + 1):
            if best[i][j] is None:
                continue
            (zeros, agreement, lateness), steps = best[i][j]
            vi_type, vi_label = vi_params[j]

            # A null pointer is not a neutral default the way a zero value is.
            if not vi_type.endswith("*"):
                offer(i, j + 1, (zeros - 1, agreement, lateness + j), steps + [(ZERO, 0)])

            if vi_type == "Vector3":
                if i + 3 <= count_v and all(t in ("float", "Any") for t, _ in v_params[i:i + 3]):
                    exact = sum(t == "float" for t, _ in v_params[i:i + 3])
                    offer(i + 3, j + 1, (zeros, agreement + exact, lateness), steps + [(VECTOR, i)])
            elif i < count_v:
                v_type, v_label = v_params[i]
                step = match_step(v_type, vi_type)
                if step is not None:
                    gain = (1 if step[1] else 0) + (4 if same_name(v_label, vi_label) else 0)
                    offer(i + 1, j + 1, (zeros, agreement + gain, lateness), steps + [(step[0], i)])

    if best[count_v][count_vi] is not None:
        (zeros, _, _), steps = best[count_v][count_vi]
        return steps, -zeros, 0

    last = best[count_v - 1][count_vi] if count_v else None
    if last is not None and last[0][0] == 0 and v_params[-1][0] in ("BOOL", "int", "Any"):
        return last[1], 0, 1
    return None


def reorder_by_name(v_params, vi_params):
    """Assignment for a native whose arguments moved: every V argument must find one VI slot with its own name."""
    vi_labels = collections.Counter(label.lower() for _, label in vi_params)
    v_labels = collections.Counter(label.lower() for _, label in v_params)
    if len(v_params) != len(vi_params) or any(c > 1 for c in vi_labels.values()) or v_labels != vi_labels:
        return None
    if any(PLACEHOLDER.match(label) for _, label in v_params):
        return None
    index_v = {label.lower(): i for i, (_, label) in enumerate(v_params)}
    steps = []
    for vi_type, vi_label in vi_params:
        i = index_v[vi_label.lower()]
        step = match_step(v_params[i][0], vi_type)
        if step is None:
            return None
        steps.append((step[0], i))
    return steps, 0, 0


def match_result(v_type, vi_type):
    if v_type == "void":
        return RESULT_RAW
    if vi_type in VI_GUID:
        return RESULT_ENTITY if v_type in V_ENTITY or v_type in ("Any", "int") else None
    if v_type in V_ENTITY or vi_type == "void":
        return None
    if v_type == "Vector3" or vi_type == "Vector3":
        return RESULT_VECTOR if v_type == vi_type else None
    if vi_type == "Hash":
        return RESULT_HASH if v_type in ("Hash", "Any", "int") else None
    if v_type == "float" or vi_type == "float":
        return RESULT_RAW if v_type in ("float", "Any") and vi_type in ("float", "Any") else None
    if v_type.endswith("*") or vi_type.endswith("*"):
        return RESULT_RAW if vi_type in (v_type, "Any") or (v_type == "Any*" and vi_type.endswith("*")) else None
    return RESULT_RAW


def lay_out(vi_params, steps):
    """The steps slot by slot, from one step for each VI argument."""
    flat = []
    for (vi_type, _), step in zip(vi_params, steps):
        wide = vi_type in VI_GUID or vi_type == "Vector3"
        flat += [step] * (2 if wide and step[0] == ZERO else 1)
    return flat


def slot_count(steps):
    return sum(2 if kind in (ENTITY, VECTOR, PLAYER_PED) else 1 for kind, _ in steps)


def main():
    arguments = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    arguments.add_argument("--report", help="write one line per native with its class and reason")
    options = arguments.parse_args()

    vi_text, v_text = NATIVES.read_text(encoding="ascii").split("\n#else\n", 1)
    v_natives, vi_natives = parse(v_text), parse(vi_text)
    vi_by_name = {n["name"]: n for n in vi_natives}
    # A leading underscore marks a name the SDK guessed, which proves nothing about the native's hash.
    vi_by_name_hash = {joaat(n["name"]): n for n in vi_natives if not n["name"].startswith("_")}

    renames = {}
    for pair in json.loads(CONVERGENCE.read_text(encoding="ascii"))["paired"]:
        if pair["vi"] == pair["v"].lstrip("_"):
            renames[pair["v"]] = pair["vi"]
    renames.update(json.loads(ALIASES.read_text(encoding="ascii")))

    revisions = [[int(h, 16) for h in re.findall(r"0x[0-9A-Fa-f]+", row)]
                 for row in re.findall(r"\{([^{}]*)\}", HASH_MAP.read_text(encoding="ascii"))]
    hash_map = {h for row in revisions for h in row} - {0}

    # A native both titles have keeps its hash: the VI one is a V revision, halves swapped and bits inverted.
    vi_by_hash = {n["hash"]: n for n in vi_natives}
    handlers = {int(h, 16) for h in json.loads(HANDLERS.read_text(encoding="ascii")).values()} | set(vi_by_hash)
    vi_by_v_hash = {}
    for row in revisions:
        proven = [swap_invert(h) for h in row if h and swap_invert(h) in handlers]
        if proven:
            vi_by_v_hash.update((h, vi_by_hash.get(proven[0], UNDECLARED)) for h in row if h)
    clash = hash_map & {n["hash"] for n in vi_natives}
    if clash:
        sys.exit("hashes shared by both titles: " + ", ".join("%016X" % h for h in sorted(clash)))

    entries, report = [], []
    classes = collections.Counter()
    notes = collections.Counter()

    for native in v_natives:
        target = (vi_by_v_hash.get(native["hash"]) or vi_by_name_hash.get(native["name_hash"])
                  or vi_by_name.get(native["name"]) or vi_by_name.get(renames.get(native["name"], "")))
        if target is UNDECLARED:
            classes["unmapped: the VI native is not declared in the SDK"] += 1
            report.append((native["name"], "unmapped", "the VI native is not declared in the SDK"))
            continue
        if target is None:
            classes["unmapped: no VI native of that name"] += 1
            report.append((native["name"], "unmapped", "no VI native of that name"))
            continue

        renamed = target["name"] != native["name"]
        result = match_result(native["result"], target["result"])
        aligned = align(native["params"], target["params"])
        moved = False
        if aligned is None:
            aligned = reorder_by_name(native["params"], target["params"])
            moved = aligned is not None

        if result is None or aligned is None:
            reason = ("result %s became %s" % (native["result"], target["result"]) if result is None
                      else "arguments (%s) do not fit (%s)" % (", ".join(t for t, _ in native["params"]),
                                                               ", ".join(t for t, _ in target["params"])))
            classes["unmapped: " + ("result type changed" if result is None else "arguments do not fit")] += 1
            report.append((native["name"], "unmapped", reason))
            continue

        steps, zero_filled, dropped = aligned
        steps = lay_out(target["params"], steps)
        references = sum(kind in (REF_ENTITY, REF_VECTOR, REF_HASH) for kind, _ in steps)
        if slot_count(steps) > MAX_SLOTS_VI or references > MAX_REFERENCES or len(steps) > 255:
            classes["unmapped: arguments do not fit"] += 1
            report.append((native["name"], "unmapped", "too many slots for the step encoding"))
            continue

        identity = result == RESULT_RAW and not dropped and all(step == (SLOT, i) for i, step in enumerate(steps))
        if zero_filled:
            tier = "rewrite, VI takes arguments the script never passed (zero-filled)"
        elif dropped:
            tier = "rewrite, VI has no slot for the script's last argument (dropped)"
        elif identity:
            tier = "same layout"
        else:
            tier = "rewrite"
        classes[tier] += 1
        if renamed:
            notes["renamed"] += 1
        if moved:
            notes["arguments reordered by name"] += 1
        if any(kind in (ENTITY, REF_ENTITY) for kind, _ in steps) or result == RESULT_ENTITY:
            notes["entity handle translated"] += 1
        if any(kind in (VECTOR, REF_VECTOR) for kind, _ in steps) or result == RESULT_VECTOR:
            notes["vector repacked"] += 1
        if target is vi_by_v_hash.get(native["hash"]):
            notes["paired by the native's hash"] += 1
        elif target is vi_by_name_hash.get(native["name_hash"]) and renamed:
            notes["paired by the hash of the name"] += 1
        if any(kind == PLAYER_PED for kind, _ in steps):
            notes["player index replaced by the player's ped"] += 1
        if any(kind in (HASH, REF_HASH) for kind, _ in steps) or result == RESULT_HASH:
            notes["hash widened or narrowed"] += 1
        if any(t == "Any*" for t, _ in native["params"]):
            notes["opaque Any* passed through"] += 1
        report.append((native["name"], tier, target["name"] if renamed else ""))

        entries.append((native["hash"], target["hash"], steps, result, native["name"]))

    entries.sort()
    lines = [
        '#include "LegacyNativeMap.h"',
        "",
        "// Generated by tools/GenerateLegacyNativeMap.py from SDK/inc/natives.h; do not edit.",
        "",
        "const LegacyNative g_legacyNatives[] = {",
    ]
    pool = []
    for hash_v, hash_vi, steps, result, name in entries:
        lines.append("    {0x%016X, 0x%016X, %d, %d, LegacyResult::%s}, // %s"
                     % (hash_v, hash_vi, len(pool), len(steps), RESULT_NAMES[result], name))
        pool.extend((kind << 8) | index for kind, index in steps)
    lines += ["};", "", "const int g_legacyNativeCount = %d;" % len(entries), ""]
    lines.append("const uint16_t g_legacyNativeSteps[] = {")
    for start in range(0, len(pool), 16):
        lines.append("    " + ", ".join("0x%04X" % step for step in pool[start:start + 16]) + ",")
    lines += ["};", "", "const uint64_t g_legacyPlayerPedNative = 0x%016X;" % vi_by_name["GET_PLAYER_PED"]["hash"], ""]
    if len(pool) > 0xFFFF:
        sys.exit("step pool exceeds a 16-bit offset")

    with open(OUTPUT, "w", encoding="ascii", newline="\r\n") as output:
        output.write("\n".join(lines))

    if options.report:
        with open(options.report, "w", encoding="ascii", newline="\n") as output:
            for row in sorted(report):
                output.write("\t".join(row) + "\n")

    total = len(v_natives)
    print("Grand Theft Auto V natives: %d; Grand Theft Auto VI natives named in the SDK: %d" % (total, len(vi_natives)))
    print("Mapped: %d natives, %d argument steps" % (len(entries), len(pool)))
    for label, count in sorted(classes.items()):
        print("  %5d  %5.1f%%  %s" % (count, 100.0 * count / total, label))
    print("Among the mapped:")
    for label, count in sorted(notes.items()):
        print("  %5d  %s" % (count, label))


if __name__ == "__main__":
    main()
