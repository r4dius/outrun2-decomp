// Deferred prefixes and trusted packets preserve draw order and LAST state.
#include "platform/pc_surface_batch_runtime.hpp"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
namespace {int fail_allocation=-1;}
void* operator new(std::size_t bytes){if(fail_allocation>=0&&fail_allocation--==0)throw std::bad_alloc();if(auto* p=std::malloc(bytes?bytes:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}void operator delete(void* p,std::size_t)noexcept{std::free(p);}
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Device:PcD3D9StateDevice {
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return nullptr;}
    void unlock(std::uint32_t)override{}
    std::uint32_t create_vertex_declaration(const PcVertexElement*)override{return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest&)override{return 0;}
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*)override{return 0;}
    void release(std::uint32_t)override{}
    struct Draw {PcSurfaceDeviceSnapshot state;std::array<std::uint32_t,6> args;};
    std::vector<Draw> draws;unsigned attempts{};bool accept{};
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        draws.emplace_back();draws.back().state.capture(*this);draws.back().args={type,std::uint32_t(base),min,vertices,start,count};return true;
    }
    bool try_draw_surface_batch(const PcSurfaceBatch& packet)override{
        ++attempts;check(pc_surface_batch_valid(packet),"Native attempt received an invalid packet");
        const auto& last=packet.records[packet.record_count-1u];
        check(!std::memcmp(vs_constants[7].data(),last.blend.data(),16)&&!std::memcmp(vs_constants[37].data(),last.light_direction.data(),16)&&
            !std::memcmp(vs_constants[64].data(),last.wvp.data(),64)&&textures[0]==packet.textures[last.material]&&
            sampler[0]==packet.samplers[last.material],"Native attempt did not enter with LAST state");
        return accept;
    }
};
bool equal(const PcSurfaceDeviceSnapshot& a,const PcSurfaceDeviceSnapshot& b){return a.material==b.material&&a.vertex_shader==b.vertex_shader&&
    a.declaration==b.declaration&&a.indices==b.indices&&!std::memcmp(a.constants.data(),b.constants.data(),sizeof a.constants)&&
    !std::memcmp(a.streams.data(),b.streams.data(),sizeof a.streams);}
struct Fixture {
    Device device;PcSurfaceBatchRuntime runtime;
    const std::uint32_t vertex[18]{0xfffe0101,1,0x800f0000,0xa0e40007,2,0x800f0000,0x80e40000,0xa0e40025,
        20,0xc00f0000,0x90e40000,0xa0e40040,2,0xd00f0000,0x80e40000,0xa0e40014,0xffff,0};
    const std::uint32_t pixel[5]{0xffff0101,1,0x800f0000,0x90e40000,0xffff},declaration[4]{0,0x01020000,0xff,0x00110000};
    const std::uint16_t indices[10]{0,1,2,2,3,4,0,2,3,4};
    Fixture(){device.vertex_shader=15;device.pixel_shader=16;device.declaration=17;device.indices=14;device.textures[0]=100;
        device.render[8]=3;device.render[9]=2;device.render[195]=0xb7000000;
        device.streams[0]={10,0,36};device.streams[1]={11,0,36};device.sampler[0][2]=1;
    }
    PcSurfaceDrawView view(unsigned number){PcSurfaceDrawView d;d.context=1;
        d.state={&device.render,&device.sampler,&device.stage,&device.textures,device.ps_constants.data(),device.vs_constants.data()};
        d.vertex_tokens={vertex,17};d.pixel_tokens={pixel,5};d.declaration_words={declaration,4};
        d.vertex_buffers={10,11,12,13};d.vertex_bytes=8*36;d.index_buffer=14;d.vertex_shader=15;d.pixel_shader=16;d.declaration=17;
        d.original_indices=reinterpret_cast<const std::uint8_t*>(indices);d.original_index_bytes=sizeof indices;
        d.range={0,8,number?6u:0u,number?2u:4u};d.frame0=number%4;d.frame1=(number+1)%4;d.transport_supported=true;return d;
    }
    void dynamic(unsigned number){device.textures[0]=100+number%2;device.sampler[0][2]=number%2?3:1;
        device.vs_constants[7]={float(number),-.0f,0,0};device.vs_constants[37]={float(number*2),.25f,.5f,0};
        for(unsigned i=0;i<4;++i)device.vs_constants[64+i]={float(number+i),1,2,3};
        device.vs_constants[17][0]=float(number+50);device.streams[0]={10+number%4,0,36};device.streams[1]={10+(number+1)%4,0,36};
    }
    void append(unsigned number){dynamic(number);check(runtime.plan.append(view(number)),"Compatible original draw was rejected");
        if(!number)runtime.anchor.capture(device);
    }
};
void split_restore(bool native,bool accepted,unsigned records){
    Fixture f;f.device.accept=accepted;for(unsigned i=0;i<records;++i)f.append(i);
    // State after a future incompatible draw has already run its handlers.
    f.device.render[195]^=1;f.device.vs_constants[20][2]=9.f;f.device.ps_constants[3][1]=-.0f;f.device.textures[3]=77;
    f.device.pixel_shader=99;f.device.vertex_shader=98;f.device.declaration=97;f.device.indices=96;f.device.streams[2]={95,4,16};
    PcSurfaceDeviceSnapshot future;future.capture(f.device);
    const bool result=f.runtime.execute(f.device,native);PcSurfaceDeviceSnapshot after;after.capture(f.device);
    check(equal(after,future),"Deferred prefix changed the later caller's full logical mirror");
    check(result==(native&&accepted&&records>1),"Transport acceptance differs");
    check(f.device.attempts==unsigned(native&&records>1),"Native attempt count differs");
    check(f.device.draws.size()==((native&&accepted&&records>1)?0u:records),"Prefix lost or duplicated original reference draws");
    for(unsigned i=0;i<f.device.draws.size();++i){const auto& draw=f.device.draws[i];
        check(draw.state.material.render[195]==0xb7000000&&draw.state.material.shader==16&&draw.state.vertex_shader==15&&draw.state.declaration==17,
            "Deferred prefix inherited a later incompatible shared state");
        check(draw.state.constants[7][0]==float(i)&&draw.state.constants[37][0]==float(i*2)&&draw.state.constants[64][0]==float(i),"Per-draw constants were changed");
        check(draw.args==std::array<std::uint32_t,6>{5,0,0,8,i?6u:0u,i?2u:4u},"Original fallback arguments were changed");
    }
}
void trusted_reservation(){
    Fixture reference,fast;for(unsigned i=0;i<16;++i)reference.append(i);
    check(fast.runtime.plan.prepare_capacity(16,16*7),"Packet preflight reservation failed");
    fail_allocation=0;fast.append(0);auto sampler=fast.device.sampler[0];sampler[2]=3;
    check(fast.runtime.plan.define_material(1,101,sampler),"Second proven material rejected");
    for(unsigned i=1;i<16;++i){fast.dynamic(i);PcSurfaceRecord record{};
        std::memcpy(record.wvp.data(),fast.device.vs_constants[64].data(),64);record.blend=fast.device.vs_constants[7];record.light_direction=fast.device.vs_constants[37];
        record.frame0=i%4;record.frame1=(i+1)%4;record.material=i%2;
        const auto draw=fast.view(i);check(fast.runtime.plan.append_proven(draw.range,draw.original_indices,draw.original_index_bytes,record),"Reserved proven append failed");
    }
    check(fail_allocation==0,"Trusted appends attempted an allocation after the first anchor");fail_allocation=-1;
    const auto a=reference.runtime.plan.packet(),b=fast.runtime.plan.packet();
    check(a.record_count==b.record_count&&a.index_count==b.index_count&&a.textures==b.textures&&a.samplers==b.samplers&&
        !std::memcmp(a.records,b.records,a.record_count*sizeof(PcSurfaceRecord))&&!std::memcmp(a.ranges,b.ranges,a.record_count*sizeof(PcSurfaceRange))&&
        !std::memcmp(a.encoded_indices,b.encoded_indices,a.index_count*4u),"Trusted source plan differs from complete live-state planning");
    auto candidate=reference.view(0);reference.device.vs_constants[12][0]=1.f;
    check(!reference.runtime.plan.append(candidate)&&reference.runtime.plan.last_rejection==PcSurfaceBatchPlan::Rejection::SharedConstants,
        "Port vertex fog C12 changed without splitting a packet");
    PcSurfaceDeviceSnapshot before;before.capture(fast.device);fast.runtime.execute_trusted(fast.device,false);
    PcSurfaceDeviceSnapshot after;after.capture(fast.device);check(equal(before,after),"Trusted LAST-state replay changed the caller mirror");
}
}
int main(){try{
    for(bool native:{false,true})for(bool accepted:{false,true})for(unsigned records:{1u,2u,7u})split_restore(native,accepted,records);
    trusted_reservation();
    for(unsigned fail=0;fail<7;++fail){Fixture f;fail_allocation=int(fail);const bool prepared=f.runtime.plan.prepare_capacity(512,80000);fail_allocation=-1;
        check(!prepared&&!f.runtime.plan.size()&&f.device.draws.empty(),"Failed optional reservation issued a draw or accepted partial work");}
    std::printf("Surface runtime: %u checks passed\n",checks);return 0;
}catch(const std::exception& error){fail_allocation=-1;std::fprintf(stderr,"Surface runtime: %s\n",error.what());return 1;}}
