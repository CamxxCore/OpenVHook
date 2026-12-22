"""Apply Scarlett class-ID and script reference types at verified resolver families."""
from pathlib import Path
import runpy
import struct

import ida_bytes
import ida_funcs
import ida_hexrays
import ida_nalt
import ida_typeinf as ti
import idc


ROOT = Path(__file__).resolve().parent
BASE_RESOLVER = 0x4372D0
# (class, local layout, class ID, pointer-returning RVA, Boolean-returning RVA)
FAMILIES = (
    ("CVehicle", "ViCVehicle", 0xF820AAA9, 0xD35050, 0x5C30C50),
    ("CPed", "ViCPed", 0x94821659, 0x526E340, 0x5C30BF0),
    ("CObject", "ViCObject", 0x9CEC50B6, 0x133BBD0, 0x5C30C20),
    ("CEntity", "ViCEntity", 0xB1389614, 0x350170, 0x450CCF0),
    ("CDynamicEntity", "ViCDynamicEntity", 0x291DD2F1, 0x7BA630, None),
    ("rage::fwEntity", "ViFwEntityPrefix", 0x9423CDDB, 0xC51680, 0x4374E0),
)
IDS = {name: value for name, _, value, _, _ in FAMILIES}
IDS["rage::fwExtensibleBase"] = 0x87F50B35
ENUM = "ViScriptClassId"
SEED_TYPES = (
    ("ViClassDispatch", "void *slot0; bool (__fastcall *GetIsClassId)(const void *self, ViScriptClassId id);"),
    ("ViScriptRefBase", "const ViClassDispatch *vtable; ViU8 unknown08[8]; "
     "ViEntityExtensionNode *extensionHead; ViU32 extensionPresence[2];"),
)
# Older runs could register a standalone copy under the canonical class name.
# Accept those exact layouts only. Parse against the active type library to
# preserve IDA's representation of the named member types and alignment.
_OLD_DYNAMIC_PREFIX = "ViCEntity base; ViU8 unknownE0[8]; ViU32 flagsE8; ViU8 unknownEC[12]; ViU16 randomValueF8; "
OLD_LAYOUTS = {
    "ViScriptRefBase": "const ViClassDispatch *vtable; ViU8 unknown08[8]; ViU64 field10; ViU64 field18;",
    "ViFwEntityPrefix": "ViFwExtensibleBase base; ViEntityDefinitionPrefix *definition; ViU8 unknown28[8]; "
        "ViU8 entityType; ViU8 unknown31[3]; ViU32 flags34; ViTransformHandle transformHandle; "
        "ViU8 unknown3C[4]; ViEntityTransform transform; ViU8 unknown80[28]; ViU32 entityId; ViU8 unknownA0[16];",
    "ViCDynamicEntity": _OLD_DYNAMIC_PREFIX + "ViU8 unknownFA[6];",
    "ViCVehicle": _OLD_DYNAMIC_PREFIX + "ViU8 vehicleSubtype; ViU8 unknownFB[5];",
}
VEHICLE_REFINEMENTS = {
    0x0CB64F0: "void __fastcall(ViCVehicle *vehicle)",
    0x13C6EB0: "void __fastcall(ViCVehicle *vehicle)",
    0x4AAD3A0: "bool __fastcall(ViCVehicle *vehicle, ViU32 modelIndex, ViU32 searchFlags)",
    0x0A8A8E0: "ViCVehicle *__fastcall(ViCVehicle *vehicle, unsigned int creationFlags)",
}

# The fixed-image byte comparison distinguishes returning the original object
# in RAX from tail-dispatching the class test and returning its Boolean in AL.
def resolver_body(rva, class_id, predicate):
    call_offset = 4 if predicate else 5
    displacement = struct.pack("<i", BASE_RESOLVER - (rva + call_offset + 5))
    raw_id = struct.pack("<I", class_id)
    if predicate:
        return (bytes.fromhex("4883ec28e8") + displacement + bytes.fromhex("4885c07416488b08ba")
                + raw_id + bytes.fromhex("4c8b41084889c14883c42849ffe031c04883c428c3"))
    return (bytes.fromhex("564883ec20e8") + displacement + bytes.fromhex("4885c0741e4889c6488b00ba")
            + raw_id + bytes.fromhex("4889f1ff500884c074094889f04883c4205ec331f6ebf3"))


def verified_resolvers():
    base = ida_nalt.get_imagebase()
    for name, _, class_id, obj, test in FAMILIES:
        for predicate, rva in ((False, obj), (True, test)):
            if rva is None:
                continue
            ea = base + rva
            expected = resolver_body(rva, class_id, predicate)
            func = ida_funcs.get_func(ea)
            if not func or func.start_ea != ea or ida_bytes.get_bytes(ea, len(expected)) != expected:
                raise ValueError("Unexpected resolver body at %#x" % ea)
            yield name, class_id, rva, predicate


def symbols():
    result = []
    for name, _, rva, predicate in verified_resolvers():
        short = name.split("::")[-1]
        label = "ScriptRef_Is" + short if predicate else "ScriptRef_Resolve" + short
        text = ("Returns the class test result in AL." if predicate else "Returns the original object in RAX on success, otherwise null.")
        result.append((rva, label, "FromGuid reference family %s. %s" % (name, text)))
    return result + [
        (0x24DE530, "CVehicle::GetIsClassId", "Virtual slot +8; compares five immediate class IDs, including bases."),
        (0x24DE560, "ClassId_Write_CVehicle", "Writes CVehicle's class ID to the caller's output and returns that output pointer."),
        (0x24DE570, "ClassId_Write_CDynamicEntity", "Folded class-ID getter: CVehicle's base and CDynamicEntity's own ID."),
        (0x526C780, "Entity_ReadRelationFlag", "Loads the component's byte at +0x190 for the entity ID in ECX."),
        (0x4E72CF0, "Entity_GetRelatedParent", "Loads the component's parent pointer at +0x40 for the entity ID in ECX."),
    ]


def named(name, destination=None):
    info = ti.tinfo_t()
    return info if info.get_named_type(destination, name) else None


def install_class_enum():
    expected = {name + "::ms_ClassId_" + name.split("::")[-1]: value for name, value in IDS.items()}
    current = named(ENUM)
    if current:
        if (not current.is_enum() or not current.is_unsigned() or current.get_size() != 4
                or {m.name: m.value for m in current.iter_enum()} != expected):
            raise ValueError("Retained conflicting local type " + ENUM)
        return current
    values = ti.enum_type_data_t()
    values.set_nbytes(4)
    for name, value in sorted(expected.items(), key=lambda item: item[1]):
        member = ti.edm_t()
        member.name, member.value = name, value
        values.push_back(member)
    candidate = ti.tinfo_t()
    if (not candidate.create_enum(values) or candidate.set_enum_sign(ti.type_unsigned) != ti.TERR_OK
            or candidate.set_named_type(None, ENUM, 0) != ti.TERR_OK):
        raise ValueError("Failed to install " + ENUM)
    return named(ENUM)


def parse_layout(fields, destination):
    info = ti.tinfo_t()
    # An anonymous declaration cannot resolve back to a conflicting old tag.
    if (not ti.parse_decl(info, destination, "struct { " + fields + " } object;", ti.PT_TYP | ti.PT_SIL)
            or not info.is_struct() or not list(info.iter_struct())):
        raise ValueError("Cannot parse resolver class layout: " + fields)
    return info


def verified_old_layout(info, target, importer, destination):
    fields = OLD_LAYOUTS.get(target)
    if fields is None or info.get_type_cmt():
        return False
    old = parse_layout(fields, destination)
    if not importer["matches"](old, info):
        return False
    return all(not field.cmt and field.repr.bits == prior.repr.bits
               and field.tafld_bits == prior.tafld_bits and field.fda == prior.fda
               for field, prior in zip(info.iter_struct(), old.iter_struct()))


def publish_layout(info, name, old, importer, destination):
    expected = importer["members"](info)
    size = info.get_size()
    alignment = info.get_alignment()
    if not info.is_struct() or not expected:
        raise ValueError("Incomplete resolver layout for " + name)
    copy = ti.tinfo_t(info)
    copy.detach()
    flags = ti.NTF_REPLACE if old else 0
    if copy.set_named_type(destination, name, flags) != ti.TERR_OK:
        raise ValueError("Failed to install " + name)
    stored = named(name, destination)
    if (not stored or not stored.is_struct() or stored.get_size() != size
            or stored.get_alignment() != alignment or importer["members"](stored) != expected):
        raise ValueError("Unexpected stored layout for " + name)


def install_alias(alias, target, importer, destination=None):
    source = named(target, destination)
    if not source:
        raise ValueError("Missing VI base type " + target)
    old = named(alias, destination)
    if old:
        if importer["matches"](source, old):
            return
        if not verified_old_layout(old, target, importer, destination):
            raise ValueError("Retained conflicting class layout " + alias)
        if target != "ViScriptRefBase" and importer["refined_padding"](source, old) is None:
            raise ValueError("Retained incompatible class layout " + alias)
    publish_layout(source, alias, old, importer, destination)


def install_resolver_layouts(importer, destination=None):
    for name, fields in SEED_TYPES:
        info = parse_layout(fields, destination)
        old = named(name, destination)
        if old:
            if importer["matches"](info, old):
                continue
            if not verified_old_layout(old, name, importer, destination):
                raise ValueError("Retained conflicting dispatch type " + name)
        publish_layout(info, name, old, importer, destination)
    for name, source, *_ in FAMILIES:
        install_alias(name, source, importer, destination)
    install_alias("rage::fwExtensibleBase", "ViScriptRefBase", importer, destination)


def prototypes():
    rows = {
        BASE_RESOLVER: "rage::fwExtensibleBase *__fastcall f(const ViEntityReference *ref);",
        0xD34FC0: "bool __fastcall f(const ViEntityReference *towTruck, const ViEntityReference *vehicle);",
        0x4A89D30: "void __fastcall f(ViNativeFrame *frame);",
        0x526C780: "ViU8 __fastcall f(ViU32 entityId);",
        0x4E72CF0: "CEntity *__fastcall f(ViU32 entityId);",
        0x24DE530: "bool __fastcall f(const CVehicle *self, ViScriptClassId id);",
        0x24DE560: "ViScriptClassId *__fastcall f(const void *self, ViScriptClassId *out);",
        0x24DE570: "ViScriptClassId *__fastcall f(const void *self, ViScriptClassId *out);",
    }
    for name, _, rva, predicate in verified_resolvers():
        result = "bool" if predicate else name + " *"
        rows[rva] = result + " __fastcall f(const ViEntityReference *ref);"
    for rva, prior in VEHICLE_REFINEMENTS.items():
        rows[rva] = prior.replace("ViCVehicle", "CVehicle").replace("__fastcall(", "__fastcall f(") + ";"
    return rows


def correct_vehicle_local(base):
    ea = base + 0xD35050
    ida_hexrays.mark_cfunc_dirty(ea, False)
    func = ida_hexrays.decompile(ea)
    for var in func.get_lvars():
        # Older DB's forced integer result of GetBaseFromGuid. Preserve the
        # name, comment and storage. Other user-defined local types survive.
        if (var.defea != ea + 6 or not var.location.is_reg1() or var.location.reg1() != 8
                or var.name != "u8_" or not var.has_user_type or str(var.type()) != "__int64"):
            continue
        info = ida_hexrays.lvar_saved_info_t()
        info.ll = var
        info.type = ti.tinfo_t()
        if not ti.parse_decl(info.type, None, "rage::fwExtensibleBase *base;", ti.PT_SIL):
            raise ValueError("Could not parse resolved object's pointer type")
        if not ida_hexrays.modify_user_lvar_info(ea, ida_hexrays.MLI_TYPE, info):
            raise ValueError("Failed to retype the verified GetBaseFromGuid result local")
        ida_hexrays.mark_cfunc_dirty(ea, False)
        print("VI resolvers: retyped u8_ (previous __int64, register 8, defea %#x)" % (ea + 6))
        return


def mark_literal(ea, value, enum):
    if (idc.get_operand_type(ea, 1) != idc.o_imm or (idc.get_operand_value(ea, 1) & 0xFFFFFFFF) != value
            or ida_bytes.get_bytes(ea + ida_bytes.get_item_size(ea) - 4, 4) != struct.pack("<I", value)):
        raise ValueError("Expected class ID at %#x" % ea)
    flags = ida_bytes.get_flags(ea)
    if ida_bytes.is_enum(flags, 1):
        prior, serial = ida_bytes.get_enum_id(ea, 1)
        if prior == enum.get_tid():
            return False
        old = ti.tinfo_t()
        # Only this prior sign-extended operand is known to be wrong. Keep
        # the old named enum and report the precise data needed for undo.
        if (ea != ida_nalt.get_imagebase() + 0xD35065 or serial != 0
                or not old.get_type_by_tid(prior) or str(old) != "VatHashValue"
                or not any(m.name == "ms_ClassId_CVehicle" and m.value == 0xFFFFFFFFF820AAA9 for m in old.iter_enum())):
            print("VI resolvers: retained existing operand enum at %#x" % ea)
            return False
        print("VI resolvers: replacing operand 1 at %#x; previous VatHashValue tid=%#x serial=%d" % (ea, prior, serial))
    elif ida_bytes.is_defarg(flags, 1) or ida_bytes.get_forced_operand(ea, 1):
        print("VI resolvers: retained formatted operand at %#x" % ea)
        return False
    if not ida_bytes.op_enum(ea, 1, enum.get_tid(), 0):
        raise ValueError("IDA refused class operand at %#x" % ea)
    return True


def main():
    if not runpy.run_path(str(ROOT / "apply_vi_engine_labels.py"))["matching_database"]():
        print("VI resolvers: skipped; input SHA-256 differs.")
        return
    verified = list(verified_resolvers())
    enum = install_class_enum()
    install_resolver_layouts(runpy.run_path(str(ROOT / "import_vi_engine_types.py")))
    base = ida_nalt.get_imagebase()
    typed = retained = identical = 0
    for rva, decl in prototypes().items():
        ea = base + rva
        want, current = ti.tinfo_t(), ti.tinfo_t()
        if not ida_funcs.get_func(ea) or ida_funcs.get_func(ea).start_ea != ea or not ti.parse_decl(want, None, decl, ti.PT_SIL):
            raise ValueError("Function or type unavailable at %#x: %s" % (ea, decl))
        prior = VEHICLE_REFINEMENTS.get(rva)
        refine = prior is not None and idc.get_type(ea) == prior
        if ida_nalt.get_tinfo(current, ea) and current.equals_to(want) and not refine:
            identical += 1
        elif ida_nalt.is_userti(ea) and not refine:
            print("VI resolvers: retained user prototype at %#x: %s" % (ea, current))
            retained += 1
        elif ti.apply_tinfo(ea, want, ti.TINFO_DEFINITE):
            typed += 1
        else:
            raise ValueError("Failed to apply prototype at %#x" % ea)
    operands = [(rva + (0x11 if predicate else 0x15), class_id) for _, class_id, rva, predicate in verified]
    for off, name in [(2, "CEntity"), (10, "CVehicle"), (18, "CDynamicEntity"), (26, "rage::fwEntity"), (35, "rage::fwExtensibleBase")]:
        operands.append((0x24DE530 + off, IDS[name]))
    operands.extend([(0x24DE563, IDS["CVehicle"]), (0x24DE573, IDS["CDynamicEntity"])])
    touched = sum(mark_literal(base + rva, value, enum) for rva, value in operands)
    correct_vehicle_local(base)
    print("VI resolvers: %d prototype changes, %d identical, %d retained, %d operand changes." %
          (typed, identical, retained, touched))


if __name__ == "__main__":
    main()
