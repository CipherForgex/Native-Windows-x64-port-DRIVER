# Native Windows x64 build

The Windows target compiles the game to x86-64 machine code and uses SDL2,
OpenAL Soft and PsyCross for platform services. It does not execute the original
MIPS instructions, contain a PS1 CPU interpreter, require WSL, or load a Sony
BIOS. Original executable and overlay files are still required as private data
inputs. `D1_ADDRESS32` preserves the original data layouts on the 64-bit host.

The byte-identical reference build is a separate target. A Windows PE executable
cannot be byte-identical to the original PlayStation executable.

## Supported data

Use your own US Rev 1 / USA v1.1 disc (`SLUS-00842`) as a raw MODE2/2352 BIN/CUE.
UK/PAL and other revisions have not been validated. A plain 2048-byte ISO does
not contain the raw audio/video sectors expected by this extractor.

From this `native` source directory:

```powershell
python -m pip install "splat64[mips]==0.50.1" "spimdisasm==1.43.0" "pyelftools==0.33"
python port/android/fetch_deps.py
python port/pc/pc_extract.py "C:/path/to/Driver.cue" pcdata
python port/android/prepare_byor.py pcdata
```

The shared dependency/data preparation scripts do not require an Android SDK.
They fetch pinned open-source libraries and validate all six original binary
hashes. Extracted assets and generated inputs stay local and must not be uploaded.

## Build tools

The tested toolchain is LLVM-MinGW `20261117-ucrt-x86_64` (Clang 23.1.6), GNU PE
binutils from w64devkit 2.11.0, CMake 3.31.6 and Ninja 1.13.2. Use the official
LLVM-MinGW and w64devkit release archives. Python 3.12+ and Git are also needed.
The GNU linker is required for section-relative original-address aliases;
replacing it with the default LLVM linker is not supported by this build script.

Example paths below should be changed to your own extracted tool directories:

```powershell
python port/windows/build.py `
  --cmake "C:/Tools/cmake/bin/cmake.exe" `
  --ninja "C:/Tools/ninja/ninja.exe" `
  --toolchain "C:/Tools/llvm-mingw-20261117-ucrt-x86_64" `
  --binutils "C:/Tools/w64devkit/bin" `
  --deps "port/android/deps" `
  --split "port/android/build/split"
```

This compiles the game and platform objects, obtains exact object sizes from
DWARF information in the Windows objects, generates private callback/data
fixups, and links `port/windows/build/driver.exe`. The default is a development
build with debug information. Do not remove debug information before generating
the linker inputs.

## Run

Keep these runtime DLLs alongside `driver.exe`:

- `SDL2d.dll`, from `port/windows/build/deps/SDL/`.
- `libc++.dll` and `libunwind.dll`, from the LLVM-MinGW `bin/` directory.

Put your private `pcdata` directory beside the executable, or specify it:

```powershell
$env:D1_DATA = (Resolve-Path pcdata).Path
./port/windows/build/driver.exe
```

The first run shows the original copyright screen before proceeding. Saves
are stored as `card1.mcd` in the current working directory. Use a writable
directory. The optional `--skip-intro` argument skips movies for testing.

| Keyboard | Driving | Menus |
|---|---|---|
| W / Up | Accelerate | Up |
| S / Down | Brake / reverse | Down |
| A / Left, D / Right | Steer | Left / right |
| Enter | Pause | Confirm |
| Backspace | — | Back |
| Esc | Pause | Back (resume in pause menu) |
| Space | Handbrake | — |
| Left Shift | Burnout | — |
| C / X / V / Z | Cross / Square / Circle / Triangle | Original face buttons |
| Q / E | L1 / R1 | L1 / R1 |
| R / F | L2 / R2 | L2 / R2 |
| Tab | Select | Select |
| Alt+Enter | Toggle fullscreen | Toggle fullscreen |

Options > View Controls displays the Windows keyboard guide. These driving
labels assume the game's default controller configuration.

SDL game-controller support is included. Keyboard/controller gameplay settings
can differ if the original game's control configuration is changed.

## Verification

```powershell
./port/windows/build/driver.exe --validate-data (Resolve-Path pcdata).Path
ctest --test-dir port/windows/build --output-on-failure
```

The component tests exercise 64-bit address translation and layout, translated
RLE decompression, and Windows save-file replacement/directory layout. Passing
these tests is not a claim that every mission and peripheral has been tested.

Keep the original licenses and notices when sharing source or runtime packages.
SDL and OpenAL dependency source is pinned by `port/android/fetch_deps.py`.
