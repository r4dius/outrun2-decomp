#pragma once
#if OR2_VITA_OPT
#include "platform/psp_stage_runtime.hpp"
#include <memory>
namespace outrun::vita_runtime {
// Native PSP stage data. Upload/patch once; each frame submits the selected section nodes.
class GxmPspRenderer {
public:
    GxmPspRenderer();
    ~GxmPspRenderer();
    void draw(const std::vector<platform::psp::Submission>&,unsigned width,unsigned height,float depth_bias);
private:
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
#endif
