# games/progressive-solitaire: HANDOFF (2026-12-23)

Progressive Klondike Solitaire, SFASOL 1.03 (`SFASOL.DLL`, Soft Arts, May 1998), for all four hosts, from one set of C
sources in `src/`.

**Status: all four byte-identical** (`cmp -s` exit 0), after deleting `dos/build`, `dos/ref`, `nt/obj`, `nt/out`,
`nt/ref` and `nt/.wine`, and compared with fresh extractions of the archives.

| Built file | Host | Archive | Size | SHA-256, built and released |
|---|---|---|---|---|
| `dos/build/wg3/SFASOL.DLL` | Worldgroup 3 DOS | `DOS [5081a2]` | 57,348 | `d97886599e7b518b140c8126394d1eb098ec22c04f1b7b42ca76f6cb0275ff42` |
| `dos/build/wg12/SFASOL.DLL` | Worldgroup 1/2 DOS | `DOS [d54b3b]` | 55,066 | `4a8bf37d4d892e19460549046affa6c7686a92b12355ae56681bfc27dcca4daf` |
| `dos/build/mbbs/SFASOL.DLL` | The Major BBS 6.25 | `DOS [49d76d]` | 45,722 | `cf38be2438746447b67bd95adfc9995f69fd7d88461c246f9e020d3e3b2ed674` |
| `nt/out/SFASOL.DLL` | Worldgroup NT | `NT` | 36,864 | `a0bcd82ed2cf07e759cb70d5496c0ce895e2cd56c04ecc994a6c48c33f0161e0` |

| | wg3 | wg12 | mbbs | nt |
|---|---|---|---|---|
| Segments / sections, all equal | 17 | 16 | 14 | 5 |
| Fixups, all equal | 1,594 | 1,606 | 1,277 | 870 |

    cd dos && python3 build.py [wg3] [wg12] [mbbs]   # clean rebuild and cmp (default: all three); exit 0 = identical
    cd nt  && python3 build.py                       # deletes ref/, obj/, out/, .wine/; rebuilds; exit 0 = identical
    python3 compare.py                               # in either folder: segment by segment, section by section
    python3 -B tools/fdiff.py                        # in either folder: function by function (dos: give the target)

Both `build.py` take the reference from the vendor's archive for every build and check its SHA-256. The DLLs are what
the linker wrote; nothing is patched. Do not run two NT builds at once: they share `nt/.wine` and stop its server.

## Sources

- `SFASOL.C` start, menu, commands; `SOLGAME.C` the cards, the board, the monthly jackpot; `SOLAGENT.C` the agent for
  the client program (not in the Major BBS version).
- The other 13 units are the vendor's common library, mostly shared with `sea-battle`, `video-poker` and `zorgon`;
  `AGENTLIB.C` is not in the Major BBS version.
- `HOST.H`: the sources use the Worldgroup 3 names; it maps them to the Btrieve routines of the older hosts.
- `SFASOLM.H` (message numbers) is generated from the archive's `SFASOL.MSG`.
- The sources are UTF-8; the builds give the compilers copies in code page 437.
- **Do not publish** `REGCHECK.C` (it has the vendor's hash constant), `ref/`, `build/`, `obj/` or `out/`.

## Toolchains

| | wg3 | wg12 | mbbs | nt |
|---|---|---|---|---|
| Compiler | Borland C++ 5.0 | 4.52 | 3.1 | BCC32 5.0 (Feb. 1996) |
| Linker | TLINK 7.1 | 7.00 | 5.1 | TLINK32 |
| Runs in | dosbox-staging | same | same | Wine, prefix `nt/.wine` |

- DOS options are those of the SDKs (`GCRULES.MAK`, `MAKDLL.CFG`), with `-g0` for the limit on warnings.
- NT: `-w- -c -3 -Od -k- -K -a4 -D_RTLDLL -DGCWINNT`. libfaketime holds 1998-05-04 10:55:46, the time in the PE header.
- `-d` (merge equal strings): everywhere in wg12 and mbbs, only in the library units in wg3 and nt.
- **Not original: the Worldgroup 3 DOS start-up object.** Galacticomm's is lost, so wg3 links the reconstruction from
  `research/dos-gsbl-wg3/src96/c0wgdll.asm`, as the other wg3 rebuilds do. It is runtime code, not game code, and the
  only assembler in the build; `build.py` checks its hashes. The other three need nothing like it.

## What the bytes showed

- **`addcrd()` had an `INT` as its last argument** in the SDK of the NT version, as in the Worldgroup 3.00 headers. Our
  NT headers have a `GBOOL`, so `HOST.H` declares it again. It is the only such case here.
- The library is the version with plain `int`s, as in the `sea-battle` and `video-poker` NT rebuilds; `zorgon` has
  `INT16` there. `INT16` stays in the player's record, in `ROTATE.C`, `SHA.C`, `VSPR2.C` and parts of the agent.
- `find_user()` here goes on to the last match and then calls `set_other()`; in `video-poker` it stops at the first.
- `show_message()` is never called. Its `switch` with only a `default` is needed for the Major BBS version.
- `SFASOL.C` has a 4-byte variable that nothing uses; we call it `prgfile`.
- Version text: The Major BBS version has "1.03" in the DLL; the others look it up in the .MDF file.

## Defects of the original, kept

- `sol_mcurou()` returns without `dfaRstBlk()` and `rstmbk()` when it cannot open a report.
- `send_topten()` gives the client the prize of the next place for a player without wins, and reads one element past
  `winner[]` if that happens at place 10.

## Limits

- The match proves code and data, not names, comments or layout. Names are ours, except the exported one, those of the
  message file and those in the DLL's strings.
- None of the DLLs was run on a BBS.
- `src/` has no assembler, `#pragma` or byte tables. The only row of hex numbers is the published SHA-1 start values.
- Nothing outside this folder was changed, no archive was modified, nothing was committed.
