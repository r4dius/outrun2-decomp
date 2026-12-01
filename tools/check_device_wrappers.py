"""Port (R100, R102): the PcD3D9Device subclasses of the repository (src/platform/pc_d3d9.hpp), found by a scan of the
sources, so a new one cannot escape this check (CTest device_wrappers_forward):
- a wrapper (a device in front of another: proxy, render worker, relays) overrides every virtual, itself or through a
  base of the repository (PcD3D9StateDevice answers the state getters from its shadow state), else a call through it
  silently answers the base default instead of the wrapped device's (an HD texture copied whole on the game thread,
  2026-11-07). A method a wrapper leaves out on purpose is listed with why;
- every other subclass is listed as a final device (or is a test double: tests/, */tests/, tools/oracle/);
- a file texture is parsed only by pc_texture_file_parse / pc_decode_texture_file (src/platform/pc_file_texture.cpp):
  a device that calls pc_d3dx_texture_from_file itself ignores PcTextureFileRequest::decoded, the file parsed /
  decoded ahead on a worker, and parses it a second time on its own thread (R102: GXM, vitaGL, Switch did)."""
import os, re, sys
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP_DIRS = {'work', 'third_party', 'opt', 'decomp', 'node_modules', 'out', 'release', 'deliver', 'romfs'}
def sources():
    for d, ds, fs in os.walk(root):
        ds[:] = sorted(x for x in ds if not (x.startswith('.') or x.startswith('build') or x in SKIP_DIRS))
        for f in sorted(fs):
            if re.search(r'\.(hpp|cpp|h|mm|inc)$', f):
                p = os.path.join(d, f)
                yield os.path.relpath(p, root).replace(os.sep, '/'), re.sub(r'//[^\n]*', '', open(p, encoding='utf-8', errors='replace').read())
def test_double(path):
    parts = path.split('/')
    # The offline layout workbench records Soft-device quads for its preview;
    # it wraps no device and is not a distributed graphics backend.
    return ('tests' in parts[:-1] or path.startswith('tools/oracle/') or
            path == 'tools/menu-layout-editor/native_preview.cpp')
def virtuals():
    s = open(os.path.join(root, 'src', 'platform', 'pc_d3d9.hpp'), encoding='utf-8').read()
    a = s.index('class PcD3D9Device {'); b = s.index('\n};', a)
    body = re.sub(r'//[^\n]*', '', s[a:b])
    return sorted(set(m.group(1) for m in re.finditer(r'virtual\s+[^;{]*?\b(\w+)\s*\(', body)) - {'PcD3D9Device'})
def overrides(text):
    return set(m.group(1) for m in re.finditer(r'\b(\w+)\s*\((?:[^()]|\([^()]*\))*\)\s*(?:const\s*)?(?:noexcept\s*)?override', text))
DECL = re.compile(r'\b(?:class|struct)\s+(\w+)\s*(?:final\s*)?:\s*([^;{()]*?)\{')
def base_names(text):
    return [re.sub(r'^(public|private|protected|virtual)\s+', '', b.strip()).split('::')[-1].split('<')[0].strip() for b in text.split(',')]
# The defaults a relay keeps: the game side of a recording device (render/d3d9_relay.hpp and its console copies).
RELAY = {
    'create_immutable_geometry': 'the asynchronous device retains its existing ordered buffer creation and upload',
    'make_texture_resident': 'the relay makes its creations resident itself, on the device it wraps',
    'make_shader_resident': 'the relay makes its creations resident itself, on the device it wraps',
    'texture_resident_ready': 'the relay asks the device it wraps',
    'texture_file_bytes': 'base default wanted: the game side keeps no file levels',
    'stretch_twice_supported': 'base default wanted: two StretchRects recorded',
    'stretch_rect_twice': 'base default wanted: two StretchRects recorded',
    'pipeline_bindings': 'PcD3D9StateDevice: the recorded state',
    'debug_colour_sum': 'base default wanted: host checks of a final device', 'debug_shaded': 'base default wanted: host checks of a final device',
    'debug_stencil_box': 'base default wanted: host checks of a final device', 'debug_stencil_nonzero': 'base default wanted: host checks of a final device',
    'get_viewport': 'base default wanted: the viewport the relay recorded',
    'reserve_handle': 'relay internal', 'reserve_query': 'relay internal', 'create_next_as': 'relay internal',
}
WRAPPERS = {   # path -> {virtual it leaves to its base: why}
    'windows/source/pc_device_proxy.hpp': {},
    'src/platform/render_worker_device.hpp': {
        # A relay never sits behind the render worker's device: its handle reservations are the relay's own
        # (render/d3d9_relay.cpp create_later), on the device it wraps.
        'reserve_handle': 'relay internal', 'reserve_query': 'relay internal', 'create_next_as': 'relay internal',
        'create_immutable_geometry': 'the immutable PMT trial requires the serial renderer',
    },
    'src/render/d3d9_relay.hpp': RELAY,
    'vita/source/vita_d3d9_relay.hpp': RELAY,
    'switch/source/switch_d3d9_relay.hpp': dict(RELAY, **{
        'create_texture_from_owned_file': 'base default wanted: create_texture_from_file decodes on the game thread at once (the file is not kept)',
        'stretch_twice_supported': None, 'stretch_rect_twice': None,   # forwarded
    }),
}
DEVICES = {   # class -> what it is (final devices and their shared bases: no device behind them)
    'PcD3D9StateDevice': 'the shadow state base', 'PcSoftD3D9Device': 'the software device, base of the GPU ones',
    'D3D11D3D9Device': 'Direct3D 11', 'D3D12D3D9Device': 'Direct3D 12', 'VulkanD3D9Device': 'Vulkan',
    'MetalD3D9Device': 'Metal', 'SwitchD3D9Device': 'deko3d', 'VitaD3D9Device': 'the Vita devices\' base',
    'GxmD3D9Device': 'GXM', 'VitaGLD3D9Device': 'vitaGL',
}
# The only callers of the file parser (the request's decoded file taken first)
PARSERS = {'src/platform/pc_dds.hpp', 'src/platform/pc_dds.cpp', 'src/platform/pc_file_texture.cpp'}
bad = 0
files = dict(sources())
classes = {}   # name -> [(path, bases)]
for path, text in files.items():
    for m in DECL.finditer(text):
        classes.setdefault(m.group(1), []).append((path, base_names(m.group(2))))
derived = {'PcD3D9Device'}; grew = True
while grew:
    grew = False
    for n, decls in classes.items():
        if n not in derived and any(set(b) & derived for _, b in decls): derived.add(n); grew = True
def provided(name, seen=()):
    # its overrides, and its repository bases' (PcD3D9StateDevice's state getters)
    out = set()
    for path, b in classes.get(name, []):
        if not set(b) & derived: continue
        out |= overrides(files[path])
        for base in b:
            if base in derived and base != 'PcD3D9Device' and base not in seen: out |= provided(base, seen + (name,))
    return out
V = virtuals(); checked = set()
for name in sorted(derived - {'PcD3D9Device'}):
    for path, b in classes[name]:
        if not set(b) & derived or test_double(path): continue
        if path in WRAPPERS:
            checked.add(path)
            allowed = {k for k, v in WRAPPERS[path].items() if v}
            missing = [n for n in V if n not in provided(name) and n not in allowed]
            if missing: bad += 1; print(path + ': ' + name + ' does not forward ' + ', '.join(missing))
        elif name not in DEVICES:
            bad += 1; print(path + ': ' + name + ' derives from PcD3D9Device: list it in WRAPPERS (it wraps a device) or DEVICES')
for path in sorted(set(WRAPPERS) - checked): bad += 1; print(path + ': no PcD3D9Device wrapper found there')
for path, text in sorted(files.items()):
    if path not in PARSERS and not test_double(path) and re.search(r'\bpc_d3dx_texture_from_file\s*\(', text):
        bad += 1; print(path + ': calls pc_d3dx_texture_from_file: use pc_texture_file_parse (takes PcTextureFileRequest::decoded)')
print('device wrappers: ' + ('%d problems' % bad if bad else 'every virtual forwarded, every subclass listed, files parsed once'))
sys.exit(1 if bad else 0)
