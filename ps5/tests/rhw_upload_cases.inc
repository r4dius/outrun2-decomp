// Direct UP uploads must agree byte-for-byte with the reference decoder and
// raster expansion, including nonstandard FVF texture dimensions and padding.
static void rhw_upload_cases(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
    const unsigned formats[]{0x4u,0x44u,0xc4u,0x144u,0x1c4u,0x244u,0x2c4u,0x4f4u,0x555508c4u,0xaaaa08c4u,0xffff08c4u};
    constexpr unsigned stride=192;
    std::array<std::array<std::uint8_t,stride>,12> vertices{};
    auto put=[](std::uint8_t* p,float v){std::memcpy(p,&v,4);};
    for(unsigned i=0;i<vertices.size();++i){auto* p=vertices[i].data();
        for(unsigned j=0;j<stride;++j)p[j]=std::uint8_t(i*19+j*7);
        put(p,float((i%3)*23+3));put(p+4,float((i/3)*11+2));put(p+8,float(i%5)*.2f);put(p+12,float(1u+(i%3))*.5f);
        for(unsigned j=40;j<stride;j+=4)put(p+j,float((j+i)%13)*.03125f);
    }
    for(bool wide:{false,true})for(unsigned mode:{0u,1u,2u})for(unsigned type:{4u,5u,6u})for(unsigned fvf:formats){
        gpu.set_ui_rect(wide,wide);gpu.set_fvf(fvf);
        // Vertex shaders are bypassed by pretransformed FVF, like the CPU path.
        const auto saved=vertices[4];if(mode==1)put(vertices[4].data()+12,0.f);if(mode==2)put(vertices[4].data()+12,-1.f);
        const unsigned count=type==4?4:10;
        std::vector<std::uint8_t> reference,actual;std::uint64_t triangles[2]{};
        for(unsigned pass=0;pass<2;++pass){
            const outrun::enhancements::UiLayerFlushScope ui;
            const auto before=gpu.triangles_drawn;
            check(VulkanVertexTestAccess::prepare_rhw(gpu,type,count,vertices.data(),stride,pass==0),"Valid RHW FVF accepted");
            triangles[pass]=gpu.triangles_drawn-before;
            (pass==0?reference:actual)=VulkanVertexTestAccess::rhw_bytes(gpu);
        }
        check(reference==actual,"Direct RHW upload equals reference vertices byte for byte");
        check(triangles[0]==triangles[1],"Nonpositive RHW skips the same complete triangles");
        vertices[4]=saved;
    }
    gpu.set_fvf(0x144);
    check(!VulkanVertexTestAccess::prepare_rhw(gpu,4,1,vertices.data(),20,false),"Invalid RHW stride retains reference diagnostics");
    gpu.set_fvf(0x142);
    check(!VulkanVertexTestAccess::prepare_rhw(gpu,4,1,vertices.data(),stride,false),"XYZ effects retain their transform/shader path");
    gpu.set_fvf(0x144);gpu.hash_draws=true;
    check(!VulkanVertexTestAccess::prepare_rhw(gpu,4,1,vertices.data(),stride,false),"Draw hashes retain the reference path");
    gpu.hash_draws=false;
    // Run both paths across fenced frames and compare actual GPU images.
    gpu.set_ui_rect(false);setup(gpu);
    struct Q {float x,y,z,rhw;unsigned colour;float u,v;};
    const Q q[]{{4,3,.2f,1,0x80ff0000,0,0},{60,3,.2f,2,0xc000ff00,1,0},{4,45,.2f,.5f,0xff0000ff,0,1},{60,45,.2f,1,0xffffffff,1,1}};
    gpu.set_render_state(RS_ALPHABLENDENABLE,1);gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
    for(unsigned type:{5u,6u}){
        std::vector<std::uint8_t> reference;
        for(unsigned pass=0;pass<2;++pass){gpu.begin_frame();gpu.clear(7,0xff102030,1,0);gpu.set_fvf(0x144);
            check(VulkanVertexTestAccess::prepare_rhw(gpu,type,2,q,sizeof(Q),pass==0),"RHW image test prepares");
            VulkanVertexTestAccess::flush_rhw(gpu);gpu.end_frame();const auto pixels=context.readback(gpu.back_texture());
            if(!pass)reference=pixels;else check(pixels==reference,"Direct RHW output retains perspective colour/blending across frames");}
    }
}

static int rhw_benchmark(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);gpu.set_draw_profiling(false);
    struct Q {float x,y,z,rhw;unsigned colour;float u,v;};
    std::vector<Q> vertices(6000);for(unsigned i=0;i<vertices.size();++i)vertices[i]={float((i%3)*12+2),float((i%4)*10+1),.5f,1,0xffcccccc,float(i%2),float((i/2)%2)};
    gpu.set_fvf(0x144);context.finish();
    std::array<std::vector<double>,2> prepare,upload;
    for(unsigned repeat=0;repeat<7;++repeat)for(unsigned pass=0;pass<2;++pass){
        // Alternate order to reduce clock/thermal bias. Each pass uploads the
        // identical vertices through the same pipeline and worker setting.
        const unsigned reference=(repeat+pass)&1u;
        double prep=0,record=0;constexpr unsigned frames=80;
        for(unsigned frame=0;frame<frames+8;++frame){context.finish();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            const auto begin=std::chrono::steady_clock::now();
            if(!VulkanVertexTestAccess::prepare_rhw(gpu,4,unsigned(vertices.size()/3),vertices.data(),sizeof(Q),reference))return 1;
            const auto ready=std::chrono::steady_clock::now();VulkanVertexTestAccess::flush_rhw(gpu);gpu.end_frame();
            const auto end=std::chrono::steady_clock::now();
            if(frame>=8){prep+=std::chrono::duration<double,std::milli>(ready-begin).count();record+=std::chrono::duration<double,std::milli>(end-begin).count();}
        }
        prepare[reference].push_back(prep/frames);upload[reference].push_back(record/frames);
        std::printf("rhw-sample: reference=%u prepare=%.6fms record=%.6fms vertices=%zu\n",reference,prep/frames,record/frames,vertices.size());
    }
    for(unsigned ref=0;ref<2;++ref){std::sort(prepare[ref].begin(),prepare[ref].end());std::sort(upload[ref].begin(),upload[ref].end());
        std::printf("rhw-median: reference=%u prepare=%.6fms record=%.6fms\n",ref,prepare[ref][3],upload[ref][3]);}
    std::printf("rhw-gain: prepare=%.2f%% record=%.2f%%\n",100*(1-prepare[0][3]/prepare[1][3]),100*(1-upload[0][3]/upload[1][3]));
    return 0;
}
