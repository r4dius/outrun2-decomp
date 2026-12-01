static void arcade_vertex_fog_cases(){
    if(!exe_image_autoload())return;
    vulkan::Context context(64,48,false);
    VulkanD3D9Device gpu(context,64,48,false);
    const float positions[]{-.8f,-.8f,.5f,1,.8f,-.8f,.5f,1,-.8f,.8f,.5f,1,.8f,.8f,.5f,1};
    const std::uint16_t indices[]{0,1,2,2,1,3};
    const PcVertexElement elements[]{{0,0,3,0,0,0},{PcDeclEndStream,0,17,0,0,0}};
    const auto tokens=link_vertex_shader_40e140(0);
    for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu)}){
        d->reset_state();setup(*d);
        const auto vb=d->create_vertex_buffer(sizeof positions,0,0,0),ib=d->create_index_buffer(sizeof indices,0,0,0);
        std::memcpy(d->lock(vb,0,sizeof positions,0),positions,sizeof positions);d->unlock(vb);
        std::memcpy(d->lock(ib,0,sizeof indices,0),indices,sizeof indices);d->unlock(ib);
        d->set_vertex_declaration(d->create_vertex_declaration(elements));d->set_vertex_shader(d->create_vertex_shader(tokens.data()));
        d->set_stream_source(0,vb,0,16);d->set_indices(ib);
        for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;d->set_vertex_shader_constant_f(64+row,c,1);}
        const float one[]{1,1,1,1};d->set_vertex_shader_constant_f(0,one,1);d->set_vertex_shader_constant_f(8,one,1);
        d->set_render_state(RS_TEXTUREFACTOR,0xffff0000);d->set_texture_stage_state(0,2,3);
        d->set_render_state(RS_FOGENABLE,1);d->set_render_state(RS_FOGTABLEMODE,0);d->set_render_state(RS_FOGCOLOR,0xff0000ff);
    }
    for(unsigned mode:{0u,1u,2u,3u}){
        for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu)}){
            const float fog[]{2,0,1,float(mode)};d->set_vertex_shader_constant_f(12,fog,1);
            d->clear(7,0xff000000,1,0);d->draw_indexed_primitive(4,0,0,4,0,2);
        }
        const auto pixels=context.readback(gpu.back_texture());const auto center=(24*64+32)*4;
        std::printf("Arcade fog mode %u: GPU %u,%u,%u\n",mode,pixels[center],pixels[center+1],pixels[center+2]);
        check(gpu.native_vertex_draws>0,"Arcade fog regression exercises GPU vertex processing");
        if(!mode)check(pixels[center]==255&&pixels[center+1]==0&&pixels[center+2]==0,
            "A zero arcade fog mode preserves the original PC vertex output");
        if(mode)check(std::abs(int(pixels[center])-128)<=1&&std::abs(int(pixels[center+2])-128)<=1,
            "Arcade scenery fog blends at the expected half-density instead of disappearing");
    }
}
