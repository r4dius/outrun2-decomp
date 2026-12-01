#pragma once
#include "driving/pc_course_environment.hpp"
#include "driving/pc_environment_blend.hpp"
#include "platform/course_world_runtime.hpp"
#include <array>
#include <string>
#include <vector>

namespace outrun::platform {
// Mutable original environment records owned independently of transport bytes.
// initialize() always starts from pristine source, preventing repeated transforms.
class CourseEnvironmentRuntime {
public:
    CourseEnvironmentRuntime()=default;
    CourseEnvironmentRuntime(const CourseEnvironmentRuntime&)=default;
    CourseEnvironmentRuntime& operator=(const CourseEnvironmentRuntime&)=default;
    CourseEnvironmentRuntime(CourseEnvironmentRuntime&& other) noexcept;
    CourseEnvironmentRuntime& operator=(CourseEnvironmentRuntime&& other) noexcept;
    bool admit_lane(std::uint32_t lane,const std::uint8_t* raw,std::size_t size,
                    CourseWorldSourceIdentity identity,std::string* error=nullptr);
    bool admit_absent_lane(std::uint32_t lane,std::string* error=nullptr);
    bool initialize(const std::array<std::uint8_t,64>& primary_matrix,
                    std::string* error=nullptr);
    void reset();
    bool inputs_ready() const;
    bool initialized() const {return initialized_;}
    bool lane_admitted(std::uint32_t lane) const;
    const std::vector<std::uint8_t>& payload(std::uint32_t lane) const;
    // The live records 44A8DF updates in place (44A520 fills a record on first use).
    std::vector<std::uint8_t>& records(std::uint32_t lane);
    const CourseWorldSourceIdentity& source_identity(std::uint32_t lane) const;
    const driving::PcEnvironmentLayout& layout() const {return layout_;}
private:
    std::array<std::vector<std::uint8_t>,3> source_{},runtime_{};
    std::array<CourseWorldSourceIdentity,3> identities_{};
    std::array<bool,3> admitted_{};
    driving::PcEnvironmentLayout layout_{};
    bool initialized_{};
};
} // namespace outrun::platform
