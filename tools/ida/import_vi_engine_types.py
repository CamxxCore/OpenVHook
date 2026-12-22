"""Run explicitly in the verified Scarlett IDB to install the ABI and prototypes.

Names and comments belong to the journaled label pass. This standalone import
reports incompatible local types and preserves user-supplied function types.
"""
from pathlib import Path
import re
import runpy

import ida_funcs
import ida_nalt
import ida_typeinf as ti


ROOT = Path(__file__).resolve().parent
MODEL_GROUPS = ("ViVehicleModelKey", "ViPedModelKey", "ViObjectModelKey")
PROTOTYPES = {
    0x3D56410: "bool __fastcall f(ViU16 activeProfile);",
    0x014FB70: "void __fastcall f(ViCEntity *entity, ViU16 profile);",
    0x13C72A0: "void __fastcall f(ViCEntity *entity, ViU16 profile);",
    0x5288BB0: "ViU16 __fastcall f(ViU32 mode);",
    0x13C7040: "ViU16 __fastcall f(ViU32 entityId, ViU16 requestedProfile);",
    0x5149BC0: "ViCDynamicEntity *__fastcall f(ViCDynamicEntity *entity, ViU32 family, ViU32 creationFlags);",
    0x02A8460: "ViCEntity *__fastcall f(ViCEntity *entity, ViU32 family, ViU32 creationFlags);",
    0x4F15270: "ViFwEntityPrefix *__fastcall f(ViFwEntityPrefix *entity, ViU8 family);",
    0x4EB3780: "ViVehicleSeatsPrefix *__fastcall f(ViU32 entityId);",
    0x4DC3790: "void __fastcall f(const ViSectorPosition *packed, ViBasisRow *worldPosition);",
    0x5049640: "void *__fastcall f(ViU32 entityId);",
    0x3C09D00: "void __fastcall f(ViNativeFrame *frame);",
    0x3C0A460: "void __fastcall f(ViNativeFrame *frame);",
    0x3C0A5A0: "void __fastcall f(ViNativeFrame *frame);",
    0x4A824C0: "void __fastcall f(ViNativeFrame *frame);",
    0x3CD6A00: "void __fastcall f(ViNativeFrame *frame);",
    0x3CD0FA0: "void __fastcall f(ViNativeFrame *frame);",
    0x0C1A900: "ViU8 __fastcall f(void *manager, int handle, ViBlipSlot **slot);",
    0x51D9D90: "ViBasisRow *__fastcall f(ViVehicleRadioReceiverPrefix *receiver, ViBasisRow *out);",
    0x245D030: "ViU64 __fastcall f(ViEntityPoolHandle *handle, ViFwEntityPrefix *entity);",
    0x4E929D0: "ViModelInfoPrefix *__fastcall f(ViU32 modelIndexWord);",
}


def declarations(header):
    # The header contains only simple typedefs. Keep the compiled layout checks
    # outside IDA's C declaration parser. IDA's parser accepts MS alignment.
    source = header.split("#ifdef VI_CHECK_LAYOUT")[0]
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    source = re.sub(r"//[^\n]*", "", source)
    source = re.sub(r"^#.*$", "", source, flags=re.M)
    source = source.replace("VI_ALIGN16", "__declspec(align(16))")
    pattern = r"typedef\s+(?:(?:struct|enum)\s+[^{};]+\{[^{}]*\}\s+|[^{};]+?\s+)(Vi\w+)\s*;"
    result = [(match[1], match[0]) for match in re.finditer(pattern, source)]
    if len(result) != source.count("typedef ") or re.sub(pattern, "", source).strip():
        raise ValueError("Unsupported declaration in ViEngineTypes.h")
    return result


def named(til, name):
    result = ti.tinfo_t()
    return result if result.get_named_type(til, name) else None


def members(info):
    if info.is_enum():
        values = ti.enum_type_data_t()
        info.get_enum_details(values)
        return tuple((m.name, m.value) for m in values)
    udt = ti.udt_type_data_t()
    if not info.get_udt_details(udt):
        return ()
    return tuple((m.name, m.offset, m.size, str(m.type)) for m in udt)


def matches(expected, actual):
    return (expected.get_realtype() == actual.get_realtype()
            and expected.get_size() == actual.get_size()
            and expected.get_alignment() == actual.get_alignment()
            and (not expected.is_enum() or (
                expected.get_enum_base_type() == actual.get_enum_base_type()
                and expected.is_signed() == actual.is_signed()
                and expected.is_bitmask_enum() == actual.is_bitmask_enum()))
            and (set(members(expected)) == set(members(actual)) if expected.is_enum()
                 else members(expected) == members(actual)))


def extended_enum(expected, actual):
    if not actual.is_enum() or not expected.is_enum() or actual.is_bitmask_enum() or expected.is_bitmask_enum():
        return None
    if (actual.get_enum_base_type(), actual.get_size(), actual.is_signed()) != (
            expected.get_enum_base_type(), expected.get_size(), expected.is_signed()):
        return None
    present = set(members(actual))
    wanted = members(expected)
    if not present < set(wanted):
        return None
    result = ti.tinfo_t(actual)
    result.detach()
    for name, value in wanted:
        if (name, value) not in present and result.add_edm(name, value) != ti.TERR_OK:
            return None
    return result


def refined_padding(expected, actual):
    """Allow known byte-array gaps to acquire fields without moving existing fields."""
    if not expected.is_struct() or not actual.is_struct() or expected.get_size() != actual.get_size():
        return None
    if expected.get_alignment() != actual.get_alignment():
        # This old prefix acquired an eight-byte value at +0x50 from its byte gap.
        if (expected.get_type_name() != "ViEntityDefinitionPrefix" or
                (actual.get_alignment(), expected.get_alignment()) != (4, 8) or
                members(actual) != (("unknown00", 0, 0x5C * 8, "ViU8[92]"),
                                    ("modelIndex", 0x5C * 8, 32, "ViU32"))):
            return None
    current = ti.udt_type_data_t()
    actual.get_udt_details(current)
    wanted = {m[0]: m for m in members(expected)}
    for field in current:
        if field.cmt:
            return None
        if (expected.get_type_name() == "ViFwExtensibleBase" and
                (field.name, field.offset, field.size, str(field.type)) in (
                    ("field10", 0x10 * 8, 64, "ViU64"), ("field18", 0x18 * 8, 64, "ViU64"))):
            continue
        # Correct the previous header's disproven handle subview. Two independent
        # collision/static consumers dereference the full qword at this position.
        if (expected.get_type_name() == "ViFwEntityPrefix" and field.name == "transformHandle"
                and field.offset == 0x38 * 8 and field.size == 32 and str(field.type) == "ViTransformHandle"):
            continue
        opaque = re.fullmatch(r"(?:unknown|pad_)([0-9A-Fa-f]+)", field.name)
        if (opaque and int(opaque[1], 16) * 8 == field.offset and field.type.is_array()
                and field.type.get_array_element().get_size() == 1):
            continue
        record = (field.name, field.offset, field.size, str(field.type))
        if wanted.get(field.name) != record:
            return None
    result = ti.tinfo_t(expected)
    result.detach()
    return result


def verify_offsets(til, header):
    for name, size in re.findall(r"VI_ASSERT\(sizeof\((Vi\w+)\) == (\w+)\)", header):
        value = named(til, name)
        if not value or value.get_size() != int(size, 0):
            raise ValueError("IDA size mismatch: %s" % name)
    for name, member, offset in re.findall(r"VI_OFFSET\((Vi\w+), (\w+), (\w+)\);", header):
        value = named(til, name)
        offsets = {m: bits for m, bits, _, _ in members(value)}
        if offsets.get(member) != 8 * int(offset, 0):
            raise ValueError("IDA offset mismatch: %s.%s" % (name, member))


def install_types(header, destination, additional=()):
    headers = [header, *additional]
    decls = [item for source in headers for item in declarations(source)]
    scratch = ti.new_til("vi_header_check", "Temporary comparison library")
    try:
        if ti.parse_decls(scratch, "\n".join(d for _, d in decls), None, ti.HTI_DCL):
            raise ValueError("Could not parse ViEngineTypes.h in temporary type library")
        for source in headers:
            verify_offsets(scratch, source)
        declarations_to_parse, extensions, conflicts = [], [], []
        for name, decl in decls:
            expected, actual = named(scratch, name), named(destination, name)
            if actual is None:
                declarations_to_parse.append((name, decl))
            elif not matches(expected, actual):
                extension = extended_enum(expected, actual)
                if extension is not None:
                    extensions.append((name, extension))
                elif refined_padding(expected, actual):
                    # Reparse in the destination so nested names and ordinals refer to
                    # that library. Copying a tinfo from scratch loses these bindings.
                    declarations_to_parse.append((name, decl))
                else:
                    conflicts.append(name)
        if conflicts:
            raise ValueError("Retained conflicting local types: " + ", ".join(conflicts))
        for name, decl in declarations_to_parse:
            if ti.parse_decls(destination, decl, None, ti.HTI_DCL):
                raise ValueError("IDA refused local declaration: " + name)
        for name, extension in extensions:
            if extension.set_named_type(destination, name, ti.NTF_REPLACE) != ti.TERR_OK:
                raise ValueError("IDA refused enum extension: " + name)
        for source in headers:
            verify_offsets(destination, source)
        for name, _ in decls:
            if not matches(named(scratch, name), named(destination, name)):
                raise ValueError("Stored type mismatch: " + name)
        return len(declarations_to_parse) + len(extensions), len(decls)
    finally:
        ti.free_til(scratch)


def model_definitions(header):
    result = {name: {} for name in MODEL_GROUPS}
    for line in header.splitlines():
        if not line.startswith("#define Vi"):
            continue
        match = re.fullmatch(r"#define ((Vi\w+?ModelKey)_\w+) UINT64_C\(0x([0-9A-Fa-f]{16})\)", line)
        if not match or match[2] not in result:
            raise ValueError("Unrecognized model-key definition: " + line)
        name, group, value = match.groups()
        if name in result[group]:
            raise ValueError("Duplicate model-key name: " + name)
        result[group][name] = int(value, 16)
    if any(not items for items in result.values()):
        raise ValueError("Missing model-key group")
    return result


def install_model_keys(header, destination):
    groups = model_definitions(header)
    changes = []
    for group, values in groups.items():
        actual = named(destination, group)
        if actual:
            if (actual.is_enum() and actual.is_unsigned() and actual.get_size() == 8
                    and not actual.is_bitmask_enum() and dict(members(actual)) == values):
                continue
            raise ValueError("Retained conflicting local model enum: " + group)
        details = ti.enum_type_data_t()
        details.bte = ti.BTE_ALWAYS | ti.BTE_HEX
        details.set_nbytes(8)
        details.reserve(len(values))
        for name, value in sorted(values.items(), key=lambda item: item[1]):
            member = ti.edm_t()
            member.name, member.value = name, value
            details.push_back(member)
        proposed = ti.tinfo_t()
        if not proposed.create_enum(details) or proposed.set_enum_sign(ti.type_unsigned) != ti.TERR_OK:
            raise ValueError("IDA refused the model-key definition: " + group)
        changes.append((group, proposed))
    for group, proposed in changes:
        if proposed.set_named_type(destination, group, 0) != ti.TERR_OK:
            raise ValueError("IDA refused the model-key name: " + group)
        actual = named(destination, group)
        if not actual or not actual.is_unsigned() or actual.get_size() != 8 or dict(members(actual)) != groups[group]:
            raise ValueError("Stored model-key enum mismatch: " + group)
    return len(changes), sum(map(len, groups.values()))


def main(include_catalog=True):
    if not runpy.run_path(str(ROOT / "apply_vi_engine_labels.py"))["matching_database"]():
        print("VI types: skipped; input SHA-256 differs.")
        return
    research = [(ROOT / name).read_text(encoding="ascii")
                for name in ("ViResearchTypes.h", "ViVehicleComponents.h")]
    installed, total = install_types((ROOT / "ViEngineTypes.h").read_text(encoding="ascii"), ti.get_idati(), research)
    if include_catalog:
        enums = ROOT.parents[1] / "SDK" / "inc" / "vi" / "Enums.h"
        added, checked = install_types(enums.read_text(encoding="ascii"), ti.get_idati())
        print("VI catalog: %d/%d source-derived enums installed." % (added, checked))
        models = enums.with_name("ModelKeys.h")
        added, checked = install_model_keys(models.read_text(encoding="ascii"), ti.get_idati())
        print("VI models: %d/3 enums installed; %d unsigned 64-bit keys checked." % (added, checked))
    # Consumer contracts use the canonical class aliases installed by this pass.
    runpy.run_path(str(ROOT / "apply_vi_resolver_types.py"))["main"]()
    applied = retained = equal = 0
    fundamentals = runpy.run_path(str(ROOT / "vi_native_fundamentals.py"))
    functions, _ = fundamentals["contracts"]()
    prototypes = dict(PROTOTYPES)
    for rva, (_, decl, _) in functions.items():
        if rva in prototypes and prototypes[rva] != decl:
            raise ValueError("Conflicting function contract at %#x" % rva)
        prototypes[rva] = decl
    for rva, decl in prototypes.items():
        ea = ida_nalt.get_imagebase() + rva
        func = ida_funcs.get_func(ea)
        proposed = ti.tinfo_t()
        if not func or func.start_ea != ea or not ti.parse_decl(proposed, None, decl, ti.PT_SIL):
            print("VI types: refused function location or declaration at %#x" % ea)
            retained += 1
            continue
        existing = ti.tinfo_t()
        if ida_nalt.get_tinfo(existing, ea) and existing.equals_to(proposed):
            equal += 1
        elif ida_nalt.is_userti(ea):
            print("VI types: retained existing user type at %#x: %s" % (ea, existing))
            retained += 1
        elif ti.apply_tinfo(ea, proposed, ti.TINFO_DEFINITE):
            applied += 1
        else:
            print("VI types: prototype refused at %#x" % ea)
            retained += 1
    print("VI types: %d/%d types installed, %d prototypes applied, %d identical, %d retained/refused."
          % (installed, total, applied, equal, retained))
    runpy.run_path(str(ROOT / "vi_vehicle_damage_fundamentals.py"))["refine_body_damage_local"]()


if __name__ == "__main__":
    main()
