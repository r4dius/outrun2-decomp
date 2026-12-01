#include "platform/preparation_priority.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
using namespace outrun::platform;
struct Job {std::string name;bool urgent{};unsigned next{},count{};};
unsigned checks=0;
void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL preparation priority %u\n",checks);std::exit(1);}}
int main(){
 std::deque<Job> queue;preparation_enqueue(queue,Job{"A",false,1,3});preparation_enqueue(queue,Job{"B",false,0,2});
 auto paused=std::move(queue.front());queue.pop_front();preparation_enqueue(queue,Job{"R1",true,0,2});preparation_enqueue(queue,Job{"R2",true,0,1});
 check(preparation_should_yield(paused,queue));preparation_enqueue(queue,std::move(paused),true);
 std::vector<std::string> seen;while(!queue.empty()){auto job=std::move(queue.front());queue.pop_front();for(;job.next<job.count;++job.next)seen.push_back(job.name+std::to_string(job.next));}
 check(seen==std::vector<std::string>{"R10","R11","R20","A1","A2","B0","B1"});
 std::mt19937 random(0x5ec710);unsigned next=0,completed=0;std::array<unsigned,1000> produced{},consumed{};
 for(unsigned tick=0;tick<20000||!queue.empty();++tick){
  if(tick<20000&&next<1000&&(random()%4u==0u)){const unsigned size=1+random()%7;produced[next]=size;preparation_enqueue(queue,Job{std::to_string(next),random()%3u==0u,0,size});++next;}
  if(queue.empty())continue;
  auto current=std::move(queue.front());queue.pop_front();
  if(current.urgent)check(std::all_of(queue.begin(),queue.end(),[&](const Job& other){return !other.urgent||unsigned(std::stoul(other.name))>unsigned(std::stoul(current.name));}));
  for(;current.next<current.count;++current.next){
   if(!current.urgent&&next<1000&&random()%5u==0u){produced[next]=1;preparation_enqueue(queue,Job{std::to_string(next),true,0,1});++next;}
   if(preparation_should_yield(current,queue)){preparation_enqueue(queue,std::move(current),true);break;}
   const auto id=unsigned(std::stoul(current.name));check(consumed[id]==current.next);++consumed[id];++completed;
  }
 }
 for(unsigned id=0;id<next;++id)check(produced[id]==consumed[id]);
 std::printf("Preparation priority: %u checks; %u jobs, %u unique chunks; urgent FIFO, resumed cursor and no lost/replayed work\n",checks,next,completed);
}
