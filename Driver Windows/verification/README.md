# Verification records

All reports in this directory are text files. No original game data, compiled
game binaries, screenshots or formatted binary documents are included.

- [PS1 byte-comparison summary](Driver-Byte-Verification.txt)
- [WinMerge comparison](evidence/WinMerge-Binary-Comparison.txt)
- [WinMerge comparison against fresh disc extraction](evidence/WinMerge-Disc-Comparison.txt)
- [Fresh build from the frozen public source](online-source/Driver-Windows-Verification.md)
- [Restoration inventory](restoration-inventory.json)
- [Windows menu update and PS1 reference recheck](windows-menu-update-2026-12-01.txt)

The historical evidence retains its original dates and scope. The online-source
records verify commit aef1e39fa2736d9cf7ddb2707fea61868a55c1c3 and report the missing
files and stale hashes observed at that commit. Those historical findings are
not assertions about the repaired repository state.

The top-level SHA256SUMS.txt covers the current committed files, excluding the
checksum file itself. The byte-match result applies to the six PS1 reference
executables; the native Windows executable uses x86-64 instructions.
