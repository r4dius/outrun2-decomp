#include "system/port_fault.hpp"
#ifdef OR2_FSR4_VULKAN
#include "enhancements/fsr4_vulkan.hpp"
#include "enhancements/fsr4_blobs.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <vector>

namespace outrun::enhancements {
namespace {
#define FSR4_DEVICE(X) \
 X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(BindBufferMemory) \
 X(AllocateMemory) X(FreeMemory) X(CreateImage) X(DestroyImage) X(GetImageMemoryRequirements) X(BindImageMemory) \
 X(CreateImageView) X(DestroyImageView) X(CreateSampler) X(DestroySampler) \
 X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreatePipelineLayout) X(DestroyPipelineLayout) \
 X(CreateShaderModule) X(DestroyShaderModule) X(CreateComputePipelines) X(DestroyPipeline) \
 X(CreateDescriptorPool) X(DestroyDescriptorPool) X(AllocateDescriptorSets) X(UpdateDescriptorSets) \
 X(CmdPipelineBarrier) X(CmdUpdateBuffer) X(CmdFillBuffer) X(CmdClearColorImage) \
 X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdDispatch) X(CmdWriteTimestamp)
void require(VkResult r,const char* what){if(r!=VK_SUCCESS)throw std::runtime_error(std::string(what)+": Vulkan "+std::to_string(r));}
unsigned div_up(unsigned n,unsigned d){return (n+d-1)/d;}
struct Constants {
    float inv_size[2],scale[2],inv_scale[2],jitter[2],mv_scale[2],tex_size[2],max_render[2],mv_jitter[2];
    unsigned width,height,reset,width_lr,height_lr;
    float exposure,previous_exposure;unsigned rcas_enabled;
    float sharpness,sharpen_enabled;unsigned padding[2],rcas_config[4];
};
static_assert(sizeof(Constants)==128&&offsetof(Constants,width)==64&&offsetof(Constants,rcas_config)==112,"AMD constant layout");
}
struct Fsr4Vulkan::Impl {
    explicit Impl(FsrVulkanDevice d):device(d){}
    FsrVulkanDevice device;
#define DECLARE(name) PFN_vk##name vk##name{};
    FSR4_DEVICE(DECLARE)
#undef DECLARE
    VkPhysicalDeviceMemoryProperties memory{};
    VkPhysicalDeviceProperties properties{};
    struct Buffer {VkBuffer buffer{};VkDeviceMemory memory{};VkDeviceSize bytes{};};
    struct Image {VkImage image{};VkImageView view{};VkDeviceMemory memory{};};
    struct Pass {VkDescriptorSetLayout descriptors{};VkPipelineLayout layout{};VkPipeline pipeline{};VkDescriptorSet set{};};
    std::array<Pass,15> passes{};
    Buffer scratch,initializer,weights,constants;
    Image history,recurrent,reprojected,result;
    std::vector<VkImageView> external_views;
    VkDescriptorPool pool{};VkSampler sampler{};
    Resolution max_render{},output{},tensor{};
    std::array<VkImage,5> input_handles{};
    bool initialized{},bound{},paired_dot{};float previous_exposure{1.f};
    ~Impl(){destroy();}
    void destroy(){
        if(!vkDestroyBuffer)return;
        const auto d=device.device;
        if(pool)vkDestroyDescriptorPool(d,pool,nullptr);
        for(auto& p:passes){
            if(p.pipeline)vkDestroyPipeline(d,p.pipeline,nullptr);
            if(p.layout)vkDestroyPipelineLayout(d,p.layout,nullptr);
            if(p.descriptors)vkDestroyDescriptorSetLayout(d,p.descriptors,nullptr);
        }
        for(auto view:external_views)vkDestroyImageView(d,view,nullptr);
        if(sampler)vkDestroySampler(d,sampler,nullptr);
        for(auto* image:{&history,&recurrent,&reprojected,&result}){
            if(image->view)vkDestroyImageView(d,image->view,nullptr);
            if(image->image)vkDestroyImage(d,image->image,nullptr);
            if(image->memory)vkFreeMemory(d,image->memory,nullptr);
        }
        for(auto* b:{&scratch,&initializer,&weights,&constants}){
            if(b->buffer)vkDestroyBuffer(d,b->buffer,nullptr);
            if(b->memory)vkFreeMemory(d,b->memory,nullptr);
        }
    }
    unsigned memory_type(unsigned bits){
        for(unsigned i=0;i<memory.memoryTypeCount;++i)
            if((bits&(1u<<i))&&(memory.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT))return i;
        throw std::runtime_error("FSR 4: no device-local memory type");
    }
    void create(Buffer& b,VkDeviceSize bytes,VkBufferUsageFlags usage){
        b.bytes=(bytes+3)&~VkDeviceSize(3);
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};info.size=b.bytes;info.usage=usage|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        require(vkCreateBuffer(device.device,&info,nullptr,&b.buffer),"FSR 4 buffer");
        VkMemoryRequirements requirements{};vkGetBufferMemoryRequirements(device.device,b.buffer,&requirements);
        VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};allocation.allocationSize=requirements.size;allocation.memoryTypeIndex=memory_type(requirements.memoryTypeBits);
        require(vkAllocateMemory(device.device,&allocation,nullptr,&b.memory),"FSR 4 buffer memory");
        require(vkBindBufferMemory(device.device,b.buffer,b.memory,0),"FSR 4 bind buffer");
    }
    VkImageView view(VkImage image,VkFormat format){
        VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};info.image=image;info.viewType=VK_IMAGE_VIEW_TYPE_2D;info.format=format;
        info.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};VkImageView v{};
        require(vkCreateImageView(device.device,&info,nullptr,&v),"FSR 4 view");return v;
    }
    void create(Image& image,VkFormat format){
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};info.imageType=VK_IMAGE_TYPE_2D;info.extent={output.width,output.height,1};
        info.format=format;info.mipLevels=info.arrayLayers=1;info.samples=VK_SAMPLE_COUNT_1_BIT;info.tiling=VK_IMAGE_TILING_OPTIMAL;
        info.usage=VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        require(vkCreateImage(device.device,&info,nullptr,&image.image),"FSR 4 image");
        VkMemoryRequirements requirements{};vkGetImageMemoryRequirements(device.device,image.image,&requirements);
        VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};allocation.allocationSize=requirements.size;allocation.memoryTypeIndex=memory_type(requirements.memoryTypeBits);
        require(vkAllocateMemory(device.device,&allocation,nullptr,&image.memory),"FSR 4 image memory");
        require(vkBindImageMemory(device.device,image.image,image.memory,0),"FSR 4 bind image");image.view=view(image.image,format);
    }
    void configure(Resolution render,Resolution size){
        if(!device.device||!device.instance||!device.get_device_proc||!device.get_instance_proc)throw std::runtime_error("FSR 4: missing Vulkan dispatch");
#define LOAD(name) vk##name=reinterpret_cast<PFN_vk##name>(device.get_device_proc(device.device,"vk" #name));if(!vk##name)throw std::runtime_error("FSR 4: missing vk" #name);
        FSR4_DEVICE(LOAD)
#undef LOAD
        auto mem=reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties>(device.get_instance_proc(device.instance,"vkGetPhysicalDeviceMemoryProperties"));
        auto props=reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(device.get_instance_proc(device.instance,"vkGetPhysicalDeviceProperties"));
        if(!mem||!props)throw std::runtime_error("FSR 4: missing physical-device dispatch");
        mem(device.physical,&memory);props(device.physical,&properties);
        if(auto props2=reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(device.get_instance_proc(device.instance,"vkGetPhysicalDeviceProperties2"))){
            VkPhysicalDeviceShaderIntegerDotProductProperties dot{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_PROPERTIES};
            VkPhysicalDeviceProperties2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};queried.pNext=&dot;props2(device.physical,&queried);
            paired_dot=!dot.integerDotProduct4x8BitPackedSignedAccelerated;
        }
        // Diagnostic override permits a byte-for-byte GPU comparison against
        // the original arithmetic; it never appears in the player's menu.
        if(const auto* override=std::getenv("OR2_FSR4_PACKED_DOT")){
            if(std::strcmp(override,"0")==0)paired_dot=false;
            else if(std::strcmp(override,"1")==0)paired_dot=true;
        }
        // Disable only the size override for A/B profiling on hardware.
        if(const auto* size=std::getenv("OR2_FSR4_SUBGROUP_SIZE"))
            if(std::strcmp(size,"0")==0)device.compute_subgroup_size=0;
        std::fprintf(stdout,"[fsr4] signed-dot=%s neural-subgroup=%u\n",paired_dot?"paired16":"driver",device.compute_subgroup_size);
        if(!render.width||!render.height||size.width<16||size.height<16||size.width>8192||size.height>8192||render.width>size.width||render.height>size.height)
            throw std::runtime_error("FSR 4: invalid dimensions");
        max_render=render;output=size;tensor={div_up(size.width,8)*8,div_up(size.height,8)*8};
        const VkDeviceSize arena=VkDeviceSize(tensor.width)*tensor.height*10;
        if(arena>properties.limits.maxStorageBufferRange||properties.limits.maxComputeSharedMemorySize<16384||properties.limits.maxComputeWorkGroupInvocations<256)
            throw std::runtime_error("FSR 4: compute limits do not support this output size");
        create(scratch,arena,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        create(initializer,fsr4::initializer_bytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        create(weights,sizeof(fsr4::pre_weights),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        create(constants,sizeof(Constants),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        create(history,VK_FORMAT_R16G16B16A16_SFLOAT);create(reprojected,VK_FORMAT_R16G16B16A16_SFLOAT);
        create(recurrent,VK_FORMAT_R8G8B8A8_UNORM);create(result,VK_FORMAT_R16G16B16A16_SFLOAT);
        VkSamplerCreateInfo sample{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sample.minFilter=sample.magFilter=VK_FILTER_LINEAR;sample.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;
        sample.addressModeU=sample.addressModeV=sample.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        require(vkCreateSampler(device.device,&sample,nullptr,&sampler),"FSR 4 sampler");
        const VkDescriptorPoolSize sizes[]{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,32},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,32},{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,32},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,32},{VK_DESCRIPTOR_TYPE_SAMPLER,4}};
        VkDescriptorPoolCreateInfo pool_info{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pool_info.maxSets=15;pool_info.poolSizeCount=5;pool_info.pPoolSizes=sizes;
        require(vkCreateDescriptorPool(device.device,&pool_info,nullptr,&pool),"FSR 4 descriptor pool");
        const VkSpecializationMapEntry entries[]{{0,0,4},{1,4,4}};
        const unsigned extent[]{tensor.width,tensor.height};VkSpecializationInfo specialization{2,entries,sizeof extent,extent};
        const auto* shaders=paired_dot?fsr4::paired_shaders:fsr4::shaders;
        for(unsigned i=0;i<passes.size();++i){auto& p=passes[i];const auto& shader=shaders[i];
            std::vector<VkDescriptorSetLayoutBinding> bindings;
            for(unsigned j=0;j<shader.count;++j)bindings.push_back({shader.bindings[j].slot,shader.bindings[j].type,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr});
            VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};layout.bindingCount=unsigned(bindings.size());layout.pBindings=bindings.data();
            require(vkCreateDescriptorSetLayout(device.device,&layout,nullptr,&p.descriptors),"FSR 4 descriptor layout");
            VkPipelineLayoutCreateInfo pipeline_layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pipeline_layout.setLayoutCount=1;pipeline_layout.pSetLayouts=&p.descriptors;
            require(vkCreatePipelineLayout(device.device,&pipeline_layout,nullptr,&p.layout),"FSR 4 pipeline layout");
            VkShaderModuleCreateInfo module_info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};module_info.codeSize=shader.bytes;module_info.pCode=shader.words;
            VkShaderModule module{};require(vkCreateShaderModule(device.device,&module_info,nullptr,&module),"FSR 4 shader");
            VkComputePipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};pipeline.layout=p.layout;
            pipeline.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_COMPUTE_BIT,module,shader.entry,i<14?&specialization:nullptr};
            VkPipelineShaderStageRequiredSubgroupSizeCreateInfoEXT subgroup{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO_EXT};
            // Pre/post processing and RCAS retain the driver's native choice.
            if(i>=1&&i<=12&&device.compute_subgroup_size){subgroup.requiredSubgroupSize=device.compute_subgroup_size;pipeline.stage.pNext=&subgroup;}
            const auto code=vkCreateComputePipelines(device.device,device.pipeline_cache,1,&pipeline,nullptr,&p.pipeline);vkDestroyShaderModule(device.device,module,nullptr);require(code,"FSR 4 compute pipeline");
            VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};allocation.descriptorPool=pool;allocation.descriptorSetCount=1;allocation.pSetLayouts=&p.descriptors;
            require(vkAllocateDescriptorSets(device.device,&allocation,&p.set),"FSR 4 descriptor set");
        }
    }
    void bind(const FsrVulkanInputs& input){
        const std::array<VkImage,5> handles{input.colour.image,input.depth.image,input.motion.image,input.output.image,input.reactive.image};
        if(bound){if(handles!=input_handles)throw std::runtime_error("FSR 4: reconfigure before replacing input images");return;}
        std::map<std::string,VkDescriptorImageInfo> images;
        auto external=[&](const char* name,const FsrVulkanImage& image,VkImageLayout layout){
            auto v=view(image.image,image.format);external_views.push_back(v);images[name]={VK_NULL_HANDLE,v,layout};
        };
        external("r_input_color",input.colour,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        external("r_depth",input.depth,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        external("r_velocity",input.motion,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        external("or2_reactive",input.reactive,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        external("rw_final_output_color",input.output,VK_IMAGE_LAYOUT_GENERAL);
        auto internal=[&](const char* name,const Image& image){images[name]={VK_NULL_HANDLE,image.view,VK_IMAGE_LAYOUT_GENERAL};};
        internal("r_history_color",history);internal("rw_history_color",history);
        internal("r_recurrent_0",recurrent);internal("rw_recurrent_0",recurrent);
        internal("r_reprojected_color",reprojected);internal("rw_reprojected_color",reprojected);
        internal("rw_mlsr_output_color",result);internal("r_rcas_input",result);
        images["g_history_sampler"]={sampler,VK_NULL_HANDLE,VK_IMAGE_LAYOUT_UNDEFINED};
        std::map<std::string,VkDescriptorBufferInfo> buffers{
            {"ScratchBuffer",{scratch.buffer,0,scratch.bytes}},{"InitializerBuffer",{initializer.buffer,0,initializer.bytes}},
            {"cbPass_Weights",{weights.buffer,0,weights.bytes}},{"MLSR_Optimized_Constants",{constants.buffer,0,constants.bytes}}};
        for(unsigned i=0;i<passes.size();++i){const auto& shader=fsr4::shaders[i];std::vector<VkWriteDescriptorSet> writes;
            for(unsigned j=0;j<shader.count;++j){const auto& b=shader.bindings[j];VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
                w.dstSet=passes[i].set;w.dstBinding=b.slot;w.descriptorCount=1;w.descriptorType=b.type;
                if(b.type==VK_DESCRIPTOR_TYPE_STORAGE_BUFFER||b.type==VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)w.pBufferInfo=&buffers.at(b.name);
                else w.pImageInfo=&images.at(b.name);
                writes.push_back(w);
            }
            vkUpdateDescriptorSets(device.device,unsigned(writes.size()),writes.data(),0,nullptr);
        }
        input_handles=handles;bound=true;
    }
    void barrier(VkCommandBuffer command,VkPipelineStageFlags src,VkPipelineStageFlags dst,VkAccessFlags from,VkAccessFlags to){
        VkMemoryBarrier memory_barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};memory_barrier.srcAccessMask=from;memory_barrier.dstAccessMask=to;
        vkCmdPipelineBarrier(command,src,dst,0,1,&memory_barrier,0,nullptr,0,nullptr);
    }
    void update(VkCommandBuffer command,const Buffer& buffer,const void* data,std::size_t bytes){
        const auto* p=static_cast<const std::uint8_t*>(data);
        for(std::size_t at=0;at<bytes;at+=65536)vkCmdUpdateBuffer(command,buffer.buffer,at,std::min<std::size_t>(65536,bytes-at),p+at);
    }
    void dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const FsrSettings& settings,const FsrVulkanInputs& input,Fsr4PassTiming timing){
        if(!pool||!command||settings.version!=FsrVersion::Fsr4Int8||frame.info.output!=output||frame.info.render.width>max_render.width||frame.info.render.height>max_render.height||!frame.info.motion_vectors_valid)
            throw std::runtime_error("FSR 4: invalid dispatch or configuration");
        for(const auto* image:{&input.colour,&input.depth,&input.motion,&input.reactive})
            if(!image->image||image->size!=frame.info.render)throw std::runtime_error("FSR 4: invalid input image size");
        if(!input.output.image||input.output.size!=output||input.output.format!=VK_FORMAT_R8G8B8A8_UNORM)throw std::runtime_error("FSR 4: output must be RGBA8 storage");
        bind(input);
        barrier(command,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
        if(!initialized){
            update(command,initializer,fsr4::initializers,fsr4::initializer_bytes);update(command,weights,fsr4::pre_weights,sizeof(fsr4::pre_weights));
            vkCmdFillBuffer(command,scratch.buffer,0,scratch.bytes,0);
            for(const auto* image:{&history,&recurrent,&reprojected,&result}){
                VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;b.newLayout=VK_IMAGE_LAYOUT_GENERAL;
                b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.image=image->image;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};b.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
                vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&b);
                VkClearColorValue zero{};vkCmdClearColorImage(command,image->image,VK_IMAGE_LAYOUT_GENERAL,&zero,1,&b.subresourceRange);
            }
        }
        Constants c{};c.width=output.width;c.height=output.height;c.reset=frame.reset||!initialized;c.width_lr=frame.info.render.width;c.height_lr=frame.info.render.height;
        c.exposure=frame.info.pre_exposure;c.previous_exposure=previous_exposure;c.sharpness=settings.sharpness;c.sharpen_enabled=settings.sharpening?1.f:0.f;
        for(unsigned i=0;i<2;++i){const auto out=i?c.height:c.width,render=i?c.height_lr:c.width_lr;
            c.inv_size[i]=1.f/out;c.scale[i]=float(out)/render;c.inv_scale[i]=float(render)/out;c.mv_scale[i]=1.f/render;
            c.tex_size[i]=float(out);c.max_render[i]=float(i?max_render.height:max_render.width);
        }
        c.jitter[0]=frame.jitter.x;c.jitter[1]=frame.jitter.y;
        const float sharp=std::exp2(2.f*std::clamp(settings.sharpness,0.f,1.f)-2.f);std::memcpy(c.rcas_config,&sharp,4);
        update(command,constants,&c,sizeof c);
        barrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT|VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                VK_ACCESS_TRANSFER_WRITE_BIT|VK_ACCESS_MEMORY_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_UNIFORM_READ_BIT);
        for(unsigned i=0;i<passes.size();++i){const auto& p=passes[i];unsigned x{},y{};
            if(i==0||i==13){x=div_up(tensor.width,16);y=div_up(tensor.height,16);}
            else if(i==14){x=div_up(output.width,8);y=div_up(output.height,8);}
            else{const unsigned scale=i<=2||i==12?2:i<=5||i==10||i==11?4:8;
                x=div_up(tensor.width/scale,i==9?8:64);y=i==9?div_up(tensor.height/scale,8):tensor.height/scale;
            }
            if(timing.pool)vkCmdWriteTimestamp(command,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,timing.pool,timing.first_query+i*2);
            vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_COMPUTE,p.pipeline);
            vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_COMPUTE,p.layout,0,1,&p.set,0,nullptr);
            vkCmdDispatch(command,x,y,1);
            if(timing.pool)vkCmdWriteTimestamp(command,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,timing.pool,timing.first_query+i*2+1);
            // Intermediate network passes only communicate with compute.
            // Keep read/write ordering without draining unrelated graphics.
            if(i+1<passes.size())
                barrier(command,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                        VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_SHADER_READ_BIT,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
            else
                barrier(command,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                        VK_ACCESS_SHADER_WRITE_BIT,VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT);
        }
        initialized=true;previous_exposure=frame.info.pre_exposure;
    }
};
Fsr4Vulkan::Fsr4Vulkan(FsrVulkanDevice device):impl_(std::make_unique<Impl>(device)){}
Fsr4Vulkan::~Fsr4Vulkan()=default;
bool Fsr4Vulkan::configure(Resolution render,Resolution output,std::string& error){
    error.clear();try{
        if(impl_->pool&&impl_->max_render==render&&impl_->output==output){
            // configure is called only after the caller retires GPU work.
            // Reuse the network pipelines when only render quality changed.
            for(auto view:impl_->external_views)impl_->vkDestroyImageView(impl_->device.device,view,nullptr);
            impl_->external_views.clear();impl_->bound=false;impl_->initialized=false;return true;
        }
        const auto started=std::chrono::steady_clock::now();
        auto next=std::make_unique<Impl>(impl_->device);next->configure(render,output);impl_=std::move(next);
        std::fprintf(stdout,"[fsr4] configured %ux%u, 15 pipelines, shared-cache=%u in %.3f ms\n",output.width,output.height,
                     impl_->device.pipeline_cache?1u:0u,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count());
        return true;}
    catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
bool Fsr4Vulkan::dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const FsrSettings& settings,const FsrVulkanInputs& input,std::string& error,Fsr4PassTiming timing){
    error.clear();try{impl_->dispatch(command,frame,settings,input,timing);return true;}
    catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
}
#endif
