#pragma once
#ifdef __SWITCH__
#include "switch_typed_frame.hpp"
#include "switch_native_frame_bindings.hpp"
#include "render/typed_viewport.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace outrun::switch_runtime {

// Swapchain and scene images are owned by the presenter. The native recorder
// borrows them for one frame, with a slot that the presenter has already waited.
class SwitchNativeFrameOutput {
public:
    struct View {
        std::uint32_t x{},y{},width{},height{};
        bool pillarbox_ui{};
        std::uint32_t ui_x{},ui_width{};
    };

    void begin(DkCmdBuf cmd,unsigned slot,const DkImage* colour,const DkImage* depth,DkMsMode samples,
               View view,std::uint32_t output_width,std::uint32_t output_height,float ui_side){
        ++context_.serial;
        context_.cmd=cmd;
        context_.bindings=&bindings_;
        invalidate_bindings();
        context_.slot=slot;
        context_.pc_w=640u;
        context_.pc_h=480u;
        context_.ui_side=ui_side;
        context_.output_w=output_width;
        context_.output_h=output_height;
        context_.full_frame_side=output_height?
            std::max(0.f,(float(output_width)*480.f/float(output_height)-640.f)*.5f):0.f;
        cancel_composite();
        select_images(colour,depth,samples,view);
        render::typed::scene_viewport()={{0u,0u,context_.pc_w,context_.pc_h}};
        bind_images();
    }

    void select_images(const DkImage* colour,const DkImage* depth,DkMsMode samples,View view){
        context_.colour=colour;
        context_.depth=depth;
        context_.ms=samples;
        context_.x=view.x;
        context_.y=view.y;
        context_.w=view.width;
        context_.h=view.height;
        context_.ui_rect=view.pillarbox_ui;
        context_.ui_x=view.ui_x;
        context_.ui_w=view.ui_width;
    }

    void end(){
        const auto cmd=context_.cmd;
        DkRasterizerState raster;dkRasterizerStateDefaults(&raster);raster.cullMode=DkFace_None;
        dkCmdBufBindRasterizerState(cmd,&raster);
        DkColorState colour;dkColorStateDefaults(&colour);dkCmdBufBindColorState(cmd,&colour);
        DkColorWriteState write;dkColorWriteStateDefaults(&write);dkCmdBufBindColorWriteState(cmd,&write);
        DkDepthStencilState depth;dkDepthStencilStateDefaults(&depth);dkCmdBufBindDepthStencilState(cmd,&depth);
        dkCmdBufSetDepthBias(cmd,0.f,0.f,0.f);
        context_.cmd=nullptr;
        invalidate_bindings();
        cancel_composite();
    }

    void retarget(const DkImage* colour,const DkImage* depth,View view){
        select_images(colour,depth,DkMsMode_1x,view);
        bind_images();
        dkCmdBufClearDepthStencil(context_.cmd,true,1.f,0xffu,0u);
    }

    void clear_output(){
        dkCmdBufClearColorFloat(context_.cmd,0,DkColorMask_RGBA,0.f,0.f,0.f,0.f);
    }

    bool active()const{return context_.cmd!=nullptr;}
    void invalidate_bindings(){bindings_.invalidate();}
#if OR2_GAMEPLAY_DIAGNOSTICS
    void report_bindings(std::FILE* out) const {bindings_.report(out);}
#endif

    bool describe(SwitchTypedFrame::Context& out) const {
        if(!active())return false;
        out=context_;
        return true;
    }

    float full_frame_side()const{return context_.full_frame_side;}

    bool defer_composite(const DkImage* image,unsigned mode,const float region[4]){
        if(!context_.cmd||!image)return false;
        composite_image_=image;
        composite_mode_=mode;
        std::copy_n(region,composite_region_.size(),composite_region_.begin());
        context_.composite_pending=true;
        return true;
    }

    const DkImage* take_composite(unsigned& mode,float region[4]){
        if(!composite_image_)return nullptr;
        mode=composite_mode_;
        std::copy(composite_region_.begin(),composite_region_.end(),region);
        context_.composite_pending=false;
        return std::exchange(composite_image_,nullptr);
    }

    void cancel_composite(){
        composite_image_=nullptr;
        context_.composite_pending=false;
    }

private:
    void bind_images(){
        DkImageView colour,depth;
        dkImageViewDefaults(&colour,context_.colour);
        dkImageViewDefaults(&depth,context_.depth);
        const auto cmd=context_.cmd;
        bindings_.bind_targets(cmd,&colour,context_.depth?&depth:nullptr);
        DkMultisampleState samples;dkMultisampleStateDefaults(&samples);
        samples.mode=samples.rasterizerMode=context_.ms;
        dkCmdBufBindMultisampleState(cmd,&samples);
        const auto& c=context_;
        const DkScissor scissor{c.x,c.y,c.w,c.h};
        dkCmdBufSetScissors(cmd,0,&scissor,1);
    }

    SwitchTypedFrame::Context context_{};
    SwitchNativeFrameBindings bindings_;
    const DkImage* composite_image_{};
    unsigned composite_mode_{};
    std::array<float,4> composite_region_{};
};

}
#endif
