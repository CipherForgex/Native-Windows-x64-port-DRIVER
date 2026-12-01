# Native ARM64 Android build: bring your own game

This is the source of the existing development port. It targets `arm64-v8a`
and Android API 28+. Game code is compiled to ARM64 and uses native platform,
graphics/maths and audio replacements. It does not run a PS1 CPU interpreter
and does not require a BIOS ROM. Original executable/overlay files supply data
and pointer-fixup information; their MIPS instructions are not executed.

No disc image, extracted game content, original executable/overlay, BIOS, APK,
SDK, downloaded dependency or signing key is shipped. Required third-party
source remains, including PsyCross's small MIT-licensed utility debug font.

The `../reference` tree has the completed reference-matching source. That
100% result is not a claim that every Android gameplay path has been tested.
This native tree preserves the existing Android development implementation.

## Requirements

- Python 3.12, Git, CMake 3.22+, Ninja, JDK 17+.
- Android SDK platform 35 and build-tools 35.0.0.
- Android NDK 28.2.13676358; other versions need separate validation.
- Your own Driver US Rev 1 / USA v1.1, SLUS-008.42, raw MODE2/2352 BIN/CUE.
- `ANDROID_SDK_ROOT` and `JAVA_HOME` set to your installations.
- Optionally `ANDROID_NDK_HOME` to select the NDK explicitly.

SDK discovery supports Windows, Linux and macOS layouts. The original native
build used Windows. The export's portability changes do not establish a full
APK rebuild on every host. Run commands from this `native` directory. Use
`python3` if that is your host's Python 3 command.

## Supply your own data and fetch source dependencies

```sh
python -m pip install "splat64[mips]==0.50.1" "spimdisasm==1.43.0" "pyelftools==0.33"
python port/android/fetch_deps.py
python port/pc/pc_extract.py /path/to/your/driver1.cue pcdata
python port/android/prepare_byor.py pcdata
```

`fetch_deps.py` obtains only pinned SDL2 and OpenAL Soft source repositories.
It refuses to overwrite a changed or differently pinned dependency checkout.
`prepare_byor.py` verifies all six original SHA-1 values before generating
private Splat output under ignored `port/android/build/split/`. It downloads no
game content. Raw XA/STR sound/video stays in your private `pcdata` tree.

## Compile the objects, then generate private linker inputs

PowerShell example:

```powershell
$ndk = Join-Path $env:ANDROID_SDK_ROOT 'ndk/28.2.13676358'
cmake -S port/android -B port/android/build/cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DCMAKE_BUILD_TYPE=Debug
cmake --build port/android/build/cmake --target d1_game_objects d1_platform_objects d1_boot_objects d1_psycross -j 2
python port/android/generate_link.py
cmake --build port/android/build/cmake --target driver d1_port_tests d1_rle_tests -j 2
python port/android/package_apk.py
```

For a POSIX shell, use this first line; the remaining commands are the same:

```sh
ndk="$ANDROID_SDK_ROOT/ndk/28.2.13676358"
```

If using a different CMake output directory, set `D1_ANDROID_BUILD` to its
absolute path for generation and packaging. The first object build is
necessary: `generate_link.py` reads the objects and your generated game data to
create symbol/address fixups. Building `driver` before generation should fail.

The APK is `port/android/build/apk/Driver-Native-Android-dev.apk`. Packaging
includes code/native libraries only, not game data. The script generates a
local debug signing key under the ignored build directory. Never publish that
key. A store release needs separate signing and release review.

## Install and supply the private runtime data

The development app reads its private `files/pcdata` directory. Example:

```sh
adb install -r port/android/build/apk/Driver-Native-Android-dev.apk
adb push pcdata /data/local/tmp/driver-byordata
adb shell run-as com.lumenstone.driverport mkdir -p files
adb shell run-as com.lumenstone.driverport cp -R /data/local/tmp/driver-byordata files/pcdata
adb shell am start -n com.lumenstone.driverport/.DriverActivity
```

Use a fresh private `pcdata` destination to avoid nesting an existing copy.
These commands are a deployment example, not automatic device actions.

## Source checks

```sh
python port/android/check_game.py
python port/android/audit_calls.py
python port/android/audit_layouts.py
```

`d1_port_tests` and `d1_rle_tests` are ARM64 test executables; run them on an
appropriate Android device, not directly on a desktop. See the release audit
for checks actually performed on this exported snapshot.

## Publishing boundaries

Keep `pcdata/`, `orig/`, `.disc/`, `asm/`, `asm_fn/`, `build/`,
`port/android/build/`, `port/android/deps/`, `port/android/tools/`, APKs,
keystores and SDK downloads out of Git. Ignore rules cover those locations.
Preserve `THIRD_PARTY.md`, `include/psyq/LICENSE-PsyCross`, and
`port/psycross/LICENSE`. No new blanket license is asserted over upstream code.

Optional emulator-based `tools/pc/compare/` diagnostics, non-built
`pilot/gccsrc/` compiler references, and developer-history notes were omitted.
Historical upstream port notes can mention omitted tools; they are not Android
build requirements.
