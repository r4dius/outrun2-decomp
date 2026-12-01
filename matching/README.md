# Matching decompilation

C and C++ sources that the original compiler turns back into the exact bytes
of the game executable, function by function. Behaviour is identical by
construction once a function matches; platform changes are layered on top.

## Original toolchain

The PE Rich header of the Steam build lists:

| Tool | Build | Objects |
|---|---|---|
| C/C++ compiler (`cl` 13.10, Visual C++ .NET 2003) | 3077 | 231 C, 373 C++ |
| Same compiler with whole program optimisation (`/GL`) | 3077 | 93 C++ |
| Linker 7.10 (`/LTCG`) | 3077 | |
| MASM 7.10 | 3077 | 42 |
| Import libraries (Platform SDK, DirectX SDK) | 2067, 2179, 3077, 4035 | |
| Resource compiler | 3052 | 1 |

The game modules are compiled with `/O2 /Ob1 /GL /Gy` and linked with
`/LTCG`. Most of them add `/arch:SSE`; a few keep x87 float code
(`*_x87.cpp`). `/GS` is on (cookie at 0x735A00). The CRT is the static
multithreaded one (`libcmt.lib`).

Because of `/LTCG`, a function's code depends on the rest of the program:
the linker gives non-exported functions whose callers are all known a
register calling convention, and `/Ob1` inlines only functions declared
inline. All sources are therefore linked together, as in the original build.

## Layout

- `src/` sources, one file per module (`flags:` comment on the first line
  when a file does not use the default flags).
- `include/` shared declarations. `matching.h` holds `KEEP_FUNCTION` and
  `KEEP_METHOD`, which mark functions the game reaches through pointers so
  they keep the standard convention until the real tables are decompiled.
- `functions.csv` function boundaries and regions of the executable
  (addresses and sizes only).
- `symbols*.csv` names that cannot carry their address (vtables, special
  member functions). Functions and globals are otherwise named
  `FUN_xxxxxx` / `g_xxxxxx`, optionally followed by `_readableName`.
- `lib_matches.csv` CRT functions found unchanged in `libcmt.lib`.
- `PROGRESS.md` counts of matched functions and bytes.

`// NONMATCHING: reason` above a function marks a parked attempt.

## Tools

All tools are in `tools/matching` and run with Windows Python.

- `mtool.py diff [-f] [names]` builds everything and compares each function
  with the executable. Relocations are resolved through the symbol names:
  calls must reach the right function, globals the right address, float
  literals must hold the same value.
- `mtool.py show NAME` side by side listing.
- `mtool.py try NAME N` builds the `#if VARIANT == n` alternatives of a
  source and scores each one; `keepvariant.py FILE n` keeps one.
- `mtool.py asm VA...` compact listing of original functions.
- `mtool.py todo` next candidates, callees with register conventions first.
- `mtool.py report` writes `PROGRESS.md`.
- `libmatch.py LIB...` finds library functions.
- `gen_trivial.py`, `gen_dtors.py` write the one-instruction functions and
  the empty virtual destructors.

Paths come from `work/matching/config.json` or the environment:
`OR2_EXE` (unpacked Steam executable, read only), `OR2_VC71` (compiler
directory), `OBJDUMP`.

## Portable builds

The same sources are meant to build for every platform. The plan:

1. Calling convention and attribute keywords (`__stdcall`, `__fastcall`,
   `__declspec(align)`, `__declspec(dllimport)`) go through macros that
   expand to nothing outside the matching build; `KEEP_*` expand to nothing.
2. Win32, Direct3D 9, D3DX, DirectSound and DirectInput are called exactly
   as in the original. Other platforms link a shim library implementing the
   subset the game uses on top of the existing renderers, audio and input
   back ends; no shim code lives in the matched sources.
3. Globals named `g_xxxxxx` become ordinary variables. Their initial values
   come from the player's executable at start-up through the existing
   `exe_image` ranges, so no original bytes ship.
4. Structures shared with files or the executable image use fixed-size
   fields; pointer members stay in runtime-only structures so 64-bit targets
   keep the same file layouts. 32-bit ARM (Vita) needs no 128-bit types.
5. The matching build stays the reference: every platform build must keep
   compiling the unchanged matched functions, and differences go through
   the shim or explicit, reviewed `#if` blocks.
