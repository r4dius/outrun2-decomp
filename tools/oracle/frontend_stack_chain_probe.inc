if(only=="frontend_stack_chain_probe"){
    // Keep the original dispatcher and all six stack/lifetime helpers intact.
    // Only the screen factory, virtual screen methods and UI restoration are
    // opaque boundaries. Their calls/arguments/order are compared exactly.
    using namespace outrun::platform;
    const auto off=pe_file_offset(file,0x401000u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("frontend text restore");
    std::memcpy(reinterpret_cast<void*>(0x401000u),file.data()+off,0x194881u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_EXEC))throw std::runtime_error("frontend text protection");
    constexpr unsigned B=0x3c900000u,Handles=B+0x2000u,Vtable=B+0x3000u,Trace=B+0x4000u;
    constexpr unsigned Init=Trace+0x2000u,Factory=Init+4u,Code=B+0x8000u;
    map_at(B,0x10000u,PROT_READ|PROT_WRITE|PROT_EXEC);
    auto emit=[&](unsigned offset,unsigned event,bool arg,bool ret4,unsigned result){
        std::vector<std::uint8_t> c;auto byte=[&](unsigned v){c.push_back(std::uint8_t(v));};
        auto word=[&](unsigned v){for(unsigned k=0;k<4;++k)byte(v>>(k*8));};
        byte(0x50);byte(0x52);                         // preserve EAX, EDX
        byte(0x8b);byte(0x15);word(Trace);             // EDX = trace length
        byte(0x6b);byte(0xd2);byte(12);               // three words per record
        byte(0xc7);byte(0x82);word(Trace+4);word(event);
        byte(0x89);byte(0x8a);word(Trace+8);           // original ECX
        if(arg){byte(0x8b);byte(0x44);byte(0x24);byte(12);}else{byte(0x31);byte(0xc0);}
        byte(0x89);byte(0x82);word(Trace+12);
        byte(0xff);byte(0x05);word(Trace);
        byte(0x5a);byte(0x58);
        if(result){byte(0xa1);word(result);}
        if(ret4){byte(0xc2);byte(4);byte(0);}else byte(0xc3);
        std::memcpy(reinterpret_cast<void*>(Code+offset),c.data(),c.size());
    };
    emit(0,16,false,false,0);emit(0x100,0,true,true,0);
    emit(0x200,4,false,false,Init);emit(0x300,0x443eb0,true,true,Factory);
    emit(0x400,0x444880,true,true,0);
    auto jump=[&](unsigned entry,unsigned destination){std::uint8_t j[5]={0xe9};const unsigned rel=destination-(entry+5u);std::memcpy(j+1,&rel,4);r060_raw_write(entry,j,5);};
    jump(0x443eb0,Code+0x300);jump(0x444880,Code+0x400);
    Bytes all(reinterpret_cast<void*>(B),0x10000u);
    all.put32(Vtable-B,Code+0x100);all.put32(Vtable-B+4,Code+0x200);all.put32(Vtable-B+16,Code);
    for(unsigned i=0;i<8;++i){all.put32(Handles-B+i*64,Vtable);all.put32(Handles-B+i*64+4,10+i);all.put32(Handles-B+i*64+8,0x40+i);}
    struct State{
        Bytes owner;std::vector<unsigned> trace;bool inject{};
        void log(unsigned pc,unsigned handle,unsigned arg){trace.insert(trace.end(),{pc,handle,arg});}
    };
    auto services=[](State& state){
        FrontendStackServices s{};s.user=&state;
        s.create=[](void* p,unsigned key){auto& s=*static_cast<State*>(p);s.log(0x443eb0,B,key);return *reinterpret_cast<unsigned*>(Factory);};
        s.invoke=[](void* p,unsigned handle,unsigned slot){auto& s=*static_cast<State*>(p);s.log(slot,handle,0);return *reinterpret_cast<unsigned*>(Init);};
        s.key=[](void*,unsigned handle){return *reinterpret_cast<unsigned*>(handle+8u);};
        s.target=[](void*,unsigned handle){return *reinterpret_cast<unsigned*>(handle+4u);};
        s.ui=[](void* p,unsigned pc,unsigned key){static_cast<State*>(p)->log(pc,B,key);return 0u;};
        s.release=[](void* p,unsigned handle){
            auto& st=*static_cast<State*>(p);PcRuntimeControlServices r{};r.user=p;
            r.call_void=[](void* p,unsigned pc,unsigned h){
                if(pc!=0x441210)throw std::runtime_error("unexpected stack release service");static_cast<State*>(p)->log(16,h,0);
            };
            r.call_void_arg=[](void* p,unsigned pc,unsigned h,unsigned a){
                if(pc!=0x441219)throw std::runtime_error("unexpected stack destructor service");auto& s=*static_cast<State*>(p);
                if(!s.inject)s.log(0,h,a); // detector: omitted destructor, the historical binding bug
            };
            runtime_release_handle_441200(st.owner,handle,r);
        };
        return s;
    };
    unsigned checks=0,bad=0,sequences=0;std::string first;
    const bool inject=argc>6&&std::string(argv[6])=="inject-mismatch";
    auto check=[&](bool equal,const std::string& where){++checks;if(!equal){++bad;if(first.empty())first=where;}};
    const unsigned kinds[]{0,1,2,3,4,~0u};
    for(unsigned seed=0;seed<std::max(1u,count);++seed)for(unsigned kind:kinds)for(unsigned flags=0;flags<4;++flags)for(unsigned outcome=0;outcome<3;++outcome){
        std::array<std::uint8_t,0x1000> native{};Bytes n(native.data(),native.size());
        // Preserve nonzero unrelated bytes so unintended clears cannot hide.
        std::mt19937 rng(seed*0x9e3779b9u+kind+flags*31u);for(auto& b:native)b=std::uint8_t(rng());
        const unsigned depth=seed%4u==3u?128u:1u+seed%3u;
        n.put32(0x484,depth);for(unsigned i=0;i<depth;++i)n.put32(0x284+i*4,Handles+(i%3)*64);
        n.put32(0x488,Handles+3*64);n.put8(0x48c,flags&1);n.put32(0x490,Handles+4*64);n.put8(0x494,(flags>>1)&1);
        n.put32(0x518,1u+seed%4);for(unsigned i=0;i<4;++i)n.put32(0x498+i*4,Handles+(5+i%3)*64);
        n.put8(0x220,std::uint8_t(seed%9));n.put32(0x924,30);
        all.put32(Handles-B+5*64+8,seed%4==0?0x46u:seed%4==1?0x48u:seed%4==2?0x47u:0x3au);
        all.put32(Factory-B,outcome==0?0u:Handles+7*64);all.put32(Init-B,outcome==1?0u:1u);
        std::memcpy(reinterpret_cast<void*>(B),native.data(),native.size());all.put32(Trace-B,0);
        prepare(0x445430);guest_call.ecx=B;Bytes args(reinterpret_cast<void*>(S),8);args.put32(0,6);args.put32(4,kind);run_original32();
        check(guest_call.out_sp==S+8u&&(guest_call.out_eax&0xff)==0,"dispatcher ABI");
        State st{n,{},inject};auto s=services(st);
        struct Dispatch{FrontendStackServices& services;} dispatch{s};
        const PcRuntimeTransitionServicesR079 ts{&dispatch,[](void* u,unsigned pc,Bytes owner,int selected,unsigned){
            if(pc!=0x445310)throw std::runtime_error("unexpected action-6 target");frontend_reopen_overlay_445310(owner,unsigned(selected),static_cast<Dispatch*>(u)->services);
        }};
        check(!object_runtime_dispatch_primary_445430(n,6,std::int32_t(kind),ts),"native dispatcher result");
        check(!std::memcmp(reinterpret_cast<void*>(B),native.data(),native.size()),"owner seed "+std::to_string(seed)+" kind "+std::to_string(kind));
        const unsigned events=all.u32(Trace-B);
        check(events*3u==st.trace.size()&&!std::memcmp(reinterpret_cast<void*>(Trace+4),st.trace.data(),st.trace.size()*4),"trace seed "+std::to_string(seed)+" kind "+std::to_string(kind));
        ++sequences;
    }
    std::cout<<"{\"routine\":\""<<only<<"\",\"total_cases\":"<<checks<<",\"sequences\":"<<sequences<<",\"total_mismatching_cases\":"<<bad<<",\"first_divergence\":\""<<first<<"\",\"original_text_restored\":true,\"opaque_boundaries\":[\"443EB0 factory\",\"screen virtual slots 0/4/16\",\"444880 UI restore\"],\"nested_original_entries\":[\"445430\",\"445310\",\"444F40\",\"4430B0\",\"443FA0\",\"441200\",\"441410\",\"4464F0\",\"48F4E0\",\"564C90\"]}"<<'\n';return 0;
}
