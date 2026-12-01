"""Regenerates windows/source/pc_device_proxy.hpp from the virtual methods of
src/platform/pc_d3d9.hpp. Run it after adding a virtual to PcD3D9Device: a missing
forward silently answers the base default instead of the current device's."""
import re
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = os.path.join(root, 'src', 'platform', 'pc_d3d9.hpp')
out = os.path.join(root, 'windows', 'source', 'pc_device_proxy.hpp')
s = open(src).read()
a = s.index('class PcD3D9Device {'); b = s.index('\n};', a)
body = re.sub(r'//[^\n]*', '', s[a:b])
lines = []
for m in re.finditer(r'virtual\s+([^;{]*?)\s*(\w+)\s*\(([^)]*)\)\s*(const\b)?\s*(noexcept\b)?', body):
    ret, name, params, const, no_throw = m.groups()
    ret = ' '.join(ret.split())
    ret = ret.replace('native_course_api::Transport', 'NativeCourseTransport')
    if ret == '~': continue
    params = ' '.join(params.split())
    plist = [p.strip() for p in params.split(',')] if params else []
    decl, args = [], []
    for i, p in enumerate(plist):
        arr = re.match(r'(.*?)(\w+)\s*\[(\d+)\]$', p)
        if arr:
            t, n, k = arr.groups(); decl.append(f'{t.strip()} {n}[{k}]'); args.append(n); continue
        named = re.match(r'(.*?[\s*&])(\w+)$', p)
        if named and named.group(1).strip() not in ('', 'const'):
            decl.append(p); args.append(named.group(2))
        else:
            n = f'a{i}'; decl.append(f'{p} {n}'); args.append(n)
    c = (' const' if const else '') + (' noexcept' if no_throw else '')
    call = f'inner_->{name}({",".join(args)})'
    if name == 'sprite':
        lines.append(f'    PcD3DXSprite* sprite()override{{return inner_->sprite()?&sprite_:nullptr;}}')
        continue
    ret_kw = '' if ret == 'void' else 'return '
    lines.append(f'    {ret} {name}({",".join(decl)}){c} override{{{ret_kw}{call};}}')
header = '''#pragma once
// The PC device the game holds (PcSceneRenderer and every module bound to it): a
// fixed address over the current API's device, so the GRAPHICS API row of
// Options > Settings can replace the device while the game runs (renderer.cpp
// windows_renderer_switch_api moves the D3D9 objects into the new one).
// Generated from the virtual methods of src/platform/pc_d3d9.hpp: every call
// goes to the current device; the sprite forwards to that device's sprite.
#include "platform/pc_d3d9.hpp"
namespace outrun::windows_runtime {
class PcDeviceProxy final:public platform::PcD3D9Device {
    using DiagnosticResources=platform::DiagnosticResources;
    using DiagnosticTextureAlpha=platform::DiagnosticTextureAlpha;
    using PcD3D9StateDevice=platform::PcD3D9StateDevice;
    using PcD3DXSprite=platform::PcD3DXSprite;using PcVertexElement=platform::PcVertexElement;
    using PcTextureFileRequest=platform::PcTextureFileRequest;using PcD3D9PipelineBindings=platform::PcD3D9PipelineBindings;
    using PcSurfaceBatch=platform::PcSurfaceBatch;
    using PcPreparedRecipeSupport=platform::PcPreparedRecipeSupport;
    using NativeCourseTransport=platform::native_course_api::Transport;
public:
    explicit PcDeviceProxy(platform::PcD3D9Device& inner):inner_(&inner){}
    platform::PcD3D9Device& inner()const{return *inner_;}
    void set_inner(platform::PcD3D9Device& inner){inner_=&inner;}
'''
footer = '''private:
    struct Sprite final:PcD3DXSprite {
        PcDeviceProxy& d;explicit Sprite(PcDeviceProxy& p):d(p){}
        void set_transform(const float m[16])override{d.inner_->sprite()->set_transform(m);}
        void begin(std::uint32_t flags)override{d.inner_->sprite()->begin(flags);}
        void draw(std::uint32_t t,const std::int32_t* r,const float* c,const float* p,std::uint32_t colour)override{d.inner_->sprite()->draw(t,r,c,p,colour);}
        void end()override{d.inner_->sprite()->end();}
    };
    platform::PcD3D9Device* inner_;
    Sprite sprite_{*this};
};
}
'''
text = header + '\n'.join(lines) + '\n' + footer
import sys
if '--check' in sys.argv:   # CTest pc_device_proxy_current: the proxy as generated from today's PcD3D9Device
    have = open(out, newline='').read().replace('\r\n', '\n') if os.path.exists(out) else ''
    if have != text:
        print('windows/source/pc_device_proxy.hpp is not generated from src/platform/pc_d3d9.hpp: run tools/gen_pc_device_proxy.py')
        sys.exit(1)
    print(len(lines), 'methods: current')
    sys.exit(0)
open(out, 'w', newline='\n').write(text)
print(len(lines), 'methods')
