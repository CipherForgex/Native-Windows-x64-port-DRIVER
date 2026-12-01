# Driver source upload

Publish the contents of this folder as the repository root. Keep README.md,
native/, reference/ and verification/ together and preserve their directory
structure. Use the repository name `driver` if available.

This package contains source, build instructions, component notices and
verification records. It contains no game disc image, extracted runtime data,
BIOS, save files, signing keys, compiled game executable or local Git history.

Keep .gitignore and .gitattributes, including when copying hidden files.
Do not add your private disc, orig/, pcdata/, compiled output or local saves.
Each player must supply their own supported Driver USA v1.1 disc data.

Read LICENSE-NOTICE.md and preserve all component copyright and license notices.
This snapshot does not grant a new blanket license over upstream components.

The 100% byte-match claim applies to the six PS1 reference executables.
Windows x64 and Android ARM64 use different native machine instructions.
See README.md for the build instructions and tested scope.

Use SHA256SUMS.txt to verify the files in this snapshot. It records the content
before any subsequent repository edits or Git line-ending conversion.
