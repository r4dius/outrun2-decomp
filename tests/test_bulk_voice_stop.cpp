#include "support/bulk_voice_stop_fixture.hpp"
#include <iostream>
namespace F=VoiceStopFixture;
namespace {
unsigned checks=0;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
unsigned offset(unsigned address){if(address>=F::Arena&&address<F::Arena+F::Owned)return address-F::Arena;if(address>=F::HeapBase&&address<F::HeapBase+F::HeapSize)return F::Owned+address-F::HeapBase;throw std::runtime_error("expected extent");}
void put(F::Bytes& bytes,unsigned address,unsigned value){std::memcpy(bytes.data()+offset(address),&value,4);}
struct Expected{F::Bytes bytes;std::vector<F::Trace> calls;};
Expected expected(const F::Fixture& before){
 const auto& j=before.job;Expected out{before.snapshot(),{}};unsigned stops=0;
 for(unsigned i=0;i<j.count;++i){
  if(j.root==0x412880&&std::int32_t(j.voice)>=0&&j.voice!=i)continue;
  const unsigned object=F::Arena+0x1000+i*0x80,status=(j.playing>>i)&1u;
  out.calls.push_back({F::Status,object,0,0,status,0});
  if(status){
   const unsigned result=before.stop_result(i);out.calls.push_back({F::Stop,object,0,result,status,0});
   if(std::int32_t(result)>=0)put(out.bytes,object+4,0);
   out.calls.push_back({F::Position,object,0,0,128+i,0});put(out.bytes,object+12,0);++stops;
  }
 }
 unsigned active=0;for(unsigned i=0;i<j.count;++i)active+=(j.playing>>i)&1;
 put(out.bytes,before.object+0x1c,active-stops);
 if(j.root!=0x412880){
  put(out.bytes,before.object,0x625d40);
  for(unsigned i=0;i<j.count;++i){
   const unsigned first=F::Arena+0x1000+i*0x80;out.calls.push_back({F::Release,first,0,0,1,0});put(out.bytes,first+8,0);put(out.bytes,before.table+i*0x48,0);
   if((j.secondary>>(i&1))&1){out.calls.push_back({F::Release,first+0x40,0,0,1,0});put(out.bytes,first+0x48,0);put(out.bytes,before.table+i*0x48+4,0);}
  }
  out.calls.push_back({0x580c38,before.table,0,0,0,0});put(out.bytes,before.object+4,0);put(out.bytes,before.object+0xc,0);
  if(j.flag&1)out.calls.push_back({0x5801a7,before.object,0,0,0,0});
 }
 return out;
}
}
int main(){try{
 unsigned cases=0,calls=0;
 for(const auto& job:F::jobs()){
  F::Fixture fixture(job);const auto want=expected(fixture);const auto result=fixture.invoke();fixture.verify_ownership();
  check(result==fixture.expected_return(),"voice helper HRESULT or scalar object result");
  check(fixture.snapshot()==want.bytes,"complete voice owner/buffer/heap effects");
  check(F::equivalent(fixture.calls,want.calls),"GetStatus/Stop/rewind/Release/free order and arguments");
  unsigned local=0;
  for(const auto& call:fixture.calls)if(call[0]==F::Status){if(!local)local=call[5];check(local==call[5]&&fixture.memory.mapped(local,4),"stable writable GetStatus output local");}
  calls+=fixture.calls.size();++cases;
 }
 check(cases==16560,"case inventory");check(calls==134400,"external-call inventory");
 std::cout<<"{\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<",\"external_calls\":"<<calls<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"voice stop regression: "<<e.what()<<'\n';return 1;}}

