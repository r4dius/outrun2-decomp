#include "d3d12_context.hpp"
#include <d3dcompiler.h>
#include "render/hlsl_cache.hpp"
#include "render/pipeline_work_trace.hpp"
#include "system/dev_hooks.hpp"
#include "system/fault_log.hpp"
#include "system/port_fault.hpp"   // R103: OR2_PORT_FAULT
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <thread>
namespace outrun::render::d3d12 {
const char* env(const char* name){
    const auto* value=std::getenv((std::string("OR2_D3D12_")+name).c_str());
    if(value&&*value)return value;
    return d3d11_env(name);
}
void check(HRESULT hr,const char* what){if(FAILED(hr))throw std::runtime_error(std::string(what)+" failed (HRESULT "+std::to_string(unsigned(hr))+")");}
ComPtr<ID3DBlob> compile(const std::string& source,const char* entry,const char* target){
    return hlsl_cache::compile(source,"pc_shader",entry,target,D3DCOMPILE_OPTIMIZATION_LEVEL3);   // compiled once, kept on disk
}
namespace {
std::size_t align_up(std::size_t v,std::size_t a){return (v+a-1)/a*a;}
// The adapters in preference order (high performance first), hardware only.
template<class F> bool for_adapters(IDXGIFactory4* factory,F&& f){
    ComPtr<IDXGIFactory6> f6;factory->QueryInterface(IID_PPV_ARGS(&f6));
    for(UINT i=0;;++i){
        ComPtr<IDXGIAdapter1> adapter;
        const HRESULT hr=f6?f6->EnumAdapterByGpuPreference(i,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&adapter)):factory->EnumAdapters1(i,&adapter);
        if(hr==DXGI_ERROR_NOT_FOUND||FAILED(hr))return false;
        DXGI_ADAPTER_DESC1 d{};adapter->GetDesc1(&d);
        if(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
        if(f(adapter.Get(),d))return true;
    }
}
std::string utf8(const wchar_t* w){
    char out[256]{};WideCharToMultiByte(CP_UTF8,0,w,-1,out,int(sizeof out)-1,nullptr,nullptr);return out;
}
D3D12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE type){D3D12_HEAP_PROPERTIES h{};h.Type=type;return h;}
D3D12_RESOURCE_DESC buffer_desc(std::size_t bytes){
    D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;
    d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;
}
}
bool available(){
    static const int result=[]{
        ComPtr<IDXGIFactory4> factory;if(FAILED(CreateDXGIFactory2(0,IID_PPV_ARGS(&factory))))return 0;
        return for_adapters(factory.Get(),[](IDXGIAdapter1* a,const DXGI_ADAPTER_DESC1&){
            return SUCCEEDED(D3D12CreateDevice(a,D3D_FEATURE_LEVEL_11_0,__uuidof(ID3D12Device),nullptr));})?1:0;
    }();
    return result!=0;
}
void DescriptorPool::create(ID3D12Device* device,D3D12_DESCRIPTOR_HEAP_TYPE type,unsigned capacity){
    D3D12_DESCRIPTOR_HEAP_DESC d{};d.Type=type;d.NumDescriptors=capacity;
    check(device->CreateDescriptorHeap(&d,IID_PPV_ARGS(&heap_)),"CreateDescriptorHeap");
    start_=heap_->GetCPUDescriptorHandleForHeapStart();increment_=device->GetDescriptorHandleIncrementSize(type);capacity_=capacity;
}
unsigned DescriptorPool::allocate(){
    if(!free_.empty()){const auto s=free_.back();free_.pop_back();return s;}
    if(next_>=capacity_)throw std::runtime_error("Direct3D 12 descriptor pool full");
    return next_++;
}
Image::~Image(){
    if(!resource&&srv==~0u)return;
    auto& g=Graphics::get();
    if(resource)g.retire(std::move(resource));
    if(srv!=~0u)g.retire(g.srv_pool,srv);
}
D3D12_CPU_DESCRIPTOR_HANDLE Image::srv_handle()const{return Graphics::get().srv_pool.handle(srv);}
View::~View(){if(pool)Graphics::get().retire(*pool,slot);}
Graphics& Graphics::get(){
    // Never destroyed: images and views return their slots to it until exit.
    static Graphics* g=new Graphics();
    return *g;
}
Graphics::Graphics(){
    UINT factory_flags=0;
    if(env("DEBUG")){ComPtr<ID3D12Debug> debug;if(SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))){debug->EnableDebugLayer();factory_flags=DXGI_CREATE_FACTORY_DEBUG;}}
    check(CreateDXGIFactory2(factory_flags,IID_PPV_ARGS(&factory_)),"CreateDXGIFactory2");
    for_adapters(factory_.Get(),[&](IDXGIAdapter1* a,const DXGI_ADAPTER_DESC1& d){
        if(FAILED(D3D12CreateDevice(a,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device_))))return false;
        adapter_=utf8(d.Description);return true;});
    if(!device_)throw std::runtime_error("no Direct3D 12 adapter (feature level 11.0)");
    D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;
    check(device_->CreateCommandQueue(&q,IID_PPV_ARGS(&queue_)),"CreateCommandQueue");
    for(auto& f:frames_)check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&f.allocator)),"CreateCommandAllocator");
    check(device_->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,frames_[0].allocator.Get(),nullptr,IID_PPV_ARGS(&list_)),"CreateCommandList");
    check(device_->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence_)),"CreateFence");
    event_=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    {   D3D12_ROOT_PARAMETER p[RootSamplers+1]{};const UINT reg[8]{0,1,2,3,0,1,2,3};
        for(unsigned i=0;i<8;++i){p[i].ParameterType=D3D12_ROOT_PARAMETER_TYPE_CBV;p[i].Descriptor.ShaderRegister=reg[i];
            p[i].ShaderVisibility=i<4?D3D12_SHADER_VISIBILITY_VERTEX:D3D12_SHADER_VISIBILITY_PIXEL;}
        D3D12_DESCRIPTOR_RANGE views{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,12,0,0,0},samplers{D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER,6,0,0,0};
        p[RootViews].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;p[RootViews].DescriptorTable={1,&views};p[RootViews].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        p[RootSamplers].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;p[RootSamplers].DescriptorTable={1,&samplers};p[RootSamplers].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC d{RootSamplers+1,p,0,nullptr,D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
        ComPtr<ID3DBlob> blob,errors;
        if(FAILED(D3D12SerializeRootSignature(&d,D3D_ROOT_SIGNATURE_VERSION_1,&blob,&errors)))
            throw std::runtime_error(std::string("root signature: ")+(errors?static_cast<const char*>(errors->GetBufferPointer()):"unknown error"));
        check(device_->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&root_)),"CreateRootSignature");
    }
    {   D3D12_DESCRIPTOR_HEAP_DESC d{};d.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;d.NumDescriptors=Frames*ViewsPerFrame;d.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        check(device_->CreateDescriptorHeap(&d,IID_PPV_ARGS(&view_heap_)),"CreateDescriptorHeap(views)");
        d.Type=D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;d.NumDescriptors=SamplerSets*6;
        check(device_->CreateDescriptorHeap(&d,IID_PPV_ARGS(&sampler_heap_)),"CreateDescriptorHeap(samplers)");
        view_increment_=device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        sampler_increment_=device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
        srv_pool.create(device_.Get(),D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,65536);
        rtv_pool.create(device_.Get(),D3D12_DESCRIPTOR_HEAP_TYPE_RTV,8192);
        dsv_pool.create(device_.Get(),D3D12_DESCRIPTOR_HEAP_TYPE_DSV,2048);
        // Sets 0 and 1: linear and point clamp (the compositor, blits, FXAA).
        D3D12_SAMPLER_DESC s{};s.AddressU=s.AddressV=s.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;s.MaxLOD=D3D12_FLOAT32_MAX;s.MaxAnisotropy=1;s.ComparisonFunc=D3D12_COMPARISON_FUNC_NEVER;
        const auto base=sampler_heap_->GetCPUDescriptorHandleForHeapStart();
        for(unsigned set=0;set<2;++set){s.Filter=set?D3D12_FILTER_MIN_MAG_MIP_POINT:D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            for(unsigned k=0;k<6;++k)device_->CreateSampler(&s,{base.ptr+std::size_t(set*6+k)*sampler_increment_});}
    }
    open_list();
    open_pipelines();
    {   D3D12_RESOURCE_DESC t{};t.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;t.Width=t.Height=1;t.DepthOrArraySize=1;t.MipLevels=1;
        t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.SampleDesc.Count=1;
        const std::uint32_t black=0;
        dummy_2d_=texture(t,D3D12_RESOURCE_STATE_COPY_DEST);upload_texture(*dummy_2d_,0,&black,4,1,1);
        t.DepthOrArraySize=6;dummy_cube_=texture(t,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,true,true);
        for(unsigned f=0;f<6;++f)upload_texture(*dummy_cube_,f,&black,4,1,1);
        transition(*dummy_2d_,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);transition(*dummy_cube_,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        const std::vector<std::uint8_t> zeros(4096);
        zero_=buffer(zeros.data(),zeros.size(),D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    }
    {   D3D12_QUERY_HEAP_DESC d{};d.Type=D3D12_QUERY_HEAP_TYPE_TIMESTAMP;d.Count=Frames*2;
        check(device_->CreateQueryHeap(&d,IID_PPV_ARGS(&timestamps_)),"CreateQueryHeap(timestamps)");
        d.Type=D3D12_QUERY_HEAP_TYPE_OCCLUSION;d.Count=Frames;
        check(device_->CreateQueryHeap(&d,IID_PPV_ARGS(&occlusion_)),"CreateQueryHeap(occlusion)");
        const auto h=heap(D3D12_HEAP_TYPE_READBACK);const auto b=buffer_desc(Frames*3*8);
        check(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&b,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&query_readback_)),"CreateCommittedResource(queries)");
        void* p=nullptr;check(query_readback_->Map(0,nullptr,&p),"Map(queries)");query_data_=static_cast<const std::uint64_t*>(p);
        check(queue_->GetTimestampFrequency(&timestamp_frequency_),"GetTimestampFrequency");
        d.Type=D3D12_QUERY_HEAP_TYPE_OCCLUSION;d.Count=Frames*GameQueries;
        check(device_->CreateQueryHeap(&d,IID_PPV_ARGS(&game_heap_)),"CreateQueryHeap(game occlusion)");
        const auto g=buffer_desc(Frames*GameQueries*8);
        check(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&g,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&game_readback_)),"CreateCommittedResource(game queries)");
        void* q=nullptr;check(game_readback_->Map(0,nullptr,&q),"Map(game queries)");game_data_=static_cast<const std::uint64_t*>(q);
        frames_[frame_].serial=frame_serial_;
    }
    create_swap_chain();
    std::fprintf(stdout,"D3D12 display: %s, swap chain %ux%u\n",adapter_.c_str(),width_,height_);
}
void Graphics::open_list(){
    ID3D12DescriptorHeap* heaps[2]{view_heap_.Get(),sampler_heap_.Get()};
    list_->SetDescriptorHeaps(2,heaps);list_->SetGraphicsRootSignature(root_.Get());
    view_used_=0;++generation_;
}
void Graphics::submit(){
    auto& current=frames_[frame_];
    if(game_open_){list_->EndQuery(game_heap_.Get(),D3D12_QUERY_TYPE_OCCLUSION,game_slot_);game_open_=false;}
    if(current.game_used)list_->ResolveQueryData(game_heap_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_*GameQueries,current.game_used,
        game_readback_.Get(),std::uint64_t(frame_*GameQueries)*8);
    check(list_->Close(),"Close(command list)");
    ID3D12CommandList* lists[1]{list_.Get()};queue_->ExecuteCommandLists(1,lists);
    check(queue_->Signal(fence_.Get(),++fence_value_),"Signal");frames_[frame_].fence=fence_value_;current.fence_serial=current.serial;
}
Graphics::GameQuery Graphics::game_query_begin(){
    auto& f=frames_[frame_];
    if(game_open_||f.game_used>=GameQueries)return {};
    if(occlusion_open_){list_->EndQuery(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_);occlusion_open_=false;f.occlusion=false;}
    game_slot_=frame_*GameQueries+f.game_used++;game_open_=true;
    list_->BeginQuery(game_heap_.Get(),D3D12_QUERY_TYPE_OCCLUSION,game_slot_);
    return {game_slot_,f.serial};
}
void Graphics::game_query_end(const GameQuery& q){
    if(!game_open_||q.slot!=game_slot_)return;
    list_->EndQuery(game_heap_.Get(),D3D12_QUERY_TYPE_OCCLUSION,game_slot_);game_open_=false;
}
Graphics::QueryRead Graphics::game_query_read(const GameQuery& q,std::uint64_t& samples){
    if(q.slot>=Frames*GameQueries)return QueryRead::Lost;
    const auto& f=frames_[q.slot/GameQueries];
    if(f.serial!=q.serial)return QueryRead::Lost;
    if(f.fence_serial!=q.serial||fence_->GetCompletedValue()<f.fence)return QueryRead::Pending;
    samples=game_data_[q.slot];return QueryRead::Ready;
}
void Graphics::wait(std::uint64_t value){
    if(fence_->GetCompletedValue()>=value)return;
    check(fence_->SetEventOnCompletion(value,event_),"SetEventOnCompletion");WaitForSingleObject(event_,INFINITE);
}
void Graphics::recycle(Frame& f){
    if(f.queries)read_queries(unsigned(&f-frames_.data()));
    for(auto& c:f.chunks)if(c->size==ChunkBytes){c->used=0;spare_chunks_.push_back(std::move(c));}
    f.chunks.clear();f.garbage.clear();
    for(auto [pool,slot]:f.freed)pool->free(slot);
    f.freed.clear();
}
void Graphics::flush_wait(){
    if(occlusion_open_){list_->EndQuery(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_);occlusion_open_=false;frames_[frame_].occlusion=false;}
    submit();wait(fence_value_);
    auto& f=frames_[frame_];recycle(f);
    check(f.allocator->Reset(),"Reset(command allocator)");check(list_->Reset(f.allocator.Get(),nullptr),"Reset(command list)");
    // Every frame is done: the sampler sets of earlier frames are free again.
    sampler_sets_.clear();last_sampler_set_=0;
    open_list();
}
Graphics::Upload Graphics::upload(std::size_t bytes,std::size_t align){
    auto& chunks=frames_[frame_].chunks;
    Chunk* c=chunks.empty()?nullptr:chunks.back().get();
    std::size_t offset=c?align_up(c->used,align):0;
    if(!c||offset+bytes>c->size){
        std::unique_ptr<Chunk> next;
        if(bytes<=ChunkBytes&&!spare_chunks_.empty()){next=std::move(spare_chunks_.back());spare_chunks_.pop_back();}
        else{
            next=std::make_unique<Chunk>();next->size=std::max<std::size_t>(ChunkBytes,align_up(bytes,65536));
            const auto h=heap(D3D12_HEAP_TYPE_UPLOAD);const auto d=buffer_desc(next->size);
            check(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&next->resource)),"CreateCommittedResource(upload)");
            void* p=nullptr;check(next->resource->Map(0,nullptr,&p),"Map(upload)");next->cpu=static_cast<std::uint8_t*>(p);
        }
        chunks.push_back(std::move(next));c=chunks.back().get();offset=0;
    }
    c->used=offset+bytes;
    return {c->cpu+offset,c->resource->GetGPUVirtualAddress()+offset,c->resource.Get(),offset};
}
D3D12_GPU_VIRTUAL_ADDRESS Graphics::constants(const void* data,std::size_t bytes,std::size_t reserve){
    const auto size=align_up(std::max(bytes,reserve),256);auto u=upload(size,256);
    std::memcpy(u.cpu,data,bytes);if(size>bytes)std::memset(u.cpu+bytes,0,size-bytes);
    return u.gpu;
}
D3D12_GPU_DESCRIPTOR_HANDLE Graphics::views(const D3D12_CPU_DESCRIPTOR_HANDLE* srvs,unsigned count){
    if(view_used_+12>ViewsPerFrame)flush_wait();
    const unsigned base=frame_*ViewsPerFrame+view_used_;view_used_+=12;
    const auto cpu=view_heap_->GetCPUDescriptorHandleForHeapStart();
    for(unsigned k=0;k<12;++k){const auto src=k<count?srvs[k]:dummy_srv(k>=6);
        device_->CopyDescriptorsSimple(1,{cpu.ptr+std::size_t(base+k)*view_increment_},src,D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);}
    return {view_heap_->GetGPUDescriptorHandleForHeapStart().ptr+std::uint64_t(base)*view_increment_};
}
D3D12_GPU_DESCRIPTOR_HANDLE Graphics::fixed_sampler(unsigned set)const{
    return {sampler_heap_->GetGPUDescriptorHandleForHeapStart().ptr+std::uint64_t(set*6)*sampler_increment_};
}
D3D12_GPU_DESCRIPTOR_HANDLE Graphics::samplers(const std::array<D3D12_SAMPLER_DESC,6>& descs){
    // Most draws repeat the previous draw's samplers: no key, no lookup.
    if(last_sampler_set_&&std::memcmp(descs.data(),last_samplers_.data(),sizeof descs)==0)return fixed_sampler(last_sampler_set_);
    const SamplerKey key{descs};
    if(auto it=sampler_sets_.find(key);it!=sampler_sets_.end()){last_samplers_=descs;last_sampler_set_=it->second;return fixed_sampler(it->second);}
    if(sampler_sets_.size()+2>=SamplerSets)flush_wait();   // clears the cache
    const unsigned set=unsigned(sampler_sets_.size())+2;
    const auto base=sampler_heap_->GetCPUDescriptorHandleForHeapStart();
    for(unsigned k=0;k<6;++k)device_->CreateSampler(&descs[k],{base.ptr+std::size_t(set*6+k)*sampler_increment_});
    sampler_sets_[key]=set;last_samplers_=descs;last_sampler_set_=set;return fixed_sampler(set);
}
std::unique_ptr<Image> Graphics::texture(const D3D12_RESOURCE_DESC& desc,D3D12_RESOURCE_STATES initial,const D3D12_CLEAR_VALUE* clear,bool srv,bool cube,
                                         ComPtr<ID3D12Resource> made){
    auto image=std::make_unique<Image>();const auto h=heap(D3D12_HEAP_TYPE_DEFAULT);
    if(made)image->resource=std::move(made);
    else check(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&desc,initial,clear,IID_PPV_ARGS(&image->resource)),"CreateCommittedResource(texture)");
    image->width=unsigned(desc.Width);image->height=desc.Height;image->levels=desc.MipLevels;image->layers=desc.DepthOrArraySize;image->cube=cube;
    image->states.assign(std::size_t(image->levels)*image->layers,initial);
    if(srv){
        image->srv=srv_pool.allocate();
        D3D12_SHADER_RESOURCE_VIEW_DESC v{};v.Format=desc.Format;v.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        if(cube){v.ViewDimension=D3D12_SRV_DIMENSION_TEXTURECUBE;v.TextureCube.MipLevels=desc.MipLevels;}
        else{v.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;v.Texture2D.MipLevels=desc.MipLevels;}
        device_->CreateShaderResourceView(image->resource.Get(),&v,srv_pool.handle(image->srv));
    }
    return image;
}
D3D12_RESOURCE_DESC Graphics::buffer_resource_desc(std::size_t bytes){return buffer_desc(align_up(bytes,4));}
void Graphics::prepare(std::uint64_t key,const D3D12_RESOURCE_DESC& desc,D3D12_RESOURCE_STATES initial){
    std::lock_guard<std::mutex> g(prepare_mutex_);
    // Port (R98): a quarter of the hardware threads (1 to 3), never joined: Graphics lives until exit
    if(prepare_threads_.empty())for(unsigned k=0,n=OR2_ENV_COUNT("OR2_PREPARE_THREADS")?OR2_ENV_COUNT("OR2_PREPARE_THREADS"):std::clamp(std::thread::hardware_concurrency()/4u,1u,3u);k<n;++k)prepare_threads_.emplace_back([this]{prepare_loop();});
    made_.erase(key);
    prepare_jobs_.push_back({key,desc,initial});prepare_wake_.notify_one();
}
void Graphics::prepare_loop(){
    for(;;){
        PrepareJob job;
        {std::unique_lock<std::mutex> g(prepare_mutex_);
         // the first job whose key no other thread is making
         auto next=[&]{for(auto j=prepare_jobs_.begin();j!=prepare_jobs_.end();++j)if(!preparing(j->key))return j;return prepare_jobs_.end();};
         prepare_wake_.wait(g,[&]{return next()!=prepare_jobs_.end();});
         const auto j=next();job=*j;prepare_jobs_.erase(j);preparing_.push_back(job.key);}
        const auto h=heap(D3D12_HEAP_TYPE_DEFAULT);ComPtr<ID3D12Resource> r;
        if(FAILED(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&job.desc,job.initial,nullptr,IID_PPV_ARGS(&r))))r.Reset();
        {std::lock_guard<std::mutex> g(prepare_mutex_);
         if(r)made_[job.key]={job.desc,std::move(r)};
         preparing_.erase(std::find(preparing_.begin(),preparing_.end(),job.key));}
        prepare_done_.notify_all();prepare_wake_.notify_all();   // a job of this key may wait
    }
}
ComPtr<ID3D12Resource> Graphics::prepared(std::uint64_t key,const D3D12_RESOURCE_DESC& desc){
    std::unique_lock<std::mutex> g(prepare_mutex_);
    // Still queued (not started): taken out, the caller makes it now (one resource), instead of waiting
    // for every job queued before it (a section's textures: 3 to 5 ms at a first bind, 2026-11-06).
    for(auto j=prepare_jobs_.begin();j!=prepare_jobs_.end();++j)if(j->key==key){prepare_jobs_.erase(j);return nullptr;}
    // Being made by the worker: taken out of its hands would race it, so wait for this one.
    if(preparing(key))prepare_done_.wait(g,[&]{return !preparing(key);});
    const auto it=made_.find(key);if(it==made_.end())return nullptr;
    auto m=std::move(it->second);made_.erase(it);
    if(std::memcmp(&m.desc,&desc,sizeof desc)!=0)return nullptr;   // the object changed since
    return std::move(m.resource);
}
bool Graphics::prepare_pending(std::uint64_t key){
    std::lock_guard<std::mutex> g(prepare_mutex_);
    if(preparing(key))return true;
    for(const auto& j:prepare_jobs_)if(j.key==key)return true;
    return false;
}
void Graphics::forget_prepared(std::uint64_t key){
    std::lock_guard<std::mutex> g(prepare_mutex_);
    made_.erase(key);
    for(auto it=prepare_jobs_.begin();it!=prepare_jobs_.end();)it=it->key==key?prepare_jobs_.erase(it):std::next(it);
}
std::unique_ptr<Image> Graphics::buffer(const void* data,std::size_t bytes,D3D12_RESOURCE_STATES state,ComPtr<ID3D12Resource> made){
    auto image=std::make_unique<Image>();const auto h=heap(D3D12_HEAP_TYPE_DEFAULT);const auto d=buffer_desc(align_up(bytes,4));
    if(made)image->resource=std::move(made);
    else check(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&image->resource)),"CreateCommittedResource(buffer)");
    image->width=unsigned(d.Width);image->states.assign(1,D3D12_RESOURCE_STATE_COPY_DEST);
    auto u=upload(bytes,256);std::memcpy(u.cpu,data,bytes);
    list_->CopyBufferRegion(image->resource.Get(),0,u.resource,u.offset,bytes);
    transition(*image,0,state);
    return image;
}
void Graphics::upload_texture(Image& image,unsigned subresource,const void* rgba,std::size_t row_bytes,unsigned w,unsigned h){
    const std::size_t pitch=align_up(std::size_t(w)*4,D3D12_TEXTURE_DATA_PITCH_ALIGNMENT);
    auto u=upload(pitch*h,D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT);
    for(unsigned y=0;y<h;++y)std::memcpy(u.cpu+pitch*y,static_cast<const std::uint8_t*>(rgba)+row_bytes*y,std::size_t(w)*4);
    transition(image,subresource,D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=image.resource.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=subresource;
    D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=u.resource;src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint.Offset=u.offset;src.PlacedFootprint.Footprint={DXGI_FORMAT_R8G8B8A8_UNORM,w,h,1,UINT(pitch)};
    list_->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
}
void Graphics::upload_blocks(Image& image,unsigned subresource,const void* blocks,std::size_t row_bytes){
    // The copyable footprint of the subresource (block rows, aligned pitch), as the driver wants it.
    const auto desc=image.resource->GetDesc();D3D12_PLACED_SUBRESOURCE_FOOTPRINT f{};UINT rows=0;UINT64 row_size=0,total=0;
    device_->GetCopyableFootprints(&desc,subresource,1,0,&f,&rows,&row_size,&total);
    auto u=upload(std::size_t(total),D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT);
    const std::size_t n=std::min<std::size_t>(row_bytes,std::size_t(row_size));
    for(UINT y=0;y<rows;++y)std::memcpy(u.cpu+std::size_t(f.Footprint.RowPitch)*y,static_cast<const std::uint8_t*>(blocks)+row_bytes*y,n);
    transition(image,subresource,D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=image.resource.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=subresource;
    D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=u.resource;src.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint.Offset=u.offset;src.PlacedFootprint.Footprint=f.Footprint;
    list_->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
}
void Graphics::transition(Image& image,unsigned subresource,D3D12_RESOURCE_STATES state){
    D3D12_RESOURCE_BARRIER barriers[64];unsigned n=0;
    auto barrier=[&](unsigned sub,D3D12_RESOURCE_STATES before){
        if(n==64){list_->ResourceBarrier(n,barriers);n=0;}
        auto& b=barriers[n++];b={};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition.pResource=image.resource.Get();
        b.Transition.Subresource=sub;b.Transition.StateBefore=before;b.Transition.StateAfter=state;};
    if(subresource==~0u){
        const bool uniform=std::all_of(image.states.begin(),image.states.end(),[&](auto s){return s==image.states[0];});
        if(uniform){if(image.states[0]!=state)barrier(D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,image.states[0]);}
        else for(unsigned s=0;s<image.states.size();++s)if(image.states[s]!=state)barrier(s,image.states[s]);
        std::fill(image.states.begin(),image.states.end(),state);
    }else{
        if(image.states.at(subresource)!=state)barrier(subresource,image.states[subresource]);
        image.states[subresource]=state;
    }
    if(n)list_->ResourceBarrier(n,barriers);
}
void Graphics::retire(ComPtr<ID3D12Resource> resource){frames_[frame_].garbage.push_back(std::move(resource));}
void Graphics::retire(DescriptorPool& pool,unsigned slot){frames_[frame_].freed.emplace_back(&pool,slot);}
ID3D12PipelineState* Graphics::pipeline(const std::string& key,const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc){
    auto& p=pipelines_[key];
    if(p)return p.Get();
    // R103: made ahead (the warm-up's): taken, made here if not begun, waited for if being made
    {std::unique_lock<std::mutex> g(pso_mutex_);
     if(const auto it=pso_ahead_.find(key);it!=pso_ahead_.end()){
         const auto job=it->second;pso_ahead_.erase(it);
         if(job->state==0u){pso_jobs_.erase(std::find(pso_jobs_.begin(),pso_jobs_.end(),job));g.unlock();
             PipelineWorkTrace work("d3d12","draw-claim");
             bool loaded=false;try{p=make_pipeline(job->desc,loaded);}catch(...){OR2_PORT_FAULT();p.Reset();}work.finish(loaded);}
         else{pso_done_.wait(g,[&]{return job->state==2u;});p=job->made;}
         if(p)return p.Get();
     }}
    // A pipeline the catalogue warm-up did not build: logged with its time, the "no pipeline
    // built in race" check (the Vulkan context's late counter). One found in the library
    // (the warm-up built it under another key: shader blobs per program handle) costs
    // tens of microseconds and is not counted.
    const auto begin=std::chrono::steady_clock::now();
    struct Late{Graphics& g;const std::string& key;std::chrono::steady_clock::time_point t;bool loaded{};
        ~Late(){if(g.warming_||loaded)return;++g.late_pipelines_;const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
            std::fprintf(stdout,"[d3d12-pso] late #%u: built outside the warm-ups (key %.12s, %zu bytes) in %.3f ms\n",g.late_pipelines_,key.c_str(),key.size(),ms);
            if(g.playing_)platform::fault_log("[shaders] a Direct3D 12 pipeline was built during play in %.1f ms (#%u): missing from the shader catalogue",ms,g.late_pipelines_);}} late{*this,key,begin};
    bool loaded=false;p=make_pipeline(desc,loaded);late.loaded=loaded;
    return p.Get();
}
ComPtr<ID3D12PipelineState> Graphics::make_pipeline(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc,bool& loaded){
    ComPtr<ID3D12PipelineState> p;loaded=false;
    if(library_){
        // The library's name: the description's contents (the key holds shader blob
        // addresses, which change from one launch to the next), as two 64-bit FNV-1a hashes.
        std::uint64_t a=1469598103934665603ull,b=0x84222325cbf29ce4ull;
        auto mix=[&](const void* data,std::size_t n){const auto* p=static_cast<const unsigned char*>(data);
            for(std::size_t i=0;i<n;++i){a=(a^p[i])*1099511628211ull;b=(b^p[i])*0x100000001b3ull+0x9e37;}};
        auto mix_value=[&](const auto& v){mix(&v,sizeof v);};
        mix_value(desc.VS.BytecodeLength);mix(desc.VS.pShaderBytecode,desc.VS.BytecodeLength);
        mix_value(desc.PS.BytecodeLength);mix(desc.PS.pShaderBytecode,desc.PS.BytecodeLength);
        mix_value(desc.BlendState);mix_value(desc.SampleMask);mix_value(desc.RasterizerState);mix_value(desc.DepthStencilState);
        mix_value(desc.InputLayout.NumElements);
        for(UINT i=0;i<desc.InputLayout.NumElements;++i){const auto& e=desc.InputLayout.pInputElementDescs[i];
            mix(e.SemanticName,std::strlen(e.SemanticName));mix_value(e.SemanticIndex);mix_value(e.Format);mix_value(e.InputSlot);
            mix_value(e.AlignedByteOffset);mix_value(e.InputSlotClass);mix_value(e.InstanceDataStepRate);}
        mix_value(desc.IBStripCutValue);mix_value(desc.PrimitiveTopologyType);mix_value(desc.NumRenderTargets);mix_value(desc.RTVFormats);
        mix_value(desc.DSVFormat);mix_value(desc.SampleDesc);mix_value(desc.Flags);
        wchar_t name[48];std::swprintf(name,48,L"%016llx%016llx",(unsigned long long)a,(unsigned long long)b);
        // R103: one thread at a time per name (the library's one exception to its thread safety)
        {std::unique_lock<std::mutex> g(names_mutex_);names_free_.wait(g,[&]{return !names_in_use_.count(name);});names_in_use_.insert(name);}
        struct Release{Graphics& g;const wchar_t* name;~Release(){{std::lock_guard<std::mutex> l(g.names_mutex_);g.names_in_use_.erase(name);}g.names_free_.notify_all();}} release{*this,name};
        // Not found, or found with another description (a driver or shader change): built and stored.
        if(SUCCEEDED(library_->LoadGraphicsPipeline(name,&desc,IID_PPV_ARGS(&p)))){loaded=true;return p;}
        check(device_->CreateGraphicsPipelineState(&desc,IID_PPV_ARGS(&p)),"CreateGraphicsPipelineState");
        if(SUCCEEDED(library_->StorePipeline(name,p.Get())))library_dirty_=true;
        return p;
    }
    check(device_->CreateGraphicsPipelineState(&desc,IID_PPV_ARGS(&p)),"CreateGraphicsPipelineState");
    return p;
}
bool Graphics::pipelines_ahead(){return !OR2_ENV_ON("OR2_D3D12_PSO_INLINE");}
void Graphics::pipeline_ahead(const std::string& key,const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc){
    if(const auto it=pipelines_.find(key);it!=pipelines_.end()&&it->second)return;
    std::lock_guard<std::mutex> g(pso_mutex_);
    if(pso_ahead_.count(key))return;
    auto j=std::make_shared<PipelineJob>();j->key=key;j->desc=desc;
    // the description's pointers: copies the job owns (the warm-up's dummy objects go at its end)
    j->root=desc.pRootSignature;
    j->vs.assign(static_cast<const std::uint8_t*>(desc.VS.pShaderBytecode),static_cast<const std::uint8_t*>(desc.VS.pShaderBytecode)+desc.VS.BytecodeLength);
    j->ps.assign(static_cast<const std::uint8_t*>(desc.PS.pShaderBytecode),static_cast<const std::uint8_t*>(desc.PS.pShaderBytecode)+desc.PS.BytecodeLength);
    j->desc.VS={j->vs.data(),j->vs.size()};j->desc.PS={j->ps.data(),j->ps.size()};
    j->names.reserve(desc.InputLayout.NumElements);
    for(UINT i=0;i<desc.InputLayout.NumElements;++i){j->elements.push_back(desc.InputLayout.pInputElementDescs[i]);j->names.emplace_back(j->elements.back().SemanticName);}
    for(UINT i=0;i<desc.InputLayout.NumElements;++i)j->elements[i].SemanticName=j->names[i].c_str();
    j->desc.InputLayout={j->elements.data(),desc.InputLayout.NumElements};
    if(desc.DS.BytecodeLength||desc.HS.BytecodeLength||desc.GS.BytecodeLength||desc.StreamOutput.NumEntries||desc.CachedPSO.CachedBlobSizeInBytes)return;   // not this device's: built at its draw
    // a quarter of the hardware threads (1 to 3), as the resource prepare threads; never joined: Graphics lives until exit
    if(pso_threads_.empty())for(unsigned k=0,n=std::clamp(std::thread::hardware_concurrency()/4u,1u,3u);k<n;++k)pso_threads_.emplace_back([this]{pso_loop();});
    pso_ahead_.emplace(key,j);pso_jobs_.push_back(std::move(j));pso_wake_.notify_one();
}
void Graphics::pso_loop(){
    for(;;){
        std::shared_ptr<PipelineJob> job;
        {std::unique_lock<std::mutex> g(pso_mutex_);pso_wake_.wait(g,[&]{return !pso_jobs_.empty();});
         job=std::move(pso_jobs_.front());pso_jobs_.pop_front();job->state=1u;++pso_making_;}
        ComPtr<ID3D12PipelineState> p;bool loaded=false;
        PipelineWorkTrace work("d3d12","worker");
        try{p=make_pipeline(job->desc,loaded);}catch(...){OR2_PORT_FAULT();p.Reset();}   // failed: its draw builds it (and reports)
        work.finish(loaded);
        {std::lock_guard<std::mutex> g(pso_mutex_);job->made=std::move(p);job->state=2u;--pso_making_;}
        pso_done_.notify_all();
    }
}
void Graphics::pipelines_ahead_wait(){
    std::unique_lock<std::mutex> g(pso_mutex_);
    pso_done_.wait(g,[&]{return pso_jobs_.empty()&&!pso_making_;});
}
void Graphics::open_pipelines(){
    const char* shaders=std::getenv("OR2_HLSL_CACHE");if(!shaders||!*shaders||env("NO_PIPELINE_CACHE"))return;
    ComPtr<ID3D12Device1> device1;if(FAILED(device_.As(&device1)))return;
    std::string dir(shaders);const auto slash=dir.find_last_of("/\\");dir=slash==std::string::npos?std::string():dir.substr(0,slash+1);
    library_path_=dir+"d3d12-pipelines.cache";
    if(std::FILE* f=std::fopen(library_path_.c_str(),"rb")){
        std::fseek(f,0,SEEK_END);const long n=std::ftell(f);std::fseek(f,0,SEEK_SET);
        if(n>0){library_blob_.resize(std::size_t(n));if(std::fread(library_blob_.data(),1,library_blob_.size(),f)!=library_blob_.size())library_blob_.clear();}
        std::fclose(f);
    }
    // The blob must stay alive with the library; a stale one (another driver) is refused: start empty.
    if(library_blob_.empty()||FAILED(device1->CreatePipelineLibrary(library_blob_.data(),library_blob_.size(),IID_PPV_ARGS(&library_)))){
        library_blob_.clear();library_.Reset();
        if(FAILED(device1->CreatePipelineLibrary(nullptr,0,IID_PPV_ARGS(&library_)))){library_.Reset();return;}
    }
    std::fprintf(stdout,"D3D12 pipeline library: %zu bytes loaded from %s\n",library_blob_.size(),library_path_.c_str());
}
void Graphics::save_pipelines(){
    pipelines_ahead_wait();   // R103: no pipeline thread storing while it is serialized
    if(!library_||!library_dirty_)return;
    library_dirty_=false;
    std::vector<std::uint8_t> data(library_->GetSerializedSize());
    if(data.empty()||FAILED(library_->Serialize(data.data(),data.size())))return;
    const auto temp=library_path_+".tmp";
    std::FILE* f=std::fopen(temp.c_str(),"wb");if(!f)return;
    const bool ok=std::fwrite(data.data(),1,data.size(),f)==data.size();
    if(std::fclose(f)!=0||!ok){std::remove(temp.c_str());return;}
    std::remove(library_path_.c_str());   // the CRT rename does not replace a file on Windows
    if(std::rename(temp.c_str(),library_path_.c_str())!=0)std::remove(temp.c_str());
}
void Graphics::create_swap_chain(){
    const auto w=d3d11_window();
    if(!w.core_window){ComPtr<IDXGIFactory5> f5;BOOL allow=FALSE;
        if(SUCCEEDED(factory_.As(&f5))&&SUCCEEDED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING,&allow,sizeof allow))&&allow){
            tearing_=true;swap_flags_=DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;}}
    // The vertical sync wait made explicit (present_paced), as the D3D11 display.
    swap_flags_|=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    DXGI_SWAP_CHAIN_DESC1 d{};d.Width=w.width;d.Height=w.height;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
    d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.BufferCount=buffers_;d.Scaling=DXGI_SCALING_STRETCH;
    d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;d.Flags=swap_flags_;
    ComPtr<IDXGISwapChain1> chain;
    if(w.core_window)check(factory_->CreateSwapChainForCoreWindow(queue_.Get(),static_cast<IUnknown*>(w.core_window),&d,nullptr,&chain),"CreateSwapChainForCoreWindow");
    else{
        check(factory_->CreateSwapChainForHwnd(queue_.Get(),static_cast<HWND>(w.hwnd),&d,nullptr,nullptr,&chain),"CreateSwapChainForHwnd");
        // Alt+Enter is the port's borderless full screen, not DXGI's exclusive mode.
        factory_->MakeWindowAssociation(static_cast<HWND>(w.hwnd),DXGI_MWA_NO_ALT_ENTER);
    }
    check(chain.As(&swap_chain_),"IDXGISwapChain3");
    if(SUCCEEDED(swap_chain_->SetMaximumFrameLatency(2)))latency_=swap_chain_->GetFrameLatencyWaitableObject();
    width_=w.width;height_=w.height;output_views();
}
void Graphics::output_views(){
    for(unsigned i=0;i<buffers_;++i){
        auto image=std::make_unique<Image>();check(swap_chain_->GetBuffer(i,IID_PPV_ARGS(&image->resource)),"GetBuffer");
        image->width=width_;image->height=height_;image->states.assign(1,D3D12_RESOURCE_STATE_PRESENT);
        auto view=std::make_unique<View>();view->pool=&rtv_pool;view->slot=rtv_pool.allocate();
        device_->CreateRenderTargetView(image->resource.Get(),nullptr,view->handle());
        outputs_[i]=std::move(image);output_rtvs_[i]=std::move(view);
    }
}
void Graphics::release_output(){
    save_pipelines();
    if(!swap_chain_)return;
    flush_wait();
    for(unsigned i=0;i<buffers_;++i){if(outputs_[i])outputs_[i]->resource.Reset();outputs_[i].reset();output_rtvs_[i].reset();}
    if(latency_){CloseHandle(latency_);latency_=nullptr;}
    swap_chain_.Reset();width_=height_=0;
}
void Graphics::follow_window(){
    if(!swap_chain_){create_swap_chain();std::fprintf(stdout,"D3D12 display: swap chain %ux%u\n",width_,height_);return;}
    const auto w=d3d11_window();
    if(!w.width||!w.height||(w.width==width_&&w.height==height_))return;
    flush_wait();
    // ResizeBuffers needs every reference to the old images gone (not retired).
    for(unsigned i=0;i<buffers_;++i){outputs_[i]->resource.Reset();outputs_[i].reset();output_rtvs_[i].reset();}
    check(swap_chain_->ResizeBuffers(0,w.width,w.height,DXGI_FORMAT_UNKNOWN,swap_flags_),"ResizeBuffers");
    width_=w.width;height_=w.height;output_views();
    std::fprintf(stdout,"D3D12 display: swap chain %ux%u\n",width_,height_);
}
void Graphics::begin_output(){transition(*outputs_[swap_chain_->GetCurrentBackBufferIndex()],~0u,D3D12_RESOURCE_STATE_RENDER_TARGET);}
D3D12_CPU_DESCRIPTOR_HANDLE Graphics::output_rtv()const{return output_rtvs_[swap_chain_->GetCurrentBackBufferIndex()]->handle();}
void Graphics::begin_gpu_frame(){
    list_->EndQuery(timestamps_.Get(),D3D12_QUERY_TYPE_TIMESTAMP,frame_*2);
    list_->BeginQuery(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_);occlusion_open_=true;frames_[frame_].occlusion=true;
}
void Graphics::end_gpu_frame(){
    if(occlusion_open_){
        list_->EndQuery(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_);occlusion_open_=false;
        list_->ResolveQueryData(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_,1,query_readback_.Get(),std::uint64_t(Frames*2+frame_)*8);
    }
    list_->EndQuery(timestamps_.Get(),D3D12_QUERY_TYPE_TIMESTAMP,frame_*2+1);
    list_->ResolveQueryData(timestamps_.Get(),D3D12_QUERY_TYPE_TIMESTAMP,frame_*2,2,query_readback_.Get(),std::uint64_t(frame_)*16);
    frames_[frame_].queries=true;
}
void Graphics::read_queries(unsigned slot){
    auto& f=frames_[slot];f.queries=false;
    const auto t0=query_data_[slot*2],t1=query_data_[slot*2+1];
    if(timestamp_frequency_&&t1>=t0)gpu_ns_=std::uint64_t(double(t1-t0)*1e9/double(timestamp_frequency_));
    if(f.occlusion)pixels_+=query_data_[Frames*2+slot];
    f.occlusion=false;
}
// Development: OR2_D3D12_SCREENSHOT_DIR=<folder> (or OR2_WINDOWS_SCREENSHOT_DIR / the
// D3D11 one) writes every 60th presented frame as frame-NNNN.ppm.
void Graphics::screenshot(){
    static const char* dir=[]{const char* d=env("SCREENSHOT_DIR");return d?d:d3d11_env("SCREENSHOT_DIR");}();
    static unsigned frame=0;
    if(!dir||(frame++%60u)!=0u)return;
    auto& out=*outputs_[swap_chain_->GetCurrentBackBufferIndex()];
    const std::size_t pitch=align_up(std::size_t(width_)*4,D3D12_TEXTURE_DATA_PITCH_ALIGNMENT);
    const auto h=heap(D3D12_HEAP_TYPE_READBACK);const auto d=buffer_desc(pitch*height_);
    ComPtr<ID3D12Resource> readback;
    if(FAILED(device_->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&readback))))return;
    transition(out,~0u,D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=out.resource.Get();src.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=readback.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint.Footprint={DXGI_FORMAT_R8G8B8A8_UNORM,width_,height_,1,UINT(pitch)};
    list_->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
    flush_wait();
    void* p=nullptr;if(FAILED(readback->Map(0,nullptr,&p)))return;
    char name[64];std::snprintf(name,sizeof name,"/frame-%04u.ppm",frame/60u);
    if(std::FILE* f=std::fopen((std::string(dir)+name).c_str(),"wb")){
        std::fprintf(f,"P6\n%u %u\n255\n",width_,height_);
        for(unsigned y=0;y<height_;++y){const auto* row=static_cast<const std::uint8_t*>(p)+pitch*y;
            for(unsigned x=0;x<width_;++x)std::fwrite(row+x*4,3,1,f);}
        std::fclose(f);}
    readback->Unmap(0,nullptr);
}
bool Graphics::present(unsigned interval,bool free_run,std::string& error){
    screenshot();
    transition(*outputs_[swap_chain_->GetCurrentBackBufferIndex()],~0u,D3D12_RESOURCE_STATE_PRESENT);
    if(occlusion_open_){list_->EndQuery(occlusion_.Get(),D3D12_QUERY_TYPE_OCCLUSION,frame_);occlusion_open_=false;frames_[frame_].occlusion=false;}
    submit();
    const HRESULT hr=swap_chain_->Present(free_run?0u:interval,free_run?DXGI_PRESENT_ALLOW_TEARING:0u);
    // The next slot's previous frame must be done before its memory is reused.
    frame_=(frame_+1u)%Frames;auto& f=frames_[frame_];wait(f.fence);recycle(f);
    f.serial=++frame_serial_;f.game_used=0;   // its earlier game queries are gone (Lost)
    check(f.allocator->Reset(),"Reset(command allocator)");check(list_->Reset(f.allocator.Get(),nullptr),"Reset(command list)");
    open_list();
    if(FAILED(hr)){error="Present failed (HRESULT "+std::to_string(unsigned(hr))+")";return false;}
    return true;
}
namespace {
unsigned g_refresh=0,g_interval=1,g_limit_fps=0;
std::uint64_t g_present_wait_ns=0;
std::chrono::steady_clock::time_point g_next_frame{};
void wait_until(std::chrono::steady_clock::time_point at){
    static HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);
    const auto now=std::chrono::steady_clock::now();if(at<=now)return;
    const auto coarse=at-std::chrono::milliseconds(1);
    if(timer&&coarse>now){LARGE_INTEGER due;due.QuadPart=-LONGLONG(std::chrono::duration_cast<std::chrono::nanoseconds>(coarse-now).count()/100);
        if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE))WaitForSingleObject(timer,INFINITE);}
    while(std::chrono::steady_clock::now()<at)std::this_thread::yield();
}
}
std::uint64_t take_present_wait_ns(){const auto v=g_present_wait_ns;g_present_wait_ns=0;return v;}
unsigned output_refresh(){
    if(!g_refresh){
        const char* forced=env("REFRESH_HZ");
        g_refresh=forced?unsigned(std::strtoul(forced,nullptr,10)):d3d11_select_refresh_rate(120u);
        if(!g_refresh)g_refresh=60u;
    }
    return g_refresh;
}
void pace_frames(unsigned fps){
    fps=std::max(1u,fps);const unsigned refresh=output_refresh(),k=(refresh+fps/2u)/fps;
    const bool multiple=k>=1u&&(refresh>k*fps?refresh-k*fps:k*fps-refresh)<=k;
    g_interval=multiple?k:0u;g_limit_fps=multiple?0u:fps;g_next_frame={};
    std::fprintf(stdout,"D3D12 display: %u fps on a %u Hz output (%s)\n",fps,refresh,
        multiple?(std::string("present interval ")+std::to_string(g_interval)).c_str():Graphics::get().tearing()?"no vertical sync, timer paced":"vertical sync, timer paced");
}
// The display's present: the interval / timer of pace_frames and the window events.
bool present_paced(std::string& error){
    auto& g=Graphics::get();
    const auto begin=std::chrono::steady_clock::now();
    const bool free_run=g_interval==0u&&g.tearing();
    if(!g.present(std::max(1u,g_interval),free_run,error))return false;
    if(g_limit_fps){
        const auto period=std::chrono::nanoseconds(1000000000ull/g_limit_fps);const auto now=std::chrono::steady_clock::now();
        if(g_next_frame==std::chrono::steady_clock::time_point{}||now>g_next_frame+period)g_next_frame=now;
        g_next_frame+=period;wait_until(g_next_frame);
    }
    g.wait_for_buffer();
    g_present_wait_ns+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count());
    if(!d3d11_pump_window_events()){error="window closed";return false;}
    return true;
}
}
