if(only=="runtime_mode_chain_probe"){
    // Retained original ModeControl 43FA20 vs the real runtime dispatcher.
    // Callbacks are explicit opaque boundaries on BOTH sides. This proves
    // dispatch order/global state, not the bodies of the 111 mode callbacks.
    const Bytes image(file.data(),file.size());const unsigned nt=image.u32(0x3c),opt=nt+24;
    const unsigned table=opt+std::uint16_t(image.i16(nt+20));
    for(unsigned n=0;n<std::uint16_t(image.i16(nt+6));++n){
        const unsigned section=table+n*40;if(!(image.u32(section+36)&0x20000000u))continue;
        const unsigned va=image.u32(opt+28)+image.u32(section+12),raw=image.u32(section+20),size=image.u32(section+16);
        if(mprotect(reinterpret_cast<void*>(va),(std::max(size,image.u32(section+8))+4095u)&~4095u,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("mode chain text restore");
        image.check(raw,size);std::memcpy(reinterpret_cast<void*>(va),image.data()+raw,size);
    }
    using Chain=RuntimeModeChain;
    constexpr unsigned Trace=Chain::Base,Fire=Trace+0x100,Target=Trace+0x104;
    map_at(Chain::Base,0x10000,PROT_READ|PROT_WRITE|PROT_EXEC);
    for(unsigned page:{0x599000u,0x780000u,0x95b000u})if(mprotect(reinterpret_cast<void*>(page),4096,PROT_READ|PROT_WRITE))throw std::runtime_error("mode chain writable globals");
    constexpr unsigned Addresses[]{0x780244,0x780264,0x78025c,0x78026c,0x780268,0x780274,0x95b008};
    for(unsigned mode=0;mode<37;++mode)for(unsigned phase=0;phase<3;++phase){
        const unsigned token=Chain::callback(mode,phase);
        *reinterpret_cast<unsigned*>(0x5995b8+mode*16+phase*4)=token;
        auto* code=reinterpret_cast<std::uint8_t*>(token);unsigned at=0;
        auto byte=[&](unsigned v){code[at++]=std::uint8_t(v);};
        auto word=[&](unsigned v){std::memcpy(code+at,&v,4);at+=4;};
        byte(0xb8);word(token);                  // mov eax, callback
        byte(0x8b);byte(0x0d);word(Trace);       // mov ecx, [count]
        byte(0x89);byte(0x04);byte(0x8d);word(Trace+4); // mov [trace+ecx*4], eax
        byte(0xff);byte(0x05);word(Trace);       // inc [count]
        byte(0x80);byte(0x3d);word(Fire);byte(phase); // cmp byte [fire], phase
        byte(0x75);byte(20);                    // jne return
        byte(0xa1);word(Target);byte(0xa3);word(0x78025c); // requested = target
        byte(0xc7);byte(0x05);word(0x780274);word(1);
        byte(0xc3);
        if(at>Chain::Stride)throw std::runtime_error("mode callback stub overlap");
    }
    unsigned checks=0,diff=0,steps=0;std::string first="null";
    auto compare=[&](const void* a,const void* b,unsigned size,unsigned seq,unsigned step,const char* scope){
        ++checks;const auto* x=static_cast<const std::uint8_t*>(a);const auto* y=static_cast<const std::uint8_t*>(b);
        for(unsigned i=0;i<size;++i)if(x[i]!=y[i]){++diff;if(first=="null"){
            std::ostringstream s;s<<"{\"sequence\":"<<seq<<",\"action\":"<<step<<",\"scope\":\""<<scope<<"\",\"offset\":"<<i<<",\"original_byte\":"<<unsigned(x[i])<<",\"native_byte\":"<<unsigned(y[i])<<"}";first=s.str();std::cerr<<first<<'\n';}break;}
    };
    const bool inject=argc>6&&std::string(argv[6])=="inject-mismatch";
    for(unsigned seq=0;seq<count;++seq){
        Chain native;std::array<unsigned,7> initial{seq*17u,seq*29u,seq%37,seq%37,(seq+36)%37,0,0xa5};
        native.initialize(initial);
        for(unsigned i=0;i<7;++i){if(i==6)*reinterpret_cast<std::uint8_t*>(Addresses[i])=std::uint8_t(initial[i]);else *reinterpret_cast<unsigned*>(Addresses[i])=initial[i];}
        // Every ordered pair of the 37 modes is requested; between pairs,
        // callbacks exercise transitions requested during init and control.
        for(unsigned action=0;action<37*37*3;++action){
            const unsigned pair=action/3,target=pair%37,from=pair/37;
            const int external=action%3==0?int(from):-1;
            const int fire=action%3==0?-1:action%3==1?1:0;
            *reinterpret_cast<unsigned*>(0x780264)=seq*0x10000u+action;
            *reinterpret_cast<std::uint8_t*>(0x95b008)=0xa5;
            if(external>=0){*reinterpret_cast<unsigned*>(0x78025c)=unsigned(external);*reinterpret_cast<unsigned*>(0x780274)=1;}
            *reinterpret_cast<unsigned*>(Fire)=unsigned(fire);*reinterpret_cast<unsigned*>(Target)=target;
            std::memset(reinterpret_cast<void*>(Trace),0,64);
            prepare(0x43fa20);run_original32();
            native.step(seq*0x10000u+action,external,fire,target,inject);
            std::array<unsigned,7> original{};
            for(unsigned i=0;i<7;++i)original[i]=i==6?*reinterpret_cast<std::uint8_t*>(Addresses[i]):*reinterpret_cast<unsigned*>(Addresses[i]);
            const auto actual=native.state();compare(original.data(),actual.data(),sizeof original,seq,action,"mode_state");
            const auto trace=native.trace();compare(reinterpret_cast<void*>(Trace),trace.data(),sizeof trace,seq,action,"callback_order");++steps;
        }
    }
    std::cout<<"{\"routine\":\"runtime_mode_chain_probe\",\"total_cases\":"<<checks<<",\"total_mismatching_cases\":"<<diff
             <<",\"sequences\":"<<count<<",\"steps\":"<<steps<<",\"mode_count\":37,\"ordered_mode_pairs\":1369,\"first_divergence\":"<<first
             <<",\"scope\":{\"original_pcs\":[\"43fa20\",\"424080\"],\"original_text_restored\":true,\"retained_state\":true,\"opaque_mode_callbacks\":111,\"whole_game\":false}}\n";
    return diff?1:0;
}
