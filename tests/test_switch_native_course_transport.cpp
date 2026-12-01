// Port: the Switch relay's native course transport (switch_d3d9_relay.cpp NativeCourseTransport)
// against the recording test device (tests/support/switch_relay_owner_stub): admission per mesh pass,
// refusals before anything is queued, copies of every borrowed range at commit, ordered replay,
// handle references held from registration to retirement.
#include "switch_d3d9_relay.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::platform;
using namespace outrun::switch_runtime;
namespace nca=outrun::platform::native_course_api;
namespace outrun::enhancements {void performance_core_poll(){}}
namespace {
unsigned checks;
void need(bool condition,const char* text){++checks;if(!condition)throw std::runtime_error(text);}
PcNativeCourseDraw draw_of(std::uint32_t vb,std::uint32_t ib,std::uint32_t material,std::uint32_t frames=1u){
    PcNativeCourseDraw d;d.vertex_buffers={vb,0,0,0};d.index_buffer=ib;d.stride=36;d.frames=frames;d.material=material;
    d.geometry.draw.base_vertex=2;d.geometry.vertices=4;d.geometry.range.start=0;d.geometry.range.count=2;return d;
}
}
int main(){try{
    SwitchD3D9Device device;
    {
    SwitchD3D9Relay relay(device);std::string error;
    need(relay.start(error),"Switch relay worker did not start");
    auto* transport=relay.native_course_transport();need(transport!=nullptr,"Relay offers no native course transport");
    const auto vb=relay.create_vertex_buffer(4*36,0,0,1),ib=relay.create_index_buffer(6,0,0x65,1);
    const auto vb2=relay.create_vertex_buffer(4*36,0,0,1);
    // One object: mesh 0 (two draws, materials 0 and 1), mesh 1 (animated: refused), mesh 2 (FFP material 2: refused).
    auto bank=std::make_shared<PcNativeCourseBank>();bank->objects.resize(1);auto& object=bank->objects[0];
    object.materials.resize(3);object.meshes.resize(4);
    for(auto& m:object.meshes)m.valid=true;
    object.meshes[0].draws[0]={draw_of(vb,ib,0),draw_of(vb2,ib,1)};
    {auto animated=draw_of(vb,ib,0,2u);animated.vertex_buffers={vb,vb2,0,0};object.meshes[1].draws[0]={animated};}
    object.meshes[0].draws[1]={draw_of(vb2,ib,1)};                    // an alpha-pass draw
    object.meshes[3].draws[0]={draw_of(vb,ib,0,2u)};                  // animated, second frame buffer missing
    object.meshes[2].draws[0]={draw_of(vb,ib,2)};
    std::vector<nca::MaterialProgram> programs(3);
    for(std::uint32_t k=0;k<3;++k){programs[k].object=0;programs[k].material=k;programs[k].vertex_shader=0x11;programs[k].pixel_shader=0x22;programs[k].declaration=0x33;}
    programs[1]=programs[0];programs[1].material=1;          // an alias of program 0: interned
    programs[0].textures={vb,0,0};                            // stage 0 textured (any live handle serves)
    programs[1].textures={vb,0,0};
    programs[2].vertex_shader=0;programs[2].pixel_shader=0;   // fixed function: refused in slice 1
    relay.drain();   // the creations above are queued packets until here
    const auto vb_refs=device.references(vb);
    nca::Registration registration;
    need(transport->register_owner(bank,programs,registration)==nca::Refusal::None,"Registration refused");
    need(transport->capabilities()==(nca::OpaquePass|nca::AlphaPass|nca::AnimatedStreams|nca::SamplerOverrides),"Capabilities");
    need(registration.mesh_status.size()==1&&registration.mesh_status[0].size()==4,"Admission map shape");
    need(registration.mesh_status[0][0][0]==nca::Refusal::None,"Static mesh not admitted");
    need(registration.mesh_status[0][0][1]==nca::Refusal::None,"Alpha pass not admitted");
    need(registration.mesh_status[0][1][0]==nca::Refusal::None,"Animated mesh with its frame buffers not admitted");
    need(registration.mesh_status[0][3][0]==nca::Refusal::UnsupportedResources,"Animated mesh without its frame buffers admitted");
    need(registration.mesh_status[0][2][0]==nca::Refusal::UnsupportedProgram,"FFP mesh admitted");
    need(device.native_course_owners.size()==1,"Device owner not registered");
    const auto& owner=device.native_course_owners.begin()->second;
    need(owner.programs.size()==1,"Identical program descriptors not interned");
    need(owner.meshes[0][0][0].size()==2&&owner.meshes[0][0][0][1].program==0u,"Alias does not share the program index");
    need(device.references(vb)>vb_refs,"Registered vertex buffer not referenced");
    // Refusals queue nothing.
    nca::Context context;context.render_target=SwitchD3D9Device::BackBuffer;context.depth_target=SwitchD3D9Device::DepthBuffer;
    nca::Ticket ticket;
    context.pass=2;need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::UnsupportedPass,"Unknown pass reserved");context.pass=0;
    auto stale=registration.owner;++stale.generation;need(transport->reserve(stale,context,4,ticket)==nca::Refusal::StaleOwner,"Stale owner reserved");
    need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::None,"Reservation refused");
    nca::Instance bad;bad.object=0;bad.mesh=3;
    need(!transport->commit(ticket,&bad,1),"Unadmitted mesh committed");
    need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::None,"Second reservation refused");
    nca::SamplerOverride inactive{1,3,7};nca::DrawInputs inactive_draw;inactive_draw.draw=0;inactive_draw.samplers=&inactive;inactive_draw.sampler_overrides=1;
    nca::Instance inactive_instance;inactive_instance.object=0;inactive_instance.mesh=0;inactive_instance.draws=&inactive_draw;inactive_instance.draw_inputs=1;
    need(!transport->commit(ticket,&inactive_instance,1),"Inactive-stage sampler override committed");
    relay.drain();need(device.native_course_batches.empty(),"A refused commit queued work");
    // A committed batch owns copies of every borrowed range.
    need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::None,"Third reservation refused");
    float words[8]={1,2,3,4,5,6,7,8};nca::Constants constants{nca::Stage::Vertex,10,2,words};
    nca::RenderOverride bias{0x2f,0x12345678u};nca::SamplerOverride anisotropy{0,10,4};
    nca::DrawInputs inputs;inputs.draw=1;inputs.render=&bias;inputs.render_overrides=1;inputs.samplers=&anisotropy;inputs.sampler_overrides=1;
    nca::Instance instance;instance.object=0;instance.mesh=0;instance.constants=&constants;instance.constant_ranges=1;instance.draws=&inputs;instance.draw_inputs=1;
    need(transport->commit(ticket,&instance,1),"Admitted batch refused");
    words[0]=-1;bias.value=0;anisotropy.value=0;   // the caller reuses its storage at once
    relay.drain();
    need(device.native_course_batches.size()==1,"Committed batch not replayed once");
    need(device.native_course_owners.begin()->second.meshes[0][1][0].size()==1&&device.native_course_owners.begin()->second.meshes[0][1][0][0].frames==2u&&
         device.native_course_owners.begin()->second.meshes[0][1][0][0].vertex_buffers[1]==vb2,"Animated frame buffers not registered");
    const auto& batch=device.native_course_batches[0];
    need(batch.instances.size()==1&&batch.instances[0].constants.size()==1,"Instance constants not copied");
    const auto& k0=batch.constants[batch.instances[0].constants.begin];
    need(batch.values[k0.offset]==1.f&&k0.first==10u,"Constant words not copied before return");
    need(batch.instances[0].draws.size()==1,"Draw inputs not copied");
    const auto& in0=batch.inputs[batch.instances[0].draws.begin];
    need(in0.render.size()==1&&batch.render[in0.render.begin].second==0x12345678u,"Render override not copied");
    need(in0.samplers.size()==1&&batch.samplers[in0.samplers.begin][2]==4u,"Sampler override not copied");
    need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::None,"Animated reservation refused");
    nca::Instance animated_instance;animated_instance.object=0;animated_instance.mesh=1;animated_instance.animation_frame=7;
    need(transport->commit(ticket,&animated_instance,1),"Animated batch refused");
    context.pass=1;need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::None,"Alpha reservation refused");context.pass=0;
    nca::Instance alpha_instance;alpha_instance.object=0;alpha_instance.mesh=0;
    need(transport->commit(ticket,&alpha_instance,1),"Alpha batch refused");
    relay.drain();
    need(device.native_course_batches.size()==3&&device.native_course_batches[1].instances[0].animation_frame==7u,"Animation frame not copied");
    need(device.native_course_batches[2].pass==1u,"Alpha batch pass not kept");
    // Retirement releases what registration referenced.
    transport->retire(registration.owner);
    need(device.native_course_owners.empty()&&device.native_course_retired==1,"Owner not retired");
    if(device.references(vb)!=vb_refs)std::fprintf(stderr,"refs before %u after %u\n",vb_refs,device.references(vb));
    need(device.references(vb)==vb_refs,"Retirement did not release the references");
    need(transport->reserve(registration.owner,context,4,ticket)==nca::Refusal::StaleOwner,"Retired owner reserved");
    }
    std::printf("switch native course transport: %u checks passed\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"switch native course transport: %s\n",e.what());return 1;}}
