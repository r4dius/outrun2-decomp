static void retail_traffic_shadow_union_cases(){
    const auto* root=std::getenv("OR2_PC_ASSET_ROOT");
    if(!root||!exe_image_autoload())return;
    RetailAssetStore store;std::string error;
    check(retail_asset_store_open(store,root,&error),"Open owned traffic caster assets");
    std::vector<std::uint8_t> bytes;
    check(retail_asset_read_relative_inflated(store,"Cars/obj_othcar_pmt.sz",bytes,128u<<20,&error),"Read actual bus/truck shadow models");
    for(const unsigned samples:{1u,4u}){
        vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
        if(!gpu.msaa_available(samples))continue;
        gpu.set_msaa(samples);PcSceneRenderer scene(gpu);
        check(scene.load_bank(0xe,bytes,error),"Load real traffic casters through the production renderer");
        scene.shadow_draw_enabled=true;
        outrun::driving::Bytes lights(scene.environment().lights_899b98.data(),scene.environment().lights_899b98.size());
        lights.putf(0xe4,.35f);lights.putf(0xe8,-.7f);lights.putf(0xec,.4f);
        const std::array<float,16> view{.12f,0,0,0, 0,0,-.02f,0, 0,.075f,0,0, 0,-.35f,.5f,1};
        const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        PcFlushContext flush{gpu,scene.globals(),{},{}};
        auto start=[&](unsigned previous_pass){
            setup(gpu);gpu.begin_frame();gpu.clear(7,0xffc0a080,.5f,0);
            render_set_matrix_410f90(flush,view,0);render_set_matrix_410f90(flush,identity,1);
            gpu.set_render_state(55,previous_pass);
        };
        auto finish=[&](){gpu.finish_scene();return context.readback(gpu.back_texture());};
        for(const auto pair:{std::array<unsigned,2>{0xe0123,0xe0124},std::array<unsigned,2>{0xe015c,0xe015d},std::array<unsigned,2>{0xe0196,0xe0197}}){
            start(1);scene.draw_traffic_shadow(pair[0],95);const auto cab=finish();
            start(1);scene.draw_traffic_shadow(pair[1],95);const auto trailer=finish();
            start(2);scene.draw_traffic_shadow(pair[0],95,1);scene.draw_traffic_shadow(pair[1],95,2);const auto both=finish();
            unsigned shaded=0;
            for(std::size_t i=0;i<both.size();i+=4){
                shaded+=std::min(cab[i],trailer[i])<180;
                check(both[i]<=std::min(cab[i],trailer[i])+1,"Cab/trailer union cannot erase either actual caster");
                check(both[i]>=119,"Overlapping actual truck parts darken the road only once");
            }
            check(shaded>50,"Real truck union test contains a substantial visible shadow");
        }
        start(1);scene.draw_traffic_shadow(0xe0029,95);const auto bus=finish();
        start(2);scene.draw_traffic_shadow(0xe0029,95);const auto poisoned=finish();
        check(bus==poisoned,"Bus shadow is independent of the preceding stencil-pass state");
        check(scene.shadow_failures==0,"Real traffic shadow renderer reports no fault");
    }
}
static void traffic_shadow_overlap_cases(){
    // Compare the complete pixel result of the old face-by-face z-fail
    // volume to a two-sided draw, including overlapping/reversed components.
    for(const unsigned samples:{1u,4u}){
        vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
        if(!gpu.msaa_available(samples))continue;
        gpu.set_msaa(samples);
        std::vector<V> volume;
        for(const auto box:{std::array<float,4>{6,8,38,37},std::array<float,4>{24,15,55,40}}){
            const V a{box[0],box[1],.7f,1,0},b{box[2],box[1],.7f,1,0},c{box[0],box[3],.7f,1,0},d{box[2],box[3],.7f,1,0};
            volume.insert(volume.end(),{a,b,c,b,d,c});
            V e=a,f=b,g=c,h=d;for(auto* p:{&e,&f,&g,&h})p->z=.3f;
            volume.insert(volume.end(),{e,g,f,f,g,h});
        }
        std::vector<std::uint8_t> reference;
        for(const bool two_sided:{false,true}){
            setup(gpu);gpu.begin_frame();gpu.clear(7,0xffc0a080,.5f,0);
            gpu.set_render_state(RS_ZENABLE,1);gpu.set_render_state(RS_ZWRITEENABLE,0);gpu.set_render_state(RS_ZFUNC,2);
            gpu.set_render_state(RS_COLORWRITEENABLE,0);gpu.set_render_state(RS_ALPHABLENDENABLE,0);
            gpu.set_render_state(52,1);gpu.set_render_state(53,1);gpu.set_render_state(54,7);
            gpu.set_render_state(55,1);gpu.set_render_state(56,8);gpu.set_render_state(57,0);gpu.set_render_state(58,255);gpu.set_render_state(59,255);
            gpu.set_render_state(185,two_sided);gpu.set_render_state(186,1);gpu.set_render_state(187,8);gpu.set_render_state(188,1);gpu.set_render_state(189,8);
            gpu.set_render_state(RS_CULLMODE,two_sided?1:3);gpu.set_fvf(0x44);
            gpu.draw_primitive_up(4,unsigned(volume.size()/3),volume.data(),sizeof(V));
            if(!two_sided){gpu.set_render_state(RS_CULLMODE,2);gpu.set_render_state(54,8);gpu.draw_primitive_up(4,unsigned(volume.size()/3),volume.data(),sizeof(V));}
            gpu.set_render_state(185,0);gpu.set_render_state(RS_CULLMODE,1);gpu.set_render_state(RS_ZENABLE,0);
            gpu.set_render_state(RS_COLORWRITEENABLE,15);gpu.set_render_state(RS_ALPHABLENDENABLE,1);
            gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
            gpu.set_render_state(54,1);gpu.set_render_state(55,2);gpu.set_render_state(56,2);quad(gpu,0x5f000000);
            gpu.finish_scene();const auto pixels=context.readback(gpu.back_texture());
            if(!two_sided){reference=pixels;check(pixels[(24*64+30)*4]<192,"Z-fail comparison actually produces a vehicle shadow");}
            else{
                check(pixels==reference,"Two-sided traffic volume has exactly the same pixels as both face passes");
                check(VulkanVertexTestAccess::stencil_only_pipelines(gpu)>0,"Traffic comparison exercises the stencil-only fragment shader");
            }
        }
    }
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    // Two closed components may cover the same road pixels (body and wheels).
    // A parity bit cancels their overlap; a winding count retains their union.
    for(const unsigned operation:{6u,7u}){
        setup(gpu);gpu.clear(7,0xffc0a080,.5f,0);
        gpu.set_render_state(RS_ZENABLE,1);gpu.set_render_state(RS_ZWRITEENABLE,0);gpu.set_render_state(RS_ZFUNC,2);
        gpu.set_render_state(RS_COLORWRITEENABLE,0);gpu.set_render_state(RS_ALPHABLENDENABLE,0);
        gpu.set_render_state(52,1);gpu.set_render_state(53,1);gpu.set_render_state(54,operation);
        gpu.set_render_state(55,1);gpu.set_render_state(56,8);gpu.set_render_state(57,0);
        gpu.set_render_state(58,255);gpu.set_render_state(59,255);
        for(const float x:{10.f,24.f}){
            const V part[]{{x,10,.7f,1,0},{x+24,10,.7f,1,0},{x,36,.7f,1,0},{x+24,36,.7f,1,0}};
            gpu.set_fvf(0x44);gpu.draw_primitive_up(5,2,part,sizeof(V));
        }
        gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_COLORWRITEENABLE,15);
        gpu.set_render_state(RS_ALPHABLENDENABLE,1);gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
        gpu.set_render_state(54,1);gpu.set_render_state(55,2);gpu.set_render_state(56,2);
        quad(gpu,0x5f000000);
        const auto pixels=context.readback(gpu.back_texture());
        const auto single=pixels[(24*64+16)*4],overlap=pixels[(24*64+30)*4];
        check(operation==6?overlap>single:overlap==single,
              "Nonzero winding fills overlapping vehicle components that parity cancelled");
        gpu.set_render_state(RS_ALPHABLENDENABLE,0);gpu.set_render_state(55,1);gpu.set_render_state(56,3);
        quad(gpu,0xff00ff00);const auto cleared=context.readback(gpu.back_texture());
        check(cleared[(24*64+16)*4+1]==255&&cleared[(24*64+30)*4+1]==255,
              "Resolved traffic shadows leave no counter for the next vehicle");
    }
}
static void traffic_shadow_coverage_cases(){
    const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const std::uint32_t viewport[]{0,0,64,48,0,0x3f800000};
    const std::array<ShadowScreenVertex,6> original{{
        {0,0,0,1,0x5f000000},{64,0,0,1,0x5f000000},
        {0,44,0,1,0x5f000000},{64,44,0,1,0x5f000000},
        {0,48,0,1,0},{64,48,0,1,0}}};
    check(traffic_shadow_alpha(-10.f)==95u&&traffic_shadow_alpha(-30.f)==95u,"Nearby directional shadows retain full opacity");
    check(traffic_shadow_alpha(-45.f)==48u,"Directional shadows fade through the distance interval");
    check(traffic_shadow_alpha(-60.f)==0u&&traffic_shadow_alpha(-1000.f)==0u,"Distant directional shadows require no volume draw");
    check(traffic_shadow_alpha(std::numeric_limits<float>::quiet_NaN())==0u,"Invalid view depth cannot generate a shadow");
    unsigned previous=95;
    for(unsigned i=0;i<=600;++i){const auto alpha=traffic_shadow_alpha(-float(i)*.1f);check(alpha<=previous,"Shadow distance fade is monotonic");previous=alpha;}
    for(const float range:{60.f,90.f,120.f}){
        check(traffic_shadow_alpha(-range*.5f,range)==95u&&traffic_shadow_alpha(-range*.75f,range)==48u&&traffic_shadow_alpha(-range,range)==0u,
              "Each traffic range preserves its near half and fades its outer half");
        previous=95u;
        for(unsigned i=0;i<=1200;++i){const auto alpha=traffic_shadow_alpha(-float(i)*.1f,range);check(alpha<=previous,"Every shadow range fades monotonically");previous=alpha;}
    }
    check(!traffic_shadow_alpha(0.f,0.f)&&!traffic_shadow_alpha(0.f,-60.f)&&!traffic_shadow_alpha(0.f,std::numeric_limits<float>::infinity()),
          "Invalid shadow ranges cannot generate a volume");
    auto faded=original;traffic_shadow_alpha(faded.data(),faded.size(),48u);
    check((faded[0].colour>>24)==48u&&faded[4].colour==0u,"Distance fade preserves the bottom fade endpoints");
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    for(const auto limits:{std::array<float,4>{-.2f,-.2f,.2f,.2f},
                           std::array<float,4>{-.5f,-.98f,.5f,-.8f},
                           std::array<float,4>{-.9f,.7f,-.7f,.95f}}){
        const float positions[]{limits[0],limits[1],.5f,limits[2],limits[3],.5f};
        auto cropped=original;ShadowFadeStrip split;
        check(traffic_shadow_crop(positions,2,identity,viewport,cropped,&split),"Visible traffic volume has a conservative crop");
        check(traffic_shadow_area(split.count?split.vertices.data():cropped.data(),split.count?split.count:6u)<64*48*.5,
            "Traffic cleanup stays bounded even when it reaches the bottom fade");
        if(limits[1]>-.75f)check((cropped[1].x-cropped[0].x)*(cropped[4].y-cropped[0].y)<64*48*.5f,"Traffic cleanup covers less than half the screen");
        std::vector<std::uint8_t> reference;
        for(unsigned variant=0;variant<2;++variant){
            setup(gpu);gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ALPHABLENDENABLE,0);
            gpu.clear(7,0xffc0a080,1,7);gpu.set_render_state(RS_COLORWRITEENABLE,0);
            gpu.set_render_state(52,1);gpu.set_render_state(53,1);gpu.set_render_state(54,1);
            gpu.set_render_state(55,3);gpu.set_render_state(56,8);gpu.set_render_state(57,0x80);
            gpu.set_render_state(58,0xff);gpu.set_render_state(59,0x80);
            const float x0=(limits[0]+1)*32,x1=(limits[2]+1)*32;
            const float y0=(1-limits[3])*24,y1=(1-limits[1])*24;
            const V mask[]{{x0,y0,.5f,1,0},{x1,y0,.5f,1,0},{x0,y1,.5f,1,0},{x1,y1,.5f,1,0}};
            gpu.set_fvf(0x44);gpu.draw_primitive_up(5,2,mask,sizeof(V));
            gpu.set_render_state(RS_COLORWRITEENABLE,15);gpu.set_render_state(RS_ALPHABLENDENABLE,1);
            gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
            gpu.set_render_state(55,2);gpu.set_render_state(56,2);gpu.set_render_state(57,0);gpu.set_render_state(58,0x80);
            const auto* strip=variant?(split.count?split.vertices.data():cropped.data()):original.data();
            const auto count=variant&&split.count?split.count:6u;
            gpu.draw_primitive_up(5,count-2u,strip,sizeof(ShadowScreenVertex));
            const auto pixels=context.readback(gpu.back_texture());
            if(!variant)reference=pixels;else {
                if(pixels!=reference){unsigned shown=0;for(std::size_t i=0;i<pixels.size()&&shown<8;++i)if(pixels[i]!=reference[i]){
                    std::printf("Shadow crop difference pixel=%zu,%zu channel=%zu old=%u new=%u bounds=%.3g,%.3g,%.3g,%.3g\n",i/4%64,i/4/64,i%4,unsigned(reference[i]),unsigned(pixels[i]),double(limits[0]),double(limits[1]),double(limits[2]),double(limits[3]));++shown;}}
                check(pixels==reference,"Bounded traffic cleanup preserves shadow pixels and bottom fade");
            }
            // Cleanup must retain the low bits used by the player shadow.
            gpu.set_render_state(RS_ALPHABLENDENABLE,0);gpu.set_render_state(55,1);
            gpu.set_render_state(56,3);gpu.set_render_state(57,7);gpu.set_render_state(58,0xff);gpu.set_render_state(59,0);
            quad(gpu,0xff00ff00);const auto low=context.readback(gpu.back_texture());
            check(low[(24*64+32)*4+1]==255,"Traffic cleanup preserves player stencil bits");
        }
    }
    auto cropped=original;auto crossing=identity;crossing[15]=0;
    const float positions[]{0,0,.5f,1,1,.5f};
    check(traffic_shadow_crop(positions,2,crossing,viewport,cropped)&&std::memcmp(cropped.data(),original.data(),sizeof cropped)==0,
        "Eye-plane crossings keep the original conservative full-screen cleanup");
    auto perspective=identity;perspective[11]=1;perspective[14]=-1;perspective[15]=0;
    const float near_triangle[]{-.1f,-.1f,2,.1f,-.1f,2,0,.1f,-2};cropped=original;
    check(traffic_shadow_crop(near_triangle,3,perspective,viewport,cropped)&&cropped[1].x-cropped[0].x<16,
        "Near-plane clipping bounds a shadow with extruded vertices behind the eye");
    const float outside[]{3,0,.5f,4,1,.5f};
    check(!traffic_shadow_crop(outside,2,identity,viewport,cropped),"An offscreen volume requires no cleanup pixels");
}
