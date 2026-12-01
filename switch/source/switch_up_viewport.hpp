#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace outrun::switch_runtime {
// DrawPrimitiveUP owns these temporary UI coordinates. A normal RHW draw
// supplies its actual viewport and full FFP constants before rasterization;
// the intermediate programmable-vertex fix is then dead. Half-resolution
// particles retain the original eager emissions and independent restoration.
template<class Device> class SwitchUpViewport {
public:
    SwitchUpViewport(Device& device,bool enabled,bool full_frame,bool defer):d(device),on(enabled),deferred(enabled&&defer),
        x(d.frame_x_),y(d.frame_y_),w(d.frame_w_),h(d.frame_h_){
        std::copy_n(d.viewport_,6,viewport.begin());
        if(!on)return;
        if(full_frame){
            d.frame_x_=d.frame_y_=0;d.frame_w_=d.output_w_;d.frame_h_=d.output_h_;d.ui_offset_=d.diagnostic_side();
            const std::uint32_t full[6]{0u,0u,d.pc_w_,d.pc_h_,0u,0x3f800000u};std::copy_n(full,6,d.viewport_);
        }else if(d.ui_side_>0.f&&d.viewport_[0]==0u&&d.viewport_[2]==d.pc_w_){
            d.frame_x_=0;d.frame_w_=d.ui_x_*2u+d.ui_w_;d.ui_offset_=d.ui_side_;
        }else{d.frame_x_=d.ui_x_;d.frame_w_=d.ui_w_;}
        if(!deferred)d.apply_viewport();
    }
    ~SwitchUpViewport(){if(on){
        d.frame_x_=x;d.frame_y_=y;d.frame_w_=w;d.frame_h_=h;
        std::copy(viewport.begin(),viewport.end(),d.viewport_);d.ui_offset_=0.f;d.apply_viewport();
    }}
    void restore_before_indexed(){if(!deferred)d.apply_viewport();}
    SwitchUpViewport(const SwitchUpViewport&)=delete;
    SwitchUpViewport& operator=(const SwitchUpViewport&)=delete;
private:
    Device& d;bool on,deferred;std::uint32_t x,y,w,h;std::array<std::uint32_t,6> viewport;
};
}
