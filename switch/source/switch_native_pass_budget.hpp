#pragma once
// PRIVATE proposal: source-only reservation ledger. It NEVER reads or mutates
// the render-thread upload arena. One fresh ledger belongs to one FrameRecord.
#include <array>
#include <atomic>
#include <cstdint>

namespace outrun::switch_runtime {
class SwitchNativePassBudget final {
public:
    static constexpr std::uint32_t SlotBytes=4u<<20;
    static constexpr std::uint32_t UploadAlignment=0x100u;
    static constexpr std::array<std::uint32_t,5> UploadSizes{{0x100u,0x200u,0x100u,0x1100u,0x100u}};
    static constexpr std::uint32_t PerGpuStep=0x1600u;
    static constexpr std::array<std::uint32_t,5> UploadSizesVs96{{0x100u,0x200u,0x100u,0x600u,0x100u}};
    static constexpr std::uint32_t PerGpuStepVs96=0xb00u;
    struct Snapshot {std::uint32_t reserved{},reservations{},refusals{},abandoned{},abandoned_reservations{};};
private:
    const std::uint32_t bytes_per_step_;
    mutable std::atomic<std::uint32_t> reserved_{0u},reservations_{0u},refusals_{0u},abandoned_{0u},abandoned_reservations_{0u};
public:
    explicit SwitchNativePassBudget(bool vs96=false)noexcept:bytes_per_step_(vs96?PerGpuStepVs96:PerGpuStep){}
    std::uint32_t bytes_per_step()const noexcept{return bytes_per_step_;}
    // Division bounds the product BEFORE multiplication, including uint64 max.
    // A declined request leaves the existing ledger and output token unchanged.
    bool reserve(std::uint64_t gpu_steps,std::uint32_t& token)const noexcept{
        if(!gpu_steps||gpu_steps>SlotBytes/bytes_per_step_){refusals_.fetch_add(1u,std::memory_order_relaxed);return false;}
        const auto bytes=std::uint32_t(gpu_steps)*bytes_per_step_;
        auto previous=reserved_.load(std::memory_order_relaxed);
        for(;;){
            if(previous>SlotBytes||bytes>SlotBytes-previous){refusals_.fetch_add(1u,std::memory_order_relaxed);return false;}
            if(reserved_.compare_exchange_weak(previous,previous+bytes,std::memory_order_relaxed))break;
        }
        token=bytes;reservations_.fetch_add(1u,std::memory_order_relaxed);return true;
    }
    // Cancellation is accounting ONLY. No refund can overwrite a later pass's
    // reservation or move the worker's arena cursor backwards.
    void abandon(std::uint32_t bytes)const noexcept{
        if(!bytes)return;
        abandoned_.fetch_add(bytes,std::memory_order_relaxed);
        abandoned_reservations_.fetch_add(1u,std::memory_order_relaxed);
    }
    Snapshot snapshot()const noexcept{
        return {reserved_.load(std::memory_order_relaxed),reservations_.load(std::memory_order_relaxed),
            refusals_.load(std::memory_order_relaxed),abandoned_.load(std::memory_order_relaxed),
            abandoned_reservations_.load(std::memory_order_relaxed)};
    }
};
static_assert(SwitchNativePassBudget::UploadSizes[0]+SwitchNativePassBudget::UploadSizes[1]+
    SwitchNativePassBudget::UploadSizes[2]+SwitchNativePassBudget::UploadSizes[3]+SwitchNativePassBudget::UploadSizes[4]==SwitchNativePassBudget::PerGpuStep);
static_assert((SwitchNativePassBudget::SlotBytes%SwitchNativePassBudget::UploadAlignment)==0u);
static_assert(SwitchNativePassBudget::UploadSizes[0]%SwitchNativePassBudget::UploadAlignment==0u&&
    SwitchNativePassBudget::UploadSizes[1]%SwitchNativePassBudget::UploadAlignment==0u&&
    SwitchNativePassBudget::UploadSizes[2]%SwitchNativePassBudget::UploadAlignment==0u&&
    SwitchNativePassBudget::UploadSizes[3]%SwitchNativePassBudget::UploadAlignment==0u&&
    SwitchNativePassBudget::UploadSizes[4]%SwitchNativePassBudget::UploadAlignment==0u);
}

static_assert(outrun::switch_runtime::SwitchNativePassBudget::PerGpuStepVs96==0xb00u);
