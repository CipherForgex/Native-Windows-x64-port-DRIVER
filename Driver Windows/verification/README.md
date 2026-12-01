# Verification

Open [the report](Driver-Byte-Verification.pdf) for the results and scope.
Open [WinMerge's comparison report](evidence/WinMerge-Binary-Comparison.html)
for its six **Identical** rows. Machine-local directory prefixes in that report
are redacted; results and timestamps are unchanged.

The direct comparison checked 940,776 bytes in each complete input set and
found zero differing positions. SHA-1 and SHA-256 agree for all six pairs.
The counted game-code result is 1,259/1,259 functions and 501,420/501,420 bytes.

## Repeat the check

With Python 3.8+ and your own original and rebuilt files, from the `driver` root:

```sh
python verification/evidence/verify_binaries.py --original-dir reference/orig --rebuilt-dir reference/build --json my-verification.json --text my-verification.txt
```

Exit 0 means all six complete files match and have the expected reference
SHA-1. Exit 1 means a mismatch; exit 2 means an input error. The tool was tested
with a changed byte, a missing input and identical input paths. See
`evidence/verifier-tests.json`.

## Build the supplied source

The full source is included in `../reference/`; no patch is needed. Follow
[LOCAL_MATCHING.md](../reference/LOCAL_MATCHING.md). Its explicit source lists
avoid relying on a Git index when building an extracted ZIP. Exact dependency
versions from the recorded environment are in `evidence/python-requirements.txt`
and `evidence/source-state.json`.

`source-state.json` records the build source before public documentation cleanup.
The reference export manifest identifies every shipped source file and the few
packaging-only changes. Native export compilation checks are recorded separately
in `evidence/native-export-validation.json`.

## What this proves

The rebuilt reference files match the originals byte for byte. The count excludes
Sony SDK/library routines and separately identifies original handwritten
assembly and compiler-hinted FAKEMATCH functions. It does not mean original source
was recovered or every Android gameplay path has been validated.

WinMerge was run on Windows in binary mode, without saved comparison preferences,
with both sides read-only. Its exit code was 0, and all six rows were Identical.
The runnable comparison script and WinMerge agree.

These are project verification records, not a third-party certificate. No game
binary, BIOS, APK, disc image, extracted media or signing key is supplied.
