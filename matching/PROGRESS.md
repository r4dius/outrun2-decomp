# Matching progress

Functions whose recompiled bytes equal the EXE (relocations resolved through the symbol map),
plus library functions found byte-identical in the original static libraries (lib_matches.csv).
The copy protection entry points are excluded from every count.

| Region | Functions matched | Bytes matched |
|---|---|---|
| crt | 327 / 874 (37.41 %) | 47277 / 83122 (56.88 %) |
| demonware | 1 / 1379 (0.07 %) | 6 / 228470 (0.00 %) |
| dxerr | 0 / 14 (0.00 %) | 0 / 76890 (0.00 %) |
| game | 2371 / 4837 (49.02 %) | 151816 / 1137663 (13.34 %) |
| vorbis | 0 / 151 (0.00 %) | 0 / 69414 (0.00 %) |
| zlib | 0 / 12 (0.00 %) | 0 / 9195 (0.00 %) |
| **Total** | 2699 / 7267 (37.14 %) | 199099 / 1604754 (12.41 %) |
