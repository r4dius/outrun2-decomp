"""Manual integration smoke test: python test_map_viewer.py PC_GAME ARCADE_DATA."""
import sys
import tempfile
from pathlib import Path
import numpy as np
from PyQt6 import QtCore, QtGui, QtWidgets
from map_viewer import Window


def run(pc, arcade):
    fmt = QtGui.QSurfaceFormat()
    fmt.setVersion(*((4, 1) if sys.platform == 'darwin' else (3, 3)))
    fmt.setProfile(QtGui.QSurfaceFormat.OpenGLContextProfile.CoreProfile)
    fmt.setDepthBufferSize(24)
    QtGui.QSurfaceFormat.setDefaultFormat(fmt)
    app = QtWidgets.QApplication([])
    temporary = tempfile.TemporaryDirectory(prefix='outrun-viewer-test-')
    settings = QtCore.QSettings(str(Path(temporary.name) / 'settings.ini'), QtCore.QSettings.Format.IniFormat)
    window = Window(pc, arcade, 'LASV', settings)
    window.move(-3000, -3000)
    errors = []
    window.view.failed.disconnect()
    window.view.failed.connect(errors.append)
    window.error = errors.append
    window.show()
    window.load_models()

    def finish():
        try:
            assert not errors, errors
            assert window.view.models and set(window.view.models) == {'PC', 'Arcade'}
            # Las Vegas' Shell pillar is on the right of the tunnel approach
            # in the PC capture, looking along decreasing Z. The old X flip
            # put it on the left in the viewer.
            model = window.view.models['PC']
            centers = lambda b: b.vertices[:, :3].reshape(-1, 3, 3).mean(axis=1)
            signs = np.concatenate([centers(b) for b in model.batches if b.part == 'cs_cs' and b.texture == 41])
            signs = signs[(signs[:, 2] > -2250) & (signs[:, 2] < -2230)]
            road = np.concatenate([centers(b) for b in model.batches if b.part == 'cs_cs' and b.texture == 3])
            road = road[(road[:, 2] > -2250) & (road[:, 2] < -2230) & (road[:, 0] > -230) & (road[:, 0] < -90)]
            assert len(signs) and len(road) and signs[:, 0].mean() > road[:, 0].mean(), 'tunnel approach is mirrored'
            app.processEvents()
            pc_image = window.view.grabFramebuffer().convertToFormat(QtGui.QImage.Format.Format_RGBA8888)
            assert not pc_image.isNull()
            ptr = pc_image.bits(); ptr.setsize(pc_image.sizeInBytes())
            a = np.frombuffer(ptr, np.uint8).reshape(pc_image.height(), pc_image.bytesPerLine())[:, :pc_image.width()*4].copy()
            assert np.unique(a.reshape(-1, 4), axis=0).shape[0] > 25, 'image PC blank'
            matrix = tuple(window.view.matrix().data())
            window.select_side('Arcade')
            assert tuple(window.view.matrix().data()) == matrix
            app.processEvents()
            arcade_image = window.view.grabFramebuffer().convertToFormat(QtGui.QImage.Format.Format_RGBA8888)
            ptr = arcade_image.bits(); ptr.setsize(arcade_image.sizeInBytes())
            b = np.frombuffer(ptr, np.uint8).reshape(arcade_image.height(), arcade_image.bytesPerLine())[:, :arcade_image.width()*4].copy()
            assert np.count_nonzero(a != b) > 100, 'PC and arcade render identical'
            window.set_checks(False)
            assert not window.view.visible
            window.select_side('PC')
            assert len(window.view.visible) == 12, 'visibility leaked between unrelated object indices'
            window.select_side('Arcade')
            assert not window.view.visible, 'arcade visibility was not retained'
            window.set_checks(True)
            assert len(window.view.visible) == 12
            window.toggle_wire(True); app.processEvents(); window.toggle_wire(False)
            window.select_side('PC')
            # Find a visible surface by picking a grid around the centre.
            for y in range(window.view.height()//4, window.view.height()*3//4, 25):
                for x in range(window.view.width()//4, window.view.width()*3//4, 25):
                    window.view.pick(QtCore.QPointF(x, y))
                    if window.current and (window.current.part, window.current.texture) in window.view.models['PC'].images:
                        break
                if window.current and (window.current.part, window.current.texture) in window.view.models['PC'].images:
                    break
            assert window.current and (window.current.part, window.current.texture) in window.view.models['PC'].images, 'no selectable textured surface'
            assert 'material' in window.info.text().casefold()
            assert window.save_texture.isEnabled() and window.isolate_texture.isEnabled()
            assert window.preview.pixmap() and not window.preview.pixmap().isNull()
            image_path = Path(temporary.name) / 'texture.png'
            chooser = QtWidgets.QFileDialog.getSaveFileName
            try:
                QtWidgets.QFileDialog.getSaveFileName = lambda *args: (str(image_path), 'Image PNG (*.png)')
                window.export_texture()
            finally:
                QtWidgets.QFileDialog.getSaveFileName = chooser
            actual = QtGui.QImage(str(image_path)).convertToFormat(QtGui.QImage.Format.Format_RGBA8888)
            w, h, pixels = window.view.models['PC'].images[(window.current.part, window.current.texture)]
            expected = QtGui.QImage(pixels, w, h, w*4, QtGui.QImage.Format.Format_RGBA8888).copy().mirrored(False, True)
            assert not actual.isNull() and actual == expected, 'exported texture differs from preview source'
            window.isolate_selected_texture()
            assert window.view.texture_filter == (window.current.part, window.current.texture)
            window.set_checks(True)
            assert window.view.texture_filter is None
            window.isolate_object()
            assert len(window.view.visible) == 1
            window.set_checks(True); window.select_side('Arcade')
            window.node_search.setText('cs_cs:3:82'); window.find_node()
            assert window.current and window.current.node == 82 and window.current.obj == 3
            window.isolate_selected_node()
            assert window.view.node_filter == ('cs_cs',3,82)
            assert np.isfinite(window.view.target).all() and window.view.distance > 0
            window.set_checks(True); assert window.view.node_filter is None
            # The misplaced roof is hidden by back-facing walls in the old all-double-sided view.
            window.tunnel_view(); app.processEvents()
            cull = window.view.grabFramebuffer()
            window.backfaces.setChecked(True); app.processEvents()
            double = window.view.grabFramebuffer()
            assert not cull.isNull() and cull != double, 'back-face material filtering has no effect'
            assert any(b.node >= 0 and b.mesh >= 0 for b in window.view.models['Arcade'].batches)
            assert not errors, errors
            print('OK: both models, GL render, switch, visibility, wireframe, picking, isolation')
            window.close(); app.exit(0)
        except Exception:
            import traceback
            traceback.print_exc(); window.close(); app.exit(1)

    def poll():
        if window.worker and window.worker.isRunning():
            QtCore.QTimer.singleShot(100, poll)
        else:
            QtCore.QTimer.singleShot(300, finish)
    QtCore.QTimer.singleShot(100, poll)
    QtCore.QTimer.singleShot(90000, lambda: app.exit(2))
    result = app.exec()
    temporary.cleanup()
    return result


if __name__ == '__main__':
    sys.exit(run(str(Path(sys.argv[1]).resolve()), str(Path(sys.argv[2]).resolve())))
