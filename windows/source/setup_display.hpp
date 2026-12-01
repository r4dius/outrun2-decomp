#pragma once
// Windows display for the first-launch setup screen (system/setup_screen): the
// display class of the API the renderer uses, opened before it and closed after.
#include "renderer.hpp"
#include "system/setup_screen.hpp"
#include <memory>
namespace outrun::windows_runtime {
class SetupDisplay {
public:
    explicit SetupDisplay(RenderApi api);
    ~SetupDisplay();
    void show(const platform::SetupScreen& screen);
    void close();
    platform::SetupPlatform platform();
    struct Impl;
private:
    RenderApi api_;
    std::unique_ptr<Impl> impl_;
    bool failed_=false;
};
}
