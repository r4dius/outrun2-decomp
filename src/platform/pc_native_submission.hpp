#pragma once
// Native course publication contract shared by the common producer and backend.
// The CPU metadata path does not claim native acceptance. A transport is enabled
// only after complete program, state-handoff and lifetime qualification.
#include "platform/pc_native_course.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace outrun::platform::native_pass_api {class PassTransport;}

namespace outrun::platform::native_course_api {
enum class Refusal : std::uint32_t {
    None, UnsupportedProgram, UnsupportedPass, UnsupportedResources,
    StaleOwner, Capacity, OutOfMemory
};
enum Capability : std::uint32_t {OpaquePass=1u,AlphaPass=2u,AnimatedStreams=4u,SamplerOverrides=8u};
struct Owner {std::uint64_t device_namespace{};std::uint32_t slot{~0u},generation{};};
struct Ticket {std::uint32_t slot{~0u},generation{};};
struct Registration {
    Owner owner;
    // Partial coverage is per complete mesh pass. An unsupported alpha pass
    // must not exclude an independently supported opaque pass or another mesh.
    // Shape matches bank objects/meshes; pass 0/1 matches the original queue.
    std::vector<std::vector<std::array<Refusal,2>>> mesh_status;
};
struct MaterialProgram {
    // The pair indexes Bank::objects[object].materials[material]. Each prepared
    // draw already carries that local material index, shared across its meshes.
    std::uint32_t object{},material{};
    // Exact effective created programs and declaration, qualified by the
    // common compiler. Raw on-disk shader records are not sufficient.
    std::uint32_t vertex_shader{},pixel_shader{},declaration{};
    // Masked values are immutable for this program. Unmasked pass values are
    // supplied by a qualified context, never inferred from an arbitrary prior draw.
    std::array<std::uint32_t,8> render_mask{};
    std::array<std::uint32_t,256> render{};
    // Resolve redirects at publication. Any change creates a new publication;
    // normal arcade textures must not globally exclude native submission.
    std::array<std::uint32_t,3> textures{};
    // A zero texture leaves that stage's sampler history unchanged. None
    // layers do not write sampler words in the original material path.
    std::array<std::array<std::uint32_t,14>,3> samplers{};
};
struct Context {
    std::uint64_t generation{};
    std::uint32_t render_target{},depth_target{},pass{};
    std::array<std::uint32_t,6> viewport{}; // x, y, width, height, minZ bits, maxZ bits.
    std::array<std::int32_t,4> scissor{}; // left, top, right, bottom.
    // Pass state is captured/validated once per qualified context, not copied
    // as a full device snapshot for each draw. Queries/wireframe/special views
    // must be explicitly admitted or refused before any work is skipped.
    std::array<std::uint32_t,256> render{};
};
enum class Stage : std::uint32_t {Vertex,Pixel};
struct Constants {
    Stage stage{};
    std::uint32_t first{},count{}; // Count of four-word registers.
    const float* values{};        // Exact words, including signed zero/NaN.
};
// Mesh-wide constants may be overridden by material-dependent draw ranges.
// Draw indices refer to the selected pass's prepared draw vector, not source PMT IDs.
inline constexpr std::uint32_t MaximumRenderOverrides=8u;
struct RenderOverride {std::uint32_t state{},value{};};
inline constexpr std::uint32_t MaximumSamplerOverrides=16u;
struct SamplerOverride {std::uint32_t stage{},state{},value{};};
struct DrawInputs {
    std::uint32_t draw{};
    const Constants* constants{};
    std::uint32_t constant_ranges{};
    const RenderOverride* render{}; // Exact words, applied after the material.
    std::uint32_t render_overrides{}; // At most MaximumRenderOverrides.
    const SamplerOverride* samplers{};
    std::uint32_t sampler_overrides{}; // At most MaximumSamplerOverrides; active stages only.
};
struct Instance {
    std::uint32_t object{},mesh{};
    const Constants* constants{};
    std::uint32_t constant_ranges{};
    const DrawInputs* draws{};
    std::uint32_t draw_inputs{};
    std::uint32_t animation_frame{}; // Original live integer frame; modulo each prepared group.
};
inline constexpr std::uint32_t SceneContractVersion=1u;
using SceneVector=std::array<float,4>;
using SceneMatrix=std::array<float,16>; // Original CPU row-major matrices.
struct SceneSampler {
    // Engine sampler values are normalized at the legacy/native boundary.
    std::uint32_t address_u{},address_v{},address_w{},border_rgba{};
    std::uint32_t mag_filter{},min_filter{},mip_filter{},lod_bias_word{};
    std::uint32_t max_mip_level{},max_anisotropy{},srgb{},element_index{},displacement_offset{};
    std::uint32_t reserved_word{};
};
enum SceneSamplerField : std::uint32_t {
    AddressU=1u<<0,AddressV=1u<<1,AddressW=1u<<2,Border=1u<<3,
    MagFilter=1u<<4,MinFilter=1u<<5,MipFilter=1u<<6,LodBias=1u<<7,
    MaxMip=1u<<8,MaxAnisotropy=1u<<9,Srgb=1u<<10,Element=1u<<11,Displacement=1u<<12
};
struct SceneLight {
    std::uint32_t enabled{},type{};
    SceneVector diffuse{},specular{},ambient{},position{},direction{};
    float range{},falloff{};std::array<float,3> attenuation{};float theta{},phi{};
    SceneVector scaled_specular{},attenuation_terms{},cone_terms{};
};
struct SceneFog {
    std::uint32_t mode{},colour_rgba{};
    float start{},end{},density{};SceneVector vertex{};
};
struct SceneInputs {
    // The producer identifies a view/environment scope. The backend may intern
    // this once; never duplicate it per instance. A mirror is a different scope.
    std::uint64_t serial{};
    std::uint32_t math_profile{},x87_precision{},policy_flags{};
    std::uint32_t anisotropy{},anisotropic_min{},anisotropic_mag{};
    // Frame-owned resources are retained through GPU completion by the transport.
    std::uint32_t normal_cube_texture{},reflection_texture{};
    SceneMatrix view{},projection{},view_projection{},inverse_view{},environment{};
    SceneVector eye{},light_colour{},ambient{},ambient_lit{};
    std::array<SceneVector,2> arithmetic_terms{};
    SceneVector reflection_projection{},environment_diffuse{},environment_ambient{};
    std::array<SceneLight,5> lights{};
    std::array<SceneVector,4> reflection_colours{};
    SceneFog fog{};
    std::array<SceneVector,8> stage_colours{};
    std::array<std::uint32_t,8> packed_stage_colours{};
};
struct SceneAnimation {
    std::uint32_t frame{};SceneVector blend{};
};
struct SceneMaterialRaster {
    std::uint32_t specular_enable{},cull_mode{},fog_enable{};
    std::uint32_t source_blend{},destination_blend{},blend_operation{},base_depth_bias_word{};
    SceneVector reflection_colour{};
};
struct SceneHistory {
    // Only source-defined carries. This is not a device/constant-register image.
    std::uint32_t material_flags{};SceneMaterialRaster raster{};
    std::array<std::uint32_t,4> texture_handles{},texture_keys{};
    std::array<std::uint32_t,4> layer_flags{};
    std::array<SceneSampler,4> samplers{};
    SceneSampler environment_sampler_backup{};
    bool environment_sampler_active{};
    std::uint32_t authored_filter_mask{},filter_dirty_mask{};
    SceneAnimation animation{};
    SceneVector material_stack{};
    SceneMatrix inverse_world{},world{},world_view{},clip_transform{};
    SceneVector eye_object{};std::array<SceneVector,7> light_vectors{};
    Owner colour_owner{};std::uint64_t colour_source_key{~std::uint64_t{0}};
    std::uint32_t colour_object{},colour_index{~0u},diffuse_alpha_override{};
    std::uint32_t saved_texture3{},saved_address3{},saved_fog_enable{};
    // The original ambient pixel constants update at style/colour reset events,
    // not unconditionally for every material. Keep their provenance explicit.
    std::array<SceneVector,3> ambient_pixel{};
    std::uint32_t combiner_style{},specular_request{},specular_variant{},specular_colours{};
    std::uint32_t exposure{},applied_pixel_mode{};
    // Conditional program selection at the first native draw. These are small
    // source cache carries, not a register image or a per-draw setter record.
    std::array<std::uint32_t,3> pixel_colour_mode{},pixel_alpha_mode{},pixel_texture_bound{};
    std::uint32_t pixel_dirty{},pixel_variant{},pixel_skip_final{};
};
struct SceneStencilFace {
    std::uint32_t compare{},fail{},depth_fail{},pass{};
};
enum class SceneHistoryMode : std::uint32_t {Seed,Continue,BeginQueue};
struct ScenePass {
    std::uint64_t history_scope{};SceneHistoryMode history_mode{SceneHistoryMode::Seed};
    std::uint32_t render_target{},depth_target{},pass{};
    std::array<std::uint32_t,6> viewport{};
    std::array<std::int32_t,4> scissor{};
    bool depth_enabled{},depth_write{},stencil_enabled{},two_sided_stencil{};
    std::uint32_t depth_compare{},depth_slope_bias_word{},fill_mode{};
    std::uint32_t stencil_reference{},stencil_read_mask{},stencil_write_mask{};
    std::array<SceneStencilFace,2> stencil{};
    bool blend_enabled{},alpha_test{},fog_enabled{},separate_alpha_blend{},material_alpha_test{};
    std::uint32_t alpha_compare{},source_alpha_blend{},destination_alpha_blend{},alpha_blend_operation{},blend_constant_rgba{};
    std::uint32_t colour_write_mask{},alpha_reference{},alpha_scale_word{};
    std::uint32_t material_colour_write{},material_colour_write_rgb{},material_alpha_reference{};
    SceneHistory incoming{};
};
struct SceneTexture {
    std::uint32_t handle{},authored_filter_flags{};
};
struct SceneTextureRef {
    // slot ~0u is an explicit null texture. Otherwise the texture's bank owner
    // must be live. The queued frame retains referenced owners through GPU use.
    Owner owner{};std::uint32_t slot{~0u};
};
struct SceneLayer {
    std::uint32_t texture_slot{~0u},source_flags{},texcoord_kind{},matrix_kind{};
    SceneSampler sampler{};
    std::uint32_t sampler_write_mask{},filter_kind{},mip_filter_kind{};
    bool authored_filter{};
    float bump_matrix{};
};
enum SceneMaterialPolicy : std::uint32_t {
    ArcadeLighting=1u,RestoreLightRange=2u,Pixel14=4u,Glow=8u,
    ExposureOutput=16u,SkipFinalAlpha=32u,ArcadeWater=64u
};
struct SceneMaterial {
    std::uint32_t object{},material{},pass{},source_flags{},light_request{},policy_flags{};
    std::uint32_t colour_index{},environment_texture_slot{~0u};
    // Source programs are compiler inputs at publication. The backend creates
    // direct pipelines/UBO layouts; per-frame D3D draw dispatch is not permitted.
    std::uint32_t source_vertex_shader{},source_declaration{},source_pixel_shader{};
    std::vector<std::uint32_t> source_pixel_program;
    std::array<float,18> colours{};
    std::array<SceneLayer,3> layers{};
    std::uint32_t cull_mode{},source_blend{},destination_blend{},blend_operation{};
    std::uint32_t enabled_depth_bias_word{};
    float facade_depth_bias{};
};
struct SceneMaterialOverride {
    std::uint32_t material{},stage{},source_key{};
    SceneTextureRef texture{};
};
enum SceneInstanceFlag : std::uint32_t {SceneMirrored=1u,SceneNearBody=2u,SceneNearGlass=4u,SceneCubeSky=8u,SceneKeepWorld=16u};
struct SceneInstance {
    std::uint32_t object{},mesh{},flags{},texture_key_prefix{};
    SceneMatrix world{};
    SceneAnimation animation{};
    const SceneMaterialOverride* overrides{};
    std::uint32_t override_count{};
};
enum SceneCapability : std::uint32_t {
    SceneOpaque=1u,SceneAlpha=2u,SceneAnimated=4u,SceneTextureOverrides=8u,
    SceneStencil=16u,SceneNearParts=32u,SceneCube=64u
};

class Transport {
public:
    virtual ~Transport()=default;
    // Additive whole-pass endpoint; no RTTI required on console builds.
    virtual native_pass_api::PassTransport* native_pass_transport()noexcept{return nullptr;}
    virtual std::uint32_t capabilities()const noexcept{return 0u;}
    // Serial load/publication boundary. Retain every GPU resource, compile
    // pipelines and allocate required fallback resources before success. Copy
    // program data before returning. Never rehash original PMT contents per frame.
    // Program keys are the object/material pairs above. Any missing/unsupported
    // program refuses its complete mesh pass before publication. It does not refuse
    // the whole bank. Return a mesh/pass admission map. Zero shader handles
    // denote fixed-function programs and are refused in the initial native slice.
    virtual Refusal register_owner(std::shared_ptr<const PcNativeCourseBank>,
        const std::vector<MaterialProgram>&,Registration&)=0;
    // Reserve bounded transport storage and establish pass eligibility before
    // the common producer changes renderer state or omits original processing.
    virtual Refusal reserve(Owner,const Context&,std::uint32_t maximum_instances,Ticket&)noexcept=0;
    // False has emitted no draw and owns no part of the request. True has copied
    // all borrowed ranges and owns the complete ordered result. An asynchronous
    // backend cannot later silently drop a draw or ask the CPU to retry a prefix.
    // Overrides cannot leak to a later draw: restore its masked program value,
    // or Context::render[state] when that state is not in the program mask.
    virtual bool commit(Ticket,const Instance*,std::uint32_t count)noexcept=0;
    virtual void cancel(Ticket)noexcept=0;
    // Stop new producer use, drain queued CPU readers, and retain old buffers,
    // shaders and textures until their GPU fence passes. CPU drain is insufficient.
    virtual void retire(Owner)=0;
    // Direct scene API. Refusing defaults preserve existing backends. An
    // implementation advertises support only after complete native program,
    // lifetime and compatibility-boundary qualification. No setter capture,
    // per-instance register deltas or compatibility draw dispatch is permitted.
    virtual std::uint32_t scene_capabilities()const noexcept{return 0u;}
    virtual Refusal register_scene_owner(std::shared_ptr<const PcNativeCourseBank>,
        const std::vector<SceneTexture>&,const std::vector<SceneMaterial>&,Registration&){return Refusal::UnsupportedProgram;}
    virtual Refusal reserve_scene(Owner,const SceneInputs&,const ScenePass&,
        std::uint32_t,Ticket&)noexcept{return Refusal::UnsupportedPass;}
    virtual bool commit_scene(Ticket,const SceneInstance*,std::uint32_t)noexcept{return false;}
    virtual void cancel_scene(Ticket)noexcept{}
    virtual void retire_scene(Owner){}

};
// Open producer-side work: compile the effective material programs and derive
// minimal live constants without running the original setter stream. Define the
// exact CPU renderer/device-mirror state after successful commit, including
// transition to an ordinary draw. Native acceptance must remain disabled until
// those contracts and fallback ownership have executable proofs.
}
