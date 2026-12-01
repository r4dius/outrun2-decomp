#include "enhancements/login_protect.hpp"
#include "system/sha256.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib,"crypt32.lib")
#endif
namespace outrun::platform {
namespace {
constexpr char Magic[8]={'O','R','2','P','L','D','0','1'};
constexpr std::size_t NonceBytes=16,MacBytes=32,SideBytes=sizeof Magic+NonceBytes+MacBytes;
using Key=std::array<std::uint8_t,32>;
// Port (protect_login_data, not in the PC game): device_id.
std::string& device_id(){
    static std::string id=[]{
        std::ifstream f("/etc/machine-id",std::ios::binary);std::string s;
        if(f)std::getline(f,s);
        return s;}();
    return id;
}
// Port (protect_login_data, not in the PC game): read_file.
std::vector<std::uint8_t> read_file(const std::string& path){
    std::ifstream f(path,std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
}
// Port (protect_login_data, not in the PC game): write_file.
bool write_file(const std::string& path,const std::uint8_t* data,std::size_t n){
    const auto temporary=path+".new";
    {std::ofstream f(temporary,std::ios::binary|std::ios::trunc);
     if(!f)return false;f.write(reinterpret_cast<const char*>(data),std::streamsize(n));if(!f)return false;}
    std::remove(path.c_str());
    return std::rename(temporary.c_str(),path.c_str())==0;
}
// Port (protect_login_data, not in the PC game): random_bytes.
void random_bytes(std::uint8_t* out,std::size_t n){
    std::random_device r;for(std::size_t i=0;i<n;++i)out[i]=std::uint8_t(r());
}
// The device key: dir/login.key holds 32 random bytes made on first use (Windows: protected
// with DPAPI for the current user); elsewhere the key is SHA-256(random || device id).
// Port (protect_login_data, not in the PC game): device_key.
bool device_key(const std::string& dir,bool create,Key& key){
    const auto path=dir+"/login.key";
    auto stored=read_file(path);
#if defined(_WIN32)
    if(!stored.empty()){
        DATA_BLOB in{DWORD(stored.size()),stored.data()},out{};
        if(!CryptUnprotectData(&in,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out))return false;
        const bool ok=out.cbData==key.size();
        if(ok)std::memcpy(key.data(),out.pbData,key.size());
        LocalFree(out.pbData);return ok;
    }
    if(!create)return false;
    random_bytes(key.data(),key.size());
    DATA_BLOB in{DWORD(key.size()),key.data()},out{};
    if(!CryptProtectData(&in,L"OutRun2006 login key",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out))return false;
    const bool ok=write_file(path,out.pbData,out.cbData);
    LocalFree(out.pbData);return ok;
#else
    std::array<std::uint8_t,32> secret{};
    if(stored.size()==secret.size())std::memcpy(secret.data(),stored.data(),secret.size());
    else{
        if(!create)return false;
        random_bytes(secret.data(),secret.size());
        if(!write_file(path,secret.data(),secret.size()))return false;
    }
    Sha256 h;h.update(secret.data(),secret.size());
    const auto& id=device_id();h.update(reinterpret_cast<const std::uint8_t*>(id.data()),id.size());
    key=h.finish();return true;
#endif
}
// Keystream block i: SHA-256(key || nonce || i); check value: SHA-256(key || "mac" || nonce || data).
// Port (protect_login_data, not in the PC game): crypt.
void crypt(const Key& key,const std::uint8_t* nonce,std::uint8_t* data,std::size_t n){
    for(std::size_t off=0,block=0;off<n;off+=32,++block){
        Sha256 h;h.update(key.data(),key.size());h.update(nonce,NonceBytes);
        const std::uint8_t b[4]{std::uint8_t(block),std::uint8_t(block>>8),std::uint8_t(block>>16),std::uint8_t(block>>24)};h.update(b,4);
        const auto ks=h.finish();
        for(std::size_t i=0;i<32&&off+i<n;++i)data[off+i]^=ks[i];
    }
}
// Port (protect_login_data, not in the PC game): mac.
Sha256Digest mac(const Key& key,const std::uint8_t* nonce,const std::uint8_t* data,std::size_t n){
    Sha256 h;h.update(key.data(),key.size());h.update(reinterpret_cast<const std::uint8_t*>("mac"),3);
    h.update(nonce,NonceBytes);h.update(data,n);return h.finish();
}
}
// Port (protect_login_data, not in the PC game): login_protect_set_device_id.
void login_protect_set_device_id(const std::string& id){device_id()=id;}
// Port (protect_login_data, not in the PC game): enabled_flag.
namespace {bool& enabled_flag(){static bool on=true;return on;}}
// Port (protect_login_data, not in the PC game): login_protect_set_enabled.
void login_protect_set_enabled(bool on){enabled_flag()=on;}
// Port (protect_login_data, not in the PC game): login_protect_enabled.
bool login_protect_enabled(){return enabled_flag();}
// Port (protect_login_data, not in the PC game): login_protect_before_write.
bool login_protect_before_write(PcCommonSave& file,const std::string& dir,bool protect){
    const auto side=dir+"/common.dat.login";
    if(!protect){std::remove(side.c_str());return true;}
    Key key{};
    if(!device_key(dir,true,key)){std::remove(side.c_str());return false;}
    std::uint8_t record[SideBytes]{};
    std::memcpy(record,Magic,sizeof Magic);
    std::uint8_t* nonce=record+sizeof Magic;random_bytes(nonce,NonceBytes);
    std::array<std::uint8_t,CommonAccountPasswordBytes> sealed{};
    std::memcpy(sealed.data(),file.data()+CommonAccountPasswords,sealed.size());
    crypt(key,nonce,sealed.data(),sealed.size());
    const auto check=mac(key,nonce,sealed.data(),sealed.size());
    std::memcpy(record+sizeof Magic+NonceBytes,check.data(),MacBytes);
    if(!write_file(side,record,sizeof record)){std::remove(side.c_str());return false;}
    std::memcpy(file.data()+CommonAccountPasswords,sealed.data(),sealed.size());
    return true;
}
// Port (protect_login_data, not in the PC game): login_protect_after_read.
void login_protect_after_read(PcCommonSave& common,const std::string& dir){
    const auto record=read_file(dir+"/common.dat.login");
    if(record.empty())return;                                  // an original (plain) save
    std::uint8_t* passwords=common.data()+CommonAccountPasswords;
    Key key{};
    if(record.size()!=SideBytes||std::memcmp(record.data(),Magic,sizeof Magic)!=0||!device_key(dir,false,key)||
       mac(key,record.data()+sizeof Magic,passwords,CommonAccountPasswordBytes)!=
           [&]{Sha256Digest d{};std::memcpy(d.data(),record.data()+sizeof Magic+NonceBytes,MacBytes);return d;}()){
        std::memset(passwords,0,CommonAccountPasswordBytes);   // another device, or damaged: type them again
        return;
    }
    crypt(key,record.data()+sizeof Magic,passwords,CommonAccountPasswordBytes);
}
}
