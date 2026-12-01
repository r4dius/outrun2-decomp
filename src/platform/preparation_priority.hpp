#pragma once
#include <algorithm>
#include <deque>
#include <utility>
namespace outrun::platform {
// Called under the owner's existing mutex. Explicit resource requests precede
// speculative discovery; both classes retain FIFO order. A paused job resumes
// at the front of speculative work without replaying completed items.
template<class Job> void preparation_enqueue(std::deque<Job>& queue,Job job,bool resume=false){
    if(job.urgent||resume){
        const auto at=std::find_if(queue.begin(),queue.end(),[](const Job& queued){return !queued.urgent;});
        queue.insert(at,std::move(job));
    }else queue.push_back(std::move(job));
}
template<class Job> bool preparation_should_yield(const Job& current,const std::deque<Job>& queue){
    return !current.urgent&&!queue.empty()&&queue.front().urgent;
}
}
