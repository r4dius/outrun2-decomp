if(only=="animation_track_chain_probe"||only=="async_slot_selection_probe"){
    using namespace outrun::platform;
    // The instructions come from the pinned input, without the launcher's
    // other probes' temporary game-service patches.
    const auto off=pe_file_offset(file,0x401000u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("restore audit text");
    std::memcpy(reinterpret_cast<void*>(0x401000u),file.data()+off,0x194881u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_EXEC))throw std::runtime_error("restore audit text protection");
    constexpr unsigned B=0x3c400000u,Size=0x4000;
    map_at(B,Size,PROT_READ|PROT_WRITE);
    if(!exe_image_autoload())throw std::runtime_error("owned constant tables required");
    unsigned checks=0,bad=0;std::string first;
    const bool inject=argc>6&&std::string(argv[6])=="inject-mismatch";
    auto check=[&](bool same,const std::string& why){++checks;if(!same){++bad;if(first.empty())first=why;}};
    if(only=="async_slot_selection_probe"){
        if(mprotect(reinterpret_cast<void*>(0x7d3000u),4096,PROT_READ|PROT_WRITE))throw std::runtime_error("async pool page");
        auto area=std::make_unique<NativeRaceAreaRuntime>();
        Bytes guest(reinterpret_cast<void*>(B),Size);constexpr unsigned Request=B+0x100u,Name=B+0x200u;
        for(unsigned pattern=0;pattern<256;++pattern)for(unsigned state=0;state<3;++state){
            std::memset(reinterpret_cast<void*>(B),0,Size);std::strcpy(reinterpret_cast<char*>(Name),"AS/beac.as.sz");guest.put32(Request-B,Name);
            guest.put32(Request-B+0x18,7);
            for(unsigned k=0;k<8;++k){auto& s=area->slots[k];s=NativeRaceAreaRuntime::Slot{};s.pc.word0=(pattern>>k)&1;
                s.pc.state=(state==1&&k==3)?4u:1u;s.name=(k==3&&state)?"AS/beac.as.sz":"AS/other.as.sz";
                const unsigned p=B+0x400+k*64;std::strcpy(reinterpret_cast<char*>(p),s.name.c_str());
                auto* slot=reinterpret_cast<unsigned*>(RaceAreaSlotBase+k*0x30);std::memset(slot,0,0x30);slot[0]=s.pc.word0;slot[1]=s.pc.state;slot[4]=p;
            }
            prepare(0x44fd20);Bytes(reinterpret_cast<void*>(S),8).put32(0,Request);run();
            const auto index=race_async_slot_index_44fd20(*area,"AS/beac.as.sz");
            const auto actual=inject?0u:index==RaceAreaSlotCount?0u:RaceAreaSlotBase+index*0x30;
            check(guest_call.out_eax==actual,"async pattern "+std::to_string(pattern)+" state "+std::to_string(state));
        }
    }else{
        const auto sequences=std::max(count,1u);
        std::array<std::uint8_t,Size> native{};PcRaceMemory memory;
        memory.map(B,native.data(),native.size());memory.map_const(ExeImageBase,exe_image_bytes(ExeImageBase,ExeImageSize),ExeImageSize);
        const TranslatedFunction none[]={{0,nullptr}};const TranslatedPops pops[]={{0,0}};const TranslatedModule module{none,pops};
        PcRaceService missing=[](const PcRaceCall& k)->unsigned{throw std::runtime_error("animation still calls a game service: "+std::to_string(k.pc));};
        for(unsigned seq=0;seq<sequences;++seq){
            native.fill(0);Bytes n(native.data(),native.size());unsigned stream=0x100;
            auto word=[&](unsigned value){n.put16(stream,std::uint16_t(value));stream+=2;};
            for(unsigned key=0;key<6;++key){const unsigned kind=(key+seq)%4;word((kind<<14)|(key*16));
                if(kind)word((seq*29+key*101)&0xffff);if(kind>=2)word(0x8000u|((seq+key*13)&0x7fff));if(kind==3)word(0x4000u+key*7);}
            n.put16(0x24,6);n.put32(0x38,B+0x100);
            std::memcpy(reinterpret_cast<void*>(B),native.data(),native.size());
            prepare(0x522be0);Bytes(reinterpret_cast<void*>(S),8).put32(0,B);run();animation_key_reset_522be0(memory,B);
            check(!std::memcmp(reinterpret_cast<void*>(B),native.data(),0x40),"animation reset "+std::to_string(seq));
            const float scale=memory.f32(0x6280e8);
            const float path[]{0,1,15,16,17,31,33,63,79,80,90,30,16,1,0,0,40,80,20};
            for(unsigned step=0;step<sizeof(path)/sizeof(*path);++step){
                const float x=path[step]*scale;prepare(0x522c20);guest_call.st0=1;Bytes a(reinterpret_cast<void*>(S),8);a.put32(0,B);a.put32(4,fbits(x));run();
                translated_call_list(memory,missing,module,0x522c20,{},std::vector<unsigned>{B,fbits(x)});
                if(inject&&seq==0&&step==7)n.put32(0xc,n.u32(0xc)^1u);
                check(translated_last_st0()==guest_call.out_st0,"animation result sequence "+std::to_string(seq)+" step "+std::to_string(step));
                check(!std::memcmp(reinterpret_cast<void*>(B),native.data(),0x40),"animation retained state sequence "+std::to_string(seq)+" step "+std::to_string(step));
            }
        }
    }
    std::cout<<"{\"routine\":\""<<only<<"\",\"total_cases\":"<<checks<<",\"total_mismatching_cases\":"<<bad<<",\"first_divergence\":\""<<first<<"\",\"original_text_restored\":true,\"game_service_stubs\":false}"<<'\n';return 0;
}
