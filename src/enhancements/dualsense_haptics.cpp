// DualSense HD haptics. crc32_with_seed and build_haptics_report are adapted from
// godot-dualsense-native (commit e7ac41f, native/src/ds_protocol.cpp,
// https://github.com/Lelisvaldo/godot-dualsense-native).
//
// MIT License
//
// Copyright (c) 2026 Lelisvaldo
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
#include "enhancements/dualsense_haptics.hpp"
// PC ports only (Windows, Linux, Mac); the console builds compile this file by directory.
#if defined(_WIN32)||defined(__linux__)||defined(__APPLE__)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

namespace outrun::enhancements::dualsense {
namespace {
constexpr std::uint8_t CrcSeedOutput=0xa2;
constexpr std::uint8_t HapticsReportId=0x32;
constexpr std::uint8_t Sized=0x80;   // packet id flag: a length byte follows
void put_u32(std::uint8_t* p,std::uint32_t v){p[0]=std::uint8_t(v);p[1]=std::uint8_t(v>>8);p[2]=std::uint8_t(v>>16);p[3]=std::uint8_t(v>>24);}
}
std::uint32_t crc32_with_seed(std::uint8_t seed,const std::uint8_t* data,std::size_t size){
    std::uint32_t crc=0xffffffffu;
    auto feed=[&crc](std::uint8_t byte){
        crc^=byte;
        for(int k=0;k<8;++k)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    };
    feed(seed);
    for(std::size_t i=0;i<size;++i)feed(data[i]);
    return ~crc;
}
// [0] 0x32, [1] seq << 4, packet 0x11 (FE 00 00 00 00 FF counter), packet 0x12 (64 bytes of
// s8 stereo PCM), zeros, CRC32 of bytes 0..137 in 138..141.
void build_haptics_report(const std::int8_t (&samples)[2*HapticsFramesPerReport],std::uint8_t counter,std::uint8_t seq,
    std::uint8_t (&out)[HapticsReportSize]){
    std::memset(out,0,sizeof out);
    out[0]=HapticsReportId;
    out[1]=std::uint8_t((seq&0x0f)<<4);
    const std::uint8_t control[7]{0xfe,0,0,0,0,0xff,counter};
    out[2]=0x11|Sized;out[3]=sizeof control;std::memcpy(out+4,control,sizeof control);
    out[11]=0x12|Sized;out[12]=2*HapticsFramesPerReport;std::memcpy(out+13,samples,sizeof samples);
    put_u32(out+HapticsReportSize-4,crc32_with_seed(CrcSeedOutput,out,HapticsReportSize-4));
}

Haptics::Haptics(std::function<Link()> open):open_(std::move(open)){}
Haptics::~Haptics(){stop();}
void Haptics::start(){
    if(running_.exchange(true))return;
    thread_=std::thread([this]{loop();});
}
void Haptics::stop(){
    running_=false;
    if(thread_.joinable())thread_.join();
}
void Haptics::usb_audio_fill(float* quad,int frames,int rate){
    if(frames<=0)return;
    float stereo[2*512];
    for(int done=0;done<frames;){
        const int n=std::min(frames-done,512);
        synth_.render(stereo,n,rate);
        for(int i=0;i<n;++i){quad[4*(done+i)+2]=stereo[2*i];quad[4*(done+i)+3]=stereo[2*i+1];}
        done+=n;
    }
}
void Haptics::loop(){
    using clock=std::chrono::steady_clock;
    const auto period=std::chrono::nanoseconds(1000000000ll*HapticsFramesPerReport/HapticsRate);   // 10.67 ms
    Link link;auto next_open=clock::now();
    std::uint8_t counter=0,seq=0;int quiet_reports=0;
    auto next=clock::now();
    auto drop=[&]{if(link.close)link.close();link={};present_=false;lost_=false;};
    while(running_.load()){
        if(!link.write&&!link.usb_audio){
            if(clock::now()>=next_open){
                link=open_();next_open=clock::now()+std::chrono::seconds(2);
                present_=bool(link.write)||link.usb_audio;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));next=clock::now();continue;
        }
        if(lost_){drop();continue;}
        if(link.usb_audio&&link.alive&&!link.alive()){drop();continue;}
        if(link.usb_audio){std::this_thread::sleep_for(std::chrono::milliseconds(50));next=clock::now();continue;}
        // Bluetooth: one report per 32 frames; nothing while silent for half a second.
        if(synth_.silent()){
            if(++quiet_reports>48){std::this_thread::sleep_for(std::chrono::milliseconds(5));next=clock::now();continue;}
        }else quiet_reports=0;
        float frames[2*HapticsFramesPerReport];
        synth_.render(frames,HapticsFramesPerReport,HapticsRate);
        std::int8_t samples[2*HapticsFramesPerReport];
        for(int i=0;i<2*HapticsFramesPerReport;++i)samples[i]=std::int8_t(std::lround(std::clamp(frames[i],-1.f,1.f)*127.f));
        std::uint8_t report[HapticsReportSize];
        build_haptics_report(samples,counter++,seq,report);seq=std::uint8_t((seq+1)&0x0f);
        if(!link.write(report,sizeof report)){drop();continue;}
        next+=period;
        const auto now=clock::now();
        if(next>now)std::this_thread::sleep_until(next);else next=now;
    }
    if(link.close)link.close();
    present_=false;
}
void register_hd_output(Haptics& haptics){
    set_hd_vibration_output([&haptics](const HdVibration& v){haptics.set(v);},[&haptics]{return haptics.present();});
}
}
#endif
