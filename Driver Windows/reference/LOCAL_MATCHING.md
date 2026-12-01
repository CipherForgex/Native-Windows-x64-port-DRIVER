# Reproduce the reference match

This source export rebuilds the original PlayStation US Rev 1 reference binaries. It is separate from the native ARM64 Android and Windows x64 applications in `../native/`. The reference compilation requires no BIOS and no PlayStation CPU emulator.

## Verified scope

The recorded result is 1,259 / 1,259 counted game functions and 501,420 / 501,420 counted game-code bytes. Six complete rebuilt files (940,776 bytes combined) were compared directly with the supplied originals, with zero differing bytes. Evidence is in `../verification/`.

The main-game count includes 719 clean C functions, 56 routines originally written in assembly, and 24 compiler-hinted `FAKEMATCH` functions. Sony SDK/library routines are outside the counted decompilation total and are regenerated from your own original files for the reference build. `FAKEMATCH` means exact output obtained with compiler hints; it does not mean the original source has been recovered. The final high-word projection is restricted to the reviewed MIPS32 reference compiler; native code uses ordinary C.

These results do not certify every native runtime path or make an ARM64 APK or Windows x64 executable byte-identical to a MIPS executable.

## Bring your own files

Use your own copy of Driver: You Are the Wheelman, US Rev 1 (SLUS-008.42). Copy these six files into a local `orig/` directory. Preserve the exact filename case. The directory is ignored by Git. Nothing in this export downloads the game or a BIOS.

| File | Disc location | Required SHA-1 |
|---|---|---|
| `SLUS_008.42` | Disc root | `94b44a84de2f9fa2dcaf120db2e7b3d74bc70d3d` |
| `FRONTEND.BIN` | `DRIVER/` | `62f9e054eccd83f0aa688b6e1b5aad5693f35849` |
| `MCARD.BIN` | `DRIVER/` | `d25d51e8bf2226168551f46da83b238f7a62754b` |
| `CRED.BIN` | `DRIVER/` | `ea5a8e516f3642789131882aa5a2d17edd09ad4d` |
| `IVIEW.BIN` | `DRIVER/` | `8ef018b016a0fd9679c87659ef16433fac2d26da` |
| `NFMV.EXE` | `DRIVER/NFMV/` | `45592283155ef3bcf04d64d68aa5b54d7dc87834` |

Game data, textures, levels, movies, music, original executables, and derived assembly/data are not included. Native Android gameplay also needs the separately extracted game data described in the native instructions; the six reference files alone are not the complete runtime assets.

## Build on Linux or WSL Ubuntu

Run these commands from this `reference/` directory. The recorded build used Ubuntu 24.04, Python 3.12, GNU Binutils 2.42 and the GCC 2.7.2 CDK reference compiler. `tools/setup.sh` fetches the compiler and build tools, not game files. It pins the maspsx commit used by the verified build. The setup script's Python package installation and compiler release URL are upstream fetches; compare tool versions with the evidence when reproducing the exact toolchain.

```sh
sudo apt-get update
sudo apt-get install -y git curl make python3 python3-venv binutils-mips-linux-gnu
sh tools/setup.sh
mkdir -p orig
# Place your own six files listed above in orig/ before continuing.

.venv/bin/python -m splat split fn.yaml
.venv/bin/python -m splat split slus_008.42.yaml

# Explicit source lists also work from a source ZIP without a Git index.
units() { printf '%s\n' "$@" | LC_ALL=C sort | tr '\n' ' '; }
main_units="$(units src/*.c src/*.s)"
make -j2 TU_FILES="$main_units"
.venv/bin/python tools/mainsyms.py

for name in frontend mcard cred iview nfmv fn_frontend fn_mcard fn_cred fn_iview fn_nfmv; do
    .venv/bin/python -m splat split "$name.yaml"
done
make -j2 overlays TU_FILES="$main_units" \
    frontend_TU="$(units src/frontend/*.c)" \
    mcard_TU="$(units src/mcard/*.c)" \
    cred_TU="$(units src/cred/*.c)" \
    iview_TU="$(units src/iview/*.c)" \
    nfmv_TU="$(units src/nfmv/*.c)"

sha1sum -c slus_008.42.sha1 frontend.sha1 mcard.sha1 cred.sha1 iview.sha1 nfmv.sha1
python3 ../verification/evidence/verify_binaries.py \
    --original-dir orig --rebuilt-dir build
```

The verifier returns exit code 0 only when all six files are identical and match the recorded reference SHA-1 values. It calculates SHA-256 for both sides too. It returns 1 on a mismatch and 2 on an input error. Retain your own logs for any new build.

## Export provenance and exclusions

This directory was reconstructed from upstream commit `e8d3aa93bffd312830580e074d7c0b2e5568264f` plus the completed local matching changes. This package contains the resulting full source snapshot; it does not require a separate source patch. `EXPORT-MANIFEST.json` records the exported files and their SHA-256 values. All retained matching C/assembly source, headers, build configuration and checkers are unchanged from that recorded matching source state; export-only documentation and ignore-file edits are listed separately.

The optional `tools/pc/compare/` emulator/BIOS comparison harness, `pilot/gccsrc/` compiler-heuristic study sources, and three historical development-instruction files are omitted. Neither is required to compile or verify these reference binaries. Historical upstream notes can still mention tests performed outside this export. No `.git` history, installed toolchains, original game data, generated split assembly, build outputs, private keys, APKs, or BIOS images are shipped.

Third-party notices and applicable source headers are retained. See `THIRD_PARTY.md`, `include/psyq/LICENSE-PsyCross`, `port/psycross/LICENSE`, and the root licence notice. The whole tree must not be described as newly MIT-licensed.

Optional historical workflow notes have been omitted from this export; see EXPORT-MANIFEST.json.
