# PC / arcade course viewer

A viewer for Windows and macOS. It reads the player's files without modifying them.
In the application, choose the PC game folder (the one containing `Stage`) and the
arcade data folder (the one containing the `*_xmt.gz` files, or its parent folder),
then a course and "Load". The chosen paths are kept in the tool's local preferences.

- PC / Arcade buttons or keys 1 / 2: switch version without moving the view.
- Drag with the left button: rotate; wheel: zoom; drag with the right or middle
  button: pan; R: recentre.
- Tick categories and objects to show or hide them. The checkboxes are separate
  for the two versions: their indices can mean different things.
- Click a surface to see its object, material and texture; isolate it or export
  its texture as PNG. "Show all" removes the filter.
- Surfaces carry their node and mesh. "Centre on this element", "Isolate this
  node" and the search `cs_cs:3:82` find a precise surface. The LASV buttons frame
  the tunnel or the floating roof.
- Back faces are culled as each material asks; the "Show back faces" checkbox
  lets you examine them. The former always-double-sided view hid the floating
  roof behind the back of its facade.

The view shows the static models of the course and its environment. Nodes, their
matrices and the first-LOD meshes are read. External object placements, visibility
lists, animations, collisions and texture packs are not reproduced. An object
visible here is therefore not necessarily drawn that way during a race; the texture
shown comes from the model file, not from a replacement pack. The 3D views are an
identification tool, not proof of in-game rendering. The main courses are supported;
the `_R` and other variants are left out.

### First C2C checkpoint

Select **C2C: Sunny Beach → Palm Beach** to inspect the first Coast 2 Coast
race. The viewer assembles Sunny Beach, the left connector, and `PALM_T`
using the in-game placement of all three. **Focus Palm Beach seam**
returns to the checkpoint. The connector road and environment have
separate visibility checkboxes. The Arcade view keeps the PC geometry of
`PALM_T`, as the port does for this variant. The viewer displays static
geometry, including the connector that the race renderer can hide.

On macOS, `python tools/arcade/build_map_viewer_macos_zip.py` creates
`work/arcade-viewer/OutRun-Course-Viewer-macOS.zip`. After extracting it, open the
`.command` launcher; it creates a local Python environment and installs the
dependencies on first launch. Python 3.10 or later and an Internet connection are
needed the first time. The package contains no game data and is not a signed `.app`
application. The launcher uses the Mac's native Python, on Apple Silicon as on Intel.

To rebuild the Windows executable, in an isolated Python environment:

```
python -m pip install -r tools/arcade/requirements-map-viewer.txt
python -m PyInstaller --noconfirm --distpath work/arcade-viewer --workpath work/arcade-viewer-build tools/arcade/map_viewer.spec
```

The build must not bundle an ICU DLL from another program: Qt uses the Windows one.
The executable requires Windows 10/11 and OpenGL 3.3.
Integration test (it creates a temporary off-screen window, does not start the game
and does not modify saves):

```
python tools/arcade/test_map_viewer.py <pc-folder> <arcade-folder>
```
