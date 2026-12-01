#pragma once
// Private semantic additions for the ordered-pass candidate. No device arrays.
#include "platform/pc_native_submission.hpp"
#include <array>
#include <cstdint>

namespace outrun::platform {
struct PcPassTextureTransform {
    native_course_api::SceneMatrix source_slot{};
    std::uint32_t type{},mode{},eye{};
};
struct PcPassBumpMatrix {
    // IEEE source words: do not compare floats or canonicalize NaNs/zero signs.
    std::uint32_t m00{},m01{},m10{},m11{};
};
struct PcPassBumpLuminance {std::uint32_t scale{},offset{};};
struct PcPassSourceInstruction {
    std::uint32_t colour_op{},colour_arg{},alpha_op{},alpha_arg{};
};
struct PcPassSourceStage {
    std::uint32_t colour_count{},alpha_count{};
    std::array<PcPassSourceInstruction,4> instruction{};
};
struct PcPassTailStage {
    std::uint32_t colour_count{},alpha_count{},colour_mode{},alpha_mode{};
    std::array<PcPassSourceInstruction,9> instruction{};
    std::uint32_t packed_a{},packed_b{};
};
struct PcPassProgramRef {
    native_course_api::Owner owner{};
    std::uint32_t index{~0u};
    bool valid()const noexcept{return owner.device_namespace&&owner.slot!=~0u&&owner.generation&&index!=~0u;}
};
struct PcPassMaterialState {
    std::array<PcPassTextureTransform,4> texture_transform{};
    std::array<PcPassSourceStage,3> source_stage{};
    std::array<PcPassBumpMatrix,3> bump{};
    // Logical combiner shader and currently bound fixed/combiner shader differ.
    std::uint32_t pixel_mode{},logical_shader{},bound_shader{};
    PcPassProgramRef prepared_program;
    std::uint32_t source_stage_write_mask{},transform_write_mask{},bump_write_mask{};
    bool restore_light_range{},exposure_known{},exposure_program{},valid{};
};
struct PcPassMaterialWrites {
    // Last actual writes, shared by GPU evaluation and terminal reduction.
    std::array<native_course_api::SceneMatrix,4> texture_matrix{};
    std::uint32_t texture_matrix_mask{},bump_mask{};
    bool clear_animation_latches{};
};
struct PcPassForeignPixelContext {
    // Immutable within this pass; changed foreign stages require a new context.
    std::array<PcPassBumpMatrix,5> bump_stage3_to7{};
    std::array<PcPassBumpLuminance,4> luminance_stage0_to3{};
};
}
