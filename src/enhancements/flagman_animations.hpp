#pragma once
// Authored additions to the start-line flagman's retail motion groups. Build
// ordinary RobMotion tracks at load time, using the loaded character's stance;
// no retail asset is embedded, overwritten, or written back to disk.
#include "enhancements/config.hpp"
#include "enhancements/flagman_robot_reference.hpp"
#include "platform/race_area.hpp"
#include "platform/rob_motion.hpp"
#include "platform/rob_motion_engine.hpp"
#include "platform/rob_motion_tables.hpp"
#include "platform/rob_flag.hpp"
#include "driving/pc_matrix_stack.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace outrun::enhancements::flagman {
// Off (2026-11-21, the user): the extra flagman performances are not wanted; their IK bake also cost
// 3.4 s at each race entry on the Switch. The original flagman motions play.
inline constexpr bool Enabled=false;
constexpr unsigned BoneCount=39,ChannelCount=9,ExtraCount=platform::PcFlagmanExtraMotionCount;
constexpr unsigned SequenceCount=6+ExtraCount*2;
using Pose=std::array<std::array<float,ChannelCount>,BoneCount>;
using Ids=std::array<std::uint32_t,ExtraCount>;
inline constexpr const char* Names[ExtraCount]={"PORT_FLAGMAN_ROBOT","PORT_FLAGMAN_FRONT_SPLIT","PORT_FLAGMAN_FOOTWORK","PORT_FLAGMAN_COSSACK","PORT_FLAGMAN_ROUNDHOUSE"};
inline constexpr unsigned Frames[ExtraCount]={420,660,660,660,660};

inline std::uint16_t word(const std::vector<std::uint8_t>& b,std::size_t at){
    if(at+2>b.size())throw std::runtime_error("flagman: truncated motion word");
    return std::uint16_t(b[at]|unsigned(b[at+1])<<8);
}
inline std::uint32_t dword(const std::vector<std::uint8_t>& b,std::size_t at){
    return std::uint32_t(word(b,at))|std::uint32_t(word(b,at+2))<<16;
}
inline void put16(std::vector<std::uint8_t>& b,std::size_t at,unsigned v){
    b.at(at)=std::uint8_t(v);b.at(at+1)=std::uint8_t(v>>8);
}
inline void put32(std::vector<std::uint8_t>& b,std::size_t at,std::uint32_t v){
    put16(b,at,v);put16(b,at+2,v>>16);
}
inline void emit16(std::vector<std::uint8_t>& b,unsigned v){b.push_back(std::uint8_t(v));b.push_back(std::uint8_t(v>>8));}
inline float unpack(unsigned h){
    if(!h)return 0.f;
    std::uint32_t v=((h&0x7fffu)+0x1c000u)<<13|(h&0x8000u)<<16;
    float f;std::memcpy(&f,&v,4);return f;
}
inline unsigned pack(float f){
    if(f==0.f)return 0;
    if(!std::isfinite(f)||std::abs(f)>=65504.f)throw std::runtime_error("flagman: invalid authored value");
    // The game's compact format biases all nonzero exponents, including its
    // smallest representable values. Round before removing the binary32 bias.
    std::uint32_t u;std::memcpy(&u,&f,4);
    unsigned magnitude=u&0x7fffffffu;
    if(magnitude<0x38000000u)return 0;
    magnitude+=0x1000u;
    return ((u>>16)&0x8000u)|((magnitude>>13)-0x1c000u);
}

// Read the first pose of motion 1 (STAND) with the same masks and channel
// ordering as 520750/522F70. IK effector translations are world-space targets.
inline Pose stance(const std::vector<std::uint8_t>& raw,const platform::PcRaceMemory& m){
    const auto bones=m.u32(0x84d974u),entry=bones+4u*16u;
    if(m.u16(entry+2)!=BoneCount||word(raw,24)!=4u)throw std::runtime_error("flagman: unsupported skeleton");
    const auto records=bones+m.u32(entry+8);
    Pose p{};
    for(unsigned i=0;i<BoneCount;++i)for(unsigned c=0;c<ChannelCount;++c)p[i][c]=m.f32(records+i*56u+12u+c*4u);
    const bool wide=(word(raw,26)&2u)!=0;
    std::size_t mask=dword(raw,36),stream=dword(raw,44);
    constexpr unsigned bits[ChannelCount]={0x20,0x10,8,4,2,1,0x100,0x80,0x40};
    for(unsigned i=0;i<BoneCount;++i){
        unsigned flags=0;
        if((wide?word(raw,mask):raw.at(mask))==i){flags=wide?word(raw,mask+2):raw.at(mask+1);mask+=wide?4:2;}
        for(unsigned c=0;c<ChannelCount;++c){
            if(!(flags&bits[c]))continue;
            bool first=true;
            for(;;){
                const unsigned w=word(raw,stream),time=w&0x1fffu,kind=w>>14;
                if(((w&0x2000u)&&time==1u)||(!first&&time==0u))break;
                stream+=2;
                if(first)p[i][c]=(kind||(w&0x2000u))?unpack(word(raw,stream)):0.f;
                if((w&0x2000u)&&time==0u){stream+=2;break;}
                stream+=kind*2;first=false;
            }
        }
    }
    return p;
}

// Whole-body acting in character space: +side is the flag side and +forward
// faces the cars (-Z in the source rig). Hands uncross below the face before
// moving outboard. Both arms participate; the wrist bake below keeps the flag
// pointing upward and away from the body throughout the gestures.
struct Cue {unsigned frame;Pose pose;};
inline Pose reference_pose(const Pose&,const RobotReferenceFrame&);
inline std::vector<Cue> choreography(unsigned clip,const Pose& base,bool flag_on_right=false){
    std::vector<Cue> cues;
    const unsigned free_arm=flag_on_right?16u:25u,flag_arm=flag_on_right?25u:16u,free_wrist=free_arm+1;
    const unsigned flag_foot=flag_on_right?36u:31u,free_foot=flag_on_right?31u:36u;
    const float side_sign=flag_on_right?1.f:-1.f;
    auto add=[&](unsigned frame,const Pose& p){cues.push_back({frame,p});};
    const float yaw=base[0][4];
    auto move=[&](Pose& p,unsigned b,float side,float up,float forward,float turn=0.f){
        side*=side_sign;const float a=yaw+turn,cs=std::cos(a),sn=std::sin(a);
        p[b][0]+=side*cs-forward*sn;p[b][1]+=up;p[b][2]+=-side*sn-forward*cs;
    };
    auto body=[&](float side,float crouch,float turn,float lean,float look,float nod){
        Pose p=base;
        // Rotate every world-space IK target around the pelvis along with it.
        const float a=turn*side_sign,cs=std::cos(a),sn=std::sin(a);
        for(unsigned b:{5u,9u,16u,25u}){
            const float x=base[b][0]-base[0][0],z=base[b][2]-base[0][2];
            p[b][0]=base[0][0]+x*cs+z*sn;p[b][2]=base[0][2]-x*sn+z*cs;
        }
        for(unsigned b:{0u,5u,9u,16u,25u})move(p,b,side,-crouch,0);
        p[0][4]+=a;p[0][5]+=lean*side_sign;
        // Torso inclines from the waist. The head follows, then looks at the
        // chosen hand/car rather than burying the arm in the face.
        move(p,5,lean*.28f,0,.04f*std::abs(lean),a);
        move(p,9,lean*.48f,-.02f*std::abs(nod),.05f*std::abs(lean),a);
        move(p,9,.18f*std::sin(look),-.16f*std::sin(nod),-.18f*(1.f-std::cos(look)),a);
        return p;
    };
    auto hands=[&](Pose& p,float free_side,float free_height,float free_front,
                   float flag_side,float flag_height,float flag_front){
        // Absolute targets relative to the moved pelvis, not offsets from the
        // crossed waiting pose. Keep raised hands on their own side of the head.
        for(auto b:{free_arm,flag_arm})for(unsigned c=0;c<3;++c)p[b][c]=p[0][c];
        move(p,free_arm,-free_side,free_height,free_front,p[0][4]-yaw);
        move(p,flag_arm,flag_side,flag_height,flag_front,p[0][4]-yaw);
        for(unsigned c=3;c<6;++c)p[free_wrist][c]=0;
    };
    auto foot=[&](Pose& p,unsigned b,float side,float up,float forward){move(p,b,side,up,forward);};
    auto place_foot=[&](Pose& p,unsigned b,float side,float forward,float lift){
        p[b][0]=p[0][0];p[b][2]=p[0][2];p[b][1]=base[b][1]+lift;
        move(p,b,side,0,forward,p[0][4]-yaw);
    };
    auto pivot_feet=[&](Pose& p){
        const float a=p[0][4]-yaw,c=std::cos(a),s=std::sin(a);
        for(unsigned b:{31u,36u}){
            const float x=base[b][0]-base[0][0],z=base[b][2]-base[0][2];
            p[b][0]=p[0][0]+x*c+z*s;p[b][2]=p[0][2]-x*s+z*c;
        }
    };
    auto incline=[&](Pose& p,float amount){
        p[0][3]-=amount;move(p,5,0,-amount*.05f,amount*.35f);
        move(p,9,0,-amount*.15f,amount*.65f);
    };
    auto relaxed=[&]{Pose p=body(0,.03f,0,0,0,0);hands(p,.40f,-.12f,.32f,.42f,-.12f,.32f);return p;};
    add(0,base);
    // First separate the crossed hands in front of the chest, then open the
    // elbows to either side. These waypoints also protect the return to STAND.
    Pose release=base;hands(release,.43f,-.12f,.06f,.40f,-.12f,.13f);
    release[flag_arm]=base[flag_arm];
    Pose open=body(0,.02f,0,0,0,0);hands(open,.43f,-.12f,.13f,.40f,-.12f,.13f);
    add(18,release);add(36,open);add(48,relaxed());
    if(clip==0){
        // The five-second core uses all 50 reference timestamps. Upper body,
        // pelvis and feet are retargeted independently in the native bake.
        for(unsigned i=0;i<RobotSamples;++i)add(RobotStart+i*RobotSampleFrames,reference_pose(base,RobotReference[i]));
        add(RobotStart+RobotSamples*RobotSampleFrames,reference_pose(base,RobotReference[RobotSamples-1]));
    }else if(clip==1){
        // Quarter-turn to present the front/back leg separation to the cars,
        // slide into a front split, hold, draw the legs back in while rising,
        // and finish with a showman's bow and flag salute.
        auto split=[&](float depth){
            const float crouch=.035f+(base[0][1]-.45f-.035f)*depth;
            Pose p=body(0,crouch,.95f,0,-.45f,.08f);pivot_feet(p);
            const float span=.10f+.725f*depth;
            place_foot(p,free_foot,-.10f,.03f+span,.12f*depth);
            place_foot(p,flag_foot,.10f,.03f-span,.01f*depth);
            hands(p,.48f,.03f+.08f*depth,.24f,.42f,.04f+.56f*depth,.22f);
            return p;
        };
        Pose p=body(0,.045f,.45f,0,-.25f,0);pivot_feet(p);foot(p,free_foot,0,.07f,0);
        hands(p,.46f,.02f,.25f,.44f,.12f,.24f);add(72,p);
        add(104,split(0));add(142,split(.22f));add(188,split(.58f));add(244,split(1));add(302,split(1));
        add(350,split(.72f));add(394,split(.30f));add(428,split(0));
        p=body(0,.04f,.45f,0,-.20f,0);pivot_feet(p);hands(p,.45f,.03f,.25f,.45f,.16f,.24f);add(458,p);
        add(486,relaxed());
        p=body(0,.09f,0,0,0,.25f);hands(p,.34f,-.06f,.32f,.46f,.16f,.25f);incline(p,.32f);add(524,p);add(550,p);
        p=body(0,.025f,0,0,0,-.10f);hands(p,.48f,.17f,.22f,.46f,.36f,.18f);add(580,p);add(608,p);
    }else if(clip==2){
        // Heel/toe shuffle, a stepped half-turn, reverse back to the audience,
        // then a broad flag salute. Each pivot is accompanied by a foot lift.
        for(unsigned beat=0;beat<4;++beat){
            const bool flag=beat&1;Pose p=body(flag?.065f:-.065f,.075f,flag?.10f:-.10f,flag?.06f:-.06f,0,0);
            hands(p,.40f,-.04f,.28f,.43f,.08f,.25f);
            foot(p,flag?flag_foot:free_foot,flag?.07f:-.07f,.07f,flag?-.09f:.13f);add(70+beat*40,p);
            add(90+beat*40,relaxed());
        }
        for(unsigned step=0;step<4;++step){
            const float angle=(step+1)*.78539816f;Pose p=body(0,.055f,angle,0,0,0);pivot_feet(p);
            foot(p,(step&1)?flag_foot:free_foot,0,.10f,0);hands(p,.43f,.02f,.25f,.44f,.20f,.22f);add(248+step*40,p);
            pivot_feet(p);p[31][1]=base[31][1];p[36][1]=base[36][1];add(266+step*40,p);
        }
        for(unsigned step=0;step<4;++step){
            const float angle=(3-step)*.78539816f;Pose p=body(0,.055f,angle,0,0,0);pivot_feet(p);
            foot(p,(step&1)?free_foot:flag_foot,0,.09f,0);hands(p,.43f,.02f,.25f,.44f,.20f,.22f);add(418+step*36,p);
            p[31][1]=base[31][1];p[36][1]=base[36][1];add(434+step*36,p);
        }
        Pose p=body(0,.025f,0,0,0,0);hands(p,.45f,.22f,.22f,.45f,.43f,.18f);add(580,p);add(610,p);
    }else if(clip==3){
        // Low alternating Cossack kicks. Keep the flag high and outboard while
        // the free arm balances the weight transfer over the planted leg.
        Pose p=body(0,.25f,.30f,0,0,.15f);hands(p,.46f,.03f,.26f,.43f,.24f,.22f);add(76,p);
        for(unsigned kick=0;kick<6;++kick){
            const bool flag=kick&1;const unsigned active=flag?flag_foot:free_foot;
            p=body(flag?-.04f:.04f,.52f,.30f,flag?-.035f:.035f,0,.10f);pivot_feet(p);
            place_foot(p,active,flag?.11f:-.11f,.79f,.20f);
            hands(p,.47f,.05f,.26f,.42f,.38f,.20f);add(112+kick*62,p);add(130+kick*62,p);
            p=body(0,.48f,.30f,0,0,.12f);hands(p,.46f,.04f,.26f,.43f,.34f,.23f);add(152+kick*62,p);
        }
        p=body(0,.24f,.15f,0,0,0);hands(p,.46f,.08f,.25f,.44f,.26f,.22f);add(552,p);
        p=body(0,.025f,0,0,0,0);hands(p,.48f,.21f,.22f,.46f,.38f,.20f);add(594,p);add(618,p);
    }else{
        // A balanced preparation, two controlled roundhouse arcs at waist
        // height, a planted recovery and a finishing salute.
        Pose p=body(.07f,.07f,-.28f,.04f,0,0);hands(p,.46f,.10f,.26f,.45f,.25f,.20f);
        foot(p,free_foot,-.04f,.25f,.16f);add(88,p);add(112,p);
        for(unsigned arc=0;arc<2;++arc){
            const unsigned at=142+arc*188;
            p=body(.06f,.05f,-.40f,.04f,0,0);hands(p,.47f,.10f,.23f,.45f,.27f,.20f);
            place_foot(p,free_foot,-.22f,.72f,.66f);add(at,p);
            p=body(.06f,.05f,.25f,.04f,-.20f,0);hands(p,.47f,.12f,.24f,.45f,.28f,.20f);
            place_foot(p,free_foot,-.28f,.70f,.69f);add(at+36,p);
            p=body(.06f,.05f,.85f,.04f,-.30f,0);hands(p,.47f,.13f,.24f,.45f,.29f,.20f);
            place_foot(p,free_foot,-.32f,.66f,.61f);add(at+70,p);
            p=body(.04f,.07f,.35f,.03f,-.15f,0);hands(p,.46f,.08f,.26f,.45f,.23f,.23f);
            foot(p,free_foot,-.03f,.22f,.14f);add(at+108,p);
            add(at+140,relaxed());
        }
        p=body(0,.035f,0,0,0,0);hands(p,.47f,.20f,.22f,.45f,.38f,.20f);add(548,p);add(588,p);
        add(616,relaxed());
    }
    add(Frames[clip]-41,open);
    add(Frames[clip]-23,release);
    add(Frames[clip]-1,base);
    return cues;
}

// The native sequence preserves all original clips in their original order,
// interleaving a new performance and another waiting pose after each one.
inline std::uint32_t sequence(const std::array<std::uint32_t,6>& retail,const Ids& extra,unsigned i){
    i%=SequenceCount;
    if(i>=12)return (i&1u)?extra[3+(i-12)/2]:retail[0];
    const unsigned pair=i/4,slot=i%4;
    if(slot==3)return extra[pair];
    return retail[pair*2+(slot==1?1:0)];
}

using Clips=std::array<std::vector<Cue>,ExtraCount>;
inline std::vector<std::uint8_t> encode_group(const std::vector<std::uint8_t>& input,unsigned count,const Clips& clips){
    constexpr unsigned added=ExtraCount*24;
    std::vector<std::uint8_t> out(input.size()+added);
    std::copy(input.begin(),input.begin()+count*24u,out.begin());
    std::copy(input.begin()+count*24u,input.end(),out.begin()+count*24u+added);
    for(unsigned i=0;i<count;++i){
        // +8/+16 are lengths; +12/+20 are offsets from the payload base.
        put32(out,i*24+12,dword(input,i*24+12)+added);
        put32(out,i*24+20,dword(input,i*24+20)+added);
    }
    for(unsigned clip=0;clip<ExtraCount;++clip){
        const auto& cues=clips[clip];
        const unsigned e=(count+clip)*24;
        put16(out,e,4);put16(out,e+2,2);put16(out,e+4,Frames[clip]);
        const auto masks=std::uint32_t(out.size());
        for(unsigned b=0;b<BoneCount;++b){emit16(out,b);emit16(out,0x1ff);}
        emit16(out,0xffff);emit16(out,0);
        put32(out,e+8,std::uint32_t(out.size())-masks);put32(out,e+12,masks);
        const auto stream=std::uint32_t(out.size());
        for(unsigned b=0;b<BoneCount;++b)for(unsigned ch=0;ch<ChannelCount;++ch){
            const unsigned first=pack(cues.front().pose[b][ch]);
            const bool constant=std::all_of(cues.begin(),cues.end(),[&](const Cue& c){return pack(c.pose[b][ch])==first;});
            if(constant){emit16(out,0x2000);emit16(out,first);}
            else for(const auto& cue:cues){emit16(out,0x4000|cue.frame);emit16(out,pack(cue.pose[b][ch]));}
        }
        emit16(out,0x2001);
        put32(out,e+16,std::uint32_t(out.size())-stream);put32(out,e+20,stream);
    }
    return out;
}

using V3=std::array<float,3>;
using M3=std::array<V3,3>;
inline float dot(const V3& a,const V3& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline V3 normalize(V3 v){const float k=1.f/std::sqrt(std::max(dot(v,v),1.e-12f));for(auto& x:v)x*=k;return v;}
inline V3 cross(const V3& a,const V3& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
inline V3 turn_y(V3 v,float a){const float x=v[0],z=v[2],c=std::cos(a),s=std::sin(a);v[0]=x*c+z*s;v[2]=-x*s+z*c;return v;}
inline V3 turn_x(V3 v,float a){const float y=v[1],z=v[2],c=std::cos(a),s=std::sin(a);v[1]=y*c-z*s;v[2]=y*s+z*c;return v;}
inline M3 chest_basis(const RobotReferenceFrame& r){
    V3 up=normalize(r.up),right=normalize(r.chest_right),back=normalize(cross(right,up));
    return {up,back,normalize(cross(up,back))};
}
inline M3 hip_basis(const RobotReferenceFrame& r){
    V3 right=normalize(r.hip_right),up={0,1,0};const float k=dot(right,up);
    for(unsigned c=0;c<3;++c)up[c]-=right[c]*k;
    up=normalize(up);return {normalize(cross(up,right)),up,right};
}
inline M3 blend_basis(const M3& a,const M3& b,float t){
    V3 x{},y{};for(unsigned c=0;c<3;++c){x[c]=a[0][c]*(1-t)+b[0][c]*t;y[c]=a[1][c]*(1-t)+b[1][c]*t;}
    x=normalize(x);V3 z=normalize(cross(x,y));return {x,normalize(cross(z,x)),z};
}
inline RobotReferenceFrame robot_sample(unsigned frame){
    const float at=std::clamp((float(frame)-float(RobotStart))/float(RobotSampleFrames),0.f,float(RobotSamples-1));
    const unsigned i=unsigned(at),j=std::min(i+1,RobotSamples-1);const float t=at-float(i);
    RobotReferenceFrame r{};const auto& a=RobotReference[i];const auto& b=RobotReference[j];
    auto mix=[&](auto& out,const auto& x,const auto& y){for(unsigned c=0;c<out.size();++c)out[c]=x[c]*(1-t)+y[c]*t;};
    mix(r.root,a.root,b.root);mix(r.up,a.up,b.up);mix(r.chest_right,a.chest_right,b.chest_right);
    mix(r.hip_right,a.hip_right,b.hip_right);mix(r.gaze,a.gaze,b.gaze);
    for(unsigned h=0;h<2;++h){mix(r.upper[h],a.upper[h],b.upper[h]);mix(r.fore[h],a.fore[h],b.fore[h]);
        mix(r.thigh[h],a.thigh[h],b.thigh[h]);mix(r.shin[h],a.shin[h],b.shin[h]);
        mix(r.fingers[h],a.fingers[h],b.fingers[h]);mix(r.feet[h],a.feet[h],b.feet[h]);}
    return r;
}
inline float reference_facing(const Pose& base){
    const float a=std::atan2(std::sin(base[0][4]),std::cos(base[0][4]));
    return std::abs(a)>1.570796327f?3.141592654f:0.f;
}
inline RobotReferenceFrame reference_world(RobotReferenceFrame r,float facing){
    if(facing==0)return r;
    for(auto* v:{&r.up,&r.chest_right,&r.hip_right,&r.gaze})*v=turn_y(*v,facing);
    for(unsigned h=0;h<2;++h){
        for(auto* v:{&r.upper[h],&r.fore[h],&r.thigh[h],&r.shin[h],&r.fingers[h]})*v=turn_y(*v,facing);
        r.feet[h][2]+=facing;
    }
    return r;
}
inline Pose reference_pose(const Pose& base,const RobotReferenceFrame& r){
    const float facing=reference_facing(base);const auto world=reference_world(r,facing);
    Pose p=base;const V3 offset=turn_y({r.root[0],r.root[1],0},facing);
    // Retarget the arm directions around this character's wider torso. The
    // clavicle skin patches absorb this small clearance allowance.
    p[11][2]-=.12f;p[20][2]+=.12f;
    for(unsigned b:{0u,5u,9u,16u,25u})for(unsigned c=0;c<3;++c)p[b][c]+=offset[c];
    const auto chest=chest_basis(world);
    for(unsigned c=0;c<3;++c)p[5][c]+=.20f*(chest[0][c]-(c==1?1.f:0.f));
    p[5][3]+=std::atan2(-world.chest_right[2],world.chest_right[0])-base[0][4];
    p[27][4]+=std::atan2(-world.hip_right[2],world.hip_right[0])-base[0][4];
    for(unsigned hand=0;hand<2;++hand){
        const unsigned eff=hand?25u:16u,foot=hand?36u:31u;const float side=hand?1.f:-1.f;
        for(unsigned c=0;c<3;++c)p[eff][c]=p[5][c]-.07f*chest[0][c]+side*.22f*chest[2][c]+.272f*(world.upper[hand][c]+world.fore[hand][c]);
        p[foot][0]=base[foot][0]+r.feet[hand][0]*std::cos(facing);
        p[foot][2]=base[foot][2]-r.feet[hand][0]*std::sin(facing);p[foot][1]=base[foot][1]+r.feet[hand][1];
    }
    for(unsigned c=0;c<3;++c)p[9][c]=p[0][c]+(c==1?.338f:0.f)+.21f*world.gaze[c];
    return p;
}
inline Pose sample(const std::vector<Cue>& cues,unsigned frame){
    auto b=std::lower_bound(cues.begin(),cues.end(),frame,[](const Cue& c,unsigned f){return c.frame<f;});
    if(b==cues.begin())return b->pose;if(b==cues.end())return cues.back().pose;
    const auto& a=*(b-1);const float u=smooth(float(frame-a.frame)/float(b->frame-a.frame));Pose p{};
    for(unsigned bone=0;bone<BoneCount;++bone)for(unsigned c=0;c<ChannelCount;++c){
        const float x=unpack(pack(a.pose[bone][c])),y=unpack(pack(b->pose[bone][c]));p[bone][c]=x+(y-x)*u;
    }
    return p;
}
inline V3 euler(const M3& r,const V3& previous){
    const float y=std::asin(std::clamp(-r[0][2],-1.f,1.f));
    V3 a={std::atan2(r[1][2],r[2][2]),y,std::atan2(r[0][1],r[0][0])};
    V3 b={a[0]+3.141592654f,3.141592654f-a[1],a[2]+3.141592654f};
    auto fit=[&](V3 v){for(unsigned i=0;i<3;++i)v[i]+=6.283185307f*std::round((previous[i]-v[i])/6.283185307f);return v;};
    a=fit(a);b=fit(b);float da=0,db=0;
    for(unsigned i=0;i<3;++i){da+=(a[i]-previous[i])*(a[i]-previous[i]);db+=(b[i]-previous[i])*(b[i]-previous[i]);}
    return da<db?a:b;
}

// Bake wrist and ankle counter-rotation against the actual two-bone IK result. A
// hand target alone does not specify the pole direction: without this step,
// moving an elbow can swing the flag through the face even with a safe grip.
// The scratch engine has its own globals, heap and matrix stack; it never
// changes the live character. Generated keys use the ordinary motion format.
inline Clips bake_wrists(std::vector<std::uint8_t>& payload,unsigned count,const Pose& base,
                         const Clips& authored,const Clips& intentions,const platform::PcRaceMemory& source,unsigned stage){
    platform::PcRaceMemory m;platform::PcRobMotionTablesState tables;platform::PcRobMotionEngineState engine;
    platform::RobotHeap heap;driving::PcAllocatorStateStacks alloc;
    std::array<std::uint8_t,0xa4> motion{};std::array<std::uint8_t,64*128> storage{};
    driving::PcMatrixStack stack{driving::Bytes(storage.data(),storage.size()),0,0,128};
    constexpr unsigned Motion=0x6d000000u,Table=0x6d001000u,NamesAt=0x6d002000u,Payload=0x6e000000u;
    std::array<std::uint8_t,16> table{};std::vector<std::uint8_t> names((count+ExtraCount)*4+4);
    const auto bones=source.u32(0x84d974u);
    bool found=false;
    for(const auto& r:source.regions())if(bones>=r.base&&std::uint64_t(bones)-r.base<r.size){
        const auto n=r.size-(bones-r.base);m.map_const(bones,source.at(bones,n),n);found=true;
    }
    if(!found)throw std::runtime_error("flagman: bone file unavailable for wrist bake");
    tables.map(m);engine.map(m);m.map(Motion,motion.data(),motion.size());
    m.map(Table,table.data(),table.size());m.map(NamesAt,names.data(),names.size());m.map(Payload,payload.data(),payload.size());
    const float step=0;m.map_const(0x842114u,reinterpret_cast<const std::uint8_t*>(&step),4);
    m.put32(0x84d970u,Table);m.put32(0x84d974u,bones);m.put32(0x84dd68u,Payload);m.put32(Table+4,NamesAt);
    for(unsigned i=0;i<count+ExtraCount;++i)m.put32(NamesAt+i*4,NamesAt+(count+ExtraCount)*4);
    platform::PcRaceContext ctx{m,stack,{}};driving::pc_matrix_identity(stack);
    platform::rob_set_bone_4f1cf0(m,heap,alloc,Motion,bones+4*16,bones);m.putf(Motion+0x18,1);
    auto evaluate=[&](unsigned id,unsigned frame){
        platform::rob_motion_set_motion_4f2280(ctx,Motion,id);platform::rob_motion_set_frame_4f1d30(ctx,Motion,float(frame));
        platform::rob_motion_calc_4f2520(ctx,Motion);
    };
    auto rotation=[&](unsigned b){M3 r{};const auto at=m.u32(Motion+0x74)+b*0x350;
        for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)r[i][j]=m.f32(at+i*16+j*4);return r;};
    auto position=[&](unsigned b){V3 v{};const auto at=m.u32(Motion+0x74)+b*0x350;
        for(unsigned c=0;c<3;++c)v[c]=m.f32(at+48+c*4);return v;};
    constexpr unsigned Ends[4]={17,26,32,37};
    evaluate(1,0);const std::array<M3,4> rest={rotation(17),rotation(26),rotation(32),rotation(37)};
    const std::array<V3,4> rest_positions={position(17),position(26),position(32),position(37)};
    Clips baked;
    for(unsigned clip=0;clip<ExtraCount;++clip){
        if(stage>=2&&clip!=0){baked[clip]=authored[clip];continue;}
        // The final robot solve samples every native frame: interpolating
        // ankle Euler angles across a pivot can otherwise roll a shoe into
        // the floor between two correctly supported poses.
        const unsigned stride=stage==3?1u:3u;
        std::vector<unsigned> times;for(unsigned f=0;f<Frames[clip];f+=stride)times.push_back(f);
        for(const auto& cue:authored[clip])times.push_back(cue.frame);
        std::sort(times.begin(),times.end());times.erase(std::unique(times.begin(),times.end()),times.end());
        std::array<V3,4> previous{};
        for(unsigned i=0;i<4;++i)for(unsigned c=0;c<3;++c)previous[i][c]=base[Ends[i]][3+c];
        constexpr unsigned Chains[4]={13,22,28,33},Parents[4]={12,21,27,27};
        std::array<V3,4> chain_previous{};
        for(unsigned i=0;i<4;++i)for(unsigned c=0;c<3;++c)chain_previous[i][c]=base[Chains[i]][3+c];
        std::array<V3,2> body_previous={V3{base[5][3],base[5][4],base[5][5]},V3{base[27][3],base[27][4],base[27][5]}};
        V3 spine_previous={base[3][3],base[3][4],base[3][5]};
        for(unsigned frame:times){
            Pose p=sample(authored[clip],frame);evaluate(count+clip,frame);
            const Pose intent=sample(intentions[clip],frame);
            const float gate=std::min(smooth(float(frame)/42.f),smooth(float(Frames[clip]-1-frame)/42.f));
            const float ref_gate=clip==0?std::min(smooth((float(frame)-48.f)/12.f),smooth((float(Frames[0])-41.f-float(frame))/19.f)):0.f;
            const auto ref=reference_world(robot_sample(frame),reference_facing(base));
            auto set_rotation=[&](unsigned bone,unsigned parent,const M3& world,V3& previous_angles){
                const auto parent_r=rotation(parent);M3 local{};
                for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)local[i][j]=dot(world[i],parent_r[j]);
                const auto angles=euler(local,previous_angles);previous_angles=angles;
                for(unsigned c=0;c<3;++c)p[bone][3+c]=angles[c];
            };
            if(ref_gate>0){
                // The torso and pelvis have different parents and different
                // measured tracks. Neither rotation is implemented as a turn
                // of the whole robot/root.
                if(stage<2){
                const auto spine=position(3),neck=position(7);
                for(unsigned c=0;c<3;++c){
                    const float chest_target=spine[c]+.20f*normalize(ref.up)[c];
                    p[5][c]=p[5][c]*(1-ref_gate)+chest_target*ref_gate;
                    p[9][c]=p[9][c]*(1-ref_gate)+(neck[c]+.21f*normalize(ref.gaze)[c])*ref_gate;
                }
                // The rigid chest mesh is attached to joint 4, while the neck
                // and shoulders follow effector 5. Orient the spine's IK
                // plane itself so BOTH records turn together.
                set_rotation(3,2,blend_basis(rotation(3),chest_basis(ref),ref_gate),spine_previous);
                if(stage==0)for(unsigned c=3;c<6;++c)p[5][c]*=1-ref_gate;
                else set_rotation(5,4,blend_basis(rotation(5),chest_basis(ref),ref_gate),body_previous[0]);
                set_rotation(27,2,blend_basis(rotation(27),hip_basis(ref),ref_gate),body_previous[1]);
                }
                if(stage>=1&&stage<3)for(unsigned h=0;h<2;++h){
                    const unsigned chain=h?22u:13u,eff=h?25u:16u;const auto shoulder=position(chain);
                    const auto upper=normalize(ref.upper[h]),fore=normalize(ref.fore[h]);
                    for(unsigned c=0;c<3;++c)p[eff][c]=p[eff][c]*(1-ref_gate)+(shoulder[c]+.272f*(upper[c]+fore[c]))*ref_gate;
                }
            }
            if((stage==0&&clip!=0)||(stage==1&&clip==0))for(unsigned limb=0;limb<(clip==0?4u:2u);++limb){
                const unsigned chain=Chains[limb],eff=limb<2?chain+3:(limb==2?31u:36u);
                const auto start=position(chain);V3 direction{};
                for(unsigned c=0;c<3;++c)direction[c]=p[eff][c]-start[c];direction=normalize(direction);
                V3 bend;
                if(clip==0)bend=normalize(limb<2?ref.upper[limb]:ref.thigh[limb-2]);
                else bend=turn_y({limb?1.f:-1.f,0,0},p[0][4]);
                const float along=dot(bend,direction);for(unsigned c=0;c<3;++c)bend[c]-=direction[c]*along;
                if(dot(bend,bend)<.01f){bend={0,0,-1};const float k=dot(bend,direction);for(unsigned c=0;c<3;++c)bend[c]-=direction[c]*k;}
                bend=normalize(bend);
                const auto bone_buffer=m.u32(Motion+0x74);
                const unsigned joint=limb<2?chain+2:(limb==2?30u:35u);
                if(m.u8(bone_buffer+joint*0x350+0x45)==0)for(auto& v:bend)v=-v;
                const M3 world={direction,bend,normalize(cross(direction,bend))};
                const float strength=clip==0?ref_gate:gate;
                if(strength>0)set_rotation(chain,Parents[limb],blend_basis(rotation(chain),world,strength),chain_previous[limb]);
            }
            for(unsigned hand=0;hand<4;++hand){
                const unsigned wrist=Ends[hand],parent=wrist-1;
                if(frame==0||frame==Frames[clip]-1){for(unsigned c=0;c<3;++c)p[wrist][3+c]=base[wrist][3+c];continue;}
                const bool holds_flag=(count==7)?hand==1:hand==0;
                const auto parent_r=rotation(parent);
                const float yaw=p[0][4]-base[0][4];M3 desired=rest[hand];
                if(hand<2)for(auto& row:desired)row=turn_y(row,yaw);
                if(holds_flag){
                    const float flag_gate=std::min(smooth((float(frame)-18.f)/30.f),smooth((float(Frames[clip]-1-frame)-18.f)/30.f));
                    const float side=hand?1.f:-1.f;
                    const V3 pole=turn_y(normalize({side*.65f,.75f,-.12f}),p[0][4]);
                    V3 up{};for(unsigned c=0;c<3;++c)up[c]=desired[1][c]*(1-flag_gate)+pole[c]*flag_gate;
                    up=normalize(up);V3 x=desired[0];const V3 forward=turn_y({0,0,-1},p[0][4]);
                    for(unsigned c=0;c<3;++c)x[c]=x[c]*(1-flag_gate)+forward[c]*flag_gate;
                    const float along=dot(x,up);
                    for(unsigned c=0;c<3;++c)x[c]-=up[c]*along;
                    x=normalize(x);desired={x,up,normalize(cross(x,up))};
                }else if(hand<2){
                    // The hand's +X axis extends the fingers. Align it with
                    // the forearm by default, rather than retaining STAND's
                    // bent grip in world space as the elbow moves around it.
                    M3 natural=parent_r;
                    if(clip==0){
                        const V3 fingers=normalize(ref.fingers[hand]);V3 x{};
                        for(unsigned c=0;c<3;++c)x[c]=parent_r[0][c]*(1-ref_gate)+fingers[c]*ref_gate;
                        x=normalize(x);V3 z=normalize(cross(x,parent_r[1]));natural={x,normalize(cross(z,x)),z};
                    }
                    V3 x{},y{};
                    for(unsigned c=0;c<3;++c){x[c]=desired[0][c]*(1-gate)+natural[0][c]*gate;y[c]=desired[1][c]*(1-gate)+natural[1][c]*gate;}
                    x=normalize(x);V3 z=normalize(cross(x,y));desired={x,normalize(cross(z,x)),z};
                }else{
                    // A planted shoe keeps its world orientation as the knee
                    // bends; a lifted stepping foot tips its toes upward.
                    const float lift=std::max(0.f,intent[parent][1]-base[parent][1]);
                    const bool front=(count==7)?parent==31:parent==36;
                    float pitch=.18f*std::min(lift/.08f,1.f);
                    if(clip==1){const float depth=std::clamp((base[0][1]-p[0][1]-.035f)/(base[0][1]-.485f),0.f,1.f);pitch=front?.65f*depth:0.f;}
                    float sole_rise=0;
                    if(clip==0&&ref_gate>0){
                        const unsigned foot=hand-2;
                        const float rest_yaw=std::atan2(-rest[hand][1][0],-rest[hand][1][2]);
                        pitch=ref.feet[foot][3]*ref_gate;
                        const float delta=std::atan2(std::sin(ref.feet[foot][2]-rest_yaw),std::cos(ref.feet[foot][2]-rest_yaw));
                        const float yaw_goal=rest_yaw+delta*ref_gate;
                        for(auto& row:desired){row=turn_y(row,-rest_yaw);row=turn_x(row,pitch);row=turn_y(row,yaw_goal);}
                        sole_rise=std::max(0.f,.145f*(std::cos(pitch)-1.f)+(pitch<0?.25f:.08f)*std::abs(std::sin(pitch)));
                    }else for(auto& row:desired){row=turn_x(row,pitch);if(clip>0)row=turn_y(row,p[0][4]-base[0][4]);}
                    float ankle_height=rest_positions[hand][1]+lift+sole_rise;
                    if(clip==0){
                        // Support the complete shoe in its final orientation,
                        // including ETC's opposite facing and banked pivots.
                        // These bounds enclose the original shoe in bone space.
                        constexpr V3 low={-.055f,-.088f,-.09f},high={.14f,.25f,.09f};
                        float bottom=0;
                        for(unsigned c=0;c<3;++c)bottom+=std::min(low[c]*desired[c][1],high[c]*desired[c][1]);
                        ankle_height=std::max(ankle_height,lift-bottom+.003f);
                    }
                    if(stage<3)p[parent][1]+=ankle_height-position(wrist)[1];
                }
                M3 local{};
                for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)local[i][j]=dot(desired[i],parent_r[j]);
                const auto angles=euler(local,previous[hand]);previous[hand]=angles;
                for(unsigned c=0;c<3;++c)p[wrist][3+c]=angles[c];
            }
            baked[clip].push_back({frame,p});
        }
    }
    return baked;
}
inline std::vector<std::uint8_t> extend_group(const std::vector<std::uint8_t>& input,unsigned count,const platform::PcRaceMemory& m){
    if(count!=6&&count!=7)throw std::runtime_error("flagman: unexpected motion count");
    if(input.size()<count*24u)throw std::runtime_error("flagman: truncated motion group");
    const Pose base=stance(input,m);Clips clips;
    for(unsigned i=0;i<ExtraCount;++i)clips[i]=choreography(i,base,count==7);
    auto initial=encode_group(input,count,clips);
    const auto body=bake_wrists(initial,count,base,clips,clips,m,0);
    auto body_payload=encode_group(input,count,body);
    const auto limbs=bake_wrists(body_payload,count,base,body,clips,m,1);
    auto limb_payload=encode_group(input,count,limbs);
    const auto supported=bake_wrists(limb_payload,count,base,limbs,clips,m,2);
    auto supported_payload=encode_group(input,count,supported);
    // Freeze the supported ankle targets before the final counter-rotation:
    // adjusting a target also changes its parent's two-bone IK orientation.
    const auto final=bake_wrists(supported_payload,count,base,supported,clips,m,3);
    return encode_group(input,count,final);
}

// Contact constraints for the authored performances only. Keep the cloth's
// pole attachment fixed and push free nodes away from the animated body and
// limbs. Capsules include a margin for the spacing between the cloth nodes.
inline void collide_cloth(platform::PcRaceMemory& m,std::uint32_t motion,const std::array<float,16>& world){
    if(!Enabled)return;
    const auto bones=m.u32(motion+0x74);if(m.u16(motion+0x68)!=BoneCount||!bones)return;
    auto transform=[&](V3 v){V3 p{};for(unsigned c=0;c<3;++c)p[c]=v[0]*world[c]+v[1]*world[4+c]+v[2]*world[8+c]+world[12+c];return p;};
    auto bone=[&](unsigned b){V3 p{};for(unsigned c=0;c<3;++c)p[c]=m.f32(bones+b*0x350+48+c*4);return transform(p);};
    struct Capsule{V3 a,b;float radius;};
    std::array<Capsule,12> caps{};unsigned used=0;
    float scale=0;for(unsigned k=0;k<3;++k)scale+=world[k]*world[k];scale=std::sqrt(scale);
    auto capsule=[&](unsigned a,unsigned b,float r){caps[used++]={bone(a),bone(b),r*scale};};
    capsule(27,5,.28f);capsule(27,27,.255f);
    V3 head=bone(8);for(unsigned c=0;c<3;++c)head[c]+=.09f*world[4+c];
    caps[used++]={head,head,.19f*scale};
    for(auto pair:{std::array<unsigned,2>{14,15},{15,16},{23,24},{24,25}})capsule(pair[0],pair[1],.085f);
    for(auto pair:{std::array<unsigned,2>{29,30},{30,31},{34,35},{35,36}})capsule(pair[0],pair[1],.11f);
    const auto group=m.u32(motion+4)>>16;const unsigned free_hand=group==0x17u?26u:17u;
    capsule(free_hand,free_hand,.105f);
    constexpr auto cloth=platform::PcRobFlagState::ClothBase;
    if(m.u32(cloth+4)!=5||m.u32(cloth+8)!=7)return;
    for(unsigned iteration=0;iteration<3;++iteration)for(unsigned i=5;i<35;++i){
        const auto node=cloth+12+i*0x5c;V3 p{},velocity{};
        for(unsigned c=0;c<3;++c){p[c]=m.f32(node+4+c*4);velocity[c]=m.f32(node+0x1c+c*4);}
        for(unsigned k=0;k<used;++k){
            const auto& cap=caps[k];V3 axis{},v{};
            for(unsigned c=0;c<3;++c){axis[c]=cap.b[c]-cap.a[c];v[c]=p[c]-cap.a[c];}
            const float t=std::clamp(dot(v,axis)/std::max(dot(axis,axis),1.e-9f),0.f,1.f);
            V3 center{},normal{};for(unsigned c=0;c<3;++c){center[c]=cap.a[c]+axis[c]*t;normal[c]=p[c]-center[c];}
            const float d2=dot(normal,normal);if(d2>=cap.radius*cap.radius)continue;
            if(d2<1.e-10f)normal={world[0],world[1],world[2]};
            normal=normalize(normal);const float inward=std::min(0.f,dot(velocity,normal));
            for(unsigned c=0;c<3;++c){p[c]=center[c]+normal[c]*cap.radius;velocity[c]-=normal[c]*inward;}
        }
        for(unsigned c=0;c<3;++c){m.putf(node+4+c*4,p[c]);m.putf(node+0x1c+c*4,velocity[c]);}
    }
    platform::rob_flag_normals_401990(m,platform::PcRobFlagState::Vertices,cloth+12,7,5);
}
}
