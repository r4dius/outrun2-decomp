# Isolating overlapping course geometry

These switches require a development host build. They do not change the normal
game or stored options. Reuse the fixed Windows gameplay executable, serialize
captures and preserve the player's saves/settings. Do not take over a live race.

## Distant Palm Beach facades: OutRun versus the first C2C race

The asset-option label alone is not a matched-geometry control. OutRun uses
`stage/palm/cs_cs_palm_pmt.sz` and its environment bank, which have entries in
the arcade conversion table. The first C2C route uses `PALM_T` after Sunny
Beach and the connector. Its course and environment files have no arcade model
conversion entries, so the loader keeps their PC geometry even with Arcade
Models selected. Course-geometry repairs can still apply to that PC variant.

Record the actual loaded file, model tag, section lists and placement before
comparing the two modes. This difference explains why the C2C observation does
not rule out an arcade-geometry defect; it does not prove which draw causes it.

For the distant-only defect, retain the moving far view where it occurs and a
near control view where it disappears. Compare the detailed building nodes,
proxy building nodes and environment bank first. Diagnose their actual submitted
draws, not only overlapping geometry visible in the offline viewer. Then isolate
the glass/reflection material separately from those alternatives. A skip rule
must match nonzero submissions in the affected frames before its result counts
as evidence. Compare depth write/compare/bias and the uploaded transforms for
the surviving surfaces. Keep geometry, LOD selection and reflection-plane tests
separate so a broad object omission cannot masquerade as a correction.

After identifying the contributing draws, validate with the skip switches off:
far-to-near movement, pause/resume, direct OutRun, C2C followed by OutRun, and the
original/extended visibility settings. Do not change a global glow, projection
or depth setting merely to hide this local symptom.

## Trace and isolation procedure

1. Reproduce with the actual asset mode, camera, section and draw distance. Capture
   consecutive moving frames, then the same location paused and resumed. A paused
   picture alone cannot validate a moving-scene defect.
2. Set `OR2_RENDER_DIAGNOSTICS` to a log file and `OR2_RENDER_STAGE` to the stage
   index (Palm Beach is 0). `OR2_PMT_MATCH=0xf:2:*:*:*` limits material snapshots
   to bank 15, object 2. Without a match rule all PMT submissions are eligible;
   snapshots are bounded, and the log reports dropped entries. Narrow the match
   if it overflows.
   `OR2_RENDER_FROM` and `OR2_RENDER_TO` restrict snapshots to host frame numbers;
   use them to avoid consuming the capture budget before reaching the defect.
3. The trace records the submitted object/node/material indices, opaque/blended
   pass, world/view/projection matrices and depth write/compare/bias state. The
   indices match the track viewer. GPU packet snapshots additionally check that
   uploaded matrices were not overwritten by a later draw.
4. Repeat the same run with `OR2_PMT_SKIP=0xf:2:*:55:*` to isolate that material's
   contribution. This is a diagnostic omission, not a proposed visual fix. A
   rule has five fields: `bank:object:node:material:pass`. Use `*` for any field,
   decimal or `0x` numbers, and `;` between rules. The shutdown log reports how
   many submissions matched, so a rule that selected nothing cannot validate a
   hypothesis.
5. Compare identical consecutive frames and the trace. If omitting the material
   removes the defect, inspect its planes and depth state. If omitting a proxy
   object removes it, compare its section schedule with the detailed object and
   environment banks. Do not permanently hide an entire object without checking
   its non-overlapping content and the other route/asset modes.
6. Validate the correction with the same executable and no skip rule. Cover
   distant/near views, movement/pause, the original and extended draw distances,
   and PC/Arcade models. Keep one current set of full-size comparison outputs.

The older `OR2_GOAL_DIAGNOSTICS` retains its targeted Cape Way/Palm Beach capture
windows. The general switches above select one arbitrary stage and capture its
material submissions instead. All filtering and tracing is opt-in.

## Palm window-backing depth

OutRun loads `stage/palm/cs_cs_palm_pmt.sz`, including its converted arcade
geometry. The first C2C route uses `PALM_T`, which retains PC geometry. These
are different object/material layouts, even with the same selected asset options.

The converted arcade course has 39 window-backing nodes in object 2, material
55. Many parallel facade/backing separations are only 0.14--0.43 world units.
The backing belongs behind the cutout facade. A negative depth offset wrongly
pulls reflection panels over the facade artwork, increasingly revealing blank
panels when its magnitude is raised. It must not be treated as a front decal.

Course Geometry adds a positive eight-step depth bias only to these backing
draws in both normal and sorted primitive submissions. It preserves screen-space
geometry and restores the prior depth bias immediately after each draw. PC,
PALM_T, other banks and the other materials sharing the vertex group retain
their authored depth states. No shader or pipeline-layout variant is added.
`OR2_PALM_REFLECTION_REFERENCE=1` disables this repair in development hosts for
same-executable before/after captures; normal play does not set this variable.
`OR2_PALM_FACADE_DEPTH_STEPS` overrides its signed step count for diagnosis:
zero is authored depth, negative values reproduce the incorrect front offset.

The environment city is bank `0x8a`, object 2, not bank `0x23`. Its nodes 0--6
duplicate the course's coarse city groups, while node 7 contains unique content.
In the investigated first-curve window (host frames 1850--1920), the actual
material trace contains neither these environment nodes nor course object 3.
Masking bank `0x8a:2` changes no visible city pixels there. Their existence in
the files alone does not establish simultaneous rendering in the reported view.

`test_palm_facade_depth <owned PC root> <owned arcade root>` with `OR2_EXE`
loads the actual banks and executes both flush paths. It inspects all 78
repaired backing draws, ordinary material states, bias restoration, disabled
fixes, and the unchanged PC/PALM_T cases. The separate visibility regression
checks the course's 32 coarse/detailed alternatives over all 591 sections.

## Missing checkpoint announcement

`450CC0` raises byte `84490C` in the race manager and `4B9630` consumes it to
start the original `2C00B2` Extend Time scene. NAVI's larger mapped block used
to shadow the manager's live byte. Overlaying that byte with the manager's
storage restores the existing scene and its authored flashing animation; the
separate split-time path needs no replacement graphic or new animation.

`test_hud_mission <owned game data>` checks the shared signal, single scene
creation, pause/display-only timing, and visible/hidden samples rendered from
the original retail animation. An optional second argument exports inspection
images to a local output directory.

The related announcement audit checks the other cross-owner inputs separately:

- Split-time/stage-clear/finish bits are read from the live `RaceManagerState`
  block (`7D3650..7D39FF`), including `7D39F0` and `7D387C`.
- Score notifications (`8444C8` slots and `8447DC` scores) use NAVI's storage
  through `native_race_hud_map_heart`, also explicitly mapped by the score
  dispatcher in OutRun. The regression invokes the actual stage-bonus producer
  and checks that both its score and its queued bonus message reach the HUD.
- Heart Attack request/result words share the same NAVI blocks between HUD,
  traffic and the race-end result mapping. The C2C lost-score test invokes the
  actual counter and checks its broken-heart sprite allocation.
- Race-end services `4B8E20` / `4B8E30` change the live HUD/score visibility
  flags. The `TIME OVER` GAD handle (`836650`) also shares the same storage in
  the result and HUD owners. These boundaries are exercised by the regression.

No additional disconnected signal was found in those paths. This is a scoped
owner/notification audit, not a claim that every screen in every game mode has
been played through. A global writer census alone cannot detect this defect:
both copies can have valid writers while the producer and consumer still refer
to different storage. Cross-owner producer/consumer tests are required.
