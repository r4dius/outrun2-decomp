#pragma once
// Strict test adapter: an unrequested foreign service is a test failure.
#include "platform/race_manager.hpp"
#include <stdexcept>
namespace manager_input_fixture {
using outrun::platform::RaceVec3;
using outrun::platform::RaceEventWork;
struct GuardServices:outrun::platform::RaceManagerServices {
    void pc_46fab0() override {throw std::logic_error("Unexpected manager service");}
    void pc_47dac0() override {throw std::logic_error("Unexpected manager service");}
    void pc_47dc00() override {throw std::logic_error("Unexpected manager service");}
    void pc_47ec00() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_44c2c0() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_43f860() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_48b1a0() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_43f960() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_456d60() override {throw std::logic_error("Unexpected manager service");}
    void pc_4f0dd0() override {throw std::logic_error("Unexpected manager service");}
    void pc_4f0e40() override {throw std::logic_error("Unexpected manager service");}
    void pc_456720(std::uint32_t packed_route) override {throw std::logic_error("Unexpected manager service");}
    void pc_4f2ac0() override {throw std::logic_error("Unexpected manager service");}
    void pc_4f2df0() override {throw std::logic_error("Unexpected manager service");}
    void pc_4f2b20(std::int32_t seconds) override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_45a2b0(std::uint8_t car) override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_55a930() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_48b350() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_46c500() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_44bec0() override {throw std::logic_error("Unexpected manager service");}
    void pc_409f90(std::uint32_t matrix) override {throw std::logic_error("Unexpected manager service");}
    void pc_40a240() override {throw std::logic_error("Unexpected manager service");}
    RaceVec3 pc_40a7d0(const std::uint8_t* point) override {throw std::logic_error("Unexpected manager service");}
    void pc_40a010() override {throw std::logic_error("Unexpected manager service");}
    void pc_44b900(std::uint32_t side) override {throw std::logic_error("Unexpected manager service");}
    void pc_46c410(std::uint32_t value) override {throw std::logic_error("Unexpected manager service");}
    void pc_46c400(std::uint32_t value) override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_44b7b0(std::uint32_t arg) override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_4957f0() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_48b310() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_495490() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_44bdd0() override {throw std::logic_error("Unexpected manager service");}
    void pc_495b60() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_495b10() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_495b70() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_495b30() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_4b00d0() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_4b0190() override {throw std::logic_error("Unexpected manager service");}
    void pc_4b0110(std::uint32_t key,std::uint32_t value) override {throw std::logic_error("Unexpected manager service");}
    void pc_48b3a0() override {throw std::logic_error("Unexpected manager service");}
    void pc_495610() override {throw std::logic_error("Unexpected manager service");}
    void pc_45a0a0() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_456d10() override {throw std::logic_error("Unexpected manager service");}
    void pc_456d20(std::uint32_t packed_route) override {throw std::logic_error("Unexpected manager service");}
    void pc_476760(RaceEventWork work) override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_456dc0(std::uint32_t count,std::uint32_t& key,std::uint32_t flag) override {throw std::logic_error("Unexpected manager service");}
    std::uint16_t pc_49b2d0() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_456d50() override {throw std::logic_error("Unexpected manager service");}
    std::int32_t pc_456d40() override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_456de0(std::int32_t time) override {throw std::logic_error("Unexpected manager service");}
    std::uint16_t pc_43d470(std::uint32_t course) override {throw std::logic_error("Unexpected manager service");}
    void pc_4aeef0(std::uint32_t a,std::uint32_t level,float ratio) override {throw std::logic_error("Unexpected manager service");}
    void pc_458450() override {throw std::logic_error("Unexpected manager service");}
    void pc_467190() override {throw std::logic_error("Unexpected manager service");}
    std::uint8_t pc_4962a0() override {throw std::logic_error("Unexpected manager service");}
    void pc_453080(std::uint32_t value) override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_4ef710() override {throw std::logic_error("Unexpected manager service");}
    void pc_465f20() override {throw std::logic_error("Unexpected manager service");}
    std::int32_t pc_44dc50(std::uint32_t key) override {throw std::logic_error("Unexpected manager service");}
    std::uint32_t pc_48b330() override {throw std::logic_error("Unexpected manager service");}
    void pc_48b340() override {throw std::logic_error("Unexpected manager service");}
    std::pair<float,float> pc_4a4440(std::uint32_t v,const std::uint8_t* a,const std::uint8_t* b) override {throw std::logic_error("Unexpected manager service");}
    void pc_48b3d0() override {throw std::logic_error("Unexpected manager service");}
    void pc_467e00() override {throw std::logic_error("Unexpected manager service");}
};
}
