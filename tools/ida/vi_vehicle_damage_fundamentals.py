"""Scarlett 1.0.2.1 vehicle damage, dirt and seat function contracts."""

FUNCTIONS = [
    (0x4DB7B80, "Entity_GetDamageComponent", "ViVehicleDamageComponentPrefix *__fastcall f(ViU32 entityId);",
     "Vehicle health at 141733DC7 follows entity+9C to world+4D, then its index column and component storage. The declared view describes verified vehicle uses."),
    (0x2BAC90, "Vehicle_GetCurrentEntityHealth", "float __fastcall f(const ViCVehicle *vehicle);",
     "1402BAC9E passes vehicle+9C to the overall damage getter and returns (1.0f - fraction) * maxHealth. Vehicle-family dispatch at 1402BA4E0."),
    (0x2BACD0, "Vehicle_GetMaxEntityHealth", "float __fastcall f(const ViCVehicle *vehicle);",
     "1402BACD0 tailcalls 1402BA570. Family 2 returns float 1000.0 at 146159C28."),
    (0x524FBF0, "Entity_GetOverallDamageFraction", "float __fastcall f(ViU32 entityId);",
     "14524FBFE reads damage component+70 as float; absence returns zero. Current vehicle health subtracts it from one."),
    (0x389AB0, "Vehicle_ResolveDamageModel", "ViVehicleDamageModelPrefix *__fastcall f(const ViCVehicle *vehicle);",
     "141733DE3 obtains the damage model for the checked CVehicle. The worker selects a configuration through the entity definition and component paths."),
    (0x389A50, "DamageModel_FindChannelIndex", "ViU32 __fastcall f(ViU32 count, const ViVehicleDamageChannelDef *channels, ViU32 key);",
     "140389A63 compares the entry dword to the key with stride 0x18 and returns index zero on a miss."),
    (0x4F7C510, "DamageComponent_EvaluateChannel", "float __fastcall f(ViVehicleDamageComponentPrefix *component, const ViVehicleDamageChannelDef *channel, ViU32 sampleFilter);",
     "141733E14 tailcalls with a model row and filter 1000. 144F7C54A collects matching entries, then 1437FD842 skips the sample ID comparison for 1000."),
    (0x252C30, "DamageComponent_FindModifier", "ViVehicleDamageModifierPrefix *__fastcall f(ViVehicleDamageComponentPrefix *component, ViU32 key);",
     "140252C37, 140252C42 and 140252C54 use count+15C, array+160 and modifier key+8. The fallback queries the owner's family registry."),
    (0x1733D90, "Vehicle_GetDamageChannelAmount", "float __fastcall f(const ViEntityReference *reference, ViVehicleDamageChannel channel);",
     "141733DB4 checks the vehicle, 141733DC7 resolves damage, and 141733DF5 looks up the key supplied by engine, body and tank handlers."),
    (0x1733D60, "Vehicle_GetEngineHealth", "float __fastcall f(const ViEntityReference *reference);",
     "141733D6D passes 0xC647B0E0 and subtracts the channel amount from 1.0f at 141733D83."),
    (0x4AAA890, "Vehicle_GetPetrolTankHealth", "float __fastcall f(const ViEntityReference *reference);",
     "144AAA89D passes 0x1A5B72CC and subtracts the channel amount from 1.0f at 144AAA8B3."),
    (0x1A9C9C0, "Vehicle_GetBodyHealth", "float __fastcall f(const ViEntityReference *reference);",
     "141A9C9ED selects 0x7570E9F7. 141A9CA9C blends channel damage with a cached contribution, with default weight 0.2."),
    (0x1A9CB10, "Vehicle_GetBodyDamageContribution", "float __fastcall f(ViU32 entityId);",
     "141A9CB56 checks bit 2 at damage+2B1. The clean path returns +2A4; 141A9CC03 stores the recomputed scalar and clears the bit."),
    (0x4A9D900, "Vehicle_SetEngineHealth", "void __fastcall f(const ViEntityReference *reference, float health);",
     "144A9D911 and 144A9D919 select engine and pass 1.0f - health to the common damage writer."),
    (0x4A9EE20, "Vehicle_SetBodyHealth", "void __fastcall f(const ViEntityReference *reference, float health);",
     "144A9EE31 and 144A9EE39 select body and pass 1.0f - health to the common damage writer."),
    (0x4A9CA40, "Vehicle_SetPetrolTankHealth", "void __fastcall f(const ViEntityReference *reference, float health);",
     "144A9CA51 and 144A9CA59 select tank and pass 1.0f - health to the common damage writer."),
    (0x4EC8C40, "Vehicle_GetDirtComponent", "ViVehicleDirtComponentPrefix *__fastcall f(ViU32 entityId);",
     "144EC8C47 requires vehicle family; 144EC8C62 selects slot 0x16 and scales by its runtime stride."),
    (0x4AAC0E0, "Vehicle_GetDirtLevel", "float __fastcall f(const ViEntityReference *reference);",
     "144AAC0FF checks CVehicle; 144AAC114 returns the scalar at component+0xA4. Invalid vehicle reference returns zero."),
    (0x5E8B700, "Vehicle_SetDirtLevel", "void __fastcall f(const ViEntityReference *reference, float dirtLevel);",
     "145E8B737..749 checks the range [0,1]. 145E8B762 selects channel zero, written at 140967BDE."),
    (0x4DB6390, "SeatTable_ResolveOccupant", "ViCPed *__fastcall f(const ViVehicleSeatTablePrefix *seats, ViU32 seatIndex);",
     "144AAE956 passes component+40. 144DB6397 reads a pool ref at +44+4*index and validates its generation against the ped pool."),
    (0x4EB37F0, "SeatTable_ResolveSelectedOccupant", "ViCPed *__fastcall f(const ViVehicleSeatTablePrefix *seats);",
     "144EB37F0 uses the leading byte as an index into the same 16 entries and validates the same ped pool generation."),
    (0x4AAE900, "Vehicle_GetPedInSeat", "void __fastcall f(ViEntityReference *out, const ViEntityReference *reference, int scriptSeat);",
     "144AAE909 copies the reference and checks CEntity. 144AAE92C maps script seats -1..14 to 0..15. Result is a two-cell reference in caller storage; the empty path does not set RAX to out."),
]


def refine_body_damage_local():
    """Refine one proven consumer of the shared, generically typed ECS lookup."""
    import ida_hexrays
    import ida_nalt
    import ida_typeinf as ti
    ea = ida_nalt.get_imagebase() + 0x1A9CB10
    cfunc = ida_hexrays.decompile(ea)
    for var in cfunc.get_lvars():
        if var.defea != ea + 0x26 or var.name != "_RSI":
            continue
        if str(var.type()) == "ViVehicleDamageComponentPrefix *":
            return
        if var.has_user_type or str(var.type()) != "_BYTE *":
            print("VI vehicle: retained customized body-damage local.")
            return
        saved = ida_hexrays.lvar_saved_info_t()
        saved.ll = var
        saved.type = ti.tinfo_t()
        if not ti.parse_decl(saved.type, None, "ViVehicleDamageComponentPrefix *component;", ti.PT_SIL):
            raise ValueError("Could not parse the body-damage component pointer")
        if not ida_hexrays.modify_user_lvar_info(ea, ida_hexrays.MLI_TYPE, saved):
            raise ValueError("Could not type the body-damage component local")
        ida_hexrays.mark_cfunc_dirty(ea, False)
        print("VI vehicle: typed body-damage lookup result at %#x." % var.defea)
        return
