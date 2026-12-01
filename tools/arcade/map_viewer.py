#!/usr/bin/env python3
"""Standalone PC / arcade course model viewer; no game files are written."""
import argparse
import ctypes
import math
import os
import sys
import traceback

if getattr(sys, 'frozen', False) and sys.platform == 'win32':
    # Resolve Qt's own runtime DLLs before other bundled graphics libraries.
    _qt_bin = os.path.join(sys._MEIPASS, 'PyQt6', 'Qt6', 'bin')
    _qt_dll_directory = os.add_dll_directory(_qt_bin)
    _qt_core = ctypes.WinDLL(os.path.join(_qt_bin, 'Qt6Core.dll'))
from PyQt6 import QtCore, QtGui, QtWidgets
from PyQt6.QtOpenGLWidgets import QOpenGLWidget
import numpy as np
from OpenGL import GL
from OpenGL.GL import shaders

import map_viewer_data as data


VERTEX = '''#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec2 uv;
uniform mat4 mvp;
out vec2 v_uv;
void main(){v_uv=uv;gl_Position=mvp*vec4(position,1.0);}
'''
FRAGMENT = '''#version 330 core
in vec2 v_uv;
uniform sampler2D image;
uniform bool textured;
uniform bool has_image;
uniform bool picking;
uniform bool selected;
uniform vec3 pick_color;
out vec4 color;
void main(){
    vec4 texel=has_image ? texture(image,v_uv) : vec4(0.72,0.76,0.80,1.0);
    if(has_image && texel.a < 0.12) discard;
    vec3 rgb=textured ? texel.rgb : vec3(0.70,0.74,0.78);
    if(picking) rgb=pick_color;
    else if(selected) rgb=mix(rgb,vec3(1.0,0.55,0.08),0.45);
    color=vec4(rgb,1.0);
}
'''


class Loader(QtCore.QThread):
    progress = QtCore.pyqtSignal(str)
    loaded = QtCore.pyqtSignal(object)
    failed = QtCore.pyqtSignal(str)

    def __init__(self, pc, arcade, stage, parent=None):
        super().__init__(parent)
        self.pc, self.arcade, self.stage = pc, arcade, stage

    def run(self):
        try:
            self.loaded.emit(data.load_pair(self.pc, self.arcade, self.stage, self.progress.emit))
        except Exception as exc:
            traceback.print_exc()
            self.failed.emit(str(exc))


class View(QOpenGLWidget):
    selected = QtCore.pyqtSignal(object)
    failed = QtCore.pyqtSignal(str)

    def __init__(self):
        super().__init__()
        self.setMinimumSize(500, 360)
        self.setFocusPolicy(QtCore.Qt.FocusPolicy.StrongFocus)
        self.setMouseTracking(True)
        self.models = None
        self.gpu = {}
        self.program = None
        self.side = 'PC'
        self.visible = set()
        self.selected_id = None
        self.texture_filter = None
        self.node_filter = None
        self.textured, self.wireframe = True, False
        self.show_backfaces = False
        self.target = np.zeros(3, dtype=float)
        self.distance, self.yaw, self.pitch = 1000., 0., 1.18
        self.press = self.last = None
        self.dragged = False

    def initializeGL(self):
        try:
            self.program = shaders.compileProgram(shaders.compileShader(VERTEX, GL.GL_VERTEX_SHADER),
                                                  shaders.compileShader(FRAGMENT, GL.GL_FRAGMENT_SHADER))
            GL.glEnable(GL.GL_DEPTH_TEST)
            GL.glDisable(GL.GL_CULL_FACE)
            # Exact RGB identifiers are used for surface picking.
            GL.glDisable(GL.GL_DITHER)
            GL.glDisable(GL.GL_BLEND)
            if self.models:
                self.upload()
        except Exception as exc:
            traceback.print_exc()
            self.failed.emit('Initialisation OpenGL : ' + str(exc))

    def destroy_gpu(self):
        for side in self.gpu.values():
            for batch in side['batches']:
                GL.glDeleteBuffers(1, [batch['vbo']])
                GL.glDeleteVertexArrays(1, [batch['vao']])
            if side['textures']:
                GL.glDeleteTextures(list(side['textures'].values()))
        self.gpu = {}

    def set_models(self, models):
        self.models = models
        self.node_filter = None
        self.visible = {(part, obj) for model in models.values() for part, count in model.objcounts.items()
                        for obj in range(count)}
        self.selected_id = None
        self.texture_filter = None
        if self.program:
            self.makeCurrent()
            try:
                self.destroy_gpu()
                self.upload()
            finally:
                self.doneCurrent()
        self.reset_camera()
        self.update()

    def upload(self):
        for name, model in self.models.items():
            textures = {}
            GL.glPixelStorei(GL.GL_UNPACK_ALIGNMENT, 1)
            for key, (w, h, pixels) in model.images.items():
                tex = GL.glGenTextures(1)
                GL.glBindTexture(GL.GL_TEXTURE_2D, tex)
                GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MIN_FILTER, GL.GL_LINEAR_MIPMAP_LINEAR)
                GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_LINEAR)
                GL.glTexImage2D(GL.GL_TEXTURE_2D, 0, GL.GL_RGBA8, w, h, 0, GL.GL_RGBA, GL.GL_UNSIGNED_BYTE, pixels)
                GL.glGenerateMipmap(GL.GL_TEXTURE_2D)
                textures[key] = tex
            gpu_batches = []
            for batch in model.batches:
                vao, vbo = GL.glGenVertexArrays(1), GL.glGenBuffers(1)
                GL.glBindVertexArray(vao)
                GL.glBindBuffer(GL.GL_ARRAY_BUFFER, vbo)
                GL.glBufferData(GL.GL_ARRAY_BUFFER, batch.vertices.nbytes, batch.vertices, GL.GL_STATIC_DRAW)
                GL.glEnableVertexAttribArray(0)
                GL.glVertexAttribPointer(0, 3, GL.GL_FLOAT, False, 20, ctypes.c_void_p(0))
                GL.glEnableVertexAttribArray(1)
                GL.glVertexAttribPointer(1, 2, GL.GL_FLOAT, False, 20, ctypes.c_void_p(12))
                gpu_batches.append({'vao': vao, 'vbo': vbo, 'batch': batch})
            self.gpu[name] = {'batches': gpu_batches, 'textures': textures}
        GL.glBindVertexArray(0)

    def reset_camera(self):
        if not self.models:
            return
        lo = np.minimum(self.models['PC'].bounds[0], self.models['Arcade'].bounds[0])
        hi = np.maximum(self.models['PC'].bounds[1], self.models['Arcade'].bounds[1])
        self.target = (lo.astype(float)+hi.astype(float))/2
        self.distance = max(10., float(np.linalg.norm(hi-lo))*1.05)
        self.yaw, self.pitch = 0., 1.18

    def matrix(self):
        cp = math.cos(self.pitch)
        direction = np.array([cp*math.sin(self.yaw), math.sin(self.pitch), cp*math.cos(self.yaw)])
        eye = self.target + direction*self.distance
        projection = QtGui.QMatrix4x4()
        projection.perspective(50., max(1, self.width())/max(1, self.height()),
                               max(0.05, self.distance/100000.), max(10000., self.distance*100.))
        view = QtGui.QMatrix4x4()
        view.lookAt(QtGui.QVector3D(*eye), QtGui.QVector3D(*self.target), QtGui.QVector3D(0, 1, 0))
        return projection*view

    def render_scene(self, picking=False):
        scale = self.devicePixelRatioF()
        GL.glViewport(0, 0, round(self.width()*scale), round(self.height()*scale))
        GL.glClearColor(0, 0, 0, 1) if picking else GL.glClearColor(.075, .09, .12, 1)
        GL.glClear(GL.GL_COLOR_BUFFER_BIT | GL.GL_DEPTH_BUFFER_BIT)
        if not self.program or self.side not in self.gpu:
            return
        GL.glUseProgram(self.program)
        uniform = lambda name: GL.glGetUniformLocation(self.program, name)
        GL.glUniformMatrix4fv(uniform('mvp'), 1, GL.GL_FALSE, np.asarray(self.matrix().data(), dtype=np.float32))
        GL.glUniform1i(uniform('image'), 0)
        GL.glUniform1i(uniform('picking'), picking)
        GL.glUniform1i(uniform('textured'), self.textured)
        GL.glPolygonMode(GL.GL_FRONT_AND_BACK, GL.GL_LINE if self.wireframe and not picking else GL.GL_FILL)
        side = self.gpu[self.side]
        for i, item in enumerate(side['batches']):
            b = item['batch']
            if (b.part, b.obj) not in self.visible:
                continue
            if self.node_filter is not None and (b.part, b.obj, b.node) != self.node_filter:
                continue
            if self.texture_filter is not None and (b.part, b.texture) != self.texture_filter:
                continue
            tex = side['textures'].get((b.part, b.texture))
            if self.show_backfaces or b.two_sided:
                GL.glDisable(GL.GL_CULL_FACE)
            else:
                GL.glEnable(GL.GL_CULL_FACE)
                GL.glFrontFace(GL.GL_CCW); GL.glCullFace(GL.GL_BACK)
            GL.glUniform1i(uniform('has_image'), tex is not None)
            GL.glUniform1i(uniform('selected'), self.selected_id == i and not picking)
            if picking:
                code = i+1
                GL.glUniform3f(uniform('pick_color'), (code & 255)/255., ((code>>8)&255)/255., ((code>>16)&255)/255.)
            if tex:
                GL.glActiveTexture(GL.GL_TEXTURE0)
                GL.glBindTexture(GL.GL_TEXTURE_2D, tex)
                def wrap(x):
                    return GL.GL_MIRRORED_REPEAT if x == 2 else GL.GL_CLAMP_TO_EDGE if x == 3 else GL.GL_REPEAT
                GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_S, wrap(b.address[0]))
                GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_T, wrap(b.address[1]))
            GL.glBindVertexArray(item['vao'])
            GL.glDrawArrays(GL.GL_TRIANGLES, 0, len(b.vertices))
        GL.glPolygonMode(GL.GL_FRONT_AND_BACK, GL.GL_FILL)
        GL.glBindVertexArray(0)

    def paintGL(self):
        self.render_scene()

    def pick(self, point):
        if not self.program or self.side not in self.gpu:
            return
        self.makeCurrent()
        try:
            GL.glBindFramebuffer(GL.GL_FRAMEBUFFER, self.defaultFramebufferObject())
            self.render_scene(True)
            s = self.devicePixelRatioF()
            x = min(round(point.x()*s), round(self.width()*s)-1)
            y = max(0, round((self.height()-point.y())*s)-1)
            pixel = GL.glReadPixels(max(0,x), y, 1, 1, GL.GL_RGBA, GL.GL_UNSIGNED_BYTE)
            r, g, b = bytes(pixel)[:3]
            i = r+(g<<8)+(b<<16)-1
            self.selected_id = i if 0 <= i < len(self.gpu[self.side]['batches']) else None
            batch = None if self.selected_id is None else self.gpu[self.side]['batches'][i]['batch']
            self.selected.emit(batch)
        finally:
            self.doneCurrent()
        self.update()

    def mousePressEvent(self, event):
        self.press = self.last = event.position()
        self.dragged = False
        self.setFocus()

    def mouseMoveEvent(self, event):
        if self.last is None:
            return
        delta = event.position()-self.last
        self.dragged |= (event.position()-self.press).manhattanLength() > 4
        if event.buttons() & QtCore.Qt.MouseButton.LeftButton:
            self.yaw -= delta.x()*.006
            self.pitch = min(1.54, max(-1.54, self.pitch+delta.y()*.006))
        elif event.buttons() & (QtCore.Qt.MouseButton.MiddleButton | QtCore.Qt.MouseButton.RightButton):
            right = np.array([math.cos(self.yaw), 0, -math.sin(self.yaw)])
            forward = np.array([math.sin(self.yaw), 0, math.cos(self.yaw)])
            up = np.array([0., 1., 0.])*math.cos(self.pitch)-forward*math.sin(self.pitch)
            self.target += (-right*delta.x()+up*delta.y())*self.distance/max(300, self.height())
        self.last = event.position()
        self.update()

    def mouseReleaseEvent(self, event):
        if event.button() == QtCore.Qt.MouseButton.LeftButton and not self.dragged:
            self.pick(event.position())
        self.last = None

    def wheelEvent(self, event):
        delta = event.angleDelta().y()
        if not delta:
            # macOS trackpads may report a pixel delta without a wheel angle.
            delta = event.pixelDelta().y() * 3
        self.distance = max(.1, min(1e7, self.distance*math.pow(.87, delta/120.)))
        self.update()


class Window(QtWidgets.QMainWindow):
    def __init__(self, pc='', arcade='', stage='', settings=None):
        super().__init__()
        self.setWindowTitle('OutRun · Course viewer')
        self.resize(1500, 900)
        self.worker = None
        self.current = None
        self.visible_by_side = {}
        self.settings = settings or QtCore.QSettings('OutRun', 'ComparateurCircuits')
        self.pc = QtWidgets.QLineEdit(pc or self.settings.value('pc', '', type=str))
        self.arcade = QtWidgets.QLineEdit(arcade or self.settings.value('arcade', '', type=str))
        self.stage = QtWidgets.QComboBox()
        self.load_button = QtWidgets.QPushButton('Load course')
        self.load_button.setObjectName('primary')
        self.load_button.clicked.connect(self.load_models)

        central = QtWidgets.QWidget()
        self.setCentralWidget(central)
        outer = QtWidgets.QVBoxLayout(central)
        outer.setContentsMargins(14, 12, 14, 12)
        header = QtWidgets.QHBoxLayout()
        title = QtWidgets.QLabel('Course viewer')
        title.setObjectName('title')
        header.addWidget(title); header.addStretch()
        header.addWidget(QtWidgets.QLabel('PC and arcade · 3D models'))
        outer.addLayout(header)

        sources = QtWidgets.QGridLayout()
        for row, (label, edit, choose) in enumerate((('PC game', self.pc, self.choose_pc), ('Arcade data', self.arcade, self.choose_arcade))):
            sources.addWidget(QtWidgets.QLabel(label), row, 0)
            sources.addWidget(edit, row, 1)
            button = QtWidgets.QPushButton('Browse…'); button.clicked.connect(choose)
            sources.addWidget(button, row, 2)
        sources.addWidget(QtWidgets.QLabel('Course'), 0, 3)
        sources.addWidget(self.stage, 0, 4)
        refresh = QtWidgets.QPushButton('Actualiser'); refresh.clicked.connect(self.refresh_stages)
        sources.addWidget(refresh, 1, 4)
        sources.addWidget(self.load_button, 0, 5, 2, 1)
        sources.setColumnStretch(1, 1)
        outer.addLayout(sources)

        splitter = QtWidgets.QSplitter()
        outer.addWidget(splitter, 1)
        left = QtWidgets.QWidget(); left.setMinimumWidth(260); left.setMaximumWidth(400)
        side = QtWidgets.QVBoxLayout(left); side.setContentsMargins(0, 0, 8, 0)
        side.addWidget(QtWidgets.QLabel('Version'))
        version = QtWidgets.QHBoxLayout()
        self.pc_button = QtWidgets.QPushButton('PC   1'); self.arcade_button = QtWidgets.QPushButton('Arcade   2')
        for button in (self.pc_button, self.arcade_button):
            button.setCheckable(True); version.addWidget(button)
        self.pc_button.setChecked(True)
        self.pc_button.clicked.connect(lambda: self.select_side('PC'))
        self.arcade_button.clicked.connect(lambda: self.select_side('Arcade'))
        side.addLayout(version)
        side.addWidget(QtWidgets.QLabel('Shown elements'))
        self.tree = QtWidgets.QTreeWidget(); self.tree.setHeaderHidden(True)
        self.tree.itemChanged.connect(self.update_visible); side.addWidget(self.tree, 1)
        row = QtWidgets.QHBoxLayout()
        all_button = QtWidgets.QPushButton('Show all'); all_button.clicked.connect(lambda: self.set_checks(True))
        none_button = QtWidgets.QPushButton('Hide all'); none_button.clicked.connect(lambda: self.set_checks(False))
        row.addWidget(all_button); row.addWidget(none_button); side.addLayout(row)
        self.textures = QtWidgets.QCheckBox('Textures'); self.textures.setChecked(True)
        self.textures.toggled.connect(self.toggle_textures); side.addWidget(self.textures)
        self.wire = QtWidgets.QCheckBox('Maillage filaire'); self.wire.toggled.connect(self.toggle_wire); side.addWidget(self.wire)
        self.backfaces = QtWidgets.QCheckBox('Show back faces')
        self.backfaces.toggled.connect(lambda checked: (setattr(self.view, 'show_backfaces', checked), self.view.update())); side.addWidget(self.backfaces)
        tunnel = QtWidgets.QPushButton('Las Vegas tunnel view')
        tunnel.clicked.connect(self.tunnel_view); side.addWidget(tunnel)
        floating = QtWidgets.QPushButton('Marker: floating piece (LASV)')
        floating.clicked.connect(self.floating_view); side.addWidget(floating)
        self.junction_button = QtWidgets.QPushButton('Focus Palm Beach seam')
        self.junction_button.setEnabled(False)
        self.junction_button.clicked.connect(self.junction_view); side.addWidget(self.junction_button)
        reset = QtWidgets.QPushButton('Recentre view   R'); reset.clicked.connect(self.recenter); side.addWidget(reset)
        splitter.addWidget(left)

        self.view = View(); self.view.selected.connect(self.show_selection); self.view.failed.connect(self.error)
        splitter.addWidget(self.view)
        right = QtWidgets.QWidget(); right.setMinimumWidth(260); right.setMaximumWidth(360)
        details = QtWidgets.QVBoxLayout(right); details.setContentsMargins(10, 0, 0, 0)
        label = QtWidgets.QLabel('Selected element'); label.setObjectName('section'); details.addWidget(label)
        self.info = QtWidgets.QLabel('Click a surface to identify it.')
        self.info.setWordWrap(True); self.info.setTextInteractionFlags(QtCore.Qt.TextInteractionFlag.TextSelectableByMouse)
        details.addWidget(self.info)
        self.preview = QtWidgets.QLabel('No texture selected'); self.preview.setAlignment(QtCore.Qt.AlignmentFlag.AlignCenter)
        self.preview.setMinimumSize(210, 180); self.preview.setObjectName('preview'); details.addWidget(self.preview)
        self.save_texture = QtWidgets.QPushButton('Export texture…'); self.save_texture.setEnabled(False)
        self.save_texture.clicked.connect(self.export_texture); details.addWidget(self.save_texture)
        self.isolate = QtWidgets.QPushButton('Isolate this object'); self.isolate.setEnabled(False)
        self.isolate.clicked.connect(self.isolate_object); details.addWidget(self.isolate)
        self.isolate_texture = QtWidgets.QPushButton('Isolate this texture'); self.isolate_texture.setEnabled(False)
        self.isolate_texture.clicked.connect(self.isolate_selected_texture); details.addWidget(self.isolate_texture)
        self.focus_surface = QtWidgets.QPushButton('Centre on this element'); self.focus_surface.setEnabled(False)
        self.focus_surface.clicked.connect(self.focus_selected); details.addWidget(self.focus_surface)
        self.isolate_node = QtWidgets.QPushButton('Isolate this node'); self.isolate_node.setEnabled(False)
        self.isolate_node.clicked.connect(self.isolate_selected_node); details.addWidget(self.isolate_node)
        self.node_search = QtWidgets.QLineEdit(); self.node_search.setPlaceholderText('Node: cs_cs:1:30')
        self.node_search.returnPressed.connect(self.find_node); details.addWidget(self.node_search)
        find_node_button = QtWidgets.QPushButton('Find and centre node')
        find_node_button.clicked.connect(self.find_node); details.addWidget(find_node_button)
        details.addStretch()
        hint = QtWidgets.QLabel('Left click: select · drag: rotate\nWheel: zoom · right click: pan\n1 / 2: PC / arcade · R: recentre')
        hint.setWordWrap(True); hint.setObjectName('muted'); details.addWidget(hint)
        splitter.addWidget(right); splitter.setStretchFactor(1, 1)

        self.status = QtWidgets.QLabel('Geometry with nodes, matrices and material faces; animations and external placements not reproduced.')
        self.status.setWordWrap(True); self.status.setObjectName('muted'); outer.addWidget(self.status)
        self.progress = QtWidgets.QProgressBar(); self.progress.setRange(0, 0); self.progress.setVisible(False); outer.addWidget(self.progress)
        self.pc.editingFinished.connect(self.refresh_stages)
        self.refresh_stages()
        if stage:
            index = self.stage.findData(stage.upper())
            if index >= 0:
                self.stage.setCurrentIndex(index)
        for key, slot in (('1', lambda: self.select_side('PC')), ('2', lambda: self.select_side('Arcade')), ('R', self.recenter)):
            shortcut = QtGui.QShortcut(QtGui.QKeySequence(key), self); shortcut.activated.connect(slot)
        self.setStyleSheet('''QMainWindow,QWidget {background:#151b25;color:#e6ecf4;font:13px "Segoe UI";}
            QLineEdit,QComboBox,QTreeWidget {background:#202a39;border:1px solid #36445a;border-radius:5px;padding:6px;}
            QPushButton {background:#28374b;border:1px solid #41536a;border-radius:5px;padding:8px;}
            QPushButton:hover {background:#354d68;} QPushButton:checked,#primary {background:#136b86;border-color:#30abc6;}
            QPushButton:disabled {color:#7f8996;} #title {font-size:20px;font-weight:700;} #section {font-size:15px;font-weight:600;}
            #muted {color:#aebacc;} #preview {background:#202a39;border:1px solid #36445a;border-radius:5px;}''')

    def choose_pc(self):
        path = QtWidgets.QFileDialog.getExistingDirectory(self, 'Choose the PC game folder', self.pc.text())
        if path:
            self.pc.setText(path); self.refresh_stages()

    def choose_arcade(self):
        path = QtWidgets.QFileDialog.getExistingDirectory(self, 'Choose the arcade data folder', self.arcade.text())
        if path:
            self.arcade.setText(path)

    def refresh_stages(self):
        current = self.stage.currentData()
        self.stage.clear()
        try:
            for stage in sorted(data.stages(self.pc.text()), key=lambda s: data.STAGE_NAMES[s]):
                self.stage.addItem(f'{data.STAGE_NAMES[stage]}  ·  {stage}', stage)
            index = self.stage.findData(current)
            if index >= 0:
                self.stage.setCurrentIndex(index)
        except (OSError, ValueError):
            pass

    def load_models(self):
        if self.worker and self.worker.isRunning():
            return
        if not self.pc.text() or not self.arcade.text() or not self.stage.currentText():
            self.error('Choose the PC game folder, the arcade data and a course.'); return
        self.settings.setValue('pc', self.pc.text()); self.settings.setValue('arcade', self.arcade.text())
        self.load_button.setEnabled(False); self.progress.setVisible(True)
        self.status.setText('Loading models…')
        self.worker = Loader(self.pc.text(), self.arcade.text(), self.stage.currentData(), self)
        self.worker.progress.connect(self.status.setText)
        self.worker.loaded.connect(self.loaded)
        self.worker.failed.connect(self.load_failed)
        self.worker.finished.connect(lambda: (self.load_button.setEnabled(True), self.progress.setVisible(False)))
        self.worker.start()

    def loaded(self, models):
        try:
            self.view.set_models(models)
        except Exception as exc:
            traceback.print_exc(); self.error('Chargement graphique : '+str(exc)); return
        self.visible_by_side = {
            side: {(part, obj) for part, count in model.objcounts.items() for obj in range(count)}
            for side, model in models.items()
        }
        self.rebuild_tree()
        self.show_selection(None)
        junction = self.worker.stage == data.C2C_JUNCTION
        self.junction_button.setEnabled(junction)
        if junction:
            self.junction_view()
            self.status.setText('First C2C race · left connector · original in-game placement. '
                                'PALM_T uses PC geometry in both modes. Static view.')
        else:
            self.status.setText('Models loaded with their nodes, matrices and faces. In-game visibility lists and animations are not reproduced.')
        self.view.setFocus()

    def rebuild_tree(self):
        if not self.view.models:
            return
        model = self.view.models[self.view.side]
        visible = self.visible_by_side[self.view.side]
        self.tree.blockSignals(True); self.tree.clear()
        labels = {'cs_cs': 'Course and scenery', 'cs_env': 'Environment'}
        labels.update(data.PART_LABELS)
        for part, count in model.objcounts.items():
            label = labels[part]
            parent = QtWidgets.QTreeWidgetItem(self.tree, [label])
            parent.setFlags(parent.flags() | QtCore.Qt.ItemFlag.ItemIsUserCheckable | QtCore.Qt.ItemFlag.ItemIsAutoTristate)
            for index in range(count):
                child = QtWidgets.QTreeWidgetItem(parent, [f'Objet {index:02d}'])
                child.setData(0, QtCore.Qt.ItemDataRole.UserRole, (part, index))
                child.setFlags(child.flags() | QtCore.Qt.ItemFlag.ItemIsUserCheckable)
                child.setCheckState(0, QtCore.Qt.CheckState.Checked if (part, index) in visible else QtCore.Qt.CheckState.Unchecked)
            parent.setExpanded(True)
        self.tree.blockSignals(False)
        self.view.visible = set(visible)

    def load_failed(self, message):
        self.status.setText('Chargement impossible.')
        self.error(message)

    def error(self, message):
        QtWidgets.QMessageBox.warning(self, 'Course viewer', message)

    def select_side(self, side):
        self.view.node_filter = None
        self.view.side = side; self.pc_button.setChecked(side == 'PC'); self.arcade_button.setChecked(side == 'Arcade')
        self.view.texture_filter = None
        if self.view.models and side in self.visible_by_side:
            self.rebuild_tree()
        self.view.selected_id = None; self.show_selection(None); self.view.update()

    def update_visible(self, *_):
        visible = set()
        for i in range(self.tree.topLevelItemCount()):
            parent = self.tree.topLevelItem(i)
            for k in range(parent.childCount()):
                child = parent.child(k)
                if child.checkState(0) == QtCore.Qt.CheckState.Checked:
                    visible.add(tuple(child.data(0, QtCore.Qt.ItemDataRole.UserRole)))
        self.visible_by_side[self.view.side] = visible
        self.view.visible = visible; self.view.update()

    def set_checks(self, value):
        if value:
            self.view.texture_filter = None
            self.view.node_filter = None
        for i in range(self.tree.topLevelItemCount()):
            self.tree.topLevelItem(i).setCheckState(0, QtCore.Qt.CheckState.Checked if value else QtCore.Qt.CheckState.Unchecked)
        self.update_visible()

    def toggle_textures(self, checked):
        self.view.textured = checked; self.view.update()

    def toggle_wire(self, checked):
        self.view.wireframe = checked; self.view.update()

    def recenter(self):
        self.view.reset_camera(); self.view.update()

    def tunnel_view(self):
        if str(self.stage.currentData()).upper() != 'LASV':
            self.status.setText('This marker is available on the LASV course.'); return
        self.view.target = np.array([-172., 3., -2300.])
        self.view.distance = 120.; self.view.yaw = 0.; self.view.pitch = .04
        self.view.update()

    def floating_view(self):
        if str(self.stage.currentData()).upper() != 'LASV':
            self.status.setText('This marker is available on the LASV course.'); return
        self.view.yaw = 0.; self.view.pitch = .04
        self.node_search.setText('cs_cs:3:'+('82' if self.view.side == 'Arcade' else '80'))
        self.find_node(); self.isolate_selected_node()
        self.status.setText('Building roof: shown alone from this angle. "Show all" restores the scene.')

    def junction_view(self):
        self.view.target = np.array([-1477.114258, 0., -1710.265259])
        self.view.distance = 165.
        self.view.yaw, self.view.pitch = math.pi / 2, .86
        self.view.update()

    def show_selection(self, batch):
        self.current = batch
        self.save_texture.setEnabled(False); self.isolate.setEnabled(batch is not None)
        self.isolate_texture.setEnabled(False)
        self.focus_surface.setEnabled(batch is not None); self.isolate_node.setEnabled(batch is not None)
        if batch is None:
            self.info.setText('Click a surface to identify it.')
            self.preview.setText('No texture selected'); return
        model = self.view.models[self.view.side]
        label = data.PART_LABELS.get(batch.part, 'Course and scenery' if batch.part == 'cs_cs' else 'Environment')
        tex_name = str(batch.texture) if batch.texture != 0xffffffff else 'aucune'
        text = f'{self.view.side} · {label}\nObject {batch.obj} · node {batch.node} · mesh {batch.mesh}\nMaterial {batch.material}\nTexture: slot {tex_name}'
        order = model.orders.get(batch.part, [])
        if batch.texture < len(order):
            source = order[batch.texture]
            text += f'\nIndex arcade source : {source}' if source >= 0 else '\nSource : texture PC ou absente'
        self.info.setText(text)
        im = model.images.get((batch.part, batch.texture))
        if im:
            w, h, pixels = im
            image = QtGui.QImage(pixels, w, h, w*4, QtGui.QImage.Format.Format_RGBA8888).copy().mirrored(False, True)
            self.preview.setPixmap(QtGui.QPixmap.fromImage(image).scaled(230, 200, QtCore.Qt.AspectRatioMode.KeepAspectRatio,
                                     QtCore.Qt.TransformationMode.FastTransformation))
            self.save_texture.setEnabled(True)
            self.isolate_texture.setEnabled(True)
        else:
            self.preview.setText('No decodable texture for this material')

    def export_texture(self):
        b = self.current
        if not b:
            return
        im = self.view.models[self.view.side].images.get((b.part, b.texture))
        if not im:
            return
        path, _ = QtWidgets.QFileDialog.getSaveFileName(self, 'Export texture', f'{self.view.side}_{b.part}_texture{b.texture}.png', 'PNG image (*.png)')
        if path:
            w, h, pixels = im
            QtGui.QImage(pixels, w, h, w*4, QtGui.QImage.Format.Format_RGBA8888).copy().mirrored(False, True).save(path)

    def focus_selected(self):
        if self.current is None:
            return
        b = self.current
        batches = [x for x in self.view.models[self.view.side].batches if (x.part, x.obj, x.node) == (b.part, b.obj, b.node)]
        lo = np.min([x.vertices[:, :3].min(axis=0) for x in batches], axis=0)
        hi = np.max([x.vertices[:, :3].max(axis=0) for x in batches], axis=0)
        self.view.target = (lo.astype(float)+hi.astype(float))/2
        self.view.distance = max(2., float(np.linalg.norm(hi-lo))*1.7)
        self.view.update()

    def isolate_selected_node(self):
        if self.current is not None:
            b = self.current
            self.view.node_filter = (b.part, b.obj, b.node)
            self.view.texture_filter = None
            self.view.update()

    def find_node(self):
        if not self.view.models:
            return
        try:
            part, obj, node = self.node_search.text().strip().split(':')
            key = (part, int(obj), int(node))
        except ValueError:
            self.status.setText('Enter part:object:node, for example cs_cs:1:30.'); return
        match = next((b for b in self.view.models[self.view.side].batches if (b.part, b.obj, b.node) == key), None)
        if match is None:
            self.status.setText('This node has no surface in this version.'); return
        self.set_checks(True)
        self.show_selection(match)
        self.focus_selected()
        self.status.setText('Node found. "Isolate this node" shows its surfaces alone.')

    def isolate_object(self):
        if not self.current:
            return
        wanted = (self.current.part, self.current.obj)
        for i in range(self.tree.topLevelItemCount()):
            parent = self.tree.topLevelItem(i)
            for k in range(parent.childCount()):
                child = parent.child(k)
                child.setCheckState(0, QtCore.Qt.CheckState.Checked if tuple(child.data(0, QtCore.Qt.ItemDataRole.UserRole)) == wanted else QtCore.Qt.CheckState.Unchecked)
        self.update_visible()

    def isolate_selected_texture(self):
        if self.current:
            self.view.texture_filter = (self.current.part, self.current.texture)
            self.status.setText('Texture isolated. Use "Show all" to remove the filter.')
            self.view.update()

    def closeEvent(self, event):
        if self.worker and self.worker.isRunning():
            QtWidgets.QMessageBox.information(self, 'Loading', 'Wait for loading to finish before closing.')
            event.ignore(); return
        if self.view.program:
            self.view.makeCurrent()
            try:
                self.view.destroy_gpu()
                GL.glDeleteProgram(self.view.program)
                self.view.program = None
            finally:
                self.view.doneCurrent()
        event.accept()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pc-game', default='')
    parser.add_argument('--arcade-data', default='')
    parser.add_argument('--stage', default='')
    parser.add_argument('--load', action='store_true')
    parser.add_argument('--self-test', action='store_true', help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.self_test:
        if not args.pc_game or not args.arcade_data:
            parser.error('--self-test requires --pc-game and --arcade-data')
        from test_map_viewer import run
        return run(args.pc_game, args.arcade_data)
    fmt = QtGui.QSurfaceFormat(); fmt.setVersion(*( (4, 1) if sys.platform == 'darwin' else (3, 3) )); fmt.setProfile(QtGui.QSurfaceFormat.OpenGLContextProfile.CoreProfile)
    fmt.setDepthBufferSize(24); fmt.setSamples(0); QtGui.QSurfaceFormat.setDefaultFormat(fmt)
    app = QtWidgets.QApplication(sys.argv[:1])
    app.setApplicationName('OutRun course viewer')
    window = Window(args.pc_game, args.arcade_data, args.stage)
    window.show()
    if args.load:
        QtCore.QTimer.singleShot(300, window.load_models)
    return app.exec()


if __name__ == '__main__':
    sys.exit(main())
