# Driver — online-source Windows and PS1 verification

Verification completed 2026-12-01 08:41 UTC.

## Frozen source

- Repository: https://github.com/CipherForgex/Native-Windows-x64-port-DRIVER
- Commit: `aef1e39fa2736d9cf7ddb2707fea61868a55c1c3`
- [Browse the exact snapshot](https://github.com/CipherForgex/Native-Windows-x64-port-DRIVER/tree/aef1e39fa2736d9cf7ddb2707fea61868a55c1c3)
- All **1318 tracked files** were materialized directly from their Git objects and checked byte-for-byte against those objects.
- **Zero tracked source files changed during the builds.**
- Source and pinned SDL/OpenAL dependencies were obtained online. Compilation and testing ran on the owner's Windows PC, with the PS1 reference compiler running in WSL. This is **not a GitHub Actions build or third-party certification**.

## Original input

- Owner-specified archive: `Driver - You Are the Wheelman (USA) (v1.1).7z`
- Archive SHA-256: `8202c98ace58916826e1e95ee3e72ee7f98229f2d55e5848cf4fc16c99e801f9`
- Extracted disc SHA-256: `e01c8db5140c7594650d426d883445971e8160188271a4e0e756d05aacae486a`
- All six original executables passed the expected supported USA v1.1 SHA-1 checks.
- Original disc files, generated split data and rebuilt PS1 binaries are private inputs/outputs and are not included in this evidence package.

## PS1 reference result: 100% byte identity for six executable files

The reference was rebuilt freshly from the frozen GitHub source. Each complete output was compared directly with the corresponding file extracted from the specified archive.

| File | Bytes | Differing byte positions |
|---|---:|---:|
| `SLUS_008.42` | 555,008 | 0 |
| `FRONTEND.BIN` | 78,600 | 0 |
| `MCARD.BIN` | 50,312 | 0 |
| `CRED.BIN` | 79,992 | 0 |
| `IVIEW.BIN` | 17,120 | 0 |
| `NFMV.EXE` | 159,744 | 0 |

**Total: 940,776 bytes, zero differences.** All six SHA-1 and SHA-256 pairs agree. This covers the six executable files, not a reconstructed whole-disc image or the Windows executable.

## Native Windows result

- Fresh executable: `driver.exe` (unstripped development build, 48,377,608 bytes).
- SHA-256: `0f9364585316da4a002dc55c7bce8542810f064644dd207bc980d1567f4e5811`
- PE machine: **AMD64, `0x8664`**; optional header: **PE32+, `0x020b`**.
- **75 game compilation units** produced AMD64 COFF objects.
- **1,212 externally visible functions** defined by these game objects were found in executable sections of the linked image, with zero missing. This symbol count has a different scope from the PS1 decompilation's function count.
- **5/5 component tests passed**: address layout, RLE decompression, Windows saves, keyboard mapping and colour endpoints.
- Data/overlay startup validation passed. The short driving test exited normally and recorded changing positions and speeds.

## No PS1 CPU interpreter or BIOS-ROM dependency found

The audit follows the actual Windows target, compiler commands, game object headers, linker map, final symbols and representative x86-64 disassembly.

Windows startup calls the compiled game entry point. Legacy callback addresses resolve through a table of native C function pointers. Unknown callbacks abort; there is no fallback PS1 instruction interpreter. BIOS API calls are replaced with native C/library functions, and movie playback invokes the linked native movie player.

Original executable bytes are loaded into `pc_psxram` for data compatibility. The linked buffer is in **.bss**, a **non-executable** section, and the PE has NX compatibility enabled. The source review found no PS1 CPU fetch/decode/execute loop, dynamic recompilation engine or BIOS-ROM loader in the Windows target.

PsyCross and the PC layer still implement PlayStation-style graphics, maths, audio and file interfaces. Native compatibility code, mission-script interpretation and media decoding should not be confused with executing the original PS1 CPU instructions. This is an evidence-based source/link audit, not a formal proof of every possible runtime path.

## Published repository discrepancies

The frozen commit contains **55 fewer files than its published checksum manifest lists**, mainly verification reports and upload documentation. Of the present manifest entries, **646 match their recorded hashes**, **657 differ only by tested line-ending transformations**, and **14 differ beyond those transformations**. See `online-source-provenance.json` for the complete paths. The manifest therefore does **not** currently verify the entire published repository.

These discrepancies did not prevent the fresh reference and Windows builds above from passing. This report does not silently replace missing source files from an older local project. There was no published release executable or GitHub Actions run at the start of this verification, so no online Windows binary was available for a byte-for-byte comparison.

## What the Windows hash establishes

The SHA-256 identifies this exact executable, built from the stated source and recorded toolchain. It is not a claim that Windows x64 instructions equal PS1 MIPS instructions, that repeated builds are deterministic across environments, or that every mission, peripheral and disc revision behaves identically. Full gameplay and Android validation are outside this check.

## Evidence files

- `online-source-provenance.json`: commit, all source blob/SHA-256 identities, archive identity and published-manifest discrepancies.
- `ps1-reference-verification.json`: six original/rebuilt hash pairs and direct byte comparisons.
- `windows-native-build-verification.json`: PE, toolchain/dependency, object/function linkage, tests and runtime results.
- `windows-build.log`, `windows-configure.log`, `reference-build.log`: build records.
- `windows-link.map`, `windows-defined-symbols.txt`: link evidence.
- `windows-pe-headers-and-imports.txt`, `windows-native-disassembly.txt`: architecture, DLL imports and compiled instructions.
- `runtime-check.log`, `data-validation.log`: fresh executable smoke test and data checks.

Local user-directory prefixes have been replaced with neutral workspace labels in shareable logs. Result lines, code symbols and diagnostic messages are retained. Checksums in `SHA256SUMS.txt` cover the files in this evidence package.
