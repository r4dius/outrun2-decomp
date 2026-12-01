"""Compile the shared ordered-surface transport with real D3DCompile SM4.1."""
from pathlib import Path
import argparse
import ctypes
import hashlib
import importlib.util
import json

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('surface_generator',ROOT/'tools/generate_switch_surface_batch.py')
generator=importlib.util.module_from_spec(spec);spec.loader.exec_module(generator)

def compile_shader(source,entry,target):
    dll=ctypes.WinDLL('d3dcompiler_47.dll')
    call=dll.D3DCompile;pointer=ctypes.c_void_p
    call.argtypes=[pointer,ctypes.c_size_t,ctypes.c_char_p,pointer,pointer,ctypes.c_char_p,ctypes.c_char_p,ctypes.c_uint,ctypes.c_uint,ctypes.POINTER(pointer),ctypes.POINTER(pointer)]
    call.restype=ctypes.c_long
    code=pointer();errors=pointer();raw=source.encode('utf8')
    hr=call(raw,len(raw),b'surface_batch',None,None,entry.encode(),target.encode(),1<<15,0,ctypes.byref(code),ctypes.byref(errors))
    def read(blob):
        vtable=ctypes.cast(blob,ctypes.POINTER(ctypes.POINTER(pointer))).contents
        data=ctypes.WINFUNCTYPE(pointer,pointer)(vtable[3])(blob)
        size=ctypes.WINFUNCTYPE(ctypes.c_size_t,pointer)(vtable[4])(blob)
        return ctypes.string_at(data,size)
    def release(blob):
        if blob:
            vtable=ctypes.cast(blob,ctypes.POINTER(ctypes.POINTER(pointer))).contents
            ctypes.WINFUNCTYPE(ctypes.c_uint,pointer)(vtable[2])(blob)
    try:
        message=read(errors).decode('utf8',errors='replace') if errors else ''
        if hr<0:raise AssertionError(f'{entry}/{target}: HRESULT {hr}: {message}')
        binary=read(code)
        return {'entry':entry,'target':target,'compiled_bytes':len(binary),'bytecode_sha256':hashlib.sha256(binary).hexdigest(),'warnings':message}
    finally:release(code);release(errors)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vertex-source',type=Path,default=ROOT/'switch/shaders/pc_spec_vs_26_vsh.glsl')
    parser.add_argument('--pixel-source',type=Path,default=ROOT/'switch/shaders/pc_spec_ps14_163_fsh.glsl')
    parser.add_argument('--pixel-no-discard-source',type=Path,default=ROOT/'switch/shaders/pc_spec_ps14_163_nd_fsh.glsl')
    parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    programs=generator.hlsl_programs(args.vertex_source.read_text(),args.pixel_source.read_text(),args.pixel_no_discard_source.read_text())
    compiled=[compile_shader(programs[name],entry,target) for name,entry,target in [('vertex','vs_surface','vs_4_1'),('pixel','ps_main','ps_4_1'),('pixel_nd','ps_main','ps_4_1')]]
    def pin(path):return {'path':str(path.resolve()),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    result={'scope':'Actual D3DCompile compilation; not GPU execution, complete scene validation or native Switch gain.',
            'programs':compiled,'inputs':[pin(args.vertex_source),pin(args.pixel_source),pin(args.pixel_no_discard_source),pin(ROOT/'tools/generate_switch_surface_batch.py'),pin(ROOT/'tools/generate_hlsl_shaders.py'),pin(Path(__file__))]}
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))

if __name__=='__main__':main()
