#pragma once
// Optional real-game corpus for the existing raw-x86 DrivingControl oracle.
// Every row retains the real caller inputs and the actual native output.
struct LiveDrivingFrame {
    std::array<std::uint32_t,6> meta{}; // tick, mode, variant, analogue, flags, Mu count
    std::array<float,11> values{};      // six resistance globals, reaction, four Mu results
    Fixture before,after;
};
std::vector<LiveDrivingFrame> load_live_driving_frames(const char* path){
    if(!path)return {};
    std::ifstream input(path,std::ios::binary);if(!input)throw std::runtime_error("live DrivingControl corpus unavailable");
    char magic[8];std::array<std::uint32_t,4> dims{};
    if(!input.read(magic,8)||std::memcmp(magic,"OR2DRV1\0",8)||!input.read(reinterpret_cast<char*>(dims.data()),16)||dims!=std::array<std::uint32_t,4>{1,event_size,work_size,parameter_size})
        throw std::runtime_error("invalid live DrivingControl header/layout");
    std::vector<LiveDrivingFrame> frames;
    auto fixture=[&](Fixture& f){return bool(input.read(reinterpret_cast<char*>(f.e.data()),f.e.size())&&input.read(reinterpret_cast<char*>(f.w.data()),f.w.size())&&input.read(reinterpret_cast<char*>(f.p.data()),f.p.size()));};
    auto relocate=[](Fixture& f){
        // Only the explicit parameter view and four embedded wheel pointers
        // change addresses. No floating value or output is resynchronized.
        f.ev().put32(0x2b4,P);
        for(unsigned k=0;k<4;++k)f.wk().put32(0x248+k*4,W+std::uint32_t(embedded_wheel_offsets[k]));
    };
    while(input.peek()!=std::char_traits<char>::eof()){
        LiveDrivingFrame row;
        if(frames.size()>=100000||!input.read(reinterpret_cast<char*>(row.meta.data()),24)||!input.read(reinterpret_cast<char*>(row.values.data()),44)||!fixture(row.before)||!fixture(row.after))
            throw std::runtime_error("truncated/oversized live DrivingControl corpus");
        if((row.meta[1]!=13u&&row.meta[1]!=16u)||row.meta[4]>=16u||row.meta[5]!=((row.meta[4]&8u)?4u:0u))throw std::runtime_error("invalid live DrivingControl flags or callback count");
        relocate(row.before);relocate(row.after);frames.push_back(std::move(row));
    }
    if(frames.empty())throw std::runtime_error("empty live DrivingControl corpus");return frames;
}
void live_driving_mu_values(const std::array<float,11>& values){
    // The original platform lookup returns the actual four recorded Mu values
    // in ST0, in wheel order. It replaces no game arithmetic.
    const auto block=RoadMuStubBlock+0x100u;
    if(mprotect(reinterpret_cast<void*>(RoadMuStubBlock),4096,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("live Mu stub RWX");
    auto* code=reinterpret_cast<std::uint8_t*>(std::uintptr_t(block));std::size_t n=0;
    auto emit=[&](std::initializer_list<std::uint8_t> b){for(auto x:b)code[n++]=x;};
    auto addr=[&](std::uint32_t a){std::memcpy(code+n,&a,4);n+=4;};
    emit({0xa1});addr(RoadMuStateBase+16); // mov eax,[index]
    emit({0xd9,0x04,0x85});addr(RoadMuStateBase+20); // fld [values+eax*4]
    emit({0xff,0x05});addr(RoadMuStateBase+16); // inc [index]
    emit({0xc3});
    *reinterpret_cast<std::uint32_t*>(RoadMuStateBase+16)=0;
    std::memcpy(reinterpret_cast<void*>(RoadMuStateBase+20),values.data()+7,16);
    if(mprotect(reinterpret_cast<void*>(RoadMuStubBlock),4096,PROT_READ|PROT_EXEC))throw std::runtime_error("live Mu stub RX");
}
