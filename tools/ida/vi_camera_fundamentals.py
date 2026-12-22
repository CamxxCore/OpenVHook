"""Camera getter bindings for Scarlett 1.0.2.1.

The V PDB identifies the script command names. VI folds the director
lookups into two parameterless math functions and returns the angles in
radians. No speculative director layout or implicit this pointer is used.
The input path does not establish a unit for the VI FOV field.
"""

FUNCTIONS = [
    (0x3CD1EA0, "nat_GET_GAMEPLAY_CAM_FOV", "void __fastcall f(ViNativeFrame *frame);",
     "VI @143CD1EBE calls the parameterless FOV worker, clears one result cell and stores float XMM0 at @143CD1ED5. V command @140A7F004."),
    (0x3CD1F00, "nat_GET_GAMEPLAY_CAM_RELATIVE_HEADING", "void __fastcall f(ViNativeFrame *frame);",
     "VI @143CD1F1E calls the heading thunk, clears one result cell, and stores float XMM0 at @143CD1F35. V command @140A7F01C converts radians to degrees."),
    (0x3CD1F60, "nat_GET_GAMEPLAY_CAM_RELATIVE_PITCH", "void __fastcall f(ViNativeFrame *frame);",
     "VI @143CD1F7E calls the pitch thunk, clears one result cell and stores float XMM0 at @143CD1F95. V command @140A7F03C converts radians to degrees."),
    (0x3CE2080, "camera_commands::CommandGetGameplayCamFov", "float __fastcall f(void);",
     "VI @143CE2084 calls GetGameplayDirectorSafe then reads f32 at director+0x1D0. V @140A7F004 returns GetGameplayDirectorSafe()->m_PostEffectFrame.m_Fov."),
    (0x3CE2070, "camera_commands::CommandGetGameplayCamRelativeHeading", "float __fastcall f(void);",
     "VI @143CE2070 tail jumps to @14422C810. The handler stores its scalar unchanged. V @140A7F01C calls @14023E17C and multiplies by 57.295776."),
    (0x3CE2060, "camera_commands::CommandGetGameplayCamRelativePitch", "float __fastcall f(void);",
     "VI @143CE2060 tail jumps to @14422C950. The handler stores its scalar unchanged. V @140A7F03C calls @14023E274 and multiplies by 57.295776."),
    (0x422C810, "GameplayCamera_GetRelativeHeadingRadians", "float __fastcall f(void);",
     "VI @14422C83D obtains the director internally, selects its camera and normalizes the angle difference by +/-2*pi. V @14023E17C receives a director this pointer."),
    (0x422C950, "GameplayCamera_GetRelativePitchRadians", "float __fastcall f(void);",
     "VI @14422C96D obtains the director internally, computes pitch and sends its scalar difference to @1452A1570; the empty path returns zero. V @14023E274 takes a director this pointer."),
    (0x52A1570, "Angle_NormalizePitchRadians", "float __fastcall f(float radians);",
     "VI @14422CB8B supplies the pitch difference in XMM0; @1452A1570 compares pi and +/-pi/2 and returns one float. V @140A7F03C converts the final angle to degrees."),
]
