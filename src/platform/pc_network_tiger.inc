    // ==== Tiger hash (Demonware's copy of LibTomCrypt tiger.c, 536250..536C70): the account
    // password hash of the online login / registration. The state (0x64 bytes): a, b, c (3 x u64
    // at +0, +8, +10), the message length in bits (u64 at +18), the bytes buffered (+20) and the
    // 64-byte block (+24). The four S-boxes are the EXE's tables 5ED500 / 5EDD00 / 5EE500 / 5EED00
    // (256 x u64 each). Integer arithmetic only, as the original.
    std::uint64_t u64(std::uint32_t a){return std::uint64_t(u32(a))|std::uint64_t(u32(a+4u))<<32;}
    void p64(std::uint32_t a,std::uint64_t v){p32(a,std::uint32_t(v));p32(a+4u,std::uint32_t(v>>32));}
    std::uint64_t tiger_sbox(unsigned box,std::uint64_t v,unsigned byte){
        static constexpr std::uint32_t Boxes[4]{0x5ed500u,0x5edd00u,0x5ee500u,0x5eed00u};
        return u64(Boxes[box]+std::uint32_t((v>>(byte*8u))&0xffu)*8u);
    }
    // 536250 (a in [esi], b in [ecx arg], c in [eax], x, mul): one round.
    void tiger_round_536250(std::uint64_t& a,std::uint64_t& b,std::uint64_t& c,std::uint64_t x,unsigned mul){
        c^=x;
        a-=tiger_sbox(0,c,0)^tiger_sbox(1,c,2)^tiger_sbox(2,c,4)^tiger_sbox(3,c,6);
        b+=tiger_sbox(3,c,1)^tiger_sbox(2,c,3)^tiger_sbox(1,c,5)^tiger_sbox(0,c,7);
        b*=mul;   // _allmul(b, 5 / 7 / 9)
    }
    // 5363A0: one pass of eight rounds over the block words x[0..7].
    void tiger_pass_5363a0(std::uint64_t& a,std::uint64_t& b,std::uint64_t& c,const std::uint64_t* x,unsigned mul){
        tiger_round_536250(a,b,c,x[0],mul);tiger_round_536250(b,c,a,x[1],mul);tiger_round_536250(c,a,b,x[2],mul);
        tiger_round_536250(a,b,c,x[3],mul);tiger_round_536250(b,c,a,x[4],mul);tiger_round_536250(c,a,b,x[5],mul);
        tiger_round_536250(a,b,c,x[6],mul);tiger_round_536250(b,c,a,x[7],mul);
    }
    // 536470: the key schedule over x[0..7].
    void tiger_key_schedule_536470(std::uint64_t* x){
        x[0]-=x[7]^0xa5a5a5a5a5a5a5a5ull;x[1]^=x[0];x[2]+=x[1];x[3]-=x[2]^(~x[1]<<19);
        x[4]^=x[3];x[5]+=x[4];x[6]-=x[5]^(~x[4]>>23);x[7]^=x[6];
        x[0]+=x[7];x[1]-=x[0]^(~x[7]<<19);x[2]^=x[1];x[3]+=x[2];
        x[4]-=x[3]^(~x[2]>>23);x[5]^=x[4];x[6]+=x[5];x[7]-=x[6]^0x0123456789abcdefull;
    }
    // 536620 (block in EAX, state in ESI): three passes (5, 7, 9) with the key schedule between,
    // then the feed-forward a ^= a0, b -= b0, c += c0. Returns 0.
    std::uint32_t tiger_compress_536620(std::uint32_t md,std::uint32_t block){
        std::uint64_t x[8];
        for(unsigned i=0;i<8u;++i)x[i]=u64(block+i*8u);   // LOAD64L
        std::uint64_t a=u64(md),b=u64(md+8u),c=u64(md+0x10u);
        const std::uint64_t aa=a,bb=b,cc=c;
        tiger_pass_5363a0(a,b,c,x,5);tiger_key_schedule_536470(x);
        tiger_pass_5363a0(c,a,b,x,7);tiger_key_schedule_536470(x);
        tiger_pass_5363a0(b,c,a,x,9);
        p64(md,a^aa);p64(md+8u,b-bb);p64(md+0x10u,c+cc);
        return 0;
    }
    // 536950(md): tiger_init. 536D60 is the argument check (crypt_argchk) on a null state.
    std::uint32_t tiger_init_536950(std::uint32_t md){
        if(!md)call(0x536d60u,{0x7247ccu,0x7247b8u,0x29au});
        p64(md,0x0123456789abcdefull);p64(md+8u,0xfedcba9876543210ull);p64(md+0x10u,0xf096a5b4c3b2e187ull);
        p32(md+0x20u,0);p64(md+0x18u,0);
        return 0;
    }
    // 5369C0(md, in, inlen): tiger_process (LibTomCrypt's HASH_PROCESS): whole 64-byte blocks
    // straight from the input while nothing is buffered, else through the buffer +24. 0x10
    // (CRYPT_INVALID_ARG) when the buffered count is past 64.
    std::uint32_t tiger_process_5369c0(std::uint32_t md,std::uint32_t in,std::uint32_t inlen){
        if(!md)call(0x536d60u,{0x7247ecu,0x7247d8u,0x2aau});
        if(!in)call(0x536d60u,{0x72480cu,0x7247f8u,0x2aau});
        if(u32(md+0x20u)>0x40u)return 0x10u;
        while(inlen>0u){
            const std::uint32_t cur=u32(md+0x20u);
            if(cur==0u&&inlen>=0x40u){
                const std::uint32_t r=tiger_compress_536620(md,in);if(r)return r;
                p64(md+0x18u,u64(md+0x18u)+0x200u);
                in+=0x40u;inlen-=0x40u;
            }else{
                const std::uint32_t n=std::min(0x40u-cur,inlen);
                movs(md+0x24u+cur,in,n);
                p32(md+0x20u,cur+n);in+=n;inlen-=n;
                if(cur+n==0x40u){
                    const std::uint32_t r=tiger_compress_536620(md,md+0x24u);if(r)return r;
                    p64(md+0x18u,u64(md+0x18u)+0x200u);p32(md+0x20u,0);
                }
            }
        }
        return 0;
    }
    // 536AE0(md, out): tiger_done: the bit length counted, the 0x01 pad byte, zeros to 56 (a
    // block of its own when past 56), the length little-endian at +5C, the last block, then the
    // 24 state bytes to out (little-endian, as stored). 0x10 when the buffered count is 64+.
    std::uint32_t tiger_done_536ae0(std::uint32_t md,std::uint32_t out){
        if(!md)call(0x536d60u,{0x72482cu,0x724818u,0x2b4u});
        if(!out)call(0x536d60u,{0x72484cu,0x724838u,0x2b5u});
        std::uint32_t cur=u32(md+0x20u);
        if(cur>=0x40u)return 0x10u;
        p64(md+0x18u,u64(md+0x18u)+std::uint64_t(cur)*8u);
        p8(md+0x24u+cur,1u);++cur;p32(md+0x20u,cur);
        if(cur>0x38u){
            while(cur<0x40u){p8(md+0x24u+cur,0);++cur;p32(md+0x20u,cur);}
            tiger_compress_536620(md,md+0x24u);
            cur=0;p32(md+0x20u,0);
        }
        while(cur<0x38u){p8(md+0x24u+cur,0);++cur;p32(md+0x20u,cur);}
        for(unsigned i=0;i<8u;++i)p8(md+0x5cu+i,u8(md+0x18u+i));   // STORE64L(length, buf + 56)
        tiger_compress_536620(md,md+0x24u);
        for(unsigned i=0;i<0x18u;++i)p8(out+i,u8(md+i));
        return 0;
    }
    // 536C70: tiger_test: the five vectors of 5EF500 (a message pointer and its 24-byte digest
    // per 0x1C bytes, up to 5EF58C) hashed and compared; 5 (CRYPT_FAIL_TESTVECTOR) on a mismatch.
    std::uint32_t tiger_test_536c70(){
        Frame L(*this,0x80);
        const std::uint32_t md=L(0),digest=L(0x68);
        for(std::uint32_t v=0x5ef500u;v<0x5ef58cu;v+=0x1cu){
            const std::uint32_t msg=u32(v);
            std::uint32_t len=0;while(u8(msg+len))++len;
            tiger_init_536950(md);
            tiger_process_5369c0(md,msg,len);
            tiger_done_536ae0(md,digest);
            for(unsigned i=0;i<0x18u;i+=4u)if(u32(digest+i)!=u32(v+4u+i))return 5u;
        }
        return 0;
    }
