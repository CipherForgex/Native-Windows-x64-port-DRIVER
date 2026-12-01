# Driver (1999) — 100% Matching Decompilation & Native Android / PC Port

A **100.00% byte-matched reference decompilation** of Driver: You Are the Wheelman (1999), PlayStation US Rev 1 / USA v1.1 (`SLUS-008.42`): **1,259 / 1,259 counted game functions** and **501,420 / 501,420 counted game-code bytes**.

Includes native **64-bit ARM (`arm64-v8a`) Android** and **Windows x64 development ports**, using SDL2, OpenAL Soft and PsyCross. The Windows port has been tested in Miami Take A Ride, including acceleration, steering and pause/resume. This is not a claim that every mission or peripheral has been tested.

- **Native execution / no BIOS required:** Android game code runs as ARM64 instructions and Windows game code as x86-64 instructions, without a PlayStation CPU interpreter or BIOS ROM. Native platform, graphics/maths and audio replacements are included.
- **100% byte-matched reference build:** The main executable and five additional binaries (`FRONTEND.BIN`, `MCARD.BIN`, `CRED.BIN`, `IVIEW.BIN`, `NFMV.EXE`) rebuild byte-identically to the supported originals.
- **32-bit game addresses on a 64-bit host:** `D1_ADDRESS32` represents original game addresses and translates them to native host pointers, including mapped game memory, scratchpad and overlay data. It preserves the game's address layouts; it is not a CPU interpreter.
- **Strictly BYOR (Bring Your Own ROM/Disc):** No original Driver disc images, executables, levels, textures, audio or movies are included. Supply your own supported game copy.

## What the matching percentage covers

The total covers counted game functions, not Sony SDK/library routines. The main-game count includes **719 clean C matches, 56 original handwritten-assembly routines and 24 FAKEMATCH functions**. FAKEMATCH means exact output requiring disclosed compiler hints, not a failed comparison. This is not a claim that every routine is portable C or that the original source was recovered.

All six complete reference binaries were compared directly: **940,776 bytes per input set, zero differing positions**. SHA-1 and SHA-256 fingerprints agree. WinMerge 2.16.60.2 in Binary mode independently reported all six files **Identical**, with exit code 0.

## Repository layout

The latest native update corrects a Windows x64 argument mismatch that could
crash the Cheats screen. See the [menu update and reference recheck](verification/windows-menu-update-2026-12-01.txt)
for the tested scope and current executable hash. The PS1 reference is unchanged.

| Directory | Contents |
|---|---|
| `native/` | ARM64 Android and Windows x64 development source, build helpers and tests |
| `reference/` | Complete matching reference source and reproduction instructions |
| `verification/` | Report, hashes, comparison script and recorded build checks |

## Quick start on Windows: prepare your own game data

Use Python 3.12 for the documented Android workflow. Supply the supported US Rev 1 disc as a raw **MODE2/2352 BIN/CUE** image. A plain 2048-byte ISO is not a substitute for the raw-sector audio/video data expected by this extractor.

From the repository root:

```powershell
cd native
python port/pc/pc_extract.py "C:/path/to/your/Driver.cue" pcdata
```

This produces `pcdata/`, including `DISC.LBA`, `SLUS_008.42`, overlays and the game's private runtime assets. The output stays local and is ignored by Git. Do not upload it.

## Building for Android (`arm64-v8a`)

Follow [native/BUILD_ANDROID_BYOR.md](native/BUILD_ANDROID_BYOR.md) for the complete sequence:

1. Install the documented Android SDK, NDK, JDK, CMake, Ninja and Python requirements.
2. Fetch the pinned SDL2/OpenAL source dependencies with `fetch_deps.py`.
3. Supply your own game data and validate it with `prepare_byor.py`.
4. Compile the objects, generate the private address/fixup inputs, link and package with `package_apk.py`.
5. Install your locally built APK and copy your private game data to the app's data directory.

The APK contains native code, not the game assets. Its local debug signing key must remain private.

Before the Windows additions, the clean exported source passed a fresh NDK configuration and compilation of **all 75 game translation units to ELF64 AArch64**. Two component-test executables also compiled and linked. The complete exported APK has not been rebuilt or tested on-device during this packaging pass; full Android gameplay validation remains separate from reference matching.

## Native Windows x64

Follow [native/BUILD_WINDOWS_BYOR.md](native/BUILD_WINDOWS_BYOR.md) to build
`driver.exe` with LLVM-MinGW and GNU PE binutils. The port runs directly on
Windows without WSL, a Sony BIOS, or a PS1 CPU interpreter. Supply your own
validated US Rev 1 data; UK/PAL compatibility has not been established.

Driving: **W/S** accelerate/brake, **A/D** steer (or use the arrow keys),
**Space** handbrake, **Left Shift** burnout, and **Esc** pause/resume.
Menus: **WASD/arrows** navigate, **Enter** confirms, **Backspace** goes back.
Options > View Controls displays the Windows keyboard guide.
Alt+Enter toggles fullscreen. These labels assume the default game control setup.

Windows validation covers the AMD64 PE executable, startup data and overlay
fixups, address-layout tests, RLE decompression, save-file replacement,
HUD colour interpolation, and a scripted Miami drive with steering and
pause/resume. A native port's machine code is different from the PlayStation
reference bytes; the 100% matching result applies only to the reference build.

The latest [direct reference recheck](verification/evidence/reference-current-build.txt)
compared all six current reference outputs with the originals: **940,776 bytes,
zero differing positions**, with matching SHA-1 and SHA-256 fingerprints.

The older `port/CMakeLists.txt` remains the upstream 32-bit Linux build route.
Use `port/windows/` for the Windows x64 target.

## Reproduce the reference binaries

Use Linux or WSL Ubuntu and follow [reference/LOCAL_MATCHING.md](reference/LOCAL_MATCHING.md). That guide lists the six required originals and their exact hashes, toolchain setup, generated inputs and complete build commands. Its explicit source lists also work from an extracted ZIP without relying on a populated Git index.

To compare an existing reference build, run from the repository root:

```sh
python verification/evidence/verify_binaries.py --original-dir reference/orig --rebuilt-dir reference/build
```

Exit 0 means all six files match and have the expected reference SHA-1 values. SHA-256 is calculated for both sides too. Exit 1 means a mismatch; exit 2 means an input error.

## Credits & attribution

- **Upstream decompilation:** [olink9/driver1-decomp](https://github.com/olink9/driver1-decomp).
- **PsyCross platform compatibility components:** [OpenDriver2/PsyCross](https://github.com/OpenDriver2/PsyCross).
- **Related source and engine research:** [OpenDriver2/REDRIVER2](https://github.com/OpenDriver2/REDRIVER2).

Preserve the notices in each tree's `THIRD_PARTY.md`, `include/psyq/LICENSE-PsyCross` and `port/psycross/LICENSE`. Required third-party source includes a small utility debug font; no original Driver artwork/media is supplied.

## Distribution and notices

This is a fan project for reverse-engineering research and game preservation. It does not distribute original Driver game files or BIOS images. Each user supplies their own supported game copy.

Keep `orig/`, `pcdata/`, disc images, generated assembly/data, downloaded tools, build outputs, APKs and signing keys out of Git. The supplied ignore rules cover these paths.

No blanket root license was present in the upstream snapshot, and this package does not grant a new license over all upstream source, game content or third-party components. See [LICENSE-NOTICE.md](LICENSE-NOTICE.md). This project does not claim publisher endorsement.

## Direct disc-image recheck

The six reference executables were freshly extracted from the original USA v1.1
BIN/CUE image and compared with the current PS1 rebuild using WinMerge in Binary
mode: **6 Identical, exit code 0**. An independent direct comparison examined
**940,776 bytes with zero differences**. This verifies the six executable files
inside the disc, not an entire rebuilt disc image or the native Windows executable.

## Text verification reports

See [the verification index](verification/README.md) for direct byte comparisons,
plain-text WinMerge results, and the fresh native Windows build audit from the
frozen public source. The records include hashes, build logs, linker evidence
and the tested scope. All verification reports are provided as text.

The current SHA256SUMS.txt records the bytes of the committed files. Downloaded
source should use LF line endings; local editors can change file hashes if they
convert line endings. Historical export manifests retain their original scope
and do not replace the current repository checksum list.
