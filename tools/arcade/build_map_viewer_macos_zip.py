"""Package the source-based macOS viewer without game assets or local dependencies."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parents[2]
arcade = root / 'tools' / 'arcade'
destination = root / 'work' / 'arcade-viewer' / 'OutRun-Course-Viewer-macOS.zip'
files = ['map_viewer.py', 'map_viewer_data.py', 'arcade_model.py', 'arcade_model_table.py',
         'arcade_common.py', 'extract_3d.py', 'pmt_obj.py', 'arcade_model_keep_pc.txt',
         'arcade_model_pc_objects.txt', 'test_map_viewer.py']
readme = '''OutRun course viewer - macOS

1. Extract the ZIP into a folder you can write to.
2. Open "Start Viewer.command". On first launch, Python 3.10+ and an Internet
   connection are needed to install the dependencies into the viewer's folder
   (.venv). No game file is modified.
3. Choose the PC game folder containing Stage, then the arcade folder containing
   the *_xmt.gz files. Choose LASV and click Load.

If macOS blocks the unsigned file, you can also open Terminal, type sh followed by
a space, drag the .command file into the window and press Return. Do not start it
directly from inside the ZIP.

Controls: left drag to rotate, right drag to pan, scroll/wheel to zoom, keys 1 and
2 to switch between PC and arcade. Click a surface to show its object, material
and texture. The "Las Vegas tunnel view" and "Marker: floating piece" buttons find
the area and the roof. The "Show back faces" checkbox also reveals the back of the
facades. Nodes and their matrices are read. The view loads the whole static
models: the game's visibility lists, external placements and animations are not
reproduced yet.

Select "C2C: Sunny Beach -> Palm Beach" to open the first Coast 2 Coast
checkpoint. "Focus Palm Beach seam" returns to the road join. The
connector road and environment have their own visibility checkboxes.

This package is meant for macOS and contains source code, not a signed .app
application. It contains neither the PC game nor the arcade data.
'''

destination.parent.mkdir(parents=True, exist_ok=True)
with ZipFile(destination, 'w', ZIP_DEFLATED, compresslevel=9) as archive:
    def write(name, contents, executable=False):
        info = ZipInfo('OutRun-Course-Viewer/' + name)
        info.create_system = 3
        info.external_attr = (0o100755 if executable else 0o100644) << 16
        info.compress_type = ZIP_DEFLATED
        archive.writestr(info, contents)

    for name in files:
        write(name, (arcade / name).read_bytes())
    write('arcade_model_table.inc', (root / 'src/enhancements/arcade_model_table.inc').read_bytes())
    write('Start Viewer.command', (arcade / 'map-viewer-macos.command').read_bytes().replace(b'\r\n', b'\n'), True)
    write('requirements.txt', b'numpy>=2.0\nPillow>=10.0\nPyOpenGL>=3.1.7\nPyQt6>=6.8\n')
    write('README.txt', readme.encode('utf-8'))
print(destination, destination.stat().st_size, 'bytes')
