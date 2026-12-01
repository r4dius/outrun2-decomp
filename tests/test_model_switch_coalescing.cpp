#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <stdexcept>
#include <thread>

using namespace outrun;
namespace {
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
struct Gate {
    std::mutex mutex;std::condition_variable changed;bool entered{},open{},foreground_returned{};
    void hold(){std::unique_lock<std::mutex> lock(mutex);entered=true;changed.notify_all();changed.wait(lock,[&]{return open;});}
    void await(){std::unique_lock<std::mutex> lock(mutex);require(changed.wait_for(lock,std::chrono::seconds(5),[&]{return entered;}),"worker enters controlled file read");}
    void release(){std::lock_guard<std::mutex> lock(mutex);open=true;changed.notify_all();}
};
void await_done(const std::shared_ptr<platform::PcSceneRenderer::ModelSwitch>& work){
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!work->done.load(std::memory_order_acquire)){
        require(std::chrono::steady_clock::now()<deadline,"worker completes after its read is released");std::this_thread::yield();
    }
}
}
int main(){
    namespace en=enhancements;namespace pf=platform;
    try{
        require(pf::exe_image_loaded(),"owned EXE image is available through OR2_EXE");
        const auto synchronous=pf::retail_asset_background_synchronous();
        const auto saved=en::tweak_on(en::Tweak::ArcadeModels);
        pf::retail_asset_set_background_synchronous(false);en::set_tweak(en::Tweak::ArcadeModels,false);
        pf::PcSoftD3D9Device device(32,24);device.count_only=true;
        auto scene=std::make_unique<pf::PcSceneRenderer>(device);driving::PcEventControlState events{};
        scene->model_generation_=en::arcade_models_generation();
        scene->bank_reread=[](auto,auto&,auto&){return false;};
        scene->model_files=[](){std::vector<pf::RetailModelFile> files(3);for(auto& f:files)f.cache_key=std::to_string(en::arcade_models_generation());return files;};
        std::vector<unsigned> installed;
        scene->model_files_install=[&](auto& files){require(!files.empty(),"latest result retains files");
            for(const auto& file:files)require(file.cache_key==files[0].cache_key,"only one request owns a published result");
            installed.push_back(unsigned(std::stoul(files[0].cache_key)));return std::vector<std::string>{};};
        scene->render_frame(events,16);
        auto request=[&](bool arcade){en::set_tweak(en::Tweak::ArcadeModels,arcade);en::arcade_models_changed();return en::arcade_models_generation();};
        Gate first;std::atomic<unsigned> old_reads{};const auto old_generation=request(true);
        scene->model_file_read=[&](auto& file){if(file.cache_key==std::to_string(old_generation)&&old_reads.fetch_add(1)==0)first.hold();};
        scene->render_frame(events,16);first.await();
        auto obsolete=scene->model_switch_;
        bool returned_while_held=false;
        // A watchdog releases the held read even on the old blocking path, so
        // the failure is a bounded assertion instead of a hung test process.
        std::thread watchdog([&]{std::unique_lock<std::mutex> lock(first.mutex);
            returned_while_held=first.changed.wait_for(lock,std::chrono::seconds(2),[&]{return first.foreground_returned;});
            first.open=true;first.changed.notify_all();});
        request(false);scene->render_frame(events,18);
        const auto latest=request(true);scene->render_frame(events,16);
        {std::lock_guard<std::mutex> lock(first.mutex);first.foreground_returned=true;first.changed.notify_all();}
        watchdog.join();await_done(obsolete);
        require(returned_while_held,"repeated requests return while the obsolete worker remains blocked");
        require(old_reads==1,"obsolete job stops before its next file boundary");
        require(installed.empty()&&!en::rendering_arcade_models(),"obsolete results never replace the resident profile");
        scene->render_frame(events,16);await_done(scene->model_switch_);scene->render_frame(events,16);
        require(installed==std::vector<unsigned>{latest},"only the latest generation is installed");
        require(en::rendering_arcade_models(),"resident profile changes with the latest completed result");
        require(en::tweak_on(en::Tweak::ArcadeModels),"requested preference stays independent of resident override");
        scene->model_file_read=[](auto&){throw std::runtime_error("controlled model read failure");};
        request(false);scene->render_frame(events,16);await_done(scene->model_switch_);scene->render_frame(events,16);
        require(en::rendering_arcade_models()&&!en::tweak_on(en::Tweak::ArcadeModels),"worker failure retains resident models and latest requested preference");
        require(scene->bank_failures==1&&installed==std::vector<unsigned>{latest},"failed worker publishes no stale files or banks");
        Gate policy;scene->model_file_read=[&](auto&){policy.hold();};
        const auto policy_generation=request(false);scene->render_frame(events,16);policy.await();auto cancelled_policy=scene->model_switch_;
        // Host lockstep policy can change while a previously asynchronous job
        // still owns its file. The current synchronous request uses new readers.
        scene->model_file_read=[](auto&){};pf::retail_asset_set_background_synchronous(true);scene->render_frame(events,18);
        policy.release();await_done(cancelled_policy);pf::retail_asset_set_background_synchronous(false);scene->render_frame(events,16);
        require(!scene->model_switch_&&scene->model_generation_==policy_generation,"completed cancelled job retires after loading policy changes back");
        require(installed==std::vector<unsigned>({latest,policy_generation})&&!en::rendering_arcade_models(),"policy transition commits the current request exactly once");
        // Destruction may wait for one uncancellable file operation, but it
        // cancels the remaining files and joins before releasing the owner.
        Gate quitting;std::atomic<unsigned> quit_reads{};scene->model_file_read=[&](auto&){if(quit_reads.fetch_add(1)==0)quitting.hold();};
        request(false);scene->render_frame(events,16);quitting.await();
        auto quitting_job=scene->model_switch_;std::atomic<bool> quit_cancel_seen{};
        std::thread release([&]{const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
            while(!quitting_job->cancel.load(std::memory_order_relaxed)&&std::chrono::steady_clock::now()<deadline)std::this_thread::yield();
            quit_cancel_seen=quitting_job->cancel.load(std::memory_order_relaxed);quitting.release();});scene.reset();release.join();
        require(quit_cancel_seen,"quit signals cancellation before waiting for the active read");
        require(quit_reads==1,"quit cancels queued file work and safely joins the active read");
        pf::retail_asset_set_background_synchronous(synchronous);en::set_tweak(en::Tweak::ArcadeModels,saved);
        std::puts("Model switching: blocked obsolete request, latest-only commit and joined cancellation passed");return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}
}
