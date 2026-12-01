    // ---- callees taking register arguments (EAX / EDX / EDI): no dispatch case can call them,
    // so they are members used by the native callers (included inside struct N) ----

    // 570C30(EDX = index): 1 when 0 <= index < the number of entries of the DH group table
    // 60D668 (0x10-byte entries, counted up to the first null size). No caller in the EXE.
    bool dh_group_valid_570c30(std::int32_t index){
        std::int32_t count=0;
        for(std::uint32_t e=0x60d668u;;){e+=0x10u;++count;if(!u32(e))break;}
        return index>=0&&index<count;
    }

    // 574960(EAX = v, out): v = 2^k for k in 1..27 -> *out = k, 1; else 0.
    std::uint32_t pow2_exponent_574960(std::uint32_t v,std::uint32_t out){
        for(std::uint32_t k=1;k<0x1cu;++k)
            if(v==(1u<<k)){p32(out,k);return 1u;}
        return 0;
    }

    // 572C70(block, EAX = keys): one DES pass over the two words at block with the 32
    // packed subkeys: the initial permutation by the byte tables 60E0C8 (8 x 256 pairs),
    // 8 double rounds through the S-box/P tables 60D8C8 (SP1 / 3 / 5 / 7) and 60D9C8
    // (SP2 / 4 / 6 / 8), the final permutation by 6120C8.
    void des_func_572c70(std::uint32_t block,std::uint32_t keys){
        const auto permute=[&](std::uint32_t base,std::uint32_t l,std::uint32_t r,std::uint32_t& lo,std::uint32_t& hi){
            lo=hi=0;   // table j by byte j of l, table 4 + j by byte j of r
            for(std::uint32_t j=0;j<4u;++j){
                const std::uint32_t tl=base+j*0x800u+((l>>(j*8u))&0xffu)*8u,tr=base+(4u+j)*0x800u+((r>>(j*8u))&0xffu)*8u;
                lo^=u32(tl)^u32(tr);hi^=u32(tl+4u)^u32(tr+4u);}};
        const auto sp=[&](std::uint32_t base,std::uint32_t w){
            return u32(base+((w>>24)&0x3fu)*4u)^u32(base+0x200u+((w>>16)&0x3fu)*4u)
                  ^u32(base+0x400u+((w>>8)&0x3fu)*4u)^u32(base+0x600u+(w&0x3fu)*4u);};
        const auto ror4=[](std::uint32_t v){return (v>>4)|(v<<28);};
        std::uint32_t right,leftt;
        permute(0x60e0c8u,u32(block),u32(block+4u),right,leftt);
        for(int round=0;round<8;++round,keys+=16u){
            leftt^=sp(0x60d8c8u,ror4(right)^u32(keys));
            leftt^=sp(0x60d9c8u,right^u32(keys+4u));
            right^=sp(0x60d8c8u,ror4(leftt)^u32(keys+8u));
            right^=sp(0x60d9c8u,leftt^u32(keys+12u));}
        std::uint32_t lo,hi;
        permute(0x6120c8u,leftt,right,lo,hi);
        p32(block,lo);p32(block+4u,hi);
    }

    // 5733F0(EAX = key, edf, out): the DES key schedule of the 8-byte key: PC-1 (60D850,
    // bit masks 60D7CC), per round the rotations 60D888 and PC-2 (60D898 / 60D8B0, bits
    // 60D7F0) into 16 raw subkey pairs, in decryption order when the 16-bit edf is 1;
    // packed into out by 572A70 ("cookey").
    void des_key_5733f0(std::uint32_t key,std::uint32_t edf,std::uint32_t out){
        Frame kn(*this,0x80);
        std::uint8_t pc1m[56],pcr[56];
        for(std::uint32_t j=0;j<56u;++j){
            const std::uint32_t l=u8(0x60d850u+j),bit=u32(0x60d7ccu+(l&7u)*4u);
            pc1m[j]=(u8(key+(l>>3))&bit)==bit;}
        for(std::uint32_t i=0;i<16u;++i){
            const std::uint32_t m=(std::uint16_t(edf)==1u?15u-i:i)*2u,n=m+1u,rot=u8(0x60d888u+i);
            p32(kn(m*4u),0);p32(kn(n*4u),0);
            for(std::uint32_t j=0;j<28u;++j){const std::uint32_t l=j+rot;pcr[j]=pc1m[l<28u?l:l-28u];}
            for(std::uint32_t j=28;j<56u;++j){const std::uint32_t l=j+rot;pcr[j]=pc1m[l<56u?l:l-28u];}
            for(std::uint32_t j=0;j<24u;++j){
                const std::uint32_t bit=u32(0x60d7f0u+j*4u);
                if(pcr[u8(0x60d898u+j)])p32(kn(m*4u),u32(kn(m*4u))|bit);
                if(pcr[u8(0x60d8b0u+j)])p32(kn(n*4u),u32(kn(n*4u))|bit);}}
        call(0x572a70u,{out},kn(0));
    }

    // 573E80(md, EDX = buf): SHA-1 compression of the 64 bytes at buf into the state md +8..+1B.
    void sha1_compress_573e80(std::uint32_t md,std::uint32_t buf){
        const auto rol=[](std::uint32_t v,unsigned n){return (v<<n)|(v>>(32u-n));};
        std::uint32_t w[80];
        for(std::uint32_t i=0;i<16u;++i){const std::uint32_t p=buf+i*4u;
            w[i]=std::uint32_t(u8(p))<<24|std::uint32_t(u8(p+1u))<<16|std::uint32_t(u8(p+2u))<<8|u8(p+3u);}
        for(std::uint32_t i=16;i<80u;++i)w[i]=rol(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
        std::uint32_t a=u32(md+8u),b=u32(md+0xcu),c=u32(md+0x10u),d=u32(md+0x14u),e=u32(md+0x18u);
        for(std::uint32_t i=0;i<80u;++i){
            std::uint32_t f,k;
            if(i<20u){f=d^(b&(c^d));k=0x5a827999u;}
            else if(i<40u){f=b^c^d;k=0x6ed9eba1u;}
            else if(i<60u){f=(b&c)|(d&(b|c));k=0x8f1bbcdcu;}
            else{f=b^c^d;k=0xca62c1d6u;}
            const std::uint32_t t=rol(a,5)+f+e+k+w[i];
            e=d;d=c;c=rol(b,30);b=a;a=t;}
        p32(md+8u,u32(md+8u)+a);p32(md+0xcu,u32(md+0xcu)+b);p32(md+0x10u,u32(md+0x10u)+c);
        p32(md+0x14u,u32(md+0x14u)+d);p32(md+0x18u,u32(md+0x18u)+e);
    }

    // 57CF30(EAX = buf, md): SHA-256 compression of the 64 bytes at buf into the state md +8..+27
    // (the original is fully unrolled with the round constants inline).
    void sha256_compress_57cf30(std::uint32_t buf,std::uint32_t md){
        static constexpr std::uint32_t K[64]={
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
        const auto ror=[](std::uint32_t v,unsigned n){return (v>>n)|(v<<(32u-n));};
        std::uint32_t w[64],s[8];
        for(std::uint32_t i=0;i<16u;++i){const std::uint32_t p=buf+i*4u;
            w[i]=std::uint32_t(u8(p))<<24|std::uint32_t(u8(p+1u))<<16|std::uint32_t(u8(p+2u))<<8|u8(p+3u);}
        for(std::uint32_t i=16;i<64u;++i)
            w[i]=(ror(w[i-2],17)^ror(w[i-2],19)^(w[i-2]>>10))+w[i-7]+(ror(w[i-15],7)^ror(w[i-15],18)^(w[i-15]>>3))+w[i-16];
        for(std::uint32_t i=0;i<8u;++i)s[i]=u32(md+8u+i*4u);
        std::uint32_t a=s[0],b=s[1],c=s[2],d=s[3],e=s[4],f=s[5],g=s[6],h=s[7];
        for(std::uint32_t i=0;i<64u;++i){
            const std::uint32_t t0=h+(ror(e,6)^ror(e,11)^ror(e,25))+(g^(e&(f^g)))+K[i]+w[i];
            const std::uint32_t t1=(ror(a,2)^ror(a,13)^ror(a,22))+(((a|b)&c)|(a&b));
            h=g;g=f;f=e;e=d+t0;d=c;c=b;b=a;a=t0+t1;}
        const std::uint32_t r[8]={a,b,c,d,e,f,g,h};
        for(std::uint32_t i=0;i<8u;++i)p32(md+8u+i*4u,s[i]+r[i]);
    }

    // The LibTomCrypt hash process / done shared by SHA-1 (5743A0 / 5744C0: length +0,
    // state +8, curlen +1C, block +20) and SHA-256 (57ED10 / 57EE30: curlen +28, block +2C).
    std::uint32_t hash_process(std::uint32_t md,std::uint32_t in,std::uint32_t len,bool sha256){
        const std::uint32_t cur=sha256?0x28u:0x1cu,blk=sha256?0x2cu:0x20u;
        const auto compress=[&](std::uint32_t buf){if(sha256)sha256_compress_57cf30(buf,md);else sha1_compress_573e80(md,buf);};
        const auto add512=[&]{const std::uint64_t l=(std::uint64_t(u32(md+4u))<<32|u32(md))+0x200u;p32(md,std::uint32_t(l));p32(md+4u,std::uint32_t(l>>32));};
        if(u32(md+cur)>0x40u)return 0x10u;
        while(len){
            if(!u32(md+cur)&&len>=0x40u){compress(in);add512();in+=0x40u;len-=0x40u;continue;}
            std::uint32_t n=0x40u-u32(md+cur);if(len<n)n=len;
            movs(md+blk+u32(md+cur),in,n);
            p32(md+cur,u32(md+cur)+n);in+=n;len-=n;
            if(u32(md+cur)==0x40u){compress(md+blk);add512();p32(md+cur,0);}}
        return 0;
    }
    std::uint32_t hash_done(std::uint32_t md,std::uint32_t out,bool sha256){
        const std::uint32_t cur=sha256?0x28u:0x1cu,blk=sha256?0x2cu:0x20u,words=sha256?8u:5u;
        const auto compress=[&]{if(sha256)sha256_compress_57cf30(md+blk,md);else sha1_compress_573e80(md,md+blk);};
        const auto put=[&](std::uint32_t v){const std::uint32_t c=u32(md+cur);p8(md+blk+c,v);p32(md+cur,c+1u);};
        if(u32(md+cur)>=0x40u)return 0x10u;
        const std::uint64_t l=(std::uint64_t(u32(md+4u))<<32|u32(md))+std::uint64_t(u32(md+cur))*8u;
        p32(md,std::uint32_t(l));p32(md+4u,std::uint32_t(l>>32));
        put(0x80u);
        if(u32(md+cur)>0x38u){while(u32(md+cur)<0x40u)put(0);compress();p32(md+cur,0);}
        while(u32(md+cur)<0x38u)put(0);
        for(std::uint32_t k=0;k<8u;++k)p8(md+blk+0x38u+k,u8(md+7u-k));   // the bit length, big-endian
        compress();
        for(std::uint32_t i=0;i<words;++i)for(std::uint32_t k=0;k<4u;++k)p8(out+i*4u+k,u8(md+8u+i*4u+3u-k));
        return 0;
    }

    // 55A370(EAX = vb, info, EDI = look): the Vorbis floor0 bark map of the block size [vb +1C],
    // made once into look +8[W]: n = blocksize / 2 entries floor(toBARK(rate / 2 / n * j) * ln /
    // toBARK(rate / 2)) (at most ln - 1), -1 terminated; look +C[W] = n. toBARK(x) = 13.1 atan(.00074 x)
    // + 2.24 atan(1.85e-8 x^2) + 1e-4 x in 24-bit x87 arithmetic (constants 607904 / 607908 /
    // 6078B0 / 6078B8 / 5A29E0, half 628064).
    void floor0_map_55a370(std::uint32_t vb,std::uint32_t info,std::uint32_t look){
        using driving::X87;
        const std::uint32_t w=u32(vb+0x1cu);
        if(u32(u32(look+8u)+w*4u))return;
        const auto D=[&](std::uint32_t at){double v;const std::uint64_t b=std::uint64_t(u32(at))|std::uint64_t(u32(at+4u))<<32;std::memcpy(&v,&b,8);return X87(v);};
        const auto bark=[&](X87 x){
            const X87 one(1.0f);
            const X87 sum=driving::x87_atan2((x*x)*X87(f32(0x607908u)),one)*D(0x6078b8u)
                         +driving::x87_atan2(x*X87(f32(0x607904u)),one)*D(0x6078b0u);
            return sum+x*X87(f32(0x5a29e0u));};
        const std::uint32_t ci=u32(u32(u32(vb+0x40u)+4u)+0x1cu);
        const std::int32_t n=i32(ci+w*4u)/2;
        const X87 half=X87(f32(0x628064u));
        const float scale=driving::x87_float(X87(i32(look))/bark(X87(i32(info+4u))*half));
        const std::uint32_t map=call(0x580253u,{std::uint32_t(n)*4u+4u});
        p32(u32(look+8u)+w*4u,map);
        const float nf=float(n);
        std::int32_t j=0;
        for(;j<n;++j){
            const X87 x=((X87(i32(info+4u))*half)/X87(nf))*X87(j);
            const double v=std::floor(double(driving::x87_double(bark(x)*X87(scale))));
            std::int32_t val=std::int32_t(std::uint32_t(driving::x87_ftol64(X87(v))));
            if(val>=i32(look))val=i32(look)-1;
            p32(map+std::uint32_t(j)*4u,std::uint32_t(val));}
        p32(map+std::uint32_t(j)*4u,0xffffffffu);
        p32(look+0xcu+w*4u,std::uint32_t(n));
    }
