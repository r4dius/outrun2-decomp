cmake_minimum_required(VERSION 3.16)
project(outrun_psp_asset_checks LANGUAGES CXX)
add_executable(psp_stage_check psp_stage_check.cpp ../opt/src/platform/psp_stage_data.cpp)
target_include_directories(psp_stage_check PRIVATE ../opt/src)
target_compile_features(psp_stage_check PRIVATE cxx_std_17)
target_compile_options(psp_stage_check PRIVATE -Wall -Wextra)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(OR2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(PATCHED "${CMAKE_CURRENT_BINARY_DIR}/opt")
execute_process(COMMAND ${Python3_EXECUTABLE} "${OR2_ROOT}/vita/opt/apply_patches.py" "${OR2_ROOT}" "${PATCHED}" RESULT_VARIABLE PATCH_RESULT OUTPUT_QUIET)
if(NOT PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR "Vita opt patches failed")
endif()

add_executable(actor_pack_check actor_pack_check.cpp ../opt/src/platform/vita_actor_pack.cpp
    "${OR2_ROOT}/src/pc_pmt.cpp" "${OR2_ROOT}/src/asset_views.cpp"
    "${OR2_ROOT}/src/platform/pc_pmt_loader.cpp" "${OR2_ROOT}/src/platform/pc_vertex_shader_setup.cpp"
    "${OR2_ROOT}/src/platform/embedded_shader_data.cpp" "${OR2_ROOT}/src/platform/pc_dds.cpp" "${OR2_ROOT}/src/render/texture_decode.cpp" "${OR2_ROOT}/src/render/pmt_texture_source.cpp" "${OR2_ROOT}/src/render/native_mesh_source.cpp" "${OR2_ROOT}/src/enhancements/texture_packs.cpp" "${OR2_ROOT}/src/enhancements/pack_download.cpp"
    "${OR2_ROOT}/src/platform/race_area.cpp" "${OR2_ROOT}/src/driving/pc_driving.cpp"
    "${OR2_ROOT}/src/system/exe_image.cpp" "${OR2_ROOT}/src/system/sha256.cpp"
    "${OR2_ROOT}/src/ports/pecompact_memory.cpp")
target_include_directories(actor_pack_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(actor_pack_check PRIVATE OR2_ENHANCEMENTS=0)
target_compile_features(actor_pack_check PRIVATE cxx_std_17)
target_compile_options(actor_pack_check PRIVATE -ffunction-sections -fdata-sections)
target_link_options(actor_pack_check PRIVATE -Wl,--gc-sections)
target_link_libraries(actor_pack_check PRIVATE z)
add_executable(psp_runtime_check psp_runtime_check.cpp ../opt/src/platform/psp_stage_runtime.cpp ../opt/src/platform/psp_stage_data.cpp)
target_sources(psp_runtime_check PRIVATE "${OR2_ROOT}/src/driving/pc_matrix_stack.cpp" "${OR2_ROOT}/src/driving/pc_driving.cpp")
target_include_directories(psp_runtime_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_features(psp_runtime_check PRIVATE cxx_std_17)
target_compile_options(psp_runtime_check PRIVATE -Wall -Wextra -ffunction-sections -fdata-sections)
target_link_options(psp_runtime_check PRIVATE -Wl,--gc-sections)
target_link_libraries(psp_runtime_check PRIVATE z)

add_executable(frame_policy_check frame_policy_check.cpp "${PATCHED}/src/driving/pc_common_control.cpp" "${OR2_ROOT}/src/system/exe_image.cpp")
target_sources(frame_policy_check PRIVATE "${OR2_ROOT}/src/system/sha256.cpp" "${OR2_ROOT}/src/ports/pecompact_memory.cpp")
target_include_directories(frame_policy_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_features(frame_policy_check PRIVATE cxx_std_17)
target_compile_options(frame_policy_check PRIVATE -ffunction-sections -fdata-sections)
target_link_options(frame_policy_check PRIVATE -Wl,--gc-sections)
target_link_libraries(frame_policy_check PRIVATE z)

find_package(Threads REQUIRED)
add_executable(video_settings_check video_settings_check.cpp "${OR2_ROOT}/src/enhancements/video.cpp")
target_include_directories(video_settings_check PRIVATE ../source "${OR2_ROOT}/src")
target_compile_definitions(video_settings_check PRIVATE OR2_ENHANCEMENTS=0)
target_compile_features(video_settings_check PRIVATE cxx_std_17)
target_compile_options(video_settings_check PRIVATE -ffunction-sections -fdata-sections)
target_link_options(video_settings_check PRIVATE -Wl,--gc-sections)
add_executable(course_worker_check course_worker_check.cpp "${PATCHED}/src/platform/pc_render_flush.cpp"
    "${OR2_ROOT}/src/platform/pc_pixel_program.cpp"
    ../opt/src/platform/render_worker.cpp "${OR2_ROOT}/src/driving/pc_d3dx.cpp"
    "${OR2_ROOT}/src/driving/pc_matrix_stack.cpp" "${OR2_ROOT}/src/driving/pc_driving.cpp"
    "${OR2_ROOT}/src/driving/pc_x87.cpp" "${OR2_ROOT}/src/platform/pc_vertex_shader_setup.cpp"
    "${OR2_ROOT}/src/system/exe_image.cpp" "${OR2_ROOT}/src/system/sha256.cpp"
    "${OR2_ROOT}/src/ports/pecompact_memory.cpp" "${OR2_ROOT}/src/platform/embedded_shader_data.cpp" ../opt/src/platform/psp_stage_runtime.cpp
    ../opt/src/platform/psp_stage_data.cpp)
target_include_directories(course_worker_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(course_worker_check PRIVATE OR2_ENHANCEMENTS=0 OR2_X87_FAST=1 OR2_X87_CHEAP=1 OR2_X87_CHEAP_RENDER=1 OR2_F24_OFF=1)
target_compile_features(course_worker_check PRIVATE cxx_std_17)
target_compile_options(course_worker_check PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off -fno-fast-math)
target_link_options(course_worker_check PRIVATE -Wl,--gc-sections)
target_link_libraries(course_worker_check PRIVATE z Threads::Threads)
add_executable(asset_reader_check asset_reader_check.cpp "${PATCHED}/src/platform/retail_asset_store.cpp"
    ../opt/src/platform/psp_stage_runtime.cpp ../opt/src/platform/psp_stage_data.cpp "${OR2_ROOT}/src/system/files.cpp")
target_include_directories(asset_reader_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(asset_reader_check PRIVATE OR2_ENHANCEMENTS=0)
target_sources(asset_reader_check PRIVATE "${OR2_ROOT}/src/system/exe_image.cpp" "${OR2_ROOT}/src/system/sha256.cpp" "${OR2_ROOT}/src/ports/pecompact_memory.cpp")
target_compile_features(asset_reader_check PRIVATE cxx_std_17)
target_compile_options(asset_reader_check PRIVATE -ffunction-sections -fdata-sections)
target_link_options(asset_reader_check PRIVATE -Wl,--gc-sections)
target_link_libraries(asset_reader_check PRIVATE z Threads::Threads)

# The r5 source is generated from the saved overlay by check-r6.sh. Compile
# its public functions under reference_ names for an independent comparison.
if(OR2_QUEUE_REFERENCE)
    add_executable(node_radius_check node_radius_check.cpp "${PATCHED}/src/platform/pc_render_queue.cpp" "${OR2_QUEUE_REFERENCE}"
        "${OR2_ROOT}/src/driving/pc_matrix_stack.cpp" "${OR2_ROOT}/src/driving/pc_driving.cpp"
        "${OR2_ROOT}/src/driving/pc_d3dx.cpp" "${OR2_ROOT}/src/driving/pc_x87.cpp")
    target_include_directories(node_radius_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
    target_compile_definitions(node_radius_check PRIVATE OR2_ENHANCEMENTS=0 OR2_X87_FAST=1 OR2_X87_CHEAP=1 OR2_X87_CHEAP_RENDER=1 OR2_F24_OFF=1)
    target_compile_features(node_radius_check PRIVATE cxx_std_17)
    target_compile_options(node_radius_check PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(node_radius_check PRIVATE -Wl,--gc-sections -Wl,--wrap=_ZN6outrun7driving16pc_matrix_vectorERKNS0_13PcMatrixStackERKNS0_11CourseProbeE)
endif()

target_sources(asset_reader_check PRIVATE ../opt/src/platform/vita_actor_pack.cpp)
target_sources(course_worker_check PRIVATE ../opt/src/platform/vita_actor_pack.cpp)

get_target_property(ACTOR_MATERIAL_DEPS course_worker_check SOURCES)
list(FILTER ACTOR_MATERIAL_DEPS EXCLUDE REGEX "course_worker_check.cpp$|/pc_render_flush.cpp$")
add_executable(actor_material_check actor_material_check.cpp ${ACTOR_MATERIAL_DEPS})
target_include_directories(actor_material_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(actor_material_check PRIVATE OR2_ENHANCEMENTS=0 OR2_X87_FAST=1 OR2_X87_CHEAP=1 OR2_X87_CHEAP_RENDER=1 OR2_F24_OFF=1)
target_compile_features(actor_material_check PRIVATE cxx_std_17)
target_compile_options(actor_material_check PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off -fno-fast-math)
target_link_options(actor_material_check PRIVATE -Wl,--gc-sections)
target_link_libraries(actor_material_check PRIVATE z Threads::Threads)

add_executable(state_restore_check state_restore_check.cpp "${PATCHED}/src/platform/pc_render_flush.cpp" ${ACTOR_MATERIAL_DEPS})
target_include_directories(state_restore_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(state_restore_check PRIVATE OR2_ENHANCEMENTS=0 OR2_X87_FAST=1 OR2_X87_CHEAP=1 OR2_X87_CHEAP_RENDER=1 OR2_F24_OFF=1)
target_compile_features(state_restore_check PRIVATE cxx_std_17)
target_compile_options(state_restore_check PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off -fno-fast-math)
target_link_options(state_restore_check PRIVATE -Wl,--gc-sections)
target_link_libraries(state_restore_check PRIVATE z Threads::Threads)

add_executable(particle_scope_check particle_scope_check.cpp "${OR2_ROOT}/src/platform/race_area.cpp" ${ACTOR_MATERIAL_DEPS})
target_include_directories(particle_scope_check PRIVATE "${PATCHED}/src" ../opt/src "${OR2_ROOT}/src")
target_compile_definitions(particle_scope_check PRIVATE OR2_ENHANCEMENTS=0 OR2_X87_FAST=1 OR2_X87_CHEAP=1 OR2_X87_CHEAP_RENDER=1 OR2_F24_OFF=1)
target_compile_features(particle_scope_check PRIVATE cxx_std_17)
target_compile_options(particle_scope_check PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off -fno-fast-math)
target_link_options(particle_scope_check PRIVATE -Wl,--gc-sections)
target_link_libraries(particle_scope_check PRIVATE z Threads::Threads)

foreach(kind reference optimized)
    if(kind STREQUAL reference)
        set(AUDIO_SOURCE "${OR2_ROOT}/src")
    else()
        set(AUDIO_SOURCE "${PATCHED}/src")
    endif()
    add_executable(audio_mix_${kind} audio_mix_compare.cpp
        "${AUDIO_SOURCE}/platform/pc_sound.cpp" "${AUDIO_SOURCE}/platform/menu_audio.cpp" "${AUDIO_SOURCE}/platform/music_stream.cpp"
        "${OR2_ROOT}/src/platform/music_load_queue.cpp" "${OR2_ROOT}/src/enhancements/music_wav.cpp"
        "${OR2_ROOT}/src/system/exe_image.cpp" "${OR2_ROOT}/src/system/sha256.cpp" "${OR2_ROOT}/src/ports/pecompact_memory.cpp")
    target_include_directories(audio_mix_${kind} PRIVATE "${AUDIO_SOURCE}" "${OR2_ROOT}/src")
    target_compile_features(audio_mix_${kind} PRIVATE cxx_std_17)
    target_compile_definitions(audio_mix_${kind} PRIVATE OR2_ENHANCEMENTS=1 OR2_HAVE_VORBIS=1)
    target_compile_options(audio_mix_${kind} PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off)
    target_link_options(audio_mix_${kind} PRIVATE -Wl,--gc-sections)
    target_link_libraries(audio_mix_${kind} PRIVATE vorbisfile Threads::Threads z)
endforeach()
