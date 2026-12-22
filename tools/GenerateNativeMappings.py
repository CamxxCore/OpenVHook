"""Generates OpenVHook/Compat/NativeMappings.cpp.

Pairs each Grand Theft Auto V native in SDK/inc/natives.h with the Grand Theft Auto VI native whose hash is one of
its hashes with the halves swapped and the bits inverted, else the one whose name hashes to the V native's 32-bit
hash, else the one of the same name or of a rename listed in docs/gta6-port/sdk-convergence.json or
tools/NativeMappingAliases.json, and works out how the V argument slots become the VI ones. A pair is kept only when
every V argument has a type-compatible VI slot in the same order and the result converts; a last flag or number
that VI has no slot for is dropped.

Run from anywhere: python tools/GenerateNativeMappings.py [--report unmapped.tsv]
"""

import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NATIVES = ROOT / "SDK" / "inc" / "natives.h"
ALIASES = ROOT / "tools" / "NativeMappingAliases.json"
EXTRA_V = ROOT / "tools" / "NativeMappingExtraV.h"
RECIPES = ROOT / "tools" / "NativeMappingRecipes.json"
CONVERGENCE = ROOT / "docs" / "gta6-port" / "sdk-convergence.json"
HANDLERS = ROOT / "docs" / "gta6-port" / "research" / "native-naming" / "inputs" / "gta6-native-hashes.json"
HASH_MAP = ROOT / "OpenVHook" / "Scripting" / "NativeRevisions.cpp"
OUTPUT = ROOT / "OpenVHook" / "Compat" / "NativeMappings.cpp"
CONTROLS = ROOT / "tools" / "GtaVControls.txt"

MAX_SLOTS_VI = 64
MAX_REFERENCES = 8

# Step kinds and result kinds; Compat/NativeMappings.h declares the same values.
SLOT, ENTITY, VECTOR, HASH, REF_ENTITY, REF_VECTOR, REF_HASH, ZERO, PLAYER_PED, LOW_HALF, HIGH_HALF, CONTROL, THOUSANDTH, NAME_HASH, RADIANS, RADIANS_VECTOR, REF_HEADING, TASK_HEADING = range(18)
COMBAT_FLAG, COMBAT_FLOAT = 18, 19
LOCAL_PLAYER_PED = 20
CONSTANT = 21
BITS8 = 22
RECIPE_STEPS = {"slot": SLOT, "entity": ENTITY, "vector": VECTOR, "hash": HASH, "name": NAME_HASH, "radians": RADIANS,
                "radvec": RADIANS_VECTOR, "playerped": PLAYER_PED, "bits8": BITS8}

# VI takes a ped where V acts on the local player; the first VI slot of each is the ped.
LOCAL_PLAYER_PED_ARGUMENTS = {"CREATE_MOBILE_PHONE": 0, "DESTROY_MOBILE_PHONE": 0, "IS_INTERIOR_SCENE": 0}
RESULT_RAW, RESULT_ENTITY, RESULT_VECTOR, RESULT_HASH, RESULT_THOUSANDFOLD, RESULT_DEGREES, RESULT_HEADING, RESULT_DEGREES_VECTOR = range(8)
RESULT_NAMES = ("Raw", "Entity", "Vector", "Hash", "Thousandfold", "Degrees", "Heading", "DegreesVector")

# V keeps vehicle health on a 1000 scale; VI keeps it as 1 - damage, between 0 and 1. The getters' results are scaled up
# and the setters' health argument (V slot 1) is scaled down.
THOUSAND_SCALE_RESULTS = {"GET_VEHICLE_ENGINE_HEALTH", "GET_VEHICLE_BODY_HEALTH", "GET_VEHICLE_PETROL_TANK_HEALTH"}
THOUSAND_SCALE_ARGUMENTS = {"SET_VEHICLE_ENGINE_HEALTH": 1, "SET_VEHICLE_BODY_HEALTH": 1, "SET_VEHICLE_PETROL_TANK_HEALTH": 1}

# V takes and gives these angles in degrees, VI in radians. The slots are V's, the first of three for a rotation. Read in
# both executables, native by native: some angles, such as the tolerance of TASK_VEHICLE_PARK, are degrees in both.
DEGREE_ARGUMENTS = {
    "ATTACH_ENTITY_TO_ENTITY": (6,),
    "CREATE_CAMERA_WITH_PARAMS": (4,),
    "GET_CLOSEST_VEHICLE_NODE_WITH_HEADING": (4,),
    "IS_ENTITY_UPRIGHT": (1,),
    "IS_PED_FACING_PED": (2,),
    "NETWORK_RESURRECT_LOCAL_PLAYER": (3,),
    "SET_CAM_PARAMS": (4,),
    "SET_CAM_ROT": (1,),
    "SET_ENTITY_HEADING": (1,),
    "SET_ENTITY_ROTATION": (1,),
    "SET_PARTICLE_FX_LOOPED_OFFSETS": (4,),
    "SET_PED_DESIRED_HEADING": (1,),
    "SIMULATE_PLAYER_INPUT_GAIT": (3,),
    "START_PLAYER_TELEPORT": (4,),
    "TASK_ACHIEVE_HEADING": (1,),
    "TASK_GO_STRAIGHT_TO_COORD": (6,),
    "TASK_GOTO_ENTITY_OFFSET": (4,),
    "TASK_GUARD_ASSIGNED_DEFENSIVE_AREA": (4,),
    "TASK_START_SCENARIO_AT_POSITION": (5,),
    "TASK_VEHICLE_PARK": (5,),
    "TASK_WANDER_STANDARD": (1,),
    "_GET_OBJECT_OFFSET_FROM_COORDS": (3,),
    "_0xC208B673CE446B61": (3,),  # SET_PLAYER_SWITCH_OUTRO
    "_0xFCF37A457CB96DC0": (4,),  # IS_PED_HEADING_TOWARDS_POSITION
    "_0xFE466162C4401D18": (6,),  # START_SHAPE_TEST_BOX
}
DEGREE_RESULTS = {"GET_ANGLE_BETWEEN_2D_VECTORS", "GET_CAM_ROT", "GET_ENTITY_ROTATION", "GET_GAMEPLAY_CAM_RELATIVE_HEADING",
                  "GET_GAMEPLAY_CAM_RELATIVE_PITCH", "GET_GAMEPLAY_CAM_ROT", "_GET_GAMEPLAY_CAM_ROT"}
HEADING_RESULTS = {"GET_ENTITY_HEADING", "GET_HEADING_FROM_VECTOR_2D"}

# VI writes a 16-byte paint vector into each output of GET_VEHICLE_COLOURS with an aligned store; V passes int* palette indices,
# and VI has no palette index, so the pair is left unmapped.
UNMAPPABLE = {
    "GET_VEHICLE_COLOURS": "VI has paint vectors, no V palette index",
    "SET_AMMO_IN_CLIP": "VI's native of that name crashes the game",
    "GET_PLAYER_RADIO_STATION_GENRE": "V returns the genre enum; VI returns the station name hash",
}

# V menu navigation controls, read as pressed when any of these VI actions is. VI registers no cellphone actions (its
# action table at 0x146191240), and which action a key drives follows VI's active control context: the arrow keys drive
# the script pad in one and frontend in another. VI's game_menu and frontend_nav arrows hold for one frame of a held
# key and so read just-released while it is down; they are left out so a held arrow reads one press. The first action
# is the one a write (disable, enable, set) goes to.
CONTROL_ACTION_OVERRIDES = {
    "INPUT_CELLPHONE_UP": ("INPUT_SCRIPT_PAD_UP", "INPUT_FRONTEND_UP"),
    "INPUT_CELLPHONE_DOWN": ("INPUT_SCRIPT_PAD_DOWN", "INPUT_FRONTEND_DOWN"),
    "INPUT_CELLPHONE_LEFT": ("INPUT_SCRIPT_PAD_LEFT", "INPUT_FRONTEND_LEFT"),
    "INPUT_CELLPHONE_RIGHT": ("INPUT_SCRIPT_PAD_RIGHT", "INPUT_FRONTEND_RIGHT"),
    "INPUT_CELLPHONE_SELECT": ("INPUT_GAME_MENU_ACCEPT", "INPUT_FRONTEND_ACCEPT"),
    "INPUT_CELLPHONE_CANCEL": ("INPUT_GAME_MENU_CANCEL", "INPUT_FRONTEND_CANCEL"),
    "INPUT_FRONTEND_UP": ("INPUT_FRONTEND_UP", "INPUT_SCRIPT_PAD_UP"),
    "INPUT_FRONTEND_DOWN": ("INPUT_FRONTEND_DOWN", "INPUT_SCRIPT_PAD_DOWN"),
    "INPUT_FRONTEND_LEFT": ("INPUT_FRONTEND_LEFT", "INPUT_SCRIPT_PAD_LEFT"),
    "INPUT_FRONTEND_RIGHT": ("INPUT_FRONTEND_RIGHT", "INPUT_SCRIPT_PAD_RIGHT"),
    "INPUT_FRONTEND_ACCEPT": ("INPUT_FRONTEND_ACCEPT", "INPUT_GAME_MENU_ACCEPT"),
    "INPUT_FRONTEND_CANCEL": ("INPUT_FRONTEND_CANCEL", "INPUT_GAME_MENU_CANCEL"),
}

DECLARATION = re.compile(
    r"^\s*static\s+(.+?)\s*\b(\w+)\(\s*(.*?)\s*\)\s*\{.*?invoke<\s*[\w\*\s]+?\s*>\(\s*(0x[0-9A-Fa-f]+)")

V_ENTITY = {"Entity", "Ped", "Vehicle", "Object"}
VI_GUID = {"Entity", "Ped", "Vehicle", "Object", "ScrGuid"}
VI_INT = {"int", "BOOL", "Player", "Cam", "Volume", "Prompt", "ScrHandle", "Blip", "Interior", "ItemSet", "AnimScene",
          "FireId", "Pickup", "Hash32"}
# The 32-bit hash a V native had before its 64-bit one, which is the Jenkins hash of its name.
LEGACY_NAME_HASH = re.compile(r"// 0x[0-9A-F]{16} 0x([0-9A-F]{8})\s*$")
# The arguments a declaration passes as the fields of one struct.
STRUCT = re.compile(r"nativeStruct\(\s*([^()]*?)\s*\)")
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
        labels = [label for _, label in params]
        structs = {}
        for fields in STRUCT.findall(line):
            fields = [f.strip() for f in fields.split(",")]
            first = labels.index(fields[0]) if fields[0] in labels else 0
            if labels[first:first + len(fields)] != fields:
                sys.exit("struct fields are not consecutive parameters: " + name)
            structs[first] = len(fields)
        name_hash = LEGACY_NAME_HASH.search(line)
        natives.append({"name": name, "result": result.replace(" ", "").replace("const", ""), "params": params,
                        "structs": structs,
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
            # VI takes the hash of a name wherever V took the name; its declarations type many of them int.
            if vi_type in ("Hash", "Hash32", "int"):
                return NAME_HASH, False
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


def align_named(v_params, vi_params):
    """align, once each V argument whose name one VI slot alone carries has that slot, wherever the slot is."""
    v_labels = collections.Counter(label.lower() for _, label in v_params)
    vi_labels = collections.Counter(label.lower() for _, label in vi_params)
    index_v = {label.lower(): i for i, (_, label) in enumerate(v_params)}
    named = {}
    for j, (vi_type, vi_label) in enumerate(vi_params):
        key = vi_label.lower()
        if PLACEHOLDER.match(vi_label) or vi_labels[key] != 1 or v_labels[key] != 1:
            continue
        step = match_step(v_params[index_v[key]][0], vi_type)
        if step is not None:
            named[j] = (step[0], index_v[key])
    taken = {i for _, i in named.values()}
    rest_v = [i for i in range(len(v_params)) if i not in taken]
    rest_vi = [j for j in range(len(vi_params)) if j not in named]
    aligned = align([v_params[i] for i in rest_v], [vi_params[j] for j in rest_vi])
    if aligned is None:
        return None
    steps, zero_filled, dropped = aligned
    for j, (kind, i) in zip(rest_vi, steps):
        if kind == VECTOR and rest_v[i + 2] != rest_v[i] + 2:
            return None
        named[j] = (kind, 0 if kind == ZERO else rest_v[i])
    return [named[j] for j in range(len(vi_params))], zero_filled, dropped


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


def field_layout(vi_type):
    """Size and alignment of a struct field; nativeStruct in SDK/inc/nativeCaller.h lays fields out the same way."""
    if vi_type == "Vector3":
        return 16, 16
    if vi_type in VI_GUID:
        return 16, 4
    if vi_type == "float" or vi_type in VI_INT:
        return 4, 4
    sys.exit("no struct layout for a field of type " + vi_type)


def lay_out_struct(fields, steps):
    """Slot steps for the fields of one struct; None when a field cannot take its step."""
    halves, wide, offset = {}, {}, 0
    for (vi_type, _), (kind, index) in zip(fields, steps):
        size, alignment = field_layout(vi_type)
        offset = -(-offset // alignment) * alignment
        if kind == SLOT and size == 4:
            halves[offset // 4] = index
        elif kind in (ENTITY, VECTOR, PLAYER_PED) and offset % 8 == 0:
            wide[offset // 8] = (kind, index)
        elif kind != ZERO:
            return None
        offset += size
    flat, slot = [], 0
    while slot * 8 < offset:
        if slot in wide:
            flat.append(wide[slot])
            slot += 2
            continue
        flat.append((LOW_HALF, halves[2 * slot]) if 2 * slot in halves else (ZERO, 0))
        if 2 * slot + 1 in halves:
            flat.append((HIGH_HALF, halves[2 * slot + 1]))
        slot += 1
    return flat


def lay_out(target, steps):
    """The steps slot by slot, from one step for each VI argument; None when a struct field cannot take its step."""
    params, flat, j = target["params"], [], 0
    while j < len(params):
        fields = target["structs"].get(j)
        if fields:
            packed = lay_out_struct(params[j:j + fields], steps[j:j + fields])
            if packed is None:
                return None
            flat += packed
            j += fields
            continue
        wide = params[j][0] in VI_GUID or params[j][0] == "Vector3"
        flat += [steps[j]] * (2 if wide and steps[j][0] == ZERO else 1)
        j += 1
    return flat


def slot_count(steps):
    return sum(0 if kind == HIGH_HALF else 2 if kind in (ENTITY, VECTOR, PLAYER_PED, RADIANS_VECTOR, LOCAL_PLAYER_PED) else 1 for kind, _ in steps)


def convert_angles(native, steps, result):
    """The steps and result kind with the angles V scripts give and get in degrees converted."""
    name, steps = native["name"], list(steps)
    for index in DEGREE_ARGUMENTS.get(name, ()):
        for j, (kind, i) in enumerate(steps):
            if i == index and kind in (SLOT, LOW_HALF, VECTOR):
                steps[j] = (RADIANS_VECTOR if kind == VECTOR else REF_HEADING if native["params"][i][0] == "float*"
                            else TASK_HEADING if name.startswith("TASK_") else RADIANS, i)
                break
        else:
            sys.exit("%s: no step to convert for its angle in slot %d" % (name, index))
    if name in HEADING_RESULTS:
        result = RESULT_HEADING
    elif name in DEGREE_RESULTS:
        result = RESULT_DEGREES_VECTOR if result == RESULT_VECTOR else RESULT_DEGREES
    return steps, result


def main():
    arguments = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    arguments.add_argument("--report", help="write one line per native with its class and reason")
    options = arguments.parse_args()

    vi_text, v_text = NATIVES.read_text(encoding="ascii").split("\n#else\n", 1)
    v_natives, vi_natives = parse(v_text), parse(vi_text)
    # Later V natives the SDK list lacks, written by tools/ImportVNatives.py.
    if EXTRA_V.exists():
        v_natives += parse(EXTRA_V.read_text(encoding="ascii"))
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

    # An alias keyed by a V hash ("0x...") names the native under any of its revisions, whatever the SDK calls it.
    renames_by_hash = {}
    for key, name in renames.items():
        if key.startswith("0x"):
            for h in next((row for row in revisions if int(key, 16) in row), [int(key, 16)]):
                renames_by_hash[h] = name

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
        if native["name"] in UNMAPPABLE:
            classes["unmapped: " + UNMAPPABLE[native["name"]]] += 1
            report.append((native["name"], "unmapped", UNMAPPABLE[native["name"]]))
            continue
        target = (vi_by_v_hash.get(native["hash"]) or vi_by_name_hash.get(native["name_hash"])
                  or vi_by_name.get(native["name"]) or vi_by_name.get(renames.get(native["name"], ""))
                  or vi_by_name.get(renames_by_hash.get(native["hash"], "")))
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
        # Only a declaration with a struct is written from the native's handler, so only its names place an argument.
        aligned = (align_named if target["structs"] else align)(native["params"], target["params"])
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
        # V names a control by its int index in eControl, VI by the hash of the input name.
        steps = [(CONTROL, i) if kind == HASH and target["params"][j][1].lower() == "action"
                 and native["params"][i][0] == "int" else (kind, i) for j, (kind, i) in enumerate(steps)]
        steps = lay_out(target, steps)
        if steps is None:
            classes["unmapped: arguments do not fit"] += 1
            report.append((native["name"], "unmapped", "a struct field cannot take its argument"))
            continue
        if native["name"] in THOUSAND_SCALE_RESULTS and result == RESULT_RAW:
            result = RESULT_THOUSANDFOLD
        if native["name"] in THOUSAND_SCALE_ARGUMENTS:
            scaled = (SLOT, THOUSAND_SCALE_ARGUMENTS[native["name"]])
            if scaled not in steps:
                sys.exit("%s: no plain slot step for its health argument" % native["name"])
            steps = [(THOUSANDTH, index) if (kind, index) == scaled else (kind, index) for kind, index in steps]
        steps, result = convert_angles(native, steps, result)
        combat_kind = {"SET_PED_COMBAT_ATTRIBUTES": COMBAT_FLAG, "GET_COMBAT_FLOAT": COMBAT_FLOAT,
                       "SET_COMBAT_FLOAT": COMBAT_FLOAT}.get(native["name"])
        if combat_kind is not None:
            if steps.count((SLOT, 1)) != 1:
                sys.exit("%s: expected a single combat attribute at input slot 1" % native["name"])
            steps[steps.index((SLOT, 1))] = combat_kind, 1
        local = LOCAL_PLAYER_PED_ARGUMENTS.get(native["name"])
        if local is not None:
            if steps[local:local + 2] != [(ZERO, 0), (ZERO, 0)]:
                sys.exit("%s: expected an empty ped at VI slot %d" % (native["name"], local))
            steps[local:local + 2] = [(LOCAL_PLAYER_PED, 0)]
        references = sum(kind in (REF_ENTITY, REF_VECTOR, REF_HASH, REF_HEADING) for kind, _ in steps)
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
        if any(kind in (VECTOR, REF_VECTOR, RADIANS_VECTOR) for kind, _ in steps) or result in (RESULT_VECTOR, RESULT_DEGREES_VECTOR):
            notes["vector repacked"] += 1
        if target is vi_by_v_hash.get(native["hash"]):
            notes["paired by the native's hash"] += 1
        elif target is vi_by_name_hash.get(native["name_hash"]) and renamed:
            notes["paired by the hash of the name"] += 1
        if any(kind == PLAYER_PED for kind, _ in steps):
            notes["player index replaced by the player's ped"] += 1
        if any(kind == CONTROL for kind, _ in steps):
            notes["control index translated to an action hash"] += 1
        if any(kind in (RADIANS, RADIANS_VECTOR, REF_HEADING, TASK_HEADING) for kind, _ in steps) or result in (RESULT_DEGREES, RESULT_HEADING, RESULT_DEGREES_VECTOR):
            notes["angle converted between degrees and radians"] += 1
        if any(kind in (HASH, REF_HASH) for kind, _ in steps) or result == RESULT_HASH:
            notes["hash widened or narrowed"] += 1
        if any(t == "Any*" for t, _ in native["params"]):
            notes["opaque Any* passed through"] += 1
        report.append((native["name"], tier, target["name"] if renamed else ""))

        entries.append((native["hash"], target["hash"], steps, result, native["name"]))

    # A recipe is a pair written by hand for a native whose VI counterpart takes values the script never passes:
    # each step is "<kind>:<V argument slot>", "localped", or a constant (an int, a hex string or a float "1.0f").
    constants = []
    if RECIPES.exists():
        import struct
        for recipe in json.loads(RECIPES.read_text(encoding="ascii")):
            hash_v = int(recipe["v"], 16)
            row = next((r for r in revisions if hash_v in r), [hash_v])
            entries = [entry for entry in entries if entry[0] not in row]
            steps = []
            for step in recipe["steps"]:
                if isinstance(step, str) and ":" in step:
                    kind, index = step.split(":")
                    steps.append((RECIPE_STEPS[kind], int(index)))
                elif step == "localped":
                    steps.append((LOCAL_PLAYER_PED, 0))
                else:
                    if isinstance(step, str) and step.endswith("f"):
                        value = struct.unpack("<I", struct.pack("<f", float(step[:-1])))[0]
                    else:
                        value = (int(step, 16) if isinstance(step, str) else step) & 0xFFFFFFFF
                    if value not in constants:
                        constants.append(value)
                    steps.append((CONSTANT, constants.index(value)))
            result = RESULT_NAMES.index(recipe.get("result", "Raw"))
            hash_vi = int(recipe["vi"], 16) if recipe["vi"].startswith("0x") else vi_by_name[recipe["vi"]]["hash"]
            entries.append((hash_v, hash_vi, steps, result, recipe["name"]))
            notes["written by hand (recipe)"] += 1
        if len(constants) > 256:
            sys.exit("more than 256 recipe constants")

    entries.sort()
    lines = [
        '#include "NativeMappings.h"',
        "",
        "// Generated by tools/GenerateNativeMappings.py from SDK/inc/natives.h; do not edit.",
        "",
        "const NativeMapping g_nativeMappings[] = {",
    ]
    pool = []
    for hash_v, hash_vi, steps, result, name in entries:
        lines.append("    {0x%016X, 0x%016X, %d, %d, ResultKind::%s}, // %s"
                     % (hash_v, hash_vi, len(pool), len(steps), RESULT_NAMES[result], name))
        pool.extend((kind << 8) | index for kind, index in steps)
    lines += ["};", "", "const int g_nativeMappingCount = %d;" % len(entries), ""]
    lines.append("const uint16_t g_nativeMappingSteps[] = {")
    for start in range(0, len(pool), 16):
        lines.append("    " + ", ".join("0x%04X" % step for step in pool[start:start + 16]) + ",")
    controls = [line.strip() for line in CONTROLS.read_text(encoding="ascii").splitlines()
                if line.strip() and not line.startswith("#")]
    lines += ["};", "", "const uint32_t g_nativeMappingConstants[] = {"]
    lines += ["    " + ", ".join("0x%08X" % value for value in constants or [0]) + ","]
    lines += ["};", "", "const uint32_t g_controlActions[] = {"]
    for start in range(0, len(controls), 8):
        lines.append("    " + ", ".join("0x%08X" % joaat(CONTROL_ACTION_OVERRIDES.get(name, (name,))[0])
                                        for name in controls[start:start + 8]) + ",")
    lines += ["};", "", "const int g_controlActionCount = %d;" % len(controls)]
    alternates = [(index, action) for index, name in enumerate(controls)
                  for action in CONTROL_ACTION_OVERRIDES.get(name, ())[1:]]
    lines += ["", "const ControlAlternate g_controlAlternates[] = {"]
    lines += ["    {%d, 0x%08X}, // %s as %s" % (index, joaat(action), controls[index], action) for index, action in alternates]
    lines += ["};", "", "const int g_controlAlternateCount = %d;" % len(alternates)]
    lines += ["", "const uint64_t g_playerPedNative = 0x%016X;" % vi_by_name["GET_PLAYER_PED"]["hash"], ""]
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
