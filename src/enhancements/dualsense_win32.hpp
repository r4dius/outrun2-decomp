#pragma once
// DualSense HD haptics (dualsense_haptics.hpp) on Windows, without SDL:
//   Bluetooth: report 0x32 written with WriteFile on a shared handle to the pad's HID interface
//              (zero-padded to the interface's output report length, 547 bytes).
//   USB:       a shared-mode WASAPI stream on the render endpoint named "DualSense ...", 4 channels
//              at 48 kHz float; channels 3 and 4 carry the actuators, 1 and 2 get silence (mixed
//              with what else plays on the pad's speaker / headset).
// The game reads pads through XInput, so a DualSense plays through Steam Input or a similar
// layer; the haptic stream goes to the pad itself. Without a DualSense, hd_vibration stays on
// the XInput motors. Header only: included by windows/source/platform_api.cpp alone.
#include "enhancements/config.hpp"
#include "enhancements/dualsense_haptics.hpp"
#if OR2_ENHANCEMENTS
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <ksmedia.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib,"setupapi.lib")
#pragma comment(lib,"hid.lib")
#pragma comment(lib,"ole32.lib")
#endif

namespace outrun::enhancements::dualsense {
#if OR2_ENHANCEMENTS
inline Haptics& win32_haptics();
namespace win32_detail {
struct Pad { std::wstring path;bool bluetooth{}; };
// The first DualSense HID interface; a Bluetooth one first (the HID service class 0x1124).
inline Pad find_pad(){
    Pad found;GUID hid{};HidD_GetHidGuid(&hid);
    const HDEVINFO set=SetupDiGetClassDevsW(&hid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
    if(set==INVALID_HANDLE_VALUE)return found;
    SP_DEVICE_INTERFACE_DATA iface{};iface.cbSize=sizeof iface;
    for(DWORD i=0;SetupDiEnumDeviceInterfaces(set,nullptr,&hid,i,&iface);++i){
        DWORD size=0;SetupDiGetDeviceInterfaceDetailW(set,&iface,nullptr,0,&size,nullptr);
        if(size<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))continue;
        std::vector<std::uint8_t> buf(size);auto* detail=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buf.data());
        detail->cbSize=sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if(!SetupDiGetDeviceInterfaceDetailW(set,&iface,detail,size,nullptr,nullptr))continue;
        std::wstring path=detail->DevicePath;
        const HANDLE h=CreateFileW(path.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE)continue;
        HIDD_ATTRIBUTES a{};a.Size=sizeof a;
        const bool ours=HidD_GetAttributes(h,&a)&&a.VendorID==SonyVendor&&(a.ProductID==DualSenseProduct||a.ProductID==DualSenseEdgeProduct);
        CloseHandle(h);
        if(!ours)continue;
        std::wstring lower=path;for(auto& c:lower)c=wchar_t(std::towlower(c));
        const bool bt=lower.find(L"00001124-0000-1000-8000-00805f9b34fb")!=std::wstring::npos;
        if(found.path.empty()||bt){found.path=path;found.bluetooth=bt;}
        if(bt)break;
    }
    SetupDiDestroyDeviceInfoList(set);
    return found;
}
inline Link open_bluetooth(const std::wstring& path){
    Link link;
    const HANDLE h=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
    if(h==INVALID_HANDLE_VALUE)return link;
    USHORT length=0;PHIDP_PREPARSED_DATA pre{};
    if(HidD_GetPreparsedData(h,&pre)){HIDP_CAPS caps{};if(HidP_GetCaps(pre,&caps)==HIDP_STATUS_SUCCESS)length=caps.OutputReportByteLength;HidD_FreePreparsedData(pre);}
    if(length<HapticsReportSize){CloseHandle(h);return link;}
    auto buffer=std::make_shared<std::vector<std::uint8_t>>(length);
    link.bluetooth=true;
    link.write=[h,buffer](const std::uint8_t* data,std::size_t size){
        std::fill(buffer->begin(),buffer->end(),std::uint8_t(0));std::copy(data,data+(std::min)(size,buffer->size()),buffer->begin());
        DWORD written=0;return WriteFile(h,buffer->data(),DWORD(buffer->size()),&written,nullptr)!=0;
    };
    link.close=[h]{CloseHandle(h);};
    return link;
}
// The USB stream: its own thread keeps ~20 ms queued on the endpoint.
struct UsbStream {
    std::atomic<bool> run{true},alive{true};
    std::thread thread;
};
inline Link open_usb(){
    Link link;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return link;
    IMMDeviceEnumerator* devices=nullptr;IMMDeviceCollection* list=nullptr;IMMDevice* pad=nullptr;
    if(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(&devices)))
       &&SUCCEEDED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&list))){
        UINT n=0;list->GetCount(&n);
        for(UINT i=0;i<n&&!pad;++i){
            IMMDevice* d=nullptr;if(FAILED(list->Item(i,&d)))continue;
            IPropertyStore* props=nullptr;PROPVARIANT name;PropVariantInit(&name);
            bool match=false;
            if(SUCCEEDED(d->OpenPropertyStore(STGM_READ,&props))&&SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&name))&&name.vt==VT_LPWSTR)
                match=std::wcsstr(name.pwszVal,L"DualSense")!=nullptr;
            PropVariantClear(&name);if(props)props->Release();
            if(match)pad=d;else d->Release();
        }
    }
    if(list)list->Release();if(devices)devices->Release();
    if(!pad){CoUninitialize();return link;}
    IAudioClient* client=nullptr;IAudioRenderClient* render=nullptr;
    WAVEFORMATEXTENSIBLE f{};
    f.Format.wFormatTag=WAVE_FORMAT_EXTENSIBLE;f.Format.nChannels=4;f.Format.nSamplesPerSec=48000;f.Format.wBitsPerSample=32;
    f.Format.nBlockAlign=4*4;f.Format.nAvgBytesPerSec=48000*4*4;f.Format.cbSize=sizeof f-sizeof f.Format;
    f.Samples.wValidBitsPerSample=32;f.dwChannelMask=KSAUDIO_SPEAKER_QUAD;f.SubFormat=KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
    const bool ok=SUCCEEDED(pad->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(&client)))
        &&SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            200000,0,&f.Format,nullptr))
        &&SUCCEEDED(client->GetService(__uuidof(IAudioRenderClient),reinterpret_cast<void**>(&render)))
        &&SUCCEEDED(client->Start());
    pad->Release();
    if(!ok){if(render)render->Release();if(client)client->Release();CoUninitialize();return link;}
    auto stream=std::make_shared<UsbStream>();
    stream->thread=std::thread([stream,client,render]{
        UINT32 size=0;client->GetBufferSize(&size);
        while(stream->run.load()){
            UINT32 padding=0;
            if(FAILED(client->GetCurrentPadding(&padding))){stream->alive=false;break;}
            const UINT32 want=(std::min<UINT32>)(size,960);   // 20 ms queued
            if(padding<want){
                const UINT32 frames=want-padding;BYTE* data=nullptr;
                if(FAILED(render->GetBuffer(frames,&data))){stream->alive=false;break;}
                std::fill_n(reinterpret_cast<float*>(data),frames*4,0.f);
                win32_haptics().usb_audio_fill(reinterpret_cast<float*>(data),int(frames),48000);
                render->ReleaseBuffer(frames,0);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        client->Stop();render->Release();client->Release();
    });
    link.usb_audio=true;
    link.alive=[stream]{return stream->alive.load();};
    link.close=[stream]{stream->run=false;if(stream->thread.joinable())stream->thread.join();CoUninitialize();};
    return link;
}
}
inline Link win32_open(){
    const auto pad=win32_detail::find_pad();
    if(pad.path.empty())return {};
    return pad.bluetooth?win32_detail::open_bluetooth(pad.path):win32_detail::open_usb();
}
inline Haptics& win32_haptics(){static Haptics h(win32_open);return h;}
// After the XInput motor output: the HD output and its thread. `other` (optional) takes the HD
// frames when no DualSense is linked and `other_present` says it has a pad (the Windows port's
// Windows.Gaming.Input triggers); with neither, the motor output (XInput) stays in use.
inline void win32_hd_start(HdVibrationOutput other={},std::function<bool()> other_present={}){
    auto& h=win32_haptics();
    set_hd_vibration_output([&h,other,other_present](const HdVibration& v){
            if(h.present())h.set(v);else if(other&&other_present&&other_present())other(v);},
        [&h,other,other_present]{return h.present()||(other&&other_present&&other_present());});
    h.start();
}
inline void win32_hd_stop(){vibration_stop();set_hd_vibration_output({});win32_haptics().stop();}
#else
inline void win32_hd_start(HdVibrationOutput={},std::function<bool()> ={}){}
inline void win32_hd_stop(){}
#endif
}
