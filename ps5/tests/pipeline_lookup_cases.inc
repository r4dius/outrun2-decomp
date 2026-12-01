// CPU-only lookup checks and an isolated A/B benchmark using the shipped
// observed pipeline keys. This measures lookup cost, not whole-frame speed.
static void pipeline_lookup_cases(){
    using vulkan::PipelineState;using vulkan::PipelineStateHash;
    PipelineState a,b;a.render[RS_CULLMODE]=b.render[RS_CULLMODE]=CULL_NONE;
    b.render[200]=1; // Deliberately outside the hash's render-state subset.
    check(PipelineStateHash{}(a)==PipelineStateHash{}(b),"Pipeline test exercises a hash collision");
    check(!(a==b),"Pipeline equality retains every render-state slot");
    std::unordered_map<PipelineState,unsigned,PipelineStateHash> cache;
    cache.emplace(a,3);cache.emplace(b,7);
    check(cache.size()==2&&cache.at(a)==3&&cache.at(b)==7,"Colliding pipeline keys never select the wrong material");
    const auto original=PipelineStateHash{}(a);
    auto distinct=[&](const PipelineState& key){check(!(a==key),"Pipeline equality includes shader and vertex layout state");
        check(PipelineStateHash{}(key)!=original,"Pipeline hash includes shader and vertex layout state");};
    b=a;b.blobs[16]=1;distinct(b);b=a;b.vertex_blobs[32]=1;distinct(b);
    b=a;b.attributes[15][2]=1;distinct(b);b=a;b.strides[4]=1;distinct(b);
    b=a;b.primitive=5;distinct(b);b=a;b.shader=1;distinct(b);b=a;b.layout=3;distinct(b);
    b=a;b.samples=4;distinct(b);b=a;b.depth=1;distinct(b);b=a;b.format=VK_FORMAT_B8G8R8A8_UNORM;distinct(b);
}
static int pipeline_lookup_benchmark(){
    using vulkan::PipelineState;using vulkan::PipelineStateHash;
    pipeline_lookup_cases();
    std::vector<PipelineState> keys;
    for(const auto& words:vulkan::shaders::prepared_pipeline_states){
        PipelineState s;static_assert(sizeof words==sizeof s,"Observed pipeline size");
        std::memcpy(&s,words.data(),sizeof s);keys.push_back(s);
    }
    check(keys.size()>100,"Benchmark uses observed game pipeline keys");
    std::map<PipelineState,unsigned> tree;
    std::unordered_map<PipelineState,unsigned,PipelineStateHash> hashed;
    hashed.max_load_factor(.75f);hashed.reserve(1024);
    unsigned value=0;for(const auto& key:keys){tree[key]=++value;hashed[key]=value;}
    for(const auto& key:keys)check(tree.at(key)==hashed.at(key),"A/B lookup returns the same pipeline for every observed key");
    // A material sequence with repeats and jumps; identical sequence and key
    // copies for both containers, no GPU, allocations or creation in the loop.
    constexpr unsigned lookups=1000000;
    std::vector<unsigned> order(4096);unsigned rng=0x12060;
    for(auto& i:order){rng=rng*1664525u+1013904223u;i=(rng>>8)%keys.size();}
    volatile std::uint64_t sink=0;
    auto run=[&](const auto& cache){std::uint64_t sum=0;
        const auto start=std::chrono::steady_clock::now();
        for(unsigned i=0;i<lookups;++i){const PipelineState s=keys[order[i%order.size()]];sum+=cache.find(s)->second;}
        const auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/lookups;
        sink=sum;return ns;};
    double old_total=0,new_total=0;
    for(unsigned n=0;n<5;++n){double old_ns,new_ns;
        if(n&1){new_ns=run(hashed);old_ns=run(tree);}else{old_ns=run(tree);new_ns=run(hashed);}
        old_total+=old_ns;new_total+=new_ns;
        std::printf("pipeline-lookup: run=%u keys=%zu tree=%.2fns hash=%.2fns ratio=%.3f\n",n+1,keys.size(),old_ns,new_ns,old_ns/new_ns);
    }
    std::printf("pipeline-lookup: mean tree=%.2fns hash=%.2fns reduction=%.1f%% checksum=%llu checks=%u\n",
        old_total/5,new_total/5,100*(1-new_total/old_total),static_cast<unsigned long long>(sink),checks);
    return 0;
}
