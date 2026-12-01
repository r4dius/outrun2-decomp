#include "enhancements/flagman_animations.hpp"
#include "platform/rob_motion.hpp"
#include "platform/rob_motion_engine.hpp"
#include "platform/rob_motion_tables.hpp"
#include "platform/rob_flag.hpp"
#include "platform/race_robots.hpp"
#include "driving/pc_matrix_stack.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <deque>
#include <zlib.h>
using namespace outrun;
namespace fm=enhancements::flagman;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static std::vector<std::uint8_t> read(const std::string& path){
    std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Cannot open "+path);
    return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
}
static std::vector<std::uint8_t> inflate(const std::vector<std::uint8_t>& packed){
    std::vector<std::uint8_t> raw(8u*1024u*1024u);uLongf n=raw.size();
    require(uncompress(raw.data(),&n,packed.data(),packed.size())==Z_OK,"Motion inflate failed");
    require(n>=4,"Motion size prefix missing");raw.resize(n);raw.erase(raw.begin(),raw.begin()+4);return raw;
}
struct Fixture{
    platform::PcRaceMemory m;
    platform::PcRobMotionTablesState tables;
    platform::PcRobMotionEngineState engine;
    platform::PcRobFlagState flag;
    platform::RobotHeap heap;
    driving::PcAllocatorStateStacks alloc;
    std::vector<std::uint8_t> bones,table,names;
    std::array<std::uint8_t,0xa4> motion{};
    std::array<std::uint8_t,64*128> matrix{};
    driving::PcMatrixStack stack{driving::Bytes(matrix.data(),matrix.size()),0,0,128};
    float step=1.f;
    static constexpr unsigned Bones=0x70000000,Table=0x70100000,Group=0x70200000,Motion=0x71000000;
    platform::PcRaceContext ctx{m,stack,{}};
    explicit Fixture(const std::string& game):bones(read(game+"/Common/bone.bin")),table(read(game+"/Common/motdata_table.bin")){
        tables.map(m);engine.map(m);flag.map(m);m.map(Bones,bones.data(),bones.size());m.map(Table,table.data(),table.size());
        m.map(Motion,motion.data(),motion.size());m.map(0x842114,reinterpret_cast<std::uint8_t*>(&step),4);
        platform::rob_motion_relocate_4f1f30(m,Table);m.put32(0x84d970,Table);m.put32(0x84d974,Bones);
        platform::rob_set_bone_4f1cf0(m,heap,alloc,Motion,Bones+4*16,Bones);
        m.putf(Motion+0x18,1.f);driving::pc_matrix_identity(stack);
    }
    void group(unsigned g,std::vector<std::uint8_t>& payload,unsigned count){
        m.map(Group,payload.data(),payload.size());m.put32(0x84dd68+g*4,Group);
        // Names are irrelevant to the pose, but SetMotion reads every name slot.
        const auto list=m.u32(Table+g*16+4);
        if(names.empty()){
            names.resize((count+fm::ExtraCount)*4);
            for(unsigned i=0;i<count;++i)fm::put32(names,i*4,m.u32(list+i*4));
            for(unsigned i=0;i<fm::ExtraCount;++i)fm::put32(names,(count+i)*4,m.u32(list));
            m.map(0x70400000,names.data(),names.size());m.put32(Table+g*16+4,0x70400000);
        }
    }
    std::array<float,fm::BoneCount*16> pose(unsigned id,float frame){
        require(platform::rob_motion_set_motion_4f2280(ctx,Motion,id)!=0,"Motion not loaded");
        platform::rob_motion_set_frame_4f1d30(ctx,Motion,frame);
        platform::rob_motion_calc_4f2520(ctx,Motion);
        require(stack.depth==0&&stack.current_offset==0,"Animation leaked the matrix stack");
        std::array<float,fm::BoneCount*16> out{};
        const auto at=m.u32(Motion+0x74);
        for(unsigned i=0;i<fm::BoneCount;++i)for(unsigned k=0;k<16;++k){
            const float v=m.f32(at+i*0x350+k*4);require(std::isfinite(v),"Non-finite bone matrix");out[i*16+k]=v;
        }
        return out;
    }
};
static void unit_checks(){
    for(float v:{-3.14f,-1.f,-.25f,0.f,.125f,1.f,1.24f,6.28f})
        require(std::abs(fm::unpack(fm::pack(v))-v)<.004f,"Compact key round trip failed");
    const std::array<std::uint32_t,6> retail={10,11,12,13,14,15};const fm::Ids extra={20,21,22,23,24};
    const unsigned expected[16]={10,11,10,20,12,13,12,21,14,15,14,22,10,23,10,24};
    for(unsigned i=0;i<fm::SequenceCount*2;++i)require(fm::sequence(retail,extra,i)==expected[i%fm::SequenceCount],"Cycle order changed");
    fm::Pose base{};for(auto& b:base)b[6]=b[7]=b[8]=1.f;
    for(bool mirrored:{false,true})for(unsigned clip=0;clip<fm::ExtraCount;++clip){
        const auto cues=fm::choreography(clip,base,mirrored);
        require(cues.front().pose==base&&cues.back().pose==base,"Clip must return to its entry stance");
        for(unsigned i=1;i<cues.size();++i)require(cues[i].frame>cues[i-1].frame,"Cue times must increase");
        for(const auto& cue:cues){
            require(std::min(cue.pose[31][1]-base[31][1],cue.pose[36][1]-base[36][1])<=.03f,"At least one foot must support the pose");
            for(const auto& b:cue.pose)for(float v:b)require(std::isfinite(v),"Authored pose is not finite");
        }
    }
    std::cout<<"PASS: compact keys, sixteen-slot cycle, ordered cues and closed poses\n";
}
static void control_checks(){
    platform::PcRaceMemory m;platform::PcRaceRobotState state;state.map(m);
    std::deque<std::array<std::uint8_t,4>> cells;
    auto cell=[&](unsigned address,unsigned value){cells.push_back({});m.map(address,cells.back().data(),4);m.put32(address,value);};
    std::array<std::uint8_t,0x120> camera{};
    std::array<std::uint8_t,0x200> car{};
    std::array<std::uint8_t,4> car_flags{};
    std::array<std::uint8_t,32> table{};
    std::array<std::uint8_t,4> names{};
    std::array<std::uint8_t,6> name={'s','t','a','r','t',0};
    m.map(0x10000000,camera.data(),camera.size());m.map(0x10001000,car.data(),car.size());
    m.map(0x10002000,table.data(),table.size());m.map(0x10003000,names.data(),names.size());
    m.map(0x10004000,name.data(),name.size());m.map(0x79fb50,car_flags.data(),car_flags.size());
    cell(0x78024c,0);cell(0x79f574,0x10000000);cell(0x799d18,0x10001000);
    cell(0x619a34,0);cell(0x6280c4,0xbf800000);cell(0x6282a4,0x40400000);
    cell(0x85a714,1);cell(0x84d970,0x10002000);
    for(unsigned at=0x5c15a0;at<0x5c15ac;at+=4)cell(at,0);
    m.putf(0x654850,100);m.putf(0x654854,10);m.putf(0x654858,.5f);
    m.put32(0x6547d8,0x10000);m.put32(0x6547ec,0x1234);m.put32(0x654800,0x5678);
    m.put32(0x10002014,0x10003000);m.put32(0x10003000,0x10004000);
    m.putf(0x100000f8+8,-5);
    const unsigned work=platform::PcRaceRobotState::WorkBase,mot=platform::PcRaceRobotState::MotionBase;
    m.put32(mot+0xa0,0x10004000);m.put32(0x82f11c,0x654760);
    std::array<unsigned,6> retail={10,11,12,13,14,15};
    for(unsigned i=0;i<6;++i)m.put32(0x654760+i*4,retail[i]);
    std::array<std::uint8_t,64*64> matrices{};
    driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,64};driving::pc_matrix_identity(stack);
    std::vector<unsigned> played;
    platform::PcRaceContext ctx{m,stack,[&](const platform::PcRaceCall& call){
        if(call.pc==0x4f2320)played.push_back(call.args[0]);
        else require(call.pc==0x49b2d0||call.pc==0x4f1e60||call.pc==0x4f2520||call.pc==0x5147d0,"Unexpected flagman service");
        return 0u;
    }};
    for(bool extended:{false,true}){
        ctx.flagman_extra_motions=extended?fm::Ids{20,21,22,23,24}:fm::Ids{};
        played.clear();m.put32(0x82f5e8,0);
        const unsigned count=extended&&fm::Enabled?fm::SequenceCount:6;
        for(unsigned i=0;i<count*2;++i){
            m.put32(mot+8,4);platform::race_robot_flagman_control_488820(ctx,work);
            require(played.back()==(extended&&fm::Enabled?fm::sequence(retail,ctx.flagman_extra_motions,i):retail[i%6]),"Race callback selected the wrong clip");
        }
        require(m.u32(0x82f5e8)==0,"Race callback did not wrap the cycle");
        const auto before=played.size();m.putf(0x100000f8+8,-200);
        platform::race_robot_flagman_control_488820(ctx,work);
        require(played.size()==before&&m.u32(0x82f5e8)==0,"Hidden flagman advanced the cycle");
        m.putf(0x100000f8+8,-5);m.put32(0x82f5e4,1);
        platform::race_robot_flagman_control_488820(ctx,work);
        require(played.size()==before,"Runaway flagman resumed the idle cycle");
        m.put32(0x82f5e4,0);m.put32(mot+8,0);car_flags[0]=1;
        m.putf(0x10001014+8,-5);
        for(unsigned i=0;i<16;++i)m.putf(0x100010b0+i*4,(i==0||i==10)?-1.f:(i==5||i==15)?1.f:0.f);
        m.putf(0x100010b0+56,-5);
        platform::race_robot_flagman_control_488820(ctx,work);
        require(m.u32(0x82f5e4)==1&&played.back()==0x1234,"Approaching car did not interrupt with the original runaway clip");
        m.put32(0x82f5e4,0);car_flags[0]=0;
    }
    std::cout<<"PASS: race callback cycles, visibility freeze and approaching-car interruption\n";
}
static void cloth_contact_checks(){
    auto run=[](const std::array<float,16>& world){
        platform::PcRaceMemory m;platform::PcRobFlagState flag;flag.map(m);
        std::array<std::uint8_t,0xa4> motion{};std::vector<std::uint8_t> bones(fm::BoneCount*0x350);
        constexpr unsigned Motion=0x71000000,Bones=0x72000000;
        m.map(Motion,motion.data(),motion.size());m.map(Bones,bones.data(),bones.size());
        m.put32(Motion+4,0x210007);m.put16(Motion+0x68,fm::BoneCount);m.put32(Motion+0x74,Bones);
        auto put=[&](unsigned b,float x,float y,float z){m.putf(Bones+b*0x350+48,x);m.putf(Bones+b*0x350+52,y);m.putf(Bones+b*0x350+56,z);};
        put(27,0,1,0);put(5,0,1.45f,0);put(8,0,1.6f,-.03f);
        put(14,-.24f,1.4f,0);put(15,-.35f,1.2f,-.15f);put(16,-.4f,1,-.2f);put(17,-.4f,1,-.2f);
        put(23,.24f,1.4f,0);put(24,.35f,1.2f,-.15f);put(25,.4f,1,-.2f);put(26,.4f,1,-.2f);
        put(29,-.1f,.9f,0);put(30,-.12f,.5f,0);put(31,-.14f,.13f,0);
        put(34,.1f,.9f,0);put(35,.12f,.5f,0);put(36,.14f,.13f,0);
        const auto cl=platform::PcRobFlagState::ClothBase;m.put32(cl+4,5);m.put32(cl+8,7);
        std::array<fm::V3,35> before{},after{};
        for(unsigned i=0;i<35;++i){
            fm::V3 p=i<5?fm::V3{.6f,1.4f,0}:fm::V3{0,1.2f,0};
            for(unsigned c=0;c<3;++c){before[i][c]=p[0]*world[c]+p[1]*world[4+c]+p[2]*world[8+c]+world[12+c];m.putf(cl+12+i*0x5c+4+c*4,before[i][c]);}
        }
        fm::collide_cloth(m,Motion,world);
        for(unsigned i=0;i<35;++i)for(unsigned c=0;c<3;++c)after[i][c]=m.f32(cl+12+i*0x5c+4+c*4);
        for(unsigned i=0;i<5;++i)require(after[i]==before[i],"Contact constraints moved a pole attachment");
        if(fm::Enabled)require(after[5]!=before[5],"Cloth node inside the torso was not projected out");
        return after;
    };
    const std::array<float,16> identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    auto world=identity;const float c=std::cos(1.1f),s=std::sin(1.1f);
    world[0]=c;world[2]=-s;world[8]=s;world[10]=c;world[12]=20;world[13]=3;world[14]=-10;
    const auto a=run(identity),b=run(world);
    for(unsigned i=0;i<35;++i)for(unsigned k=0;k<3;++k){
        const float expected=a[i][0]*world[k]+a[i][1]*world[4+k]+a[i][2]*world[8+k]+world[12+k];
        require(std::abs(expected-b[i][k])<.001f,"Cloth contacts depend on a world origin or facing");
    }
    std::cout<<"PASS: cloth attachments preserved; contacts follow translated and rotated character space\n";
}
int main(int argc,char** argv){try{
    unit_checks();control_checks();cloth_contact_checks();if(argc==1)return 0;
    require(argc==3||argc==4,"Usage: test_flagman_animations GAME_DIR PREVIEW_JSON [etc|sp]");
    const unsigned export_set=argc==4&&std::string(argv[3])=="etc"?0u:1u;
    std::ofstream out(argv[2]);require(bool(out),"Cannot create preview JSON");
    out<<"{\"variant\":\""<<(export_set?"sp":"etc")<<"\",\"sample_fps\":60,\"clips\":[";
    for(unsigned set=0;set<2;++set){
        const bool exporting=set==export_set;
        Fixture f(argv[1]);const unsigned g=set?0x21:0x17,count=set?7:6;
        auto raw=inflate(read(std::string(argv[1])+"/Anims/"+(set?"mot_OR2SP_ETC_bin.sz":"mot_ETC_bin.sz")));
        const auto original=raw;auto extended=fm::extend_group(raw,count,f.m);
        // Every original pose must survive relocation of its stream offsets.
        for(unsigned i=0;i<count;++i)for(unsigned sample=0;sample<3;++sample){
            const float frame=float(fm::word(raw,i*24+4)-1)*float(sample)/2.f;
            f.group(g,raw,count);const auto before=f.pose(g<<16|i,frame);
            f.group(g,extended,count);const auto after=f.pose(g<<16|i,frame);
            require(before==after,"Existing animation changed after group extension");
        }
        require(raw==original,"Source motion bytes were modified");
        f.group(g,raw,count);const auto stand=f.pose(g<<16|1,0);
        f.group(g,extended,count);
        for(unsigned clip=0;clip<fm::ExtraCount;++clip){
            if(exporting)out<<(clip?",":"")<<"{\"name\":\""<<fm::Names[clip]<<"\",\"matrices\":[";
            const auto first=f.pose(g<<16|(count+clip),0);
            for(unsigned k=0;k<first.size();++k)
                require(std::abs(first[k]-stand[k])<.005f,"Authored entry pose does not match STAND");
            platform::rob_flag_init_402100(f.ctx);
            // Custom idle clips occur after the original start animation; use
            // settled cloth rather than the initializer's collapsed local grid.
            const unsigned hand=set?26u:17u;
            const std::array<float,16> world={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            driving::pc_matrix_push_load(f.stack,f.m.bytes(f.m.u32(Fixture::Motion+0x74)+hand*0x350,64));
            for(unsigned warm=0;warm<180;++warm){platform::rob_flag_ctrl_402140(f.ctx);fm::collide_cloth(f.m,Fixture::Motion,world);}
            driving::pc_matrix_pop(f.stack);
            std::vector<std::array<float,105>> cloth;
            for(unsigned frame=0;frame<fm::Frames[clip];++frame){
                const auto pose=f.pose(g<<16|(count+clip),float(frame));
                driving::pc_matrix_push_load(f.stack,f.m.bytes(f.m.u32(Fixture::Motion+0x74)+hand*0x350,64));
                platform::rob_flag_ctrl_402140(f.ctx);driving::pc_matrix_pop(f.stack);
                fm::collide_cloth(f.m,Fixture::Motion,world);
                if(frame==fm::Frames[clip]-1)require(pose==first,"Clip end pose differs from start pose");
                if(exporting){
                    out<<(frame?",":"")<<'[';
                    for(unsigned k=0;k<pose.size();++k)out<<(k?",":"")<<pose[k];out<<']';
                    std::array<float,105> vertices{};
                    for(unsigned i=0;i<35;++i)for(unsigned c=0;c<3;++c){
                        const auto v=f.m.f32(platform::PcRobFlagState::Vertices+i*40+c*4);
                        require(std::isfinite(v),"Non-finite flag vertex");vertices[i*3+c]=v;
                    }
                    cloth.push_back(vertices);
                }
            }
            // Exercise the same saved-pose blend used by the race callback.
            platform::rob_motion_connect_4f2320(f.ctx,Fixture::Motion,g<<16|1,0,20);
            for(unsigned frame=0;frame<22;++frame)platform::rob_motion_calc_4f2520(f.ctx,Fixture::Motion);
            require((f.m.u32(Fixture::Motion+8)&0x10)==0,"Return blend did not finish");
            if(exporting){
                out<<"],\"cloth\":[";
                for(unsigned i=0;i<cloth.size();++i){
                    out<<(i?",":"")<<'[';
                    for(unsigned j=0;j<105;++j)out<<(j?",":"")<<cloth[i][j];out<<']';
                }
                out<<"]}";
            }
        }
        std::cout<<"PASS: "<<(set?"OR2SP_ETC":"ETC")<<" original poses unchanged, all custom frames finite, closed poses and return blends\n";
    }
    out<<"]}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
