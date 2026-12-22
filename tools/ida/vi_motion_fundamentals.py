"""Motion commands in game_scarlett_master.exe (PE timestamp 1794606036).

The two-cell vector return buffer is 16-byte aligned inside the native handlers.
ViBasisRow describes its xyz and opaque fourth lane. The script result buffer
itself accepts unaligned stores. Neither vector worker returns its output in
RAX: a caller must use the explicit output parameter. The fourth lane is not a
fourth velocity component.

The three handlers share the native-dispatch lock (0x14AAD44E0); the same lock
protects other commands. No motion-specific global or new object size follows
from these reads.
"""

FUNCTIONS = [
    (0x3C09E60, None,
     "void __fastcall f(ViNativeFrame *frame);",
     "GET_ENTITY_FORWARD_VECTOR, hash 0xA44F6468DBED263F. 0x143C09E8F reads "
     "a 16-byte script reference, 0x143C09E97 passes a separate aligned output "
     "buffer, and 0x143C09EA7 copies 16 bytes into frame->results."),
    (0x5DAB210, None,
     "void __fastcall f(ViBasisRow *outForward, const ViEntityReference *entityRef);",
     "V entity_commands::CommandGetEntityForwardVector 0x140A7DB04 returns "
     "m_Transform.m_Matrix.m_col1. VI 0x145DAB21C zeroes the aligned output; "
     "0x145DAB23B resolves the reference as CEntity. 0x145DAB245 copies "
     "the full +0x50 forward basis row on success. Caller 0x143C09E97 ignores RAX."),
    (0x3C0A900, None,
     "void __fastcall f(ViNativeFrame *frame);",
     "GET_ENTITY_SPEED, hash 0x5ACC207E04945AEF. 0x143C0A926 copies the full "
     "reference. 0x143C0A92E calls the scalar worker. 0x143C0A945 writes "
     "the low float from XMM0 into a cleared 8-byte result cell."),
    (0x2084A20, "cmd_GET_ENTITY_SPEED",
     "float __fastcall f(const ViEntityReference *entityRef);",
     "V entity_commands::CommandGetEntitySpeed 0x140A7EBFC selects the target "
     "entity and returns the magnitude of its velocity. VI 0x142084A4A checks "
     "CDynamicEntity, selects the coordinate source at 0x142084A5B, then reads "
     "the motion component at 0x142084A66. The squared XYZ lanes are summed "
     "and square-rooted, and the resulting scalar is returned in XMM0. An "
     "absent reference or component yields zero."),
    (0x3C0A880, None,
     "void __fastcall f(ViNativeFrame *frame);",
     "GET_ENTITY_SPEED_VECTOR, hash 0x95BE623A0D24F67E. 0x143C0A8AF loads "
     "a two-cell reference; 0x143C0A8B7 normalizes the low dword of cell 2 "
     "into R8B. The 16-byte worker output is stored at 0x143C0A8CF."),
    (0x2084AF0, "cmd_GET_ENTITY_SPEED_VECTOR",
     "void __fastcall f(ViBasisRow *outVelocity, const ViEntityReference *entityRef, bool localResult);",
     "V entity_commands::CommandGetEntitySpeedVector 0x140A7EC60 reads velocity "
     "and optionally projects it onto the entity's axes. VI initializes aligned "
     "output at 0x142084B00, checks CDynamicEntity at 0x142084B22 and obtains "
     "world velocity at 0x142084B48. With localResult, 0x142084B73..0x142084BA0 "
     "dot XYZ against the +0x40, +0x50 and +0x60 basis rows. The component "
     "lookup uses the original entity's +0x9C ID."),
    (0x50BB780, "Entity_LookupMotionComponentById",
     "void *__fastcall f(ViU32 entityId);",
     "Both speed commands pass an entity's packed ID from +0x9C. "
     "0x1450BB78C extracts family bits 17..21; family descriptors have stride "
     "0x238 and +0x66 selects this component. A missing column (0xFF) or row "
     "(0xFFFF) yields null. The chosen component supplies the velocity used by "
     "0x142084A7B and 0x142084B48. Its concrete engine class is unresolved."),
    (0x4E40A00, "MotionComponent_ReadWorldVelocity",
     "void __fastcall f(void *component, ViBasisRow *outVelocity);",
     "0x142084A7B obtains the velocity used for the scalar magnitude. "
     "0x142084B48 supplies aligned world-space XYZ directly to the vector "
     "command, which performs the optional local-space projection itself."),
]
