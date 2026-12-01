# OutRun 2006: Coast 2 Coast on PS4 (homebrew, experimental)

A homebrew title built with the OpenOrbis PS4 toolchain. It installs and runs
no exploit; it needs a homebrew environment that installs fake packages and
gives FTP access (GoldHEN, for example).

The title draws with the shared Vulkan renderer over Mesa's RADV driver for
the PS4 GPU (from the orbis-sdk bundle) and presents through VideoOut.
`OR2_PS4_VULKAN=OFF bash tools/build_ps4.sh` builds the reference CPU renderer
instead (menus only, not full-speed races).

## What you need

- Your own OutRun 2006: Coast 2 Coast installation (Steam version), with its
  original `OR2006C2C.EXE`. At first launch the title extracts the supported
  PECompact build in memory, checks the ranges used by the game and saves
  `OR2006C2C.cache` in the game folder. No executable code from the PC file
  is run. Other editions are rejected.
- `OutRun2006-PS4.pkg` (made by the build, below).

Nothing from the original game is included in the package: the port reads
your own files.

## Install

1. Install `OutRun2006-PS4.pkg` with your homebrew environment's package
   installer.
2. Copy your Steam game folder's contents, unchanged, by FTP to
   `/data/OutRun2006/pc`. Optional: your arcade files in
   `/data/OutRun2006/arcade`.
3. Start the game. The first launch prepares `cache/OR2006C2C.cache`.

## The title folder

Everything is in one folder. A package install mounts the title read-only at
`/app0`, so the title uses `/data/OutRun2006` (a PS4 homebrew's own folder in
`/data`, as `/data/GoldHEN`); a folder install uses its own `/app0`. In it:

- at the root, what the game writes: `options.ini`, `savegame/`,
  `outrun2006.log` (only with OPTIONS > SETTINGS > LOG FILE on) and
  `crash.txt` (after a crash);
- `pc/`: the Steam game, unchanged (only read);
- `arcade/`: the player's arcade files (optional);
- `cache/`: what the port prepares: `OR2006C2C.cache`, the Vulkan pipeline
  cache and RADV's shader cache.

Older installs keep working: when `pc/` holds no game, the Steam game at the
root is used, then `assets/game` inside the folder; an older `SaveGame/` is
taken over once. Nothing is overwritten.

## Controls

- Cross: confirm; Circle: back.
- D-pad: navigate; left stick: steering.
- R2 / L2: analogue accelerator / brake.
- R1 / L1: shift up / down.
- Options: Start / pause.
- Touch pad: performance overlay.
- L1 + R1 + Options: quit.

## Credits

Inspired and using tweaks by [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks)
by emoose. See `THIRD_PARTY_NOTICES.md` at the repository root.

OutRun is a trademark of Sega. This project is not affiliated with or
endorsed by Sega or Sumo Digital.

## Building

In Ubuntu WSL:

```sh
bash tools/setup_ps4_sdk.sh
bash tools/build_ps4.sh
```

`setup_ps4_sdk.sh` downloads the pinned orbis-sdk bundle (OpenOrbis v0.5.4,
orbis-compat, the PS4 RADV driver) and cross-builds zlib 1.3.1, libogg 1.3.5, libvorbis 1.3.7 and a Bink-only FFmpeg
7.1.1 into `~/.local/share/outrun-ps4` (`OR2_PS4_TOOL_ROOT`). The PS4 code is
part of the single code base: `ps4/source` is the platform layer (DualShock 4,
folders, log) under the PS5 port's application (`ps5/source`). Output:
`work/deliver/ps4/OutRun2006-PS4.pkg` and `eboot.bin`; build files stay in
`work/ps4`.
