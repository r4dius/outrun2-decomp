// macOS adaptation of ps5/source/sdl_backend.hpp; reference baseline remains unchanged.
#pragma once
#include "platform/mesh_preview_pack.hpp"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <chrono>
struct SDL_Window;struct SDL_Renderer;struct SDL_Texture;
namespace outrun::mac_runtime {
// Width / height of the main display's desktop mode (16/9 when unknown).
float desktop_aspect();
class SdlDisplay {
public:
    ~SdlDisplay();
    bool open(unsigned width,unsigned height,std::string& error);
    // The composed frame's logical size (its shape: the bars on an output of another shape);
    // wider than 16:9 for the 21:9 / 32:9 screens (enhancements/video.hpp).
    void set_frame(unsigned width,unsigned height);
    void clear();
    SDL_Texture* texels(const void* key,platform::MeshPreviewTextureFormat,unsigned w,unsigned h,const std::vector<std::uint8_t>&);
    void quad(const std::array<platform::MeshPreviewVertex,4>&,SDL_Texture*,unsigned,unsigned);
    void rgba(const void* key,const std::uint8_t* bytes,unsigned w,unsigned h,int x,int y,int width,int height,bool opaque=false);
    bool present(std::string& error);
    bool read_pixels(std::vector<std::uint8_t>& pixels,std::string& error);
    void* metal_layer()const;                         // CAMetalLayer of the SDL renderer
    static void* metal_encoder(void* display);        // its current render pass (flushes queued SDL draws)
    // Output pixels of a logical rectangle (SDL logical size: scale and letterbox).
    void logical_to_output(int x,int y,int width,int height,float& px,float& py,float& pw,float& ph)const;
private:
    SDL_Texture* upload(const void* key,const std::uint8_t*,unsigned,unsigned,bool update);
    struct Image {SDL_Texture* texture{};unsigned width{},height{};};
    SDL_Window* window_{};SDL_Renderer* renderer_{};
    std::map<const void*,Image> textures_;
    unsigned width_{},height_{};
    std::chrono::steady_clock::time_point next_frame_{};
};
}
