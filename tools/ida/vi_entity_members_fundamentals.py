"""Primitive entity members verified against narrow Scarlett native bodies."""

FUNCTIONS = [
    (0x3C2BE10, "Entity_IsVisible", "bool __fastcall f(const ViEntityReference *ref);",
     "IS_ENTITY_VISIBLE worker. 0x143C2BE39 loads +0x34 and masks bit 0."),
    (0x2085050, "Entity_IsCollisionDisabled", "bool __fastcall f(const ViEntityReference *ref);",
     "0x142085079 tests entity+0x31 bit 1 and returns its inverse."),
    (0x3C2FE80, "Entity_GetLodDistance", "int __fastcall f(const ViEntityReference *ref);",
     "0x143C2FEA9 zero-extends entity+0x88 as a word; invalid reference returns -1."),
    (0x5DAA8C0, "Entity_SetLodDistance", "void __fastcall f(const ViEntityReference *ref, ViU16 distance);",
     "Writes the low word at entity+0x88 and propagates the setting to linked objects."),
    (0x20842F0, "Entity_IsFrozen", "bool __fastcall f(const ViEntityReference *ref);",
     "Reads entity+0x36 bit 1, equivalent to flags34 mask 0x20000."),
    (0x02BA4E0, "Entity_ReadHealthPair",
     "void __fastcall f(CEntity *entity, float *currentHealth, float *maximumHealth);",
     "Family 2 dispatches vehicle current/max getters 0x1402BAC90/0x1402BACD0; family 3 "
     "passes both output pointers to the ped worker. Health lives outside the small entity object."),
    (0x3C2FDF0, "Entity_GetMaximumHealth", "int __fastcall f(CEntity *entity);",
     "Checks family mask 0x1C, invokes Entity_ReadHealthPair, truncates maximum float to EAX."),
    (0x5DAB190, "Entity_GetHealth", "int __fastcall f(const ViEntityReference *ref);",
     "Resolves CDynamicEntity, reads currentHealth from Entity_ReadHealthPair and converts to script int."),
]
