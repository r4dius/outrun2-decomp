"""Additional motion/depth shader variants for the common FSR adapter.

Original shader variants are left intact: FSR-off draws retain their old cost.
"""
import re

def add_fsr_sources(sources, native, constant_count):
    fix = '''layout(std140,set=0,binding=16) uniform VsFix { vec4 clip_fix; vec4 fsr_meta; };
layout(location=11) out vec4 fsr_current;
layout(location=12) out vec4 fsr_previous;
'''
    cpu = sources['pc.vert'].replace('void main(){',fix+'void main(){')
    cpu = cpu.replace('gl_Position=vec4(p.x,-p.y,p.z,p.w);',
                      'fsr_current=fsr_previous=vec4(p.x,-p.y,p.z,p.w);gl_Position=fsr_current;gl_Position.xy+=clip_fix.zw*p.w;')
    sources['pc_fsr.vert'] = cpu
    prior_inputs = ''.join(f'layout(location={16+i}) in vec4 previous_v{i};\n' for i in range(16))
    before, main = native.split('void main(){',1)
    before = before.replace(f'vec4 C[{constant_count}];',f'vec4 C[{constant_count*2}];')
    before = before.replace('layout(std140,set=0,binding=16) uniform VsFix{vec4 clip_fix;};',fix)
    # C references are all scalar/vector indexing in the recovered equations.
    before = re.sub(r'C\[([^\]]+)\]',lambda m: m[0] if m[1]==str(constant_count*2) else f'C[(historic?{constant_count}:0)+('+m[1]+')]',before)
    before=before.replace('vec4 R[12];','bool historic=false;vec4 R[12];')
    before += prior_inputs
    main = main.replace('    gl_Position=vec4(oPos.x+clip_fix.x*oPos.w,-oPos.y+clip_fix.y*oPos.w,oPos.z,oPos.w);',
        '    fsr_current=vec4(oPos.x+clip_fix.x*oPos.w,-oPos.y+clip_fix.y*oPos.w,oPos.z,oPos.w);\n    gl_Position=fsr_current;gl_Position.xy+=clip_fix.zw*oPos.w;')
    main = main.rsplit('}',1)[0]+'''if(fsr_meta.z<=0.0){fsr_previous=fsr_current;return;}
historic=true;
    for(int k=0;k<12;++k)R[k]=vec4(0.0);
''' + ''.join(f'V[{i}]=previous_v{i};if((colour_inputs & {1<<i})!=0)V[{i}]=V[{i}].zyxw;\n' for i in range(16))+'''
    oPos=vec4(0.0);oFog=vec4(1.0);oPts=vec4(0.0);oD[0]=vec4(0.0);oD[1]=vec4(0.0);
    for(int k=0;k<8;++k)oT[k]=vec4(0.0);
    // FSR_PREVIOUS_DISPATCH
''' + ''.join(f'if(instruction{i}>=0)run(instruction{i});\n' for i in range(32))+'''
    fsr_previous=vec4(oPos.x+clip_fix.x*oPos.w,-oPos.y+clip_fix.y*oPos.w,oPos.z,oPos.w);
    if(fsr_meta.z<=0.0)fsr_previous=fsr_current;
}
'''
    sources['native_fsr.vert']=before+'void main(){historic=false;'+main
    outputs='''
layout(location=11) in vec4 fsr_current;
layout(location=12) in vec4 fsr_previous;
layout(std140,set=0,binding=16) uniform VsFix {vec4 clip_fix;vec4 fsr_meta;};
// Alpha remains available to MRT blending even when the image stores only
// RG/R channels. Opaque pixels in alpha materials replace background metadata.
layout(location=1) out vec4 fsr_motion;
layout(location=2) out vec4 fsr_depth;
layout(location=3) out vec4 fsr_reactive;
void fsr_outputs(){
    bool valid=fsr_meta.z>0.0&&fsr_previous.w>0.00001&&fsr_current.w>0.00001;
    float alpha=clamp(out_colour.a,0.0,1.0);
    vec2 motion=valid?(fsr_previous.xy/fsr_previous.w-fsr_current.xy/fsr_current.w)*fsr_meta.xy*0.5:vec2(0.0);
    // Interpolation depth/motion describe an opaque surface. Composited
    // smoke/glass must not introduce a fictitious nearer surface which the
    // dilation pass would spread into neighbouring car/road pixels.
    float coverage=valid&&(fsr_meta.w<0.5||alpha>=0.999)?1.0:0.0;
    fsr_motion=vec4(motion,0.0,coverage);
    // Keep actual current and previous device Z, rather than transporting
    // current Z into the previous frame during interpolation reconstruction.
    float previous_depth=valid?clamp(fsr_previous.z/fsr_previous.w,0.0,1.0):gl_FragCoord.z;
    fsr_depth=vec4(gl_FragCoord.z,previous_depth,0.0,coverage);
    // Opaque texture alpha is not transparency. A stable blended pass must
    // also retain history: marking all blending as 1 discards temporal AA.
    float transparency=fsr_meta.w>0.5?clamp(1.0-out_colour.a,0.0,0.9):0.0;
    fsr_reactive=vec4(valid?transparency:1.0,0.0,0.0,alpha);
}
'''
    for kind in ('ffp','ps11','ps14'):
        source=sources[kind+'.frag']
        source=source.replace('void main(){',outputs+'void shade(){',1)
        source+='\nvoid main(){shade();fsr_outputs();}\n'
        sources[kind+'_fsr.frag']=source
