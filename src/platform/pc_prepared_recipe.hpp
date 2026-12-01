#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace outrun::platform {
class PcD3D9Device;
class PcPreparedRecipeTransport;
struct PcPreparedRecipeCpuData;
enum PcPreparedRecipeCapability:std::uint32_t {
    PcPreparedRecipeStateSettersNoThrow=1u,
    PcPreparedRecipeOwnedTransport=2u
};
struct PcPreparedRecipeSupport {
    std::uint32_t flags{};
    PcPreparedRecipeTransport* transport{};
    std::uint64_t namespace_cookie{};
};
struct PcPreparedRecipeStats {
    std::uint64_t runs{},draws{},preparations{},source_checks{},source_check_bytes{};
    std::uint64_t queued_runs{},queued_draws{},live_bytes{},token_bytes{},pool_full{};
    std::uint64_t preparation_failures{},fallback_runs{},failed_packets{},failed_draws{};
};
PcPreparedRecipeStats pc_prepared_recipe_stats() noexcept;
void pc_prepared_recipe_note_preparation(bool success) noexcept;
void pc_prepared_recipe_note_source_check(std::size_t bytes) noexcept;
void pc_prepared_recipe_note_fallback() noexcept;
void pc_prepared_recipe_note_failed_packet() noexcept;

// Producer decisions are accumulated in enabled-Flush storage. Only the final
// merge touches atomics; no optional table, clock or log is used per draw.
enum class PcPreparedRecipeReason:std::uint32_t {
    AlreadyBlocked,AllocationLatched,RetirementRequested,LightDisabled,NonDirectionalLight,
    EntryFlags,PaletteUnsupported,MorphUnsupported,MissingBank,NodeFlagsUnsupported,
    PreviouslyRejectedOwner,PreviouslyRejectedColourContext,PreviouslyRefusedPrefix,
    BankIdentityChangedBeforePreparation,ControllerOwnerCapacity,StructuralUnsupported,PreparationMemoCapacity,PreparationDeferred,PreparationOutOfMemory,PreparationException,PreparationUnsupported,
    UnregisteredOwner,MissingCpuMetadata,SourceIdentityOrBytesChanged,MathEnvironmentChanged,TextureRedirectChanged,SourceProofCapacity,
    PositiveColourAlternative,ColourProviderException,TextureMatrixEye,InvalidFirstNodeOffset,InvalidFirstNodeId,FirstMeshMismatch,
    RunTooShort,AnimationSampleException,FirstPredictionUnknown,FinalPredictionUnknown,TransportReservationRefused,CommitRefused,ExceptionalExit,Accepted,Count
};
enum class PcPreparedPredictionReason:std::uint32_t {
    None,SourceUnqualified,ObjectKeyCold,VertexDeclarationCold,ShapeFastDisabled,LayersFastEnabled,OrderedMaterialsEnabled,GlowDisabled,
    NamespaceMissingOrChanged,IncomingFixedMode,IncomingMaterialMode,MaterialFlagsUnsupported,LayerFlagsUnsupported,TextureMissingOrExtraLayers,SourceColourModeUnsupported,
    InitialShapeUnrepresentable,FinalShapeUnrepresentable,ShapeSlotCold,ShapeKeyCollision,ShapeShaderZero,CleanCpuShaderMismatch,CleanDeviceShaderMismatch,ProgramFamilyNotReady,Count
};
enum class PcPreparedScanStop:std::uint32_t {
    QueueEnd,OrderBounds,ForeignResourceOrObject,EntryFlags,PaletteOrMorph,DifferentColourContext,NodeOffset,NodeId,MeshMismatch,MatrixIndex,WorldMismatch,MaximumNodes,Count
};
enum class PcPreparedRecipeExclusion:std::uint32_t {
    NoController,ShapeFastDisabled,LayersFastEnabled,LazyConstantsEnabled,SurfaceTrialEnabled,UnsafeMaterialProvider,ShaderCacheMissing,MirrorMissing,
    GoalTrace,Census,RenderWorker,TemporalCapture,DiagnosticIsolation,Profiling,Attribution,PmtSkip,OrderedMaterials,GlowDisabled,SupportMismatch,Count
};
template<class Counter> struct PcPreparedRecipeReasonTable {
    std::array<Counter,std::size_t(PcPreparedRecipeReason::Count)> decisions{};
    std::array<Counter,std::size_t(PcPreparedPredictionReason::Count)> first_prediction{},final_prediction{};
    std::array<Counter,std::size_t(PcPreparedScanStop::Count)> scan_stops{};
    Counter flushes{},attempts{},scanned_nodes{},phase_samples{},predictions{};
};
using PcPreparedRecipeReasonBatch=PcPreparedRecipeReasonTable<std::uint32_t>;
struct PcPreparedRecipeReasonStats:PcPreparedRecipeReasonTable<std::uint64_t> {
    std::array<std::uint64_t,std::size_t(PcPreparedRecipeExclusion::Count)> exclusions{};
};
PcPreparedRecipeReasonStats pc_prepared_recipe_reason_stats() noexcept;
void pc_prepared_recipe_merge_reasons(const PcPreparedRecipeReasonBatch&) noexcept;
void pc_prepared_recipe_note_exclusion(PcPreparedRecipeExclusion) noexcept;
const char* pc_prepared_recipe_reason_name(PcPreparedRecipeReason) noexcept;
const char* pc_prepared_prediction_reason_name(PcPreparedPredictionReason) noexcept;
const char* pc_prepared_scan_stop_name(PcPreparedScanStop) noexcept;
const char* pc_prepared_recipe_exclusion_name(PcPreparedRecipeExclusion) noexcept;

// No destructor makes device calls. The stable transport explicitly retires
// every registered lease before its target can be adopted or destroyed.
class PcPreparedRecipeLease {
public:
    using AddRef=void(*)(void*,std::uint32_t);
    using Release=void(*)(void*,std::uint32_t) noexcept;
    bool valid_for(std::uint64_t cookie)const noexcept{return target_&&cookie&&cookie_==cookie;}
    bool plan(const std::uint32_t*,std::size_t) noexcept;
    bool acquire(void*,std::uint64_t,AddRef,Release) noexcept;
    void retire_leases() noexcept;
private:
    std::array<std::uint32_t,32> handles_{};
    std::size_t planned_{},acquired_{};
    void* target_{};
    std::uint64_t cookie_{};
    Release release_{};
};
struct PcPreparedRecipeMaterial {
    std::uint32_t logical_texture{},texture{},address_v{},lod_bias{};
};
struct PcPreparedRecipeDraw {
    std::int32_t base_vertex{};
    std::uint32_t vertices{},start{},primitives{},material{};
};
struct PcPreparedRecipeMesh {
    std::array<std::uint32_t,4> buffers{};
    std::uint32_t index_buffer{},vertex_shader{},declaration{},stride{};
    std::array<PcPreparedRecipeMaterial,2> materials{};
    std::array<PcPreparedRecipeDraw,2> draws{};
    std::uint32_t material_count{},draw_count{};
};
struct PcPreparedRecipeNode {
    std::uint32_t mesh{},animation{};
    bool valid{};
};
struct PcPreparedRecipeOwner {
    static constexpr unsigned MaxNodes=512;
    std::uint32_t resource{},object{},nodes_at{};
    std::uint64_t namespace_cookie{};
    std::uint32_t registration_slot{~0u};
    std::vector<PcPreparedRecipeMesh> meshes;
    std::array<PcPreparedRecipeNode,MaxNodes> nodes{};
    std::shared_ptr<PcPreparedRecipeLease> lease;
    std::shared_ptr<PcPreparedRecipeCpuData> cpu;
    bool registered()const noexcept{return registration_slot!=~0u&&lease&&lease->valid_for(namespace_cookie);}
};
struct PcPreparedRecipeUniform {
    std::array<float,16> wvp{};
    std::array<float,4> light{};
};
static_assert(sizeof(PcPreparedRecipeUniform)==80);
struct PcPreparedRecipeBlend {
    std::array<float,4> value{};
    std::uint32_t first{},second{};
};
struct PcPreparedRecipeFrameView {
    const std::uint32_t* ids{};
    const PcPreparedRecipeUniform* uniforms{};
    const PcPreparedRecipeBlend* blends{}; // Four groups, only referenced groups are consumed.
    std::uint32_t count{};
};
struct PcPreparedRecipeToken {
    std::uint32_t slot{~0u},generation{};
};
struct PcPreparedRecipeFrame {
    std::shared_ptr<const PcPreparedRecipeOwner> owner;
    std::uint64_t namespace_cookie{};
    std::uint32_t count{};
    std::array<std::uint32_t,512> ids{};
    std::array<PcPreparedRecipeUniform,512> uniforms{};
    std::array<PcPreparedRecipeBlend,4> blends{};
};
class PcPreparedRecipeTransport {
public:
    virtual ~PcPreparedRecipeTransport()=default;
    // Register before a Scene cache retains metadata, even for a cold shape.
    // Meshes, nodes and producer source data are sealed after success. Only
    // explicit lease/registration retirement may mutate a registered owner.
    virtual bool register_owner(const std::shared_ptr<PcPreparedRecipeOwner>&,
                                const std::uint32_t* handles,std::size_t count)=0;
    virtual bool reserve_prepared(const std::shared_ptr<const PcPreparedRecipeOwner>&,
                                  std::uint32_t maximum_count,PcPreparedRecipeToken&)=0;
    // False owns no DIP; the caller retains the complete view for normal replay.
    virtual bool commit_prepared(PcPreparedRecipeToken,const PcPreparedRecipeFrameView&)=0;
    virtual void cancel_prepared(PcPreparedRecipeToken) noexcept=0;
    virtual void retire_prepared_owners()=0;
};

// Shared bounded CPU transport. Storage is allocated only on explicit enabled
// owner registration. Relay code owns ring ordering and the two drain fences.
class PcPreparedRecipePool {
public:
    // Opt-in only: moving scenes can queue more than 32 short runs before the
    // consumer catches up. Keep bounded storage and a complete full fallback.
    static constexpr unsigned Slots=128,Owners=64;
    PcPreparedRecipePool();
    ~PcPreparedRecipePool();
    PcPreparedRecipePool(const PcPreparedRecipePool&)=delete;
    PcPreparedRecipePool& operator=(const PcPreparedRecipePool&)=delete;
    std::uint64_t namespace_cookie()const noexcept{return namespace_;}
    bool has_leases()const noexcept{return registered_;}
    bool register_owner(const std::shared_ptr<PcPreparedRecipeOwner>&,void*,
                        PcPreparedRecipeLease::AddRef,PcPreparedRecipeLease::Release,
                        const std::uint32_t*,std::size_t);
    bool reserve(const std::shared_ptr<const PcPreparedRecipeOwner>&,unsigned,PcPreparedRecipeToken&) noexcept;
    bool stage(PcPreparedRecipeToken,const PcPreparedRecipeFrameView&) noexcept;
    void publish(PcPreparedRecipeToken) noexcept;
    void cancel(PcPreparedRecipeToken) noexcept;
    const PcPreparedRecipeFrame* get(PcPreparedRecipeToken)const noexcept;
    void completed(PcPreparedRecipeToken,std::uint32_t draws,std::uint32_t failed_draws) noexcept;
    // Caller has drained CPU consumers. Release leases while their target lives.
    void retire_leases() noexcept;
    void invalidate_namespace() noexcept;
private:
    struct Storage;
    std::unique_ptr<Storage> storage_;
    std::uint64_t namespace_{};
    bool registered_{};
};
struct PcPreparedRecipeWorkspace {
    std::array<std::uint32_t,512> ids{},positions{};
    std::array<PcPreparedRecipeUniform,512> uniforms{};
    std::array<PcPreparedRecipeBlend,4> blends{};
    std::uint32_t count{};
    std::array<const PcPreparedRecipeOwner*,4> checked_owners{};
    std::array<std::uint64_t,16> rejected_keys{};
    unsigned checked_count{},rejected_count{},blend_mask{};
    std::uint32_t refused_until{};
    std::array<std::array<std::uint32_t,5>,4> rejected_colours{};
    unsigned rejected_colour_count{};
    std::uint32_t preparation_start{},overflow_preparations{};
    bool preparation_deferred{};
    PcPreparedRecipeReasonBatch reasons;
    bool blocked{};
};
class PcPreparedRecipeController {
public:
    explicit PcPreparedRecipeController(PcPreparedRecipeSupport);
    ~PcPreparedRecipeController(); // Metadata cleanup only; never follows an old transport pointer.
    bool matches(PcPreparedRecipeSupport)const noexcept;
    const PcPreparedRecipeSupport support;
    std::shared_ptr<PcPreparedRecipeOwner> owner;
    std::array<std::shared_ptr<PcPreparedRecipeOwner>,4> owners;
    // Conservative negative answers never authorize a positive path. Keep them
    // until explicit retirement; source changes may merely lose this trial's
    // benefit until then. Successful owners retain their per-Flush source proof.
    std::array<std::uint64_t,512> rejected_owners{};
    unsigned rejected_owner_count{};
    std::uint32_t preparation_resume{};
    std::unique_ptr<PcPreparedRecipeWorkspace> workspace;
    bool allocation_failed{},retire_requested{};
};
unsigned pc_prepared_animation_group(std::uint32_t animation) noexcept;
bool pc_prepared_recipe_frame_valid(const PcPreparedRecipeOwner&,const PcPreparedRecipeFrameView&) noexcept;
}
