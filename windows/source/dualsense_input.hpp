#pragma once
// A DualSense / DualSense Edge read directly over HID (USB or Bluetooth) when no XInput pad is
// connected: without Steam Input or a similar layer, Windows shows it to XInput as nothing.
// The report layout (Linux hid-playstation, SDL_hidapi_ps5.c) as documented by
// godot-dualsense-native (commit e7ac41f, native/src/ds_protocol.*, MIT, THIRD_PARTY_NOTICES.md):
//   USB input report 0x01 (64 bytes), data from byte 1; Bluetooth 0x31 (78 bytes), data from
//   byte 2. A Bluetooth pad sends the short 0x01 report until feature report 0x05 is read.
//   data[0..3] sticks, [4] L2, [5] R2, [7] hat (low nibble) + Square / Cross / Circle / Triangle
//   (bits 4..7), [8] L1 R1 L2 R2 Create Options L3 R3 (bits 0..7), [9] PS, touchpad, mute.
#include "input/dual_sense.hpp"
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib,"setupapi.lib")
#pragma comment(lib,"hid.lib")

namespace outrun::windows_runtime {
class DualSenseHidInput {
public:
    ~DualSenseHidInput(){stop();}
    // The latest state; false when no DualSense is read.
    bool read(ps5::PadSample& out){
        start();
        std::lock_guard<std::mutex> l(mutex_);
        if(!connected_)return false;
        out=sample_;return true;
    }
    void stop(){
        run_=false;
        {std::lock_guard<std::mutex> l(mutex_);if(handle_!=INVALID_HANDLE_VALUE)CancelIoEx(handle_,nullptr);}
        if(thread_.joinable())CancelSynchronousIo(thread_.native_handle());   // the blocking ReadFile
        if(thread_.joinable())thread_.join();
    }
private:
    void start(){if(!run_.exchange(true))thread_=std::thread([this]{loop();});}
    static std::wstring find_path(bool& bluetooth){
        std::wstring found;GUID hid{};HidD_GetHidGuid(&hid);
        const HDEVINFO set=SetupDiGetClassDevsW(&hid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
        if(set==INVALID_HANDLE_VALUE)return found;
        SP_DEVICE_INTERFACE_DATA iface{};iface.cbSize=sizeof iface;
        for(DWORD i=0;SetupDiEnumDeviceInterfaces(set,nullptr,&hid,i,&iface);++i){
            DWORD size=0;SetupDiGetDeviceInterfaceDetailW(set,&iface,nullptr,0,&size,nullptr);
            if(size<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))continue;
            std::vector<std::uint8_t> buf(size);auto* d=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buf.data());
            d->cbSize=sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
            if(!SetupDiGetDeviceInterfaceDetailW(set,&iface,d,size,nullptr,nullptr))continue;
            const HANDLE h=CreateFileW(d->DevicePath,0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
            if(h==INVALID_HANDLE_VALUE)continue;
            HIDD_ATTRIBUTES a{};a.Size=sizeof a;
            const bool ours=HidD_GetAttributes(h,&a)&&a.VendorID==0x054c&&(a.ProductID==0x0ce6||a.ProductID==0x0df2);
            CloseHandle(h);
            if(!ours)continue;
            std::wstring lower=d->DevicePath;for(auto& c:lower)c=wchar_t(std::towlower(c));
            found=d->DevicePath;bluetooth=lower.find(L"00001124-0000-1000-8000-00805f9b34fb")!=std::wstring::npos;
            break;
        }
        SetupDiDestroyDeviceInfoList(set);
        return found;
    }
    static ps5::PadSample decode(const std::uint8_t* d){
        using namespace ps5;
        PadSample s;s.connected=true;
        s.left_x=d[0];s.left_y=d[1];s.right_x=d[2];s.right_y=d[3];s.l2=d[4];s.r2=d[5];
        const std::uint8_t b0=d[7],b1=d[8];
        // hat: 0 up, then clockwise in eighths; 8 = released
        static constexpr std::uint32_t hat[8]{Up,Up|Right,Right,Down|Right,Down,Down|Left,Left,Up|Left};
        if((b0&0x0f)<8)s.buttons|=hat[b0&0x0f];
        const struct {std::uint8_t mask;std::uint32_t logical;} face[]{{0x10,Square},{0x20,Cross},{0x40,Circle},{0x80,Triangle}};
        for(auto f:face)if(b0&f.mask)s.buttons|=f.logical;
        const struct {std::uint8_t mask;std::uint32_t logical;} top[]{{0x01,L1},{0x02,R1},{0x10,Share},{0x20,Options},{0x40,StickL},{0x80,StickR}};
        for(auto t:top)if(b1&t.mask)s.buttons|=t.logical;
        return s;
    }
    void loop(){
        while(run_.load()){
            bool bt=false;const auto path=find_path(bt);
            HANDLE h=path.empty()?INVALID_HANDLE_VALUE:
                CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
            if(h==INVALID_HANDLE_VALUE){for(int i=0;i<20&&run_.load();++i)Sleep(100);continue;}   // probed every 2 s
            if(bt){std::uint8_t calibration[41]{0x05};(void)HidD_GetFeature(h,calibration,sizeof calibration);}   // full 0x31 reports from now on
            {std::lock_guard<std::mutex> l(mutex_);handle_=h;}
            std::uint8_t report[128];
            while(run_.load()){
                DWORD n=0;
                if(!ReadFile(h,report,sizeof report,&n,nullptr))break;   // unplugged, or stop()
                const std::uint8_t* d=nullptr;
                if(n>=64&&report[0]==0x01)d=report+1;
                else if(n>=78&&report[0]==0x31)d=report+2;
                if(!d)continue;
                const auto s=decode(d);
                std::lock_guard<std::mutex> l(mutex_);sample_=s;connected_=true;
            }
            std::lock_guard<std::mutex> l(mutex_);connected_=false;handle_=INVALID_HANDLE_VALUE;CloseHandle(h);
        }
    }
    std::mutex mutex_;
    ps5::PadSample sample_{};
    bool connected_{};
    HANDLE handle_{INVALID_HANDLE_VALUE};
    std::atomic<bool> run_{};
    std::thread thread_;
};
}
