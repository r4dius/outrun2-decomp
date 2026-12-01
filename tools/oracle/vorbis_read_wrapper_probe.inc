if(only=="vorbis_read_wrapper_probe"){
    using namespace outrun::platform;
    // The original wrapper is intact. ov_read is an explicit bounded service
    // fixture: this certifies the wrapper, not the Vorbis decoder or audio I/O.
    const auto off=pe_file_offset(file,0x401000u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_WRITE|PROT_EXEC))throw std::runtime_error("audio text restore");
    std::memcpy(reinterpret_cast<void*>(0x401000u),file.data()+off,0x194881u);
    if(mprotect(reinterpret_cast<void*>(0x401000u),0x195000u,PROT_READ|PROT_EXEC))throw std::runtime_error("audio text protection");
    constexpr unsigned B=0x3ca00000,Size=0x20000,Object=B+0x100,Buffer=B+0x1000,Read=B+0x20;
    constexpr unsigned Calls=B+0x7000,Trace=B+0x8000,Code=B+0x10000;
    map_at(B,Size,PROT_READ|PROT_WRITE|PROT_EXEC);
    struct Fixture {unsigned length;std::vector<unsigned> replies;};
    const Fixture fixtures[]={{0,{}},{1,{1}},{17,{17}},{17,{3,5,9}},{17,{3,0}},
        {128,{0}},{128,{1,1,1,0}},{512,{127,257,128}},{4096,{127,257,0}},
        {17,{0xffffffffu,0}},{17,{0xfffffffdu,0}},{17,{0xfffffffdu,3,0}}};
    unsigned checks=0,bad=0,trials=0;std::string first;
    const bool inject=argc>6&&std::string(argv[6])=="inject-mismatch";
    auto check=[&](bool equal,const std::string& why){++checks;if(!equal){++bad;if(first.empty())first=why;}};
    for(unsigned seed=0;seed<std::max(1u,count);++seed)for(const auto& fixture:fixtures){
        std::vector<std::uint8_t> code;
        auto byte=[&](unsigned v){code.push_back(std::uint8_t(v));};
        auto word=[&](unsigned v){for(unsigned j=0;j<4;++j)byte(v>>(8*j));};
        byte(0x56);byte(0x57); // preserve ESI/EDI; argument zero is now ESP+12
        byte(0x8b);byte(0x15);word(Calls);byte(0x6b);byte(0xd2);byte(32);
        for(unsigned j=0;j<7;++j){
            byte(0x8b);byte(0x44);byte(0x24);byte(12+4*j);
            byte(0x89);byte(0x82);word(Trace+4*j);
        }
        byte(0xa1);word(Calls);byte(0xff);byte(0x05);word(Calls);
        std::vector<unsigned> jumps;
        for(unsigned j=0;j<fixture.replies.size();++j){
            byte(0x3d);word(j);byte(0x0f);byte(0x84);jumps.push_back(unsigned(code.size()));word(0);
        }
        byte(0x31);byte(0xc0);byte(0x5f);byte(0x5e);byte(0xc3);
        for(unsigned j=0;j<fixture.replies.size();++j){
            const unsigned displacement=unsigned(code.size())-(jumps[j]+4u);
            std::memcpy(code.data()+jumps[j],&displacement,4);
            const unsigned result=fixture.replies[j];
            byte(0x8b);byte(0x4c);byte(0x24);byte(36); // bitstream output
            byte(0xc7);byte(0x01);word(0x70+j);
            if(std::int32_t(result)>0){
                byte(0x8b);byte(0x4c);byte(0x24);byte(16); // PCM buffer
                byte(0xb8);word(seed+0x23+j*0x31);byte(0xba);word(result);
                byte(0x88);byte(0x01);byte(0x41);byte(0x40);byte(0x4a);byte(0x75);byte(0xf9);
            }
            byte(0xb8);word(result);byte(0x5f);byte(0x5e);byte(0xc3);
        }
        if(code.size()>0x10000)throw std::runtime_error("audio fixture code size");
        std::memcpy(reinterpret_cast<void*>(Code),code.data(),code.size());
        std::uint8_t jump[5]={0xe9};const unsigned relative=Code-(0x54abb0u+5u);
        std::memcpy(jump+1,&relative,4);r060_raw_write(0x54abb0,jump,5);
        std::array<std::uint8_t,0x6000> native{};std::mt19937 random(seed*19+fixture.length);
        for(auto& value:native)value=std::uint8_t(random());
        std::memcpy(reinterpret_cast<void*>(B),native.data(),native.size());
        *reinterpret_cast<unsigned*>(Calls)=0;
        prepare(0x413a90);guest_call.ecx=Object;Bytes arguments(reinterpret_cast<void*>(S),12);
        arguments.put32(0,Buffer);arguments.put32(4,fixture.length);arguments.put32(8,Read);run_original32();
        const auto raw_calls=*reinterpret_cast<unsigned*>(Calls);
        if(raw_calls>16)throw std::runtime_error("unbounded audio service fixture");
        std::vector<std::array<unsigned,7>> expected(raw_calls);
        for(unsigned j=0;j<raw_calls;++j)std::memcpy(expected[j].data(),reinterpret_cast<void*>(Trace+j*32),28);
        PcRaceMemory memory;memory.map(B,native.data(),native.size());
        std::array<std::uint8_t,4096> arena{};
        outrun::driving::PcMatrixStack matrices{Bytes(arena.data(),arena.size()),0,0,64};
        unsigned calls=0,local=0;
        PcRaceService service=[&](const PcRaceCall& k)->unsigned{
            if(k.pc!=0x54abb0||k.argc!=7||calls>=16)throw std::runtime_error("invalid audio service call");
            const auto j=calls++;
            check(j<expected.size(),"extra decoder call");
            if(j<expected.size()){
                for(unsigned a=0;a<6;++a)check(k.args[a]==expected[j][a],"decoder argument "+std::to_string(a));
                check(expected[j][6]==expected[0][6],"original bitstream local identity");
            }
            if(!j)local=k.args[6];
            check(local==k.args[6]&&memory.mapped(local,4),"native bitstream local identity");
            check(memory.u32(local)==(j?0x6f+j:0u),"retained bitstream local");
            const unsigned result=j<fixture.replies.size()?fixture.replies[j]:0;
            memory.put32(local,0x70+j);
            if(std::int32_t(result)>0)for(unsigned a=0;a<result;++a)memory.put8(k.args[1]+a,std::uint8_t(seed+0x23+j*0x31+a));
            return inject&&j==0&&std::int32_t(result)>0?0:result;
        };
        PcRaceContext context{memory,matrices,service,nullptr};
        BulkEnv env{};env.service_first=[](unsigned pc){return pc==0x54abb0;};
        PcRaceCall call{};call.pc=0x413a90;call.ecx=Object;call.argc=3;call.args[0]=Buffer;call.args[1]=fixture.length;call.args[2]=Read;
        unsigned result=~0u;if(!bulk_native_call(context,env,call,result))throw std::runtime_error("audio wrapper missing");
        check(guest_call.out_sp==S+12,"wrapper RET 12");
        check(result==guest_call.out_eax,"wrapper HRESULT");
        check(calls==raw_calls,"decoder call count");
        check(!std::memcmp(native.data(),reinterpret_cast<void*>(B),native.size()),"complete PCM/output/object bytes");
        ++trials;
    }
    std::cout<<"{\"routine\":\""<<only<<"\",\"total_cases\":"<<checks<<",\"trials\":"<<trials<<",\"total_mismatching_cases\":"<<bad<<",\"first_divergence\":\""<<first<<"\",\"original_wrapper_unmodified\":true,\"opaque_boundaries\":[\"54ABB0 ov_read bounded replies\"],\"decoder_certified\":false}"<<'\n';return 0;
}
