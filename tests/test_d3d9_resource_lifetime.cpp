#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_scene_renderer.hpp"
#include <cstdio>
#include <cstdlib>
using outrun::platform::PcSoftD3D9Device;
static unsigned checks=0;
static void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct StableObjects final:PcSoftD3D9Device {
    StableObjects(RasterStorage storage=RasterStorage::Software):PcSoftD3D9Device(64,48,storage){}
    const void* address(unsigned h){return object(h);}
    std::size_t staging(unsigned h){const auto* o=object(h);return o?o->bytes.size():0;}
    std::size_t scratch(){return depth_.size()*sizeof(float)+stencil_.size();}
    bool consistent(){return targets_consistent();}
    unsigned texel(unsigned h){const auto* o=object(h);const auto& p=o->rgba[0][0];return unsigned(p[0])<<24|unsigned(p[1])<<16|unsigned(p[2])<<8|p[3];}
};
static void surface_storage_cases(){
    using Storage=PcSoftD3D9Device::RasterStorage;
    for(auto storage:{Storage::Software,Storage::Gpu}){
        StableObjects d(storage);const auto texture=d.create_texture(32,16,1,1,21,0);
        const auto surface=d.get_surface_level(texture,0),depth=d.create_depth_stencil_surface(32,16,75,0,0,0);
        check(d.staging(surface)==0&&d.staging(depth)==0,"GetSurface and CreateDepth do not allocate staging before lock");
        d.set_depth_stencil_surface(depth);d.set_render_target(0,surface);
        check(d.consistent(),"Matching depth metadata remains drawable in both storage modes");
        d.set_depth_stencil_surface(0);
        check(d.consistent(),"Depthless targets remain drawable");
        check(d.scratch()==(storage==Storage::Gpu?0u:32u*16u*5u),"Only software rendering allocates depthless raster scratch");
        if(storage==Storage::Software){d.clear(7,0xff112233,0.5f,7);
            check(d.rgba()[0]==0x11&&d.rgba()[1]==0x22&&d.rgba()[2]==0x33,"Software colour rendering stays intact");}
        // The upload path locks a texture after it has left the render target.
        d.set_render_target(0,PcSoftD3D9Device::BackBuffer);
        unsigned pitch=0;auto* data=d.lock_rect(surface,pitch);
        check(data&&pitch==128&&d.staging(surface)==32u*16u*4u,"Lazy staging preserves pitch and size");
        data[0]=0x12;data[1]=0x34;data[2]=0x56;data[3]=0x78;d.unlock_rect(surface);
        d.set_render_target(0,PcSoftD3D9Device::BackBuffer);
        check(d.texel(texture)==0x56341278,"Lazy LockRect preserves BGRA-to-RGBA upload conversion");
        d.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
        check(d.consistent(),"Back buffer depth is restored in both storage modes");
        d.release(surface);d.release(texture);d.release(depth);
        check(d.live_objects()==0&&d.errors.empty(),"Surface ownership is unchanged by lazy storage");
    }
    for(bool depthless:{false,true}){
        StableObjects gpu(Storage::Gpu);if(depthless)gpu.set_depth_stencil_surface(0);
        StableObjects software;software.adopt(gpu);
        check(software.consistent()&&software.scratch()==64u*48u*5u,"GPU-to-software API switch restores raster storage");
        StableObjects next(Storage::Gpu);next.adopt(software);next.set_depth_stencil_surface(0);
        const auto texture=next.create_texture(8,8,1,1,21,0),surface=next.get_surface_level(texture,0);
        next.set_render_target(0,surface);
        check(next.consistent(),"Software-to-GPU API switch preserves metadata validation");
        next.set_render_target(0,PcSoftD3D9Device::BackBuffer);next.release(surface);next.release(texture);
    }
}

int main(){
    surface_storage_cases();
    PcSoftD3D9Device d(64,48);
    for(unsigned cycle=0;cycle<100;++cycle){
        auto b=d.create_vertex_buffer(128,0,0,0);
        d.set_stream_source(0,b,0,16);d.release(b);
        check(d.buffer_size(b)==128,"bound buffer retains ownership");
        d.set_stream_source(0,0,0,0);
        check(d.lock(b,0,4,0)==nullptr,"released buffer cannot be locked");
        auto t=d.create_texture(32,32,1,1,21,0);
        d.set_texture(0,t);d.release(t);
        auto saved=d.get_texture(0);d.set_texture(0,0);
        check(d.live_objects()==1,"GetTexture retains texture after unbind");
        d.release(saved);check(d.live_objects()==0,"texture released after GetTexture reference");
        t=d.create_cube_texture(16,1,1,21,0);
        auto s=d.get_cube_map_surface(t,0,0),again=d.get_cube_map_surface(t,0,0);
        check(s==again,"surface identity stable");
        d.release(t);d.release(again);
        const auto back=d.get_render_target(0);
        d.set_render_target(0,s);d.release(s);
        d.clear(1u,0xff112233u,1.f,0);
        check(d.rgba().size()==16u*16*4&&d.rgba()[0]==0x11,"surface and parent retained while bound");
        d.set_render_target(0,back);d.release(back);
        check(d.live_objects()==0,"restoring target frees surface and parent texture");
        auto depth=d.create_depth_stencil_surface(64,48,21,0,0,0);
        d.set_depth_stencil_surface(depth);d.release(depth);
        saved=d.get_depth_stencil_surface();d.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
        check(d.live_objects()==1,"GetDepthStencilSurface retains ownership");
        d.release(saved);check(d.live_objects()==0,"depth surface freed");
    }
    // GetSurfaceLevel churn grows the monotonic handle table. Existing
    // records must retain their addresses and stale handles remain invalid.
    {StableObjects stable;const auto texture=stable.create_texture(1,1,1,0,21,0);
        const auto address=stable.address(texture);unsigned last=texture;
        for(unsigned i=0;i<20000;++i){const auto surface=stable.get_surface_level(texture,0);
            check(surface>last,"Surface handles never alias released objects");last=surface;
            check(stable.address(texture)==address,"Live resource address survives surface churn");
            stable.release(surface);check(!stable.address(surface),"Released surface stays invalid");}
        stable.release(texture);check(stable.live_objects()==0,"Churn releases all live resources");}
    auto pending=d.create_texture(8,8,1,1,21,0);
    {
        outrun::platform::PcSceneRenderer scene(d);
        check(scene.texture_swap_406630(0x1230000,pending),"deferred swap owns reference");
        check(scene.texture_swap_406630(0x1230000,pending),"same deferred swap preserves reference");
        d.release(pending);unsigned width=0,height=0;
        check(d.texture_level_size(pending,0,width,height),"deferred swap retains producer texture");
    }
    unsigned width=0,height=0;
    check(!d.texture_level_size(pending,0,width,height),"scene shutdown releases unapplied swap");
    check(d.errors.empty(),"no D3D9 errors across repeated cycles");
    std::printf("D3D9 renderer resources: %u checks passed\n",checks);
}
