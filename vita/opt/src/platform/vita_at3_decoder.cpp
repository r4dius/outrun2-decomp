#include "platform/vita_at3_decoder.hpp"
#include <algorithm>
#include <cstring>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/mem.h>
}

namespace outrun::platform {
namespace {
std::uint32_t u32(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
std::uint16_t u16(const std::uint8_t* p){return std::uint16_t(p[0]|p[1]<<8);}
bool fail(std::string& e,const char* m){e=m;return false;}
// The decoded PSP tracks are the PC masters with the opposite polarity: negated back.
std::int16_t s16(float x){
    x*=-32767.f;x=std::clamp(x,-32768.f,32767.f);
    return std::int16_t(int(x+(x>=0.f?0.5f:-0.5f)));
}
}
struct VitaAt3Decoder::Codec {
    AVCodecContext* ctx{};
    AVPacket* packet{};
    AVFrame* frame{};
    std::vector<std::uint8_t> extradata;
    std::uint32_t avg_bytes{};
};
VitaAt3Decoder::VitaAt3Decoder()=default;
VitaAt3Decoder::~VitaAt3Decoder(){close_codec();delete codec_;}
bool VitaAt3Decoder::probe(const std::vector<std::uint8_t>& f){
    if(f.size()<12||std::memcmp(f.data(),"RIFF",4)||std::memcmp(f.data()+8,"WAVE",4))return false;
    for(std::size_t at=12;at+8<=f.size();){
        const std::uint32_t size=u32(f.data()+at+4);
        if(!std::memcmp(f.data()+at,"fmt ",4))return size>=2&&at+10<=f.size()&&u16(f.data()+at+8)==0x270u;
        at+=8u+size+(size&1u);
    }
    return false;
}
void VitaAt3Decoder::close_codec(){
    if(!codec_)return;
    if(codec_->frame)av_frame_free(&codec_->frame);
    if(codec_->packet)av_packet_free(&codec_->packet);
    if(codec_->ctx)avcodec_free_context(&codec_->ctx);
}
bool VitaAt3Decoder::open_codec(std::string& error){
    close_codec();
    const AVCodec* c=avcodec_find_decoder(AV_CODEC_ID_ATRAC3);
    if(!c)return fail(error,"music: no ATRAC3 decoder in this build");
    auto& k=*codec_;
    k.ctx=avcodec_alloc_context3(c);k.packet=av_packet_alloc();k.frame=av_frame_alloc();
    if(!k.ctx||!k.packet||!k.frame){close_codec();return fail(error,"music: ATRAC3 decoder allocation failed");}
    k.ctx->sample_rate=int(rate_);av_channel_layout_default(&k.ctx->ch_layout,int(channels_));
    k.ctx->block_align=int(block_);k.ctx->bit_rate=std::int64_t(k.avg_bytes)*8;
    k.ctx->extradata=static_cast<std::uint8_t*>(av_mallocz(k.extradata.size()+AV_INPUT_BUFFER_PADDING_SIZE));
    if(!k.ctx->extradata){close_codec();return fail(error,"music: ATRAC3 decoder allocation failed");}
    std::memcpy(k.ctx->extradata,k.extradata.data(),k.extradata.size());k.ctx->extradata_size=int(k.extradata.size());
    if(avcodec_open2(k.ctx,c,nullptr)<0){close_codec();return fail(error,"music: ATRAC3 decoder refused the stream layout");}
    return true;
}
bool VitaAt3Decoder::open(std::vector<std::uint8_t> file,std::string& error){
    close_codec();
    if(!codec_)codec_=new Codec;
    file_=std::move(file);data_at_=data_size_=block_=next_=0;total_=skip_=decoded_=emitted_=0;rate_=channels_=0;
    const auto& f=file_;bool fmt=false,data=false;
    if(!probe(f))return fail(error,"music: not an ATRAC3 RIFF file");
    for(std::size_t at=12;at+8<=f.size();){
        const std::uint32_t size=u32(f.data()+at+4);const std::uint8_t* p=f.data()+at+8;
        if(at+8u+size>f.size()&&std::memcmp(f.data()+at,"data",4))return fail(error,"music: truncated ATRAC3 chunk");
        if(!std::memcmp(f.data()+at,"fmt ",4)){
            if(size<18)return fail(error,"music: short ATRAC3 format chunk");
            channels_=u16(p+2);rate_=u32(p+4);codec_->avg_bytes=u32(p+8);block_=u16(p+12);
            const std::size_t extra=std::min<std::size_t>(u16(p+16),size-18u);
            codec_->extradata.assign(p+18,p+18+extra);fmt=true;
        }else if(!std::memcmp(f.data()+at,"fact",4)&&size>=8){total_=u32(p);skip_=u32(p+4);}
        else if(!std::memcmp(f.data()+at,"data",4)){data_at_=at+8u;data_size_=std::min<std::size_t>(size,f.size()-data_at_);data=true;break;}
        at+=8u+size+(size&1u);
    }
    if(!fmt||!data)return fail(error,"music: ATRAC3 file without format or data");
    if(channels_<1||channels_>2||rate_<8000||rate_>48000||!block_||data_size_<block_)return fail(error,"music: unsupported ATRAC3 layout");
    // FFmpeg's decoder output runs 69 samples behind the encoder's timeline (the PC Ogg Vorbis of the
    // same track lines up at fact skip + 69; the coded length is skip + total + 69 in every PSP track).
    constexpr std::uint64_t DecoderDelay=69;
    const std::uint64_t coded=std::uint64_t(data_size_/block_)*1024u;
    skip_+=DecoderDelay;
    if(!total_||skip_+total_>coded){skip_=std::min<std::uint64_t>(skip_,coded);total_=coded-skip_;}
    return open_codec(error);
}
void VitaAt3Decoder::rewind(){
    next_=0;decoded_=0;emitted_=0;
    std::string e;(void)open_codec(e);   // a fresh decoder: no overlap carried from the track's end
}
VitaAt3Decoder::Result VitaAt3Decoder::decode(std::vector<std::int16_t>& out,std::string& error){
    if(!codec_||!codec_->ctx){error="music: ATRAC3 decoder not open";return Result::Error;}
    if(emitted_>=total_||next_+block_>data_size_)return Result::End;
    auto& k=*codec_;
    k.packet->data=file_.data()+data_at_+next_;k.packet->size=int(block_);next_+=block_;
    if(avcodec_send_packet(k.ctx,k.packet)<0){k.packet->data=nullptr;k.packet->size=0;error="music: ATRAC3 block refused";return Result::Error;}
    k.packet->data=nullptr;k.packet->size=0;
    for(;;){
        const int r=avcodec_receive_frame(k.ctx,k.frame);
        if(r==AVERROR(EAGAIN))break;
        if(r<0){error="music: ATRAC3 decode error";return Result::Error;}
        const int n=k.frame->nb_samples,ch=k.frame->ch_layout.nb_channels;
        const auto format=AVSampleFormat(k.frame->format);
        auto sample=[&](int c,int i)->std::int16_t{
            const int cc=std::min(c,ch-1);
            switch(format){
            case AV_SAMPLE_FMT_FLTP:return s16(reinterpret_cast<const float*>(k.frame->extended_data[cc])[i]);
            case AV_SAMPLE_FMT_FLT:return s16(reinterpret_cast<const float*>(k.frame->extended_data[0])[i*ch+cc]);
            case AV_SAMPLE_FMT_S16P:return std::int16_t(std::max(-32767,-int(reinterpret_cast<const std::int16_t*>(k.frame->extended_data[cc])[i])));
            case AV_SAMPLE_FMT_S16:return std::int16_t(std::max(-32767,-int(reinterpret_cast<const std::int16_t*>(k.frame->extended_data[0])[i*ch+cc])));
            default:return 0;
            }
        };
        if(format!=AV_SAMPLE_FMT_FLTP&&format!=AV_SAMPLE_FMT_FLT&&format!=AV_SAMPLE_FMT_S16P&&format!=AV_SAMPLE_FMT_S16){
            av_frame_unref(k.frame);error="music: unexpected ATRAC3 sample format";return Result::Error;}
        int first=0;
        if(decoded_<skip_)first=int(std::min<std::uint64_t>(skip_-decoded_,std::uint64_t(n)));
        const int last=int(std::min<std::uint64_t>(std::uint64_t(n),std::uint64_t(first)+(total_-emitted_)));
        if(last>first){
            const std::size_t at=out.size();out.resize(at+std::size_t(last-first)*2u);
            std::int16_t* o=out.data()+at;
            if(format==AV_SAMPLE_FMT_FLTP){   // the decoder's own layout: the common case without the switch
                const float* l=reinterpret_cast<const float*>(k.frame->extended_data[0]);
                const float* rr=reinterpret_cast<const float*>(k.frame->extended_data[ch>1?1:0]);
                for(int i=first;i<last;++i){*o++=s16(l[i]);*o++=s16(rr[i]);}
            }else for(int i=first;i<last;++i){*o++=sample(0,i);*o++=sample(1,i);}
            emitted_+=std::uint64_t(last-first);
        }
        decoded_+=std::uint64_t(n);
        av_frame_unref(k.frame);
    }
    return Result::Data;
}
}
