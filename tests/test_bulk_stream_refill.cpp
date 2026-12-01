#include "support/bulk_stream_refill_fixture.hpp"
#include "support/bulk_stream_refill_expected.hpp"
#include <iostream>
namespace F=StreamRefillFixture;
int main(){try{
 unsigned cases=0,checks=0,calls=0;
 auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};
 for(const auto& j:F::jobs()){
  F::Fixture fixture(j);unsigned result=fixture.invoke();const auto& want=StreamRefillExpected::rows[cases];
  std::uint64_t digest=14695981039346656037ull;
  auto byte=[&](unsigned char v){digest=(digest^v)*1099511628211ull;};
  auto word=[&](unsigned value){for(unsigned i=0;i<4;++i)byte(static_cast<unsigned char>(value>>(i*8)));};
  for(auto v:fixture.snapshot())byte(v);word(result);
  for(const auto& call:fixture.calls){for(unsigned w=0;w<16;++w)word(call[w]);for(unsigned w=16;w<20;++w)if(call[w])check(fixture.memory.mapped(call[w],4),"writable callback local");}
  check(result==want.result,"refill HRESULT");
  check(fixture.calls.size()==want.calls,"refill callback count");
  check(digest==want.digest,"complete guarded buffer/reader state and callback arguments");
  calls+=fixture.calls.size();++cases;
 }
 check(cases==2856,"refill case inventory");check(calls==17318,"refill callback inventory");
 std::cout<<"{\"passed\":true,\"cases\":"<<cases<<",\"checks\":"<<checks<<",\"external_calls\":"<<calls<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"stream refill regression: "<<e.what()<<'\n';return 1;}}
