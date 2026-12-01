# Component notices

This source snapshot preserves the notices supplied with its upstream components.
It does not add a blanket license for the entire repository or claim ownership
of upstream source, original game content, trademarks or third-party components.

- `native/THIRD_PARTY.md` and `reference/THIRD_PARTY.md` retain the REDRIVER2 and
  PsyCross notices supplied upstream.
- Each tree retains `include/psyq/LICENSE-PsyCross` and `port/psycross/LICENSE`.
- Source-file copyright/license headers remain in place.
- Optional compiler-study reference files and emulator-comparison harnesses are
  omitted; neither is needed for the included build workflows.
- SDL2 and OpenAL Soft are fetched as pinned source dependencies when requested.
  Their own licenses remain applicable to fetched or built components.

No root blanket LICENSE file was present in the starting upstream snapshot.
Do not describe the whole tree as newly MIT-licensed or treat source availability
as a grant to relicense all components. No original Driver assets or BIOS images
are distributed here; each user supplies their own supported game files.
