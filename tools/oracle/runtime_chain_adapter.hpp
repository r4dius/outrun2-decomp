#pragma once
#include <array>
#include <cstdint>
#include <memory>
// Diagnostic adapter to real runtime producers/consumers. No game boot,
// display, audio, physics retuning or replacement of the grip provider.
class RuntimeC2cChain {
public:
    static constexpr unsigned Base=0x3c100000,Size=0x10000;
    static constexpr unsigned Car=Base,Body=Base+0x2000,Params=Base+0x4000;
    static constexpr unsigned Object=Base+0x8000,Row=Base+0x8100,Record=Base+0x8200;
    RuntimeC2cChain();
    ~RuntimeC2cChain();
    void reset();
    void request(unsigned phase);
    void active(bool enabled);
    unsigned grip_bits() const;
    void step(bool historical_stale_copy=false);
    std::array<std::uint8_t,Size>& arena();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Complete mode dispatcher, with explicit opaque callback boundaries.
class RuntimeModeChain {
public:
    static constexpr unsigned Base=0x3c200000,Callbacks=Base+0x1000,Stride=0x80;
    static constexpr unsigned callback(unsigned mode,unsigned phase){return Callbacks+(mode*3+phase)*Stride;}
    RuntimeModeChain();~RuntimeModeChain();
    void initialize(const std::array<unsigned,7>&);
    void step(unsigned snapshot,int external_request,int fire_phase,unsigned callback_request,bool drop_callback_request=false);
    std::array<unsigned,7> state()const;
    std::array<unsigned,16> trace()const;
    unsigned fight_state(unsigned value,unsigned selection);
    unsigned frontend_gate(unsigned mode,unsigned variant,unsigned value);
private:struct Impl;std::unique_ptr<Impl> impl_;
};
