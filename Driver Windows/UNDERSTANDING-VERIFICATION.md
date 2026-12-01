# What the verification means

Think of each file as a long sequence of numbered bytes. A byte is one value
from 0 to 255. A byte-for-byte comparison checks that every value, in every
position, is the same and that neither file has extra bytes at the end.

## Reading the WinMerge window

The left side contains files extracted from the original game. The right side
contains the rebuilt reference files. **Identical** means their contents match.
The comparison used **Binary** mode; it was not a date-only, size-only or text
comparison that ignores whitespace. Both sides were opened read-only.

| File | Game component |
|---|---|
| `SLUS_008.42` | Main executable |
| `FRONTEND.BIN` | Frontend and menus |
| `MCARD.BIN` | Memory-card code |
| `CRED.BIN` | Credits |
| `IVIEW.BIN` | Image viewer |
| `NFMV.EXE` | Video player |

All six rows were Identical. File dates can differ because one set was rebuilt
recently; the content result is what matters. Double-clicking a file may display
hexadecimal byte values such as 00, 3C and FF. You do not need to interpret each
number to understand an Identical result.

## What the hashes add

SHA-1 and SHA-256 are fingerprints calculated from the complete contents.
Changing a file changes its fingerprint. This report includes both fingerprints
for each original/rebuilt pair and also performs the direct byte comparison.
The verifier was tested with a deliberately changed byte and correctly failed.

## Why there are two source directories

The PlayStation reference build and the Android application target different
processors. `reference/` uses the original-style compiler to reconstruct the
PlayStation binaries. `native/` compiles the game and platform replacements into
ARM64 instructions for Android. An Android APK cannot have the same machine-code
bytes as the original MIPS executable.

The 100% figure covers the counted reference game functions. It is not a claim
that all SDK code was rewritten, every routine is ordinary portable C, or every
Android gameplay path has been tested. FAKEMATCH is the project's label for an
exact match that needs compiler hints; it does not mean the comparison was faked.
The full build, the direct verifier and WinMerge provide the actual checks.

The native Android runtime requires no BIOS or PlayStation CPU interpreter.
Users must provide their own supported game copy for the data and build inputs.
