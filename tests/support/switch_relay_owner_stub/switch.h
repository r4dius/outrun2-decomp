#pragma once
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <thread>
using Result=unsigned;
using u64=std::uint64_t;
using s64=std::int64_t;
#define R_FAILED(value) ((value)!=0u)
struct Mutex {std::mutex value;};
struct CondVar {std::condition_variable value;};
inline void mutexInit(Mutex*){}
inline void mutexLock(Mutex* m){m->value.lock();}
inline void mutexUnlock(Mutex* m){m->value.unlock();}
inline void condvarInit(CondVar*){}
inline void condvarWakeOne(CondVar* c){c->value.notify_one();}
inline void condvarWakeAll(CondVar* c){c->value.notify_all();}
inline void condvarWait(CondVar* c,Mutex* m){std::unique_lock<std::mutex> lock(m->value,std::adopt_lock);c->value.wait(lock);lock.release();}
struct Thread {void(*entry)(void*){};void* argument{};std::thread value;};
inline Result threadCreate(Thread* t,void(*entry)(void*),void* argument,void*,std::size_t,int,int){t->entry=entry;t->argument=argument;return 0;}
inline Result threadStart(Thread* t){try{t->value=std::thread(t->entry,t->argument);return 0;}catch(...){return 1;}}
inline Result threadWaitForExit(Thread* t){if(t->value.joinable())t->value.join();return 0;}
inline Result threadClose(Thread*){return 0;}
inline void svcSleepThread(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
inline u64 armGetSystemTick(){return u64(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()/1000)*19200/1000;}
