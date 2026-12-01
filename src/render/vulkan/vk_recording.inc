// Included in namespace outrun::render::vulkan. Only immutable draw packets
// reach workers. Game state, resource transitions, uploads and submission stay
// on the caller. Every worker owns its command pools for both fenced slots.
static void record_bindings(VkCommandBuffer command,VkPipelineLayout layout,const DrawBindings& next,
                            DrawBindings& previous,bool& valid,std::uint64_t& emitted,std::uint64_t& saved){
    const bool fresh=!valid;
    auto changed=[&](bool change){if(change)++emitted;else ++saved;return change;};
    if(changed(fresh||next.pipeline!=previous.pipeline))vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,next.pipeline);
    if(changed(fresh||std::memcmp(&next.viewport,&previous.viewport,sizeof(VkViewport))!=0))vkCmdSetViewport(command,0,1,&next.viewport);
    if(changed(fresh||std::memcmp(&next.scissor,&previous.scissor,sizeof(VkRect2D))!=0))vkCmdSetScissor(command,0,1,&next.scissor);
    if(changed(fresh||next.depth_bias!=previous.depth_bias||next.slope_bias!=previous.slope_bias))vkCmdSetDepthBias(command,next.depth_bias,0,next.slope_bias);
    if(changed(fresh||next.stencil!=previous.stencil))vkCmdSetStencilReference(command,VK_STENCIL_FACE_FRONT_AND_BACK,next.stencil);
    if(changed(fresh||next.blend!=previous.blend))vkCmdSetBlendConstants(command,next.blend.data());
    if(changed(fresh||next.descriptors!=previous.descriptors||next.uniforms!=previous.uniforms))vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&next.descriptors,unsigned(next.uniforms.size()),next.uniforms.data());
    bool vertices=fresh||next.vertex_count!=previous.vertex_count;
    for(unsigned i=0;i<next.vertex_count&&!vertices;++i)vertices=next.vertices[i]!=previous.vertices[i]||next.offsets[i]!=previous.offsets[i];
    if(next.vertex_count&&changed(vertices))vkCmdBindVertexBuffers(command,0,next.vertex_count,next.vertices.data(),next.offsets.data());
    if(next.index&&changed(fresh||next.index!=previous.index))vkCmdBindIndexBuffer(command,next.index,0,VK_INDEX_TYPE_UINT16);
    previous=next;valid=true;
}

struct Context::RecordingWorkers {
    static constexpr unsigned BatchSize=128,MaxWorkers=4;
    struct Clear {std::array<VkClearAttachment,5> attachments;unsigned count;VkClearRect rect;};
    struct Command {
        enum Kind {Draw,Indexed,ClearAttachments} kind{Draw};unsigned count{},first{};std::int32_t base{};
        union {DrawBindings bindings;Clear clear;};
        Command():bindings{}{}
    };
    struct Chunk {
        std::vector<Command> commands;
        VkRenderPass pass{};VkFramebuffer framebuffer{};unsigned slot{};std::uint64_t epoch{};
        VkCommandBuffer buffer{};std::atomic<bool> done{true};std::exception_ptr error;
        std::uint64_t emitted{},saved{},draws{},ns{};unsigned worker{};
        Chunk(){commands.reserve(BatchSize);}
    };
    struct Worker {
        struct Pool {VkCommandPool handle{};std::vector<VkCommandBuffer> commands;unsigned used{};std::uint64_t epoch{};};
        RecordingWorkers& owner;VkDevice device;unsigned family;VkPipelineLayout layout;
        std::array<Pool,FramesInFlight> pools;
        std::mutex mutex;std::condition_variable wake;std::deque<Chunk*> jobs;bool stop{};std::thread thread;
        std::atomic<std::uint64_t> draws{0},ns{0};
        Worker(RecordingWorkers& parent,VkDevice d,unsigned f,VkPipelineLayout l,bool background=true):owner(parent),device(d),family(f),layout(l){
            if(background)thread=std::thread([this]{run();});
        }
        ~Worker(){
            {std::lock_guard<std::mutex> lock(mutex);stop=true;}wake.notify_one();if(thread.joinable())thread.join();
            for(auto& p:pools)if(p.handle)vkDestroyCommandPool(device,p.handle,nullptr);
        }
        void enqueue(Chunk* chunk){ {std::lock_guard<std::mutex> lock(mutex);jobs.push_back(chunk);}wake.notify_one(); }
        void run(){
            for(;;){Chunk* chunk;
                {std::unique_lock<std::mutex> lock(mutex);wake.wait(lock,[this]{return stop||!jobs.empty();});
                    if(jobs.empty()){if(stop)return;continue;}chunk=jobs.front();jobs.pop_front();}
                process(*chunk);
            }
        }
        void process(Chunk& chunk){
            const auto begin=std::chrono::steady_clock::now();
            try{record(chunk);}catch(...){OR2_PORT_FAULT();chunk.error=std::current_exception();}
            chunk.ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count();
            draws.fetch_add(chunk.draws,std::memory_order_relaxed);ns.fetch_add(chunk.ns,std::memory_order_relaxed);
            {std::lock_guard<std::mutex> lock(owner.completed_mutex);chunk.done.store(true,std::memory_order_release);}
            owner.completed.notify_one();
        }
        void record(Chunk& chunk){
            auto& p=pools.at(chunk.slot);
            if(!p.handle){VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
                info.queueFamilyIndex=family;info.flags=VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
                require(vkCreateCommandPool(device,&info,nullptr,&p.handle),"Create worker command pool");}
            // The caller only advances this slot's epoch after its GPU fence.
            if(p.epoch!=chunk.epoch){require(vkResetCommandPool(device,p.handle,0),"Reset fenced worker pool");p.used=0;p.epoch=chunk.epoch;}
            if(p.used==p.commands.size()){
                VkCommandBufferAllocateInfo allocation{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
                allocation.commandPool=p.handle;allocation.level=VK_COMMAND_BUFFER_LEVEL_SECONDARY;allocation.commandBufferCount=1;
                VkCommandBuffer buffer{};require(vkAllocateCommandBuffers(device,&allocation,&buffer),"Allocate worker commands");p.commands.push_back(buffer);
            }
            const auto command=p.commands[p.used++];
            VkCommandBufferInheritanceInfo inheritance{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};
            inheritance.renderPass=chunk.pass;inheritance.framebuffer=chunk.framebuffer;
            VkCommandBufferBeginInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            info.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT|VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;info.pInheritanceInfo=&inheritance;
            require(vkBeginCommandBuffer(command,&info),"Begin worker commands");
            DrawBindings previous{};bool valid=false;
            for(const auto& packet:chunk.commands){
                if(packet.kind==Command::ClearAttachments){vkCmdClearAttachments(command,packet.clear.count,packet.clear.attachments.data(),1,&packet.clear.rect);continue;}
                record_bindings(command,layout,packet.bindings,previous,valid,chunk.emitted,chunk.saved);
                if(packet.kind==Command::Indexed)vkCmdDrawIndexed(command,packet.count,1,packet.first,packet.base,0);
                else vkCmdDraw(command,packet.count,1,packet.first,0);
                ++chunk.draws;
            }
            require(vkEndCommandBuffer(command),"End worker commands");chunk.buffer=command;
        }
    };
    std::mutex completed_mutex;std::condition_variable completed;
    std::vector<std::unique_ptr<Worker>> workers;std::unique_ptr<Worker> caller;
    std::vector<std::unique_ptr<Chunk>> chunks;std::vector<Chunk*> pending;
    std::vector<VkCommandBuffer> execution;
    Chunk* current{};unsigned used{},next_worker{};
    unsigned batch{BatchSize};   // draws per sealed batch (set_recording_batch)
    std::uint64_t batches{},draws{},wait_ns{};
    RecordingWorkers(VkDevice device,unsigned family,VkPipelineLayout layout,unsigned count){
        caller=std::make_unique<Worker>(*this,device,family,layout,false);
        if(const unsigned b=recording_batch_size.load(std::memory_order_relaxed))batch=std::clamp(b,8u,BatchSize);
        workers.reserve(count);for(unsigned i=0;i<count;++i)workers.emplace_back(new Worker(*this,device,family,layout));
    }
    ~RecordingWorkers(){seal();wait(false);workers.clear();}
    Command& append(unsigned slot,std::uint64_t epoch,VkRenderPass pass,VkFramebuffer framebuffer){
        if(!current){if(used==chunks.size())chunks.emplace_back(new Chunk);
            current=chunks[used++].get();current->commands.clear();current->pass=pass;current->framebuffer=framebuffer;
            current->slot=slot;current->epoch=epoch;current->buffer={};current->error=nullptr;
            current->emitted=current->saved=current->draws=current->ns=0;current->done=false;pending.push_back(current);
        }
        current->commands.emplace_back();return current->commands.back();
    }
    void ready(){if(current&&current->commands.size()>=batch)seal();}
    void seal(){if(!current)return;current->worker=next_worker++%workers.size();workers[current->worker]->enqueue(current);current=nullptr;++batches;}
    void wait(bool propagate){
        std::exception_ptr error;
        std::unique_lock<std::mutex> lock(completed_mutex);
        for(auto* chunk:pending){completed.wait(lock,[chunk]{return chunk->done.load(std::memory_order_acquire);});if(chunk->error)error=chunk->error;}
        lock.unlock();if(propagate&&error)std::rethrow_exception(error);
    }
    void execute(VkCommandBuffer primary,std::uint64_t& emitted,std::uint64_t& saved){
        // Record the unfinished tail on the caller while workers finish full
        // batches. Small passes avoid a thread wakeup/wait altogether.
        if(pending.empty())return;
        if(current){auto* tail=current;current=nullptr;++batches;caller->process(*tail);}
        const auto begin=std::chrono::steady_clock::now();wait(true);
        wait_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count();
        execution.clear();for(auto* chunk:pending){execution.push_back(chunk->buffer);emitted+=chunk->emitted;saved+=chunk->saved;draws+=chunk->draws;}
        // Packet/chunk order is the original order, including alpha blending.
        vkCmdExecuteCommands(primary,unsigned(execution.size()),execution.data());pending.clear();used=0;
    }
    RecordingStats stats()const{
        RecordingStats s{};s.workers=unsigned(workers.size());s.batches=batches;s.draws=draws;s.wait_ns=wait_ns;s.caller_draws=caller->draws.load(std::memory_order_relaxed);s.caller_ns=caller->ns.load(std::memory_order_relaxed);
        for(unsigned i=0;i<workers.size();++i){s.worker_draws[i]=workers[i]->draws.load(std::memory_order_relaxed);s.worker_ns[i]=workers[i]->ns.load(std::memory_order_relaxed);}return s;
    }
};

void Context::set_recording_workers(int count){recording_worker_override.store(std::clamp(count,-1,4),std::memory_order_relaxed);}
void Context::set_recording_batch(unsigned draws){recording_batch_size.store(draws,std::memory_order_relaxed);}
Context::RecordingStats Context::recording_stats()const{return recording_workers_?recording_workers_->stats():RecordingStats{};}
void Context::flush_recorded_draws(){
    if(recording_workers_&&pass_parallel_){recording_workers_->execute(command_,state_commands,state_commands_saved);bindings_valid_=false;}
}
void Context::record_draw(const DrawBindings& bindings,bool indexed,unsigned count,unsigned first,std::int32_t base){
    start();
    if(!pass_live_)throw std::runtime_error("Draw without render pass");
    if(pass_parallel_){auto& packet=recording_workers_->append(frame_,recording_epoch_,active_pass_,active_framebuffer_);
        packet.kind=indexed?RecordingWorkers::Command::Indexed:RecordingWorkers::Command::Draw;
        packet.bindings=bindings;packet.count=count;packet.first=first;packet.base=base;recording_workers_->ready();
    }else{const auto command=bind_draw(bindings);if(indexed)vkCmdDrawIndexed(command,count,1,first,base,0);else vkCmdDraw(command,count,1,first,0);}
}
