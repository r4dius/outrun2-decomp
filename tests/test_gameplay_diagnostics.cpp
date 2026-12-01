#ifdef OR2_TEST_DIAGNOSTICS_OFF
#undef OR2_GAMEPLAY_DIAGNOSTICS
#define OR2_GAMEPLAY_DIAGNOSTICS 0
#endif
#include "platform/gameplay_diagnostics.hpp"
#include <cstdio>
#include <cstdlib>
namespace gd=outrun::platform::gameplay_diag;
unsigned checks;
void require(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
namespace {
struct FakeCounter {
    std::uint64_t value{};unsigned additions{};
    void fetch_add(std::uint64_t amount,std::memory_order order){
        require(order==std::memory_order_relaxed,"report-only additions do not impose ordering on runtime work");
        value+=amount;++additions;
    }
};
struct MockClock {
    using time_point=std::chrono::steady_clock::time_point;
    static inline unsigned reads{};
    static time_point now(){return time_point{std::chrono::nanoseconds(1000u*++reads)};}
};
struct MockSink {
    static inline FakeCounter elapsed{},calls{};
    static inline gd::Feature feature{};
    static inline bool control_plane{};
    static void add(gd::Feature f,bool keep,std::uint64_t ns){feature=f;control_plane=keep;gd::elapsed_add(elapsed,calls,ns);}
};
using Scope=gd::BasicCpuScope<MockClock,MockSink>;
void observation_gates(){
    using F=gd::Feature;
    require(!gd::world_depth_supported&&!gd::world_depth_applied&&gd::world_depth_request==-1,"world-depth trial starts unsupported and inactive");
    require(!gd::command("diag world-depth on")&&gd::world_depth_request==-1,"unsupported backend refuses world-depth request");
    if constexpr(gd::Built){
        gd::world_depth_supported=true;
        require(gd::command("diag world-depth on")&&gd::world_depth_request==1&&!gd::world_depth_applied,"world-depth request does not mutate live backend state");
        require(gd::command("diag world-depth off")&&gd::world_depth_request==0,"world-depth reference request remains asynchronous");
        gd::world_depth_request=-1;gd::world_depth_supported=false;
    }
    require(!gd::timing&&!gd::work_counters,"diagnostic baseline defaults to no optional timers or work counting");
    gd::mode=16;
    FakeCounter counter;
    for(unsigned i=0;i<1000;++i){gd::work_add(counter);Scope scope(F::World);}
    require(counter.additions==0&&MockClock::reads==0&&MockSink::elapsed.additions==0&&MockSink::calls.additions==0,
        "disabled observation performs fetch_add or reads the clock");
    gd::work_counters=true;gd::timing=true;
    gd::mode=32;gd::work_add(counter,7);{Scope scope(F::World);}
    require(counter.additions==0&&MockClock::reads==0,"gameplay counters or scopes observe frontend menus");
    gd::mode=16;gd::work_add(counter,7);{Scope scope(F::World);}
    if constexpr(gd::Built){
        require(counter.additions==1&&counter.value==7,"enabled work misses an atomic addition");
        require(MockClock::reads==2&&MockSink::elapsed.additions==1&&MockSink::calls.additions==1&&
                MockSink::elapsed.value==1000&&MockSink::calls.value==1&&MockSink::feature==F::World&&!MockSink::control_plane,
                "enabled scope misses its two clock reads or exact two counter additions");
        gd::work_counters=false;
        gd::work_add(counter,19);{Scope scope(F::Audio,true);}
        require(counter.additions==1&&MockClock::reads==4&&MockSink::elapsed.additions==2&&MockSink::calls.additions==2&&
                MockSink::feature==F::Audio&&MockSink::control_plane,"CPU timing depends on work counting");
        gd::timing=false;gd::work_counters=true;
        gd::work_add(counter,2);{Scope scope(F::World);}
        require(counter.additions==2&&counter.value==9&&MockClock::reads==4&&MockSink::calls.additions==2,
                "work counting depends on CPU timing or disabled timing still reads the clock");
        gd::mode=18;{Scope scope(F::World);}
        require(MockClock::reads==4,"paused race bypasses disabled timing");
        gd::timing=true;{Scope scope(F::World);}
        require(MockClock::reads==6&&MockSink::calls.additions==3,"explicit observation excludes a paused race");
        for(bool count:{false,true}){
            gd::work_counters=count;gd::reset_counters();
            gd::requested=gd::applied=gd::bit(F::World)|gd::bit(F::GpuDraws);
            require(gd::skip(F::World)&&!gd::gpu_draw(3),"observation gate changes actual work isolation");
            require(gd::counters.skipped[unsigned(F::World)].load()==unsigned(count)&&gd::counters.draws_skipped.load()==unsigned(count),
                "suppression bookkeeping ignores its counter gate");
            {gd::UiScope pause(true);require(gd::gpu_draw(2),"observation gate hides protected pause UI");}
            {gd::UiScope pause(true);gd::DebugUiScope debug;require(gd::gpu_draw(2),"observation gate hides protected debug UI");}
            require(gd::counters.draws==0&&gd::counters.primitives==0,"protected UI adds gameplay work counts");
            gd::requested=gd::applied=0;
            {gd::DrawScope outer(5);gd::DrawScope inner(3);require(bool(outer)&&bool(inner),"observation gate suppresses enabled nested draws");}
            require(gd::counters.draws.load()==unsigned(count)&&gd::counters.primitives.load()==5u*unsigned(count),
                "nested producer/replay bookkeeping double counts or ignores its gate");
        }
    }else{
        require(counter.additions==0&&MockClock::reads==0&&MockSink::calls.additions==0,"ordinary build performs forced diagnostic observations");
        require(!gd::command("diag counters on")&&!gd::command("diag timing on"),"ordinary build accepts observation commands");
        require(!gd::command("diag prepared-recipes on")&&!outrun::platform::g_prepared_original_recipes,
                "ordinary build accepts the volatile recipe experiment command");
        require(!gd::command("diag material-control on")&&!gd::command("diag identity-centres on")&&!gd::command("diag native-light on")&&!gd::command("diag pixel-uniforms on")&&!gd::command("diag course-shadow off"),
                "ordinary build accepts material or course isolation commands");
        require(gd::course_flags(0xabcd000fu,16)==0xabcd000fu,"ordinary course flags changed");
    }
    gd::timing=false;gd::work_counters=false;gd::mode=0;gd::requested=gd::applied=0;gd::reset_counters();
}
void surface_batch_diagnostic_gates(){
    const auto simulation=gd::bit(gd::Feature::Simulation);
    static_assert(gd::Count<64u);
    for(std::uint64_t mask=0;mask<(std::uint64_t(1)<<gd::Count);++mask)
        require(gd::surface_batch_mask_supported(mask)==(mask==0u||mask==simulation),
                "native surface mask accepts work isolation beyond simulation");
    for(unsigned bit=0;bit<64;++bit){
        const auto mask=std::uint64_t(1)<<bit;
        require(gd::surface_batch_mask_supported(mask)==(mask==simulation),"native surface mask accepts unknown bits");
        require(gd::surface_batch_mask_supported(mask|simulation)==(mask==simulation),"simulation masks another disabled feature");
        gd::applied=mask;
        require(gd::surface_batch_diagnostics_allowed()==(!gd::Built||mask==simulation),"live native surface mask diverges from pure guard");
        gd::applied=mask|simulation;
        require(gd::surface_batch_diagnostics_allowed()==(!gd::Built||mask==simulation),"live simulation plus isolation is accepted");
    }
    require(!gd::surface_batch_mask_supported(~std::uint64_t(0)),"all unknown mask bits accepted");
    for(const auto mask:{std::uint64_t(0),simulation}){
        gd::applied=mask;
        require(gd::surface_batch_diagnostics_allowed(),"normal or frozen simulation blocks native surface batches");
        for(const auto wire:{1u,2u,3u,~0u}){
            gd::wireframe_applied=wire;
            require(gd::surface_batch_diagnostics_allowed()==!gd::Built,"simulation bypasses wireframe rejection");
        }
        gd::wireframe_applied=0;gd::track_resources=true;
        require(gd::surface_batch_diagnostics_allowed()==!gd::Built,"simulation bypasses resource-attribution rejection");
        gd::track_resources=false;gd::control_ui_depth=1;gd::control_ui=false;
        require(gd::surface_batch_diagnostics_allowed()==!gd::Built,"simulation bypasses suppressed control UI");
        gd::preserve_ui=1;require(gd::surface_batch_diagnostics_allowed(),"protected debug UI loses its original native allowance");
        gd::preserve_ui=0;gd::control_ui_depth=0;
        require(gd::surface_batch_diagnostics_allowed(),"hidden control UI suppresses unrelated scene draws");
        gd::control_ui=true;
    }
    gd::applied=0;
}
}
int main(){
    using F=gd::Feature;
    observation_gates();
    surface_batch_diagnostic_gates();
#if OR2_GAMEPLAY_DIAGNOSTICS && defined(OR2_DEV_HOST_HOOKS)
#ifdef _WIN32
    _putenv_s("OR2_GAMEPLAY_DIAG_SCRIPT","0:diag minimal;1:diag all on");
#else
    setenv("OR2_GAMEPLAY_DIAG_SCRIPT","0:diag minimal;1:diag all on",1);
#endif
    gd::host_frame();require(gd::requested!=0,"desktop script executes before game_host local hook definitions");
    gd::host_frame();require(gd::requested==0,"desktop script restores work on its next frame");
#endif

    if constexpr(!gd::Built){
        gd::requested=~std::uint64_t(0);gd::applied=~std::uint64_t(0);gd::mode=16;
        for(unsigned i=0;i<gd::Count;++i){require(!gd::disabled(F(i)),"compiled-out guard");require(!gd::skip(F(i)),"compiled-out skip");}
        require(!gd::command("diag minimal"),"normal binary rejects remote grammar");
        require(!gd::command("diag surface-batches on")&&!gd::command("diag surface-cpu on"),"normal binary rejects batch diagnostic grammar");
        require(!gd::command("diag surface-index-compact on")&&!gd::command("diag surface-index-cache on"),"normal binary rejects index diagnostic grammar");
        require(!gd::command("diag surface-min 4")&&!gd::command("diag surface-min 8")&&!gd::command("diag surface-min 16"),"normal binary rejects numeric surface diagnostic grammar");
        require(gd::gpu_draw(500),"normal draw unaffected");
        require(!gd::pending(),"normal frame has no diagnostic drain");
    }else{
        require(!gd::command("diag render of"),"reject typo");
        require(!gd::command("diag world off trailing"),"reject trailing payload");
        for(unsigned i=0;i<gd::Count;++i){
            char command[80];std::snprintf(command,sizeof command,"diag %s off",gd::Keys[i]);
            require(gd::command(command),"shared command grammar off");
            require(!gd::wanted(F(i)),"request changed");
            gd::frame_begin(32,100+i);require(!gd::disabled(F(i)),"menus unaffected");
            gd::frame_begin(16,200+i);require(gd::disabled(F(i)),"race applies request");
            std::snprintf(command,sizeof command,"diag %s on",gd::Keys[i]);require(gd::command(command),"shared command grammar on");
            gd::frame_begin(16,300+i);require(!gd::disabled(F(i)),"restore feature");
        }
        require(gd::command("diag minimal"),"minimal preset");
        gd::frame_begin(16,1000);
        for(unsigned i=0;i<gd::Count;++i)require(gd::disabled(F(i)),"all workload families disabled");
        require(gd::skip_control(8,true),"player control frozen");
        require(!gd::skip_control(8,false),"init/destroy preserved");
        for(unsigned id:{359u,385u,388u,389u,405u,406u})require(!gd::skip_control(id,true),"pause/camera/UI/control plane preserved");
        require(!gd::gpu_draw(7),"GPU emission suppressed");
        {gd::UiScope keep(true);require(gd::gpu_draw(2),"pause menu remains visible");}
        require(!gd::gpu_draw(7),"UI scope restored");
        require(gd::command("diag bare")&&!gd::control_ui,"Bare preset explicitly hides control graphics");
        gd::frame_begin(18,1500);
        {gd::UiScope menu(true);gd::DrawScope draw(2);require(!bool(draw),"Bare frame suppresses pause sprite emission without disabling input");}
        {gd::UiScope menu(true);gd::DebugUiScope inspector;gd::DrawScope draw(2);require(bool(draw),"Inspector remains visible and recoverable over a bare frame");}
        require(gd::preserve_ui==0&&gd::control_ui_depth==0,"Inspector restores outer scopes");
        require(gd::command("diag all on")&&gd::control_ui,"All on restores control UI after a bare frame");
        gd::frame_begin(18,1600);
        require(gd::command("diag control-ui off"),"Independent control-UI isolation accepted");
        {gd::UiScope menu(true);require(!gd::gpu_draw(2),"UI draw suppressed independently of scene mask");}
        require(gd::gpu_draw(2),"Scene requests remain enabled during UI-only isolation");
        gd::command("diag all on");
        gd::preset(3);gd::frame_begin(16,1700);

        {gd::DrawScope producer(4);require(!bool(producer),"producer rejects packet");}
        {gd::ReplayScope replay;gd::DrawScope backend(4);require(bool(backend),"accepted replay never re-evaluates producer UI state");}
        require(gd::draw_depth==0&&gd::replay_depth==0,"scope nesting balanced");
        require(gd::command("diag all on"),"restore all");
        require(gd::command("diag counters on")&&gd::work_counters,"explicit work counting can be enabled");
        gd::frame_begin(16,2000);
        const auto before=gd::counters.draws.load();
        {gd::DrawScope first(5);require(bool(first),"direct draw allowed");gd::DrawScope nested(2);require(bool(nested),"fallback nested allowed");}
        require(gd::counters.draws.load()==before+1,"nested backend counts once");
        for(unsigned i=0;i<65;++i)gd::frame_begin(16,2000+(i+1)*16666667ull);
        require(gd::samples==6,"sixty frame warmup excluded");
        gd::enable(F::World,false);require(gd::pending(),"queue drain required before apply");
        gd::frame_begin(18,2000000000);require(gd::samples==0&&gd::warmup==59,"new generation resets sample window");
        require(gd::counters.draws==0,"new generation resets work counters");
        require(gd::command("diag timing off")&&!gd::timing,"timing overhead independently disabled");
        outrun::platform::cpu_inputs_set_lazy(true);
        require(gd::command("diag cpu-inputs off")&&gd::pending()&&outrun::platform::cpu_inputs_lazy(),"input-reference request waits for frame fence");
        gd::frame_begin(16,2500000000ull);
        require(!outrun::platform::cpu_inputs_lazy(),"eager manager input reference applied after frame fence");
        require(gd::command("diag cpu-inputs on"),"lazy manager input path can be restored");
        gd::frame_begin(16,2516666667ull);require(outrun::platform::cpu_inputs_lazy(),"lazy manager input path restored after fence");
        require(gd::command("diag counters off")&&!gd::work_counters&&gd::pending(),"work counting overhead independently disabled with a new generation");
        require(gd::command("diag attribution on")&&outrun::platform::runtime_attribution_enabled(),"call attribution can be explicitly enabled");
        require(gd::command("diag attribution off")&&!outrun::platform::runtime_attribution_enabled(),"call attribution overhead independently disabled");
        require(gd::command("diag object-constants on")&&gd::pending(),"object constants request requires a frame fence");
        require(!outrun::platform::g_object_constants_lazy,"request does not mutate an in-flight object path");
        require(gd::command("diag cull-groups on"),"group culling command accepted");
        gd::frame_begin(16,3000000000ull);
        require(outrun::platform::g_object_constants_lazy&&outrun::platform::g_node_cull_groups,"trials applied after frame fence");
        gd::command("diag object-constants off");gd::command("diag cull-groups off");gd::frame_begin(16,3016666667ull);
        require(!outrun::platform::g_object_constants_lazy&&!outrun::platform::g_node_cull_groups,"trials restored independently");
        require(!outrun::platform::g_flat_node_preparation,"static node preparation defaults Off");
        require(gd::command("diag flat-nodes on")&&gd::pending()&&!outrun::platform::g_flat_node_preparation,
            "static node request does not mutate the in-flight walker");
        gd::frame_begin(16,3020000000ull);
        require(outrun::platform::g_flat_node_preparation,"static node request applies after owner fence");
        require(gd::command("diag flat-nodes off"),"static node preparation restore accepted");
        gd::frame_begin(16,3025000000ull);
        require(!outrun::platform::g_flat_node_preparation,"static node preparation restores independently");
        require(!outrun::platform::g_static_material_control,"direct material control defaults Off");
        require(gd::command("diag material-control on")&&gd::pending()&&!outrun::platform::g_static_material_control,
            "material-control request waits for the owner fence");
        gd::frame_begin(16,3026000000ull);
        require(outrun::platform::g_static_material_control,"material-control request applies at frame boundary");
        require(gd::command("diag material-control off"),"material-control restore accepted");
        gd::frame_begin(16,3027000000ull);
        require(!outrun::platform::g_static_material_control,"material-control restore is independent");
        require(!outrun::platform::g_identity_world_centres,"identity coordinate trial defaults Off");
        require(gd::command("diag identity-centres on")&&gd::pending()&&!outrun::platform::g_identity_world_centres,
            "identity coordinate request waits for the owner fence");
        gd::frame_begin(16,1000000030u);
        require(outrun::platform::g_identity_world_centres,"identity coordinate request applies at frame boundary");
        require(gd::command("diag identity-centres off"),"identity coordinate restore accepted");
        gd::frame_begin(16,1000000040u);
        require(!outrun::platform::g_identity_world_centres,"identity coordinate restore is independent");
        require(!outrun::platform::g_render_light_native,"native render light trial defaults Off");
        require(gd::command("diag native-light on")&&gd::pending()&&!outrun::platform::g_render_light_native,
            "native light request waits for the owner fence");
        gd::frame_begin(16,1000000050u);
        require(outrun::platform::g_render_light_native,"native light request applies at frame boundary");
        require(gd::command("diag native-light off"),"native light restore accepted");
        gd::frame_begin(16,1000000060u);
        require(!outrun::platform::g_render_light_native,"native light restore is independent");
        require(!outrun::platform::g_pixel_uniform_usage,"pixel uniform trial defaults Off");
        require(gd::command("diag pixel-uniforms on")&&gd::pending()&&!outrun::platform::g_pixel_uniform_usage,
            "pixel uniform request waits for the owner fence");
        gd::frame_begin(16,1000000070u);
        require(outrun::platform::g_pixel_uniform_usage,"pixel uniform request applies at frame boundary");
        require(gd::command("diag pixel-uniforms off"),"pixel uniform restore accepted");
        gd::frame_begin(16,1000000080u);
        require(!outrun::platform::g_pixel_uniform_usage&&!outrun::platform::g_render_light_native,
            "pixel uniform restore is independent of native math");
        {
            const char* off[]{"diag course-rain off","diag course-sun off","diag course-shadow off","diag course-headlights off"};
            const char* on[]{"diag course-rain on","diag course-sun on","diag course-shadow on","diag course-headlights on"};
            std::uint64_t tick=3027100000ull;
            for(unsigned pass=0;pass<4;++pass){
                const unsigned flag=1u<<pass;
                require(gd::command(off[pass])&&gd::pending()&&gd::course_allowed(flag,16),"Course sub-pass waits for frame fence");
                gd::frame_begin(16,tick++);
                require(!gd::course_allowed(flag,16)&&!gd::surface_batch_diagnostics_allowed(),"Applied child isolation keeps unqualified native trials ordinary");
                require(gd::course_flags(0xabcd000fu,16)==(0xabcd000fu&~flag),"Child isolation preserves unrelated and unknown course flags");
                require(gd::course_flags(0xabcd000fu,32)==0xabcd000fu,"Course isolation does not alter menus");
                require(gd::command(on[pass]),"Course sub-pass restore accepted");gd::frame_begin(16,tick++);
                require(gd::course_allowed(flag,16),"Course sub-pass restores independently");
            }
            gd::command("diag course-shadow off");gd::frame_begin(16,tick++);
            gd::preset(0);require(gd::pending(),"All On schedules course sub-pass restoration");gd::frame_begin(16,tick++);
            require(gd::course_applied==15u&&gd::course_requested==15u,"All On restores every course sub-pass");
        }
        require(!outrun::platform::g_surface_batches&&!outrun::platform::g_surface_batches_cpu_fast&&!outrun::platform::g_surface_batches_validate,
            "surface collection, CPU reduction and intrusive oracle default Off");
        for(const char* name:{"surface-batches","surface-cpu","surface-validate","surface-native"}){
            char command[80];std::snprintf(command,sizeof command,"diag %s on",name);
            require(gd::command(command)&&gd::pending(),"surface command requires frame fence");
        }
        require(!outrun::platform::g_surface_batches&&!outrun::platform::g_surface_batches_cpu_fast,"surface request does not mutate in-flight work");
        gd::frame_begin(16,3033333334ull);
        require(outrun::platform::g_surface_batches&&outrun::platform::g_surface_batches_cpu_fast&&outrun::platform::g_surface_batches_validate&&
            outrun::platform::g_surface_batches_native.load(),"independent surface paths applied after fence");
        for(const char* name:{"surface-batches","surface-cpu","surface-validate","surface-native"}){
            char command[80];std::snprintf(command,sizeof command,"diag %s off",name);require(gd::command(command),"surface path restore accepted");
        }
        gd::frame_begin(16,3050000001ull);
        require(!outrun::platform::g_surface_batches&&!outrun::platform::g_surface_batches_cpu_fast&&!outrun::platform::g_surface_batches_validate&&
            !outrun::platform::g_surface_batches_native.load(),"surface paths restored independently");
        gd::command("diag surface-native on");gd::frame_begin(16,3066666668ull);
        require(!outrun::platform::g_surface_index_compact&&!outrun::platform::g_surface_index_cache.load(),"index paths default Off independently");
        require(gd::command("diag surface-index-compact on")&&gd::command("diag surface-index-cache on")&&gd::pending(),"index changes request a frame fence");
        require(!outrun::platform::g_surface_index_compact&&!outrun::platform::g_surface_index_cache.load(),"index commands leave in-flight source work unchanged");
        gd::frame_begin(16,3083333335ull);
        require(outrun::platform::g_surface_index_compact&&outrun::platform::g_surface_index_cache.load(),"index paths apply after the pending-work fence");
        require(gd::command("diag surface-index-compact off")&&gd::command("diag surface-index-cache off"),"index paths restore independently");
        gd::frame_begin(16,3100000002ull);
        require(!outrun::platform::g_surface_index_compact&&!outrun::platform::g_surface_index_cache.load(),"original index paths restored");
        require(outrun::platform::g_surface_min_records==4u,"surface minimum defaults to four records");
        for(const unsigned minimum:{8u,16u,4u}){
            const auto before=outrun::platform::g_surface_min_records;
            char command[80];std::snprintf(command,sizeof command,"diag surface-min %u",minimum);
            require(gd::command(command)&&gd::pending(),"minimum record request requires the render-work frame fence");
            require(outrun::platform::g_surface_min_records==before,"minimum record request mutates in-flight batch selection");
            gd::frame_begin(16,3120000000ull+minimum);
            require(outrun::platform::g_surface_min_records==minimum&&!gd::pending(),"minimum record selection did not apply after the frame fence");
        }
        for(const char* invalid:{"diag surface-min 0","diag surface-min 3","diag surface-min 5","diag surface-min 32",
             "diag surface-min -4","diag surface-min +4","diag surface-min 04","diag surface-min 4 ",
             "diag surface-min 4 extra","diag surface-min 4\ndiag all on","diag surface-min","diag surface-min 4294967296"}){
            const auto request=gd::surface_min_request.load();const auto revision=gd::configuration_revision.load();
            require(!gd::command(invalid)&&gd::surface_min_request==request&&gd::configuration_revision==revision,
                    "invalid numeric minimum changes the requested configuration");
            require(outrun::platform::g_surface_min_records==4u,"invalid minimum changes live selection");
        }
        require(gd::command("diag report")&&gd::report_requested,"manual report request");
        require(gd::display_feature(0x49f3e0,8)==F::Player,"player display attribution");
        require(gd::display_feature(0x4879b0,20)==F::Traffic,"traffic display attribution");
        require(gd::display_feature(0x44f120,390)==F::World,"world display attribution");
        require(gd::display_feature(0x4521c0,391)==F::Sky,"sky display attribution");
    }
    std::printf("Gameplay diagnostics: %u checks, built=%u; masks, menu immunity, lifecycle, producer/replay, warmup and restoration\n",checks,unsigned(gd::Built));
}
