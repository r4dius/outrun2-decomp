#pragma once
#include "platform/gameplay_diagnostics.hpp"
#include "platform/diagnostic_resources.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <vector>
#include <zlib.h>

namespace outrun::platform::draw_census {
using Word=std::uint32_t;
using Matrix=std::array<Word,16>;
// One requested CPU frame only. This records submitted PMT work, including
// geometry later rejected by the GPU. It does not measure pixel visibility.
struct Row {
    Word flush{},queue_tag{},animation_frame{};
    bool animation_blend_known{};
    std::array<Word,4> animation_blend{};
    std::array<Word,15> entry{};
    Word bank{},object{},node{},mesh{},primitive{},draw{},pass{},group{};
    Word material{},material_flags{},node_flags{},entry_flags{},palette{},morph{},morph_weight{};
    Word topology{},base{},start{},count{},stride{},fvf{},vertex_kind{},vertex_frames{};
    Word vertex_shader{},declaration{};
    // Z enable/write/function, blend, alpha enable/function/reference, cull,
    // colour write, constant depth bias and slope bias, in that order.
    std::array<Word,11> states{};
    std::array<Word,6> viewport{};
    Matrix world{},view{},projection{};
};
struct Bank {Word id{},video_crc{},source_crc{};std::size_t video_bytes{},source_bytes{};};
// Optional host-only proof data. Ordinary censuses keep their existing rows and
// allocate none of these snapshots. Raw constant bits include unused registers
// so a batch planner can prove which values vary instead of guessing from IDs.
struct SurfaceState {
    Word row{},pixel_shader{},index_buffer{},vertex_config{},pixel_variant{},pixel_mode{};
    Word sky_exposure{},sampler_dirty{},authored_samplers{};
    std::array<Word,4> vertex_buffers{};
    std::array<Word,256> render{};
    std::array<std::array<Word,14>,16> sampler{};
    std::array<std::array<Word,33>,8> stage{};
    std::array<Word,16> textures{};
    std::array<std::array<Word,4>,8> pixel_constants{};
    std::array<std::array<Word,4>,256> vertex_constants{};
    std::array<Word,4> texture_eye{},texture_mode{},texture_type{};
    std::vector<Word> vertex_tokens,pixel_tokens,vertex_blobs,pixel_blobs,vertex_inputs,declaration;
    // All-state mode only: exact bindings/context, not an occlusion certificate.
    Word target{},depth_surface{},context_safe{},transparency_aa{},temporal_active{},redirects_active{};
    std::array<Word,4> stream_buffers{},stream_offsets{},stream_strides{},texture_keys{},texture_owned_pmt{};
    Word index_source_known{},index_source_offset{},index_source_bytes{};
    std::array<DiagnosticTextureAlpha,16> texture_alpha;
};
struct Capture {
    static constexpr std::size_t MaxRows=8192,MaxBanks=128;
    std::string path;
    std::vector<Row> rows;
    std::vector<Bank> banks;
    std::vector<SurfaceState> surface_states;
    bool surface_proof{};
    bool surface_all{};
    Word surface_dropped{};
    unsigned frame{},mode{};
    std::uint64_t attempted{},dropped{},bank_overflow{};
    std::uint64_t disabled_features{};
    bool active{},worker_transition{};
    Word flushes{};
    double checksum_ms{},collection_ms{};
    mutable double write_ms{};
    static Word checksum(const std::uint8_t* data,std::size_t bytes){
        if(!data)return 0;
        auto crc=crc32(0,Z_NULL,0);std::size_t at=0;
        while(at<bytes){const auto n=unsigned((bytes-at)>(1u<<20)?(1u<<20):(bytes-at));
            crc=crc32(crc,data+at,n);at+=n;}
        return Word(crc);
    }
    Word record(const Row& row,const std::uint8_t* video,std::size_t bytes,const std::uint8_t* source=nullptr,std::size_t source_bytes=0) noexcept {
        if(!active)return MaxRows;
        ++attempted;
        if(rows.size()==MaxRows){++dropped;return MaxRows;}
        bool found=false;for(const auto& bank:banks)if(bank.id==row.bank){found=true;break;}
        if(!found){
            if(banks.size()==MaxBanks)++bank_overflow;
            else{
                const auto begin=std::chrono::steady_clock::now();
                banks.push_back({row.bank,checksum(video,bytes),checksum(source,source_bytes),bytes,source_bytes});
                checksum_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
            }
        }
        rows.push_back(row);
        return Word(rows.size()-1);
    }
    static void words(std::FILE* file,const Word* values,std::size_t count){
        std::fputc('[',file);for(std::size_t i=0;i<count;++i)std::fprintf(file,"%s%u",i?",":"",values[i]);std::fputc(']',file);
    }
    bool write() const noexcept {
        const auto begin=std::chrono::steady_clock::now();
        // Large writes avoid a separate SD operation for every formatted word.
        // Keep this buffer off the gameplay thread's limited stack and alive
        // until fclose has flushed it. An allocation failure leaves play intact.
        const std::unique_ptr<char[]> buffer(new(std::nothrow) char[64*1024]);
        if(!buffer)return false;
        auto* file=std::fopen(path.c_str(),"wb");if(!file)return false;
        if(std::setvbuf(file,buffer.get(),_IOFBF,64*1024)!=0){std::fclose(file);return false;}
        std::fprintf(file,"{\"format\":\"OutRun PMT draw census v2\",\"frame\":%u,\"mode\":%u,\"attempted\":%llu,\"dropped\":%llu,\"bank_overflow\":%llu,",
            frame,mode,(unsigned long long)attempted,(unsigned long long)dropped,(unsigned long long)bank_overflow);
        std::fprintf(file,"\"disabled_features\":%llu,\"worker_transition\":%s,",(unsigned long long)disabled_features,worker_transition?"true":"false");
        std::fprintf(file,"\"flushes\":%u,\"checksum_ms\":%.6f,\"collection_ms\":%.6f,",flushes,checksum_ms,collection_ms);
        std::fprintf(file,"\"scope\":\"One intrusive main-target PMT submission frame. Raw IEEE-754 matrix words. No pixel-visibility, whole-frame coverage or performance acceptance.\",\"banks\":[");
        for(std::size_t i=0;i<banks.size();++i){const auto& bank=banks[i];
            std::fprintf(file,"%s{\"id\":%u,\"video_bytes\":%llu,\"video_crc32\":\"%08x\",\"source_bytes\":%llu,\"source_crc32\":\"%08x\"}",i?",":"",bank.id,(unsigned long long)bank.video_bytes,bank.video_crc,(unsigned long long)bank.source_bytes,bank.source_crc);}
        std::fprintf(file,"],\"draws\":[\n");
        for(std::size_t i=0;i<rows.size();++i){const auto& r=rows[i];
            std::fprintf(file,"%s{\"flush\":%u,\"queue_tag\":%u,\"animation_frame\":%u,\"animation_blend_known\":%s,\"animation_blend\":",i?",":"",r.flush,r.queue_tag,r.animation_frame,r.animation_blend_known?"true":"false");
            words(file,r.animation_blend.data(),r.animation_blend.size());std::fprintf(file,",\"entry\":");words(file,r.entry.data(),r.entry.size());
            std::fprintf(file,",\"bank\":%u,\"object\":%u,\"node\":%u,\"mesh\":%u,\"primitive\":%u,\"draw\":%u,\"pass\":%u,\"group\":%u,"
                "\"material\":%u,\"material_flags\":%u,\"node_flags\":%u,\"entry_flags\":%u,\"palette\":%u,\"morph\":%u,\"morph_weight\":%u,"
                "\"topology\":%u,\"base\":%u,\"start\":%u,\"count\":%u,\"stride\":%u,\"fvf\":%u,\"vertex_kind\":%u,\"vertex_frames\":%u,\"vertex_shader\":%u,\"declaration\":%u,\"states\":",
                r.bank,r.object,r.node,r.mesh,r.primitive,r.draw,r.pass,r.group,r.material,r.material_flags,r.node_flags,r.entry_flags,r.palette,r.morph,r.morph_weight,
                r.topology,r.base,r.start,r.count,r.stride,r.fvf,r.vertex_kind,r.vertex_frames,r.vertex_shader,r.declaration);
            words(file,r.states.data(),r.states.size());std::fprintf(file,",\"viewport\":");words(file,r.viewport.data(),r.viewport.size());
            std::fprintf(file,",\"world\":");words(file,r.world.data(),r.world.size());std::fprintf(file,",\"view\":");words(file,r.view.data(),r.view.size());
            std::fprintf(file,",\"projection\":");words(file,r.projection.data(),r.projection.size());std::fprintf(file,"}\n");
        }
        std::fprintf(file,"]");
        if(surface_proof){
            std::fprintf(file,",\"surface_proof\":{\"format\":\"OutRun surface state proof v1\",\"dropped\":%u,\"scope\":\"Intrusive original draw states; no batch compatibility or gain inferred\",\"states\":[",surface_dropped);
            for(std::size_t i=0;i<surface_states.size();++i){const auto& s=surface_states[i];
                std::fprintf(file,"%s{\"row\":%u,\"pixel_shader\":%u,\"index_buffer\":%u,\"vertex_config\":%u,\"pixel_variant\":%u,\"pixel_mode\":%u,\"sky_exposure\":%u,\"sampler_dirty\":%u,\"authored_samplers\":%u",i?",":"",s.row,s.pixel_shader,s.index_buffer,s.vertex_config,s.pixel_variant,s.pixel_mode,s.sky_exposure,s.sampler_dirty,s.authored_samplers);
                auto field=[&](const char* name,const auto& values){std::fprintf(file,",\"%s\":",name);words(file,values.data(),values.size());};
                auto matrix=[&](const char* name,const auto& values){std::fprintf(file,",\"%s\":[",name);for(std::size_t j=0;j<values.size();++j){if(j)std::fputc(',',file);words(file,values[j].data(),values[j].size());}std::fputc(']',file);};
                field("vertex_buffers",s.vertex_buffers);field("render",s.render);matrix("sampler",s.sampler);matrix("stage",s.stage);field("textures",s.textures);
                matrix("pixel_constants",s.pixel_constants);matrix("vertex_constants",s.vertex_constants);
                field("texture_eye",s.texture_eye);field("texture_mode",s.texture_mode);field("texture_type",s.texture_type);
                field("vertex_tokens",s.vertex_tokens);field("pixel_tokens",s.pixel_tokens);field("vertex_blobs",s.vertex_blobs);field("pixel_blobs",s.pixel_blobs);field("vertex_inputs",s.vertex_inputs);field("declaration",s.declaration);
                if(surface_all){
                    std::fprintf(file,",\"target\":%u,\"depth_surface\":%u,\"context_safe\":%u,\"transparency_aa\":%u,\"temporal_active\":%u,\"redirects_active\":%u,\"index_source_known\":%u,\"index_source_offset\":%u,\"index_source_bytes\":%u",s.target,s.depth_surface,s.context_safe,s.transparency_aa,s.temporal_active,s.redirects_active,s.index_source_known,s.index_source_offset,s.index_source_bytes);
                    field("stream_buffers",s.stream_buffers);field("stream_offsets",s.stream_offsets);field("stream_strides",s.stream_strides);
                    field("texture_keys",s.texture_keys);field("texture_owned_pmt",s.texture_owned_pmt);
                    std::fprintf(file,",\"texture_alpha\":[");
                    for(std::size_t slot=0;slot<s.texture_alpha.size();++slot){const auto& alpha=s.texture_alpha[slot];
                        std::fprintf(file,"%s{\"known\":%s,\"handle\":%u,\"minimum_alpha\":%u,\"width\":%u,\"height\":%u,\"levels\":%u,\"faces\":%u,\"format\":%u,\"payload_crc32\":%u,\"content_revision\":%u,\"payload_bytes\":%llu}",slot?",":"",alpha.known?"true":"false",alpha.handle,alpha.minimum_alpha,alpha.width,alpha.height,alpha.levels,alpha.faces,alpha.format,alpha.payload_crc32,alpha.content_revision,(unsigned long long)alpha.payload_bytes);
                    }
                    std::fprintf(file,"]");
                }
                std::fputc('}',file);
            }
            std::fprintf(file,"]");
            if(surface_all)std::fprintf(file,",\"selection\":\"all-main-target-pmt-draws\",\"limit\":%llu,\"depth_scope\":\"Single serial queue flush only; no cross-flush depth reuse\"",(unsigned long long)MaxRows);
            std::fprintf(file,"}");
        }
        std::fprintf(file,"}\n");const bool ok=std::ferror(file)==0;const bool closed=std::fclose(file)==0;
        write_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
        return closed&&ok;
    }
};
inline std::unique_ptr<Capture> current;
inline bool requested{};
inline std::atomic_bool collecting{};
inline std::mutex capture_mutex;
inline bool active(){if constexpr(!gameplay_diag::Built)return false;return collecting.load(std::memory_order_acquire);}
inline Word begin_flush(bool serial){
    if(!active())return 0;
    const std::lock_guard<std::mutex> lock(capture_mutex);
    if(!active())return 0;
    if(!serial){current->worker_transition=true;return 0;}
    return ++current->flushes;
}
inline Word record(const Row& row,const std::uint8_t* video,std::size_t bytes,bool serial,const std::uint8_t* source=nullptr,std::size_t source_bytes=0){
    if(!active())return Capture::MaxRows;
    const std::lock_guard<std::mutex> lock(capture_mutex);
    if(!active())return Capture::MaxRows;
    if(!serial){current->worker_transition=true;return Capture::MaxRows;}
    return current->record(row,video,bytes,source,source_bytes);
}
inline bool surface_active(){
    if(!active())return false;
    const std::lock_guard<std::mutex> lock(capture_mutex);return active()&&current->surface_proof;
}
inline bool surface_all_active(){
    if(!active())return false;
    const std::lock_guard<std::mutex> lock(capture_mutex);return active()&&current->surface_proof&&current->surface_all;
}
inline void surface_record(SurfaceState state){
    if(!active())return;
    const std::lock_guard<std::mutex> lock(capture_mutex);
    if(!active()||!current->surface_proof||state.row>=current->rows.size())return;
    if(current->surface_states.size()>=(current->surface_all?Capture::MaxRows:1024u)){++current->surface_dropped;return;}
    try{current->surface_states.push_back(std::move(state));}catch(...){++current->surface_dropped;}
}
inline void surface_failure(){
    if(!active())return;
    const std::lock_guard<std::mutex> lock(capture_mutex);if(active())++current->surface_dropped;
}
inline bool request(std::string path){
    if constexpr(!gameplay_diag::Built)return false;
    if(requested||active())return false;
    try{
        auto capture=std::make_unique<Capture>();capture->path=std::move(path);
        capture->rows.reserve(Capture::MaxRows);capture->banks.reserve(Capture::MaxBanks);
        capture->surface_proof=DevSwitches&&OR2_ENV_ON("OR2_SURFACE_STATE_TRACE");
        if(capture->surface_proof){const auto* selection=std::getenv("OR2_SURFACE_STATE_TRACE");capture->surface_all=selection&&std::strcmp(selection,"all")==0;}
        current=std::move(capture);requested=true;return true;
    }catch(...){std::printf("[draw census] allocation failed; gameplay retained\n");return false;}
}
struct FrameScope {
    bool owner{};
    bool (*worker_running)(){};
    std::chrono::steady_clock::time_point begin{};
    FrameScope(unsigned frame,unsigned mode,bool serial,bool (*worker)()=nullptr):worker_running(worker){
        if constexpr(gameplay_diag::Built){
            if(requested&&serial&&gameplay_diag::race_mode(mode)&&!active()){
                current->frame=frame;current->mode=mode;current->active=true;
                current->disabled_features=gameplay_diag::applied.load();
                collecting.store(true,std::memory_order_release);requested=false;owner=true;
                begin=std::chrono::steady_clock::now();
            }
        }
    }
    ~FrameScope(){
        if(!owner)return;
        const std::lock_guard<std::mutex> lock(capture_mutex);
        collecting.store(false,std::memory_order_release);
        current->active=false;
        current->collection_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
        if(worker_running&&worker_running())current->worker_transition=true;
        const bool saved=current->write();
        std::printf("[draw census phases] checksum=%.3f ms collection=%.3f ms write=%.3f ms; checksum is included in collection\n",current->checksum_ms,current->collection_ms,current->write_ms);
        std::printf("[draw census] %s %s rows=%zu attempted=%llu dropped=%llu banks=%zu bank-overflow=%llu worker-transition=%u; intrusive frame excluded from ordinary performance conclusions\n",
            saved?"saved":"failed",current->path.c_str(),current->rows.size(),(unsigned long long)current->attempted,(unsigned long long)current->dropped,current->banks.size(),(unsigned long long)current->bank_overflow,unsigned(current->worker_transition));
        current.reset();
    }
};
}
