#pragma once
// Port glue: a stretch of blocking work on the game thread (a synchronous file read, an inflate,
// an arcade model conversion) that touches no sound state. The host registers hooks that let the
// mixer run meanwhile (game_host.cpp: the game thread holds the audio lock for its whole frame, so a
// 400 ms START load used to starve the mixer and the menu's validation sound stuttered).
namespace outrun::platform {
struct BlockingWorkHooks { void (*enter)()=nullptr; void (*leave)()=nullptr; };
BlockingWorkHooks& blocking_work_hooks();
class BlockingWork {
public:
    BlockingWork():hooks_(blocking_work_hooks()){if(hooks_.enter)hooks_.enter();}
    ~BlockingWork(){if(hooks_.leave)hooks_.leave();}
    BlockingWork(const BlockingWork&)=delete;
    BlockingWork& operator=(const BlockingWork&)=delete;
private:
    BlockingWorkHooks hooks_;
};
}
