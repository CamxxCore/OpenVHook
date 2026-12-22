"""Verified Xbox VI labels. Run directly in IDA or via apply_all_labels.py.

The owning launcher journals names and repeatable comments from this pass.
For optional type installation, separately run import_vi_engine_types.py.
"""
import csv
import json
import os
from pathlib import Path
import runpy
import struct

import ida_bytes
import ida_funcs
import ida_idaapi
import ida_name
import ida_nalt
import idc


SHA256 = "e95020b2fa4a721db3df59fdecf75621730ac559d8835252f6c3b658d5a08993"
LABELS = (
    (0x3D56410, "VehicleProfile_IsAcceptedByGrabFilter", "The vehicle grab predicate accepts active component profile 6."),
    (0x014FB70, "Entity_ApplyComponentProfile", "Applies the profile to the ECS layout and sets the active selector at +0xC0."),
    (0x13C72A0, "Entity_RequestComponentProfile", "Requests a transition; the requested selector is at +0xC2."),
    (0x5ADAF20, "Vehicle_RegisterComponentProfiles", "Registers component profiles for the vehicle family."),
    (0x5288BB0, "Vehicle_SelectComponentProfile", "Maps a creation selector to a vehicle component profile."),
    (0x0CB64F0, "Vehicle_SetupMissionState", "Script registration can select vehicle component profile 6."),
    (0x13C6EB0, "Vehicle_CleanupMissionState", "Release requests a post-mission component profile."),
    (0x13C7040, "Vehicle_SelectPostMissionProfile", "Selects the profile to request on mission cleanup."),
    (0x0A8A8E0, "Vehicle_Construct", "Vehicle constructor writes the subtype at +0xFA."),
    (0x5149BC0, "DynamicEntity_Construct", "Dynamic entity constructor initializes the tail of the 0x100-byte object."),
    (0x02A8460, "Entity_Construct", "ViCEntity has an active profile at +0xC0 and requested profile at +0xC2."),
    (0x4F15270, "FrameworkEntity_Construct", "Initializes the common entity fields and transform."),
    (0x4AAD3A0, "VehicleSearch_Filter", "Reads the vehicle subtype; the final check tests the active component profile."),
    (0x4EB3780, "Vehicle_GetSeatComponent", "Resolves the seat component by ECS entity id."),
    (0x0CB60A0, "ScriptEntityExtension_OnRegistration", "Script object interface callback; new registrations can dispatch mission setup through the target's vtable."),
    (0x4DC3790, "Vec_DecodeSectorPosition", "Expands packed local xyz and signed sector XY using the factor 32."),
    (0x5049640, "Entity_LookupWorldSelectedComponent", "Family selects a 0x238-byte world. Its byte at +0x4D selects a component index column."),
    (0x5A255E0, "CombatFloatParser_GetStructure", "CCombatInfo registration resolves the nested CombatFloats descriptor here."),
    (0x208DAD0, "Ped_SetCombatFloat", "An unsigned ID below 85 selects a 4-byte float at component +0x1628."),
    (0x3CE3090, "Ped_GetCombatFloat", "Reads a combat float for IDs 0..84. The worker can fall back to the profile."),
    (0x0B162F0, "Ped_ReadCombatFloatOverrideOrProfile", "Float slot is at override+0x1628 or CCombatInfo+0x58, plus four times the ID."),
    (0x0C1A900, "BlipPool_GetBlipByHandle", "Pool row stride is 0x150. Lookup fills the out pointer if generation/live checks pass and byte +0x14A is clear."),
    (0x51D9D90, "VehicleRadioReceiver_GetPosition", "Receiver virtual +0x40 uses entity+0x70 when present; otherwise copies receiver+0x3F0."),
    (0x2432340, "RadioReceiver_UpdateStationState", "Copies selected to playing station (+1D0 to +1C0). Tests the mode dword and updates enabled byte."),
    (0x245D030, "Entity_EncodeFamilyPoolHandle", "Indexes the family pool array at VA 0x14ABBE7C0. Packs 17 slot, 5 family and 10 generation bits."),
    (0x4E929D0, "ModelRegistry_ResolveModel", "The 22-bit index selects a validity bit and a pointer at the start of a runtime-stride row."),
    (0x0C51630, "Entity_GetModelKey", "Loads a full 64-bit key at model+0x60 after resolving the definition's index."),
    (0x2A584C0, "Blip_Publish", "Atomically sets bit zero of the word at blip+0x114. Handle at +0x140."),
)

# Each native was checked in the IDB for the actual hash immediate, frame
# layout, body and result. RVAs in the package refer to handlers, not workers.
NATIVES = {
    "GET_ENTITY_COORDS": (0x6C660BB25792A0F9, 0x3C09D00),
    "GET_ENTITY_MODEL": (0x6DEF2C9A2589560C, 0x3C0A460),
    "GET_ENTITY_POPULATION_TYPE": (0x492847A4521D779D, 0x3C0A5A0),
    "GET_CLOSEST_VEHICLE": (0xC9BAE7E4AD0BA2FC, 0x4A824C0),
    "SET_COMBAT_FLOAT": (0xBE1267E300BE4B4E, 0x3CD6A00),
    "GET_COMBAT_FLOAT": (0xFAF7F6F5AD20075E, 0x3CD0FA0),
}
SECTOR_SCALE = 0x6159C90
PACKAGE = Path(__file__).resolve().parents[1] / "kerosene"


def native_labels():
    path = PACKAGE / "tables" / "natives.json"
    if not path.is_file():
        print("VI labels: offline Kerosene native catalog unavailable at", path)
        return []
    table = json.loads(path.read_text(encoding="utf-8"))
    columns = [c["key"] for c in table["columns"]]
    result = []
    for cells in table["rows"]:
        row = dict(zip(columns, cells))
        name = row["name"]
        if name not in NATIVES:
            continue
        key, rva = NATIVES[name]
        if (int(row["id"], 16), int(row["rva"], 16)) != (key, rva):
            print("VI labels: Kerosene ID/RVA disagreement for", name)
            continue
        result.append((rva, "nat_" + name,
                       "Kerosene natives table corroborates %s (%#018x); this address is the native-frame handler."
                       % (name, key)))
    return result

# Offline facts are secondary references. Only the exact independently verified
# subject, member and offset combinations below can contribute an annotation.
MEMBERS = {
    ("CEntity", "entityKind", 0x30): 0x4F15270,
    ("CEntity", "transform", 0x40): 0x4F15270,
    ("CEntity", "position", 0x70): 0x4F15270,
    ("CEntity", "ecsHandle", 0x9C): 0x4EB3780,
    ("CVehicle", "vehicleKind", 0xFA): 0x0A8A8E0,
    ("RadioReceiver", "playingStation", 0x1C0): 0x2432340,
    ("RadioReceiver", "selectedStation", 0x1D0): 0x2432340,
    ("RadioReceiver", "mode", 0x38C): 0x2432340,
    ("RadioReceiver", "on", 0x3D7): 0x2432340,
    ("BlipPoolEntry", "lookupExclusion", 0x14A): 0x0C1A900,
    ("BlipPoolEntry", "publishFlags", 0x114): 0x2A584C0,
    ("BlipPoolEntry", "handle", 0x140): 0x2A584C0,
}


def combat_tables():
    table = json.loads((PACKAGE / "tables" / "combat-attributes.json").read_text(encoding="utf-8"))
    columns = [c["key"] for c in table["columns"]]
    rows = [dict(zip(columns, values)) for values in table["rows"]]
    entries = []
    for group, rva, count in (("BehaviourFlags", 0x62E7D10, 163), ("CombatMovement", 0x62E856C, 4)):
        begin = ida_nalt.get_imagebase() + rva
        expected = [(int(r["hash"], 16), r["value"]) for r in rows if r["enum"] == group]
        data = ida_bytes.get_bytes(begin, 12 * count)
        if (len(expected) != count or not data or
                [(h, i) for h, i, _ in struct.iter_unpack("<IiI", data)] != expected):
            print("VI labels: skipped disagreed combat table", group)
            continue
        entries.append((rva, "g_%sHashValues" % group,
                        "%s: %d Kerosene hash/index pairs verified against this image; stride 12." % (group, count)))
    # The nested CombatFloats parser has a descriptor per member, rather
    # than a flat hash/value table. Verify both its names and storage order.
    rva = 0x690F398
    record = ida_nalt.get_imagebase() + rva
    metadata = ida_bytes.get_qword(record + 8)
    if metadata != ida_nalt.get_imagebase() + 0x690E44E:
        return entries
    hashes = []
    for i in range(85):
        member = metadata + ida_bytes.get_word(metadata + 3 + 2 * i) + 24
        if ida_bytes.get_word(member + 4) != 7 or ida_bytes.get_word(record + 0x1A + i * 4) != i * 4:
            return entries
        hashes.append(ida_bytes.get_dword(member))
    floats = [r for r in rows if r["enum"] == "CombatFloats"]
    with (PACKAGE / "source" / "vi-combat.tsv").open(encoding="ascii", newline="") as file:
        recovered = {int(r["vi_id"]): int(r["name_hash"], 16) for r in csv.DictReader(file, delimiter="\t")
                     if r["group"] == "CombatFloats"}
    if (len(set(hashes)) == 85 and dict(enumerate(hashes)) == recovered and len(floats) == 13
            and all(0 <= r["value"] < len(hashes) and hashes[r["value"]] == int(r["hash"], 16) for r in floats)):
        entries.append((rva, "g_CombatFloatParser", "85 distinct float name hashes. Parser offset equals 4*ID for every member; all 13 Kerosene hash/ID pairs match."))
    else:
        print("VI labels: combat float parser disagrees with the offline catalog")
    return entries


def matching_database():
    digest = ida_nalt.retrieve_input_file_sha256()
    return digest and bytes(digest).hex() == SHA256


def corroboration():
    facts = PACKAGE / "facts.jsonl"
    annotations = {}
    if not facts.is_file():
        print("VI labels: offline Kerosene facts unavailable at", facts)
        return annotations
    for line in facts.read_text(encoding="utf-8").splitlines():
        row = json.loads(line)
        if row.get("kind") != "member_offset":
            continue
        key = row.get("subject"), row.get("name"), row.get("value")
        if key in MEMBERS:
            label = "Kerosene corroboration: %s.%s +0x%X (%s)" % (*key, row["url"])
            annotations.setdefault(MEMBERS[key], set()).add(label)
    return annotations


def main():
    if not matching_database():
        print("VI labels: skipped; input SHA-256 does not match the verified Scarlett executable.")
        return
    references = corroboration()
    names = comments = 0
    resolver_module = runpy.run_path(str(Path(__file__).with_name("apply_vi_resolver_types.py")))
    entries = list(LABELS) + native_labels() + resolver_module["symbols"]()
    fundamentals = runpy.run_path(str(Path(__file__).with_name("vi_native_fundamentals.py")))
    functions, placeholders = fundamentals["contracts"]()
    entries.extend((rva, name, note) for rva, (name, _, note) in functions.items())
    if os.environ.get("OPENVHOOK_IDA_NATIVE_JOIN") == "1":
        join = runpy.run_path(str(Path(__file__).with_name("join_native_catalog.py")))
        for row in join["joined"]():
            if row["status"] == "name-disagreement":
                entries.append((int(row["rva"], 16), None,
                                "Kerosene alternate: %s (%s); primary IDC: %s; hash %s."
                                % (row["catalog"], row["confidence"], row["local"], row["id"])))
            elif row["status"] in ("unknown-id", "rva-conflict", "catalog-name-only"):
                print("VI labels: review native", row)
    scale = ida_nalt.get_imagebase() + SECTOR_SCALE
    if (ida_bytes.get_item_head(scale) == scale and ida_bytes.get_item_size(scale) == 16
            and ida_bytes.get_bytes(scale, 16) == bytes.fromhex("00000042000000420000000000000000")):
        entries.append((SECTOR_SCALE, "g_SectorPositionScaleXY", "Packed sector-position decoder applies float lanes (32,32,0,0)."))
    globals_by_rva = {SECTOR_SCALE}
    for rva, name, note in (
        (0x76D5C98, "g_ModelRegistryRows", "Runtime row storage. Registry view begins here; a row holds a model pointer."),
        (0x76D5CA0, "g_ModelRegistryRowStride", "Dword row stride used by ModelRegistry_ResolveModel."),
        (0x76D5CC0, "g_ModelRegistryAllocatedBits", "Pointer to model validity bitmap (one bit per slot)."),
        (0x66E0090, "g_BlipPointProviderVTable", "Point provider; aligned 16-byte position at +0x10 and sized delete 0x20."),
        (0x66247C0, "g_BlipAreaProviderVTable", "Area provider; centre at +0x20 and sized delete 0x50."),
        (0x61976A0, "g_BlipEntityProviderVTable", "Entity attachment provider; constructor stores vec3 at +8 and handle at +0x20."),
    ):
        globals_by_rva.add(rva)
        entries.append((rva, name, note))
    for data_entry in combat_tables():
        globals_by_rva.add(data_entry[0])
        entries.append(data_entry)
    for rva, label, note in entries:
        ea = ida_nalt.get_imagebase() + rva
        func = ida_funcs.get_func(ea)
        if rva in globals_by_rva and ida_bytes.get_item_head(ea) != ea:
            print("VI labels: retained enclosing data item at %#x" % ea)
            continue
        if rva not in globals_by_rva and (not func or func.start_ea != ea):
            print("VI labels: missing function start at %#x (%s)" % (ea, label))
            continue
        current = idc.get_name(ea)
        if label and current != label:
            if ida_bytes.has_user_name(ida_bytes.get_flags(ea)) and current != placeholders.get(rva):
                print("VI labels: retained existing name %s at %#x" % (current, ea))
            elif idc.get_name_ea_simple(label) not in (ida_idaapi.BADADDR, ea):
                print("VI labels: %s already belongs to a different address" % label)
            elif idc.set_name(ea, label, ida_name.SN_CHECK | ida_name.SN_NOWARN):
                names += 1
            else:
                print("VI labels: name refused at %#x" % ea)
        old = idc.get_cmt(ea, 1) or ""
        wanted = ["VI layout: " + note] + sorted(references.get(rva, ()))
        extra = [s for s in wanted if s not in old.splitlines()]
        if extra:
            new = "\n".join(([old] if old else []) + extra)
            if idc.set_cmt(ea, new, 1):
                comments += 1
            else:
                print("VI labels: comment refused at %#x" % ea)
    print("VI engine labels: %d names, %d comments updated." % (names, comments))


if __name__ in ("__main__", "labels"):
    main()
