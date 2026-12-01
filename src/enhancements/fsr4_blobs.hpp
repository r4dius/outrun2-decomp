#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstddef>
namespace outrun::enhancements::fsr4 {
struct Binding {unsigned slot;VkDescriptorType type;const char* name;};
struct Shader {const std::uint32_t* words;std::size_t bytes;const char* entry;const Binding* bindings;unsigned count;};
extern const Shader shaders[15],paired_shaders[15];
extern const std::uint32_t pre_weights[256],initializers[];
extern const std::size_t initializer_bytes;
}
