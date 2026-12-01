# Project menu font

`outrun.ttf` is the supplied OutRun font, derived from Roboto and distributed
under the accompanying OFL.txt. `symbols.png` contains the eleven supplied
symbol drawings; `symbols.json` records their font slots. They are retained
independently of generated maps so rebuilding cannot replace them with bitmap
fallbacks or with a plain letter X.

Run `python tools/menu-layout-editor/build_menu_font.py` after updating these
sources. It produces the alpha atlas, natural TTF advances and pair adjustments,
and the embedded data used by all native renderers. Ordinary letters share one
size and baseline. SP/DEL/END share a smaller size. Horizontal packing offsets
are compensated while drawing, preserving the original TTF bearings. The atlas
has an extra logical pixel below each original cell for descenders; it does not
move or individually resize ordinary glyphs.

The supplied symbols replace the upper heart and slots BE through C7, including
the final cross. No retail font pixels or executable metrics are embedded.
