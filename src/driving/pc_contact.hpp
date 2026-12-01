#pragma once
#include "driving/pc_driving.hpp"
namespace outrun::driving {
// PC CalcContactMatrix 0x004A63C0 (aligned frame, body at 0x004A63CC); r009
// validates it through a harness-only stack wrapper and the symbolized Lindbergh twin.
void contact_matrix(Bytes work);
// PC MaximumVelocityCheck 0x004A65C0. Returns whether it clamped/adjusted state.
bool maximum_velocity_check(Bytes work);
}
