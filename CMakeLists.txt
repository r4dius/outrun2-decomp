cmake_minimum_required(VERSION 3.16)
project(OutRunSwitch_r155 LANGUAGES CXX)

# One portable in-memory decoder for Switch, Mac, PS5, Xbox, Windows, Linux and host tools.
set(OR2_PECOMPACT_SOURCE src/ports/pecompact_memory.cpp)
# Port enhancements (src/enhancements: tweaks, wide screen / HUD, FSR / DLSS, frame rate, the
# added SETTINGS rows, options.ini). OFF builds the original game: none of src/enhancements is
# compiled but the display layer of the platforms (video.cpp / gpu_backend.cpp, in their original
# mode: 4:3, 60 fps, the launcher's multisampling, no options.ini); the headers give inline
# stand-ins with the PC's behaviour (src/enhancements/config.hpp).
option(OR2_ENHANCEMENTS "Build the port enhancements (OFF: the original game)" ON)
# ON for shipped builds: the x86tr translations (*_tr.cpp) left out of the game; the tests keep them.
option(OR2_NO_TRANSLATIONS "Leave the x86tr translations out of the game runtime" OFF)
# Development builds only (never a release): race replays (src/runtime/race_replay.hpp: replay.txt /
# OR2_REPLAY record and play a run with its own game clock and savegame copy, then quit).
option(OR2_DEV_REPLAY "Development: race replay recording / playback" OFF)
option(OR2_GAMEPLAY_DIAGNOSTICS "Optimized gameplay isolation and resource diagnostics (never a release reference)" OFF)
option(OR2_NATIVE_RENDERER "Require the native renderer in the Windows or Linux Vulkan port" OFF)
if(OR2_NATIVE_RENDERER)
    add_compile_definitions(OR2_NATIVE_RENDERER=1)
endif()
if(OR2_GAMEPLAY_DIAGNOSTICS)
    add_compile_definitions(OR2_GAMEPLAY_DIAGNOSTICS=1)
endif()
if(OR2_DEV_REPLAY)
    add_compile_definitions(OR2_DEV_REPLAY=1)
endif()
if(OR2_ENHANCEMENTS)
    add_compile_definitions(OR2_ENHANCEMENTS=1)
else()
    add_compile_definitions(OR2_ENHANCEMENTS=0)
    set(OR2_FSR_VULKAN OFF CACHE BOOL "Build the common FSR 3.1 Vulkan adapter" FORCE)
endif()
# Xbox port (xbox/, Windows only).
option(OR2_XBOX "Build the Xbox port (UWP with CMAKE_SYSTEM_NAME=WindowsStore, else its PC test build)" OFF)
if(OR2_XBOX)
    add_compile_definitions(OR2_XBOX=1)
endif()
if(APPLE)
    if(NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
        message(FATAL_ERROR "The macOS port requires -DCMAKE_OSX_ARCHITECTURES=arm64")
    endif()
    set(OR2_X87_FAST ON CACHE BOOL "Use the fast Single24 x87 model on ARM64" FORCE)
    add_compile_options(-ffp-contract=off -fno-fast-math)
endif()
# x87 model (src/driving/pc_x87.hpp): the Switch build always uses the fast
# double path; ON here builds the host/oracle with it to validate it.
# The PC ports (Windows, Linux) use it as the consoles and the Mac do: the exact model doubles
# their CPU time per frame (D3D11 race: 14.4 -> 6.6 ms on a 5090 PC, 2026-10-14). The host,
# oracle and difftest builds (no OR2_WINDOWS / OR2_LINUX) keep the exact one.
if(OR2_WINDOWS OR OR2_LINUX)
    set(OR2_X87_FAST ON CACHE BOOL "Use the fast Single24 x87 model on the host" FORCE)
endif()
option(OR2_X87_FAST "Use the fast Single24 x87 model on the host" OFF)
if(OR2_X87_FAST)
    add_compile_definitions(OR2_X87_FAST=1)
endif()
# External owned data is never copied into the source tree.
if(APPLE)
    set(OR2_DEFAULT_PC_ASSETS "${CMAKE_CURRENT_SOURCE_DIR}/../Outrun2006 Coast 2 Coast")
    set(OR2_DEFAULT_PC_EXE "${OR2_DEFAULT_PC_ASSETS}/OR2006C2C.EXE")
else()
    set(OR2_DEFAULT_PC_ASSETS "${CMAKE_CURRENT_SOURCE_DIR}/../OutRun2006 Coast 2 Coast (FXT)")
    set(OR2_DEFAULT_PC_EXE "${CMAKE_CURRENT_SOURCE_DIR}/../OR2006C2C.EXE")
endif()
set(OR2_PC_ASSET_ROOT "${OR2_DEFAULT_PC_ASSETS}" CACHE PATH "Owned PC installation")
set(OR2_PC_EXECUTABLE "${OR2_DEFAULT_PC_EXE}" CACHE FILEPATH "Owned PC executable used by reconstruction tests")
set(OR2_XBOX_ASSET_ROOT "" CACHE PATH "Optional owned game folder holding xbox/data2.cvm for bonus-course tests")
set(OR2_GENERATED_ASSET_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/runtime-data/switch/outrun2006" CACHE PATH "External generated test packs")
# The runtime contexts live on the game thread's stack: the Windows game links a 16 MB stack
# (windows/CMakeLists.txt), the tests get the same instead of the 1 MB Windows default.
if(WIN32)
    add_link_options($<$<LINK_LANGUAGE:CXX>:/STACK:16777216>)
endif()
# Host-only audit/reconstruction tests; NOT a libnx build or a runnable game.
add_library(outrun_control STATIC src/control.cpp)
target_include_directories(outrun_control PUBLIC src)
target_compile_features(outrun_control PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(outrun_control PRIVATE /W4)
else()
    target_compile_options(outrun_control PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(test_control tests/test_control.cpp)
target_link_libraries(test_control PRIVATE outrun_control)
enable_testing()
add_test(NAME reconstructed_control COMMAND test_control)

add_library(outrun_asset_views STATIC src/asset_views.cpp)
target_include_directories(outrun_asset_views PUBLIC src)
target_compile_features(outrun_asset_views PUBLIC cxx_std_17)
add_executable(test_assets tests/test_assets.cpp)
target_link_libraries(test_assets PRIVATE outrun_asset_views)
add_test(NAME asset_views COMMAND test_assets)

if(MSVC)
    target_compile_options(outrun_asset_views PRIVATE /W4)
else()
    target_compile_options(outrun_asset_views PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(outrun_pc_pmt STATIC src/pc_pmt.cpp)
target_include_directories(outrun_pc_pmt PUBLIC src)
target_compile_features(outrun_pc_pmt PUBLIC cxx_std_17)
target_link_libraries(outrun_pc_pmt PUBLIC outrun_asset_views)
if(MSVC)
  target_compile_options(outrun_pc_pmt PRIVATE /W4)
else()
  target_compile_options(outrun_pc_pmt PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
add_executable(test_pc_pmt tests/test_pc_pmt.cpp)
target_link_libraries(test_pc_pmt PRIVATE outrun_pc_pmt)
add_test(NAME pc_pmt COMMAND test_pc_pmt)

if(MSVC)
  target_compile_options(test_pc_pmt PRIVATE /W4)
else()
  target_compile_options(test_pc_pmt PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

# r004-r009: reconstructed PC driving arithmetic/control with platform boundaries explicit.
find_package(ZLIB REQUIRED)
add_library(outrun_driving STATIC src/system/exe_image.cpp ${OR2_PECOMPACT_SOURCE} src/system/sha256.cpp src/system/files.cpp src/driving/pc_x87.cpp src/driving/pc_x87_golden.cpp src/driving/pc_driving.cpp src/driving/pc_wheel_dynamics.cpp src/driving/pc_steering.cpp src/driving/pc_tire_geometry.cpp src/driving/pc_transmission.cpp src/driving/pc_road_mu.cpp src/driving/pc_driving_control.cpp src/driving/pc_suspension.cpp src/driving/pc_contact.cpp src/driving/pc_collision.cpp src/driving/pc_course_spline.cpp src/driving/pc_course_topology.cpp src/driving/pc_course_query.cpp src/driving/pc_matrix_stack.cpp src/driving/pc_course_world.cpp src/driving/pc_ground_collision.cpp src/driving/pc_wall_geometry.cpp src/driving/pc_wall_response.cpp src/driving/pc_wall_rebound.cpp src/driving/pc_crash.cpp src/driving/pc_crash_entry.cpp src/driving/pc_wrecker.cpp src/driving/pc_wall_controller.cpp src/driving/pc_body_wall.cpp src/driving/pc_coli_car.cpp src/driving/pc_chassis.cpp src/driving/pc_common_control.cpp src/driving/pc_course_environment.cpp src/driving/pc_car_services.cpp src/driving/pc_car_services_ghost.cpp src/driving/pc_car_services_net.cpp)
target_link_libraries(outrun_driving PUBLIC ZLIB::ZLIB)   # system/exe_image (player EXE image cache)
target_include_directories(outrun_driving PUBLIC src)
target_sources(outrun_driving PRIVATE src/driving/pc_environment_blend.cpp)
target_sources(outrun_driving PRIVATE src/driving/pc_d3dx.cpp)
target_sources(outrun_driving PRIVATE src/driving/pc_camera.cpp)
target_sources(outrun_driving PRIVATE src/driving/pc_race_camera.cpp)
target_compile_features(outrun_driving PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(outrun_driving PRIVATE /W4 /fp:strict)
else()
  target_compile_options(outrun_driving PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math)
endif()
add_executable(test_driving tests/test_driving.cpp)
target_link_libraries(test_driving PRIVATE outrun_driving)
add_test(NAME reconstructed_driving COMMAND test_driving)
add_executable(test_road_query_liveness tests/test_road_query_liveness.cpp)
target_link_libraries(test_road_query_liveness PRIVATE outrun_native_runtime)
target_compile_definitions(test_road_query_liveness PRIVATE OR2_TEST_ROAD_NATIVE=1)
add_test(NAME road_query_input_liveness COMMAND test_road_query_liveness)
add_executable(test_manager_input_liveness tests/test_manager_input_liveness.cpp)
target_link_libraries(test_manager_input_liveness PRIVATE outrun_native_runtime)
add_test(NAME manager_input_liveness COMMAND test_manager_input_liveness)
add_executable(test_runtime_attribution tests/test_runtime_attribution.cpp)
target_link_libraries(test_runtime_attribution PRIVATE outrun_native_runtime)
add_test(NAME runtime_attribution_control COMMAND test_runtime_attribution)
add_executable(test_runtime_attribution_off tests/test_runtime_attribution.cpp)
target_include_directories(test_runtime_attribution_off PRIVATE src)
target_compile_features(test_runtime_attribution_off PRIVATE cxx_std_17)
target_compile_definitions(test_runtime_attribution_off PRIVATE OR2_TEST_ATTRIBUTION_COMPILED_OUT=1)
add_test(NAME runtime_attribution_compiled_out COMMAND test_runtime_attribution_off)
add_executable(test_traffic_mapping_lifetime tests/test_traffic_mapping_lifetime.cpp)
target_link_libraries(test_traffic_mapping_lifetime PRIVATE outrun_native_runtime)
add_test(NAME traffic_mapping_lifetime COMMAND test_traffic_mapping_lifetime)
add_executable(test_d3dx_cpu_profiles tests/test_d3dx_cpu_profiles.cpp)
target_link_libraries(test_d3dx_cpu_profiles PRIVATE outrun_driving)
add_test(NAME d3dx_cpu_profiles COMMAND test_d3dx_cpu_profiles)
add_executable(test_d3dx_reference tests/test_d3dx_reference.cpp)
target_include_directories(test_d3dx_reference PRIVATE src)
target_compile_features(test_d3dx_reference PRIVATE cxx_std_17)
if(MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(test_d3dx_reference PRIVATE /fp:strict)
else()
    target_compile_options(test_d3dx_reference PRIVATE -ffp-contract=off -fno-fast-math)
endif()
add_test(NAME d3dx_reference COMMAND test_d3dx_reference)
add_executable(test_gpu_free_ranges tests/test_gpu_free_ranges.cpp)
target_include_directories(test_gpu_free_ranges PRIVATE src)
target_compile_features(test_gpu_free_ranges PRIVATE cxx_std_17)
add_test(NAME gpu_free_ranges COMMAND test_gpu_free_ranges)
add_executable(test_render_capture tests/test_render_capture.cpp)
target_link_libraries(test_render_capture PRIVATE outrun_native_runtime)
add_test(NAME render_capture COMMAND test_render_capture "${CMAKE_CURRENT_BINARY_DIR}/render-capture-test.png")
add_executable(test_environment_blend tests/test_environment_blend.cpp)
target_link_libraries(test_environment_blend PRIVATE outrun_driving)
add_test(NAME environment_blend COMMAND test_environment_blend)

# r089: platform-neutral runtime entry below the PC WinMain shell.
find_package(ZLIB REQUIRED)
add_library(outrun_native_runtime STATIC src/platform/native_runtime.cpp src/platform/xbox_course_slot.cpp src/platform/native_car_select.cpp src/platform/frontend_transmission.cpp src/platform/frontend_music.cpp src/platform/frontend_rankings.cpp src/platform/frontend_showroom.cpp src/platform/mission_manager.cpp src/platform/race_hud.cpp src/platform/race_hud_navi.cpp src/platform/race_events.cpp src/platform/race_manager.cpp src/platform/race_sound.cpp src/platform/race_player_car.cpp src/platform/race_input.cpp src/platform/racer_setup.cpp src/platform/scene_owner_49ba80.cpp src/platform/pc_address_view.cpp src/platform/embedded_exe_ranges.cpp src/platform/runtime_platform.cpp src/system/system_clock.cpp src/platform/mesh_preview_pack.cpp src/platform/loader_asset_pack.cpp src/platform/retail_asset_store.cpp src/platform/retail_gpu_cache.cpp src/platform/exe_packs.cpp src/system/exe_image.cpp ${OR2_PECOMPACT_SOURCE} src/system/sha256.cpp src/system/setup_screen.cpp src/platform/frontend_preview_pack.cpp src/platform/game_ui_pack.cpp src/platform/course_asset_pack.cpp src/platform/stage17_asset_pack.cpp src/platform/race_asset_pack.cpp src/platform/world_source_pack.cpp src/platform/course_environment_runtime.cpp src/platform/course_collision_pack.cpp src/platform/pc_coli0200.cpp src/platform/course_world_runtime.cpp src/platform/driving_data_pack.cpp src/platform/vehicle_visual.cpp src/platform/vehicle_road_contact.cpp src/platform/vehicle_pose_filter.cpp src/platform/pc_vehicle_control.cpp src/platform/title_owner.cpp)
target_include_directories(outrun_native_runtime PUBLIC src)
target_compile_features(outrun_native_runtime PUBLIC cxx_std_17)
target_link_libraries(outrun_native_runtime PUBLIC outrun_driving outrun_pc_pmt ZLIB::ZLIB)
# race robots ROB01/ROB03 (race_robots*.cpp; PcRaceMemory from race_area.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/race_robots.cpp src/platform/race_robots_data.cpp src/platform/race_robots_runtime.cpp src/platform/race_translated.cpp src/platform/race_modes.cpp src/platform/race_course_passes.cpp src/platform/race_variant_owners.cpp src/platform/pc_input_devices.cpp src/platform/pc_network.cpp src/platform/pc_network_tr.cpp src/platform/frontend_lists_tr.cpp src/platform/race_network_cars_tr.cpp src/platform/requests_tr.cpp src/platform/bulk_tr.cpp src/platform/bulk_fallback.cpp src/platform/bulk_native.cpp src/system/network_bsd.cpp src/platform/translated_crt.cpp src/platform/race_sound_runtime.cpp src/platform/rob_motion_tables.cpp src/platform/rob_motion.cpp src/platform/object_db.cpp src/platform/rob_disp.cpp src/platform/rob_disp_data.cpp src/platform/rob_osage.cpp src/platform/rob_motion_engine.cpp src/platform/rob_flag.cpp src/platform/pc_shadow_volume.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/translations_absent.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/render_capture.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/scud_f40_convert.cpp src/platform/scud_f40_startup.cpp)
find_package(JPEG QUIET)
if(JPEG_FOUND)
    include(CheckCXXSourceCompiles)
    set(_or2_required_includes "${CMAKE_REQUIRED_INCLUDES}")
    set(CMAKE_REQUIRED_INCLUDES "${JPEG_INCLUDE_DIRS}")
    check_cxx_source_compiles("#include <cstddef>\n#include <cstdio>\n#include <jpeglib.h>\nint main() { return JCS_EXT_RGBX; }" OR2_JPEG_RGBA_ROWS)
    set(CMAKE_REQUIRED_INCLUDES "${_or2_required_includes}")
    if(OR2_JPEG_RGBA_ROWS)
        target_sources(outrun_native_runtime PRIVATE src/platform/render_capture_jpeg.cpp)
        target_link_libraries(outrun_native_runtime PUBLIC JPEG::JPEG)
        add_executable(test_render_capture_jpeg tests/test_render_capture_jpeg.cpp)
        target_link_libraries(test_render_capture_jpeg PRIVATE outrun_native_runtime)
        add_test(NAME render_capture_jpeg COMMAND test_render_capture_jpeg "${CMAKE_CURRENT_BINARY_DIR}/render-capture-test.jpg")
    endif()
endif()
if(OR2_NO_TRANSLATIONS)
    get_target_property(_or2_rt_sources outrun_native_runtime SOURCES)
    list(REMOVE_ITEM _or2_rt_sources src/platform/pc_network_tr.cpp src/platform/frontend_lists_tr.cpp src/platform/race_network_cars_tr.cpp src/platform/requests_tr.cpp src/platform/bulk_tr.cpp)
    set_property(TARGET outrun_native_runtime PROPERTY SOURCES ${_or2_rt_sources})
    target_compile_definitions(outrun_native_runtime PUBLIC OR2_NO_TRANSLATIONS)
endif()
if(MSVC)
  target_compile_options(outrun_native_runtime PRIVATE /W4)
else()
  target_compile_options(outrun_native_runtime PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(test_native_runtime tests/test_native_runtime.cpp)
target_link_libraries(test_native_runtime PRIVATE outrun_native_runtime)
add_executable(test_native_frame_mode tests/test_native_frame_mode.cpp)
target_link_libraries(test_native_frame_mode PRIVATE outrun_native_runtime)
add_test(NAME native_frame_mode COMMAND test_native_frame_mode)
add_executable(test_native_platform_cadence tests/test_native_platform_cadence.cpp)
target_link_libraries(test_native_platform_cadence PRIVATE outrun_native_runtime)
add_test(NAME native_platform_cadence COMMAND test_native_platform_cadence)
add_executable(test_network_context_lifetime tests/test_network_context_lifetime.cpp)
target_link_libraries(test_network_context_lifetime PRIVATE outrun_native_runtime)
add_test(NAME network_context_lifetime COMMAND test_network_context_lifetime)
add_executable(test_network_bulk_eax tests/test_network_bulk_eax.cpp)
target_link_libraries(test_network_bulk_eax PRIVATE outrun_native_runtime)
add_test(NAME network_bulk_eax COMMAND test_network_bulk_eax)
add_executable(test_network_notice_63aa6c tests/test_network_notice_63aa6c.cpp)
target_link_libraries(test_network_notice_63aa6c PRIVATE outrun_native_runtime)
add_test(NAME network_notice_63aa6c COMMAND test_network_notice_63aa6c)
add_executable(test_network_ranking_carousel tests/test_network_ranking_carousel.cpp)
target_link_libraries(test_network_ranking_carousel PRIVATE outrun_native_runtime)
add_test(NAME network_ranking_carousel COMMAND test_network_ranking_carousel)
add_executable(test_photo_freeze_7d2614 tests/test_photo_freeze_7d2614.cpp)
target_link_libraries(test_photo_freeze_7d2614 PRIVATE outrun_native_runtime)
add_test(NAME photo_freeze_7d2614 COMMAND test_photo_freeze_7d2614)
add_executable(test_network_owner_slot_words tests/test_network_owner_slot_words.cpp)
target_link_libraries(test_network_owner_slot_words PRIVATE outrun_native_runtime)
add_test(NAME network_owner_slot_words COMMAND test_network_owner_slot_words)
add_executable(test_network_board_row_flag tests/test_network_board_row_flag.cpp)
target_link_libraries(test_network_board_row_flag PRIVATE outrun_native_runtime)
add_test(NAME network_board_row_flag COMMAND test_network_board_row_flag)
add_executable(test_photo_hud_429580 tests/test_photo_hud_429580.cpp)
target_link_libraries(test_photo_hud_429580 PRIVATE outrun_native_runtime)
add_test(NAME photo_hud_429580 COMMAND test_photo_hud_429580)
add_executable(test_request_panel_device tests/test_request_panel_device.cpp)
target_link_libraries(test_request_panel_device PRIVATE outrun_native_runtime)
add_test(NAME request_panel_device COMMAND test_request_panel_device)
add_executable(test_request_horn_held tests/test_request_horn_held.cpp)
target_link_libraries(test_request_horn_held PRIVATE outrun_native_runtime)
add_test(NAME request_horn_held COMMAND test_request_horn_held)
add_executable(test_photo_shot_services tests/test_photo_shot_services.cpp)
target_link_libraries(test_photo_shot_services PRIVATE outrun_native_runtime)
add_test(NAME photo_shot_services COMMAND test_photo_shot_services)
add_executable(test_photo_request_4819c0 tests/test_photo_request_4819c0.cpp)
target_link_libraries(test_photo_request_4819c0 PRIVATE outrun_native_runtime)
add_test(NAME photo_request_4819c0 COMMAND test_photo_request_4819c0)
add_executable(test_request_goal_words tests/test_request_goal_words.cpp)
target_link_libraries(test_request_goal_words PRIVATE outrun_native_runtime)
add_test(NAME request_goal_words COMMAND test_request_goal_words)
add_executable(test_traffic_context_lifetime tests/test_traffic_context_lifetime.cpp)
target_link_libraries(test_traffic_context_lifetime PRIVATE outrun_native_runtime)
add_test(NAME traffic_context_lifetime COMMAND test_traffic_context_lifetime)
add_executable(test_rankings_online_row_frames tests/test_rankings_online_row_frames.cpp)
target_link_libraries(test_rankings_online_row_frames PRIVATE outrun_native_runtime)
add_test(NAME rankings_online_row_frames COMMAND test_rankings_online_row_frames
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin
  "${OR2_PC_ASSET_ROOT}/Text/English_US.bin")
add_executable(test_world_file_lifetime tests/test_world_file_lifetime.cpp)
target_link_libraries(test_world_file_lifetime PRIVATE outrun_native_runtime)
add_test(NAME world_file_lifetime COMMAND test_world_file_lifetime)
add_executable(test_frame_player_cadence tests/test_frame_player_cadence.cpp)
target_link_libraries(test_frame_player_cadence PRIVATE outrun_driving)
add_test(NAME frame_player_cadence COMMAND test_frame_player_cadence)
add_executable(test_goal_render_trace tests/test_goal_render_trace.cpp)
target_include_directories(test_goal_render_trace PRIVATE src)
add_test(NAME goal_render_trace COMMAND test_goal_render_trace)
# The native ports of the bulk-translated functions against their translations on random memory (needs OR2_EXE).
add_executable(bulk_selftest tests/bulk_selftest.cpp tests/bulk_extra_tr.cpp tests/bulk_ref_tr.cpp tests/bulk_audit_ref_tr.cpp)
target_include_directories(bulk_selftest PRIVATE src)
target_link_libraries(bulk_selftest PRIVATE outrun_native_runtime)
# The x87 model (NaN propagation, the indefinite, denormals, FSIN / FCOS / FPATAN / FPREM, the CRT acos)
# against results of the real x87 (src/driving/pc_x87_golden.inc): this target's model, the fast
# double model of the ARM / MSVC builds, and AArch64 itself under qemu when a cross compiler is there.
add_executable(x87_platform_selftest tests/x87_platform_selftest.cpp src/driving/pc_x87.cpp src/driving/pc_x87_golden.cpp)
target_include_directories(x87_platform_selftest PRIVATE src tests)
add_test(NAME x87_platform COMMAND x87_platform_selftest)
add_executable(x87_platform_selftest_fast tests/x87_platform_selftest.cpp src/driving/pc_x87.cpp src/driving/pc_x87_golden.cpp)
target_include_directories(x87_platform_selftest_fast PRIVATE src tests)
target_compile_definitions(x87_platform_selftest_fast PRIVATE OR2_X87_FAST=1)
add_test(NAME x87_platform_fast COMMAND x87_platform_selftest_fast)
find_program(OR2_QEMU_AARCH64 qemu-aarch64)
find_program(OR2_AARCH64_CXX aarch64-linux-gnu-g++)
if(OR2_QEMU_AARCH64 AND OR2_AARCH64_CXX)
    add_test(NAME x87_platform_aarch64
             COMMAND sh -c "${OR2_AARCH64_CXX} -std=c++20 -O2 -static -I${CMAKE_CURRENT_SOURCE_DIR}/src -I${CMAKE_CURRENT_SOURCE_DIR}/tests ${CMAKE_CURRENT_SOURCE_DIR}/tests/x87_platform_selftest.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/driving/pc_x87.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/driving/pc_x87_golden.cpp -o ${CMAKE_CURRENT_BINARY_DIR}/x87_platform_aarch64 && ${OR2_QEMU_AARCH64} ${CMAKE_CURRENT_BINARY_DIR}/x87_platform_aarch64")
endif()
# The native game modules over PcRaceMemory (race_end_modes...) against their translations (needs OR2_EXE).
add_executable(game_selftest tests/game_selftest.cpp tests/game_ref_tr.cpp)
target_include_directories(game_selftest PRIVATE src tests)
# The reference blocks report their address (TRCOV): a translated fault names the last block.
set_source_files_properties(tests/game_ref_tr.cpp PROPERTIES COMPILE_DEFINITIONS OR2_TR_COVERAGE)
target_link_libraries(game_selftest PRIVATE outrun_native_runtime)
# The native x87 getters of race_translated_x87.inc against their translations (needs OR2_EXE).
add_executable(x87_getter_selftest tests/x87_getter_selftest.cpp tests/x87_getters_tr.cpp)
target_include_directories(x87_getter_selftest PRIVATE src)
target_link_libraries(x87_getter_selftest PRIVATE outrun_native_runtime)
# The EXE's embedded zlib 1.2.1 inflate (translated) against the linked zlib on the game's .sz files (needs OR2_EXE).
add_executable(zlib_exe_check tests/zlib_exe_check.cpp tests/zlib_exe_tr.cpp)
target_include_directories(zlib_exe_check PRIVATE src)
target_link_libraries(zlib_exe_check PRIVATE outrun_native_runtime ZLIB::ZLIB)
add_test(NAME native_platform_runtime_entry COMMAND test_native_runtime)
# ---- race AREA/SKY runtime (events 390/391): begin ----
target_sources(outrun_native_runtime PRIVATE src/platform/race_end_modes.cpp src/platform/arcade_attract.cpp src/platform/sp_rankings.cpp src/platform/race_traffic.cpp src/platform/race_traffic_runtime.cpp src/platform/race_requests.cpp src/platform/race_goal_camera.cpp src/platform/race_end_runtime.cpp src/platform/records_owner_reset.cpp src/platform/race_ghosts.cpp src/platform/race_records.cpp src/platform/race_name_entry.cpp src/platform/race_autoscene.cpp src/platform/race_ending.cpp
    src/platform/race_ending_services.cpp src/platform/race_ghost_car.cpp src/platform/race_ghosts_runtime.cpp src/platform/race_area.cpp src/platform/race_sky.cpp src/platform/race_area_data.cpp src/platform/race_area_runtime.cpp src/platform/race_area_services.cpp src/platform/pc_sprite_2d.cpp src/platform/sprite_2d_runtime.cpp src/platform/race_hud_runtime.cpp)
# ---- race AREA/SKY runtime: end ----
# scn-efc: events 387 SCN_EFC / 397 PART_EFC and their runtime binding.
target_sources(outrun_native_runtime PRIVATE src/platform/native_race_effects.cpp src/platform/race_scene_effects.cpp src/platform/race_particles.cpp src/platform/race_particles_data.cpp src/platform/race_particles_init.cpp src/platform/race_particles_cars.cpp src/platform/race_particles_effects.cpp src/platform/race_particles_draw.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/race_manager_runtime.cpp) # race manager (event 359) binding
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_welcome.cpp src/platform/frontend_stack.cpp src/platform/frontend_profiles.cpp src/enhancements/login_protect.cpp src/system/title_movie.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_title_widgets.cpp)
# Shared FSR preparation; the GPU adapter is optional and off by default.
if(OR2_ENHANCEMENTS)
    add_subdirectory(src/enhancements/fsr_build)
else()
    add_library(outrun_fsr INTERFACE)   # the original game: no FSR (fsr.hpp stand-ins)
    target_include_directories(outrun_fsr INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")
endif()
target_link_libraries(outrun_native_runtime PUBLIC outrun_fsr)
target_sources(outrun_native_runtime PRIVATE src/enhancements/video.cpp src/enhancements/settings_rows.cpp src/enhancements/menu_runtime.cpp src/enhancements/gpu_backend.cpp src/enhancements/frame_rate.cpp src/enhancements/hud_widescreen.cpp src/enhancements/performance_overlay.cpp src/enhancements/gameplay_debug_overlay.cpp src/enhancements/language.cpp src/enhancements/boot_logos.cpp src/enhancements/tweaks.cpp src/enhancements/vibration.cpp src/enhancements/vibration_calc.cpp src/enhancements/hud_toggle.cpp src/enhancements/cd_switcher.cpp src/enhancements/button_icons.cpp src/enhancements/enhancements_menu.cpp src/enhancements/view_editor.cpp src/enhancements/pad_layout.cpp src/enhancements/ui_text.cpp src/enhancements/dualsense_haptics.cpp src/enhancements/node_lists.cpp src/enhancements/draw_distance.cpp src/enhancements/sky_glow.cpp src/enhancements/texture_packs.cpp src/enhancements/pack_download.cpp src/enhancements/pack_http_client.cpp src/enhancements/arcade_models.cpp src/enhancements/xbox_stages.cpp src/enhancements/music_wav.cpp src/enhancements/music_flac.cpp src/enhancements/online_extras.cpp) # port: Options > Settings enhancement rows
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_license_owners.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/menu_audio.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/music_stream.cpp src/platform/music_load_queue.cpp src/platform/pc_sound.cpp)
# Streamed BGM: libvorbisfile. Headers from the distribution (libvorbis-dev)
# or, without it, the portable C headers of the devkitPro portlibs; the host
# links the distribution's runtime libraries.
find_path(OR2_VORBIS_HEADERS vorbis/vorbisfile.h PATHS
  $ENV{DEVKITPRO}/portlibs/switch/include /opt/devkitpro/portlibs/switch/include /mnt/c/devkitPro/portlibs/switch/include)
if(EXISTS ${OR2_VORBIS_HEADERS}/vorbis/vorbisfile.h AND EXISTS /usr/lib/x86_64-linux-gnu/libvorbisfile.so.3)
  file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/vorbis_include)
  file(COPY ${OR2_VORBIS_HEADERS}/vorbis ${OR2_VORBIS_HEADERS}/ogg DESTINATION ${CMAKE_BINARY_DIR}/vorbis_include)
  target_include_directories(outrun_native_runtime PRIVATE ${CMAKE_BINARY_DIR}/vorbis_include)
  target_compile_definitions(outrun_native_runtime PRIVATE OR2_HAVE_VORBIS=1)
  target_link_libraries(outrun_native_runtime PUBLIC /usr/lib/x86_64-linux-gnu/libvorbisfile.so.3 /usr/lib/x86_64-linux-gnu/libvorbis.so.0 /usr/lib/x86_64-linux-gnu/libogg.so.0)
  set(OR2_HOST_VORBIS ON)
endif()
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_fixed_choice.cpp src/platform/frontend_network_menus.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_record_manager.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_categories.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_missions.cpp src/platform/frontend_requests.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_vehicle_loader.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_carousel.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_vehicle_menu.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_vehicle_preview.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_creation_queue.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_constructor.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_body_init.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_preview_event.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_preview_init.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/embedded_camera_data.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/camera_render_binding.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/pc_prepared_recipe.cpp src/platform/pc_prepared_recipe_factory.cpp src/platform/pc_flat_node_preparation.cpp src/platform/pc_static_material_control.cpp src/platform/pc_identity_world_visibility.cpp src/platform/pc_render_light_native.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/vehicle_model_draw.cpp src/platform/embedded_vehicle_draw_data.cpp src/platform/pc_render_queue.cpp src/platform/pc_vertex_shader_setup.cpp src/platform/pc_pmt_loader.cpp src/platform/embedded_shader_data.cpp src/platform/pc_pixel_program.cpp src/platform/pc_render_flush.cpp src/platform/render_worker.cpp src/platform/pc_scene_display.cpp src/platform/pc_vehicle_display.cpp src/platform/pc_frame_render.cpp src/platform/pc_glare.cpp src/platform/pc_car_reflection.cpp src/platform/pc_scene_environment.cpp src/platform/pc_scene_renderer.cpp src/platform/pc_scene_select_car.cpp src/platform/pc_headlight_pool.cpp src/platform/pc_shader_programs.cpp src/platform/pc_shader_programs_generated.cpp src/platform/pc_dds.cpp src/platform/pc_file_texture.cpp src/platform/pc_soft_d3d9.cpp)
add_executable(test_vehicle_constructor tests/test_vehicle_constructor.cpp)
target_link_libraries(test_vehicle_constructor PRIVATE outrun_native_runtime)
add_test(NAME vehicle_constructor COMMAND test_vehicle_constructor)
add_executable(test_scud_occupants tests/test_scud_occupants.cpp)
target_link_libraries(test_scud_occupants PRIVATE outrun_native_runtime)
add_test(NAME scud_occupants COMMAND test_scud_occupants)
add_executable(test_scud_conversion tests/test_scud_conversion.cpp)
target_link_libraries(test_scud_conversion PRIVATE outrun_native_runtime)
add_test(NAME scud_conversion COMMAND test_scud_conversion)
add_executable(test_vehicle_body_init tests/test_vehicle_body_init.cpp)
target_link_libraries(test_vehicle_body_init PRIVATE outrun_native_runtime)
add_test(NAME vehicle_body_init COMMAND test_vehicle_body_init)
add_executable(test_vehicle_preview_init tests/test_vehicle_preview_init.cpp)
target_link_libraries(test_vehicle_preview_init PRIVATE outrun_native_runtime)
add_test(NAME vehicle_preview_init COMMAND test_vehicle_preview_init)
add_executable(test_camera_render_binding tests/test_camera_render_binding.cpp)
target_link_libraries(test_camera_render_binding PRIVATE outrun_native_runtime)
add_test(NAME camera_render_binding COMMAND test_camera_render_binding)
# Replays original race-manager outputs dumped by compare_pc race_manager_probe
# (OR2_RACE_MANAGER_REPLAY=<file>); run manually / under qemu on other hosts.
add_executable(test_race_manager_replay tests/test_race_manager_replay.cpp src/platform/race_manager.cpp)
target_link_libraries(test_race_manager_replay PRIVATE outrun_driving)
include(src/render/common_sources.cmake)
target_sources(outrun_native_runtime PRIVATE ${OR2_COMMON_RENDER_SOURCES} src/platform/pc_typed_model_queue.cpp)

add_executable(test_pc_pmt_loader tests/test_pc_pmt_loader.cpp)
target_link_libraries(test_pc_pmt_loader PRIVATE outrun_native_runtime)
add_test(NAME pc_pmt_loader COMMAND test_pc_pmt_loader)
add_test(NAME native_material_exposure COMMAND test_pc_pmt_loader --native-exposure)
add_test(NAME pmt_preparation_retail COMMAND test_pc_pmt_loader "${OR2_PC_ASSET_ROOT}")
# Manual/cross-architecture oracle: little-endian size + inflated owned PMT on stdin.
add_executable(test_pmt_bounds_stream tests/test_pmt_bounds_stream.cpp)
target_link_libraries(test_pmt_bounds_stream PRIVATE outrun_native_runtime)
add_executable(test_pmt_bounds_work tests/test_pmt_bounds_work.cpp)
target_link_libraries(test_pmt_bounds_work PRIVATE outrun_driving)
add_test(NAME pmt_bounds_work_elimination COMMAND test_pmt_bounds_work)
add_executable(test_node_cull_group tests/test_node_cull_group.cpp)
target_link_libraries(test_node_cull_group PRIVATE outrun_driving)
add_test(NAME node_cull_groups_conservative COMMAND test_node_cull_group)
add_executable(test_surface_batch_plan tests/test_surface_batch_plan.cpp)
target_include_directories(test_surface_batch_plan PRIVATE src)
target_compile_features(test_surface_batch_plan PRIVATE cxx_std_17)
add_test(NAME surface_batch_plan_contract COMMAND test_surface_batch_plan)

add_executable(test_surface_index_proof tests/test_surface_index_proof.cpp)
target_include_directories(test_surface_index_proof PRIVATE src)
target_compile_features(test_surface_index_proof PRIVATE cxx_std_17)
add_test(NAME surface_index_proof_contract COMMAND test_surface_index_proof proof)
add_test(NAME surface_batch_proof_contract COMMAND test_surface_index_proof planner)
add_executable(test_surface_index_validation_cache tests/test_surface_index_validation_cache.cpp)
target_include_directories(test_surface_index_validation_cache PRIVATE src)
target_compile_features(test_surface_index_validation_cache PRIVATE cxx_std_17)
add_test(NAME surface_index_validation_cache COMMAND test_surface_index_validation_cache)
add_executable(test_surface_batch_runtime tests/test_surface_batch_runtime.cpp)
target_include_directories(test_surface_batch_runtime PRIVATE src)
target_compile_features(test_surface_batch_runtime PRIVATE cxx_std_17)
add_test(NAME surface_batch_runtime_contract COMMAND test_surface_batch_runtime)
if(OR2_ENHANCEMENTS)
  add_executable(test_surface_batch_cpu tests/test_surface_batch_cpu.cpp src/render/d3d9_relay.cpp)
  target_link_libraries(test_surface_batch_cpu PRIVATE outrun_native_runtime Threads::Threads)
  add_test(NAME surface_batch_cpu_retail COMMAND test_surface_batch_cpu "${OR2_PC_ASSET_ROOT}")
endif()
add_executable(test_perf_zones tests/test_perf_zones.cpp)
target_include_directories(test_perf_zones PRIVATE src)
target_link_libraries(test_perf_zones PRIVATE Threads::Threads)
add_test(NAME perf_zones_concurrent COMMAND test_perf_zones)

add_executable(test_cpu_attribution tests/test_cpu_attribution.cpp)
target_include_directories(test_cpu_attribution PRIVATE src)
target_compile_features(test_cpu_attribution PRIVATE cxx_std_17)
target_compile_definitions(test_cpu_attribution PRIVATE OR2_GAMEPLAY_DIAGNOSTICS=1)
target_link_libraries(test_cpu_attribution PRIVATE Threads::Threads)
add_test(NAME cpu_attribution COMMAND test_cpu_attribution)
add_executable(test_cpu_attribution_off tests/test_cpu_attribution_off.cpp)
target_include_directories(test_cpu_attribution_off PRIVATE src)
target_compile_features(test_cpu_attribution_off PRIVATE cxx_std_17)
target_link_libraries(test_cpu_attribution_off PRIVATE Threads::Threads)
add_test(NAME cpu_attribution_off COMMAND test_cpu_attribution_off)
if(OR2_GAMEPLAY_DIAGNOSTICS)
  add_executable(test_cpu_attribution_render tests/test_cpu_attribution_render.cpp)
  target_compile_features(test_cpu_attribution_render PRIVATE cxx_std_17)
  target_link_libraries(test_cpu_attribution_render PRIVATE outrun_native_runtime Threads::Threads)
  add_test(NAME cpu_attribution_render COMMAND test_cpu_attribution_render "${OR2_PC_ASSET_ROOT}")
endif()
add_executable(test_render_cpu_cache tests/test_render_cpu_cache.cpp)
target_link_libraries(test_render_cpu_cache PRIVATE outrun_driving)
add_test(NAME render_cpu_cache_equivalence COMMAND test_render_cpu_cache)
add_executable(test_render_state_access tests/test_render_state_access.cpp)
target_link_libraries(test_render_state_access PRIVATE outrun_native_runtime)
add_test(NAME render_state_access_equivalence COMMAND test_render_state_access)
add_executable(test_render_light_cache tests/test_render_light_cache.cpp)
target_link_libraries(test_render_light_cache PRIVATE outrun_driving)
add_test(NAME render_light_cache_equivalence COMMAND test_render_light_cache)
add_executable(test_preparation_priority tests/test_preparation_priority.cpp)
target_include_directories(test_preparation_priority PRIVATE src)
target_compile_features(test_preparation_priority PRIVATE cxx_std_17)
add_test(NAME preparation_priority COMMAND test_preparation_priority)
add_executable(test_gameplay_diagnostics tests/test_gameplay_diagnostics.cpp)
target_include_directories(test_gameplay_diagnostics PRIVATE src)
target_compile_features(test_gameplay_diagnostics PRIVATE cxx_std_17)
target_compile_definitions(test_gameplay_diagnostics PRIVATE OR2_GAMEPLAY_DIAGNOSTICS=1 OR2_DEV_HOST_HOOKS=1)
add_test(NAME gameplay_diagnostics_policies COMMAND test_gameplay_diagnostics)
add_executable(test_gameplay_diagnostics_off tests/test_gameplay_diagnostics.cpp)
target_include_directories(test_gameplay_diagnostics_off PRIVATE src)
target_compile_features(test_gameplay_diagnostics_off PRIVATE cxx_std_17)
target_compile_definitions(test_gameplay_diagnostics_off PRIVATE OR2_TEST_DIAGNOSTICS_OFF=1)
add_test(NAME gameplay_diagnostics_compiled_out COMMAND test_gameplay_diagnostics_off)
if(OR2_GAMEPLAY_DIAGNOSTICS)
    add_executable(test_gameplay_wireframe tests/test_gameplay_wireframe.cpp)
    target_link_libraries(test_gameplay_wireframe PRIVATE outrun_native_runtime)
    add_test(NAME gameplay_wireframe_visibility COMMAND test_gameplay_wireframe)
endif()
add_executable(test_glare_target_ownership tests/test_glare_target_ownership.cpp)
target_link_libraries(test_glare_target_ownership PRIVATE outrun_native_runtime)
add_test(NAME glare_target_ownership COMMAND test_glare_target_ownership)
add_executable(test_background_pmt_discovery tests/test_background_pmt_discovery.cpp)
target_include_directories(test_background_pmt_discovery PRIVATE src)
target_compile_features(test_background_pmt_discovery PRIVATE cxx_std_17)
add_test(NAME background_pmt_discovery COMMAND test_background_pmt_discovery)
add_executable(test_dds_alpha_floor tests/test_dds_alpha_floor.cpp)
target_include_directories(test_dds_alpha_floor PRIVATE src)
target_compile_features(test_dds_alpha_floor PRIVATE cxx_std_17)
add_test(NAME dds_alpha_floor_exact COMMAND test_dds_alpha_floor)
add_executable(test_dds_alpha_provenance tests/test_dds_alpha_provenance.cpp)
target_include_directories(test_dds_alpha_provenance PRIVATE src)
target_compile_features(test_dds_alpha_provenance PRIVATE cxx_std_17)
target_link_libraries(test_dds_alpha_provenance PRIVATE ZLIB::ZLIB)
add_test(NAME dds_alpha_provenance COMMAND test_dds_alpha_provenance)
add_executable(test_pixel_block_cache tests/test_pixel_block_cache.cpp)
target_include_directories(test_pixel_block_cache PRIVATE src)
target_compile_features(test_pixel_block_cache PRIVATE cxx_std_17)
add_test(NAME pixel_block_cache_exact COMMAND test_pixel_block_cache)
add_executable(test_pixel_program tests/test_pixel_program.cpp)
target_link_libraries(test_pixel_program PRIVATE outrun_native_runtime)
add_test(NAME pixel_program_key_equivalence COMMAND test_pixel_program)
add_executable(test_performance_trials tests/test_performance_trials.cpp)
target_include_directories(test_performance_trials PRIVATE src)
add_test(NAME performance_trial_policies COMMAND test_performance_trials)
add_executable(test_asset_inflate_reuse tests/test_asset_inflate_reuse.cpp)
target_link_libraries(test_asset_inflate_reuse PRIVATE outrun_native_runtime)
add_test(NAME asset_inflate_reuse COMMAND test_asset_inflate_reuse)
set_tests_properties(asset_inflate_reuse PROPERTIES TIMEOUT 60)
if(WIN32)
  add_executable(test_fxaa_gpu tests/test_fxaa_gpu.cpp)
  target_include_directories(test_fxaa_gpu PRIVATE src)
  target_link_libraries(test_fxaa_gpu PRIVATE d3d11 d3dcompiler)
  add_test(NAME fxaa_gpu_equivalence COMMAND test_fxaa_gpu)
  set_tests_properties(fxaa_gpu_equivalence PROPERTIES TIMEOUT 60)
endif()
add_executable(test_ffp_alpha_test tests/test_ffp_alpha_test.cpp)
target_include_directories(test_ffp_alpha_test PRIVATE src)
target_compile_features(test_ffp_alpha_test PRIVATE cxx_std_17)
add_test(NAME ffp_alpha_endpoint_equivalence COMMAND test_ffp_alpha_test)
add_executable(test_ffp_dead_draw tests/test_ffp_dead_draw.cpp)
target_include_directories(test_ffp_dead_draw PRIVATE src)
target_compile_features(test_ffp_dead_draw PRIVATE cxx_std_17)
add_test(NAME ffp_zero_alpha_identity COMMAND test_ffp_dead_draw)

add_executable(test_pc_sky_alpha tests/test_pc_sky_alpha.cpp)
target_include_directories(test_pc_sky_alpha PRIVATE src)
target_compile_features(test_pc_sky_alpha PRIVATE cxx_std_17)
add_test(NAME sky_alpha_only_guard COMMAND test_pc_sky_alpha)
add_executable(test_switch_post_aa_lifecycle tests/test_switch_post_aa_lifecycle.cpp)
target_include_directories(test_switch_post_aa_lifecycle PRIVATE tests/support/post_aa_deko_mock)
target_compile_features(test_switch_post_aa_lifecycle PRIVATE cxx_std_17)
add_test(NAME switch_post_aa_lifecycle COMMAND test_switch_post_aa_lifecycle)
add_executable(test_switch_ffp_observed_up tests/test_switch_ffp_observed_up.cpp)
target_include_directories(test_switch_ffp_observed_up PRIVATE tests/support/surface_batch_deko_mock src)
target_compile_features(test_switch_ffp_observed_up PRIVATE cxx_std_17)
add_test(NAME switch_ffp_observed_up_owner COMMAND test_switch_ffp_observed_up)
add_executable(test_switch_pixel_uniform_usage tests/test_switch_pixel_uniform_usage.cpp src/system/sha256.cpp)
target_include_directories(test_switch_pixel_uniform_usage PRIVATE tests/support/surface_batch_deko_mock src)
target_compile_features(test_switch_pixel_uniform_usage PRIVATE cxx_std_17)
add_test(NAME switch_pixel_uniform_usage COMMAND test_switch_pixel_uniform_usage)
add_executable(test_render_light_native tests/test_render_light_native.cpp)
target_link_libraries(test_render_light_native PRIVATE outrun_native_runtime)
add_test(NAME render_light_native COMMAND test_render_light_native)
set_tests_properties(render_light_native PROPERTIES SKIP_RETURN_CODE 77)
add_executable(test_render_light_native_context tests/test_render_light_native_context.cpp)
target_link_libraries(test_render_light_native_context PRIVATE outrun_native_runtime)
add_test(NAME render_light_native_context COMMAND test_render_light_native_context "${OR2_PC_ASSET_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/static_material_queue.bin")
add_executable(test_render_light_scope tests/test_render_light_scope.cpp)
target_include_directories(test_render_light_scope PRIVATE src)
target_compile_features(test_render_light_scope PRIVATE cxx_std_17)
add_test(NAME render_light_native_scope COMMAND test_render_light_scope)
add_executable(test_switch_surface_batch_lifecycle tests/test_switch_surface_batch_lifecycle.cpp)
target_include_directories(test_switch_surface_batch_lifecycle PRIVATE src tests/support/surface_batch_deko_mock)
target_compile_features(test_switch_surface_batch_lifecycle PRIVATE cxx_std_17)
add_test(NAME switch_surface_batch_lifecycle COMMAND test_switch_surface_batch_lifecycle)
add_executable(test_switch_surface_batch_bounds tests/test_switch_surface_batch_bounds.cpp)
target_include_directories(test_switch_surface_batch_bounds PRIVATE src)
target_compile_features(test_switch_surface_batch_bounds PRIVATE cxx_std_17)
add_test(NAME switch_surface_batch_bounds COMMAND test_switch_surface_batch_bounds)
add_executable(test_switch_sampler_key tests/test_switch_sampler_key.cpp)
target_compile_features(test_switch_sampler_key PRIVATE cxx_std_17)
add_test(NAME switch_sampler_key COMMAND test_switch_sampler_key)
add_executable(test_switch_up_viewport tests/test_switch_up_viewport.cpp)
target_include_directories(test_switch_up_viewport PRIVATE switch/source)
target_compile_features(test_switch_up_viewport PRIVATE cxx_std_17)
add_test(NAME switch_up_viewport COMMAND test_switch_up_viewport)
add_executable(test_surface_batch_family tests/test_surface_batch_family.cpp)
target_include_directories(test_surface_batch_family PRIVATE src)
target_compile_features(test_surface_batch_family PRIVATE cxx_std_17)
add_test(NAME surface_batch_family COMMAND test_surface_batch_family)
add_executable(test_surface_strip_compact tests/test_surface_strip_compact.cpp)
target_include_directories(test_surface_strip_compact PRIVATE src)
target_compile_features(test_surface_strip_compact PRIVATE cxx_std_17)
add_test(NAME surface_strip_compact COMMAND test_surface_strip_compact)
add_executable(test_render_worker_disabled tests/test_render_worker_disabled.cpp src/platform/render_worker.cpp)
target_compile_features(test_render_worker_disabled PRIVATE cxx_std_17)
target_include_directories(test_render_worker_disabled PRIVATE src)
target_compile_definitions(test_render_worker_disabled PRIVATE OR2_RENDER_WORKER_DISABLED=1)
target_link_libraries(test_render_worker_disabled PRIVATE Threads::Threads)
add_test(NAME render_worker_disabled_contract COMMAND test_render_worker_disabled)
set_tests_properties(render_worker_disabled_contract PROPERTIES TIMEOUT 5)
add_executable(test_view_scale_cache tests/test_view_scale_cache.cpp)
target_include_directories(test_view_scale_cache PRIVATE src)
if(MSVC)
    target_compile_options(test_view_scale_cache PRIVATE /fp:strict)
else()
    target_compile_options(test_view_scale_cache PRIVATE -ffp-contract=off -fno-fast-math)
endif()
add_test(NAME view_scale_cache_exact COMMAND test_view_scale_cache)
add_executable(test_pc_shader_programs tests/test_pc_shader_programs.cpp)
target_link_libraries(test_pc_shader_programs PRIVATE outrun_native_runtime)
add_test(NAME pc_shader_programs COMMAND test_pc_shader_programs)
find_package(ZLIB)
if(ZLIB_FOUND)
  add_executable(pc_render_car tools/host/pc_render_car.cpp)
  target_link_libraries(pc_render_car PRIVATE outrun_native_runtime ZLIB::ZLIB)
  add_executable(pc_shader_census tools/host/pc_shader_census.cpp)
  target_link_libraries(pc_shader_census PRIVATE outrun_native_runtime ZLIB::ZLIB)
endif()
add_executable(test_frontend_vehicle_menu tests/test_frontend_vehicle_menu.cpp)
target_link_libraries(test_frontend_vehicle_menu PRIVATE outrun_native_runtime)
add_test(NAME frontend_vehicle_menu COMMAND test_frontend_vehicle_menu)
add_executable(test_frontend_vehicle_preview tests/test_frontend_vehicle_preview.cpp)
target_link_libraries(test_frontend_vehicle_preview PRIVATE outrun_native_runtime)
add_test(NAME frontend_vehicle_preview COMMAND test_frontend_vehicle_preview)
add_executable(test_frontend_vehicle_loader tests/test_frontend_vehicle_loader.cpp)
target_link_libraries(test_frontend_vehicle_loader PRIVATE outrun_native_runtime)
add_test(NAME frontend_vehicle_loader COMMAND test_frontend_vehicle_loader
  "${OR2_PC_EXECUTABLE}"
  "${OR2_PC_ASSET_ROOT}")
add_executable(test_music_load_queue tests/test_music_load_queue.cpp)
target_link_libraries(test_music_load_queue PRIVATE outrun_native_runtime)
add_test(NAME music_load_queue COMMAND test_music_load_queue)
set_tests_properties(music_load_queue PROPERTIES SKIP_RETURN_CODE 77)
add_executable(test_audio_thread_profile tests/test_audio_thread_profile.cpp)
target_link_libraries(test_audio_thread_profile PRIVATE outrun_native_runtime)
add_test(NAME audio_thread_profile COMMAND test_audio_thread_profile)

add_executable(test_menu_audio tests/test_menu_audio.cpp)
target_link_libraries(test_menu_audio PRIVATE outrun_native_runtime)
add_test(NAME menu_audio COMMAND test_menu_audio
  "${OR2_PC_ASSET_ROOT}/Sound/MENU.pak"
  "${OR2_PC_EXECUTABLE}")

add_executable(test_frontend_profiles tests/test_frontend_profiles.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_license_editor.cpp src/platform/frontend_license_chooser.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_sprites.cpp src/platform/frontend_ui_resources.cpp)
target_sources(outrun_native_runtime PRIVATE src/platform/frontend_text.cpp src/platform/frontend_license_widgets.cpp src/platform/frontend_keyboard.cpp src/platform/frontend_glyph_render.cpp src/platform/frontend_list.cpp src/platform/frontend_window.cpp src/platform/frontend_images.cpp)
add_executable(test_frontend_text tests/test_frontend_text.cpp)
target_link_libraries(test_frontend_text PRIVATE outrun_native_runtime)
add_test(NAME frontend_text COMMAND test_frontend_text)
add_test(NAME frontend_text_retail COMMAND test_frontend_text
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin
  "${OR2_PC_ASSET_ROOT}/Text/English_US.bin")
add_executable(test_native_network_text_cursor tests/test_native_network_text_cursor.cpp)
target_link_libraries(test_native_network_text_cursor PRIVATE outrun_native_runtime)
add_test(NAME native_network_text_cursor COMMAND test_native_network_text_cursor
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin)
add_executable(test_collision_prediction_release tests/test_collision_prediction_release.cpp)
target_link_libraries(test_collision_prediction_release PRIVATE outrun_native_runtime)
add_test(NAME collision_prediction_release COMMAND test_collision_prediction_release)
add_executable(test_record_reset_owner tests/test_record_reset_owner.cpp)
target_link_libraries(test_record_reset_owner PRIVATE outrun_native_runtime)
add_test(NAME record_reset_owner COMMAND test_record_reset_owner)
add_executable(test_record_reset_views tests/test_record_reset_views.cpp)
target_link_libraries(test_record_reset_views PRIVATE outrun_native_runtime)
add_test(NAME record_reset_views COMMAND test_record_reset_views)
add_executable(test_inline_record_owner tests/test_inline_record_owner.cpp)
target_link_libraries(test_inline_record_owner PRIVATE outrun_native_runtime)
add_test(NAME inline_record_owner COMMAND test_inline_record_owner)
add_executable(test_end_inline_record_load tests/test_end_inline_record_load.cpp)
target_link_libraries(test_end_inline_record_load PRIVATE outrun_native_runtime)
add_test(NAME end_inline_record_load COMMAND test_end_inline_record_load)
add_executable(test_sp_record_copy tests/test_sp_record_copy.cpp)
target_link_libraries(test_sp_record_copy PRIVATE outrun_native_runtime)
add_test(NAME sp_record_copy COMMAND test_sp_record_copy)
add_executable(test_mode33_ranking_row tests/test_mode33_ranking_row.cpp)
target_link_libraries(test_mode33_ranking_row PRIVATE outrun_native_runtime)
add_test(NAME mode33_ranking_row COMMAND test_mode33_ranking_row)
add_executable(test_end_area_owner_route tests/test_end_area_owner_route.cpp)
target_link_libraries(test_end_area_owner_route PRIVATE outrun_native_runtime)
add_test(NAME end_area_owner_route COMMAND test_end_area_owner_route)
add_executable(test_end_owner_queries tests/test_end_owner_queries.cpp)
target_link_libraries(test_end_owner_queries PRIVATE outrun_native_runtime)
add_test(NAME end_owner_queries COMMAND test_end_owner_queries)
add_executable(test_end_requests_bridge tests/test_end_requests_bridge.cpp)
target_link_libraries(test_end_requests_bridge PRIVATE outrun_native_runtime)
add_test(NAME end_requests_bridge COMMAND test_end_requests_bridge)
add_executable(test_goal_counter_owner tests/test_goal_counter_owner.cpp)
target_link_libraries(test_goal_counter_owner PRIVATE outrun_native_runtime)
add_test(NAME goal_counter_owner COMMAND test_goal_counter_owner)
add_executable(test_bulk_matrix_store tests/test_bulk_matrix_store.cpp)
target_link_libraries(test_bulk_matrix_store PRIVATE outrun_native_runtime)
add_test(NAME bulk_matrix_store_bridge COMMAND test_bulk_matrix_store)
add_executable(test_native_network_cold_sound tests/test_native_network_cold_sound.cpp)
target_link_libraries(test_native_network_cold_sound PRIVATE outrun_native_runtime)
add_test(NAME native_network_cold_sound COMMAND test_native_network_cold_sound)
add_executable(test_frontend_license_widgets tests/test_frontend_license_widgets.cpp)
add_executable(test_frontend_list tests/test_frontend_list.cpp)
target_link_libraries(test_frontend_list PRIVATE outrun_native_runtime)
add_test(NAME frontend_original_list COMMAND test_frontend_list
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin)
target_link_libraries(test_frontend_license_widgets PRIVATE outrun_native_runtime)
add_test(NAME frontend_license_live_widgets COMMAND test_frontend_license_widgets
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin
  "${OR2_PC_ASSET_ROOT}/Text/English_US.bin"
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_shared_ui.bin)
add_executable(test_frontend_keyboard tests/test_frontend_keyboard.cpp)
target_link_libraries(test_frontend_keyboard PRIVATE outrun_native_runtime)
add_test(NAME frontend_keyboard COMMAND test_frontend_keyboard
  ${OR2_GENERATED_ASSET_ROOT}/or2_shared_ui.bin)
add_executable(test_frontend_sprites tests/test_frontend_sprites.cpp)
target_link_libraries(test_frontend_sprites PRIVATE outrun_native_runtime)
add_test(NAME frontend_sprite_lifecycle COMMAND test_frontend_sprites)
add_test(NAME frontend_sprite_retail COMMAND test_frontend_sprites
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin)
add_executable(test_frontend_license_editor tests/test_frontend_license_editor.cpp)
target_link_libraries(test_frontend_license_editor PRIVATE outrun_native_runtime)
add_test(NAME frontend_license_editor COMMAND test_frontend_license_editor)
target_link_libraries(test_frontend_profiles PRIVATE outrun_native_runtime)
add_test(NAME frontend_profiles COMMAND test_frontend_profiles)

if(NOT MSVC)
  add_executable(test_switch_audio tests/test_switch_audio.cpp switch/source/switch_audio.cpp)
  target_link_libraries(test_switch_audio PRIVATE outrun_native_runtime)
  target_compile_definitions(test_switch_audio PRIVATE OR2_AUDIO_DEVICE_TEST)
  target_include_directories(test_switch_audio PRIVATE tests/support/audio_stub switch/source)
  target_compile_features(test_switch_audio PRIVATE cxx_std_17)
  add_test(NAME switch_audio_queue COMMAND test_switch_audio
    "${OR2_PC_ASSET_ROOT}/Sound/MENU.pak")
endif()

option(OR2_TEST_RETAIL_MOVIE "Validate the title decoder against the owned PC Bink" OFF)
set(OR2_RETAIL_TITLE "" CACHE FILEPATH "Owned MV/TitleScreen.bik for decoder tests")
if(OR2_TEST_RETAIL_MOVIE)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libswscale libswresample libavutil)
  add_executable(test_title_movie tests/test_title_movie.cpp src/system/title_movie.cpp)
  target_compile_definitions(test_title_movie PRIVATE OUTRUN_WITH_FFMPEG)
  target_include_directories(test_title_movie PRIVATE src)
  target_compile_features(test_title_movie PRIVATE cxx_std_17)
  target_link_libraries(test_title_movie PRIVATE PkgConfig::FFMPEG)
  add_test(NAME retail_title_movie COMMAND test_title_movie "${OR2_RETAIL_TITLE}")
endif()
add_executable(test_frontend_stack tests/test_frontend_stack.cpp)
target_link_libraries(test_frontend_stack PRIVATE outrun_native_runtime)
add_test(NAME frontend_stack_lifecycle COMMAND test_frontend_stack)
add_executable(test_title_owner tests/test_title_owner.cpp)
target_link_libraries(test_title_owner PRIVATE outrun_native_runtime)
add_test(NAME original_title_owner_boundaries COMMAND test_title_owner)
add_executable(test_login_protect tests/test_login_protect.cpp)
target_link_libraries(test_login_protect PRIVATE outrun_native_runtime)
add_test(NAME login_protect COMMAND test_login_protect)
add_executable(test_online_extras tests/test_online_extras.cpp)
target_link_libraries(test_online_extras PRIVATE outrun_native_runtime)
add_test(NAME online_extras COMMAND test_online_extras)
add_executable(test_network_tcp tests/test_network_tcp.cpp)
target_link_libraries(test_network_tcp PRIVATE outrun_native_runtime)
add_test(NAME network_tcp COMMAND test_network_tcp)
add_executable(test_enhancements tests/test_enhancements.cpp)
target_link_libraries(test_enhancements PRIVATE outrun_native_runtime)
add_test(NAME enhancements_menu COMMAND test_enhancements)
if(OR2_ENHANCEMENTS)
  add_executable(test_language tests/test_language.cpp)
  target_link_libraries(test_language PRIVATE outrun_native_runtime)
  add_test(NAME language_default COMMAND test_language)
endif()
add_executable(test_sprite_prefetch_shutdown tests/test_sprite_prefetch_shutdown.cpp)
target_link_libraries(test_sprite_prefetch_shutdown PRIVATE outrun_native_runtime)
add_test(NAME sprite_prefetch_shutdown COMMAND test_sprite_prefetch_shutdown)
set_tests_properties(sprite_prefetch_shutdown PROPERTIES TIMEOUT 10)
add_executable(test_mesh_preview_pack tests/test_mesh_preview_pack.cpp)
target_link_libraries(test_mesh_preview_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_mesh_preview_pack COMMAND test_mesh_preview_pack)
add_executable(test_loader_asset_pack tests/test_loader_asset_pack.cpp)
target_link_libraries(test_loader_asset_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_loader_asset_pack COMMAND test_loader_asset_pack)
add_executable(test_frontend_preview_pack tests/test_frontend_preview_pack.cpp)
target_link_libraries(test_frontend_preview_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_frontend_preview_pack COMMAND test_frontend_preview_pack)
add_test(NAME switch_start_loading_pack COMMAND test_frontend_preview_pack
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_start_loading_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_game_ui.bin)
add_executable(test_game_ui_pack tests/test_game_ui_pack.cpp)
target_link_libraries(test_game_ui_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_game_ui_pack COMMAND test_game_ui_pack)
add_executable(test_vehicle_visual tests/test_vehicle_visual.cpp)
target_link_libraries(test_vehicle_visual PRIVATE outrun_native_runtime)
add_test(NAME switch_vehicle_visual_transform COMMAND test_vehicle_visual)
add_executable(test_pc_vehicle_control tests/test_pc_vehicle_control.cpp)
target_link_libraries(test_pc_vehicle_control PRIVATE outrun_native_runtime)
add_test(NAME switch_pc_vehicle_control_bridge COMMAND test_pc_vehicle_control)
add_executable(test_driving_data_pack tests/test_driving_data_pack.cpp)
target_link_libraries(test_driving_data_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_driving_data_pack COMMAND test_driving_data_pack)
add_executable(test_course_asset_pack tests/test_course_asset_pack.cpp)
target_link_libraries(test_course_asset_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_course_asset_pack COMMAND test_course_asset_pack)
add_executable(test_race_asset_pack tests/test_race_asset_pack.cpp)
target_link_libraries(test_race_asset_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_race_asset_pack COMMAND test_race_asset_pack)
add_executable(test_frontend_progress tests/test_frontend_progress.cpp)
target_link_libraries(test_frontend_progress PRIVATE outrun_native_runtime)
add_test(NAME frontend_progress COMMAND test_frontend_progress)
add_test(NAME owned_frontend_progress COMMAND test_frontend_progress
  "${OR2_PC_ASSET_ROOT}")
add_executable(test_world_source_pack tests/test_world_source_pack.cpp)
target_link_libraries(test_world_source_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_world_source_pack COMMAND test_world_source_pack)
add_executable(test_course_collision_pack tests/test_course_collision_pack.cpp)
target_link_libraries(test_course_collision_pack PRIVATE outrun_native_runtime)
add_test(NAME switch_course_collision_pack COMMAND test_course_collision_pack)
add_executable(test_vehicle_road_contact tests/test_vehicle_road_contact.cpp)
target_link_libraries(test_vehicle_road_contact PRIVATE outrun_native_runtime)
add_test(NAME switch_vehicle_road_contact COMMAND test_vehicle_road_contact)
add_executable(test_vehicle_pose_filter tests/test_vehicle_pose_filter.cpp)
target_link_libraries(test_vehicle_pose_filter PRIVATE outrun_native_runtime)
add_test(NAME switch_vehicle_pose_filter COMMAND test_vehicle_pose_filter)

# r096: compile and execute the __SWITCH__ branch against a tiny libnx API stub.
# This is a syntax/API-shape gate only; a real NRO still requires devkitA64/libnx.
add_executable(test_switch_platform_stub tests/test_switch_platform_stub.cpp src/platform/runtime_platform.cpp switch/source/switch_clock.cpp)
target_compile_definitions(test_switch_platform_stub PRIVATE __SWITCH__)
target_include_directories(test_switch_platform_stub PRIVATE src switch/source tests/support/switch_stub)
target_compile_features(test_switch_platform_stub PRIVATE cxx_std_17)
if(MSVC)
  target_compile_options(test_switch_platform_stub PRIVATE /W4)
else()
  target_compile_options(test_switch_platform_stub PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME switch_platform_compile_contract COMMAND test_switch_platform_stub)

# r097-r098: compile the real libnx entry source under the same API-shaped stub.
# The first target catches entry-source API drift.  The second target links the
# exact native runtime implementation used by the NRO against the stub so that
# missing symbols/source-list mistakes are caught before a real devkitA64 build.
# The Switch entry checks and host_nro use libnx BSD sockets, POSIX headers and the Linux
# system Vorbis: Linux host only (the Windows port has its own entry and tests).
if(NOT WIN32)
add_library(test_switch_entry_compile OBJECT switch/source/main.cpp)
target_compile_definitions(test_switch_entry_compile PRIVATE __SWITCH__)
target_include_directories(test_switch_entry_compile PRIVATE src tests/support/switch_stub)
target_compile_features(test_switch_entry_compile PRIVATE cxx_std_17)
if(MSVC)
  target_compile_options(test_switch_entry_compile PRIVATE /W4)
else()
  target_compile_options(test_switch_entry_compile PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(test_switch_entry_link
  src/platform/frontend_categories.cpp
  src/platform/frontend_missions.cpp
  src/platform/frontend_requests.cpp
  src/platform/frontend_vehicle_loader.cpp
  src/platform/frontend_carousel.cpp
  src/platform/frontend_vehicle_menu.cpp
  src/platform/frontend_vehicle_preview.cpp
  src/platform/vehicle_creation_queue.cpp
  src/platform/vehicle_constructor.cpp
  src/platform/vehicle_body_init.cpp
  src/platform/vehicle_preview_event.cpp
  src/platform/vehicle_preview_init.cpp
  src/platform/embedded_camera_data.cpp
  src/platform/camera_render_binding.cpp
  src/platform/vehicle_model_draw.cpp
  src/platform/embedded_vehicle_draw_data.cpp
  src/platform/pc_render_queue.cpp
  src/platform/pc_vertex_shader_setup.cpp
  src/platform/pc_pmt_loader.cpp
  src/platform/embedded_shader_data.cpp
  src/platform/pc_pixel_program.cpp src/platform/pc_render_flush.cpp
  src/platform/pc_prepared_recipe.cpp src/platform/pc_prepared_recipe_factory.cpp src/platform/pc_flat_node_preparation.cpp src/platform/pc_static_material_control.cpp src/platform/pc_identity_world_visibility.cpp src/platform/pc_render_light_native.cpp
  src/platform/render_worker.cpp
  src/platform/pc_scene_display.cpp
  src/platform/pc_vehicle_display.cpp
  src/platform/pc_frame_render.cpp src/platform/pc_glare.cpp src/platform/pc_car_reflection.cpp
  src/platform/pc_scene_environment.cpp
  src/platform/pc_scene_renderer.cpp src/platform/pc_scene_select_car.cpp
  src/platform/pc_headlight_pool.cpp
  src/platform/pc_shadow_volume.cpp
  src/platform/pc_shader_programs.cpp
  src/platform/pc_shader_programs_generated.cpp
  src/platform/pc_dds.cpp src/render/texture_decode.cpp src/render/pmt_texture_source.cpp src/render/native_mesh_source.cpp
  src/platform/pc_file_texture.cpp src/platform/pc_soft_d3d9.cpp
  src/platform/frontend_fixed_choice.cpp
  src/platform/frontend_network_menus.cpp
  src/platform/frontend_record_manager.cpp
  src/platform/menu_audio.cpp
  src/platform/music_stream.cpp
  src/platform/music_load_queue.cpp
  src/platform/pc_sound.cpp
  src/platform/frontend_text.cpp src/platform/frontend_glyph_render.cpp src/platform/frontend_images.cpp
  switch/source/main.cpp switch/source/switch_clock.cpp switch/source/switch_network.cpp switch/source/switch_async_log.cpp
  switch/source/switch_audio.cpp
  switch/source/switch_renderer.cpp
  src/platform/native_runtime.cpp
  src/platform/xbox_course_slot.cpp
  src/platform/native_car_select.cpp
  src/platform/frontend_transmission.cpp
  src/platform/frontend_music.cpp
  src/platform/frontend_rankings.cpp src/platform/frontend_showroom.cpp
  src/platform/mission_manager.cpp src/platform/race_hud.cpp src/platform/race_hud_navi.cpp src/platform/race_events.cpp src/platform/race_manager.cpp src/platform/race_sound.cpp src/platform/race_player_car.cpp src/platform/race_input.cpp
  src/platform/racer_setup.cpp
  src/platform/scene_owner_49ba80.cpp
  src/platform/pc_address_view.cpp
  src/platform/embedded_exe_ranges.cpp
  src/platform/runtime_platform.cpp src/system/system_clock.cpp
  src/platform/mesh_preview_pack.cpp
  src/platform/loader_asset_pack.cpp
  src/platform/retail_asset_store.cpp src/platform/retail_gpu_cache.cpp src/system/files.cpp
  src/platform/exe_packs.cpp src/system/exe_image.cpp ${OR2_PECOMPACT_SOURCE} src/system/sha256.cpp src/system/setup_screen.cpp src/system/files.cpp
  src/platform/frontend_preview_pack.cpp
  src/platform/game_ui_pack.cpp
  src/platform/course_asset_pack.cpp
  src/platform/stage17_asset_pack.cpp
  src/platform/race_asset_pack.cpp
  src/platform/world_source_pack.cpp src/platform/course_environment_runtime.cpp
  src/platform/course_collision_pack.cpp src/platform/pc_coli0200.cpp src/platform/course_world_runtime.cpp
  src/platform/driving_data_pack.cpp
  src/platform/vehicle_visual.cpp
  src/platform/vehicle_road_contact.cpp
  src/platform/vehicle_pose_filter.cpp
  src/platform/pc_vehicle_control.cpp
  src/platform/title_owner.cpp src/platform/frontend_welcome.cpp src/platform/frontend_stack.cpp src/platform/frontend_profiles.cpp src/enhancements/login_protect.cpp src/system/title_movie.cpp src/platform/frontend_sprites.cpp src/platform/frontend_ui_resources.cpp)
target_compile_definitions(test_switch_entry_link PRIVATE __SWITCH__ OUTRUN_SWITCH_STUB)
target_sources(test_switch_entry_link PRIVATE src/platform/race_end_modes.cpp src/platform/arcade_attract.cpp src/platform/sp_rankings.cpp src/platform/race_traffic.cpp src/platform/race_traffic_runtime.cpp src/platform/race_requests.cpp src/platform/race_goal_camera.cpp src/platform/race_end_runtime.cpp src/platform/records_owner_reset.cpp src/platform/race_ghosts.cpp src/platform/race_records.cpp src/platform/race_name_entry.cpp src/platform/race_autoscene.cpp src/platform/race_ending.cpp
    src/platform/race_ending_services.cpp src/platform/race_ghost_car.cpp src/platform/race_ghosts_runtime.cpp src/platform/race_area.cpp src/platform/race_sky.cpp src/platform/race_area_data.cpp src/platform/race_area_runtime.cpp src/platform/race_area_services.cpp src/platform/pc_sprite_2d.cpp src/platform/sprite_2d_runtime.cpp src/platform/race_hud_runtime.cpp) # race AREA/SKY runtime
target_sources(test_switch_entry_link PRIVATE src/platform/native_race_effects.cpp src/platform/race_scene_effects.cpp src/platform/race_particles.cpp src/platform/race_particles_data.cpp src/platform/race_particles_init.cpp src/platform/race_particles_cars.cpp src/platform/race_particles_effects.cpp src/platform/race_particles_draw.cpp) # scn-efc
target_sources(test_switch_entry_link PRIVATE src/platform/race_manager_runtime.cpp) # race manager (event 359) binding
target_sources(test_switch_entry_link PRIVATE src/platform/frontend_title_widgets.cpp src/platform/frontend_list.cpp src/platform/frontend_window.cpp)
target_sources(test_switch_entry_link PRIVATE src/enhancements/video.cpp src/enhancements/settings_rows.cpp src/enhancements/menu_runtime.cpp src/enhancements/gpu_backend.cpp src/enhancements/frame_rate.cpp src/enhancements/hud_widescreen.cpp src/enhancements/performance_overlay.cpp src/enhancements/gameplay_debug_overlay.cpp src/enhancements/language.cpp src/enhancements/boot_logos.cpp src/enhancements/tweaks.cpp src/enhancements/vibration.cpp src/enhancements/vibration_calc.cpp src/enhancements/hud_toggle.cpp src/enhancements/cd_switcher.cpp src/enhancements/button_icons.cpp src/enhancements/enhancements_menu.cpp src/enhancements/view_editor.cpp src/enhancements/pad_layout.cpp src/enhancements/ui_text.cpp src/enhancements/node_lists.cpp src/enhancements/draw_distance.cpp src/enhancements/sky_glow.cpp src/enhancements/texture_packs.cpp src/enhancements/pack_download.cpp src/enhancements/pack_http_client.cpp src/enhancements/arcade_models.cpp src/enhancements/xbox_stages.cpp src/enhancements/music_wav.cpp src/enhancements/music_flac.cpp src/enhancements/online_extras.cpp switch/source/enhancements_switch.cpp)
# race robots ROB01/ROB03
target_sources(test_switch_entry_link PRIVATE src/platform/race_robots.cpp src/platform/race_robots_data.cpp src/platform/race_robots_runtime.cpp src/platform/race_translated.cpp src/platform/race_modes.cpp src/platform/race_course_passes.cpp src/platform/race_variant_owners.cpp src/platform/pc_input_devices.cpp src/platform/pc_network.cpp src/runtime/game_host.cpp src/platform/pc_network_tr.cpp src/platform/frontend_lists_tr.cpp src/platform/race_network_cars_tr.cpp src/platform/requests_tr.cpp src/platform/bulk_tr.cpp src/platform/bulk_fallback.cpp src/platform/bulk_native.cpp src/system/network_bsd.cpp src/platform/translated_crt.cpp src/platform/race_sound_runtime.cpp src/platform/rob_motion_tables.cpp src/platform/rob_motion.cpp src/platform/object_db.cpp src/platform/rob_disp.cpp src/platform/rob_disp_data.cpp src/platform/rob_osage.cpp src/platform/rob_motion_engine.cpp src/platform/rob_flag.cpp src/platform/pc_shadow_volume.cpp)
target_sources(test_switch_entry_link PRIVATE src/platform/frontend_license_owners.cpp
  src/platform/frontend_license_widgets.cpp src/platform/frontend_license_chooser.cpp
  src/platform/frontend_license_editor.cpp src/platform/frontend_keyboard.cpp src/platform/frontend_text.cpp)
target_include_directories(test_switch_entry_link PRIVATE src tests/support/switch_stub)
target_compile_features(test_switch_entry_link PRIVATE cxx_std_17)
target_link_libraries(test_switch_entry_link PRIVATE outrun_driving outrun_pc_pmt ZLIB::ZLIB outrun_fsr)
if(MSVC)
  target_compile_options(test_switch_entry_link PRIVATE /W4 /fp:strict)
else()
  target_compile_options(test_switch_entry_link PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math -fno-rtti)
endif()
# Host run of the real switch/source/main.cpp with a scripted controller
# (tests/support/switch_host/switch.h). Not a ctest: it needs the retail tree.
get_target_property(OR2_ENTRY_SOURCES test_switch_entry_link SOURCES)
add_executable(host_nro ${OR2_ENTRY_SOURCES})
target_sources(host_nro PRIVATE src/platform/render_capture.cpp)   # request_render_capture (switch main/renderer)
target_compile_definitions(host_nro PRIVATE __SWITCH__ OUTRUN_SWITCH_STUB OR2_HOST_NRO)
target_include_directories(host_nro PRIVATE src tests/support/switch_host)
target_compile_features(host_nro PRIVATE cxx_std_17)
target_link_libraries(host_nro PRIVATE outrun_driving outrun_pc_pmt ZLIB::ZLIB outrun_fsr)
# Host check only: a translated reference module (netref_functions, tools/x86tr output) for the
# OR2_NET_DIFFTEST functions no shipped set translates. Empty by default; never in a release.
set(OR2_NETDIFF_REFERENCE "" CACHE FILEPATH "Extra translated reference module for OR2_NET_DIFFTEST")
if(OR2_NETDIFF_REFERENCE)
  target_sources(host_nro PRIVATE ${OR2_NETDIFF_REFERENCE})
endif()
if(OR2_HOST_VORBIS)
  target_include_directories(host_nro PRIVATE ${CMAKE_BINARY_DIR}/vorbis_include)
  target_compile_definitions(host_nro PRIVATE OR2_HAVE_VORBIS=1)
  target_link_libraries(host_nro PRIVATE /usr/lib/x86_64-linux-gnu/libvorbisfile.so.3 /usr/lib/x86_64-linux-gnu/libvorbis.so.0 /usr/lib/x86_64-linux-gnu/libogg.so.0)
endif()
add_test(NAME host_nro_menu_to_game COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/host_nro_menu_to_game.sh
  $<TARGET_FILE:host_nro> "${OR2_PC_ASSET_ROOT}")
set_tests_properties(host_nro_menu_to_game PROPERTIES LABELS "integration;retail" TIMEOUT 1800)
# Without OR2_EXE: first-launch preparation and cache only, against the OR2_EXE run (needs OR2_EXE).
add_test(NAME host_nro_cache_only COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/host_nro_cache_only.sh
  $<TARGET_FILE:host_nro> "${OR2_PC_ASSET_ROOT}")
set_tests_properties(host_nro_cache_only PROPERTIES LABELS "integration;retail" TIMEOUT 1800)
endif()   # NOT WIN32 (Switch entry checks, host_nro)
add_executable(test_switch_renderer_r122
  tests/test_switch_renderer_r122.cpp
  switch/source/switch_renderer.cpp)
target_compile_definitions(test_switch_renderer_r122 PRIVATE OUTRUN_SWITCH_STUB)
target_include_directories(test_switch_renderer_r122 PRIVATE src switch/source)
target_compile_features(test_switch_renderer_r122 PRIVATE cxx_std_17)
target_link_libraries(test_switch_renderer_r122 PRIVATE outrun_native_runtime)
add_test(NAME switch_renderer_start_loading COMMAND test_switch_renderer_r122
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_start_loading_preview.bin)
if(MSVC)
  target_compile_options(test_switch_renderer_r122 PRIVATE /W4 /fp:strict)
else()
  target_compile_options(test_switch_renderer_r122 PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math -fno-rtti)
endif()

# OFF by default: runs whitelist-selected original x86 arithmetic, not the game.
# Invoke via tools/run_pc_oracle.py, which enforces the EXE SHA256 beforehand.
option(OR2_BUILD_PC_ORACLE "Build Linux x86-64 original-code differential runner" OFF)
if(OR2_BUILD_PC_ORACLE)
  if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    message(FATAL_ERROR "PC oracle requires Linux x86-64 compatibility-mode support")
  endif()
  enable_language(ASM)
  add_executable(compare_pc tools/oracle/compare_pc.cpp tools/oracle/compat32.S src/platform/title_owner.cpp src/platform/frontend_welcome.cpp src/platform/frontend_stack.cpp src/platform/frontend_profiles.cpp src/enhancements/login_protect.cpp src/platform/frontend_license_editor.cpp)
  target_link_libraries(compare_pc PRIVATE outrun_driving outrun_fsr)
  target_sources(compare_pc PRIVATE tools/oracle/runtime_chain_adapter.cpp)

  target_sources(compare_pc PRIVATE src/platform/frontend_sprites.cpp src/platform/frontend_ui_resources.cpp src/platform/game_ui_pack.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_fixed_choice.cpp src/platform/frontend_network_menus.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_record_manager.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_categories.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_missions.cpp src/platform/frontend_requests.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_vehicle_loader.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_carousel.cpp)
  target_sources(compare_pc PRIVATE src/platform/race_end_modes.cpp src/platform/arcade_attract.cpp src/platform/sp_rankings.cpp src/platform/race_traffic.cpp src/platform/race_goal_camera.cpp src/platform/race_ghosts.cpp src/platform/race_records.cpp src/platform/race_name_entry.cpp src/platform/race_autoscene.cpp src/platform/race_ending.cpp
    src/platform/race_ending_services.cpp src/platform/race_ghost_car.cpp src/platform/race_area.cpp src/platform/race_sky.cpp src/platform/race_area_data.cpp src/platform/race_area_services.cpp src/platform/pc_sprite_2d.cpp)
  target_sources(compare_pc PRIVATE src/platform/race_scene_effects.cpp src/platform/race_particles.cpp src/platform/race_particles_data.cpp src/platform/race_particles_init.cpp src/platform/race_particles_cars.cpp src/platform/race_particles_effects.cpp src/platform/race_particles_draw.cpp)   # scn-efc
  target_sources(compare_pc PRIVATE src/platform/race_robots.cpp src/platform/race_robots_data.cpp src/platform/race_translated.cpp src/platform/race_modes.cpp src/platform/rob_motion_tables.cpp src/platform/rob_motion.cpp src/platform/object_db.cpp src/platform/rob_disp.cpp src/platform/rob_disp_data.cpp src/platform/rob_osage.cpp src/platform/rob_motion_engine.cpp src/platform/rob_flag.cpp src/platform/pc_shadow_volume.cpp)  # race robots (ROB01/ROB03)
  target_sources(compare_pc PRIVATE src/platform/frontend_vehicle_menu.cpp src/platform/frontend_transmission.cpp src/platform/frontend_music.cpp src/platform/frontend_rankings.cpp src/platform/frontend_showroom.cpp src/platform/mission_manager.cpp src/platform/race_hud.cpp src/platform/race_hud_navi.cpp src/platform/race_events.cpp src/platform/race_manager.cpp src/platform/race_sound.cpp src/platform/race_input.cpp src/platform/racer_setup.cpp src/platform/scene_owner_49ba80.cpp src/platform/pc_address_view.cpp src/platform/embedded_exe_ranges.cpp src/platform/exe_packs.cpp src/system/setup_screen.cpp src/system/files.cpp src/platform/course_asset_pack.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_vehicle_preview.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_creation_queue.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_constructor.cpp src/platform/driving_data_pack.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_body_init.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_preview_event.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_preview_init.cpp)
  target_sources(compare_pc PRIVATE src/platform/embedded_camera_data.cpp)
  target_sources(compare_pc PRIVATE src/platform/pc_prepared_recipe.cpp src/platform/pc_prepared_recipe_factory.cpp src/platform/pc_flat_node_preparation.cpp src/platform/pc_static_material_control.cpp src/platform/pc_identity_world_visibility.cpp src/platform/pc_render_light_native.cpp)
  target_sources(compare_pc PRIVATE src/platform/vehicle_model_draw.cpp src/platform/embedded_vehicle_draw_data.cpp src/platform/pc_render_queue.cpp src/platform/pc_vertex_shader_setup.cpp src/platform/pc_pmt_loader.cpp src/platform/embedded_shader_data.cpp src/platform/pc_pixel_program.cpp src/platform/pc_render_flush.cpp src/platform/render_worker.cpp src/platform/pc_scene_display.cpp src/platform/pc_vehicle_display.cpp src/platform/pc_frame_render.cpp src/platform/pc_glare.cpp src/platform/pc_car_reflection.cpp src/platform/pc_scene_environment.cpp src/platform/pc_scene_renderer.cpp src/platform/pc_scene_select_car.cpp src/platform/pc_headlight_pool.cpp src/platform/pc_shader_programs.cpp src/platform/pc_shader_programs_generated.cpp src/platform/pc_dds.cpp src/render/texture_decode.cpp src/render/pmt_texture_source.cpp src/render/native_mesh_source.cpp src/platform/pc_file_texture.cpp src/platform/pc_soft_d3d9.cpp)
  target_link_libraries(compare_pc PRIVATE ZLIB::ZLIB)
  target_sources(compare_pc PRIVATE src/platform/race_asset_pack.cpp)
  target_sources(compare_pc PRIVATE src/platform/retail_asset_store.cpp src/platform/retail_gpu_cache.cpp)
  # pc_scene_renderer 44A890: START's environment records and the collision course (2026-10-10)
  target_sources(compare_pc PRIVATE src/platform/course_environment_runtime.cpp src/platform/course_world_runtime.cpp src/platform/course_collision_pack.cpp src/platform/pc_coli0200.cpp)
  target_sources(compare_pc PRIVATE src/platform/frontend_title_widgets.cpp)
  target_sources(compare_pc PRIVATE src/enhancements/video.cpp src/enhancements/settings_rows.cpp src/enhancements/menu_runtime.cpp src/enhancements/frame_rate.cpp src/enhancements/hud_widescreen.cpp src/enhancements/performance_overlay.cpp src/enhancements/gameplay_debug_overlay.cpp src/enhancements/language.cpp src/enhancements/tweaks.cpp src/enhancements/vibration.cpp src/enhancements/vibration_calc.cpp src/enhancements/hud_toggle.cpp src/enhancements/cd_switcher.cpp src/enhancements/button_icons.cpp src/enhancements/enhancements_menu.cpp src/enhancements/view_editor.cpp src/enhancements/pad_layout.cpp src/enhancements/ui_text.cpp src/enhancements/node_lists.cpp src/enhancements/draw_distance.cpp src/enhancements/sky_glow.cpp src/enhancements/texture_packs.cpp src/enhancements/pack_download.cpp src/enhancements/pack_http_client.cpp src/enhancements/arcade_models.cpp src/enhancements/xbox_stages.cpp src/enhancements/music_wav.cpp src/enhancements/music_flac.cpp src/enhancements/online_extras.cpp)   # Settings enhancement rows: absent without a registered backend
  target_sources(compare_pc PRIVATE src/platform/frontend_text.cpp src/platform/frontend_license_widgets.cpp src/platform/frontend_keyboard.cpp src/platform/frontend_glyph_render.cpp src/platform/frontend_license_chooser.cpp src/platform/frontend_list.cpp src/platform/frontend_window.cpp src/platform/frontend_images.cpp)
  # compare_pc is a very large diagnostic dispatcher.  Keep its orchestration at
  # light optimization without inlining so GCC/Clang do not spend excessive time optimizing code that
  # is not part of the reconstructed runtime.  outrun_driving remains Release.
  target_compile_options(compare_pc PRIVATE -O1 -fno-inline-functions -Wall -Wextra -ffp-contract=off -fno-fast-math -fno-pie)
  target_link_options(compare_pc PRIVATE -no-pie -Wl,-Ttext-segment=0x20000000)
  target_link_libraries(compare_pc PRIVATE outrun_native_runtime)
  # Integrated probes use production objects, not duplicate source copies
  # compiled with the oracle's different definitions. Keep oracle-only files.
  set(_or2_oracle_shared_sources)
  foreach(_or2_shared outrun_native_runtime outrun_driving outrun_pc_pmt outrun_fsr)
    if(TARGET ${_or2_shared})
      get_target_property(_or2_shared_sources ${_or2_shared} SOURCES)
      if(_or2_shared_sources)
        foreach(_or2_source IN LISTS _or2_shared_sources)
          get_filename_component(_or2_absolute "${_or2_source}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
          list(APPEND _or2_oracle_shared_sources "${_or2_absolute}")
        endforeach()
      endif()
    endif()
  endforeach()
  get_target_property(_or2_oracle_sources compare_pc SOURCES)
  set(_or2_oracle_unique_sources)
  foreach(_or2_source IN LISTS _or2_oracle_sources)
    get_filename_component(_or2_absolute "${_or2_source}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT _or2_absolute IN_LIST _or2_oracle_shared_sources)
      list(APPEND _or2_oracle_unique_sources "${_or2_source}")
    endif()
  endforeach()
  set_property(TARGET compare_pc PROPERTY SOURCES ${_or2_oracle_unique_sources})
endif()

# r005 replay runs only our C++, and needs neither the game EXE nor torque tables.
add_executable(replay_wheels tools/oracle/replay_wheels.cpp)
target_link_libraries(replay_wheels PRIVATE outrun_driving)
add_executable(test_wheel_dynamics tests/test_wheel_dynamics.cpp)
target_link_libraries(test_wheel_dynamics PRIVATE outrun_driving)
add_test(NAME wheel_dynamics COMMAND test_wheel_dynamics)

add_executable(test_steering tests/test_steering.cpp)
target_link_libraries(test_steering PRIVATE outrun_driving)
add_test(NAME steering_resistance COMMAND test_steering)
add_executable(test_driving_r007 tests/test_driving_r007.cpp)
target_link_libraries(test_driving_r007 PRIVATE outrun_driving)
add_test(NAME r007_driving_primitives COMMAND test_driving_r007)
set(OR2_WHEEL_FIXTURE "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/wheels-r005.bin")
if(EXISTS "${OR2_WHEEL_FIXTURE}")
  add_test(NAME original_x86_wheel_snapshots COMMAND replay_wheels "${OR2_WHEEL_FIXTURE}")
  add_test(NAME poisoned_guest_pointer_replay COMMAND replay_wheels "${OR2_WHEEL_FIXTURE}" --poison-guest-pointers)
endif()

# r008: suspension and tire-load closure from CommonPlCar.
add_executable(test_suspension tests/test_suspension.cpp)
target_link_libraries(test_suspension PRIVATE outrun_driving)
add_test(NAME suspension_tire_load COMMAND test_suspension)

# r009: contact-frame reconstruction from CommonPlCar.
add_executable(test_contact tests/test_contact.cpp)
target_link_libraries(test_contact PRIVATE outrun_driving)
add_test(NAME contact_matrix COMMAND test_contact)

add_executable(test_collision tests/test_collision.cpp)
target_link_libraries(test_collision PRIVATE outrun_driving)
add_test(NAME reconstructed_collision COMMAND test_collision)

# r014: portable replay against original x86 spline golden outputs.
add_executable(test_course_spline_golden tests/test_course_spline_golden.cpp)
target_link_libraries(test_course_spline_golden PRIVATE outrun_driving)
foreach(cw 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/course-spline-r014-${cw}.bin")
    add_test(NAME course_spline_x86_snapshots_${cw} COMMAND test_course_spline_golden
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/course-spline-r014-${cw}.bin")
  endif()
endforeach()
add_executable(test_course_spline tests/test_course_spline.cpp)
target_link_libraries(test_course_spline PRIVATE outrun_driving)
add_test(NAME course_spline_boundaries_and_views COMMAND test_course_spline)

# r015: actual course-neighbor lookups and GetRoadCond, plus original-x86
# standalone snapshots. Synthetic tables are not game assets.
add_executable(test_course_query tests/test_course_query.cpp)
target_link_libraries(test_course_query PRIVATE outrun_driving)
add_test(NAME course_query_boundaries_and_views COMMAND test_course_query)
add_executable(test_course_query_golden tests/test_course_query_golden.cpp)
target_link_libraries(test_course_query_golden PRIVATE outrun_driving)
foreach(cw 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/course-query-r015-${cw}.bin")
    add_test(NAME course_query_x86_snapshots_${cw} COMMAND test_course_query_golden
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/course-query-r015-${cw}.bin")
  endif()
endforeach()

# r016 complete-world-query host tests; only capture-dependent tests are conditional.
add_executable(test_course_world tests/test_course_world.cpp)
target_link_libraries(test_course_world PRIVATE outrun_driving)
add_test(NAME course_world_boundaries_and_views COMMAND test_course_world)
add_executable(test_course_world_golden tests/test_course_world_golden.cpp)
target_link_libraries(test_course_world_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/course-world-${CW}.bin")
    add_test(NAME course_world_golden_${CW} COMMAND test_course_world_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/course-world-${CW}.bin")
  endif()
endforeach()

# r016 continuation: real reconstructed world query -> center/four wheel contacts.
add_executable(test_ground_collision tests/test_ground_collision.cpp)
target_link_libraries(test_ground_collision PRIVATE outrun_driving)
add_test(NAME ground_collision_contacts_and_stack COMMAND test_ground_collision)
add_executable(test_ground_golden tests/test_ground_golden.cpp)
target_link_libraries(test_ground_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/ground-${CW}.bin")
    add_test(NAME ground_retained_x86_${CW} COMMAND test_ground_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/ground-${CW}.bin")
  endif()
endforeach()

# r017 closed geometric wall dependencies; full CarBodyWallColiCheck is not present.
add_executable(test_wall_geometry tests/test_wall_geometry.cpp)
target_link_libraries(test_wall_geometry PRIVATE outrun_driving)
add_test(NAME wall_geometry_boundaries_views COMMAND test_wall_geometry)
add_executable(test_wall_geometry_golden tests/test_wall_geometry_golden.cpp)
target_link_libraries(test_wall_geometry_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-geometry-${CW}.bin")
    add_test(NAME wall_geometry_retained_x86_${CW} COMMAND test_wall_geometry_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-geometry-${CW}.bin")
  endif()
endforeach()

# r018 closed wall friction response and its original dependencies, not full wall dispatch.
add_executable(test_wall_response tests/test_wall_response.cpp)
target_link_libraries(test_wall_response PRIVATE outrun_driving)
add_test(NAME wall_response_boundaries_views COMMAND test_wall_response)
add_executable(test_wall_response_golden tests/test_wall_response_golden.cpp)
target_link_libraries(test_wall_response_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-response-${CW}.bin")
    add_test(NAME wall_response_retained_x86_${CW} COMMAND test_wall_response_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-response-${CW}.bin")
  endif()
endforeach()

# r019 full rebound, including native route/save and sound queue dependencies.
add_executable(test_wall_rebound tests/test_wall_rebound.cpp)
target_link_libraries(test_wall_rebound PRIVATE outrun_driving)
add_test(NAME wall_rebound_boundaries_views COMMAND test_wall_rebound)
add_executable(test_wall_rebound_golden tests/test_wall_rebound_golden.cpp)
target_link_libraries(test_wall_rebound_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-rebound-${CW}.bin")
    add_test(NAME wall_rebound_retained_x86_${CW} COMMAND test_wall_rebound_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wall-rebound-${CW}.bin")
  endif()
endforeach()

# r020 crash-state evolution and material/angle helpers; state entry remains open.
add_executable(test_crash tests/test_crash.cpp)
target_link_libraries(test_crash PRIVATE outrun_driving)
add_test(NAME crash_boundaries_views COMMAND test_crash)
add_executable(test_crash_golden tests/test_crash_golden.cpp)
target_link_libraries(test_crash_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
 if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/crash-${CW}.bin")
  add_test(NAME crash_retained_x86_${CW} COMMAND test_crash_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/crash-${CW}.bin")
 endif()
endforeach()

# r021 candidate: feedback helpers plus fail-closed crash entry (PlWrecker open).
add_executable(test_crash_entry tests/test_crash_entry.cpp)
target_link_libraries(test_crash_entry PRIVATE outrun_driving)
add_test(NAME crash_entry_candidate_boundaries COMMAND test_crash_entry)
add_executable(test_crash_entry_golden tests/test_crash_entry_golden.cpp)
target_link_libraries(test_crash_entry_golden PRIVATE outrun_driving)
foreach(CW 037f 027f)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/crash-entry-${CW}.bin")
    add_test(NAME crash_entry_retained_x86_${CW} COMMAND test_crash_entry_golden "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/crash-entry-${CW}.bin")
  endif()
endforeach()

# r022: wrecker road placement / transition closure. No retained bulk corpus required.
add_executable(test_wrecker_r022 tests/test_wrecker_r022.cpp)
target_link_libraries(test_wrecker_r022 PRIVATE outrun_driving)
add_test(NAME wrecker_r022_boundaries_and_fail_closed COMMAND test_wrecker_r022)

# r023: matrix primitives used by the still-open immediate PlWrecker branch.
add_executable(test_matrix_r023 tests/test_matrix_r023.cpp)
target_link_libraries(test_matrix_r023 PRIVATE outrun_driving)
add_test(NAME matrix_r023_primitives COMMAND test_matrix_r023)

# r024: immediate PlWrecker matrix/posture primitives and fail-closed split.
add_executable(test_matrix_wrecker_r024 tests/test_matrix_wrecker_r024.cpp)
target_link_libraries(test_matrix_wrecker_r024 PRIVATE outrun_driving)
add_test(NAME matrix_wrecker_r024 COMMAND test_matrix_wrecker_r024)

# r142: run real retained assets in addition to synthetic table fixtures.
set(OR2_EXTERNAL_DATA "${OR2_GENERATED_ASSET_ROOT}")
add_executable(test_course_world_runtime tests/test_course_world_runtime.cpp)
target_link_libraries(test_course_world_runtime PRIVATE outrun_native_runtime)
# 43DBA0 / 43D470 / 43DB00: the lanes' cumulative course-length offsets (synthetic roots, no data).
add_executable(test_course_world_offsets tests/test_course_world_offsets.cpp)
target_link_libraries(test_course_world_offsets PRIVATE outrun_native_runtime)
add_test(NAME course_world_offsets COMMAND test_course_world_offsets)
add_executable(test_mode_handlers tests/test_mode_handlers.cpp)
target_link_libraries(test_mode_handlers PRIVATE outrun_native_runtime)
add_test(NAME mode_handlers COMMAND test_mode_handlers)
add_test(NAME owned_course_world_cape COMMAND test_course_world_runtime
  ${OR2_EXTERNAL_DATA}/or2_course_collision.bin ${OR2_EXTERNAL_DATA}/or2_driving_data.bin 4417 1413 581 683)
add_test(NAME owned_course_world_beac COMMAND test_course_world_runtime
  ${OR2_EXTERNAL_DATA}/or2_beac_collision.bin ${OR2_EXTERNAL_DATA}/or2_driving_data.bin 5597 1113 603 754)
add_test(NAME owned_start_world_source COMMAND test_world_source_pack
  ${OR2_EXTERNAL_DATA}/or2_world_source.bin ${OR2_EXTERNAL_DATA}/or2_course_assets.bin ${OR2_EXTERNAL_DATA}/or2_races.bin)
add_test(NAME owned_collision_packs COMMAND test_course_collision_pack
  ${OR2_EXTERNAL_DATA}/or2_course_collision.bin ${OR2_EXTERNAL_DATA}/or2_beac_collision.bin)
add_test(NAME owned_vehicle_road_contacts COMMAND test_vehicle_road_contact ${OR2_EXTERNAL_DATA}/or2_course_collision.bin)
add_test(NAME owned_driving_parameters COMMAND test_driving_data_pack ${OR2_EXTERNAL_DATA}/or2_driving_data.bin)
add_test(NAME owned_vehicle_drivetrain COMMAND test_pc_vehicle_control ${OR2_EXTERNAL_DATA}/or2_driving_data.bin)
add_test(NAME owned_course_descriptors COMMAND test_course_asset_pack
  ${OR2_EXTERNAL_DATA}/or2_course_assets.bin ${OR2_EXTERNAL_DATA}/or2_loader_assets.bin)
add_test(NAME owned_race_routes COMMAND test_race_asset_pack
  ${OR2_EXTERNAL_DATA}/or2_races.bin ${OR2_EXTERNAL_DATA}/or2_course_assets.bin
  ${OR2_EXTERNAL_DATA}/or2_loader_assets.bin ${OR2_EXTERNAL_DATA}/or2_race_assignment.bin)
set_tests_properties(owned_course_world_cape owned_course_world_beac owned_start_world_source
  owned_collision_packs owned_vehicle_road_contacts owned_driving_parameters
  owned_vehicle_drivetrain owned_course_descriptors owned_race_routes PROPERTIES LABELS "owned-assets;r142")

# r143: original environment graph, selected source ownership and lifecycle.
add_executable(test_course_environment tests/test_course_environment.cpp)
target_link_libraries(test_course_environment PRIVATE outrun_native_runtime)
add_test(NAME course_environment_synthetic COMMAND test_course_environment)
add_test(NAME course_environment_owned_beac COMMAND test_course_environment
  ${OR2_GENERATED_ASSET_ROOT}/or2_world_source.bin)
set_tests_properties(course_environment_owned_beac PROPERTIES LABELS "r143;owned-assets")
# start_world_continuation_r143: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80

# start_world_continuation_r144: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80


# start_world_continuation_r145: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80


# r146: exact stage-17 target scheduler and EXE-derived +0x68/+0x6C tables.
add_executable(test_stage17_asset_pack tests/test_stage17_asset_pack.cpp)
target_link_libraries(test_stage17_asset_pack PRIVATE outrun_native_runtime)
add_test(NAME stage17_asset_pack_r146 COMMAND test_stage17_asset_pack
  ${OR2_EXTERNAL_DATA}/or2_stage17_assets.bin ${OR2_EXTERNAL_DATA}/or2_course_assets.bin)
set_tests_properties(stage17_asset_pack_r146 PROPERTIES LABELS "r146;owned-assets")
# start_world_continuation_r146: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80


# r147: exact post-stage17 scene-owner tail (50 -> 53 -> 54 -> 55 -> 63 -> 56).
# start_world_continuation_r147: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80


# r148: callback-free ordinary offline START tail (59 -> 60 -> 64 -> 65 -> GAME).
add_executable(test_start_course_objects tests/test_start_course_objects.cpp)
target_link_libraries(test_start_course_objects PRIVATE outrun_native_runtime)
add_executable(test_course_endpoint_background tests/test_course_endpoint_background.cpp)
target_link_libraries(test_course_endpoint_background PRIVATE outrun_native_runtime)
add_test(NAME course_endpoint_background COMMAND test_course_endpoint_background)
if(OR2_PC_ASSET_ROOT)
  add_test(NAME start_course_objects COMMAND test_start_course_objects "${OR2_PC_ASSET_ROOT}")
endif()
add_executable(test_start_tail_r148 tests/test_start_tail_r148.cpp)
target_link_libraries(test_start_tail_r148 PRIVATE outrun_native_runtime)
add_test(NAME start_tail_offline_r148 COMMAND test_start_tail_r148)
set_tests_properties(start_tail_offline_r148 PROPERTIES LABELS "r148")
# native_gameplay_beac_r149: retired. It tested the diagnostic direct-GAME drive
# (step_native_gameplay) that the faithful GAME control 49C840 no longer runs;
# the race car is driven by the event-8 GamePlCar callbacks.

# r150: BEAC's 285 resident images are split into API-safe descriptor sets.

add_executable(test_retail_world_r151 tests/test_retail_world_r151.cpp)
target_link_libraries(test_retail_world_r151 PRIVATE outrun_native_runtime)
add_test(NAME retail_world_r151 COMMAND test_retail_world_r151
  ${OR2_EXTERNAL_DATA}/or2_world_source.bin
  ${OR2_EXTERNAL_DATA}/or2_course_assets.bin)

# retail_start_r151: retired, it tested the hand-written 49BA80 stages replaced by scene_owner_49ba80
add_executable(test_switch_descriptor_layout_r150
  tests/test_switch_descriptor_layout_r150.cpp
  switch/source/switch_renderer.cpp)
target_compile_definitions(test_switch_descriptor_layout_r150 PRIVATE OUTRUN_SWITCH_STUB)
target_include_directories(test_switch_descriptor_layout_r150 PRIVATE src switch/source)
target_compile_features(test_switch_descriptor_layout_r150 PRIVATE cxx_std_17)
target_link_libraries(test_switch_descriptor_layout_r150 PRIVATE outrun_native_runtime)
if(MSVC)
  target_compile_options(test_switch_descriptor_layout_r150 PRIVATE /W4 /fp:strict)
else()
  target_compile_options(test_switch_descriptor_layout_r150 PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math -fno-rtti)
endif()
add_test(NAME switch_descriptor_split_r150 COMMAND test_switch_descriptor_layout_r150
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_start_loading_preview.bin)
set_tests_properties(switch_descriptor_split_r150 PROPERTIES LABELS "r150;renderer;external-data")

add_executable(test_frontend_fixed_choice tests/test_frontend_fixed_choice.cpp)
add_executable(test_frontend_record_manager tests/test_frontend_record_manager.cpp)
target_link_libraries(test_frontend_record_manager PRIVATE outrun_native_runtime)
add_test(NAME frontend_record_manager COMMAND test_frontend_record_manager)
add_executable(test_frontend_categories tests/test_frontend_categories.cpp)
target_link_libraries(test_frontend_categories PRIVATE outrun_native_runtime)
add_test(NAME frontend_categories COMMAND test_frontend_categories)
add_executable(test_frontend_missions tests/test_frontend_missions.cpp)
target_link_libraries(test_frontend_missions PRIVATE outrun_native_runtime)
add_test(NAME frontend_missions COMMAND test_frontend_missions)
target_link_libraries(test_frontend_fixed_choice PRIVATE outrun_native_runtime)
add_test(NAME frontend_fixed_choice COMMAND test_frontend_fixed_choice)

add_executable(test_frontend_menu_render tests/test_frontend_menu_render.cpp switch/source/switch_renderer.cpp)
target_compile_definitions(test_frontend_menu_render PRIVATE OUTRUN_SWITCH_STUB)
target_include_directories(test_frontend_menu_render PRIVATE switch/source)
target_link_libraries(test_frontend_menu_render PRIVATE outrun_native_runtime)
add_test(NAME frontend_menu_render COMMAND test_frontend_menu_render
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_shared_ui.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin
  "${OR2_PC_ASSET_ROOT}/Text/English_US.bin")
add_test(NAME frontend_menu_start COMMAND test_frontend_menu_render
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_shared_ui.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_fonts.bin
  "${OR2_PC_ASSET_ROOT}/Text/English_US.bin")
set_tests_properties(frontend_menu_start PROPERTIES ENVIRONMENT OR2_CAR_SELECT_START=1)

add_executable(test_retail_gpu_cache_r153 tests/test_retail_gpu_cache_r153.cpp
  switch/source/switch_renderer.cpp)
target_compile_definitions(test_retail_gpu_cache_r153 PRIVATE OUTRUN_SWITCH_STUB)
target_include_directories(test_retail_gpu_cache_r153 PRIVATE switch/source)
target_link_libraries(test_retail_gpu_cache_r153 PRIVATE outrun_native_runtime)
add_test(NAME retail_gpu_cache_r153 COMMAND test_retail_gpu_cache_r153
  ${OR2_GENERATED_ASSET_ROOT}/or2_loader_assets.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_frontend_preview.bin
  ${OR2_GENERATED_ASSET_ROOT}/or2_start_loading_preview.bin)
add_executable(test_hud_mission tests/test_hud_mission.cpp)
target_link_libraries(test_hud_mission PRIVATE outrun_native_runtime)
add_test(NAME hud_mission_anchoring COMMAND test_hud_mission)
add_executable(test_animated_object_display tests/test_animated_object_display.cpp)
target_link_libraries(test_animated_object_display PRIVATE outrun_native_runtime)
add_test(NAME animated_object_high_rate_display COMMAND test_animated_object_display)
add_executable(test_flagman_animations tests/test_flagman_animations.cpp)
target_link_libraries(test_flagman_animations PRIVATE outrun_native_runtime)
add_test(NAME flagman_authored_animations COMMAND test_flagman_animations)
# The local animation workbench is optional and is not part of the repository.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/work/animation-workbench-tools/native_export.cpp")
  add_executable(animation_workspace work/animation-workbench-tools/native_export.cpp)
  target_link_libraries(animation_workspace PRIVATE outrun_native_runtime)
endif()

add_executable(test_render_queue_visibility tests/test_render_queue_visibility.cpp)
target_link_libraries(test_render_queue_visibility PRIVATE outrun_native_runtime)
add_test(NAME render_queue_visibility COMMAND test_render_queue_visibility)

add_executable(test_palm_facade_depth tests/test_palm_facade_depth.cpp)
target_link_libraries(test_palm_facade_depth PRIVATE outrun_native_runtime)

set(OR2_ARCADE_ASSET_ROOT "" CACHE PATH "Owned arcade data directory for optional asset regression tests")
if(OR2_PC_ASSET_ROOT AND OR2_ARCADE_ASSET_ROOT)
  add_test(NAME palm_facade_depth COMMAND test_palm_facade_depth "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
endif()
add_executable(test_arcade_geometry tests/test_arcade_geometry.cpp)
target_link_libraries(test_arcade_geometry PRIVATE outrun_native_runtime)
if(OR2_ARCADE_ASSET_ROOT)
  add_test(NAME arcade_geometry COMMAND test_arcade_geometry "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
endif()
if(OR2_ENHANCEMENTS)
add_executable(test_xbox_stages tests/test_xbox_stages.cpp)
target_link_libraries(test_xbox_stages PRIVATE outrun_native_runtime outrun_pc_pmt)
if(OR2_XBOX_ASSET_ROOT)
  add_test(NAME xbox_stages COMMAND test_xbox_stages "${OR2_XBOX_ASSET_ROOT}")
endif()
endif()
add_executable(test_arcade_hud tests/test_arcade_hud.cpp)
target_link_libraries(test_arcade_hud PRIVATE outrun_native_runtime)
if(OR2_PC_ASSET_ROOT AND OR2_ARCADE_ASSET_ROOT)
  add_test(NAME arcade_hud COMMAND test_arcade_hud "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/hud-test-fixture-validated")
endif()
add_executable(test_arcade_visibility tests/test_arcade_visibility.cpp)
target_link_libraries(test_arcade_visibility PRIVATE outrun_native_runtime)
if(OR2_ARCADE_ASSET_ROOT)
  add_test(NAME arcade_visibility COMMAND test_arcade_visibility "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
endif()

add_executable(test_arcade_shader_layouts tests/test_arcade_shader_layouts.cpp)
target_link_libraries(test_arcade_shader_layouts PRIVATE outrun_native_runtime)
if(OR2_PC_ASSET_ROOT AND OR2_ARCADE_ASSET_ROOT)
  add_test(NAME arcade_shader_layouts COMMAND test_arcade_shader_layouts "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
endif()

add_executable(test_arcade_water_filter tests/test_arcade_water_filter.cpp)
target_link_libraries(test_arcade_water_filter PRIVATE outrun_native_runtime)
add_test(NAME arcade_water_filter COMMAND test_arcade_water_filter "${OR2_PC_ASSET_ROOT}")
add_executable(test_sampler_lod tests/test_sampler_lod.cpp)
target_link_libraries(test_sampler_lod PRIVATE outrun_native_runtime)
add_test(NAME sampler_lod COMMAND test_sampler_lod)
add_executable(test_arcade_texture_mips tests/test_arcade_texture_mips.cpp)
target_link_libraries(test_arcade_texture_mips PRIVATE outrun_native_runtime)
add_test(NAME arcade_texture_mips COMMAND test_arcade_texture_mips)
add_executable(test_arcade_combiner_constants tests/test_arcade_combiner_constants.cpp)
target_link_libraries(test_arcade_combiner_constants PRIVATE outrun_native_runtime)
add_test(NAME arcade_combiner_constants COMMAND test_arcade_combiner_constants "${OR2_PC_ASSET_ROOT}")
add_executable(test_arcade_water_shader tests/test_arcade_water_shader.cpp)
target_link_libraries(test_arcade_water_shader PRIVATE outrun_native_runtime)
add_test(NAME arcade_water_shader COMMAND test_arcade_water_shader "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
# The typed pass block (render/native_pass_block.hpp, platform/pc_native_pass_block.hpp) against the flush's registers (needs OR2_EXE).
add_executable(test_native_pass_block tests/test_native_pass_block.cpp)
target_link_libraries(test_native_pass_block PRIVATE outrun_native_runtime)
add_test(NAME native_pass_block COMMAND test_native_pass_block)
add_executable(test_arcade_projected_light tests/test_arcade_projected_light.cpp)
target_link_libraries(test_arcade_projected_light PRIVATE outrun_native_runtime)
add_test(NAME arcade_projected_light COMMAND test_arcade_projected_light "${OR2_PC_ASSET_ROOT}" "${OR2_ARCADE_ASSET_ROOT}")
add_executable(test_arcade_glow tests/test_arcade_glow.cpp)
target_link_libraries(test_arcade_glow PRIVATE outrun_native_runtime)
add_test(NAME arcade_glow COMMAND test_arcade_glow)
set(OR2_ARCADE_ELF "" CACHE FILEPATH "Owned original arcade executable for independent render data checks")
if(OR2_ARCADE_ELF)
  add_test(NAME arcade_glow_parameters COMMAND test_arcade_glow "${OR2_ARCADE_ELF}")
endif()
add_executable(test_headlight_render tests/test_headlight_render.cpp)
add_executable(test_arcade_particles tests/test_arcade_particles.cpp)
target_link_libraries(test_arcade_particles PRIVATE outrun_native_runtime)
add_test(NAME arcade_particles COMMAND test_arcade_particles)
add_executable(test_ffp_up_lighting tests/test_ffp_up_lighting.cpp)
target_link_libraries(test_ffp_up_lighting PRIVATE outrun_native_runtime)
add_test(NAME ffp_up_lighting COMMAND test_ffp_up_lighting)
target_link_libraries(test_headlight_render PRIVATE outrun_native_runtime)
set(OR2_HEADLIGHT_ORACLE "" CACHE FILEPATH "Owned original DrawPrimitive headlight vertex capture")
if(OR2_HEADLIGHT_ORACLE)
  add_test(NAME headlight_render COMMAND test_headlight_render "${OR2_HEADLIGHT_ORACLE}")
endif()

add_executable(test_pc_scene_renderer tests/test_pc_scene_renderer.cpp)
target_link_libraries(test_pc_scene_renderer PRIVATE outrun_native_runtime)
add_test(NAME pc_scene_renderer COMMAND test_pc_scene_renderer)
add_executable(test_surface_cache_lifecycle tests/test_surface_cache_lifecycle.cpp)
target_link_libraries(test_surface_cache_lifecycle PRIVATE outrun_native_runtime)
add_test(NAME surface_cache_lifecycle COMMAND test_surface_cache_lifecycle)
if(OR2_ENHANCEMENTS)
  add_executable(test_model_switch_coalescing tests/test_model_switch_coalescing.cpp)
  target_link_libraries(test_model_switch_coalescing PRIVATE outrun_native_runtime)
  add_test(NAME model_switch_coalescing COMMAND test_model_switch_coalescing)
  set_tests_properties(model_switch_coalescing PROPERTIES TIMEOUT 20)
endif()
add_test(NAME pc_scene_renderer_retail COMMAND test_pc_scene_renderer
  "${OR2_PC_ASSET_ROOT}")
add_test(NAME pc_scene_renderer_materials COMMAND test_pc_scene_renderer "${OR2_PC_ASSET_ROOT}")
set_tests_properties(pc_scene_renderer_materials PROPERTIES ENVIRONMENT "OR2_TEST_MATERIAL_FAST=1")
add_executable(test_race_memory tests/test_race_memory.cpp)
target_link_libraries(test_race_memory PRIVATE outrun_native_runtime)
add_test(NAME race_memory_boundaries COMMAND test_race_memory)

add_executable(test_reflection_resize tests/test_reflection_resize.cpp)
target_link_libraries(test_reflection_resize PRIVATE outrun_native_runtime)
add_test(NAME reflection_resize COMMAND test_reflection_resize "${OR2_PC_ASSET_ROOT}")

add_executable(test_display_aspect tests/test_display_aspect.cpp)
target_link_libraries(test_display_aspect PRIVATE outrun_native_runtime)
add_test(NAME display_aspect COMMAND test_display_aspect)

add_executable(test_camera_interpolation tests/test_camera_interpolation.cpp)
target_link_libraries(test_camera_interpolation PRIVATE outrun_native_runtime)
add_test(NAME camera_interpolation_live_state COMMAND test_camera_interpolation)

find_package(Threads REQUIRED)
add_executable(test_d3d9_relay tests/test_d3d9_relay.cpp src/render/d3d9_relay.cpp)
target_link_libraries(test_d3d9_relay PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME d3d9_relay_ui_context COMMAND test_d3d9_relay)
set_tests_properties(d3d9_relay_ui_context PROPERTIES TIMEOUT 30)
add_test(NAME d3d9_relay_query_fixed_sync COMMAND test_d3d9_relay --query-fixed-sync)
add_test(NAME d3d9_relay_query_fixed_async COMMAND test_d3d9_relay --query-fixed-async)
add_test(NAME d3d9_relay_query_ordinary COMMAND test_d3d9_relay --query-ordinary)
set_tests_properties(d3d9_relay_query_fixed_sync d3d9_relay_query_fixed_async d3d9_relay_query_ordinary PROPERTIES TIMEOUT 10)
add_executable(test_surface_batch_transport tests/test_surface_batch_transport.cpp src/render/d3d9_relay.cpp)
target_link_libraries(test_surface_batch_transport PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME surface_batch_transport COMMAND test_surface_batch_transport)
add_executable(test_switch_relay_index_lifecycle tests/test_switch_relay_index_lifecycle.cpp switch/source/switch_d3d9_relay.cpp)
target_compile_definitions(test_switch_relay_index_lifecycle PRIVATE __SWITCH__ OR2_SWITCH_RELAY_TEST_BACKEND="switch_relay_test_backend.hpp")
target_include_directories(test_switch_relay_index_lifecycle PRIVATE switch/source tests/support/switch_relay_owner_stub)
target_link_libraries(test_switch_relay_index_lifecycle PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME switch_relay_index_lifecycle COMMAND test_switch_relay_index_lifecycle)
set_tests_properties(switch_relay_index_lifecycle PROPERTIES TIMEOUT 15)
set_tests_properties(surface_batch_transport PROPERTIES TIMEOUT 60)

add_executable(test_replay_source_guard tests/test_replay_source_guard.cpp)
target_compile_features(test_replay_source_guard PRIVATE cxx_std_17)
target_include_directories(test_replay_source_guard PRIVATE src)
target_link_libraries(test_replay_source_guard PRIVATE outrun_driving)
add_test(NAME replay_source_guard COMMAND test_replay_source_guard)
add_executable(test_replay_reference_lease tests/test_replay_reference_lease.cpp)
target_compile_features(test_replay_reference_lease PRIVATE cxx_std_17)
target_include_directories(test_replay_reference_lease PRIVATE src)
add_test(NAME replay_reference_lease COMMAND test_replay_reference_lease)
add_executable(test_replay_source_guard_owned tests/test_replay_source_guard_owned.cpp)
target_link_libraries(test_replay_source_guard_owned PRIVATE outrun_native_runtime)
add_test(NAME replay_source_guard_owned COMMAND test_replay_source_guard_owned "${OR2_PC_ASSET_ROOT}")
add_executable(test_pc_prospective_shape tests/test_pc_prospective_shape.cpp)
target_compile_features(test_pc_prospective_shape PRIVATE cxx_std_17)
target_include_directories(test_pc_prospective_shape PRIVATE src)
add_test(NAME pc_prospective_shape COMMAND test_pc_prospective_shape)
if(OR2_GAMEPLAY_DIAGNOSTICS AND OR2_ENHANCEMENTS)
add_executable(test_static_material_control tests/test_static_material_control.cpp)
target_link_libraries(test_static_material_control PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME static_material_control COMMAND test_static_material_control)
set_tests_properties(static_material_control PROPERTIES TIMEOUT 60)
add_executable(test_static_material_control_cpu tests/test_static_material_control_cpu.cpp)
target_link_libraries(test_static_material_control_cpu PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME static_material_control_cpu COMMAND test_static_material_control_cpu "${OR2_PC_ASSET_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/static_material_queue.bin")
set_tests_properties(static_material_control_cpu PROPERTIES TIMEOUT 90)
add_executable(test_static_material_control_scene tests/test_static_material_control_scene.cpp)
target_link_libraries(test_static_material_control_scene PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME static_material_control_scene COMMAND test_static_material_control_scene "${OR2_PC_ASSET_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/static_material_scene_queue.bin")
set_tests_properties(static_material_control_scene PROPERTIES TIMEOUT 90)
add_executable(test_identity_world_visibility_cpu tests/test_identity_world_visibility_cpu.cpp)
target_link_libraries(test_identity_world_visibility_cpu PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME identity_world_visibility_cpu COMMAND test_identity_world_visibility_cpu "${OR2_PC_ASSET_ROOT}")
set_tests_properties(identity_world_visibility_cpu PROPERTIES TIMEOUT 90)
add_executable(test_flat_node_preparation tests/test_flat_node_preparation.cpp)
target_link_libraries(test_flat_node_preparation PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME flat_node_preparation COMMAND test_flat_node_preparation)
set_tests_properties(flat_node_preparation PROPERTIES TIMEOUT 60)
add_executable(test_flat_node_preparation_cpu tests/test_flat_node_preparation_cpu.cpp)
target_link_libraries(test_flat_node_preparation_cpu PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME flat_node_preparation_cpu COMMAND test_flat_node_preparation_cpu "${OR2_PC_ASSET_ROOT}")
set_tests_properties(flat_node_preparation_cpu PROPERTIES TIMEOUT 90)
add_executable(test_prepared_recipe_transport tests/test_prepared_recipe_transport.cpp src/render/d3d9_relay.cpp)
target_link_libraries(test_prepared_recipe_transport PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME prepared_recipe_transport COMMAND test_prepared_recipe_transport)
set_tests_properties(prepared_recipe_transport PROPERTIES TIMEOUT 60)
add_executable(test_prepared_recipe_cpu tests/test_prepared_recipe_cpu.cpp src/render/d3d9_relay.cpp)
target_link_libraries(test_prepared_recipe_cpu PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME prepared_recipe_cpu COMMAND test_prepared_recipe_cpu "${OR2_PC_ASSET_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/support/prepared_recipe_queue.bin")
set_tests_properties(prepared_recipe_cpu PROPERTIES TIMEOUT 90)
add_executable(test_switch_prepared_recipe_transport tests/test_switch_prepared_recipe_transport.cpp switch/source/switch_d3d9_relay.cpp)
target_compile_definitions(test_switch_prepared_recipe_transport PRIVATE __SWITCH__ OUTRUN_SWITCH_STUB OR2_SWITCH_RELAY_TEST_BACKEND="switch_relay_test_backend.hpp")
target_include_directories(test_switch_prepared_recipe_transport PRIVATE switch/source tests/support/switch_relay_owner_stub src src/runtime)
target_link_libraries(test_switch_prepared_recipe_transport PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME switch_prepared_recipe_transport COMMAND test_switch_prepared_recipe_transport)
set_tests_properties(switch_prepared_recipe_transport PROPERTIES TIMEOUT 60)
add_executable(test_switch_native_course_transport tests/test_switch_native_course_transport.cpp switch/source/switch_d3d9_relay.cpp)
target_compile_definitions(test_switch_native_course_transport PRIVATE __SWITCH__ OUTRUN_SWITCH_STUB OR2_SWITCH_RELAY_TEST_BACKEND="switch_relay_test_backend.hpp")
target_include_directories(test_switch_native_course_transport PRIVATE switch/source tests/support/switch_relay_owner_stub src src/runtime)
target_link_libraries(test_switch_native_course_transport PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME switch_native_course_transport COMMAND test_switch_native_course_transport)
set_tests_properties(switch_native_course_transport PROPERTIES TIMEOUT 60)
add_executable(test_switch_native_course_replay tests/test_switch_native_course_replay.cpp)
target_include_directories(test_switch_native_course_replay PRIVATE switch/source)
target_link_libraries(test_switch_native_course_replay PRIVATE outrun_native_runtime)
add_test(NAME switch_native_course_replay COMMAND test_switch_native_course_replay)
endif()


add_executable(test_sky_glow_toggle tests/test_sky_glow_toggle.cpp)
target_link_libraries(test_sky_glow_toggle PRIVATE outrun_native_runtime)
add_test(NAME sky_glow_toggle COMMAND test_sky_glow_toggle "${OR2_PC_ASSET_ROOT}")

# Portable D3D9 resource lifetime regression (shared core, from the PS5 fork).
add_executable(test_glow_capture tests/test_glow_capture.cpp)
target_include_directories(test_glow_capture PRIVATE src)
target_compile_features(test_glow_capture PRIVATE cxx_std_17)
add_test(NAME glow_capture_one_pass COMMAND test_glow_capture)
add_executable(test_background_assets tests/test_background_assets.cpp)
target_link_libraries(test_background_assets PRIVATE outrun_native_runtime ZLIB::ZLIB)
add_test(NAME background_retail_assets COMMAND test_background_assets)

add_executable(test_d3d9_resource_lifetime tests/test_d3d9_resource_lifetime.cpp)
target_link_libraries(test_d3d9_resource_lifetime PRIVATE outrun_native_runtime)
add_test(NAME d3d9_resource_lifetime COMMAND test_d3d9_resource_lifetime)
# macOS port (mac/): Metal renderer over the D3D9 device, SDL2 window/audio/input.
if(APPLE)
    add_subdirectory(mac)
endif()
if(OR2_XBOX)
    add_subdirectory(xbox)
endif()
# Windows port (windows/): Win32 + Direct3D 11, clang-cl. Linux port (linux/):
# SDL2 + Vulkan. See their README.md.
option(OR2_WINDOWS "Build the Windows port (windows/)" OFF)
if(OR2_WINDOWS)
    add_subdirectory(windows)
endif()
option(OR2_LINUX "Build the Linux port (linux/)" OFF)
if(OR2_NATIVE_RENDERER AND (OR2_XBOX OR NOT (OR2_WINDOWS OR OR2_LINUX)))
    message(FATAL_ERROR "OR2_NATIVE_RENDERER requires a Windows or Linux Vulkan build")
endif()
if(OR2_LINUX)
    add_subdirectory(linux)
endif()

# Tests read the EXE-owned tables from the player's decompressed Steam
# OR2006C2C.EXE (or an image cache built from it): nothing of it is compiled in.
set(OR2_EXE "" CACHE FILEPATH "Decompressed Steam OR2006C2C.EXE (or OR2006C2C.cache) used by the tests")

# PS5 port (ps5/): host checks of its platform adapters; the console title is
# built by ps5/title (tools/build_ps5.sh, tools/build_ps5_vulkan.sh).
if(NOT APPLE)
    add_subdirectory(ps5)
endif()

# or2setup: prepares the OR2006C2C.EXE image cache on a PC or a Mac.
add_executable(or2setup tools/or2setup/or2setup.cpp src/system/exe_image.cpp ${OR2_PECOMPACT_SOURCE} src/system/sha256.cpp src/system/files.cpp)
target_include_directories(or2setup PRIVATE src)
target_link_libraries(or2setup PRIVATE ZLIB::ZLIB)

# Static audit: a ported function must not skip original work silently when a
# service member is empty (tools/decomp_empty_services.py; accepted sites in
# tools/decomp_empty_services_allow.txt).
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_EXECUTABLE)
  add_test(NAME gameplay_diagnostics_cli COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gameplay_diagnostics_cli.py)
  add_test(NAME sky_alpha_shader_contract COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_sky_alpha_shader.py)
  add_test(NAME world_readonly_early_shader_contract COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_world_early_shader.py)
  add_test(NAME ffp_observed_up_shader_contract COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_ffp_observed_up_shader.py)
  add_test(NAME pixel_uniform_usage_contract COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_pixel_uniform_usage.py)
endif()
add_executable(test_world_readonly_early tests/test_world_readonly_early.cpp)
target_include_directories(test_world_readonly_early PRIVATE tests/support/surface_batch_deko_mock src)
target_compile_definitions(test_world_readonly_early PRIVATE OR2_GAMEPLAY_DIAGNOSTICS=1)
target_compile_features(test_world_readonly_early PRIVATE cxx_std_17)
add_test(NAME world_readonly_early_owner COMMAND test_world_readonly_early)
if(Python3_FOUND)
    add_test(NAME shader_catalogue_coverage
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_shader_catalogue.py)
    add_test(NAME surface_shader_assets
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_surface_shader_assets.py)
endif()
if(Python3_Interpreter_FOUND)
    add_test(NAME sprite_prefetch_restart
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_sprite_prefetch_restart.py $<TARGET_FILE:test_sprite_prefetch_shutdown>)
    set_tests_properties(sprite_prefetch_restart PROPERTIES TIMEOUT 12)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND NOT CMAKE_CROSSCOMPILING)
        # Comparator controls only: real emitted x86 stubs, every topology,
        # guard pages and last-triangle mutation. No owned EXE or game run.
        add_test(NAME oracle_draw_trace_controls
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_oracle_draw_trace.py
                         --compiler ${CMAKE_CXX_COMPILER} --out ${CMAKE_CURRENT_BINARY_DIR}/oracle-draw-trace-controls)
        add_test(NAME oracle_indexed_draw_trace_controls
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_oracle_indexed_draw_trace.py
                         --compiler ${CMAKE_CXX_COMPILER} --out ${CMAKE_CURRENT_BINARY_DIR}/oracle-indexed-draw-trace-controls)
    endif()
    add_test(NAME no_silent_service_holes
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_empty_services.py --check --out "")
    # Port (R100, R102): every PcD3D9Device subclass listed, every wrapper forwards every virtual, files parsed once;
    # the Windows proxy as generated
    add_test(NAME device_wrappers_forward
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_device_wrappers.py)
    add_test(NAME pc_device_proxy_current
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_pc_device_proxy.py --check)
    add_test(NAME empty_service_scope_controls
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_decomp_empty_services_scope.py)
    # Every catch in src/ reports through OR2_PORT_FAULT (system/port_fault.hpp), fault_log or a
    # throw: a swallowed exception hid the wall crash on every port (2026-10-18).
    add_test(NAME no_silent_catches
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_silent_catches.py)
    # A service answer that only counts / marks the call and returns a constant must carry EXE
    # evidence (tools/decomp_stub_services.py; accepted answers in its _allow.txt).
    add_test(NAME decomp_stub_services
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_stub_services.py --check --out "")
    # The platform presenter shows what the game chose: no fixed scene / token / picture in the
    # port glue (tools/decomp_platform_literals.py; accepted calls in its _allow.txt).
    add_test(NAME no_platform_literals
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_platform_literals.py --check)
    # Port-only code is reviewed: a new function without an EXE address, a service body that
    # does nothing, or *Inputs left empty must be tied to the original or recorded
    # (tools/decomp_port_only.py; reviewed entries in tools/decomp_port_only_baseline.txt).
    add_executable(test_port_fault_exit tests/test_port_fault_exit.cpp)
    target_include_directories(test_port_fault_exit PRIVATE src)
    target_compile_features(test_port_fault_exit PRIVATE cxx_std_17)
    add_test(NAME port_fault_exit_lifetime COMMAND test_port_fault_exit)
    set_tests_properties(port_fault_exit_lifetime PROPERTIES TIMEOUT 5)
    add_test(NAME no_new_port_only
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_port_only.py --check --out "${CMAKE_CURRENT_BINARY_DIR}/port-only.md")
    # A native field named after a .data / .bss address starts with the EXE boot value, or its
    # reason is recorded (tools/decomp_boot_values.py; reasons in its _allow.txt).
    # Every frontend screen key of the EXE's factory table can be built by the port, or its reason
    # is recorded (tools/decomp_screen_keys.py; Time Attack > STAGE, key 39, was a dead end).
    add_test(NAME no_dead_end_screens
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_screen_keys.py --check)
    # Every PC native code calls by literal has a dispatcher case, a port or a translation, or its
    # reason is recorded (tools/decomp_uncovered_calls.py; the title's quit message was such a hole).
    add_test(NAME no_uncovered_calls
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_uncovered_calls.py --check)
    # A native stop on a condition the PC goes through (event range, table size, record source) is
    # reviewed against the EXE (tools/decomp_refusals.py; 470560 for events 9..12 only, the 45E050
    # quest table and 7D33BC = table only broke races on 2026-10-17).
    add_test(NAME audit_source_manifest_controls
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_audit_source_manifest.py)
    add_test(NAME refusal_identity_controls
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_refusal_scopes.py)
    add_test(NAME no_new_refusals
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_refusals.py --check)
    # A field named after a PC global is fed by some code, or its reason is recorded
    # (tools/decomp_unwritten_mirrors.py; the renderer's pause word and the 43FB40 / 4400C0
    # globals were never written: no event shadow pass, no request colouring, 2026-10-17).
    add_test(NAME no_unwritten_mirrors
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_unwritten_mirrors.py --check)
    # A PC global the matching source writes at run time and the port reads has a native writer
    # (tools/decomp_global_writers.py; reviewed reads in its _allow.txt).
    add_test(NAME no_unfed_globals
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_global_writers.py --check)
    add_test(NAME global_writer_aliases
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_global_writer_aliases.py)
    if(OR2_EXE)
        # An empty native branch for a PC (`callback==0x..u){}`) is only right when the original
        # function is a bare RET (tools/decomp_empty_handlers.py; the movie quad 414A40 was one).
        add_test(NAME no_empty_handlers
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_empty_handlers.py --check "${OR2_EXE}")
        add_test(NAME boot_values
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp_boot_values.py --check "${OR2_EXE}")
    endif()
endif()

add_executable(test_fsr_settings tests/test_fsr_settings.cpp)

add_executable(test_frontend_select_files tests/test_frontend_select_files.cpp)
target_link_libraries(test_frontend_select_files PRIVATE outrun_native_runtime)
add_test(NAME frontend_select_files COMMAND test_frontend_select_files)

add_executable(test_bulk_text_caller tests/test_bulk_text_caller.cpp)
target_link_libraries(test_bulk_text_caller PRIVATE outrun_native_runtime)
add_test(NAME bulk_text_caller COMMAND test_bulk_text_caller)
add_executable(test_bulk_rival_markers tests/test_bulk_rival_markers.cpp)
target_link_libraries(test_bulk_rival_markers PRIVATE outrun_native_runtime)
add_test(NAME bulk_rival_markers COMMAND test_bulk_rival_markers)

add_executable(test_bulk_file_close tests/test_bulk_file_close.cpp)
target_link_libraries(test_bulk_file_close PRIVATE outrun_native_runtime)
add_test(NAME bulk_file_close COMMAND test_bulk_file_close)
add_executable(test_bulk_pmt_texture_edi tests/test_bulk_pmt_texture_edi.cpp)
target_link_libraries(test_bulk_pmt_texture_edi PRIVATE outrun_native_runtime)
add_test(NAME bulk_pmt_texture_edi COMMAND test_bulk_pmt_texture_edi)
add_executable(test_bulk_course_point_eax tests/test_bulk_course_point_eax.cpp)
target_link_libraries(test_bulk_course_point_eax PRIVATE outrun_native_runtime)
add_test(NAME bulk_course_point_eax COMMAND test_bulk_course_point_eax)
add_executable(test_bulk_title_owner_leaves tests/test_bulk_title_owner_leaves.cpp)
target_link_libraries(test_bulk_title_owner_leaves PRIVATE outrun_native_runtime)
add_test(NAME bulk_title_owner_leaves COMMAND test_bulk_title_owner_leaves)
add_executable(test_bulk_4a7690_registers tests/test_bulk_4a7690_registers.cpp)
target_link_libraries(test_bulk_4a7690_registers PRIVATE outrun_native_runtime)
add_test(NAME bulk_4a7690_registers COMMAND test_bulk_4a7690_registers)
target_link_libraries(test_fsr_settings PRIVATE outrun_native_runtime)
add_test(NAME fsr_settings COMMAND test_fsr_settings)
if(OR2_ENHANCEMENTS)
    add_executable(test_video_options_commit tests/test_video_options_commit.cpp)
    target_link_libraries(test_video_options_commit PRIVATE outrun_native_runtime)
    add_test(NAME video_options_commit COMMAND test_video_options_commit)
endif()

add_executable(test_switch_video tests/test_switch_video.cpp switch/source/enhancements_switch.cpp)
target_include_directories(test_switch_video PRIVATE switch/source)
target_link_libraries(test_switch_video PRIVATE outrun_native_runtime)
add_test(NAME switch_video_profiles COMMAND test_switch_video)

if(TARGET outrun_windows_core)
    target_link_libraries(test_audio_thread_profile PRIVATE outrun_windows_core)
else()
    target_sources(test_audio_thread_profile PRIVATE src/runtime/game_host.cpp)
endif()

add_executable(test_performance_overlay tests/test_performance_overlay.cpp)
target_link_libraries(test_performance_overlay PRIVATE outrun_native_runtime)
add_test(NAME performance_overlay COMMAND test_performance_overlay)

# OR2_ENHANCEMENTS=OFF: every target of the build drops src/enhancements but the display layer,
# and the enhancement checks are not built.
if(NOT OR2_ENHANCEMENTS)
    function(or2_strip_enhancements dir)
        get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
        foreach(t IN LISTS targets)
            get_target_property(type ${t} TYPE)
            if(type STREQUAL "INTERFACE_LIBRARY")
                continue()
            endif()
            get_target_property(sources ${t} SOURCES)
            if(NOT sources)
                continue()
            endif()
            set(kept)
            foreach(f IN LISTS sources)
                if(f MATCHES "src/enhancements/[^/]+[.](cpp|mm)$" AND NOT f MATCHES "src/enhancements/(video|gpu_backend)[.]cpp$")
                    continue()
                endif()
                list(APPEND kept "${f}")
            endforeach()
            set_property(TARGET ${t} PROPERTY SOURCES ${kept})
        endforeach()
        get_property(subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
        foreach(d IN LISTS subdirs)
            or2_strip_enhancements("${d}")
        endforeach()
    endfunction()
    or2_strip_enhancements("${CMAKE_CURRENT_SOURCE_DIR}")
    foreach(t IN ITEMS test_enhancements test_fsr_settings test_performance_overlay test_login_protect test_online_extras)
        if(TARGET ${t})
            set_target_properties(${t} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        endif()
    endforeach()
    set_tests_properties(enhancements_menu fsr_settings performance_overlay login_protect online_extras PROPERTIES DISABLED TRUE)
endif()

# Native racer teardown must not leak C2C state into the next race.
add_executable(test_race_cleanup tests/test_race_cleanup.cpp)
target_link_libraries(test_race_cleanup PRIVATE outrun_native_runtime)
add_test(NAME race_cleanup_between_modes COMMAND test_race_cleanup)

add_executable(test_traffic_course_width tests/test_traffic_course_width.cpp)
target_link_libraries(test_traffic_course_width PRIVATE outrun_native_runtime)
add_test(NAME traffic_course_width_geometry COMMAND test_traffic_course_width)


# Mixed sprite state and C2C penalty panel regressions (no game loop or sound).
add_executable(test_sprite_draw_state tests/test_sprite_draw_state.cpp)
target_link_libraries(test_sprite_draw_state PRIVATE outrun_native_runtime)
add_test(NAME sprite_mask_state_sequence COMMAND test_sprite_draw_state)
add_executable(test_title_movie_prompt tests/test_title_movie_prompt.cpp)
target_link_libraries(test_title_movie_prompt PRIVATE outrun_native_runtime)
add_test(NAME title_movie_prompt COMMAND test_title_movie_prompt "${OR2_PC_ASSET_ROOT}")
set_tests_properties(title_movie_prompt PROPERTIES SKIP_RETURN_CODE 77)
add_executable(test_c2c_penalty_hud tests/test_c2c_penalty_hud.cpp)
target_link_libraries(test_c2c_penalty_hud PRIVATE outrun_native_runtime)
add_test(NAME c2c_penalty_hud COMMAND test_c2c_penalty_hud)
add_executable(test_c2c_stage_rows_bound tests/test_c2c_stage_rows_bound.cpp)
target_link_libraries(test_c2c_stage_rows_bound PRIVATE outrun_native_runtime)
add_test(NAME c2c_stage_rows_bound COMMAND test_c2c_stage_rows_bound)

# The full GAME/ETC animation banks are optional local reference data.
add_executable(test_retail_sprite_sequences tests/test_retail_sprite_sequences.cpp)
target_link_libraries(test_retail_sprite_sequences PRIVATE outrun_native_runtime)
if(OR2_ENHANCEMENTS AND NOT CMAKE_CROSSCOMPILING AND (WIN32 OR APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
  add_executable(menu_layout_preview tools/menu-layout-editor/native_preview.cpp)
  target_link_libraries(menu_layout_preview PRIVATE outrun_native_runtime)
  add_executable(test_menu_font tests/test_menu_font.cpp)
  target_link_libraries(test_menu_font PRIVATE outrun_native_runtime)
  add_test(NAME menu_font COMMAND test_menu_font)
endif()
add_test(NAME retail_sprite_sequences COMMAND test_retail_sprite_sequences "${OR2_PC_ASSET_ROOT}")
set_tests_properties(retail_sprite_sequences PROPERTIES SKIP_RETURN_CODE 77
    ENVIRONMENT "OR2_MUTE=1;SDL_AUDIODRIVER=dummy;SDL_VIDEODRIVER=dummy")

add_executable(test_mission_runtime tests/test_mission_runtime.cpp)
target_link_libraries(test_mission_runtime PRIVATE outrun_native_runtime)
add_test(NAME mission_runtime_projection COMMAND test_mission_runtime)

add_executable(test_texture_prefetch tests/test_texture_prefetch.cpp)
target_link_libraries(test_texture_prefetch PRIVATE outrun_native_runtime)
add_test(NAME texture_prefetch_race_budget COMMAND test_texture_prefetch)
# Port (R102): a file parsed / decoded ahead is the one the device creates
add_executable(test_texture_file_decoded tests/test_texture_file_decoded.cpp)
target_link_libraries(test_texture_file_decoded PRIVATE outrun_native_runtime)
add_test(NAME texture_file_decoded COMMAND test_texture_file_decoded)

if(Python3_Interpreter_FOUND)
  add_test(NAME runtime_log_failure_detection COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_runtime_log_audit.py)
endif()

add_executable(test_pedal_chain tests/test_pedal_chain.cpp src/input/dual_sense.cpp)
target_link_libraries(test_pedal_chain PRIVATE outrun_native_runtime)
add_test(NAME pedal_steering_input_chain COMMAND test_pedal_chain)

# Bounded shared history is serialized only after the frame loop.
add_executable(test_race_diagnostics tests/test_race_diagnostics.cpp)
target_include_directories(test_race_diagnostics PRIVATE src)
add_test(NAME race_diagnostic_history COMMAND test_race_diagnostics)

# The real C2C owner must supply the grip value to player physics.
add_executable(test_c2c_slip_binding tests/test_c2c_slip_binding.cpp)
target_link_libraries(test_c2c_slip_binding PRIVATE outrun_native_runtime)
add_test(NAME c2c_live_slip_binding COMMAND test_c2c_slip_binding)

add_executable(test_race_random_globals tests/test_race_random_globals.cpp)
target_link_libraries(test_race_random_globals PRIVATE outrun_native_runtime)
add_test(NAME race_random_globals COMMAND test_race_random_globals)

add_executable(test_race_manager_lazy_stage tests/test_race_manager_lazy_stage.cpp)
target_link_libraries(test_race_manager_lazy_stage PRIVATE outrun_native_runtime)
add_test(NAME race_manager_lazy_stage COMMAND test_race_manager_lazy_stage)

add_executable(test_profile_startup tests/test_profile_startup.cpp)
target_link_libraries(test_profile_startup PRIVATE outrun_native_runtime)
add_test(NAME profile_startup_constructors COMMAND test_profile_startup)

add_executable(test_audio_active_voices tests/test_audio_active_voices.cpp)
target_link_libraries(test_audio_active_voices PRIVATE outrun_native_runtime)
add_test(NAME audio_active_voices COMMAND test_audio_active_voices)

add_executable(test_sound_bank_ownership tests/test_sound_bank_ownership.cpp)
target_link_libraries(test_sound_bank_ownership PRIVATE outrun_native_runtime)
add_test(NAME sound_bank_file_ownership COMMAND test_sound_bank_ownership)
add_executable(test_bank_file_protocol tests/test_bank_file_protocol.cpp)
target_link_libraries(test_bank_file_protocol PRIVATE outrun_native_runtime)
add_test(NAME sound_bank_file_protocol COMMAND test_bank_file_protocol)

if(Python3_Interpreter_FOUND)
  add_test(NAME mirror_audit_value_arguments COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_mirror_audit.py)
endif()

if(Python3_Interpreter_FOUND)
  add_test(NAME integration_audit_evidence COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_integration_audit.py)
endif()

# Opt-in: OR2_EXE may otherwise be a data cache, not an executable. These
# comparisons require the hash-pinned unpacked PC executable and Linux x86-64.
option(OR2_ORIGINAL_CHAIN_TESTS "Register connected runtime vs original-code tests" OFF)
if(OR2_ORIGINAL_CHAIN_TESTS)
  if(NOT TARGET compare_pc OR NOT Python3_Interpreter_FOUND OR NOT OR2_EXE)
    message(FATAL_ERROR "Original chain tests require OR2_BUILD_PC_ORACLE, Python and the unpacked OR2_EXE")
  endif()
  add_test(NAME runtime_c2c_original_chain
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_pc_oracle.py ${OR2_EXE}
      --runner $<TARGET_FILE:compare_pc> --routine runtime_c2c_chain_probe
      --cases 100 --x87-control 0x007f --out ${CMAKE_BINARY_DIR}/audit/runtime-c2c-chain.json)
  set_tests_properties(runtime_c2c_original_chain PROPERTIES TIMEOUT 180
    ENVIRONMENT "OR2_MUTE=1;SDL_AUDIODRIVER=dummy;SDL_VIDEODRIVER=dummy")
endif()

# Whole-game retained lifecycle and audit evidence (no audio or GPU).
add_executable(test_game_sequences tests/test_game_sequences.cpp)
target_link_libraries(test_game_sequences PRIVATE outrun_native_runtime)
add_test(NAME all_variant_retained_sequences COMMAND test_game_sequences)
if(Python3_EXECUTABLE)
  add_test(NAME whole_game_audit_evidence COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_audit_game.py)
  add_test(NAME gameplay_trace_detector_controls COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gameplay_trace.py)
endif()

# Host scripted exit must complete without waiting for a frame counter wrap.
add_executable(test_host_exit tests/test_host_exit.cpp)
target_include_directories(test_host_exit PRIVATE tests/support/switch_host)
add_test(NAME host_scripted_exit_handshake COMMAND test_host_exit)

# Real ghost render bridge, including the original event-table boundary.
add_executable(test_ghost_display_bindings tests/test_ghost_display_bindings.cpp)
target_link_libraries(test_ghost_display_bindings PRIVATE outrun_native_runtime)
add_test(NAME ghost_display_owner_bindings COMMAND test_ghost_display_bindings)
add_executable(test_ghost_ranking_upload tests/test_ghost_ranking_upload.cpp)
target_link_libraries(test_ghost_ranking_upload PRIVATE outrun_native_runtime)
add_test(NAME ghost_ranking_upload_route COMMAND test_ghost_ranking_upload)

# All 37 mode states against the retained original dispatcher.
if(OR2_ORIGINAL_CHAIN_TESTS)
  add_test(NAME runtime_all_modes_original_chain
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/run_pc_oracle.py ${OR2_EXE}
      --runner $<TARGET_FILE:compare_pc> --routine runtime_mode_chain_probe --cases 8 --x87-control 0x007f
      --out ${CMAKE_CURRENT_BINARY_DIR}/audit/runtime-all-modes.json)
  set_tests_properties(runtime_all_modes_original_chain PROPERTIES TIMEOUT 180
    ENVIRONMENT "OR2_MUTE=1;SDL_AUDIODRIVER=dummy;SDL_VIDEODRIVER=dummy")
endif()

# Effective sprite traces preserve consumed layout and vertex differences.
add_executable(test_sprite_trace tests/test_sprite_trace.cpp)
add_test(NAME sprite_effective_trace_controls COMMAND test_sprite_trace)

if(Python3_EXECUTABLE)
  add_test(NAME translator_switch_bound_controls COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_switch_bounds.py)
endif()

# Apply the reference image after every root test has been registered.
# APPEND preserves each test's existing mute and platform settings.
if(OR2_EXE)
  get_property(_or2_tests DIRECTORY PROPERTY TESTS)
  foreach(_t IN LISTS _or2_tests)
    set_property(TEST ${_t} APPEND PROPERTY ENVIRONMENT "OR2_EXE=${OR2_EXE}")
  endforeach()
endif()

add_executable(test_bulk_sector_io tests/test_bulk_sector_io.cpp)
target_link_libraries(test_bulk_sector_io PRIVATE outrun_native_runtime)
add_test(NAME bulk_sector_io COMMAND test_bulk_sector_io)

add_executable(test_bulk_sound_buffers tests/test_bulk_sound_buffers.cpp)
target_link_libraries(test_bulk_sound_buffers PRIVATE outrun_native_runtime)
add_test(NAME bulk_sound_buffers COMMAND test_bulk_sound_buffers)

add_executable(test_bulk_voice_stop tests/test_bulk_voice_stop.cpp)
target_link_libraries(test_bulk_voice_stop PRIVATE outrun_native_runtime)
add_test(NAME bulk_voice_stop COMMAND test_bulk_voice_stop)

add_executable(test_bulk_stream_refill tests/test_bulk_stream_refill.cpp)
target_link_libraries(test_bulk_stream_refill PRIVATE outrun_native_runtime)
add_test(NAME bulk_stream_refill COMMAND test_bulk_stream_refill)

add_executable(test_bulk_sound_device tests/test_bulk_sound_device.cpp)
target_link_libraries(test_bulk_sound_device PRIVATE outrun_native_runtime)
add_test(NAME bulk_sound_device COMMAND test_bulk_sound_device)

add_executable(test_bulk_voice_control tests/test_bulk_voice_control.cpp)
target_link_libraries(test_bulk_voice_control PRIVATE outrun_native_runtime)
add_test(NAME bulk_voice_control COMMAND test_bulk_voice_control)

add_executable(test_bulk_network_lookup tests/test_bulk_network_lookup.cpp)
target_link_libraries(test_bulk_network_lookup PRIVATE outrun_native_runtime)
add_test(NAME bulk_network_lookup COMMAND test_bulk_network_lookup)

# Reviewed menu layouts: exercise actual owner navigation with user-provided retail data.
add_executable(test_menu_entries_bound tests/test_menu_entries_bound.cpp)
target_link_libraries(test_menu_entries_bound PRIVATE outrun_native_runtime)
add_test(NAME menu_entries_bound COMMAND test_menu_entries_bound)
add_executable(test_menu_runtime_owned tests/test_menu_runtime_owned.cpp)
target_link_libraries(test_menu_runtime_owned PRIVATE outrun_native_runtime)

# Default-Off ordered native pass protocol and portable source-bound helpers.
# Backend integration remains optional; these controls need no GPU or game assets.
add_executable(test_pc_native_pass_protocol tests/test_native_pass_protocol.cpp)
target_link_libraries(test_pc_native_pass_protocol PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME pc_native_pass_protocol COMMAND test_pc_native_pass_protocol)
add_executable(test_pc_native_pass_device_relay tests/test_native_pass_device_relay.cpp src/render/d3d9_relay.cpp)
target_link_libraries(test_pc_native_pass_device_relay PRIVATE outrun_native_runtime Threads::Threads)
add_test(NAME pc_native_pass_device_relay COMMAND test_pc_native_pass_device_relay)
add_executable(test_pc_native_pass_static_bounds tests/test_native_pass_static_bounds.cpp)
target_link_libraries(test_pc_native_pass_static_bounds PRIVATE outrun_native_runtime)
add_test(NAME pc_native_pass_static_bounds COMMAND test_pc_native_pass_static_bounds)

# The owned-asset queue oracle requires explicit PC root/queue/arcade root
# arguments and OR2_EXE. It is not an unconditional CTest or a game launch.
add_executable(test_pc_native_pass_queues tests/test_native_pass_queues.cpp)
target_sources(test_pc_native_pass_queues PRIVATE src/render/d3d9_relay.cpp)
target_link_libraries(test_pc_native_pass_queues PRIVATE outrun_native_runtime Threads::Threads)

add_executable(test_pc_native_pass_uniforms tests/test_native_pass_uniforms.cpp)
target_link_libraries(test_pc_native_pass_uniforms PRIVATE outrun_native_runtime)
add_test(NAME pc_native_pass_uniforms COMMAND test_pc_native_pass_uniforms)
