if(only=="runtime_c2c_chain_probe"){
    // Original producer -> original global getter -> original SlipAngleCtrl,
    // against real native owner -> real production input provider -> native
    // SlipAngleCtrl. State survives actions/ticks, including a request start,
    // request end, RETRY reset and gate changes. No service capture stub.
    // Other probes patch original call sites. This chain must not inherit
    // those substitutions: restore every executable section from the pinned
    // input before running any original producer or consumer.
    const Bytes image(file.data(),file.size());const unsigned nt=image.u32(0x3c),opt=nt+24;
    const unsigned image_base=image.u32(opt+28),table=opt+std::uint16_t(image.i16(nt+20));
    for(unsigned n=0;n<std::uint16_t(image.i16(nt+6));++n){
        const unsigned section=table+n*40;
        if(!(image.u32(section+36)&0x20000000u))continue;
        const unsigned va=image_base+image.u32(section+12),raw=image.u32(section+20),size=image.u32(section+16);
        const unsigned span=(std::max(size,image.u32(section+8))+4095u)&~4095u;
        if(mprotect(reinterpret_cast<void*>(va),span,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("restore original text protection");
        image.check(raw,size);std::memcpy(reinterpret_cast<void*>(va),image.data()+raw,size);
    }
    constexpr unsigned B=0x7f9460;
    using Chain=RuntimeC2cChain;
    map_at(Chain::Base,Chain::Size,PROT_READ|PROT_WRITE|PROT_EXEC);
    if(mprotect(reinterpret_cast<void*>(0x7f9000),0x8000,PROT_READ|PROT_WRITE))throw std::runtime_error("C2C manager protection");
    const bool inject=argc>6&&std::string(argv[6])=="inject-mismatch";
    Chain native;
    unsigned checks=0,mismatches=0,sequences=0,steps=0,requests=0;
    std::string first="null";
    auto compare=[&](const void* original,const void* actual,unsigned bytes,const char* scope,unsigned sequence,unsigned action){
        ++checks;const auto* a=static_cast<const std::uint8_t*>(original);const auto* b=static_cast<const std::uint8_t*>(actual);
        for(unsigned at=0;at<bytes;++at)if(a[at]!=b[at]){
            ++mismatches;
            if(first=="null"){
                std::ostringstream detail;detail<<"{\"sequence\":"<<sequence<<",\"action\":"<<action<<",\"scope\":\""<<scope
                    <<"\",\"offset\":"<<at<<",\"original_byte\":"<<unsigned(a[at])<<",\"native_byte\":"<<unsigned(b[at])<<"}";
                first=detail.str();std::cerr<<"runtime chain first divergence: "<<first<<'\n';
            }
            break;
        }
    };
    for(unsigned sequence=0;sequence<count;++sequence){
        auto& arena=native.arena();arena.fill(0);
        Bytes fixture(arena.data(),arena.size()),car=fixture.sub(0,0x1000),body=fixture.sub(0x2000,0x800),params=fixture.sub(0x4000,0x2600);
        car.put32(0x2b4,Chain::Params);car.putf(0x1c4,1.0f+float(sequence%25)*.025f);car.putf(0xd38,1.f);
        const int direction=(sequence&1)?-1:1;
        car.put16(0xd4a,std::uint16_t(direction*0x400));car.put16(0x32,std::uint16_t(direction*0x1000));
        car.put16(0x4e,std::uint16_t(direction*0x1000));car.put16(0x202,std::uint16_t(direction*0x2000));
        body.putf(0x54,.25f);body.putf(0x62c,1.f);
        for(unsigned at:{0u,0x130u,0x214u})params.putf(at,1.f);
        params.putf(0x2010,.5f);params.putf(0x205c,1024.f);
        for(unsigned at:{0x22bcu,0x2308u,0x2354u,0x23a0u,0x23ecu})params.putf(at,.125f);
        for(unsigned at:{0x1db0u,0x1e48u,0x1dfcu,0x1e94u,0x1ee0u,0x1f78u,0x1f2cu,0x1fc4u})params.putf(at,.75f);
        for(unsigned index=0;index<2;++index){params.putf((index+0x32)*0x4c,.5f);params.putf((index+0x36)*0x4c,1.f);}
        std::memcpy(reinterpret_cast<void*>(Chain::Base),arena.data(),arena.size());
        std::memset(reinterpret_cast<void*>(B),0,0x7698);
        *reinterpret_cast<unsigned*>(B+0x60)=1;native.active(true);
        for(unsigned action=0;action<32;++action){
            if(action==0||action==24){
                prepare(0x481250);guest_call.ecx=B;Bytes(reinterpret_cast<void*>(S),4).put32(0,1);run_original32();
                native.reset();
            }
            if(action==8||action==16){
                const unsigned phase=action==8?3:5;
                Bytes original(reinterpret_cast<void*>(Chain::Base),Chain::Size);
                original.put32(Chain::Object-Chain::Base+4,B);original.put32(Chain::Object-Chain::Base+8,17);
                original.put32(Chain::Row-Chain::Base+8,phase);original.put32(Chain::Row-Chain::Base+0x58,Chain::Record);
                original.put32(Chain::Record-Chain::Base,17);
                *reinterpret_cast<unsigned*>(B+0x80)=Chain::Row;*reinterpret_cast<unsigned*>(B+0x7660)=Chain::Car;
                prepare(0x50b4f0);guest_call.ecx=Chain::Object;run_original32();native.request(phase);++requests;
            }
            if(action==28||action==30){const bool on=action==30;*reinterpret_cast<unsigned*>(B+0x60)=on?1:0;native.active(on);}
            prepare(0x46c470);guest_call.st0=1;run_original32();const unsigned original_grip=guest_call.out_st0;
            unsigned actual_grip=native.grip_bits();
            if(inject)actual_grip=0; // historical stale-reader detector control
            compare(&original_grip,&actual_grip,4,"provider_800AAC",sequence,action);
            prepare(0x4a3310);guest_call.esi=Chain::Car;guest_call.ecx=Chain::Body;run_original32();
            native.step(inject);
            compare(reinterpret_cast<void*>(Chain::Car),arena.data(),0x1000,"car",sequence,action);
            compare(reinterpret_cast<void*>(Chain::Body),arena.data()+0x2000,0x800,"body",sequence,action);
            ++steps;
        }
        ++sequences;
    }
    std::cout<<"{\"routine\":\"runtime_c2c_chain_probe\",\"total_cases\":"<<checks<<",\"total_mismatching_cases\":"<<mismatches
        <<",\"sequences\":"<<sequences<<",\"physics_steps\":"<<steps<<",\"request_transitions\":"<<requests
        <<",\"first_divergence\":"<<first
        <<",\"scope\":{\"original_pcs\":[\"481250\",\"50b4f0\",\"46c470\",\"4a3310\"],\"original_text_restored\":true,\"game_service_stubs\":0,\"retained_state\":true,\"fixtures\":[\"initial_car_body_parameters\",\"request_row_without_marker_or_bonus\"],\"whole_game\":false}}\n";
    return mismatches?1:0;
}
