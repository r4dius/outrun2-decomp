// Exercise the actual AREA display at every endpoint, including model switches
// and transition lanes. Cape's embedded arcade endpoint must have one owner.
#include "platform/race_area.hpp"
#include "platform/vehicle_model_draw.hpp"
#include "enhancements/node_lists.hpp"
#include "enhancements/xbox_stages.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <optional>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Fixture {
    platform::PcRaceMemory memory;
    platform::PcRaceAreaState area;
    std::array<std::uint8_t,0x200> car{};
    std::array<std::uint8_t,0x98> descriptor{},secondary{};
    bool time_attack{};
    std::vector<std::uint32_t> collision_paths;
    std::array<std::uint8_t,0x78> record{};
    std::array<std::uint8_t,4> mode{};
    std::array<std::uint8_t,0x64> network{};
    std::array<std::uint8_t,256> matrix_bytes{};
    driving::PcMatrixStack matrices{driving::Bytes(matrix_bytes.data(),matrix_bytes.size()),0,0,4};
    std::vector<platform::PcVehicleDrawCall> draws;
    static constexpr unsigned Car=0x20000000,Descriptor=0x21000000,Record=0x22000000;
    Fixture(unsigned stage,unsigned course,unsigned background,bool arcade){
        area.map(memory);memory.map(Car,car.data(),car.size());
        memory.map(Descriptor,descriptor.data(),descriptor.size());memory.map(0x23000000u,secondary.data(),secondary.size());memory.map(Record,record.data(),record.size());
        memory.map(0x780258,mode.data(),mode.size());memory.map(0x7f9460,network.data(),network.size());
        memory.put32(0x7d2e88,0x14);memory.put32(0x7d2e78,background);memory.put32(0x7d3188,Record);
        memory.put32(Descriptor,stage);memory.put32(Descriptor+4,course);
        memory.put16(Descriptor+0x5c,70);memory.put16(Descriptor+0x5e,538);
        memory.put16(Car+0x64,550);memory.put32(Car+0x68,0x123);
        memory.put32(0x635f2c,0x123);memory.put32(0x635f30,0);
        driving::pc_matrix_identity(matrices);driving::pc_matrix_get(matrices,memory.bytes(0x7d3190,64));
        context.emplace(platform::PcRaceContext{memory,matrices,[&](const platform::PcRaceCall& call){
            switch(call.pc){
            case 0x48b310:return time_attack?1u:0u;
            case 0x43dba0:collision_paths.push_back(call.args[0]);return 1u;
            case 0x440d10:case 0x440d30:case 0x43de50:case 0x4f11b0:case 0x4f0600:case 0x46fc30:return 0u;
            case 0x4872e0:case 0x451350:case 0x4957f0:case 0x495490:return 0u;
            default:throw std::runtime_error("Unexpected endpoint display service");}
        },&draws,nullptr,arcade});
    }
    std::optional<platform::PcRaceContext> context;
    unsigned run(unsigned token){
        draws.clear();platform::race_area_stage_draw_44e290(*context,Car,Descriptor);
        return unsigned(std::count_if(draws.begin(),draws.end(),[&](const auto& draw){return draw.pc==0x405360&&draw.args[0]==token;}));
    }
    unsigned nodes(unsigned token){
        for(const auto& d:draws)if(d.pc==0x405360&&d.args[0]==token)return d.args[2];
        throw std::runtime_error("Expected endpoint background draw");
    }
};
}
int main(){try{
    constexpr unsigned endpoints[][3]{{10,0x19,0x2d},{11,0x1a,0x2e},{12,0x1b,0x2f},
        {13,0x1c,0x30},{14,0x1d,0x31},{25,0xd7,0xe6},{26,0xd4,0xe3},
        {27,0xdd,0xec},{28,0xde,0xed},{29,0xdf,0xee}};
    for(const auto& e:endpoints){
        Fixture f(e[0],e[1],e[2],false);const auto token=e[2]<<16;
        check(f.run(token)==1,"Every PC endpoint retains its separate background");
        check(f.nodes(token)==0,"PC endpoints retain their full authored geometry");
        f.context->arcade_course_model=true;
        for(unsigned repeat=0;repeat<2;++repeat){
            check(f.run(token)==1,"Each endpoint keeps its necessary finish furniture");
            const auto nodes=f.nodes(token);
            if(e[0]==13){
                const auto* selected=enhancements::node_list_find(nodes);
                check(selected&&*selected==std::vector<std::uint16_t>{429,430,431,432,433,434,0xffff},
                      "Cape retains the gantry, cables and finish marking without duplicate terrain or crowd");
            }else check(nodes==0,"Other arcade endpoints retain their full authored backgrounds");
        }
        check(std::count_if(f.draws.begin(),f.draws.end(),[](const auto& d){return d.pc==0x405360&&d.args[0]==0x670000;})==1,
              "The endpoint banner remains present independently of the background");
        f.context->arcade_course_model=false;
        check(f.run(token)==1,"Switching back to PC immediately restores its necessary background");
        check(f.nodes(token)==0,"Model switching restores the complete PC endpoint");
        f.context->arcade_course_model=true;f.memory.put32(Fixture::Car+0x5c,1);f.memory.put16(Fixture::Car+0x64,100);
        check(f.run(token)==1,"A connector retains its background as the main course fades away");
        check(f.nodes(token)==0,"Connector scenery is never restricted to the finish gantry");
        check(f.matrices.depth==0&&f.matrices.current_offset==0,"Endpoint rendering balances matrix state");
    }
    Fixture other_bank(13,0x1c,0xf2,true);
    check(other_bank.run(0xf20000)==1,"An independent ending scene is not discarded by the Cape correction");
    Fixture before(13,0x1c,0x30,true);before.memory.put16(Fixture::Car+0x64,500);
    check(before.run(0x300000)==0&&before.draws.empty(),"Normal mid-course endpoint visibility is unchanged");
#if OR2_ENHANCEMENTS
    Fixture xbox(1,0x10,0x2d,false);xbox.time_attack=true;
    xbox.memory.put32(Fixture::Record+0x18,0x23000000u);
    xbox.memory.put32(0x23000000u+0x0c,0x12340000u);
    xbox.memory.put32(0x23000000u+4,0x223u);
    xbox.memory.put32(0x7d2e80,0x14);xbox.memory.put32(0x7d2e88,8);
    float end[6]{};enhancements::xbox_junction_set_token(0,0x23000000u,end);
    platform::race_area_stage_44cf00(*xbox.context);
    check(xbox.collision_paths.back()==0x12340000u,"Time Attack loads the Xbox junction collision");
    enhancements::xbox_junction_set_token(0,0u,end);
    platform::race_area_stage_44cf00(*xbox.context);
    check(xbox.collision_paths.back()==0x5a42f4u,"Normal Time Attack retains its shared fork collision");
    xbox.memory.put32(0x7d2e88,4);
    enhancements::xbox_goal_set_token(0x23000000u);
    platform::race_area_stage_44cf00(*xbox.context);
    check(xbox.memory.u32(0x7d2e88)==7,"A model-less Xbox goal still loads its collision and objects");
    enhancements::xbox_goal_set_token(0);
#endif
    std::printf("course_endpoint_background: %u checks across ten endpoints\n",checks);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
