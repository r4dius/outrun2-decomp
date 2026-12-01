// test_login_protect: protect_login_data (enhancements/login_protect.hpp) on the common save's
// remembered online accounts (7C205C names, 7C20DC passwords). Round trip on this device, the
// password bytes not in plain text in common.dat, another device's key -> blank passwords (the
// names kept), and with the option off the file byte-identical to the original plain save.
#include "platform/frontend_profiles.hpp"
#include "enhancements/login_protect.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
using namespace outrun::platform;
namespace {
int failures=0;
void check(bool ok,const char* what){if(!ok){++failures;std::printf("FAIL: %s\n",what);}}
std::vector<std::uint8_t> file_bytes(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
}
int main(){
    namespace fs=std::filesystem;
    const auto dir=(fs::temp_directory_path()/"or2_login_protect_test").string();
    fs::remove_all(dir);fs::create_directories(dir);
    FrontendProfiles p;p.selected=~0u;
    for(std::size_t i=0;i<p.common.size();++i)p.common[i]=std::uint8_t(i*7u+1u);
    std::memcpy(p.common.data()+CommonAccountNames,"racer01",8);
    std::memcpy(p.common.data()+CommonAccountPasswords,"secret12",8);
    std::memcpy(p.common.data()+CommonAccountNames+0x10,"second",7);
    std::memcpy(p.common.data()+CommonAccountPasswords+8,"pw",3);
    const auto original=p.common;
    // on (default): encrypted on disk, the rest unchanged, decrypted on load
    login_protect_set_device_id("device-a");login_protect_set_enabled(true);
    check(frontend_profiles_save_common_4164d0(p,dir).error==0,"common.dat written");
    auto bytes=file_bytes(dir+"/common.dat");
    check(bytes.size()==4+PcCommonSaveBytes,"same file size");
    const auto pass_at=4+CommonAccountPasswords;
    check(std::memcmp(bytes.data()+pass_at,"secret12",8)!=0,"password not in plain text");
    check(std::memcmp(bytes.data()+4+CommonAccountNames,"racer01",8)==0,"names kept in plain text");
    bool rest_same=true;
    for(std::size_t i=0;i<PcCommonSaveBytes;++i){
        if(i>=CommonAccountPasswords&&i<CommonAccountPasswords+CommonAccountPasswordBytes)continue;
        if(i<4)continue;   // the selected-license word (written by 4164D0)
        if(bytes[4+i]!=original[i])rest_same=false;}
    check(rest_same,"the rest of the save untouched");
    check(fs::exists(dir+"/common.dat.login"),"side file written");
    FrontendProfiles q;frontend_profiles_reload_416380(q,dir);
    check(q.common_loaded&&std::memcmp(q.common.data()+CommonAccountPasswords,original.data()+CommonAccountPasswords,CommonAccountPasswordBytes)==0,"round trip on this device");
    // another device: the passwords blank, the names kept, no crash
    login_protect_set_device_id("device-b");
#if defined(_WIN32)
    // Windows binds the key with DPAPI (the user), not the device id: another device's login.key
    // is a blob this user cannot unprotect.
    {std::ofstream k(dir+"/login.key",std::ios::binary|std::ios::trunc);k<<"key protected on another device";}
#endif
    FrontendProfiles r;frontend_profiles_reload_416380(r,dir);
    std::uint8_t zero[CommonAccountPasswordBytes]{};
    check(r.common_loaded&&std::memcmp(r.common.data()+CommonAccountPasswords,zero,sizeof zero)==0,"other device: blank passwords");
    check(std::memcmp(r.common.data()+CommonAccountNames,"racer01",8)==0,"other device: names kept");
    // off: the original plain file, no side file
    login_protect_set_device_id("device-a");login_protect_set_enabled(false);
    check(frontend_profiles_save_common_4164d0(p,dir).error==0,"plain common.dat written");
    bytes=file_bytes(dir+"/common.dat");
    auto expected=original;expected[0]=expected[1]=expected[2]=expected[3]=0xff;   // selected = ~0
    check(bytes.size()==4+PcCommonSaveBytes&&std::memcmp(bytes.data()+4,expected.data(),PcCommonSaveBytes)==0,"off: byte-identical plain save");
    check(!fs::exists(dir+"/common.dat.login"),"off: side file removed");
    FrontendProfiles s;frontend_profiles_reload_416380(s,dir);
    check(std::memcmp(s.common.data()+CommonAccountPasswords,"secret12",8)==0,"off: plain read as the original");
    login_protect_set_enabled(true);
    fs::remove_all(dir);
    if(failures){std::printf("%d failures\n",failures);return 1;}
    std::printf("login protection checks passed\n");
    return 0;
}
