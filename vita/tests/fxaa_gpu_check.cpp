// Standalone host Vulkan check of the production FXAA shader body. This runs
// small images through a compute entry point; no game or Vita emulator runs.
#include <vulkan/vulkan.h>
#include <array>
#include <vector>
#include <fstream>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <cstdio>
#define VK_OK(call) do{auto result=(call);if(result!=VK_SUCCESS)throw std::runtime_error(#call " failed: "+std::to_string(result));}while(0)
namespace {
constexpr unsigned W=64,H=48;
unsigned checks{};
void require(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
struct Buffer {VkBuffer handle{};VkDeviceMemory memory{};void* mapped{};};
}
int main(int argc,char** argv){try{
    require(argc==2,"shader SPIR-V argument required");
    VkInstanceCreateInfo instance_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};VkInstance instance;
    VK_OK(vkCreateInstance(&instance_info,nullptr,&instance));
    unsigned count=0;VK_OK(vkEnumeratePhysicalDevices(instance,&count,nullptr));require(count>0,"no Vulkan test device");
    std::vector<VkPhysicalDevice> devices(count);VK_OK(vkEnumeratePhysicalDevices(instance,&count,devices.data()));
    VkPhysicalDevice physical=devices.front();VkPhysicalDeviceProperties properties{};
    for(auto p:devices){vkGetPhysicalDeviceProperties(p,&properties);if(properties.deviceType==VK_PHYSICAL_DEVICE_TYPE_CPU){physical=p;break;}}
    vkGetPhysicalDeviceProperties(physical,&properties);
    vkGetPhysicalDeviceQueueFamilyProperties(physical,&count,nullptr);std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical,&count,families.data());unsigned family=0;
    while(family<count&&!(families[family].queueFlags&VK_QUEUE_COMPUTE_BIT))++family;require(family<count,"no compute queue");
    float priority=1;VkDeviceQueueCreateInfo queue_info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queue_info.queueFamilyIndex=family;queue_info.queueCount=1;queue_info.pQueuePriorities=&priority;
    VkDeviceCreateInfo device_info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};device_info.queueCreateInfoCount=1;device_info.pQueueCreateInfos=&queue_info;
    VkDevice device;VK_OK(vkCreateDevice(physical,&device_info,nullptr,&device));VkQueue queue;vkGetDeviceQueue(device,family,0,&queue);
    VkPhysicalDeviceMemoryProperties memory_properties;vkGetPhysicalDeviceMemoryProperties(physical,&memory_properties);
    auto allocate=[&](VkMemoryRequirements needs,VkMemoryPropertyFlags flags){
        unsigned index=0;while(index<memory_properties.memoryTypeCount&&(!(needs.memoryTypeBits&(1u<<index))||
            (memory_properties.memoryTypes[index].propertyFlags&flags)!=flags))++index;
        require(index<memory_properties.memoryTypeCount,"no compatible memory type");
        VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};info.allocationSize=needs.size;info.memoryTypeIndex=index;
        VkDeviceMemory memory;VK_OK(vkAllocateMemory(device,&info,nullptr,&memory));return memory;
    };
    auto buffer=[&](VkDeviceSize size,VkBufferUsageFlags usage){
        Buffer b;VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};info.size=size;info.usage=usage;
        VK_OK(vkCreateBuffer(device,&info,nullptr,&b.handle));VkMemoryRequirements needs;vkGetBufferMemoryRequirements(device,b.handle,&needs);
        b.memory=allocate(needs,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VK_OK(vkBindBufferMemory(device,b.handle,b.memory,0));VK_OK(vkMapMemory(device,b.memory,0,size,0,&b.mapped));return b;
    };
    auto upload=buffer(W*H*4,VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    auto output=buffer(W*H*4*sizeof(float),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    auto uniform=buffer(16,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    const float texel[4]{1.f/W,1.f/H,0,0};std::memcpy(uniform.mapped,texel,sizeof texel);
    VkImageCreateInfo image_info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};image_info.imageType=VK_IMAGE_TYPE_2D;image_info.format=VK_FORMAT_R8G8B8A8_UNORM;
    image_info.extent={W,H,1};image_info.mipLevels=1;image_info.arrayLayers=1;image_info.samples=VK_SAMPLE_COUNT_1_BIT;
    image_info.tiling=VK_IMAGE_TILING_OPTIMAL;image_info.usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
    VkImage image;VK_OK(vkCreateImage(device,&image_info,nullptr,&image));VkMemoryRequirements image_needs;vkGetImageMemoryRequirements(device,image,&image_needs);
    auto image_memory=allocate(image_needs,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);VK_OK(vkBindImageMemory(device,image,image_memory,0));
    VkImageViewCreateInfo view_info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};view_info.image=image;view_info.viewType=VK_IMAGE_VIEW_TYPE_2D;
    view_info.format=image_info.format;view_info.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};VkImageView view;
    VK_OK(vkCreateImageView(device,&view_info,nullptr,&view));
    VkSamplerCreateInfo sampler_info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sampler_info.magFilter=sampler_info.minFilter=VK_FILTER_LINEAR;
    sampler_info.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;sampler_info.addressModeU=sampler_info.addressModeV=sampler_info.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler;VK_OK(vkCreateSampler(device,&sampler_info,nullptr,&sampler));
    std::array<VkDescriptorSetLayoutBinding,3> bindings{{{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
        {1,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},{2,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}}};
    VkDescriptorSetLayoutCreateInfo layout_info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};layout_info.bindingCount=bindings.size();layout_info.pBindings=bindings.data();
    VkDescriptorSetLayout layout;VK_OK(vkCreateDescriptorSetLayout(device,&layout_info,nullptr,&layout));
    VkPipelineLayoutCreateInfo pipeline_layout_info{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pipeline_layout_info.setLayoutCount=1;pipeline_layout_info.pSetLayouts=&layout;
    VkPipelineLayout pipeline_layout;VK_OK(vkCreatePipelineLayout(device,&pipeline_layout_info,nullptr,&pipeline_layout));
    std::ifstream shader_file(argv[1],std::ios::binary|std::ios::ate);require(bool(shader_file),"missing shader");
    std::vector<unsigned> code(std::size_t(shader_file.tellg())/4);shader_file.seekg(0);shader_file.read(reinterpret_cast<char*>(code.data()),code.size()*4);
    VkShaderModuleCreateInfo module_info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};module_info.codeSize=code.size()*4;module_info.pCode=code.data();
    VkShaderModule module;VK_OK(vkCreateShaderModule(device,&module_info,nullptr,&module));
    VkComputePipelineCreateInfo pipeline_info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    pipeline_info.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_COMPUTE_BIT,module,"main",nullptr};pipeline_info.layout=pipeline_layout;
    VkPipeline pipeline;VK_OK(vkCreateComputePipelines(device,VK_NULL_HANDLE,1,&pipeline_info,nullptr,&pipeline));
    std::array<VkDescriptorPoolSize,3> sizes{{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}}};
    VkDescriptorPoolCreateInfo pool_info{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pool_info.maxSets=1;pool_info.poolSizeCount=sizes.size();pool_info.pPoolSizes=sizes.data();
    VkDescriptorPool pool;VK_OK(vkCreateDescriptorPool(device,&pool_info,nullptr,&pool));
    VkDescriptorSetAllocateInfo set_info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};set_info.descriptorPool=pool;set_info.descriptorSetCount=1;set_info.pSetLayouts=&layout;
    VkDescriptorSet set;VK_OK(vkAllocateDescriptorSets(device,&set_info,&set));
    VkDescriptorImageInfo descriptor_image{sampler,view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorBufferInfo descriptor_uniform{uniform.handle,0,16},descriptor_output{output.handle,0,W*H*4*sizeof(float)};
    std::array<VkWriteDescriptorSet,3> writes{};
    for(unsigned i=0;i<3;++i){writes[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;writes[i].dstSet=set;writes[i].dstBinding=i;writes[i].descriptorCount=1;writes[i].descriptorType=bindings[i].descriptorType;}
    writes[0].pImageInfo=&descriptor_image;writes[1].pBufferInfo=&descriptor_uniform;writes[2].pBufferInfo=&descriptor_output;
    vkUpdateDescriptorSets(device,writes.size(),writes.data(),0,nullptr);
    VkCommandPoolCreateInfo command_pool_info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};command_pool_info.queueFamilyIndex=family;command_pool_info.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool command_pool;VK_OK(vkCreateCommandPool(device,&command_pool_info,nullptr,&command_pool));
    VkCommandBufferAllocateInfo command_info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};command_info.commandPool=command_pool;command_info.commandBufferCount=1;command_info.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    VkCommandBuffer command;VK_OK(vkAllocateCommandBuffers(device,&command_info,&command));
    unsigned softened=0;
    for(unsigned pattern=0;pattern<5;++pattern){
        auto* input=static_cast<unsigned char*>(upload.mapped);
        for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
            const unsigned i=(y*W+x)*4;unsigned char value=64;
            if(pattern==1)value=x<W/2?0:255;
            if(pattern==2)value=x*H>y*W?255:0;
            if(pattern==3)value=126+((x+y)&1u);
            input[i]=input[i+1]=input[i+2]=value;input[i+3]=(x*7+y*3)&255;
            if(pattern==4){input[i]=y<H/2?255:0;input[i+1]=x>=W/2?255:0;input[i+2]=y>=H/2?255:0;}
        }
        VK_OK(vkResetCommandBuffer(command,0));VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};VK_OK(vkBeginCommandBuffer(command,&begin));
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};barrier.image=image;barrier.subresourceRange=view_info.subresourceRange;
        barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.oldLayout=pattern?VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:VK_IMAGE_LAYOUT_UNDEFINED;barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.srcAccessMask=pattern?VK_ACCESS_SHADER_READ_BIT:0;barrier.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(command,pattern?VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT:VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={W,H,1};
        vkCmdCopyBufferToImage(command,upload.handle,image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
        barrier.oldLayout=barrier.newLayout;barrier.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline_layout,0,1,&set,0,nullptr);vkCmdDispatch(command,(W+7)/8,(H+7)/8,1);
        VkMemoryBarrier visible{VK_STRUCTURE_TYPE_MEMORY_BARRIER};visible.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;visible.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&visible,0,nullptr,0,nullptr);
        VK_OK(vkEndCommandBuffer(command));VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&command;
        VK_OK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));VK_OK(vkQueueWaitIdle(queue));
        auto* result=static_cast<float*>(output.mapped);
        for(unsigned i=0;i<W*H*4;++i){require(std::isfinite(result[i])&&result[i]>=-0.0001f&&result[i]<=1.0001f,"invalid FXAA output");
            if((i&3u)==3u||pattern==0||pattern==1||pattern==3)
                require(std::fabs(result[i]-input[i]/255.f)<0.001f,"flat/axis/low-contrast/alpha preservation failed");
            if(pattern==2&&(i&3u)==0u&&result[i]>0.001f&&result[i]<0.999f)++softened;
        }
        if(pattern==4)for(unsigned p:{0u,W-1u,(H-1u)*W,W*H-1u})for(unsigned c=0;c<3;++c)
            require(std::fabs(result[p*4+c]-input[p*4+c]/255.f)<0.001f,"texture border wrapped");
    }
    require(softened>0,"diagonal edge received no antialiasing");
    std::printf("FXAA host GPU: %u checks passed on %s; %u diagonal pixels softened, flat/axis/low-contrast/alpha/borders preserved\n",checks,properties.deviceName,softened);
    vkDestroyCommandPool(device,command_pool,nullptr);vkDestroyDescriptorPool(device,pool,nullptr);vkDestroyPipeline(device,pipeline,nullptr);
    vkDestroyShaderModule(device,module,nullptr);vkDestroyPipelineLayout(device,pipeline_layout,nullptr);vkDestroyDescriptorSetLayout(device,layout,nullptr);
    vkDestroySampler(device,sampler,nullptr);vkDestroyImageView(device,view,nullptr);vkDestroyImage(device,image,nullptr);vkFreeMemory(device,image_memory,nullptr);
    for(auto b:{upload,output,uniform}){vkUnmapMemory(device,b.memory);vkDestroyBuffer(device,b.handle,nullptr);vkFreeMemory(device,b.memory,nullptr);}
    vkDestroyDevice(device,nullptr);vkDestroyInstance(instance,nullptr);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FXAA host GPU FAIL: %s\n",e.what());return 1;}}
