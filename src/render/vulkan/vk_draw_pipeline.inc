// Adapter-local memoization avoids rebuilding/copying/hashing the full
// persisted PipelineState for every mesh. D3D shader/declaration handles are
// monotonic and immutable. All dynamic pipeline fields remain in this key;
// constants/textures do not belong to a Vulkan graphics pipeline.
VkPipeline VulkanD3D9Device::draw_pipeline(const platform::PcShaderProgram* ps,unsigned temporal,unsigned transparency,const Target& target){
    constexpr unsigned slots[]{RS_ZENABLE,RS_FILLMODE,RS_ZWRITEENABLE,RS_SRCBLEND,RS_DESTBLEND,
        RS_CULLMODE,RS_ZFUNC,RS_ALPHABLENDENABLE,52u,53u,54u,55u,56u,58u,59u,
        RS_COLORWRITEENABLE,RS_BLENDOP,RS_SEPARATEALPHABLENDENABLE,
        RS_SRCBLENDALPHA,RS_DESTBLENDALPHA,RS_BLENDOPALPHA,185u,186u,187u,188u,189u,250u};
    DrawPipelineKey key{};unsigned at=0;
    for(const auto slot:slots)key[at++]=render[slot];
    // Same canonicalization as Context::pipeline: inactive tests cannot
    // distinguish pipelines, but re-enabling any test uses its current state.
    if(!target.depth){key[0]=0;key[8]=0;}
    if(!key[0]){key[2]=0;key[6]=0;}
    if(!key[8])for(unsigned i=9;i<=14;++i)key[i]=0;
    if(!key[8])key[21]=0;
    if(!key[21])for(unsigned i=22;i<=25;++i)key[i]=0;
    key[26]=key[8]&&key[21]&&!key[15]&&!ps&&!render[RS_ALPHATESTENABLE]&&!temporal&&
        !OR2_ENV_ON("OR2_TRAFFIC_SHADOW_COLOUR_SHADER");
    if(!key[7]){key[3]=0;key[4]=0;key[16]=0;key[17]=0;}
    if(!key[17]){key[18]=0;key[19]=0;key[20]=0;}
    const auto layout=native_vertices_?native_state_layout_key_:0;
    key[at++]=std::uint32_t(layout);key[at++]=std::uint32_t(layout>>32);
    for(unsigned i=0;i<5;++i)key[at++]=native_vertices_?native_state_.strides[i]:0;
    key[at++]=native_vertices_?native_state_.primitive:4;
    key[at++]=ps?pixel_shader:0;key[at++]=ps?(ps->version==0xffff0101u?1:2):0;
    key[at++]=unsigned(target.colour->format);key[at++]=unsigned(target.colour->samples);
    key[at++]=bool(target.depth);key[at++]=transparency;key[at++]=temporal;
    // The pixel program's fixed-function state as constants of its pipeline (compile_vulkan_shaders.py
    // fixed_alpha / fixed_fog / fixed_kinds), + 1 (0: the shader reads PsFixed / PsProgram): the alpha
    // function (0: no test or one that rejects nothing), the fog mode, the cube stages; the same values
    // as the uniforms flush() writes.
    static const bool fixed_state=[]{const char* v=std::getenv("OR2_VK_FIXED_STATE");return !v||*v!='0';}();
    if(ps&&fixed_state){
        const auto af=render[RS_ALPHAFUNC];
        const bool tested=render[RS_ALPHATESTENABLE]&&transparency!=2u&&af!=8u&&!(af==7u&&(render[RS_ALPHAREF]&255u)==0u);
        unsigned cubes=0;for(unsigned s=0;s<6;++s){auto* t=object(textures[s]);if(t&&t->kind==5&&t->texture.cube)cubes|=1u<<s;}
        key[at++]=(tested?af:0u)+1u;
        key[at++]=(render[RS_FOGENABLE]?(render[RS_FOGTABLEMODE]?render[RS_FOGTABLEMODE]:4u):0u)+1u;
        key[at++]=cubes+1u;
    }else at+=3;
    if(last_draw_pipeline_&&last_draw_pipeline_key_==key){++draw_pipeline_hits_;return last_draw_pipeline_;}
    if(const auto it=draw_pipelines_.find(key);it!=draw_pipelines_.end()){
        ++draw_pipeline_hits_;last_draw_pipeline_key_=key;return last_draw_pipeline_=it->second;
    }
    ++draw_pipeline_misses_;
    PipelineState state=native_vertices_?native_state_:PipelineState{};
    for(unsigned i=0;i<std::size(slots);++i)state.render[slots[i]]=key[i];
    state.blobs.fill(-1);state.blobs[16]=0;
    if(ps){state.shader=ps->version==0xffff0101u?1:2;state.blobs[16]=int(ps->blobs.size());
        for(unsigned i=0;i<ps->blobs.size();++i)state.blobs[i]=int(ps->blobs[i]);}
    state.render[251]=key[at-3];state.render[252]=key[at-2];state.render[253]=key[at-1];
    state.render[254]=transparency;state.render[255]=temporal;
    state.samples=unsigned(target.colour->samples);state.format=target.colour->format;state.depth=bool(target.depth);
    const auto pipeline=context_.pipeline(state,replaying_);   // R103: the warm-up's on a pipeline thread (null: not kept)
    if(!pipeline)return pipeline;
    // Bound transient shader populations with one eviction, avoiding an
    // 8192-node cleanup spike mid-frame. Context still owns every pipeline.
    if(draw_pipelines_.size()>=8192)draw_pipelines_.erase(draw_pipelines_.begin());
    draw_pipelines_.emplace(key,pipeline);last_draw_pipeline_key_=key;return last_draw_pipeline_=pipeline;
}
