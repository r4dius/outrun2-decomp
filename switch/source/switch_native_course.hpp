#pragma once
// Port: native course submission records shared by the Switch device (switch_native_course.cpp),
// its relay transport (switch_d3d9_relay.cpp) and the relay's host test backend.
#include <array>
#include <cstdint>
#include <utility>
#include <vector>
namespace outrun::switch_runtime {
struct NativeCourseProgram {
    std::uint32_t vertex_shader{},pixel_shader{},declaration{};
    std::array<std::uint32_t,8> render_mask{};std::array<std::uint32_t,256> render{};
    std::array<std::uint32_t,3> textures{};std::array<std::array<std::uint32_t,14>,3> samplers{};
};
// frames 1: stream 0 = vertex_buffers[0], stream 1 untouched. frames 2-4 (animated): stream 0 = frame
// animation_frame % frames, stream 1 = the next wrapped frame, as the original queue binds them.
struct NativeCourseDraw {std::array<std::uint32_t,4> vertex_buffers{};std::uint32_t frames{1},index_buffer{},stride{},program{},base_vertex{},vertices{},start{},count{};};
struct NativeCourseOwner {
    std::uint32_t generation{};bool live{};
    std::vector<NativeCourseProgram> programs;
    // [object][mesh][pass] -> draws in original order
    std::vector<std::vector<std::array<std::vector<NativeCourseDraw>,2>>> meshes;
    std::vector<std::uint32_t> held;   // handles referenced (add_ref at registration, released at retirement)
};
// A committed batch is flat: every list is a [begin, end) range into one of the batch's arrays, so
// the producer fills it without per-instance allocations and reuses its capacity commit after commit.
struct NativeCourseRange {std::uint32_t begin{},end{};std::uint32_t size()const{return end-begin;}};
// stage 0 vertex / 1 pixel; values: count*4 floats at batch.values[offset]
struct NativeCourseConstants {std::uint32_t stage{},first{},count{},offset{};};
struct NativeCourseDrawInputs {
    std::uint32_t draw{};NativeCourseRange constants,render,samplers;   // render: batch.render, samplers: batch.samplers
};
struct NativeCourseInstance {
    std::uint32_t object{},mesh{},animation_frame{};
    NativeCourseRange constants,draws;   // draws: batch.inputs, ascending draw order
};
struct NativeCourseBatch {
    std::uint32_t slot{},generation{},pass{};
    std::array<std::uint32_t,256> context_render{};std::array<std::uint32_t,8> context_mask{};
    std::vector<NativeCourseInstance> instances;
    std::vector<NativeCourseDrawInputs> inputs;
    std::vector<NativeCourseConstants> constants;
    std::vector<float> values;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> render;   // {state, value}
    std::vector<std::array<std::uint32_t,3>> samplers;            // {stage, state, value}, active stages only
    void clear(){instances.clear();inputs.clear();constants.clear();values.clear();render.clear();samplers.clear();}
};
}
