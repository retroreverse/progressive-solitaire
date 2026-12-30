# Progressive Klondike Solitaire (`SFASOL.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Progressive Klondike Solitaire |
| **DLL / Binary ID(s)** | `SFASOL.DLL` |
| **Version(s)** | 1.03 (4 hosts) |
| **DOS Platform** | Yes (BC++ 5.0 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32) |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | Whole-DLL Exact |
| **Humanization** | Full |
| **Source Unification** | Already unified single `src/` with `#ifdef` (DOS + NT) |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

- **DOS→NT uppercase type macros / search-and-replace artifacts:** Uses `CHAR, INT, LONG, SHORT, UCHAR, UINT, ULONG, USHORT` (often from lazy DOS 16-bit `int`/`long` → NT Win32 search-and-replace porting).
- **Preserved original bugs / `(sic)` quirks:**
  - `ROTATE.C`: /* The 16-bit version of rotr32(). (sic) The top bit is set with the 32-bit constant, so it is lost: the routine only shifts. */
  - `ROTATE.C`: /* The 16-bit version of rotl32(). (sic) The test uses the 32-bit constant, so it is never true: the routine only shifts. */
  - `SHA.C`: /* Adds count bytes to a digest. Whole blocks of 64 bytes are hashed at once; what is left waits in the block. (sic) A second call would wri
  - `SHA.C`: /* (sic) the block, not the hash, is swapped back */
  - `SOLAGENT.C`: /* (sic) the prize of the next place */
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Sources:*
    - None of the DLLs was run on a BBS.
    - `src/` has no assembler, `#pragma` or byte tables. The only row of hex numbers is the published SHA-1 start values.
    - Nothing outside this folder was changed, no archive was modified, nothing was committed.

