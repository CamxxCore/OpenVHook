# GTA V reference class IDs

[reference-class-ids.tsv](reference-class-ids.tsv) maps 413 static class ID objects in the matched GTA V master executable and PDB. Each row has independent CodeView public and global-data records plus native Microsoft DIA confirmation of the name, exact RVA, type `rage::atHashValue` and four-byte width. The stored value comes from the executable's raw PE section at the listed offset.

All 413 rows have separate RVAs and separate nonzero values in initialized `.data`. No row relies on a string occurrence. The `same_storage_symbols` and `same_value_owners` counts are both 1 on every row. The storage column distinguishes initialized bytes, an on-disk zero, a virtual-only region and an unmapped RVA. The exporter stops if indexed aliases cannot be individually confirmed by DIA.

| Reference identity | Value |
| --- | --- |
| Image base | `0x140000000` |
| PE SHA-256 | `af3058a2dc007ae39aabcc04cad1764d6d1bca12c7eaf8f8c30e3ab0735b1651` |
| PDB SHA-256 | `9f870d95838cef809e5117fcc14b055662db81ee701ec34d9025adf2294faeb7` |
| RSDS GUID and age | `A2476BE2-E4F4-485C-857F-E2CA8CA61CDF`, age 1 |
| Scope | Supported `S_PUB32`, `S_GDATA32`, and `S_LDATA32` records in the DBI global symbol-record stream mentioning `ms_ClassId_`. There were 413 public, 413 global data and zero local data matches. |

For every entry, lowercasing and applying joaat to the portion of the member name after `ms_ClassId_` reproduces the stored value. The fully qualified owner hash matches 410 times. The exceptions are `rage::fwEntity` (`0x9423CDDB`), `rage::fwExtensibleBase` (`0x87F50B35`) and `rage::ptfxScriptInfo` (`0x77FDC2C0`). In all three cases it is the unqualified spelling that reproduces the dword.

For example, `?ms_ClassId_CVehicle@CVehicle@@0VatHashValue@rage@@A` has RVA `0x01EFE038`, preferred VA `0x141EFE038`, PE raw offset `0x01EFB438` and stored value `0xF820AAA9`. In VI, this gives a candidate name for the numeric value. Confirm the address and role independently through VI type-test functions, constructors, callers or equivalent class-metadata references before labeling it. A matching immediate alone cannot establish an owner or a complete runtime class layout.

The exporter reads the MSF 7 directory and DBI symbol-record index, then asks Microsoft DIA to independently resolve each listed address as both a public and typed data symbol. It uses `loadAndValidateDataFromPdb` with the PE's own CodeView GUID and age. This avoids expensive whole-PDB DIA searches and handles the original PDB's multi-block directory map.

```powershell
python tools/ida/export_reference_class_ids.py "C:/Game Dumps/GTA5/pdb/game_win64_master.exe" "C:/Game Dumps/GTA5/pdb/game_win64_master.pdb"
```

Use `--vs` to select a Visual Studio installation with x64 clang-cl and the DIA SDK. The exporter builds its helper in a temporary directory. The TSV contains reference-game addresses only. The PDB, executable and IDBs are read-only inputs.
