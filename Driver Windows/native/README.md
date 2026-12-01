# Driver native Android and Windows x64 source - BYOR

This directory contains the ARM64 Android and Windows x64 development ports.
Start with [BUILD_ANDROID_BYOR.md](BUILD_ANDROID_BYOR.md) or
[BUILD_WINDOWS_BYOR.md](BUILD_WINDOWS_BYOR.md). Supply your own
supported US Rev 1 game copy; original game assets, disc images, original
executables, BIOS ROMs, SDK/toolchain binaries, signing keys and APKs are absent.

The separate `../reference` tree contains the completed matching reference
source. The reference's 100% result is distinct from native runtime validation.
This tree preserves the existing Android implementation; it was not replaced
with unported MIPS-reference source.

Required upstream and third-party license notices are retained. The optional
emulator-based comparison helpers, non-built compiler research and developer
history notes are omitted. No new blanket license is asserted over the source.
