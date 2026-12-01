#include "platform/scud_f40_convert.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <zlib.h>
namespace outrun::platform {
namespace {
using Buffer=std::vector<std::uint8_t>;
#include "platform/scud_f40_recipe.inc"
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void span(std::size_t size,std::size_t at,std::size_t n){require(at<=size&&n<=size-at,"Scud conversion range");}
unsigned le(const Buffer& b,std::size_t at,unsigned n=4){span(b.size(),at,n);unsigned v=0;for(unsigned i=0;i<n;i++)v|=unsigned(b[at+i])<<(i*8);return v;}
unsigned be(const Buffer& b,std::size_t at){span(b.size(),at,4);return unsigned(b[at])<<24|unsigned(b[at+1])<<16|unsigned(b[at+2])<<8|b[at+3];}
unsigned checksum(const Buffer& b){return unsigned(crc32(0,b.data(),uInt(b.size())));}
Buffer inflate(const std::uint8_t* data,std::size_t n,std::size_t size,bool raw=false){
    require(size<=32*1024*1024,"Scud inflate limit");Buffer out(size);z_stream z{};
    require(inflateInit2(&z,raw?-MAX_WBITS:MAX_WBITS)==Z_OK,"Scud inflate init");
    z.next_in=const_cast<Bytef*>(data);z.avail_in=uInt(n);z.next_out=out.data();z.avail_out=uInt(size);
    const auto result=::inflate(&z,Z_FINISH);const bool valid=result==Z_STREAM_END&&z.total_in==n;
    const auto written=z.total_out;inflateEnd(&z);require(valid,"Scud compressed input");out.resize(written);return out;
}
struct Zip {
    std::unique_ptr<std::FILE,decltype(&std::fclose)> file{nullptr,&std::fclose};
    struct Entry{unsigned packed,size,crc,offset,method;};std::map<std::string,Entry> entries;
    Buffer read(std::size_t offset,std::size_t size){Buffer b(size);require(std::fseek(file.get(),long(offset),SEEK_SET)==0&&std::fread(b.data(),1,size,file.get())==size,"Cannot read Scud ROM");return b;}
    explicit Zip(const std::string& path){
        file.reset(std::fopen(path.c_str(),"rb"));require(bool(file),"Cannot open Scud ROM");
        require(std::fseek(file.get(),0,SEEK_END)==0,"Scud ZIP seek");const auto length=std::ftell(file.get());require(length>=22&&length<=256*1024*1024,"Scud ZIP size");
        const auto tail_size=std::min<std::size_t>(std::size_t(length),65557);const auto tail=read(length-tail_size,tail_size);std::size_t end=tail.size()-22;
        while(le(tail,end)!=0x06054b50u||end+22+le(tail,end+20,2)!=tail.size()){require(end>0,"Scud ZIP directory missing");--end;}
        require(le(tail,end+4)==0&&le(tail,end+8,2)<=10000,"Unsupported Scud ZIP directory");
        const unsigned count=le(tail,end+10,2),bytes=le(tail,end+12),offset=le(tail,end+16);require(offset<=unsigned(length)&&bytes<=unsigned(length)-offset&&bytes<=4*1024*1024,"Scud ZIP directory bounds");
        const auto dir=read(offset,bytes);std::size_t at=0;
        for(unsigned i=0;i<count;i++){
            require(le(dir,at)==0x02014b50u,"Invalid Scud ZIP entry");const auto names=le(dir,at+28,2),extra=le(dir,at+30,2),comment=le(dir,at+32,2);span(dir.size(),at,46+names+extra+comment);
            std::string name(reinterpret_cast<const char*>(dir.data()+at+46),names);const auto slash=name.find_last_of("/\\");if(slash!=std::string::npos)name.erase(0,slash+1);for(char& c:name)if(c>='A'&&c<='Z')c=char(c+32);
            require(!(le(dir,at+8,2)&1),"Encrypted Scud ZIP");Entry e{le(dir,at+20),le(dir,at+24),le(dir,at+16),le(dir,at+42),le(dir,at+10,2)};
            require(e.offset<unsigned(length)&&e.packed<=unsigned(length)-e.offset,"Scud ZIP entry bounds");require(entries.emplace(name,e).second,"Duplicate Scud ZIP chip");at+=46+names+extra+comment;
        }
    }
    Buffer chip(const char* name,unsigned size,unsigned crc){
        const auto found=entries.find(name);require(found!=entries.end(),"Required Scud ROM chip missing");const auto e=found->second;require(e.size==size&&e.crc==crc&&e.packed<=size+65536,"Unsupported Scud ROM chip");
        const auto header=read(e.offset,30);require(le(header,0)==0x04034b50,"Scud ZIP local header");const auto data=read(std::size_t(e.offset)+30+le(header,26,2)+le(header,28,2),e.packed);
        Buffer out;if(e.method==0)out=data;else{require(e.method==8,"Unsupported Scud ZIP compression");out=inflate(data.data(),data.size(),size,true);}
        require(out.size()==size&&checksum(out)==crc,"Scud ROM chip checksum mismatch");return out;
    }
};
struct Program {
    Buffer bytes;std::size_t at=0;
    unsigned word(){const auto v=le(bytes,at);at+=4;return v;}
    double real(){span(bytes.size(),at,8);double value;std::memcpy(&value,bytes.data()+at,8);at+=8;require(std::isfinite(value),"Scud recipe number");return value;}
};
void put_float(Buffer& out,std::size_t at,float value){span(out.size(),at,4);std::memcpy(out.data()+at,&value,4);}
float get_float(const Buffer& out,std::size_t at){span(out.size(),at,4);float value;std::memcpy(&value,out.data()+at,4);return value;}
std::vector<std::uint16_t> atlas_from_rom(const Buffer& bank,Program& p){
    std::vector<std::uint16_t> atlas(2048*2048);std::array<std::uint8_t,4096> ring{};const auto count=p.word();require(count<=64,"Scud atlas recipe count");
    for(unsigned r=0;r<count;r++){
        const auto base=p.word(),cmd=p.word(),encoding=be(bank,base),length=be(bank,base+4);Buffer data;
        if(encoding==2){
            require(length<1024*1024,"Scud texture stream limit");span(bank.size(),base+16,length);std::fill(ring.begin(),ring.begin()+0xfee,0);unsigned cursor=0,write=0xfee,flags=0;
            auto emit=[&](unsigned value){require(data.size()<174760,"Scud texture output limit");data.push_back(std::uint8_t(value));ring[write]=std::uint8_t(value);write=(write+1)&4095;};
            while(cursor<length){flags>>=1;if(!(flags&256)){flags=bank[base+16+cursor++]|0xff00u;if(cursor==length)break;}
                if(flags&1){emit(bank[base+16+cursor++]);}
                else{require(length-cursor>=2,"Scud texture token");const auto low=bank[base+16+cursor++],packed=bank[base+16+cursor++];const unsigned offset=low|((packed&240)<<4);for(unsigned i=0;i<(packed&15u)+3;i++)emit(ring[(offset+i)&4095]);}
            }
        }else throw std::runtime_error("Unsupported Scud texture encoding");
        require(data.size()==174760,"Scud texture decoded size");unsigned offset=0;
        for(unsigned level=0;level<8;level++){
            const unsigned size=256>>level,tile=std::min(size,8u),x=((cmd&63)*32>>level)+2048-(2048>>level),y=((cmd>>20)&1)*1024+(((cmd>>7)&31)*32>>level)+1024-(1024>>level);
            require(x+size<=2048&&y+size<=2048,"Scud atlas bounds");
            for(unsigned row=0;row<size;row++)for(unsigned col=0;col<size;col++){
                const auto block=((row/tile)*(size/tile)+col/tile)*tile*tile,within=((row%tile)/2)*tile*2+((col%tile)/2)*4+(row&1)*2+((col&1)^1);
                atlas[(y+row)*2048+x+col]=std::uint16_t(le(data,(offset+block+within)*2,2));
            }offset+=size*size;
        }
    }return atlas;
}
}
bool scud_f40_archive_current(const std::vector<std::uint8_t>& archive_sz){
    try{
        Program p{inflate(ScudRecipe,sizeof(ScudRecipe),ScudRecipeSize)};if(p.word()!=0x31434653)return false;
        const auto raw_size=p.word(),expected=p.word();
        Buffer out(raw_size);uLongf size=raw_size;
        if(::uncompress(out.data(),&size,archive_sz.data(),uLong(archive_sz.size()))!=Z_OK||size!=raw_size)return false;
        return checksum(out)==expected;
    }catch(const std::exception&){return false;}
}
bool convert_scud_f40(const std::string& rom_zip,const std::vector<std::uint8_t>& donor_sz,std::vector<std::uint8_t>& output_sz,std::string& error){
    output_sz.clear();error.clear();try{
        Program p{inflate(ScudRecipe,sizeof(ScudRecipe),ScudRecipeSize)};require(p.word()==0x31434653,"Scud recipe version");const auto raw_size=p.word(),expected=p.word(),donor_size=p.word(),donor_crc=p.word();
        auto donor=inflate(donor_sz.data(),donor_sz.size(),donor_size);require(donor.size()==donor_size&&checksum(donor)==donor_crc,"Original F40 donor checksum mismatch");span(p.bytes.size(),p.at,raw_size);Buffer out(p.bytes.begin()+p.at,p.bytes.begin()+p.at+raw_size);p.at+=raw_size;
        for(unsigned n=p.word();n;n--){const auto dst=p.word(),src=p.word(),size=p.word();span(out.size(),dst,size);span(donor.size(),src,size);std::memcpy(out.data()+dst,donor.data()+src,size);}donor.clear();
        Zip zip(rom_zip);Buffer bank(48*1024*1024),vrom(32*1024*1024);
        constexpr unsigned BankCrc[]{0x8e3fd241,0xd999c935,0xc47e7002,0xd523235c,0xf97c78f9,0xb9d11294,0xf6af1ca4,0x3c700eff,0xcdc43c61,0x0b4dd8d5,0xa8676799,0xb53dc97f};
        constexpr unsigned VideoCrc[]{0x588c29fd,0x156abaa9,0xc7b0f98c,0xff113396,0xfd852ead,0xc6ac0347,0xb8819cfe,0xe126c3e3,0x00ea5cef,0xc949325f,0xce5ca065,0xe5856419,0x56f6ec97,0x42b49304,0x84eed592,0x776ce694};
        char name[32];for(unsigned g=0;g<3;g++)for(unsigned i=0;i<4;i++){
            std::snprintf(name,sizeof(name),"mpr-%u.%02u",19661+g*4-i,4+g*4-i);const auto chip=zip.chip(name,4*1024*1024,BankCrc[g*4+i]);
            for(unsigned at=0;at<chip.size();at+=2){const auto dst=g*0x1000000+i*2+(at/2)*8;bank[dst]=chip[at+1];bank[dst+1]=chip[at];}
        }
        for(unsigned i=0;i<16;i++){
            std::snprintf(name,sizeof(name),"mpr-%u.%02u",19672+i,26+i);const auto chip=zip.chip(name,2*1024*1024,VideoCrc[i]);
            for(unsigned at=0;at<chip.size();at+=2){const auto dst=i*2+(at/2)*32;vrom[dst]=chip[at];vrom[dst+1]=chip[at+1];}
        }
        for(unsigned n=p.word();n;n--){
            auto dst=p.word();const auto count=p.word();const auto scale=p.real();std::array<double,3> translation{},bias{};for(auto& x:translation)x=p.real();for(auto& x:bias)x=p.real();span(out.size(),dst,std::size_t(count)*32);
            for(unsigned i=0;i<count;i++,dst+=32){const auto ref=p.word();const auto& rom=(ref&0x80000000)?vrom:bank;const auto at=ref&0x7fffffff;std::array<double,3> normal{};
                for(unsigned axis=0;axis<3;axis++){const auto raw=le(rom,at+axis*4);const auto q=std::int32_t((raw>>8)^0x800000)-0x800000;const float source=float(double(q)/2048+translation[axis]);put_float(out,dst+axis*4,float(double(source)*scale+bias[axis]));normal[axis]=double(std::int32_t((raw&255)^128)-128)/127;}
                double length=std::sqrt(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);require(length>0,"Scud vertex normal");for(auto& x:normal)x=float(x/length);length=std::sqrt(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);for(unsigned axis=0;axis<3;axis++)put_float(out,dst+12+axis*4,float(normal[axis]/length));
            }
        }
        for(unsigned n=p.word();n;n--){const auto dst=p.word(),src=p.word(),size=p.word(),reflect=p.word();std::array<double,3> bias{};for(auto& x:bias)x=p.real();span(out.size(),dst,size);span(out.size(),src,size);std::memmove(out.data()+dst,out.data()+src,size);
            if(reflect)for(unsigned i=0;i<size;i+=32){for(unsigned axis=0;axis<3;axis++)put_float(out,dst+i+axis*4,float(double(get_float(out,dst+i+axis*4))*(axis?1:-1)+bias[axis]));put_float(out,dst+i+12,-get_float(out,dst+i+12));}
        }
        const auto atlas=atlas_from_rom(bank,p);for(unsigned count=p.word();count;count--){
            std::array<int,19> t{};for(auto& x:t)x=std::int32_t(p.word());const unsigned dst=t[0],width=t[1],height=t[2];span(out.size(),dst,std::size_t(width)*height*4);
            for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
                const int sw=t[6],sh=t[7],tile_x=int(x)/sw+t[15],tile_y=int(y)/sh+t[16];const unsigned sx=(t[17]&&(tile_x&1))?sw-1-x%sw:x%sw,sy=(t[18]&&(tile_y&1))?y%sh:sh-1-y%sh;
                const unsigned word=atlas[(t[3]*1024+(t[5]+sy)%1024)*2048+(t[4]+sx)%2048],fmt=t[8],alpha=t[9];unsigned rgba[4]{255,255,255,255};
                if(fmt==0){rgba[0]=(word>>10&31)*255/31;rgba[1]=(word>>5&31)*255/31;rgba[2]=(word&31)*255/31;if(alpha)rgba[3]=(word&0x8000)?0:255;}
                else if(fmt==7){rgba[0]=(word>>12&15)*17;rgba[1]=(word>>8&15)*17;rgba[2]=(word>>4&15)*17;if(alpha)rgba[3]=(word&15)*17;}
                else{constexpr unsigned shifts[][3]{{0,4,15},{4,0,15},{8,12,15},{12,8,15},{0,0,255},{8,0,255}};require(fmt<=6,"Scud texture format");const auto* f=shifts[fmt-1];const unsigned sample=(word>>f[0])&f[2];rgba[0]=rgba[1]=rgba[2]=sample*(255/f[2]);if(alpha)rgba[3]=(f[2]==255||alpha==2)?(sample==f[2]?0:255):((word>>f[1])&15)*17;}
                for(unsigned c=0;c<3;c++)rgba[c]=rgba[c]*t[10+c]/255;rgba[3]=rgba[3]*t[13]/32*t[14]/32;const auto at=dst+(y*width+x)*4;out[at]=std::uint8_t(rgba[2]);out[at+1]=std::uint8_t(rgba[1]);out[at+2]=std::uint8_t(rgba[0]);out[at+3]=std::uint8_t(rgba[3]);
            }
        }
        require(p.at==p.bytes.size(),"Scud recipe trailing data");require(checksum(out)==expected,"Scud converted model checksum mismatch");output_sz.resize(compressBound(uLong(out.size())));uLongf size=output_sz.size();require(compress2(output_sz.data(),&size,out.data(),uLong(out.size()),6)==Z_OK,"Scud output compression");output_sz.resize(size);return true;
    }catch(const std::exception& e){output_sz.clear();error=e.what();return false;}
}
}
