#include "platform/diagnostic_wireframe.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_render_queue.hpp"
#include "platform/pc_pmt_records.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using namespace outrun::platform;
namespace gd=outrun::platform::gameplay_diag;
unsigned checks;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"Wireframe: %s\n",message);std::exit(1);}}
struct Vertex {float x,y,z,rhw;std::uint32_t colour;};

unsigned hidden_red(unsigned mode,bool front_first,bool transparent=false){
    using namespace d3d9;
    PcSoftD3D9Device device(32,32);device.clear(7,0xff000000,1,0);
    device.set_fvf(0x44);device.set_render_state(RS_CULLMODE,CULL_NONE);
    device.set_texture_stage_state(0,1,2);device.set_texture_stage_state(0,2,0); // diffuse
    device.set_texture_stage_state(0,4,2);device.set_texture_stage_state(0,5,0);
    const Vertex far[]{{4,12,.8f,1,0xffff0000},{28,12,.8f,1,0xffff0000},{16,28,.8f,1,0xffff0000}};
    const Vertex front[]{{9,9,.2f,1,0xff00ff00},{23,9,.2f,1,0xff00ff00},{23,23,.2f,1,0xff00ff00},{9,23,.2f,1,0xff00ff00}};
    const char* commands[]{"diag wireframe off","diag wireframe visible","diag wireframe all"};
    gd::command(commands[mode]);gd::frame_begin(16,1000);
    auto draw=[&](const Vertex* data,unsigned type,unsigned primitives){
        const auto before=device.render;const auto stages=device.stage;const auto shader=device.pixel_shader;
        check(diagnostic_wire_draw(device,true,[&]{device.draw_primitive_up(type,primitives,data,sizeof(Vertex));}),"diagnostic draw handled");
        check(device.render==before&&device.stage==stages&&device.pixel_shader==shader,"render, texture-stage and shader state restored");
    };
    auto foreground=[&]{
        device.set_render_state(RS_ZWRITEENABLE,transparent?0:1);
        device.set_render_state(RS_ALPHABLENDENABLE,transparent?1:0);
        draw(front,6,2);
        device.set_render_state(RS_ZWRITEENABLE,1);device.set_render_state(RS_ALPHABLENDENABLE,0);
    };
    if(front_first){foreground();draw(far,4,1);}else{draw(far,4,1);foreground();}
    unsigned red=0;
    for(unsigned y=11;y<21;++y)for(unsigned x=11;x<21;++x){const auto at=(y*32+x)*4;const auto& pixels=device.rgba();if(mode==2u?(pixels[at+1]>100&&pixels[at+2]>80):(pixels[at]>100&&pixels[at+1]<50))++red;}
    check(device.errors.empty(),"software draw succeeds");
    return red;
}

void culling(){
    using namespace outrun;
    using namespace pmt_records;
    std::array<std::uint8_t,0x280> bytes{};
    PmtObject object{};object.nodes=0x80;object.meshes=0x200;std::memcpy(bytes.data()+0x18,&object,sizeof object);
    PmtNode node{};node.flags=1;node.matrix=node.child=node.sibling=-1;node.centre[2]=10;node.radius=1;
    node.sibling=1;std::memcpy(bytes.data()+0x80,&node,sizeof node);
    node.sibling=-1;std::memcpy(bytes.data()+0x80+sizeof node,&node,sizeof node);
    PcModelBank bank{1,{bytes.data(),bytes.size()},1};
    std::array<std::uint8_t,256> arena{};driving::PcMatrixStack matrices{{arena.data(),arena.size()},0,0,4};driving::pc_matrix_identity(matrices);
    PcRenderView view{};const float identity[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};std::memcpy(view.view_95d860.data(),identity,sizeof identity);
    view.frustum_95bf40={-1,1,-1,1,1,200};
    view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    PcRenderQueue opaque,alpha;render_queues_reset_405160(opaque,alpha);
    PcRenderContext context{opaque,alpha,view,matrices,[&](unsigned id){return id==1?&bank:nullptr;}};
    driving::CourseProbe centre{};std::int32_t lod{};
    gd::command("diag wireframe visible");gd::frame_begin(16,2000);
    check(!render_node_visible_404b00(context,{bytes.data()+0x80,sizeof node},centre,lod),"visible mode retains ordinary frustum rejection");
    gd::command("diag wireframe all");gd::frame_begin(16,3000);
    check(render_node_visible_404b00(context,{bytes.data()+0x80,sizeof node},centre,lod)&&lod==0,"all mode bypasses frustum and projected-size LOD");
    alpha.capacity=alpha.matrix_capacity=1;
    std::uint16_t empty=0xffffu;
    render_object_405360(context,0x10000,0,{reinterpret_cast<std::uint8_t*>(&empty),2},0,-1,0);
    check(alpha.count==2&&alpha.capacity>=2,"all mode grows the queue and walks resident nodes outside the authored section list");
    alpha.count=alpha.matrix_count=0;gd::command("diag wireframe off");gd::frame_begin(16,3500);
    node.centre[2]=-10;node.sibling=-1;std::memcpy(bytes.data()+0x80,&node,sizeof node);context.lod_threshold_8999b8=10;
    render_object_405360(context,0x10000,0,{nullptr,0},0,-1,0);
    check(alpha.count==1&&alpha.capacity==1&&alpha.matrix_capacity==1,"ordinary queue limits return after leaving all-resident mode");
}

int main(){
    check(hidden_red(1,false)==0,"foreground fill hides an earlier rear wireframe");
    check(hidden_red(1,true)==0,"normal depth hides a later rear wireframe");
    check(hidden_red(2,true)>0,"all mode reveals the rear geometry");
    check(hidden_red(1,true,true)>0,"non-depth-writing transparency is not an opaque occluder");
    PcSoftD3D9Device device(16,16);const auto state=device.render;bool emitted=false;
    {gd::DebugUiScope ui;check(!diagnostic_wire_draw(device,true,[&]{emitted=true;}),"debug UI never becomes wireframe");}
    check(!emitted&&device.render==state,"UI filtering leaves device state untouched");
    const std::uint32_t shader_tokens[]{0xffff0101u,1u,0x800f0000u,0xa0e40000u,0xffffu};
    const auto shader=device.create_pixel_shader(shader_tokens);device.set_pixel_shader(shader);const auto stages=device.stage;
    gd::command("diag wireframe all");gd::frame_begin(16,1500);
    try{diagnostic_wire_draw(device,true,[]{throw std::runtime_error("test");});}catch(const std::runtime_error&){}
    check(device.render==state&&device.stage==stages&&device.pixel_shader==shader&&diagnostic_wire_detail::nesting==0,"exceptions restore state and recursion guard");
    gd::wireframe_supported=false;check(!gd::command("diag wireframe visible"),"unsupported backend rejects non-solid mode without rendering failure");gd::wireframe_supported=true;
    culling();gd::preset(0);gd::frame_begin(32,4000);
    check(gd::wireframe==0,"All on also restores solid rendering");
    std::printf("Gameplay wireframe: %u checks; depth, draw order, transparency, state lifetime, UI and CPU culling\n",checks);
}
