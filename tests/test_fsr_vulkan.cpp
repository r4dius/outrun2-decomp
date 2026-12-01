// Asset-free end-to-end GPU check: real AMD shaders, temporal dispatch and
// readback, including rejection, reset and context reconfiguration.
#include "enhancements/fsr_vulkan.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace outrun::enhancements;
static unsigned checks{},validation_errors{};
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
static void require(VkResult r,const char* what){check(r==VK_SUCCESS,what);}
static VKAPI_ATTR VkBool32 VKAPI_CALL validation(VkDebugUtilsMessageSeverityFlagBitsEXT severity,VkDebugUtilsMessageTypeFlagsEXT,const VkDebugUtilsMessengerCallbackDataEXT* data,void*){
    if(severity&VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT){++validation_errors;std::fprintf(stderr,"Vulkan validation: %s\n",data->pMessage);}return VK_FALSE;
}
struct Image {FsrVulkanImage description;VkDeviceMemory memory{};};
int main(){
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.apiVersion=VK_API_VERSION_1_2;
    VkInstanceCreateInfo instance_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};instance_info.pApplicationInfo=&app;
    const char* extensions[]{VK_EXT_DEBUG_UTILS_EXTENSION_NAME};instance_info.enabledExtensionCount=1;instance_info.ppEnabledExtensionNames=extensions;
    VkInstance instance{};require(vkCreateInstance(&instance_info,nullptr,&instance),"create instance");
    const auto create_debug=reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance,"vkCreateDebugUtilsMessengerEXT"));
    VkDebugUtilsMessengerEXT debug{};VkDebugUtilsMessengerCreateInfoEXT debug_info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    debug_info.messageSeverity=VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;debug_info.messageType=7;debug_info.pfnUserCallback=validation;
    if(create_debug)require(create_debug(instance,&debug_info,nullptr,&debug),"create debug messenger");
    unsigned count{};require(vkEnumeratePhysicalDevices(instance,&count,nullptr),"count devices");check(count>0,"GPU available");
    std::vector<VkPhysicalDevice> physicals(count);require(vkEnumeratePhysicalDevices(instance,&count,physicals.data()),"enumerate devices");
    VkPhysicalDevice physical=physicals.front();
    unsigned family=~0u;vkGetPhysicalDeviceQueueFamilyProperties(physical,&count,nullptr);std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical,&count,families.data());
    for(unsigned i=0;i<count;++i)if((families[i].queueFlags&(VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT))==(VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT)){family=i;break;}
    check(family!=~0u,"graphics and compute queue");
    VkPhysicalDeviceFeatures features{};vkGetPhysicalDeviceFeatures(physical,&features);
    VkDeviceQueueCreateInfo queue_info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};const float priority=1;
    queue_info.queueFamilyIndex=family;queue_info.queueCount=1;queue_info.pQueuePriorities=&priority;
    VkDeviceCreateInfo device_info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};device_info.queueCreateInfoCount=1;device_info.pQueueCreateInfos=&queue_info;device_info.pEnabledFeatures=&features;
    VkDevice device{};require(vkCreateDevice(physical,&device_info,nullptr,&device),"create device");
    VkQueue queue{};vkGetDeviceQueue(device,family,0,&queue);
    VkCommandPoolCreateInfo pool_info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pool_info.queueFamilyIndex=family;pool_info.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool pool{};require(vkCreateCommandPool(device,&pool_info,nullptr,&pool),"create pool");
    VkCommandBufferAllocateInfo allocate{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};allocate.commandPool=pool;allocate.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;allocate.commandBufferCount=1;
    VkCommandBuffer command{};require(vkAllocateCommandBuffers(device,&allocate,&command),"allocate command buffer");
    VkPhysicalDeviceMemoryProperties memory{};vkGetPhysicalDeviceMemoryProperties(physical,&memory);
    auto memory_type=[&](unsigned bits,VkMemoryPropertyFlags properties){
        for(unsigned i=0;i<memory.memoryTypeCount;++i)if((bits&(1u<<i))&&(memory.memoryTypes[i].propertyFlags&properties)==properties)return i;
        check(false,"memory type available");return 0u;
    };
    auto image=[&](Resolution size,VkFormat format){
        Image out;out.description.size=size;out.description.format=format;
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};info.imageType=VK_IMAGE_TYPE_2D;info.format=format;info.extent={size.width,size.height,1};
        info.mipLevels=1;info.arrayLayers=1;info.samples=VK_SAMPLE_COUNT_1_BIT;info.tiling=VK_IMAGE_TILING_OPTIMAL;
        info.usage=VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        require(vkCreateImage(device,&info,nullptr,&out.description.image),"create image");
        VkMemoryRequirements requirements{};vkGetImageMemoryRequirements(device,out.description.image,&requirements);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};alloc.allocationSize=requirements.size;alloc.memoryTypeIndex=memory_type(requirements.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        require(vkAllocateMemory(device,&alloc,nullptr,&out.memory),"allocate image memory");require(vkBindImageMemory(device,out.description.image,out.memory,0),"bind image memory");return out;
    };
    auto begin=[&]{require(vkResetCommandPool(device,pool,0),"reset pool");VkCommandBufferBeginInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};require(vkBeginCommandBuffer(command,&info),"begin recording");};
    auto submit=[&]{require(vkEndCommandBuffer(command),"end recording");VkSubmitInfo submit_info{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit_info.commandBufferCount=1;submit_info.pCommandBuffers=&command;
        require(vkQueueSubmit(queue,1,&submit_info,VK_NULL_HANDLE),"submit");require(vkQueueWaitIdle(queue),"test readback wait");};
    auto barrier=[&](VkImage im,VkImageLayout from,VkImageLayout to){
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.srcAccessMask=from==VK_IMAGE_LAYOUT_UNDEFINED?0:VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
        b.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;b.oldLayout=from;b.newLayout=to;
        b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.image=im;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&b);
    };
    const Resolution render{64,48},output{96,72};
    std::array<Image,4> images{image(render,VK_FORMAT_R8G8B8A8_UNORM),image(render,VK_FORMAT_R32_SFLOAT),image(render,VK_FORMAT_R32G32_SFLOAT),image(output,VK_FORMAT_R8G8B8A8_UNORM)};
    FsrVulkanInputs inputs{images[0].description,images[1].description,images[2].description,images[3].description,{},{}};
    begin();for(unsigned i=0;i<4;++i){
        barrier(images[i].description.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkClearColorValue colour{};if(i==0){colour.float32[0]=.2f;colour.float32[1]=.4f;colour.float32[2]=.6f;colour.float32[3]=1.f;}if(i==1)colour.float32[0]=.5f;
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};vkCmdClearColorImage(command,images[i].description.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&colour,1,&range);
        barrier(images[i].description.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,i==3?VK_IMAGE_LAYOUT_GENERAL:VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }submit();
    VkBufferCreateInfo buffer_info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};buffer_info.size=output.width*output.height*4;buffer_info.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer buffer{};require(vkCreateBuffer(device,&buffer_info,nullptr,&buffer),"create readback buffer");
    VkMemoryRequirements requirements{};vkGetBufferMemoryRequirements(device,buffer,&requirements);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};alloc.allocationSize=requirements.size;alloc.memoryTypeIndex=memory_type(requirements.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory buffer_memory{};require(vkAllocateMemory(device,&alloc,nullptr,&buffer_memory),"allocate readback memory");require(vkBindBufferMemory(device,buffer,buffer_memory,0),"bind readback memory");
    void* mapped{};require(vkMapMemory(device,buffer_memory,0,VK_WHOLE_SIZE,0,&mapped),"map readback");
    {
        Fsr31Vulkan fsr({device,physical,vkGetDeviceProcAddr,instance,vkGetInstanceProcAddr});std::string error;
        auto sdk_check=[&](bool ok){check(ok,error.c_str());};
        sdk_check(fsr.configure(render,output,error));
        FsrTemporal temporal;FsrSettings settings;settings.version=FsrVersion::Fsr31;
        FsrFrameInfo info;info.render=render;info.output=output;info.motion_vectors_valid=true;
        for(unsigned frame=0;frame<4;++frame){
            info.sequence=frame;info.camera_cut=frame==2;settings.sharpening=frame%2==0;FsrPreparedFrame prepared;
            sdk_check(temporal.prepare(info,prepared,error));
            begin();sdk_check(fsr.dispatch(command,prepared,settings,inputs,error));
            check(temporal.commit(prepared),"commit GPU frame");
            barrier(inputs.output.image,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={output.width,output.height,1};
            vkCmdCopyImageToBuffer(command,inputs.output.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buffer,1,&copy);
            barrier(inputs.output.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_IMAGE_LAYOUT_GENERAL);submit();
            const auto* pixels=static_cast<const unsigned char*>(mapped);
            for(unsigned y=8;y<output.height-8;++y)for(unsigned x=8;x<output.width-8;++x)for(unsigned c=0;c<3;++c)
                check(std::abs(int(pixels[(y*output.width+x)*4+c])-int((c+1)*51))<=4,"FSR reconstruction preserves constant colour");
        }
        FsrPreparedFrame prepared;info.sequence=4;check(temporal.prepare(info,prepared,error),"prepare rejection checks");
        settings.version=FsrVersion::Fsr4Int8;check(!fsr.dispatch(command,prepared,settings,inputs,error)&&!error.empty(),"FSR4 is not silently substituted");
        settings.version=FsrVersion::Fsr31;auto wrong=inputs;wrong.motion.image=VK_NULL_HANDLE;
        check(!fsr.dispatch(command,prepared,settings,wrong,error),"missing motion image rejected");
        sdk_check(fsr.configure({48,32},output,error)); // previous queue uses are complete
    }
    vkUnmapMemory(device,buffer_memory);vkDestroyBuffer(device,buffer,nullptr);vkFreeMemory(device,buffer_memory,nullptr);
    for(auto& im:images){vkDestroyImage(device,im.description.image,nullptr);vkFreeMemory(device,im.memory,nullptr);}
    vkDestroyCommandPool(device,pool,nullptr);vkDestroyDevice(device,nullptr);
    check(validation_errors==0,"no Vulkan validation errors");
    if(debug){const auto destroy=reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance,"vkDestroyDebugUtilsMessengerEXT"));destroy(instance,debug,nullptr);}
    vkDestroyInstance(instance,nullptr);std::printf("FSR 3.1 GPU: %u checks passed\n",checks);
}
