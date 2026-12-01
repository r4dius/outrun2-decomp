# Build from the repo root: python -m PyInstaller --noconfirm tools/arcade/map_viewer.spec
from pathlib import Path
import re

root = Path(SPECPATH).resolve().parents[1]
arcade = root / 'tools' / 'arcade'
a = Analysis(
    [str(arcade / 'map_viewer.py')],
    pathex=[str(arcade)],
    binaries=[],
    datas=[(str(root / 'src/enhancements/arcade_model_table.inc'), '.'),
           (str(arcade / 'arcade_model_keep_pc.txt'), '.'),
           (str(arcade / 'arcade_model_pc_objects.txt'), '.')],
    hiddenimports=['OpenGL.platform.win32', 'OpenGL.arrays.numpymodule', 'PIL.DdsImagePlugin'],
    hookspath=[], hooksconfig={}, runtime_hooks=[],
    excludes=['PyQt5', 'matplotlib', 'scipy', 'pandas', 'IPython', 'pytest', 'tkinter'],
    noarchive=False, optimize=0,
)
# Qt uses Windows' ICU ABI. Do not bundle an unrelated copy found on the
# developer's PATH (e.g. Poppler's versioned ICU), which can break Qt startup.
a.binaries = [x for x in a.binaries if x[0].lower() != 'icuuc.dll'
              and not re.fullmatch(r'icudt\d+\.dll', x[0].lower())]
pyz = PYZ(a.pure)
exe = EXE(pyz, a.scripts, a.binaries, a.datas, [], name='OutRun-Course-Viewer',
          debug=False, bootloader_ignore_signals=False, strip=False, upx=True,
          upx_exclude=[], runtime_tmpdir=None, console=False,
          disable_windowed_traceback=False, argv_emulation=False,
          target_arch=None, codesign_identity=None, entitlements_file=None)
