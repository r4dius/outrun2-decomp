#include "platform/race_traffic_runtime.hpp"
#include "support/course_query_fixture.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <cstring>
using namespace outrun;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
struct Result {std::array<std::uint8_t,0x58> output;std::array<std::uint8_t,16> request;bool found;};
Result query(testing::CourseQueryFixture& fixture,std::uint32_t poison,std::int16_t row=1){
    Result result;for(unsigned i=0;i<result.output.size();i+=4)std::memcpy(result.output.data()+i,&poison,4);
    result.request.fill(0);driving::Bytes request(result.request.data(),result.request.size());request.put16(8,std::uint16_t(row));
    result.found=platform::traffic_course_width_query(fixture.tables(),request,{result.output.data(),result.output.size()},-1);return result;
}
}
int main(){try{
    auto wide=testing::make_course_query_fixture(15); // Three flat10m columns: total width30m.
    auto clean=query(wide,0),stale=query(wide,0x7a4cd1b0u),nan=query(wide,0x7fc00000u);
    check(clean.found&&stale.found&&nan.found,"Real course geometry was not resolved");
    driving::Bytes output(clean.output.data(),clean.output.size());
    check(output.f32(0x54)==30.0f,"Width must come from the three10m columns");
    check(clean.output==stale.output&&clean.output==nan.output&&clean.request==stale.request,"Cached stack bytes influence the common width query");
    auto narrow=testing::make_course_query_fixture(3); // One10m column.
    auto small=query(narrow,0x7a4cd1b0u);driving::Bytes small_output(small.output.data(),small.output.size());
    check(small.found&&small_output.f32(0x54)==10.0f,"Narrow roads must keep their actual width");
    check((output.f32(0x54)+.5f)*.25f>3.0f&&!((small_output.f32(0x54)+.5f)*.25f>3.0f),"The AI lane budget must distinguish narrow and wide roads");
    auto clamped=query(wide,0xdeadbeefu,300);check(clamped.found&&driving::Bytes(clamped.request.data(),clamped.request.size()).i16(8)==2,"Course-end clamping changed");
    auto absent=wide;absent.bytes().put32(0xf04,absent.bytes().u32(0xf04)&~4u);
    check(!query(absent,0x7a4cd1b0u).found,"Absent course geometry must not invent a successful width");
    std::array<std::uint8_t,0x58> protected_output;protected_output.fill(0xa5);const auto before=protected_output;std::array<std::uint8_t,16> request{};bool refused=false;
    try{platform::traffic_course_width_query(wide.tables(),{request.data(),9},{protected_output.data(),protected_output.size()},-1);}catch(const std::out_of_range&){refused=true;}
    check(refused&&protected_output==before,"Invalid request must be refused before changing output");
    refused=false;try{platform::traffic_course_width_query(wide.tables(),{request.data(),request.size()},{protected_output.data(),0x54},-1);}catch(const std::out_of_range&){refused=true;}
    check(refused&&protected_output==before,"Invalid output must preserve its bytes");
    std::puts("Traffic width: real geometry, stale/NaN independence, lane budget, clamp and bounds PASS");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
