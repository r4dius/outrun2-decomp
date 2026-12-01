#include "platform/psp_stage_runtime.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_render_queue.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "driving/pc_driving.hpp"
#include "system/perf.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <set>
#include <stdexcept>
#include <zlib.h>

namespace outrun::platform::psp {
namespace {
std::unique_ptr<Archive> archive;
std::set<std::string> stages;
Sink sink;
std::atomic<std::uint64_t> batch_count{0},node_count{0},tick_count{0},image_count{0};
std::string lower(std::string s){for(char& c:s){if(c=='\\')c='/';else if(c>='A'&&c<='Z')c+=32;}while(!s.empty()&&s.front()=='/')s.erase(s.begin());while(s.rfind("./",0)==0)s.erase(0,2);return s;}
bool absolute(const std::string& s){return !s.empty()&&(s.front()=='/'||s.find(':')!=std::string::npos);}
std::string joined(const std::string& root,const std::string& s){return absolute(s)?s:root+"/"+s;}
std::array<float,3> point(const Matrix& m,const std::array<float,3>& p){return {p[0]*m[0]+p[1]*m[4]+p[2]*m[8]+m[12],p[0]*m[1]+p[1]*m[5]+p[2]*m[9]+m[13],p[0]*m[2]+p[1]*m[6]+p[2]*m[10]+m[14]};}
float f32(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
}
bool configure(const std::string& root,const std::string& home,bool gxm,std::string& message){
    // The r3 section transition lost the scenery on hardware. Native rendering
    // remains an explicit experiment until the full transition is validated.
    archive.reset();stages.clear();bool on=true;std::string path="ALL.PSP";
    if(auto* f=std::fopen((home+"/options.ini").c_str(),"rb")){
        char b[1024];while(std::fgets(b,sizeof b,f)){std::string l=b;while(!l.empty()&&(l.back()=='\r'||l.back()=='\n'||l.back()==' '))l.pop_back();const auto e=l.find('=');if(e==std::string::npos)continue;auto k=lower(l.substr(0,e)),v=l.substr(e+1);
            if(k=="psp_native")on=v!="0";
            else if(k=="psp_archive")path=v;
            else if(k=="psp_native_stages"){stages.clear();v=lower(v);std::size_t at=0;while(at<v.size()){const auto end=v.find(',',at);stages.insert(v.substr(at,end==std::string::npos?end:end-at));if(end==std::string::npos)break;at=end+1;}}
        }std::fclose(f);
    }
    if(!on){message="PSP native renderer disabled (psp_native=0)";return false;}
    if(!gxm){message="PSP native renderer requires the sceGxm backend";return false;}
    auto a=std::make_unique<Archive>();std::string error;
    if(!a->open(joined(root,path),error)){message="PSP native renderer inactive: "+error;return false;}
    archive=std::move(a);message="PSP native archive opened; stages=";for(const auto& s:stages)message+=s+",";return true;
}
ReadResult read_asset(const std::string& relative,bool inflated,std::vector<std::uint8_t>& bytes,std::string& error){
    if(!archive)return ReadResult::unhandled;
    auto rel=lower(relative);
    if(rel.rfind("stage/",0)!=0)return ReadResult::unhandled;
    const auto slash=rel.find('/',6);if(slash==std::string::npos)return ReadResult::unhandled;
    const auto stage=rel.substr(6,slash-6);if(!stages.count("*")&&!stages.count(stage))return ReadResult::unhandled;
    const std::string stem="stage/"+stage+"/cs_cs_"+stage;
    const bool pmt=rel==stem+"_pmt.sz",bin=rel==stem+"_bin.sz";
    if(!pmt&&!bin)return ReadResult::unhandled;
    if(!backend_ready()){error="PSP native asset requested before its GXM renderer was installed";return ReadResult::failed;}
    std::vector<std::uint8_t> raw;if(!archive->read(rel.substr(0,rel.size()-3),raw,error))return ReadResult::failed;
    if(pmt){bytes=std::move(raw);return ReadResult::ready;}
    if(!section_owner_image(raw,bytes,error))return ReadResult::failed;
    if(!inflated){uLongf n=compressBound(uLong(bytes.size()));std::vector<std::uint8_t> compressed(n);if(compress2(compressed.data(),&n,bytes.data(),uLong(bytes.size()),1)!=Z_OK){error="PSP section transport compression failed";return ReadResult::failed;}compressed.resize(n);bytes=std::move(compressed);}
    return ReadResult::ready;
}
void set_sink(Sink s){sink=std::move(s);}
bool backend_ready(){return bool(sink);}
Statistics statistics(){return {batch_count.load(),node_count.load(),tick_count.load(),image_count.load()};}
void note_ticks(unsigned n){tick_count.fetch_add(n,std::memory_order_relaxed);}
void note_image(){image_count.fetch_add(1,std::memory_order_relaxed);}
void queue_object(PcRenderContext& c,const Model& model,std::uint32_t resource,std::uint32_t oi,driving::Bytes list,int opaque,int mirror,float opacity){
    OR2_PERF_ZONE("PSP native queue section");
    if(oi>=model.objects.size())throw std::runtime_error("PSP stage object outside model");
    const auto& object=model.objects[oi];Matrix outer{},view{};std::memcpy(outer.data(),c.matrices.current().data(),64);std::memcpy(view.data(),c.view.view_95d860.data(),64);
    auto& q=opaque?c.opaque:c.alpha;
    auto add=[&](unsigned index,Matrix world,std::uint32_t section_flags){
        if(index>=object.nodes.size())throw std::runtime_error("PSP section node outside model");
        const auto& n=object.nodes[index];if(n.matrix>=0)world=multiply(object.matrices[unsigned(n.matrix)],world);
        if(n.flags&0x800u)throw std::runtime_error("PSP native billboard node requires its camera-facing transform");
        auto centre=point(multiply(world,view),n.centre);
        const float scale=std::sqrt(std::max({world[0]*world[0]+world[1]*world[1]+world[2]*world[2],world[4]*world[4]+world[5]*world[5]+world[6]*world[6],world[8]*world[8]+world[9]*world[9]+world[10]*world[10]}));
        const float radius=n.radius*scale;const auto& f=c.view.frustum_95bf40;const auto& p=c.view.planes_95bf58;
        if(centre[2]-radius> -f[4]||centre[2]+radius< -f[5])return;
        if(p[0][0]*centre[0]+p[0][2]*centre[2]>radius||p[1][0]*centre[0]+p[1][2]*centre[2]>radius||p[2][1]*centre[1]+p[2][2]*centre[2]>radius||p[3][1]*centre[1]+p[3][2]*centre[2]>radius)return;
        int exponent=-126;if(centre[2]!=0.f){const float size=(-1.f/f[3]/centre[2])*f[4]*radius;std::uint32_t bits;std::memcpy(&bits,&size,4);exponent=127-int((bits>>23)&255);if(exponent>=c.lod_threshold_8999b8)return;}
        const int lod=(n.flags&16u)?std::clamp(exponent-n.lod_bias-1,0,3):0;
        const auto mesh=n.mesh[unsigned(lod)];if(mesh<0)return;
        if(q.count==q.entries.size()){const auto capacity=std::max<std::size_t>(256,q.entries.size()*2);if(capacity>65536)throw std::runtime_error("PSP draw queue too large");q.entries.resize(capacity);q.capacity=unsigned(capacity);}
        if(q.matrix_count==q.matrices.size()){q.matrices.resize(std::max<std::size_t>(256,q.matrices.size()*2));q.matrix_capacity=unsigned(q.matrices.size());}
        const auto slot=q.matrix_count++;std::memcpy(q.matrices[slot].data(),world.data(),64);auto& e=q.entries[q.count++];e.fill(0);std::memcpy(&e[0],&centre[2],4);e[1]=slot;e[2]=1;e[3]=resource<<16;e[4]=resource;e[5]=oi;e[6]=index;e[7]=std::uint32_t(mesh);std::memcpy(&e[8],&opacity,4);e[13]=NativeEntry|(mirror?1u:0u)|section_flags;e[14]=(resource<<16)|oi;
    };
    if(list.size())for(std::size_t at=0;;at+=2){const auto id=std::uint16_t(list.i16(at));if(id==65535)break;add(id&0x7fffu,outer,(id&0x8000u)?0x40000000u:0u);}
    else{
        std::vector<std::uint8_t> visited(object.nodes.size());
        auto walk=[&](auto&& self,int index,Matrix world,unsigned depth)->void{
            for(;index>=0;index=object.nodes[unsigned(index)].sibling){if(unsigned(index)>=object.nodes.size()||depth>64||visited[unsigned(index)]++)throw std::runtime_error("PSP cyclic node hierarchy");const auto& n=object.nodes[unsigned(index)];add(unsigned(index),world,0);auto child_world=n.matrix>=0?multiply(object.matrices[unsigned(n.matrix)],world):world;if(n.child>=0)self(self,n.child,child_world,depth+1);}
        };if(!object.nodes.empty())walk(walk,0,outer,0);
    }
    if(c.immediate_8999b0){c.immediate_8999b0=0;if(!c.flush_4052c0)throw std::runtime_error("PSP native immediate flush missing");c.flush_4052c0();}
}
bool FlushBatch::add(PcRenderQueue& q,const std::array<std::uint32_t,15>& e,unsigned pass){
    if(!(e[13]&NativeEntry)){flush();return false;}
    if(!c_.psp_bank)throw std::runtime_error("PSP native bank callback absent");
    auto model=c_.psp_bank(e[4]);if(!model||e[5]>=model->objects.size()||e[6]>=model->objects[e[5]].nodes.size()||e[1]>=q.matrix_count)throw std::runtime_error("PSP native queue entry invalid");
    const auto& node=model->objects[e[5]].nodes[e[6]];if(!(node.flags&(pass?2u:1u)))return true;
    if(pass_!=pass){flush();frame_.reset();pass_=pass;}
    if(!frame_){
        frame_=std::make_shared<Frame>();auto& tf=c_.g.transform();frame_->view=render_state::load(tf.slot[0]);frame_->projection=render_state::load(tf.slot[1]);frame_->texture_projection=render_state::load(tf.slot[5]);frame_->ambient=render_state::load4(tf.ambient);
        for(unsigned i=0;i<5;++i)if(tf.light_enabled[i])for(unsigned k=0;k<3;++k)frame_->ambient[k]+=f32(tf.light[i].ambient[k]);
        if(tf.light_enabled[0]){frame_->light_colour=render_state::load4(tf.light[0].diffuse);for(unsigned k=0;k<3;++k)frame_->light_direction[k]=f32(tf.light[0].direction[k]);}
        using namespace d3d9;auto colour=c_.device.get_render_state(RS_FOGCOLOR);frame_->fog_colour={float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,1};
        frame_->fog={f32(c_.device.get_render_state(RS_FOGSTART)),f32(c_.device.get_render_state(RS_FOGEND)),f32(c_.device.get_render_state(RS_FOGDENSITY)),float(c_.device.get_render_state(RS_FOGENABLE))};
        const auto& p=c_.g.pass(pass);frame_->colour_write=p.colour_write;frame_->z_write=p.z_write;frame_->frame=c_.g.animation().clock;
    }
    Submission s;s.model=std::move(model);s.frame=frame_;s.object=e[5];s.node=e[6];s.mesh=e[7];s.pass=pass;s.flags=e[13];s.opacity=f32(e[8]);std::memcpy(s.world.data(),q.matrices[e[1]].data(),64);submissions_.push_back(std::move(s));return true;
}
void FlushBatch::flush(){
    if(submissions_.empty())return;
    if(!sink)throw std::runtime_error("PSP native backend not installed");
    batch_count.fetch_add(1,std::memory_order_relaxed);node_count.fetch_add(submissions_.size(),std::memory_order_relaxed);sink(std::move(submissions_));submissions_.clear();
}
}
