#include "platform/course_environment_runtime.hpp"
#include "system/port_fault.hpp"
#include <algorithm>
#include <exception>
#include <stdexcept>
#include <utility>

namespace outrun::platform {
namespace {
bool reject(std::string* error,const char* message){if(error)*error=message;return false;}
driving::PcEnvironmentPayloads views(std::array<std::vector<std::uint8_t>,3>& data){
    return {{driving::Bytes(data[0].data(),data[0].size()),
             driving::Bytes(data[1].data(),data[1].size()),
             driving::Bytes(data[2].data(),data[2].size())}};
}
}
CourseEnvironmentRuntime::CourseEnvironmentRuntime(CourseEnvironmentRuntime&& other) noexcept {
    *this=std::move(other);
}
CourseEnvironmentRuntime& CourseEnvironmentRuntime::operator=(CourseEnvironmentRuntime&& other) noexcept {
    if(this==&other)return *this;
    source_=std::move(other.source_);runtime_=std::move(other.runtime_);
    identities_=other.identities_;admitted_=other.admitted_;
    layout_=other.layout_;initialized_=other.initialized_;
    other.reset();return *this;
}
bool CourseEnvironmentRuntime::admit_lane(std::uint32_t lane,const std::uint8_t* raw,
    std::size_t size,CourseWorldSourceIdentity identity,std::string* error){
    if(error)error->clear();
    if(lane>=3u||!raw||size<4u||size>2u*1024u*1024u)
        return reject(error,"environment source size/lane outside bounds");
    try {
        driving::Bytes header(const_cast<std::uint8_t*>(raw),size);
        if(header.u32(0u)!=size-4u||size==4u)
            return reject(error,"environment size prefix mismatch or empty payload");
        std::array<std::vector<std::uint8_t>,3> trial{};
        trial[lane].assign(raw+4u,raw+size);
        driving::inspect_course_environment(views(trial));
        source_[lane]=std::move(trial[lane]);identities_[lane]=identity;admitted_[lane]=true;
        runtime_={};layout_={};initialized_=false;
        return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();return reject(error,e.what());}
}
bool CourseEnvironmentRuntime::admit_absent_lane(std::uint32_t lane,std::string* error){
    if(error)error->clear();
    if(lane>=3u)return reject(error,"environment absent lane outside bounds");
    source_[lane].clear();identities_[lane]={};admitted_[lane]=true;
    runtime_={};layout_={};initialized_=false;return true;
}
bool CourseEnvironmentRuntime::initialize(const std::array<std::uint8_t,64>& matrix,
    std::string* error){
    if(error)error->clear();
    if(!inputs_ready())return reject(error,"environment lanes not yet admitted");
    try {
        auto candidate=source_;
        const auto layout=driving::course_environment_init_44a940(views(candidate),
            driving::Bytes(const_cast<std::uint8_t*>(matrix.data()),matrix.size()));
        runtime_=std::move(candidate);layout_=layout;initialized_=true;return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();return reject(error,e.what());}
}
void CourseEnvironmentRuntime::reset(){
    source_={};runtime_={};identities_={};admitted_={};layout_={};initialized_=false;
}
bool CourseEnvironmentRuntime::inputs_ready() const {
    return std::all_of(admitted_.begin(),admitted_.end(),[](bool value){return value;});
}
bool CourseEnvironmentRuntime::lane_admitted(std::uint32_t lane) const {
    return lane<3u&&admitted_[lane];
}
const std::vector<std::uint8_t>& CourseEnvironmentRuntime::payload(std::uint32_t lane) const {
    if(lane>=3u||!initialized_)throw std::logic_error("environment payload not initialized");
    return runtime_[lane];
}
// 44A940 / 44A8DF: the live records (44A520 fills one on first use).
std::vector<std::uint8_t>& CourseEnvironmentRuntime::records(std::uint32_t lane){
    if(lane>=3u||!initialized_)throw std::logic_error("environment records not initialized");
    return runtime_[lane];
}
const CourseWorldSourceIdentity& CourseEnvironmentRuntime::source_identity(std::uint32_t lane) const {
    if(!lane_admitted(lane))throw std::logic_error("environment source not admitted");
    return identities_[lane];
}
} // namespace outrun::platform
