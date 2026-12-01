#ifdef OR2_VK_FSR
    if(target.motion){
        auto& f=*fsr_;temporal=f.linear_depth->format==VK_FORMAT_R32G32_SFLOAT?2:1;
        const auto identity=enhancements::fsr_draw_identity();
        const FsrState::Record* prior=nullptr;
        if(native_vertices_&&!native_up_&&identity&&!f.frame.reset){const auto it=f.previous.find(identity);
            if(it!=f.previous.end()&&it->second.uses==1){const auto& p=it->second;
                if(p.index_buffer.get()==index_buffer->get()&&p.index==indices&&p.start==native_start_&&p.count==native_count_&&p.base==native_base_&&
                   p.attributes==native_state_.attributes&&p.strides==native_state_.strides&&p.vertex_blobs==native_state_.vertex_blobs)prior=&p;}}
        if(native_vertices_){
            // Upload only the constants addressed by recovered equations: 3 KiB
            // for current/history instead of 8 KiB per temporal draw.
            vertex_uniforms[0]=context_.uniform_pair(3,vs_constants.data(),prior?prior->constants.data():vs_constants.data(),sizeof(FsrState::Record::constants));
            for(unsigned i=0;i<5;++i){vertex_buffers[i+5]=vertex_buffers[i];offsets[i+5]=offsets[i];}
            if(prior)for(unsigned i=0;i<4;++i)if(prior->streams[i]){
                context_.retain(prior->streams[i]);vertex_buffers[i+5]=prior->streams[i]->buffer;offsets[i+5]=prior->offsets[i];}
            if(identity&&!native_up_&&!replaying_){auto [entry,created]=f.current.try_emplace(identity);
                if(created)++fsr_history_allocations;else ++fsr_history_reuses;
                auto& next=entry->second;++next.uses;if(next.uses>1)prior=nullptr;
                next.index_buffer=*index_buffer;std::memcpy(next.constants.data(),vs_constants.data(),sizeof next.constants);next.attributes=native_state_.attributes;next.strides=native_state_.strides;next.vertex_blobs=native_state_.vertex_blobs;next.index=indices;next.start=native_start_;next.count=native_count_;next.base=native_base_;
                for(unsigned i=0;i<4;++i){next.streams[i]=buffers[i]?*buffers[i]:std::shared_ptr<Buffer>{};next.offsets[i]=offsets[i];}}
        }
        const bool opaque_blend=render[RS_SRCBLEND]==2&&render[RS_DESTBLEND]==1&&render[RS_BLENDOP]==1;
        const float fix[]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,
            2.f*f.frame.jitter.x/float(f.colour->width),2.f*f.frame.jitter.y/float(f.colour->height),
            float(f.colour->width),float(f.colour->height),prior?1.f:0.f,render[RS_ALPHABLENDENABLE]&&!opaque_blend?1.f:0.f};
        vertex_uniforms[1]=context_.uniform(4,fix,sizeof fix);
    }
#endif
