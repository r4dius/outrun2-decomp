# In-race menu layout editor

Open `work/Menu-Layout-Editor.cmd`. The workbench opens in your browser and runs entirely on localhost. Python 3 with Pillow and the `menu_layout_preview` CMake target are required. It uses your own retail data; generated textures and previews remain under `work/menu-layout-editor/`.

The preview uses the game's native window, font, animated row, arrow and slider renderers, with the project's custom controller artwork. Platform proposals read option values and units from the shared game menu model; the output refresh field controls display-dependent choices. Renderer profiles describe capabilities without probing console hardware. Configuration entries are rebinding actions and show no invented controller assignments. The separate Menu lettering editor covers annotated frontend sprite text.

The reviewed Platform settings proposal is compiled into the game through `assets/enhancements/menu-layouts/` and `src/enhancements/menu_profiles_generated.hpp`. All platform layouts derive from the saved PS5 seed; desktop renderer options remain desktop-only. Save still keeps drafts in the editor and does not update game source automatically. To explicitly integrate a reviewed revision, run `python tools/menu-layout-editor/export_runtime.py --collect --seed <saved-ps5-layout.json>`. The separate Direct pause proposal remains a draft.

Select **Direct pause proposal**, or open `/?proposal=pause&platform=ps5`, to test the eight-category organization directly in Pause. Display is merged into Graphics, Tweaks includes JP CLARISSA, and the entries are ordered by purpose. Each platform has an independent editable draft named `layout-direct-pause-<platform>.json`. Existing platform drafts remain separate. The root fits all eleven entries; row/font geometry is retained. Browser transitions remain enabled and clip content above the footer.

Transitions animates navigation between menu sizes and positions over 160 ms without resizing glyphs. The browser toggle can disable it and follows the system's reduced-motion preference. The added in-game resize animation remains disabled. Switch proposals have no handheld GPU clock row; the port defaults to 384 MHz handheld.

## Frontend lettering

Open Menu lettering editor in the header, or `/lettering` on the same local server. Select an authored menu layer, then select text in the list or canvas. Complete game menu is the default view when a captured context exists. Each layer has its own real game capture with that layer's editable SPRANI labels omitted. The helper replays only those labels using the captured frame, layer and matrix. Cars, panels, scenery and other menu layers stay in the background, preserving their occlusion order. Click another layer's ordinary text to select it in the same captured screen. Draft edits preview on the selected layer and its dynamic widgets; other layers retain their captured appearance. Show original artwork displays the complete original reference capture without overlaying replacement text.

Game context selects another captured use of the same layer. Its animation frame is locked to the capture, so a stable selection is never replaced with an arbitrary transition frame. Isolated authored layer remains available for animation inspection; layers without a captured context explicitly identify that limitation. The transmission layer defaults to its stable AUTOMATIC pose at frame 25 in isolated mode.

Each annotated text has editable content, X/Y, height, horizontal scale, RGB color, alignment and alignment-area width, line spacing, letter spacing and extra word spacing. X and Y are absolute coordinates on the 640 × 480 game canvas: zero means its left or top edge. For left alignment, the visible text ink starts at that X/Y, without a source-image origin or hidden glyph padding. Center/right alignment applies within the alignment area starting there. Lettering size changes retain this screen origin. Each visible occurrence has its own position, including repeated words within one scene. Reused source text shares its font styling.

Extra word spacing is an additive gap for spaces only; zero retains the integrated font's natural space width. Reset restores the immutable integrated baseline per field, per occurrence or globally, with Undo/Redo. Original artwork and New lettering are comparison views of the same draft. The original image is preloaded; toggling uses decoded images already in memory, without invoking the native renderer, and returning to New always displays the draft values. The browser retains edits locally across reloads. Resolution sets the actual canvas pixel size; Fit is display zoom only.

Showroom money owned and Showroom item price are dynamic text widgets. Complete showroom contexts expose them by name in the text list. Their sample text comes from the captured value, while their baseline geometry and colors come from the native widget definitions in `lettering_widgets.json`. Sample edits preview the lettering; the game value remains dynamic when its styling is integrated later. They support the same position, size, color, alignment and spacing controls as image labels.

Save writes `work/menu-layout-editor/lettering-layout.json`. Export downloads a portable `menu-lettering-layout.json`, guarded by the immutable label baseline hash. `coordinateSystem: screen-640x480` and `positions` identify absolute screen positions by captured pose, label and occurrence. `edits` retains shared font styling. Older drafts with relative X/Y in `edits` remain readable and keep their existing displacement; the inspector presents the resolved screen position. New position edits go into `positions` and never replace source texture crop coordinates.

The tool does not apply edits to the game. Integrating a screen position requires the corresponding captured scene transform and its inverse to recover a local translation; adding the source crop origin to a screen X/Y is incorrect. Shared font styling still maps to `sprite_labels.json` and `build_sprite_labels.py`; keep the source crop unchanged. Dynamic option names/values and footer layout remain in the Pause / options layout editor.

Follow-up: add a second font for the distinct original lettering styles. Only one replacement font is integrated for now; no substitute font is selected automatically.

## Editing

- Choose a menu in the left column, or use Navigate menus with Up/Down, Enter and Escape. Left/Right changes preview values only.
- Select Window, Rows (backgrounds), Option names, Option values, Value gauges, Dialog message or Footer. Gauges are the volume/sensitivity artwork, not scrolling controls. Edit numeric fields on the right, or drag a component. Selecting Rows and dragging a row moves its background and contents together; Alt-drag does the same from another component. The corner handle resizes the selected component.
- Every property has Reset (the shipped game layout in the selected scope) and, for family/menu exceptions, Inherit (remove the exception). Reset also restores the original subordinate exceptions for that property. Restore original layout resets all geometry, text edits and ordering; Ctrl+Z can undo it.
- Menu entries lists every row. Edit its name and value choices (one choice per line), use Move up/Move down to reorder it, or reset its text/order independently. Entries retain their original navigation target after a rename or reorder. Text/order changes belong to that menu and are included in Save/Export.
- Window top padding and Rows Y are two controls for the same row origin. Height always sets the bottom edge. Fit height to rows uses the current organized row list, spacing, padding and message text. It adjusts the height once and does not change Auto height after moving options. Enable that checkbox separately for the selected scope to resize affected menus after an option moves. Setting Height manually disables this behavior in that scope. Minimum rows still reserves empty rows, and Visible rows still caps the visible list. Older automatic geometry flags remain readable as explicit heights.
- Center horizontally / Center vertically are one-shot editor buttons. They write ordinary X/Y values and export no centering rules. Window centering uses the canvas; row centering uses the white content area and retains the current height. Older drafts with centering flags are flattened into explicit positions when loaded.
- Row properties apply to every row in the menu. Names and values have independent baselines and scales.
- Footer uses the integrated TTF and its actual visible ink bounds. Text to icon gap (both sides) sets the same distance on the left and right; leave both Text adjustment fields at zero for symmetry. Icon positions, icon size, text scale and vertical positions remain independently editable. The default icon box is 28 units, matching the game. Old drafts retain their extra text offsets when loaded.
- Dialog message has independent Width and Height in authored units. Width controls native text wrapping; Height clips message glyphs to that area in the offline preview. Zero uses the original window bounds. Scale X/Y still controls glyph size. Dragging the message corner changes its area rather than its font scale. These preview bounds do not alter the game's text renderer.
- Apply changes to All menus, This menu family, or Only this menu. Editing a shared field clears subordinate exceptions for that field within the selected scope, so manual Height also affects menus with original height exceptions. Use Inherit to remove an exception.
- Use this layout for all menus copies the current effective layout into shared defaults and clears existing exceptions. You can then add an exception for Custom View or another screen.
- Visible rows limits the list independently of the box height. The native up/down arrows indicate hidden entries. Navigate with Up/Down; no classic scroll bar is used.
- Preview resolution is the actual canvas size. At 100% one preview pixel equals one screen pixel. Large previews scroll; Fit is a separate display zoom and never changes the exported canvas size.
- Background images remain in the browser and are not exported. Show original displays the initial menu without discarding edits; Show edited returns to the draft. Original overlay blends both layouts. Save PNG exports the actual preview resolution without editor guides.
- Ctrl+Z undoes layout edits. Preview choice changes are not game configuration changes.

## Saving and applying

Save writes `work/menu-layout-editor/layout.json`. It is restored when the workbench reopens. Export layout downloads `pause-menu-layout.json`; Import layout loads that file. Browser edits are also retained locally until reset.

The exported schema contains shared defaults, menu-family properties and individual menu exceptions, in 640x480 authored menu units. At 720p one unit is 1.5 pixels, at 1080p 2.25 pixels, at 4K 4.5 pixels. It is a reviewable layout specification for subsequent integration into the game's shared menu code; the game does not automatically apply it yet.

## Settings organization mockup

Choose **Settings mockup** in Menu version, or open `/?mockup=settings`. This is a separate editable proposal, not the game's current menu hierarchy. Pause contains Return to game, Retry, Settings and Quit. Settings has nine peer categories: Gameplay, Controls, Display, Graphics, Audio, Interface, Online, Tweaks and Fixes. Camera controls belong to Gameplay; Custom View is its additional editor. No timer remains in Tweaks.

Settings uses the original single-list navigation: select a category row to open its ordinary options window. Escape returns to Settings, then Pause; Custom View returns to Gameplay. Long lists use the native up/down scrolling arrows. There is no category rail beside the options.

The mockup has its own browser draft, `work/menu-layout-editor/layout-settings-mockup.json` save file and `settings-mockup-layout.json` export. Current game drafts are preserved. Show baseline compares against the initial proposal without discarding edits. Integration into the game is a separate step after reviewing the proposal.

Optional `content[menu]` entries hold `order` (a permutation of original row indices), `rows[index]` text overrides (`label`, `choices`), and an optional confirmation `body`. All editable labels use native font 9, including Pause; controller icons remain image assets. The added Enhancements row remains part of the port. The unedited pause preview is checked against an independent invocation of the actual in-game initializer/list renderer, including quad coordinates, texture coordinates and colors. Exit game is the native message/answer dialog, separate from Quit race.

## Platform settings proposal

Open `/?proposal=settings&platform=ps5`, or select **Platform settings proposal**. Select a platform to review its option inventory in the native menu preview. Windows, Linux, macOS, PS5, PS4, Switch docked/handheld, Vita, the optimized Vita build and Xbox each have an independent draft. Conditional renderer, device and output capabilities are identified in the inspector; sample choices do not certify support on a specific machine. Existing main-menu-only restrictions remain part of integration.

Select **Menu entries**, choose an option, then **Move option to menu** to regroup it. Move up/down, names and geometry remain editable; values come from the game model. Every supported option must appear once, and each category retains at least one option. Changes invalidate the platform approval. **Approve platform** saves its review status; Save/Export retain the organization and layout under `work/menu-layout-editor/layout-platform-settings-<platform>.json`. Saving does not currently export anything to game source. Existing current-game and Settings mockup drafts remain separate.

The current baseline follows the user's saved PS5 organization, labels and geometry, preserved in `work/menu-layout-editor/ps5-settings-source.json`. Platform-specific rows and value choices remain adapted to each target. Consoles omit all upscaling and frame-generation rows. Vibration is one selector, Off followed by 10% through 100%, wherever vibration is available. Original drafts are retained in `before-platform-rebase.json` for restoring the pre-adaptation state.

## Building and paths

From a configured enhancement-enabled desktop CMake build:

```powershell
cmake --build work/arcade-report/lasv-dev-build --config Release --target menu_layout_preview
python tools/menu-layout-editor/server.py
```

The server accepts `--data`, `--exe-data`, `--preview-exe` and `--port` overrides for another checkout or owned data location. Defaults resolve relative to the repository. The native preview is an offline utility; it does not start, control or replace the game executable.

`python tools/menu-layout-editor/capture_menu_contexts.py` refreshes the complete menu backgrounds after building the development Windows executable. It uses the fixed gameplay test executable under the shared capture lock, restores its options and saves, and refuses to run while the game is already open. The development-only context flag records visible sprite instances. A discovery pass with background scene `0xffffffff` finds all annotated SPRANI scenes; subsequent per-scene captures remove only the selected layer and the showroom's dynamic widgets. `game-contexts/catalog.json` records exact poses, source frames and hashes. Restart the editor server after refreshing contexts. `--reuse` rebuilds the catalog from existing capture intermediates; `--reuse-discovery` resumes per-layer captures from existing discovery poses. Replaced generated campaigns are moved to the external cleanup folder with restore records.

The experimental font is disabled by default in distributed builds. This offline helper enables it explicitly; development captures opt in with `OR2_HOST_CUSTOM_MENU_FONT=1`. Neither editor drafts nor context capture flags enable it in a release.

Run `python tools/menu-layout-editor/verify_lettering.py` against the local server to exercise all authored layers and captured contexts, word spacing, dynamic widget movement, exact geometry resets and browser controls. Browser checks use the locally installed Playwright package and Chrome; review images are written under `work/menu-layout-editor/lettering-qa/`.

## Font comparison export

The game and this editor now use `assets/enhancements/fonts/outrun.ttf` and the eleven project-authored symbols, with natural TTF advances instead of the retail widths. Rebuild with `build_menu_font.py`, then rebuild the native preview and game. Restart the editor server after replacing its helper. This does not modify saved menu layouts.

To import only the digits from an updated root `outrun.ttf`, run `python tools/menu-layout-editor/update_font_digits.py`, then rebuild the font as above. This copies the ten digit outlines and advances while preserving every other integrated glyph and the supplied symbol artwork.

`python tools/menu-layout-editor/export_integrated_font.py` exports the current runtime atlas at x8, a separated editable map, and a padding guide under `work/menu-layout-editor/font-integration/`. White is the advance area; magenta is the pen, orange is the next pen, cyan is the common baseline, and red is the native sampling limit. The CSV gives exact fractional advances and left/right padding in x8 pixels. These exports use the integrated metrics and preserve the supplied symbols; they do not use the original game's character widths. Ordinary glyph padding changes belong in the TTF; inspection maps are not loaded as textures.

The following older exporter is for comparing against the original font; its reference widths are deliberately the original game's widths, not the integrated font's metrics.

`python tools/menu-layout-editor/export_font_comparison.py --font <owned-font.ttf>` exports font 9 from owned game data at native size, an exact nearest-neighbor x4 copy, and the TTF with one global font size, base origin and baseline. No glyph is scaled independently or moved vertically. Minimal horizontal corrections keep actual antialiased ink inside its slot. The automatic global size is bounded by the original H height and the cell space needed for all accents and descenders. `font9_mapping.py` classifies every native slot, including relocated brackets, currencies, typographic quotes, copyright/trademark symbols, accented letters and repeated glyphs. Unavailable pictograms and command badges retain native pixels; `character-map.csv` and `character-map.md` identify them. The labeled comparison uses natural TTF spacing. When all glyphs fit the cell height, `outrun-ttf-game.png` is exported as transparent white RGBA in the original texture orientation. Explicit placement may put descenders below the cell; then only comparison sheets are exported, with the full overhang visible in the separated guide. Integrating a runtime texture requires the new glyph advances/bearings in `details.json`; the original metrics would crop some new letters. Outputs stay in `work/menu-layout-editor/font-export/`; the supplied TTF is read only.

Add `--scale 8` for matching 4096x2048 original/TTF sheets. In the `-grid.png` inspection images, white marks each character's original reference advance (ink width plus spacing, before pair kerning), starting at its pen position. White widths vary per character; the space uses the native 0.3-cell advance. Both sheets use the same original widths, so new ink outside the existing advance is visible over the blue background rather than cropped. A one-original-pixel gutter separates texture slots (8 pixels at x8). Canvas sizes and slot positions match for Photoshop layer comparison. The clean images retain the original atlas coordinates; the separated guides are inspection sheets, not runtime textures.

Use `--pixel-size`, `--origin-x` and `--baseline` to preserve a previous global size and apply explicit placement in output pixels instead of fitting again after a font edit. For example, `--scale 8 --pixel-size 112 --origin-x -1 --baseline 112` moves the previous origin 10/baseline 106 left by 11 pixels and down by 6 pixels. Negative glyph bearings remain visible in the inspection sheet's gutters; the guides do not clip or resize individual letters.

The SP, DEL and END command badges use the supplied TTF letters as complete text labels. They share one smaller font size and baseline chosen to fit their original badge areas. This explicit small-label exception does not change the size or vertical placement of ordinary characters.

To import the six edited emoji cells from the older inspection sheet without overwriting that authored input, run `python tools/menu-layout-editor/import_font_symbols.py work/menu-layout-editor/font-export/outrun-ttf-x8-grid.png`, then `build_menu_font.py`. The other authored symbols and the TTF outlines remain unchanged. `--slots` accepts explicit registered symbol byte values when importing other edited symbols.

## Complete lettering comparison

`capture_font_menus.py` captures frontend navigation with one fixed Windows executable, restoring options and saves afterward. Its development-only original-font flag selects the original texture and metrics together before prefetch starts. `build_font_comparison.py` adds the native option windows and the authored frontend scenes, then writes `work/menu-font-comparison/index.html`. This local page supports a wipe, side-by-side views, original/updated views and actual pixel size. Game captures and component previews are explicitly separated; overlay scenes are not described as complete gameplay runs. Inspection scenes and their decoded pixels are generated locally from owned game files and are not public assets.

The reviewed image-label table in `sprite_labels.json` covers complete ordinary lettering regions. `build_sprite_labels.py` generates its sorted runtime index; partial crops and decorative artwork retain their authored images. The licence card's baked lettering is handled separately because it is part of its background texture. Original image transforms, tint and transparency still belong to each animated sprite.

`python tools/menu-layout-editor/export_bitmap_font.py` reconstructs `game-font-editable.ttf` from the native export, ready for a standard font editor. It requires `fonttools`, `pillow` and `potracer`. Potrace fits smooth Bezier contours; cubic paths are converted to editable TrueType quadratic curves. The original coordinate system, margins, advances, baseline and pair kerning are retained without per-character resizing. Use 17 px for native size or 68 px for x4. Unmapped symbols occupy private-use code points. This approximates the original bitmap's shapes; the lost original vector curves cannot be recovered exactly.

- Scrollbar is a single box containing the up/down list indicators. X/Y move both ends together relative to the row group; Width scales both arrow icons, and Height sets their full span. Height 0 follows the visible list. The corner handle resizes the entire box. Both ends are temporarily visible while editing it. Cached per-arrow drafts migrate automatically.

- The platform and direct-pause proposals use the volume gauge artwork for Controls sensitivity, with eleven values (0-10), centered at 5 by default. Existing gauge positions migrate to retain their visible left edge. The compiled menu uses the same eleven values. Steering response interpolates the existing nine input presets, retaining the original endpoints and exact midpoint; legacy license data remains within its original range. The optional `steering_sensitivity` key persists the extra precision through the resolved application settings path.

- Value gauges X/Y show the visible artwork origin relative to the row, using bounds measured from the owned native sprite frame. The blue guide and resize handle use the same bounds. Scaling retains the visible top-left corner. Saved native anchor coordinates remain compatible; existing gauge placement does not change on load.
