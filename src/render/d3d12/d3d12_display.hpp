#pragma once
#include "d3d12_context.hpp"
#include "platform/mesh_preview_pack.hpp"
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace outrun::render {
// The composed frame on the window's swap chain, the same interface as
// D3D11Display and VulkanDisplay. The device, queue and swap chain belong to
// the process (d3d12::Graphics): the setup screen and the game renderer open
// one after the other.
class D3D12Display {
public:
    using Image=d3d12::Image;
    bool open(unsigned width,unsigned height,std::string& error);
    void set_frame(unsigned width,unsigned height){width_=width;height_=height;}
    void clear();
    Image* texels(const void* key,platform::MeshPreviewTextureFormat,unsigned,unsigned,const std::vector<std::uint8_t>&);
    void quad(const std::array<platform::MeshPreviewVertex,4>&,Image* texture,unsigned,unsigned);
    void rgba(const void* key,const std::uint8_t* bytes,unsigned,unsigned,int,int,int,int);
    void pc_frame(Image* texture,int x,int y,int width,int height);
    bool present(std::string& error);
private:
    Image* upload(const void*,const std::uint8_t*,unsigned,unsigned,bool);
    void rectangle(Image*,int,int,int,int);
    void set_state(bool opaque);
    std::map<const void*,std::unique_ptr<Image>> images_;
    unsigned width_{},height_{};
    d3d12::ComPtr<ID3DBlob> vertex_,pixel_;
    ID3D12PipelineState* blend_{};ID3D12PipelineState* opaque_{};
    D3D12_VIEWPORT viewport_{};unsigned state_generation_{~0u};bool state_opaque_{};
};
}
