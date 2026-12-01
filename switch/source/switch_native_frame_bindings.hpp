#pragma once
#include <deko3d.h>
#include <cstdint>
#include <cstdio>

namespace outrun::switch_runtime {

// Render-thread state for the presenter's active command buffer. Copy and
// postprocess commands which bypass this state invalidate it before reuse.
class SwitchNativeFrameBindings {
public:
    void invalidate(){
        target_command_=nullptr;
        descriptor_command_=nullptr;
    }

    bool bind_targets(DkCmdBuf command,const DkImageView* colour,const DkImageView* depth){
        if(command==target_command_&&matches(colour_,colour)&&matches(depth_,depth)){
#if OR2_GAMEPLAY_DIAGNOSTICS
            ++reused_;
#endif
            return false;
        }

        const DkImageView* colours[]{colour};
        dkCmdBufBindRenderTargets(command,colours,colour?1u:0u,depth);
        target_command_=command;
        colour_=colour?*colour:DkImageView{};
        depth_=depth?*depth:DkImageView{};
#if OR2_GAMEPLAY_DIAGNOSTICS
        ++issued_;
#endif
        return true;
    }

    void bind_descriptors(DkCmdBuf command,DkGpuAddr images,std::uint32_t image_count,
                          DkGpuAddr samplers,std::uint32_t sampler_count){
        const bool new_command=descriptor_command_!=command;
        const DescriptorSet image_set{images,image_count},sampler_set{samplers,sampler_count};
        const bool bind_images=new_command||!(image_set==images_);
        const bool bind_samplers=new_command||!(sampler_set==samplers_);
        if(bind_images)dkCmdBufBindImageDescriptorSet(command,images,image_count);
        if(bind_samplers)dkCmdBufBindSamplerDescriptorSet(command,samplers,sampler_count);
        descriptor_command_=command;
        images_=image_set;
        samplers_=sampler_set;
#if OR2_GAMEPLAY_DIAGNOSTICS
        const unsigned issued=unsigned(bind_images)+unsigned(bind_samplers);
        descriptor_issued_+=issued;
        descriptor_reused_+=2u-issued;
#endif
    }

#if OR2_GAMEPLAY_DIAGNOSTICS
    void report(std::FILE* out)const {
        std::fprintf(out,"[native target binds] issued=%llu reused=%llu\n",
            static_cast<unsigned long long>(issued_),static_cast<unsigned long long>(reused_));
        std::fprintf(out,"[native descriptor set binds] issued=%llu reused=%llu\n",
            static_cast<unsigned long long>(descriptor_issued_),static_cast<unsigned long long>(descriptor_reused_));
    }
#endif

private:
    static bool matches(const DkImageView& current,const DkImageView* next){
        if(!next)return current.pImage==nullptr;
        return current.pImage==next->pImage&&current.type==next->type&&current.format==next->format&&
               current.swizzle[0]==next->swizzle[0]&&current.swizzle[1]==next->swizzle[1]&&
               current.swizzle[2]==next->swizzle[2]&&current.swizzle[3]==next->swizzle[3]&&
               current.dsSource==next->dsSource&&current.layerOffset==next->layerOffset&&
               current.layerCount==next->layerCount&&current.mipLevelOffset==next->mipLevelOffset&&
               current.mipLevelCount==next->mipLevelCount;
    }

    struct DescriptorSet {
        DkGpuAddr address{};
        std::uint32_t count{};
        bool operator==(const DescriptorSet& other)const {
            return address==other.address&&count==other.count;
        }
    };
    DkCmdBuf target_command_{},descriptor_command_{};
    DkImageView colour_{},depth_{};
    DescriptorSet images_{},samplers_{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::uint64_t issued_{},reused_{};
    std::uint64_t descriptor_issued_{},descriptor_reused_{};
#endif
};

inline void bind_frame_descriptors(SwitchNativeFrameBindings* bindings,DkCmdBuf command,
                                    DkGpuAddr images,std::uint32_t image_count,DkGpuAddr samplers,std::uint32_t sampler_count){
    if(bindings)bindings->bind_descriptors(command,images,image_count,samplers,sampler_count);
    else{
        dkCmdBufBindImageDescriptorSet(command,images,image_count);
        dkCmdBufBindSamplerDescriptorSet(command,samplers,sampler_count);
    }
}

}
