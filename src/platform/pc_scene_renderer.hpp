#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_appearance_transition.hpp"
#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_flat_node_preparation.hpp"
#include "platform/pc_static_material_control.hpp"
#include "render/typed_renderer.hpp"
// Owner of the ported PC renderer state for the native runtime: renderer
// globals, render queues, the 89B564 matrix stack, the SCN_ENV environment,
// the frame targets and the scene display globals. It executes the event
// callbacks it owns (SCN_ENV init 449FC0 / control 44A890) and runs the
// frame renderer 449050 over the runtime's event state, dispatching the
// display callbacks that are ported:
//   405830 EXEC_DRAW alpha flush, 49A650 (RET), 49F500 -> 46C140 (when the
//   shared car, the body work and the bank of the car are available).
// It also owns the CAMERA event (385, function 0x0D: 484EE0 init, 485FE0
// control, whose device stores go through 410F90 and set the queue view).
// Other display callbacks are counted in unported_displays and skipped, so a
// frame never pretends to draw something that is not ported.
#include "platform/pc_frame_render.hpp"
#include "platform/pc_glare.hpp"
#include "platform/pc_scene_environment.hpp"
#include "platform/course_environment_runtime.hpp"
#include "platform/pc_vehicle_display.hpp"
#include "platform/retail_asset_store.hpp"
#include "driving/pc_camera.hpp"
#include "driving/pc_race_camera.hpp"
#include "platform/frontend_vehicle_data.hpp"
#include <array>
#include <deque>
#include <atomic>
#include <exception>
#include <thread>
#include <tuple>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <optional>
#include <set>
#include <string>
namespace outrun::render {struct NativeSpriteVertex;struct NativeMaterialTexture;class NativeMeshSource;}
namespace outrun::render::typed {template<class T>struct View;template<class Tag>struct Handle;struct TextureTag;struct PassDesc;class Resources;}
namespace outrun::platform {
class PcRaceMemory;
struct PcTypedModelBank;
namespace typed_model_detail {struct State;struct SourcePreparation;struct Profile;}
enum class SunOcclusionShape : std::uint8_t { OriginalFan, AuthoredStrip, ScreenSquare };

class PcSceneRenderer {
public:
    explicit PcSceneRenderer(PcSceneServices& device);
    ~PcSceneRenderer();
    void stop_model_switch();
    // Retire queued recipe consumers and resource leases before bank mutation.
    void retire_prepared_recipes();
    // Private explicit load/settings stage; Flush only looks up families.
    void prepare_native_pass_resources();
    static bool stage_bank_preparation_enabled();
    // Scene-thread requests join the next cold publication. The lease returned
    // by typed_model_bank keeps the current asset alive while preparing a draw.
    void request_typed_model_textures(std::uint32_t resource,render::typed::View<std::uint32_t> slots);
    PcTypedModelBank typed_model_bank(std::uint32_t resource)const;
    // Empty square data selects the authored sun mesh and its installed WVP.
    bool submit_typed_sun_occlusion(std::uint32_t handle,SunOcclusionShape,render::typed::PassDesc,
        render::typed::View<render::NativeSpriteVertex> square);
    // nullopt selects the existing query until a typed issue has been recorded.
    std::optional<bool> typed_sun_coverage(SunOcclusionShape,std::uint32_t& samples)const;
    // Event callback owned here (returns false when the token is not).
    bool invoke(std::uint32_t callback,std::uint32_t work,std::uint32_t event_id,std::uint32_t mode_78026c,
                std::uint32_t race_mode_780258);
    // 4857C0 (pause Retry/Quit): views 0/1 move to the scripted view 0x1A
    // (4833E0, 485590 over 818FE8 entry 0x1A in 30 frames, 484DF0, 484BD0).
    void camera_reset_4857c0();
    // One frame (449050) over the runtime event state.
    void render_frame(driving::PcEventControlState& events,std::uint32_t mode_78026c,
                      const std::array<std::uint8_t,64>* course_matrix=nullptr);
    // 449220: the C2C photo request's scene pass into the current render target (pc_frame_render.hpp).
    bool render_photo_pass(driving::PcEventControlState& events,std::uint32_t mode_78026c,render::typed::TargetHandle target={});
    PcSceneServices& device(){return device_;}
#if OR2_GAMEPLAY_DIAGNOSTICS
    void diagnostic_report();
#endif
    PcRenderGlobals& globals(){return globals_;}
    PcSceneEnvironment& environment(){return environment_;}
    PcFrameState& frame(){return frame_;}
    std::map<std::uint32_t,std::uint32_t> unported_displays;  // callback -> count
    std::map<std::uint32_t,std::uint32_t> unported_leaves;    // pc -> count
    // Diagnostic: per display callback, its calls and the 2D nodes (42CFE0 / 42D0C0) queued while
    // it ran: a display the original draws with that queues nothing over a whole run is suspect.
    std::map<std::uint32_t,std::array<std::uint64_t,2>> display_2d;
    std::uint32_t frames{},environment_inits{},environment_controls{},alpha_flushes{};
    // Device capabilities 404250 could not use (RendererInitNoCube / NoShadowTexture).
    std::uint32_t renderer_init_gaps{};
    // 44A890 frames that failed (an unbound gate query, a read outside a view...): the frame's
    // environment control is skipped and counted here; its first and last messages are kept
    // apart (last_error is shared with the other passes).
    std::uint32_t environment_unanswered{};
    std::string environment_error_first,environment_error_last;
    std::string last_error;
    // Shared car 799D18 and camera 79F574 views for the 44A8DF update
    // (false when the runtime has none).
    std::function<bool(driving::Bytes& vehicle,driving::Bytes& camera)> vehicle_camera;
    std::function<unsigned(driving::Bytes)> vehicle_visual_model;
    // 49B2D0: the start countdown word 8367BC (44A890 table-2 gate).
    std::function<std::uint16_t()> timer_49b2d0;
    // 49EED0: the attract demo round [83DAF4] (44A890 table-0 gate).
    std::function<std::uint32_t()> demo_round_49eed0;
    // Race inputs of the CAMERA control in game mode 16 (timer 8367BC, 780258,
    // 82E7EC, 7D6778, 780270, 43EB60); car and live tables are filled here.
    std::function<bool(driving::PcRaceCameraInputs&)> race_camera_inputs;
    // Body work 82E7F0 of the shared car (46AE70 wheel angles).
    std::function<bool(driving::Bytes& body)> body_view;
    // Race robot displays 4879B0/4879D0 (race_robots_runtime.hpp): false when
    // the callback is not one of them.
    std::function<bool(std::uint32_t callback,std::uint32_t work)> robot_display;
    std::function<bool(std::uint32_t callback,std::uint32_t work)> ghost_display;   // Time Attack ghost cars 4AE5F0/4ADAC0
    // 43FB40's [work+0xD10] of a car event (8..0x1F) during C2C requests: the colour kind (1..5) of a car
    // the request marks; false when the work is no car's.
    std::function<bool(std::uint32_t work,std::uint32_t& kind)> car_work_d10;
    // ---- race manager (event 359) display 44FE00: begin ----
    std::function<bool(std::uint32_t callback)> race_manager_display;
    // ---- race manager display: end ----
    // Event state of the runtime (flags of 385/386 read by the callbacks).
    void set_events(const driving::PcEventControlState* events){events_=events;}
    const driving::PcEventControlState* events()const{return events_;}
    std::uint32_t current_mode()const{return current_mode_;}   // [78026C] of the frame being rendered
    // Environment blend words 7D2934 / 7D28D8 (44AB10), read by the sun flare (44A690).
    std::int16_t& environment_time_7d2934(){return time_7d2934_;}
    float& environment_duration_7d28d8(){return duration_7d28d8_;}
    // Frontend camera inputs (819634 preset, 780248 pause, 82E7D4 scene).
    std::int32_t camera_preset_819634{};
    std::uint8_t pause_780248{},scene_82e7d4{};
    // 55A930(7F9460) = [7F9460+60]: the C2C request manager's state (variant 5; 0 otherwise), read
    // by 46BD30 (request-car lighting) through the race car display.
    std::uint32_t request_manager_7f94c0{};
    // The globals 43FB40 / 4400C0 read ([780258], 45C440 [7F2428], 43F9C0, 55A930, 4AF5A0 the
    // SCN_EFC shadow bit): the game host sets them before each 449050 (they were never fed before
    // 2026-10-17: no Heart Attack / request colouring and no event shadow pass at all).
    PcSceneDisplayGlobals& scene_display(){return scene_;}
    std::int32_t interpolation_override_82e7d8{};   // 82E7D8 (4872E0), read by 4493E0
    // The game host binds the authoritative event-7 word. A copy published
    // during presentation is too late for CAMERA control/high-rate replay.
    std::function<std::int32_t()> interpolation_override_source;
    std::int32_t camera_interpolation_override()const{
        return interpolation_override_source?interpolation_override_source():interpolation_override_82e7d8;
    }
    // The same for the pause word [780248] that CAMERA control (485FE0) reads: pause_780248 is
    // published once per frame, so a frame that runs several ticks (the catch-up after a stall
    // while the pause menu closes) kept the camera paused while the resumed car drove off, and
    // the camera jumped back behind it on the next frame.
    std::function<std::uint8_t()> pause_source;
    std::uint8_t camera_pause_780248()const{return pause_source?pause_source():pause_780248;}
    // [799CA0]: the AUTOSCENE (event 6) work, read by 4493E0 through 4B5FD0 (+1C) while event 6 runs;
    // bound by the platform to the robots runtime's work (race_robots_runtime.hpp).
    const std::uint8_t* autoscene_work_799ca0{};
    std::uint32_t camera_inits{},camera_controls{},camera_unanswered{},car_displays{},race_car_displays{};
    // PMT banks (inflated archive bytes) loaded through the native loader
    // 42E490..42E8C0 onto the device.
    bool load_bank(std::uint32_t resource,std::vector<std::uint8_t> pmt,std::string& error);
    bool bank_loaded(std::uint32_t resource)const{return owned_banks_.count(resource)!=0;}
    // Port: the PC loads the banks of its 448AD0 requests in the background, a
    // few objects and textures at a time. queue_bank starts such a load,
    // step_banks advances the queued loads for up to budget_ms (once per frame),
    // and load_bank finishes a queued bank at once when it is drawn earlier.
    // Without this the whole load lands on the frame of the first draw (the
    // first traffic car: 200-300 ms on the console).
    // step_banks with budget_ms <= 0 runs the whole queue at once (the host runner: the same
    // device handles on every run).
    enum class BankPreparation { Default, StartupSource, StreamedWorld };
    bool queue_bank(std::uint32_t resource,std::vector<std::uint8_t> pmt,std::string& error,
                    BankPreparation preparation=BankPreparation::Default);
    bool bank_queued(std::uint32_t resource)const;
    void step_banks(double budget_ms,bool prepare_alternates=true);
    // Port (section-change spikes): a queued bank a draw needs now, advanced within this frame's
    // draw budget (DrawBankBudgetMs, set by each budgeted step_banks) instead of finished whole;
    // true once installed. The draw skips the object until then (a frame or two at a section
    // change), where load_bank stalled the frame (~100 ms on the console). Without a budget
    // (step_banks(0): the host lockstep runs) it finishes the bank as load_bank does.
    bool advance_bank(std::uint32_t resource);
    static constexpr double DrawBankBudgetMs=3.0;
    double draw_bank_budget_ms_{-1.0};   // left this frame; < 0: unlimited
    // Inflated PMT bytes of a resource ID (the display loads a missing bank
    // through it; false when the resource is not available).
    std::function<bool(std::uint32_t resource,std::vector<std::uint8_t>& pmt)> bank_source;
    // Port (enhancements/arcade_models.hpp, MODELS changed in a race): bank `resource`'s file read
    // again with the current choice (its relative path, inflated PMT); false when it has no file.
    std::function<bool(std::uint32_t resource,std::string& relative,std::vector<std::uint8_t>& pmt)> bank_reread;
    // The files MODELS changes in the store's caches (listed on the game thread), read again on the
    // switch's thread (any thread), then put in place with the course lanes' new section lists in
    // the swap's frame (game thread): later loads and the course sections follow the switch.
    std::function<std::vector<RetailModelFile>()> model_files;
    std::function<void(RetailModelFile&)> model_file_read;
    // (returns the course section list files the race holds, lower case: native_race_area_model_lists_refresh)
    std::function<std::vector<std::string>(std::vector<RetailModelFile>&)> model_files_install;
    // The resident banks whose model file changes with MODELS loaded again and put in place of the
    // old ones (same object and texture counts; the course sections, drawn through their own section
    // lists, and the banks other modules map wait for their next load).
    // In a race (background reads on) the files are read and converted, and their arcade textures
    // converted, on a thread of their own first (ModelSwitch); the banks are put in place in one
    // frame once all is ready, the old ones drawn until then (r4dius 2026-10-21).
    struct ModelSwitch {
        std::atomic<bool> done{};
        std::atomic<bool> cancel{};   // checked between indivisible file/bank reads
        std::vector<std::tuple<std::uint32_t,std::string,std::vector<std::uint8_t>>> banks;   // id, relative path, PMT
        std::vector<std::string> textures;   // their arcade textures asked of the arcade worker
        std::vector<RetailModelFile> files;   // the cached files read again (model_files)
        std::exception_ptr failure;   // published with done; never escapes the worker
    };
    void reload_model_banks();
    void reload_model_banks(std::vector<std::tuple<std::uint32_t,std::string,std::vector<std::uint8_t>>> banks);
    // The course section list files refreshed with the swap (lower case): a course section bank (cs_*)
    // is swapped only when its list is one of them, else at its next load.
    std::vector<std::string> course_lists_swap;
    std::shared_ptr<ModelSwitch> model_switch_;unsigned model_switch_for_{};std::thread model_switch_thread_;
    unsigned model_generation_{};
    bool rendered_arcade_models_{};
    std::uint32_t bank_failures{};
    // PC 4103F0(handle, kind): SetVertexShader(NULL), then the shader record
    // of every material of object handle&0xFFFF of bank handle>>16 (4104D0).
    // 0 when the bank has no such object (448810 +0C: 0 when not loaded).
    std::uint32_t object_shaders_4103f0(std::uint32_t handle,std::uint32_t kind);
    // PC 4066D0(handle, type): group type word (+28) of every group of the
    // object; PC 406730(handle, and, or): flags of its first mesh record.
    // Both return 0 for -1 or an object the bank does not have.
    std::uint32_t object_group_type_4066d0(std::uint32_t handle,std::uint32_t type);
    std::uint32_t object_mesh_flags_406730(std::uint32_t handle,std::uint32_t and_mask,std::uint32_t or_mask);
    // 89EDBC (4103A0) / 89EDD4 read by the material setup.
    PcShaderGlobals shader_globals{};
    // Clear colour 89BD5C written by 40EC60 (owned by the runtime).
    const std::uint32_t* clear_colour_89bd5c{};
    // Shared sun list words 7D26A8 (three u32, owned by the runtime and also
    // written by the preview 48C170) and the select table 844A08
    // (common/sel_dl_edit0.tgt) that token 0x844A08 resolves to.
    void bind_sun_lists(std::array<std::uint8_t,12>* lists){sun_lists_=lists;}
    void bind_select_table(const std::vector<std::uint8_t>* table){select_table_=table;}
    // The course environment records (44A940 fixed the 7D3A00 / 7D26A8 / 7D26B4 list pointers into
    // them when START loaded the course) and the collision course 44A8DF reads, both owned by START,
    // and the single 7D28B0 flags / 7D28C8 phase (written by 449FC0, 44AA80 and 44A8DF): the
    // renderer's environment() copies mirror them around each environment callback and frame.
    // Fog record enables are also shared with START's 4518A0 and frontend 4518C0.
    void bind_course_environment(CourseEnvironmentRuntime* environment,const CourseWorldRuntime* world,
                                 std::array<std::uint32_t,6>* flags_7d28b0,std::uint32_t* phase_7d28c8,
                                 std::array<std::uint32_t,3>* fog_enabled_7d3a10=nullptr){
        course_environment_=environment;course_world_=world;bound_flags_=flags_7d28b0;bound_phase_=phase_7d28c8;
        bound_fog_enabled_=fog_enabled_7d3a10;}
    // 44C610 / 44C640's record [[[7D3188]+14]+58] (i16 trigger, u8 seconds at +2) while the AREA
    // event 390 runs: false when there is none (both then answer their defaults 100 / 2).
    std::function<bool(std::array<std::uint8_t,4>&)> transition_record_44c610;
    // Runs fn over the environment frame/context (fog, sun lists resolved,
    // local lights, blend context) and writes the retained state back. Used
    // by 44A8DF and by the preview initializer 4A7270 (449F50).
    void with_environment(driving::Bytes vehicle,driving::Bytes camera,
        const std::function<void(driving::PcEnvironmentFrame&,const driving::CourseCollisionTables&,driving::PcEnvironmentBlendContext&)>& fn);
    driving::PcMatrixStack& matrices(){return matrices_;}
    // scn-efc: loaded bank resources (nullptr when the bank is not loaded).
    PcPmtResources* bank_resources(std::uint32_t resource){auto it=banks_.find(resource);return it==banks_.end()?nullptr:it->second;}
    // scn-efc: display callbacks owned outside the renderer (41BD10 PART_EFC);
    // returns true when the callback was handled.
    std::function<bool(std::uint32_t callback)> external_display;
    std::function<void(const char* stage,std::uint32_t value)> trace;   // development breadcrumbs (autoplay trace=1)
    // ---- race AREA/SKY (events 390/391) display hook: begin ----
    // Display callbacks not handled above are offered to this hook first
    // (callback, work, event id); true when it handled the callback.
    std::function<bool(std::uint32_t callback,std::uint32_t work,std::uint32_t event_id)> race_area_display;
    // PC 2D sprite renderer: display 428170 and the frame leaf 42D710 (sprite_2d_runtime).
    std::function<bool(std::uint32_t callback)> sprite2d_display;
    std::function<bool(std::uint32_t pc,std::uint32_t arg)> leaf_hook;
    // Port profiling (optional): inclusive time of each display callback
    // (kind 0) and frame leaf (kind 1) of render_frame, in nanoseconds.
    void (*profile)(std::uint32_t kind,std::uint32_t pc,std::uint64_t ns){};
    PcFlushContext& flush_context(){return *flush_;}
    // The presenter has resolved the scene; composite/capture before its UI.
    void appearance_scene_complete();
    // Car shadow volumes (pc_shadow_volume): 46BA20 / 46BB20 on the shared car
    // work (the shadow objects and blocks live in a renderer-owned heap at
    // PC-shaped addresses stored in the car words +2B8..+2C4), and the draw
    // leaves 422550 / 422740 of 46BD30. False (and shadow_error) when a bank
    // or the device cannot serve them.
    // Bootstrap 41784F: the pixel shader 623830 of 95AF9C (particles 41B550),
    // created on first use.
    std::uint32_t pixel_shader_95af9c();
    bool shadow_alloc(driving::Bytes car);
    // Part 1 starts an articulated vehicle, part 2 finishes it. All its
    // volumes enter stencil before any darkening, so their overlap is a union.
    void draw_traffic_shadow(std::uint32_t id,unsigned alpha=0x5fu,unsigned part=0);
    bool shadow_free(driving::Bytes car);
    std::uint32_t shadow_allocs{},shadow_draws{},shadow_failures{};
    // The draw leaves stay reported as unported until the stencil/vertex
    // shader path is validated on screen (host: OR2_SHADOW_DRAW=1).
    bool shadow_draw_enabled{};
    std::string shadow_error;
    PcRenderContext& queue_context(){return *queue_;}
    // Car reflection cube (414340): the culling view the leaf keeps in step
    // with 95D860 / 404310, and the alpha flush 405830 of its face scenes.
    PcRenderView& render_view(){return view_;}
    // PC screen size 740C8C/740C90 seen by the camera (camera_fov 483C10, +B8 at 484EE0).
    void set_screen(float width,float height);
    float screen_width()const{return screen_.width_740c8c;}
    // 406630(token, texture): the bank texture slot token&FFFF of bank token>>16 takes
    // `texture` (the previous one released). False when the bank is not loaded (the
    // PC reads through a null record there); indices past the bank's count do nothing.
    bool texture_swap_406630(std::uint32_t token,std::uint32_t texture);
    bool bind_car_reflection(std::uint32_t token,std::uint32_t compatibility_texture);
    // The producer publishes a complete sampled cube with a lease to its owner.
    // Clear with an empty texture before retiring the producer or changing route.
    bool set_typed_reflection_texture(render::typed::Resources&,const render::NativeMaterialTexture&,
        std::shared_ptr<const void> lease);
    // A recreated dynamic texture must follow every resident/deferred material.
    void replace_texture_bindings(std::uint32_t previous,std::uint32_t replacement);
    std::uint32_t texture_swaps{},texture_swap_failures{},texture_swaps_deferred{};
    // Swaps asked before their bank was loaded (the PC loads it earlier): applied by load_bank.
    std::vector<std::pair<std::uint32_t,std::uint32_t>> pending_swaps_406630;
    // 4489F0 (scene end): the PC releases every bank but the first and the kind-7 ones, and the
    // next use loads them again with their own textures. The port keeps its banks resident, so
    // the slots 406630 changed get back the textures they had before the first swap (kept here,
    // token -> original handle, one reference each) instead of keeping the reflection cube.
    void restore_texture_swaps_4489f0();
    // Port (enhancements/texture_packs.hpp): every loaded bank's textures made again from their
    // records (TEXTURES changed in the menus: arcade / PC), in place; 406630 swaps kept.
    void remake_bank_textures();
    unsigned texture_generation_{};
    // In a race the arcade textures of every bank are converted on the arcade worker first; the
    // textures change in one frame once they are all ready.
    std::vector<std::string> texture_switch_wait_;unsigned texture_switch_for_{};bool texture_switch_asked_{};
    std::map<std::uint32_t,std::uint32_t> swapped_originals_406630;
    // 46BBC0(car): 406630(5B2FE4[car +11 model], [8A89F4] the reflection cube).
    bool environment_map_46bbc0(driving::Bytes car);
    void flush_alpha_405830(){flush_alpha();}
    // ---- race AREA/SKY display hook: end ----
private:
    std::array<std::uint8_t,12>* sun_lists_{};
    CourseEnvironmentRuntime* course_environment_{};
    const CourseWorldRuntime* course_world_{};
    std::array<std::uint32_t,6>* bound_flags_{};
    std::uint32_t* bound_phase_{};
    std::array<std::uint32_t,3>* bound_fog_enabled_{};
    void pull_flags();
    void push_flags();
    void push_fog_enabled();
    std::uint32_t environment_frame_44a890(std::uint32_t mode_78026c,std::uint32_t race_mode_780258);
    const std::vector<std::uint8_t>* select_table_{};
    driving::Bytes environment_list(std::uint32_t token);
    void pull_lists();
    void push_lists();
    // post_load: the object calls the game made on the bank after its load (4103F0 shader kind,
    // 4066D0 group type, 406730 mesh flags: {pc, object, arg, arg}), made again on the bank a MODELS
    // switch puts in its place (the sky and backgrounds lost them: drawn with no shader).
    // A 4103F0 event also records the group type in effect at shader creation.
    struct Bank { std::shared_ptr<const std::vector<std::uint8_t>> pmt;
        std::shared_ptr<const render::NativeMeshSource> native_source;
        std::shared_ptr<typed_model_detail::SourcePreparation> native_source_preparation;
        PcPmtResources resources; PcModelBank model;
        bool prepare_world_ahead{};
        std::unique_ptr<PcFlatNodeBank> flat_nodes;bool flat_nodes_attempted{};
#if OR2_GAMEPLAY_DIAGNOSTICS
        std::shared_ptr<const PcConnectorCullGroups> connector_groups;
#endif
        std::unique_ptr<PcStaticMaterialBank> static_materials;bool static_materials_attempted{};
        std::vector<std::array<std::uint32_t,4>> post_load; };
    void note_post_load(std::uint32_t resource,std::array<std::uint32_t,4> call);
    std::map<std::uint32_t,std::unique_ptr<Bank>> owned_banks_;
    std::unique_ptr<typed_model_detail::State> typed_models_;
    std::shared_ptr<render::PreparedPmtMipBudget> native_mip_budget_;
    std::set<std::uint32_t> reflection_texture_slots_;
    typed_model_detail::State* ensure_typed_render_state();
    std::shared_ptr<const render::NativeMeshSource> typed_mesh_source(
        Bank&,typed_model_detail::State&,std::string& error);
    void prepare_typed_model_banks(std::uint32_t requested_resource=~0u,
                                   const typed_model_detail::Profile* requested_profile=nullptr);
    void prepare_typed_model_geometry(std::uint32_t resource,Bank&);
    void queue_typed_model_geometry(std::uint32_t resource,Bank&);
    void prepare_typed_model_textures(std::uint32_t resource,Bank&);
    render::typed::Handle<render::typed::TextureTag> resolve_typed_colour_texture(std::uint32_t,const PcPmtResources&,
        std::shared_ptr<const void>* lifetime=nullptr);
    bool flush_typed_models(PcFlushContext&,const PcRenderQueue&,const std::vector<std::uint32_t>&);
    bool flat_nodes_active_{},flat_nodes_pending_{true};
    void prepare_flat_node_frame(bool eligible);
    void retire_flat_node_preparations();
    std::unique_ptr<PcStaticMaterialScratch> static_material_scratch_;
    bool static_material_active_{},static_material_pending_{true},static_material_allocation_failed_{};
    void prepare_static_material_frame(bool eligible);
    void retire_static_material_control();
    struct PendingBank { std::uint32_t resource{}; std::unique_ptr<Bank> bank; PcPmtLoadCursor cursor{}; bool textures{};
        std::uint64_t queued_tick{};unsigned observed_draw_requests{};
        bool arcade_asked{}; std::vector<std::string> arcade_wait; unsigned arcade_waited{}; };   // its arcade textures asked of the worker (step_banks in a race)
    std::vector<PendingBank> pending_banks_;
    // Port (TEXTURES): the other version (arcade / PC) of the installed banks' textures made ahead,
    // in what is left of the frame's loading budget, so a switch only moves redirects (bank
    // resource, texture index). An arcade texture is made once the worker has converted it.
    std::deque<std::pair<std::uint32_t,std::uint32_t>> premake_;
    void premake_other_textures(double budget_ms);
    // Port diagnostic (OR2_GAMEPLAY_DIAGNOSTICS): bank texture slots and TEXTURES redirects naming a
    // texture the device no longer holds (drawn with the black placeholder), after a MODELS or
    // TEXTURES switch and again two seconds later.
    void audit_bank_textures(const char* when);
    unsigned audit_countdown_{};
    std::unique_ptr<Bank> open_bank(std::vector<std::uint8_t> pmt,std::string& error);
    // Port (enhancements car_lighting_pc): the arcade cars' lighting the banks have (open_bank applies the
    // current choice; a change in the menus re-applies it to every bank, run_frame).
    bool car_lighting_pc_{};
    void apply_car_lighting(bool pc);
    bool step_bank(PendingBank& p);                  // one object or texture; true when the bank is complete
    void install_bank(std::uint32_t resource,std::unique_ptr<Bank> bank);
    PcShaderCache shader_cache_{};
    const driving::PcEventControlState* events_{};
    float glare_width_740c8c{640.f};
    std::uint32_t windowed_95af08_{};   // the main thread's copy of render global 95AF08 (byte 1: the glare switch 95AF09)
    PcGlareInputs glare_inputs();
    std::uint32_t current_mode_{};
    driving::PcCameraScreen screen_{};
    std::vector<std::uint8_t> camera_live_fe8_,camera_live_bb0_,camera_live_750_;
    void apply_camera(const driving::PcCameraDevice&,driving::Bytes camera);
    void refresh_screen_projection();
    bool screen_projection_pending_{};
    // Port enhancement (enhancements/frame_rate.hpp): the 485FE0 view redone
    // between ticks from the camera before (`before`) and after this tick.
    void note_camera_replay(driving::Bytes camera,const std::vector<std::uint8_t>& before);
    bool display_car();
    bool display_race_car();
    // 49F400 (GamePlCar display): the headlight pool (pc_headlight_pool.hpp).
    bool display_headlight_49f400();
    std::vector<std::uint8_t> headlight_vb_;std::uint32_t headlight_draws_{};
public:
    // Resource bank 3 texture 9 (956D88[3].+8[9]) for 416AA0; 0 while the bank is not loaded.
    std::function<std::uint32_t()> headlight_texture;
    std::uint32_t headlight_draws()const{return headlight_draws_;}
    std::uint32_t select_car_draws()const{return select_car_displays;}
    // 448FD0 layer callbacks (7D2620 + layer * 0xC) and [84A318] for 449050; unset: none / 0.
    std::function<std::uint32_t(std::uint32_t layer)> layer_callback;
    std::function<std::uint32_t()> mode_84a318;
    // [79F5EC] (SCN_EFC work, 0 when event 387 is closed) and its flags word for the course passes 40BD80 / 40BE70.
    std::function<void(std::uint32_t& work,std::uint32_t& flags)> course_effects;
private:
    void run_frame(driving::PcEventControlState& events,std::uint32_t mode_78026c,bool photo,const std::array<std::uint8_t,64>* course_matrix);
    // 49F4C0 = 46C060 (the arcade ending's car, event 8 function 0x2D): 409F90(+B0), 469FF0(car, +11), 40A010.
    bool display_ending_car();
    std::uint32_t ending_car_displays{};
    // 49F4D0 = 46C090 (the OUTRUN2SP car-select car, event 8 function 0x2B): pc_scene_select_car.cpp.
    bool display_select_car();
    std::uint32_t select_car_displays{};
    PcRaceCarDisplayState race_display_{};
    struct ShadowHeap {
        std::map<std::uint32_t,std::vector<std::uint8_t>> blocks;   // PC-shaped address -> bytes
        std::uint32_t next{0x7a000000u};
        std::map<std::uint32_t,std::uint32_t> bank_base;             // resource -> system base
        std::map<std::uint32_t,std::uint32_t> traffic_meshes;         // model ID -> shadow object
        struct TrafficPart {std::uint32_t object;unsigned alpha;std::array<float,16> matrix;};
        std::array<TrafficPart,2> pending_traffic{};
        unsigned pending_traffic_count{};
        std::uint32_t next_bank{0x60000000u};
        std::uint32_t vs_955a40{};bool vs_created{};
        std::uint32_t saved_955a30[4]{};
        std::vector<driving::Bytes> cars;   // the cars with a shadow volume (46BA20), made again on a MODELS switch
    } shadow_;
    // lights: the 899B98 table a render worker command copied (nullptr: environment_'s).
    template<class F> bool with_shadow(driving::Bytes car,F&& body,std::array<std::uint8_t,0x960>* lights=nullptr);
    void init_shadow_shader();
    void free_traffic_shadow_bank(std::uint32_t resource);
    void resolve_traffic_shadows(driving::PcMatrixStack& ms,std::uint32_t layer,std::array<std::uint8_t,0x960>* lights);
    void traffic_shadow(std::uint32_t id,unsigned alpha,unsigned part,bool enabled,driving::PcMatrixStack& ms,std::uint32_t layer,std::array<std::uint8_t,0x960>* lights);
    std::uint32_t ps_95af9c_{};bool ps_95af9c_created_{};
    bool shadow_leaf(const PcVehicleDrawCall& call,driving::Bytes car);
    bool shadow_leaf_draw(const PcVehicleDrawCall& call,driving::Bytes car,driving::PcMatrixStack& ms,std::uint32_t layer,std::array<std::uint8_t,0x960>* lights);
    std::int16_t time_7d2934_{};
    float duration_7d28d8_{};
    std::array<std::uint8_t,0x1e0> saved_sun_7d26d0_{};
    std::array<std::uint8_t,0x54> saved_fog_7d28e0_{};
    std::array<std::uint8_t,24> nearest_7d2d58_{};
    PcSceneServices& device_;
    PcAppearanceTransition appearance_;
    bool sky_glow_active_{};
    struct GlareResources {std::array<std::uint32_t,8> handles{};std::uint32_t half{};bool initialized{};};
    std::array<GlareResources,2> glare_resources_{};
    void save_glare_resources();
    void select_glare_resources(bool glow);
    PcRenderGlobals globals_;
    std::map<std::uint32_t,PcPmtResources*> banks_;
    std::unique_ptr<PcFlushContext> flush_;
    std::unique_ptr<PcPreparedRecipeController> prepared_recipes_;
    PcPreparedRecipeTransport* prepared_recipe_failed_transport_{};
    std::uint64_t prepared_recipe_failed_namespace_{};
    void prepare_recipe_frame(bool eligible);
    std::vector<std::uint8_t> matrix_arena_;
    driving::PcMatrixStack matrices_;
    PcRenderQueue opaque_,alpha_;
    PcRenderView view_{};
    std::unique_ptr<PcRenderContext> queue_;
    PcSceneEnvironment environment_{};
    PcFrameState frame_{};
    PcSceneDisplayGlobals scene_{};
    void flush_alpha();
};
// 4857C0 (the pause Retry / Quit camera reset, ESI = [79F574]): 4833E0(0), view +34A = 0x1A,
// 485590 (entry 818FE8 + 0x1A * 0x34, 30 frames), 484DF0 and 484BD0 (its stores in d). False,
// nothing changed, when the view +34A is already 2 or more.
bool camera_reset_4857c0_port(driving::Bytes vehicle,driving::Bytes camera,const driving::PcRaceCameraInputs& race,
    const driving::PcCameraBlend& blend,driving::PcMatrixStack& matrices,const driving::PcCameraScreen& screen,driving::PcCameraDevice& d);
}
