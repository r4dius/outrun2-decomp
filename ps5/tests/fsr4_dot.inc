// Compare the production HLSL packed arithmetic with an independent
// scalar signed-byte reference. Cover all 4^8 signed endpoint combinations,
// random full-width packed words, and wrapped INT32 accumulators on the GPU.
static int test_fsr4_dot(const char* path){
    using namespace outrun::render::vulkan;
    vulkan::Context context(16,16,false);
    const auto vkCreateComputePipelines=reinterpret_cast<PFN_vkCreateComputePipelines>(vkGetDeviceProcAddr(context.device(),"vkCreateComputePipelines"));
    const auto vkCmdDispatch=reinterpret_cast<PFN_vkCmdDispatch>(vkGetDeviceProcAddr(context.device(),"vkCmdDispatch"));
    if(!vkCreateComputePipelines||!vkCmdDispatch)throw std::runtime_error("Missing compute test dispatch");
    struct Resources {
        VkDevice device{};VkBuffer buffer{};VkDeviceMemory memory{};VkShaderModule shader{};
        VkDescriptorSetLayout descriptors{};VkPipelineLayout layout{};VkPipeline pipeline{};VkDescriptorPool pool{};
        ~Resources(){
            if(pipeline)vkDestroyPipeline(device,pipeline,nullptr);
            if(pool)vkDestroyDescriptorPool(device,pool,nullptr);
            if(layout)vkDestroyPipelineLayout(device,layout,nullptr);
            if(descriptors)vkDestroyDescriptorSetLayout(device,descriptors,nullptr);
            if(shader)vkDestroyShaderModule(device,shader,nullptr);
            if(buffer)vkDestroyBuffer(device,buffer,nullptr);
            if(memory)vkFreeMemory(device,memory,nullptr);
        }
    } r;r.device=context.device();
    auto require=[](VkResult result){if(result!=VK_SUCCESS)throw std::runtime_error("INT8 GPU test Vulkan error: "+std::to_string(result));};
    std::FILE* file=std::fopen(path,"rb");if(!file)throw std::runtime_error("Missing INT8 test shader");
    std::fseek(file,0,SEEK_END);const auto size=std::ftell(file);std::rewind(file);
    if(size<=0||size%4){std::fclose(file);throw std::runtime_error("Invalid INT8 test shader");}
    std::vector<std::uint32_t> words(std::size_t(size)/4);const auto read=std::fread(words.data(),1,std::size_t(size),file);std::fclose(file);
    if(read!=std::size_t(size))throw std::runtime_error("Truncated INT8 test shader");
    constexpr unsigned count=131072;constexpr VkDeviceSize bytes=VkDeviceSize(count)*16;
    VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};b.size=bytes;b.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    require(vkCreateBuffer(r.device,&b,nullptr,&r.buffer));VkMemoryRequirements requirements{};vkGetBufferMemoryRequirements(r.device,r.buffer,&requirements);
    VkPhysicalDeviceMemoryProperties properties{};vkGetPhysicalDeviceMemoryProperties(context.physical(),&properties);
    unsigned type=properties.memoryTypeCount;
    for(unsigned i=0;i<properties.memoryTypeCount;++i)if((requirements.memoryTypeBits&(1u<<i))&&
        (properties.memoryTypes[i].propertyFlags&(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))==
        (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)){type=i;break;}
    if(type==properties.memoryTypeCount)throw std::runtime_error("No coherent INT8 test memory");
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};allocation.allocationSize=requirements.size;allocation.memoryTypeIndex=type;
    require(vkAllocateMemory(r.device,&allocation,nullptr,&r.memory));require(vkBindBufferMemory(r.device,r.buffer,r.memory,0));
    void* mapped{};require(vkMapMemory(r.device,r.memory,0,VK_WHOLE_SIZE,0,&mapped));auto* values=static_cast<std::array<std::uint32_t,4>*>(mapped);
    std::uint32_t rng=0x31974268;auto random=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
    constexpr int endpoints[]{-128,-1,1,127};
    for(unsigned i=0;i<count;++i){auto& v=values[i];v={};
        if(i<65536){for(unsigned lane=0;lane<4;++lane){
            v[0]|=(std::uint32_t(endpoints[(i>>(lane*2))&3])&255u)<<(lane*8);
            v[1]|=(std::uint32_t(endpoints[(i>>(8+lane*2))&3])&255u)<<(lane*8);}}
        else{v[0]=random();v[1]=random();}
        v[2]=i%4==0?0:i%4==1?0x7fffffff:i%4==2?0x80000000:random();
    }
    VkShaderModuleCreateInfo s{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};s.codeSize=words.size()*4;s.pCode=words.data();require(vkCreateShaderModule(r.device,&s,nullptr,&r.shader));
    VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
    VkDescriptorSetLayoutCreateInfo d{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};d.bindingCount=1;d.pBindings=&binding;require(vkCreateDescriptorSetLayout(r.device,&d,nullptr,&r.descriptors));
    VkPipelineLayoutCreateInfo l{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};l.setLayoutCount=1;l.pSetLayouts=&r.descriptors;require(vkCreatePipelineLayout(r.device,&l,nullptr,&r.layout));
    const VkSpecializationMapEntry entry{2,0,4};const VkBool32 enabled=VK_TRUE;const VkSpecializationInfo spec{1,&entry,4,&enabled};
    VkComputePipelineCreateInfo p{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};p.layout=r.layout;
    p.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_COMPUTE_BIT,r.shader,"main",&spec};
    require(vkCreateComputePipelines(r.device,VK_NULL_HANDLE,1,&p,nullptr,&r.pipeline));
    VkDescriptorPoolSize pool_size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pool.maxSets=1;pool.poolSizeCount=1;pool.pPoolSizes=&pool_size;
    require(vkCreateDescriptorPool(r.device,&pool,nullptr,&r.pool));
    VkDescriptorSetAllocateInfo sets{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};sets.descriptorPool=r.pool;sets.descriptorSetCount=1;sets.pSetLayouts=&r.descriptors;VkDescriptorSet set{};require(vkAllocateDescriptorSets(r.device,&sets,&set));
    VkDescriptorBufferInfo buffer{r.buffer,0,bytes};VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};write.dstSet=set;write.dstBinding=0;write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;write.pBufferInfo=&buffer;vkUpdateDescriptorSets(r.device,1,&write,0,nullptr);
    const auto command=context.commands();VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};barrier.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_HOST_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&barrier,0,nullptr,0,nullptr);
    vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_COMPUTE,r.pipeline);vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_COMPUTE,r.layout,0,1,&set,0,nullptr);vkCmdDispatch(command,count/64,1,1);
    barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&barrier,0,nullptr,0,nullptr);context.finish();
    for(unsigned i=0;i<count;++i){const auto& v=values[i];auto expected=v[2];
        for(unsigned lane=0;lane<4;++lane){const int a=(v[0]>>(8*lane))&255u,b=(v[1]>>(8*lane))&255u;
            expected+=std::uint32_t((a>=128?a-256:a)*(b>=128?b-256:b));}
        if(v[3]!=expected)throw std::runtime_error("INT8 GPU arithmetic mismatch at input "+std::to_string(i));
    }
    vkUnmapMemory(r.device,r.memory);std::printf("%u exact signed INT8 GPU comparisons passed\n",count);return 0;
}
