# Arcade textures and models

The PC version's 3D textures (stages, cars, characters, bonus objects) are often half or a quarter
of the size of the same pictures in the arcade version, OutRun 2 SP SDX (Sega Lindbergh). The
port can use the arcade ones: Enhancements > Graphics > TEXTURES (`arcade_textures` in
options.ini), Arcade by default.

No Sega data is in this repository or in a build. You use your own copy of the arcade game.

## In the game

Copy the arcade data folder (`or2g/disk0/Jennifer/data`, the `*_xmt.gz` files) into a folder
named `arcade` next to options.ini. Keeping its parent folders also works (`arcade/or2g/disk0/Jennifer/data`).
The game reads the textures from those files while it loads, through
`src/enhancements/arcade_texture_table.inc`: for each PC texture (its XXH32 hash and size), the arcade
file, the texture index in it and its row order. HD packs in `textures/load` still come first.

There are two tables: `arcade_texture_table.inc` (`--far sharp`, the default: distant scenery takes
the largest copy of its picture, often the arcade's course copy; PC, PS5, Xbox, Mac) and
`arcade_texture_table_far.inc` (`--far arcade`: distant scenery takes the arcade's own distant copy,
as the cabinet shows it, mostly the PC's size; Switch and Vita, less memory).
`arcade_exclude.txt` lists arcade textures checked by eye as another picture for a given PC texture.

A DDS pack made by `arcade_pack.py`, in `textures/arcade` next to options.ini, also works (for a
platform where the arcade files are too slow to read, for example).

## Making the table or a pack

Python 3 with Pillow and NumPy:

    python tools/arcade/make_arcade.py --pc "<PC game folder>" --arcade "<.../or2g/disk0/Jennifer/data>" \
        --work arcade-work --table src/enhancements/arcade_texture_table.inc --review

| Step | Script | What it does |
|---|---|---|
| 1 | `extract_3d.py` | the PC `*_pmt.sz` textures, named by hash and size |
| 2 | `arcade_match.py` | each PC texture against every arcade texture, any shape (the PC often keeps a picture squeezed to half its width or height; premultiplied RGBA): larger, same, smaller or none; the largest of the same pictures, then the one of the same model or stage |
| 3 | `arcade_verify.py` | the larger matches checked by luminance correlation (doubtful below 0.85; a flat picture only matches a flat one) |
| 4 | `arcade_alpha.py` | PC textures with no match because the transparency differs (DXT1 1-bit vs DXT5 soft edges), looked up in their own arcade file |
| 5 | `arcade_pack.py` | the DDS pack and, with `--table`, the game's table |

`arcade_accept.txt` takes a doubtful match checked by eye; `arcade_extra.txt` takes a given arcade
texture for a PC one (`quad`: the arcade keeps a quarter of the picture); `arcade_reject.txt` keeps
the PC's texture although a larger arcade one was found. `arcade_dirs.py` writes folders to check by eye:
`review/replaced` (PC left, arcade right, real size), `review/pc_kept`, `review/arcade_unused`.
`arcade_models.py <pc pmt stem>` compares a model's vertex and index counts between the two versions.

Cube maps (car reflections, water, glass): the arcade's six faces, each starting on 128 bytes, become
one DDS cube (`arcade_textures()` here, `arcade_xpr_dds` / `arcade_texture_dds` in the game).

## Arcade models

Enhancements > Graphics > MODELS (`arcade_models` in options.ini), Arcade by default (off on the
Vita): the game builds each PC `*_pmt.sz` (and the course section lists `cs_*_bin.sz`) from the
arcade `*_xmt.gz` of the same name while it loads (`src/enhancements/arcade_models.cpp`). The arcade
keeps the PC's model records in an Xbox layout: per object block offsets, vertex normals packed in
4 bytes (11:11:10), triangle lists and quad lists where the PC draws strips only; the converter
unpacks the normals and turns every range into a strip.

The game reaches models by index (placements, effects, car parts) and textures by index (car colours
swap the texture keyed by bank and index; texture animations), so `arcade_model_table.py` writes
`src/enhancements/arcade_model_table.inc` (indices only):
- `cs_*` course sections with their arcade section list: the arcade file as it is, its textures put
  in the PC's order (the arcade's section list names the arcade's objects);
- every other model: merged with the PC file, each PC object the arcade object at the same place
  (root node centre and radius within 2%), else the PC's own; each PC texture the arcade picture when
  it is the same (similarity 0.85, a cube only against a cube), else the PC's own.

    python tools/arcade/arcade_model_table.py                 # OR2_PC_GAME, OR2_ARCADE_DATA set
    python tools/arcade/arcade_models_all.py <out folder>     # every converted file, for the checks

| Script | What it does |
|---|---|
| `arcade_model.py` | the converter (`convert`, `convert_bin`); the game's C++ gives the same bytes |
| `arcade_model_table.py` | the model table |
| `arcade_models_all.py` | all files converted to a folder (lower-case PC paths) |
| `arcade_render.py` | a PC / arcade model side by side (flat-shaded) |
| `car_lighting_table.py` | the arcade's car lighting for the PC cars, built into the game (`src/enhancements/car_lighting_table.inc`: per PC car file the arcade colours and material records, checked byte for byte against `pc_lighting`), so CAR LIGHTING Arcade needs no arcade data with the PC models |

Checks: `test_enhancements` with `OR2_ARCADE_DATA` (the data folder), `OR2_ARCADE_MODELS` (the
`arcade_models_all.py` folder) and `OR2_PC_GAME` compares the game's conversion with the Python one,
file by file; with `OR2_ARCADE_PACK` (a `textures/arcade` pack) the textures.

Everything in the work folder is game data: keep it out of the repository.
