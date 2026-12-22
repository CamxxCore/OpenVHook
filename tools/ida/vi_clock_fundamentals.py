"""Clock and frame-time producers compared with the V master PDB."""

FRAME = "void __fastcall f(ViNativeFrame *frame);"
INT = "int __fastcall f(void);"
# native RVA, getter RVA, offset into ViClockDateTimePrefix, role, named V command
CLOCK = (
    (0x3CD0DC0, 0x3CE3140, 0, "DayOfWeek", 0x140A7C86C),
    (0x3CD0D70, 0x3CE3150, 4, "DayOfMonth", 0x140A7C864),
    (0x3CD0EB0, 0x3CE3110, 8, "Month", 0x140A7C884),
    (0x3CD0F50, 0x3CE30F0, 12, "Year", 0x140A7C894),
    (0x3CD0E10, 0x3CE3130, 16, "Hours", 0x140A7C874),
    (0x3CD0E60, 0x3CE3120, 20, "Minutes", 0x140A7C87C),
    (0x3CD0F00, 0x3CE3100, 24, "Seconds", 0x140A7C88C),
)
TIMERS = (
    (0x3E85810, 0x05F2EF0, 0, "Milliseconds", 0x140D0E504, INT),
    (0x3E85700, 0x3EB1EF0, 4, "FrameCount", 0x140D0E4F0, INT),
    (0x3E85740, 0x0738420, 12, "StepInSeconds", 0x140D0E4F8, "float __fastcall f(void);"),
)

# Field-independent placeholder names left by the older transfer. Only the exact source
# name at its verified getter may be replaced by the journaled label pass.
PLACEHOLDERS = {
    0x3CE3140: "LODWORD_w_2", 0x3CE3150: "HIDWORD_w", 0x3CE3110: "LODWORD_w_0",
    0x3CE30F0: "HIDWORD_w_1", 0x3CE3130: "LODWORD_w", 0x3CE3120: "HIDWORD_w_0",
    0x3CE3100: "LODWORD_w_1",
}

FUNCTIONS = []
for wrapper, getter, offset, role, reference in CLOCK:
    note = (f"Reads the {role} dword at ViClockDateTimePrefix+{offset:#x} "
            f"(preferred VA {0x14AB5CDC0 + offset:#x}). V command {reference:#x}; "
            "the VI wrapper sign-extends EAX into one result cell.")
    FUNCTIONS.extend([(wrapper, None, FRAME, note), (getter, "Clock_Read" + role, INT, note)])
for wrapper, getter, offset, role, reference, proto in TIMERS:
    note = (f"Reads {role} at ViGameTimerPrefix+{offset:#x} (preferred VA {0x14ABBEF40 + offset:#x}). "
            f"V PDB equivalent {reference:#x} reads rage::fwTimer::sm_gameTime.")
    FUNCTIONS.extend([(wrapper, None, FRAME, note), (getter, "GameTimer_Read" + role, proto, note)])
FUNCTIONS.extend([
    (0x4EBB890, "ClockTime_GetSecondsSinceMidnight", "int __fastcall f(const ViClockTime *time);",
     "Multiplies dwords +0/+4 by 3600/60 and adds the dword at +8."),
    (0x3CD69A0, None, FRAME,
     "Reads hours, minutes, seconds and a fourth boolean argument from four VM cells."),
    (0x3CDE5E0, "Clock_SetScriptTime", "void __fastcall f(int hour, int minute, int second, bool runPreUpdate);",
     "The true branch preserves ECX, EDX and R8D across a pre-update; both paths call the time setter. "
     "V clock_commands::CommandSetClockTime at 0x140A897CC has three arguments."),
])
