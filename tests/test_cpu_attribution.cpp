#include "system/perf.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <thread>

namespace ca=outrun::platform::cpu_attribution;
namespace pf=outrun::platform;
namespace {
std::atomic<unsigned long long> allocations{0};
unsigned checks{};
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct FakeClock {
    static inline std::uint64_t tick{},reads{};
    static std::uint64_t now(){++reads;return tick;}
};
int root_zone,a_zone,b_zone,wait_zone;
struct Scope {
    ca::ScopeToken token{};
    Scope(const void* zone,const char* name,ca::Kind kind=ca::Kind::Work){
        if(ca::active())token=ca::begin(zone,name,FakeClock::now(),kind);
    }
    ~Scope(){if(token.collector)ca::end(token,FakeClock::now());}
};
void start(){check(ca::reset(),"inactive reset refused");ca::set_enabled(true);FakeClock::tick=FakeClock::reads=0;}
void partition(){
    const auto s=ca::summary();
    check(s.root_elapsed_ticks==s.work_ticks+s.wait_ticks+s.unattributed_ticks,"summary exclusive partition");
    ca::visit([&](const ca::Bucket& b){check(b.exclusive_ticks==b.work_ticks+b.wait_ticks+b.unattributed_ticks,"row exclusive partition");});
}
ca::Bucket find(const void* zone,bool root=false){
    ca::Bucket result;ca::visit([&](const ca::Bucket& b){if(b.zone==zone&&b.root==root)result=b;});return result;
}
void off(){
    ca::set_enabled(false);check(ca::reset(),"Off reset");pf::pc_perf_enabled()=false;
    const auto registered=pf::pc_perf_zones().size();const auto before=allocations.load();
    for(unsigned i=0;i<1000;++i){
        ca::Window window;ca::Context context;context.bank=i;ca::ContextScope inherited(context);
        Scope root(&root_zone,"off root");OR2_PERF_ZONE("Off must not register");OR2_PERF_WAIT("Off wait must not register");
        check(!ca::active(),"Off collector active");
    }
    check(allocations.load()==before,"Off hot path allocates");
    check(pf::pc_perf_zones().size()==registered,"Off registers zones");
    check(ca::summary().scope_calls==0&&ca::summary().completed_samples==0,"Off modifies table");
    check(FakeClock::reads==0,"Off reads fake clock");
}
void off_report_reset(){
    // Poison otherwise inactive storage so a test observes writes/visitation,
    // rather than accepting unchanged zero counters after a needless full clear.
    ca::set_enabled(false);check(ca::reset(),"prepare inactive storage");
    auto& storage=ca::detail::collector();storage.totals.entries=1234;
    storage.buckets[0].occupied=true;storage.buckets[0].calls=17;
    auto* file=std::tmpfile();check(file!=nullptr,"open coarse Off report sink");
    const auto before=allocations.load();unsigned visited=0;
    for(unsigned i=0;i<20;++i){
        check(ca::reset(),"Off reset refused");ca::report(file,1000,300);
        pf::pc_perf_report(file,300,true);ca::visit([&](const ca::Bucket&){++visited;});
        check(ca::summary().entries==0,"Off summary exposes inactive table");
    }
    check(allocations.load()==before,"coarse Off report/reset allocates");
    check(storage.totals.entries==1234&&storage.buckets[0].calls==17,"Off report/reset touches inactive table");
    check(visited==0&&std::ftell(file)==0,"Off report visits/emits inactive table");
    check(std::fclose(file)==0,"close coarse report sink");storage.totals={};storage.buckets[0]={};
}
void nested(){
    start();const auto before=allocations.load();
    {ca::Window window;Scope root(&root_zone,"root");
     FakeClock::tick=10;{Scope a(&a_zone,"object");
      FakeClock::tick=20;{Scope b(&b_zone,"material");FakeClock::tick=40;}
      FakeClock::tick=50;{Scope wait(&wait_zone,"relay wait",ca::Kind::Wait);FakeClock::tick=70;}
      FakeClock::tick=80;}
     FakeClock::tick=100;}
    check(allocations.load()==before,"enabled hot path allocates");
    const auto s=ca::summary();check(s.completed_samples==1&&s.root_calls==1,"completed root sample");
    check(s.root_elapsed_ticks==100&&s.root_exclusive_ticks==30,"root elapsed/exclusive");
    check(s.work_ticks==50&&s.wait_ticks==20&&s.unattributed_ticks==30,"work wait unattributed split");
    const auto a=find(&a_zone);check(a.inclusive_ticks==70&&a.exclusive_ticks==30&&a.work_ticks==30,"direct child subtraction");
    check(FakeClock::reads==8,"collector adds clock reads");partition();
}
void nested_wait(){
    start();{ca::Window window;Scope root(&root_zone,"root");
     FakeClock::tick=10;{Scope wait(&wait_zone,"outer wait",ca::Kind::Wait);
      FakeClock::tick=20;{Scope work(&a_zone,"work inside wait");
       FakeClock::tick=30;{Scope inner(&b_zone,"nested wait",ca::Kind::Wait);FakeClock::tick=40;}
       FakeClock::tick=50;}
      FakeClock::tick=70;}
     FakeClock::tick=100;}
    const auto s=ca::summary();check(s.work_ticks==0&&s.wait_ticks==60&&s.unattributed_ticks==40,"nested wait counted once");
    check(find(&a_zone).wait_ticks==20,"work descendant of wait stays waiting");partition();
}
void recursive(){
    start();{ca::Window window;Scope root(&root_zone,"recursive root");
     FakeClock::tick=10;{Scope a(&a_zone,"recursive");
      FakeClock::tick=20;{Scope b(&a_zone,"recursive");
       FakeClock::tick=30;{Scope c(&a_zone,"recursive");FakeClock::tick=40;}
       FakeClock::tick=50;}
      FakeClock::tick=60;}
     FakeClock::tick=100;}
    const auto a=find(&a_zone);check(a.calls==3&&a.inclusive_ticks==90&&a.exclusive_ticks==50,"recursive scope accounting");partition();
}
void contexts(){
    start();{ca::Window window;ca::Context original;original.caller=0x44f120;original.layer=3;original.bank=219;original.object=5;original.phase=0;
     ca::ContextScope owner(original);Scope root(&root_zone,"root");
     for(unsigned i=0;i<3;++i){auto next=ca::current_context();next.node=i;next.mesh=i+20;next.material=7;next.pass=1;
      if(i==2)next.phase=1;
      {ca::ContextScope object(next);Scope a(&a_zone,"same material different contexts");++FakeClock::tick;}
      check(ca::current_context().node==ca::Unknown&&ca::current_context().bank==219,"object context restoration");}
     {ca::Window recursive_window;auto next=ca::current_context();next.caller=123;
      {ca::ContextScope temporary(next);check(ca::current_context().caller==123,"nested context active");}
      check(ca::current_context().caller==original.caller,"nested context restored");}
     check(ca::current_context().caller==original.caller,"nested Window restores context");
     FakeClock::tick=10;}
    check(ca::current_context().caller==ca::Unknown,"Window restores outside context");
    unsigned objects=0;ca::visit([&](const ca::Bucket& b){if(b.zone==&a_zone){++objects;check(b.context.node==ca::Unknown&&b.context.mesh==ca::Unknown,"default node mesh aggregation");check(b.context.object==5&&b.context.bank==219,"bank object identity retained");}});
    check(objects==2,"phase distinguishes otherwise equal object contexts");
    check(ca::summary().completed_samples==1&&ca::summary().nested_windows==1,"nested Window not a second frame");partition();
}
void lanes_and_unsupported(){
    start();{ca::Window window;Scope root(&root_zone,"root");
     std::thread foreign([]{check(!ca::active(),"foreign thread active without Window");ca::Window wrong_lane;check(!ca::active(),"foreign Window steals producer lane");Scope scope(&a_zone,"must not charge other lane");});foreign.join();
     FakeClock::tick=10;}
    check(ca::summary().completed_samples==1&&ca::summary().scope_calls==1&&ca::summary().rejected_lane_windows==1,"foreign lane falsely charged");
    {ca::Window unsupported(false);check(!ca::active(),"unsupported mode active");Scope missing(&a_zone,"unsupported");}
    check(ca::summary().unsupported_windows==1&&ca::summary().completed_samples==1,"unsupported sample silently accepted");
    partition();
}
void capped_capture(){
    start();for(unsigned i=0;i<ca::detail::SampleLimit+3;++i){ca::Window window;Scope root(&root_zone,"burst root");++FakeClock::tick;}
    const auto s=ca::summary();check(s.completed_samples==16&&s.capped_windows==3,"bounded16sample burst");
    check(s.root_calls==16&&s.root_elapsed_ticks==16&&s.scope_calls==16,"capped Window still records scopes");
    check(FakeClock::reads==32,"capped Window reads attribution clocks");partition();
}
void table_overflow(){
    start();{ca::Window window;Scope root(&root_zone,"root");
     for(unsigned i=0;i<ca::detail::BucketCount+4;++i){auto context=ca::current_context();context.object=i;ca::ContextScope identity(context);Scope a(&a_zone,"bounded object table");++FakeClock::tick;}
     ++FakeClock::tick;}
    const auto s=ca::summary();check(s.entries<=ca::detail::BucketCount&&s.table_overflow_scopes>=5,"table capacity/overflow");
    check(s.incomplete_samples==1&&s.unattributed_ticks==s.table_overflow_scopes+1,"overflow elapsed not marked unattributed");partition();
}
void collision_probe_limit(){
    start();{ca::Window window;Scope root(&root_zone,"root");
     // Distinct identities with equal low hash bits, never dereferenced. Even a
     // sparse table must stop after128 probes and report incomplete attribution.
     for(unsigned i=0;i<140;++i){
         const auto address=std::uintptr_t(0x10000000u)+std::uintptr_t(i)*ca::detail::BucketCount;
         Scope collided(reinterpret_cast<const void*>(address),"colliding identities");++FakeClock::tick;
     }
     ++FakeClock::tick;}
    const auto s=ca::summary();check(s.entries<=129&&s.entries<ca::detail::BucketCount/2,"collision lookup exceeds128probe budget");
    check(s.table_overflow_scopes>=12&&s.incomplete_samples==1,"probe exhaustion silently accepted sparse table");
    check(s.unattributed_ticks==s.table_overflow_scopes+1,"probe-exhausted work not unattributed");partition();
}
void stack_overflow(){
    start();{ca::Window window;std::array<ca::ScopeToken,ca::detail::StackCount+5> tokens;
     for(auto& token:tokens){token=ca::begin(&a_zone,"deep recursion",FakeClock::tick++);}
     for(auto it=tokens.rbegin();it!=tokens.rend();++it)ca::end(*it,FakeClock::tick++);}
    const auto s=ca::summary();check(s.stack_overflow_scopes==5&&s.max_depth==ca::detail::StackCount,"bounded recursive stack");
    check(s.incomplete_samples==1&&s.unbalanced_scopes==0,"stack overflow nesting recovery");partition();
}
void misuse_and_requests(){
    start();{ca::Window window;auto root=ca::begin(&root_zone,"root",0);auto child=ca::begin(&a_zone,"child",10);
     ca::end(root,20);ca::end(child,30);ca::end(root,40);
     check(!ca::reset(),"active reset invalidated tokens");}
    check(ca::summary().unbalanced_scopes==1&&ca::summary().incomplete_samples==1&&ca::summary().reset_refusals==1,"bad nesting/reset not explicit");partition();
    start();{ca::Window window;auto root=ca::begin(&root_zone,"root",10);ca::end(root,5);}
    check(ca::summary().clock_order_errors==1&&ca::summary().incomplete_samples==1,"backward clock not explicit");
    start();{ca::Window window;auto root=ca::begin(&root_zone,"root",0);ca::set_enabled(false);check(!ca::active(),"disable request not observed");ca::end(root,7);}
    check(ca::summary().root_elapsed_ticks==7&&ca::summary().completed_samples==1,"disable request breaks outstanding scope");
    start();{ca::Window empty;}check(ca::summary().missing_root_samples==1&&ca::summary().incomplete_samples==1,"missing root silently complete");
    start();{ca::Window broken;ca::begin(&a_zone,"unclosed",0);}
    check(ca::summary().unbalanced_scopes==1&&ca::summary().incomplete_samples==1,"unclosed scope not explicit");
}
void scope_lifetime(){
    static pf::PcPerfZone zone("PcPerfScope lifetime");
    alignas(pf::PcPerfScope) unsigned char storage[sizeof(pf::PcPerfScope)]{};
    ca::set_enabled(false);pf::pc_perf_enabled()=false;
    const auto before=zone.calls.load();
    auto* scope=::new(static_cast<void*>(storage)) pf::PcPerfScope(&zone);
    pf::pc_perf_enabled()=true;scope->~PcPerfScope();
    check(zone.calls.load()==before,"Off scope became active at destruction");
    scope=::new(static_cast<void*>(storage)) pf::PcPerfScope(nullptr);scope->~PcPerfScope();
    check(zone.calls.load()==before,"null scope read an inactive token");
    scope=::new(static_cast<void*>(storage)) pf::PcPerfScope(&zone);
    pf::pc_perf_enabled()=false;scope->~PcPerfScope();
    check(zone.calls.load()==before+1,"timer disable lost outstanding scope");
    start();pf::pc_perf_enabled()=true;
    {ca::Window window;
     auto context=ca::current_context();context.bank=219;context.object=5;context.material=1;
     const ca::ContextScope identity(context);
     try {const pf::PcPerfScope root(zone);OR2_PERF_WAIT("lifetime exception wait");
          OR2_PERF_ZONE("lifetime exception nested work");throw 7;}
     catch(int){}
    }
    auto summary=ca::summary();
    check(summary.scope_calls==3&&summary.completed_samples==1&&summary.unbalanced_scopes==0,
          "exception unwinding lost active contexts");
    const auto root=find(&zone,true);
    check(root.context.bank==219&&root.context.object==5&&root.context.material==1,
          "actual PcPerfScope lost its context");partition();
    start();pf::pc_perf_enabled()=true;
    {ca::Window window;scope=::new(static_cast<void*>(storage)) pf::PcPerfScope(&zone);
     ca::set_enabled(false);pf::pc_perf_enabled()=false;scope->~PcPerfScope();}
    summary=ca::summary();
    check(summary.scope_calls==1&&summary.completed_samples==1&&summary.unbalanced_scopes==0,
          "attribution disable lost an already constructed token");partition();
}
void integration(){
    start();pf::pc_perf_enabled()=true;
    {ca::Window window;OR2_PERF_ZONE("actual PcPerf root");{OR2_PERF_WAIT("actual PcPerf wait");{OR2_PERF_ZONE("actual PcPerf work under wait");}}}
    check(ca::summary().scope_calls==3&&ca::summary().completed_samples==1,"actual PcPerfScope integration");partition();
    pf::pc_perf_enabled()=false;
}
}
void* operator new(std::size_t bytes){allocations.fetch_add(1);if(void* result=std::malloc(bytes?bytes:1))return result;throw std::bad_alloc();}
void* operator new[](std::size_t bytes){return ::operator new(bytes);}
void operator delete(void* pointer)noexcept{std::free(pointer);}
void operator delete[](void* pointer)noexcept{std::free(pointer);}
void operator delete(void* pointer,std::size_t)noexcept{std::free(pointer);}
void operator delete[](void* pointer,std::size_t)noexcept{std::free(pointer);}
int main(int argc,char** argv){
    off();
    if constexpr(ca::Available){off_report_reset();nested();nested_wait();recursive();contexts();lanes_and_unsupported();capped_capture();table_overflow();collision_probe_limit();stack_overflow();misuse_and_requests();scope_lifetime();integration();
        nested();if(argc==2){auto* file=std::fopen(argv[1],"wb");check(file!=nullptr,"open explicit report output");ca::report(file,1000,1);check(std::fclose(file)==0,"close report output");}}
    else{ca::set_enabled(true);check(!ca::enabled(),"compiled-Out enable");{ca::Window window;check(!ca::active(),"compiled-Out active");}check(ca::summary().completed_samples==0,"compiled-Out data");}
    std::printf("CPU attribution %s: %u checks; bounded bytes=%zu, no hot allocations, fake-clock accounting\n",ca::Available?"On":"compiled-Out",checks,sizeof(ca::detail::Collector));
}
