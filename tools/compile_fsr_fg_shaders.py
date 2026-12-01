#!/usr/bin/env python3
"""Compile the pinned AMD analytical frame interpolation/optical flow GLSL.

FP32, conventional depth, unjittered render-resolution motion and SDR.
The console owns presentation; no AMD replacement swapchain is linked.
"""
import argparse,subprocess,shutil
from pathlib import Path
from compile_fsr31_shaders import reflect,emit_blob

FI=('reconstruct_and_dilate','setup','reconstruct_previous_depth','game_motion_vector_field',
    'optical_flow_vector_field','disocclusion_mask','frameinterpolation','compute_inpainting_pyramid',
    'inpainting','compute_game_vector_field_inpainting_pyramid','debug_view')
OF=('prepare_luma','compute_luminance_pyramid','generate_scd_histogram','compute_scd_divergence',
    'compute_optical_flow_advanced_pass_v5','filter_optical_flow_pass_v5','scale_optical_flow_advanced_pass_v5')
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--sdk',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--compiler',default='glslangValidator');p.add_argument('--validator',default='spirv-val');a=p.parse_args()
 gpu=a.sdk/'sdk/include/FidelityFX/gpu';a.output.parent.mkdir(parents=True,exist_ok=True)
 overlay=a.output.parent/'fg_gpu';shutil.copytree(gpu/'frameinterpolation',overlay/'frameinterpolation',dirs_exist_ok=True)
 # AMD uses output alpha as an inpainting weight until the last pass. Our
 # presentation/HUD target is opaque SDR, so finalize alpha for every pixel,
 # including pixels whose interpolation required no inpainting.
 header=overlay/'frameinterpolation/ffx_frameinterpolation_inpainting.h';code=header.read_text()
 old='if (bWriteColor)\n    {\n        StoreFrameinterpolationOutput'
 assert code.count(old)==1;header.write_text(code.replace(old,'{\n        StoreFrameinterpolationOutput'))

 # Preserve the geometry's previous depth. Copying current Z into the
 # previous frame misclassifies occlusions when the camera approaches roads
 # or foreground objects. Prioritize splats at their midpoint depth too.
 def patch(name, old, new):
  header=overlay/'frameinterpolation'/name;code=header.read_text()
  assert code.count(old)==1,(name,old);header.write_text(code.replace(old,new))
 callbacks='ffx_frameinterpolation_callbacks_glsl.h'
 patch(callbacks,'#if defined(FFX_FRAMEINTERPOLATION_BIND_SRV_INPUT_MOTION_VECTORS)','''#ifdef FFX_FRAMEINTERPOLATION_BIND_SRV_INPUT_DEPTH
    FfxFloat32 LoadInputPreviousDepth(FfxInt32x2 p) { return texelFetch(r_input_depth, p, 0).y; }
#endif
#ifdef FFX_FRAMEINTERPOLATION_BIND_SRV_INPUT_MOTION_VECTORS''')
 patch(callbacks,'#ifdef FFX_FRAMEINTERPOLATION_BIND_SRV_RECONSTRUCTED_DEPTH_PREVIOUS_FRAME','''#ifdef FFX_FRAMEINTERPOLATION_BIND_SRV_DILATED_DEPTH
    FfxFloat32x2 LoadDilatedDepthPair(FfxInt32x2 p) { return texelFetch(r_dilated_depth,p,0).xy; }
    FfxFloat32 LoadDilatedMidpointDepth(FfxInt32x2 p) {
        FfxFloat32x2 z=texelFetch(r_dilated_depth,p,0).xy;
        FfxFloat32 a=DeviceToViewSpaceTransformFactors().x;
        return a+2.0*(z.x-a)*(z.y-a)/min(-1.e-8,z.x+z.y-2.0*a);
    }
#endif
#ifdef FFX_FRAMEINTERPOLATION_BIND_SRV_RECONSTRUCTED_DEPTH_PREVIOUS_FRAME''')
 patch(callbacks,'FFX_FRAMEINTERPOLATION_BIND_UAV_DILATED_DEPTH, r32f','FFX_FRAMEINTERPOLATION_BIND_UAV_DILATED_DEPTH, rg32f')
 patch(callbacks,'void StoreDilatedDepth(FFX_PARAMETER_IN FfxInt32x2 iPxPos, FFX_PARAMETER_IN FfxFloat32 val)','void StoreDilatedDepth(FFX_PARAMETER_IN FfxInt32x2 iPxPos, FFX_PARAMETER_IN FfxFloat32x2 val)')
 patch(callbacks,'FfxFloat32x4(val, 0.0, 0.0, 0.0));','FfxFloat32x4(val, 0.0, 0.0));')
 prepare='ffx_frameinterpolation_reconstruct_dilated_velocity_and_previous_depth.h'
 patch(prepare,'StoreDilatedDepth(iPxLrPos, fDilatedDepth);','FfxFloat32 previousDepth=LoadInputPreviousDepth(iNearestDepthCoord);\n    StoreDilatedDepth(iPxLrPos, FfxFloat32x2(fDilatedDepth,previousDepth));')
 patch(prepare,'ReconstructPrevDepth(iPxLrPos, fDilatedDepth, fDilatedMotionVector, RenderSize());','ReconstructPrevDepth(iPxLrPos, previousDepth, fDilatedMotionVector, RenderSize());')
 patch('ffx_frameinterpolation_game_motion_vector_field.h','LoadDilatedDepth(iPxPos + iDistortionPixelOffset);','LoadDilatedMidpointDepth(iPxPos + iDistortionPixelOffset);')
 patch('ffx_frameinterpolation_reconstruct_previous_depth.h','LoadDilatedDepth(iPxPos + iDistortionPixelOffset);','LoadDilatedMidpointDepth(iPxPos + iDistortionPixelOffset);')
 patch('ffx_frameinterpolation_disocclusion_mask.h',
  '    const FfxFloat32 fDepthClipInterpolatedToPrevious   = 1.0f - ComputeDepthClip(0, fDepthUv + gameMv.fMotionVector, fDilatedDepth);\n    const FfxFloat32 fDepthClipInterpolatedToCurrent    = 1.0f - ComputeDepthClip(1, fDepthUv - gameMv.fMotionVector, fDilatedDepth);',
  '''    // The two source cameras see different device Z for the same moving
    // surface. Compare each endpoint to depth in that endpoint's view.
    FfxInt32x2 source=FfxInt32x2((fDepthUv-gameMv.fMotionVector)*RenderSize());
    source=clamp(source,FfxInt32x2(0),RenderSize()-FfxInt32x2(1));
    FfxFloat32x2 z=LoadDilatedDepthPair(source);
    const FfxFloat32 fDepthClipInterpolatedToPrevious = 1.0f - ComputeDepthClip(0, fDepthUv + gameMv.fMotionVector, z.y);
    const FfxFloat32 fDepthClipInterpolatedToCurrent = 1.0f - ComputeDepthClip(1, fDepthUv - gameMv.fMotionVector, z.x);''')

 out=['// Generated from pinned AMD shaders; preserve the AMD MIT license.','#include "ffx_shader_blobs.h"','#include <cstdint>','#include <cstring>']
 for effect,passes,prefix in [('frameinterpolation',FI,'fi'),('opticalflow',OF,'of')]:
  labels=[]
  for i,name in enumerate(passes):
   if effect=='frameinterpolation':file='ffx_frameinterpolation_pass.glsl' if name=='frameinterpolation' else 'ffx_frameinterpolation_'+name+'_pass.glsl'
   else:file='ffx_opticalflow_'+name+('.glsl' if name.endswith('_v5') else '_pass.glsl')
   source=a.sdk/'sdk/src/backends/vk/shaders'/effect/file;binary=a.output.parent/(prefix+str(i)+'.spv')
   flags={'FFX_GLSL':1,'FFX_GPU':1,'FFX_HALF':0,'FFX_FRAMEINTERPOLATION_OPTION_LOW_RES_MOTION_VECTORS':1,
          'FFX_FRAMEINTERPOLATION_OPTION_JITTERED_MOTION_VECTORS':0,'FFX_FRAMEINTERPOLATION_OPTION_INVERTED_DEPTH':0}
   cmd=[a.compiler,'-V','--target-env','vulkan1.1','-S','comp','-Os','-I'+str(overlay),'-I'+str(overlay/effect),'-I'+str(gpu),'-I'+str(gpu/effect),'-o',str(binary)]
   cmd += ['-D'+k+'='+str(v) for k,v in flags.items()];cmd.append(str(source))
   r=subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
   if r.returncode:raise RuntimeError(r.stdout.decode(errors='replace'))
   subprocess.run([a.validator,'--target-env','vulkan1.1',str(binary)],check=True)
   data=binary.read_bytes();reflection=reflect(data)
   for group in reflection.values():
    for j,(n,b,c,s) in enumerate(group):
     n={'cbFI_t':'cbFI','cbInpaintingPyramid_t':'cbInpaintingPyramid','cbOF_t':'cbOF','cbOpticalFlow_t':'cbOF','cbSPD_t':'cbSPD'}.get(n,n)
     group[j]=(n,b,c,s)
   label=prefix+str(i);emit_blob(out,label,data,reflection);labels.append('&'+label)
   print(f'AMD FG {effect} {i}: validated',flush=True)
  out.append('static const FfxShaderBlob* '+prefix+'_blobs[]={'+','.join(labels)+'};')
 out.append('''FfxErrorCode or2GetFrameGenerationBlob(FfxEffect effect,FfxPass pass,FfxBindStage stage,std::uint32_t options,FfxShaderBlob* out){
 if(!out||stage!=FFX_BIND_COMPUTE_SHADER_STAGE)return FFX_ERROR_INVALID_ARGUMENT;
 if(effect==FFX_EFFECT_FRAMEINTERPOLATION&&pass<11&&options==1){std::memcpy(out,fi_blobs[pass],sizeof(*out));return FFX_OK;}
 if(effect==FFX_EFFECT_OPTICALFLOW&&pass<7&&options==0){std::memcpy(out,of_blobs[pass],sizeof(*out));return FFX_OK;}
 return FFX_ERROR_INVALID_ARGUMENT;
}''')
 a.output.write_text('\n'.join(out)+'\n')
if __name__=='__main__':main()
