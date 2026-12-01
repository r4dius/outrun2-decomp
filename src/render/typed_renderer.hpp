#pragma once
#include "render/native_sprite_geometry.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace outrun::render::typed {
// Shared producer/backend contract. These are semantic CPU records, not a GPU
// packing ABI. A backend binds named fields in its own shader-native layout.
// No device setters, shader tokens, register images or compatibility handles
// cross this interface. Unsupported input is an explicit error, never replay.
// Source authoring uses clip depth 0..W and integer screen pixel centres. The
// native shaders convert that engine convention to their hardware convention.
template<class Tag>struct Handle {
    std::uint32_t slot{~0u},generation{};
    bool valid()const noexcept{return slot!=~0u&&generation;}
};
struct MeshTag;struct TextureTag;struct MaterialTag;struct TargetTag;struct QueryTag;
using MeshHandle=Handle<MeshTag>;using TextureHandle=Handle<TextureTag>;
using MaterialHandle=Handle<MaterialTag>;using TargetHandle=Handle<TargetTag>;
using QueryHandle=Handle<QueryTag>;   // an occlusion query (samples passed), Resources::create_query
// Backends allocate generations across renderer instances; wrap retires the
// namespace. A stale resource from a model/device swap must never alias a new
// resource. Accepted submissions retain the resolved allocations through GPU use.
template<class T>struct View {const T* data{};std::size_t size{};};
using Vector=std::array<float,4>;
using Matrix=std::array<float,16>;
inline constexpr std::uint32_t NoIndex=~0u;

enum class Family:std::uint8_t {Course,PlayerCar,Traffic,Characters,Sky,Particles,Shadows,Reflections,Glow,Hud,Movie,Overlay};
enum class Compare:std::uint8_t {Never,Less,Equal,LessEqual,Greater,NotEqual,GreaterEqual,Always};
enum class AlphaReferenceSource:std::uint8_t {Fixed,GlowCoverage,GlowExposure};
enum class Cull:std::uint8_t {None,Clockwise,CounterClockwise};
enum class Fill:std::uint8_t {Solid,Wireframe};
enum class BlendFactor:std::uint8_t {Zero,One,SourceColour,InverseSourceColour,SourceAlpha,InverseSourceAlpha,
    DestinationAlpha,InverseDestinationAlpha,DestinationColour,InverseDestinationColour,SourceAlphaSaturate,Constant,InverseConstant};
enum class BlendOperation:std::uint8_t {Add,Subtract,ReverseSubtract,Minimum,Maximum};
enum class StencilOperation:std::uint8_t {Keep,Zero,Replace,IncrementClamp,DecrementClamp,Invert,IncrementWrap,DecrementWrap};
struct StencilFace {
    Compare comparison{Compare::Always};StencilOperation fail{},depth_fail{},pass{};
    constexpr bool operator==(const StencilFace& other) const noexcept {
        return comparison==other.comparison&&fail==other.fail&&depth_fail==other.depth_fail&&pass==other.pass;
    }
};
struct RasterDesc {
    Cull cull{Cull::CounterClockwise};Fill fill{};
    bool depth_test{true},depth_write{true},blend{},alpha_test{},stencil{};
    Compare depth_comparison{Compare::LessEqual},alpha_comparison{Compare::Always};
    BlendFactor source_blend{BlendFactor::One},destination_blend{BlendFactor::Zero};
    BlendOperation blend_operation{};
    std::uint8_t alpha_reference{},colour_write{15u},stencil_read_mask{255u},stencil_write_mask{255u},stencil_reference{};
    AlphaReferenceSource alpha_reference_source{};
    StencilFace front{},back{};float depth_bias{};
};
enum class Address:std::uint8_t {Repeat,Mirror,ClampEdge,ClampBorder,MirrorOnce};
enum class Filter:std::uint8_t {Point,Linear};
enum class MipFilter:std::uint8_t {None,Point,Linear};
struct SamplerDesc {
    Address u{},v{},w{};Filter minimum{Filter::Linear},magnification{Filter::Linear};
    MipFilter mip{MipFilter::Linear};std::uint8_t anisotropy{1u};float lod_bias{};std::uint32_t border_colour{};
};
enum class VertexSemantic:std::uint8_t {Position,ScreenPosition,Normal,Tangent,Colour,TexCoord,BlendWeights,BlendIndices,PointSize};
enum class VertexComponent:std::uint8_t {Float,ColourBgra8,UnsignedByte4,NormalizedShort};
struct VertexElement {
    VertexSemantic semantic{};VertexComponent component{};
    std::uint8_t stream{},semantic_index{},components{};std::uint16_t offset{};
};
struct VertexLayout {std::array<VertexElement,24> elements{};std::uint8_t count{};std::array<std::uint32_t,4> strides{};};
enum class Topology:std::uint8_t {Points,Lines,LineStrip,Triangles,TriangleStrip,TriangleFan};
struct MeshDesc {
    View<View<std::uint8_t>> vertex_frames;
    View<std::uint8_t> indices;VertexLayout layout{};
};
enum class TextureFormat:std::uint8_t {Rgba8,Bgra8,R8,Rg8,Bc1,Bc2,Bc3,Bc4,Bc5,Bc7,Rgba16Float,Depth24Stencil8,Depth32Float};
struct TextureLevel {View<std::uint8_t> bytes;std::uint32_t width{},height{},row_bytes{},level{},face{};};
struct TextureDesc {
    TextureFormat format{};std::uint32_t width{},height{},levels{},faces{1u};View<TextureLevel> data;
};
struct TargetDesc {TextureFormat colour{TextureFormat::Rgba8},depth{TextureFormat::Depth24Stencil8};std::uint32_t width{},height{},samples{1u},faces{1u};bool has_depth{true};};
enum class TargetAspect:std::uint8_t {Colour,Depth};

enum class ProgramKind:std::uint8_t {StaticLit,StaticUnlit,StaticEnvironment,CarBody,CarGlass,Skinned,Sky,Water,
    VertexColourBlend,Particles,Sprite,SpriteMask,GlowBright,GlowBlur,Shadow,MovieRgba,MovieYuv};
enum class LayerOperation:std::uint8_t {Disabled,Replace,Modulate,ModulateTwoX,Add,SignedAdd,Subtract,Lerp,DotProduct,Bump};
enum class Coordinates:std::uint8_t {Authored,Position,Normal,Reflection,EyePosition,EyeNormal,Projected};
enum class Lighting:std::uint8_t {None,Diffuse,DiffuseSpecular,Ambient};
struct LayerDesc {
    LayerOperation colour{},alpha{};Coordinates coordinates{};
    std::uint8_t uv_set{};bool projected{};
    Vector constant_a{},constant_b{};std::array<float,4> bump{};std::array<float,2> bump_luminance{};
};
struct MaterialColours {Vector diffuse{},ambient{},specular{},emissive{};float power{},exposure_alpha{};};
struct MaterialVariant {
    Lighting lighting{};bool arcade_lighting{},restore_light_range{},legacy_colour_bytes{},fog{},morph{},palette{},vertex_colours{};
    bool scaled_specular_lighting{},near_fade_replaces_alpha{};
};
// Immutable authoring-language function selection, consumed only when creating
// a material. These are engine material operations, NOT GPU shader bytecode or
// a compatibility state image. Native backends select compiled native programs;
// the frame/draw loop must not interpret, link or replay these operations.
enum class AuthoredVertexFamily:std::uint8_t {Linked,Fixed,Library};
struct AuthoredVertexFunction {
    AuthoredVertexFamily family{};std::uint8_t function{};
    std::uint32_t configuration{};bool arcade_lighting{},double_side_fix{};
};
struct AuthoredLayerInstruction {
    std::uint32_t colour_operation{},colour_arguments{},alpha_operation{},alpha_arguments{};
    std::uint8_t constant_layer{};
};
struct AuthoredLayerFunction {
    std::array<AuthoredLayerInstruction,9> instructions{};
    std::uint8_t count{},texture_mask{},fixed_function{};
    bool extended_precision{},glow{},restore_light_range{},arcade_lighting{};
};
struct AuthoredModelFunction {AuthoredVertexFunction vertex;AuthoredLayerFunction pixel;};
enum class ReflectionColourSource:std::uint8_t {Material,Pass0,Pass1,Pass2,Pass3};
struct MaterialDesc {
    ProgramKind program{};MaterialVariant variant{};VertexLayout layout{};RasterDesc raster{};
    MaterialColours colours;std::array<LayerDesc,3> layers{};
    std::array<TextureHandle,4> textures{};std::array<SamplerDesc,4> samplers{};
    Vector reflection_colour{},final_stage_colour{},vertex_colour_a{},vertex_colour_b{};
    std::uint8_t uv_count{1u};bool alpha_mask{};
    ReflectionColourSource reflection_colour_source{};
    AuthoredModelFunction model_function;
};
class Resources {
public:
    virtual ~Resources()=default;
    // Creation copies/owns all input bytes before return. Uploads may complete
    // asynchronously from backend-owned storage. Invalid handles signal errors;
    // they may not silently select a compatibility shader/resource path.
    virtual MeshHandle create_mesh(const MeshDesc&)=0;
    virtual TextureHandle create_texture(const TextureDesc&)=0;
    virtual TextureHandle retain_sampled_texture(TextureHandle){return {};}
    virtual bool supports_bc_textures()const{return true;}
    // Replace a single-level RGBA8 image. The source is no longer borrowed on return.
    virtual bool update_rgba8_texture(TextureHandle,View<std::uint8_t>){return false;}
    virtual MaterialHandle create_material(const MaterialDesc&)=0;
    // A backend may omit model texture-coordinate rows only when every usable shader variant ignores them.
    virtual bool material_reads_texture_coordinates(MaterialHandle)const{return true;}
    virtual TargetHandle create_target(const TargetDesc&)=0;
    virtual TargetHandle back_buffer()const=0;
    // Owned sampled view. Release it as a texture; releasing the target does
    // not destroy an independently retained view or accepted GPU reference.
    virtual TextureHandle target_texture(TargetHandle,TargetAspect=TargetAspect::Colour)=0;
    virtual void release(MeshHandle)=0;virtual void release(TextureHandle)=0;
    virtual void release(MaterialHandle)=0;virtual void release(TargetHandle)=0;
    // Occlusion queries (the sun's visibility): invalid when the backend has none (the producer then keeps its
    // previous answer and says so).
    virtual QueryHandle create_query(){return {};}
    virtual void release(QueryHandle){}
};

enum class LightKind:std::uint8_t {Directional,Spot,Point};
struct Light {
    LightKind kind{};bool enabled{};
    Vector diffuse{},specular{},ambient{},position{},direction{},scaled_specular{};
    float range{},falloff{},theta{},phi{};std::array<float,3> attenuation{};Vector attenuation_terms{},cone_terms{};
};
enum class FogMode:std::uint8_t {None,Exponential,ExponentialSquared,Linear};
struct Fog {bool enabled{},vertex{};FogMode mode{};float start{},end{},density{};Vector colour{},vertex_terms{};};
struct Camera {
    Matrix view{},projection{},view_projection{},inverse_view{},environment{};Vector world_position{};
};
struct PassBlock {
    Camera camera;std::array<Light,5> lights{};Fog fog;
    Vector light_colour{},ambient{},ambient_lit{},environment_diffuse{},environment_ambient{},lighting_scale{};
    Vector reflection_projection{};std::array<Vector,4> reflection_colours{};
    Vector glow_bright_tint{},glow_light_direction{},glow_ambient_tint{};
    TextureHandle normal_cube{},reflection_cube{};bool arcade_lighting{},restore_light_range{};
    float reflection_alpha{},near_glass_opacity{1.f},near_fade_start{},near_fade_length{};
};
struct TransformRecord {
    // CPU engine row-vector matrices; clip alone is transposed into the four
    // shader dot-product rows. Do not transpose world_view/inverse_world by
    // assuming every Matrix in this contract has the same packing convention.
    Matrix world{},world_view{},clip{},inverse_world{};Vector object_eye{};
    std::array<Vector,5> object_light_directions{},object_light_positions{};
    std::uint8_t light_direction_mask{},light_position_mask{};
};
// Each palette matrix is transpose(palette_world * inverse_object_world).
// Preserve all sixteen floats; existing shader families read the first three
// dot-product rows, while the remaining row is not silently discarded.
struct PaletteRecord {std::vector<Matrix> object_relative;};
// Prepared shader dot-product rows, including the original eye-space transform.
struct TextureCoordinateRecord {std::array<Matrix,4> matrices{};};
struct ColourRecord {
    MaterialColours material;std::array<Vector,5> material_light_specular{};
    std::array<Vector,3> ambient_terms{};std::array<std::array<Vector,2>,3> layer_colours{};
    Vector final_stage_colour{},lighting_scale{};std::uint32_t exposure{};
    enum class LightColours:std::uint8_t {Diffuse,ScaledSpecular} light_colours{};
};
struct TextureBindings {std::array<TextureHandle,4> textures{};};
// Small index records refer to per-frame semantic tables. Full matrices, colour
// indices, palette counts and animation fractions are never truncated to fit.
struct InstanceStyle {bool mirrored{},near_glass{},near_part{},reflection_sky{},reflection_sky_fade{};};
struct Instance {
    std::uint32_t transform{},colour{NoIndex},palette{NoIndex},texture_coordinates{NoIndex},bindings{NoIndex};
    std::uint32_t animation_frame{};std::array<float,2> animation_weights{1.f,0.f};
    InstanceStyle style;MeshHandle morph_target;
#if OR2_GAMEPLAY_DIAGNOSTICS
    bool alpha_test_redundant{};
#endif
};
static_assert(sizeof(Instance)<=64u);
struct Draw {
    MeshHandle mesh;MaterialHandle material;Topology topology{Topology::TriangleStrip};
    std::uint32_t first_index{},index_count{};std::int32_t base_vertex{};std::uint32_t instance{};
};
struct ModelOrigin {
    std::uint32_t replay_sample{},object_id{};
    float world_x_scale{};
};
struct ModelDrawLayout {
    explicit ModelDrawLayout(std::vector<Draw> commands):draws(std::move(commands)){}
    const std::vector<Draw> draws;
};
struct ModelSubmission {
    Family family{};std::vector<TransformRecord> transforms;std::vector<PaletteRecord> palettes;
    std::vector<TextureCoordinateRecord> texture_coordinates;std::vector<ColourRecord> colours;
    std::vector<TextureBindings> bindings;std::vector<Instance> instances;std::vector<Draw> draws;
    // A producer may share ordered commands while supplying fresh frame rows.
    // Draw indices are still interpreted against this submission's instances.
    std::shared_ptr<const ModelDrawLayout> draw_layout;
    const std::vector<Draw>& draw_commands()const noexcept{return draw_layout?draw_layout->draws:draws;}
    ModelOrigin origin; // Optional trace of the source of a single-draw pass.
};
struct SpriteDraw {
    MaterialHandle material;TextureBindings bindings;Topology topology{Topology::TriangleStrip};
    std::uint32_t first_vertex{},vertex_count{};std::uint8_t uv_count{1u};
};
struct SpriteSubmission {Family family{Family::Hud};std::vector<NativeSpriteVertex> vertices;std::vector<SpriteDraw> draws;};
struct ParticleVertex {std::array<float,3> position{};std::uint32_t colour{};std::array<float,2> uv{};};
struct ParticleDraw {MaterialHandle material;TextureBindings bindings;Topology topology{Topology::Triangles};std::uint32_t first_vertex{},vertex_count{},transform{};};
struct ParticleSubmission {std::vector<TransformRecord> transforms;std::vector<ParticleVertex> vertices;std::vector<ParticleDraw> draws;};
struct ShadowVertex {std::array<float,3> position{};};
struct ShadowDraw {MaterialHandle material;std::uint32_t first_vertex{},vertex_count{},transform{};};
struct ShadowSubmission {std::vector<TransformRecord> transforms;std::vector<ShadowVertex> vertices;std::vector<ShadowDraw> draws;};

struct Rect {std::uint32_t x{},y{},width{},height{};};
struct Viewport {Rect rect;float depth_min{},depth_max{1.f};};
struct TargetView {TargetHandle target;std::uint32_t level{},face{};};
struct PassDesc {
    // Invalid views mean no attachment, never an implicit back buffer. At
    // least one attachment is required. Use Resources::back_buffer explicitly.
    TargetView colour,depth;Rect viewport,scissor;float depth_min{},depth_max{1.f};
    bool scissor_enabled{},clear_colour{},clear_depth{},clear_stencil{};
    Vector colour_value{};float depth_value{1.f};std::uint8_t stencil_value{};
    // BlendFactor::Constant / InverseConstant of every draw of the pass (D3D9 BLENDFACTOR, white by default).
    Vector blend_constant{1.f,1.f,1.f,1.f};
    // The pass may be drawn at half resolution against a reduced depth and composited at its end (soft particles:
    // blended ONE or SRCALPHA over INVSRCALPHA, no depth writes); a backend without it draws at full resolution.
    bool reduced_resolution{};
    // The 2D layer (42D710's flush: HUD, text, popups): the pass's engine pixels are placed as the backend places its
    // 2D layer (4:3 centred, or the full-width HUD with its sides on a wide screen); ui_full_frame: the whole output
    // (UiLayerFlushScope full frame). Back-buffer passes only.
    bool ui_layer{},ui_full_frame{};
    // The ordinary pass of a composite_at_present just accepted: kept aside and drawn only if a later pass into the
    // back buffer in the same frame cancels the fusion (so that pass still covers the composite, as in the original
    // order); discarded when the fused composite reaches the present. A backend that does not fuse draws it at once.
    bool present_fallback{};
    // Optional source flush layer for render diagnostics. Other producers leave it unset.
    std::uint8_t diagnostic_layer{0xffu};
};
inline void set_pass_viewport(PassDesc& pass,Viewport viewport) noexcept {
    pass.viewport=viewport.rect;
    pass.depth_min=viewport.depth_min;
    pass.depth_max=viewport.depth_max;
}
// Rectangles in the target's pixels, the back buffer's in engine pixels (as pass viewports); an empty one (zero width
// or height) is the whole source / destination. `physical_back_buffer` instead addresses the resolved output in
// output pixels, including its bars. A valid `intermediate` makes it a two-step reduction: the source
// rectangle to the whole intermediate, then that to the destination rectangle, both with `filter`; a backend may do
// both steps in one pass from the source (without the intermediate's rounding), the intermediate then unspecified.
// A source_region with a width replaces source_rect by a normalized region of the source (x, y, width, height in
// 0..1) sampled bilinearly at sub-texel precision into the whole destination (the cabinet's glow reduction insets);
// a backend without that draw rounds it to the nearest pixel rectangle.
struct ResolveDesc {TargetView source,destination;Rect source_rect,destination_rect;Filter filter{Filter::Linear};TargetView intermediate;
    std::array<float,4> source_region{};bool physical_back_buffer{};};
enum class SubmitStatus:std::uint8_t {Accepted,InvalidPass,InvalidResource,InvalidProgram,InvalidGeometry,Capacity,AllocationFailure};
struct SubmitResult {SubmitStatus status{SubmitStatus::Accepted};std::uint32_t element{NoIndex};explicit operator bool()const noexcept{return status==SubmitStatus::Accepted;}};
struct ModelBuildResult {
    SubmitResult result;
    std::shared_ptr<const ModelSubmission> models;
};
class ModelBuildSource {
public:
    virtual ~ModelBuildSource()=default;
    virtual ModelBuildResult build() const noexcept=0;
};
class Frame {
public:
    virtual ~Frame()=default;
    // Pass data is copied before return. Each accepted bulk submission retains
    // its immutable CPU payload and resolved resources through final GPU use.
    // Refusal occurs before any draw from that submission; caller reports the
    // error instead of replaying through a compatibility renderer.
    virtual SubmitResult begin_pass(const PassDesc&,const PassBlock&)=0;
    virtual SubmitResult submit_models(std::shared_ptr<const ModelSubmission>)=0;
    // Optional ordered, closed back-buffer pass. Decline with Capacity before
    // enqueuing anything. Retain the source through model validation/recording;
    // it owns every resource publication that its deferred build may name.
    // An empty successful build is a no-op. Report a failed build before drawing.
    virtual bool model_source_ready() const noexcept{return false;}
    virtual SubmitResult submit_model_source(const PassDesc&,const PassBlock&,
        std::shared_ptr<const ModelBuildSource>){return {SubmitStatus::Capacity};}
    virtual SubmitResult submit_sprites(std::shared_ptr<const SpriteSubmission>)=0;
    virtual SubmitResult submit_particles(std::shared_ptr<const ParticleSubmission>)=0;
    virtual SubmitResult submit_shadows(std::shared_ptr<const ShadowSubmission>)=0;
    virtual SubmitResult end_pass()=0;
    virtual SubmitResult resolve(const ResolveDesc&)=0;
    // An ordered full-frame blend of `source` over the back buffer folded into a full-frame pass the backend
    // already runs at present (Switch: its anti-aliasing pass), instead of one more blended pass. Capacity when
    // the backend cannot fuse this one: the producer then submits the ordinary composite pass itself. Once one is
    // accepted, the producer submits that ordinary pass too, marked PassDesc::present_fallback: a later pass into the
    // back buffer in the same frame draws it first (and cancels the fusion); without one it is discarded. A later
    // back-buffer pass with no fallback kept is refused. `source` is retained through its use.
    // source_region: the part of `source` (normalized x, y, width, height) stretched over the whole back buffer.
    virtual SubmitResult composite_at_present(TextureHandle source,BlendFactor source_factor,BlendFactor destination_factor,
                                              std::array<float,4> source_region={0.f,0.f,1.f,1.f}){
        (void)source;(void)source_factor;(void)destination_factor;(void)source_region;return {SubmitStatus::Capacity};
    }
    virtual void synchronize()=0; // Explicit shutdown/readback boundary, not a per-draw fence.
    // Inside an open pass: the samples that pass the depth / stencil tests of the submissions between begin_query and
    // end_query (one query open at a time). query_result: the newest completed issue's count in engine pixels (the
    // backend divides by its samples per engine pixel at the issue: resolution, multisampling), never a wait; false
    // while none has completed (each issue completes once the GPU finished its frame).
    virtual SubmitResult begin_query(QueryHandle){return {SubmitStatus::Capacity};}
    virtual SubmitResult end_query(){return {SubmitStatus::Capacity};}
    virtual bool query_result(QueryHandle,std::uint64_t& samples){(void)samples;return false;}
};
}
