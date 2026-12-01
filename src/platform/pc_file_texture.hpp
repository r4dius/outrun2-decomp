#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_dds.hpp"
#include "platform/load_operation_trace.hpp"
#include "render/typed_backend.hpp"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace outrun::render {class PreparedPmtMip;}

namespace outrun::platform {
// Port (R98): a file texture parsed (pc_d3dx_texture_from_file) and, for the formats a GPU device does not
// keep as they are (RGBA8 files, BC levels not in whole blocks), its RGBA8 levels decoded (pc_dds_rgba) on a
// worker as the game creates it (render/d3d9_relay.cpp); the device's creation takes the result, or does the
// work itself if the worker has not started it (pc_take_texture_file). The same code either way.
struct PcDecodedTextureFile {
    LoadTraceContext trace;
    PcTextureFileRequest request;                         // its data: bytes'
    std::shared_ptr<const std::vector<std::uint8_t>> bytes;
    std::mutex lock;std::condition_variable done;unsigned state{};   // 0 queued, 1 being decoded, 2 done
    bool ok{};std::string error;
    PcDdsTexture texture;std::vector<std::vector<std::vector<std::uint8_t>>> rgba;   // [face][level]
    std::shared_ptr<const render::PreparedPmtMip> native_mip;
};
void pc_decode_texture_file(PcDecodedTextureFile&,bool prepare_device_texels=true); // state 1 -> 2 is the caller's
bool pc_take_texture_file(PcDecodedTextureFile&);         // the worker's result, or the work done here; false: ok is false
// Port (R102): a device's file texture parsed: q.decoded's (taken: its texture moved out) when the request has one, else
// pc_d3dx_texture_from_file here. Every device parses its files through it (tools/check_device_wrappers.py).
bool pc_texture_file_parse(const PcTextureFileRequest& q,PcDdsTexture& out,std::string& error);
render::typed::ImportedTexture pc_load_native_file_texture(render::typed::Resources&,const PcTextureFileRequest&);
std::uint32_t pc_create_sampled_file_texture(PcSceneServices&,PcTextureFileRequest,
                                             std::shared_ptr<const std::vector<std::uint8_t>> file={});
}
