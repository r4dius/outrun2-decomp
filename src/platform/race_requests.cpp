#include "platform/race_requests.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "driving/pc_x87.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <stdexcept>
namespace outrun::platform {
namespace {
using driving::X87;
constexpr std::uint32_t B=0x7f9460u;   // the manager object (ECX of its methods)
// Locals the PC passes by address: the top 0x100 bytes of the manager's heap (0x0D000000 + 0x800000,
// race_traffic_runtime.hpp), which its allocations never reach.
constexpr std::uint32_t Scratch=0x0d000000u+0x800000u-0x100u+0x40u;
// The native frames: the PC locals the ports pass by address, a stack in the heap's 0xF00 bytes
// below the scratch (nested ports get their own frames).
constexpr std::uint32_t FrameBase=0x0d000000u+0x800000u-0x1000u;
std::uint32_t g_frame_sp=0x0d000000u+0x800000u-0x100u;
struct FrameGuard {
    std::uint32_t size,at;
    explicit FrameGuard(std::uint32_t n):size((n+15u)&~15u){
        if(g_frame_sp-size<FrameBase)throw std::logic_error("request manager: native frame stack overflow");
        g_frame_sp-=size;at=g_frame_sp;
    }
    ~FrameGuard(){g_frame_sp+=size;}
    FrameGuard(const FrameGuard&)=delete;FrameGuard& operator=(const FrameGuard&)=delete;
};
float from_bits(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
struct Q {
    PcRaceContext& c;
    PcRaceMemory& m;
    explicit Q(PcRaceContext& cc):c(cc),m(cc.m){}
    std::uint32_t call(std::uint32_t pc,std::initializer_list<std::uint32_t> args,std::uint32_t ecx=0){
        PcRaceCall k{};k.pc=pc;k.ecx=ecx;k.argc=std::uint32_t(args.size());
        if(args.size()>k.args.size())throw std::logic_error("request manager: too many PC call arguments");
        unsigned i=0;for(auto a:args)k.args[i++]=a;
        std::uint32_t r{};if(race_requests_native(c,k,r))return r;   // a ported method (request objects' vtables)
        return c.service(k);
    }
    // A call with its arguments also on a guest stack (a native frame; [esp+4] = the first), for
    // services that read more than the 12 register-copied arguments.
    std::uint32_t call_stack(std::uint32_t pc,std::initializer_list<std::uint32_t> args,std::uint32_t ecx=0){
        FrameGuard fg(std::uint32_t(args.size())*4u+4u);
        PcRaceCall k{};k.pc=pc;k.ecx=ecx;k.argc=std::uint32_t(args.size());k.esp=fg.at;
        unsigned i=0;for(auto a:args){m.put32(fg.at+4u+i*4u,a);if(i<k.args.size())k.args[i]=a;++i;}
        std::uint32_t r{};if(race_requests_native(c,k,r))return r;
        return c.service(k);
    }
    // x87-returning service: the service returns the float bits.
    X87 callf(std::uint32_t pc,std::initializer_list<std::uint32_t> args){return X87(from_bits(call(pc,args)));}
    std::uint32_t u32(std::uint32_t a){return m.u32(a);}
    float f32(std::uint32_t a){return m.f32(a);}
    void p8(std::uint32_t a,std::uint32_t v){m.put8(a,std::uint8_t(v));}
    void p32(std::uint32_t a,std::uint32_t v){m.put32(a,v);}
    void pf(std::uint32_t a,float v){m.putf(a,v);}

    // 481250(full) (46C1F0 passes 0): the manager's race state. full: the request lists +78 / +7C
    // and their counters, +168 = -1, the clocks +17C..+184 = 0, +5810 = 0; otherwise +17C = +180 =
    // 4AF500 * [62812C] (x87, stored twice) and +184 = [62812C]. Then the common reset: +7648 =
    // 0x19A, +3A08 = 1, +7614 = +764C = 1.0, the rest 0.
    void init_481250(std::uint32_t full){
        if(full){
            for(std::uint32_t o:{0x78u,0x7cu,0x88u,0x90u,0x94u,0xa0u,0xa4u,0x13cu,0x140u,0x144u,0x5810u})p32(B+o,0u);
            p32(B+0x98u,1u);p32(B+0xa8u,1u);p32(B+0x168u,0xffffffffu);
            for(std::uint32_t o:{0x17cu,0x180u,0x184u})pf(B+o,0.0f);
        }else{
            const float k=f32(0x62812cu);
            const X87 t=callf(0x4af500u,{})*X87(k);                          // fmul [62812C]
            pf(B+0x184u,k);
            const float v=driving::x87_float(t);pf(B+0x180u,v);pf(B+0x17cu,v);   // fst / fstp
        }
        for(std::uint32_t o:{0x188u,0x7650u,0x7654u,0x7658u,0x765cu,0x148u,0x14cu,0x154u,0x158u,0x15cu,0x150u,0x80u,0x8cu,
                             0x7660u,0x7668u,0x766cu,0x7664u,0x7678u,0x194u,0x198u,0x7644u,0x39fcu,0x3a00u,0x3a04u,0x5808u,
                             0x580cu,0x758cu,0x7590u,0x759cu,0x75ecu,0x7628u,0x75f8u,0x75fcu,0x7600u,0x7618u,0x761cu,0x7604u,
                             0x160u,0x164u,0x19cu,0x1a0u,0xecu})p32(B+o,0u);
        p8(B+0x7588u,0u);
        for(std::uint32_t o:{0x18cu,0x190u,0x3a0cu,0x3a10u,0x7670u,0x7674u,0x767cu,0x7680u,0x7620u,0x7624u,0x760cu})pf(B+o,0.0f);
        p32(B+0x3a08u,1u);p32(B+0x7648u,0x19au);
        const float one=f32(0x62806cu);pf(B+0x7614u,one);pf(B+0x764cu,one);
    }
    // 482920 / 482980 (ECX = a list {.., .., .., head +C, count +10}): each node {item, next, owned}
    // freed (5801A7), its item freed (482920) or destroyed by its scalar deleting destructor
    // (482980: vtable +0, argument 1) when owned; head walks to the next node, count = 0.
    void list_clear(std::uint32_t list,bool objects){
        while(u32(list+0xcu)){
            const std::uint32_t node=u32(list+0xcu),next=u32(node+4u);
            if(node){
                if(const std::uint32_t item=u32(node)){
                    if(u32(node+8u)){
                        if(objects)call(u32(u32(item)),{1u},item);
                        else call(0x5801a7u,{item});
                    }
                    p32(node,0u);
                }
                call(0x5801a7u,{node});
            }
            p32(list+0xcu,next);
        }
        p32(list+0x10u,0u);
    }
    // 482820: the stage's request rows. With the list +7C: the current row (+100[+170]) of the
    // 0x74 records at +3A14.. gets +3A1C = -1 and +3A18 = 0; then the script category
    // 64F080[+5810] (4F1A90 / 4F1BA0, the +A0 loader) gives +84 rows of 0x74 bytes, each added
    // (4FF130(row + 20, 1), 5053A0(row), 4820B0 on the list +7C), +3A18 counting them and +3A14 =
    // +13C.
    void stage_rows_482820(){
        if(!u32(B+0x7cu))return;
        auto rec=[&]{return B+u32(B+0x100u+u32(B+0x170u)*4u)*0x74u;};
        p32(rec()+0x3a1cu,0xffffffffu);p32(rec()+0x3a18u,0u);
        const std::uint32_t loader=B+0xa0u;
        std::uint32_t row=call(0x4f1a90u,{u32(0x64f080u+u32(B+0x5810u)*4u),loader});
        if(!row)return;
        const std::uint32_t n=call(0x4f1ba0u,{u32(0x64f080u+u32(B+0x5810u)*4u),loader});
        p32(B+0x84u,n);
        if(std::int32_t(n)<=0)return;
        // 4828B0..482910: the loop bound is the live +84 (re-read at 482904), not the first count.
        for(std::uint32_t i=0;;row+=0x74u){
            call(0x4ff130u,{row+0x20u,1u},B);
            call(0x5053a0u,{row},B);
            call(0x4820b0u,{row},u32(B+0x7cu));
            p32(rec()+0x3a18u,u32(rec()+0x3a18u)+1u);
            p32(rec()+0x3a14u,u32(B+0x13cu));
            if(!(std::int32_t(++i)<std::int32_t(u32(B+0x84u))))break;
        }
    }
    // 482AF0(loader) (46C2C0): loader +98 + loader*0x10 = 1; loader 1: the list +7C emptied
    // (482920) and +84 = 0; otherwise the 15 resource flags +B0..+E8 = 0.
    void loader_482af0(std::uint32_t loader){
        p32(B+0x98u+loader*0x10u,1u);
        if(loader==1u){
            if(const std::uint32_t list=u32(B+0x7cu)){list_clear(list,false);p32(B+0x84u,0u);}
            return;
        }
        for(std::uint32_t o=0xb0u;o<=0xe8u;o+=4u)p32(B+o,0u);
    }
    // A new list (5802CF, 0x1C bytes): +C..+18 = 0, +8 = 1 (0 when the allocation failed).
    std::uint32_t new_list(){
        const std::uint32_t l=call(0x5802cfu,{0x1cu});
        if(!l)return 0u;
        for(std::uint32_t o=0xcu;o<=0x18u;o+=4u)p32(l+o,0u);
        p32(l+8u,1u);return l;
    }
    // 482B90(stage) (46C2D0): 481250([64F0CE]) then [64F0CE] = 0; the loaders +90 / +A0 reset
    // (blob 0, phase 1); +148 = 0, +168 = stage; the lists +78 (objects, 482340 fills it) and +7C
    // (not owning: +8 = 0) made again; +57FC..+5804 = 0; 4FF030(k, 1) for the 0x42 entries;
    // 4FD490; +16C = 0, +170 = -1, the 15 words +100.. = 0.
    void reset_482b90(std::uint32_t stage){
        init_481250(m.u8(0x64f0ceu));
        p8(0x64f0ceu,0u);
        for(std::uint32_t k=0;k<2u;++k){p32(B+0x90u+k*0x10u,0u);p32(B+0x94u+k*0x10u,0u);p32(B+0x98u+k*0x10u,1u);}
        p32(B+0x148u,0u);p32(B+0x168u,stage);
        if(const std::uint32_t list=u32(B+0x78u)){list_clear(list,true);call(0x5801a7u,{list});p32(B+0x78u,0u);p32(B+0x88u,0u);}
        p32(B+0x78u,new_list());p32(B+0x88u,0u);
        call(0x482340u,{},B);
        if(const std::uint32_t list=u32(B+0x7cu)){list_clear(list,false);call(0x5801a7u,{list});}
        const std::uint32_t rows=new_list();
        p32(B+0x7cu,rows);if(rows)p32(rows+8u,0u);
        for(std::uint32_t o:{0x57fcu,0x5800u,0x5804u})p32(B+o,0u);
        for(std::uint32_t k=0;k<0x42u;++k)record_reset_4ff030(k,1u);
        flags_clear_4fd490();
        p32(B+0x16cu,0u);p32(B+0x170u,0xffffffffu);
        for(std::uint32_t o=0x100u;o<=0x138u;o+=4u)p32(B+o,0u);
    }
    // 4820B0(item) (ECX = a list): a node {item, 0, owned = list +8} (5802CF) appended after the
    // tail +10 (the first one as head +C); +14 = +10 = the new node when it is the first.
    void list_add_4820b0(std::uint32_t list,std::uint32_t item){
        const bool first=!u32(list+0xcu);
        std::uint32_t node=call(0x5802cfu,{0xcu});
        if(node){p32(node,item);p32(node+4u,0u);}
        if(first){
            p32(list+0xcu,node);
            if(node)p32(node+8u,u32(list+8u));
            p32(list+0x14u,u32(list+0xcu));p32(list+0x10u,u32(list+0xcu));
            return;
        }
        p32(u32(list+0x10u)+4u,node);
        if(const std::uint32_t n=u32(u32(list+0x10u)+4u))p32(n+8u,u32(list+8u));
        p32(list+0x10u,u32(u32(list+0x10u)+4u));
    }
    // 482010: the current request row +80 (0 when the player's car +5C is set): with no row, or
    // one of type +8 >= 7, the last row of the list +7C whose segment window (+0 - 0x20,
    // +2 + 0x1E) holds the player's segment (+64), walking the list cursor +14.
    void current_row_482010(){
        const std::uint32_t car=u32(B+0x7660u);
        if(!car)return;
        if(u32(car+0x5cu)){p32(B+0x80u,0u);return;}
        if(const std::uint32_t row=u32(B+0x80u);row&&std::int32_t(u32(row+8u))<7)return;
        const std::uint32_t list=u32(B+0x7cu);
        std::uint32_t node=u32(list+0xcu);p32(list+0x14u,node);
        std::uint32_t item=node?u32(node):0u;
        p32(B+0x80u,0u);
        while(item){
            const std::int32_t seg=std::int16_t(m.u16(u32(B+0x7660u)+0x64u));
            if(seg>std::int32_t(std::int16_t(m.u16(item)))-0x20&&seg<std::int32_t(std::int16_t(m.u16(item+2u)))+0x1e)p32(B+0x80u,item);
            const std::uint32_t cur=u32(list+0x14u);
            if(!cur)break;
            const std::uint32_t next=u32(cur+4u);p32(list+0x14u,next);
            if(!next)break;
            item=u32(next);
        }
    }
    // 482140 (46C200, event 0x190 control, each frame): the manager's frame.
    void control_482140(){
        if(u32(B+0x154u)&&!u32(B+0x158u)){call(0x500150u,{},B);p32(B+0x762cu,0u);}
        p32(B+0x17cu,u32(B+0x180u));
        const X87 now=callf(0x4af500u,{})*X87(f32(0x62812cu));                 // fmul [62812C]
        p32(B+0x7660u,0u);
        const float t=driving::x87_float(now);pf(B+0x180u,t);                    // fst +180
        pf(B+0x184u,driving::x87_float(now-X87(f32(B+0x17cu))));                 // fsub +17C from the unrounded ST0
        if((m.u8(0x79fb50u)&3u)==2u)p32(B+0x7660u,u32(0x799d18u));               // event 8 open: the player's car
        screen_4faeb0();
        progress_4fc490();
        const std::uint32_t mode=u32(0x78026cu);
        if(mode==0x10u||mode==0x12u){
            const float a=f32(B+0x18cu)+f32(0x5b0320u);                           // addss
            pf(B+0x18cu,a);
            std::uint32_t abits;std::memcpy(&abits,&a,4);
            const float w=driving::x87_float(callf(0x449470u,{abits}));          // 449470: fst then fstp
            pf(B+0x18cu,w);
            std::uint32_t wbits;std::memcpy(&wbits,&w,4);
            pf(B+0x190u,driving::x87_float(callf(0x449360u,{wbits})));
            current_row_482010();
            if(const std::uint32_t row=u32(B+0x80u)){
                row_505850(row);
                if(!u32(B+0x188u)){
                    const std::uint32_t r=rate_4fb390(u32(B+0x80u));
                    p32(B+0x7664u,r);
                    if(r&&u32(u32(B+0x80u)+8u)==4u)ring_4ffec0(u32(B+0x80u));
                }
            }else if(!u32(B+0x188u))p32(B+0x7664u,rate_4fb390(0u));
            if(const std::uint32_t list=u32(B+0x78u);list&&!u32(u32(B+0x7660u)+0x5cu)){
                std::uint32_t node=u32(list+0xcu);p32(list+0x14u,node);
                for(std::uint32_t obj=node?u32(node):0u;obj;){
                    call(u32(u32(obj)+0xcu),{},obj);                              // the request object's control (vtable +C)
                    const std::uint32_t l=u32(B+0x78u),cur=u32(l+0x14u);
                    if(!cur)break;
                    const std::uint32_t next=u32(cur+4u);p32(l+0x14u,next);
                    if(!next)break;
                    obj=u32(next);
                }
            }
        }
        total_4ff5a0();
        if(u32(0x78026cu)==0x10u)counters_4fee30();
        if(u32(B+0x154u)&&u32(B+0x15cu)!=0xffffffffu)popup_4fe3c0();
        indicator_4fd1d0();
        if(u32(0x78026cu)==0x10u){result_4fd720();banner_time_4fdf60();}
        goal_4fea00();
        panel_timer_4fe310();
        sprites_4fc7b0();
        call(0x45bcd0u,{});
    }
    // 45AF80 / 45AF90: the trigger / target marker objects of the language 4493C0 (64A9E8 / 64AA00).
    std::uint32_t marker_45af80(bool target){return u32((target?0x64aa00u:0x64a9e8u)+call(0x4493c0u,{})*4u);}
    // Walks a list's nodes from its head +C with the cursor +14 (re-read from `owner` + `field`
    // after each item, as the PC does), calling `each(item)`.
    template<class F> void walk(std::uint32_t field,F&& each){
        std::uint32_t list=u32(B+field);if(!list)return;
        const std::uint32_t node=u32(list+0xcu);p32(list+0x14u,node);
        for(std::uint32_t item=node?u32(node):0u;item;){
            each(item);
            list=u32(B+field);const std::uint32_t cur=u32(list+0x14u);
            if(!cur)return;
            const std::uint32_t next=u32(cur+4u);p32(list+0x14u,next);
            if(!next)return;
            item=u32(next);
        }
    }
    // 481810 (46C210, event 0x190 display): the request objects' displays (vtable +10); in modes
    // 10 / 12 / 14 / 22 the current row's panel (505E90 / 5064E0) once the player is within 0x1E
    // segments of it (rows of type 5..7 excepted); then, while the race runs (+188 = 0), the
    // trigger / target road markers (505CA0) of the rows +7C within 100 segments before their
    // segments +0 / +2 (+2 only with a target +58 of type != 0x10).
    void display_481810(){
        walk(0x78u,[&](std::uint32_t obj){call(u32(u32(obj)+0x10u),{},obj);});
        const std::uint32_t mode=u32(0x78026cu);
        if(mode==0x10u||mode==0x12u||mode==0x14u||mode==0x22u){
            const std::uint32_t row=u32(B+0x80u),car=u32(B+0x7660u);
            if(row&&car&&!u32(car+0x5cu)){
                const std::uint32_t type=u32(row+8u);
                if(type!=5u&&type!=6u&&type!=7u&&
                   std::int32_t(std::int16_t(m.u16(car+0x64u)))>std::int32_t(std::int16_t(m.u16(row)))-0x1e){
                    call(0x505e90u,{row,u32(B+0x39fcu)},B);
                    call(0x5064e0u,{u32(B+0x80u),u32(B+0x3a00u),u32(B+0x3a04u)},B);
                }
            }
        }
        if(!u32(B+0x7cu)||u32(B+0x188u))return;
        const std::uint32_t car=u32(B+0x7660u);
        if(!car||u32(car+0x5cu))return;
        constexpr std::uint32_t One=0x3f800000u;
        walk(0x7cu,[&](std::uint32_t row){
            const std::int32_t seg=std::int16_t(m.u16(u32(B+0x7660u)+0x64u));
            const std::int32_t s0=std::int16_t(m.u16(row));
            if(seg>s0-0x64&&seg<s0+2)call(0x505ca0u,{std::uint32_t(s0),marker_45af80(false),0u,One,One},B);
            const std::int32_t s2=std::int16_t(m.u16(row+2u));
            const std::int32_t seg2=std::int16_t(m.u16(u32(B+0x7660u)+0x64u));
            if(seg2>s2-0x64&&seg2<s2+2)
                if(const std::uint32_t t=u32(row+0x58u);t&&u32(t)!=0x10u)call(0x505ca0u,{std::uint32_t(s2),marker_45af80(true),0u,One,One},B);
        });
    }
    // The 0x74-byte stage record of the current stage slot (+100[+170]): +3A14...
    std::uint32_t stage_rec(){return B+u32(B+0x100u+u32(B+0x170u)*4u)*0x74u;}
    // 4FC490 (482140, each frame): the player's progress +7690 (4A6CF0; previous +7694), 4FAFA0;
    // on the player's car turning +5C with +184 clear (once, +75F8): the stage result (5000E0(1)
    // on a forced goal stage +148 with +68 = 0, +5810 = 0, +7600 = 1; else 4FF210, +7600 = 0);
    // the goal sequence start (46C370) on a goal stage once 450240 = 1; 4FF6B0 / 4FFAA0 while
    // +5814; and on a stage change (450130): 500070's points (4EF4F0, +580C), the next stage slot
    // +16C, then either the next stage (+150 = 1: the 0x42 entries reset, 4FD490, a new slot
    // +170 from +140 / +13C, the timed 500150 / 4FE3C0 restart, 44FE30(6000)) or 4FDF20, and
    // the slot's +3A20 / +3A24 / +3A80 = 0, +7678 = 0, +767C = +7680 = 0.
    void progress_4fc490(){
        if(!u32(B+0x7660u))return;
        p32(B+0x7694u,u32(B+0x7690u));
        pf(B+0x7690u,driving::x87_float(callf(0x4a6cf0u,{u32(B+0x7660u)})));
        mean_speed_4fafa0();
        const std::uint32_t car=u32(B+0x7660u);
        if(!u32(car+0x184u)&&u32(car+0x5cu)){
            if(!u32(B+0x75f8u)){
                p32(B+0x7610u,u32(B+0x16cu));
                if(u32(B+0x148u)){
                    if(!u32(B+0x68u))call(0x5000e0u,{1u},B);
                    p32(B+0x5810u,0u);p32(B+0x7600u,1u);
                }else{call(0x4ff210u,{},B);p32(B+0x7600u,0u);}
                p32(B+0x75f8u,1u);
            }
            call(0x450240u,{});
            if(!u32(B+0x148u))bonus_4ff680();
            if(u32(B+0x15cu)==u32(B+0x140u))p32(B+0x15cu,0xffffffffu);
        }
        if(u32(B+0x148u)&&!u32(B+0x7604u)&&call(0x450240u,{})==1u){
            if(u32(B+0x68u))call(0x5000e0u,{1u},B);
            call(0x46c370u,{});
        }
        if(u32(B+0x5814u)){
            const std::uint32_t pc2=u32(B+0x7660u);
            if(u32(pc2+0x5cu))bonus_frame_4ff6b0();
            else if(u32(pc2+0x184u))section_bonus_4ffaa0();
        }
        if(!call(0x450130u,{}))return;
        const std::uint32_t points=call(0x500070u,{u32(B+0x100u+u32(B+0x16cu)*4u)},B);
        call(0x4ef4f0u,{points});
        p32(B+0x580cu,u32(B+0x580cu)+points);
        p32(B+0x16cu,u32(B+0x16cu)+1u);
        if(u32(B+0x150u)==1u){
            for(std::uint32_t o:{0x57fcu,0x5800u,0x5804u})p32(B+o,0u);
            for(std::uint32_t k=0;k<0x42u;++k)record_reset_4ff030(k,0u);
            flags_clear_4fd490();
            p32(B+0x170u,0xffffffffu);p32(B+0x16cu,0u);
            for(std::uint32_t o=0x100u;o<=0x138u;o+=4u)p32(B+o,0u);
            p32(B+0x170u,u32(B+0x170u)+1u);
            p32(B+0x100u+u32(B+0x170u)*4u,u32(B+0x140u));
            p32(stage_rec()+0x3a14u,u32(B+0x13cu));
            if(u32(B+0x154u)){
                p32(B+0x158u,0u);call(0x500150u,{},B);
                p32(B+0x762cu,0u);popup_4fe3c0();
                p32(B+0x762cu,0xa0u);p32(B+0x160u,0u);
            }
            call(0x44fe30u,{0x1770u});
        }else banner_4fdf20();
        p32(B+0x150u,0u);
        if(u32(B+0x170u)>=u32(B+0x16cu)){
            p32(stage_rec()+0x3a20u,0u);p32(stage_rec()+0x3a24u,0u);p32(stage_rec()+0x3a80u,0u);
        }
        if(u32(B+0x154u)&&u32(B+0x15cu)==u32(B+0x140u))p32(B+0x160u,u32(B+0x160u)+0x1388u);
        p32(B+0x7678u,0u);pf(B+0x767cu,0.0f);pf(B+0x7680u,0.0f);
    }
    // 4FC7B0: the sprite resources +5828 (15), +6188 (31) and +74E8 ticked (4659F0).
    void sprites_4fc7b0(){
        for(std::uint32_t k=0;k<15u;++k)call(0x4659f0u,{},B+0x5828u+k*0xa0u);
        for(std::uint32_t k=0;k<31u;++k)call(0x4659f0u,{},B+0x6188u+k*0xa0u);
        call(0x4659f0u,{},B+0x74e8u);
    }
    // 4FAEB0: the player's screen position for the panels: with the camera [79F574] +34A > 1, the
    // offset 5E0AC8[course choice 48B140] (12 bytes) through the car's matrix (409F90, 40A7D0),
    // then the camera's projection (40A170 of +140, 449940 with +B0 / +B4): +7684 = x,
    // +7688 = -y; otherwise the constants [5B0210] / [5B020C].
    void screen_4faeb0(){
        if(!u32(B+0x7660u))return;
        const std::uint32_t cam=u32(0x79f574u);
        if(!(std::int8_t(m.u8(cam+0x34au))>1)){p32(B+0x7684u,u32(0x5b0210u));p32(B+0x7688u,u32(0x5b020cu));return;}
        const std::int32_t choice=std::int8_t(call(0x48b140u,{}));
        const std::uint32_t v=Scratch;   // the PC's 12-byte local
        for(std::uint32_t q=0;q<12u;q+=4u)p32(v+q,u32(0x5e0ac8u+std::uint32_t(choice*12)+q));
        call(0x409f90u,{u32(B+0x7660u)+0xb0u});
        call(0x40a7d0u,{v,v});
        call(0x40a170u,{cam+0x140u});
        (void)call(0x449940u,{u32(cam+0xb0u),u32(cam+0xb4u),v,v});
        pf(B+0x7684u,enhancements::hud_projected_x(f32(v)));   // port: x on the 16:9 2D layer (the same bits at 4:3)
        pf(B+0x7688u,0.0f-f32(v+4u));
        call(0x40a010u,{});
    }
    // 4FAFA0: the player's mean speed: +7678 frames (below 20000, else both reset) summing the car's
    // +1C4 into +767C; +7680 = +767C / frames * [5A460C] * the car parameters' +2438.
    void mean_speed_4fafa0(){
        const std::uint32_t car=u32(B+0x7660u);
        if(!car)return;
        const std::int32_t n=std::int32_t(u32(B+0x7678u));
        if(n>=0x4e20){p32(B+0x7678u,0u);pf(B+0x767cu,0.0f);return;}
        p32(B+0x7678u,std::uint32_t(n+1));
        const float sum=f32(car+0x1c4u)+f32(B+0x767cu);
        pf(B+0x767cu,sum);
        pf(B+0x7680u,((sum/float(n+1))*f32(0x5a460cu))*f32(u32(car+0x2b4u)+0x2438u));
    }
    // 4FF5A0: the total +57FC = the stage records' scores +3A20 of the slots 0..+16C, plus +160.
    std::uint32_t total_4ff5a0(){
        p32(B+0x57fcu,0u);
        for(std::int32_t i=0;i<=std::int32_t(u32(B+0x16cu));++i)
            p32(B+0x57fcu,u32(B+0x57fcu)+u32(B+u32(B+0x100u+std::uint32_t(i)*4u)*0x74u+0x3a20u));
        p32(B+0x57fcu,u32(B+0x57fcu)+u32(B+0x160u));
        return u32(B+0x57fcu);
    }
    // 4FF680: +5814 = 1, the 16 bytes +5818.. = 0 and the word +581E = 0xFFFF.
    void bonus_4ff680(){p32(B+0x5814u,1u);for(std::uint32_t o=0;o<16u;o+=4u)p32(B+0x5818u+o,0u);m.put16(B+0x581eu,0xffffu);}
    // 4FE310: while +7628, +7624 += +184 (the frame's clock step); past [628138] the resource +5D28
    // is released (465250) and +7628 = 0.
    void panel_timer_4fe310(){
        if(!u32(B+0x7628u))return;
        const float t=f32(B+0x184u)+f32(B+0x7624u);
        pf(B+0x7624u,t);
        if(t>f32(0x628138u)){call(0x465250u,{},B+0x5d28u);p32(B+0x7628u,0u);}
    }
    // 4FE3C0: the popup 2B0020 on the resource +5DC8 by the frame count +762C: created at 0
    // (465860, at 170, -50, scaled 1.3 x 1.1 x 1), closed at 0xC8 (465970), released at 0x154.
    void popup_4fe3c0(){
        const std::uint32_t n=u32(B+0x762cu),r=B+0x5dc8u;
        if(n==0u)call(0x465860u,{0x2b0020u,0xffffffffu,0xffffffffu,2u,0u,0x432a0000u,0xc2480000u,0x3fa66666u,0x3f8ccccdu,0x3f800000u,0u},r);
        else if(n==0xc8u)call(0x465970u,{},r);
        else if(n==0x154u)call(0x465250u,{},r);
        p32(B+0x762cu,n+1u);
    }
    // The counting step of a score difference: 200 / 20 / 4 / 3 / 2 / 1 by its size (4FEEC2).
    static std::int32_t count_step(std::int32_t a,std::int32_t previous){
        if(a>1000)return 200;if(a>100)return 20;if(a>20)return 4;if(a>10)return 3;if(a>1)return 2;if(a==1)return 1;
        return previous;
    }
    // 4FEE30 (mode 16, each frame): the shown scores count towards the real ones every few frames
    // (+5804; 2, 4, 8 or 16 frames as the total's gap +57FC - +5800 shrinks): each stage record's
    // +3A24 towards +3A20, then the total +5800 towards +57FC with the tick 0xD5 (up) or 0xD4
    // (down, with the 2B000E alert on the resource +6188 when its sprite +6190 is free).
    void counters_4fee30(){
        const std::uint32_t frames=u32(B+0x5804u)+1u;p32(B+0x5804u,frames);
        const std::int32_t gap=std::int32_t(u32(B+0x57fcu)-u32(B+0x5800u));
        std::int32_t period=gap>=0x14?2:4;
        if(gap<0xa)period+=4;
        if(gap<5)period+=8;
        if(!(std::int32_t(frames)>period))return;
        std::int32_t step=0;
        for(std::int32_t i=0;i<=std::int32_t(u32(B+0x16cu));++i){
            const std::uint32_t rec=B+u32(B+0x100u+std::uint32_t(i)*4u)*0x74u;
            const std::int32_t d=std::int32_t(u32(rec+0x3a20u)-u32(rec+0x3a24u));
            if(!d)continue;
            const std::int32_t sign=d>0?1:-1;
            step=count_step(d<0?-d:d,step);
            p32(rec+0x3a24u,u32(rec+0x3a24u)+std::uint32_t(step*sign));
        }
        const std::int32_t d=std::int32_t(u32(B+0x57fcu)-u32(B+0x5800u));
        if(!d){p32(B+0x5804u,0u);return;}
        const std::int32_t sign=d>0?1:-1;
        step=count_step(d<0?-d:d,step);
        p32(B+0x5800u,u32(B+0x5800u)+std::uint32_t(step*sign));
        if(sign>=0)call(0x424940u,{0xd5u});
        else{
            call(0x424940u,{0xd4u});
            if(u32(B+0x6190u)==0xffffffffu){
                // This alert belongs to the passenger score panel, unlike
                // the separate indicator projected over the car (+74E8).
                enhancements::HudSidesScope right(enhancements::HudSides::Right);
                call(0x465860u,{0x2b000eu,0xffffffffu,0xffffffffu,9u,3u,0x43160000u,0x43340000u,0x3f800000u,0x3f800000u,0x3f800000u,0u},B+0x6188u);
                call(0x465970u,{},B+0x6188u);
            }
        }
        p32(B+0x5804u,0u);
    }
    // cvttss2si: truncation, 0x80000000 for NaN and out of range values.
    static std::int32_t cvtt(float v){return (v>=-2147483648.0f&&v<2147483648.0f)?std::int32_t(v):std::int32_t(0x80000000u);}
    // The row indicator `token` on the resource +74E8 at the player's screen point +7684 / +7688
    // (465860, then follows +7684 (+98 / +9C) and is shown, 465970).
    void indicator_show(std::uint32_t token){
        const std::uint32_t r=B+0x74e8u;
        call(0x465860u,{token,0x1fu,0x3cu,3u,0u,u32(B+0x7684u),u32(B+0x7688u),0x3f800000u,0x3f800000u,0x3f800000u,0u},r);
        p32(r+0x98u,B+0x7684u);p32(r+0x9cu,1u);
        call(0x465970u,{},r);
    }
    // 4FD1D0 (each frame): the current row's indicator. Type 3: 2B000F at once (+7594 / +7598 /
    // 850B94 reset). Type 4 (a distance request): its pause flag 465290 follows the race state
    // +188; when the row's +28 / +2C grew by [6280C0] / [6282A0] (or on +7590 / +758C) 4FD060(1 / 0)
    // runs (the latter counting 850B94), and the digit 5E0C94[(+28 - +2C, 0 at least) mod 7] is
    // shown after 4 of the latter or on the former. Type 5: the indicator released.
    void indicator_4fd1d0(){
        auto done=[&]{p32(B+0x758cu,0u);p32(B+0x7590u,0u);};
        std::uint32_t row=u32(B+0x80u);
        if(!row){done();return;}
        const std::uint32_t type=u32(row+8u),r=B+0x74e8u;
        if(type==3u){
            pf(B+0x7594u,0.0f);pf(B+0x7598u,0.0f);done();p32(0x850b94u,0u);
            indicator_show(0x2b000fu);done();return;
        }
        if(type==5u){call(0x465250u,{},r);done();return;}
        if(type!=4u){done();return;}
        if(u32(B+0x188u)){
            if(u32(B+0x74f0u)!=0xffffffffu&&!u32(B+0x7508u))call(0x465290u,{1u},r);
            return;
        }
        if(u32(B+0x74f0u)!=0xffffffffu&&u32(B+0x7508u)==1u)call(0x465290u,{0u},r);
        row=u32(B+0x80u);
        if(!u32(row+0x58u)){done();return;}
        bool first=false;
        if(f32(row+0x28u)-f32(B+0x7594u)>=f32(0x6280c0u)||u32(B+0x7590u)==1u){
            p32(B+0x7594u,u32(row+0x28u));marker_4fd060(1u);first=true;}
        row=u32(B+0x80u);
        if(f32(row+0x2cu)-f32(B+0x7598u)>=f32(0x6282a0u)||u32(B+0x758cu)==1u){
            p32(B+0x7598u,u32(row+0x2cu));marker_4fd060(0u);p32(0x850b94u,u32(0x850b94u)+1u);}
        row=u32(B+0x80u);
        float v=f32(row+0x28u)-f32(row+0x2cu);
        if(0.0f>v)v=0.0f;
        const std::int32_t digit=cvtt(v)%7;
        const std::uint32_t token=u32(0x5e0c94u+std::uint32_t(digit*4));
        if(std::int32_t(u32(0x850b94u))>3){indicator_show(token);done();p32(0x850b94u,0u);return;}
        if(!first){done();return;}
        indicator_show(token);done();
    }
    // 4FDF20: the stage's result banner: +760C = [6280C0] (its time), the sprite 2C00B2 (428460,
    // layer 6, 3, at 0 / 0xF0) and the sounds 0x4D / 0x16C.
    void banner_4fdf20(){
        p32(B+0x760cu,u32(0x6280c0u));
        call(0x428460u,{0x2c00b2u,6u,3u,0u,0xf0u});
        call(0x424940u,{0x4du});call(0x424940u,{0x16cu});
    }
    // 4FDF60: the banner time +760C counts down by the frame step +184 (to 0).
    void banner_time_4fdf60(){
        const float t=f32(B+0x760cu);
        if(!(t>0.0f))return;
        const float v=t-f32(B+0x184u);
        pf(B+0x760cu,v);
        if(0.0f>v)pf(B+0x760cu,0.0f);
    }
    // The goal sequence's dial position: (the stage slot's record +3A3C + 8) mod 6.
    std::int32_t dial(std::uint32_t slot){return std::int32_t(u32(B+u32(B+0x100u+slot*4u)*0x74u+0x3a3cu)+8u)%6;}
    // 4FEA00 (each frame): the goal sequence, state +7604 (+7608 its value at the last frame). 1:
    // first frame +7614 = 1, +7628 = 0; then once 4FD6E0 the dial 2C000F on +5C88 (465860 /
    // 465970), state 2. 2..6: every [5E0DB8] seconds the dial turns (+7618 mod 7); after 8 turns the
    // next stage slot (+7614 = 2) or, past the last (+16C), state 7. 7 / 8: +7614 = 0.5, the dial
    // released. 9: 4FE290 and the sound 0xA8 (+7614 = 0.73). 11: Clarissa's line 5E0D94[+5808]
    // (45BD30, +7614 = 1.77). 14: once the result resource +5D30 is free, the next mode (43F8C0:
    // 0x22 with 43F860, else 0x18).
    void goal_4fea00(){
        const std::uint32_t s=u32(B+0x7604u);
        auto end=[&]{p32(B+0x7608u,u32(B+0x7604u));};
        switch(s){
        case 0:p32(B+0x7608u,0u);return;
        case 1:
            if(!u32(B+0x7608u)){p32(B+0x7614u,u32(0x62806cu));p32(B+0x7628u,0u);p32(B+0x7608u,s);return;}
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7604u,2u);p32(B+0x7620u,u32(0x5e0db8u));
            {const std::int32_t r=dial(0u);p32(B+0x761cu,8u);p32(B+0x7618u,std::uint32_t(r));}
            call(0x465860u,{0x2c000fu,0u,0x5au,2u,1u,0u,0xc3020000u,0x3f800000u,0x3f800000u,0x3f800000u,0u},B+0x5c88u);
            call(0x465970u,{},B+0x5c88u);
            end();return;
        case 2:case 3:case 4:case 5:case 6:{
            const float t=f32(B+0x7620u)-f32(B+0x184u);
            pf(B+0x7620u,t);
            if(!(0.0f>=t)){end();return;}                                    // jb: 0 < t (or unordered)
            const std::uint32_t turn=u32(B+0x7618u)+1u;
            p32(B+0x7620u,u32(0x5e0db8u));p32(B+0x7618u,turn);
            if(std::int32_t(turn)>6)p32(B+0x7618u,0u);
            const std::uint32_t left=u32(B+0x761cu)-1u;p32(B+0x761cu,left);
            if(std::int32_t(left)>0){end();return;}
            p32(B+0x7614u,u32(0x6280b0u));
            if(std::int32_t(s-1u)<std::int32_t(u32(B+0x16cu)))p32(B+0x7604u,s+1u);else p32(B+0x7604u,7u);
            p32(B+0x7620u,u32(0x62813cu));
            const std::int32_t r=dial(u32(B+0x7604u)-1u);
            p32(B+0x761cu,8u);p32(B+0x7608u,u32(B+0x7604u));p32(B+0x7618u,std::uint32_t(r));
            return;}
        case 7:
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7604u,8u);p32(B+0x7614u,u32(0x628064u));end();return;
        case 8:
            p32(B+0x7614u,u32(0x628064u));p32(B+0x7604u,9u);call(0x465250u,{},B+0x5c88u);end();return;
        case 9:
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7614u,u32(0x5e0db4u));p32(B+0x7604u,0xbu);
            call(0x4fe290u,{},B);call(0x424940u,{0xa8u});
            end();return;
        case 11:
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7614u,u32(0x5e0db0u));p32(B+0x7604u,0xeu);
            call(0x45bd30u,{u32(0x5e0d94u+u32(B+0x5808u)*4u),0x3cu,0xfu});
            end();return;
        case 14:
            if(u32(B+0x5d30u)==0xffffffffu){
                p32(B+0x7604u,0xfu);
                call(0x43f8c0u,{(call(0x43f860u,{})&0xffu)?0x22u:0x18u});
            }
            end();return;
        default:end();return;
        }
    }
    // 4FD6E0: the sequence timer +7614 counts down by the frame step +184; 1 (and 0) once it ran out.
    std::uint32_t timer_4fd6e0(){
        const float t=f32(B+0x7614u)-f32(B+0x184u);
        pf(B+0x7614u,t);
        if(0.0f<t||t!=t)return 0u;                                           // jb: 0 < t or unordered
        pf(B+0x7614u,0.0f);return 1u;
    }
    // 4FD720 (mode 16, each frame): the stage result sequence of the finished stage slot +7610,
    // state +75F8 (+75FC its value at the last frame). With +3A18 rows (10 frames per dial step
    // above 3 rows, else 15): 1: the timer, then the rows' dial (+3A50, sound 0xA9). 2..6: each row
    // in turn (every [5E0CF0] s; its sound 5E0CD4[+3A48 + row]), then 7. 7 (after the stage end
    // +7600 = 0 or the next stage +150 = 1): 9. 9 / 10: the stage's grade dial (+3A3C, every
    // [5E0CD0] s), its sprite 5E0CB4[grade] (428320) and sound. 11: 0, or 12 with a result +5810.
    // 12 / 13: the result sprite 2B0040.. (sound 0xDB), then its jingle 0x1CC.. and state 0.
    void result_4fd720(){
        const std::uint32_t slot_at=B+0x100u+u32(B+0x7610u)*4u;
        auto rec=[&]{return B+u32(slot_at)*0x74u;};
        const std::int32_t rows=std::int32_t(u32(rec()+0x3a18u));
        const std::uint32_t period=rows>3?10u:15u;
        if(!rows){p32(B+0x75f8u,0u);p32(B+0x75fcu,0u);return;}
        auto end=[&]{p32(B+0x75fcu,u32(B+0x75f8u));};
        auto dial_from=[&](std::uint32_t v){
            const std::int32_t r=std::int32_t(v+period)%6;
            p32(B+0x761cu,period);p32(B+0x75fcu,u32(B+0x75f8u));p32(B+0x7618u,std::uint32_t(r));};
        auto turn=[&](std::uint32_t step_at)->bool{   // the dial's frames: true once its 8 / 10 / 15 turns ended
            const float t=f32(B+0x7620u)-f32(B+0x184u);
            pf(B+0x7620u,t);
            if(!(0.0f>=t))return false;
            const std::uint32_t n=u32(B+0x7618u)+1u;
            p32(B+0x7620u,u32(step_at));p32(B+0x7618u,n);
            if(std::int32_t(n)>6)p32(B+0x7618u,0u);
            const std::uint32_t left=u32(B+0x761cu)-1u;p32(B+0x761cu,left);
            return !(std::int32_t(left)>0);
        };
        const std::uint32_t s=u32(B+0x75f8u);
        switch(s){
        case 0:p32(B+0x75fcu,0u);return;
        case 1:
            if(!u32(B+0x75fcu)){p32(B+0x7614u,u32(0x62806cu));p32(B+0x75fcu,s);return;}
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x75f8u,2u);p32(B+0x7620u,u32(0x5e0cf0u));
            {const std::int32_t r=std::int32_t(u32(B+u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u+0x3a50u)+period)%6;
             p32(B+0x761cu,period);p32(B+0x7618u,std::uint32_t(r));}
            call(0x424940u,{0xa9u});
            end();return;
        case 2:case 3:case 4:case 5:case 6:{
            if(!turn(0x5e0cf0u)){end();return;}
            call(0x424940u,{u32(0x5e0cd4u+u32(rec()+s*4u+0x3a48u)*4u)});
            p32(B+0x7614u,u32(0x6280b0u));
            const std::uint32_t row_at=B+0x100u+u32(B+0x7610u)*4u;
            if(std::int32_t(s-1u)>=std::int32_t(u32(B+u32(row_at)*0x74u+0x3a18u)))p32(B+0x75f8u,7u);else p32(B+0x75f8u,s+1u);
            p32(B+0x7620u,u32(0x62813cu));
            dial_from(u32(B+u32(row_at)*0x74u+u32(B+0x75f8u)*4u+0x3a4cu));
            return;}
        case 7:
            if(u32(B+0x7600u)&&u32(B+0x150u)!=1u){end();return;}
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x75f8u,9u);p32(B+0x7614u,u32(0x62806cu));p32(B+0x75fcu,9u);return;
        case 9:
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7614u,u32(0x62806cu));p32(B+0x75f8u,0xau);p32(B+0x7620u,u32(0x5e0cd0u));
            dial_from(u32(B+u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u+0x3a3cu));
            return;
        case 10:
            if(!turn(0x5e0cd0u)){end();return;}
            p32(B+0x7614u,u32(0x6281ecu));p32(B+0x75f8u,0xbu);
            call(0x428320u,{u32(0x5e0cb4u+u32(rec()+0x3a3cu)*4u),9u,3u});
            call(0x424940u,{u32(0x5e0cd4u+u32(B+u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u+0x3a3cu)*4u)});
            end();return;
        case 11:
            if(!timer_4fd6e0()){end();return;}
            p32(B+0x7614u,u32(0x5b005cu));
            {const std::uint32_t next=std::int32_t(u32(B+0x5810u))<=0?0u:0xcu;p32(B+0x75f8u,next);p32(B+0x75fcu,next);}
            return;
        case 12:
            if(timer_4fd6e0()){
                const std::uint32_t r=u32(B+0x5810u);
                if(r==1u)call(0x428320u,{0x2b0040u,7u,3u});
                else if(r==2u)call(0x428320u,{0x2b0041u,7u,3u});
                else if(r==3u)call(0x428320u,{0x2b0042u,7u,3u});
                call(0x424940u,{0xdbu});
                p32(B+0x75f8u,0xdu);p32(B+0x7614u,u32(0x628064u));
            }
            [[fallthrough]];
        case 13:
            if(!timer_4fd6e0()){end();return;}
            switch(u32(B+0x5810u)){
            case 1:call(0x424940u,{0x1ccu});break;
            case 2:call(0x424940u,{0x1cdu});call(0x424940u,{0xd9u});break;
            case 3:call(0x424940u,{0x1ceu});call(0x424940u,{0xdau});break;
            default:break;
            }
            p32(B+0x75f8u,0u);end();return;
        default:end();return;
        }
    }
    // The current stage slot's score +3A20 lowered by `penalty` (to 0 when the total +57FC, after
    // 4FF5A0, is not above it).
    void penalty(std::int32_t amount){
        total_4ff5a0();
        const std::uint32_t at=B+u32(B+0x100u+u32(B+0x16cu)*4u)*0x74u+0x3a20u;
        if(std::int32_t(u32(B+0x57fcu))>amount)p32(at,u32(at)-std::uint32_t(amount));else p32(at,0u);
    }
    // 4FB390(row) (each frame): the player's driving rated for the current row (types 3..5 with a
    // rating table [+58]+C: its +0 / +4 / +8 / +C / +10 / +14 weights into the row's rating +2C,
    // capped at 100, and the counters +38..+54) or, without one, penalties on the stage score:
    // a crash (+2F0 kind 1/2/5/6/12..14: Clarissa's 0x14D / 0x14E, or 50 and 0x150), a hit car
    // (kinds 3/4/7 faster than the other car +DD4: 0x149, or 20 and 0x14C), the 4000000 state (10),
    // 500000 (only rated); then, rated, each wheel off the road (+24C..+258 outside the mask
    // 2F03F82) and the 20000 state. 1 when something counted.
    std::uint32_t rate_4fb390(std::uint32_t row){
        const bool rated=row&&std::int32_t(u32(row+8u))>=3&&std::int32_t(u32(row+8u))<=5;
        const std::uint32_t table=rated&&u32(row+0x58u)?u32(u32(row+0x58u)+0xcu):0u;
        const std::uint32_t car=u32(B+0x7660u);
        if(!car)return 0u;
        auto add=[&](std::uint32_t weight_at,float scale){pf(row+0x2cu,f32(weight_at)*scale+f32(row+0x2cu));};
        auto inc=[&](std::uint32_t at){p32(row+at,u32(row+at)+1u);};
        auto voice=[&](std::uint32_t id){call(0x45bd30u,{id,0x3cu,5u});};
        std::uint32_t result=0u;
        const std::uint32_t flags=u32(car+4u);
        if((flags&0x80000u)||(m.u8(car+0x2f0u)&1u)){
            const std::uint32_t kind=((u32(car+0x2f0u)>>2)&0x1fu)-1u;
            if(kind<=13u){
                const std::uint32_t k=kind+1u;
                if(k==1u||k==2u||k==5u||k==6u||k==12u||k==13u||k==14u){
                    if(rated){
                        call(0x45bcc0u,{});
                        voice((m.u8(car+0x2f0u)&0x7cu)==4u?0x14du:0x14eu);
                        pf(row+0x2cu,f32(table)+f32(row+0x2cu));inc(0x38u);inc(0x48u);
                        penalty(cvtt(f32(table)));
                    }else{
                        total_4ff5a0();
                        const std::uint32_t at=B+u32(B+0x100u+u32(B+0x16cu)*4u)*0x74u+0x3a20u;
                        if(std::int32_t(u32(B+0x57fcu))>0x32)p32(at,u32(at)-0x32u);else p32(at,0u);
                        voice(0x150u);
                    }
                    result=1u;
                }else if(k==3u||k==4u||k==7u){
                    result=1u;
                    const std::uint32_t other=u32(car+0xdd4u);
                    if(other!=0x19au&&((flags&0x4000000u)||f32(car+0x1c4u)>f32(u32(0x799b38u+other*0x3cu)+0x1c4u))){
                        if(rated){
                            pf(row+0x2cu,f32(table+4u)+f32(row+0x2cu));
                            call(0x45bcc0u,{});voice(0x149u);
                            inc(0x44u);inc(0x38u);
                            penalty(cvtt(f32(table+4u)));
                        }else{
                            total_4ff5a0();
                            const std::uint32_t at=B+u32(B+0x100u+u32(B+0x16cu)*4u)*0x74u+0x3a20u;
                            if(std::int32_t(u32(B+0x57fcu))>0x14)p32(at,u32(at)-0x14u);else p32(at,0u);
                            voice(0x14cu);
                        }
                    }
                }
            }
        }else if(flags&0x4000000u){
            if(rated){
                pf(row+0x2cu,f32(table+8u)+f32(row+0x2cu));inc(0x40u);inc(0x38u);
                penalty(cvtt(f32(table+8u)));
            }else penalty(10);
            result=1u;
        }else if(flags&0x500000u){
            if(rated){add(table+0x14u,f32(B+0x184u));inc(0x50u);}
            result=1u;
        }
        if(!rated)return result;
        const std::uint32_t mask=0x2f03f82u;
        for(std::uint32_t w=0;w<4u;++w)
            if(!(mask&u32(car+0x24cu+w*4u))){inc(0x4cu);pf(row+0x2cu,f32(B+0x184u)*f32(table+0x10u)+f32(row+0x2cu));result=1u;}
        if(u32(car+4u)&0x20000u){inc(0x54u);pf(row+0x2cu,f32(B+0x184u)*f32(table+0xcu)+f32(row+0x2cu));result=1u;}
        if(f32(row+0x2cu)>f32(0x6282ccu))p32(row+0x2cu,u32(0x6282ccu));
        return result;
    }
    // 505850(row) (each frame, the current row): its state +8 (previous +4) from the player's
    // segment against the row's window +0 / +2 (or, the car finished +5C, the next of 3 / 4 / 5 / 6),
    // then the state's step: 1 entering (the request +58 set up: 4FC9A0, 521420, 4FB020 when its
    // +68, 4FBB80, 4FBFC0 at its +5C), 2 announced (4FC240 within 5 segments), 3 started (the
    // car's speed +1F8 into +5C / +64, 5217C0), 4 running (the mean speed +64 over +70 frames,
    // 4FD690), 5 ended (4FFE10 / 4FF170, 4EF870(0)), 6 judged (4FFC40, the panels released and
    // reset, 4FC830 / 5217E0 / 521890 / 521270 / 4FC310); the blink byte +7588 counts while 2..6.
    void row_505850(std::uint32_t row){
        std::uint32_t type=u32(row+8u);
        p32(row+4u,type);
        if(!u32(row+0x58u))return;
        const std::uint32_t car=u32(B+0x7660u);
        if(u32(car+0x5cu)){
            p32(row+8u,type==1u||type==2u?3u:type==3u?4u:type==4u?5u:type==5u?6u:0u);
        }else{
            const std::int16_t seg=std::int16_t(m.u16(car+0x64u)),s0=std::int16_t(m.u16(row));
            if(std::int32_t(seg)<std::int32_t(s0)-0x1e)p32(row+8u,0u);
            else if(seg<s0)p32(row+8u,type?2u:1u);
            else if(seg<=std::int16_t(m.u16(row+2u)))p32(row+8u,type==2u?3u:4u);
            else if(type==4u)p32(row+8u,5u);
            else if(type==5u)p32(row+8u,6u);
            else p32(row+8u,7u);
        }
        const std::uint32_t req=u32(row+0x58u);
        switch(u32(row+8u)){
        case 1:
            pf(B+0x7670u,0.0f);p32(B+0x8cu,0u);
            {const std::uint32_t at=B+u32(B+0x100u+u32(B+0x16cu)*4u)*0x74u+0x3a1cu;p32(at,u32(at)+1u);}
            headline_open_4fc9a0(u32(row+0x58u));
            call(0x521420u,{u32(row+0x58u)},B);
            if(u32(u32(row+0x58u)+0x68u)){cars_hold_4fb020();p32(B+0x7650u,1u);}
            guide_clear_4fbb80();
            {const std::uint32_t r=u32(row+0x58u);
             guide_4fbfc0(u32(r+0x5cu),u32(r+0x60u)==1u?std::uint32_t(std::int32_t(std::int16_t(m.u16(row)))):0u);}
            break;
        case 2:
            headline_4fcd40();title_4fe760();guide_4fc0b0();
            if(!u32(B+0x8cu)){
                const std::uint32_t r=u32(row+0x58u),kind=u32(r);
                if(!(kind==4u&&u32(r+4u)==1u)&&!(kind==0xbu&&u32(r+4u)==2u)&&
                   std::int32_t(std::int16_t(m.u16(car+0x64u)))>std::int32_t(std::int16_t(m.u16(row)))-5){
                    place_cars_4fc240();p32(B+0x8cu,1u);
                }
            }
            break;
        case 3:{
            p32(B+0x759cu,3u);
            headline_4fcd40();title_4fe760();
            const std::uint32_t v=u32(u32(B+0x7660u)+0x1f8u);
            p32(row+0x5cu,v);p32(row+0x64u,v);pf(row+0x68u,0.0f);pf(row+0x6cu,0.0f);p32(row+0x70u,0u);
            guide_4fc0b0();
            const std::uint32_t r=u32(row+0x58u);
            if(!(u32(r)==0x10u&&u32(r+4u)==5u))call(0x5217c0u,{},B);
            break;}
        case 4:{
            pf(row+0x6cu,f32(B+0x184u)+f32(row+0x6cu));
            const std::uint32_t n=u32(row+0x70u)+1u;p32(row+0x70u,n);
            const float sum=f32(u32(B+0x7660u)+0x1f8u)+f32(row+0x68u);
            pf(row+0x68u,sum);
            if(std::int32_t(n)>0)pf(row+0x64u,sum/float(std::int32_t(n)));
            done_resources_4fd690(row);
            p32(B+0x759cu,4u);
            headline_4fcd40();title_4fe760();guide_4fc0b0();
            break;}
        case 5:
            p32(B+0x7650u,0u);p32(B+0x194u,0u);p32(B+0x198u,0u);
            p32(row+0x60u,u32(u32(B+0x7660u)+0x1f8u));
            grade_4ffe10(row);call(0x4ff170u,{row},B);
            headline_4fcd40();title_4fe760();
            p32(B+0x19cu,0u);call(0x4ef870u,{0u});
            break;
        case 6:
            call(0x4ffc40u,{row},B);
            if(u32(u32(row+0x58u)+0x6cu))cars_hold_4fb020();
            p32(B+0x3a08u,1u);pf(B+0x3a0cu,0.0f);pf(B+0x3a10u,0.0f);p32(B+0x759cu,5u);
            headline_4fcd40();
            p32(B+0x75ecu,4u);
            title_4fe760();
            for(std::uint32_t k=0;k<12u;++k)call(0x465250u,{},B+0x6188u+k*0xa0u);
            for(std::uint32_t k=0;k<0x13u;++k)ring_4fd4e0(k,2u);
            flags_clear_4fd490();
            {enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 ranking (4FC84E..4FC8B4)
             call(0x4fc830u,{u32(row+0x24u)},B);}
            call(0x5217e0u,{u32(u32(row+0x58u)),u32(row+0x24u)},B);
            call(0x521890u,{u32(row+0x24u)},B);
            if(const std::uint32_t h=u32(B+0x7630u))call(0x521270u,{h,0u});
            release_cars_4fc310();
            p32(B+0x7644u,0u);
            break;
        default:break;
        }
        (void)req;
        const std::int32_t now=std::int32_t(u32(row+8u));
        if(now>=2&&now<7){
            std::uint8_t b=std::uint8_t(m.u8(B+0x7588u)+1u);
            p8(B+0x7588u,b);
            if(b>0x1eu)p8(B+0x7588u,0u);
        }
    }
    // 4FBB80: the guide line +7630..+7640 cleared.
    void guide_clear_4fbb80(){for(std::uint32_t o=0x7630u;o<=0x7640u;o+=4u)p32(B+o,0u);}
    // 4FBFC0(points, segment): the guide line +7630 = points (0x14-byte entries, up to 100, until
    // one with a negative +8 word or +A byte; each entry's +0 cleared), +7634 = segment.
    void guide_4fbfc0(std::uint32_t points,std::uint32_t segment){
        p32(B+0x7630u,points);p32(B+0x7634u,segment);
        p32(B+0x7638u,0u);p32(B+0x763cu,0u);p32(B+0x7640u,0u);
        if(!points)return;
        for(std::uint32_t i=0;i<100u;++i){
            const std::uint32_t e=u32(B+0x7630u)+i*0x14u;
            if(std::int16_t(m.u16(e+8u))<0||std::int8_t(m.u8(e+0xau))<0)return;
            p32(e,0u);
        }
    }
    // 4FD490: the 19 words +75A0.. cleared.
    void flags_clear_4fd490(){for(std::uint32_t o=0;o<0x4cu;o+=4u)p32(B+0x75a0u+o,0u);}
    // 4FD690(row): the 11 resources +6228.. whose sprite is done (4652E0) released (465250), each
    // followed by 4FFEC0(row).
    void done_resources_4fd690(std::uint32_t row){
        for(std::uint32_t k=0;k<11u;++k){
            const std::uint32_t r=B+0x6228u+k*0xa0u;
            if(u32(r+8u)!=0xffffffffu&&call(0x4652e0u,{},r)){call(0x465250u,{},r);ring_4ffec0(row);}
        }
    }
    // 4FC310: the traffic cars (events 8 + 1.. [680AD8]) still marked 40000 by a request get it
    // replaced by 1 with their timer +B64 = 60; then the guide line is cleared.
    void release_cars_4fc310(){
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(0x680ad8u));++i){
            const std::uint32_t ev=u32(0x680ad4u)+i+8u;
            if((m.u8(0x79fb48u+ev)&3u)!=2u)continue;
            const std::uint32_t w=u32(0x799b38u+ev*0x3cu),f=u32(w+0xc5cu);
            if(!(f&0x40000u))continue;
            m.put16(w+0xb64u,0x3cu);p32(w+0xc5cu,(f&0xfffbffffu)|1u);
        }
        guide_clear_4fbb80();
    }
    // 4FF030(record, all): a stage record +3A14.. (B + record * 0x74) reset; with `all` its row
    // count +3A18 = 0 and +3A1C = -1 too; the four sounds +3A40..+3A4C = 7.
    void record_reset_4ff030(std::uint32_t record,std::uint32_t all){
        const std::uint32_t r=B+record*0x74u;
        if(all){p32(r+0x3a18u,0u);p32(r+0x3a1cu,0xffffffffu);}
        for(std::uint32_t o:{0x3a14u,0x3a20u,0x3a24u,0x3a80u,0x3a3cu})p32(r+o,0u);
        for(std::uint32_t o:{0x3a40u,0x3a44u,0x3a48u,0x3a4cu})p32(r+o,7u);
        for(std::uint32_t o:{0x3a28u,0x3a50u,0x3a2cu,0x3a54u,0x3a30u,0x3a58u,0x3a34u,0x3a5cu,0x3a38u,0x3a60u,0x3a74u,
                             0x3a64u,0x3a68u,0x3a6cu,0x3a70u,0x3a78u,0x3a7cu})p32(r+o,0u);
    }
    // 4FC0B0 (states 2..4): the guide line's points from +7638 (0x14 bytes, up to 100): those within
    // 0x1E segments ahead of the player (point +8 + segment +7634) are passed (+0 = 1); those up to
    // 100 segments ahead are placed (4FBBB0(point, previous point)) until one fails; with traffic
    // +7654 (and at least two free car events) points go two by two.
    void guide_4fc0b0(){
        if(!u32(B+0x7630u))return;
        std::uint32_t prev=u32(B+0x7630u);
        if(std::int32_t(u32(B+0x7638u))>=0x64)return;
        std::uint32_t off=u32(B+0x7638u)*0x14u;
        do{
            if(u32(B+0x7654u)){
                if(off==0x7bcu)return;
                std::uint32_t free=0;
                for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(0x680ad8u));++i){
                    const std::uint32_t ev=u32(0x680ad4u)+i+8u;
                    if(!(m.u8(0x79fb48u+ev)&3u)&&!call(0x440370u,{ev})){if(++free>=2u)break;}
                }
                if(free<2u)return;
            }
            if(std::int32_t(off)>0)prev=u32(B+0x7630u)+off-0x14u;
            const std::uint32_t e=u32(B+0x7630u)+off;
            if(u32(e)!=1u){
                const std::int16_t w=std::int16_t(m.u16(e+8u));
                if(w<0||std::int8_t(m.u8(e+0xau))<0)return;
                const std::int32_t seg=std::int32_t(w)+std::int32_t(u32(B+0x7634u));
                const std::int32_t player=std::int16_t(m.u16(u32(B+0x7660u)+0x64u));
                if(seg<player+0x1e){
                    p32(e,1u);
                    const std::uint32_t n=u32(B+0x7638u)+1u;p32(B+0x7638u,n);
                    if(u32(B+0x7654u)){p32(B+0x7638u,n+1u);off+=0x14u;}
                }else{
                    if(seg>player+0x64)return;
                    if(!call(0x4fbbb0u,{e,prev},B))return;
                    if(u32(B+0x7654u)){
                        p32(B+0x7638u,u32(B+0x7638u)+1u);off+=0x14u;
                        call(0x4fbbb0u,{u32(B+0x7630u)+off,prev},B);
                    }
                    p32(B+0x7638u,u32(B+0x7638u)+1u);
                }
            }
            off+=0x14u;
        }while(off<0x7d0u);
    }
    // 4FC240 (state 2, once): the traffic cars marked 40000 by the request are placed on their
    // place +5C (470240 row 0): their speed +1C4 = the place's third output and +1F4 its km/h
    // (x [5A460C], _ftol2), +B58 = 0; then +7640 = 1.
    void place_cars_4fc240(){
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(0x680ad8u));++i){
            const std::uint32_t ev=u32(0x680ad4u)+i+8u;
            if((m.u8(0x79fb48u+ev)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+ev*0x3cu);
            if(!(u32(car+0xc5cu)&0x40000u))continue;
            const std::uint32_t pos=Scratch+0x10u,ang=Scratch+0x20u,side=Scratch+0x30u;
            call(0x470240u,{car+0x5cu,0u,pos,ang,side});
            p32(car+0x1c4u,u32(side));
            p32(car+0x1f4u,std::uint32_t(driving::x87_ftol32(X87(f32(side))*X87(f32(0x5a460cu)))));
            p32(car+0xb58u,0u);
        }
        p32(B+0x7640u,1u);
    }
    // 4FE760 (states 2..6): the request title's panels, state +75EC. 1: once asked (+75F4) or with
    // the running request (+75F0, +759C = 4) whose title +5BE8 finished, the title moves to +5F08
    // (465200 from +5E68) and slides in (4653C0 to [5E0C88] - [850B90], -110; 465310 scaled 0.75).
    // 2: when +5F08 is done (+5F90), it becomes +5FA8 (shown, +5FD0 = 1). 4: all three released.
    void title_4fe760(){
        const std::uint32_t s=u32(B+0x75ecu);
        if(s==1u){
            if(u32(B+0x75f4u)!=1u){
                if(u32(B+0x75f0u)!=1u||u32(B+0x759cu)!=4u||u32(B+0x5bd0u)||!call(0x4652e0u,{},B+0x5be8u))return;
            }
            p32(B+0x75ecu,2u);p32(B+0x75f4u,0u);
            call(0x465250u,{},B+0x5be8u);
            const std::uint32_t t=B+0x5f08u;
            call(0x465200u,{B+0x5e68u},t);
            call(0x465250u,{},B+0x5e68u);
            p32(t+0x98u,0u);p32(t+0x9cu,0u);
            call(0x465970u,{},t);
            const float x=f32(0x5e0c88u)-f32(0x850b90u);std::uint32_t xb;std::memcpy(&xb,&x,4);
            {enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 (4FE8B1)
             call(0x4653c0u,{xb,0xc2dc0000u,0x3eb33333u,0u},t);}
            call(0x465310u,{0x3f400000u,0x3f400000u,0x3eb33333u,0u},t);
        }else if(s==2u){
            if(u32(B+0x5f90u))return;
            const std::uint32_t r=B+0x5fa8u;
            call(0x465250u,{},r);
            call(0x465200u,{B+0x5f08u},r);
            p32(B+0x5fd0u,1u);
            call(0x465970u,{},r);
            call(0x465250u,{},B+0x5f08u);
            p32(B+0x75ecu,3u);
        }else if(s==4u){
            call(0x465250u,{},B+0x5e68u);call(0x465250u,{},B+0x5f08u);call(0x465250u,{},B+0x5fa8u);
            p32(B+0x75ecu,0u);
        }
    }
    // 4653C0 to (x - [850B90], y) in t seconds (the panels' slide; 850B90 the screen's left edge).
    void headline_move(std::uint32_t r,std::uint32_t xbase,std::uint32_t y,std::uint32_t t){
        enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 panels at the right side
        const float x=f32(xbase)-f32(0x850b90u);std::uint32_t xb;std::memcpy(&xb,&x,4);
        call(0x4653c0u,{xb,y,t,0u},r);
    }
    // 4FD060(kind): a row marker. 0: when +6228 is free (+8 == -1) it takes sprite 0x2B000E at
    // (+7684, +7688), layer 4, 3 s. Otherwise the last free slot of +6188 + k*0xA0, k 2..11 (0 when
    // none), takes 0x2B0015 / 0x3D / 0x69 there, layer 5, slides to ([5B4360], -85) in 0.25 s, sound 0x52.
    void marker_4fd060(std::uint32_t kind){
        if(kind==0u){
            if(u32(B+0x6230u)!=0xffffffffu)return;
            const std::uint32_t r=B+0x6228u;
            call(0x465860u,{0x2b000eu,0xffffffffu,0xffffffffu,4u,1u,u32(B+0x7684u),u32(B+0x7688u),0x3f800000u,0x3f800000u,0x40400000u,0u},r);
            call(0x465970u,{},r);return;
        }
        std::uint32_t slot=0u;
        for(std::uint32_t k=2u;k<12u;++k)if(u32(B+0x6188u+k*0xa0u+8u)==0xffffffffu)slot=k;
        const std::uint32_t r=B+0x6188u+slot*0xa0u;
        call(0x465860u,{0x2b0015u,0x3du,0x69u,5u,1u,u32(B+0x7684u),u32(B+0x7688u),0x3f800000u,0x3f800000u,0x40000000u,0u},r);
        headline_move(r,0x5b4360u,0xc2aa0000u,0x3e800000u);
        call(0x424940u,{0x52u});
        call(0x465970u,{},r);
    }
    // 4FD4E0(index, mode): the ring of +6188 + (index+12)*0xA0 markers. Its place on the circle: angle
    // -index*[5E0CB0] (SSE), x = cos*[628134] + [5E0C88], y = sin*[628134] - [6282CC] (x87). 0: sprite
    // 0x2B0015 there, layer 6, with 465220(1, 0x3B, 1.0); 1: sprite 0x2B000E, then a 0.42 s rise of
    // [6282CC]; 2: a 0.25 s move by ([5B3A1C], [5AFD30]) with the end flag.
    void ring_4fd4e0(std::uint32_t index,std::uint32_t mode){
        const float a=0.0f-float(std::int32_t(index))*f32(0x5e0cb0u);
        const float x=driving::x87_float(driving::x87_cos(X87(a))*X87(f32(0x628134u))+X87(f32(0x5e0c88u)));
        const float y=driving::x87_float(driving::x87_sin(X87(a))*X87(f32(0x628134u))-X87(f32(0x6282ccu)));
        std::uint32_t xb,yb;std::memcpy(&xb,&x,4);std::memcpy(&yb,&y,4);
        const std::uint32_t r=B+0x6188u+(index*5u+0x3cu)*0x20u;
        auto at=[&](float dx,float dy,std::uint32_t t,std::uint32_t flag){
            call(0x465750u,{Scratch},r);
            const float px=f32(Scratch)+dx,py=f32(Scratch+4u)+dy;std::uint32_t pxb,pyb;
            std::memcpy(&pxb,&px,4);std::memcpy(&pyb,&py,4);
            call(0x4653c0u,{pxb,pyb,t,flag},r);
        };
        if(mode==0u){
            call(0x465250u,{},r);
            {enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 ring (4FD5CD / 4FD60C)
             call(0x465860u,{0x2b0015u,0x3du,0x69u,6u,3u,xb,yb,0x3f800000u,0x3f800000u,0x40000000u,0u},r);}
            call(0x465220u,{1u,0x3bu,0x3f800000u},r);
            call(0x465970u,{},r);
        }else if(mode==1u){
            call(0x465250u,{},r);
            {enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 ring (4FD652)
             call(0x465860u,{0x2b000eu,0xffffffffu,0xffffffffu,6u,3u,xb,yb,0x3f800000u,0x3f800000u,0x3f800000u,0u},r);}
            at(0.0f,f32(0x6282ccu),0x3ed70a3du,0u);
            call(0x465970u,{},r);
        }else if(mode==2u){
            at(f32(0x5b3a1cu),f32(0x5afd30u),0x3e800000u,1u);
        }
    }
    // 4FFE10(row): the row's grade +24 from its gap (+28 - +2C) against the 7 thresholds at 6ADDAC,
    // capped by its flags (6; +40: 4; +44: -3; +48: -4) and floored at 0.
    std::uint32_t grade_4ffe10(std::uint32_t row){
        const float x=f32(row+0x28u)-f32(row+0x2cu);
        for(std::uint32_t k=0;k<7u;++k)if(x>=f32(0x6addacu+k*4u))p32(row+0x24u,k);
        std::int32_t cap=6;
        if(u32(row+0x40u))cap=4;
        if(u32(row+0x44u))cap-=3;
        if(u32(row+0x48u))cap-=4;
        if(std::int32_t(u32(row+0x24u))>cap)p32(row+0x24u,std::uint32_t(cap));
        if(std::int32_t(u32(row+0x24u))<0)p32(row+0x24u,0u);
        return u32(row+0x24u);
    }
    // 4FFEC0(row): the ring markers lit by the row's grade g: the counts [6ADE24 + k*4] of the
    // passed grades plus the share of the current one ((gap - T[g]) / (T[g+1] - T[g]), capped at 1;
    // at least 1 when the share is positive). Each of the 19 slots +75A0 turns on (4FD4E0 mode 0,
    // sound 0xD7 once) or off (mode 1, sound 0xD4 once) against its old state.
    void ring_4ffec0(std::uint32_t row){
        const std::uint32_t g=grade_4ffe10(row);
        float x=f32(row+0x28u)-f32(row+0x2cu)-f32(0x6addacu+g*4u);
        float share=0.0f;
        if(std::int32_t(g)<6){
            const float span=f32(0x6addb0u+g*4u)-f32(0x6addacu+g*4u);
            if(x>span)x=span;
            share=x/span;
        }
        std::int32_t n=cvtt(f32(0x6ade24u+g*4u)*share);
        if(share>f32(0x6281c0u)&&n==0)n=1;
        for(std::uint32_t k=0;k<g;++k)n+=cvtt(f32(0x6ade24u+k*4u));
        std::uint32_t old[19];
        for(std::uint32_t i=0;i<19u;++i)old[i]=u32(B+0x75a0u+i*4u);
        bool on_sound=false,off_sound=false;
        for(std::uint32_t i=0;i<19u;++i){
            const std::uint32_t slot=B+0x75a0u+i*4u;
            if(std::int32_t(i)<n){
                p32(slot,1u);
                if(old[i]==0u){
                    ring_4fd4e0(i,0u);
                    if(!on_sound){call(0x424940u,{0xd7u});on_sound=true;}
                }
            }else{
                p32(slot,0u);
                if(old[i]==1u){
                    ring_4fd4e0(i,1u);
                    if(!off_sound){call(0x424940u,{0xd4u});off_sound=true;}
                }
            }
        }
    }
    // 4FB020: the cars of slots 9..31 (table 799B38 + slot*0x3C): flag byte [79FB48 + slot] & 3 = 1:
    // 4401D0(slot); 2 / 3: the car's +C5C bit 0 set (with +B64 = 60 the first time), bit 1 cleared,
    // +B62 = 0.
    void cars_hold_4fb020(){
        for(std::uint32_t s=9u;s<32u;++s){
            const std::uint32_t f=m.u8(0x79fb48u+s)&3u;
            if(!f)continue;
            if(f==1u){call(0x4401d0u,{s});continue;}
            const std::uint32_t car=u32(0x799b38u+s*0x3cu);
            const std::uint32_t w=u32(car+0xc5cu);
            if(!(w&1u)){m.put16(car+0xb64u,0x3cu);p32(car+0xc5cu,w|1u);}
            p32(car+0xc5cu,u32(car+0xc5cu)&0xfffffffdu);
            m.put16(car+0xb62u,0u);
        }
    }
    // 4FFAA0: the section bonus +5818 when the current section (+100 + [+7610]*4, records of 0x74
    // at +3A18) is clean (no hits +3A64..+3A70, none at +3A94): 10 per step of
    // min(5, [+5820] / (dist*[5C403C]*[5B0068])) or min(5, [+5824] / (dist*[62821C]*[5B0068])),
    // whichever is larger (dist = player +260 - [+581E]), plus 2 * ([+7680] - [5B0074]) when
    // positive; stored in the current race's record (+3A80, +3A84) and added to its total +3A20.
    void section_bonus_4ffaa0(){
        p32(B+0x5814u,0u);
        const std::uint32_t sec=u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u;
        if(std::int32_t(u32(B+sec+0x3a18u))<=0)return;
        std::uint32_t hits=0u;
        for(std::uint32_t o:{0x3a64u,0x3a68u,0x3a6cu,0x3a70u,0x3a94u})if(u32(B+sec+o))++hits;
        if(hits)return;
        const std::uint32_t car=u32(B+0x7660u);
        const float d=float(std::int32_t(m.u16(car+0x260u))-std::int32_t(m.i16(B+0x581eu)));
        const float k=f32(0x5b0068u);
        std::int32_t a=cvtt(float(m.i16(B+0x5820u))/(d*f32(0x5c403cu)*k));if(a>5)a=5;
        std::int32_t b=cvtt(float(m.i16(B+0x5824u))/(d*f32(0x62821cu)*k));if(b>5)b=5;
        if(a>b)b=a;
        p32(B+0x5818u,u32(B+0x5818u)+std::uint32_t(b*10));
        const float t=f32(B+0x7680u),t0=f32(0x5b0074u);
        if(t>t0)p32(B+0x5818u,u32(B+0x5818u)+std::uint32_t(cvtt(t-t0))*2u);
        const std::uint32_t cur=u32(B+0x100u+u32(B+0x16cu)*4u)*0x74u;
        p32(B+cur+0x3a80u,u32(B+0x5818u));
        p32(B+cur+0x3a84u,u32(B+0x7680u));
        p32(B+cur+0x3a20u,u32(B+cur+0x3a20u)+u32(B+cur+0x3a80u));
    }
    // 4FAE90: the player's +D36 (signed byte) is positive.
    bool player_flag_4fae90(){return std::int8_t(m.u8(u32(B+0x7660u)+0xd36u))>0;}
    // 4FF6B0: the per-frame bonus counters. Each car of slots 32..307 (state 2) that is a passed
    // rival (+5C 4, +3F8 set, +3FC 8) counts in +581C and adds 10 / 8 / 4 / 2 to +5818 by the
    // player's speed +1F8 against [5B0304] / [5B0074] / [5AFD30]. Then, while the player races (+5C
    // 1): +581E keeps the first segment, +5820 sums the segments driven with 4FAE90 set (from
    // +5822, else -1) and +5824 those on a counted surface (+24C..+258 & 0x3B00, not +4 bit 19 nor
    // +2A8 & 0x10F407C; from +5826, else -1).
    void bonus_frame_4ff6b0(){
        const std::uint32_t pc=u32(B+0x7660u);
        const float k10=f32(0x5b0304u),k8=f32(0x5b0074u),k4=f32(0x5afd30u);
        for(std::uint32_t s=0;s<276u;++s){
            if((m.u8(0x79fb68u+s)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x79a2b8u+s*0x3cu);
            if(u32(car+0x5cu)!=4u||!u32(car+0x3f8u)||u32(car+0x3fcu)!=8u)continue;
            m.put16(B+0x581cu,std::uint16_t(m.u16(B+0x581cu)+1u));
            const float v=f32(pc+0x1f8u);
            const std::uint32_t add=v>=k10?10u:v>=k8?8u:v>=k4?4u:2u;
            p32(B+0x5818u,u32(B+0x5818u)+add);
        }
        if(u32(pc+0x5cu)!=1u)return;
        if(m.i16(B+0x581eu)<0)m.put16(B+0x581eu,m.u16(pc+0x260u));
        // A run from +last: while the segment grows, the sum gains the difference.
        auto run=[&](std::uint32_t sum,std::uint32_t last){
            const std::int32_t l=m.i16(last);const std::uint16_t seg=m.u16(pc+0x260u);
            if(l>0){
                if(std::int32_t(seg)>l){m.put16(sum,std::uint16_t(m.u16(sum)+std::uint16_t(seg-std::uint16_t(l))));m.put16(last,seg);}
            }else m.put16(last,seg);
        };
        if(player_flag_4fae90())run(B+0x5820u,B+0x5822u);else m.put16(B+0x5822u,0xffffu);
        if(u32(pc+4u)&0x80000u){m.put16(B+0x5826u,0xffffu);return;}
        const std::uint32_t surf=u32(pc+0x258u)|u32(pc+0x254u)|u32(pc+0x250u)|u32(pc+0x24cu);
        if(!(surf&0x3b00u)||(u32(pc+0x2a8u)&0x10f407cu)){m.put16(B+0x5826u,0xffffu);return;}
        run(B+0x5824u,B+0x5826u);
    }
    // 4FC9A0(row): the headline panels of a new row. +5968 / +58C8 / +5828 released; +5A08 / +5AA8 /
    // +5B48 take sprites 0x2B0020 / 0x2B003E / 0x2B0020 and +5BE8 the row's title, chosen by the
    // row type [row] and kind [row+4] (some by its flags +70 / +74 / +78 or the byte +8), all at
    // (170, -20); the headline state +759C and the screen edge [850B90] restart at 0.
    void headline_open_4fc9a0(std::uint32_t row){
        enhancements::HudSidesScope right(enhancements::HudSides::Right);       // port: 16:9 speech bubbles at the right (4FC9EB..4FCB20)
        const std::uint32_t type=u32(row),kind=u32(row+4u);
        call(0x465250u,{},B+0x5968u);call(0x465250u,{},B+0x58c8u);call(0x465250u,{},B+0x5828u);
        auto open=[&](std::uint32_t r,std::uint32_t id,std::uint32_t layer,std::uint32_t flag){
            call(0x465860u,{id,0xffffffffu,0xffffffffu,layer,flag,0x432a0000u,0xc1a00000u,0x3f800000u,0x40800000u,0x3f800000u,0u},r);};
        open(B+0x5a08u,0x2b0020u,2u,1u);open(B+0x5aa8u,0x2b003eu,3u,1u);open(B+0x5b48u,0x2b0020u,2u,0u);
        std::uint32_t id=0u,flag=0u;
        switch(type){
        case 1:id=0x460050u;flag=1u;break;
        case 2:id=kind==0u?0x2b0029u:kind==1u?0x2b0028u:kind==2u?0x2b002au:0u;break;
        case 3:id=kind==0u?0x2b0039u:kind==1u?0x2b0035u:0u;break;
        case 4:id=0x2b0022u;break;
        case 5:{const bool f=u32(row+0x78u)!=0u;
            id=kind==0u?(f?0x2b0027u:0x2b0037u):kind==1u?(f?0x2b0024u:0x2b0036u):kind==2u?0x460051u:0u;break;}
        case 6:id=0x2b0023u+(u32(row+0x70u)?2u:0u);break;
        case 7:id=0x2b0021u;break;
        case 8:id=u32(row+0x74u)?0x2b0026u:0x2b003bu;break;
        case 9:id=0x460048u;break;
        case 10:id=0x460054u;break;
        case 11:id=kind==1u?0x2b0033u:kind==0u||kind==2u?0x460053u:0u;break;
        case 12:id=0x46004fu;break;
        case 13:id=0x46004bu;flag=1u;break;
        case 14:id=0x460045u;flag=1u;break;
        case 15:id=0x46004du;break;
        case 16:
            switch(kind){
            case 0:id=0x460043u;break;case 1:id=0x46003fu;break;case 2:id=0x460042u;break;case 3:id=0x460041u;break;
            case 4:id=0x460044u;flag=1u;break;case 5:id=0x460040u;break;
            case 6:{const std::int8_t b=std::int8_t(m.u8(row+8u));id=b==0?0x46005eu:b==1?0x46005du:b==2?0x46005fu:0u;break;}
            default:break;
            }
            break;
        case 17:id=0x460052u;break;
        case 18:id=0x46004eu;break;
        case 19:id=0x460049u;break;
        case 21:id=0x460046u;break;
        case 22:id=0x46003eu;break;
        case 23:id=0x46004au;break;
        case 24:id=0x460047u;break;
        default:id=0x2b003au;break;
        }
        open(B+0x5be8u,id,3u,flag);
        p32(B+0x759cu,0u);pf(0x850b90u,0.0f);
    }
    // ---- The request objects (vtables 5E5858..5E6174): +4 the manager, +8 the request type their
    // row's record (row +58) carries; the row phase row +8 is 1 (start), 4 (running), 5 (end).
    // 4FF610(a, b) (a manager method): 1 when a - b < [628244], else ([628100] - (a - b)) * [628128]
    // capped at 1 while a - b < [628100], else 0.
    float rate_4ff610(std::uint32_t a,std::uint32_t b){
        const float d=from_bits(a)-from_bits(b);
        if(f32(0x628244u)>d)return f32(0x62806cu);
        float r=0.0f;
        if(f32(0x628100u)>d){r=(f32(0x628100u)-d)*f32(0x628128u);if(r>f32(0x62806cu))r=f32(0x62806cu);}
        return r;
    }
    // The current row of the object's request: its manager's +80 when the manager, the row's record
    // and the player are there and the record's type is the object's.
    std::uint32_t req_row(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);if(!mgr)return 0u;
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return 0u;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u))return 0u;
        return u32(rec)==u32(o+8u)?row:0u;
    }
    // 521930: the base control. Phase 1: the record's marker (+58) restarts (4EFDB0(0)) at the
    // player's segment and is placed (4EFD20(marker, 0)); phase 5: it is cleared (4EFED0(0)).
    void req_base_521930(std::uint32_t o){
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u),pc=u32(u32(o+4u)+0x7660u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            if(!u32(rec+0x58u))return;
            call(0x4efdb0u,{0u});
            m.put16(u32(rec+0x58u),m.u16(pc+0x64u));
            call(0x4efd20u,{u32(rec+0x58u),0u});
        }else if(ph==5u){
            if(u32(rec+0x58u))call(0x4efed0u,{0u});
        }
    }
    // 5072A0(row): the object starts (+C = 1) and counts the record's gates (+70, 0x20 each, up to the
    // +18 = -1 end) in +14, clearing their state (+0, +4).
    void req_gates_reset_5072a0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        p32(o+0xcu,1u);p32(o+0x14u,0u);
        while(const std::uint32_t t=u32(rec+0x70u)){
            const std::uint32_t e=t+u32(o+0x14u)*0x20u;
            if(u32(e+0x18u)==0xffffffffu)break;
            p32(e,0u);p32(e+4u,0u);p32(o+0x14u,u32(o+0x14u)+1u);
        }
    }
    // 5072F0(row): the gates against the player's segment (offset by the row's first segment when the
    // record's +74 is set): past +18 a gate opens (+0 = 1, the object's +10 = its index, voice
    // 0xF3 / 0xF4 by rand() parity), past +1C it is done (+0 = 0, +4 = 1, +10 = -1).
    void req_gates_5072f0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        if(!u32(rec+0x70u))return;
        const std::int32_t base=u32(rec+0x74u)?std::int32_t(m.i16(row)):0;
        for(std::int32_t i=0;i<std::int32_t(u32(o+0x14u));++i){
            const std::uint32_t e=u32(rec+0x70u)+std::uint32_t(i)*0x20u;
            if(u32(e+4u))continue;
            const std::int32_t seg=m.i16(u32(u32(o+4u)+0x7660u)+0x64u);
            if(u32(e)){
                if(seg>std::int32_t(u32(e+0x1cu))+base){p32(e,0u);p32(e+4u,1u);p32(o+0x10u,0xffffffffu);}
            }else if(seg>std::int32_t(u32(e+0x18u))+base){
                p32(e,1u);p32(o+0x10u,std::uint32_t(i));
                const std::uint32_t r=call(0x580f40u,{});
                call(0x45bd30u,{(r&1u)?0xf4u:0xf3u,0x3cu,4u});
            }
        }
    }
    // A COM object's Release (vtable +8) / 411B20(p): Release when set.
    void com_release(std::uint32_t p){if(p)call(u32(u32(p)+8u),{p});}
    // 508340 (vtable 5E5858 +C): phase 1 init (vtable +4) and the gates reset; 4: 507950 then, unless
    // +18, the gates; 5: the texture (+80, +7C) released, +10 = -1, +24 = +C = 0, and a grade-6 row
    // scores 4FF610(+5C, +60) * [5B4354] (_ftol) less [628284] * min(1, (gap - T6) / (T6 * [5E5898] -
    // T6)) into +34 (T6 = [6ADDC4]).
    void req_a_control_508340(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){call(u32(u32(o)+4u),{},o);req_gates_reset_5072a0(o,row);p32(o+0x6cu,0u);}
        else if(ph==4u){req_a_photo_507950(o,row);if(!u32(o+0x18u))req_gates_5072f0(o,row);}
        else if(ph==5u){
            if(u32(o+0x80u)){com_release(u32(o+0x80u));p32(o+0x80u,0u);}
            if(u32(o+0x7cu)){com_release(u32(o+0x7cu));p32(o+0x7cu,0u);}
            p32(o+0x10u,0xffffffffu);p32(o+0x24u,0u);p32(o+0xcu,0u);
            if(u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e5898u);
        }
    }
    // 507200 (vtable 5E5858 +8): the texture (+80 surface, +7C texture) released and cleared.
    void req_a_free_507200(std::uint32_t o){
        com_release(u32(o+0x80u));com_release(u32(o+0x7cu));p32(o+0x80u,0u);p32(o+0x7cu,0u);
    }
    // 5071C0 (vtable 5E5858 +28): the same, each cleared once released.
    void req_a_release_5071c0(std::uint32_t o){
        if(u32(o+0x80u)){com_release(u32(o+0x80u));p32(o+0x80u,0u);}
        if(u32(o+0x7cu)){com_release(u32(o+0x7cu));p32(o+0x7cu,0u);}
    }
    // 507100 (vtable 5E5858 +4): the object's state reset (+C..+30, +54 = 0xAE, +58 = 0x9A, +5C = 4,
    // +60 = 30, +64 = 0), the old texture released, and a new one made (vtable +24) between
    // 440D50(1) and 440D70.
    void req_a_init_507100(std::uint32_t o){
        for(std::uint32_t f:{0xcu,0x14u,0x18u,0x1cu,0x20u,0x30u,0x24u,0x28u})p32(o+f,0u);
        p32(o+0x10u,0xffffffffu);
        p32(o+0x54u,0xaeu);p32(o+0x58u,0x9au);p32(o+0x5cu,4u);p32(o+0x60u,0x1eu);pf(o+0x64u,0.0f);
        p8(o+0x2cu,0u);
        if(u32(o+0x7cu))com_release(u32(o+0x7cu));
        call(0x440d50u,{1u});
        call(u32(u32(o)+0x24u),{},o);
        call(0x440d70u,{});
    }
    // 440A30 / 440A10 over the photo request's 8 sound-or-effect ids (507950).
    void req_a_effects(std::uint32_t pc){
        static constexpr std::uint32_t Ids[8][2]{{0x18du,1u},{0x187u,1u},{0x20u,0xfau},{0x11au,0x1au},{0x16au,0x15u},{0x8u,0x18u},{0x167u,1u},{0x181u,1u}};
        for(const auto& e:Ids)call(pc,{e[0],e[1]});
    }
    // 40EEB0 on a native vector: x87 length (x*x + y*y + z*z); scaled by 1/length when above [6282A8].
    void vnorm(float v[3]){
        const X87 l=driving::x87_sqrt(X87(v[0])*X87(v[0])+X87(v[1])*X87(v[1])+X87(v[2])*X87(v[2]));
        double k;const std::uint32_t lo=u32(0x6282a8u),hi=u32(0x6282acu);const std::uint64_t b=(std::uint64_t(hi)<<32)|lo;std::memcpy(&k,&b,8);
        if(!(l>X87(k)))return;
        const X87 inv=X87(f32(0x62806cu))/l;
        for(int i=0;i<3;++i)v[i]=driving::x87_float(inv*X87(v[i]));
    }
    // 507950(row) (the photo request, phase 4). While +18 counts down (the shot's freeze, voice
    // 0x1E0 once +78 runs out), at its end the 8 effects come back (440A30), the race resumes
    // (+188 = 0, 449040(0)), the row's gap +28 gains [6ADDC4] / (+14 * [5E5890]) * (+28 * [62813C])
    // and 42EFC0; the frame +68 slides by +5C up to [6281CC] - +60 - +58 * [628064]. Otherwise, at
    // an open gate (+10), the camera (player +E0 plus its axes +B0 / +C0 / +D0 scaled by -0.353 /
    // 0.99 / -0.345) aims at the gate (507240, through the view matrix 7D2DA0): +24 = facing (dot >
    // [628064]), +64 = the yaw error wrapped to +-[5A29DC]/2, +2C = the shot's quality; button 0x10
    // (4536F0) takes the shot: +28 = quality, +18 = (+58 - +58/2 + 240) / +5C + 104, +68 = -(+60 +
    // +58), effects off (440A10), race paused (449040(1), +188 = 1), voice 0x174, +20 = +70 = +74 = 1,
    // +78 = 20, 42EF70.
    void req_a_photo_507950(std::uint32_t o,std::uint32_t row){
        if(u32(o+0x18u)){
            p32(o+0x18u,u32(o+0x18u)-1u);
            const std::uint32_t old=u32(o+0x78u);p32(o+0x78u,old-1u);
            if(!old)call(0x424940u,{0x1e0u});
            if(!u32(o+0x18u)){
                req_a_effects(0x440a30u);
                p32(u32(o+4u)+0x188u,0u);
                call(0x449040u,{0u});
                const float a=f32(0x6addc4u)/(float(std::int32_t(u32(o+0x14u)))*f32(0x5e5890u));
                const float b=float(std::int32_t(u32(o+0x28u)))*f32(0x62813cu);
                pf(row+0x28u,a*b+f32(row+0x28u));
                p8(o+0x2cu,0u);
                call(0x42efc0u,{});
            }
            const float lim=f32(0x6281ccu)-float(std::int32_t(u32(o+0x60u)))-float(std::int32_t(u32(o+0x58u)))*f32(0x628064u);
            if(lim>f32(o+0x68u))pf(o+0x68u,float(std::int32_t(u32(o+0x5cu)))+f32(o+0x68u));
            return;
        }
        p32(o+0x24u,0u);
        if(std::int32_t(u32(o+0x10u))<0)return;
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        float P[3],A[3],C[3],D[3],T[3];
        for(int i=0;i<3;++i){P[i]=f32(pc+0xe0u+i*4u);A[i]=f32(pc+0xb0u+i*4u);C[i]=f32(pc+0xc0u+i*4u);D[i]=f32(pc+0xd0u+i*4u);}
        // 40F050 (x87 product, stored) then 40EF10 (x87 sum, stored), three times
        auto scale=[](float out[3],const float in[3],float k){for(int i=0;i<3;++i)out[i]=driving::x87_float(X87(k)*X87(in[i]));};
        auto add=[](float a[3],const float b[3]){for(int i=0;i<3;++i)a[i]=driving::x87_float(X87(a[i])+X87(b[i]));};
        scale(T,A,from_bits(0xbeb4bc6au));add(P,T);
        scale(T,C,from_bits(0x3f7d70a4u));add(P,T);
        scale(T,D,from_bits(0xbeb0a3d7u));add(P,T);
        call(0x507240u,{Scratch},o);                                  // the gate's position
        call(0x409f90u,{0x7d2da0u});call(0x40a7d0u,{Scratch,Scratch});call(0x40a010u,{});
        for(int i=0;i<3;++i)T[i]=driving::x87_float(X87(f32(Scratch+i*4u))-X87(P[i]));
        T[1]=0.0f;D[1]=0.0f;D[0]=0.0f-D[0];D[2]=0.0f-D[2];
        vnorm(T);vnorm(D);
        const X87 dot=X87(D[2])*X87(T[2])+X87(D[1])*X87(T[1])+X87(D[0])*X87(T[0]);
        if(dot>X87(f32(0x628064u)))p32(o+0x24u,1u);
        const float ang=driving::x87_float(driving::x87_atan2(X87(D[0]),X87(D[2]))-driving::x87_atan2(X87(T[0]),X87(T[2])));
        const float turn=f32(0x5a29dcu);
        pf(o+0x64u,ang);
        if(X87(f32(0x5a29d8u))>X87(ang))pf(o+0x64u,ang+turn);
        if(f32(o+0x64u)>f32(0x6280c8u))pf(o+0x64u,f32(o+0x64u)-turn);
        const X87 x=driving::x87_abs(X87(f32(o+0x64u)));
        if(X87(f32(0x5e588cu))>x)
            p8(o+0x2cu,std::uint32_t(driving::x87_ftol64(((X87(f32(0x62806cu))-x*X87(f32(0x5e5888u)))*X87(f32(0x628244u)))+X87(f32(0x628064u))))&0xffu);
        if(!call(0x4536f0u,{0x10u}))return;
        p32(o+0x28u,m.u8(o+0x2cu));
        const std::int32_t h=std::int32_t(u32(o+0x58u));
        p32(o+0x18u,std::uint32_t((h-h/2+0xf0)/std::int32_t(u32(o+0x5cu))+0x68));
        pf(o+0x68u,float(-(std::int32_t(u32(o+0x60u))+h)));
        req_a_effects(0x440a10u);
        call(0x449040u,{1u});
        p32(u32(o+4u)+0x188u,1u);
        call(0x424940u,{0x174u});
        p32(o+0x20u,1u);p32(o+0x70u,1u);p32(o+0x74u,1u);p32(o+0x78u,0x14u);
        call(0x42ef70u,{});
    }
    // The special cars of the requests: [85B350] records of 0x2C at 85B35C (+0 segment, +C kind,
    // +10 car slot (-1 none, -2 gone), +1C state), the slots' cars at 799B38 + slot * 0x3C and their
    // states at 79FB48.
    static constexpr std::uint32_t Specials=0x85b35cu;
    std::uint32_t special_car(std::uint32_t e){return u32(0x799b38u+u32(e+0x10u)*0x3cu);}
    // 521AE0(row) (vtable +20 default): each special car past its segment + 4 leaves (4401D0, slot -2)
    // once the player is 4 (30 for kinds 8 / 10) segments past its own (43F370 of its +40); one not
    // yet placed (-1) within 50 (40 for kind 9) segments takes the first free car of slots 32..281
    // (4F03E0(0)) through 520E60, then 4F0D70(slot, 0); its slot is stored + 32 and +1C = 0.
    void req_specials_521ae0(std::uint32_t o){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu;
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            if(m.i16(pc+0x64u)>std::int32_t(u32(e))+4&&std::int32_t(u32(e+0x10u))>=0){
                const std::uint32_t car=special_car(e);
                if(car){
                    const std::uint32_t at=call(0x43f370u,{car+0x40u})&0xffffu;
                    const std::uint32_t kind=u32(e+0xcu);
                    const std::int32_t gap=(kind==8u||kind==10u)?0x1e:4;
                    if(m.i16(pc+0x64u)>std::int32_t(at)+gap){call(0x4401d0u,{u32(e+0x10u)});p32(e+0x10u,0xfffffffeu);}
                }
            }
            const std::int32_t ahead=u32(e+0xcu)==9u?0x28:0x32;
            if(m.i16(pc+0x64u)>std::int32_t(u32(e))-ahead&&u32(e+0x10u)==0xffffffffu){
                for(std::uint32_t s=0;s<0xfau;++s){
                    if(m.u8(0x79fb68u+s)&3u)continue;
                    const std::uint32_t r=call(0x4f03e0u,{0u});
                    if(!r)continue;
                    call(0x520e60u,{r+s*40u},e-4u);
                    call(0x4f0d70u,{s,0u});
                    p32(e+0x10u,s+0x20u);p32(e+0x1cu,0u);
                    break;
                }
            }
        }
    }
    // 508590(row) (vtable 5E589C +20): the kind-10 special cars: one placed (state 2) is armed (+1C);
    // armed, the object's per-car counter (+2C + k*0x20, 16 bits) runs until the car is caught
    // (+400 set); a car passed (+3F8, +3FC 8) is caught: 43F370, +400 = 1, +3F0 = 840, the row's gap
    // +28 gains [6ADDC4] / (+1F54 * [62821C]), voice 0x1C6, slot -2. Then 521AE0.
    void req_b_specials_508590(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu;
            const std::int32_t slot=std::int32_t(u32(e+0x10u));
            if(slot<0||u32(e+0xcu)!=0xau)continue;
            const std::uint32_t car=special_car(e);
            if(!u32(e+0x1cu)){if((m.u8(0x79fb48u+std::uint32_t(slot))&3u)==2u)p32(e+0x1cu,1u);continue;}
            if(!car)continue;
            const std::uint32_t cnt=o+0x2cu+k*0x20u;
            if(!u32(car+0x400u))m.put16(cnt,std::uint16_t(m.u16(cnt)+1u));
            if(u32(car+0x3f8u)&&u32(car+0x3fcu)==8u){
                call(0x43f370u,{car+0x40u});
                p32(car+0x400u,1u);p32(car+0x3f0u,0x348u);
                pf(row+0x28u,f32(0x6addc4u)/(float(std::int32_t(u32(o+0x1f54u)))*f32(0x62821cu))+f32(row+0x28u));
                call(0x424940u,{0x1c6u});
                p32(e+0x10u,0xfffffffeu);
            }
        }
        req_specials_521ae0(o);
    }
    // 5084F0(row): the record's special cars (+74, 0x2C each up to +4 = -1) registered (5219B0(car,
    // the row's first segment)) with their sway state: +1C = +28 = 0, +20 = [5E58CC] and +24 = the
    // car's +24 (or [5E58C8] and -(+24) when its +28 is set).
    void req_b_specials_init_5084f0(std::uint32_t o,std::uint32_t row){
        p32(0x85b350u,0u);
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;u32(rec+0x74u);++k){
            const std::uint32_t e=u32(rec+0x74u)+k*0x2cu;
            if(u32(e+4u)==0xffffffffu)break;
            call(0x5219b0u,{e,std::uint32_t(std::int32_t(m.i16(row)))},o);
            const std::uint32_t f=o+0x20u+k*0x20u;
            pf(f-4u,0.0f);pf(f+8u,0.0f);
            if(!u32(u32(rec+0x74u)+k*0x2cu+0x28u)){pf(f,f32(0x5e58ccu));p32(f+4u,u32(u32(rec+0x74u)+k*0x2cu+0x24u));}
            else{pf(f,f32(0x5e58c8u));pf(f+4u,0.0f-f32(u32(rec+0x74u)+k*0x2cu+0x24u));}
        }
    }
    // 50EE20(row): each gate of the record (+70, 0x20 each up to -1) through 521A20(gate, row).
    void req_gates_init_50ee20(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;u32(rec+0x70u);++k){
            const std::uint32_t e=u32(rec+0x70u)+k*0x20u;
            if(u32(e)==0xffffffffu)break;
            call(0x521a20u,{e,row},o);
        }
    }
    // 5086B0: +1F54 = the kind-10 special cars' weight, 1 each ([62806C]) or [628064] where 44F0F0
    // (the course's [[7D3188]+14], the car's segment) is set.
    void req_b_weight_5086b0(std::uint32_t o){
        p32(o+0x1f54u,0u);
        float w=0.0f;
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu;
            if(u32(e+0xcu)!=0xau)continue;
            const std::uint32_t r=call(0x44f0f0u,{u32(u32(u32(0x7d3188u)+0x14u)),m.u16(e)});
            w+=r?f32(0x628064u):f32(0x62806cu);
        }
        p32(o+0x1f54u,std::uint32_t(cvtt(w)));
    }
    // 508770 (vtable 5E589C +C): the base control; past phase 1 the kind-10 special cars sway (their
    // +40 = +404 - the 4FB280 direction at their segment * the sway +1C, +44 a sine bob by the
    // frame +1F50 (0..30), +6C = +414 + the sway offset) and leave once passed (voice [5E58D0 +
    // 44FE40 % 3]). Phase 1: init, the specials and gates registered, the weight; 2..4: vtable +20;
    // 3: voice 0x9E1; 5: a grade-6 row scores 4FF610(+5C, +60) * [6280F4] into +34, voice 0x81E1.
    void req_b_control_508770(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        if(std::int32_t(u32(row+8u))>1){
            for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
                const std::uint32_t e=Specials+k*0x2cu;
                if(std::int32_t(u32(e+0x10u))<0||u32(e+0xcu)!=0xau)continue;
                const std::uint32_t car=special_car(e);if(!car)continue;
                call(0x4fb280u,{u32(e),0u,Scratch,1u},u32(o+4u));   // its x87 result unused
                const std::uint32_t f=o+0x20u+k*0x20u;   // the sway: f-4 position, f offset, f+4 speed, f+8 push
                float W[3];
                for(int i=0;i<3;++i)W[i]=driving::x87_float(X87(f32(f-4u))*X87(f32(Scratch+i*4u)));
                for(int i=0;i<3;++i)pf(car+0x40u+i*4u,driving::x87_float(X87(f32(car+0x404u+i*4u))-X87(W[i])));
                const X87 bob=driving::x87_sin(X87(std::int32_t(u32(o+0x1f50u)))*X87(f32(0x5a91bcu))*X87(f32(0x6280c8u)))*X87(f32(0x5b005cu));
                pf(car+0x44u,driving::x87_float(bob+X87(f32(car+0x44u))));
                const float pos=f32(f+4u)+f32(f-4u);pf(f-4u,pos);
                const float step=f32(0x5b0058u);
                if(pos>=f32(0x628244u)){
                    pf(f+4u,0.0f-f32(u32(rec+0x74u)+k*0x2cu+0x24u));pf(f+8u,step);pf(f,f32(f)+step);
                }
                if(f32(0x628150u)>=f32(f-4u)){
                    pf(f+8u,f32(0x628120u));pf(f,f32(f)-step);p32(f+4u,u32(u32(rec+0x74u)+k*0x2cu+0x24u));
                }
                pf(car+0x6cu,f32(car+0x414u)+f32(f));
                const float push=f32(f+8u);
                if(push!=0.0f||push!=push){
                    pf(f,push+f32(f));
                    if(f32(0x5e58ccu)>=f32(f))pf(f+8u,0.0f);
                    if(f32(f)>=f32(0x5e58c8u))pf(f+8u,0.0f);
                }
                if(!u32(car+0x400u)&&m.i16(u32(u32(o+4u)+0x7660u)+0x64u)>std::int32_t(u32(e))){
                    call(0x4401d0u,{u32(e+0x10u)});p32(e+0x10u,0xfffffffeu);
                    const std::int32_t r=std::int32_t(call(0x44fe40u,{}));
                    call(0x424940u,{u32(0x5e58d0u+std::uint32_t(r%3)*4u)});
                }
            }
            const std::uint32_t t=u32(o+0x1f50u)+1u;p32(o+0x1f50u,std::int32_t(t)>0x1e?0u:t);
        }
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            p32(0x85b350u,0u);
            req_b_specials_init_5084f0(o,row);req_gates_init_50ee20(o,row);req_b_weight_5086b0(o);
        }else if(ph==2u){call(u32(u32(o)+0x20u),{row},o);}
        else if(ph==3u){call(u32(u32(o)+0x20u),{row},o);call(0x424940u,{0x9e1u});}
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){call(u32(u32(o)+0x20u),{row},o);return;}
        if(ph2==5u){
            if(u32(row+0x24u)==6u){
                const float r=rate_4ff610(u32(row+0x5cu),u32(row+0x60u));
                p32(row+0x34u,u32(row+0x34u)+std::uint32_t(driving::x87_ftol32(X87(r)*X87(f32(0x6280f4u)))));
            }
            call(0x424940u,{0x81e1u});
        }
    }
    // 5084D0 (vtable 5E589C +4): the sway frame +1F50 and weight +1F54 cleared.
    void req_b_init_5084d0(std::uint32_t o){p32(o+0x1f50u,0u);p32(o+0x1f54u,0u);}
    // The grade-6 bonus of a finished row: 4FF610(+5C, +60) * [5B4354] (_ftol) less [628284] *
    // min(1, (gap - T6) / (T6 * k - T6)) (T6 = [6ADDC4]), added to +34.
    void req_grade6_bonus(std::uint32_t o,std::uint32_t row,std::uint32_t k){
        const float t=f32(0x6addc4u);
        float x=(f32(row+0x28u)-f32(row+0x2cu)-t)/(t*f32(k)-t);
        if(x>f32(0x62806cu))x=f32(0x62806cu);
        const float r=rate_4ff610(u32(row+0x5cu),u32(row+0x60u));
        (void)o;
        const std::int32_t s=driving::x87_ftol32(X87(r)*X87(f32(0x5b4354u)));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(s-cvtt(x*f32(0x628284u))));
    }
    // ---- 5E58DC: the zone request (hold the button inside the record's zones +7C, 0x18 each:
    // +0 / +4 start / end segment, +8 / +C their fractions, +10 a value, +14 passed).
    // 508AC0 (+4): the state reset.
    void req_c_init_508ac0(std::uint32_t o){
        for(std::uint32_t f:{0xcu,0x10u,0x18u,0x30u})p32(o+f,0u);
        for(std::uint32_t f:{0x14u,0x20u,0x1cu})pf(o+f,0.0f);
        for(std::uint32_t f:{0x24u,0x28u,0x2cu,0x34u})p32(o+f,0xffffffffu);
    }
    // 508FA0(zones): +C = the zone count (up to a -1 start), +14 = their total length; each +14 = 0.
    void req_c_zones_508fa0(std::uint32_t o,std::uint32_t z){
        p32(o+0xcu,0u);pf(o+0x14u,0.0f);
        while(u32(z+u32(o+0xcu)*0x18u)!=0xffffffffu){
            const std::uint32_t e=z+u32(o+0xcu)*0x18u;
            p32(e+0x14u,0u);
            const float b=float(std::int32_t(u32(e+4u)))+f32(e+0xcu),a=float(std::int32_t(u32(e)))+f32(e+8u);
            p32(o+0xcu,u32(o+0xcu)+1u);
            pf(o+0x14u,(b-a)+f32(o+0x14u));
        }
    }
    // The player's course position (4A6CF0, x87).
    X87 player_position(std::uint32_t pc){return callf(0x4a6cf0u,{pc});}
    // 509010(row) (phase 4): +24 = the zone the player is in, +28 the next one ahead (the passed
    // ones marked); the button (4536C0(0x10)) held inside the zone it was pressed for (+2C, 505510(0,
    // 1.0) set) adds the travel / +14 * [6ADDC4] * [5B43EC] to the gap +28 and shows its value
    // (player +1058); held elsewhere it adds * [628088] to +2C. Pressing (+18 0 -> 1, voice 0x9BC)
    // picks the zone; releasing: +18 = 0, voice 0x81BC. +1C = the position each frame.
    void req_c_zones_509010(std::uint32_t o,std::uint32_t row){
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        const float P=driving::x87_float(player_position(pc));
        p32(o+0x24u,0xffffffffu);p32(o+0x28u,0xffffffffu);
        const std::uint32_t z=u32(u32(row+0x58u)+0x7cu);
        const std::int32_t base=m.i16(row);
        auto start=[&](std::uint32_t e){return float(std::int32_t(u32(e))+base)+f32(e+8u);};
        auto end=[&](std::uint32_t e){return float(std::int32_t(u32(e+4u))+base)+f32(e+0xcu);};
        for(std::int32_t i=0;i<std::int32_t(u32(o+0xcu));++i){
            const std::uint32_t e=z+std::uint32_t(i)*0x18u;
            if(u32(e+0x14u)==1u)continue;
            if(P>=start(e)&&end(e)>=P){p32(o+0x24u,std::uint32_t(i));continue;}
            if(P>end(e))p32(e+0x14u,1u);
        }
        if(u32(o+0x24u)==0xffffffffu)
            for(std::int32_t j=0;j<std::int32_t(u32(o+0xcu));++j){
                const std::uint32_t e=z+std::uint32_t(j)*0x18u;
                if(u32(e+0x14u)==1u)continue;
                if(start(e)>=P){p32(o+0x28u,std::uint32_t(j));break;}
            }
        const std::uint32_t st=u32(o+0x18u);
        if(st==0u){
            p32(pc+0x1058u,0u);
            if(call(0x4536c0u,{0x10u})){
                p32(o+0x18u,1u);call(0x424940u,{0x9bcu});
                pf(o+0x20u,P);
                if(u32(o+0x28u)!=0xffffffffu)p32(o+0x2cu,u32(o+0x28u));
                else if(u32(o+0x24u)!=0xffffffffu)p32(o+0x2cu,u32(o+0x24u));
                else p32(o+0x2cu,0xfffffffeu);
            }
        }else if(st==1u){
            if(call(0x4536c0u,{0x10u})){
                const float d=(P-f32(o+0x1cu))/f32(o+0x14u)*f32(0x6addc4u);
                if(u32(o+0x2cu)==u32(o+0x24u)){
                    if(call(0x505510u,{0u,0x3f800000u},u32(o+4u)))pf(row+0x28u,d*f32(0x5b43ecu)+f32(row+0x28u));
                    p32(pc+0x1058u,u32(z+u32(o+0x24u)*0x18u+0x10u));
                }else pf(row+0x2cu,d*f32(0x628088u)+f32(row+0x2cu));
            }else{p32(o+0x18u,0u);call(0x424940u,{0x81bcu});}
        }
        pf(o+0x1cu,P);
    }
    // 509340(row) (records with +78 = 1, the free zones): in phase 4 the button's press / release
    // (4536C0(0x10)) records a zone at 854D20 + +C * 0x18 (start / end: the integer segment past the
    // row's first and the fraction), +C counting them; from phase 7 (once, +10) an open zone ends at
    // the player's segment with the fraction |+274| / (+270 - +274), then 508B00.
    void req_c_free_509340(std::uint32_t o,std::uint32_t row){
        const std::uint32_t ph=u32(row+8u),pc=u32(u32(o+4u)+0x7660u);
        const std::uint32_t t=0x854d20u+u32(o+0xcu)*0x18u;
        auto mark=[&](std::uint32_t at){
            const X87 x=player_position(pc)-X87(std::int32_t(m.i16(row)));
            const std::int32_t n=driving::x87_ftol32(x);
            p32(t+at,std::uint32_t(n));
            pf(t+at+8u,driving::x87_float(x-X87(n)));
        };
        if(ph==4u){
            const std::uint32_t st=u32(o+0x18u);
            if(st==0u){
                if(!call(0x4536c0u,{0x10u}))return;
                p32(o+0x18u,1u);mark(0u);p32(t+0x10u,0u);
            }else if(st==1u){
                if(call(0x4536c0u,{0x10u}))return;
                p32(o+0x18u,0u);mark(4u);p32(o+0xcu,u32(o+0xcu)+1u);
            }
            return;
        }
        if(std::int32_t(ph)<7||u32(o+0x10u))return;
        if(u32(o+0x18u)==1u){
            p32(o+0x18u,0u);
            p32(t+4u,std::uint32_t(m.i16(pc+0x64u)-m.i16(row)));
            pf(t+0xcu,driving::x87_float(driving::x87_abs(X87(f32(pc+0x274u)))/(X87(f32(pc+0x270u))-X87(f32(pc+0x274u)))));
            p32(o+0xcu,u32(o+0xcu)+1u);
        }
        req_c_dump_508b00(o);
        p32(o+0x10u,1u);
    }
    // 5094C0 (+C): the base control; free-zone records (+78 = 1) through 509340. Phase 1: init and,
    // for fixed zones, 508FA0 with the manager's +3A00 / +3A04 = the zones and their count; 4: the
    // record's clock +70 runs by the manager's frame time (+7690 - +7694), fixed zones 509010; 5:
    // the zone value cleared (player +1058, manager +39FC), voice 0x81BC, the grade-6 bonus.
    void req_c_control_5094c0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u),mgr=u32(o+4u),pc=u32(mgr+0x7660u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        if(u32(rec+0x78u)==1u)req_c_free_509340(o,row);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            if(u32(rec+0x78u))return;
            req_c_zones_508fa0(o,u32(rec+0x7cu));
            p32(mgr+0x3a00u,u32(rec+0x7cu));p32(mgr+0x3a04u,u32(o+0xcu));
        }else if(ph==4u){
            if(!u32(rec+0x74u)){pf(rec+0x70u,0.0f);p32(rec+0x74u,1u);}
            pf(rec+0x70u,dt+f32(rec+0x70u));
            if(!u32(rec+0x78u))req_c_zones_509010(o,row);
        }else if(ph==5u){
            p32(pc+0x1058u,0u);
            call(0x424940u,{0x81bcu});
            p32(u32(o+4u)+0x39fcu,0u);
            if(u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e5a30u);
        }
    }
    // 5092A0 (+14): in phases 2..4 the current zone's marker (sprite 0x460066 frame +30, 0..28, at the
    // manager's (+7684, +7688 - [628100]), 429530); +34 = the zone shown.
    void req_c_marker_5092a0(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);if(!mgr)return;
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||u32(rec)!=u32(o+8u))return;
        const std::int32_t ph=std::int32_t(u32(row+8u));
        if(ph<2||ph>=5)return;
        if(u32(o+0x24u)!=0xffffffffu){
            if(u32(o+0x34u)==0xffffffffu)p32(o+0x30u,0u);
            const float y=f32(mgr+0x7688u)-f32(0x628100u);std::uint32_t yb;std::memcpy(&yb,&y,4);
            call(0x429530u,{0x460066u,u32(mgr+0x7684u),yb,9u,u32(o+0x30u)});
            const std::uint32_t n=u32(o+0x30u)+1u;p32(o+0x30u,std::int32_t(n)>0x1c?0u:n);
        }
        p32(o+0x34u,u32(o+0x24u));
    }
    // A C string of the EXE image (format strings).
    std::string text(std::uint32_t a){std::string s;for(std::uint8_t b;(b=m.u8(a++))!=0u;)s.push_back(char(b));return s;}
    // 508B00: the development dump of the recorded zones (horn honks): "\Scripts\SavedHornHonks.txt"
    // (mode "wt", here Scripts/SavedHornHonks.txt in the working directory) gets a header, the array
    // "SavedHornHonks_01" of the +C zones at 854D20 (segments, fractions %.2f, pitch) and a closing
    // record (-1, -1, [628090], [628090], 0), all formats from the EXE (5E5908..5E5A2E).
    void req_c_dump_508b00(std::uint32_t o){
        const std::string name=text(0x5e5a20u);
        std::FILE* f=std::fopen("Scripts/SavedHornHonks.txt","wt");
        if(!f)return;
        char line[0x200];
        auto put=[&](){std::fwrite(line,std::strlen(line),1,f);};
        auto fmt=[&](std::uint32_t a,auto... v){   // (no arguments: the format has no conversion)
            if constexpr(sizeof...(v)==0)std::snprintf(line,sizeof line,"%s",text(a).c_str());else std::snprintf(line,sizeof line,text(a).c_str(),v...);put();};
        fmt(0x5e59d4u);fmt(0x5e59c0u);fmt(0x5e59d4u);fmt(0x5e59a8u,name.c_str());
        double end;{const std::uint64_t b=(std::uint64_t(u32(0x628094u))<<32)|u32(0x628090u);std::memcpy(&end,&b,8);}
        auto record=[&](std::int32_t a,std::int32_t b,double fa,double fb,std::int32_t pitch){
            fmt(0x5e598cu);fmt(0x5e5978u,a);fmt(0x5e5964u,b);fmt(0x5e594cu,fa);fmt(0x5e5934u,fb);fmt(0x5e5920u,pitch);fmt(0x5e5914u);};
        for(std::int32_t i=0;i<std::int32_t(u32(o+0xcu));++i){
            const std::uint32_t e=0x854d20u+std::uint32_t(i)*0x18u;
            record(std::int32_t(u32(e)),std::int32_t(u32(e+4u)),double(f32(e+8u)),double(f32(e+0xcu)),std::int32_t(u32(e+0x10u)));
        }
        record(-1,-1,end,end,0);
        fmt(0x5e5908u);
        std::fclose(f);
    }
    // Guest vectors with the x87 helpers: 40EFA0 out = a - b, 40F050 out = k * in, 40EF10 a += b
    // (each component through x87 and stored as a float).
    void vsub_40efa0(float out[3],std::uint32_t a,std::uint32_t b){for(std::uint32_t i=0;i<3u;++i)out[i]=driving::x87_float(X87(f32(a+i*4u))-X87(f32(b+i*4u)));}
    void vscale_40f050(float v[3],float k){for(int i=0;i<3;++i)v[i]=driving::x87_float(X87(k)*X87(v[i]));}
    void vadd_40ef10(std::uint32_t a,const float b[3]){for(std::uint32_t i=0;i<3u;++i)pf(a+i*4u,driving::x87_float(X87(f32(a+i*4u))+X87(b[i])));}
    // ---- 5E5A34: the push request (shove the marked cars). 5096A0 (+4): +C = 0, +10 = 0, +18 = 0.
    void req_d_init_5096a0(std::uint32_t o){p32(o+0xcu,0u);pf(o+0x10u,0.0f);p32(o+0x18u,0u);}
    // 5096C0(row): the marked cars (slots 9..31 placed, +D14 4) count the contact frames (+D18);
    // the one hit (4AA370 against the player's box: its +14 position, 0x570024, [5E5A60]) becomes
    // +18 (voice 0x23F and +14 = 0 the first time) with the effect 487DD0(1) / 487D60(1, 0x60048).
    // The contact then pulls the player to the car (0.4 of the gap) until 30 frames (+C = 50, a
    // random heading +10); +C 50..21 keeps pulling and every 10 frames adds [6282A4] to the row's
    // +2C (manager +758C = 1); 20..1 pushes along +10 (4A8E70) and from 15 eases the count; at 0
    // the car is released (+C5C bit 0 set, +B64 = 60, bit 18 cleared).
    void req_d_push_5096c0(std::uint32_t o,std::uint32_t row){
        bool hit=false;
        for(std::uint32_t s=1u;s<0x18u;++s){
            const std::uint32_t slot=s+8u;
            if((m.u8(0x79fb48u+slot)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+slot*0x3cu);
            if(u32(car+0xd14u)!=4u)continue;
            p32(car+0xd18u,u32(car+0xd18u)+1u);
            if(u32(o+0x18u)&&u32(o+0x18u)!=car)continue;
            const std::uint32_t L=Scratch;   // 4AA370's query (the other fields as the stack left them)
            for(std::uint32_t i=0;i<12u;i+=4u)p32(L+0x40u+i,u32(car+0x14u+i));
            pf(L+0x90u,f32(0x5e5a60u));p32(L+0x78u,0u);p32(L+0x64u,0x570024u);
            if(u32(car+0xc5cu)&1u)continue;
            if(!call(0x4aa370u,{L}))continue;
            if(!u32(o+0x18u)){call(0x424940u,{0x23fu});p32(o+0x14u,0u);}
            hit=true;p32(o+0x18u,car);
            call(0x487dd0u,{1u});call(0x487d60u,{1u,0x60048u});
            break;
        }
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        if(!hit&&std::int32_t(u32(o+0xcu))<=0){
            if(std::int32_t(u32(pc+0xd18u))>0)p32(pc+0xd18u,u32(pc+0xd18u)-1u);
            p32(o+0xcu,0u);return;
        }
        const std::int32_t n=std::int32_t(u32(o+0xcu));
        float V[3];
        if(n==0){
            p32(pc+0xd18u,u32(pc+0xd18u)+1u);
            vsub_40efa0(V,u32(o+0x18u)+0x14u,pc+0x14u);vscale_40f050(V,from_bits(0x3ecccccdu));vadd_40ef10(pc+0x14u,V);
            if(std::int32_t(u32(pc+0xd18u))>0x1e){
                p32(o+0xcu,0x32u);
                const std::uint32_t r=call(0x580f40u,{})&0x7fffu;
                pf(o+0x10u,float(std::int32_t(r))*f32(0x628154u)*f32(0x5a29dcu));
            }
            return;
        }
        if(n<=0x14){
            const float h=f32(o+0x10u);
            const float sn=driving::x87_float(driving::x87_sin(X87(h))*X87(f32(0x5b0058u)));
            const float cs=driving::x87_float(driving::x87_cos(X87(h))*X87(f32(0x5b0058u)));
            std::uint32_t sb,cb;std::memcpy(&sb,&sn,4);std::memcpy(&cb,&cs,4);
            call(0x4a8e70u,{Scratch,cb,0u,sb});
            for(std::uint32_t i=0;i<3u;++i)V[i]=f32(Scratch+i*4u);
            vadd_40ef10(pc+0x14u,V);
            if(n<=0xf&&std::int32_t(u32(pc+0xd18u))>0){
                const std::int32_t d=std::int32_t(u32(pc+0xd18u))-2;p32(pc+0xd18u,d<0?0u:std::uint32_t(d));
            }
        }else{
            vsub_40efa0(V,u32(o+0x18u)+0x14u,pc+0x14u);vscale_40f050(V,from_bits(0x3ecccccdu));vadd_40ef10(pc+0x14u,V);
            if(n%10==0){pf(row+0x2cu,f32(row+0x2cu)+f32(0x6282a4u));p32(u32(o+4u)+0x758cu,1u);}
        }
        p32(o+0xcu,std::uint32_t(std::int32_t(u32(o+0xcu))-1));
        if(std::int32_t(u32(o+0xcu))>0)return;
        const std::uint32_t car=u32(o+0x18u);
        p32(car+0xc5cu,u32(car+0xc5cu)|1u);m.put16(car+0xb64u,0x3cu);p32(car+0xc5cu,u32(car+0xc5cu)&0xfffbffffu);
        p32(o+0x18u,0u);
    }
    // 5099C0 (+C): the base control. Phase 1: init; the record's car (+10, 0x46 bytes from 4F0030(the
    // player's +5C, 0)) gets its 7 speeds (+1E and +2C: record +64, 180 when -1) and spawns (4EF870),
    // the manager's +7644 / +19C / +7658 / +765C = 1 and 4FC460(record +66, 10 when -1). 2: 5096C0;
    // 3: voice 0x9D8; 4: the record's clock +70 runs, at speed (player +1F8 > [6282CC], 505510(0, 1),
    // not shoving) the gap +28 gains [6ADDC4] / ((row end - start) * [628084]) per second, every 180
    // frames a voice (521350(type, n % 5), every 6th 45BD30([5E5A64 + n % 2])), manager +758C follows
    // +7664, then 5096C0. 5: the flags cleared, 4EF870(0), a grade-6 row scores 4FF610 * [5B4354]
    // (+30 without hits +4C..+54), the player's +D18 clamped to 0, +C = 0, voice 0x81D8.
    void req_d_control_5099c0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
            for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
            for(std::uint32_t i=0;i<7u;++i){
                const std::uint16_t v=m.u16(rec+0x64u);
                m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0xb4u):v);
                m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
            }
            call(0x4ef870u,{rec+0x10u});
            p32(u32(o+4u)+0x7644u,1u);p32(u32(o+4u)+0x19cu,1u);
            const std::uint16_t w=m.u16(rec+0x66u);
            call(0x4fc460u,{w==0xffffu?0xau:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            p32(u32(o+4u)+0x7658u,1u);p32(u32(o+4u)+0x765cu,1u);
        }else if(ph==2u){req_d_push_5096c0(o,row);}
        else if(ph==3u){call(0x424940u,{0x9d8u});}
        else if(ph==4u){
            pf(rec+0x70u,f32(rec+0x70u)+dt);
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x628084u));
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            if(f32(pc+0x1f8u)>f32(0x6282ccu)&&call(0x505510u,{0u,0x3f800000u},u32(o+4u))&&!u32(o+0x18u)){
                pf(row+0x28u,k*dt+f32(row+0x28u));
                p32(o+0x14u,u32(o+0x14u)+1u);
                if(u32(o+0x14u)%0xb4u==0u){
                    const std::int16_t n=std::int16_t(m.u16(0x856944u)+1u);m.put16(0x856944u,std::uint16_t(n));
                    if(n%6!=0)call(0x521350u,{u32(rec),std::uint32_t(n%5)},u32(o+4u));
                    else{
                        const std::int16_t p=std::int16_t(std::int16_t(std::uint16_t(u32(0x856940u)+1u))%2);
                        m.put16(0x856940u,std::uint16_t(p));
                        call(0x45bd30u,{u32(0x5e5a64u+std::uint32_t(std::int32_t(p))*4u),0x3cu,9u});
                    }
                }
            }
            if(u32(u32(o+4u)+0x7664u))p32(u32(o+4u)+0x758cu,1u);
            req_d_push_5096c0(o,row);
        }else if(ph==5u){
            p32(mgr+0x7658u,0u);p32(u32(o+4u)+0x765cu,0u);p32(u32(o+4u)+0x19cu,0u);
            call(0x4ef870u,{0u});
            if(u32(row+0x24u)==6u){
                std::int32_t b=(!u32(row+0x50u)&&!u32(row+0x4cu)&&!u32(row+0x54u))?0x1e:0;
                b+=driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x5b4354u)));
                p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
            }
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            if(std::int32_t(u32(pc+0xd18u))>0)p32(pc+0xd18u,0u);
            p32(o+0xcu,0u);call(0x424940u,{0x81d8u});
        }
    }
    // 449470(a): the angle wrapped into [5A29D8]..[6280C8] by steps of [5A29DC] (SSE).
    float wrap_449470(float x){
        const float hi=f32(0x6280c8u),lo=f32(0x5a29d8u),turn=f32(0x5a29dcu);
        if(x>hi)do x-=turn;while(x>hi);
        if(lo>x)do x+=turn;while(lo>x);
        return x;
    }
    // 449800(out, v): out = (-atan2(v1, sqrt(v2*v2 + v0*v0)), atan2(v0, v2), 0) (449330 / 449380).
    void angles_449800(std::uint32_t out,std::uint32_t v){
        pf(out+4u,driving::x87_float(driving::x87_atan2(X87(f32(v)),X87(f32(v+8u)))));
        const float s=f32(v+8u)*f32(v+8u)+f32(v)*f32(v);
        const float h=driving::x87_float(driving::x87_sqrt(X87(s)));
        pf(out,driving::x87_float(-driving::x87_atan2(X87(f32(v+4u)),X87(h))));
        pf(out+8u,0.0f);
    }
    // 46D110(d): the distance grade, 6 (d <= [6280C0]) down to 1 (d <= [5B018C]), else 0.
    std::uint32_t grade_46d110(float d){
        static constexpr std::uint32_t K[6]{0x6280c0u,0x5b4338u,0x5b4334u,0x5b4330u,0x5b432cu,0x5b018cu};
        for(std::uint32_t i=0;i<6u;++i)if(f32(K[i])>=d)return 6u-i;
        return 0u;
    }
    // 46D180(car, angles): the heading grade, |sin(wrap(car +160 * [628254] - angles +4))| against
    // [5B4348] (x87) then [5B4344] / [5B4340] / [628064] / [5B433C] / [6282C8] (6..1), else 0.
    std::uint32_t grade_46d180(std::uint32_t car,std::uint32_t ang){
        const float a=driving::x87_float(X87(std::int32_t(m.i16(car+0x160u)))*X87(f32(0x628254u))-X87(f32(ang+4u)));
        const float w=driving::x87_float(driving::x87_abs(X87(wrap_449470(a))));
        const X87 s=driving::x87_sin(X87(w));
        if(!(X87(f32(0x5b4348u))<s))return 6u;
        const float sf=driving::x87_float(s);
        static constexpr std::uint32_t K[5]{0x5b4344u,0x5b4340u,0x628064u,0x5b433cu,0x6282c8u};
        for(std::uint32_t i=0;i<5u;++i)if(f32(K[i])>=sf)return 5u-i;
        return 0u;
    }
    // 46D220(link): its three grades (+34..+36, signed bytes) summed * [628194] (x87).
    X87 score_46d220(std::uint32_t e){
        return X87(std::int32_t(std::int8_t(m.u8(e+0x36u)))+std::int32_t(std::int8_t(m.u8(e+0x35u)))+std::int32_t(std::int8_t(m.u8(e+0x34u))))*X87(f32(0x628194u));
    }
    // ---- 5E5A6C: the link request (pairs of cars driving side by side are linked: 20 links of
    // 0x38 at +C: +0 / +4 the cars' slots (0x19A free), +8 / +14 their positions (y + 1), +20
    // angles, +2C the distance, +30 the shown score, +34..+36 the grades), +46C / +470 the spin.
    // 509D00 (+4): the links freed and cleared, the spin reset.
    void req_e_init_509d00(std::uint32_t o){
        for(std::uint32_t i=0;i<20u;++i){
            const std::uint32_t b=o+0xcu+i*0x38u;
            p32(b,0x19au);p32(b+4u,0x19au);
            for(std::uint32_t f=8u;f<0x34u;f+=4u)pf(b+f,0.0f);
            p8(b+0x34u,0u);p8(b+0x35u,0u);p8(b+0x36u,0u);
        }
        pf(o+0x46cu,0.0f);pf(o+0x470u,0.0f);
    }
    // 509D80(link, keep): the link's cars (when placed) lose +C5C bit 15 and set (keep) or clear
    // bit 16; both slots freed.
    void req_e_release_509d80(std::uint32_t o,std::uint32_t idx,std::uint32_t keep){
        if((idx&0xffu)>=0x14u)return;
        const std::uint32_t b=o+0xcu+(idx&0xffu)*0x38u;
        for(std::uint32_t f:{0u,4u}){
            const std::uint32_t s=u32(b+f);
            if((m.u8(0x79fb48u+s)&3u)==2u){
                const std::uint32_t car=u32(0x799b38u+s*0x3cu);
                std::uint32_t w=u32(car+0xc5cu)&0xffff7fffu;p32(car+0xc5cu,w);
                w=keep?(w|0x10000u):(w&0xfffeffffu);p32(car+0xc5cu,w);
            }
            p32(b+f,0x19au);
        }
    }
    // 509E50: the links' models: each link a rope (0x570038 at the first car, turned by its angles,
    // scaled (1, 2, length)) and a spinning badge (0x57002F at the midpoint raised by [5B005C],
    // scaled by (score + 1) * [628088]), drawn with the 405360 model pass (states 4044E0(9) /
    // 409DF0(6)).
    void req_e_draw_509e50(std::uint32_t o){
        call(0x409f30u,{});call(0x4044a0u,{});call(0x4044e0u,{9u});call(0x409df0u,{6u});call(0x4052b0u,{});
        for(std::uint32_t i=0;i<20u;++i){
            const std::uint32_t b=o+0xcu+i*0x38u;
            if(u32(b)==0x19au||u32(b+4u)==0x19au)continue;
            call(0x40a020u,{});
            call(0x40a2d0u,{b+8u});call(0x40a410u,{u32(b+0x24u)});call(0x40a3e0u,{u32(b+0x20u)});
            call(0x40a360u,{0x3f800000u,0x40000000u,u32(b+0x2cu)});
            call(0x405360u,{0x570038u,0u,0u,0u,0xffffffffu,0u});
            // 40F180(mid, a, 0.5, b, 0.5): x87 sums (y: the second product stored first, z: both)
            const X87 h(0.5f);
            const X87 a0=h*X87(f32(b+8u)),a1=h*X87(f32(b+0xcu)),a2=h*X87(f32(b+0x10u));
            const X87 b0=h*X87(f32(b+0x14u));
            const float b1=driving::x87_float(h*X87(f32(b+0x18u))),b2=driving::x87_float(h*X87(f32(b+0x1cu)));
            const float a2f=driving::x87_float(a2);
            pf(Scratch+4u,driving::x87_float(b0+a0));
            pf(Scratch+8u,driving::x87_float(X87(b1)+a1)+f32(0x5b005cu));
            pf(Scratch+0xcu,driving::x87_float(X87(b2)+X87(a2f)));
            const float scale=driving::x87_float((X87(f32(b+0x30u))+X87(f32(0x62806cu)))*X87(f32(0x628088u)));
            std::uint32_t sb;std::memcpy(&sb,&scale,4);
            call(0x40a020u,{});
            call(0x40a2d0u,{Scratch+4u});call(0x40a360u,{sb,sb,sb});call(0x40a410u,{u32(o+0x470u)});
            call(0x405360u,{0x57002fu,0u,0u,0u,0xffffffffu,0u});
        }
        call(0x4052c0u,{});call(0x4044c0u,{});call(0x40a010u,{});
    }
    // 50A140 (+10): the links drawn in phases 2..4.
    void req_e_display_50a140(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);if(!mgr)return;
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u)||u32(rec)!=u32(o+8u))return;
        const std::int32_t ph=std::int32_t(u32(row+8u));
        if(ph>1&&ph<5)req_e_draw_509e50(o);
    }
    // 509FA0(row) (phase 4): in the player's frame (409F30, the inverse of its rotation +2C / +2E /
    // +30 and lean +2E8 and position +14), a link whose rope (both ends, 40A7D0) crosses the player's
    // box (4F6BD0 with +338) is cut (509D80(link, 1)): effect 0x6003D (player +11 = 9) or 0x6003E /
    // 0x6003F by rand(), the record's cut count +70 + 1 adds [6ADDC4] / +74 to the gap +28 and the
    // manager's +7590 = 1.
    void req_e_cuts_509fa0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        auto ang=[&](std::uint32_t at){const float a=driving::x87_float(-(X87(std::int32_t(m.i16(pc+at)))*X87(f32(0x628254u))));std::uint32_t b;std::memcpy(&b,&a,4);return b;};
        call(0x409f30u,{});
        {const float a=0.0f-f32(pc+0x2e8u);std::uint32_t b;std::memcpy(&b,&a,4);call(0x40a410u,{b});}
        call(0x40a440u,{ang(0x30u)});call(0x40a3e0u,{ang(0x2cu)});call(0x40a410u,{ang(0x2eu)});
        call(0x40a310u,{pc+0x14u});
        for(std::uint32_t i=0;i<20u;++i){
            const std::uint32_t b=o+0xcu+i*0x38u;
            if(u32(b)==0x19au||u32(b+4u)==0x19au)continue;
            call(0x40a7d0u,{Scratch,b+8u});call(0x40a7d0u,{Scratch+0xcu,b+0x14u});
            if(!call(0x4f6bd0u,{Scratch,pc+0x338u}))continue;
            req_e_release_509d80(o,i,1u);
            std::uint32_t fx;
            if(m.u8(pc+0x11u)==9u)fx=0x6003du;
            else fx=float(std::int32_t(call(0x580f40u,{})))*f32(0x62827cu)>=f32(0x628064u)?0x6003eu:0x6003fu;
            call(0x487d60u,{1u,fx});
            const std::uint32_t rec=u32(row+0x58u);
            p32(rec+0x70u,u32(rec+0x70u)+1u);
            pf(row+0x28u,f32(0x6addc4u)/float(std::int32_t(u32(rec+0x74u)))+f32(row+0x28u));
            p32(u32(o+4u)+0x7590u,1u);
        }
        call(0x40a010u,{});
    }
    // A placed car of a slot (flags 79FB48 & 3 = 2), else 0.
    std::uint32_t placed_car(std::uint32_t s){return (m.u8(0x79fb48u+s)&3u)==2u?u32(0x799b38u+s*0x3cu):0u;}
    // 50A190(row) (phases 2 and 4): the links follow their cars (positions, angles 449800 of the gap,
    // distance grade 46D110, heading grade 46D180 against the player, the shown score easing to
    // 46D220 by [62813C]); a link breaks (509D80(link, 1)) when the cars part (distance table
    // 802AF0 > [6B2034]), only one is in a 44F0F0 zone past lane 1, or either is off (+4 bit 31);
    // a lone car is let go (+C5C bit 15 cleared, bit 16 set). While fewer than 20 links hold, the
    // cars of the player's list (+314) within [5B0074] of it and the row's segments, free (+C5C
    // bits 0 / 15 / 16, +B64 0) pair with the nearest free car of slots 9..31 within 5 segments
    // (both get bit 15) into a free link, its grades: distance, lane pair [5E5A98 + lane * 4 +
    // lane], heading. Then the badges spin: +46C += 4493B0(545.07), +470 = 449470(+470 + +46C *
    // [628254] * [5B434C]).
    void req_e_links_50a190(std::uint32_t o,std::uint32_t row){
        const std::uint32_t player=u32(0x799d18u);
        std::uint8_t room=0x14u;
        auto dist=[&](std::uint32_t a,std::uint32_t b){return f32(0x802af0u+(b+a*24u)*4u);};
        for(std::uint32_t i=0;i<20u;++i){
            const std::uint32_t b=o+0xcu+i*0x38u;
            if(u32(b)==0x19au&&u32(b+4u)==0x19au)continue;
            const std::uint32_t ca=placed_car(u32(b)),cb=placed_car(u32(b+4u));
            if(!ca||!cb){
                if(const std::uint32_t c=ca?ca:cb)p32(c+0xc5cu,(u32(c+0xc5cu)&0xffff7fffu)|0x10000u);
                p32(b,0x19au);p32(b+4u,0x19au);continue;
            }
            bool split=false;
            if(call(0x44f0f0u,{call(0x44dc50u,{u32(ca+0x68u)}),m.u16(ca+0x64u)}))
                split=(std::int8_t(m.u8(ca+0x66u))>1)!=(std::int8_t(m.u8(cb+0x66u))>1);
            const float d=dist(u32(ca),u32(cb));
            if(d>f32(0x6b2034u)||split||(u32(ca+4u)&0x80000000u)||(u32(cb+4u)&0x80000000u)){req_e_release_509d80(o,i,1u);continue;}
            const float one=f32(0x62806cu);
            for(std::uint32_t f=0;f<12u;f+=4u){p32(b+8u+f,u32(ca+0x14u+f));p32(b+0x14u+f,u32(cb+0x14u+f));}
            pf(b+0xcu,f32(b+0xcu)+one);pf(b+0x18u,f32(b+0x18u)+one);
            float D[3];vsub_40efa0(D,ca+0x14u,cb+0x14u);
            for(std::uint32_t f=0;f<3u;++f)pf(Scratch+f*4u,D[f]);
            angles_449800(b+0x20u,Scratch);
            pf(b+0x2cu,d);
            p8(b+0x35u,grade_46d110(d));
            p8(b+0x36u,grade_46d180(player,b+0x20u));
            const X87 s=score_46d220(b);
            const float sf=driving::x87_float(s);
            const float k=f32(0x62813cu);
            if(driving::x87_abs(s-X87(f32(b+0x30u)))>X87(k)){
                const float cur=f32(b+0x30u);
                pf(b+0x30u,sf>cur?cur+k:cur-k);
            }else pf(b+0x30u,sf);
            --room;
        }
        const std::int16_t lo=m.i16(row),hi=m.i16(row+2u);
        for(std::uint32_t cur=u32(player+0x314u);room&&cur;cur=u32(cur+0x314u)){
            if(!(f32(0x5b0074u)>dist(u32(player),u32(cur))))break;
            const std::int16_t seg=m.i16(cur+0x64u);
            const std::uint32_t w=u32(cur+0xc5cu);
            if(seg<lo||seg>hi||(w&0x18000u)||(w&1u)||m.u16(cur+0xb64u))continue;
            std::uint32_t best=0x19au;float bestd=f32(0x59943cu);
            for(std::uint32_t s=9u;s<32u;++s){
                if(u32(cur)==s||(m.u8(0x79fb48u+s)&3u)!=2u)continue;
                const std::uint32_t c=u32(0x799b38u+s*0x3cu);
                const std::uint32_t cw=u32(c+0xc5cu);
                if((cw&1u)||m.i16(c+0xb64u)>0)continue;
                const std::int16_t cs=m.i16(c+0x64u);
                const float dd=dist(u32(cur),s);
                const std::int32_t gap=std::int32_t(cs)-std::int32_t(seg);
                if((gap<0?-gap:gap)>5||!(dd<bestd)||cs<lo||cs>hi||(cw&0x18000u))continue;
                best=s;bestd=dd;
            }
            if(best==0x19au)continue;
            const std::uint32_t c=u32(0x799b38u+best*0x3cu);
            p32(c+0xc5cu,u32(c+0xc5cu)|0x8000u);p32(cur+0xc5cu,u32(cur+0xc5cu)|0x8000u);
            std::uint32_t e=0u;
            for(std::uint32_t i=0;i<20u;++i){const std::uint32_t b=o+0xcu+i*0x38u;if(u32(b)==0x19au&&u32(b+4u)==0x19au){e=b;break;}}
            if(!e)continue;
            const float one=f32(0x62806cu);
            p32(e,u32(cur));p32(e+4u,u32(c));
            for(std::uint32_t f=0;f<12u;f+=4u){p32(e+8u+f,u32(cur+0x14u+f));p32(e+0x14u+f,u32(c+0x14u+f));}
            pf(e+0xcu,f32(e+0xcu)+one);pf(e+0x18u,f32(e+0x18u)+one);
            float D[3];vsub_40efa0(D,cur+0x14u,c+0x14u);
            for(std::uint32_t f=0;f<3u;++f)pf(Scratch+f*4u,D[f]);
            angles_449800(e+0x20u,Scratch);
            pf(e+0x2cu,bestd);
            p8(e+0x35u,grade_46d110(bestd));
            p8(e+0x34u,m.u8(0x5e5a98u+u32(c+0x320u)+u32(cur+0x320u)*4u));
            p8(e+0x36u,grade_46d180(player,e+0x20u));
            pf(e+0x30u,driving::x87_float(score_46d220(e)));
            --room;
        }
        const std::int32_t step=cvtt(from_bits(0x44088889u));
        const float spin=float(std::int32_t(std::int16_t(step)))+f32(o+0x46cu);
        pf(o+0x46cu,spin);
        const float a=driving::x87_float(X87(cvtt(spin))*X87(f32(0x628254u))*X87(f32(0x5b434cu))+X87(f32(o+0x470u)));
        pf(o+0x470u,a);
        pf(o+0x470u,wrap_449470(a));
    }
    // 50AB80 (+C): the base control. Phase 1: init, the record's clock +70 = 0, its car (4F0030,
    // speeds +64 or 260) spawned, 4FC460(+66 or 0), the manager's +19C / +7644 / +1A0 / +7654 /
    // +7658 = 1; 2: the links; 4: the cuts then the links; 5: the flags cleared, all links let go,
    // 4EF870(0), a grade-6 row scores 40 (no hits +50) + min(1, (cuts - +74) / (+78 - +74)) *
    // [628100] + (cuts - +78) * [628138] past +78.
    void req_e_control_50ab80(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            const std::uint32_t rec=u32(row+0x58u);
            p32(rec+0x70u,0u);
            const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
            for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
            for(std::uint32_t i=0;i<7u;++i){
                const std::uint16_t v=m.u16(rec+0x64u);
                m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0x104u):v);
                m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
            }
            call(0x4ef870u,{rec+0x10u});
            p32(u32(o+4u)+0x19cu,1u);
            const std::uint16_t w=m.u16(rec+0x66u);
            call(0x4fc460u,{w==0xffffu?0u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            p32(u32(o+4u)+0x7644u,1u);p32(u32(o+4u)+0x1a0u,1u);p32(u32(o+4u)+0x7654u,1u);p32(u32(o+4u)+0x7658u,1u);
        }else if(ph==2u){req_e_links_50a190(o,row);}
        else if(ph==4u){req_e_cuts_509fa0(o,row);req_e_links_50a190(o,row);}
        else if(ph==5u){
            p32(mgr+0x19cu,0u);p32(u32(o+4u)+0x1a0u,0u);p32(u32(o+4u)+0x7654u,0u);p32(u32(o+4u)+0x7658u,0u);
            for(std::uint32_t i=0;i<20u;++i)req_e_release_509d80(o,i,0u);
            call(0x4ef870u,{0u});
            if(u32(row+0x24u)!=6u)return;
            std::int32_t b=u32(row+0x50u)?0:0x28;
            const std::uint32_t rec=u32(row+0x58u);
            const std::int32_t n=std::int32_t(u32(rec+0x70u)),lo=std::int32_t(u32(rec+0x74u)),hi=std::int32_t(u32(rec+0x78u));
            if(n>lo){
                float x=float(n-lo)/float(hi-lo);
                if(x>f32(0x62806cu))x=f32(0x62806cu);
                b+=cvtt(x*f32(0x628100u));
                if(n>hi)b+=cvtt(float(n-hi)*f32(0x628138u));
            }
            p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
        }
    }
    // A rand() % 3 voice of a 3-entry table.
    void voice3(std::uint32_t table){call(0x424940u,{u32(table+std::uint32_t(std::int32_t(call(0x580f40u,{}))%3)*4u)});}
    // ---- 5E5AA8: the drop request (kind-9 special cars carrying a load, car +5C = 0x3D: +C0 armed,
    // +BC falling, +40 / +B0 position / velocity, +A4 the landing point, +A8 the ground, +84 heading).
    // 50AFF0(row) (+20): a special placed is armed (+C0, voice [5E5AF8 + rand % 3]); one gone
    // (state 1, no longer placed) is dropped (slot -2). An armed falling load moves while above the
    // ground and lands (+40 = +A4, +44 + [628128], +BC = 0, +74 = 0, 46C490(10, 0.55), the heading
    // from 4FB280 at its segment, voice [5E5AEC + rand % 3]). A load caught by the player (+7C,
    // +80 8, once: +D0 = 1, +D4 = 120) adds the record's +74 to +2C and 4FFEC0; unless the player's
    // +2F0 bit 1 the player is shaken (4A2270(7, 0, 0, 1.2), the 4 vectors 82E840 / 82E84C /
    // 82E8B0 / 82E8BC and +1C4 / +178 / +20..+28 damped by [6280F0], voices [5E5AE0] / [5E5AD4]).
    // Then 521AE0.
    void req_f_drops_50aff0(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;   // the slot field
            const std::int32_t s=std::int32_t(u32(e));
            if(s<0)continue;
            const std::uint32_t st=u32(e+0xcu);
            const bool placed=(m.u8(0x79fb48u+std::uint32_t(s))&3u)==2u;
            if(st==1u&&!placed){p32(e,0xfffffffeu);continue;}
            if(u32(e-4u)!=9u)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(s)*0x3cu);
            if(u32(car+0x5cu)!=0x3du)continue;
            if(st==0u){
                if(placed){p32(car+0xc0u,1u);p32(e+0xcu,1u);voice3(0x5e5af8u);}
            }else if(u32(car+0xc0u)&&u32(car+0xbcu)&&f32(car+0x44u)>f32(car+0xa8u)){
                float v[3]{f32(car+0xb0u),f32(car+0xb4u),f32(car+0xb8u)};vadd_40ef10(car+0x40u,v);
                if(f32(car+0xa8u)>=f32(car+0x44u)){
                    for(std::uint32_t f=0;f<12u;f+=4u)p32(car+0x40u+f,u32(car+0xa4u+f));
                    pf(car+0x44u,f32(car+0x44u)+f32(0x628128u));
                    p32(car+0xbcu,0u);pf(car+0x74u,0.0f);
                    call(0x46c490u,{0xau,0x3f0ccccdu});
                    pf(car+0x84u,driving::x87_float(callf(0x4fb280u,{u32(e-0x10u),0u,car+0xb0u,1u})));
                    voice3(0x5e5aecu);
                }
            }
            if(u32(car+0xd0u)||!u32(car+0x7cu)||u32(car+0x80u)!=8u)continue;
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            p32(car+0xd0u,1u);p32(car+0xd4u,0x78u);
            pf(row+0x2cu,f32(u32(row+0x58u)+0x74u)+f32(row+0x2cu));
            if(!(m.u8(pc+0x2f0u)&2u)){
                ring_4ffec0(row);
                p32(u32(o+4u)+0x758cu,1u);
                call(0x4a2270u,{pc,7u,0u,0u,0x3f99999au});
                for(std::uint32_t a:{0x82e84cu,0x82e840u,0x82e8b0u,0x82e8bcu}){
                    float w[3]{f32(a),f32(a+4u),f32(a+8u)};vscale_40f050(w,from_bits(0x3f666666u));
                    for(std::uint32_t i=0;i<3u;++i)pf(a+i*4u,w[i]);
                }
                const float d=f32(0x6280f0u);
                for(std::uint32_t f:{0x1c4u,0x178u,0x20u,0x24u,0x28u})pf(pc+f,f32(pc+f)*d);
                voice3(0x5e5ae0u);voice3(0x5e5ad4u);
            }else{ring_4ffec0(row);p32(u32(o+4u)+0x758cu,1u);}
        }
        req_specials_521ae0(o);
    }
    // 50ADA0 (+10): the loads' models: falling, 0x1EE0005 at +40 (y + [6280B0]) turned along its
    // velocity (449800, pitch less [628260]); waiting, 0x1EE0003 at the 520BD0 point, scale 0.75,
    // turned by +84. A load whose car is gone clears its slot (-2) and continues so 4052C0 /
    // 4044C0 / 40A010 always balance (avoiding matrix/LOD stack & render-queue mode leaks).
    void req_f_draw_50ada0(std::uint32_t o){
        (void)o;
        call(0x409f30u,{});call(0x4044a0u,{});call(0x4044e0u,{9u});call(0x409df0u,{6u});call(0x4052b0u,{});
        const std::uint32_t P=Scratch,A=Scratch+0x10u;
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;
            const std::int32_t s=std::int32_t(u32(e));
            if(s<0||u32(e-4u)!=9u||u32(e+0xcu)!=1u)continue;
            if((m.u8(0x79fb48u+std::uint32_t(s))&3u)!=2u){p32(e,0xfffffffeu);continue;}
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(s)*0x3cu);
            if(!car||u32(car+0x5cu)!=0x3du||!u32(car+0xc0u))continue;
            if(u32(car+0xbcu)){
                p32(P,u32(car+0x40u));pf(P+4u,f32(car+0x44u)+f32(0x6280b0u));p32(P+8u,u32(car+0x48u));
                call(0x40a020u,{});call(0x40a2d0u,{P});call(0x40a360u,{0x3f800000u,0x3f800000u,0x3f800000u});
                angles_449800(A,car+0xb0u);
                call(0x40a410u,{u32(A+4u)});
                const float x=f32(A)-f32(0x628260u);std::uint32_t xb;std::memcpy(&xb,&x,4);
                call(0x40a3e0u,{xb});call(0x40a440u,{u32(A+8u)});
                call(0x405360u,{0x1ee0005u,0u,0u,0u,0xffffffffu,0u});
            }else{
                call(0x520bd0u,{P,0u},e-0x14u);
                call(0x40a020u,{});call(0x40a2d0u,{P});call(0x40a360u,{0x3f400000u,0x3f400000u,0x3f400000u});
                angles_449800(A,car+0xb0u);
                call(0x40a410u,{u32(A+4u)});call(0x40a3e0u,{u32(A)});call(0x40a440u,{u32(car+0x84u)});
                call(0x405360u,{0x1ee0003u,0u,0u,0u,0xffffffffu,0u});
            }
        }
        call(0x4052c0u,{});call(0x4044c0u,{});call(0x40a010u,{});
    }
    // 50B3A0 (+C): the base control. Phase 1: the specials (5114F0) and gates (50AFB0) registered,
    // 50B350, voice 0x7F; 2 / 3: vtable +20; 4: the record's clock +70 runs, the gap +28 gains
    // [6ADDC4] / ((row end - start) * [6280F0]) per second, vtable +20.
    void req_f_control_50b3a0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(0x85b350u,0u);
            specials_7c_5114f0(o,row);gates_78_50afb0(o,row);specials_kind_count(o,9u);
            call(0x45bd30u,{0x7fu,0x3cu,0xbu});
        }else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        if(u32(row+8u)!=4u)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        pf(rec+0x70u,dt+f32(rec+0x70u));
        const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
        pf(row+0x28u,k*dt+f32(row+0x28u));
        call(u32(u32(o)+0x20u),{row},o);
    }
    // ---- 5E5B04: the slide request (keep sliding on the low-grip road). 50B4D0 (+4): +C = 0.
    void req_g_init_50b4d0(std::uint32_t o){p32(o+0xcu,0u);}
    // 50B4F0 (+C): the base control. Phase 1: init; 3: the road grip (manager +764C) = [5E5B30]; 4:
    // sliding (505510(0, 1) = 1, |player +4E| < 0x2050, speed +1F8 > [62810C]) restarts the record's
    // clock +70 on each change of +74 and, with the player's +2F0 bit 1 clear, adds [6ADDC4] /
    // ((row end - start) * [6280F0]) per second to the gap +28 (manager +7664 set: +758C = 1
    // instead); 5: the grip back to [62806C], +39FC = 0, the grade-6 bonus.
    void req_g_control_50b4f0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){call(u32(u32(o)+4u),{},o);return;}
        if(ph==3u){p32(mgr+0x764cu,u32(0x5e5b30u));return;}
        if(ph==4u){
            bool on=false;
            if(call(0x505510u,{0u,0x3f800000u},mgr)==1u){
                const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
                const std::int32_t a=m.i16(pc+0x4eu);
                on=(a<0?-a:a)<0x2050&&f32(pc+0x1f8u)>f32(0x62810cu);
            }
            if(on!=(u32(rec+0x74u)!=0u)){p32(rec+0x74u,on?1u:0u);pf(rec+0x70u,0.0f);}
            pf(rec+0x70u,dt+f32(rec+0x70u));
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
            const std::uint32_t m2=u32(o+4u);
            if(u32(m2+0x7664u)){p32(m2+0x758cu,1u);return;}
            if(u32(rec+0x74u)&&!(m.u8(u32(m2+0x7660u)+0x2f0u)&2u))pf(row+0x28u,k*dt+f32(row+0x28u));
            return;
        }
        if(ph==5u){
            p32(mgr+0x764cu,u32(0x62806cu));
            p32(u32(o+4u)+0x39fcu,0u);
            if(u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e5a30u);
        }
    }
    // A development dump (Scripts/<name>.txt, the "wt" file of the original "\Scripts\%s.txt"):
    // the header, "beginArray <name>_01", the records, a closing record and "endArray"; the
    // formats are the EXE's.
    template<class Body> void dev_dump(std::uint32_t name_at,std::uint32_t title_at,Body body){
        const std::string name=text(name_at);
        std::FILE* f=std::fopen(("Scripts/"+name+".txt").c_str(),"wt");
        if(!f)return;
        auto fmt=[&](std::uint32_t a,auto... v){
            char line[0x200];
            if constexpr(sizeof...(v)==0)std::snprintf(line,sizeof line,"%s",text(a).c_str());else std::snprintf(line,sizeof line,text(a).c_str(),v...);
            std::fwrite(line,std::strlen(line),1,f);};
        fmt(0x5e59d4u);fmt(title_at);fmt(0x5e59d4u);fmt(0x5e59a8u,name.c_str());
        body(fmt);
        fmt(0x5e5908u);
        std::fclose(f);
    }
    // 50B780: the racing-line dump (SavedRacingLine): the +10 recorded points of 856948 (speed
    // %.2f, width offset %.5f), closed by (0.0, -100.0).
    void req_h_dump_50b780(std::uint32_t o){
        dev_dump(0x5e5bf0u,0x5e5bdcu,[&](auto& fmt){
            for(std::int32_t i=0;i<std::int32_t(u32(o+0x10u));++i){
                const std::uint32_t e=0x856948u+std::uint32_t(i)*8u;
                fmt(0x5e5bbcu);fmt(0x5e5ba8u,double(f32(e)));fmt(0x5e5b90u,double(f32(e+4u)));fmt(0x5e5914u);
            }
            fmt(0x5e5bbcu);fmt(0x5e5b7cu);fmt(0x5e5b60u);fmt(0x5e5914u);
        });
    }
    // The player's lateral place on the course: 43D920 the two course points about the player
    // (+5C), 43D1D0 their positions, and the projection of the player's +14 on the line between
    // them ((P - Q1) . (Q2 - Q1) / |Q2 - Q1|^2, SSE). L: 0x40 bytes of locals.
    float lateral_place(std::uint32_t pc,std::uint32_t L,std::uint32_t lane=0xffffffffu){
        const std::uint32_t a1=L+0x2cu,a2=L,C=L+4u,Q1=L+0x10u,Q2=L+0x1cu;
        call(0x43d920u,{a1,a2,pc+0x5cu,lane});
        call(0x43d1d0u,{u32(a1),0u,C,C,C,Q1});
        call(0x43d1d0u,{u32(a2),0u,C,C,Q2,C});
        float V[3];vsub_40efa0(V,Q2,Q1);
        const float dz=f32(pc+0x1cu)-f32(Q1+8u),dy=f32(pc+0x18u)-f32(Q1+4u),dx=f32(pc+0x14u)-f32(Q1);
        return (dz*V[2]+dy*V[1]+dx*V[0])/(V[2]*V[2]+V[1]*V[1]+V[0]*V[0]);
    }
    // 5056B0(row, table, count, out) (a manager method): within the row's segments, whether the
    // player's lateral place lies strictly inside the lane: the table's band at the segment
    // (+4 +- [62813C], its +0 to *out) or, without a table, the row's +10..+14 / +18..+1C bounds
    // interpolated along the row.
    std::uint32_t lane_5056b0(std::uint32_t row,std::uint32_t table,std::uint32_t count,std::uint32_t out){
        const std::uint32_t pc=u32(B+0x7660u);
        const std::int16_t seg=m.i16(pc+0x64u);
        if(seg<m.i16(row)||seg>=m.i16(row+2u))return 0u;
        const float t=lateral_place(pc,Scratch+0x40u);
        float lo,hi;
        if(!table){
            const float n=float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)));
            const float at=float(std::int32_t(seg)-std::int32_t(m.i16(row)));
            lo=(f32(row+0x14u)-f32(row+0x10u))/n*at+f32(row+0x10u);
            hi=(f32(row+0x1cu)-f32(row+0x18u))/n*at+f32(row+0x18u);
        }else{
            std::int32_t i=std::int32_t(seg)-std::int32_t(m.i16(row));
            if(i>=std::int32_t(count))i=std::int32_t(count)-1;
            const std::uint32_t e=table+std::uint32_t(i)*8u;
            lo=f32(e+4u)-f32(0x62813cu);hi=f32(e+4u)+f32(0x62813cu);
            if(out)p32(out,u32(e));
        }
        return (t>lo&&hi>t)?1u:0u;
    }
    // ---- 5E5B34: the lane request (stay on the racing line). 50B760 (+4): +10 = +18 = +C = 0,
    // +14 = -1.
    void req_h_init_50b760(std::uint32_t o){p32(o+0x10u,0u);p32(o+0x14u,0xffffffffu);p32(o+0x18u,0u);p32(o+0xcu,0u);}
    // 50BAD0(table): +C = the table's length (entries of 8 while +4 > [5B4394]).
    void req_h_count_50bad0(std::uint32_t o,std::uint32_t t){
        p32(o+0xcu,0u);
        const float k=f32(0x5b4394u);
        if(!(f32(t+4u)>k))return;
        do p32(o+0xcu,u32(o+0xcu)+1u);while(f32(t+u32(o+0xcu)*8u+4u)>k);
    }
    // 50BB30(row) (records with +78 = 1, the line recorder): in phase 4 each new segment (up to 300)
    // records the player's speed and lateral place at 856948 (+10 points, +14 the last segment);
    // from phase 7 the line is dumped once (50B780, +18).
    void req_h_record_50bb30(std::uint32_t o,std::uint32_t row){
        const std::uint32_t ph=u32(row+8u);
        if(ph==4u){
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            const std::int32_t d=std::int32_t(m.i16(pc+0x64u))-std::int32_t(m.i16(row));
            if(d>=0&&d<0x12c&&std::int32_t(u32(o+0x14u))<d)
                do{
                    p32(0x856948u+u32(o+0x10u)*8u,u32(pc+0x1f8u));
                    pf(0x85694cu+u32(o+0x10u)*8u,lateral_place(pc,Scratch+0x40u));
                    p32(o+0x10u,u32(o+0x10u)+1u);p32(o+0x14u,u32(o+0x14u)+1u);
                }while(std::int32_t(u32(o+0x14u))<d);
            p32(o+0x14u,std::uint32_t(d));
            return;
        }
        if(std::int32_t(ph)>=7&&!u32(o+0x18u)){req_h_dump_50b780(o);p32(o+0x18u,1u);}
    }
    // 50BCB0 (+C): the base control (the recorder for +78 = 1). Phase 1: init; a fixed line: row +C
    // = 7, its length (50BAD0) and the manager's +39FC = the line. 4: on the line (5056B0) restarts
    // the record's clock +70 on each change of +74; on it the gap +28 gains [6ADDC4] / ((row end -
    // start) * [6280F0]) per second (row +C = 5), off it row +C = 7. 5: +39FC = 0, the grade-6 bonus.
    void req_h_control_50bcb0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        if(u32(rec+0x78u)==1u)req_h_record_50bb30(o,row);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            if(u32(rec+0x78u))return;
            p32(row+0xcu,7u);
            req_h_count_50bad0(o,u32(rec+0x7cu));
            p32(u32(o+4u)+0x39fcu,u32(rec+0x7cu));
        }else if(ph==4u){
            const std::uint32_t L=Scratch+0x80u;pf(L,0.0f);
            const bool on=call(0x5056b0u,{row,u32(rec+0x7cu),u32(o+0xcu),L},u32(o+4u))!=0u;
            if(on!=(u32(rec+0x74u)!=0u)){p32(rec+0x74u,on?1u:0u);pf(rec+0x70u,0.0f);}
            pf(rec+0x70u,f32(rec+0x70u)+dt);
            if(u32(rec+0x74u)){
                const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
                pf(row+0x28u,k*dt+f32(row+0x28u));
                p32(row+0xcu,5u);
            }else p32(row+0xcu,7u);
        }else if(ph==5u){
            p32(u32(o+4u)+0x39fcu,0u);
            if(u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e5a30u);
        }
    }
    // ---- 5E5D64: the sign request (7 sub-kinds by the record's +4). Two lists of 50 signs of 0x2C:
    // A at +C and B at +8A4 (+0..+14 six values, +18 armed, +1C / +1D bytes, +20 list, +24 the
    // value count, +26 / +28 segments, +2A width); +113C the B segments; +1204 a frame counter.
    std::uint32_t sign_a(std::uint32_t o,std::uint32_t k){return o+0xcu+k*0x2cu;}
    std::uint32_t sign_b(std::uint32_t o,std::uint32_t k){return o+0x8a4u+k*0x2cu;}
    std::int32_t rand_mod(std::int32_t d){return std::int32_t(call(0x580f40u,{}))%d;}
    // 50BFD0(n, lane) (the player's lane): on a 44F0F0 road, the lane from 479A70 (the player's
    // position in the 44BED0(0) frame, 40A840) or else 44DDC0; then whether the player's lateral
    // place (lateral_place on that lane) lies in [lane / n, (lane + 1) / n]; not: voice 0xD4.
    std::uint32_t sign_lane_50bfd0(std::uint32_t o,std::uint32_t n,std::uint32_t lane){
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        const std::uint32_t road=u32(u32(u32(0x7d3188u)+0x14u));
        std::uint32_t at=0xffffffffu;
        if(call(0x44f0f0u,{road,m.u16(pc+0x64u)})){
            const std::uint32_t L=Scratch+0x80u;
            call(0x409f90u,{call(0x44bed0u,{0u})});
            call(0x40a840u,{L,pc+0x14u});
            call(0x40a010u,{});
            if(!call(0x479a70u,{L,pc+0x5cu,0u,3u}))
                at=call(0x44ddc0u,{u32(u32(u32(0x7d3188u)+0x14u)),m.u16(u32(u32(o+4u)+0x7660u)+0x64u)});
        }
        const float t=lateral_place(pc,Scratch+0x40u,at);
        const float w=f32(0x62806cu)/float(std::int32_t(n));
        if(t>float(std::int32_t(lane))*w&&float(std::int32_t(lane)+1)*w>t)return 1u;
        call(0x424940u,{0xd4u});
        return 0u;
    }
    // A sign scored (sub-kinds 0 / 1): the gap +28 gains [6ADDC4] * [6281DC] / the B count, the
    // manager's +7590 = 1, effect 428320(0x2C0002, 5, 3).
    void sign_scored(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        pf(row+0x28u,f32(0x6addc4u)*f32(0x6281dcu)/float(std::int32_t(m.i16(rec+0x72u)))+f32(row+0x28u));
        p32(u32(o+4u)+0x7590u,1u);
        call(0x428320u,{0x2c0002u,5u,3u});
    }
    // 50C5C0(row) (sub-kind 0, phase 1): each A sign gets its count of random values (0..5); its B
    // twin has twice the count, one half (rand() % 2, in +1C) a copy of A's values (+1D the last
    // copied), the other half random values not equal to A's in the same place, redrawn while all
    // of them would match.
    void sign_init0_50c5c0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
            const std::uint32_t a=sign_a(o,k),b=sign_b(o,k);
            const std::uint32_t na=m.u8(a+0x24u);
            p8(b+0x24u,na*2u);
            for(std::uint32_t i=0;i<m.u8(a+0x24u);++i)p32(a+i*4u,std::uint32_t(rand_mod(6)));
            std::uint32_t same=0u;
            const std::int32_t half=std::int32_t(call(0x580f40u,{}))%2;
            p8(b+0x1cu,std::uint32_t(half));
            std::uint32_t copy=a,cmp=a;
            for(std::int32_t i=0;i<std::int32_t(m.u8(b+0x24u));++i){
                const std::int32_t n=m.u8(a+0x24u);
                if(i>=n*half&&i<(half+1)*n){p8(b+0x1du,m.u8(copy));p32(b+std::uint32_t(i)*4u,u32(copy));copy+=4u;continue;}
                std::int32_t v=rand_mod(6);p32(b+std::uint32_t(i)*4u,std::uint32_t(v));
                if(v==std::int32_t(u32(cmp)))++same;
                while(same==m.u8(a+0x24u)){
                    --same;
                    v=rand_mod(6);p32(b+std::uint32_t(i)*4u,std::uint32_t(v));
                    if(v==std::int32_t(u32(cmp)))++same;
                }
                cmp+=4u;
            }
        }
    }
    // 50C720(row) (sub-kind 0, phase 4): an armed B sign reached scores when the player is in its
    // lane (50BFD0(B count / A count, +1C)), then disarms.
    void sign_frame0_50c720(std::uint32_t o,std::uint32_t row){
        if(u32(row+8u)!=4u)return;
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u),rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            if(!u32(b+0x18u)||m.i16(pc+0x64u)<m.i16(b+0x26u))continue;
            const std::uint32_t q=std::uint32_t(std::int32_t(m.u8(b+0x24u))/std::int32_t(m.u8(sign_a(o,k)+0x24u)));
            if(sign_lane_50bfd0(o,q,m.u8(b+0x1cu)))sign_scored(o,row);
            p32(b+0x18u,0u);
        }
    }
    // 50C800(row) (sub-kind 1, phase 1): each B sign: a random group (rand() % 2: 0 -> values from
    // 0..[5E5C00), 1 -> 9 + 0..[5E5C04)), a random place +1C holding the answer +1D, the other
    // places distinct values of the other group differing from the answer; A copies B.
    void sign_init1_50c800(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            const std::int32_t h=std::int32_t(call(0x580f40u,{}))%2;
            const std::uint32_t other=h==0?1u:0u;
            p8(b+0x1cu,std::uint32_t(rand_mod(m.u8(b+0x24u))));
            std::int32_t ans=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(0x5e5c00u+std::uint32_t(h)*4u));
            p8(b+0x1du,std::uint32_t(ans));
            if(h==1)p8(b+0x1du,std::uint32_t(ans+9));
            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i){
                if(i==m.u8(b+0x1cu)){p32(b+i*4u,m.u8(b+0x1du));continue;}
                for(;;){
                    std::int32_t v=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(0x5e5c00u+other*4u));
                    p32(b+i*4u,std::uint32_t(v));
                    if(other==1u){v+=9;p32(b+i*4u,std::uint32_t(v));}
                    if(std::uint32_t(v)==m.u8(b+0x1du))continue;
                    bool dup=false;
                    for(std::uint32_t j=0;j<i;++j)if(std::uint32_t(v)==u32(b+j*4u)){dup=true;break;}
                    if(!dup)break;
                }
            }
        }
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
            const std::uint32_t a=sign_a(o,k),b=sign_b(o,k);
            p8(a+0x24u,m.u8(b+0x24u));
            for(std::uint32_t i=0;i<m.u8(a+0x24u);++i)p32(a+i*4u,u32(b+i*4u));
        }
    }
    // 50C9B0(row) (sub-kind 1, phase 4): an armed B sign reached scores in lane +1C of +24 lanes; an
    // armed A sign within 20 segments of its start disarms with 4FE990.
    void sign_frame1_50c9b0(std::uint32_t o,std::uint32_t row){
        if(u32(row+8u)!=4u)return;
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u),rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            if(!u32(b+0x18u)||m.i16(pc+0x64u)<m.i16(b+0x26u))continue;
            if(sign_lane_50bfd0(o,m.u8(b+0x24u),m.u8(b+0x1cu)))sign_scored(o,row);
            p32(b+0x18u,0u);
        }
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
            const std::uint32_t a=sign_a(o,k);
            if(!u32(a+0x18u)||m.i16(pc+0x64u)<std::int32_t(m.i16(a+0x26u))-0x14)continue;
            p32(a+0x18u,0u);
            call(0x4fe990u,{},u32(o+4u));
        }
    }
    // 40F180(out, a, ka, b, kb) on guest vectors: out = a*ka + b*kb with the original's x87 order
    // (x: both products extended; y: b's stored as a float first; z: both stored first).
    void lerp_40f180(std::uint32_t out,std::uint32_t a,float ka,std::uint32_t b,float kb){
        const X87 a0=X87(ka)*X87(f32(a)),a1=X87(ka)*X87(f32(a+4u));
        const float a2=driving::x87_float(X87(ka)*X87(f32(a+8u)));
        const X87 b0=X87(kb)*X87(f32(b));
        const float b1=driving::x87_float(X87(kb)*X87(f32(b+4u))),b2=driving::x87_float(X87(kb)*X87(f32(b+8u)));
        pf(out,driving::x87_float(b0+a0));
        pf(out+4u,driving::x87_float(X87(b1)+a1));
        pf(out+8u,driving::x87_float(X87(b2)+X87(a2)));
    }
    // 40EEB0 / 40EFF0 / 40EFA0 / 40F050 / 40EF10 on guest vectors.
    void gnorm(std::uint32_t v){float x[3]{f32(v),f32(v+4u),f32(v+8u)};vnorm(x);for(std::uint32_t i=0;i<3u;++i)pf(v+i*4u,x[i]);}
    void gcross_40eff0(std::uint32_t out,std::uint32_t a,std::uint32_t b){
        auto F=[&](std::uint32_t at){return X87(f32(at));};
        const float c0=driving::x87_float(F(b+8u)*F(a+4u)-F(a+8u)*F(b+4u));
        const float c1=driving::x87_float(F(a+8u)*F(b)-F(b+8u)*F(a));
        const float c2=driving::x87_float(F(a)*F(b+4u)-F(b)*F(a+4u));
        pf(out,c0);pf(out+4u,c1);pf(out+8u,c2);
    }
    void gsub(std::uint32_t out,std::uint32_t a,std::uint32_t b){float v[3];vsub_40efa0(v,a,b);for(std::uint32_t i=0;i<3u;++i)pf(out+i*4u,v[i]);}
    void gscale(std::uint32_t out,std::uint32_t in,float k){float v[3]{f32(in),f32(in+4u),f32(in+8u)};vscale_40f050(v,k);for(std::uint32_t i=0;i<3u;++i)pf(out+i*4u,v[i]);}
    void gadd(std::uint32_t a,std::uint32_t b){float v[3]{f32(b),f32(b+4u),f32(b+8u)};vadd_40ef10(a,v);}
    // 50BF30 (+4): both sign lists cleared (values -1, armed, list 0 / 1, segment -1), the frame 0.
    void sign_init_50bf30(std::uint32_t o){
        p32(o+0x1204u,0u);
        for(std::uint32_t list=0;list<2u;++list)
            for(std::uint32_t k=0;k<50u;++k){
                const std::uint32_t e=list?sign_b(o,k):sign_a(o,k);
                p32(e+0x20u,list);
                for(std::uint32_t i=0;i<6u;++i)p32(e+i*4u,0xffffffffu);
                p32(e+0x18u,1u);p8(e+0x24u,0u);p8(e+0x1cu,0u);p8(e+0x1du,0u);
                m.put16(e+0x26u,0xffffu);m.put16(e+0x28u,0u);p8(e+0x2au,0u);
            }
    }
    // A record sign (+20: list A 0 / B 1) placed at a segment: count +24, segment +26 / +28, width 1.
    void sign_insert(std::uint32_t o,std::uint32_t rec,std::uint32_t d,std::uint16_t seg){
        const std::uint32_t list=u32(d+0x20u);
        if(list>1u)return;
        const std::uint32_t cnt=rec+(list?0x72u:0x70u);
        const std::uint32_t k=std::uint32_t(m.i16(cnt));
        const std::uint32_t e=list?sign_b(o,k):sign_a(o,k);
        p32(e+0x20u,list);p8(e+0x24u,m.u8(d+0x24u));m.put16(e+0x26u,seg);m.put16(e+0x28u,seg);p8(e+0x2au,1u);
        m.put16(cnt,std::uint16_t(m.u16(cnt)+1u));
    }
    // 50E140(row): the record's signs (+7C, 0x2C each up to segment -1; from the row's first
    // segment when +80) spread over their width (+2A > 1: evenly from +26 to +28) into the lists;
    // +113C = the B segments (+74 their count, at least 1), each B sign's cones placed (50D600(sign, 1)).
    void sign_place_50e140(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        if(!rec)return;
        const std::int32_t base=u32(rec+0x80u)?std::int32_t(m.i16(row)):0;
        for(std::uint32_t f:{0x70u,0x72u,0x76u,0x74u})m.put16(rec+f,0u);
        if(u32(rec+0x7cu))
            for(std::uint32_t off=0;u32(rec+0x7cu);off+=0x2cu){
                const std::uint32_t d=u32(rec+0x7cu)+off;
                if(m.u16(d+0x26u)==0xffffu)break;
                const std::uint32_t n=m.u8(d+0x2au);
                if(n>1u&&m.i16(d+0x28u)>m.i16(d+0x26u)){
                    const float step=float(std::int32_t(m.i16(d+0x28u))-std::int32_t(m.i16(d+0x26u)))/float(std::int32_t(n)-1);
                    for(std::int32_t j=0;j<std::int32_t(m.u8(d+0x2au));++j)
                        sign_insert(o,rec,d,std::uint16_t(std::int32_t(m.i16(d+0x26u))+cvtt(float(j)*step)+base));
                }else sign_insert(o,rec,d,std::uint16_t(std::int32_t(m.i16(d+0x26u))+base));
            }
        for(std::uint32_t i=0;;){
            p32(o+0x113cu+std::uint32_t(m.i16(rec+0x74u))*4u,std::uint32_t(std::int32_t(m.i16(sign_b(o,i)+0x26u))));
            ++i;
            m.put16(rec+0x74u,std::uint16_t(m.u16(rec+0x74u)+1u));
            if(!(std::int32_t(i)<m.i16(rec+0x72u)))break;
        }
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x74u);++k)sign_cones_50d600(o,sign_b(o,k),1u);
    }
    // 50D600(sign, count): the cones across the sign's lanes (count rows centred on its segment;
    // two passes on a 44F0F0 road): for each lane boundary the course point (520C30) moved 0.6
    // along its direction, oriented by the road quad there (43E570, the corner midpoints' axes,
    // 449640) and given to the first free object of slots 32..281 (4F03E0: +18 = 6, +1C = 2,
    // +20 = 1, +24 = 20, position and angles; 4F0D70(slot, 0)).
    void sign_cones_50d600(std::uint32_t o,std::uint32_t sign,std::uint32_t count){
        (void)o;
        FrameGuard fg(0x180u);const std::uint32_t S=fg.at;
        const std::uint32_t road=u32(u32(u32(0x7d3188u)+0x14u));
        const std::uint32_t r=call(0x44f0f0u,{road,m.u16(sign+0x26u)});
        const std::int32_t passes=r?2:1;
        for(std::int32_t p=0;p<passes;++p)
            for(std::int32_t j=0;j<std::int32_t(count);++j){
                std::int32_t seg=m.i16(sign+0x26u);
                if(std::int32_t(count)>1)seg=seg-std::int32_t(count)/2+j;
                const float w=f32(0x62806cu)/float(std::int32_t(m.u8(sign+0x24u)));
                for(std::int32_t i=0;i<std::int32_t(m.u8(sign+0x24u))+1;++i){
                    const std::uint32_t T=S+0x24u;
                    p32(T+0xcu,0u);p32(T+4u,std::uint32_t(seg));
                    float x=float(i)*w;
                    if(r){
                        if(p==0)x*=f32(0x628064u);
                        else{x=(x+f32(0x62806cu))*f32(0x628064u);if(i==0)x+=f32(0x628204u);}
                    }
                    pf(T,x);
                    call(0x520c30u,{S+0x60u,S+0xc4u},T);
                    gscale(S+0x88u,S+0xc4u,from_bits(0x3f19999au));gadd(S+0x60u,S+0x88u);
                    p32(S+0x78u,0u);p32(S+0x7cu,0u);m.put16(S+0x80u,m.u16(T+4u));
                    call(0x43e570u,{S+0x118u,S+0x78u,0xffffffffu});
                    lerp_40f180(S+0x94u,S+0x13cu,0.5f,S+0x154u,0.5f);
                    lerp_40f180(S+0xa0u,S+0x148u,0.5f,S+0x160u,0.5f);
                    lerp_40f180(S+0xacu,S+0x13cu,0.5f,S+0x148u,0.5f);
                    lerp_40f180(S+0xb8u,S+0x154u,0.5f,S+0x160u,0.5f);
                    gsub(S+0x3cu,S+0xa0u,S+0x94u);gsub(S+0x54u,S+0xb8u,S+0xacu);
                    gnorm(S+0x3cu);gnorm(S+0x54u);
                    gcross_40eff0(S+0x48u,S+0x54u,S+0x3cu);
                    for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0xd0u+q,u32(S+0x3cu+q));p32(S+0xe0u+q,u32(S+0x48u+q));p32(S+0xf0u+q,u32(S+0x54u+q));}
                    call(0x449640u,{S+0x6cu,S+0xd0u});
                    for(std::uint32_t s=0;s<0xfau;++s){
                        if(m.u8(0x79fb68u+s)&3u)continue;
                        const std::uint32_t obj=call(0x4f03e0u,{0u});
                        if(!obj)continue;
                        const std::uint32_t e=obj+s*40u;
                        p32(e+0x24u,0x14u);p32(e+0x1cu,2u);p32(e+0x18u,6u);p32(e+0x20u,1u);
                        for(std::uint32_t q=0;q<12u;q+=4u){p32(e+q,u32(S+0x60u+q));p32(e+0xcu+q,u32(S+0x6cu+q));}
                        call(0x4f0d70u,{s,0u});
                        break;
                    }
                }
            }
    }
    // 50DBE0(row, sign, groups): a sign's boards within 50 segments ahead: in each of its count /
    // groups places (one pass, two on a 44F0F0 road) and group, the board's lateral place (eased
    // by [62813C] off the centre, clamped to 0..1), the course point (520BD0) pushed along the
    // camera's view axis ([79F574] +140 / +150 / +160, 40EF00) by [5E5CA8 + (groups - 1) * 12 +
    // group * 4], raised by [6281EC] (a sine bob by +1204 for list B or sub-kinds 0 / 1 / 3 / 4) and
    // [5E5CCC + ...]; drawn by sub-kind: sprites 4295D0 of tables 5E5C08 / 5E5C38 / 5E5C8C / 5E5C20,
    // or numbers 50C1A0 (sizes [6282A4], [6281EC] out of -9..99, 3.0, 3.5).
    void sign_draw_50dbe0(std::uint32_t o,std::uint32_t row,std::uint32_t sign,std::uint32_t groups){
        FrameGuard fg(0xa0u);const std::uint32_t S=fg.at;
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        const std::int32_t c=m.i16(pc+0x64u),sseg=m.i16(sign+0x26u);
        if(sseg<c-2||sseg>=c+0x32)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t r=call(0x44f0f0u,{u32(u32(u32(0x7d3188u)+0x14u)),(pc&0xffff0000u)|m.u16(sign+0x26u)});
        const std::int32_t passes=r?2:1;
        p32(S+0x80u,0u);p32(S+0x84u,0u);
        (void)callf(0x4fb280u,{std::uint32_t(sseg),0u,S+0x6cu,0u});
        {const std::uint32_t cam=u32(0x79f574u);p32(S+0x54u,u32(cam+0x140u));p32(S+0x58u,u32(cam+0x150u));p32(S+0x5cu,u32(cam+0x160u));}
        call(0x40ef00u,{S+0x54u});
        const std::int32_t g_n=std::int32_t(m.u8(sign+0x24u))/std::int32_t(groups);
        const float w=f32(0x62806cu)/float(g_n);
        auto ok=[](std::int32_t v){return v>=-9&&(v<0?-v:v)<=0x63;};
        for(std::int32_t p=0;p<passes;++p)
            for(std::int32_t g=0;g<std::int32_t(m.u8(sign+0x24u))/std::int32_t(groups);++g){
                const float x0=float(g)*w+w*f32(0x628064u);
                for(std::int32_t j=0;j<std::int32_t(groups);++j){
                    const std::int32_t v=std::int32_t(u32(sign+std::uint32_t(g*std::int32_t(groups)+j)*4u));
                    const std::uint32_t tab=(groups*3u)*4u-0xcu+std::uint32_t(j)*4u;
                    const float half=f32(0x628064u);
                    float xt=x0;
                    if(half>x0)xt=x0-w*f32(0x62813cu);
                    else if(x0>half)xt=w*f32(0x62813cu)+x0;
                    if(0.0f>xt)xt=0.0f;else if(xt>f32(0x62806cu))xt=f32(0x62806cu);
                    p32(S+0x7cu,std::uint32_t(sseg));
                    if(r){if(p!=0)xt+=f32(0x62806cu);xt*=half;}
                    pf(S+0x78u,xt);
                    call(0x520bd0u,{S+0x48u,0u},S+0x78u);
                    gscale(S+0x60u,S+0x54u,f32(0x5e5ca8u+tab));gadd(S+0x48u,S+0x60u);
                    const std::uint32_t kind=u32(sign+0x20u),sub=u32(rec+4u);
                    pf(S+0x4cu,f32(S+0x4cu)+f32(0x6281ecu));
                    if(kind==1u||sub==4u||sub==0u||sub==1u||sub==3u)
                        pf(S+0x4cu,driving::x87_float(driving::x87_sin(X87(std::int32_t(u32(o+0x1204u)))*X87(f32(0x5a91bcu))*X87(f32(0x6280c8u)))+X87(f32(S+0x4cu))));
                    pf(S+0x4cu,f32(0x5e5cccu+tab)+f32(S+0x4cu));
                    const std::uint32_t num=kind==1u?std::uint32_t(g+1):0u;
                    const std::uint32_t P=S+0x48u,V=S+0x54u;
                    auto sprite=[&](std::uint32_t table,std::uint32_t scale,std::uint32_t flag){
                        call(0x4295d0u,{u32(table+std::uint32_t(v)*4u),P,0xffffffffu,0u,scale,0u,0u,flag,0x3e4ccccdu});};
                    auto number=[&](std::uint32_t size,std::uint32_t flag){call(0x50c1a0u,{P,V,num,std::uint32_t(v),0u,size,flag,0u},o);};
                    const std::int32_t vj=std::int32_t(u32(sign+std::uint32_t(j)*4u)),vm=std::int32_t(u32(sign+(groups+std::uint32_t(j))*4u));
                    std::uint32_t big=u32(0x6282a4u);
                    switch(sub){
                    case 0:sprite(0x5e5c08u,0x3fc00000u,1u);break;
                    case 1:sprite(0x5e5c38u,0x3fc00000u,1u);break;
                    case 2:if(kind==1u)sprite(0x5e5c8cu,0x3fc00000u,kind);break;
                    case 3:   // (out of range: the size is the [6281EC] still in xmm2)
                        if(kind!=0u&&v>=0){
                            if(kind==1u&&!(ok(vj)&&ok(vm)))big=u32(0x6281ecu);
                            number(big,0u);break;
                        }
                        if(kind==0u)pf(S+0x4cu,f32(S+0x4cu)+f32(0x6282a4u));
                        if(kind==1u&&!(ok(vj)&&ok(vm)))big=u32(0x6281ecu);
                        number(big,1u);break;
                    case 4:
                        if(kind==0u){if(v<5)sprite(0x5e5c20u,0x3fa66666u,1u);}
                        else number(0x40600000u,0u);
                        break;
                    case 5:
                        if(kind!=1u)break;
                        if(vj>0x63||vm>0x63)big=u32(0x6281ecu);
                        number(big,0u);break;
                    case 6:if(kind==1u)number(0x40400000u,0u);break;
                    default:break;
                    }
                }
            }
    }
    // 50E460 / 50E4E0 / 50E9A0(row) (+14 by sub-kind): the boards drawn: 0: A and B signs grouped
    // by A's counts (B with A's count byte, as the original); 1..4: both lists one group each; 5 / 6:
    // the B signs only.
    void sign_draw0_50e460(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k)sign_draw_50dbe0(o,row,sign_a(o,k),m.u8(sign_a(o,k)+0x24u));
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k)sign_draw_50dbe0(o,row,sign_b(o,k),m.u8(sign_b(o,k)-0x874u));
    }
    void sign_draw1_50e4e0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k)sign_draw_50dbe0(o,row,sign_a(o,k),1u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k)sign_draw_50dbe0(o,row,sign_b(o,k),1u);
    }
    void sign_draw5_50e9a0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k)sign_draw_50dbe0(o,row,sign_b(o,k),1u);
    }
    // 50ECC0 (+14): the boards of the current sub-kind.
    void sign_display_50ecc0(std::uint32_t o){
        const std::uint32_t row=req_row(o);if(!row)return;
        switch(u32(u32(row+0x58u)+4u)){
        case 0:sign_draw0_50e460(o,row);break;
        case 1:case 2:case 3:case 4:sign_draw1_50e4e0(o,row);break;
        case 5:case 6:sign_draw5_50e9a0(o,row);break;
        default:break;
        }
    }
    // 50DB50 (+10): the road markers at the B segments (505CA0(segment, 45AFA0(), 5, 1.5, 2.5)).
    void sign_markers_50db50(std::uint32_t o){
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t j=0;std::int32_t(j)<m.i16(rec+0x74u);++j){
            const std::uint32_t seg=u32(o+0x113cu+j*4u);
            call(0x505ca0u,{seg,call(0x45afa0u,{}),0x40a00000u,0x3fc00000u,0x40200000u},u32(o+4u));
        }
    }
    // 50CAC0(row) (sub-kind 2, phase 1): each B sign: a random place +1C for the answer +1D (the
    // record's byte +8, or rand() % 7 when negative; A's single value), the other places distinct
    // other values of 0..6.
    void sign_init2_50cac0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k),a=sign_a(o,k);
            p8(b+0x1cu,std::uint32_t(rand_mod(m.u8(b+0x24u))));
            const std::int8_t want=std::int8_t(m.u8(u32(row+0x58u)+8u));
            if(want<0)p8(b+0x1du,std::uint32_t(rand_mod(7)));else p8(b+0x1du,std::uint8_t(want));
            p32(a,m.u8(b+0x1du));p8(a+0x24u,1u);
            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i){
                if(i==m.u8(b+0x1cu)){p32(b+i*4u,m.u8(b+0x1du));continue;}
                for(;;){
                    const std::int32_t v=rand_mod(7);p32(b+i*4u,std::uint32_t(v));
                    if(std::uint32_t(v)==m.u8(b+0x1du))continue;
                    bool dup=false;
                    for(std::uint32_t q=0;q<i;++q)if(std::uint32_t(v)==u32(b+q*4u)){dup=true;break;}
                    if(!dup)break;
                }
            }
        }
    }
    // The B signs reached while armed: scored in the player's lane (50BFD0(+24, +1C)); count: the
    // record's +76 counts them (sub-kinds 2 / 4).
    void sign_frame_b(std::uint32_t o,std::uint32_t row,bool count){
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u),rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            if(!u32(b+0x18u)||m.i16(pc+0x64u)<m.i16(b+0x26u))continue;
            if(sign_lane_50bfd0(o,m.u8(b+0x24u),m.u8(b+0x1cu)))sign_scored(o,row);
            p32(b+0x18u,0u);
            if(count)m.put16(rec+0x76u,std::uint16_t(m.u16(rec+0x76u)+1u));
        }
    }
    // 50CC20(row) (sub-kind 2, phase 4): an armed A sign reached speaks its value (45BD30([5E5D48 +
    // value * 4], 60, 11)) and disarms with 4FE990; then the B signs (counted).
    void sign_frame2_50cc20(std::uint32_t o,std::uint32_t row){
        if(u32(row+8u)!=4u)return;
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u),rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
            const std::uint32_t a=sign_a(o,k);
            if(!u32(a+0x18u)||m.i16(pc+0x64u)<m.i16(a+0x26u))continue;
            call(0x45bd30u,{u32(0x5e5d48u+u32(a)*4u),0x3cu,0xbu});
            p32(a+0x18u,0u);
            call(0x4fe990u,{},u32(o+4u));
        }
        sign_frame_b(o,row,true);
    }
    // 50CD40(row) (sub-kind 3, phase 1): the A signs become single numbers (by their old count t:
    // mostly 1..[6B3AD8 + t*8), else [6B3AD4 + t*8].. ; t 1: negated 1 in 5, t 2: 1 in 4); each B
    // sign's answer place +1C holds the sum of the A numbers since the previous B sign (+1D its low
    // byte), the other places distinct values within +-5 of it.
    void sign_init3_50cd40(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
            const std::uint32_t a=sign_a(o,k);
            const std::uint32_t t=m.u8(a+0x24u);
            p8(a+0x24u,1u);
            bool range=true;
            if(t){
                const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
                if(!(f32(0x628064u)>x)){
                    const std::int32_t v=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(0x6b3ad8u+t*8u));
                    p32(a,std::uint32_t(v));if(v==0)p32(a,1u);
                    range=false;
                }
            }
            if(range){
                const std::int32_t lo=std::int32_t(u32(0x6b3ad4u+t*8u)),hi=std::int32_t(u32(0x6b3ad8u+t*8u));
                const std::int32_t v=std::int32_t(call(0x580f40u,{}))%(hi-lo);
                p32(a,std::uint32_t(v));p32(a,std::uint32_t(lo+v));
            }
            if(t==1u){if(rand_mod(5)==0)p32(a,std::uint32_t(-std::int32_t(u32(a))));}
            else if(t==2u){if(std::int32_t(call(0x580f40u,{}))%4==0)p32(a,std::uint32_t(-std::int32_t(u32(a))));}
        }
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            const std::int32_t pos=rand_mod(m.u8(b+0x24u));
            p8(b+0x1cu,std::uint32_t(pos));
            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i)p32(b+i*4u,0u);
            for(std::uint32_t q=0;std::int32_t(q)<m.i16(rec+0x70u);++q){
                const std::int16_t s=m.i16(sign_a(o,q)+0x26u);
                if(k>0u&&!(s>m.i16(sign_b(o,k-1u)+0x26u)))continue;
                if(!(s<m.i16(b+0x26u)))continue;
                const std::uint32_t at=b+std::uint32_t(pos)*4u;
                p32(at,u32(at)+u32(sign_a(o,q)));
            }
            const std::uint32_t ans=b+std::uint32_t(pos)*4u;
            p8(b+0x1du,m.u8(ans));
            for(std::int32_t i=0;i<std::int32_t(m.u8(b+0x24u));++i){
                if(i==pos)continue;
                for(;;){
                    const std::int32_t v=rand_mod(10)+std::int32_t(u32(ans))-5;
                    p32(b+std::uint32_t(i)*4u,std::uint32_t(v));
                    bool same=v==std::int32_t(u32(ans));
                    for(std::int32_t q=0;q<i;++q)if(v==std::int32_t(u32(b+std::uint32_t(q)*4u)))same=true;
                    if(!same)break;
                }
            }
        }
    }
    // 50CF90 / 50D070(row) (sub-kinds 3 / 4, phase 4): the B signs (4: counted).
    void sign_frame3_50cf90(std::uint32_t o,std::uint32_t row){if(u32(row+8u)==4u)sign_frame_b(o,row,false);}
    void sign_frame4_50d070(std::uint32_t o,std::uint32_t row){if(u32(row+8u)==4u)sign_frame_b(o,row,true);}
    // 50E560(row) (sub-kind 4, phase 1): a shuffled shape order (+184C: the counted shape, then
    // +1850.. the rest, +78 of them), the A signs' shapes drawn (mostly the counted one, else another
    // or 5 for none) until one counts; each B sign's answer is how many A shapes since the previous
    // B sign are the counted one, its other places distinct positive values within -4..+3 of it;
    // the counted shape shown (4FE6C0([5E5C20 + shape], 0, 0.5, 1, 0)).
    void sign_init4_50e560(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t P=o+0x184cu;
        for(std::uint32_t i=0;i<5u;++i)p32(P+i*4u,i);
        {const std::int32_t i=rand_mod(5);const std::uint32_t t=u32(P+std::uint32_t(i)*4u);p32(P+std::uint32_t(i)*4u,u32(P));p32(P,t);}
        for(std::uint32_t q=1u;q<m.u16(rec+0x78u);++q){
            const std::int32_t i=std::int32_t(call(0x580f40u,{}))%4;
            const std::uint32_t a=P+q*4u,b=P+4u+std::uint32_t(i)*4u;
            const std::uint32_t t=u32(b);p32(b,u32(a));p32(a,t);
        }
        for(std::uint32_t counted=0;!counted;){
            if(m.i16(rec+0x70u)<=0)throw std::logic_error("50E560: no A sign to count (the original loops forever)");
            for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x70u);++k){
                const std::uint32_t a=sign_a(o,k);
                for(std::uint32_t i=0;i<m.u8(a+0x24u);++i){
                    const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
                    if(f32(0x5b0058u)>x){p32(a+i*4u,u32(P));++counted;}
                    else if(x>f32(0x62821cu)&&m.u16(rec+0x78u)>1u)
                        p32(a+i*4u,u32(P+4u+std::uint32_t(std::int32_t(call(0x580f40u,{}))%(std::int32_t(m.u16(rec+0x78u))-1))*4u));
                    else p32(a+i*4u,5u);
                }
            }
        }
        for(std::uint32_t k=0;std::int32_t(k)<m.i16(rec+0x72u);++k){
            const std::uint32_t b=sign_b(o,k);
            const std::int32_t pos=rand_mod(m.u8(b+0x24u));
            p8(b+0x1cu,std::uint32_t(pos));p8(b+0x1du,m.u8(P));
            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i)p32(b+i*4u,0u);
            for(std::uint32_t q=0;std::int32_t(q)<m.i16(rec+0x70u);++q){
                const std::uint32_t a=sign_a(o,q);
                for(std::uint32_t i=0;i<m.u8(a+0x24u);++i){
                    const std::int16_t s=m.i16(a+0x26u);
                    if(k>0u&&!(s>m.i16(sign_b(o,k-1u)+0x26u)))continue;
                    if(!(s<m.i16(b+0x26u)))continue;
                    if(u32(a+i*4u)==u32(P)){const std::uint32_t at=b+std::uint32_t(pos)*4u;p32(at,u32(at)+1u);}
                }
            }
            const std::uint32_t ans=b+std::uint32_t(pos)*4u;
            for(std::int32_t i=0;i<std::int32_t(m.u8(b+0x24u));++i){
                if(i==pos)continue;
                for(;;){
                    const std::int32_t v=std::int32_t(call(0x580f40u,{}))%8+std::int32_t(u32(ans))-4;
                    p32(b+std::uint32_t(i)*4u,std::uint32_t(v));
                    if(v!=std::int32_t(u32(ans))&&v>0)break;
                }
            }
        }
        const std::uint32_t shown=sign_b(o,std::uint32_t(m.i16(rec+0x76u)))+0x1du;
        call(0x4fe6c0u,{u32(0x5e5c20u+m.u8(shown)*4u),0u,0x3f000000u,1u,0u},u32(o+4u));
    }
    // 50D150(row) (sub-kind 5, phase 1): the 10 balloon resources (+1208) reset (465790), the spawn
    // timer +1848 = 0, the first B sign's answer 0 at a random place, its values 0.
    void sign_init5_50d150(std::uint32_t o){
        for(std::uint32_t r=0;r<10u;++r)call(0x465790u,{},o+0x1208u+r*0xa0u);
        const std::uint32_t b=sign_b(o,0u);
        p32(o+0x1848u,0u);
        const std::int32_t pos=rand_mod(m.u8(b+0x24u));
        p8(b+0x1du,0u);p8(b+0x1cu,std::uint32_t(pos));
        for(std::uint32_t i=0;i<m.u8(b+0x24u);++i)p32(b+i*4u,0u);
    }
    // 50D1C0(row) (sub-kind 5): row +4 = 3: 4FE920, manager +164 = 1. Phase 5: the balloons released,
    // 4FE980, +164 = 0. Before 5, while the player is between the first A sign and 40 segments
    // before the first B segment: the timer (counting down while the count +1D < 200) releases a
    // balloon in every free resource (sprite 0x46005A, scale 1 + rand % 10 * [62813C]; timer 30 +
    // rand % 40), the count + 1 with new decoys within -4..+3, voices 0x188 and [5E5D98 + 44FE40 %
    // 3]; the balloons tick (4659F0). Phase 4: the B signs scored.
    void sign_frame5_50d1c0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t b=sign_b(o,0u);
        if(u32(row+4u)==3u){call(0x4fe920u,{},u32(o+4u));p32(u32(o+4u)+0x164u,1u);}
        else{
            const std::int32_t ph=std::int32_t(u32(row+8u));
            if(ph==5){
                for(std::uint32_t r=0;r<10u;++r)call(0x465250u,{},o+0x1208u+r*0xa0u);
                call(0x4fe980u,{},u32(o+4u));p32(u32(o+4u)+0x164u,0u);
            }else if(ph<5){
                const std::int32_t seg=m.i16(u32(u32(o+4u)+0x7660u)+0x64u);
                if(seg>=m.i16(o+0x32u)&&seg<std::int32_t(u32(o+0x113cu))-0x28){
                    if(m.u8(b+0x1du)<0xc8u)p32(o+0x1848u,u32(o+0x1848u)-1u);
                    if(std::int32_t(u32(o+0x1848u))<=0)
                        for(std::uint32_t r=0;r<10u;++r){
                            const std::uint32_t res=o+0x1208u+r*0xa0u;
                            if(u32(res+8u)!=0xffffffffu)continue;
                            const std::int32_t q=rand_mod(10);
                            const float scale=driving::x87_float(X87(q)*X87(f32(0x62813cu))+X87(f32(0x62806cu)));
                            std::uint32_t sb;std::memcpy(&sb,&scale,4);
                            call(0x465860u,{0x46005au,0xffffffffu,0xffffffffu,9u,3u,0u,0xc2480000u,0x3f0ccccdu,0x3f0ccccdu,sb,0u},res);
                            call(0x465970u,{},res);
                            p32(o+0x1848u,std::uint32_t(rand_mod(0x28)+0x1e));
                            const std::uint32_t at=b+std::uint32_t(m.u8(b+0x1cu))*4u;
                            p32(at,u32(at)+1u);
                            p8(b+0x1du,m.u8(at));
                            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i){
                                if(i==m.u8(b+0x1cu))continue;
                                for(;;){
                                    const std::int32_t v=std::int32_t(call(0x580f40u,{}))%8+std::int32_t(m.u8(b+0x1du))-4;
                                    p32(b+i*4u,std::uint32_t(v));
                                    if(v>0&&v!=std::int32_t(m.u8(b+0x1du)))break;
                                }
                            }
                            call(0x424940u,{0x188u});
                            call(0x424940u,{u32(0x5e5d98u+std::uint32_t(std::int32_t(call(0x44fe40u,{}))%3)*4u)});
                        }
                }
                for(std::uint32_t r=0;r<10u;++r)call(0x4659f0u,{},o+0x1208u+r*0xa0u);
            }
        }
        if(u32(row+8u)==4u)sign_frame_b(o,row,false);
    }
    // 50DA00(table, pick): the record's 100 course marks (0x14 each up to a negative +8 / +A) get
    // their kind +B: mostly pick, else one of two alternates by rand() parity (pick 3: 4 / 5,
    // 4: 3 / 5, 5: 4 / 3; others: the original's uninitialised locals, here 0).
    void sign_marks_50da00(std::uint32_t table,std::uint32_t pick){
        std::uint32_t alt1=0u,alt2=0u;
        if(pick==3u){alt1=4u;alt2=5u;}else if(pick==4u){alt1=3u;alt2=5u;}else if(pick==5u){alt1=4u;alt2=3u;}
        for(std::uint32_t i=0;i<100u;++i){
            const std::uint32_t e=table+i*0x14u;
            if(m.i16(e+8u)<0||std::int8_t(m.u8(e+0xau))<0)break;
            const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
            if(f32(0x628064u)>x)p8(e+0xbu,pick);
            else p8(e+0xbu,(call(0x580f40u,{})&1u)?alt1:alt2);
        }
    }
    // 50E870(row) (sub-kind 6, phase 1): the record's target +78 = its byte +8 and the reached count
    // +7A = 0; the first B sign's values -1 with a random place; the course marks (50DA00(+5C, +78 +
    // 3)); the rival car spawned (4F0030, speeds +64 or 260, 4EF870, 4FC460(+66 or 20), manager
    // +19C / +7644 = 1).
    void sign_init6_50e870(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u),b=sign_b(o,0u);
        const std::int32_t pos=rand_mod(m.u8(b+0x24u));
        m.put16(rec+0x78u,std::uint16_t(std::int16_t(std::int8_t(m.u8(rec+8u)))));
        m.put16(rec+0x7au,0u);
        p8(b+0x1du,0u);p8(b+0x1cu,std::uint32_t(pos));
        for(std::uint32_t i=0;i<m.u8(b+0x24u);++i)p32(b+i*4u,0xffffffffu);
        if(u32(rec+0x5cu))sign_marks_50da00(u32(rec+0x5cu),std::uint32_t(m.u16(rec+0x78u))+3u);
        const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
        for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
        for(std::uint32_t i=0;i<7u;++i){
            const std::uint16_t v=m.u16(rec+0x64u);
            m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0x104u):v);
            m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
        }
        call(0x4ef870u,{rec+0x10u});
        p32(u32(o+4u)+0x19cu,1u);
        const std::uint16_t w=m.u16(rec+0x66u);
        call(0x4fc460u,{w==0xffffu?0x14u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
        p32(u32(o+4u)+0x7644u,1u);
    }
    // 50D4B0(row) (sub-kind 6, phase 4): the first B sign's answer follows the record's reached
    // count +7A (new decoys within -1..+1, positive and different); the B signs scored.
    void sign_frame6_50d4b0(std::uint32_t o,std::uint32_t row){
        if(u32(row+8u)!=4u)return;
        const std::uint32_t rec=u32(row+0x58u),b=sign_b(o,0u);
        const std::uint32_t at=b+std::uint32_t(m.u8(b+0x1cu))*4u;
        if(u32(at)!=m.u16(rec+0x7au)){
            p32(at,m.u16(rec+0x7au));
            p8(b+0x1du,m.u8(b+std::uint32_t(m.u8(b+0x1cu))*4u));
            for(std::uint32_t i=0;i<m.u8(b+0x24u);++i){
                if(i==m.u8(b+0x1cu))continue;
                for(;;){
                    const std::int32_t v=rand_mod(3)+std::int32_t(m.u8(b+0x1du))-1;
                    p32(b+i*4u,std::uint32_t(v));
                    if(v>0&&v!=std::int32_t(m.u8(b+0x1du)))break;
                }
            }
        }
        sign_frame_b(o,row,false);
    }
    // 50E9F0 (+C): the base control. Phase 1: init, the signs placed (50E140), the sub-kind's
    // setup. Phases 4..6: a shared frame counter (8572A8, seeded by rand(), 8572AC the voice
    // index, flags 8572B0) speaks every 600 frames (sub-kinds 0 / 1: [5E5DBC + n & 1]; 2: [5E5DB0 +
    // n % 3]; 3..6: [5E5DA4 + n % 3]) after the sub-kind's frame. Phase 7: +19C = 0, 4EF870(0).
    // Phases 2..6 run the bob frame +1204 (0..30).
    void sign_control_50e9f0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        const std::uint32_t sub=u32(u32(row+0x58u)+4u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            sign_place_50e140(o,row);
            switch(sub){
            case 0:sign_init0_50c5c0(o,row);break;
            case 1:sign_init1_50c800(o,row);break;
            case 2:sign_init2_50cac0(o,row);break;
            case 3:sign_init3_50cd40(o,row);break;
            case 4:sign_init4_50e560(o,row);break;
            case 5:sign_init5_50d150(o);break;
            case 6:sign_init6_50e870(o,row);break;
            default:break;
            }
        }else if(std::int32_t(ph)>=4&&std::int32_t(ph)<7){
            if(!(m.u8(0x8572b0u)&1u)){p32(0x8572b0u,u32(0x8572b0u)|1u);p32(0x8572acu,call(0x580f40u,{}));}
            std::uint32_t n;
            if(!(m.u8(0x8572b0u)&2u)){p32(0x8572b0u,u32(0x8572b0u)|2u);n=call(0x580f40u,{});}
            else n=u32(0x8572a8u);
            ++n;p32(0x8572a8u,n);
            const bool tick=n%0x258u==0u;
            auto speak=[&](std::uint32_t table,std::uint32_t mod){
                if(!tick)return;
                const std::uint32_t v=u32(0x8572acu)+1u;p32(0x8572acu,v);
                call(0x45bd30u,{u32(table+(mod==2u?(v&1u):v%3u)*4u),0x3cu,0u});
            };
            switch(sub){
            case 0:sign_frame0_50c720(o,row);speak(0x5e5dbcu,2u);break;
            case 1:sign_frame1_50c9b0(o,row);speak(0x5e5dbcu,2u);break;
            case 2:sign_frame2_50cc20(o,row);speak(0x5e5db0u,3u);break;
            case 3:sign_frame3_50cf90(o,row);speak(0x5e5da4u,3u);break;
            case 4:sign_frame4_50d070(o,row);speak(0x5e5da4u,3u);break;
            case 5:sign_frame5_50d1c0(o,row);speak(0x5e5da4u,3u);break;
            case 6:sign_frame6_50d4b0(o,row);speak(0x5e5da4u,3u);break;
            default:break;
            }
        }else if(ph==5u){
            call(0x45bcc0u,{});   // unreachable (5 is in 4..6 above), kept as the original
        }else if(ph==7u){
            p32(u32(o+4u)+0x19cu,0u);
            call(0x4ef870u,{0u});
        }
        const std::int32_t ph2=std::int32_t(u32(row+8u));
        if(ph2>=2&&ph2<7){const std::uint32_t t=u32(o+0x1204u)+1u;p32(o+0x1204u,std::int32_t(t)>0x1e?0u:t);}
    }
    // 5219B0(src, base): a special car registered (up to 250): its record at 85B358 + n * 0x2C gets
    // src +0, the segment src +4 (+ base when src +8), kind src +10, slot -1, src +18, +C = 0.
    void special_add_5219b0(std::uint32_t src,std::uint32_t base){
        const std::uint32_t n=u32(0x85b350u);
        if(std::int32_t(n)>=0xfa)return;
        const std::uint32_t R=0x85b358u+n*0x2cu;
        p32(R+0x10u,u32(src+0x10u));p32(R+0x18u,u32(src+0x18u));p32(R+0x14u,0xffffffffu);
        p32(R+4u,u32(src+4u));
        if(u32(src+8u))p32(R+4u,u32(R+4u)+base);
        p32(R,u32(src));p32(R+0xcu,0u);
        p32(0x85b350u,n+1u);
    }
    // ---- 5E5DC4: the chase request (catch the kind-8 car). 50EDB0 (+4): +10 = 0.
    void req_j_init_50edb0(std::uint32_t o){p32(o+0x10u,0u);}
    // 50EDD0(row): only the record's first special car (+74) registered from the row's first segment.
    void req_j_specials_50edd0(std::uint32_t o,std::uint32_t row){
        (void)o;
        p32(0x85b350u,0u);
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t i=0;u32(rec+0x74u);++i){
            const std::uint32_t e=u32(rec+0x74u)+i*0x2cu;
            if(u32(e+4u)==0xffffffffu)break;
            if(i==0u)special_add_5219b0(e,std::uint32_t(std::int32_t(m.i16(row))));
        }
    }
    // 50EE60(row) (+20): each kind-8 special car not yet caught (+400): once the player is 5
    // segments past it and before the row's middle less 10, a second one is registered (once, +10)
    // at the middle with the first record's kind / slot / +14; while the row runs (phase < 5) a car
    // reached (+3FC 8, voice [5E5DF0 + 44FE40 % 7]) gives [6280C0] to the gap +28 when passed (+3F8)
    // or else its progress since the last segment * +C; in phase 4 a car past the row's end gives
    // its progress; either way (and from phase 5) it is caught (+400 = 1, +3F0 = 840). Then 521AE0.
    void req_j_chase_50ee60(std::uint32_t o,std::uint32_t row){
        FrameGuard fg(0x30u);const std::uint32_t L=fg.at;
        p32(L+0x18u,u32(0x62806cu));
        for(std::uint32_t f:{0xcu,0x10u,0x1cu,0x20u,0x28u})p32(L+f,0u);
        p32(L+0x14u,0xffffffffu);pf(L+0x24u,0.0f);
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu;
            const std::int32_t slot=std::int32_t(u32(e+0x10u));
            if(slot<0||u32(e+0xcu)!=8u)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!car||u32(car+0x400u))continue;
            if(!u32(o+0x10u)){
                const std::int32_t at=std::int32_t(call(0x43f370u,{car+0x40u})&0xffffu);
                const std::int32_t seg=m.i16(u32(u32(o+4u)+0x7660u)+0x64u);
                const std::int32_t lo=m.i16(row),mid=(std::int32_t(m.i16(row+2u))-lo)/2+lo;
                if(seg>at+5&&seg<mid-10){
                    p32(L+4u,std::uint32_t(mid));p32(L+0x10u,u32(0x85b368u));
                    p32(L+0x18u,u32(0x85b370u));p32(L+0x14u,u32(0x85b36cu));
                    p32(L+8u,0u);pf(L,f32(0x628064u));p32(L+0xcu,0u);
                    special_add_5219b0(L,0u);
                    p32(o+0x10u,1u);
                }
            }
            const std::int32_t ph=std::int32_t(u32(row+8u));
            bool caught=ph>=5;
            if(!caught){
                if(u32(car+0x3fcu)==8u){
                    call(0x424940u,{u32(0x5e5df0u+std::uint32_t(std::int32_t(call(0x44fe40u,{}))%7)*4u)});
                    const std::uint32_t at=call(0x43f370u,{car+0x40u})&0xffffu;
                    if(u32(car+0x3f8u))pf(row+0x28u,f32(row+0x28u)+f32(0x6280c0u));
                    else{pf(row+0x28u,float(std::int32_t(at-u32(e)))*f32(o+0xcu)+f32(row+0x28u));p32(e,at);}
                    continue;
                }
                if(ph!=4)continue;
                const std::uint32_t at=call(0x43f370u,{car+0x40u})&0xffffu;
                if(u32(car+0x400u)||!(std::int32_t(at)>m.i16(row+2u)))continue;
                pf(row+0x28u,float(std::int32_t(at-u32(e)))*f32(o+0xcu)+f32(row+0x28u));p32(e,at);
                caught=true;
            }
            p32(car+0x400u,1u);p32(car+0x3f0u,0x348u);
        }
        req_specials_521ae0(o);
    }
    // 50F080 (+C): the base control. Phase 1: init, the specials and gates registered, +C =
    // [6ADDC4] / ((row end - start) * [628084]); 2 / 3 / 4 / 5: vtable +20; 5: a grade-6 row scores
    // 4FF610(+5C, +60) * [6280F4] into +34.
    void req_j_control_50f080(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            p32(0x85b350u,0u);
            req_j_specials_50edd0(o,row);req_gates_init_50ee20(o,row);
            pf(o+0xcu,f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x628084u)));
        }else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){call(u32(u32(o)+0x20u),{row},o);return;}
        if(ph2!=5u)return;
        call(u32(u32(o)+0x20u),{row},o);
        if(u32(row+0x24u)==6u)
            p32(row+0x34u,u32(row+0x34u)+std::uint32_t(driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x6280f4u)))));
    }
    // 5212D0(marks): the course marks' count (0x14 each up to a negative +8 or +A, at most 100).
    std::uint32_t marks_count_5212d0(std::uint32_t t){
        std::uint32_t n=0;
        for(;n<100u;++n){const std::uint32_t e=t+n*0x14u;if(m.i16(e+8u)<0||std::int8_t(m.u8(e+0xau))<0)break;}
        return n;
    }
    // ---- 5E5E68: the sum request (bump numbered cars to reach the target). 50F1A0: the course
    // marks (+5C, their count in +C) become numbered cars (+C = 3): mostly a positive number of
    // table 6B48D0 (by the record's level +74, 6B48C0 the counts), else a negative one of 6B4848
    // (6B483C), the negatives summed; the target +70 then sums a random choice of the numbers
    // (negatives below [5B0058], positives below [5C403C]) until it reaches the negative sum / 8,
    // at most 10 tries.
    void req_k_numbers_50f1a0(std::uint32_t o){
        const std::uint32_t rec=u32(u32(u32(o+4u)+0x80u)+0x58u);
        const std::uint32_t t=u32(rec+0x5cu);
        if(!t)return;
        p32(o+0xcu,marks_count_5212d0(t));
        std::int32_t sum=0;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(o+0xcu));++i){
            const std::uint32_t e=u32(rec+0x5cu)+i*0x14u;
            p8(e+0xcu,3u);
            const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
            const std::uint32_t lv=m.u8(rec+0x74u);
            if(f32(0x5b0068u)>x){
                const std::int32_t r=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(0x6b48c0u+lv*4u));
                p32(e+0x10u,u32(0x6b48d0u+std::uint32_t(r+std::int32_t(lv)*10)*4u));
            }else{
                const std::int32_t r=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(0x6b483cu+lv*4u));
                p32(e+0x10u,u32(0x6b4848u+std::uint32_t(r+std::int32_t(lv)*10)*4u));
                sum+=std::int32_t(u32(u32(rec+0x5cu)+i*0x14u+0x10u));
            }
        }
        const std::int32_t target=sum/8;
        for(std::uint32_t tries=0;;){
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(o+0xcu));++i){
                const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
                const std::int32_t v=std::int32_t(u32(u32(rec+0x5cu)+i*0x14u+0x10u));
                if(v<=0){if(f32(0x5b0058u)>x)m.put16(rec+0x70u,std::uint16_t(m.u16(rec+0x70u)+std::uint16_t(v)));}
                else if(f32(0x5c403cu)>x)m.put16(rec+0x70u,std::uint16_t(m.u16(rec+0x70u)+std::uint16_t(v)));
            }
            ++tries;
            if(m.i16(rec+0x70u)>=target||tries>=10u)break;
        }
    }
    // 50F320(P, V, value, lift, size, sign, minus): a number drawn at P facing the camera V:
    // its digits (sprites [5E5E40 + d * 4], negative [5E5E18 + d * 4]) side by side by size *
    // [5B43EC], centred; a leading sign sprite (0x460019 '+' / 0x46000E '-') when sign, or a minus
    // raised by [5C4020] when minus.
    void req_k_number_50f320(std::uint32_t P,std::uint32_t V,std::uint32_t value,std::uint32_t lift,std::uint32_t size,std::uint32_t sign,std::uint32_t minus){
        FrameGuard fg(0x40u);const std::uint32_t S=fg.at;
        const float w=from_bits(size)*f32(0x5b43ecu);
        std::int32_t a=std::int32_t(value);if(a<0)a=-a;
        std::int32_t d[3]{};std::int32_t n;
        if(a>=100){d[0]=a/100;d[1]=(a%100)/10;d[2]=a-(d[0]*10+d[1])*10;n=3;}
        else if(a>=10){d[0]=a/10;d[1]=a-d[0]*10;n=2;}
        else{d[0]=a;n=1;}
        float half=float(n)*w;
        if(sign)half+=w;
        half*=f32(0x628064u);
        std::int32_t lead=0;
        const std::uint32_t Q=S+0x18u,W=S+0x30u;
        if(minus){
            lead=1;gscale(W,V,half);gsub(Q,P,W);
            const float y=from_bits(lift)+f32(0x5c4020u);std::uint32_t yb;std::memcpy(&yb,&y,4);
            call(0x4295d0u,{0x460019u,Q,0xffffffffu,0u,size,0u,yb,1u,0u});
        }else if(sign){
            lead=1;gscale(W,V,half);gsub(Q,P,W);
            call(0x4295d0u,{std::int32_t(value)<0?0x46000eu:0x460019u,Q,0xffffffffu,0u,size,0u,lift,1u,0u});
        }
        for(std::int32_t i=0;i<n;++i){
            gscale(W,V,float(i+lead)*w-half);
            float s[3];for(std::uint32_t q=0;q<3u;++q)s[q]=driving::x87_float(X87(f32(P+q*4u))+X87(f32(W+q*4u)));
            for(std::uint32_t q=0;q<3u;++q)pf(Q+q*4u,s[q]);
            const std::uint32_t id=std::int32_t(value)<0?u32(0x5e5e18u+std::uint32_t(d[i])*4u):u32(0x5e5e40u+std::uint32_t(d[i])*4u);
            call(0x4295d0u,{id,Q,0xffffffffu,0u,size,0u,lift,1u,0u});
        }
    }
    // 50F590 (+C): the base control. Phase 1: the target reset, the numbers (50F1A0), manager
    // +7644 = 1, the rival car (4F0030, speeds +64 or 100, 4EF870, +19C = 1, 4FC460(+66 or 0)) and
    // the target shown (4FE6C0(+70, 0, 0.25, 1, 2)); 3: 4FE900(0). 4: each numbered car (slots
    // 9..31, +D14 3) the player hits (4AA370, the box radius [6282A4] or [6280C0] for |+D18| >= 10)
    // adds its number to the total +72 (a total below 0 is 0): closer to the target -> manager +7590,
    // further (or clipped) -> +758C; the gap +28 = (target - distance) / target * [6ADDC4] *
    // [5E5E94]; the car leaves (4401D0) and the total is shown (4FE900); a car passed leaves.
    // 5: +19C = 0, 4EF870(0), a grade-6 row scores 30 (no hits +4C / +54) + 4FF610 * [5B4354].
    void req_k_control_50f590(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            m.put16(rec+0x70u,0u);m.put16(rec+0x72u,0u);
            req_k_numbers_50f1a0(o);
            p32(u32(o+4u)+0x7644u,1u);
            const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
            for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
            for(std::uint32_t i=0;i<7u;++i){
                const std::uint16_t v=m.u16(rec+0x64u);
                m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0x64u):v);
                m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
            }
            call(0x4ef870u,{rec+0x10u});
            p32(u32(o+4u)+0x19cu,1u);
            const std::uint16_t w=m.u16(rec+0x66u);
            call(0x4fc460u,{w==0xffffu?0u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            call(0x4fe6c0u,{std::uint32_t(std::int32_t(m.i16(rec+0x70u))),0u,0x3e800000u,1u,2u},u32(o+4u));
        }else if(ph==3u)call(0x4fe900u,{0u},u32(o+4u));
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){
            for(std::uint32_t s=9u;s<32u;++s){
                if((m.u8(0x79fb48u+s)&3u)!=2u)continue;
                const std::uint32_t car=u32(0x799b38u+s*0x3cu);
                bool hit=false;
                if(u32(car+0xd14u)==3u){
                    const std::uint32_t L=Scratch;
                    for(std::uint32_t q=0;q<12u;q+=4u)p32(L+0x40u+q,u32(car+0x14u+q));
                    const std::int32_t c=std::int32_t(u32(car+0xd18u));
                    pf(L+0x90u,(c<0?-c:c)>=10?f32(0x6280c0u):f32(0x6282a4u));
                    p32(L+0x78u,0u);p32(L+0x64u,0x570024u);
                    hit=!(u32(car+0xc5cu)&1u)&&call(0x4aa370u,{L});
                }
                if(!hit){
                    if(m.i16(car+0x64u)<m.i16(u32(u32(o+4u)+0x7660u)+0x64u))call(0x4401d0u,{s});
                    continue;
                }
                const std::int16_t old=m.i16(rec+0x72u);
                const std::int32_t d0=std::abs(std::int32_t(m.i16(rec+0x70u))-old);
                bool clipped=false;
                const std::int16_t sum=std::int16_t(std::uint16_t(m.u16(car+0xd18u)+std::uint16_t(old)));
                m.put16(rec+0x72u,std::uint16_t(sum));
                if(sum<0){clipped=true;m.put16(rec+0x72u,0u);}
                std::int32_t d1=std::abs(std::int32_t(m.i16(rec+0x70u))-std::int32_t(m.i16(rec+0x72u)));
                if(d1<d0)p32(u32(o+4u)+0x7590u,1u);
                else if(d1>d0||clipped)p32(u32(o+4u)+0x758cu,1u);
                const std::int32_t tgt=m.i16(rec+0x70u);
                if(d1>tgt)d1=tgt;
                pf(row+0x28u,(float(tgt)-float(d1))/float(tgt)*f32(0x6addc4u)*f32(0x5e5e94u));
                call(0x4401d0u,{s});
                call(0x4fe900u,{std::uint32_t(std::int32_t(m.i16(rec+0x72u)))},u32(o+4u));
            }
            return;
        }
        if(ph2!=5u)return;
        p32(u32(o+4u)+0x19cu,0u);
        call(0x4ef870u,{0u});
        if(u32(row+0x24u)!=6u)return;
        std::int32_t b=(!u32(row+0x4cu)&&!u32(row+0x54u))?0x1e:0;
        b+=driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x5b4354u)));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // 50F910 (+14): in phases 2..5 and 7 the numbered cars (slots 31..9 placed, +D14 3, not held
    // (+C5C bit 0 without +B64 bit 0), not off (+4 bit 0), +B6C clear, +2C8 = [619A34], within 50
    // segments ahead) show their number (50F320 at +14 raised by [5B005C], size 2, with its sign).
    void req_k_display_50f910(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u)||u32(rec)!=u32(o+8u))return;
        const std::uint32_t ph=u32(row+8u);
        if(ph!=4u&&ph!=7u&&ph!=3u&&ph!=2u&&ph!=5u)return;
        FrameGuard fg(0x20u);const std::uint32_t P=fg.at,V=fg.at+0xcu;
        {const std::uint32_t cam=u32(0x79f574u);p32(V,u32(cam+0x140u));p32(V+4u,u32(cam+0x150u));p32(V+8u,u32(cam+0x160u));}
        const std::uint32_t player=u32(0x799d18u);
        call(0x40ef00u,{V});
        for(std::uint32_t s=0x17u;s>0u;--s){
            if((m.u8(0x79fb50u+s)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+(s+8u)*0x3cu);
            const std::uint32_t held=u32(car+0xc5cu)&1u;
            if(held&&(m.u8(car+0xb64u)&1u))continue;
            if((m.u8(car+4u)&1u)||u32(car+0xd14u)!=3u||m.u8(car+0xb6cu))continue;
            if(!(f32(car+0x2c8u)==f32(0x619a34u)))continue;
            if(std::int32_t(m.i16(car+0x64u))-std::int32_t(m.i16(player+0x64u))>=0x32)continue;
            p32(P,u32(car+0x14u));pf(P+4u,f32(car+0x18u)+f32(0x5b005cu));p32(P+8u,u32(car+0x1cu));
            req_k_number_50f320(P,V,u32(car+0xd18u),0u,0x40000000u,1u,0u);
        }
    }
    // ---- 5E5F28: the colour request (bump the cars of the section's colour). 50FAF0 (+4): +1E = 0.
    void req_l_init_50faf0(std::uint32_t o){p8(o+0x1eu,0u);}
    // The colour's entry of the 5E5E98 / 5E5EE0 tables: colour c of the set +40 (3 per set).
    std::uint32_t colour_index(std::uint32_t o,std::uint32_t c){return c+u32(o+0x40u)*3u;}
    // 50FD40: the +3C colour sprites' sizes (429780(sprite, +20 + i * 4, +2C + i * 4)).
    void req_l_sizes_50fd40(std::uint32_t o){
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(o+0x3cu));++i)
            call(0x429780u,{u32(0x5e5e98u+colour_index(o,i)*4u),o+0x20u+i*4u,o+0x2cu+i*4u});
    }
    // 50FD80(row): the record's colours (+78 of them, at most 3, distinct random of +3C at +8C), the
    // sections' colours +80 (+9A of them, at most 3), their start segments +7A (the row split
    // evenly; -1 beyond), and the course marks (+5C, +C of them) reset to colour cars (+C = 2).
    void req_l_setup_50fd80(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        if(!u32(rec+0x5cu))return;
        if(m.u8(rec+0x78u)>3u)p8(rec+0x78u,3u);
        for(std::uint32_t i=0;i<m.u8(rec+0x78u);++i){
            p32(rec+0x8cu+i*4u,u32(o+0x3cu));
            for(;;){
                const std::int32_t v=std::int32_t(call(0x580f40u,{}))%std::int32_t(u32(o+0x3cu));
                bool dup=false;
                for(std::uint32_t j=0;j<i;++j)if(std::int32_t(u32(rec+0x8cu+j*4u))==v)dup=true;
                if(dup)continue;
                p32(rec+0x8cu+i*4u,std::uint32_t(v));break;
            }
        }
        if(m.u8(rec+0x9au)>3u)p8(rec+0x9au,3u);
        for(std::uint32_t i=0;i<m.u8(rec+0x9au);++i)p32(rec+0x80u+i*4u,u32(rec+0x8cu+i*4u));
        const std::int32_t span=(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))/std::int32_t(m.u8(rec+0x9au));
        p32(rec+0x7au,0xffffffffu);m.put16(rec+0x7eu,0xffffu);
        for(std::uint32_t i=0;i<m.u8(rec+0x9au);++i)m.put16(rec+0x7au+i*2u,std::uint16_t(span*std::int32_t(i)+m.u16(row)));
        const std::uint32_t n=marks_count_5212d0(u32(rec+0x5cu));
        p32(o+0xcu,n);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n);++i){
            const std::uint32_t e=u32(rec+0x5cu)+i*0x14u;
            p8(e+0xcu,2u);p32(e+0x10u,0u);p32(e,0u);
        }
    }
    // 50FEE0(section): the section's cars coloured: each free mark (+0 = 0) takes the section's
    // colour below [628084] (below [6282C4] right after one that did) or a random record colour;
    // the section is marked set (+10 + section * 4).
    void req_l_colour_50fee0(std::uint32_t o,std::uint32_t sec){
        const std::uint32_t rec=u32(u32(u32(o+4u)+0x80u)+0x58u);
        if(u32(rec+0x5cu)){
            std::uint32_t follow=0u;
            const std::uint32_t want=u32(rec+0x8cu+sec*4u);
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(o+0xcu));++i){
                const std::uint32_t e=u32(rec+0x5cu)+i*0x14u;
                if(u32(e))continue;
                const float x=float(std::int32_t(call(0x580f40u,{})&0x7fffu))*f32(0x628154u);
                if(follow?f32(0x6282c4u)>x:f32(0x628084u)>x)p32(e+0x10u,want);
                else p32(e+0x10u,u32(rec+0x8cu+std::uint32_t(std::int32_t(call(0x580f40u,{}))%std::int32_t(m.u8(rec+0x78u)))*4u));
                follow=u32(e+0x10u)==want?1u:0u;
            }
        }
        p32(o+0x10u+sec*4u,1u);
    }
    // 40F140(a, b): |a - b| (x87, the sum dz*dz + dx*dx + dy*dy).
    X87 dist_40f140(std::uint32_t a,std::uint32_t b){
        const X87 dx=X87(f32(a))-X87(f32(b)),dy=X87(f32(a+4u))-X87(f32(b+4u)),dz=X87(f32(a+8u))-X87(f32(b+8u));
        return driving::x87_sqrt(dz*dz+dx*dx+dy*dy);
    }
    // The colour voices: [table + (parity of the record's +8) * 12 + n * 2] (16-bit ids).
    std::uint32_t colour_voice(std::uint32_t table,std::uint32_t rec,std::uint32_t n){
        const std::int32_t par=std::int32_t(std::int8_t(m.u8(rec+8u)))%2;
        return m.u16(table+std::uint32_t(std::int32_t(n&0xffffu)+par*6)*2u);
    }
    // 510020 (+C): the base control and the 0..30 frame +1E. Phase 1: the colour set (+40 = the
    // record's +8, 3 colours), sizes, sections and marks, the first section coloured, manager
    // +7644, the rival car (speeds +64 or 110, 4FC460(+66 or 5)), the section's voice and banner.
    // 3: +194 = 1, the record's reward +74 = [6ADDC4] / its quota +98. 4: a car the player hits
    // (within [6280C0] segments and [6282A4] (40F140), or touched (+B6C without +2F4)) of the
    // section's colour (+D14 2, +D18) scores +74 into +28 (+7590, the hit count +79, a voice of
    // 5E5F70), another colour costs +74 / 2 from +2C (+758C, 5E5F58); either leaves (4401D0); a car
    // passed leaves (every 5th a voice 0x1C5). The next sections get coloured 135 segments ahead;
    // 15 ahead their banner shows, at their start they become current (+75F4, voice 5E5EE0).
    // 5: +19C = 0, 4EF870(0), a grade-6 row scores the hits past the quota +98 (up to +99:
    // fraction * [628100], beyond: (hits - +99 + 6) * 5) + 4FF610 * [5B4354].
    void req_l_control_510020(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u),mgr=u32(o+4u);
        {const std::uint32_t f=m.u8(o+0x1eu)+1u;p8(o+0x1eu,f>0x1eu?0u:f);}
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(o+0x40u,std::uint32_t(std::int32_t(std::int8_t(m.u8(rec+8u)))));
            p32(o+0x3cu,3u);p32(o+0x38u,0u);
            req_l_sizes_50fd40(o);
            p8(o+0x1cu,0u);p8(o+0x1du,0u);p8(rec+0x79u,0u);
            p32(o+0x10u,0u);p32(o+0x14u,0u);p32(o+0x18u,0u);
            req_l_setup_50fd80(o,row);
            req_l_colour_50fee0(o,m.u8(o+0x1cu));
            p32(u32(o+4u)+0x7644u,1u);
            const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
            for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
            for(std::uint32_t i=0;i<7u;++i){
                const std::uint16_t v=m.u16(rec+0x64u);
                m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0x6eu):v);
                m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
            }
            call(0x4ef870u,{rec+0x10u});
            p32(u32(o+4u)+0x19cu,1u);
            const std::uint16_t w=m.u16(rec+0x66u);
            call(0x4fc460u,{w==0xffffu?5u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            call(0x45bd30u,{u32(0x5e5ee0u+colour_index(o,u32(rec+0x80u+m.u8(o+0x1cu)*4u))*4u),0x3cu,0xbu});
            p8(o+0x1du,m.u8(o+0x1cu));
            call(0x4fe6c0u,{u32(0x5e5e98u+colour_index(o,u32(rec+0x80u+m.u8(o+0x1du)*4u))*4u),0u,0x3f000000u,1u,0u},u32(o+4u));
            return;
        }
        if(ph==3u){
            p32(mgr+0x194u,1u);
            pf(rec+0x74u,f32(0x6addc4u)/float(std::int32_t(m.u8(rec+0x98u))));
            return;
        }
        if(ph==4u){
            for(std::uint32_t s=9u;s<32u;++s){
                if((m.u8(0x79fb48u+s)&3u)!=2u)continue;
                const std::uint32_t car=u32(0x799b38u+s*0x3cu);
                const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
                bool near=false;
                if(f32(0x6280c0u)>float(std::int32_t(m.i16(pc+0x64u))-std::int32_t(m.i16(car+0x64u))))
                    near=X87(f32(0x6282a4u))>dist_40f140(car+0x14u,pc+0x14u);
                const bool touched=m.u8(car+0xb6cu)&&!u32(car+0x2f4u);
                if(!touched&&!near){
                    if(m.i16(car+0x64u)<m.i16(u32(u32(o+4u)+0x7660u)+0x64u)){
                        call(0x4401d0u,{s});
                        if(std::int32_t(u32(o+0x38u))>4){p32(o+0x38u,0u);call(0x45bd30u,{0x1c5u,0x3cu,9u});}
                        p32(o+0x38u,u32(o+0x38u)+1u);
                    }
                    continue;
                }
                const std::uint16_t w8=std::uint16_t(m.u16(0x8572b8u)+1u);m.put16(0x8572b8u,w8);
                std::uint32_t idx;
                if(std::int32_t(w8)%4!=0)idx=std::uint32_t((std::int32_t(m.u16(0x8572b4u))+std::int32_t(w8))%2);
                else{
                    const std::uint16_t v=std::uint16_t(std::int32_t(std::uint16_t(u32(0x8572b4u)+1u))%4);
                    m.put16(0x8572b4u,v);
                    idx=u32(0x8572b4u)+2u;
                }
                if(u32(car+0xd14u)==2u&&u32(car+0xd18u)==u32(rec+0x80u+m.u8(o+0x1cu)*4u)){
                    pf(row+0x28u,f32(rec+0x74u)+f32(row+0x28u));
                    p32(u32(o+4u)+0x7590u,1u);
                    p8(rec+0x79u,m.u8(rec+0x79u)+1u);
                    call(0x45bd30u,{colour_voice(0x5e5f70u,rec,idx),0x1eu,9u});
                    p32(o+0x38u,0u);
                    call(0x4401d0u,{s});
                }else{
                    pf(row+0x2cu,f32(rec+0x74u)*f32(0x628064u)+f32(row+0x2cu));
                    p32(u32(o+4u)+0x758cu,1u);
                    call(0x45bd30u,{colour_voice(0x5e5f58u,rec,idx),0x1eu,9u});
                    call(0x4401d0u,{s});
                }
            }
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(m.u8(rec+0x9au))-1;++i){
                if(u32(o+0x14u+i*4u))continue;
                const std::int32_t seg=m.i16(u32(u32(o+4u)+0x7660u)+0x64u);
                if(seg>std::int32_t(m.u16(rec+0x7cu+i*2u))-0x87)req_l_colour_50fee0(o,i+1u);
            }
            for(std::uint32_t i=0;i<m.u8(rec+0x9au);++i){
                const std::uint32_t mg=u32(o+4u);
                const std::int32_t seg=m.i16(u32(mg+0x7660u)+0x64u);
                if(seg>std::int32_t(m.u16(rec+0x7au+i*2u))-0xf&&std::int32_t(i)>std::int32_t(m.u8(o+0x1du))){
                    p8(o+0x1du,i);
                    call(0x4fe6c0u,{u32(0x5e5e98u+colour_index(o,u32(rec+0x80u+i*4u))*4u),0u,0x3f000000u,0u,0u},mg);
                }
                const std::uint32_t mg2=u32(o+4u);
                if(m.i16(u32(mg2+0x7660u)+0x64u)>std::int32_t(m.u16(rec+0x7au+i*2u))&&std::int32_t(i)>std::int32_t(m.u8(o+0x1cu))){
                    p8(o+0x1cu,i);
                    p32(mg2+0x75f4u,1u);
                    call(0x424940u,{u32(0x5e5ee0u+colour_index(o,u32(rec+0x80u+m.u8(o+0x1cu)*4u))*4u)});
                }
            }
            return;
        }
        if(ph!=5u)return;
        p32(mgr+0x19cu,0u);
        call(0x4ef870u,{0u});
        if(u32(row+0x24u)!=6u)return;
        std::int32_t b=0;
        const std::uint32_t c=m.u8(rec+0x79u),lo=m.u8(rec+0x98u),hi=m.u8(rec+0x99u);
        if(c>lo){
            if(c<hi)b=cvtt(float(std::int32_t(c-lo))/float(std::int32_t(hi-lo))*f32(0x628100u));
            else b=(std::int32_t(c)-std::int32_t(hi)+6)*5;
        }
        b+=driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x5b4354u)));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // 50FB00 (+14): in phases 2..5 and 7 the colour cars within 40 segments ahead (filtered as
    // 50F910, +D14 2) show their colour sprite above them (+14, y + [6280B0]), animated by +B66
    // (wrapping at the colour's frame count +2C): the section's colour pulses (scale sin(frame *
    // [5A91BC] * [5E5F54]) * [5B0068] + [5B43EC], bob sin(frame * [5A91BC] * [6280C8]) *
    // [5B005C]), the others bob by sin((30 - frame) ...) * [6282A0].
    void req_l_display_50fb00(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u)||u32(rec)!=u32(o+8u))return;
        const std::uint32_t ph=u32(row+8u);
        if(ph!=4u&&ph!=3u&&ph!=2u&&ph!=5u&&ph!=7u)return;
        const std::uint32_t want=u32(rec+0x80u+m.u8(o+0x1cu)*4u);
        const std::uint32_t player=u32(0x799d18u);
        FrameGuard fg(0x10u);const std::uint32_t P=fg.at;
        for(std::uint32_t s=0x17u;s>0u;--s){
            if((m.u8(0x79fb50u+s)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+(s+8u)*0x3cu);
            const std::uint32_t held=u32(car+0xc5cu)&1u;
            if(held&&(m.u8(car+0xb64u)&1u))continue;
            if((m.u8(car+4u)&1u)||m.u8(car+0xb6cu))continue;
            if(!(f32(car+0x2c8u)==f32(0x619a34u)))continue;
            if(std::int32_t(m.i16(car+0x64u))-std::int32_t(m.i16(player+0x64u))>=0x28)continue;
            if(u32(car+0xd14u)!=2u)continue;
            const std::uint32_t c=u32(car+0xd18u);
            p32(P,u32(car+0x14u));pf(P+4u,f32(car+0x18u)+f32(0x6280b0u));p32(P+8u,u32(car+0x1cu));
            float scale=f32(0x5b43ecu);
            X87 bob;
            if(c==want){
                const X87 t=X87(std::int32_t(m.u8(o+0x1eu)))*X87(f32(0x5a91bcu));
                scale=driving::x87_float(driving::x87_sin(X87(f32(0x5e5f54u))*t)*X87(f32(0x5b0068u))+X87(f32(0x5b43ecu)));
                bob=driving::x87_sin(t*X87(f32(0x6280c8u)))*X87(f32(0x5b005cu));
            }else{
                bob=driving::x87_sin(X87(30-std::int32_t(m.u8(o+0x1eu)))*X87(f32(0x5a91bcu))*X87(f32(0x6280c8u)))*X87(f32(0x6282a0u));
            }
            pf(P+4u,driving::x87_float(bob+X87(f32(P+4u))));
            std::uint32_t sb;std::memcpy(&sb,&scale,4);
            call(0x4295d0u,{u32(0x5e5e98u+colour_index(o,c)*4u),P,0xffffffffu,std::uint32_t(std::int32_t(m.i16(car+0xb66u))),sb,0u,0u,1u,0x3dcccccdu});
            m.put16(car+0xb66u,std::uint16_t(m.u16(car+0xb66u)+1u));
            if(std::int32_t(m.i16(car+0xb66u))>=std::int32_t(u32(o+0x2cu+c*4u)))m.put16(car+0xb66u,0u);
        }
    }
    // 521270(marks, kind) / 5212A0(marks, v): the course marks (up to a negative +8 / +A, at most
    // 100) get the kind +C (and +10 = 0) / the byte +B.
    void marks_kind_521270(std::uint32_t t,std::uint32_t kind){
        for(std::uint32_t i=0;i<100u;++i){const std::uint32_t e=t+i*0x14u;if(m.i16(e+8u)<0||std::int8_t(m.u8(e+0xau))<0)break;p8(e+0xcu,kind);p32(e+0x10u,0u);}
    }
    void marks_byte_5212a0(std::uint32_t t,std::uint32_t v){
        for(std::uint32_t i=0;i<100u;++i){const std::uint32_t e=t+i*0x14u;if(m.i16(e+8u)<0||std::int8_t(m.u8(e+0xau))<0)break;p8(e+0xbu,v);}
    }
    // 521350(type, n) (a manager method): a cheer voice: n (random from the 4AF500 clock % 5 when
    // negative) moved off the last one (85B32C), [5EA254 + n * 4] for types 1 / 2, else [5EA268];
    // played: 85B32C = n. Once: 85B330 = clock + 180.
    void cheer_521350(std::uint32_t type,std::uint32_t n){
        if(!(m.u8(0x85b334u)&1u)){
            p32(0x85b334u,u32(0x85b334u)|1u);
            p32(0x85b330u,std::uint32_t(driving::x87_ftol32(callf(0x4af500u,{}))+0xb4));
        }
        std::int32_t v=std::int32_t(n);
        if(v<0)v=std::int32_t(std::uint32_t(driving::x87_ftol32(callf(0x4af500u,{})))%5u);
        if(v==std::int32_t(u32(0x85b32cu))){++v;if(v>4)v=0;}
        const std::uint32_t id=(type==1u||type==2u)?u32(0x5ea254u+std::uint32_t(v)*4u):u32(0x5ea268u+std::uint32_t(v)*4u);
        if(call(0x45bd30u,{id,0x3cu,5u}))p32(0x85b32cu,std::uint32_t(v));
    }
    // ---- 5E5F88: the slipstream request (stay in a car's draft). 510630 (+C): the base control.
    // Phase 1: manager +7644 / +7658 = 1, the drafted car +7648 = none (0x19A), the marks' byte
    // (5212A0(+5C, 1)), +C = 0. 4: drafting (player +E68 > [628304], |+162| < 1500) restarts the
    // record's clock +70 on each change of +74 (losing it clears +7648); while drafting the gap +28
    // gains [6ADDC4] / ((row end - start) * +7C * [6281C0]) per second, +7648 = the player's +E74,
    // and by the player's speed (+1C4 * [5B0170] above 240 / 200 / 150: every 120 / 180 / 220
    // frames) a cheer (521350(type, -1), 1 in 4 a voice [5E5FB4 + n & 1]). The car left loses +4
    // bit 27; the drafted one gets bits 27 / 28 / 30 and loses 29. 5: the flags cleared, 4EF870(0),
    // a grade-6 row scores like 4FF610 with the denominator T6 / k - T6.
    void req_m_control_510630(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u),pc=u32(mgr+0x7660u);
        const float k=f32(rec+0x7cu)*f32(0x6281c0u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(mgr+0x7644u,1u);p32(u32(o+4u)+0x7648u,0x19au);p32(u32(o+4u)+0x7658u,1u);
            if(u32(rec+0x5cu))marks_byte_5212a0(u32(rec+0x5cu),1u);
            p32(u32(o+4u)+0x7658u,1u);p32(o+0xcu,0u);
            return;
        }
        if(ph==4u){
            const std::uint32_t old=u32(mgr+0x7648u);
            const std::int16_t lean=m.i16(pc+0x162u);
            const bool on=f32(pc+0xe68u)>f32(0x628304u)&&lean>std::int16_t(-0x5dc)&&lean<0x5dc;
            if(on){if(!u32(rec+0x74u)){pf(rec+0x70u,0.0f);p32(rec+0x74u,1u);}}
            else if(u32(rec+0x74u)){pf(rec+0x70u,0.0f);p32(rec+0x74u,0u);p32(u32(o+4u)+0x7648u,0x19au);}
            pf(rec+0x70u,dt+f32(rec+0x70u));
            const float kk=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*k);
            p32(o+0xcu,u32(o+0xcu)+1u);
            if(u32(rec+0x74u)){
                pf(row+0x28u,kk*dt+f32(row+0x28u));
                p32(u32(o+4u)+0x7648u,u32(u32(u32(o+4u)+0x7660u)+0xe74u));
                const std::uint32_t v=std::uint32_t(driving::x87_ftol32(X87(f32(u32(u32(o+4u)+0x7660u)+0x1c4u))*X87(f32(0x5b0170u))));
                const std::uint32_t c=u32(o+0xcu);
                const bool speak=(v>0xf0u&&c%0x78u==0u)||(v>0xc8u&&c%0xb4u==0u)||(v>0x96u&&c%0xdcu==0u);
                if(speak){
                    p32(o+0xcu,0u);
                    if(std::int32_t(call(0x580f40u,{}))%4!=0)cheer_521350(u32(o+8u),0xffffffffu);
                    else{
                        const std::uint16_t w=std::uint16_t(m.u16(0x8572bcu)+1u);m.put16(0x8572bcu,w);
                        call(0x45bd30u,{m.u16(0x5e5fb4u+(w&1u)*2u),0x3cu,9u});
                    }
                }
            }
            const std::uint32_t now=u32(u32(o+4u)+0x7648u);
            if(old!=0x19au&&old!=now&&(m.u8(0x79fb48u+old)&3u)){const std::uint32_t car=u32(0x799b38u+old*0x3cu);p32(car+4u,u32(car+4u)&0xf7ffffffu);}
            if(now!=0x19au&&(m.u8(0x79fb48u+now)&3u)){const std::uint32_t car=u32(0x799b38u+now*0x3cu);p32(car+4u,(u32(car+4u)&0xdfffffffu)|0x58000000u);}
            return;
        }
        if(ph!=5u)return;
        p32(mgr+0x7658u,0u);
        const std::uint32_t c=u32(u32(o+4u)+0x7648u);
        if(c!=0x19au&&(m.u8(0x79fb48u+c)&3u)){const std::uint32_t car=u32(0x799b38u+c*0x3cu);p32(car+4u,u32(car+4u)&0xf7ffffffu);}
        p32(u32(o+4u)+0x7658u,0u);
        call(0x4ef870u,{0u});
        p32(u32(o+4u)+0x7648u,0x19au);
        if(u32(row+0x24u)!=6u)return;
        const float t=f32(0x6addc4u);
        float x=(f32(row+0x28u)-f32(row+0x2cu)-t)/(t/k-t);
        if(x>f32(0x62806cu))x=f32(0x62806cu);
        const std::int32_t s=driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x5b4354u)));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(s-cvtt(x*f32(0x628284u))));
    }
    // ---- 5E5FB8: the bump request (bump the cars; sub-kinds by the record's +4). 510B80(row):
    // the placed cars of slots 9..31 with +D14 5 count up their +D18.
    void req_n_count_510b80(std::uint32_t){
        for(std::uint32_t s=1u;s<0x18u;++s){
            if((m.u8(0x79fb50u+s)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+(s+8u)*0x3cu);
            if(u32(car+0xd14u)==5u)p32(car+0xd18u,u32(car+0xd18u)+1u);
        }
    }
    // 510A10 (+14): sub-kind 1 in phase 4: the targets near the player (slots 9..31 placed, not off,
    // +B6C clear, +2C8 = [619A34], within 10 segments) show sprite 0x2C00E5 at their +14, frame
    // +B66 (held at +18 - 1), shrinking past frame 25 ([5B006C] - (frame - 25) * [5B0068]).
    void req_n_display_510a10(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u)||u32(rec)!=u32(o+8u))return;
        if(u32(row+8u)!=4u||u32(rec+4u)!=1u)return;
        const std::uint32_t player=u32(0x799d18u);
        for(std::uint32_t s=1u;s<0x18u;++s){
            if((m.u8(0x79fb50u+s)&3u)!=2u)continue;
            const std::uint32_t car=u32(0x799b38u+(s+8u)*0x3cu);
            if((m.u8(car+4u)&1u)||m.u8(car+0xb6cu))continue;
            if(!(f32(car+0x2c8u)==f32(0x619a34u)))continue;
            if(std::int32_t(m.i16(car+0x64u))-std::int32_t(m.i16(player+0x64u))>=0xa)continue;
            const std::int16_t fr=m.i16(car+0xb66u);
            const float scale=fr<=0x19?f32(0x5b006cu):f32(0x5b006cu)-float(std::int32_t(fr)-0x19)*f32(0x5b0068u);
            std::uint32_t sb;std::memcpy(&sb,&scale,4);
            call(0x4295d0u,{0x2c00e5u,car+0x14u,0xffffffffu,std::uint32_t(std::int32_t(fr)),sb,0xbca3d70au,0u,0u,0u});
            m.put16(car+0xb66u,std::uint16_t(m.u16(car+0xb66u)+1u));
            if(std::int32_t(m.i16(car+0xb66u))>=std::int32_t(u32(o+0x18u)))m.put16(car+0xb66u,std::uint16_t(u32(o+0x18u)-1u));
        }
    }
    // 510BE0 (+C): the base control. Phase 1: the target sprite's size (429780(0x2C00E5, +14,
    // +18), +18 = 26), +C = +10 = 0, sub-kind 1's marks (521270(+5C, 1), 5212A0(+5C, 2)), the rival
    // car (speeds +64 or 165 / 150, 4FC460(+66 or 25)), manager +19C / +7658 = 1. 2: sub-kind 2
    // counts (510B80). 3: +194 = 1 (sub-kind 2: +198 = 1), not sub-kind 1: the player's +D10 = 1, the
    // reward +74 = [6ADDC4] / +78; sub-kind 2 counts. 4: each car touched (+B6C without +2F4) gives
    // +74 to the gap +28 (+7590, the hits +10); a +D14 1 car 7 segments ahead every 60 frames
    // calls (voice [5B02E0 + 44FE40 % 3]); sub-kind 2 counts. 5: the flags cleared, 4EF870(0), a
    // grade-6 row scores the hits past +78 (up to +7C: fraction * [6280F4], beyond (hits - +7C +
    // 14) * 5).
    void req_n_control_510be0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(0x429780u,{0x2c00e5u,o+0x14u,o+0x18u});
            p32(o+0x18u,0x1au);p32(o+0xcu,0u);p32(o+0x10u,0u);
            if(u32(rec+0x5cu)&&u32(rec+4u)==1u){marks_kind_521270(u32(rec+0x5cu),1u);marks_byte_5212a0(u32(rec+0x5cu),2u);}
            const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
            for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
            for(std::uint32_t i=0;i<7u;++i){
                const std::uint16_t v=m.u16(rec+0x64u);
                m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(u32(rec+4u)==1u?0xa5u:0x96u):v);
                m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
            }
            call(0x4ef870u,{rec+0x10u});
            p32(u32(o+4u)+0x19cu,1u);
            const std::uint16_t w=m.u16(rec+0x66u);
            call(0x4fc460u,{w==0xffffu?0x19u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            p32(u32(o+4u)+0x7658u,1u);
        }else if(ph==2u||ph==3u){
            if(ph==3u){
                const std::uint32_t mgr=u32(o+4u);
                p32(mgr+0x194u,1u);
                if(u32(rec+4u)==2u)p32(u32(o+4u)+0x198u,1u);
                if(u32(rec+4u)!=1u)p32(u32(u32(o+4u)+0x7660u)+0xd10u,1u);
                pf(rec+0x74u,f32(0x6addc4u)/float(std::int32_t(u32(rec+0x78u))));
            }
            if(u32(rec+4u)==2u)req_n_count_510b80(row);
        }
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){
            for(std::uint32_t s=1u;s<0x18u;++s){
                if((m.u8(0x79fb50u+s)&3u)!=2u)continue;
                const std::uint32_t car=u32(0x799b38u+(s+8u)*0x3cu);
                if(u32(car+0xd14u)==1u){
                    const std::int32_t d=std::int32_t(m.i16(car+0x64u))-std::int32_t(m.i16(u32(u32(o+4u)+0x7660u)+0x64u));
                    if(d==7&&std::int32_t(u32(o+0xcu))>=0x3c){
                        call(0x424940u,{u32(0x5b02e0u+std::uint32_t(std::int32_t(call(0x44fe40u,{}))%3)*4u)});
                        p32(o+0xcu,0u);
                    }
                }
                if(m.u8(car+0xb6cu)&&!u32(car+0x2f4u)){
                    pf(row+0x28u,f32(rec+0x74u)+f32(row+0x28u));
                    p32(u32(o+4u)+0x7590u,1u);
                    p32(o+0x10u,u32(o+0x10u)+1u);
                }
            }
            p32(o+0xcu,u32(o+0xcu)+1u);
            if(u32(rec+4u)==2u)req_n_count_510b80(row);
            return;
        }
        if(ph2!=5u)return;
        p32(u32(o+4u)+0x7658u,0u);p32(u32(o+4u)+0x19cu,0u);
        call(0x4ef870u,{0u});
        p32(u32(u32(o+4u)+0x7660u)+0xd10u,0u);
        if(u32(row+0x24u)!=6u)return;
        const std::int32_t h=std::int32_t(u32(o+0x10u)),lo=std::int32_t(u32(rec+0x78u)),hi=std::int32_t(u32(rec+0x7cu));
        std::int32_t b=0;
        if(h>lo)b=h<hi?cvtt(float(h-lo)/float(hi-lo)*f32(0x6280f4u)):(h-hi+0xe)*5;
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // 510F70(row) / 510FC0(row): the record's special cars (+78, 0x2C each up to +4 = -1) registered
    // from the row's first segment / its gates (+74, 0x20 each up to -1) through 521A20; each first
    // empties the special list (85B350 = 0, so 510FC0 drops 510F70's cars, as the original).
    void req_o_specials_510f70(std::uint32_t,std::uint32_t row){
        p32(0x85b350u,0u);
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t i=0;u32(rec+0x78u);++i){
            const std::uint32_t e=u32(rec+0x78u)+i*0x2cu;
            if(u32(e+4u)==0xffffffffu)break;
            special_add_5219b0(e,std::uint32_t(std::int32_t(m.i16(row))));
        }
    }
    void req_o_gates_510fc0(std::uint32_t o,std::uint32_t row){
        p32(0x85b350u,0u);
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t i=0;u32(rec+0x74u);++i){
            const std::uint32_t e=u32(rec+0x74u)+i*0x20u;
            if(u32(e)==0xffffffffu)break;
            call(0x521a20u,{e,row},o);
        }
    }
    // ---- 5E5FE4: the tow request (kind-6 special cars). 511010(row) (+20): each kind-6 car, once:
    // its +50 = the record's +14 (+18 of the record), its +B4 / +B8 and +BC / +C0 the x / z of
    // its frame (40A2D0 +40, 40A440 +70, 40A410 +6C, 40A3E0 +68) applied to (+-+50 * [6282A4], 0,
    // 0); a car reached (+7C 3) adds [6ADDC4] / (count * [6280F0]) to the gap +28, manager
    // +7668 = 1, +766C = 20, the pull +7674 grows (1, or 0.5 from 1 up), +7670 starts at
    // [62813C], voices 0x17B / 0x17D and 0xED once +7670 >= 1 (else every 180 frames a cheer);
    // losing the tow (+7668 0 after 1) voices 0x817D. Then 521AE0.
    void req_o_tow_511010(std::uint32_t o,std::uint32_t row){
        FrameGuard fg(0x20u);const std::uint32_t A=fg.at,Bv=fg.at+0xcu;
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;
            const std::int32_t slot=std::int32_t(u32(e));
            if(slot<0||u32(e-4u)!=6u)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!u32(e+8u)){
                const float v=f32(e+4u);
                pf(car+0x50u,v);
                const float sc=v*f32(0x6282a4u);
                call(0x409f30u,{});
                call(0x40a2d0u,{car+0x40u});call(0x40a440u,{u32(car+0x70u)});call(0x40a410u,{u32(car+0x6cu)});call(0x40a3e0u,{u32(car+0x68u)});
                pf(A,sc);pf(A+4u,0.0f);pf(A+8u,0.0f);
                call(0x40a7d0u,{Bv,A});
                p32(car+0xb4u,u32(Bv));p32(car+0xb8u,u32(Bv+8u));
                pf(A,0.0f-sc);
                call(0x40a7d0u,{Bv,A});
                p32(car+0xbcu,u32(Bv));p32(car+0xc0u,u32(Bv+8u));
                call(0x40a010u,{});
                p32(e+8u,1u);
            }
            if(u32(car+0x7cu)==3u){
                pf(row+0x28u,f32(0x6addc4u)/(float(std::int32_t(u32(0x85b350u)))*f32(0x6280f0u))+f32(row+0x28u));
                const std::uint32_t mgr=u32(o+4u);
                p32(mgr+0x7668u,1u);p32(u32(o+4u)+0x766cu,0x14u);
                const std::uint32_t g=u32(o+4u);
                if(f32(0x62806cu)>f32(g+0x7674u))pf(g+0x7674u,f32(g+0x7674u)+f32(0x62806cu));
                else pf(g+0x7674u,f32(g+0x7674u)+f32(0x628064u));
                const std::uint32_t g2=u32(o+4u);
                if(0.0f>=f32(g2+0x7670u))pf(g2+0x7670u,f32(0x62813cu));
                call(0x424940u,{0x17bu});call(0x424940u,{0x17du});
                if(f32(u32(o+4u)+0x7670u)>=f32(0x62806cu))call(0x45bd30u,{0xedu,0x78u,9u});
                else if(std::int32_t(u32(o+0x10u))>0xb4){p32(o+0x10u,0u);cheer_521350(u32(o+8u),0xffffffffu);}
            }
            if(u32(o+0xcu)==1u&&!u32(u32(o+4u)+0x7668u))call(0x424940u,{0x817du});
            p32(o+0xcu,u32(u32(o+4u)+0x7668u));
        }
        req_specials_521ae0(o);
    }
    // 5112C0 (+C): the base control. Phase 1: the specials and gates (510F70, 510FC0), +C = 0;
    // 2 / 3: vtable +20; 4: the record's clock +70 runs, the frame +10 counts, vtable +20.
    void req_o_control_5112c0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){p32(0x85b350u,0u);p32(o+0xcu,0u);req_o_specials_510f70(o,row);req_o_gates_510fc0(o,row);}
        else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        if(u32(row+8u)!=4u)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        pf(rec+0x70u,(f32(mgr+0x7690u)-f32(mgr+0x7694u))+f32(rec+0x70u));
        p32(o+0x10u,u32(o+0x10u)+1u);
        call(u32(u32(o)+0x20u),{row},o);
    }
    // 5114F0(row): the record's special cars at +7C registered; 50AFB0(row): its gates at +78
    // (521A20); 50B350 / 511730: +C = the number of kind-9 / kind-7 specials.
    void specials_7c_5114f0(std::uint32_t,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t i=0;u32(rec+0x7cu);++i){
            const std::uint32_t e=u32(rec+0x7cu)+i*0x2cu;
            if(u32(e+4u)==0xffffffffu)break;
            special_add_5219b0(e,std::uint32_t(std::int32_t(m.i16(row))));
        }
    }
    void gates_78_50afb0(std::uint32_t o,std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        for(std::uint32_t i=0;u32(rec+0x78u);++i){
            const std::uint32_t e=u32(rec+0x78u)+i*0x20u;
            if(u32(e)==0xffffffffu)break;
            call(0x521a20u,{e,row},o);
        }
    }
    void specials_kind_count(std::uint32_t o,std::uint32_t kind){
        p32(o+0xcu,0u);
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k)if(u32(0x85b368u+k*0x2cu)==kind)p32(o+0xcu,u32(o+0xcu)+1u);
    }
    // ---- 5E6010: the bomb request (kind-7 special cars drop bombs; per car a state of 0x14 at
    // +14: +0 phase, +4 counter, +6 blink, +8 position). 5113A0 (+4): the 250 states cleared.
    void req_p_init_5113a0(std::uint32_t o){
        for(std::uint32_t i=0;i<0xfau;++i){const std::uint32_t e=o+0x14u+i*0x14u;p32(e,0u);m.put16(e+4u,0u);p8(e+6u,0u);}
    }
    // 511760: the bombs follow their cars (+40, y + [6280B0]): 0 hovering (bob sin(n * [5B0068]) *
    // [628088], scale +90 = [6280B0]) until the player is within 30 segments less the lead
    // (max(0, [5B3A1C] - speed) * [62813C]); 1 armed (the bob added to the scale, blinking every
    // 10, 80 frames); 2 exploding (scale + 0.5 for 30 frames, then gone: +94 = 0, slot -2); a car
    // gone ends its bomb (3).
    void req_p_bombs_511760(std::uint32_t o){
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        float lead=f32(0x5b3a1cu)-f32(pc+0x1f8u);
        if(0.0f>lead)lead=0.0f;
        lead*=f32(0x62813cu);
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t slotp=Specials+k*0x2cu+0x10u;
            const std::uint32_t E=o+0x14u+k*0x14u;
            const std::uint32_t slot=u32(slotp);
            if(slot==0xfffffffeu){p32(E,3u);continue;}
            if((m.u8(0x79fb48u+slot)&3u)!=2u||u32(slotp-4u)!=7u)continue;
            const std::uint32_t car=u32(0x799b38u+slot*0x3cu);
            for(std::uint32_t q=0;q<12u;q+=4u)p32(E+8u+q,u32(car+0x40u+q));
            const float y=f32(E+0xcu)+f32(0x6280b0u);
            pf(E+0xcu,y);
            const std::uint32_t st=u32(E);
            if(st==0u){
                const X87 s=driving::x87_sin(X87(std::int32_t(m.u16(E+4u)))*X87(f32(0x5b0068u)))*X87(f32(0x628088u));
                pf(E+0xcu,driving::x87_float(s+X87(y)));
                pf(car+0x90u,f32(0x6280b0u));
                m.put16(E+4u,std::uint16_t(m.u16(E+4u)+1u));
                const float seg=float(std::int32_t(m.i16(u32(u32(o+4u)+0x7660u)+0x64u)));
                if(seg>float(std::int32_t(u32(slotp-0x10u))-0x1e)+lead){p32(E,1u);m.put16(E+4u,0u);p8(E+6u,0u);}
            }else if(st==1u){
                const X87 s=driving::x87_sin(X87(std::int32_t(m.u16(E+4u)))*X87(f32(0x5b0068u)))*X87(f32(0x628088u));
                pf(E+0xcu,driving::x87_float(X87(y)+s));
                pf(car+0x90u,driving::x87_float(s+X87(f32(0x6280b0u))));
                const std::uint16_t c=std::uint16_t(m.u16(E+4u)+1u);
                if(std::int32_t(c)%10==0)p8(E+6u,m.u8(E+6u)+1u);
                m.put16(E+4u,c);
                if(c>0x50u){p32(E,2u);m.put16(E+4u,0u);pf(car+0x90u,0.0f);}
            }else if(st==2u){
                pf(car+0x90u,f32(car+0x90u)+f32(0x628064u));
                m.put16(E+4u,std::uint16_t(m.u16(E+4u)+1u));
                if(m.u16(E+4u)>0x1eu){p32(E,3u);m.put16(E+4u,0u);p32(car+0x94u,0u);p32(slotp,0xfffffffeu);}
            }
        }
    }
    // 5113D0 (+14): in phases 2..4 the bombs: 0x46000B, armed blinking 0x46000A on odd counts,
    // exploding 0x460000, scaled by the car's +90.
    void req_p_display_5113d0(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);
        const std::uint32_t row=u32(mgr+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||!u32(mgr+0x7660u)||u32(rec)!=u32(o+8u))return;
        const std::uint32_t ph=u32(row+8u);
        if(ph!=4u&&ph!=3u&&ph!=2u)return;
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t slotp=Specials+k*0x2cu+0x10u;
            const std::uint32_t slot=u32(slotp);
            if((m.u8(0x79fb48u+slot)&3u)!=2u||u32(slotp-4u)!=7u)continue;
            const std::uint32_t car=u32(0x799b38u+slot*0x3cu);
            const std::uint32_t E=o+0x14u+k*0x14u;
            std::uint32_t id;
            switch(u32(E)){
            case 0:id=0x46000bu;break;
            case 1:id=(m.u8(E+6u)&1u)?0x46000au:0x46000bu;break;
            case 2:id=0x460000u;break;
            default:continue;
            }
            call(0x4295d0u,{id,E+8u,0xffffffffu,0u,u32(car+0x90u),0u,0u,1u,0u});
        }
    }
    // 511530(row) (+20): a bomb car caught by the player (+7C, +80 8) costs the record's +74 from
    // +2C (+758C); unless the player's +2F0 bit 1 it shakes the player (4A2270(15, 2, 0, 2.0), +2C8
    // less [5B43EC], the 4 vectors and +1C4 / +178 / +20..+28 damped), else only +74 * [5B0068];
    // its bomb explodes (2, scale 1). Then 521AE0.
    void req_p_hits_511530(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t slotp=Specials+k*0x2cu+0x10u;
            const std::int32_t slot=std::int32_t(u32(slotp));
            if(slot<0||u32(slotp-4u)!=7u)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!u32(car+0x7cu)||u32(car+0x80u)!=8u)continue;
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            const float v=f32(u32(row+0x58u)+0x74u);
            if(!(m.u8(pc+0x2f0u)&2u)){
                pf(row+0x2cu,v+f32(row+0x2cu));
                p32(u32(o+4u)+0x758cu,1u);
                call(0x4a2270u,{pc,0xfu,2u,0u,0x40000000u});
                pf(pc+0x2c8u,f32(pc+0x2c8u)-f32(0x5b43ecu));
                for(std::uint32_t a:{0x82e84cu,0x82e840u,0x82e8b0u,0x82e8bcu}){
                    float w[3]{f32(a),f32(a+4u),f32(a+8u)};vscale_40f050(w,from_bits(0x3f666666u));
                    for(std::uint32_t i=0;i<3u;++i)pf(a+i*4u,w[i]);
                }
                const float d=f32(0x6280f0u);
                for(std::uint32_t f:{0x1c4u,0x178u,0x20u,0x24u,0x28u})pf(pc+f,f32(pc+f)*d);
            }else{
                pf(row+0x2cu,v*f32(0x5b0068u)+f32(row+0x2cu));
                p32(u32(o+4u)+0x758cu,1u);
            }
            const std::uint32_t E=o+0x14u+k*0x14u;
            if(u32(E)==0u||u32(E)==1u){p32(E,2u);m.put16(E+4u,0u);pf(car+0x90u,f32(0x62806cu));}
        }
        req_specials_521ae0(o);
    }
    // 511990 (+C): the base control. Phase 1: init, the specials (+7C) and gates (+78), the bomb
    // count; 2 / 3: vtable +20 and the bombs; 4: the record's clock +70 runs, the gap +28 gains
    // [6ADDC4] / ((row end - start) * [6280F0]) per second, vtable +20, the bombs, and unless the
    // player's +2F0 bit 1 its +2F8 = 0 and +D90 = 0.
    void req_p_control_511990(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            call(u32(u32(o)+4u),{},o);
            p32(0x85b350u,0u);
            specials_7c_5114f0(o,row);gates_78_50afb0(o,row);specials_kind_count(o,7u);
        }else if(ph==2u||ph==3u){call(u32(u32(o)+0x20u),{row},o);req_p_bombs_511760(o);}
        if(u32(row+8u)!=4u)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        pf(rec+0x70u,f32(rec+0x70u)+dt);
        const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
        pf(row+0x28u,k*dt+f32(row+0x28u));
        call(u32(u32(o)+0x20u),{row},o);
        req_p_bombs_511760(o);
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        if(!(m.u8(pc+0x2f0u)&2u)){pf(pc+0x2f8u,0.0f);p32(pc+0xd90u,0u);}
    }
    // A special car's side points, once (its state +1C): +50 = the record's +18, +B4 / +B8 and
    // +BC / +C0 the x / z of (+-+50 * [6282A4], 0, 0) in its frame (+40, +70, +6C, +68).
    void special_sides(std::uint32_t car,std::uint32_t e){
        FrameGuard fg(0x20u);const std::uint32_t A=fg.at,Bv=fg.at+0xcu;
        const float v=f32(e+4u);
        pf(car+0x50u,v);
        const float sc=v*f32(0x6282a4u);
        call(0x409f30u,{});
        call(0x40a2d0u,{car+0x40u});call(0x40a440u,{u32(car+0x70u)});call(0x40a410u,{u32(car+0x6cu)});call(0x40a3e0u,{u32(car+0x68u)});
        pf(A,sc);pf(A+4u,0.0f);pf(A+8u,0.0f);
        call(0x40a7d0u,{Bv,A});
        p32(car+0xb4u,u32(Bv));p32(car+0xb8u,u32(Bv+8u));
        pf(A,0.0f-sc);
        call(0x40a7d0u,{Bv,A});
        p32(car+0xbcu,u32(Bv));p32(car+0xc0u,u32(Bv+8u));
        call(0x40a010u,{});
        p32(e+8u,1u);
    }
    // 511B00(row) / 511B50(row): the specials at +7C / the gates at +78, each emptying the special
    // list first.
    void req_q_specials_511b00(std::uint32_t o,std::uint32_t row){p32(0x85b350u,0u);specials_7c_5114f0(o,row);}
    void req_q_gates_511b50(std::uint32_t o,std::uint32_t row){p32(0x85b350u,0u);gates_78_50afb0(o,row);}
    // ---- 5E603C: the pass request (overtake the kind-11 cars). 511BA0(row) (+20): each special
    // car gets its side points once; reached (+7C 3) it leaves the list (-2), scoring +10 into the
    // gap +28 (+7590) when it is a +5C 11 car (for records +74 = 1 only while 4FAE90), with a
    // cheer every 120 frames. Then 521AE0.
    void req_q_pass_511ba0(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;
            const std::int32_t slot=std::int32_t(u32(e));
            if(slot<0)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!u32(e+8u))special_sides(car,e);
            if(u32(car+0x7cu)!=3u)continue;
            const std::uint32_t rec=u32(row+0x58u);
            const bool gated=u32(rec+0x74u)==1u&&!player_flag_4fae90();
            if(!gated&&u32(car+0x5cu)==0xbu){
                pf(row+0x28u,f32(o+0x10u)+f32(row+0x28u));
                p32(u32(o+4u)+0x7590u,1u);
                if(std::int32_t(u32(o+0x14u))>=0x78){p32(o+0x14u,0u);cheer_521350(u32(rec),0xffffffffu);}
            }
            p32(e,0xfffffffeu);
        }
        req_specials_521ae0(o);
    }
    // 511DA0 (+C): the base control. Phase 1: +14 = +18 = 0, the specials and gates, the kind-4
    // count, the reward +10 = [6ADDC4] / (the record's +70 * [5B43B8]); 2 / 3 / 4: vtable +20 (4:
    // the frame +14 counts); 5: a grade-6 row scores 4FF610 * [6280F4].
    void req_q_control_511da0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(o+0x14u,0u);p32(o+0x18u,0u);pf(o+0x10u,0.0f);p32(0x85b350u,0u);
            req_q_specials_511b00(o,row);req_q_gates_511b50(o,row);specials_kind_count(o,4u);
            pf(o+0x10u,f32(0x6addc4u)/(float(std::int32_t(u32(rec+0x70u)))*f32(0x5b43b8u)));
        }else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){p32(o+0x14u,u32(o+0x14u)+1u);call(u32(u32(o)+0x20u),{row},o);return;}
        if(ph2==5u&&u32(row+0x24u)==6u)
            p32(row+0x34u,u32(row+0x34u)+std::uint32_t(driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x6280f4u)))));
    }
    // ---- 5E6068: the catch request (kind-10 / kind-57 cars). 512000: +C / +10 = the kind-2 / kind-3
    // specials.
    void req_r_counts_512000(std::uint32_t o){
        p32(o+0xcu,0u);p32(o+0x10u,0u);
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t kind=u32(0x85b368u+k*0x2cu);
            if(kind==2u)p32(o+0xcu,u32(o+0xcu)+1u);else if(kind==3u)p32(o+0x10u,u32(o+0x10u)+1u);
        }
    }
    // 511EE0(row) (+20): a special car caught (+7C, +80 8) leaves the list (-2); unless a +74 = 1
    // record without 4FAE90, a +5C 10 car scores +14 (+18 counts it, a cheer), a +5C 57 car scores
    // +14 (+1C counts it, a cheer past 180 frames). Then 521AE0.
    void req_r_catch_511ee0(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;
            const std::int32_t slot=std::int32_t(u32(e));
            if(slot<0)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!u32(car+0x7cu)||u32(car+0x80u)!=8u)continue;
            const std::uint32_t rec=u32(row+0x58u);
            if(!(u32(rec+0x74u)==1u&&!player_flag_4fae90())){
                const std::uint32_t t=u32(car+0x5cu);
                if(t==0xau){
                    pf(row+0x28u,f32(o+0x14u)+f32(row+0x28u));
                    p32(o+0x18u,u32(o+0x18u)+1u);p32(u32(o+4u)+0x7590u,1u);
                    cheer_521350(u32(rec),0xffffffffu);
                }else if(t==0x39u){
                    pf(row+0x28u,f32(o+0x14u)+f32(row+0x28u));
                    p32(o+0x1cu,u32(o+0x1cu)+1u);p32(u32(o+4u)+0x7590u,1u);
                    if(std::int32_t(u32(o+0x20u))>0xb4){p32(o+0x20u,0u);cheer_521350(u32(rec),0xffffffffu);}
                }
            }
            p32(e,0xfffffffeu);
        }
        req_specials_521ae0(o);
    }
    // 512060 (+C): the base control. Phase 1: the counters reset, the specials (+7C) and gates
    // (+78), the counts, the reward +14 = [6ADDC4] / the record's +70; 2 / 3 / 4: vtable +20 (4: the
    // frame +20 counts); 5: a grade-6 row scores 70 for all kind-2 cars caught (else the share *
    // [6280F4]) plus (caught - +70) * [628064] beyond the quota.
    void req_r_control_512060(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(o+0xcu,0u);p32(o+0x10u,0u);pf(o+0x14u,0.0f);p32(o+0x18u,0u);p32(o+0x1cu,0u);p32(o+0x20u,0u);
            p32(0x85b350u,0u);
            specials_7c_5114f0(o,row);gates_78_50afb0(o,row);req_r_counts_512000(o);
            pf(o+0x14u,f32(0x6addc4u)/float(std::int32_t(u32(rec+0x70u))));
        }else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){p32(o+0x20u,u32(o+0x20u)+1u);call(u32(u32(o)+0x20u),{row},o);return;}
        if(ph2!=5u||u32(row+0x24u)!=6u)return;
        const std::int32_t a=std::int32_t(u32(o+0x18u)),c=std::int32_t(u32(o+0xcu));
        std::int32_t b=a==c?0x46:cvtt(float(a)/float(c)*f32(0x6280f4u));
        const std::int32_t s=std::int32_t(u32(o+0x1cu)),q=std::int32_t(u32(rec+0x70u));
        if(s+a>q)b+=cvtt(float(s-q+a)*f32(0x628064u));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // ---- 5E6094: the overtake request (kind-1 / kind-0 special cars). 5121D0(row) (+20): a kind-1
    // car passed (+3F8, +3FC 8) scores +10 into +28 (+7590; not for a +70 = 1 record without
    // 4FAE90) with, by the player's speed (+1C4 * [5B0170] above 240 / 200 / 150 and the counter
    // 8572C0 % 6 / % 7 / & 7), a cheer (521350(type, counter % 5)), the counter counting each
    // score; a kind-0 car passed costs +10 * [6282A4] from +2C (+758C); both leave (-2). Then
    // 521AE0.
    void req_s_pass_5121d0(std::uint32_t o,std::uint32_t row){
        for(std::uint32_t k=0;std::int32_t(k)<std::int32_t(u32(0x85b350u));++k){
            const std::uint32_t e=Specials+k*0x2cu+0x10u;
            const std::int32_t slot=std::int32_t(u32(e));
            if(slot<0)continue;
            const std::uint32_t kind=u32(e-4u);
            if(kind>1u)continue;
            const std::uint32_t car=u32(0x799b38u+std::uint32_t(slot)*0x3cu);
            if(!u32(car+0x3f8u)||u32(car+0x3fcu)!=8u)continue;
            if(kind==0u){
                pf(row+0x2cu,f32(o+0x10u)*f32(0x6282a4u)+f32(row+0x2cu));
                p32(u32(o+4u)+0x758cu,1u);
                p32(e,0xfffffffeu);continue;
            }
            const std::uint32_t rec=u32(row+0x58u);
            if(!(u32(rec+0x70u)==1u&&!player_flag_4fae90())){
                pf(row+0x28u,f32(o+0x10u)+f32(row+0x28u));
                p32(u32(o+4u)+0x7590u,1u);
                const std::uint32_t v=std::uint32_t(driving::x87_ftol32(X87(f32(u32(u32(o+4u)+0x7660u)+0x1c4u))*X87(f32(0x5b0170u))));
                const std::uint32_t n=u32(0x8572c0u);
                if((v>0xf0u&&n%6u==0u)||(v>0xc8u&&n%7u==0u)||(v>0x96u&&(n&7u)==0u))cheer_521350(u32(rec),n%5u);
                p32(0x8572c0u,u32(0x8572c0u)+1u);
            }
            p32(e,0xfffffffeu);
        }
        req_specials_521ae0(o);
    }
    // 5123E0 (+C): the base control. Phase 1: the specials (510F70) and gates (510FC0), the kind-1
    // count +C, the reward +10 = [6ADDC4] / (+C * [5B43B8]); 2 / 3 / 4: vtable +20; 5: a grade-6 row
    // scores 4FF610 * [6280F4].
    void req_s_control_5123e0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            p32(0x85b350u,0u);
            req_o_specials_510f70(o,row);req_o_gates_510fc0(o,row);specials_kind_count(o,1u);
            pf(o+0x10u,f32(0x6addc4u)/(float(std::int32_t(u32(o+0xcu)))*f32(0x5b43b8u)));
        }else if(ph==2u||ph==3u)call(u32(u32(o)+0x20u),{row},o);
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){call(u32(u32(o)+0x20u),{row},o);return;}
        if(ph2==5u&&u32(row+0x24u)==6u)
            p32(row+0x34u,u32(row+0x34u)+std::uint32_t(driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x6280f4u)))));
    }
    // ---- 5E60C0: the stay-in-lane request. 5124F0 (+C): the base control. Phase 4: in the lane
    // (5056B0(row, 0, 0, 0); for +78 = 1 records only while 4FAE90) restarts the record's clock +70
    // on each change of +74; in it the gap +28 gains [6ADDC4] / ((row end - start) * [6280F0]) per
    // second and, by the player's speed (above 240 / 200 / 150: every 100 / 140 / 180 frames of
    // +C), a cheer (521350(type, n % 5)). 5: the grade-6 bonus.
    void req_t_control_5124f0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==4u){
            bool gate=true;
            if(u32(rec+0x78u)==1u&&!player_flag_4fae90())gate=false;
            const bool on=call(0x5056b0u,{row,0u,0u,0u},u32(o+4u))&&gate;
            if(on!=(u32(rec+0x74u)!=0u)){p32(rec+0x74u,on?1u:0u);pf(rec+0x70u,0.0f);}
            pf(rec+0x70u,f32(rec+0x70u)+dt);
            if(!u32(rec+0x74u))return;
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
            pf(row+0x28u,k*dt+f32(row+0x28u));
            const std::uint32_t v=std::uint32_t(driving::x87_ftol32(X87(f32(u32(u32(o+4u)+0x7660u)+0x1c4u))*X87(f32(0x5b0170u))));
            p32(o+0xcu,u32(o+0xcu)+1u);
            const std::uint32_t n=u32(o+0xcu);
            if((v>0xf0u&&n%100u==0u)||(v>0xc8u&&n%0x8cu==0u)||(v>0x96u&&n%0xb4u==0u))cheer_521350(u32(rec),n%5u);
            return;
        }
        if(ph==5u&&u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e5a30u);
    }
    // ---- 5E60EC: the run request (just run the section, with an optional rival). 512760 (+C):
    // the base control. Phase 1: the marks' byte (5212A0(+5C, 1)), the rival car when the record
    // has one (+64 set: 4F0030, speeds, 4EF870, +19C = 1, 4FC460(+66 or 20)), +7658 = 1. 4: the
    // record's clock +70 runs, the gap +28 gains [6ADDC4] / ((row end - start) * [6280F0]) per
    // second, +758C follows +7664. 5: the flags cleared, 4EF870(0), a grade-6 row scores 30 (no
    // hits +4C..+54) + 4FF610 * [5B4354].
    void req_u_control_512760(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            if(u32(rec+0x5cu))marks_byte_5212a0(u32(rec+0x5cu),1u);
            if(m.u16(rec+0x64u)!=0xffffu){
                const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
                for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
                for(std::uint32_t i=0;i<7u;++i){
                    const std::uint16_t v=m.u16(rec+0x64u);
                    m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(0xb4u):v);
                    m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
                }
                call(0x4ef870u,{rec+0x10u});
                p32(u32(o+4u)+0x19cu,1u);
                const std::uint16_t w=m.u16(rec+0x66u);
                call(0x4fc460u,{w==0xffffu?0x14u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            }
            p32(u32(o+4u)+0x7658u,1u);
            return;
        }
        if(ph==4u){
            pf(rec+0x70u,f32(rec+0x70u)+dt);
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
            pf(row+0x28u,k*dt+f32(row+0x28u));
            if(u32(u32(o+4u)+0x7664u))p32(u32(o+4u)+0x758cu,1u);
            return;
        }
        if(ph!=5u)return;
        p32(mgr+0x7658u,0u);p32(u32(o+4u)+0x19cu,0u);
        call(0x4ef870u,{0u});
        if(u32(row+0x24u)!=6u)return;
        std::int32_t b=(!u32(row+0x50u)&&!u32(row+0x4cu)&&!u32(row+0x54u))?0x1e:0;
        b+=driving::x87_ftol32(X87(rate_4ff610(u32(row+0x5cu),u32(row+0x60u)))*X87(f32(0x5b4354u)));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // The grade-6 bonus with a given denominator constant (4FF610 * [5B4354] less [628284] * the
    // capped share), as req_grade6_bonus.
    // The effect of a row's grade +24 (487D90(1, 0 / 5 / 3, else 4)).
    void grade_effect(std::uint32_t row){
        const std::uint32_t g=u32(row+0x24u);
        call(0x487d90u,{1u,g<=1u?0u:g<=3u?5u:g==4u?3u:4u});
    }
    // ---- 5E6118: the pass-count request (the player's passes +32A). 512980 (+C): the base
    // control. Phase 1: the rival car when the record has one (speeds +64, 4FC460(+66 or 20)), the
    // marks' byte (5212A0(+5C, 1)), +7658 = 1. 3: the count restarts (+32A = 0; +70 = +74 = +78 =
    // 0), the reward +7C = [6ADDC4] / +80, +C = 0. 4: a pass (the count up, voice 0xD8 for +4 = 1
    // records at most every 600 frames) scores +7C each while within +84 passes (+7590, a cheer); a
    // car passing back costs +7C (+758C) while the net is not negative. 5: +19C = 0, 4EF870(0), a
    // grade-6 row scores 25 (no hits +4C / +54) + 25 (no +50 / +40) + 20 at +84 net passes or the
    // share over +80 * [6282D4].
    void req_v_control_512980(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==1u){
            if(m.u16(rec+0x64u)!=0xffffu){
                const std::uint32_t src=call(0x4f0030u,{u32(u32(o+4u)+0x7660u)+0x5cu,0u});
                for(std::uint32_t i=0;i<0x46u;i+=2u)m.put16(rec+0x10u+i,m.u16(src+i));
                for(std::uint32_t i=0;i<7u;++i){
                    const std::uint16_t v=m.u16(rec+0x64u);
                    m.put16(rec+0x1eu+i*2u,v==0xffffu?std::uint16_t(u32(rec+4u)==1u?0xa0u:0xa5u):v);
                    m.put16(rec+0x2cu+i*2u,m.u16(rec+0x1eu+i*2u));
                }
                call(0x4ef870u,{rec+0x10u});
                p32(u32(o+4u)+0x19cu,1u);
                const std::uint16_t w=m.u16(rec+0x66u);
                call(0x4fc460u,{w==0xffffu?0x14u:std::uint32_t(std::int32_t(std::int16_t(w)))},u32(o+4u));
            }
            if(u32(rec+0x5cu))marks_byte_5212a0(u32(rec+0x5cu),1u);
            p32(u32(o+4u)+0x7658u,1u);
        }else if(ph==3u){
            const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
            p8(pc+0x32au,0u);
            const std::uint32_t v=m.u8(u32(u32(o+4u)+0x7660u)+0x32au);
            p32(rec+0x70u,v);p32(rec+0x78u,v);p32(rec+0x74u,v);
            pf(rec+0x7cu,f32(0x6addc4u)/float(std::int32_t(u32(rec+0x80u))));
            p32(o+0xcu,0u);
        }
        const std::uint32_t ph2=u32(row+8u);
        if(ph2==4u){
            const std::int32_t cur=m.u8(u32(u32(o+4u)+0x7660u)+0x32au);
            const std::int32_t last=std::int32_t(u32(rec+0x74u));
            p32(rec+0x78u,std::uint32_t(cur));
            std::int32_t d=0;
            if(cur>last){
                d=cur-last;p32(rec+0x74u,std::uint32_t(cur));
                if(u32(rec+4u)==1u&&!u32(o+0xcu)){call(0x424940u,{0xd8u});p32(o+0xcu,0x258u);}
            }else if(cur<last){d=cur-last;p32(rec+0x74u,std::uint32_t(cur));}
            if(std::int32_t(u32(o+0xcu))>0)p32(o+0xcu,u32(o+0xcu)-1u);
            const std::int32_t net=std::int32_t(u32(rec+0x78u))-std::int32_t(u32(rec+0x70u));
            if(d>0){
                if(!(net>std::int32_t(u32(rec+0x84u))))pf(row+0x28u,float(d)*f32(rec+0x7cu)+f32(row+0x28u));
                p32(u32(o+4u)+0x7590u,1u);
                cheer_521350(u32(rec),0xffffffffu);
            }else if(d<0){
                if(net>=0)pf(row+0x28u,float(d)*f32(rec+0x7cu)+f32(row+0x28u));
                p32(u32(o+4u)+0x758cu,1u);
            }
            return;
        }
        if(ph2!=5u)return;
        p32(u32(o+4u)+0x19cu,0u);
        call(0x4ef870u,{0u});
        if(u32(row+0x24u)!=6u)return;
        std::int32_t b=(!u32(row+0x4cu)&&!u32(row+0x54u))?0x19:0;
        if(!u32(row+0x50u)&&!u32(row+0x40u))b+=0x19;
        const std::int32_t n=std::int32_t(u32(rec+0x78u))-std::int32_t(u32(rec+0x70u)),c=std::int32_t(u32(rec+0x84u)),lo=std::int32_t(u32(rec+0x80u));
        if(n>=c)b+=0x14;
        else b+=cvtt(float(n-lo)/float(c-lo)*f32(0x6282d4u));
        p32(row+0x34u,u32(row+0x34u)+std::uint32_t(b));
    }
    // ---- 5E6144: the follow request (stay behind the leader, 4FAE90). 512CC0 (+C): the base
    // control. Phase 4: entering (+74 = 1, voice 0xC6, the grade effect) or leaving (487DD0(1));
    // while in it the gap +28 gains [6ADDC4] / ((row end - start) * [6280F0]) per second and, by
    // speed (above 240 / 200 / 150 every 100 / 140 / 180 counts of +70), a cheer (n % 5). 5: the
    // grade-6 bonus with [5E6170].
    void req_w_control_512cc0(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        if(ph==3u)return;
        if(ph==4u){
            if(player_flag_4fae90()){
                if(!u32(rec+0x74u)){p32(rec+0x74u,1u);call(0x45bd30u,{0xc6u,0x3cu,0u});grade_effect(row);}
            }else if(u32(rec+0x74u)){p32(rec+0x74u,0u);call(0x487dd0u,{1u});}
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x6280f0u));
            if(!u32(rec+0x74u))return;
            const std::uint32_t v=std::uint32_t(driving::x87_ftol32(X87(f32(u32(u32(o+4u)+0x7660u)+0x1c4u))*X87(f32(0x5b0170u))));
            p32(rec+0x70u,u32(rec+0x70u)+1u);
            const std::int32_t n=std::int32_t(u32(rec+0x70u));
            if((v>0xf0u&&n%100==0)||(v>0xc8u&&n%0x8c==0)||(v>0x96u&&n%0xb4==0))cheer_521350(u32(rec),std::uint32_t(n%5));
            pf(row+0x28u,k*dt+f32(row+0x28u));
            return;
        }
        if(ph==5u&&u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5e6170u);
    }
    // ---- 5E6174: the speed request (keep above the record's speed +7C). 512F80 (+C): the base
    // control. Phase 1: the banner (4FE6C0(+7C, 0, 0.25, 1, 3 below / 4 above)); 2 / 3: its state
    // (4FE8E0(3 / 4)); 4: dropping below stops the run (4FE8E0(3), +78 = +74 = 0, 487DD0(1); voice
    // 0xF1 at the 60th frame below), rising above starts it (4FE8E0(4), +78 = 1, voice 0xF0, the
    // grade effect); while above the gap +28 gains [6ADDC4] / ((row end - start) * [5B43B8]) per
    // second, every 111 counts of +70 a cheer (rand() % 5). 5: the grade-6 bonus with [5C36A8].
    void req_x_control_512f80(std::uint32_t o){
        req_base_521930(o);
        const std::uint32_t row=req_row(o);if(!row)return;
        const std::uint32_t mgr=u32(o+4u),rec=u32(row+0x58u),pc=u32(mgr+0x7660u);
        const float dt=f32(mgr+0x7690u)-f32(mgr+0x7694u);
        const std::uint32_t ph=u32(row+8u);
        const bool below=float(std::int32_t(u32(rec+0x7cu)))>f32(pc+0x1f8u);
        if(ph==1u){call(0x4fe6c0u,{u32(rec+0x7cu),0u,0x3e800000u,1u,below?3u:4u},mgr);return;}
        if(ph==2u||ph==3u){call(0x4fe8e0u,{below?3u:4u},mgr);return;}
        if(ph==4u){
            if(below){
                if(u32(rec+0x78u)){call(0x4fe8e0u,{3u},mgr);p32(rec+0x78u,0u);p32(rec+0x74u,0u);call(0x487dd0u,{1u});}
                if(u32(rec+0x74u)==0x3cu)call(0x45bd30u,{0xf1u,0x3cu,0xau});
                p32(rec+0x74u,u32(rec+0x74u)+1u);
            }else if(!u32(rec+0x78u)){
                call(0x4fe8e0u,{4u},mgr);p32(rec+0x78u,1u);
                call(0x45bd30u,{0xf0u,0x3cu,0xbu});
                grade_effect(row);
            }
            if(!u32(rec+0x78u))return;
            const float k=f32(0x6addc4u)/(float(std::int32_t(m.i16(row+2u))-std::int32_t(m.i16(row)))*f32(0x5b43b8u));
            pf(row+0x28u,k*dt+f32(row+0x28u));
            p32(rec+0x70u,u32(rec+0x70u)+1u);
            if(std::int32_t(u32(rec+0x70u))%0x6f==0)cheer_521350(u32(rec),std::uint32_t(rand_mod(5)));
            return;
        }
        if(ph==5u&&u32(row+0x24u)==6u)req_grade6_bonus(o,row,0x5c36a8u);
    }
    // 508320(flags): the scalar deleting destructor (5073D0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_508320(std::uint32_t o,std::uint32_t flags){call(0x5073d0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 508490: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_508490(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e589cu);p32(o+0x8u,0x17u);p32(o+0xcu,0x0u);return o;}
    // 5084C0: the destructor body (vtable 5E589C, then the base 521920).
    void dtor_5084c0(std::uint32_t o){p32(o,0x5e589cu);p32(o,0x5ea328u);}
    // 508750(flags): the scalar deleting destructor (5084C0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_508750(std::uint32_t o,std::uint32_t flags){call(0x5084c0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 508A90: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_508a90(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e58dcu);p32(o+0x8u,0x16u);return o;}
    // 508AB0: the destructor body (vtable 5E58DC, then the base 521920).
    void dtor_508ab0(std::uint32_t o){p32(o,0x5e58dcu);p32(o,0x5ea328u);}
    // 509280(flags): the scalar deleting destructor (508AB0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_509280(std::uint32_t o,std::uint32_t flags){call(0x508ab0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 509670: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_509670(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5a34u);p32(o+0x8u,0x15u);return o;}
    // 509690: the destructor body (vtable 5E5A34, then the base 521920).
    void dtor_509690(std::uint32_t o){p32(o,0x5e5a34u);p32(o,0x5ea328u);}
    // 5099A0(flags): the scalar deleting destructor (509690; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_5099a0(std::uint32_t o,std::uint32_t flags){call(0x509690u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 509CD0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_509cd0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5a6cu);p32(o+0x8u,0x14u);return o;}
    // 509CF0: the destructor body (vtable 5E5A6C, then the base 521920).
    void dtor_509cf0(std::uint32_t o){p32(o,0x5e5a6cu);p32(o,0x5ea328u);}
    // 50A120(flags): the scalar deleting destructor (509CF0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50a120(std::uint32_t o,std::uint32_t flags){call(0x509cf0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50AD70: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50ad70(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5aa8u);p32(o+0x8u,0x13u);p32(o+0xcu,0x0u);return o;}
    // 50AD90: the destructor body (vtable 5E5AA8, then the base 521920).
    void dtor_50ad90(std::uint32_t o){p32(o,0x5e5aa8u);p32(o,0x5ea328u);}
    // 50B380(flags): the scalar deleting destructor (50AD90; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50b380(std::uint32_t o,std::uint32_t flags){call(0x50ad90u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50B4A0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50b4a0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5b04u);p32(o+0x8u,0x12u);return o;}
    // 50B4C0: the destructor body (vtable 5E5B04, then the base 521920).
    void dtor_50b4c0(std::uint32_t o){p32(o,0x5e5b04u);p32(o,0x5ea328u);}
    // 50B710(flags): the scalar deleting destructor (50B4C0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50b710(std::uint32_t o,std::uint32_t flags){call(0x50b4c0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50B730: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50b730(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5b34u);p32(o+0x8u,0x11u);return o;}
    // 50B750: the destructor body (vtable 5E5B34, then the base 521920).
    void dtor_50b750(std::uint32_t o){p32(o,0x5e5b34u);p32(o,0x5ea328u);}
    // 50BB10(flags): the scalar deleting destructor (50B750; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50bb10(std::uint32_t o,std::uint32_t flags){call(0x50b750u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50DB30(flags): the scalar deleting destructor (50BEC0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50db30(std::uint32_t o,std::uint32_t flags){call(0x50bec0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50ED70: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50ed70(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5dc4u);p32(o+0x8u,0xfu);p32(o+0xcu,0x0u);return o;}
    // 50EDA0: the destructor body (vtable 5E5DC4, then the base 521920).
    void dtor_50eda0(std::uint32_t o){p32(o,0x5e5dc4u);p32(o,0x5ea328u);}
    // 50F060(flags): the scalar deleting destructor (50EDA0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50f060(std::uint32_t o,std::uint32_t flags){call(0x50eda0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50F170: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50f170(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5e68u);p32(o+0x8u,0xeu);p32(o+0xcu,0x0u);return o;}
    // 50F190: the destructor body (vtable 5E5E68, then the base 521920).
    void dtor_50f190(std::uint32_t o){p32(o,0x5e5e68u);p32(o,0x5ea328u);}
    // 50F570(flags): the scalar deleting destructor (50F190; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_50f570(std::uint32_t o,std::uint32_t flags){call(0x50f190u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 50FAB0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_50fab0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p8(o+0x1cu,0x0u);p8(o+0x1du,0x0u);p32(o+0xcu,0x0u);p32(o+0x0u,0x5e5f28u);p32(o+0x8u,0xdu);return o;}
    // 50FAE0: the destructor body (vtable 5E5F28, then the base 521920).
    void dtor_50fae0(std::uint32_t o){p32(o,0x5e5f28u);p32(o,0x5ea328u);}
    // 510000(flags): the scalar deleting destructor (50FAE0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_510000(std::uint32_t o,std::uint32_t flags){call(0x50fae0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 510600: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_510600(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5f88u);p32(o+0x8u,0xcu);return o;}
    // 510620: the destructor body (vtable 5E5F88, then the base 521920).
    void dtor_510620(std::uint32_t o){p32(o,0x5e5f88u);p32(o,0x5ea328u);}
    // 5109C0(flags): the scalar deleting destructor (510620; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_5109c0(std::uint32_t o,std::uint32_t flags){call(0x510620u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 5109E0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_5109e0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5fb8u);p32(o+0x8u,0xbu);return o;}
    // 510A00: the destructor body (vtable 5E5FB8, then the base 521920).
    void dtor_510a00(std::uint32_t o){p32(o,0x5e5fb8u);p32(o,0x5ea328u);}
    // 510BC0(flags): the scalar deleting destructor (510A00; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_510bc0(std::uint32_t o,std::uint32_t flags){call(0x510a00u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 510F40: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_510f40(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e5fe4u);p32(o+0x8u,0xau);return o;}
    // 510F60: the destructor body (vtable 5E5FE4, then the base 521920).
    void dtor_510f60(std::uint32_t o){p32(o,0x5e5fe4u);p32(o,0x5ea328u);}
    // 5112A0(flags): the scalar deleting destructor (510F60; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_5112a0(std::uint32_t o,std::uint32_t flags){call(0x510f60u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 511370: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_511370(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e6010u);p32(o+0x8u,0x9u);p32(o+0xcu,0x0u);return o;}
    // 511390: the destructor body (vtable 5E6010, then the base 521920).
    void dtor_511390(std::uint32_t o){p32(o,0x5e6010u);p32(o,0x5ea328u);}
    // 511970(flags): the scalar deleting destructor (511390; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_511970(std::uint32_t o,std::uint32_t flags){call(0x511390u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 511AC0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_511ac0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0xcu,0x0u);p32(o+0x14u,0x0u);p32(o+0x18u,0x0u);p32(o+0x0u,0x5e603cu);p32(o+0x8u,0x8u);p32(o+0x10u,0x0u);return o;}
    // 511AF0: the destructor body (vtable 5E603C, then the base 521920).
    void dtor_511af0(std::uint32_t o){p32(o,0x5e603cu);p32(o,0x5ea328u);}
    // 511D80(flags): the scalar deleting destructor (511AF0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_511d80(std::uint32_t o,std::uint32_t flags){call(0x511af0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 511EA0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_511ea0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0xcu,0x0u);p32(o+0x10u,0x0u);p32(o+0x18u,0x0u);p32(o+0x1cu,0x0u);p32(o+0x0u,0x5e6068u);p32(o+0x8u,0x7u);p32(o+0x14u,0x0u);return o;}
    // 511ED0: the destructor body (vtable 5E6068, then the base 521920).
    void dtor_511ed0(std::uint32_t o){p32(o,0x5e6068u);p32(o,0x5ea328u);}
    // 512040(flags): the scalar deleting destructor (511ED0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_512040(std::uint32_t o,std::uint32_t flags){call(0x511ed0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 512190: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_512190(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e6094u);p32(o+0x8u,0x6u);p32(o+0xcu,0x0u);p32(o+0x10u,0x0u);return o;}
    // 5121C0: the destructor body (vtable 5E6094, then the base 521920).
    void dtor_5121c0(std::uint32_t o){p32(o,0x5e6094u);p32(o,0x5ea328u);}
    // 5123C0(flags): the scalar deleting destructor (5121C0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_5123c0(std::uint32_t o,std::uint32_t flags){call(0x5121c0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 5124C0: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_5124c0(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e60c0u);p32(o+0x8u,0x5u);return o;}
    // 5124E0: the destructor body (vtable 5E60C0, then the base 521920).
    void dtor_5124e0(std::uint32_t o){p32(o,0x5e60c0u);p32(o,0x5ea328u);}
    // 512710(flags): the scalar deleting destructor (5124E0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_512710(std::uint32_t o,std::uint32_t flags){call(0x5124e0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 512730: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_512730(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e60ecu);p32(o+0x8u,0x4u);return o;}
    // 512750: the destructor body (vtable 5E60EC, then the base 521920).
    void dtor_512750(std::uint32_t o){p32(o,0x5e60ecu);p32(o,0x5ea328u);}
    // 512930(flags): the scalar deleting destructor (512750; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_512930(std::uint32_t o,std::uint32_t flags){call(0x512750u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 512950: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_512950(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e6118u);p32(o+0x8u,0x3u);return o;}
    // 512970: the destructor body (vtable 5E6118, then the base 521920).
    void dtor_512970(std::uint32_t o){p32(o,0x5e6118u);p32(o,0x5ea328u);}
    // 512C70(flags): the scalar deleting destructor (512970; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_512c70(std::uint32_t o,std::uint32_t flags){call(0x512970u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 512C90: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_512c90(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e6144u);p32(o+0x8u,0x2u);return o;}
    // 512CB0: the destructor body (vtable 5E6144, then the base 521920).
    void dtor_512cb0(std::uint32_t o){p32(o,0x5e6144u);p32(o,0x5ea328u);}
    // 512F30(flags): the scalar deleting destructor (512CB0; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_512f30(std::uint32_t o,std::uint32_t flags){call(0x512cb0u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 512F50: the constructor (the base 521910: vtable 5EA328, +8 = 0; then the class fields).
    std::uint32_t ctor_512f50(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);p32(o+0x0u,0x5e6174u);p32(o+0x8u,0x1u);return o;}
    // 512F70: the destructor body (vtable 5E6174, then the base 521920).
    void dtor_512f70(std::uint32_t o){p32(o,0x5e6174u);p32(o,0x5ea328u);}
    // 513220(flags): the scalar deleting destructor (512F70; flag 1 frees it, 5801A7).
    std::uint32_t sdtor_513220(std::uint32_t o,std::uint32_t flags){call(0x512f70u,{},o);if(flags&1u)call(0x5801a7u,{o});return o;}
    // 521910: the request base constructor (vtable 5EA328, type +8 = 0); 521920: its destructor.
    std::uint32_t base_ctor_521910(std::uint32_t o){p32(o,0x5ea328u);p32(o+8u,0u);return o;}
    void base_dtor_521920(std::uint32_t o){p32(o,0x5ea328u);}
    // 5073D0: 5E5858's destructor body: its texture (+80 surface, +7C texture) released, then the base.
    void dtor_5073d0(std::uint32_t o){
        p32(o,0x5e5858u);
        if(u32(o+0x80u))com_release(u32(o+0x80u));
        if(u32(o+0x7cu))com_release(u32(o+0x7cu));
        p32(o+0x80u,0u);p32(o+0x7cu,0u);
        p32(o,0x5ea328u);
    }
    // A Direct3D device / COM method (vtable slot): call(method, {this, args...}).
    std::uint32_t com_call(std::uint32_t self,std::uint32_t slot,std::initializer_list<std::uint32_t> args){
        PcRaceCall k{};k.pc=u32(u32(self)+slot);k.argc=std::uint32_t(args.size())+1u;k.args[0]=self;
        unsigned i=1;for(auto a:args)k.args[i++]=a;
        std::uint32_t r{};if(race_requests_native(c,k,r))return r;
        return c.service(k);
    }
    // 507180 (5E5858 +24): the photo texture: 256 x 256 (4393F4 D3DXCreateTexture(device [89BD60],
    // 256, 256, 1, 1, 0x15, 0, &+7C)) and its surface +80 (GetSurfaceLevel(0, &+80)).
    void req_a_texture_507180(std::uint32_t o){
        call(0x4393f4u,{u32(0x89bd60u),0x100u,0x100u,1u,1u,0x15u,0u,o+0x7cu});
        com_call(u32(o+0x7cu),0x48u,{0u,o+0x80u});
    }
    // 507450(texture, u, v, x0, x1, y0, y1, filtered): a textured 2D quad (x0..x1, y0..y1, uv 0..u,
    // 0..v; sampling 1 when filtered else 3) submitted to 42D0C0(command, 12.0).
    void req_a_quad_507450(std::uint32_t tex,std::uint32_t u,std::uint32_t v,std::uint32_t x0,std::uint32_t x1,std::uint32_t y0,std::uint32_t y1,std::uint32_t flt){
        FrameGuard fg(0x110u);const std::uint32_t S=fg.at;
        for(std::uint32_t i=0;i<16u;++i)pf(S+0x10u+i*4u,(i%5u==0u)?1.0f:0.0f);
        p32(S+0x5cu,0xffffffffu);p32(S+0x10cu,0u);p32(S+0x60u,0x10u);p32(S+0x64u,tex);
        p32(S+0x104u,flt?1u:3u);p32(S+0x108u,flt?1u:3u);
        p32(S+0x68u,1u);
        for(std::uint32_t i=0;i<16u;++i)p32(S+0x6cu+i*4u,u32(S+0x10u+i*4u));
        p32(S+0xdcu,u);p32(S+0xe4u,u);p32(S+0xe8u,v);p32(S+0xf0u,v);p32(S+0xacu,x0);p32(S+0xb8u,x0);
        for(std::uint32_t f:{0xe0u,0xecu,0xf4u,0xf8u,0xb4u,0xc0u,0xccu,0xd8u})p32(S+f,0u);
        p32(S+0xb0u,y0);p32(S+0xbcu,y1);p32(S+0xc4u,x1);p32(S+0xc8u,y0);p32(S+0xd0u,x1);p32(S+0xd4u,y1);
        call(0x42d0c0u,{S+0x58u,0x41400000u});
    }
    // 507620 (5E5858 +14): the photo HUD: at an open gate the aim gauge (0x2C00E5 frames by the
    // quality +2C, the needle at the yaw error +64 * [5E5884] * [5AFD30] clamped to +-180) and the
    // 0x460065 cursor (frame +6C, 0..28); after a shot (+18, before +20) the flash quads (507450:
    // 42A030 sprite 0x3000A, then the photo texture +7C) and, once the frame slid in, the
    // 10-star rating (0x2B0013 for the stars won (+28), else 0x2B000F, revealed by +18), with the
    // rating voices (0xA5 / 0xA6 / 0xA7 at the 3rd star, 45BD30 0xF2 / 0x1CA / 0xF5 at the 10th).
    void req_a_hud_507620(std::uint32_t o){
        if(u32(o+0x10u)!=0xffffffffu){
            const std::uint32_t q=m.u8(o+0x2cu);
            call(0x429530u,{0x2c00e5u,0u,0u,0u,q==10u?0x19u:q*2u});
            std::int32_t ang=cvtt(f32(o+0x64u)*f32(0x5e5884u)*f32(0x5afd30u));
            if(ang>0xb4)ang=0xb4;else if(ang<-0xb4)ang=-0xb4;
            const float af=float(ang);std::uint32_t ab;std::memcpy(&ab,&af,4);
            call(0x429530u,{0x2c00e5u,ab,0u,1u,(10u-q)*2u});
            call(0x4537b0u,{});
            const float sc=float(std::int32_t(m.u8(o+0x2cu)))*f32(0x628128u)+f32(0x628064u);
            const float cx=float(ang+0x32);std::uint32_t sb,cb;std::memcpy(&sb,&sc,4);std::memcpy(&cb,&cx,4);
            call(0x429580u,{0x460065u,cb,0xc1a00000u,9u,u32(o+0x6cu),sb});
            const std::uint32_t n=u32(o+0x6cu)+1u;p32(o+0x6cu,std::int32_t(n)>0x1c?0u:n);
        }
        if(u32(o+0x18u)&&!u32(o+0x20u)){
            auto fb=[](float f){std::uint32_t b;std::memcpy(&b,&f,4);return b;};
            const float a=float(std::int32_t(u32(o+0x54u)));
            const float h=f32(0x6281c8u)-a*f32(0x628064u);
            const float b=float(std::int32_t(u32(o+0x58u)))+f32(o+0x68u)+f32(0x6282d4u);
            const float k=f32(0x628138u);
            const std::uint32_t spr=call(0x42a030u,{0x3000au,0x3dcccccdu,0x3dcccccdu,fb(h-k),fb(h+a+k),fb(f32(o+0x68u)-f32(0x628244u)),fb(b),1u});
            req_a_quad_507450(spr,0x3dcccccdu,0x3dcccccdu,fb(h-k),fb(h+a+k),fb(f32(o+0x68u)-f32(0x628244u)),fb(b),1u);
            const float a2=float(std::int32_t(u32(o+0x54u))),b2=float(std::int32_t(u32(o+0x58u)));
            const float h2=f32(0x6281c8u)-a2*f32(0x628064u);
            const float t=f32(0x628130u);
            req_a_quad_507450(u32(o+0x7cu),fb(a2*t),fb(b2*t),fb(h2),fb(h2+a2),u32(o+0x68u),fb(b2+f32(o+0x68u)),0u);
            const float lim=f32(0x6281ccu)-float(std::int32_t(u32(o+0x60u)))-float(std::int32_t(u32(o+0x58u)))*f32(0x628064u);
            if(f32(o+0x68u)>=lim)
                for(std::int32_t i=0;i<10;++i){
                    if(i*6>0x4b-std::int32_t(u32(o+0x18u)))continue;
                    const float x=float(i*18)+f32(0x6b058cu);
                    call(0x429530u,{i<std::int32_t(u32(o+0x28u))?0x2b0013u:0x2b000fu,fb(x),u32(0x6b0590u),0xdu,0u});
                    const std::uint32_t q=m.u8(o+0x2cu);
                    if(u32(o+0x70u)&&i==2){p32(o+0x70u,0u);call(0x424940u,{q>8u?0xa5u:q>4u?0xa6u:0xa7u});}
                    if(u32(o+0x74u)&&i==9)call(0x45bd30u,{q>8u?0xf2u:q>4u?0x1cau:0xf5u,0x3cu,5u});
                }
        }
    }
    // 4819C0 (417D49, after 449050): with a current row whose record is type 0x18 and the player car, the
    // first request object of type 0x18 (walked with the list cursor +14) runs its vtable +18 (a tail
    // call: 5E5858 +18 = 507DE0) through the request ports.
    void photo_shot_4819c0(){
        const std::uint32_t row=u32(B+0x80u);if(!row||!u32(B+0x7660u))return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||u32(rec)!=0x18u)return;
        const std::uint32_t L=u32(B+0x78u);if(!L)return;
        const std::uint32_t first=u32(L+0xcu);p32(L+0x14u,first);
        for(std::uint32_t o=first?u32(first):0u;o;){
            if(u32(o+8u)==0x18u){call(u32(u32(o)+0x18u),{},o);return;}
            const std::uint32_t L2=u32(B+0x78u),it=u32(L2+0x14u);if(!it)return;
            const std::uint32_t nx=u32(it+4u);p32(L2+0x14u,nx);if(!nx)return;
            o=u32(nx);
        }
    }
    // 507DE0 (5E5858 +18): the shot: rendered into the photo texture (the device's render target
    // and viewport swapped for +80 / +54 x +58), the camera ([79F574]) moved to the player's eye
    // (+E0 plus its axes * -0.353 / 0.99 / -0.345) aiming at the gate (507240 through 7D2DA0) offset
    // sideways by the yaw error (+64 * [5E5894], clamped [6280C4]..1, * [628138]), its field of view
    // from the 40F0E0 lengths (2 * atan(tan(a / 2))), rendered (484DF0, 484C90(1, 0), 449220) and
    // restored (483C10, 484DF0, 484C90(0, 1)); then +10 = -1, +1C = 2, +20 = 0. +30 = 1: the two
    // light works (4082B0 of 5E5850 / 5E5854) take +34 / +44.
    void req_a_shot_507de0(std::uint32_t o){
        const std::uint32_t mgr=u32(o+4u);if(!mgr)return;
        const std::uint32_t row=u32(mgr+0x80u);if(!row||!u32(mgr+0x7660u))return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||u32(rec)!=u32(o+8u))return;
        if(u32(o+0x20u)){
            FrameGuard fg(0x100u);const std::uint32_t S=fg.at;
            const std::uint32_t dev=u32(0x89bd60u);
            com_call(dev,0x98u,{0u,S+0x10u});
            com_call(u32(0x89bd60u),0x94u,{0u,u32(o+0x80u)});
            com_call(u32(0x89bd60u),0xc0u,{S+0x98u});
            for(std::uint32_t i=0;i<6u;++i)p32(S+0x74u+i*4u,u32(S+0x98u+i*4u));
            p32(S+0x80u,u32(o+0x58u));p32(S+0x7cu,u32(o+0x54u));
            com_call(u32(0x89bd60u),0xbcu,{S+0x74u});
            const std::uint32_t cam=u32(0x79f574u),pl=u32(0x799d18u);
            for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0x44u+q,u32(cam+0xf8u+q));p32(S+0x50u+q,u32(cam+0x104u+q));}
            p32(S+0x5cu,u32(cam+0xa4u));p32(S+0x64u,u32(cam+0xacu));
            for(std::uint32_t i=0;i<16u;++i)p32(S+0xb0u+i*4u,u32(cam+0x140u+i*4u));
            for(std::uint32_t q=0;q<12u;q+=4u){
                p32(S+0x8cu+q,u32(pl+0xe0u+q));p32(S+0x14u+q,u32(pl+0xb0u+q));p32(S+0x2cu+q,u32(pl+0xc0u+q));p32(S+0x38u+q,u32(pl+0xd0u+q));
            }
            const std::uint32_t T=S+0x20u,Q=S+0x68u;
            gscale(T,S+0x14u,from_bits(0xbeb4bc6au));
            {float s[3];for(std::uint32_t q=0;q<3u;++q)s[q]=driving::x87_float(X87(f32(S+0x8cu+q*4u))+X87(f32(T+q*4u)));for(std::uint32_t q=0;q<3u;++q)pf(Q+q*4u,s[q]);}
            gscale(T,S+0x2cu,from_bits(0x3f7d70a4u));gadd(Q,T);
            gscale(T,S+0x38u,from_bits(0xbeb0a3d7u));gadd(Q,T);
            const std::uint32_t eye=cam+0xf8u,at=cam+0x104u;
            for(std::uint32_t q=0;q<12u;q+=4u)p32(eye+q,u32(Q+q));
            call(0x507240u,{at},o);
            call(0x409f90u,{0x7d2da0u});call(0x40a7d0u,{at,at});call(0x40a010u,{});
            const std::uint32_t Up=S+0x2cu,F=S+0x38u,R=S+0x14u,G=S+0x20u;
            pf(Up,0.0f);pf(Up+4u,f32(0x62806cu));pf(Up+8u,0.0f);
            gsub(F,at,eye);gnorm(F);
            gcross_40eff0(R,Up,F);gnorm(R);
            float z=f32(o+0x64u)*f32(0x5e5894u);
            if(z>f32(0x62806cu))z=f32(0x62806cu);else if(f32(0x6280c4u)>z)z=f32(0x6280c4u);
            z*=f32(0x628138u);
            gscale(R,R,z);gadd(at,R);
            gsub(G,at,eye);
            auto len=[&](std::uint32_t v){return driving::x87_sqrt(X87(f32(v))*X87(f32(v))+X87(f32(v+4u))*X87(f32(v+4u))+X87(f32(v+8u))*X87(f32(v+8u)));};
            pf(S+0x60u,driving::x87_float(len(G)));
            const X87 ang=driving::x87_atan2(len(G)*X87(f32(0x628064u)),X87(f32(S+0x60u)));
            pf(cam+0xa4u,driving::x87_float(ang));pf(cam+0xacu,driving::x87_float(ang));
            const float half=driving::x87_float(ang*X87(f32(0x628064u)));
            const float tn=driving::x87_float(driving::x87_tan(X87(half)));
            const X87 at2=driving::x87_atan2(X87(tn),X87(1.0f));
            pf(cam+0xa0u,driving::x87_float(at2+at2));
            call(0x484df0u,{cam});call(0x484c90u,{cam,1u,0u});
            const auto photo_result=call(0x449220u,{});
            for(std::uint32_t q=0;q<12u;q+=4u){p32(eye+q,u32(S+0x44u+q));p32(at+q,u32(S+0x50u+q));}
            p32(cam+0xacu,u32(S+0x64u));p32(cam+0xa4u,u32(S+0x5cu));
            for(std::uint32_t i=0;i<16u;++i)p32(cam+0x140u+i*4u,u32(S+0xb0u+i*4u));
            call(0x483c10u,{cam});call(0x484df0u,{cam});call(0x484c90u,{cam,0u,1u});
            com_call(u32(0x89bd60u),0xbcu,{S+0x98u});
            com_call(u32(0x89bd60u),0x94u,{0u,u32(S+0x10u)});
            com_release(u32(S+0x10u));
            if(!photo_result&&u32(o+0x20u)){p32(o+0x10u,0xffffffffu);p32(o+0x1cu,2u);p32(o+0x20u,0u);}
        }
        if(u32(o+0x30u)!=1u)return;
        for(std::uint32_t i=0;i<2u;++i){
            const std::uint32_t w=call(0x4082b0u,{u32(0x5e5850u+i*4u),0u,0u})+0x28u;
            for(std::uint32_t q=0;q<16u;q+=4u)p32(w+q,u32(o+0x34u+i*0x10u+q));
        }
        p32(o+0x30u,2u);
    }
    // The request records' allocators: n zeroed elements (malloc 580253) / n constructed objects
    // (operator new 580C33, each through its constructor; 0 when out of memory); 51F6E0 / 51F750
    // free them (580BC2 / 580C38).
    std::uint32_t rec_calloc(std::uint32_t n,std::uint32_t size){
        const std::uint32_t bytes=n*size;
        const std::uint32_t p=call(0x580253u,{bytes});
        for(std::uint32_t i=0;i<bytes;++i)p8(p+i,0u);
        return p;
    }
    std::uint32_t rec_new(std::uint32_t n,std::uint32_t size,std::uint32_t ctor){
        const std::uint32_t p=call(0x580c33u,{n*size});
        if(!p)return 0u;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n);++i)call(ctor,{},p+i*size);
        return p;
    }
    // 481490 (46C260): the manager's voices stopped (4278C0 of the 3 ids at +F8, cleared) and its
    // jingle ([5B44EC + +F4 * 4]); +F0 = +EC = 0.
    void voices_off_481490(){
        for(std::uint32_t i=0;i<3u;++i){
            const std::uint16_t w=m.u16(B+0xf8u+i*2u);
            if(!w)break;
            call(0x4278c0u,{w});m.put16(B+0xf8u+i*2u,0u);
        }
        call(0x4278c0u,{m.u16(0x5b44ecu+u32(B+0xf4u)*4u)});
        p32(B+0xf0u,0u);p32(B+0xecu,0u);
    }
    // 481500 (46C270): a running row of type 0x15 / 0x17 replays its voice (0x9D8 / 0x9E1).
    void row_voice_481500(){
        const std::uint32_t row=u32(B+0x80u);if(!row)return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||u32(row+8u)!=4u)return;
        const std::uint32_t t=u32(rec);
        if(t==0x15u)call(0x424940u,{0x9d8u});else if(t==0x17u)call(0x424940u,{0x9e1u});
    }
    // 481540 (46C4C0): the 14 loaded resources (+B0 flags, ids at 64F090) released (448990); +E8 = 0.
    void resources_off_481540(){
        for(std::uint32_t i=0;i<14u;++i)
            if(u32(B+0xb0u+i*4u)==1u){call(0x448990u,{u32(0x64f090u+i*4u)});p32(B+0xb0u+i*4u,0u);}
        p32(B+0xe8u,0u);
    }
    // 4FC460(n): the manager's 24 random words +0..+5C: rand() % n each (0 when n is 0).
    void randoms_4fc460(std::uint32_t n){
        for(std::uint32_t i=0;i<24u;++i)p32(B+i*4u,n?std::uint32_t(std::int32_t(call(0x580f40u,{}))%std::int32_t(n)):0u);
    }
    // 4FC800: the 15 headline resources at +5828 drawn (465AA0), then +74E8 ticked (4659F0).
    void headline_draw_4fc800(){
        for(std::uint32_t i=0;i<15u;++i)call(0x465aa0u,{},B+0x5828u+i*0xa0u);
        call(0x4659f0u,{},B+0x74e8u);
    }
    // 4FE8E0 / 4FE900(v): the three title panels' +24 / +4 flags (+5E68 / +5F08 / +5FA8).
    void panels_24_4fe8e0(std::uint32_t v){p32(B+0x5e8cu,v);p32(B+0x5f2cu,v);p32(B+0x5fccu,v);}
    void panels_04_4fe900(std::uint32_t v){p32(B+0x5e6cu,v);p32(B+0x5f0cu,v);p32(B+0x5facu,v);}
    // 4FE920 / 4FE990: the marker sprite 0x460059 (+6048, layer 5) / 0x2B003E (+60E8, layer 6,
    // scale 1.25) at the screen point +7684 which it follows (+98 = &+7684, +9C = 1); 4FE980
    // releases +6048.
    void marker_4fe920(){
        const std::uint32_t r=B+0x6048u;
        call(0x465860u,{0x460059u,0xffffffffu,0xffffffffu,5u,0u,u32(B+0x7684u),u32(B+0x7688u),0x3f800000u,0x3f800000u,0x3f800000u,0u},r);
        p32(r+0x98u,B+0x7684u);p32(r+0x9cu,1u);
        call(0x465970u,{},r);
    }
    void marker_off_4fe980(){call(0x465250u,{},B+0x6048u);}
    void marker_4fe990(){
        const std::uint32_t r=B+0x60e8u;
        call(0x465250u,{},r);
        call(0x465860u,{0x2b003eu,0xffffffffu,0xffffffffu,6u,3u,u32(B+0x7684u),u32(B+0x7688u),0x3fa00000u,0x3fa00000u,0x3f800000u,0u},r);
        p32(r+0x98u,B+0x7684u);p32(r+0x9cu,1u);
        call(0x465970u,{},r);
    }
    // A C string written into guest memory.
    void put_text(std::uint32_t at,const char* s){for(;;++s,++at){p8(at,std::uint8_t(*s));if(!*s)break;}}
    // 4FE360: with the score display on (+7628) and its zoom +7624 above 1, the score +57FC printed
    // ([5B4A28] "%4d") at (300, 224) (4BC990(10, ...)).
    void score_text_4fe360(){
        if(!u32(B+0x7628u)||!(f32(B+0x7624u)>f32(0x62806cu)))return;
        char t[32];std::snprintf(t,sizeof t,text(0x5b4a28u).c_str(),std::int32_t(u32(B+0x57fcu)));
        put_text(Scratch,t);
        call(0x4bc990u,{0xau,0x12cu,0xe0u,Scratch});
    }
    // 4FE6C0(sprite, unused, scale, state, last): the title panel +5E68: sprite at the screen point
    // +7684 it follows (layer 5, scale 0.001 growing to scale in 0.35 s), state +75F0, +75EC = 1.
    void title_open_4fe6c0(std::uint32_t id,std::uint32_t,std::uint32_t scale,std::uint32_t state,std::uint32_t last){
        const std::uint32_t r=B+0x5e68u;
        call(0x465250u,{},r);
        call(0x465860u,{id,0xffffffffu,0xffffffffu,5u,0u,u32(B+0x7684u),u32(B+0x7688u),0x3a83126fu,0x3a83126fu,0x3f800000u,last},r);
        p32(r+0x98u,B+0x7684u);p32(r+0x9cu,1u);
        call(0x465970u,{},r);
        call(0x465310u,{scale,scale,0x3eb33333u,0u},r);
        p32(B+0x75ecu,1u);p32(B+0x75f0u,state);
    }
    // 4FF130(p, unused): a record's score block cleared (+0..+34).
    void score_clear_4ff130(std::uint32_t p){
        pf(p,0.0f);pf(p+8u,0.0f);pf(p+0xcu,0.0f);
        for(std::uint32_t f:{4u,0x10u,0x14u})p32(p+f,0u);
        for(std::uint32_t i=0;i<8u;++i)p32(p+0x18u+i*4u,0u);
    }
    // 4FF170(row): the row's points: +30 = the gap (+28 - +2C) clamped to 0..[6ADDE0]; from grade 4
    // +34 gains [6ADDE4 + +5810 * 4], the course level's [6ADDF4 + min(level, 4) * 4] (level the
    // low byte of [[7D3188] + C]) and +64 * [5B0068]; returns +34 + +30.
    std::uint32_t row_points_4ff170(std::uint32_t row){
        std::int32_t g=cvtt(f32(row+0x28u)-f32(row+0x2cu));
        p32(row+0x30u,std::uint32_t(g));
        if(g<0)p32(row+0x30u,0u);
        if(std::int32_t(u32(row+0x30u))>std::int32_t(u32(0x6adde0u)))p32(row+0x30u,u32(0x6adde0u));
        if(std::int32_t(u32(row+0x24u))>=4){
            p32(row+0x34u,u32(row+0x34u)+u32(0x6adde4u+u32(B+0x5810u)*4u));
            if(const std::uint32_t c=u32(0x7d3188u)){
                std::uint32_t lv=u32(c+0xcu)&0xffu;if(lv>=5u)lv=4u;
                p32(row+0x34u,u32(row+0x34u)+u32(0x6addf4u+lv*4u));
            }
            p32(row+0x34u,u32(row+0x34u)+std::uint32_t(cvtt(f32(row+0x64u)*f32(0x5b0068u))));
        }
        return u32(row+0x34u)+u32(row+0x30u);
    }
    // 5070B0: 5E5858's constructor (the base, then the photo state: +10 = -1, the rest 0).
    std::uint32_t ctor_5070b0(std::uint32_t o){
        p32(o,0x5ea328u);p32(o+8u,0u);
        for(std::uint32_t f:{0x7cu,0x80u,0xcu,0x18u,0x20u,0x24u,0x6cu})p32(o+f,0u);
        p32(o,0x5e5858u);p32(o+8u,0x18u);p32(o+0x10u,0xffffffffu);pf(o+0x68u,0.0f);
        return o;
    }
    // 50DAB0 / 50BEC0: 5E5D64's constructor (its 10 balloon resources +1208 built (5816BD with
    // 465160 / 465250), type 0x10, the signs cleared 50BF30) and destructor body (58165D).
    std::uint32_t ctor_50dab0(std::uint32_t o){
        p32(o,0x5ea328u);p32(o+8u,0u);
        p32(o,0x5e5d64u);
        call(0x5816bdu,{o+0x1208u,0xa0u,0xau,0x465160u,0x465250u});
        p32(o+8u,0x10u);
        sign_init_50bf30(o);
        return o;
    }
    void dtor_50bec0(std::uint32_t o){
        p32(o,0x5e5d64u);
        call(0x58165du,{o+0x1208u,0xa0u,0xau,0x465250u});
        p32(o,0x5ea328u);
    }
    // 4FB280(segment, side, out, flat) (x87): the course direction at a segment: the road quad
    // (43E570 of {side, side ? 0x65 : 0, segment}, -1), in the view (44BEA0) or side (44BEC0)
    // frame: out = the normalised step from its first to its second point (y kept from the first
    // unless flat), turned by the frame (40A820); returns the pitch atan2(dy, distance) of the
    // first and third points.
    X87 direction_4fb280(std::uint32_t seg,std::uint32_t side,std::uint32_t out,std::uint32_t flat){
        FrameGuard fg(0x70u);const std::uint32_t S=fg.at;
        p32(S+0x1cu,side);p32(S+0x20u,side?0x65u:0u);m.put16(S+0x24u,std::uint16_t(seg));
        call(0x43e570u,{S+0x2cu,S+0x1cu,0xffffffffu});
        call(0x409f90u,{u32(S+0x20u)?call(0x44bec0u,{}):call(0x44bea0u,{})});
        for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0x10u+q,u32(S+0x50u+q));p32(S+4u+q,u32(S+0x5cu+q));}
        const float d=driving::x87_float(dist_40f140(S+0x50u,S+0x68u));
        const float dy=f32(S+0x54u)-f32(S+0x6cu);
        const float pitch=driving::x87_float(driving::x87_atan2(X87(dy),X87(d)));
        if(!flat)p32(S+8u,u32(S+0x14u));
        gsub(out,S+4u,S+0x10u);gnorm(out);
        call(0x40a820u,{out,out});
        call(0x40a010u,{});
        return X87(pitch);
    }
    // 4FB090(segment, side, out, angles, lane): the road quad's point (out = its +8) and its
    // orientation (449640 of the frame X = the right edge's midpoint less the left's, Z = the far
    // midpoint less the near, Y = Z x X).
    void course_frame_4fb090(std::uint32_t seg,std::uint32_t side,std::uint32_t out,std::uint32_t angles,std::uint32_t lane){
        FrameGuard fg(0x110u);const std::uint32_t S=fg.at;
        p32(S+0x30u,side);p32(S+0x34u,side?0x65u:0u);m.put16(S+0x38u,std::uint16_t(seg));
        call(0x43e570u,{S+0xb8u,S+0x30u,lane});
        for(std::uint32_t q=0;q<12u;q+=4u)p32(out+q,u32(S+0xc0u+q));
        lerp_40f180(S+0x40u,S+0xdcu,0.5f,S+0xf4u,0.5f);
        lerp_40f180(S+0x4cu,S+0xe8u,0.5f,S+0x100u,0.5f);
        lerp_40f180(S+0x58u,S+0xdcu,0.5f,S+0xe8u,0.5f);
        lerp_40f180(S+0x64u,S+0xf4u,0.5f,S+0x100u,0.5f);
        gsub(S+0xcu,S+0x4cu,S+0x40u);gsub(S+0x24u,S+0x64u,S+0x58u);
        gnorm(S+0xcu);gnorm(S+0x24u);
        gcross_40eff0(S+0x18u,S+0x24u,S+0xcu);
        for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0x70u+q,u32(S+0xcu+q));p32(S+0x80u+q,u32(S+0x18u+q));p32(S+0x90u+q,u32(S+0x24u+q));}
        call(0x449640u,{angles,S+0x70u});
    }
    // 4FC830(n): the result panels: +5968 / +58C8 at (170, -70) (layers 2 / 3, 0.6 s), +5828 at
    // (-500, -90) (layer 4, 3 s) sliding to (30, -90) in 0.8 s; their sprites +5968 = 0x2B001F
    // (n <= 3) / 0x2B001E, and by n 0..6 the grade pairs (+58C8, +5828) 2B0031 / 2C0086 ..
    // 2B002B / 2C0082.
    void result_panels_4fc830(std::uint32_t n){
        call(0x465860u,{0u,0xffffffffu,0xffffffffu,2u,3u,0x432a0000u,0xc28c0000u,0x3f800000u,0x3f800000u,0x3f19999au,0u},B+0x5968u);
        call(0x465860u,{0u,0xffffffffu,0xffffffffu,3u,3u,0x432a0000u,0xc28c0000u,0x3f800000u,0x3f800000u,0x3f19999au,0u},B+0x58c8u);
        call(0x465860u,{0u,0xffffffffu,0xffffffffu,4u,3u,0xc3fa0000u,0xc2b40000u,0x3f800000u,0x3f800000u,0x40400000u,0u},B+0x5828u);
        p32(B+0x5968u,0x2b001eu+(std::int32_t(n)<=3?1u:0u));
        static constexpr std::uint32_t Ids[7][2]{{0x2b0031u,0x2c0086u},{0x2b0030u,0x2c0085u},{0x2b002fu,0x2c0084u},{0x2b002eu,0x2c0083u},
                                                {0x2b002du,0x2c0080u},{0x2b002cu,0x2c0081u},{0x2b002bu,0x2c0082u}};
        if(n<7u){p32(B+0x58c8u,Ids[n][0]);p32(B+0x5828u,Ids[n][1]);}
        call(0x465970u,{},B+0x5968u);call(0x465970u,{},B+0x58c8u);
        call(0x4653c0u,{0x41f00000u,0xc2b40000u,0x3f4ccccdu,0u},B+0x5828u);
        call(0x465970u,{},B+0x5828u);
    }
    // 4FDF90: the section's running total (the current section's record +3A20) while +760C is
    // shown: its icon ([5C6FE0 + section * 4] at (0, 0)), a leading "-" for negatives (5C18C4 by
    // the 42Cxxx text calls, placed by the digits), the number ("%4d", 4BC990) and, with a bonus
    // (+3A80), the 0x2B0016 mark.
    void section_total_4fdf90(){
        if(!(f32(B+0x760cu)>f32(0x619a34u)))return;
        const std::uint32_t sec=u32(B+0x7610u);
        const std::uint32_t rec=u32(B+0x100u+sec*4u)*0x74u;
        std::int32_t v=std::int32_t(u32(B+rec+0x3a20u));
        call(0x429530u,{u32(0x5c6fe0u+sec*4u),0u,0u,2u,1u});
        std::uint32_t x=0x163u;
        if(v<0){
            v=-v;
            char t[32];std::snprintf(t,sizeof t,text(0x5c2130u).c_str(),v);
            std::uint32_t at;
            if(v>=1000){at=0x154u;x=0x173u;}
            else at=0x184u-std::uint32_t(std::strlen(t))*16u;
            call(0x42ca60u,{3u});call(0x42cc60u,{0x3f800000u,0x3f800000u});call(0x42ccb0u,{1u});
            call(0x42cc00u,{at,0xc2u});call(0x42cce0u,{0x5c18c4u});
        }
        char t[32];std::snprintf(t,sizeof t,text(0x5b4a28u).c_str(),v);
        put_text(Scratch,t);
        call(0x4bc990u,{0xau,x,0xd2u,Scratch});
        const std::uint32_t rec2=u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u;
        if(u32(B+rec2+0x3a80u))call(0x429530u,{0x2b0016u,0x42200000u,0xc1200000u,2u,1u});
    }
    // 4FE0D0: the sections' grades: the panel (0x2B0060 with +68, else 0x2C006C; layer 2 while the
    // sections run (+7604 2..6), 3 at the end (7 / 8)) and per finished section its grade sprite
    // ([5E0D10 + its record's +3A3C * 4], the current one +7618 during the run) at (120, [5E0D2C +
    // i * 4]); 44C940 of the current section's +3A14 first.
    void section_grades_4fe0d0(){
        const std::uint32_t icon=u32(B+0x68u)?0x2b0060u:0x2c006cu;
        call(0x44c940u,{u32(B+u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u+0x3a14u)});
        const std::uint32_t st=u32(B+0x7604u);
        if(st>8u||st<2u)return;
        auto grade=[&](std::uint32_t i){return u32(0x5e0d10u+u32(B+u32(B+0x100u+i*4u)*0x74u+0x3a3cu)*4u);};
        if(st<=6u){
            call(0x429530u,{icon,0u,0u,2u,0u});
            const std::int32_t n=std::int32_t(u32(B+0x7604u))-2;
            for(std::int32_t i=0;i<=n;++i){
                const std::uint32_t id=i==n?u32(0x5e0d10u+u32(B+0x7618u)*4u):grade(std::uint32_t(i));
                call(0x429530u,{id,0x42f00000u,u32(0x5e0d2cu+std::uint32_t(i)*4u),4u,0u});
            }
            return;
        }
        call(0x429530u,{icon,0u,0u,3u,0u});
        for(std::int32_t i=0;i<=std::int32_t(u32(B+0x16cu));++i)
            call(0x429530u,{grade(std::uint32_t(i)),0x42f00000u,u32(0x5e0d2cu+std::uint32_t(i)*4u),4u,0u});
    }
    // 4FE440: between frames 200 and 340 of +762C the car-class sprite 0x2C004D at (500, 178)
    // with the frame of the player's class +15C (the PC's local table of 30, twice).
    void class_sprite_4fe440(){
        static constexpr std::uint32_t T[30]{0,1,7,2,8,6,3,9,4,5,10,11,12,14,13,15,0x13,0x12,0x16,0x17,0x14,0x10,0x18,0x15,0x11,0x1a,0x1d,0x1b,0x1c,0x19};
        const std::int32_t f=std::int32_t(u32(B+0x762cu));
        if(!(f>0xc8&&f<0x154))return;
        const std::uint32_t i=u32(B+0x15cu);
        call(0x429530u,{0x2c004du,0x43fa0000u,0x43320000u,3u,i<60u?T[i%30u]:0u});
    }
    // 4FDC10: the sub-section board of the current section (its record +3A18 parts): by the state
    // +75F8 (2..6 running, 7 done, 10 / 11 the end) the board ([5B0288 + 44C940(the section's
    // +3A14) * 4], the part-count icon 2C0096 / 2C0097 / 2C0098 / 2C00E4 / 2C00E6), each part's grade
    // ([5E0D10 + its +3A50 * 4], the current one +7618 while running) at (5, [5B0274 + i * 4]) and
    // its count ("%3d" of +3A28, 4BC990 at (413, [5B0258 + i * 4])); at the end 0x2C0087 (and 10:
    // [5E0CF4 + +7618 * 4]).
    void subsections_4fdc10(){
        const std::uint32_t idx=call(0x44c940u,{u32(B+u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u+0x3a14u)});
        auto rec=[&](){return u32(B+0x100u+u32(B+0x7610u)*4u)*0x74u;};
        const std::uint32_t cnt=u32(B+rec()+0x3a18u);
        if(!cnt)return;
        static constexpr std::uint32_t Icons[5]{0x2c0096u,0x2c0097u,0x2c0098u,0x2c00e4u,0x2c00e6u};
        const std::uint32_t icon=cnt-1u<5u?Icons[cnt-1u]:0x2c0098u;
        const std::uint32_t st=u32(B+0x75f8u);
        if(st>0xbu)return;
        static constexpr std::uint8_t Kind[12]{0,5,1,1,1,1,1,2,5,5,3,4};
        auto count=[&](std::uint32_t i){
            char t[16];std::snprintf(t,sizeof t,text(0x5b026cu).c_str(),std::int32_t(u32(B+rec()+i*4u+0x3a28u)));
            put_text(Scratch,t);
            call(0x4bc990u,{0xau,0x19du,u32(0x5b0258u+i*4u),Scratch});
        };
        const std::uint32_t k=Kind[st];
        if(k==1u){
            call(0x429530u,{u32(0x5b0288u+idx*4u),0u,0u,9u,0u});
            call(0x429530u,{icon,0u,0u,2u,0u});
            const std::int32_t n=std::int32_t(u32(B+0x75f8u))-2;
            for(std::int32_t i=0;i<=n;++i){
                const std::uint32_t id=i==n?u32(0x5e0d10u+u32(B+0x7618u)*4u):u32(0x5e0d10u+u32(B+rec()+std::uint32_t(i)*4u+0x3a50u)*4u);
                call(0x429530u,{id,0x40a00000u,u32(0x5b0274u+std::uint32_t(i)*4u),4u,0u});
            }
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(B+rec()+0x3a18u));++i)count(i);
        }else if(k==2u){
            call(0x429530u,{u32(0x5b0288u+idx*4u),0u,0u,9u,0u});
            call(0x429530u,{icon,0u,0u,3u,0u});
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(u32(B+rec()+0x3a18u));++i){
                call(0x429530u,{u32(0x5e0d10u+u32(B+rec()+i*4u+0x3a50u)*4u),0x40a00000u,u32(0x5b0274u+i*4u),4u,0u});
                count(i);
            }
        }else if(k==3u){
            call(0x429530u,{0x2c0087u,0u,0u,9u,0u});
            call(0x429530u,{u32(0x5e0cf4u+u32(B+0x7618u)*4u),0u,0u,4u,0u});
        }else if(k==4u)call(0x429530u,{0x2c0087u,0u,0u,9u,0u});
    }
    // A section record's hit count: its nonzero +3A64 / +3A68 / +3A6C (and +3A70 with four; +3A94
    // with five).
    std::uint32_t section_hits(std::uint32_t r,std::uint32_t n){
        const std::uint32_t b=B+r*0x74u;
        std::uint32_t h=0u;
        for(std::uint32_t i=0;i<n&&i<4u;++i)if(u32(b+0x3a64u+i*4u))++h;
        if(n>=5u&&u32(b+0x3a94u))++h;
        return h;
    }
    // 4FF210: the clean streak +5810 (the replayed +70 with +68): race 1 is clean (1) with no hits
    // in sections 0 and 1; race 2: 1 for section 2 without the first three hits, 2 when the streak
    // was 1 and none at all; race 3: likewise for section 3, 3 when it was 2 and section 3 has no
    // hit of the five.
    void streak_4ff210(){
        const std::uint32_t old=u32(B+0x5810u);
        p32(B+0x5810u,0u);
        if(u32(B+0x68u)){p32(B+0x5810u,u32(B+0x70u));return;}
        const std::uint32_t st=u32(B+0x16cu);
        if(st==1u){
            const bool clean=!section_hits(u32(B+0x100u),4u)&&!section_hits(u32(B+0x104u),4u);
            p32(B+0x5810u,clean?1u:0u);
        }else if(st==2u){
            const std::uint32_t r=u32(B+0x108u);
            p32(B+0x5810u,section_hits(r,3u)==0u?1u:0u);
            if(old==1u&&!section_hits(r,4u))p32(B+0x5810u,2u);
        }else if(st==3u){
            const std::uint32_t r=u32(B+0x10cu);
            p32(B+0x5810u,section_hits(r,3u)==0u?1u:0u);
            if(std::int32_t(old)>=1&&!section_hits(r,4u))p32(B+0x5810u,2u);
            if(old==2u&&!section_hits(r,5u))p32(B+0x5810u,3u);
        }
    }
    // A section record (the race's +100 + i * 4 index, 0x74 each from +3A14).
    std::uint32_t section_rec(std::uint32_t i){return B+u32(B+0x100u+i*4u)*0x74u;}
    // 4FF490(section): +7610 = the current race; the section's grade +3A3C = the mean of its parts'
    // grades (+3A50.., counted by the current race's parts +3A1C), and on its last part the
    // streak's best (+3A40 + streak * 4, 7 = none) takes it when higher.
    void section_grade_4ff490(std::uint32_t sec){
        p32(B+0x7610u,u32(B+0x16cu));
        const std::uint32_t cur=section_rec(u32(B+0x16cu)),R=section_rec(sec);
        float sum=0.0f;
        if(std::int32_t(u32(cur+0x3a1cu))>=0)
            for(std::uint32_t i=0;i<u32(section_rec(u32(B+0x16cu))+0x3a1cu)+1u;++i)sum=float(std::int32_t(u32(R+0x3a50u+i*4u)))+sum;
        p32(R+0x3a3cu,std::uint32_t(cvtt(sum/float(std::int32_t(u32(R+0x3a1cu))+1))));
        if(std::int32_t(u32(R+0x3a1cu))<std::int32_t(u32(R+0x3a18u))-1)return;
        const std::uint32_t slot=R+u32(B+0x5810u)*4u+0x3a40u;
        if(u32(slot)==7u||std::int32_t(u32(R+0x3a3cu))>std::int32_t(u32(slot)))p32(slot,u32(R+0x3a3cu));
    }
    // 4FFC40(row): a finished part of the current race (0..15): its points (+30 + +34) into the
    // race's total +3A20 and part +3A28, its grade +24 into +3A50, the grade counts +3A64.. rebuilt
    // (+3A64..+3A70, +3A94, +3A78, +3A7C cleared first), the section grade (4FF490) and the mean
    // grade of the races so far into +5808.
    void part_done_4ffc40(std::uint32_t row){
        const std::uint32_t s=u32(B+0x16cu);
        const std::uint32_t pts=u32(row+0x30u)+u32(row+0x34u);
        const std::int32_t n=std::int32_t(u32(section_rec(s)+0x3a1cu));
        if(std::int32_t(s)>=0&&std::int32_t(s)<=0xf){
            const std::uint32_t R=section_rec(s);
            p32(R+0x3a20u,u32(R+0x3a20u)+pts);
            p32(R+0x3a50u+std::uint32_t(n)*4u,u32(row+0x24u));
            p32(R+0x3a28u+std::uint32_t(n)*4u,pts);
            for(std::uint32_t f:{0x3a64u,0x3a68u,0x3a6cu,0x3a70u,0x3a94u,0x3a78u,0x3a7cu})p32(R+f,0u);
            for(std::int32_t i=0;i<=n;++i){
                const std::uint32_t g=u32(R+0x3a50u+std::uint32_t(i)*4u);
                p32(R+0x3a64u+g*4u,u32(R+0x3a64u+g*4u)+1u);
            }
        }
        section_grade_4ff490(u32(B+0x16cu));
        const std::int32_t t=std::int32_t(u32(B+0x16cu));
        if(t<=-1)return;
        float sum=0.0f;
        for(std::int32_t i=0;i<=t;++i)sum=float(std::int32_t(u32(section_rec(std::uint32_t(i))+0x3a3cu)))+sum;
        p32(B+0x5808u,std::uint32_t(cvtt(sum/(float(t)+f32(0x62806cu)))));
    }
    // 521A20(gate, row): a line of gate+0 special cars of kind +4 (+18 = +8) from segment +10 (+ the
    // row's first segment when +C) to +14 and fraction +18 to +1C, registered evenly (at most 250).
    void gate_line_521a20(std::uint32_t,std::uint32_t g,std::uint32_t row){
        const std::int32_t n=std::int32_t(u32(g));
        const float df=(f32(g+0x1cu)-f32(g+0x18u))/float(n);
        const float ds=float(std::int32_t(u32(g+0x14u))-std::int32_t(u32(g+0x10u)))/float(n);
        float f=f32(g+0x18u),seg=float(std::int32_t(u32(g+0x10u)));
        if(u32(g+0xcu))seg=float(std::int32_t(m.i16(row)))+seg;
        for(std::int32_t i=0;i<n;++i){
            const std::uint32_t k=u32(0x85b350u);
            if(std::int32_t(k)>=0xfa)break;
            const std::uint32_t R=0x85b358u+k*0x2cu;
            p32(R+0x10u,u32(g+4u));p32(R+0x18u,u32(g+8u));p32(R+0x14u,0xffffffffu);
            p32(R+4u,std::uint32_t(cvtt(seg)));pf(R,f);p32(R+0xcu,0u);
            f+=df;seg+=ds;
            p32(0x85b350u,k+1u);
            if(std::int32_t(k+1u)>=0xfa)break;
        }
    }
    // 521890(n): an effect by the player's car class (+11: 2/3/5 and 8/9 use 5EA2F0, the rest
    // 5EA30C): 487DD0(1) then 487D60(1, [table + n * 4]) (the player car latched once at 85B344).
    void class_effect_521890(std::uint32_t n){
        if(!(m.u8(0x85b348u)&1u)){p32(0x85b348u,u32(0x85b348u)|1u);p32(0x85b344u,u32(0x799d18u));}
        const std::uint32_t t=std::uint32_t(std::int32_t(std::int8_t(m.u8(u32(0x85b344u)+0x11u)))-2);
        static constexpr std::uint8_t K[8]{0,0,1,0,1,1,0,0};
        const std::uint32_t tbl=(t<8u&&K[t]==0u)?0x5ea2f0u:0x5ea30cu;
        call(0x487dd0u,{1u});
        call(0x487d60u,{1u,u32(tbl+n*4u)});
    }
    // 5217E0(unused, n) (a manager method): a cheer by kind n (>= 4: one of three rotating 4..6, <= 1:
    // alternating 0 / 1, else n) of the manager's set +F4 ([5EA280 + (set * 7 + i) * 4]) after
    // 45BCC0; the rotations seeded once by rand() (85B33C / 85B338, flags 85B340).
    void cheer_set_5217e0(std::uint32_t,std::uint32_t n){
        if(!(m.u8(0x85b340u)&1u)){p32(0x85b340u,u32(0x85b340u)|1u);p32(0x85b33cu,call(0x580f40u,{}));}
        if(!(m.u8(0x85b340u)&2u)){p32(0x85b340u,u32(0x85b340u)|2u);p32(0x85b338u,u32(0x85b33cu));}
        call(0x45bcc0u,{});
        std::uint32_t i=n;
        if(std::int32_t(n)>=4){p32(0x85b33cu,u32(0x85b33cu)+1u);i=u32(0x85b33cu)%3u+4u;}
        else if(std::int32_t(n)<=1){p32(0x85b338u,u32(0x85b338u)+1u);i=u32(0x85b338u)&1u;}
        call(0x45bd30u,{u32(0x5ea280u+(u32(B+0xf4u)*7u+i)*4u),0x3cu,0xau});
    }
    // 500150: the rival's car (+15C, +158 = 1): -1 when replaying (+68 = 1), else a random car of
    // the 44C930 / 44C910 roster whose class (byte [7C274E + id * 2] & 0xF) is 7, the +8 = 4 ones
    // first; -1 when none.
    void rival_500150(){
        if(u32(B+0x68u)==1u){p32(B+0x15cu,0xffffffffu);p32(B+0x158u,1u);return;}
        std::uint32_t a[256],b[256];std::uint32_t na=0,nb=0;
        const std::int32_t n=std::int32_t(call(0x44c930u,{}));
        for(std::int32_t i=0;i<n;++i){
            const std::uint32_t p=call(0x44c910u,{std::uint32_t(i)});
            if(!p)continue;
            const std::uint32_t id=u32(p);
            if((m.u8(0x7c274eu+id*2u)&0xfu)!=7u)continue;
            if(u32(p+8u)==4u){if(na<256u)a[na++]=id;}else if(nb<256u)b[nb++]=id;
        }
        if(na)p32(B+0x15cu,a[std::int32_t(call(0x580f40u,{}))%std::int32_t(na)]);
        else if(nb)p32(B+0x15cu,b[std::int32_t(call(0x580f40u,{}))%std::int32_t(nb)]);
        else p32(B+0x15cu,0xffffffffu);
        p32(B+0x158u,1u);
    }
    // 5209A0(T, out, dir) (T: +0 lateral place, +4 segment, +C side): the course point of a lateral
    // place: in the course table [780110 + side * 4] (none: (0, 0, 0) and dir (0, 1, 0)) the two
    // edge points of the segment (43D920 on the lane: 44DDC0 past the middle on a 44F0F0 road, the
    // place then rescaled by [6280B0] (less 1)) blended by the place; dir likewise from
    // [780120 + side * 4], normalised (40EF00).
    void course_point_5209a0(std::uint32_t T,std::uint32_t out,std::uint32_t dir){
        FrameGuard fg(0x40u);const std::uint32_t S=fg.at;
        const std::uint32_t side=u32(T+0xcu)?1u:0u;
        float L=f32(T);
        p32(S+0x14u,side);p32(S+0x18u,u32(T+0xcu));m.put16(S+0x1cu,m.u16(T+4u));
        const std::uint32_t table=u32(0x780110u+side*4u);
        if(!table){
            pf(out,0.0f);pf(out+4u,0.0f);pf(out+8u,0.0f);
            if(dir){pf(dir,0.0f);pf(dir+4u,f32(0x62806cu));pf(dir+8u,0.0f);}
            return;
        }
        std::uint32_t lane=0xffffffffu;
        const std::uint32_t seg=m.u16(T+4u);
        if(call(0x44f0f0u,{u32(u32(u32(0x7d3188u)+0x14u)),seg})){
            if(L>f32(0x628064u)){lane=call(0x44ddc0u,{u32(u32(u32(0x7d3188u)+0x14u)),seg});L=L*f32(0x6280b0u)-f32(0x62806cu);}
            else L=L*f32(0x6280b0u);
        }
        call(0x43d920u,{S+8u,S+0xcu,S+0x14u,lane});
        const float inv=driving::x87_float(X87(f32(0x62806cu))-X87(L));
        const std::uint32_t t1=u32(0x780110u+u32(S+0x14u)*4u);
        const std::uint32_t e1=t1+u32(S+8u)*0x40u,e2=t1+u32(S+0xcu)*0x40u;
        for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0x24u+q,u32(e1+0x24u+q));p32(S+0x30u+q,u32(e2+0x18u+q));}
        lerp_40f180(out,S+0x30u,L,S+0x24u,inv);
        if(!dir)return;
        const std::uint32_t t2=u32(0x780120u+u32(S+0x14u)*4u);
        const std::uint32_t d1=t2+u32(S+8u)*0x30u,d2=t2+u32(S+0xcu)*0x30u;
        for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0x24u+q,u32(d1+0x24u+q));p32(S+0x30u+q,u32(d2+0x18u+q));}
        lerp_40f180(dir,S+0x30u,L,S+0x24u,inv);
        call(0x40ef00u,{dir});
    }
    // 520BD0(T, out, dir): 5209A0 in the view (44BEA0) or side (44BEC0) frame (40A7D0 / 40A820).
    void course_point_view_520bd0(std::uint32_t T,std::uint32_t out,std::uint32_t dir){
        course_point_5209a0(T,out,dir);
        call(0x409f90u,{u32(T+0xcu)?call(0x44bec0u,{}):call(0x44bea0u,{})});
        call(0x40a7d0u,{out,out});
        if(dir)call(0x40a820u,{dir,dir});
        call(0x40a010u,{});
    }
    // 520C30(T, out, dir): the course point (520BD0's frame) dropped on the ground (43ED20 of side,
    // 0x400 at it, 0.5 to the side and 0.5 ahead), raised along the ground's normal by [6281C0]
    // (40A840); dir = that normal (40A8A0).
    void ground_point_520c30(std::uint32_t T,std::uint32_t out,std::uint32_t dir){
        FrameGuard fg(0x40u);const std::uint32_t S=fg.at;
        const std::uint32_t side=u32(T+0xcu)?1u:0u;
        const std::uint32_t P0=S+0x1cu,Q=S+0x10u,D=S+0x28u;
        course_point_5209a0(T,P0,0u);
        call(0x409f90u,{u32(T+0xcu)?call(0x44bec0u,{}):call(0x44bea0u,{})});
        call(0x40a7d0u,{P0,P0});
        call(0x40a010u,{});
        for(std::uint32_t q=0;q<12u;q+=4u)p32(Q+q,u32(P0+q));
        call(0x43ed20u,{side,0x400u,Q,0u,0u,0u});
        for(std::uint32_t q=0;q<12u;q+=4u)p32(out+q,u32(Q+q));
        const float half=f32(0x628064u);
        const float py=f32(out+4u)*half;
        pf(Q,f32(P0)+half);p32(Q+4u,u32(P0+4u));p32(Q+8u,u32(P0+8u));
        call(0x43ed20u,{side,0x400u,Q,0u,0u,0u});
        const float qy2=f32(Q+4u)*half;
        p32(Q,u32(P0));p32(Q+4u,u32(P0+4u));pf(Q+8u,f32(P0+8u)+half);
        call(0x43ed20u,{side,0x400u,Q,0u,0u,0u});
        pf(D,py-qy2);pf(D+4u,f32(0x628088u));pf(D+8u,py-f32(Q+4u)*half);
        call(0x40ef00u,{D});
        call(0x409f90u,{u32(T+0xcu)?call(0x44bec0u,{}):call(0x44bea0u,{})});
        const float k=f32(0x6281c0u);
        for(std::uint32_t q=0;q<12u;q+=4u)pf(out+q,f32(D+q)*k+f32(out+q));
        call(0x40a840u,{out,out});
        if(dir)call(0x40a8a0u,{dir,D});
        call(0x40a010u,{});
    }
    // 507240(out): the open gate's position (the record's gate +10, +C..+14) when the object's
    // request is current.
    void gate_position_507240(std::uint32_t o,std::uint32_t out){
        const std::uint32_t mgr=u32(o+4u);if(!mgr)return;
        const std::uint32_t row=u32(mgr+0x80u);if(!row||!u32(mgr+0x7660u))return;
        const std::uint32_t rec=u32(row+0x58u);if(!rec||u32(rec)!=u32(o+8u))return;
        const std::int32_t g=std::int32_t(u32(o+0x10u));if(g<0)return;
        const std::uint32_t e=u32(rec+0x70u)+std::uint32_t(g)*0x20u+0xcu;
        for(std::uint32_t q=0;q<12u;q+=4u)p32(out+q,u32(e+q));
    }
    // 520E60(out): spawn a special's car at its course point: P = 520C30's point + 0.6 x its
    // direction, the orientation from the segment's road quad (as 4FB090), then by the kind T+10
    // (2..14) the car fields +1C / +20 / +24 and +18 = [5EA1F0 + kind*4]; T+1C = 0.
    void spawn_520e60(std::uint32_t T,std::uint32_t out){
        FrameGuard fg(0x150u);const std::uint32_t S=fg.at;
        call(0x520c30u,{S+0x18u,S+0x88u},T);
        gscale(S+0x94u,S+0x88u,from_bits(0x3f19999au));gadd(S+0x18u,S+0x94u);
        p32(S+0x48u,0u);p32(S+0x4cu,0u);m.put16(S+0x50u,m.u16(T+4u));
        call(0x43e570u,{S+0xe8u,S+0x48u,0xffffffffu});
        lerp_40f180(S+0x58u,S+0x10cu,0.5f,S+0x124u,0.5f);
        lerp_40f180(S+0x64u,S+0x118u,0.5f,S+0x130u,0.5f);
        lerp_40f180(S+0x70u,S+0x10cu,0.5f,S+0x118u,0.5f);
        lerp_40f180(S+0x7cu,S+0x124u,0.5f,S+0x130u,0.5f);
        gsub(S+0x24u,S+0x64u,S+0x58u);gsub(S+0x3cu,S+0x7cu,S+0x70u);
        gnorm(S+0x24u);gnorm(S+0x3cu);
        gcross_40eff0(S+0x30u,S+0x3cu,S+0x24u);
        for(std::uint32_t q=0;q<12u;q+=4u){p32(S+0xa0u+q,u32(S+0x24u+q));p32(S+0xb0u+q,u32(S+0x30u+q));p32(S+0xc0u+q,u32(S+0x3cu+q));}
        call(0x449640u,{out+0xcu,S+0xa0u});
        const std::uint32_t kind=u32(T+0x10u);
        std::uint32_t a=0x14u,b=2u,d=1u;   // +24, +1C, +20 (the default: kinds 11..13 and out of range)
        switch(kind){
        case 2u:case 3u:a=0x14u;b=6u;d=5u;break;
        case 4u:a=0x14u;b=7u;d=6u;break;
        case 5u:case 8u:a=0u;b=2u;d=1u;break;
        case 6u:a=0x14u;b=0xbu;d=9u;break;
        case 7u:a=0u;b=0xau;d=8u;break;
        case 9u:a=0u;b=0xdu;d=0xbu;break;
        case 10u:case 14u:a=0u;b=0xeu;d=0xcu;break;
        default:break;
        }
        p32(out+0x24u,a);p32(out+0x1cu,b);p32(out+0x20u,d);
        p32(out+0x18u,u32(0x5ea1f0u+kind*4u));
        for(std::uint32_t q=0;q<12u;q+=4u)p32(out+q,u32(S+0x18u+q));
        if(kind==9u){p32(out+0x14u,0u);p32(out+0x10u,0u);p32(out+0xcu,0u);}
        p32(T+0x1cu,0u);
    }
    // 521420(rec): the request's announcer line: 45BCC0 stops the current one, then by the
    // record's type rec+0 (1..24, with sub-kinds rec+4 and for 16/6 the signed byte rec+8) the
    // voice 45BD30(id, 60, 15); unknown kinds say nothing.
    void announce_521420(std::uint32_t rec){
        call(0x45bcc0u,{});
        const std::uint32_t t=u32(rec),s=u32(rec+4u);
        std::uint32_t id=0u;
        switch(t){
        case 1u:id=0x177u;break;
        case 2u:id=0xe5u;break;
        case 3u:id=s==0u?0xe7u:s==1u?0x18cu:0u;break;
        case 4u:id=0x178u;break;
        case 5u:id=s==0u?0xeau:s==1u?0xebu:s==2u?0x190u:0u;break;
        case 6u:id=0x191u;break;
        case 7u:id=0xe0u;break;
        case 8u:id=0x195u;break;
        case 10u:id=0x194u;break;
        case 11u:id=s==0u?0x1a6u:s==1u?0x196u:0u;break;
        case 12u:id=0x197u;break;
        case 13u:id=0x193u;break;
        case 14u:id=0x19eu;break;
        case 15u:id=0x19au;break;
        case 16u:{
            static const std::uint16_t sub[6]{0x1a1u,0x19fu,0x1a2u,0x1a3u,0x1a0u,0x19du};
            if(s<6u)id=sub[s];
            else if(s==6u){const std::int8_t b=std::int8_t(m.u8(rec+8u));id=b==0?0x1c7u:b==1?0x1c9u:b==2?0x1c8u:0u;}
            break;}
        case 17u:id=0xeau;break;
        case 18u:id=0x23eu;break;
        case 19u:id=0x198u;break;
        case 20u:id=0xdeu;break;
        case 21u:id=0x19cu;break;
        case 22u:id=0x1a4u;break;
        case 23u:id=0x199u;break;
        case 24u:id=0x1a5u;break;
        default:break;
        }
        if(id)call(0x45bd30u,{id,0x3cu,0xfu});
    }
    // 5217C0: the announcer's fallback line (voice 0xE8, 60, 15).
    void announce_5217c0(){call(0x45bd30u,{0xe8u,0x3cu,0xfu});}
    // 5053A0(row): a row's start settings from its record (row+58): by the type the row's mode
    // +C and the four weights +10/+14 (0 / 0.25 / 0.5) and +18/+1C (0.5 / 0.75 / 1); types 11
    // (sub-kind 2) and 21 set the manager's +D8; then the record's +C = its parameter block
    // (types 5 / 2 / 16: 6AFAC0 / 6AFA30 / 6AFCD0, else 6AF9D0 + (min(sub, 1) + type*2) * 24).
    void row_start_5053a0(std::uint32_t row){
        const std::uint32_t rec=u32(row+0x58u);
        if(!rec)return;
        auto weights=[&](std::uint32_t mode,float lo,float hi){p32(row+0xcu,mode);pf(row+0x14u,lo);pf(row+0x10u,lo);pf(row+0x1cu,hi);pf(row+0x18u,hi);};
        switch(u32(rec)){
        case 5u:{
            const std::uint32_t s=u32(rec+4u);
            if(s==0u)weights(2u,0.0f,f32(0x628064u));
            else if(s==1u)weights(3u,f32(0x628064u),f32(0x62806cu));
            else if(s==2u)weights(4u,f32(0x628088u),f32(0x6282a0u));
            break;}
        case 11u:if(u32(rec+4u)==2u)p32(B+0xd8u,1u);break;
        case 18u:weights(8u,0.0f,f32(0x62806cu));break;
        case 21u:p32(B+0xd8u,1u);break;
        case 22u:weights(9u,0.0f,f32(0x62806cu));break;
        case 24u:break;
        default:weights(0u,0.0f,0.0f);break;
        }
        const std::uint32_t t=u32(rec);
        if(t==5u)p32(rec+0xcu,0x6afac0u);
        else if(t==2u)p32(rec+0xcu,0x6afa30u);
        else if(t==16u)p32(rec+0xcu,0x6afcd0u);
        else{
            std::int32_t s=std::int32_t(u32(rec+4u));if(s>=2)s=1;
            p32(rec+0xcu,0x6af9d0u+std::uint32_t(s+std::int32_t(t)*2)*24u);
        }
    }
    // 505510(lo, hi) (a manager method): whether the player's lateral place (lateral_place, on
    // the 479A70 / 44DDC0 lane when the 44F0F0 road holds, as 50BFD0) lies strictly in (lo, hi).
    std::uint32_t player_between_505510(float lo,float hi){
        FrameGuard fg(0x60u);const std::uint32_t S=fg.at;
        const std::uint32_t pc=u32(B+0x7660u);
        std::uint32_t at=0xffffffffu;
        if(call(0x44f0f0u,{u32(u32(u32(0x7d3188u)+0x14u)),m.u16(pc+0x64u)})){
            call(0x409f90u,{call(0x44bed0u,{0u})});
            call(0x40a840u,{S+0x40u,pc+0x14u});
            call(0x40a010u,{});
            if(!call(0x479a70u,{S+0x40u,pc+0x5cu,0u,3u}))
                at=call(0x44ddc0u,{u32(u32(u32(0x7d3188u)+0x14u)),m.u16(u32(B+0x7660u)+0x64u)});
        }
        const float t=lateral_place(u32(B+0x7660u),S,at);
        return t>lo&&hi>t?1u:0u;
    }
    // 50C1A0(pos, dir, mode, n, angle, size, wide, tail) (a request object's method): draw the
    // number n (up to three digit cells; the hundreds cell holds n / 100) along dir about pos with
    // 4295D0. The cell width W = size * 1.25, grown by the player's distance past 125
    // ((d - 125) / 100, at most 1; pos is pushed along dir by (cells + wide) * that * -1.5 / 1.5
    // for modes 1 / 2 and up by 2x it, which below a 2.6 size also replaces the growth). The
    // digits (5E5D20 / negative 5E5CF8) follow a lead glyph when tail (0x460019 at angle + pi/4)
    // or wide (0x460019, negative 0x46000E) is set.
    void number_50c1a0(std::uint32_t o,std::uint32_t pos,std::uint32_t dir,std::uint32_t mode,std::int32_t n,
                       std::uint32_t angle,std::uint32_t size,std::uint32_t wide,std::uint32_t tail){
        FrameGuard fg(0x60u);const std::uint32_t S=fg.at,V=S+0x38u,At=S+0x20u,V0=S+0x44u;
        std::int32_t a=n<0?-n:n;
        std::int32_t cells,dg[3]{0,0,0};
        if(a>=100){const std::int32_t h=a/100,t=(a%100)/10;cells=3;dg[0]=h;dg[1]=t;dg[2]=a-(t+h*10)*10;}
        else if(a>=10){cells=2;dg[0]=a/10;dg[1]=a%10;}
        else{cells=1;dg[0]=a;}
        p32(V0,0u);p32(V0+4u,0u);p32(V0+8u,0u);
        float W=from_bits(size)*f32(0x5b43ecu);
        const std::uint32_t pc=u32(u32(o+4u)+0x7660u);
        if(pc){
            const float d=driving::x87_float(dist_40f140(pos,pc+0x14u));
            float g=0.0f;
            if(d>f32(0x5e5d94u)){
                float t=(d-f32(0x5e5d94u))*f32(0x6281c0u);
                if(t>f32(0x62806cu))t=f32(0x62806cu);
                const std::int32_t e=cells+(wide?1:0);
                float push=0.0f;
                if(mode==1u)push=float(e)*t*f32(0x5b4444u);
                else if(mode==2u)push=float(e)*t*f32(0x5b005cu);
                gscale(V0,dir,push);gadd(pos,V0);
                const float up=t*f32(0x6280b0u);
                pf(pos+4u,f32(pos+4u)+up);
                if(f32(0x5e5d90u)>from_bits(size))t=up;
                g=t;
            }
            W=(g+f32(0x62806cu))*W;
        }
        float Wd=float(cells)*W;
        if(wide)Wd=Wd+W;
        const float half=Wd*f32(0x628064u);
        std::uint32_t lead=0u;
        auto glyph=[&](std::uint32_t id,std::uint32_t ang){call(0x4295d0u,{id,At,0xffffffffu,0u,size,0u,ang,1u,0x3f000000u});};
        if(tail||wide){
            lead=1u;
            gscale(V,dir,half-Wd*f32(0x628088u));gsub(At,pos,V);
            pf(At+4u,f32(At+4u)+f32(0x628064u));
            if(tail){const float r=from_bits(angle)+f32(0x5c4020u);std::uint32_t rb;std::memcpy(&rb,&r,4);glyph(0x460019u,rb);}
            else glyph(n>=0?0x460019u:0x46000eu,angle);
        }
        if(cells<=0)return;
        const float h0=half-Wd*f32(0x628088u);
        for(std::int32_t i=0;i<cells;++i){
            gscale(V,dir,float(i+std::int32_t(lead))*W-h0);
            for(std::uint32_t q=0;q<12u;q+=4u)pf(At+q,driving::x87_float(X87(f32(pos+q))+X87(f32(V+q))));
            pf(At+4u,f32(At+4u)+f32(0x628064u));
            glyph(u32((n>=0?0x5e5d20u:0x5e5cf8u)+std::uint32_t(dg[i])*4u),angle);
        }
    }
    // 4FBBB0(entry, prev): spawn the entry's traffic car: the first free slot of the traffic
    // range (79FB48 & 3 clear, 440370 no) (none, or the slot 0x19A: 0); its place = the player's
    // +5C with the segment entry+8 + B+7634 (or, in follow mode +7658 = 1, the 4FBB30 car's
    // segment shifted by the entries' gap) and the lane entry+A + 1; no 470240 place: the entry
    // is done (B+7638 counts it). Else 440110(slot, 0x59), B+763C counts it, and 46E830 builds
    // the car with the model by the kind entry+4 (0/1: 0x2B; 2: 0x1F; 3/4 (or entry+C set): the
    // course's model tables 5E0C34 / 5E0C50 (course 0x1A) / 5E0C6C (the type 16/6 rows)) and
    // its colour (slot % 2 / 3, 2 for the type 3/1 rows); then its fields.
    std::uint32_t spawn_car_4fbbb0(std::uint32_t ep,std::uint32_t prev){
        FrameGuard fg(0x40u);const std::uint32_t S=fg.at;
        std::uint32_t flag=0u,slot=prev;
        std::int32_t i=0;
        const std::int32_t n=std::int32_t(u32(0x680ad8u));
        if(n>0){
            for(;;){
                slot=u32(0x680ad4u)+std::uint32_t(i)+8u;
                if(!(m.u8(slot+0x79fb48u)&3u)&&!call(0x440370u,{slot}))break;
                if(++i>=std::int32_t(u32(0x680ad8u)))break;
            }
        }
        if(i==std::int32_t(u32(0x680ad8u))||slot==0x19au)return 0u;
        const std::uint32_t pc=u32(B+0x7660u);
        const std::uint16_t seg=m.u16(ep+8u);
        for(std::uint32_t q=0;q<16u;q+=4u)p32(S+0x30u+q,u32(pc+0x5cu+q));
        m.put16(S+0x38u,std::uint16_t(m.u16(B+0x7634u)+seg));
        p8(S+0x3au,std::uint8_t(m.u8(ep+0xau)+1u));
        if(u32(B+0x7658u)==1u&&prev!=ep){
            const std::uint32_t r=call(0x4fbb30u,{},B);
            if(r)m.put16(S+0x38u,std::uint16_t(m.u16(r+0x64u)-m.u16(prev+8u)+seg));
        }
        if(!call(0x470240u,{S+0x30u,0u,S+0x24u,S+0x18u,S+0x14u})){
            p32(ep,1u);p32(B+0x7638u,u32(B+0x7638u)+1u);
            return 1u;
        }
        call(0x440110u,{slot,0x59u});
        p32(B+0x763cu,u32(B+0x763cu)+1u);
        const std::uint32_t car=u32(slot*0x3cu+0x799b38u);
        std::uint32_t kind=u32(ep+4u);
        const std::uint32_t R=u32(B+0x80u);
        if(R){
            const std::uint32_t rec=u32(R+0x58u),t=u32(rec);
            if(t==3u&&u32(rec+4u)==1u)kind=0u;
            if(t==16u&&u32(rec+4u)==6u){
                flag=1u;
                if(std::uint32_t(m.u8(ep+0xbu))==std::uint32_t(m.u16(rec+0x78u))+3u)m.put16(rec+0x7au,std::uint16_t(m.u16(rec+0x7au)+1u));
            }
        }
        if(m.u8(ep+0xcu))kind=3u;
        std::uint32_t model=prev;
        const auto colour=[&](std::int32_t k){flag=(flag&~0xffu)|(std::uint32_t(std::int32_t(std::int8_t(slot&0xffu))%k)&0xffu);};
        const auto two_b=[&](){   // 4FBD6A: 0x2B
            const std::uint32_t Rr=u32(B+0x80u);
            if(Rr){const std::uint32_t rec=u32(Rr+0x58u);if(u32(rec)==3u&&u32(rec+4u)==1u){flag=(flag&~0xffu)|2u;return;}}
            flag=(flag&~0xffu)|(std::uint32_t(std::int32_t(slot)%2)&0xffu);
        };
        if(kind<=1u){model=0x2bu;two_b();}
        else if(kind==2u){model=0x1fu;colour(3);}
        else{
            if(kind<=4u){
                if(flag)model=u32(0x5e0c6cu+(std::uint32_t(std::int32_t(slot)%3))*4u);
                else if(call(0x44dc50u,{u32(pc+0x68u)})==0x1au)model=u32(0x5e0c50u+(std::uint32_t(std::int32_t(slot)%7))*4u);
                else{const std::int32_t d=u32(0x78024cu)==1u?6:7;model=u32(0x5e0c34u+(std::uint32_t(std::int32_t(slot)%d))*4u);}
            }
            if(model==0x26u)colour(2);
            else if(model==0x2bu)two_b();
            else colour(3);
        }
        const std::uint32_t at=std::uint32_t(m.u16(u32(B+0x7660u)+0x25eu)+m.u16(ep+8u))&0xffffu;
        call_stack(0x46e830u,{car,slot,model,flag,u32(S+0x24u),u32(S+0x28u),u32(S+0x2cu),u32(S+0x18u),u32(S+0x1cu),u32(S+0x20u),
                        u32(S+0x14u),S+0x30u,0u,at,1u});
        m.put16(car+0xb70u,std::uint16_t(slot*0x25u));
        p32(car+0xc5cu,u32(car+0xc5cu)|0x40000u);
        p32(car+0x324u,kind);
        m.put16(car+0xb62u,0x3cu);
        if(!u32(B+0x7640u)){
            p32(car+0xb58u,0x12u);p32(car+0xb5cu,0x12u);pf(car+0x1c4u,0.0f);p32(car+0x1f4u,0u);
        }else{
            call(0x470240u,{car+0x5cu,0u,S+0x24u,S+0x18u,S+0x14u});
            p32(car+0x1c4u,u32(S+0x14u));
            p32(car+0x1f4u,std::uint32_t(driving::x87_ftol32(X87(f32(S+0x14u))*X87(f32(0x5a460cu)))));
            p32(car+0xb58u,0u);
        }
        p32(car+0xd10u,m.u8(ep+0xbu));
        p32(car+0xd14u,m.u8(ep+0xcu));
        p32(car+0xd18u,u32(ep+0x10u));
        if(m.u8(ep+0xcu)==1u)m.put16(car+0xb66u,0u);
        p32(ep,1u);
        return 1u;
    }
    // 505E90(row, lanes) (a manager method): draw the row's lane strip (modes +C 1..8): the fade
    // +3A0C steps by +184 x +3A10 within [0, 1] (the step then stops); the colour 5E5818[mode]
    // with its alpha x the fade; untextured diffuse blending (stage states, render states 1B /
    // 13 / 14 / 18 / E / 3C saved and restored), FVF 2. On a rebuild (+3A08 = 1) the strip
    // B+1A4 (two points per segment, at most 0x258 + 1 segments) is the course between the
    // row's +10..+14 (low) and +18..+1C (high) bounds (mode 7 with lanes: lanes[i] +- [5E5840]),
    // each point ground-snapped (43ED20) and lifted by 0.07 x the course normal; then
    // DrawPrimitiveUP(TRIANGLESTRIP, 2 x segments, B+1A4, 12).
    void lane_strip_505e90(std::uint32_t row,std::uint32_t lanes){
        const std::uint32_t mode=u32(row+0xcu);
        if(mode==0u||mode==9u)return;
        FrameGuard fg(0xa0u);const std::uint32_t S=fg.at;
        {
            const float rate=f32(B+0x3a10u);
            if(rate>0.0f||0.0f>rate){
                const float v=f32(B+0x184u)*rate+f32(B+0x3a0cu);
                pf(B+0x3a0cu,v);
                if(v>f32(0x62806cu)){pf(B+0x3a0cu,f32(0x62806cu));pf(B+0x3a10u,0.0f);}
                else if(0.0f>v){pf(B+0x3a0cu,0.0f);pf(B+0x3a10u,0.0f);}
            }
        }
        const std::uint32_t col=u32(0x5e5818u+mode*4u);
        const std::int32_t alpha=driving::x87_ftol32(X87(std::int32_t(col>>24))*X87(f32(B+0x3a0cu)));
        const std::uint32_t argb=(std::uint32_t(alpha)<<24)|(col&0xffffffu);
        const auto dev=[&]{return u32(0x89bd60u);};
        com_call(dev(),0x10cu,{0u,5u,3u});com_call(dev(),0x10cu,{0u,2u,3u});
        com_call(dev(),0x10cu,{0u,1u,2u});com_call(dev(),0x10cu,{0u,4u,2u});
        com_call(dev(),0x10cu,{1u,1u,1u});com_call(dev(),0x10cu,{1u,4u,1u});
        static const std::uint32_t states[6]{0x1bu,0x13u,0x14u,0x18u,0xeu,0x3cu};
        const std::uint32_t saved[6]{S+0x70u,S+0x48u,S+0x50u,S+0x78u,S+0x60u,S+0x3cu};
        for(int i=0;i<6;++i)com_call(dev(),0xe8u,{states[i],saved[i]});
        const std::uint32_t values[6]{1u,5u,6u,0u,0u,argb};
        for(int i=0;i<6;++i)com_call(dev(),0xe4u,{states[i],values[i]});
        com_call(dev(),0x164u,{2u});
        com_call(dev(),0x170u,{0u});
        com_call(dev(),0x104u,{0u,0u});
        call(0x409f30u,{});
        call(0x409e00u,{6u});
        if(u32(B+0x3a08u)==1u){
            const std::int32_t r0=m.i16(row),r1=m.i16(row+2u);
            std::uint32_t count=std::uint32_t(r1-r0);if(count>0x258u)count=0x258u;
            float lo=f32(row+0x10u),hi=f32(row+0x18u);
            const float len=float(r1-r0);
            const float dlo=(f32(row+0x14u)-f32(row+0x10u))/len,dhi=(f32(row+0x1cu)-f32(row+0x18u))/len;
            const std::uint32_t K=S+0x94u,A1=S+0x38u,A2=S+0x40u,Q1=S+0x2cu,Q2=S+0x20u,N1=S+0x7cu,N2=S+0x88u,C=S+0x54u,C2=S+0x64u;
            p32(K,0u);p32(K+4u,0u);
            std::uint32_t lane=lanes+4u,v=B+0x1a4u;
            for(std::uint32_t i=0;i<=count;++i,lane+=8u,v+=0x18u){
                m.put16(K+8u,std::uint16_t(m.u16(row)+std::uint16_t(i)));
                call(0x43d920u,{A1,A2,K,0xffffffffu});
                call(0x43d1d0u,{u32(A1),0u,C,C,C,Q1});
                call(0x43d1d0u,{u32(A2),0u,C,C,Q2,C});
                call(0x43d2d0u,{u32(A1),0u,C2,C2,C2,N1});
                call(0x43d2d0u,{u32(A2),0u,C2,C2,N2,C2});
                const bool fixed=mode==7u&&lanes!=0u;
                if(fixed){const float x=f32(lane);lo=x-f32(0x5e5840u);hi=x+f32(0x5e5840u);}
                const std::uint32_t w=v+0xcu;
                lerp_40f180(w,Q2,hi,Q1,f32(0x62806cu)-hi);
                lerp_40f180(v,Q2,lo,Q1,f32(0x62806cu)-lo);
                for(std::uint32_t q=0;q<12u;q+=4u){p32(Q1+q,u32(v+q));p32(Q2+q,u32(w+q));}
                if(!call(0x43ed20u,{0u,0x400u,Q1,0u,0u,0u}))for(std::uint32_t q=0;q<12u;q+=4u)p32(v+q,u32(Q1+q));
                if(!call(0x43ed20u,{0u,0x400u,Q2,0u,0u,0u}))for(std::uint32_t q=0;q<12u;q+=4u)p32(w+q,u32(Q2+q));
                gscale(N1,N1,from_bits(0x3d8f5c29u));gscale(N2,N2,from_bits(0x3d8f5c29u));
                gadd(v,N1);gadd(w,N2);
                if(!fixed){lo=dlo+lo;hi=dhi+hi;}
            }
            pf(B+0x3a0cu,0.0f);p32(B+0x3a08u,0u);pf(B+0x3a10u,f32(0x628064u));
        }
        com_call(dev(),0x14cu,{5u,std::uint32_t(m.i16(row+2u)-m.i16(row))*2u,B+0x1a4u,0xcu});
        call(0x40a010u,{});
        call(0x410670u,{});
        for(int i=0;i<6;++i)com_call(dev(),0xe4u,{states[i],u32(saved[i])});
    }
    // 5064E0(row, lanes, count) (a manager method): the mode-9 row's lane strips: the fade and
    // render setup of 505E90 (with stage 0 state 5 first set to 0). On a rebuild (+3A08 = 1) each
    // lane (0x18 bytes: segments +0..+4 from the row's start, widths +8 / +C) adds to the shared
    // strip B+1A4 (vertex count [854D1C], primitives [854D18]): per segment its two points from
    // the course edges (43D1D0) placed by the width (+8 at the first segment, +C at the last, the
    // edges themselves between), ground-snapped and lifted by 0.07 x the normals; lanes are
    // joined by degenerate vertices (the previous lane's last point, then the first point twice).
    void lane_strips_5064e0(std::uint32_t row,std::uint32_t lanes,std::int32_t count){
        if(u32(row+0xcu)!=9u||!lanes)return;
        FrameGuard fg(0xf0u);const std::uint32_t F=fg.at;
        const auto E=[&](std::uint32_t x){return F+0xf0u-x;};
        {
            const float rate=f32(B+0x3a10u);
            if(rate>0.0f||0.0f>rate){
                const float v=f32(B+0x184u)*rate+f32(B+0x3a0cu);
                pf(B+0x3a0cu,v);
                if(v>f32(0x62806cu)){pf(B+0x3a0cu,f32(0x62806cu));pf(B+0x3a10u,0.0f);}
                else if(0.0f>v){pf(B+0x3a0cu,0.0f);pf(B+0x3a10u,0.0f);}
            }
        }
        const std::uint32_t col=u32(0x5e5818u+u32(row+0xcu)*4u);
        const std::int32_t alpha=driving::x87_ftol32(X87(std::int32_t(col>>24))*X87(f32(B+0x3a0cu)));
        const std::uint32_t argb=(std::uint32_t(alpha)<<24)|(col&0xffffffu);
        const auto dev=[&]{return u32(0x89bd60u);};
        com_call(dev(),0x10cu,{0u,5u,0u});com_call(dev(),0x10cu,{0u,5u,3u});com_call(dev(),0x10cu,{0u,2u,3u});
        com_call(dev(),0x10cu,{0u,1u,2u});com_call(dev(),0x10cu,{0u,4u,2u});
        com_call(dev(),0x10cu,{1u,1u,1u});com_call(dev(),0x10cu,{1u,4u,1u});
        static const std::uint32_t states[6]{0x1bu,0x13u,0x14u,0x18u,0xeu,0x3cu};
        const std::uint32_t saved[6]{E(0x28u),E(0x3cu),E(0x30u),E(0x24u),E(0x34u),E(0x48u)};
        for(int i=0;i<6;++i)com_call(dev(),0xe8u,{states[i],saved[i]});
        const std::uint32_t values[6]{1u,5u,6u,0u,0u,argb};
        for(int i=0;i<6;++i)com_call(dev(),0xe4u,{states[i],values[i]});
        com_call(dev(),0x164u,{2u});
        com_call(dev(),0x170u,{0u});
        com_call(dev(),0x104u,{0u,0u});
        call(0x409f30u,{});
        call(0x409e00u,{6u});
        if(u32(B+0x3a08u)==1u){
            p32(0x854d1cu,0u);p32(0x854d18u,0u);
            const std::uint32_t K=E(0x10u),A1=E(0xd8u),A2=E(0xd4u),D=E(0xe8u),C=E(0x58u),N1=E(0xc4u),N2=E(0xd0u);
            const std::uint32_t P1a=E(0xb8u),P1b=E(0xacu),P1c=E(0xa0u),P1d=E(0x94u),P2a=E(0x88u),P2b=E(0x7cu),P2c=E(0x70u),P2d=E(0x64u);
            p32(K,0u);p32(K+4u,0u);
            std::uint32_t lastx=u32(E(0x1cu));   // the previous lane's last point (x in a register)
            const auto vert=[&](std::uint32_t n){return B+(n*3u+0x69u)*4u;};
            const auto copy3=[&](std::uint32_t d,std::uint32_t s){for(std::uint32_t q=0;q<12u;q+=4u)p32(d+q,u32(s+q));};
            const auto edges=[&]{
                call(0x43d1d0u,{u32(A1),0u,P1a,P1b,P1c,P1d});
                call(0x43d1d0u,{u32(A2),0u,P2a,P2b,P2c,P2d});
                call(0x43d2d0u,{u32(A1),0u,C,C,C,N1});
                call(0x43d2d0u,{u32(A2),0u,C,C,N2,C});
            };
            const auto widths=[&](std::uint32_t vi,std::uint32_t vb,float w){
                gsub(D,P1a,P1d);gscale(D,D,w);
                for(std::uint32_t q=0;q<12u;q+=4u)pf(vi+q,driving::x87_float(X87(f32(P1d+q))+X87(f32(D+q))));
                gsub(D,P2b,P2c);gscale(D,D,w);
                for(std::uint32_t q=0;q<12u;q+=4u)pf(vb+q,driving::x87_float(X87(f32(P2c+q))+X87(f32(D+q))));
            };
            const auto snap=[&](std::uint32_t vi,std::uint32_t vb){
                copy3(P1a,vi);copy3(P1b,vb);
                if(!call(0x43ed20u,{0u,0x400u,P1a,0u,0u,0u}))copy3(vi,P1a);
                if(!call(0x43ed20u,{0u,0x400u,P1b,0u,0u,0u}))copy3(vb,P1b);
            };
            const auto lift=[&](std::uint32_t vi,std::uint32_t vb){
                gscale(N1,N1,from_bits(0x3d8f5c29u));gscale(N2,N2,from_bits(0x3d8f5c29u));
                gadd(vi,N1);gadd(vb,N2);
            };
            for(std::int32_t k=0;k<count;++k){
                const std::uint32_t L=lanes+std::uint32_t(k)*0x18u;
                const std::int32_t len=std::int32_t(u32(L+4u)-u32(L));
                const std::int32_t base=std::int32_t(m.i16(row))+std::int32_t(u32(L));
                for(std::int32_t i=0;i<=len;++i){
                    m.put16(K+8u,std::uint16_t(base+i));
                    call(0x43d920u,{A1,A2,K,0xffffffffu});
                    std::uint32_t vi=u32(0x854d1cu),vb=vi+1u;
                    p32(0x854d1cu,vi+2u);
                    edges();
                    if(i==0){
                        std::uint32_t j0=0u,j1=0u;
                        if(std::int32_t(u32(0x854d18u))>0){
                            for(std::uint32_t v:{vi,vb}){p32(vert(v),lastx);p32(vert(v)+4u,u32(E(0x18u)));p32(vert(v)+8u,u32(E(0x14u)));}
                            const std::uint32_t n=u32(0x854d1cu);
                            j0=n;j1=n+1u;
                            p32(0x854d18u,u32(0x854d18u)+1u);
                            p32(0x854d1cu,n+2u);
                            vi=n+2u;vb=n+3u;
                        }
                        widths(vert(vi),vert(vb),f32(L+8u));
                        snap(vert(vi),vert(vb));
                        lift(vert(vi),vert(vb));
                        if(std::int32_t(u32(0x854d18u))>0){
                            p32(0x854d1cu,u32(0x854d1cu)+2u);
                            copy3(vert(j0),vert(vi));copy3(vert(j1),vert(vi));
                            p32(0x854d18u,u32(0x854d18u)+2u);
                        }
                    }else if(i==len){
                        copy3(vert(vi),P1d);copy3(vert(vb),P2c);
                        snap(vert(vi),vert(vb));
                        lift(vert(vi),vert(vb));
                        p32(0x854d18u,u32(0x854d18u)+1u);
                        const std::uint32_t n=u32(0x854d1cu);
                        vi=n;vb=n+1u;p32(0x854d1cu,n+2u);
                        edges();
                        widths(vert(vi),vert(vb),f32(L+0xcu));
                        snap(vert(vi),vert(vb));
                        lift(vert(vi),vert(vb));
                        lastx=u32(vert(vi));p32(E(0x18u),u32(vert(vi)+4u));p32(E(0x14u),u32(vert(vi)+8u));
                        p32(0x854d18u,u32(0x854d18u)+1u);
                    }else{
                        copy3(vert(vi),P1d);copy3(vert(vb),P2c);
                        snap(vert(vi),vert(vb));
                        p32(0x854d18u,u32(0x854d18u)+1u);
                        lift(vert(vi),vert(vb));
                    }
                }
            }
            pf(B+0x3a0cu,0.0f);p32(B+0x3a08u,0u);pf(B+0x3a10u,f32(0x628064u));
        }
        com_call(dev(),0x14cu,{5u,u32(0x854d18u)*2u,B+0x1a4u,0xcu});
        call(0x40a010u,{});
        call(0x410670u,{});
        for(int i=0;i<6;++i)com_call(dev(),0xe4u,{states[i],u32(saved[i])});
    }
    // 481BC0 (46C250): the race intro announcer, a state machine on B+EC: 0 collects up to the
    // requests' lines (B+F8 words, count +F0; one per distinct line, OR'd with the slot's prefix
    // 64F0C8[n]) from each request record's type (13 / 16: a random variant kept in rec+8);
    // 1 plays them in turn (427700 0 = played); 2 plays the closing line 5B44EC[+F4] (random of
    // 4), then 3. Returns 0 when idle or done.
    std::uint32_t intro_voices_481bc0(){
        const std::int32_t st=std::int32_t(u32(B+0xecu));
        if(st>2)return 0u;
        if(st==2){
            if(call(0x427700u,{m.u16(0x5b44ecu+u32(B+0xf4u)*4u)}))return 1u;
            p32(B+0xecu,3u);return 0u;
        }
        if(st==1){
            const std::uint32_t n=u32(B+0xf0u);
            const std::uint16_t w=m.u16(B+n*2u+0xf8u);
            if(std::int32_t(n)<3&&w){
                if(call(0x427700u,{w}))return 1u;
                p32(B+0xf0u,n+1u);return 1u;
            }
            p32(B+0xecu,2u);
            p32(B+0xf4u,std::uint32_t(std::int32_t(call(0x580f40u,{}))%4));
            return 1u;
        }
        if(st!=0)return 1u;
        const std::uint32_t list=u32(B+0x7cu);
        std::uint32_t node=u32(list+0xcu);
        p32(list+0x14u,node);
        if(!node||!u32(node)){p32(B+0xecu,2u);m.put16(B+0xf8u,0u);return 0u;}
        const auto rnd=[&](std::int32_t k){return std::int32_t(call(0x580f40u,{}))%k;};
        do{
            const std::uint32_t rec=u32(u32(node)+0x58u);
            std::uint32_t id=0u;
            switch(u32(rec)){
            case 1u:id=0x808au;break;
            case 2u:id=0x8087u;break;
            case 3u:id=0x8088u;break;
            case 4u:id=0x8089u;break;
            case 5u:id=0x808bu;break;
            case 6u:id=0x808cu;break;
            case 7u:id=0x808du;break;
            case 8u:id=0x808eu;break;
            case 10u:id=0x8084u;break;
            case 11u:{const std::uint32_t s=u32(rec+4u);id=s==0u?0x80a5u:s==1u?0x8072u:0u;break;}
            case 12u:id=0x808fu;break;
            case 13u:{const std::int32_t r=rnd(6);p8(rec+8u,std::uint8_t(r));id=0x806cu+std::uint32_t(std::int8_t(r));break;}
            case 14u:id=0x8091u;break;
            case 15u:id=0x8073u;break;
            case 16u:
                switch(u32(rec+4u)){
                case 0u:id=0x807eu;break;
                case 1u:id=0x807fu;break;
                case 2u:{
                    const std::uint32_t L=u32(B+0x7cu);
                    const std::uint32_t a=u32(L+0xcu)?u32(u32(L+0xcu)):0u,b=u32(L+0x10u)?u32(u32(L+0x10u)):0u;
                    if(a==b){id=0x8074u;p8(rec+8u,0xffu);}
                    else{
                        static const std::uint16_t v[7]{0x8076u,0x8077u,0x8078u,0x8079u,0x807au,0x807bu,0x807cu};
                        const std::int32_t r=rnd(7);p8(rec+8u,std::uint8_t(r));
                        if(std::uint32_t(std::int32_t(std::int8_t(r)))<=6u)id=v[std::int8_t(r)];
                    }
                    break;}
                case 3u:id=0x8080u;break;
                case 4u:id=0x8081u;break;
                case 5u:id=0x807du;break;
                case 6u:id=0x8082u;p8(rec+8u,std::uint8_t(rnd(3)));break;
                default:break;
                }
                break;
            case 17u:id=0x8092u;break;
            case 18u:id=0x8094u;break;
            case 19u:id=0x8085u;break;
            case 20u:id=0x8090u;break;
            case 21u:id=0x8083u;break;
            case 22u:id=0x8093u;break;
            case 23u:id=0x8086u;break;
            case 24u:id=0x8095u;break;
            default:break;
            }
            if(id){
                const std::uint32_t n=u32(B+0xf0u);
                bool dup=false;
                for(std::int32_t j=0;j<std::int32_t(u32(B+0xf0u));++j)
                    if((m.u16(B+0xf8u+std::uint32_t(j)*2u)&0x80ffu)==id){dup=true;break;}
                if(!dup){m.put16(B+n*2u+0xf8u,std::uint16_t(m.u16(0x64f0c8u+n*2u)|id));p32(B+0xf0u,n+1u);}
            }
            const std::uint32_t L=u32(B+0x7cu),it=u32(L+0x14u);
            if(!it)break;
            node=u32(it+4u);p32(L+0x14u,node);
        }while(node&&u32(node));
        const std::uint32_t n=u32(B+0xf0u);
        if(std::int32_t(n)<3)m.put16(B+n*2u+0xf8u,0u);
        p32(B+0xecu,u32(B+0xecu)+1u);p32(B+0xf0u,0u);
        return 1u;
    }
    // 482340 (a manager method): with the request list B+78, build one request object of each
    // of the 24 classes (operator new 5802CF + constructor; the class 24 photo also kept in
    // B+88), its +4 = B, appended to the list (4820B0).
    void build_requests_482340(){
        if(!u32(B+0x78u))return;
        static const std::uint32_t cls[24][2]{
            {0xcu,0x512f50u},{0xcu,0x512c90u},{0x10u,0x512950u},{0xcu,0x512730u},{0x10u,0x5124c0u},{0x14u,0x512190u},
            {0x24u,0x511ea0u},{0x1cu,0x511ac0u},{0x139cu,0x511370u},{0x14u,0x510f40u},{0x1cu,0x5109e0u},{0x10u,0x510600u},
            {0x44u,0x50fab0u},{0x10u,0x50f170u},{0x14u,0x50ed70u},{0x1860u,0x50dab0u},{0x20u,0x50b730u},{0x10u,0x50b4a0u},
            {0x14u,0x50ad70u},{0x474u,0x509cd0u},{0x1cu,0x509670u},{0x38u,0x508a90u},{0x1f58u,0x508490u},{0x84u,0x5070b0u}};
        for(std::uint32_t t=1;t<25u;++t){
            const std::uint32_t mem=call(0x5802cfu,{cls[t-1][0]});
            const std::uint32_t o=mem?call(cls[t-1][1],{},mem):0u;
            if(t==24u)p32(B+0x88u,o);
            if(!o)continue;
            p32(o+4u,B);
            call(0x4820b0u,{o},u32(B+0x78u));
        }
    }
    // 481A40 (46C220, the HUD panel): with a result showing (+7604 / +7628) the section grades
    // 4FE0D0 and score text 4FE360; outside mode 0x14 the request objects' displays (vtable
    // +14), the up to five course names 4BB9E0(n, [+3A24 + course*0x74]), the counter icon by
    // the panel kind +74 (0x460064 / 0x2C006D / 0x460063, value min(+5800 / 37, 99)) and the
    // "%4d" +5800 text at (518, 434), 4FDC10, 4FDF90, then with +154 4FE440; always 4FC800.
    void hud_panel_481a40(){
        if(u32(B+0x7604u)||u32(B+0x7628u)){call(0x4fe0d0u,{},B);call(0x4fe360u,{},B);call(0x4fc800u,{},B);return;}
        if(u32(0x78026cu)==0x14u){call(0x4fc800u,{},B);return;}
        if(const std::uint32_t list=u32(B+0x78u)){
            std::uint32_t node=u32(list+0xcu);p32(list+0x14u,node);
            while(node&&u32(node)){
                const std::uint32_t o=u32(node);
                call(u32(u32(o)+0x14u),{},o);
                const std::uint32_t L=u32(B+0x78u),it=u32(L+0x14u);
                if(!it)break;
                node=u32(it+4u);p32(L+0x14u,node);
            }
        }
        if(std::int32_t(u32(B+0x16cu))>=0)
            for(std::int32_t i=0;i<=std::int32_t(u32(B+0x16cu));++i)
                if(i<5)call(0x4bb9e0u,{std::uint32_t(i),u32(u32(B+0x100u+std::uint32_t(i)*4u)*0x74u+B+0x3a24u)});
        const std::int32_t score=std::int32_t(u32(B+0x5800u));
        std::int32_t n=score/37;if(n>0x63)n=0x63;
        static const std::uint32_t icon[3]{0x460064u,0x2c006du,0x460063u};
        if(u32(B+0x74u)<3u)call(0x429530u,{icon[u32(B+0x74u)],0u,0u,0u,std::uint32_t(n)});
        FrameGuard fg(0x10u);
        call(0x5802ddu,{fg.at,0x5b4a28u,std::uint32_t(score)});
        call(0x4bc990u,{0xau,0x206u,0x1b2u,fg.at});
        call(0x4fdc10u,{},B);
        call(0x4fdf90u,{},B);
        if(u32(B+0x154u))call(0x4fe440u,{},B);
        call(0x4fc800u,{},B);
    }
    // 4FCD40 (states 2..6): the headline panels, state +759C. 0: +5A08 / +5AA8 slide in; 1: once both
    // are done they give way to +5B48 / +5BE8; 3: these move to the corner ([5E0C88], -100); 4:
    // their pause flags follow the race state +188 and the distance gap (+28 - +2C, negative)
    // fades +5B48's colour (465770, 255 - gap * [5E0C90]); 5: both released.
    void headline_4fcd40(){
        const std::uint32_t s=u32(B+0x759cu);
        const std::uint32_t a=B+0x5a08u,b=B+0x5aa8u,c=B+0x5b48u,d=B+0x5be8u;
        switch(s){
        case 0:
            call(0x465970u,{},a);call(0x465970u,{},b);
            call(0x465310u,{0x3f800000u,0x3f800000u,0x3e4ccccdu,0u},a);call(0x465310u,{0x3f800000u,0x3f800000u,0x3e4ccccdu,0u},b);
            headline_move(a,0x5e0c78u,0xc2480000u,0x3e4ccccdu);headline_move(b,0x5e0c78u,0xc2480000u,0x3e4ccccdu);
            p32(B+0x759cu,1u);return;
        case 1:
            if(!call(0x4652e0u,{},a)||!call(0x4652e0u,{},b))return;
            call(0x465250u,{},a);call(0x465250u,{},b);
            call(0x465970u,{},c);call(0x465970u,{},d);
            call(0x465310u,{0x3f800000u,0x3f800000u,0x3e4ccccdu,0u},c);call(0x465310u,{0x3f800000u,0x3f800000u,0x3e4ccccdu,0u},d);
            headline_move(c,0x5e0c78u,0xc2480000u,0x3e4ccccdu);headline_move(d,0x5e0c78u,0xc2480000u,0x3e4ccccdu);
            p32(B+0x759cu,2u);return;
        case 3:
            if(u32(a+8u)!=0xffffffffu||u32(b+8u)!=0xffffffffu){
                call(0x465250u,{},a);call(0x465250u,{},b);
                call(0x465970u,{},c);call(0x465970u,{},d);
                call(0x465310u,{0x3f800000u,0x3f800000u,0u,0u},c);call(0x465310u,{0x3f800000u,0x3f800000u,0u,0u},d);
            }
            headline_move(c,0x5e0c88u,0xc2c80000u,0x3f000000u);headline_move(d,0x5e0c88u,0xc2c80000u,0x3f000000u);return;
        case 4:{
            if(u32(a+8u)!=0xffffffffu||u32(b+8u)!=0xffffffffu){
                call(0x465250u,{},a);call(0x465250u,{},b);
                call(0x465970u,{},c);call(0x465970u,{},d);
                call(0x465310u,{0x3f800000u,0x3f800000u,0u,0u},c);call(0x465310u,{0x3f800000u,0x3f800000u,0u,0u},d);
            }
            if(u32(B+0x188u)){
                if(u32(B+0x5b50u)!=0xffffffffu&&!u32(B+0x5b68u))call(0x465290u,{1u},c);
                if(u32(B+0x5bf0u)!=0xffffffffu&&!u32(B+0x5c08u))call(0x465290u,{1u},d);
            }else{
                if(u32(B+0x5b50u)!=0xffffffffu&&u32(B+0x5b68u)==1u)call(0x465290u,{0u},c);
                if(u32(B+0x5bf0u)!=0xffffffffu&&u32(B+0x5c08u)==1u)call(0x465290u,{0u},d);
            }
            const std::uint32_t row=u32(B+0x80u);
            if(!row)return;
            const float gap=f32(row+0x28u)-f32(row+0x2cu);
            if(!(0.0f>gap))return;
            std::int32_t level=0xff-cvtt(gap*f32(0x5e0c90u));
            if(level<0)level=0;
            const std::uint32_t l=std::uint32_t(level);
            call(0x465770u,{(((l&0xffu)|(l<<8))<<8)|0xff0000ffu},c);
            return;}
        case 5:
            call(0x465250u,{},a);call(0x465250u,{},b);
            call(0x465250u,{},c);call(0x465250u,{},d);p32(B+0x759cu,5u);return;
        default:return;
        }
    }
    // 482CF0 (46C230, event 0x190 destroy): +5810 = 0, 4F1860, 44BF10; the two loaders +90 / +A0
    // released (580C38 of their blob, phase 1); the lists +78 (objects) / +7C freed; the sprite
    // resources +5828 (15), +6188 (31), +74E8 released (465250); +60 = +164 = 0, model 0x1EE
    // released (448990); then 481490.
    void destroy_482cf0(){
        p32(B+0x5810u,0u);
        call(0x4f1860u,{});call(0x44bf10u,{});
        for(std::uint32_t k=0;k<2u;++k){
            const std::uint32_t at=B+0x94u+k*0x10u;
            p32(at-4u,0u);
            if(const std::uint32_t blob=u32(at)){call(0x580c38u,{blob});p32(at,0u);}
            p32(at+4u,1u);
        }
        if(const std::uint32_t list=u32(B+0x78u)){list_clear(list,true);call(0x5801a7u,{list});p32(B+0x78u,0u);p32(B+0x88u,0u);}
        if(const std::uint32_t list=u32(B+0x7cu)){list_clear(list,false);call(0x5801a7u,{list});}
        p32(B+0x7cu,0u);
        for(std::uint32_t k=0;k<15u;++k)call(0x465250u,{},B+0x5828u+k*0xa0u);
        for(std::uint32_t k=0;k<31u;++k)call(0x465250u,{},B+0x6188u+k*0xa0u);
        call(0x465250u,{},B+0x74e8u);
        p32(B+0x60u,0u);p32(B+0x164u,0u);
        call(0x448990u,{0x1eeu});
        call(0x481490u,{},B);
    }
};
}
bool race_requests_native(PcRaceContext& c,const PcRaceCall& k,std::uint32_t& eax){
    Q q(c);
    enhancements::HudSidesScope off(enhancements::HudSides::Off);              // port: its 16:9 panels place themselves (481B76)
    switch(k.pc){
    case 0x46c1f0u:q.init_481250(0u);eax=0u;return true;                                   // push 0; call 481250
    case 0x481250u:if(k.ecx!=B)return false;q.init_481250(k.args[0]);eax=0u;return true;
    case 0x46c230u:q.destroy_482cf0();eax=0u;return true;                                  // mov ecx,7F9460; jmp 482CF0
    case 0x482cf0u:if(k.ecx!=B)return false;q.destroy_482cf0();eax=0u;return true;
    case 0x482820u:if(k.ecx!=B)return false;q.stage_rows_482820();eax=0u;return true;
    case 0x46c200u:q.control_482140();eax=0u;return true;                                  // mov ecx,7F9460; jmp 482140
    case 0x482140u:if(k.ecx!=B)return false;q.control_482140();eax=0u;return true;
    case 0x482010u:if(k.ecx!=B)return false;q.current_row_482010();eax=0u;return true;
    case 0x4820b0u:q.list_add_4820b0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x46c210u:q.display_481810();eax=0u;return true;                                  // mov ecx,7F9460; jmp 481810
    case 0x481810u:if(k.ecx!=B)return false;q.display_481810();eax=0u;return true;
    case 0x4fc490u:if(k.ecx!=B)return false;q.progress_4fc490();eax=0u;return true;
    case 0x4fc7b0u:if(k.ecx!=B)return false;q.sprites_4fc7b0();eax=0u;return true;
    case 0x4ff5a0u:if(k.ecx!=B)return false;eax=q.total_4ff5a0();return true;
    case 0x4ff680u:if(k.ecx!=B)return false;q.bonus_4ff680();eax=0u;return true;
    case 0x4fe310u:if(k.ecx!=B)return false;q.panel_timer_4fe310();eax=0u;return true;
    case 0x4fe3c0u:if(k.ecx!=B)return false;q.popup_4fe3c0();eax=0u;return true;
    case 0x4fee30u:if(k.ecx!=B)return false;q.counters_4fee30();eax=0u;return true;
    case 0x4fd1d0u:if(k.ecx!=B)return false;q.indicator_4fd1d0();eax=0u;return true;
    case 0x4fdf20u:if(k.ecx!=B)return false;q.banner_4fdf20();eax=0u;return true;
    case 0x4fdf60u:if(k.ecx!=B)return false;q.banner_time_4fdf60();eax=0u;return true;
    case 0x4fea00u:if(k.ecx!=B)return false;q.goal_4fea00();eax=0u;return true;
    case 0x4fd6e0u:if(k.ecx!=B)return false;eax=q.timer_4fd6e0();return true;
    case 0x4fd720u:if(k.ecx!=B)return false;q.result_4fd720();eax=0u;return true;
    case 0x4fb390u:if(k.ecx!=B)return false;eax=q.rate_4fb390(k.args[0]);return true;
    case 0x505850u:if(k.ecx!=B)return false;q.row_505850(k.args[0]);eax=0u;return true;
    case 0x4fbb80u:if(k.ecx!=B)return false;q.guide_clear_4fbb80();eax=0u;return true;
    case 0x4fbfc0u:if(k.ecx!=B)return false;q.guide_4fbfc0(k.args[0],k.args[1]);eax=0u;return true;
    case 0x4fd490u:if(k.ecx!=B)return false;q.flags_clear_4fd490();eax=0u;return true;
    case 0x4fd690u:if(k.ecx!=B)return false;q.done_resources_4fd690(k.args[0]);eax=0u;return true;
    case 0x4fc310u:if(k.ecx!=B)return false;q.release_cars_4fc310();eax=0u;return true;
    case 0x4ff030u:if(k.ecx!=B)return false;q.record_reset_4ff030(k.args[0],k.args[1]);eax=0u;return true;
    case 0x4fc0b0u:if(k.ecx!=B)return false;q.guide_4fc0b0();eax=0u;return true;
    case 0x4fc240u:if(k.ecx!=B)return false;q.place_cars_4fc240();eax=0u;return true;
    case 0x4fe760u:if(k.ecx!=B)return false;q.title_4fe760();eax=0u;return true;
    case 0x4fcd40u:if(k.ecx!=B)return false;q.headline_4fcd40();eax=0u;return true;
    case 0x481a40u:if(k.ecx!=B)return false;q.hud_panel_481a40();eax=0u;return true;
    case 0x482340u:if(k.ecx!=B)return false;q.build_requests_482340();eax=0u;return true;
    case 0x481bc0u:if(k.ecx!=B)return false;eax=q.intro_voices_481bc0();return true;
    case 0x46c250u:eax=q.intro_voices_481bc0();return true;
    case 0x5064e0u:if(k.ecx!=B)return false;q.lane_strips_5064e0(k.args[0],k.args[1],std::int32_t(k.args[2]));eax=0u;return true;
    case 0x505e90u:if(k.ecx!=B)return false;q.lane_strip_505e90(k.args[0],k.args[1]);eax=0u;return true;
    case 0x4fbbb0u:if(k.ecx!=B)return false;eax=q.spawn_car_4fbbb0(k.args[0],k.args[1]);return true;
    case 0x50c1a0u:q.number_50c1a0(k.ecx,k.args[0],k.args[1],k.args[2],std::int32_t(k.args[3]),k.args[4],k.args[5],k.args[6],k.args[7]);eax=0u;return true;
    case 0x5053a0u:if(k.ecx!=B)return false;q.row_start_5053a0(k.args[0]);eax=0u;return true;
    case 0x505510u:if(k.ecx!=B)return false;eax=q.player_between_505510(from_bits(k.args[0]),from_bits(k.args[1]));return true;
    case 0x521420u:q.announce_521420(k.args[0]);eax=0u;return true;
    case 0x5217c0u:q.announce_5217c0();eax=0u;return true;
    case 0x520e60u:q.spawn_520e60(k.ecx,k.args[0]);eax=0u;return true;
    case 0x507240u:q.gate_position_507240(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5209a0u:q.course_point_5209a0(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x520bd0u:q.course_point_view_520bd0(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x520c30u:q.ground_point_520c30(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x521a20u:q.gate_line_521a20(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x521890u:q.class_effect_521890(k.args[0]);eax=0u;return true;
    case 0x5217e0u:if(k.ecx!=B)return false;q.cheer_set_5217e0(k.args[0],k.args[1]);eax=0u;return true;
    case 0x500150u:if(k.ecx!=B)return false;q.rival_500150();eax=0u;return true;
    case 0x4ff490u:if(k.ecx!=B)return false;q.section_grade_4ff490(k.args[0]);eax=0u;return true;
    case 0x4ffc40u:if(k.ecx!=B)return false;q.part_done_4ffc40(k.args[0]);eax=0u;return true;
    case 0x4ff210u:if(k.ecx!=B)return false;q.streak_4ff210();eax=0u;return true;
    case 0x4fdc10u:if(k.ecx!=B)return false;q.subsections_4fdc10();eax=0u;return true;
    case 0x4fe0d0u:if(k.ecx!=B)return false;q.section_grades_4fe0d0();eax=0u;return true;
    case 0x4fe440u:if(k.ecx!=B)return false;q.class_sprite_4fe440();eax=0u;return true;
    case 0x4fc830u:if(k.ecx!=B)return false;q.result_panels_4fc830(k.args[0]);eax=0u;return true;
    case 0x4fdf90u:if(k.ecx!=B)return false;q.section_total_4fdf90();eax=0u;return true;
    case 0x4fb280u:{if(k.ecx!=B)return false;const float r=driving::x87_float(q.direction_4fb280(k.args[0],k.args[1],k.args[2],k.args[3]));std::memcpy(&eax,&r,4);return true;}   // x87: the float bits
    case 0x4fb090u:if(k.ecx!=B)return false;q.course_frame_4fb090(k.args[0],k.args[1],k.args[2],k.args[3],k.args[4]);eax=0u;return true;
    case 0x4fe360u:if(k.ecx!=B)return false;q.score_text_4fe360();eax=0u;return true;
    case 0x4fe6c0u:if(k.ecx!=B)return false;q.title_open_4fe6c0(k.args[0],k.args[1],k.args[2],k.args[3],k.args[4]);eax=0u;return true;
    case 0x4ff130u:q.score_clear_4ff130(k.args[0]);eax=0u;return true;
    case 0x4ff170u:if(k.ecx!=B)return false;eax=q.row_points_4ff170(k.args[0]);return true;
    case 0x5070b0u:eax=q.ctor_5070b0(k.ecx);return true;
    case 0x50dab0u:eax=q.ctor_50dab0(k.ecx);return true;
    case 0x50bec0u:q.dtor_50bec0(k.ecx);eax=0u;return true;
    case 0x481490u:if(k.ecx!=B)return false;q.voices_off_481490();eax=0u;return true;
    case 0x46c260u:q.voices_off_481490();eax=0u;return true;
    case 0x481500u:if(k.ecx!=B)return false;q.row_voice_481500();eax=0u;return true;
    case 0x46c270u:q.row_voice_481500();eax=0u;return true;
    case 0x481540u:if(k.ecx!=B)return false;q.resources_off_481540();eax=0u;return true;
    case 0x46c4c0u:q.resources_off_481540();eax=0u;return true;
    case 0x481640u:if(k.ecx!=B)return false;q.p32(B+0x60u,k.args[0]);eax=0u;return true;
    case 0x46c2b0u:q.p32(B+0x60u,k.args[0]);eax=0u;return true;
    case 0x4fc460u:if(k.ecx!=B)return false;q.randoms_4fc460(k.args[0]);eax=0u;return true;
    case 0x4fc800u:if(k.ecx!=B)return false;q.headline_draw_4fc800();eax=0u;return true;
    case 0x4fe8e0u:if(k.ecx!=B)return false;q.panels_24_4fe8e0(k.args[0]);eax=0u;return true;
    case 0x4fe900u:if(k.ecx!=B)return false;q.panels_04_4fe900(k.args[0]);eax=0u;return true;
    case 0x4fe920u:if(k.ecx!=B)return false;q.marker_4fe920();eax=0u;return true;
    case 0x4fe980u:if(k.ecx!=B)return false;q.marker_off_4fe980();eax=0u;return true;
    case 0x4fe990u:if(k.ecx!=B)return false;q.marker_4fe990();eax=0u;return true;
    case 0x4faeb0u:if(k.ecx!=B)return false;q.screen_4faeb0();eax=0u;return true;
    case 0x4fafa0u:if(k.ecx!=B)return false;q.mean_speed_4fafa0();eax=0u;return true;
    case 0x482920u:q.list_clear(k.ecx,false);eax=0u;return true;
    case 0x482980u:q.list_clear(k.ecx,true);eax=0u;return true;
    case 0x51fa70u:eax=q.rec_new(k.args[0],0x80u,0x521da0u);return true;   // new[] of 521DA0
    case 0x51faf0u:eax=q.rec_new(k.args[0],0x80u,0x521de0u);return true;   // new[] of 521DE0
    case 0x51fb70u:eax=q.rec_new(k.args[0],0x80u,0x521e20u);return true;   // new[] of 521E20
    case 0x51fbf0u:eax=q.rec_new(k.args[0],0x7cu,0x521e60u);return true;   // new[] of 521E60
    case 0x51fc70u:eax=q.rec_new(k.args[0],0x80u,0x521ea0u);return true;   // new[] of 521EA0
    case 0x51fcf0u:eax=q.rec_new(k.args[0],0x80u,0x521ee0u);return true;   // new[] of 521EE0
    case 0x51fd70u:eax=q.rec_new(k.args[0],0x9cu,0x521f30u);return true;   // new[] of 521F30
    case 0x51ff90u:eax=q.rec_new(k.args[0],0x80u,0x522040u);return true;   // new[] of 522040
    case 0x520010u:eax=q.rec_new(k.args[0],0x78u,0x522080u);return true;   // new[] of 522080
    case 0x520090u:eax=q.rec_new(k.args[0],0x80u,0x5220c0u);return true;   // new[] of 5220C0
    case 0x520110u:eax=q.rec_new(k.args[0],0x7cu,0x522100u);return true;   // new[] of 522100
    case 0x520210u:eax=q.rec_new(k.args[0],0x80u,0x522180u);return true;   // new[] of 522180
    case 0x520290u:eax=q.rec_new(k.args[0],0x78u,0x5221c0u);return true;   // new[] of 5221C0
    case 0x51f6b0u:eax=q.rec_calloc(k.args[0],0x14u);return true;   // calloc(n * 20)
    case 0x51f6f0u:eax=q.rec_calloc(k.args[0],0x20u);return true;   // calloc(n * 32)
    case 0x51f720u:eax=q.rec_calloc(k.args[0],0x18u);return true;   // calloc(n * 24)
    case 0x520390u:eax=q.rec_calloc(k.args[0],0x74u);return true;   // calloc(n * 116)
    case 0x5203c0u:eax=q.rec_calloc(k.args[0],0xcu);return true;   // calloc(n * 12)
    case 0x5203f0u:eax=q.rec_calloc(k.args[0],0x78u);return true;   // calloc(n * 120)
    case 0x520420u:eax=q.rec_calloc(k.args[0],0x34u);return true;   // calloc(n * 52)
    case 0x520450u:eax=q.rec_calloc(k.args[0],0x28u);return true;   // calloc(n * 40)
    case 0x520480u:eax=q.rec_calloc(k.args[0],0x4cu);return true;   // calloc(n * 76)
    case 0x5204b0u:eax=q.rec_calloc(k.args[0],0x8u);return true;   // calloc(n * 8)
    case 0x5204e0u:eax=q.rec_calloc(k.args[0],0x2cu);return true;   // calloc(n * 44)
    case 0x520510u:eax=q.rec_calloc(k.args[0],0x10u);return true;   // calloc(n * 16)
    case 0x520540u:eax=q.rec_calloc(k.args[0],0x44u);return true;   // calloc(n * 68)
    case 0x520570u:eax=q.rec_calloc(k.args[0],0x48u);return true;   // calloc(n * 72)
    case 0x51f760u:eax=q.rec_new(k.args[0],0x80u,0x521c20u);return true;   // new[] of 521C20
    case 0x51f860u:eax=q.rec_new(k.args[0],0x88u,0x521ca0u);return true;   // new[] of 521CA0
    case 0x51f8f0u:eax=q.rec_new(k.args[0],0x78u,0x521ce0u);return true;   // new[] of 521CE0
    case 0x51f970u:eax=q.rec_new(k.args[0],0x7cu,0x521d20u);return true;   // new[] of 521D20
    case 0x51f9f0u:eax=q.rec_new(k.args[0],0x7cu,0x521d60u);return true;   // new[] of 521D60
    case 0x51fe00u:eax=q.rec_new(k.args[0],0x78u,0x521f70u);return true;   // new[] of 521F70
    case 0x51fe80u:eax=q.rec_new(k.args[0],0x78u,0x521fb0u);return true;   // new[] of 521FB0
    case 0x51ff00u:eax=q.rec_new(k.args[0],0x84u,0x521ff0u);return true;   // new[] of 521FF0
    case 0x520190u:eax=q.rec_new(k.args[0],0x78u,0x522140u);return true;   // new[] of 522140
    case 0x520310u:eax=q.rec_new(k.args[0],0x78u,0x522200u);return true;   // new[] of 522200
    case 0x5205a0u:eax=q.rec_new(k.args[0],0x2cu,0x522240u);return true;   // new[] of 522240
    case 0x51f6e0u:eax=q.call(0x580bc2u,{k.args[0]});return true;
    case 0x51f750u:eax=q.call(0x580c38u,{k.args[0]});return true;
    case 0x507180u:q.req_a_texture_507180(k.ecx);eax=0u;return true;
    case 0x507450u:q.req_a_quad_507450(k.args[0],k.args[1],k.args[2],k.args[3],k.args[4],k.args[5],k.args[6],k.args[7]);eax=0u;return true;
    case 0x507620u:q.req_a_hud_507620(k.ecx);eax=0u;return true;
    case 0x4819c0u:if(k.ecx!=B)return false;q.photo_shot_4819c0();eax=0u;return true;
    case 0x507de0u:q.req_a_shot_507de0(k.ecx);eax=0u;return true;
    case 0x508320u:eax=q.sdtor_508320(k.ecx,k.args[0]);return true;
    case 0x508490u:eax=q.ctor_508490(k.ecx);return true;
    case 0x5084c0u:q.dtor_5084c0(k.ecx);eax=0u;return true;
    case 0x508750u:eax=q.sdtor_508750(k.ecx,k.args[0]);return true;
    case 0x508a90u:eax=q.ctor_508a90(k.ecx);return true;
    case 0x508ab0u:q.dtor_508ab0(k.ecx);eax=0u;return true;
    case 0x509280u:eax=q.sdtor_509280(k.ecx,k.args[0]);return true;
    case 0x509670u:eax=q.ctor_509670(k.ecx);return true;
    case 0x509690u:q.dtor_509690(k.ecx);eax=0u;return true;
    case 0x5099a0u:eax=q.sdtor_5099a0(k.ecx,k.args[0]);return true;
    case 0x509cd0u:eax=q.ctor_509cd0(k.ecx);return true;
    case 0x509cf0u:q.dtor_509cf0(k.ecx);eax=0u;return true;
    case 0x50a120u:eax=q.sdtor_50a120(k.ecx,k.args[0]);return true;
    case 0x50ad70u:eax=q.ctor_50ad70(k.ecx);return true;
    case 0x50ad90u:q.dtor_50ad90(k.ecx);eax=0u;return true;
    case 0x50b380u:eax=q.sdtor_50b380(k.ecx,k.args[0]);return true;
    case 0x50b4a0u:eax=q.ctor_50b4a0(k.ecx);return true;
    case 0x50b4c0u:q.dtor_50b4c0(k.ecx);eax=0u;return true;
    case 0x50b710u:eax=q.sdtor_50b710(k.ecx,k.args[0]);return true;
    case 0x50b730u:eax=q.ctor_50b730(k.ecx);return true;
    case 0x50b750u:q.dtor_50b750(k.ecx);eax=0u;return true;
    case 0x50bb10u:eax=q.sdtor_50bb10(k.ecx,k.args[0]);return true;
    case 0x50db30u:eax=q.sdtor_50db30(k.ecx,k.args[0]);return true;
    case 0x50ed70u:eax=q.ctor_50ed70(k.ecx);return true;
    case 0x50eda0u:q.dtor_50eda0(k.ecx);eax=0u;return true;
    case 0x50f060u:eax=q.sdtor_50f060(k.ecx,k.args[0]);return true;
    case 0x50f170u:eax=q.ctor_50f170(k.ecx);return true;
    case 0x50f190u:q.dtor_50f190(k.ecx);eax=0u;return true;
    case 0x50f570u:eax=q.sdtor_50f570(k.ecx,k.args[0]);return true;
    case 0x50fab0u:eax=q.ctor_50fab0(k.ecx);return true;
    case 0x50fae0u:q.dtor_50fae0(k.ecx);eax=0u;return true;
    case 0x510000u:eax=q.sdtor_510000(k.ecx,k.args[0]);return true;
    case 0x510600u:eax=q.ctor_510600(k.ecx);return true;
    case 0x510620u:q.dtor_510620(k.ecx);eax=0u;return true;
    case 0x5109c0u:eax=q.sdtor_5109c0(k.ecx,k.args[0]);return true;
    case 0x5109e0u:eax=q.ctor_5109e0(k.ecx);return true;
    case 0x510a00u:q.dtor_510a00(k.ecx);eax=0u;return true;
    case 0x510bc0u:eax=q.sdtor_510bc0(k.ecx,k.args[0]);return true;
    case 0x510f40u:eax=q.ctor_510f40(k.ecx);return true;
    case 0x510f60u:q.dtor_510f60(k.ecx);eax=0u;return true;
    case 0x5112a0u:eax=q.sdtor_5112a0(k.ecx,k.args[0]);return true;
    case 0x511370u:eax=q.ctor_511370(k.ecx);return true;
    case 0x511390u:q.dtor_511390(k.ecx);eax=0u;return true;
    case 0x511970u:eax=q.sdtor_511970(k.ecx,k.args[0]);return true;
    case 0x511ac0u:eax=q.ctor_511ac0(k.ecx);return true;
    case 0x511af0u:q.dtor_511af0(k.ecx);eax=0u;return true;
    case 0x511d80u:eax=q.sdtor_511d80(k.ecx,k.args[0]);return true;
    case 0x511ea0u:eax=q.ctor_511ea0(k.ecx);return true;
    case 0x511ed0u:q.dtor_511ed0(k.ecx);eax=0u;return true;
    case 0x512040u:eax=q.sdtor_512040(k.ecx,k.args[0]);return true;
    case 0x512190u:eax=q.ctor_512190(k.ecx);return true;
    case 0x5121c0u:q.dtor_5121c0(k.ecx);eax=0u;return true;
    case 0x5123c0u:eax=q.sdtor_5123c0(k.ecx,k.args[0]);return true;
    case 0x5124c0u:eax=q.ctor_5124c0(k.ecx);return true;
    case 0x5124e0u:q.dtor_5124e0(k.ecx);eax=0u;return true;
    case 0x512710u:eax=q.sdtor_512710(k.ecx,k.args[0]);return true;
    case 0x512730u:eax=q.ctor_512730(k.ecx);return true;
    case 0x512750u:q.dtor_512750(k.ecx);eax=0u;return true;
    case 0x512930u:eax=q.sdtor_512930(k.ecx,k.args[0]);return true;
    case 0x512950u:eax=q.ctor_512950(k.ecx);return true;
    case 0x512970u:q.dtor_512970(k.ecx);eax=0u;return true;
    case 0x512c70u:eax=q.sdtor_512c70(k.ecx,k.args[0]);return true;
    case 0x512c90u:eax=q.ctor_512c90(k.ecx);return true;
    case 0x512cb0u:q.dtor_512cb0(k.ecx);eax=0u;return true;
    case 0x512f30u:eax=q.sdtor_512f30(k.ecx,k.args[0]);return true;
    case 0x512f50u:eax=q.ctor_512f50(k.ecx);return true;
    case 0x512f70u:q.dtor_512f70(k.ecx);eax=0u;return true;
    case 0x513220u:eax=q.sdtor_513220(k.ecx,k.args[0]);return true;
    case 0x521910u:eax=q.base_ctor_521910(k.ecx);return true;
    case 0x521920u:q.base_dtor_521920(k.ecx);eax=0u;return true;
    case 0x5073d0u:q.dtor_5073d0(k.ecx);eax=0u;return true;
    case 0x512980u:q.req_v_control_512980(k.ecx);eax=0u;return true;
    case 0x512cc0u:q.req_w_control_512cc0(k.ecx);eax=0u;return true;
    case 0x512f80u:q.req_x_control_512f80(k.ecx);eax=0u;return true;
    case 0x5124f0u:q.req_t_control_5124f0(k.ecx);eax=0u;return true;
    case 0x512760u:q.req_u_control_512760(k.ecx);eax=0u;return true;
    case 0x512390u:q.specials_kind_count(k.ecx,1u);eax=0u;return true;
    case 0x5121d0u:q.req_s_pass_5121d0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5123e0u:q.req_s_control_5123e0(k.ecx);eax=0u;return true;
    case 0x512000u:q.req_r_counts_512000(k.ecx);eax=0u;return true;
    case 0x511ee0u:q.req_r_catch_511ee0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x512060u:q.req_r_control_512060(k.ecx);eax=0u;return true;
    case 0x511b00u:q.req_q_specials_511b00(k.ecx,k.args[0]);eax=0u;return true;
    case 0x511b50u:q.req_q_gates_511b50(k.ecx,k.args[0]);eax=0u;return true;
    case 0x511d50u:q.specials_kind_count(k.ecx,4u);eax=0u;return true;
    case 0x511ba0u:q.req_q_pass_511ba0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x511da0u:q.req_q_control_511da0(k.ecx);eax=0u;return true;
    case 0x5114f0u:q.specials_7c_5114f0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50afb0u:q.gates_78_50afb0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50b350u:q.specials_kind_count(k.ecx,9u);eax=0u;return true;
    case 0x511730u:q.specials_kind_count(k.ecx,7u);eax=0u;return true;
    case 0x5113a0u:q.req_p_init_5113a0(k.ecx);eax=0u;return true;
    case 0x511760u:q.req_p_bombs_511760(k.ecx);eax=0u;return true;
    case 0x5113d0u:q.req_p_display_5113d0(k.ecx);eax=0u;return true;
    case 0x511530u:q.req_p_hits_511530(k.ecx,k.args[0]);eax=0u;return true;
    case 0x511990u:q.req_p_control_511990(k.ecx);eax=0u;return true;
    case 0x510f70u:q.req_o_specials_510f70(k.ecx,k.args[0]);eax=0u;return true;
    case 0x510fc0u:q.req_o_gates_510fc0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x511010u:q.req_o_tow_511010(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5112c0u:q.req_o_control_5112c0(k.ecx);eax=0u;return true;
    case 0x510b80u:q.req_n_count_510b80(k.args[0]);eax=0u;return true;
    case 0x510a10u:q.req_n_display_510a10(k.ecx);eax=0u;return true;
    case 0x510be0u:q.req_n_control_510be0(k.ecx);eax=0u;return true;
    case 0x521270u:q.marks_kind_521270(k.args[0],k.args[1]);eax=0u;return true;
    case 0x5212a0u:q.marks_byte_5212a0(k.args[0],k.args[1]);eax=0u;return true;
    case 0x521350u:if(k.ecx!=B)return false;q.cheer_521350(k.args[0],k.args[1]);eax=0u;return true;
    case 0x510630u:q.req_m_control_510630(k.ecx);eax=0u;return true;
    case 0x50fb00u:q.req_l_display_50fb00(k.ecx);eax=0u;return true;
    case 0x50faf0u:q.req_l_init_50faf0(k.ecx);eax=0u;return true;
    case 0x50fd40u:q.req_l_sizes_50fd40(k.ecx);eax=0u;return true;
    case 0x50fd80u:q.req_l_setup_50fd80(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50fee0u:q.req_l_colour_50fee0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x510020u:q.req_l_control_510020(k.ecx);eax=0u;return true;
    case 0x5212d0u:eax=q.marks_count_5212d0(k.args[0]);return true;
    case 0x50f1a0u:q.req_k_numbers_50f1a0(k.ecx);eax=0u;return true;
    case 0x50f320u:q.req_k_number_50f320(k.args[0],k.args[1],k.args[2],k.args[3],k.args[4],k.args[5],k.args[6]);eax=0u;return true;
    case 0x50f590u:q.req_k_control_50f590(k.ecx);eax=0u;return true;
    case 0x50f910u:q.req_k_display_50f910(k.ecx);eax=0u;return true;
    case 0x5219b0u:q.special_add_5219b0(k.args[0],k.args[1]);eax=0u;return true;
    case 0x50edb0u:q.req_j_init_50edb0(k.ecx);eax=0u;return true;
    case 0x50edd0u:q.req_j_specials_50edd0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50ee60u:q.req_j_chase_50ee60(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50f080u:q.req_j_control_50f080(k.ecx);eax=0u;return true;
    case 0x50bf30u:q.sign_init_50bf30(k.ecx);eax=0u;return true;
    case 0x50e140u:q.sign_place_50e140(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50d600u:q.sign_cones_50d600(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x50dbe0u:q.sign_draw_50dbe0(k.ecx,k.args[0],k.args[1],k.args[2]);eax=0u;return true;
    case 0x50e460u:q.sign_draw0_50e460(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50e4e0u:q.sign_draw1_50e4e0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50e9a0u:q.sign_draw5_50e9a0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50ecc0u:q.sign_display_50ecc0(k.ecx);eax=0u;return true;
    case 0x50db50u:q.sign_markers_50db50(k.ecx);eax=0u;return true;
    case 0x50cac0u:q.sign_init2_50cac0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50cc20u:q.sign_frame2_50cc20(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50cd40u:q.sign_init3_50cd40(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50cf90u:q.sign_frame3_50cf90(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50d070u:q.sign_frame4_50d070(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50e560u:q.sign_init4_50e560(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50d150u:q.sign_init5_50d150(k.ecx);eax=0u;return true;
    case 0x50d1c0u:q.sign_frame5_50d1c0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50da00u:q.sign_marks_50da00(k.args[0],k.args[1]);eax=0u;return true;
    case 0x50e870u:q.sign_init6_50e870(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50d4b0u:q.sign_frame6_50d4b0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50e9f0u:q.sign_control_50e9f0(k.ecx);eax=0u;return true;
    case 0x50bfd0u:eax=q.sign_lane_50bfd0(k.ecx,k.args[0],k.args[1]);return true;
    case 0x50c5c0u:q.sign_init0_50c5c0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50c720u:q.sign_frame0_50c720(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50c800u:q.sign_init1_50c800(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50c9b0u:q.sign_frame1_50c9b0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50b4d0u:q.req_g_init_50b4d0(k.ecx);eax=0u;return true;
    case 0x50b4f0u:q.req_g_control_50b4f0(k.ecx);eax=0u;return true;
    case 0x50b760u:q.req_h_init_50b760(k.ecx);eax=0u;return true;
    case 0x50bad0u:q.req_h_count_50bad0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50bb30u:q.req_h_record_50bb30(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50b780u:q.req_h_dump_50b780(k.ecx);eax=0u;return true;
    case 0x50bcb0u:q.req_h_control_50bcb0(k.ecx);eax=0u;return true;
    case 0x5056b0u:if(k.ecx!=B)return false;eax=q.lane_5056b0(k.args[0],k.args[1],k.args[2],k.args[3]);return true;
    case 0x50aff0u:q.req_f_drops_50aff0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50ada0u:q.req_f_draw_50ada0(k.ecx);eax=0u;return true;
    case 0x50b3a0u:q.req_f_control_50b3a0(k.ecx);eax=0u;return true;
    case 0x509d00u:q.req_e_init_509d00(k.ecx);eax=0u;return true;
    case 0x509d80u:q.req_e_release_509d80(k.ecx,k.args[0],k.args[1]);eax=0u;return true;
    case 0x509e50u:q.req_e_draw_509e50(k.ecx);eax=0u;return true;
    case 0x50a140u:q.req_e_display_50a140(k.ecx);eax=0u;return true;
    case 0x509fa0u:q.req_e_cuts_509fa0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50a190u:q.req_e_links_50a190(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50ab80u:q.req_e_control_50ab80(k.ecx);eax=0u;return true;
    case 0x5096a0u:q.req_d_init_5096a0(k.ecx);eax=0u;return true;
    case 0x5096c0u:q.req_d_push_5096c0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5099c0u:q.req_d_control_5099c0(k.ecx);eax=0u;return true;
    case 0x508b00u:q.req_c_dump_508b00(k.ecx);eax=0u;return true;
    case 0x508ac0u:q.req_c_init_508ac0(k.ecx);eax=0u;return true;
    case 0x508fa0u:q.req_c_zones_508fa0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x509010u:q.req_c_zones_509010(k.ecx,k.args[0]);eax=0u;return true;
    case 0x509340u:q.req_c_free_509340(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5094c0u:q.req_c_control_5094c0(k.ecx);eax=0u;return true;
    case 0x5092a0u:q.req_c_marker_5092a0(k.ecx);eax=0u;return true;
    case 0x521ae0u:q.req_specials_521ae0(k.ecx);eax=0u;return true;
    case 0x508590u:q.req_b_specials_508590(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5084f0u:q.req_b_specials_init_5084f0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x50ee20u:q.req_gates_init_50ee20(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5086b0u:q.req_b_weight_5086b0(k.ecx);eax=0u;return true;
    case 0x508770u:q.req_b_control_508770(k.ecx);eax=0u;return true;
    case 0x5084d0u:q.req_b_init_5084d0(k.ecx);eax=0u;return true;
    case 0x507950u:q.req_a_photo_507950(k.ecx,k.args[0]);eax=0u;return true;
    case 0x4ff610u:{const float r=q.rate_4ff610(k.args[0],k.args[1]);std::memcpy(&eax,&r,4);return true;}   // x87 return: the float bits
    case 0x521930u:q.req_base_521930(k.ecx);eax=0u;return true;
    case 0x5072a0u:q.req_gates_reset_5072a0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x5072f0u:q.req_gates_5072f0(k.ecx,k.args[0]);eax=0u;return true;
    case 0x508340u:q.req_a_control_508340(k.ecx);eax=0u;return true;
    case 0x507200u:q.req_a_free_507200(k.ecx);eax=0u;return true;
    case 0x5071c0u:q.req_a_release_5071c0(k.ecx);eax=0u;return true;
    case 0x507100u:q.req_a_init_507100(k.ecx);eax=0u;return true;
    case 0x4fc9a0u:if(k.ecx!=B)return false;q.headline_open_4fc9a0(k.args[0]);eax=0u;return true;
    case 0x4fae90u:if(k.ecx!=B)return false;eax=q.player_flag_4fae90()?1u:0u;return true;
    case 0x4ff6b0u:if(k.ecx!=B)return false;q.bonus_frame_4ff6b0();eax=0u;return true;
    case 0x4ffe10u:eax=q.grade_4ffe10(k.args[0]);return true;
    case 0x4ffec0u:if(k.ecx!=B)return false;q.ring_4ffec0(k.args[0]);eax=0u;return true;
    case 0x4fb020u:q.cars_hold_4fb020();eax=0u;return true;
    case 0x4ffaa0u:if(k.ecx!=B)return false;q.section_bonus_4ffaa0();eax=0u;return true;
    case 0x4fd060u:if(k.ecx!=B)return false;q.marker_4fd060(k.args[0]);eax=0u;return true;
    case 0x4fd4e0u:if(k.ecx!=B)return false;q.ring_4fd4e0(k.args[0],k.args[1]);eax=0u;return true;
    case 0x46c2c0u:q.loader_482af0(k.args[0]);eax=0u;return true;                          // mov ecx,7F9460; jmp 482AF0
    case 0x482af0u:if(k.ecx!=B)return false;q.loader_482af0(k.args[0]);eax=0u;return true;
    case 0x46c2d0u:q.call(0x43f940u,{5u});q.reset_482b90(k.args[0]);eax=0u;return true;   // 43F940(5) (variant 5), then 482B90
    case 0x482b90u:if(k.ecx!=B)return false;q.reset_482b90(k.args[0]);eax=0u;return true;
    default:return false;
    }
}
}
