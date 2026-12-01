#include "platform/native_runtime.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{};
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
std::vector<std::uint8_t> payload(unsigned seed){
    std::vector<std::uint8_t> bytes(LoaderAssetSelectTableBytes);
    for(unsigned i=0;i<bytes.size();++i)bytes[i]=std::uint8_t(i*17+seed);
    return bytes;
}
}
int main(){try{
    auto first=std::make_unique<NativeEventFunction36State>();
    auto second=std::make_unique<NativeEventFunction36State>();
    const auto a=payload(29),b=payload(83);auto source=a;
    const auto ha=first->open_select_table_4239c0(source);source=b;
    const auto hb=first->open_select_table_4239c0(source);
    const auto other=second->open_select_table_4239c0(b);
    check(ha&&hb&&ha!=hb,"simultaneous opens have independent handles");
    std::vector<std::uint8_t> out;
    check(first->read_select_table_423cb0(ha,out)==a.size()&&out==a,"open retains its bytes when its provider changes");
    check(first->read_select_table_423cb0(hb,out)==b.size()&&out==b,"second open reads its own snapshot");
    check(first->read_select_table_423cb0(ha,out)==a.size()&&out==b,"original requested-byte return at EOF preserves destination bytes");
    check(first->select_table_bytes==0,"EOF copies no payload");
    check(first->close_select_table_423bd0(ha)==0,"live handle closes");
    check(first->close_select_table_423bd0(ha)==0xffffffffu,"second close is rejected as the original cache lookup does");
    check(first->read_select_table_423cb0(ha,out)==0&&out==b,"closed handle publishes no bytes");
    check(first->select_table_files.size()==1&&first->select_table_close_calls==1,"closing one handle preserves other opens");
    first.reset();
    check(second->read_select_table_423cb0(other,out)==b.size()&&out==b,"destroying a different owner preserves the live file");
    for(unsigned cycle=0;cycle<16;++cycle){
        const auto data=payload(cycle);const auto h=second->open_select_table_4239c0(data);
        check(h!=other,"new open does not alias another live handle");
        check(second->read_select_table_423cb0(h,out)==data.size()&&out==data,"fresh open starts at the beginning");
        check(second->close_select_table_423bd0(h)==0,"repeated open/read/close releases ownership");
        check(second->select_table_files.size()==1,"closed files do not accumulate");
    }
    second->select_table_next_handle=0xffffffffu;
    const auto last=second->open_select_table_4239c0(a),wrapped=second->open_select_table_4239c0(b);
    check(last==0xffffffffu&&wrapped&&wrapped!=last&&wrapped!=other,"handle wrap skips zero and live handles");
    check(second->close_select_table_423bd0(last)==0&&second->close_select_table_423bd0(wrapped)==0,"wrapped handles remain independently closeable");
    const auto bad=second->open_select_table_4239c0({1,2,3});const auto retained=out;
    check(second->read_select_table_423cb0(bad,out)==0&&out==retained,"invalid table extent does not publish bytes");
    check(second->close_select_table_423bd0(bad)==0,"failed read still has an owned closeable file");
    check(second->close_select_table_423bd0(other)==0&&second->select_table_files.empty(),"last close releases every retained payload");
    check(second->read_select_table_423cb0(0,out)==0&&second->close_select_table_423bd0(0)==0xffffffffu,"null handle has no successful operation");
    std::printf("frontend select files: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"frontend select files: %s\n",e.what());return 1;}}
