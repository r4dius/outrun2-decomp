#include "driving/pc_common_control.hpp"
#include "driving/pc_car_services.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>
#if defined(OR2_TEST_ROAD_NATIVE)
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <memory>
#endif
using namespace outrun::driving;
namespace {
unsigned checks{},cases{},stage_calls{},route_calls{},sample_calls{};
void require(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
using Event=std::array<std::uint8_t,0x1100>;
using Matrix=std::array<std::uint8_t,64>;
template<std::size_t... I>
auto views(std::array<std::array<std::uint8_t,0x1800>,sizeof...(I)>& storage,std::index_sequence<I...>){
    return std::array<Bytes,sizeof...(I)>{Bytes(storage[I].data(),storage[I].size())...};
}
struct Samples {
    std::array<std::array<std::uint8_t,0x1800>,6> p{};
    std::array<std::array<std::uint8_t,0x1800>,12> s{};
    std::array<Bytes,6> primary=views(p,std::make_index_sequence<6>{});
    std::array<Bytes,12> secondary=views(s,std::make_index_sequence<12>{});
    Samples(){
        for(const auto* blocks:{&primary})for(auto v:*blocks){
            v.put16(0,PcRoadTableMagic);
            for(unsigned i=0;i<900;++i){v.put16(4+i*6,0);v.put16(6+i*6,0);v.put16(8+i*6,0);}
        }
        for(auto v:secondary){v.put16(0,PcRoadTableMagic);for(unsigned i=0;i<900;++i){v.put16(4+i*6,0);v.put16(6+i*6,0);v.put16(8+i*6,0);}}
    }
    PcRoadSampleTables tables() const{return {primary.data(),primary.size(),secondary.data(),secondary.size()};}
};
Matrix identity(){Matrix out{};Bytes m(out.data(),out.size());for(unsigned i=0;i<4;++i)m.putf(i*20,1.f);return out;}
PcGetRoadOfsInputs input(unsigned stage,bool classifier,bool success){
    PcGetRoadOfsInputs in{};in.cache.selector_result=-1;in.cache.query_success=success;
    in.lane={2.25f,0x30,std::int32_t(stage),1000,1};in.use_lane_classifier=classifier;
    Bytes q(in.cache.query_output.data(),in.cache.query_output.size());
    const CourseProbe corners[4]={{-5,0,-10},{5,0,-10},{-5,0,10},{5,0,10}};
    const unsigned offsets[4]={0x24,0x30,0x3c,0x48};
    for(unsigned k=0;k<4;++k){q.putf(offsets[k],corners[k].x);q.putf(offsets[k]+4,corners[k].y);q.putf(offsets[k]+8,corners[k].z);}
    return in;
}
Event event(PcGetRoadOfsInputs& in,int type,unsigned flags,unsigned position,float x,bool cached){
    Event out{};Bytes e(out.data(),out.size());
    e.puti(0x1c0,3);e.puti(0x5c,type);e.puti(0x60,100);e.put16(0x64,std::uint16_t(position));e.put8(0x66,1);
    e.put32(0x68,0x12345678);e.put8(4,std::uint8_t(flags));e.putf(0x14,x);e.putf(0x18,1);e.putf(0x1c,0);e.putf(0xb08,8);
    e.put32(0x264,0xdeadbeef);e.put32(0x268,0xdeadbeef);e.puti(0x27c,99);
    if(cached){in.cache.selector_result=3;e.puti(0x10d0,3);std::memcpy(out.data()+0x10c0,out.data()+0x5c,16);std::memcpy(out.data()+0x105c,in.cache.query_output.data(),in.cache.query_output.size());}
    return out;
}
struct Prepared {
    PcRoadLaneInputs values;const Samples& samples;unsigned stages{},routes{},views{};bool forbid{};
    PcGetRoadOfsServices services(){return {this,
        [](void* u,PcRoadLaneInputs& out){auto& p=*static_cast<Prepared*>(u);++p.stages;if(p.forbid)throw std::runtime_error("unused stage input evaluated");out.stage_unique=p.values.stage_unique;out.rolling_reference=p.values.rolling_reference;},
        [](void* u,PcRoadLaneInputs& out){auto& p=*static_cast<Prepared*>(u);++p.routes;if(p.forbid)throw std::runtime_error("unused route input evaluated");out.route_width=p.values.route_width;out.route_flags=p.values.route_flags;},
        [](void* u){auto& p=*static_cast<Prepared*>(u);++p.views;if(p.forbid)throw std::runtime_error("unused samples evaluated");return p.samples.tables();}};}
};
void compare(Samples& samples,unsigned stage,bool classifier,bool success,bool cached,int type,unsigned flags,unsigned pos,float x){
    auto in=input(stage,classifier,success);auto old=event(in,type,flags,pos,x,cached);auto next=old;
    auto matrix=identity();const Bytes m(matrix.data(),matrix.size());
    Prepared prepared{in.lane,samples};auto lazy=in;lazy.lane={};lazy.lane.protected_gate_value=1;
    get_road_ofs_4a4010({old.data(),old.size()},in,m,samples.tables());
    get_road_ofs_4a4010({next.data(),next.size()},lazy,m,{},prepared.services());
    require(old==next,"lazy preparation changes event side effects");
    const Bytes e(old.data(),old.size());const bool used=success||cached;
    const bool outside=used&&e.i32(0x27c)!=0;
    const bool gate=outside&&road_stage_gate_44f0f0(std::int32_t(stage),std::uint16_t(pos),1000,1)!=0;
    require(prepared.stages==unsigned(used&&(outside||(classifier&&type==0))),"stage preparation reaches an unused branch");
    require(prepared.routes==unsigned(used&&!outside&&classifier&&(flags&1u)&&type!=1),"width preparation reaches an unused branch");
    require(prepared.views==unsigned(gate),"sample preparation reaches an unused branch");
    stage_calls+=prepared.stages;route_calls+=prepared.routes;sample_calls+=prepared.views;++cases;
}
void skipped_exception(Samples& samples,bool success){
    auto in=input(0,false,success);auto out=event(in,1,0,1,0,false);auto matrix=identity();
    Prepared p{in.lane,samples};p.forbid=true;
    get_road_ofs_4a4010({out.data(),out.size()},in,{matrix.data(),matrix.size()},{},p.services());
    require(!p.stages&&!p.routes&&!p.views,"unconsumed throwing input invoked");
}
void used_exception(Samples& samples){
    auto in=input(0,true,true);auto out=event(in,0,1,1,0,false);auto matrix=identity();
    Prepared p{in.lane,samples};p.forbid=true;bool caught=false;
    try{get_road_ofs_4a4010({out.data(),out.size()},in,{matrix.data(),matrix.size()},{},p.services());}catch(const std::runtime_error&){caught=true;}
    require(caught&&p.stages==1,"consumed input exception is hidden");
    require(Bytes(out.data(),out.size()).u32(0x264)!=0xdeadbeef,"completed road arithmetic was rolled back by later exception");
}
#if defined(OR2_TEST_ROAD_NATIVE)
void native_cached(Samples& samples,int type,unsigned flags,bool classifier,float x){
    auto c=std::make_unique<outrun::platform::NativeRuntimeContext>();
    auto& area=outrun::platform::native_race_area(*c);auto& memory=area.memory;
    auto matrix=identity();memory.map(0x7d2da0,matrix.data(),matrix.size());memory.map(0x7d3190,matrix.data(),matrix.size());
    std::array<std::uint8_t,4> stage{},zero{},pointer{};Bytes(pointer.data(),4).put32(0,0x1000);
    memory.map(0x1000,stage.data(),4);memory.map(0x7d33c4,zero.data(),4);memory.map(0x7d33bc,zero.data(),4);memory.map(0x7d2df4,pointer.data(),4);
    // No rolling-reference mapping: stage zero never consumes that word.
    auto in=input(0,classifier,true);auto reference=event(in,type,flags,1,x,true),actual=reference;
    if(classifier&&(flags&1u)&&type!=1){
        const auto arena=area.road_arena();std::array<std::uint8_t,16> place{};std::memcpy(place.data(),reference.data()+0x5c,16);place[0xa]=2;
        std::array<std::uint8_t,128> storage{};PcMatrixStack stack{{storage.data(),storage.size()},0,0,2};pc_matrix_identity(stack);
        in.lane.route_width=float(pc_route_width_479d90({place.data(),place.size()},0,3,arena,{matrix.data(),matrix.size()},{matrix.data(),matrix.size()},stack).value);
        in.lane.route_flags=pc_route_flags_46f7a0({reference.data(),reference.size()},arena);
    }
    get_road_ofs_4a4010({reference.data(),reference.size()},in,{matrix.data(),matrix.size()},samples.tables());
    std::array<std::uint8_t,128> storage{};PcMatrixStack stack{{storage.data(),storage.size()},0,0,2};pc_matrix_identity(stack);std::string error;
    const bool ok=outrun::platform::native_get_road_ofs_4a4010(*c,memory,{actual.data(),actual.size()},stack,classifier,error);
    require(ok&&actual==reference,"native lazy wrapper differs from eager explicit inputs");
}
#endif
}
int main(){try{
    Samples samples;
    for(unsigned stage:{0u,0x1cu,0x3au})for(bool classifier:{false,true})for(bool success:{false,true})for(bool cached:{false,true})
        for(int type:{0,1,2})for(unsigned flags:{0u,1u})for(unsigned pos:{1u,100u,600u})for(float x:{-20.f,0.f,20.f,std::numeric_limits<float>::quiet_NaN()})
            compare(samples,stage,classifier,success,cached,type,flags,pos,x);
    skipped_exception(samples,false);skipped_exception(samples,true);used_exception(samples);
#if defined(OR2_TEST_ROAD_NATIVE)
    for(int type:{0,1,2})for(unsigned flags:{0u,1u})for(bool classifier:{false,true})for(float x:{-20.f,0.f,20.f})native_cached(samples,type,flags,classifier,x);
#endif
    std::printf("Road input liveness: %u byte-identical cases, %u checks; stage=%u route=%u samples=%u (eager would prepare each in every case)\n",cases,checks,stage_calls,route_calls,sample_calls);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Road input liveness FAIL: %s\n",e.what());return 1;}}
