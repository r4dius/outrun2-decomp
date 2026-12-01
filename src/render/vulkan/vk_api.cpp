#include "vk_api.hpp"
#include <cstdlib>
#include <stdexcept>
#include <string>
#ifdef OR2_PS5_PAYLOAD
extern "C" PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance, const char*);
#elif defined(_WIN32)
// Windows loads vulkan-1.dll at run time: without a Vulkan driver the game still
// starts (load_global throws, the port falls back to another API).
#include <windows.h>
#else
extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance, const char*);
#endif
namespace outrun::render::vulkan {
namespace {
PFN_vkVoidFunction instance_proc(VkInstance instance, const char* name) {
#ifdef OR2_PS5_PAYLOAD
    return ::vk_icdGetInstanceProcAddr(instance, name);
#elif defined(_WIN32)
    static const auto loader = [] {
        const HMODULE module = LoadLibraryW(L"vulkan-1.dll");
        return module ? reinterpret_cast<PFN_vkGetInstanceProcAddr>(reinterpret_cast<void*>(GetProcAddress(module, "vkGetInstanceProcAddr"))) : nullptr;
    }();
    if (!loader) throw std::runtime_error("Vulkan is not installed (vulkan-1.dll)");
    return loader(instance, name);
#else
    return ::vkGetInstanceProcAddr(instance, name);
#endif
}
template<class T> T checked(PFN_vkVoidFunction function, const char* name) {
    if (!function) throw std::runtime_error(std::string("Missing Vulkan entry point: ") + name);
    return reinterpret_cast<T>(function);
}
}
const char* env(const char* name) {
    // OR2_VK_CACHE for "VK_CACHE" (no doubled VK_), then OR2_PS5_VK_CACHE.
    const std::string plain = std::string(name).rfind("VK_", 0) == 0 ? name + 3 : name;
    for (const std::string& key : {"OR2_VK_" + plain, "OR2_PS5_" + std::string(name)}) {
        const auto* value = std::getenv(key.c_str());
        if (value && *value) return value;
    }
    return nullptr;
}
void require(VkResult result, const char* operation) {
    if (result != VK_SUCCESS) throw std::runtime_error(std::string(operation) + ": VkResult " + std::to_string(result));
}
PFN_vkVoidFunction VKAPI_CALL get_instance_proc_addr(VkInstance instance,const char* name){return instance_proc(instance,name);}
void load_global() { vkCreateInstance = checked<PFN_vkCreateInstance>(instance_proc(VK_NULL_HANDLE, "vkCreateInstance"), "vkCreateInstance"); }
void load_instance(VkInstance instance, bool display) {
#define LOAD(name) vk##name = checked<PFN_vk##name>(instance_proc(instance, "vk" #name), "vk" #name);
    OR2_VK_INSTANCE(LOAD)
#ifdef OR2_PS5_PAYLOAD
    if (display) { OR2_VK_DISPLAY(LOAD) }
#else
    if (display) { OR2_VK_SURFACE(LOAD) }
#endif
#undef LOAD
}
void load_device(VkDevice device, bool display) {
#define LOAD(name) vk##name = checked<PFN_vk##name>(vkGetDeviceProcAddr(device, "vk" #name), "vk" #name);
    OR2_VK_DEVICE(LOAD)
    if (display) { OR2_VK_SWAPCHAIN(LOAD) }
#undef LOAD
}
}
