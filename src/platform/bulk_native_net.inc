    // ==== network-like bulk functions (rewrite thread; list in bulk_native_net_list.inc) ====
    // A bdAssert-style index check (Demonware's bdArray::operator[]): while index >= [array +8], the
    // message (523E40 with the four texts / line, 523FB0) is logged; repeated while [85DEA4] is set.
#define OR2_NET_INDEX_CHECK(ARR,IDX,TEXT) \
        do{if((IDX)>=n.u32((ARR)+8u)){FrameGuardN f(n,0x10);n.call(0x523fb0u,{n.call(0x523e40u,{0x627d88u,TEXT,0x68u,0x627e10u},f.at),0x6255d5u,0x627d5cu});}}while(n.u8(0x85dea4u))
    case 0x4920d0u:eax=n.u32(0x98a5f0u);return true;   // the LAN game count [98A5F0]
    // 4DF660(this): the session 98A650 left (435D60), [7D68D8] = 5, then the lobby request 98AB70
    // (4390B0) for the game [this +34]: its name 7C205C + i * 0x10 and host 7C20DC + i * 8.
    case 0x4df660u:{
        n.call(0x435d60u,{},0x98a650u);
        n.p32(0x7d68d8u,5u);
        const std::uint32_t i=n.u32(k.ecx+0x34u);   // 4DF677: read after 435D60 and the 7D68D8 store
        n.call(0x4390b0u,{2u,0x7c205cu+i*0x10u,0x7c20dcu+i*8u,0},0x98ab70u);
        eax=0;return true;}
    // 433A00 / 4943D0(this = bdArray): each element destroyed (432CF0 on 8-byte elements /
    // ~bdInAddr 524CF0 on 4-byte ones), the storage freed (bdFree), +0 / +8 / +4 = 0.
    case 0x433a00u:case 0x4943d0u:{const std::uint32_t o=k.ecx;
        const bool addr=k.pc==0x4943d0u;
        std::uint32_t e=n.u32(o);
        for(std::uint32_t i=n.u32(o+8u);i;--i,e+=addr?4u:8u)n.call(addr?0x524cf0u:0x432cf0u,{},e);
        eax=n.call(0x523200u,{n.u32(o)});
        n.p32(o,0);n.p32(o+8u,0);n.p32(o+4u,0);return true;}
    // 433940(this, from): bdArray copy: capacity +4 and count +8 copied, storage of capacity * 8
    // bytes (bdAlloc), the elements copied in (433A40); EAX = this.
    case 0x433940u:{const std::uint32_t o=k.ecx,from=k.args[0];
        n.p32(o+4u,n.u32(from+4u));n.p32(o+8u,n.u32(from+8u));
        const std::uint32_t b=n.call(0x5231d0u,{n.u32(from+4u)*8u});
        n.call(0x433a40u,{b,n.u32(from),n.u32(from+8u)},o);
        n.p32(o,b);eax=o;return true;}
    // 458650 / 4586A0(at, from): placement copy constructors: when at is not null, the string
    // (523CF0) / address (524D00) at is constructed from a1.
    case 0x458650u:case 0x4586a0u:
        eax=k.args[0]?n.call(k.pc==0x458650u?0x523cf0u:0x524d00u,{k.args[1]},k.args[0]):0u;return true;
    // 48D820(this, id): AL = one of the [this +4D0] members (+4B0..) has the id (564C90) a0.
    case 0x48d820u:{const std::uint32_t o=k.ecx;
        std::uint32_t r=n.u32(o+0x4d0u);   // AL set, the other EAX bits from the last test
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(o+0x4d0u));++i){
            const std::uint32_t id=n.call(0x564c90u,{},n.u32(o+0x4b0u+i*4u));
            if(id==k.args[0]){eax=(id&0xffffff00u)|1u;return true;}
            r=n.u32(o+0x4d0u);}
        eax=r&0xffffff00u;return true;}
    // 4540A0(name, a1): the session 98A650 left (435D60); 830C40 / 830C38 = 1; the name copied
    // to 830C10 and 830C20; the request 98AB00 started (438AF0(name, a1)).
    case 0x4540a0u:{const std::uint32_t s=k.args[0];
        n.call(0x435d60u,{},0x98a650u);
        n.p8(0x830c40u,1u);n.p8(0x830c38u,1u);
        for(const std::uint32_t d:{0x830c10u,0x830c20u})
            for(std::uint32_t i=0;;++i){const std::uint8_t ch=n.u8(s+i);n.p8(d+i,ch);if(!ch)break;}
        eax=n.call(0x438af0u,{s,k.args[1]},0x98ab00u);return true;}
    // 4339A0(this, index): &element (8 bytes), the index checked (line 0x68).
    case 0x4339a0u:{const std::uint32_t o=k.ecx,i=k.args[0];
        OR2_NET_INDEX_CHECK(o,i,0x627dc0u);
        eax=n.u32(o)+i*8u;return true;}
    // 491F80(a0, a1, .., out): the LAN game (0x30-byte entries 989330, [98A5F0] of them) whose
    // +10 / +14 words are a0 / a1, to *a4 (else 0).
    case 0x491f80u:{const std::uint32_t cnt=n.u32(0x98a5f0u);
        std::uint32_t e=0x989340u;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(cnt);++i,e+=0x30u)
            if(n.u32(e)==k.args[0]&&n.u32(e+4u)==k.args[1]){eax=e-0x10u;n.p32(k.args[4],eax);return true;}
        n.p32(k.args[4],0);eax=cnt&&std::int32_t(cnt)>0?e:k.eax;return true;}   // not found: EAX the entry past the last (none: unchanged)
    // 4378C0(this = query, slot): the stats slot 65F0F0 + a0 * 0x40: empty (both words 0) -> AL 0;
    // else state +34 = 1, the +24 reference released, +18 / +1C = the slot's id, +38 = 0, the
    // event set (48F8E0 on +4, then 1): AL 1.
    case 0x4378c0u:{const std::uint32_t o=k.ecx,e=0x65f0f0u+k.args[0]*0x40u;
        if(!(n.u32(e)|n.u32(e+4u))){eax=0;return true;}
        n.p32(o+0x34u,1u);
        if(const std::uint32_t r=n.u32(o+0x24u)){n.call(0x525f80u,{},r);n.p32(o+0x24u,0);}
        n.p32(o+0x18u,n.u32(e));n.p32(o+0x1cu,n.u32(e+4u));n.p32(o+0x38u,0);
        n.call(0x48f8e0u,{},o+4u);n.p32(o+4u,1u);
        eax=1u;return true;}
    // 435CF0(this): destructor: the +C member (vtable 627C78, 527770), then the counted reference +0 released.
    case 0x435cf0u:{const std::uint32_t o=k.ecx;
        n.p32(o+0xcu,0x627c78u);n.call(0x527770u,{},o+0xcu);
        if(const std::uint32_t r=n.u32(o)){
            n.p32(r+4u,n.u32(r+4u)-1u);
            if(!n.u32(r+4u)){if(const std::uint32_t q=n.u32(o))n.call(n.u32(n.u32(q)),{1u},q);n.p32(o,0);}}
        eax=0;return true;}
    // 4E3460(this): in a session ([7D68AC]), the elapsed frames (43FA00) summed in +4488; past 30
    // the LAN game list 830D48 refreshed (492520(0, 1), 4920E0(1)) and +38 = the session's
    // 454800(835900, 835770, 4, 0), the sum reset; without a session +38 = 0.
    case 0x4e3460u:{const std::uint32_t o=k.ecx;
        if(!n.u32(0x7d68acu)){n.p32(o+0x38u,0);eax=0;return true;}
        const std::uint32_t t=n.u32(o+0x4488u)+n.call(0x43fa00u,{});
        n.p32(o+0x4488u,t);eax=t;
        if(std::int32_t(t)<=0x1e)return true;
        n.call(0x492520u,{0,1u},0x830d48u);
        n.call(0x4920e0u,{1u},0x830d48u);
        eax=n.call(0x454800u,{0x835900u,0x835770u,4u,0},n.u32(0x7d68acu));
        n.p32(o+0x38u,eax);n.p32(o+0x4488u,0);return true;}
    // 433A40 / 458710 / 458790(to, from, count): copy-construct count elements (8-byte 524EA0 /
    // string 523CF0 / address 524D00) from the array a1 into a0.
    case 0x433a40u:case 0x458710u:case 0x458790u:{
        const std::uint32_t size=k.pc==0x433a40u?8u:4u,ctor=k.pc==0x433a40u?0x524ea0u:k.pc==0x458710u?0x523cf0u:0x524d00u;
        for(std::uint32_t i=0;i<k.args[2];++i)
            if(const std::uint32_t at=k.args[0]+i*size)n.call(ctor,{k.args[1]+i*size},at);
        eax=0;return true;}
    // 4C6EF0(this): the +70 timer's slot 8; with a session below state 2 ([7D68AC] +14): 2. Else the
    // screen's slot 0x14(1): 0 -> (nothing pending +34 and the screen [68DC70] not 500) 4F50D0, 0,
    // else 2; 1 -> 2; 2 / 4 -> unless screen 500, 4ED250 / 4ED2A0 on +34; 0.
    case 0x4c6ef0u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x70u)+8u),{},o+0x70u);
        if(const std::uint32_t s=n.u32(0x7d68acu);s&&std::int32_t(n.u32(s+0x14u))<2){eax=2u;return true;}
        const bool screen500=n.u32(0x68dc70u)==0x1f4u;
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 0:if(n.u32(o+0x34u)||screen500){eax=2u;return true;}n.call(0x4f50d0u,{});break;
        case 1:eax=2u;return true;
        case 2:if(!screen500)n.call(0x4ed250u,{},o+0x34u);break;
        case 4:if(!screen500)n.call(0x4ed2a0u,{},o+0x34u);break;
        default:break;}
        eax=0;return true;}
    // 4E0680(this): constructor of the LAN lobby screen (vtable 5CDB60): base 48F480, +34 4ED950,
    // timers +70 / +FC (570AC0), +18C 48C490; +8 = 0x1F, +143C = 0, +1440 = 2, +188 = 0.
    case 0x4e0680u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdb60u);
        n.call(0x4ed950u,{},o+0x34u);n.call(0x570ac0u,{},o+0x70u);n.call(0x570ac0u,{},o+0xfcu);n.call(0x48c490u,{},o+0x18cu);
        n.p32(o+8u,0x1fu);n.p8(o+0x143cu,0);n.p32(o+0x1440u,2u);n.p32(o+0x188u,0);
        eax=o;return true;}
    // 434B10(this = lobby, flag): unless a search is running (+3D8): +16B0 = 0, +16CD = flag, the
    // +3DC result buffer emptied, +16DC = 0; the manager's matchmaking object [98A6FC] +A0 made
    // once (526810 on +8C); the search +3D8 = its 52AEF0(0); without the flag the event set.
    case 0x434b10u:{const std::uint32_t o=k.ecx;
        eax=n.u32(o+0x3d8u);
        if(eax)return true;
        n.p32(o+0x16b0u,0);n.p8(o+0x16cdu,std::uint8_t(k.args[0]));
        if(const std::uint32_t d=n.u32(o+0x3dcu)){n.call(0x523200u,{n.u32(d+4u)});n.p32(d+4u,0);n.p32(d+0xcu,0);n.p32(d+8u,0);}
        n.p32(o+0x16dcu,0);
        std::uint32_t m=n.u32(0x98a6fcu);
        if(!n.u32(m+0xa0u)){eax=n.call(0x526810u,{},n.u32(m+0x8cu));n.p32(n.u32(0x98a6fcu)+0xa0u,eax);m=n.u32(0x98a6fcu);}
        if(!n.u32(o+0x3d8u)){eax=n.call(0x52aef0u,{0},n.u32(m+0xa0u));n.p32(o+0x3d8u,eax);}
        if(!n.u8(o+0x16cdu)){n.call(0x48f8e0u,{},o+4u);n.p32(o+4u,1u);}
        return true;}
    // 454B00(game, keep): online ([7D68BC]): [63AA70] = a0, [7D68D8] = 10, 7D68BE = 0, 7D68D4 = 1,
    // then jmp 437F50 (98AAE0). LAN: the online flag cleared, 98AB00's 438900(659952), the session
    // 98A650 left (435D60), 830C40 / 830C38 = 1; unless a1, the game name 659952 + a0 * 0x10 copied
    // to 830C10 / 830C20 and 98AB00's 438A80(a0).
    case 0x454b00u:
        if(n.u8(0x7d68bcu)){
            n.p32(0x63aa70u,k.args[0]);n.p32(0x7d68d8u,10u);n.p8(0x7d68beu,0);n.p8(0x7d68d4u,1u);
            PcRaceCall f=k;f.ecx=0x98aae0u;eax=n.forward(0x437f50u,f);return true;}
        n.p8(0x7d68bcu,0);
        eax=n.call(0x438900u,{0x659952u},0x98ab00u);
        eax=n.call(0x435d60u,{},0x98a650u);
        n.p8(0x830c40u,1u);n.p8(0x830c38u,1u);
        if(!std::uint8_t(k.args[1])){
            const std::uint32_t s=0x659952u+k.args[0]*0x10u;
            for(const std::uint32_t d:{0x830c10u,0x830c20u})
                for(std::uint32_t i=0;;++i){const std::uint8_t ch=n.u8(s+i);n.p8(d+i,ch);if(!ch)break;}
            eax=n.call(0x438a80u,{k.args[0]},0x98ab00u);}
        return true;
    // 4DFAF0(this): constructor of the LAN join screen (vtable 5CDB44): base 48F480, +38 4ED950,
    // +74 468E40, +780 48C490, timers +1A30 / +1ABC; +1B61..+1B63 / +34 = 0, +8 = 0x1E, +1B64 = 2.
    case 0x4dfaf0u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdb44u);
        n.call(0x4ed950u,{},o+0x38u);n.call(0x468e40u,{},o+0x74u);n.call(0x48c490u,{},o+0x780u);
        n.call(0x570ac0u,{},o+0x1a30u);n.call(0x570ac0u,{},o+0x1abcu);
        n.p8(o+0x1b63u,0);n.p32(o+0x34u,0);n.p8(o+0x1b61u,0);n.p8(o+0x1b62u,0);n.p32(o+8u,0x1eu);n.p32(o+0x1b64u,2u);
        eax=o;return true;}
    // 4DFC30(this): join the game typed in (name +1B48, host +1B58): online ([84B21C]) the request
    // kind 6 / 7 / 8 by [63AA6C] and 4540A0(name, host); on LAN with a name of 6+ and a host of 4+
    // characters, the session 98A650 left, [7D68D8] = 5 and 98AB70's 4390B0(1, name, host, 0).
    case 0x4dfc30u:{const std::uint32_t o=k.ecx,name=o+0x1b48u,host=o+0x1b58u;
        if(n.u8(0x84b21cu)){
            const std::uint32_t v=n.u32(0x63aa6cu);
            if(v<3u)n.p32(0x7d68d8u,6u+v);
            n.call(0x4540a0u,{name,host});eax=0;return true;}
        const auto len=[&](std::uint32_t s){std::uint32_t i=0;while(n.u8(s+i))++i;return i;};
        if(len(name)>=6u&&len(host)>=4u){
            n.call(0x435d60u,{},0x98a650u);
            n.p32(0x7d68d8u,5u);
            n.call(0x4390b0u,{1u,name,host,0},0x98ab70u);}
        eax=0;return true;}
    // 4DE860(this): the LAN leave sequence (+34 the step), after the +38 timer's slot 8 (its result
    // R): 0 -> step 1 when R is 1; 1 -> the frontend owner's 444B20(0, 1, 0), 454220(1), [7D68D8] =
    // 0x14, the session [7D68AC] (when +5 is set) its slot 4(0), the music reset (4409C0, 440A10(8,
    // 0x18)) when +12E8, then the next step; 2 -> wait (2) while neither 830C00 nor the owner's 441260.
    case 0x4de860u:{const std::uint32_t o=k.ecx;
        const std::uint32_t r=n.call(n.u32(n.u32(o+0x38u)+8u),{},o+0x38u);
        switch(n.u32(o+0x34u)){
        case 0:if(r==1u)n.p32(o+0x34u,1u);eax=0;return true;
        case 1:{
            n.call(0x444b20u,{0,1u,0},n.call(0x4035f0u,{}));
            n.call(0x454220u,{1u});
            n.p32(0x7d68d8u,0x14u);
            if(const std::uint32_t s=n.u32(0x7d68acu);s&&n.u8(s+5u))n.call(n.u32(n.u32(s)+4u),{0},s);
            if(n.u8(o+0x12e8u)){n.call(0x4409c0u,{});n.call(0x440a10u,{8u,0x18u});n.p8(o+0x12e8u,0);}
            break;}
        case 2:
            if(!n.u8(0x830c00u)&&!(n.call(0x441260u,{},n.call(0x4035f0u,{}))&0xffu)){n.p32(o+0x34u,n.u32(o+0x34u)+1u);eax=2u;return true;}
            break;
        default:eax=0;return true;}
        n.p32(o+0x34u,n.u32(o+0x34u)+1u);eax=0;return true;}
    // 4EB5E0(this): the "connecting" dialog: 48D6D0, +1C05 = 1, the text 0x279 formatted (5802DD,
    // format 626468) and shown in the +960 window (slot 4, 48D0C0 with text 0x26A and the colours
    // 6A036C.., 48CBC0(text 0x210), 48CEF0(1, 0)); when the session 659930 is in state 1, 440930. AL = 1.
    case 0x4eb5e0u:{const std::uint32_t o=k.ecx,w=o+0x960u;FrameGuardN f(n,0x100);
        n.call(0x48d6d0u,{},o);
        n.p8(o+0x1c05u,1u);
        n.call(0x5802ddu,{f.at,0x626468u,n.call(0x465eb0u,{0x279u})});
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x26au}),f.at,1u,n.u32(0x6a036cu),n.u32(0x6a0370u),n.u32(0x6a0374u),n.u32(0x6a0378u),0x11u,0},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},w);
        n.call(0x48cef0u,{1u,0},w);
        eax=n.call(0x56ee70u,{},0x659930u);
        if(eax==1u)eax=n.call(0x440930u,{});
        eax=(eax&0xffffff00u)|1u;return true;}
    // 49C780: the network race start: the course record 7F9460 (55A930) -> 46C2D0(44C090()); 49FA60,
    // 44C0D0, 4EFB50(0); the start time 43F900(0x78, or 0xB4 for kinds 3 / 4 [780258]) and 8367BC
    // 300 / 360; 401050; 8367C0.. (11 words) cleared, 836718 / 8367A8 = 5, 83679C / 8369AC / 8369B0 /
    // 836798 = 0; 440110(1, 0x1C).
    case 0x49c780u:{
        if(n.call(0x55a930u,{},0x7f9460u))n.call(0x46c2d0u,{n.call(0x44c090u,{})&0xffu});
        n.call(0x49fa60u,{});n.call(0x49a650u,{});n.call(0x44c0d0u,{});n.call(0x49a650u,{});
        n.call(0x4efb50u,{0});
        const std::uint32_t kind=n.u32(0x780258u);
        const bool longer=kind==3u||kind==4u;
        n.call(0x43f900u,{longer?0xb4u:0x78u});
        n.p16(0x8367bcu,longer?0x168u:0x12cu);
        n.call(0x401050u,{});
        for(std::uint32_t i=0;i<0xbu;++i)n.p32(0x8367c0u+i*4u,0);
        n.p32(0x836718u,5u);n.p32(0x83679cu,0);n.p32(0x8369acu,0);n.p32(0x8369b0u,0);n.p32(0x836798u,0);n.p32(0x8367a8u,5u);
        eax=n.call(0x440110u,{1u,0x1cu});return true;}
    // 4C58B0(this): the menu list +34 set up (51B7B0(5C95E8, 0, 10), +14C = 0) with entries hidden by
    // the frontend mode ([owner 535EF0] +208 bits 5..7: below 3 the entry of that number; 4 -> entry
    // 3; 6 -> entry 4; 7 -> none) through 51BDB0, then the record manager reset (4940D0). AL = 1.
    case 0x4c58b0u:{const std::uint32_t o=k.ecx,list=o+0x34u;
        n.p8(o+0x14cu,0);
        n.call(0x51b7b0u,{0x5c95e8u,0,0xau},list);
        const auto mode=[&]{return n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u);};
        if((mode()&0xe0u)<0xe0u){
            if((mode()&0xe0u)<0x60u)n.call(0x51bdb0u,{(mode()>>5)&7u},list);
            else{
                if((mode()&0xe0u)==0x80u)n.call(0x51bdb0u,{3u},list);
                if((mode()&0xe0u)==0xc0u)n.call(0x51bdb0u,{4u},list);}}
        eax=n.call(0x4940d0u,{},0x65f0c0u);
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4C5450(this): the menu list +34 (51B7B0(5C9530, 0, 10)) after the mode bits 5..7 of [owner
    // 535EF0] +208 are cleared (+14C / +150 = 0); entry (bits 2..4) hidden through 51BDB0 below 5;
    // the owner's 442F20(1, 1), +51C 447000(1, 0) and the button bar 440EA0(4, 0x295, 0x8000,
    // 0x297, 0x4000, 0x29A, 8, 0x296). AL = 1.
    case 0x4c5450u:{const std::uint32_t o=k.ecx,list=o+0x34u;
        const auto settings=[&]{return n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u;};
        n.p8(o+0x14cu,0);n.p32(o+0x150u,0);
        {const std::uint32_t p=settings();n.p32(p,n.u32(p)&0xffffff1fu);}
        n.call(0x51b7b0u,{0x5c9530u,0,0xau},list);
        if(std::uint8_t(n.u32(settings())&0x1cu)<0x14u)n.call(0x51bdb0u,{(n.u32(settings())>>2)&7u},list);
        n.call(0x442f20u,{1u,1u},n.call(0x4035f0u,{}));
        n.call(0x447000u,{1u,0},n.call(0x4035f0u,{})+0x51cu);
        eax=n.call(0x440ea0u,{4u,0x295u,0x8000u,0x297u,0x4000u,0x29au,8u,0x296u},n.call(0x4035f0u,{}));
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4E5C70(this): the LAN game name field +1CEC: text 0x33E (strncpy 256), " " (strncat 626C64.. 1),
    // then the LAN game list's name 830D48 (563B10) up to 254 characters; shown in the +34 window
    // (slot 4, 48D0C0(text 0x39E, name, 0, colours 69AF88..), 48CB00(69AF8C, 69AF90, 0.15)); +4 =
    // 0x21, [84B344] = 0, +12E4 = 0. AL = 1.
    case 0x4e5c70u:{const std::uint32_t o=k.ecx,d=o+0x1cecu,w=o+0x34u;
        n.p8(o+0x12e4u,0);
        n.call(0x581780u,{d,n.call(0x465eb0u,{0x33eu}),0x100u});
        n.call(0x582550u,{d,0x62646cu,1u});
        std::uint32_t len=0;while(n.u8(d+len))++len;
        const std::uint32_t room=0xfeu-len;
        n.call(0x582550u,{d,n.call(0x563b10u,{},0x830d48u),room});
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x39eu}),d,0,n.u32(0x69af88u),n.u32(0x69af90u),n.u32(0x69af94u),n.u32(0x69af98u),9u,0},w);
        eax=n.call(0x48cb00u,{n.u32(0x69af8cu),n.u32(0x69af90u),0x3e19999au},w);
        n.p32(o+4u,0x21u);n.p32(0x84b344u,0);
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4EB310 / 4EBA10(this): network message dialogs like 4EB5E0: 4EB310 text 0x276 then the
    // suffix 5CEC74 appended (+1C10 = 0 first); 4EBA10 text 0x274 when the request 98AB00 failed
    // with 0x3C, else 0x275 (colours 69FCB4.. / 6A10DC..).
    case 0x4eb310u:case 0x4eba10u:{const std::uint32_t o=k.ecx,w=o+0x960u;FrameGuardN f(n,0x100);
        const bool a=k.pc==0x4eb310u;
        if(a)n.p8(o+0x1c10u,0);
        n.call(0x48d6d0u,{},o);
        const std::uint32_t text=a?0x276u:n.u32(0x98ab08u)==0x3cu?0x274u:0x275u;
        n.call(0x5802ddu,{f.at,0x626468u,n.call(0x465eb0u,{text})});
        if(a)n.call(0x5802ddu,{f.at,f.at,0x5cec74u});
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.p8(o+0x1c05u,1u);
        const std::uint32_t c=a?0x69fcb4u:0x6a10dcu;
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x26au}),f.at,1u,n.u32(c),n.u32(c+4u),n.u32(c+8u),n.u32(c+0xcu),0x11u,0},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},w);
        n.call(0x48cef0u,{1u,0},w);
        eax=n.call(0x56ee70u,{},0x659930u);
        if(eax==1u)eax=n.call(0x440930u,{});
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4D1AA0(this, rank, time): the record upload: the record manager reset (4940D0), a record of
    // the session 659930's kind (48F990(mode bits 5..7, 0)) added (493C10(1, kind, 0, setting bits
    // 0..1, +EC, +514)); by the board +26639 (0 / 5 / 4 / 6 -> kind 1 / 4 / 2 / 3) its entry
    // 493DE0(record, kind, a0 + 1, a1); +273C4 = 1, [7D68D8] = 0x1C, the upload started (493E50).
    case 0x4d1aa0u:{const std::uint32_t o=k.ecx;
        n.call(0x4940d0u,{},0x65f0c0u);
        const std::uint32_t ec=n.u32(o+0xecu);
        const std::uint32_t b1=n.call(0x535ef0u,{},n.call(0x4035f0u,{}));
        const std::uint32_t b2=n.call(0x535ef0u,{},n.call(0x4035f0u,{}));
        const std::uint32_t r=n.call(0x48f990u,{(n.u32(b2+0x208u)>>5)&7u,0},0x659930u);
        const std::uint32_t q=n.call(0x493c10u,{1u,r,0,n.u32(b1+0x208u)&3u,ec,n.u8(o+0x514u)},0x65f0c0u);
        std::uint32_t kind=0;
        switch(n.u8(o+0x26639u)){case 0:kind=1u;break;case 5:kind=4u;break;case 4:kind=2u;break;case 6:kind=3u;break;default:break;}
        if(kind)n.call(0x493de0u,{q,kind,k.args[0]+1u,k.args[1]},0x65f0c0u);
        n.p8(o+0x273c4u,1u);n.p32(0x7d68d8u,0x1cu);
        eax=n.call(0x493e50u,{},0x65f0c0u);return true;}
    // 438990(EAX = request, code): the lookup request finished: the +30 reference and the +2C
    // counted object released, +28 / +60 / +1C = 0, the manager's [98A6FC] +94 object deleted and
    // +90 cleared; the event set to 3 unless the session 659930 is up (4164F0), else 2 with the
    // error +8: 0x2D for code 0x2CC, 3 when the service 836130 is in state 2 / 3, else 0x26.
    case 0x438990u:{const std::uint32_t o=k.eax;
        if(const std::uint32_t r=n.u32(o+0x30u)){n.call(0x525f80u,{},r);n.p32(o+0x30u,0);}
        n.p8(o+0x28u,0);n.p32(o+0x60u,0);n.p32(o+0x1cu,0);
        if(const std::uint32_t r=n.u32(o+0x2cu)){
            n.p32(r+4u,n.u32(r+4u)-1u);
            if(!n.u32(r+4u))if(const std::uint32_t q=n.u32(o+0x2cu))n.call(n.u32(n.u32(q)),{1u},q);
            n.p32(o+0x2cu,0);}
        if(std::uint32_t m=n.u32(0x98a6fcu)){
            if(const std::uint32_t q=n.u32(m+0x94u)){n.call(n.u32(n.u32(q)),{1u},q);n.p32(n.u32(0x98a6fcu)+0x94u,0);m=n.u32(0x98a6fcu);}
            if(n.u32(m+0x90u))n.p32(m+0x90u,0);}
        // 4164F0 writes AL only; the error helper preserves the manager word in EAX.
        const std::uint32_t manager_eax=n.u32(0x98a6fcu);
        const bool up=n.call(0x4164f0u,{},0x659930u)&0xffu;
        eax=(manager_eax&~0xffu)|(up?1u:0u);
        n.call(0x48f8e0u,{},o+4u);
        if(!up){n.p32(o+4u,3u);return true;}
        n.p32(o+4u,2u);
        const bool service_state2=k.args[0]!=0x2ccu&&n.u32(0x836130u)==2u;
        n.p32(o+8u,k.args[0]==0x2ccu?0x2du:service_state2&&n.u32(0x836134u)==3u?3u:0x26u);
        if(k.args[0]!=0x2ccu&&service_state2)eax=3u;
        return true;}
    // 437110(this = request, state, a1..a5): the request set up: state +14, the +28 / +24 / +2C
    // references released, +364 / +38 / +3C / +368 / +36C = a1..a5; in state 4 the ids of the LAN
    // games a4 - 1 .. a4 + a5 - 2 (0x30-byte entries 989330, below [98A5F0]) copied to +40.. (8
    // bytes each, the first from 98AB20 when a4 is 1, which then counts one less), +360 = how many.
    case 0x437110u:{const std::uint32_t o=k.ecx;
        n.p32(o+0x14u,k.args[0]);
        for(const std::uint32_t at:{0x28u,0x24u,0x2cu})if(const std::uint32_t r=n.u32(o+at)){n.call(0x525f80u,{},r);n.p32(o+at,0);}
        n.p32(o+0x364u,k.args[1]);n.p32(o+0x38u,k.args[2]);n.p32(o+0x3cu,k.args[3]);n.p32(o+0x368u,k.args[4]);n.p32(o+0x36cu,k.args[5]);
        if(n.u32(o+0x14u)==4u){
            std::uint32_t cnt=0;
            if(k.args[4]==1u){n.p32(o+0x40u,n.u32(0x98ab20u));n.p32(o+0x44u,n.u32(0x98ab24u));n.p32(o+0x36cu,n.u32(o+0x36cu)-1u);cnt=1;}
            for(std::int32_t i=std::int32_t(n.u32(o+0x368u))-1;i<std::int32_t(n.u32(o+0x368u)+n.u32(o+0x36cu))-1;++i)
                if(i<std::int32_t(n.u32(0x98a5f0u))){
                    const std::uint32_t e=0x989340u+std::uint32_t(i)*0x30u,d=o+0x40u+cnt*8u;
                    n.p32(d,n.u32(e));n.p32(d+4u,n.u32(e+4u));++cnt;}
            n.p32(o+0x360u,cnt);}
        n.p32(o+0x38cu,0);eax=0;return true;}
    // 492410(id lo, id hi, .., .., out game, out player): the player whose id (+18 / +1C) is a0 / a1:
    // in the hosted LAN session (98A650, live +5) through its games (+18.., [+14]; state not 0 / 7,
    // not the own game +58) and their players (0x88-byte, +20..), then the session player list
    // 7DCBE0 ([7DD130]): *a4 = the game (0 for the list), *a5 = the player; none: both 0.
    case 0x492410u:{const std::uint32_t game=k.args[4],player=k.args[5];
        const std::uint32_t s=n.u32(0x7d68acu);
        if(s==0x98a650u&&n.u8(s+5u)){
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(n.u32(0x7d68acu)+0x14u));++i){
                const std::uint32_t g=n.u32(s+0x18u+i*4u);n.p32(game,g);
                const std::uint32_t st=n.u32(g+8u);
                if(!st||st==7u||g==n.u32(n.u32(0x7d68acu)+0x58u))continue;
                for(std::uint32_t j=0;std::int32_t(j)<std::int32_t(n.u32(n.u32(game)+0x18u));++j){
                    const std::uint32_t e=n.u32(game)+0x20u+j*0x88u;n.p32(player,e);
                    if(n.u32(e+0x18u)==k.args[0]&&n.u32(e+0x1cu)==k.args[1]){eax=0;return true;}}}
            for(std::uint32_t c=0;std::int32_t(c)<std::int32_t(n.u32(0x7dd130u));++c){
                const std::uint32_t e=0x7dcbe0u+c*0x88u;n.p32(player,e);
                if(n.u32(e+0x18u)==k.args[0]&&n.u32(e+0x1cu)==k.args[1]){n.p32(game,0);eax=0;return true;}}}
        n.p32(game,0);n.p32(player,0);eax=0;return true;}
    // 4CE230(this): the empty records uploaded (the rankings reset): the record manager reset, then
    // 6 records (board +EC 0: 48F990 kind, 493C10(1, kind, index, setting bits, -1, 0)) or 15
    // (493C10(1, kind, 0, setting bits, index, 0)), each 493DE0(record, 0, -1, -1); +27140 = 1,
    // [7D68D8] = 0x1C, jmp 493E50.
    case 0x4ce230u:{const std::uint32_t o=k.ecx;
        n.call(0x4940d0u,{},0x65f0c0u);
        const bool first=n.u32(o+0xecu)==0;
        const auto settings=[&]{return n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u);};
        for(std::uint32_t i=0;i<(first?6u:0xfu);++i){
            const std::uint32_t m=(settings()>>5)&7u,b=settings()&3u;
            const std::uint32_t r=n.call(0x48f990u,{m,0},0x659930u);
            const std::uint32_t q=first?n.call(0x493c10u,{1u,r,i,b,0xffffffffu,0},0x65f0c0u):n.call(0x493c10u,{1u,r,0,b,i,0},0x65f0c0u);
            n.call(0x493de0u,{q,0,0xffffffffu,0xffffffffu},0x65f0c0u);}
        n.p8(o+0x27140u,1u);n.p32(0x7d68d8u,0x1cu);
        PcRaceCall f=k;f.ecx=0x65f0c0u;eax=n.forward(0x493e50u,f);return true;}
    // 4CA5E0(this): the rankings list +33C filled with [+27F90] rows (51E140(kind, i, 0, 0, 0, 0, 1,
    // i, 0, 1, kind 1, count); kind 6 for the mode-1 boards above 1, else 1; for the board 5 of kind 6
    // the record manager entries 65F0C0 + i * 0x40 numbered from +34 + 1), shown (51F280(0, 0, 1));
    // above board 1 the title 0x343 with [672E00] (48EE80 into +264FC) and, once ([672DF8]), the
    // cursor +34 = [65F0C0] - 1 when [65F0D4] is set, else 0.
    case 0x4ca5e0u:{const std::uint32_t o=k.ecx,list=o+0x33cu;
        std::uint32_t kind=1u;
        if(std::uint8_t(n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u)&0xe0u)==0x20u){
            const std::uint32_t b=n.u32(o+0xecu);if(b&&b!=1u)kind=6u;}
        const std::uint32_t flag=(o&0xffffff00u)|(kind==1u?1u:0u);   // a byte set over the stack slot holding ECX
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(o+0x27f90u));++i){
            if(kind==6u&&n.u8(o+0x26459u)==5u)n.p32(0x65f0c0u+i*0x40u,n.u32(o+0x34u)+i+1u);
            n.call(0x51e140u,{kind,i,0,0,0,0,1u,i,0,1u,flag,n.u32(o+0x27f90u)},list);}
        n.call(0x51f280u,{0,0,1u},list);
        if(std::int32_t(n.u32(o+0xecu))>1){
            n.call(0x48ee80u,{o+0x264fcu,n.call(0x465eb0u,{0x343u}),n.u32(0x672e00u)});
            if(n.u8(0x672df8u)){
                n.p8(0x672df8u,0);
                n.p32(o+0x34u,n.u32(0x65f0d4u)!=0xffffffffu?n.u32(0x65f0c0u)-1u:0u);}}
        eax=0;return true;}
    // 4D9230(this, rank, time, extra): the record upload of the rankings screen: kind from the mode
    // bits (1..3, or 4 below board 6: the board +EC as index; 4 from board 6: board - 6 as the
    // second index); 493C10([84B0F6] == 0, 48F990(mode, [84B0F6] != 0), index, a0, index 2, +334),
    // the board entry 493DE0 as 4D1AA0 (a1 + 1, a2); +271E4 = 1, [7D68D8] = 0x1C, 493E50.
    case 0x4d9230u:{const std::uint32_t o=k.ecx;
        n.call(0x4940d0u,{},0x65f0c0u);
        const std::uint32_t b=n.u32(o+0xecu);
        std::uint32_t idx=0xffffffffu,idx2=0xffffffffu;
        const auto settings=[&]{return n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u);};
        const std::uint32_t m=(settings()>>5)&7u;
        if(m>=1u&&m<=3u)idx=b;
        else if(m==4u){if(std::int32_t(b)>=6)idx2=b-6u;else idx=b;}
        const std::uint32_t m2=(settings()>>5)&7u;
        const std::uint32_t r=n.call(0x48f990u,{m2,n.u8(0x84b0f6u)?1u:0u},0x659930u);
        const std::uint32_t q=n.call(0x493c10u,{(r&0xffffff00u)|(n.u8(0x84b0f6u)?0u:1u),r,idx,k.args[0],idx2,n.u8(o+0x334u)},0x65f0c0u);
        std::uint32_t kind=0;
        switch(n.u8(o+0x26459u)){case 0:kind=1u;break;case 5:kind=4u;break;case 4:kind=2u;break;case 6:kind=3u;break;default:break;}
        if(kind)n.call(0x493de0u,{q,kind,k.args[1]+1u,k.args[2]},0x65f0c0u);
        n.p8(o+0x271e4u,1u);n.p32(0x7d68d8u,0x1cu);
        eax=n.call(0x493e50u,{},0x65f0c0u);return true;}
    // 4EBE60(this): the network lobby screen tick: 48D600, then its slot 0x14(1) (busy -> 0); with the
    // session 659930 in state 2 the owner's 441300 for 0x16 / 0x1E / 0x1D / 0x1F and, in owner state 2
    // (+218), the LAN session closed: 453C40 on [7D68B0] (live sessions +5 only) and [7D68AC],
    // 830BEC's 490530(0), the session's 454200 and slot 0x18; unless 454240 the screen's 4EB6A0 -> 3.
    // Otherwise 2.
    case 0x4ebe60u:{const std::uint32_t o=k.ecx;
        n.call(0x48d600u,{},o);
        if(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){eax=0;return true;}
        if(n.call(0x56ee70u,{},0x659930u)!=2u){eax=2u;return true;}
        for(const std::uint32_t id:{0x16u,0x1eu,0x1du,0x1fu})n.call(0x441300u,{id},n.call(0x4035f0u,{}));
        if(n.u32(n.call(0x4035f0u,{})+0x218u)!=2u){eax=2u;return true;}
        if(const std::uint32_t s=n.u32(0x7d68acu)){
            if(n.u8(s+5u)&&n.u32(0x7d68b0u)){n.call(0x453c40u,{},n.u32(0x7d68b0u));n.call(0x453c40u,{},n.u32(0x7d68acu));}
            else n.call(0x453c40u,{},s);
            n.call(0x490530u,{0},0x830becu);
            n.call(0x454200u,{},n.u32(0x7d68acu));
            {const std::uint32_t t=n.u32(0x7d68acu);n.call(n.u32(n.u32(t)+0x18u),{},t);}}
        if(n.call(0x454240u,{})&0xffu){eax=2u;return true;}
        n.call(0x4eb6a0u,{},o);eax=3u;return true;}
    // 4E7BF0(this): the LAN slot picker (+34 = 0..29): slot 0x14(1) gives the input: 0 -> 48B130(+34),
    // the owner's 440DF0(3), the mode bits 6..7 of [owner 535EF0] +208 set to 1 (bit 5): 5; 1 -> 2;
    // 2 / 4 -> previous / next slot (wrapping); else 0.
    case 0x4e7bf0u:{const std::uint32_t o=k.ecx;
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 0:{
            n.call(0x48b130u,{n.u8(o+0x34u)});
            n.call(0x440df0u,{3u},n.call(0x4035f0u,{}));
            const std::uint32_t p=n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u;
            n.p32(p,(n.u32(p)&0xffffff3fu)|0x20u);
            eax=5u;return true;}
        case 1:eax=2u;return true;
        case 2:{const std::int32_t v=std::int32_t(n.u32(o+0x34u));n.p32(o+0x34u,v>0?std::uint32_t(v-1):0x1du);eax=0;return true;}
        case 4:{const std::int32_t v=std::int32_t(n.u32(o+0x34u));n.p32(o+0x34u,v<0x1d?std::uint32_t(v+1):0u);eax=0;return true;}
        default:eax=0;return true;}}
    // 4E7CA0(this): the 30 slot labels (+38, 0x48C apart) placed at x 75, y = (233 - +34 * 13
    // truncated) + i * 13, the selected one in FF80FFFF, the others FF808080, each drawn (slot 0xC).
    case 0x4e7ca0u:{const std::uint32_t o=k.ecx;
        const float top=float(std::int32_t(n.f32(0x69cdd4u)-float(std::int32_t(n.u32(o+0x34u)))*n.f32(0x69cdd0u)));
        std::uint32_t p=o+0x38u;
        for(std::uint32_t i=0;i<0x1eu;++i,p+=0x48cu){
            n.call(0x48e530u,{0x42960000u,fbits(float(std::int32_t(i))*n.f32(0x69cdd0u)+top)},p);
            n.call(0x48ef30u,{i==n.u32(o+0x34u)?0xff80ffffu:0xff808080u},p);
            eax=n.call(n.u32(n.u32(p)+0xcu),{},p);}
        return true;}
    // 4AFF00(this): the "waiting for the other players" panel: 48D6D0, +1C05 = 1, +4D0 = 0; the +4D4
    // text (slot 4, box 110 / 140 / 530 / 340 by 48EEE0, at 120 / 180, colour FF3F474A, size 0x13,
    // 5C51B0) over the +960 window (48D0C0 empty, 100 / 120 / 440 / 240, 0x11), +38 48E440, 440930;
    // in race modes 0xD / 0x10 / 0x12 of kind 4 the other players' cars told 4F4CD0(4) (the host's
    // [+5C] alone when the session is not hosting, +7). AL = 1.
    case 0x4aff00u:{const std::uint32_t o=k.ecx,t=o+0x4d4u;
        n.call(0x48d6d0u,{},o);
        n.p8(o+0x1c05u,1u);n.p32(o+0x4d0u,0);
        n.call(n.u32(n.u32(t)+4u),{},t);
        n.call(0x48eee0u,{0x6eu,0x8cu,0x212u,0x154u},t);
        n.call(0x48e530u,{0x42f00000u,0x43340000u},t);
        n.call(0x48ef30u,{0xff3f474au},t);
        n.call(0x48ef40u,{0x13u},t);
        n.call(0x48d0c0u,{0x6255d5u,0x6255d5u,0,0x42c80000u,0x42f00000u,0x43dc0000u,0x43700000u,0x11u,0},o+0x960u);
        n.call(0x48e440u,{},o+0x38u);
        n.call(0x48ee80u,{t,0x5c51b0u});
        n.call(0x440930u,{});
        const std::uint32_t mode=n.u32(0x78026cu);
        if((mode==0xdu||mode==0x10u||mode==0x12u)&&n.u32(0x780258u)==4u){
            const std::uint32_t s=n.u32(0x7d68acu);
            if(n.u8(s+7u)){
                for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(n.u32(0x7d68acu)+0x14u));++i){
                    const std::uint32_t q=n.u32(0x7d68acu);
                    if(n.u32(q+0x18u+i*4u)!=n.u32(q+0x58u))n.call(0x4f4cd0u,{4u},n.u32(q+0x18u+i*4u));}}
            else n.call(0x4f4cd0u,{4u},n.u32(s+0x5cu));}
        eax=1u;return true;}
    // 4D2440(this, toggle): the rankings screen board list: +273C4 = 0, +273C8 emptied; the +38 menu
    // reset (51BC30) and refilled (51B7B0 with the table of the setting bits 0..1 / the +514 flag,
    // a0 1 toggling +514 and [84B0F9]; 51BDB0(+EC)); the +51C list reset (51C600, 51C440(1, 0)),
    // +273C0 / +26639 = 0; online: 4D1AA0(0, 5); else [85B324] = +514, ten empty rows (51E140(7, i,
    // 1, 4, 1, 2, 0, board, i, 0, 0, -1)) shown (51F280(+26639, +273C0, 0)).
    case 0x4d2440u:{const std::uint32_t o=k.ecx,menu=o+0x38u,list=o+0x51cu;
        n.p8(o+0x273c4u,0);
        n.call(0x48ee80u,{o+0x273c8u,0x6255d5u});
        const std::uint32_t board=n.u32(o+0xecu);
        n.call(0x51bc30u,{},menu);
        if(k.args[0]==1u){const std::uint8_t v=n.u8(o+0x514u)==0;n.p8(o+0x514u,v);n.p8(0x84b0f9u,v);}
        const bool bits=n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u)&3u;
        const bool alt=n.u8(o+0x514u);
        n.call(0x51b7b0u,{bits?(alt?0x5cabe0u:0x5caa68u):(alt?0x5ca8a8u:0x5ca6e8u),0,0x1eu},menu);
        n.call(0x51bdb0u,{board},menu);
        n.p32(o+0x273c0u,0);
        n.call(0x51c600u,{},list);
        n.call(0x51c440u,{1u,0},list);
        n.p8(o+0x26639u,0);
        if(n.u8(0x7d68bcu)){eax=n.call(0x4d1aa0u,{0,5u},o);return true;}
        n.p8(0x85b324u,n.u8(o+0x514u)!=0);
        const std::uint32_t b=(board&0xffff0000u)|std::uint16_t(std::int16_t(std::int8_t(n.u8(o+0xecu))));   // movsx bx over the board word
        for(std::uint32_t i=0;i<10u;++i)n.call(0x51e140u,{7u,i,1u,4u,1u,2u,0,b,i,0,0,0xffffffffu},list);
        eax=n.call(0x51f280u,{n.u8(o+0x26639u),n.u8(o+0x273c0u),0},list);return true;}
    // 492520(this, refresh, kind): the LAN game list: refresh -> every LAN game (989330, [98A5F0])
    // into the rows: +4898.. = the game, its id (16 bytes) at +4D48 + i * 0x10, its host player
    // found by 492410 (+4A28.. / +4BB8..). Else the hosted session's games (454800 kind 3 / 4 into
    // +4BB8 / +4A28; no session 0; other kinds the a0 word), +5388 = how many, each one's id copied
    // and its LAN game found (491F80 into +4898..).
    case 0x492520u:{const std::uint32_t o=k.ecx;
        if(std::uint8_t(k.args[0])){
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x98a5f0u));++i){
                const std::uint32_t e=0x989340u+i*0x30u,r=o+0x4bb8u+i*4u,d=o+0x4d48u+i*0x10u;
                n.p32(r-0x320u,e-0x10u);
                for(std::uint32_t w=0;w<16u;w+=4u)n.p32(d+w,n.u32(e+w));
                n.call(0x492410u,{n.u32(e),n.u32(e+4u),n.u32(e+8u),n.u32(e+0xcu),r-0x190u,r},o);}
            eax=0;return true;}
        std::uint32_t cnt;
        const std::uint32_t s=n.u32(0x7d68acu);
        if(!s)cnt=0;
        else if(k.args[1]==0)cnt=n.call(0x454800u,{o+0x4bb8u,o+0x4a28u,3u,0},s);
        else if(k.args[1]==1u)cnt=n.call(0x454800u,{o+0x4bb8u,o+0x4a28u,4u,0},s);
        else cnt=k.args[0];
        n.p32(o+0x5388u,cnt);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(cnt);++i){
            const std::uint32_t r=o+0x4898u+i*4u,src=n.u32(r+0x320u)+0x18u,d=o+0x4d48u+i*0x10u;
            for(std::uint32_t w=0;w<16u;w+=4u)n.p32(d+w,n.u32(src+w));
            n.call(0x491f80u,{n.u32(src),n.u32(src+4u),n.u32(src+8u),n.u32(src+0xcu),r},o);}
        eax=0;return true;}
    // 492280(this, row, refresh, kind): select the LAN game of the row a0 (its id at +4D48 + a0 *
    // 0x10): refresh -> among the hosted session's players (454800 kind 3 / 4), the one with that id:
    // its LAN game found (491F80) and 491E70(game, its connection, the player, its id); else the LAN
    // game list entry with that id copied (0xB8 bytes, from +(index + 1) * 0xB8 to +0).
    case 0x492280u:{const std::uint32_t o=k.ecx,row=o+k.args[0]*0x10u+0x4d48u;
        FrameGuardN f(n,0x84);
        const std::uint32_t out=f.at,players=f.at+4u,links=f.at+0x44u;
        if(std::uint8_t(k.args[1])){
            std::uint32_t cnt;
            const std::uint32_t s=n.u32(0x7d68acu);
            if(!s)cnt=0;
            else if(k.args[2]==0)cnt=n.call(0x454800u,{players,links,3u,0},s);
            else if(k.args[2]==1u)cnt=n.call(0x454800u,{players,links,4u,0},s);
            else cnt=n.u32(out);
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(cnt);++i){
                const std::uint32_t p=n.u32(players+i*4u);
                if(n.u32(p+0x18u)!=n.u32(row)||n.u32(p+0x1cu)!=n.u32(row+4u))continue;
                const std::uint32_t id=p+0x18u;
                n.call(0x491f80u,{n.u32(id),n.u32(id+4u),n.u32(id+8u),n.u32(id+0xcu),out},o);
                eax=n.call(0x491e70u,{n.u32(out),n.u32(links+i*4u),p,n.u32(id),n.u32(id+4u),n.u32(id+8u),n.u32(id+0xcu)},o);
                return true;}
            eax=0;return true;}
        for(std::uint32_t c=0;std::int32_t(c)<std::int32_t(n.u32(0x98a5f0u));++c){
            const std::uint32_t e=0x989340u+c*0x30u;
            if(n.u32(e)==n.u32(row)&&n.u32(e+4u)==n.u32(row+4u)){
                const std::uint32_t from=o+(c+1u)*0xb8u;
                for(std::uint32_t w=0;w<0xb8u;w+=4u)n.p32(o+w,n.u32(from+w));
                break;}}
        eax=0;return true;}
    // 4EB730 / 4EBB70(this): the LAN host / join screens' tick: 48D600, the screen's slot 0x14(1)
    // (busy -> 0); session 659930 in state 2 with the owner in state 2 (+218; 3 stops): the LAN
    // session closed (453C40 on [7D68B0] and [7D68AC], 830BEC 490530(0), 454200, slot 0x18; a live
    // session +5 always runs these), then unless 454240 the screen's 4EB6A0 / 4EBAF0 -> 3. Session
    // state 1 with a live session and no [7D68D2]: both sessions closed (453C40), [7D68D2] = 1, the
    // owner's 444B20(1, 1, 1), 450230(7), 43F8C0(0x22), 4409C0. Otherwise 2.
    // 4EB410 is the same with 4EBAF0, and [7D68D2] = 0 before it when the session was not live.
    case 0x4eb730u:case 0x4ebb70u:case 0x4eb410u:{const std::uint32_t o=k.ecx;
        n.call(0x48d600u,{},o);
        if(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){eax=0;return true;}
        const auto close=[&]{
            n.call(0x453c40u,{},n.u32(0x7d68acu));
            n.call(0x490530u,{0},0x830becu);
            n.call(0x454200u,{},n.u32(0x7d68acu));
            const std::uint32_t t=n.u32(0x7d68acu);n.call(n.u32(n.u32(t)+0x18u),{},t);};
        if(n.call(0x56ee70u,{},0x659930u)==2u){
            if(n.u32(n.call(0x4035f0u,{})+0x218u)==3u||n.u32(n.call(0x4035f0u,{})+0x218u)!=2u){eax=2u;return true;}
            const std::uint32_t s=n.u32(0x7d68acu);
            const bool live=s&&n.u8(s+5u);
            if(live){
                if(const std::uint32_t b=n.u32(0x7d68b0u))n.call(0x453c40u,{},b);
                close();}
            else{
                if(const std::uint32_t b=n.u32(0x7d68b0u))n.call(0x453c40u,{},b);
                if(n.u32(0x7d68acu))close();}
            if(n.call(0x454240u,{})&0xffu){eax=2u;return true;}
            if(k.pc==0x4eb410u&&!live)n.p8(0x7d68d2u,0);
            n.call(k.pc==0x4eb730u?0x4eb6a0u:0x4ebaf0u,{},o);eax=3u;return true;}
        if(n.call(0x56ee70u,{},0x659930u)==1u){
            const std::uint32_t s=n.u32(0x7d68acu);
            if(s&&n.u8(s+5u)&&!n.u8(0x7d68d2u)){
                if(const std::uint32_t b=n.u32(0x7d68b0u))n.call(0x453c40u,{},b);
                if(const std::uint32_t t=n.u32(0x7d68acu))n.call(0x453c40u,{},t);
                n.p8(0x7d68d2u,1u);
                n.call(0x444b20u,{1u,1u,1u},n.call(0x4035f0u,{}));
                n.call(0x450230u,{7u});
                n.call(0x43f8c0u,{0x22u});
                n.call(0x4409c0u,{});}}
        eax=2u;return true;}
    // 4920E0(this, kind): the 100 LAN game rows (0xB8 bytes from +B8: text 6255D5, flags +E1..+EF
    // cleared) refilled: kind 2 -> the LAN games list ([98A5F0]): 491E70(+4A28 - 0x190 [i], +4A28
    // [i], +4A28 + 0x190 [i], the id at +4D48 + i * 0x10); else the hosted session's players (454800
    // kind 3 / 4): each one's LAN game (491F80) and 491E70(game, its link, the player, its id).
    case 0x4920e0u:{const std::uint32_t o=k.ecx,kind=k.args[0];
        FrameGuardN f(n,0x94);
        const std::uint32_t out=f.at+0x10u,players=f.at+0x14u,links=f.at+0x54u;
        std::uint32_t cnt=n.u32(f.at+4u);
        if(const std::uint32_t s=n.u32(0x7d68acu)){
            if(kind==0)cnt=n.call(0x454800u,{players,links,3u,0},s);
            else if(kind==1u)cnt=n.call(0x454800u,{players,links,4u,0},s);}
        else cnt=0;
        for(std::uint32_t i=0;i<0x64u;++i){
            const std::uint32_t row=o+0xb8u+i*0xb8u,flags=o+0xe1u+i*0xb8u;
            n.p32(flags-0x1du,0x6255d5u);
            for(std::uint32_t b=0;b<0xfu;++b)n.p8(flags+b,0);
            if(kind==2u){
                if(std::int32_t(i)>=std::int32_t(n.u32(0x98a5f0u)))break;
                const std::uint32_t e=o+0x4a28u+i*4u,id=o+0x4d48u+i*0x10u;
                eax=n.call(0x491e70u,{n.u32(e-0x190u),n.u32(e),n.u32(e+0x190u),n.u32(id),n.u32(id+4u),n.u32(id+8u),n.u32(id+0xcu)},row);}
            else{
                if(std::int32_t(i)>=std::int32_t(cnt))break;
                const std::uint32_t p=n.u32(players+i*4u),id=p+0x18u;
                n.call(0x491f80u,{n.u32(id),n.u32(id+4u),n.u32(id+8u),n.u32(id+0xcu),out},o);
                eax=n.call(0x491e70u,{n.u32(out),n.u32(links+i*4u),p,n.u32(id),n.u32(id+4u),n.u32(id+8u),n.u32(id+0xcu)},row);}}
        return true;}
    // 4EC2D0(this, line): one line of the LAN game info panel redrawn (4EDAF0(text, x, y, [6A1E80],
    // FF3F474A) with x = [6A1E94] truncated, y = the +1E4 window's 48CAE0 + a per-line offset, _ftol2): 0 -> the
    // +16EC choice (446080) text +34[i] + 0x1A5 at +1494; 1 -> the +1704 name (564C90) at +1520; 2 -> the
    // +171C choice text +B0[i] + 0x1C9 at +15AC; 3 -> the +1734 choice text +12C[i] + 0x1D3 at +1638.
    case 0x4ec2d0u:{const std::uint32_t o=k.ecx;
        const std::uint32_t c0=n.call(0x446080u,{},o+0x16ecu),c1=n.call(0x446080u,{},o+0x171cu),c2=n.call(0x446080u,{},o+0x1734u);
        std::uint32_t off,at;
        switch(k.args[0]){
        case 0:off=0x628138u;at=0x1494u;break;
        case 1:off=0x5cecf8u;at=0x1520u;break;
        case 2:off=0x5ced00u;at=0x15acu;break;
        case 3:off=0x5cecfcu;at=0x1638u;break;
        default:eax=k.args[0];return true;}
        const std::uint32_t y=ftol(X87(ffrom(n.call(0x48cae0u,{},o+0x1e4u)))+X87(n.f32(off)));
        const std::uint32_t x=std::uint32_t(std::int32_t(n.f32(0x6a1e94u)));
        std::uint32_t id;
        switch(k.args[0]){
        case 0:id=n.u32(o+0x34u+c0*4u)+0x1a5u;break;
        case 1:id=n.call(0x564c90u,{},o+0x1704u);break;
        case 2:id=n.u32(o+0xb0u+c1*4u)+0x1c9u;break;
        default:id=n.u32(o+0x12cu+c2*4u)+0x1d3u;break;}
        eax=n.call(0x4edaf0u,{n.call(0x465eb0u,{id}),x,y,n.u32(0x6a1e80u),0xff3f474au},o+at);return true;}
    // 4E3BC0(this): the LAN lobby screen opened: flags / +34 / +3C / +4488 cleared, the hosted session
    // 98A650 by default ([7D68AC]), the LAN game list 830D48 refreshed (492520(0, 1), 4920E0(1)), +38 =
    // the session's 454800(835900, 835770, 4, 0); the three buttons (table 5CDCE0) and the title (80,
    // 132) through 51BF50, the three panels +13E0 (0x9E4 apart) reset (4E3870), the owner's 440F70(1,
    // 0x1E, 7); the +130 window (slot 4, 48D0C0 text 0x39C, 48CBC0 text 0x299, 48CB00(69930C,
    // 699310, 0.15)); +31C8 = 0; the owner's 442F20(0, 0), button bar 440EA0(4, 0x295, -1 x4, 8,
    // 0x296) and +214 = 2. AL = 1.
    case 0x4e3bc0u:{const std::uint32_t o=k.ecx;
        n.p8(o+0x318cu,0);n.p8(o+0x4480u,0);n.p8(o+0x4482u,0);n.p8(o+0x4481u,0);
        n.p32(o+0x34u,0);n.p32(o+0x3cu,0);n.p32(o+0x4488u,0);
        if(!n.u32(0x7d68acu))n.p32(0x7d68acu,0x98a650u);
        n.call(0x492520u,{0,1u},0x830d48u);
        n.call(0x4920e0u,{1u},0x830d48u);
        n.p32(o+0x38u,n.call(0x454800u,{0x835900u,0x835770u,4u,0},n.u32(0x7d68acu)));
        for(std::uint32_t i=0;i<3u;++i){const std::uint32_t t=0x5cdce0u+i*8u;
            n.call(0x51bf50u,{0x2c01bdu,9u,0,n.u32(t),n.u32(t+4u),0xffffffffu},o+0x40u+i*0x3cu);}
        n.call(0x51bf50u,{0x2c0014u,9u,0,0x42a00000u,0x43040000u,0xffffffffu},o+0xf4u);
        for(std::uint32_t i=0;i<3u;++i)n.call(0x4e3870u,{},o+0x13e0u+i*0x9e4u);
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        const std::uint32_t w=o+0x130u;
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x39cu}),0x6255d5u,4u,n.u32(0x699308u),n.u32(0x699310u),n.u32(0x699314u),n.u32(0x699318u),8u,0},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x299u})},w);
        n.call(0x48cb00u,{n.u32(0x69930cu),n.u32(0x699310u),0x3e19999au},w);
        n.p8(o+0x31c8u,0);
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
        const std::uint32_t owner=n.call(0x4035f0u,{});
        n.p32(owner+0x214u,2u);
        eax=(owner&0xffffff00u)|1u;return true;}
    // 4CC170(this, rank, time, extra): the records of the rankings screen uploaded: the record manager
    // reset, the +33C list reset; 6 boards for the modes 1 / 4 (bits 5..7), else 5 (+27F90 / +27F98);
    // for mode-1 menus ([owner] +208 & 0xE0 = 0x20) below board 2 six boards and [69012C] = 5 (list
    // kind 6), from board 2 five boards, [69012C] = 4 (kind 1); others kind 5 / 6 by the count;
    // 51C440(kind, 0). Below board 2 one record per board (493C10([84B0F6] == 0, 48F990(mode,
    // [84B0F6] != 0), i, a0, -1, 0), 493DE0(it, 0, -1, -1)); else 493DE0(board 2 ? 6 : 12, 1, a1 + 1,
    // a2). +271E0 = 1, [7D68D8] = 0x1C, 493E50.
    case 0x4cc170u:{const std::uint32_t o=k.ecx,list=o+0x33cu;
        n.call(0x4940d0u,{},0x65f0c0u);
        n.call(0x51c600u,{},list);
        const auto settings=[&]{return n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u);};
        const auto boards=[&](std::uint32_t v){n.p32(o+0x27f90u,v);n.p32(o+0x27f98u,v);};
        const std::uint32_t m=(settings()>>5)&7u;
        boards(m==1u||m==4u?6u:5u);
        std::uint32_t kind;
        if(std::uint8_t(settings()&0xe0u)==0x20u){
            if(std::int32_t(n.u32(o+0xecu))<2){boards(6u);n.p32(0x69012cu,5u);kind=6u;}
            else{boards(5u);n.p32(0x69012cu,4u);kind=1u;}}
        else kind=n.u32(o+0x27f98u)==5u?5u:6u;
        n.call(0x51c440u,{kind,0},list);
        const std::uint32_t board=n.u32(o+0xecu);
        if(std::int32_t(board)<2){
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(o+0x27f90u));++i){
                const std::uint32_t mode=(settings()>>5)&7u;
                const std::uint32_t r=n.call(0x48f990u,{mode,n.u8(0x84b0f6u)?1u:0u},0x659930u);
                const std::uint32_t q=n.call(0x493c10u,{n.u8(0x84b0f6u)?0u:1u,r,i,k.args[0],0xffffffffu,0},0x65f0c0u);
                n.call(0x493de0u,{q,0,0xffffffffu,0xffffffffu},0x65f0c0u);}}
        else n.call(0x493de0u,{board==2u?6u:0xcu,1u,k.args[1]+1u,k.args[2]},0x65f0c0u);
        n.p8(o+0x271e0u,1u);n.p32(0x7d68d8u,0x1cu);
        eax=n.call(0x493e50u,{},0x65f0c0u);return true;}
    // 4CA400(this, rank, time, extra): 4CC170's variant for the arcade rankings: boards 5, or 6 for
    // mode 4 and for mode 1 below board 2; mode-1 menus set [68FA84] (5 / 4) instead of [69012C];
    // one record per board (493C10(1, 48F990(mode, 0), i, a0, -1, 0)) below board 2, else the
    // board entry of the +26459 kind as 4D9230 (record 6 for board 2, else 12).
    case 0x4ca400u:{const std::uint32_t o=k.ecx,list=o+0x33cu;
        n.call(0x4940d0u,{},0x65f0c0u);
        n.call(0x51c600u,{},list);
        const auto settings=[&]{return n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u);};
        const auto boards=[&](std::uint32_t v){n.p32(o+0x27f90u,v);n.p32(o+0x27f98u,v);};
        const std::uint32_t m=(settings()>>5)&7u;
        boards(m==4u||(m==1u&&std::int32_t(n.u32(o+0xecu))<2)?6u:5u);
        std::uint32_t kind;
        if(std::uint8_t(settings()&0xe0u)==0x20u){
            if(std::int32_t(n.u32(o+0xecu))<2){boards(6u);n.p32(0x68fa84u,5u);kind=6u;}
            else{boards(5u);n.p32(0x68fa84u,4u);kind=1u;}}
        else kind=n.u32(o+0x27f98u)==5u?5u:6u;
        n.call(0x51c440u,{kind,0},list);
        const std::uint32_t board=n.u32(o+0xecu);
        if(std::int32_t(board)<2){
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(o+0x27f90u));++i){
                const std::uint32_t r=n.call(0x48f990u,{(settings()>>5)&7u,0},0x659930u);
                const std::uint32_t q=n.call(0x493c10u,{1u,r,i,k.args[0],0xffffffffu,0},0x65f0c0u);
                n.call(0x493de0u,{q,0,0xffffffffu,0xffffffffu},0x65f0c0u);}}
        else{
            std::uint32_t e=0;
            switch(n.u8(o+0x26459u)){case 0:e=1u;break;case 5:e=4u;break;case 4:e=2u;break;case 6:e=3u;break;default:break;}
            if(e)n.call(0x493de0u,{board==2u?6u:0xcu,e,k.args[1]+1u,k.args[2]},0x65f0c0u);}
        n.p8(o+0x271e0u,1u);n.p32(0x7d68d8u,0x1cu);
        eax=n.call(0x493e50u,{},0x65f0c0u);return true;}
    // 454800(this = LAN session, players, games, flags, compare): the session's players listed: the
    // live games (+18.., [+14]; state not 0 / 7; the own game +58 only with flag 2) and their players
    // (0x88 bytes from +20; those marked +2A only with flag 1), then with flag 4 the session list
    // 7DCBE0 ([7DD130], game 0); at most 6 (16 with flag 4); players[i] / games[i] filled when
    // given; with a compare function (cdecl a(p0, g0, p1, g1), true to swap) bubble-sorted. EAX =
    // the count.
    case 0x454800u:{const std::uint32_t s=k.ecx,players=k.args[0],games=k.args[1],fl=k.args[2],cmp=k.args[3];
        const std::uint32_t lim=(fl&4u)?16u:6u;
        std::uint32_t cnt=0;
        const auto add=[&](std::uint32_t p,std::uint32_t g){
            if((n.u8(p+0x2au)&&!(fl&1u))||std::int32_t(cnt)>=std::int32_t(lim))return;
            if(players)n.p32(players+cnt*4u,p);
            if(games)n.p32(games+cnt*4u,g);
            ++cnt;};
        if(n.u32(0x7d68acu)!=0x988dc8u)
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(s+0x14u));++i){
                const std::uint32_t g=n.u32(s+0x18u+i*4u),st=n.u32(g+8u);
                if(!st||st==7u)continue;
                if(g==n.u32(s+0x58u)&&!(fl&2u))continue;
                for(std::uint32_t j=0;std::int32_t(j)<std::int32_t(n.u32(g+0x18u));++j)add(g+0x20u+j*0x88u,g);}
        if(fl&4u)
            for(std::uint32_t c=0;std::int32_t(c)<std::int32_t(n.u32(0x7dd130u));++c)add(0x7dcbe0u+c*0x88u,0);
        if(cmp){
            bool sorted;
            do{
                sorted=true;
                for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(cnt)-1;++i){
                    const std::uint32_t p0=players+i*4u,g0=games+i*4u;
                    if(!(n.call(cmp,{n.u32(p0),n.u32(g0),n.u32(p0+4u),n.u32(g0+4u)})&0xffu))continue;
                    const std::uint32_t t=n.u32(p0);n.p32(p0,n.u32(p0+4u));n.p32(p0+4u,t);
                    if(games){const std::uint32_t u=n.u32(g0);n.p32(g0,n.u32(g0+4u));n.p32(g0+4u,u);}
                    sorted=false;}
            }while(!sorted);}
        eax=cnt;return true;}
    // 4E44F0(this): the LAN game settings panel opened: +444C = 1, +4444 / +4450 = 0; the +3194 window
    // (slot 4, 48D0C0 text 0x3A0 with colours 699AD0.., 0xB); the +4454 menu set up (4ECFB0(6999D8,
    // the window's 48CA90(1, 0, 0) as a float), items 8 / 9 / 0x10 / 0xA / 0xB / 0xE / 0xF (4ED9B0),
    // 4ED8C0(0xC), 4ED880(17), at the window's 48CAD0 / 48CAE0 + [5B4438] (4ED8A0), lines 0..3 / 5
    // (4ED360)); item 4 too and 6 entries unless a hosted live session whose games all differ from
    // the chosen one (830D58) and [95AD7C] (4 entries); 4F1CE0(count); the window height 48CAC0(max(
    // trunc(4ED810 * [628074]), [5CDB5C])); 4ED8D0, +4450 = the menu's choice.
    case 0x4e44f0u:{const std::uint32_t o=k.ecx,w=o+0x3194u,e=o+0x4454u;
        n.p8(o+0x444cu,1u);n.p8(o+0x4444u,0);n.p32(o+0x4450u,0);
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x3a0u}),0x6255d5u,0,n.u32(0x699ad0u),n.u32(0x699ad4u),n.u32(0x699ad8u),n.u32(0x699adcu),0xbu,0},w);
        const std::uint32_t h=n.call(0x48ca90u,{},w);
        n.call(0x4ecfb0u,{0x6999d8u,fbits(float(std::int32_t(h))),1u,0,0},e);
        for(const std::uint32_t item:{8u,9u,0x10u,0xau,0xbu,0xeu,0xfu})n.call(0x4ed9b0u,{item,0},e);
        n.call(0x4ed8c0u,{0xcu},e);
        n.call(0x4ed880u,{0x41880000u},e);
        const float y=st(X87(ffrom(n.call(0x48cae0u,{},w)))+X87(n.f32(0x5b4438u)));
        const std::uint32_t x=n.call(0x48cad0u,{},w);
        n.call(0x4ed8a0u,{fbits(st(X87(ffrom(x)))),fbits(y)},e);
        for(const std::uint32_t line:{0u,1u,2u,3u,5u})n.call(0x4ed360u,{line},e);
        bool all=false;
        const std::uint32_t s=n.u32(0x7d68acu);
        if(s&&n.u8(s+5u)&&s==0x98a650u&&n.u8(s+7u)){
            all=true;
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(s+0x14u));++i){
                const std::uint32_t g=n.u32(s+0x18u+i*4u);
                if(n.u32(0x830d58u)==n.u32(g+0x38u)&&n.u32(0x830d5cu)==n.u32(g+0x3cu)){all=false;break;}}}
        std::uint32_t entries;
        if(all&&n.u32(0x95ad7cu)){n.p32(o+0x4450u,4u);entries=4u;}
        else{n.call(0x4ed360u,{4u},e);n.p32(o+0x4450u,6u);entries=6u;}
        n.call(0x4f1ce0u,{entries},e);
        const float lim=n.f32(0x5cdb5cu);
        float f=float(std::int32_t(float(std::int32_t(n.call(0x4ed810u,{},e)))*n.f32(0x628074u)));
        if(!(f>lim))f=lim;
        n.call(0x48cac0u,{std::uint32_t(std::int32_t(f))},w);
        n.call(0x4ed8d0u,{},e);
        n.p32(o+0x4450u,n.u32(e));
        eax=0;return true;}
    // 4E6410(this): the LAN lobby info lines: 12 cells (+68C, 0x8C apart) placed at x 320 from y 112
    // (4EDCC0), the settings rows (7: +628 choice text; 2: the name +1FD0; others +59C + i * 0x14
    // choice text, all through 4461D0 / 465EB0; hosts of a live session ([7D68AC] +7) move the
    // choice to (320, y, 0x97) by 446220) written when +D1C (4EDCF0) and drawn (4EDB90), y += 17;
    // rows 0 / 1 / 4 without [owner 535EF0] +4, and row 5, skipped. Then +D1C = 0, the +70 sprite
    // (465250, 465860(0x440066, 0x2E or 0x2D by +1FE1, .., 9, 1, [69BD40], 120, 1, 1, 1, 0), 465970)
    // moved to ([69BD40], |[5C1C60]| + y - 240 as _ftol2), 4659F0; the +110 text at ([69BD40] +
    // [6281C8], that + 240); +590 = 12.
    case 0x4e6410u:{const std::uint32_t o=k.ecx;
        std::uint32_t y=0x70u;
        for(std::uint32_t i=0;i<0xcu;++i){
            const std::uint32_t cell=o+0x68cu+i*0x8cu;
            n.call(0x4edcc0u,{0x140u,y},cell);
            const std::uint32_t t=n.call(0x535ef0u,{},n.call(0x4035f0u,{}));
            if(!n.u32(t+4u)&&(i==0||i==1u||i==4u))continue;
            if(i==5u)continue;
            std::uint32_t text;
            if(i==2u)text=o+0x1fd0u;
            else{
                const std::uint32_t it=i==7u?o+0x628u:o+0x59cu+i*0x14u;
                text=n.call(0x465eb0u,{n.call(0x4461d0u,{},it)});
                const std::uint32_t s=n.u32(0x7d68acu);
                if(s&&n.u8(s+7u))n.call(0x446220u,{0x140u,y,0x97u},it);}
            if(n.u8(o+0xd1cu))n.call(0x4edcf0u,{text},cell);
            n.call(0x4edb90u,{},cell);
            y+=0x11u;}
        const std::uint32_t e=o+0x70u;
        n.p8(o+0xd1cu,0);
        n.call(0x465250u,{},e);
        const std::uint32_t frame=n.u8(o+0x1fe1u)?0x2eu:0x2du;
        n.call(0x465860u,{0x440066u,frame,frame,9u,1u,n.u32(0x69bd40u),0x42f00000u,0x3f800000u,0x3f800000u,0x3f800000u,0},e);
        n.call(0x465970u,{},e);
        double d;{const std::uint64_t b=std::uint64_t(n.u32(0x5c1c60u))|std::uint64_t(n.u32(0x5c1c64u))<<32;std::memcpy(&d,&b,8);}
        const std::uint32_t v=ftol(driving::x87_abs(X87(d))+X87(std::int32_t(y-0xf0u)));
        n.call(0x4653c0u,{n.u32(0x69bd40u),fbits(float(std::int32_t(v))),0,0},e);
        n.call(0x4659f0u,{},e);
        n.call(0x48e530u,{fbits(n.f32(0x69bd40u)+n.f32(0x6281c8u)),fbits(float(std::int32_t(v+0xf0u)))},o+0x110u);
        n.p32(o+0x590u,0xcu);
        eax=0;return true;}
    // 4E5E40(this): the LAN game type picker tick: the +34 window's slot 8, nothing until it is open
    // (48CBB0); a pending answer (+12E4) returns +12E8. The 8 rows (+12EC, 0xA0 apart; table 5CDE90)
    // redrawn at y = [69AF84] + i * 16: the icon (465860(tbl, 0xE, 1, 0, y, 1, 1, 1, 0) unless it is
    // still running, 4652E0) and the frame +500 (sprite 0xC for the selected row [84B344], else
    // 0xB, from 5CDDD0). Input (slot 0x14(1)): 0 -> the message 0x3CD (0x45E above row 1) with the
    // game name 830D48 (5802DD) sent (492690(0xC, it, [69AF9C], 0xD)), 4E5DB0(0x2E); 1 ->
    // 4E5DB0([69AF9C]); 2 / 4 -> previous / next row (0..7, wrapping). EAX 0.
    case 0x4e5e40u:{const std::uint32_t o=k.ecx,w=o+0x34u;
        n.call(n.u32(n.u32(w)+8u),{},w);
        if(!(n.call(0x48cbb0u,{},w)&0xffu)){eax=0;return true;}
        if(n.u8(o+0x12e4u)){eax=n.u32(o+0x12e8u);return true;}
        std::uint32_t p=o+0x12ecu,t=0x5cde94u;
        for(std::uint32_t i=0,y=0;t<0x5cdef4u;++i,t+=0xcu,y+=0x10u,p+=0xa0u){
            const float fy=float(std::int32_t(y))+n.f32(0x69af84u);
            if(n.u32(p+8u)==0xffffffffu||n.call(0x4652e0u,{},p)){
                n.call(0x465250u,{},p);
                n.call(0x465860u,{n.u32(t-4u),n.u32(t),n.u32(t+4u),0xeu,1u,0,fbits(fy),0x3f800000u,0x3f800000u,0x3f800000u,0},p);
                n.call(0x465970u,{},p);}
            const std::uint32_t q=p+0x500u,f=0x5cddd0u+(i==n.u32(0x84b344u)?0xcu:0xbu)*0xcu;
            n.call(0x465250u,{},q);
            n.call(0x465860u,{n.u32(f),n.u32(f+4u),n.u32(f+8u),0xdu,1u,0,fbits(fy),0x3f800000u,0x3f800000u,0x3f800000u,0},q);
            n.call(0x465970u,{},q);}
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 0:{FrameGuardN f(n,0x100);
            const std::uint32_t name=n.call(0x563b10u,{},0x830d48u);
            n.call(0x5802ddu,{f.at,n.call(0x465eb0u,{std::int32_t(n.u32(0x84b344u))>1?0x45eu:0x3cdu}),name});
            n.call(0x492690u,{0xcu,f.at,n.u32(0x69af9cu),0xdu});
            n.call(0x4e5db0u,{0x2eu},o);break;}
        case 1:n.call(0x4e5db0u,{n.u32(0x69af9cu)},o);break;
        case 2:{const std::int32_t v=std::int32_t(n.u32(0x84b344u));n.p32(0x84b344u,v>0?std::uint32_t(v-1):7u);break;}
        case 4:{const std::int32_t v=std::int32_t(n.u32(0x84b344u));n.p32(0x84b344u,v<7?std::uint32_t(v+1):0u);break;}
        default:break;}
        eax=0;return true;}
    // 4E6E60(this): the LAN host settings screen opened: flags +26F0 / +1FE1..+1FE3 = 0; the +D20
    // window (48D0C0 text 0x2A, colours 69BD44.., 8); the +34 menu (4ECFB0(69BCEC, window 48CA90(1,
    // 0, 0)), +47 = 0, at window 48CAD0 / 48CAE0 + [6280C0], 4ED880(17), 4ED8C0(9)) with the 12
    // setting names (texts 0x2F 0x32 0x4D 0x4E 0x54 0x5B 0x62 0x67 0xD1 0xCB 0xD5 0xDB, 4ED160),
    // line 5 (and 0 / 1 / 4 without [owner 535EF0] +4) hidden (4ED360); 4E68B0; the saved game
    // name 84B3A0 (cleared when the session rejects it, 48FEA0) copied to +1FD0 (16); the +110 text
    // (slot 4, style from 48D570 with size 9 / 10, colour FF3F474A and the scales 5CDF38 / 5C1C70,
    // 48F2D0; text 0xE2; at ([69BD3C], 352)); the owner's 440F70(1, 0x1E, 7); +D1C = 1. AL = 1.
    case 0x4e6e60u:{const std::uint32_t o=k.ecx,w=o+0xd20u,m=o+0x34u;
        FrameGuardN f(n,0x438);const std::uint32_t style=f.at;
        n.p8(o+0x26f0u,0);n.p8(o+0x1fe2u,0);n.p8(o+0x1fe1u,0);n.p8(o+0x1fe3u,0);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x2au}),0x6255d5u,0,n.u32(0x69bd44u),n.u32(0x69bd48u),n.u32(0x69bd4cu),n.u32(0x69bd50u),8u,0},w);
        n.call(0x48d570u,{},style);
        n.p32(style+0x42cu,n.u32(0x5cdf38u));
        n.p8(style,0);n.p32(style+0x400u,9u);n.p32(style+0x404u,0xau);n.p32(style+0x420u,0xff3f474au);
        n.p32(style+0x430u,n.u32(0x5c1c70u));
        const std::uint32_t h=n.call(0x48ca90u,{},w);
        n.call(0x4ecfb0u,{0x69bcecu,fbits(float(std::int32_t(h))),1u,0,0},m);
        n.p8(o+0x47u,0);
        const float y=st(X87(ffrom(n.call(0x48cae0u,{},w)))+X87(n.f32(0x6280c0u)));
        const std::uint32_t x=n.call(0x48cad0u,{},w);
        n.call(0x4ed8a0u,{x,fbits(y)},m);
        n.call(0x4ed880u,{0x41880000u},m);
        n.call(0x4ed8c0u,{9u},m);
        static const std::uint32_t names[12]={0x2fu,0x32u,0x4du,0x4eu,0x54u,0x5bu,0x62u,0x67u,0xd1u,0xcbu,0xd5u,0xdbu};
        for(const std::uint32_t id:names)n.call(0x4ed160u,{n.call(0x465eb0u,{id}),0},m);
        n.call(0x4ed360u,{5u},m);
        if(!n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+4u))
            for(const std::uint32_t line:{0u,1u,4u})n.call(0x4ed360u,{line},m);
        n.call(0x4e68b0u,{},o);
        if(n.u8(0x84b3a0u)&&!(n.call(0x48fea0u,{0x84b3a0u},0x659930u)&0xffu))
            for(std::uint32_t i=0;i<0x20u;i+=4u)n.p32(0x84b3a0u+i,0);
        n.call(0x581780u,{o+0x1fd0u,0x84b3a0u,0x10u});
        const std::uint32_t t=o+0x110u;
        n.call(n.u32(n.u32(t)+4u),{},t);
        n.call(0x48f2d0u,{style},t);
        n.call(0x48ee80u,{t,n.call(0x465eb0u,{0xe2u})});
        n.call(0x48e530u,{n.u32(0x69bd3cu),0x43b00000u},t);
        eax=n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        n.p8(o+0xd1cu,1u);
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4D2100(this): the rankings screen opened: flags cleared, [85B317] = 1, [691C3C] = 5, +4 = 0x53,
    // +27CE0 = the race clock (4AF500 = [842110]); the two header texts +273C8 / +27854 (slot 4,
    // style 48D570 size 9 / 13, colour FF3F474A; empty; at (60, 342) / (60, 82)); +514 = [84B0F9];
    // the +38 board menu (table by the setting bits 0..1 and +514, 51B7B0(.., 0, 30)), with +514
    // the board bits 12..17 of [owner 535EF0] +208 moved down by 15, the entry of those bits below
    // 15 hidden (51BDB0); the +51C list (51C440(1, 1)), +273C0 / +26639 = 0; online without
    // [7D68D2] 4D1AA0(0, 5), else [85B324] = +514, ten empty rows and 51F280(0, 0, 0); the +330 icon
    // (4400BD / BE / CE / CF by the setting bits and +514) when +273C5; the button bar (online:
    // 440EA0(4, 0x295, 0x10, 48FB40(+26639, 1, 0), -1, -1, 8, 0x296), else 440EA0(4, 0x295, -1 x4,
    // 8, 0x296)); 51EC80 on the list. AL = 1.
    case 0x4d2100u:{const std::uint32_t o=k.ecx,menu=o+0x38u,list=o+0x51cu;
        FrameGuardN f(n,0x438);const std::uint32_t style=f.at;
        n.p8(o+0x34u,0);n.p8(o+0x511u,0);n.p8(o+0x513u,0);n.p8(o+0x273c5u,0);
        n.p8(0x85b317u,1u);n.p32(0x691c3cu,5u);n.p32(o+4u,0x53u);
        n.p8(o+0x512u,0);n.p8(o+0x273c4u,0);n.p32(o+0x27ce4u,0);
        n.p32(o+0x27ce0u,n.u32(0x842110u));
        n.call(0x48d570u,{},style);
        n.p32(style+0x400u,9u);n.p32(style+0x404u,0xdu);n.p8(style+0x41cu,0);n.p32(style+0x420u,0xff3f474au);
        for(const std::uint32_t at:{0x273c8u,0x27854u}){
            const std::uint32_t t=o+at;
            n.call(n.u32(n.u32(t)+4u),{},t);
            n.call(0x48f2d0u,{style},t);
            n.call(0x48ee80u,{t,0x6255d5u});
            n.call(0x48e530u,{0x42700000u,at==0x273c8u?0x43ab0000u:0x42a40000u},t);}
        n.p8(o+0x514u,n.u8(0x84b0f9u));
        const auto settings=[&]{return n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u;};
        {const bool bits=n.u32(settings())&3u,alt=n.u8(o+0x514u);
            n.call(0x51b7b0u,{bits?(alt?0x5cabe0u:0x5caa68u):(alt?0x5ca8a8u:0x5ca6e8u),0,0x1eu},menu);}
        if(n.u8(o+0x514u)){const std::uint32_t p=settings(),v=n.u32(p);
            n.p32(p,((((v>>12)-0xfu)<<12)^v)&0x3f000u^v);}
        if((n.u32(settings())&0x3f000u)<0xf000u)n.call(0x51bdb0u,{(n.u32(settings())>>12)&0x3fu},menu);
        n.p32(o+0x273c0u,0);
        n.call(0x51c440u,{1u,1u},list);
        n.p8(o+0x26639u,0);
        const bool online=n.u8(0x7d68bcu)&&!n.u8(0x7d68d2u);
        if(online)n.call(0x4d1aa0u,{0,5u},o);
        else{
            n.p8(0x85b324u,n.u8(o+0x514u)!=0);
            const std::uint32_t b=(list&0xffff0000u)|std::uint16_t(std::int16_t(std::int8_t(n.u8(o+0xecu))));   // movsx bp over the list pointer
            for(std::uint32_t i=0;i<10u;++i)n.call(0x51e140u,{7u,i,0,0,0,0,0,b,i,0,0,0xffffffffu},list);
            n.call(0x51f280u,{0,0,0},list);}
        if(n.u8(o+0x273c5u)){
            const bool bits=n.u8(settings())&3u,alt=n.u8(o+0x514u);
            const std::uint32_t icon=o+0x330u;
            n.call(0x465860u,{bits?(alt?0x4400cfu:0x4400beu):(alt?0x4400ceu:0x4400bdu),0,0xfu,1u,5u,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},icon);
            n.call(0x465970u,{},icon);}
        if(n.u8(0x7d68bcu)&&!n.u8(0x7d68d2u)){
            const std::uint32_t owner=n.call(0x4035f0u,{});
            const std::uint32_t v=n.call(0x48fb40u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x26639u)))),1u,0},0x659930u);
            n.call(0x440ea0u,{4u,0x295u,0x10u,v,0xffffffffu,0xffffffffu,8u,0x296u},owner);}
        else n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
        eax=n.call(0x51ec80u,{},list);
        eax=(eax&0xffffff00u)|1u;return true;}
    // 4E4F80(this): the LAN game settings panel tick: +4450 = the +4454 menu's choice; a pending
    // answer (+4444) returns +4448. Line 5 shown / hidden by 830D76 (4ED0D0 / 4ED360 / 4ED390), the
    // window +3194 height as 4E44F0; input (slot 0x14(1)): 0 on choice 0 / 1 / 2 -> [84B340] = 1 /
    // 0 / 3, +4448 = 4, +4 = 0x28, 4E4730; 3 -> the message 0x448 (hosting a live session) or 0x292
    // with [830D54] sent (492690(0xB, it, -1, 0xA)) and the owner's 4459F0(0); 4 -> [7D68D8] = 0x19,
    // 830D48 491FE0(2, 0), +444C = 0, then as 5; 6 -> the message 0x465 (492690(0x13, ..)), +4448 =
    // 2, +444C = 0, 4459F0(0); 5 and others -> +4448 = 2, 4E4730. 1 -> the same; 2 / 4 -> the menu
    // up / down (4ED250 / 4ED2A0) and +4450 = its choice. EAX 0.
    case 0x4e4f80u:{const std::uint32_t o=k.ecx,e=o+0x4454u;
        n.p32(o+0x4450u,n.u32(e));
        if(n.u8(o+0x4444u)){eax=n.u32(o+0x4448u);return true;}
        if(!n.u8(0x830d76u)){if(n.u32(n.call(0x4ed0d0u,{5u},e)+8u))n.call(0x4ed360u,{5u},e);}
        else if(!n.u32(n.call(0x4ed0d0u,{5u},e)+8u))n.call(0x4ed390u,{5u},e);
        {const float lim=n.f32(0x5cdb5cu);
            float f=float(std::int32_t(float(std::int32_t(n.call(0x4ed810u,{},e)))*n.f32(0x628074u)));
            if(!(f>lim))f=lim;
            n.call(0x48cac0u,{std::uint32_t(std::int32_t(f))},o+0x3194u);}
        const auto leave=[&](std::uint32_t answer){n.p32(o+0x4448u,answer);n.call(0x4e4730u,{},o);};
        const auto message=[&](std::uint32_t text,std::uint32_t kind){FrameGuardN f(n,0x100);
            n.call(0x5802ddu,{f.at,n.call(0x465eb0u,{text}),n.u32(0x830d54u)});
            if(kind==0x13u){n.p32(o+0x4448u,2u);n.p8(o+0x444cu,0);}
            n.call(0x492690u,{kind,f.at,0xffffffffu,0xau});
            n.call(0x4459f0u,{0},n.call(0x4035f0u,{}));};
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 0:
            switch(n.u32(o+0x4450u)){
            case 0:case 1:case 2:{static const std::uint32_t v[3]={1u,0u,3u};
                n.p32(0x84b340u,v[n.u32(o+0x4450u)]);n.p32(o+0x4448u,4u);n.p32(o+4u,0x28u);n.call(0x4e4730u,{},o);break;}
            case 3:{const std::uint32_t s=n.u32(0x7d68acu);
                message(s&&n.u8(s+5u)&&n.u8(s+7u)?0x448u:0x292u,0xbu);break;}
            case 4:n.p32(0x7d68d8u,0x19u);n.call(0x491fe0u,{2u,0},0x830d48u);n.p8(o+0x444cu,0);leave(2u);break;
            case 6:message(0x465u,0x13u);break;
            default:leave(2u);break;}
            break;
        case 1:leave(2u);break;
        case 2:n.call(0x4ed250u,{},e);n.p32(o+0x4450u,n.u32(e));break;
        case 4:n.call(0x4ed2a0u,{},e);n.p32(o+0x4450u,n.u32(e));break;
        default:break;}
        eax=0;return true;}
    // 4E5240(this): the LAN lobby screen draw (vtable 5CDD90): the +130 window (slot 0xC); unless
    // +318C, the settings panel when open (+444C: 4ED3E0 on +4454, the +3194 window slots 8 / 0xC);
    // with the window shown (48CBB0) the title +F4 (51BFD0), 4E48A0 and up to three game panels
    // (+13E0, 0x9E4 apart, 4E4A70) while +3C + i < +38.
    case 0x4e5240u:{const std::uint32_t o=k.ecx,b=o+0x130u;
        eax=n.call(n.u32(n.u32(b)+0xcu),{},b);
        if(n.u8(o+0x318cu))return true;
        if(n.u8(o+0x444cu)){
            n.call(0x4ed3e0u,{},o+0x4454u);
            const std::uint32_t w=o+0x3194u;
            n.call(n.u32(n.u32(w)+8u),{},w);
            n.call(n.u32(n.u32(w)+0xcu),{},w);}
        eax=n.call(0x48cbb0u,{},b);
        if(!(eax&0xffu))return true;
        n.call(0x51bfd0u,{},o+0xf4u);
        n.call(0x4e48a0u,{},o);
        for(std::uint32_t i=0;i<3u&&std::int32_t(n.u32(o+0x3cu)+i)<std::int32_t(n.u32(o+0x38u));++i)eax=n.call(0x4e4a70u,{},o+0x13e0u+i*0x9e4u);
        return true;}
    // 4E71F0(this): the LAN host settings screen tick. Input from slot 0x14 (-1 while the name keyboard
    // +1FE3 is up, else 1); the +D20 window's slot 8, nothing until it is shown (48CBB0); a pending
    // answer (+26F0) returns +26F4. 4E7130; the second limit +5EC kept above the first +5D8 (4461C0 /
    // 4461E0); with the keyboard up its result (+1FE4 slot 8) goes to 4E6720. Otherwise (+1FE2 menu
    // open, +1FE1 editing): 0 -> accept: hosting a live session 98A650 ([7D68D8] = 0x1E) with a new
    // name 84B3A0 (not 65A7B8) that the session rejects (48FEA0): the name cleared, 988ED8 event 2 /
    // 0xE; other sessions 48F940; then 4E63D0. Not editing: 4E66C0 on row 2, else start editing (+47 /
    // +1FE1 = 1). 1 -> +26F4 = 2, 4E63D0. 2 / 4 -> the row up / down with wrapping to the other end
    // (4F1CE0 / 4ED8D0, 4249F0(1) sound) or 4ED250 / 4ED2A0; 3 / 5 -> the value of row +34 down / up
    // (446190 / 446150), +D1C = 1, rows 6 / 8 -> 4E6620 / 4E6C80, rows 3 / 4 keep the two limits apart.
    // EAX 0.
    case 0x4e71f0u:{const std::uint32_t o=k.ecx,w=o+0xd20u,m=o+0x34u,first=o+0x5d8u,second=o+0x5ecu;
        const std::uint32_t in=n.call(n.u32(n.u32(o)+0x14u),{n.u8(o+0x1fe3u)?0xffffffffu:1u},o);
        n.call(n.u32(n.u32(w)+8u),{},w);
        if(!(n.call(0x48cbb0u,{},w)&0xffu)){eax=0;return true;}
        if(n.u8(o+0x26f0u)){eax=n.u32(o+0x26f4u);return true;}
        n.call(0x4e7130u,{},o);
        const auto get=[&](std::uint32_t at){return std::int32_t(n.call(0x4461c0u,{},at));};
        const auto keep=[&]{   // 4461C0(second) is read before 4461C0(first)
            const std::int32_t s2=get(second)-1;
            if(get(first)<s2)n.call(0x4461e0u,{std::uint32_t(get(first)+1)},second);};
        keep();
        eax=0;
        if(n.u8(o+0x1fe3u)){
            const std::uint32_t kb=o+0x1fe4u;
            n.call(0x4e6720u,{n.call(n.u32(n.u32(kb)+8u),{},kb)},o);return true;}
        const auto edit=[&]{n.p8(o+0x47u,1u);n.p8(o+0x1fe1u,1u);};
        const auto sound=[&]{n.p8(o+0x1fe1u,0);n.call(0x4249f0u,{1u});};
        switch(in){
        case 0:{
            const bool open=n.u8(o+0x1fe2u),editing=n.u8(o+0x1fe1u);
            if(open&&editing){
                const std::uint32_t s=n.u32(0x7d68acu);
                if(s&&n.u8(s+7u)){
                    if(s==0x98a650u){
                        n.p32(0x7d68d8u,0x1eu);
                        bool same=true;
                        if(n.u8(0x84b3a0u))
                            for(std::uint32_t i=0;;++i){const std::uint8_t a=n.u8(0x84b3a0u+i);if(a!=n.u8(0x65a7b8u+i)){same=false;break;}if(!a)break;}
                        if(!same&&!(n.call(0x48fea0u,{0x84b3a0u},0x659930u)&0xffu)){
                            n.call(0x581780u,{0x84b3a0u,0x6255d5u,0x10u});
                            n.call(0x48f8e0u,{},0x988ed8u);
                            n.p32(0x988ed8u,2u);n.p32(0x988edcu,0xeu);
                            n.call(0x4e63d0u,{},o);return true;}}
                    n.call(0x48f940u,{},0x659930u);}
                n.call(0x4e63d0u,{},o);return true;}
            if(!open&&editing){n.call(0x4e63d0u,{},o);return true;}
            if(n.u32(o+0x34u)==2u)n.call(0x4e66c0u,{},o);else edit();
            return true;}
        case 1:n.p32(o+0x26f4u,2u);n.call(0x4e63d0u,{},o);return true;
        case 2:{
            if(!n.u8(o+0x1fe2u)){edit();return true;}
            const std::int32_t c=std::int32_t(n.call(0x4ed7c0u,{},m));
            const bool editing=n.u8(o+0x1fe1u);
            if(c>0&&!editing){n.p8(o+0x47u,0);n.call(0x4ed250u,{},m);n.p8(o+0x1fe1u,0);return true;}
            if(c<=0&&!editing){edit();n.call(0x4249f0u,{1u});return true;}
            n.p8(o+0x47u,0);n.call(0x4f1ce0u,{n.u32(o+0x38u)-1u},m);sound();return true;}
        case 4:{
            if(!n.u8(o+0x1fe2u)){edit();return true;}
            const std::int32_t last=std::int32_t(n.call(0x4ed810u,{},m))-1;
            const std::int32_t c=std::int32_t(n.call(0x4ed7c0u,{},m));
            const bool editing=n.u8(o+0x1fe1u);
            if(c==last&&!editing){edit();n.call(0x4249f0u,{1u});return true;}
            if(editing){n.p8(o+0x47u,0);n.call(0x4ed8d0u,{},m);sound();return true;}
            n.call(0x4ed2a0u,{},m);n.p8(o+0x47u,0);return true;}
        case 3:case 5:{
            if(!n.u8(o+0x1fe2u)||n.u8(o+0x1fe1u))return true;
            n.call(in==3u?0x446190u:0x446150u,{},o+0x59cu+n.u32(o+0x34u)*0x14u);
            const std::uint32_t row=n.u32(o+0x34u);
            n.p8(o+0xd1cu,1u);
            if(row==6u)n.call(0x4e6620u,{},o);
            else if(row==8u)n.call(0x4e6c80u,{},o);
            else if(in==3u&&row==3u)keep();
            else if(in==5u&&row==4u){const std::int32_t s2=get(second)-1;if(get(first)<s2)n.call(0x4461e0u,{std::uint32_t(get(second)-1)},first);}
            return true;}
        default:return true;}}
    // 4D2820(this): the rankings screen tick (offline and online boards). Session changes first:
    // entering online play (no +511, no [7D68D2]) rebuilds the button bar with the online board
    // button (48FB40), resets the +51C list and the boards (4D2440(0)), +511 = 1; leaving it the
    // reverse. 4D1F80. A finished board download ([672DF7]: 494030 on the record manager) marks the
    // board in [owner 535EF0] +20C bit 0 and [672DF0] = its rank, and returns. Then the icons: +470
    // help, +290 cursor, the +150 "new record" badge (records shown for the mode 4 / 5 menus with
    // +514, when 4474E0 says the board has none yet), the +3D0 marker on board 0 (4474E0 0xA8..0xAB),
    // the +38 menu (51BE30) and +330; an upload in progress (+273C4) shows its result text (494040 /
    // 4D1B90 / 4940B0: text 0x42B) or "uploading" with 0..3 dots every [6282D4] seconds of the race
    // clock [842110]; 4D2680. Input (slot 0x14(0)): 0 -> on row 0 pick the board (+518 = 1, +4 from
    // 691C40, the board bits 12..17 of the settings, +20C bit 0 by +273C5, the +514 bits; 4249F0
    // sounds; +512 = 1) / row 1 next page (5 entries; online through 4D1AA0) / row 7 previous page /
    // other rows the online player board download (494010, message 0x342); 1 -> back (+518 = 2);
    // 2 / 4 -> the cursor down / up over the rows and the 5 visible entries ([691C3C], the +135F4
    // flags 0x144C apart); 3 / 5 -> next / previous board (51BBA0 / 51BB10) with the list rebuilt;
    // 6 / 8 -> the filter (51F460, 4D2590) and the bar; 11 -> toggle +514. Then 51EC80 on the list.
    case 0x4d2820u:{const std::uint32_t o=k.ecx,list=o+0x51cu;
        const auto settings=[&]{return n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u;};
        const auto sound=[&](std::uint32_t id){n.call(0x4249f0u,{id});};
        const auto cell=[&](std::uint32_t i){return o+i*0x144cu+0x135f4u;};
        const auto online_bar=[&]{
            const std::uint32_t owner=n.call(0x4035f0u,{});
            const std::uint32_t v=n.call(0x48fb40u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x26639u)))),1u,0},0x659930u);
            n.call(0x440ea0u,{4u,0x295u,0x10u,v,0xffffffffu,0xffffffffu,8u,0x296u},owner);};
        const auto offline_bar=[&]{n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));};
        const auto finish=[&]{n.call(0x51ec80u,{},list);eax=0;return true;};
        // the session changes
        std::uint32_t a[4],b[4];
        const auto gather=[&]{for(std::uint32_t i=0;i<4u;++i){
            a[i]=n.call(0x440ec0u,{i},n.call(0x4035f0u,{}));
            b[i]=n.call(0x440eb0u,{i},n.call(0x4035f0u,{}));}};
        if(n.u8(0x7d68bcu)&&!n.u8(o+0x511u)&&!n.u8(0x7d68d2u)){
            gather();
            const std::uint32_t owner=n.call(0x4035f0u,{});
            const std::uint32_t v=n.call(0x48fb40u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x26639u)))),0,0},0x659930u);
            n.call(0x440ea0u,{a[0],b[0],0x10u,v,a[2],b[2],a[3],b[3]},owner);
            n.call(0x51c600u,{},list);
            n.call(0x4d2440u,{0},o);
            n.p8(o+0x511u,1u);n.p8(o+0x34u,0);n.p8(o+0x26638u,0);n.p32(0x691c3cu,5u);}
        if(n.u8(o+0x511u)&&!n.u8(0x7d68bcu)){
            gather();
            n.call(0x440ea0u,{a[0],b[0],0xffffffffu,0xffffffffu,a[2],b[2],a[3],b[3]},n.call(0x4035f0u,{}));
            n.call(0x4d2440u,{0},o);
            n.p8(o+0x511u,0);n.p8(o+0x34u,0);n.p8(o+0x26638u,0);n.p32(0x691c3cu,5u);}
        n.call(0x4d1f80u,{},o);
        if(n.u8(0x672df7u)){
            n.p8(0x672df7u,0);n.p32(0x7d68d8u,0x1du);
            if(!(n.call(0x494030u,{n.u32(0x672dfcu)},0x65f0c0u)&0xffu)){eax=0;return true;}
            {const std::uint32_t p=settings()+4u;n.p32(p,n.u32(p)&0xfffffffeu);}
            if(n.u8(o+0x273c5u)){const std::uint32_t p=settings()+4u;n.p32(p,n.u32(p)|1u);}
            n.p32(0x672df0u,n.u32(0x65f0e8u+n.u32(0x672dfcu)*0x40u));
            eax=0;return true;}
        // the icons
        {const std::uint32_t s=o+0x470u;
            if(n.u32(o+0x478u)==0xffffffffu){
                const std::uint32_t f=n.u8(o+0x514u)?1u:0u;
                n.call(0x465860u,{0x4400d9u,f,f,4u,0,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},s);
                n.call(0x465970u,{},s);}
            n.call(0x4659f0u,{},s);}
        {const std::uint32_t s=o+0x290u;
            if(!n.u8(o+0x34u)){
                if(n.u32(o+0x298u)==0xffffffffu){
                    n.call(0x465860u,{0x4400ccu,1u,1u,4u,0,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},s);
                    n.call(0x465970u,{},s);}}
            else if(n.u32(o+0x298u)!=0xffffffffu)n.call(0x465250u,{},s);
            n.call(0x4659f0u,{},s);}
        bool badge=false;
        {const std::uint32_t s=o+0x150u;
            bool shown=false;
            if((std::uint8_t(n.u32(settings())&0xe0u)==0x80u||std::uint8_t(n.u32(settings())&0xe0u)==0xa0u)&&n.u8(o+0x514u)){
                const bool bits=n.u8(settings())&3u,alt=n.u8(o+0x273c5u);
                const std::uint32_t board=n.u32(o+0xecu);
                const std::uint32_t id=bits?(alt?0xaau:board*2u+0x8au):(alt?0xabu:board*2u+0x8bu);
                if(!(n.call(0x4474e0u,{id},0x7c23e0u)&0xffu)){
                    n.call(0x465250u,{},s);
                    n.call(0x465860u,{0x440047u,5u,5u,4u,0,0xc3b58000u,0xc34e0000u,0x3f800000u,0x3f800000u,0x3f800000u,0},s);
                    n.call(0x465970u,{},s);
                    badge=shown=true;}}
            if(!shown)n.call(0x465250u,{},s);}
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        if(n.u8(o+0x512u)){eax=n.u32(o+0x518u);return true;}
        {const std::uint32_t s=o+0x3d0u;
            bool marker=false;
            if(!n.u32(o+0xecu)){
                const bool first=(n.u8(settings())&3u)==1u,alt=n.u8(o+0x514u);
                const std::uint32_t id=first?(alt?0xaau:0xa8u):(alt?0xabu:0xa9u);
                if(n.call(0x4474e0u,{id},0x7c23e0u)&0xffu){
                    if(n.u32(o+0x3d8u)==0xffffffffu){
                        n.call(0x465250u,{},s);
                        n.call(0x465860u,{0x4400bfu,0,0xau,4u,0,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},s);
                        n.call(0x465970u,{},s);}
                    n.call(0x4659f0u,{},s);
                    marker=true;}}
            if(!marker)n.call(0x465250u,{},s);}
        n.call(0x51be30u,{},o+0x38u);
        if(n.u8(o+0x273c5u))n.call(0x4659f0u,{},o+0x330u);
        if(n.u8(o+0x273c4u)){
            const std::uint32_t t=o+0x273c8u;
            if(n.call(0x494040u,{},0x65f0c0u)&0xffu){
                n.p8(o+0x273c4u,0);
                n.call(0x4d1b90u,{},o);
                if(n.call(0x4940b0u,{},0x65f0c0u)&0xffu)n.call(0x48ee80u,{t,n.call(0x465eb0u,{0x42bu})});
                else n.call(0x48ee80u,{t,0x6255d5u});}
            else{
                FrameGuardN f(n,0x10);const std::uint32_t dots=f.at;
                const std::uint32_t clock=n.u32(0x842110u);
                n.p8(dots,0);
                if(X87(ffrom(clock))-X87(n.f32(o+0x27ce0u))>X87(n.f32(0x6282d4u))){
                    n.call(0x48ee80u,{t,0x6255d5u});
                    const std::int32_t c=std::int32_t(n.u32(o+0x27ce4u));
                    n.p32(o+0x27ce4u,c>=3?0u:std::uint32_t(c+1));
                    const std::int32_t d=std::int32_t(n.u32(o+0x27ce4u));
                    std::uint32_t end=0;
                    if(d>0){for(std::int32_t i=0;i<d;++i)n.p8(dots+std::uint32_t(i),'.');end=std::uint32_t(d);}
                    n.p8(dots+end,0);
                    n.call(0x48ee80u,{t,0x624ce8u,n.call(0x465eb0u,{0x42au}),dots});
                    n.p32(o+0x27ce0u,clock);}}}
        n.call(0x4d2680u,{},o);
        const std::uint32_t v273c0=n.u32(o+0x273c0u),v691=n.u32(0x691c3cu),v26b68=n.u32(o+0x26b68u);
        const auto online_board=[&]{const std::uint8_t g=n.u8(o+0x26639u);return n.u8(0x7d68bcu)&&(g==0||g==4u||g==6u||g==5u);};
        const auto rows=[&]{
            n.p8(0x85b324u,n.u8(o+0x514u)!=0);
            const std::uint32_t bx=(v691&0xffff0000u)|std::uint16_t(std::int16_t(std::int8_t(n.u8(o+0xecu))));   // movsx bx over [691C3C]
            for(std::uint32_t i=0;i<10u;++i)n.call(0x51e140u,{7u,i,0,0,0,0,0,bx,i,0,0,0xffffffffu},list);
            n.call(0x51f280u,{n.u8(o+0x26639u),n.u8(o+0x273c0u),0},list);};
        const auto refresh=[&](std::uint32_t x,std::uint32_t y){n.call(0x4d1d50u,{x,y,v273c0,v691,v26b68},o);};
        const auto set34=[&](std::uint32_t v){n.p8(o+0x34u,std::uint8_t(v));};
        const auto done1=[&]{n.p8(o+0x26638u,1u);return finish();};
        switch(n.call(n.u32(n.u32(o)+0x14u),{0},o)){
        case 6:case 8:
            if(n.call(0x51f460u,{n.u8(o+0x273c0u),n.u8(0x7d68bcu),1u,0,0},list)&0xffu)n.call(0x4d2590u,{},o);
            refresh(0,0);
            if(n.u8(0x7d68bcu)&&!n.u8(0x7d68d2u))online_bar();else offline_bar();
            return finish();
        case 11:
            n.p8(o+0x273c5u,0);
            n.call(0x465250u,{},o+0x330u);
            n.call(0x4d2440u,{1u},o);
            refresh(1u,0);
            n.call(0x465250u,{},o+0x470u);
            return finish();
        case 0:{
            const std::uint8_t r=n.u8(o+0x34u);
            if(r==0){
                std::uint32_t e=n.u32(o+0xecu);
                n.p32(o+0x518u,1u);
                n.p32(o+4u,n.u32(0x691c40u+e*8u));
                if(n.u8(o+0x514u))e+=0xfu;
                {const std::uint32_t p=settings(),v=n.u32(p);n.p32(p,v^(((e<<12)^v)&0x3f000u));}
                {const std::uint32_t p=settings()+4u;n.p32(p,n.u32(p)&0xfffffffeu);}
                bool pick=true;
                if(n.u8(o+0x273c5u)){
                    {const std::uint32_t p=settings()+4u;n.p32(p,n.u32(p)|1u);}
                    if(n.u8(o+0x514u)){const std::uint32_t p=settings();n.p32(p,(n.u32(p)&0xfffcffffu)|0xf000u);}
                    else{const std::uint32_t p=settings();n.p32(p,n.u32(p)&0xfffc0fffu);}}
                else if((std::uint8_t(n.u32(settings())&0xe0u)==0x80u||std::uint8_t(n.u32(settings())&0xe0u)==0xa0u)&&n.u8(o+0x514u)){
                    const bool bits=n.u8(settings())&3u;
                    const std::uint32_t board=n.u32(o+0xecu);
                    if(!(n.call(0x4474e0u,{bits?board*2u+0x8au:board*2u+0x8bu},0x7c23e0u)&0xffu)){sound(3u);pick=false;}}
                if(pick){sound(0x40u);n.p8(o+0x512u,1u);}
                return finish();}
            if(r==1u){
                bool step=true,via=false;
                if(n.u8(0x7d68bcu)){
                    const std::uint8_t g=n.u8(o+0x26639u);
                    if(g==0||g==6u){
                        if(std::int32_t(n.u32(o+0x273c0u)+5u)>=std::int32_t(n.u32(0x672e00u)))return done1();
                        if(g==6u&&!n.u32(0x672ddcu))return done1();
                        n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
                        if(n.u8(o+0x26639u)==6u){n.p8(o+0x26639u,0);online_bar();}
                        n.call(0x4d1aa0u,{n.u32(o+0x273c0u)+5u,5u},o);via=true;}
                    else if(g==4u||g==5u){
                        if(std::int32_t(n.u32(0x672ddcu))<5)return done1();
                        n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
                        n.call(0x4d1aa0u,{n.u32(o+0x273c0u)+5u,5u},o);via=true;}}
                if(!via){
                    if(std::int32_t(n.u32(o+0x273c0u))>=5){step=false;}
                    else n.call(0x51cb70u,{n.u32(o+0x273c0u)+5u,5u},list);}
                if(step){n.p32(o+0x273c0u,n.u32(o+0x273c0u)+5u);sound(0x40u);}
                return done1();}
            if(r==7u){
                const std::int32_t c=std::int32_t(n.u32(o+0x273c0u));
                if(c>0){
                    const std::uint8_t g=n.u8(o+0x26639u);
                    const auto back=[&](bool reset){
                        n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
                        if(reset&&n.u8(o+0x26639u)==6u){n.p8(o+0x26639u,0);online_bar();}
                        n.p32(o+0x273c0u,n.u32(o+0x273c0u)-5u);
                        sound(0x40u);
                        if(std::int32_t(n.u32(o+0x273c0u))<0)n.p32(o+0x273c0u,0);
                        n.call(0x4d1aa0u,{n.u32(o+0x273c0u),5u},o);};
                    if(n.u8(0x7d68bcu)&&(g==0||g==6u))back(true);
                    else if(n.u8(0x7d68bcu)&&(g==4u||g==5u))back(false);
                    else{
                        n.call(0x51ca90u,{std::uint32_t(c-5),5u},list);
                        n.p32(o+0x273c0u,n.u32(o+0x273c0u)-5u);
                        sound(0x40u);}}
                n.p8(o+0x26638u,2u);return finish();}
            if(badge||!n.u8(0x7d68bcu)||n.u8(o+0x26639u)==3u)return finish();
            {const std::uint32_t v=std::uint32_t(6-std::int32_t(std::int8_t(r)));
                n.p32(0x672dfcu,v);
                if(n.call(0x494010u,{v},0x65f0c0u)&0xffu){
                    n.call(0x492690u,{2u,n.call(0x465eb0u,{0x342u}),0xffffffffu,0xfu});
                    sound(0x40u);
                    n.call(0x4459f0u,{0},n.call(0x4035f0u,{}));}}
            return finish();}
        case 1:{
            n.p8(0x84b0f9u,0);n.p8(o+0x273c5u,0);
            {const std::uint32_t p=settings();n.p32(p,n.u32(p)&0xfffc0fffu);}
            n.p32(o+0x518u,2u);
            n.p32(cell(n.u32(o+0x273c0u)+n.u32(0x691c3cu)),0);
            n.p8(o+0x512u,1u);
            return finish();}
        case 3:
            if(!n.u32(o+0xecu)&&!enhancements::tweak_on(enhancements::Tweak::MenuSelectionWrap))return finish();   // 4D35BF (Port: menu_selection_wrap)
            n.p32(o+0x273c0u,0);
            n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
            n.call(0x51bba0u,{},o+0x38u);
            if(online_board())n.call(0x4d1aa0u,{0,5u},o);else rows();
            refresh(0,1u);
            return finish();
        case 5:
            n.call(0x465250u,{},o+0x3d0u);
            n.call(0x465250u,{},o+0x330u);
            n.p8(o+0x273c5u,0);
            if(n.u32(o+0xecu)==0x1du)return finish();
            n.p32(o+0x273c0u,0);
            n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
            n.call(0x51bb10u,{},o+0x38u);
            if(online_board())n.call(0x4d1aa0u,{0,5u},o);else rows();
            refresh(0,1u);
            return finish();
        case 2:{
            if(n.u8(o+0x273c4u))return finish();
            const bool on=online_board(),dl=n.u8(0x7d68bcu);
            const std::uint8_t r=n.u8(o+0x34u);
            switch(std::int8_t(r)){
            case 0:set34(r+1u);sound(1u);return done1();
            case 1:{
                if(!dl||n.u8(o+0x26639u)==3u){set34(7u);n.p8(o+0x26638u,2u);sound(1u);return finish();}
                if(on){
                    const std::uint32_t shown=5u-n.u32(0x672ddcu);
                    const std::int32_t c=std::int32_t(4u-shown);
                    n.p32(0x691c3cu,std::uint32_t(c));
                    if(c<0){n.p32(0x691c3cu,0);set34(7u);n.p8(o+0x26638u,2u);sound(1u);return finish();}
                    n.p32(cell(std::uint32_t(c)),1u);
                    set34(std::uint8_t(n.u8(o+0x34u)+std::uint8_t(shown+1u)));}
                else{
                    n.p32(o+n.u32(o+0x273c0u)*0x144cu+0x18724u,1u);
                    n.p32(0x691c3cu,4u);
                    set34(r+1u);}
                n.p8(o+0x26638u,0);sound(1u);return finish();}
            case 2:case 3:case 4:case 5:{
                sound(1u);
                std::int32_t v=std::int32_t(n.u32(0x691c3cu));
                n.p8(o+0x26638u,0);
                const std::uint32_t base=on?0u:n.u32(o+0x273c0u);
                if(v>0){
                    n.p32(cell(base+std::uint32_t(v)),0);
                    --v;n.p32(0x691c3cu,std::uint32_t(v));
                    n.p32(cell((on?0u:n.u32(o+0x273c0u))+std::uint32_t(v)),1u);}
                n.p32(cell((on?0u:n.u32(o+0x273c0u))+std::uint32_t(v)),1u);
                set34(n.u8(o+0x34u)+1u);
                return finish();}
            case 6:
                sound(1u);
                n.p32(cell((on?0u:n.u32(o+0x273c0u))+n.u32(0x691c3cu)),0);
                set34(n.u8(o+0x34u)+1u);n.p8(o+0x26638u,2u);
                return finish();
            default:return finish();}}
        case 4:{
            const bool on=online_board();
            const std::uint8_t r=n.u8(o+0x34u);
            switch(std::int8_t(r)){
            case 0:{
                if(n.u32(o+0xecu))return finish();
                const std::uint32_t icon=o+0x330u;
                if(!n.u8(o+0x273c5u)){
                    const bool first=(n.u8(settings())&3u)==1u,alt=n.u8(o+0x514u);
                    if(!(n.call(0x4474e0u,{first?(alt?0xaau:0xa8u):(alt?0xabu:0xa9u)},0x7c23e0u)&0xffu))return finish();
                    const bool alt2=n.u8(o+0x514u);
                    n.call(0x465860u,{first?(alt2?0x4400cfu:0x4400beu):(alt2?0x4400ceu:0x4400bdu),0,0xfu,1u,5u,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},icon);
                    n.call(0x465970u,{},icon);
                    n.p8(o+0x273c5u,1u);}
                else{
                    n.p8(o+0x273c5u,0);
                    const bool first=(std::uint8_t(n.u32(settings()))&3u)==1u,alt=n.u8(o+0x514u);
                    n.call(0x465860u,{first?(alt?0x4400cfu:0x4400beu):(alt?0x4400ceu:0x4400bdu),0xfu,0x1eu,1u,3u,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},icon);
                    n.call(0x465970u,{},icon);}
                return finish();}
            case 1:set34(r-1u);sound(1u);n.p8(o+0x26638u,0);return finish();
            case 2:
                set34(r-1u);sound(1u);n.p8(o+0x26638u,1u);
                n.p32(cell((on?0u:n.u32(o+0x273c0u))+n.u32(0x691c3cu)),0);
                return finish();
            case 3:case 4:case 5:case 6:{
                sound(1u);
                n.p8(o+0x26638u,0);
                if(on&&std::int32_t(std::int8_t(n.u8(o+0x34u)))<=std::int32_t(7u-n.u32(0x672ddcu))){
                    n.p8(o+0x26638u,1u);set34(1u);
                    n.p32(cell(n.u32(0x691c3cu)),0);
                    return finish();}
                std::uint32_t v=n.u32(0x691c3cu);
                if(std::int32_t(v)<4){
                    n.p32(cell((on?0u:n.u32(o+0x273c0u))+v),0);
                    ++v;
                    const std::uint32_t d=on?v:n.u32(o+0x273c0u)+v;
                    n.p32(0x691c3cu,v);
                    n.p32(cell(d),1u);}
                n.p32(cell(n.u32(o+0x273c0u)+v),1u);
                set34(n.u8(o+0x34u)-1u);
                return finish();}
            case 7:{
                sound(1u);
                if(n.u8(0x7d68bcu)&&n.u8(o+0x26639u)!=3u&&!(on&&!n.u32(0x672ddcu))){
                    n.p32(0x691c3cu,0);n.p8(o+0x26638u,0);
                    n.p32(on?cell(0):cell(n.u32(o+0x273c0u)),1u);
                    set34(n.u8(o+0x34u)-1u);
                    return finish();}
                set34(1u);return done1();}
            default:return finish();}}
        default:return finish();}}
    // ---- handover from Mass decomp: LAN lobby checks (7DF1xx), car / player records, online menus ----
    // 494040: AL = the online request 98A708 (436240) and query 98AAA0 (437980) are both idle.
    case 0x494040u:{
        const std::uint32_t r=n.call(0x436240u,{},0x98a708u);
        if(!(r&0xffu)){eax=r&0xffffff00u;return true;}
        const std::uint32_t q=n.call(0x437980u,{},0x98aaa0u);
        eax=(q&0xffffff00u)|((q&0xffu)?1u:0u);return true;}
    // 4942B0(this): state 6, [7D68C9] = 1, [7D68CA] = 0, its event set (48F8E0 on +4, then 1).
    case 0x4942b0u:{const std::uint32_t o=k.ecx;
        n.p32(o+0x14u,6u);n.p8(0x7d68c9u,1u);n.p8(0x7d68cau,0);
        n.call(0x48f8e0u,{},o+4u);n.p32(o+4u,1u);eax=k.eax;return true;}   // EAX untouched
    // 4946E0(this): +24 / +14 = 0, [7D68CA] = 0, its event set; online: [7D68D8] = 10, 454A70, AL = 1;
    // else jmp 494410.
    case 0x4946e0u:{const std::uint32_t o=k.ecx;
        n.p32(o+0x24u,0);n.p8(0x7d68cau,0);n.p32(o+0x14u,0);
        n.call(0x48f8e0u,{},o+4u);
        if(n.u8(0x7d68bcu)){n.p32(0x7d68d8u,0xau);eax=(n.call(0x454a70u,{})&0xffffff00u)|1u;return true;}
        eax=n.forward(0x494410u,k);return true;}
    // The LAN lobby player checks (none while [7DF108]; players 42E030(i) for i < [7DF10A]):
    // 455350 how many are ready (+14); 455420 how many joined the team [7DF10B] (+15) from another
    // (+16); 455480 (with a countdown [7DF198] > 0) one other than [7F1930] still counting (+10 > 0)
    // whose slot +16 is its index; 455680 (countdown >= 60) one of the [7DF10F] listed (7DF110..) with
    // +4E set; 4554E0 the own player [7F1888] +29 = 1, then [7F1930]'s +17 players (+18..) not at +29 = 1.
    case 0x455350u:case 0x455420u:case 0x455480u:{
        if(n.u8(0x7df108u)){eax=0;return true;}
        if(k.pc==0x455480u&&std::int16_t(n.u16(0x7df198u))<=0){eax=0;return true;}
        std::uint32_t cnt=0;
        for(std::int32_t i=0;i<std::int32_t(std::int8_t(n.u8(0x7df10au)));++i){
            const std::uint32_t p=n.call(0x42e030u,{std::uint32_t(i)});
            if(k.pc==0x455350u){if(n.u8(p+0x14u))++cnt;}
            else if(k.pc==0x455420u){const std::uint32_t t=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7df10bu))));
                if(n.u8(p+0x15u)==t&&n.u8(p+0x16u)!=t)++cnt;}
            else if(p!=n.u32(0x7f1930u)&&std::int16_t(n.u16(p+0x10u))>0&&n.u8(p+0x16u)==std::uint32_t(i))cnt=1;}
        eax=cnt;return true;}
    case 0x455680u:{
        if(n.u8(0x7df108u)||std::int16_t(n.u16(0x7df198u))<0x3c){eax=0;return true;}
        std::uint32_t found=0;
        for(std::uint32_t i=0;i<n.u8(0x7df10fu);++i)
            if(n.u8(n.call(0x42e030u,{n.u8(0x7df110u+i)})+0x4eu))found=1;
        eax=found;return true;}
    case 0x4554e0u:{
        if(n.u8(0x7df108u)){eax=0;return true;}
        const std::uint32_t c=n.u32(0x7f1930u);
        n.p8(n.u32(0x7f1888u)+0x29u,1u);
        const std::uint32_t cnt=n.u8(c+0x17u);std::uint32_t left=cnt;
        for(std::uint32_t i=0;i<cnt;++i)if(n.u8(n.call(0x42e030u,{n.u8(c+0x18u+i)})+0x29u)==1u)--left;
        eax=left;return true;}
    // 4EB6A0 / 4EBAF0(this): the next screen +4 = the owner's pending screen (443040); 6 / 8 instead
    // for the network screens (7 / 8 / 0xB / 0xC / 0xD, or 0xB / 0xC / 0xD; 0x15 over 0xC / 0xD by
    // 442EC0); [7D68D1] = 0.
    case 0x4eb6a0u:case 0x4ebaf0u:{const std::uint32_t o=k.ecx;
        n.p8(0x7d68d1u,0);
        const std::uint32_t s=n.call(0x443040u,{},n.call(0x4035f0u,{}));
        const std::uint32_t r=s?n.call(0x442ec0u,{},n.call(0x4035f0u,{})):0u;
        const bool host=k.pc==0x4eb6a0u;
        const bool net=(host&&(s==7u||s==8u))||s==0xbu||s==0xcu||s==0xdu||(s==0x15u&&(r==0xcu||r==0xdu));
        n.p32(o+4u,net?(host?6u:8u):s);
        eax=0;return true;}
    // 4553A0: the own player's team list ([7F1888] +17 count, +18.. ids): the team [7DF10B] first, then
    // every other player (42E030(i), i < [7DF10A]) whose team +16 is [7DF10B].
    case 0x4553a0u:{
        const std::uint32_t me=n.u32(0x7f1888u);
        std::uint32_t w=me+0x18u,cnt=1u;
        n.p8(w++,n.u8(0x7df10bu));
        for(std::int32_t i=0;i<std::int32_t(std::int8_t(n.u8(0x7df10au)));++i){
            if(std::int32_t(std::int8_t(n.u8(0x7df10bu)))==i)continue;
            const std::uint32_t p=n.call(0x42e030u,{std::uint32_t(i)});
            if(std::int32_t(std::int8_t(n.u8(0x7df10bu)))==std::int32_t(n.u8(p+0x16u))){n.p8(w++,std::uint8_t(i));++cnt;}}
        n.p8(n.u32(0x7f1888u)+0x17u,std::uint8_t(cnt));
        eax=cnt;return true;}
    // 458AF0 / 458B80: with 2+ listed players ([7DF10F], ids 7DF110..) outside a race ([7DF108]), how many
    // set +33 / +34; all of them -> [7DF1A0] / [7DF1A4] = 1 (0 otherwise; only when [7F1930] is the
    // own player [7F1884] or agrees); EAX 1 when all or none, else 0.
    case 0x458af0u:case 0x458b80u:{
        const std::uint32_t at=k.pc==0x458af0u?0x33u:0x34u,flag=k.pc==0x458af0u?0x7df1a0u:0x7df1a4u;
        std::uint32_t cnt8=n.u8(0x7df10fu);
        if(cnt8<=1u||n.u8(0x7df108u)){eax=1u;return true;}
        std::uint32_t cnt=0;
        for(std::uint32_t i=0;i<cnt8;cnt8=n.u8(0x7df10fu),++i)
            if(n.u8(n.call(0x42e030u,{n.u8(0x7df110u+i)})+at))++cnt;
        const std::uint32_t all=cnt==cnt8?1u:0u;
        const std::uint32_t f=n.u32(0x7f1930u);
        if(f==n.u32(0x7f1884u)||all==n.u8(f+at))n.p32(flag,all);
        eax=(cnt==cnt8||cnt==0)?1u:0u;return true;}
    // 455A00: outside a race, 49A650 twice; when not every player (42E030(i), i < [7DF10A]) has the
    // course +4F of [7E16C0], the message box (42CA60(0), 42CCB0(5), 42CB90(3, 0xB), 42CCE0(5A9194)) and 0.
    case 0x455a00u:{
        if(n.u8(0x7df108u)){eax=1u;return true;}
        n.call(0x49a650u,{});n.call(0x49a650u,{2u});
        std::uint32_t same=0;std::int32_t total=std::int8_t(n.u8(0x7df10au));
        for(std::int32_t i=0;i<total;total=std::int8_t(n.u8(0x7df10au)),++i)
            if(n.u8(n.call(0x42e030u,{std::uint32_t(i)})+0x4fu)==n.u8(n.u32(0x7e16c0u)+0x4fu))++same;
        if(std::int32_t(same)==total){eax=1u;return true;}
        n.call(0x42ca60u,{0});n.call(0x42ccb0u,{5u});n.call(0x42cb90u,{3u,0xbu});n.call(0x42cce0u,{0x5a9194u});
        eax=0;return true;}
    // 458A60: outside a race: a chosen car player [7F1930] other than the own [7F1884] gives its slot +16
    // to the own player and is looked up again (42E030); otherwise, while the countdown [7DF198] runs,
    // the counting player (+10 > 0) whose slot +16 is its index (i < [7DF10B]) becomes [7F1930], its
    // slot copied, the countdown stopped.
    case 0x458a60u:{
        eax=0;
        if(n.u8(0x7df108u))return true;
        const std::uint32_t f=n.u32(0x7f1930u);
        if(f!=n.u32(0x7f1884u)){
            const std::uint8_t s=n.u8(f+0x16u);
            n.p8(n.u32(0x7f1888u)+0x16u,s);
            eax=n.call(0x42e030u,{s});n.p32(0x7f1930u,eax);return true;}
        if(std::int16_t(n.u16(0x7df198u))<=0)return true;
        for(std::int32_t i=0;i<std::int32_t(std::int8_t(n.u8(0x7df10bu)));++i){
            const std::uint32_t p=n.call(0x42e030u,{std::uint32_t(i)});
            if(std::int16_t(n.u16(p+0x10u))>0&&n.u8(p+0x16u)==std::uint32_t(i)){
                n.p32(0x7f1930u,p);n.p8(n.u32(0x7f1888u)+0x16u,n.u8(p+0x16u));n.p16(0x7df198u,0);}}
        return true;}
    // 4D1F80(this): offline, the button bar follows the marked entries (+135F4.., 10 of 0x144C): any
    // marked -> all buttons off but 8 / 0x296 (once, +513 = 1); none -> back to 4 / 0x295 .. (+513 = 0).
    case 0x4d1f80u:{const std::uint32_t o=k.ecx;
        eax=0;
        if(n.u8(0x7d68bcu))return true;
        bool any=false;
        for(std::uint32_t i=0;i<10u&&!any;++i)any=n.u32(o+0x135f4u+i*0x144cu)!=0;
        if(any){
            if(!n.u8(o+0x513u)){
                n.call(0x440ea0u,{0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
                n.p8(o+0x513u,1u);}}
        else if(n.u8(o+0x513u)){
            n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
            n.p8(o+0x513u,0);}
        return true;}
    // 4E0970(this): the LAN join screen tick: with an answer pending (+143C) state +1440 0 -> 0; 1 ->
    // once the join request is done ([7D68CA], [7D68D8] not 3 / 4): no game picked ([659948] = -1)
    // -> +4 = 0x16, 4; else the request kind 6 / 7 / 8 by [63AA6C] and 454B00(game, 0), 2; other
    // states return themselves. Otherwise slot 0x14(1): 2 / 4 move the +34 list up / down. EAX 0.
    case 0x4e0970u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x143cu)){
            const std::uint32_t s=n.u32(o+0x1440u);
            if(s==0){eax=0;return true;}
            if(s!=1u){eax=s;return true;}
            if(n.u8(0x7d68cau)&&n.u32(0x7d68d8u)!=3u&&n.u32(0x7d68d8u)!=4u){
                const std::uint32_t g=n.u32(0x659948u);
                if(g==0xffffffffu){n.p32(o+4u,0x16u);eax=4u;return true;}
                const std::uint32_t v=n.u32(0x63aa6cu);
                if(v<3u)n.p32(0x7d68d8u,6u+v);
                n.call(0x454b00u,{g,0});}
            eax=2u;return true;}
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 2:n.call(0x4ed250u,{},o+0x34u);break;
        case 4:n.call(0x4ed2a0u,{},o+0x34u);break;
        default:break;}
        eax=0;return true;}
    // 4EBD50(this): the network error dialog: 48D6D0, the +960 window (slot 4), +1C05 = 1; the error
    // [7D68CC]: with a high word, its text (low word) formatted with the code [7D68CE] (5802DD);
    // else the text itself; shown with title 0x26A, colours 6A1794.., button 0x210, 48CEF0(1, 0). AL = 1.
    case 0x4ebd50u:{const std::uint32_t o=k.ecx,w=o+0x960u;FrameGuardN f(n,0x400);
        n.call(0x48d6d0u,{},o);
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.p8(o+0x1c05u,1u);
        const std::uint32_t v=n.u32(0x7d68ccu);
        std::uint32_t text;
        if(v&0xffff0000u){
            n.call(0x5802ddu,{f.at,n.call(0x465eb0u,{v&0xffffu}),std::uint32_t(std::int32_t(std::int16_t(n.u16(0x7d68ceu))))});
            text=f.at;}
        else text=n.call(0x465eb0u,{v});
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x26au}),text,1u,n.u32(0x6a1794u),n.u32(0x6a1798u),n.u32(0x6a179cu),n.u32(0x6a17a0u),0x11u,0},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},w);
        eax=(n.call(0x48cef0u,{1u,0},w)&0xffffff00u)|1u;return true;}
    // 4DB4F0(this): the online rankings screen opened: +4 = 0x53, +3D / +27140 / +275D4 = 0, +275D0 =
    // the race clock ([842110]); the header text +27144 (style 48D570 size 9 / 13, colour FF3F474A,
    // empty, at (60, 342)); the +44 list (51C440(1, 0)), +26161 = 0, the +26EE8 menu (51B7B0(5CD7A0,
    // 0, 1)), +38 = 0; online 4DB1E0(0, 5); the bar 440EA0(-1, -1, 0x10, 48FB40(+26161, 1, 1), -1,
    // -1, 8, 0x296); 51EC80 on the list. AL = 1.
    case 0x4db4f0u:{const std::uint32_t o=k.ecx,list=o+0x44u,t=o+0x27144u;
        FrameGuardN f(n,0x438);const std::uint32_t style=f.at;
        n.p32(o+4u,0x53u);n.p8(o+0x3du,0);n.p8(o+0x27140u,0);n.p32(o+0x275d4u,0);
        n.p32(o+0x275d0u,n.u32(0x842110u));
        n.call(0x48d570u,{},style);
        n.p32(style+0x400u,9u);n.p32(style+0x404u,0xdu);n.p8(style+0x41cu,0);n.p32(style+0x420u,0xff3f474au);
        n.call(n.u32(n.u32(t)+4u),{},t);
        n.call(0x48f2d0u,{style},t);
        n.call(0x48ee80u,{t,0x6255d5u});
        n.call(0x48e530u,{0x42700000u,0x43ab0000u},t);
        n.call(0x51c440u,{1u,0},list);
        n.p8(o+0x26161u,0);
        n.call(0x51b7b0u,{0x5cd7a0u,0,1u},o+0x26ee8u);
        n.p32(o+0x38u,0);
        if(n.u8(0x7d68bcu))n.call(0x4db1e0u,{0,5u},o);
        const std::uint32_t owner=n.call(0x4035f0u,{});
        const std::uint32_t v=n.call(0x48fb40u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x26161u)))),1u,1u},0x659930u);
        n.call(0x440ea0u,{0xffffffffu,0xffffffffu,0x10u,v,0xffffffffu,0xffffffffu,8u,0x296u},owner);
        eax=(n.call(0x51ec80u,{},list)&0xffffff00u)|1u;return true;}
    // 4DB610(this): online, the board download 4DB3A0 for the board +26161 (0..6 -> 0 2 1 3 4 5 6).
    case 0x4db610u:{const std::uint32_t o=k.ecx;
        if(!n.u8(0x7d68bcu)){eax=k.eax&0xffffff00u;return true;}   // AL = the flag, the rest of EAX untouched
        const std::int32_t c=std::int8_t(n.u8(o+0x26161u));
        if(std::uint32_t(c)>6u){eax=std::uint32_t(c);return true;}
        static const std::uint32_t kind[7]={0u,2u,1u,3u,4u,5u,6u};
        eax=n.call(0x4db3a0u,{kind[c]},o);return true;}
    // 4DB680(this): constructor of the online rankings screen (vtable 5CD81C; hidden in 4DB610's row):
    // base 48F480, list +44 (51E080), sprites +26EEC / +27000 / +270A0 (465160), text +27144
    // (48E590); +8 = 0x34, +34 / +3D = 0, [694099] = 5. 4DB720: its deleting destructor (4DB450).
    case 0x4db680u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cd81cu);
        n.call(0x51e080u,{},o+0x44u);
        for(const std::uint32_t at:{0x26eecu,0x27000u,0x270a0u})n.call(0x465160u,{},o+at);
        n.call(0x48e590u,{},o+0x27144u);
        n.p32(o+8u,0x34u);n.p8(o+0x34u,0);n.p8(o+0x3du,0);n.p8(0x694099u,5u);
        eax=o;return true;}
    case 0x4db720u:{const std::uint32_t o=k.ecx;
        n.call(0x4db450u,{},o);
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 455530: the LAN race order: the listed players' ([7DF10F], ids 7DF110..) times +12 (negative as 0)
    // ranked (a better time, or the same with a lower index, counts ahead); in a race ([7DF108]) the
    // ranks are stored at 7DF118.. and the own player [7F1888] +20..: 1; otherwise the own player's
    // ranks set and compared with every listed player's +20..: 1 when all agree, else 0.
    case 0x455530u:{
        FrameGuardN f(n,0x18);const std::uint32_t rank=f.at,time=f.at+8u;
        std::uint32_t cnt=n.u8(0x7df10fu);
        for(std::uint32_t i=0;i<cnt;cnt=n.u8(0x7df10fu),++i){
            std::int16_t t=std::int16_t(n.u16(n.call(0x42e030u,{n.u8(0x7df110u+i)})+0x12u));
            n.p16(time+i*2u,std::uint16_t(t<0?0:t));
            n.p8(rank+i,0);}
        const std::uint32_t m=cnt;
        for(std::uint32_t i=0;i<m;++i)
            for(std::uint32_t j=0;j<m;++j){
                const std::int16_t a=std::int16_t(n.u16(time+i*2u)),b=std::int16_t(n.u16(time+j*2u));
                if(a>b||(a==b&&i>j))n.p8(rank+j,std::uint8_t(n.u8(rank+j)+1u));}
        if(n.u8(0x7df108u)){
            for(std::uint32_t k2=0;std::int32_t(m)>0&&k2<n.u8(0x7df10fu);++k2){
                const std::uint8_t r=n.u8(rank+k2);
                n.p8(0x7df118u+k2,r);n.p8(n.u32(0x7f1888u)+0x20u+k2,r);}
            eax=1u;return true;}
        std::uint32_t res=1u;
        for(std::uint32_t i=0;std::int32_t(m)>0&&i<n.u8(0x7df10fu);++i){
            n.p8(n.u32(0x7f1888u)+0x20u+i,n.u8(rank+i));
            const std::uint32_t p=n.call(0x42e030u,{n.u8(0x7df110u+i)});
            for(std::uint32_t c=0;c<n.u8(0x7df10fu);++c)if(n.u8(p+0x20u+c)!=n.u8(rank+c))res=0;}
        eax=res;return true;}
    // 458D10: the own LAN car record [7F1888]: course +52 ([7C24C0]), 4532E0 / 4532F0 / [7C24BC] / 453300 /
    // 453310 into +4F / +50 / +51 / +53 / +54; 49A650 twice; with [7DF34C] = 2 the host's record
    // [7E16C0] applied (4532B0 / 453290 / 4532A0 / 4532C0 / 4532D0); EAX 1 when every player
    // (42E030(i), i < [7DF10A]) has the same course and settings.
    case 0x458d10u:{
        n.p8(n.u32(0x7f1888u)+0x52u,n.u8(0x7c24c0u));
        n.p8(n.u32(0x7f1888u)+0x4fu,std::uint8_t(n.call(0x4532e0u,{})));
        n.p8(n.u32(0x7f1888u)+0x50u,std::uint8_t(n.call(0x4532f0u,{})));
        n.p8(n.u32(0x7f1888u)+0x51u,n.u8(0x7c24bcu));
        n.p8(n.u32(0x7f1888u)+0x53u,std::uint8_t(n.call(0x453300u,{})));
        n.p8(n.u32(0x7f1888u)+0x54u,std::uint8_t(n.call(0x453310u,{})));
        n.call(0x49a650u,{});n.call(0x49a650u,{2u});
        if(n.u32(0x7df34cu)==2u){
            n.call(0x4532b0u,{n.u8(n.u32(0x7e16c0u)+0x52u)});
            n.call(0x453290u,{n.u8(n.u32(0x7e16c0u)+0x50u)});
            n.call(0x4532a0u,{n.u8(n.u32(0x7e16c0u)+0x51u)});
            n.call(0x4532c0u,{n.u8(n.u32(0x7e16c0u)+0x53u)});
            n.call(0x4532d0u,{n.u8(n.u32(0x7e16c0u)+0x54u)});}
        std::uint32_t same=0;std::int32_t total=std::int8_t(n.u8(0x7df10au));
        for(std::int32_t i=0;i<total;total=std::int8_t(n.u8(0x7df10au)),++i){
            const std::uint32_t p=n.call(0x42e030u,{std::uint32_t(i)});
            if(n.u8(p+0x52u)!=n.u32(0x7c24c0u))continue;
            if(n.u8(p+0x50u)!=n.call(0x4532f0u,{}))continue;
            if(n.u8(p+0x51u)!=n.u32(0x7c24bcu))continue;
            if(n.u8(p+0x53u)!=n.call(0x453300u,{}))continue;
            if(n.u8(p+0x54u)!=n.call(0x453310u,{}))continue;
            ++same;}
        eax=std::int32_t(same)==total?1u:0u;return true;}
    // 4DF4E0(this): the LAN game list screen opened: +2710 / +2718 = 0, the owner's 440F70(1, 0x1E, 7),
    // 98AB00's 438900(659952), +70 = the game count [98AB18]; the +74 window (slot 4, 48D0C0 text 0x39B,
    // colours 6976AC.., 7); the +34 menu (4ECFB0(5CDAAC, window 48CA90(1, 1, 8)), +47 = 0, at the
    // window's 48CAD0 / 48CAE0 + [5B4438], 4ED880(17), 4ED8C0(8), +49 = 1) with the game names
    // 659952.. (16 bytes each, at most 16); the window height 48CAC0(4ED810 * [628074]); the owner's
    // 442F20(0, 0) and bar 440EA0(4, 0x2AF, -1 x4, 8, 0x296). AL = 1.
    case 0x4df4e0u:{const std::uint32_t o=k.ecx,w=o+0x74u,m=o+0x34u;
        n.p8(o+0x2710u,0);n.p8(o+0x2718u,0);n.p32(o+0x70u,0);
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        n.call(0x438900u,{0x659952u},0x98ab00u);
        n.p32(o+0x70u,n.u32(0x98ab18u));
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x39bu}),0x6255d5u,0,n.u32(0x6976acu),n.u32(0x6976b0u),n.u32(0x6976b4u),n.u32(0x6976b8u),7u,0},w);
        const std::uint32_t h=n.call(0x48ca90u,{},w);
        n.call(0x4ecfb0u,{0x5cdaacu,fbits(float(std::int32_t(h))),1u,1u,8u},m);
        n.p8(o+0x47u,0);
        const float y=st(X87(ffrom(n.call(0x48cae0u,{},w)))+X87(n.f32(0x5b4438u)));
        const std::uint32_t x=n.call(0x48cad0u,{},w);
        n.call(0x4ed8a0u,{x,fbits(y)},m);
        n.call(0x4ed880u,{0x41880000u},m);
        n.call(0x4ed8c0u,{8u},m);
        n.p8(o+0x49u,1u);
        for(std::uint32_t i=0,p=0x659952u;std::int32_t(i)<std::int32_t(n.u32(o+0x70u))&&p<0x659a52u;++i,p+=0x10u)n.call(0x4ed160u,{p,0},m);
        n.call(0x48cac0u,{std::uint32_t(std::int32_t(float(std::int32_t(n.call(0x4ed810u,{},m)))*n.f32(0x628074u)))},w);
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        eax=(n.call(0x440ea0u,{4u,0x2afu,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}))&0xffffff00u)|1u;
        return true;}
    // 4D2680(this): the rankings board title: online, 4D1CF0 with the text of the board +26639 (0..6 ->
    // 0 2 1 6 3 4 5); offline boards 0 / 1 / 2 -> 6 / 2 / 1; others the empty text 5CA08C on +27854.
    case 0x4d2680u:{const std::uint32_t o=k.ecx;
        const std::int32_t c=std::int8_t(n.u8(o+0x26639u));
        static const std::uint32_t online[7]={0u,2u,1u,6u,3u,4u,5u},offline[3]={6u,2u,1u};
        if(n.u8(0x7d68bcu)?std::uint32_t(c)<=6u:std::uint32_t(c)<=2u){
            eax=n.call(0x4d1cf0u,{n.u8(0x7d68bcu)?online[c]:offline[c]},o);return true;}
        eax=n.call(0x48ee80u,{o+0x27854u,0x5ca08cu});return true;}
    // 4D2710(this): constructor of the rankings screen (vtable 5CADE4; hidden in 4D2680's row): base
    // 48F480, sprites +3C / +150 / +1F0 / +290 / +330 / +3D0 / +470 (465160), list +51C (51E080), texts
    // +273C8 / +27854 (48E590); +8 = 0x27, +512 / +514 = 0.
    case 0x4d2710u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cade4u);
        for(const std::uint32_t at:{0x3cu,0x150u,0x1f0u,0x290u,0x330u,0x3d0u,0x470u})n.call(0x465160u,{},o+at);
        n.call(0x51e080u,{},o+0x51cu);
        n.call(0x48e590u,{},o+0x273c8u);n.call(0x48e590u,{},o+0x27854u);
        n.p32(o+8u,0x27u);n.p8(o+0x512u,0);n.p8(o+0x514u,0);
        eax=o;return true;}
    // 4E4D60(this): the LAN lobby screen opened (game list): flags / +4450 / [8360D4] / +34 / +3C / +38
    // cleared; the three buttons (table 5CDD44) and the title (80, 132) by 51BF50, the three game
    // panels +13E0 (0x9E4 apart) reset (4E4970), the owner's 440F70(1, 0x1E, 7); [7D68D8] = 0x19;
    // online [8360D4] = 1 and the lobby search 988F40 434B10(0); the +130 window (slot 4, 48D0C0 text
    // 0x39D with colours 699ABC / AC4 / AC8 / ACC, 48CBC0 text 0x299, 48CB00(699AC0, 699AC4, 0.15)); the
    // owner's 442F20(0, 0), bar 440EA0(4, 0x295, -1 x4, 8, 0x296), +214 = 1. AL = 1.
    case 0x4e4d60u:{const std::uint32_t o=k.ecx;
        n.p32(o+0x4494u,0);n.p8(o+0x318cu,0);n.p8(o+0x4498u,0);n.p8(o+0x4444u,0);n.p8(o+0x444cu,0);n.p32(o+0x4450u,0);
        n.p8(0x8360d4u,0);n.p32(o+0x34u,0);n.p32(o+0x3cu,0);n.p32(o+0x38u,0);
        for(std::uint32_t i=0;i<3u;++i){const std::uint32_t t=0x5cdd44u+i*8u;
            n.call(0x51bf50u,{0x2c01bdu,9u,0,n.u32(t),n.u32(t+4u),0xffffffffu},o+0x40u+i*0x3cu);}
        n.call(0x51bf50u,{0x2c0014u,9u,0,0x42a00000u,0x43040000u,0xffffffffu},o+0xf4u);
        for(std::uint32_t i=0;i<3u;++i)n.call(0x4e4970u,{},o+0x13e0u+i*0x9e4u);
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        n.p32(0x7d68d8u,0x19u);
        if(n.u8(0x7d68bcu)){n.p8(0x8360d4u,1u);n.p32(0x7d68d8u,0x19u);n.call(0x434b10u,{0},0x988f40u);}
        const std::uint32_t w=o+0x130u;
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x39du}),0x6255d5u,4u,n.u32(0x699abcu),n.u32(0x699ac4u),n.u32(0x699ac8u),n.u32(0x699accu),8u,0},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x299u})},w);
        n.call(0x48cb00u,{n.u32(0x699ac0u),n.u32(0x699ac4u),0x3e19999au},w);
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
        const std::uint32_t owner=n.call(0x4035f0u,{});
        n.p32(owner+0x214u,1u);
        eax=(owner&0xffffff00u)|1u;return true;}
    // 4D1D50(this, keep, refreshed, page, row, old page size): the rankings cursor restored after the list
    // changed (+34 the row, the +135F4 entry flags 0x144C apart, [691C3C] the cursor, +273C0 the page):
    // online boards other than 3 reset it (row 0, [691C3C] = 5); otherwise on the local / board-3
    // lists with a row: a2 page, a3 row by default; the size-1 page (a4 1) puts the cursor on the
    // title (row 1 -> entry 5) or the footer (row 7 -> entry 0); after a refresh (a1) pages of 6 (a4 6)
    // and 5 (a4 5) are mapped between each other; with a0 and old size 1 the list is rebuilt
    // (51CB70(page, page)); the entry under the cursor marked unless the cursor left the list.
    case 0x4d1d50u:{const std::uint32_t o=k.ecx,keep=k.args[0]&0xffu,refreshed=k.args[1]&0xffu,size=k.args[4];
        std::uint32_t page=k.args[2],row=k.args[3];
        bool off=false;
        const auto reset=[&]{n.p8(o+0x34u,0);n.p8(o+0x26638u,0);n.p32(0x691c3cu,5u);eax=0;return true;};
        const auto store=[&]{
            if(!off)n.p32(o+(row+page)*0x144cu+0x135f4u,1u);
            n.p32(o+0x273c0u,page);n.p32(0x691c3cu,row);
            eax=0;return true;};
        if(!refreshed){
            if(n.u8(0x7d68bcu))return reset();
            const std::uint8_t g=n.u8(o+0x26639u);
            if(g!=3u&&g!=0){eax=0;return true;}
            const std::uint8_t r=n.u8(o+0x34u);
            if(!r){eax=0;return true;}
            if(size==1u){
                if(r==1u){row=5u;n.p8(o+0x26638u,1u);off=true;}
                else if(r==7u){row=0;n.p8(o+0x34u,7u);n.p8(o+0x26638u,2u);off=true;}}
            if(keep&&size==1u&&n.u32(o+0x26b68u)==1u)n.call(0x51cb70u,{page,page},o+0x51cu);
            return store();}
        const bool online=n.u8(0x7d68bcu);
        if(online&&n.u8(o+0x26639u)!=3u)return reset();
        {const std::uint8_t g=n.u8(o+0x26639u);
            if(g!=3u&&(g!=0||online)){eax=0;return true;}}
        const std::uint8_t r=n.u8(o+0x34u);
        if(!r){eax=0;return true;}
        if(size==6u){
            const std::uint32_t e=n.u32(o+0x26b68u);
            if(e==5u&&row==5u){row=4u;n.p8(o+0x34u,1u);}
            if(e==1u&&row==5u){row=4u;n.p8(o+0x34u,2u);}
            return store();}
        if(size!=1u)return store();
        const std::uint32_t e=n.u32(o+0x26b68u);
        if(e==6u){
            page=0;
            if(r==1u)row=5u;
            else if(r==7u){row=0;n.p8(o+0x34u,6u);}}
        if(e==1u){
            const std::uint8_t r2=n.u8(o+0x34u);
            if(r2==1u){row=5u;n.p8(o+0x26638u,1u);off=true;}
            else if(r2==7u){row=0;n.p8(o+0x34u,7u);n.p8(o+0x26638u,2u);off=true;}}
        if(e==5u){
            const std::uint8_t r3=n.u8(o+0x34u);
            if(r3==1u)row=4u;
            else if(r3==7u){row=0;n.p8(o+0x34u,5u);}
            page=0;}
        if(e==1u)n.call(0x51cb70u,{page,page},o+0x51cu);
        return store();}
    // 4E0170(this): the LAN / online join screen opened: +1B60 = 1, the rest of the flags and +34 = 0;
    // the name +1B48 (16 + 1) and host +1B58 (8 + 1) fields emptied into their text boxes +1A30 / +1ABC
    // (4EDCF0), placed at (0x150, [697D74] / + [628074]) with colour FF3F474A (4EDAF0) and 10 characters
    // (4F1CE0); the +74 keyboard 4687C0(0, 60); the owner's 440F70(1, 0x1E, 7); 98AB00 438900(659952),
    // +34 = [98AB18]; the +780 window (48D0C0 texts 0x3D5 / 0x3D8 online [84B21C], else 0x39A / 0x3B2,
    // colours 697D8C.., 8; 48CEF0(1, 0x44)) and its +38 menu (4ECFB0(5CDAF8, 48CA90(1, 0, 0)), at the
    // window's 48CAD0 / 48CAF0 + [5CDB5C], 4ED880(17), 4ED8C0(9), entries 3..5 online else 0..2), +64 =
    // [697D84]. AL = 1.
    case 0x4e0170u:{const std::uint32_t o=k.ecx,name=o+0x1b48u,host=o+0x1b58u,w=o+0x780u,m=o+0x38u;
        n.p8(o+0x1b63u,0);n.p8(o+0x1b60u,1u);n.p32(o+0x34u,0);n.p8(o+0x1b61u,0);n.p8(o+0x1b62u,0);
        for(std::uint32_t i=0;i<0x10u;i+=4u)n.p32(name+i,0);
        n.p8(name+0x10u,0);
        n.call(0x4edcf0u,{name},o+0x1a30u);
        n.p32(host,0);n.p32(host+4u,0);n.p8(host+8u,0);
        n.call(0x4edcf0u,{host},o+0x1abcu);
        n.call(0x4edaf0u,{0x6255d5u,0x150u,std::uint32_t(std::int32_t(n.f32(0x697d74u))),n.u32(0x697d88u),0xff3f474au},o+0x1a30u);
        n.call(0x4f1ce0u,{0xau},o+0x1a30u);
        n.call(0x4edaf0u,{0x6255d5u,0x150u,std::uint32_t(std::int32_t(n.f32(0x697d74u)+n.f32(0x628074u))),n.u32(0x697d88u),0xff3f474au},o+0x1abcu);
        n.call(0x4f1ce0u,{0xau},o+0x1abcu);
        n.call(0x4687c0u,{0,0x42700000u},o+0x74u);
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        n.call(0x438900u,{0x659952u},0x98ab00u);
        n.p32(o+0x34u,n.u32(0x98ab18u));
        const bool online=n.u8(0x84b21cu);
        const std::uint32_t t1=n.call(0x465eb0u,{online?0x3d5u:0x39au});
        const std::uint32_t t2=n.call(0x465eb0u,{online?0x3d8u:0x3b2u});
        n.call(0x48d0c0u,{t1,t2,0,n.u32(0x697d8cu),n.u32(0x697d90u),n.u32(0x697d94u),n.u32(0x697d98u),8u,0},w);
        const std::uint32_t h=n.call(0x48ca90u,{},w);
        n.call(0x4ecfb0u,{0x5cdaf8u,fbits(float(std::int32_t(h))),1u,0,0},m);
        n.call(0x48cef0u,{1u,0x44u},w);
        const float y=st(X87(std::int32_t(n.u32(w+0x12acu)))+X87(n.f32(0x5cdb5cu)));   // 48CAF0 = fild [+12AC]: the exact integer in ST0
        const std::uint32_t x=n.call(0x48cad0u,{},w);
        n.call(0x4ed8a0u,{x,fbits(y)},m);
        n.call(0x4ed880u,{0x41880000u},m);
        n.call(0x4ed8c0u,{9u},m);
        n.p32(o+0x64u,n.u32(0x697d84u));
        for(std::uint32_t i=0;i<3u;++i)eax=n.call(0x4ed9b0u,{(online?3u:0u)+i,0},m);
        eax=(eax&0xffffff00u)|1u;return true;}
    // 458810(car): in a LAN race (mode 0xD / 0x10, not [7DF108] / [7DF109]) the car record a0 is filled
    // from its player's packet (42E030(the listed id of slot a0 +10) + 0x7C): mode 0xD the race
    // state words (+32, +13, +34 / +38 bytes, +48, +58, +260); mode 0x10 also the flags 0x100 / 0x200 /
    // 0x08000000 / 0x70000000 of +4, the position / speed / rotation blocks (+14.., +20.., +2C.., +40..,
    // +4C.., +50, +54, +DBC) and, for a car newly marked (bit 31, +2F0 bit 1 clear), its gear / shift
    // bits in +2F0 with 4F6580(gear) as +2C8 / +2CC, +2D0 / +2F8 = 0, +2D4 = 1; then the 16 bytes +54 to +5C.
    case 0x458810u:{
        eax=0;
        const std::uint32_t mode=n.u32(0x78026cu);
        if((mode!=0xdu&&mode!=0x10u)||n.u8(0x7df108u)||n.u8(0x7df109u))return true;
        const std::uint32_t r=k.args[0];
        const std::uint32_t p=n.call(0x42e030u,{n.u8(0x7df110u+n.u8(r+0x10u))})+0x7cu;
        const auto w16=[&](std::uint32_t to,std::uint32_t from){n.p16(r+to,n.u16(p+from));};
        const auto w32=[&](std::uint32_t to,std::uint32_t from){n.p32(r+to,n.u32(p+from));};
        if(n.u32(0x78026cu)!=0x10u){
            w16(0x32u,0x22u);n.p8(r+0x13u,n.u8(p+0x4cu));
            n.p32(r+0x34u,n.u32(p+0x24u)&0xffu);n.p32(r+0x38u,n.u32(p+0x28u)&0xffu);
            w32(0x48u,0x34u);w32(0x58u,0x44u);w16(0x260u,0x4eu);}
        else{
            for(const std::uint32_t bit:{0x100u,0x200u,0x8000000u,0x70000000u})
                n.p32(r+4u,((n.u32(p)^n.u32(r+4u))&bit)^n.u32(r+4u));
            w32(0x14u,4u);w32(0x18u,8u);w32(0x1cu,0xcu);
            w16(0x2cu,0x1cu);w16(0x2eu,0x1eu);w16(0x30u,0x20u);
            w32(0x20u,0x10u);w32(0x24u,0x14u);w32(0x28u,0x18u);
            w16(0x32u,0x22u);
            w16(0x40u,0x2cu);w16(0x42u,0x2eu);w16(0x44u,0x30u);w16(0x46u,0x32u);
            n.p32(r+0x34u,n.u32(p+0x24u)&0xffu);n.p32(r+0x38u,n.u32(p+0x28u)&0xffu);
            w32(0x48u,0x34u);w16(0x4cu,0x38u);w16(0x4eu,0x3au);w32(0x50u,0x3cu);w32(0x54u,0x40u);
            w32(0xdbcu,0x48u);w32(0x58u,0x44u);
            n.p8(r+0x13u,n.u8(p+0x4cu));w16(0x260u,0x4eu);
            if((n.u32(p)&0x80000000u)&&!(n.u32(r+0x2f0u)&2u)){
                std::uint32_t c=n.u32(r+0x2f0u)|3u;n.p32(r+0x2f0u,c);
                c=((std::uint32_t(std::int32_t(std::int8_t(n.u8(p+0x50u))))<<2^c)&0x7cu)^c;n.p32(r+0x2f0u,c);
                c=((std::uint32_t(std::int32_t(std::int8_t(n.u8(p+0x51u))))<<7^c)&0x380u)^c;n.p32(r+0x2f0u,c);
                const std::uint32_t v=fbits(st(X87(ffrom(n.call(0x4f6580u,{n.u8(p+0x50u)})))));
                n.p32(r+0x2ccu,v);n.p32(r+0x2c8u,v);
                n.pf(r+0x2d0u,0.0f);n.p32(r+0x2d4u,n.u32(0x62806cu));n.pf(r+0x2f8u,0.0f);}}
        for(std::uint32_t i=0;i<0x10u;i+=4u)n.p32(r+0x5cu+i,n.u32(p+0x54u+i));
        return true;}
    // 4E03A0(this): the LAN / online join screen tick. Input slot 0x14 (-1 while a keyboard is open:
    // +1B61 name, +1B62 host). A pending join (+1B63): step +1B64 0 -> 1 and 4DFC30; 1 -> step 4, +4 =
    // 0x16, and when the network is down (4164D0) 4 (answer cleared); other steps end it (returning
    // the step). The +780 window's slot 8; with a keyboard open its text (+74 slot 8) goes to 4E00A0,
    // then 4DFEC0. Input 0 on row 0 / 1 opens the name / host keyboard (+74: slot 4, 468780(6, 0x10) /
    // (4, 8), 4687C0(0, 60), 468870(0x12), 468D70(1)); on row 2 joins (unless 4DFE80 / 4DFE40 refuse
    // -> 4DFEC0): after the LAN search ([7D68CA]) 4DFCF0 and 4DFC30 (step 1 first on LAN), else
    // [7D68D8] = 2, the search 83612C 4942B0, +1B63 = 1, step 0, 4DFCF0. 1 -> +4 = 0x16, step 4,
    // 4DFCF0; 2 / 4 -> the +38 menu up / down and 4DFEC0. EAX 0.
    case 0x4e03a0u:{const std::uint32_t o=k.ecx,kb=o+0x74u;
        const bool typing=n.u8(o+0x1b61u)||n.u8(o+0x1b62u);
        const std::uint32_t in=n.call(n.u32(n.u32(o)+0x14u),{typing?0xffffffffu:1u},o);
        if(n.u8(o+0x1b63u)){
            const std::uint32_t s=n.u32(o+0x1b64u);
            if(s==0){n.p32(o+0x1b64u,1u);eax=n.call(0x4dfc30u,{},o);return true;}
            if(s!=1u){n.p8(o+0x1b63u,0);eax=s;return true;}
            const std::uint32_t down=n.call(0x4164d0u,{});
            n.p32(o+0x1b64u,4u);n.p32(o+4u,0x16u);
            if(down){n.p8(o+0x1b63u,0);eax=4u;return true;}}
        n.call(n.u32(n.u32(o+0x780u)+8u),{},o+0x780u);
        eax=0;
        if(n.u8(o+0x1b61u)||n.u8(o+0x1b62u)){
            n.call(0x4e00a0u,{n.call(n.u32(n.u32(kb)+8u),{},kb)},o);
            n.call(0x4dfec0u,{},o);return true;}
        const auto keyboard=[&](bool name){
            n.p8(o+0x1b61u,0);n.p8(o+0x1b62u,0);
            n.call(n.u32(n.u32(kb)+4u),{},kb);
            n.p8(o+(name?0x1b61u:0x1b62u),1u);
            if(name)n.call(0x468780u,{6u,0x10u},kb);else n.call(0x468780u,{4u,8u},kb);
            n.call(0x4687c0u,{0,0x42700000u},kb);
            n.call(0x468870u,{0x12u},kb);
            n.call(0x468d70u,{1u},kb);};
        switch(in){
        case 0:
            switch(n.u32(o+0x38u)){
            case 0:keyboard(true);return true;
            case 1:keyboard(false);return true;
            case 2:
                if(n.call(0x4dfe80u,{},o)||n.call(0x4dfe40u,{},o)){n.call(0x4dfec0u,{},o);return true;}
                if(n.u8(0x7d68cau)){
                    n.call(0x4dfcf0u,{},o);
                    if(!n.u8(0x84b21cu))n.p32(o+0x1b64u,1u);
                    eax=n.call(0x4dfc30u,{},o);return true;}
                n.p32(0x7d68d8u,2u);
                n.call(0x4942b0u,{},0x83612cu);
                n.p8(o+0x1b63u,1u);n.p32(o+0x1b64u,0);
                n.call(0x4dfcf0u,{},o);
                eax=0;return true;
            default:return true;}
        case 1:n.p32(o+4u,0x16u);n.p32(o+0x1b64u,4u);n.call(0x4dfcf0u,{},o);return true;
        case 2:n.call(0x4ed250u,{},o+0x38u);n.call(0x4dfec0u,{},o);return true;
        case 4:n.call(0x4ed2a0u,{},o+0x38u);n.call(0x4dfec0u,{},o);return true;
        default:return true;}}
    // 4E5330(this): the LAN lobby screen tick: the owner's 442F20(0, 0) and bar 440EA0(4, 0x295, -1 x4,
    // 8, 0x296), 4E4770; while no game is joined ([989318]) the game list refreshed when asked
    // ([8360D4]: 492520(1, 2), 4920E0(2)) and +38 = its count (4920D0); the +130 window's slot 8,
    // nothing until it is shown; a pending answer (+318C) returns +3190. The title +F4 (51BFB0), the
    // settings panel reopened (+4498: 4E44F0), 4E4F00; with the panel open (+444C) its tick 4E4F80
    // (2 closes it -> 0, else its result). Every 300 ticks online the lobby search 988F40
    // 434B10(1). Input: 0 -> select the row +34 (492520(1, 2), 4920E0(2), 492280(row, 0, 2), +4498
    // = 1); 1 -> +3190 = 2, 4E52E0; 2 / 4 -> the row up / down with the 3-row scroll +3C; 3 / 5 ->
    // +3190 = 4, 440DF0(0x20), 4E52E0; 6 / 8 -> the message 0x375 (492690(3, .., -1, 0xA)), 4459F0(0).
    case 0x4e5330u:{const std::uint32_t o=k.ecx,w=o+0x130u;
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
        n.call(0x4e4770u,{},o);
        if(!n.u32(0x989318u)){
            if(n.u8(0x8360d4u)){
                n.call(0x492520u,{1u,2u},0x830d48u);
                n.call(0x4920e0u,{2u},0x830d48u);
                n.p8(0x8360d4u,0);}
            n.p32(o+0x38u,n.call(0x4920d0u,{},0x830d48u));}
        n.call(n.u32(n.u32(w)+8u),{},w);
        eax=0;
        if(!(n.call(0x48cbb0u,{},w)&0xffu))return true;
        if(n.u8(o+0x318cu)){eax=n.u32(o+0x3190u);return true;}
        n.call(0x51bfb0u,{},o+0xf4u);
        if(n.u8(o+0x4498u)){n.p8(o+0x4498u,0);n.call(0x4e44f0u,{},o);}
        n.call(0x4e4f00u,{},o);
        if(n.u8(o+0x444cu)){
            const std::uint32_t r=n.call(0x4e4f80u,{},o);
            if(r==2u){n.p8(o+0x444cu,0);return true;}
            eax=r;return true;}
        {const std::uint32_t t=n.u32(o+0x4494u)+1u;n.p32(o+0x4494u,t);
            if(std::int32_t(t)>0x12c){
                if(n.u8(0x7d68bcu)){n.p8(0x8360d4u,1u);n.call(0x434b10u,{1u},0x988f40u);}
                n.p32(o+0x4494u,0);}}
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 0:
            if(std::int32_t(n.u32(o+0x38u))>0){
                n.call(0x492520u,{1u,2u},0x830d48u);
                n.call(0x4920e0u,{2u},0x830d48u);
                n.call(0x492280u,{n.u32(o+0x34u),0,2u},0x830d48u);
                n.p8(o+0x4498u,1u);}
            return true;
        case 1:n.p32(o+0x3190u,2u);n.call(0x4e52e0u,{},o);return true;
        case 2:{const std::int32_t a=std::int32_t(n.u32(o+0x34u));
            if(a>0){n.p32(o+0x34u,std::uint32_t(a-1));
                if(a-1<std::int32_t(n.u32(o+0x3cu))&&a-1>=0)n.p32(o+0x3cu,n.u32(o+0x3cu)-1u);}
            return true;}
        case 3:case 5:n.p32(o+0x3190u,4u);n.call(0x440df0u,{0x20u},o);n.call(0x4e52e0u,{},o);return true;
        case 4:{const std::int32_t c=std::int32_t(n.u32(o+0x38u)),a=std::int32_t(n.u32(o+0x34u));
            if(a<c-1){n.p32(o+0x34u,std::uint32_t(a+1));
                const std::int32_t b=std::int32_t(n.u32(o+0x3cu));
                if(a+1>=3&&b<c-3&&b<0x64)n.p32(o+0x3cu,std::uint32_t(b+1));}
            return true;}
        case 6:case 8:
            n.call(0x492690u,{3u,n.call(0x465eb0u,{0x375u}),0xffffffffu,0xau});
            n.call(0x4459f0u,{0},n.call(0x4035f0u,{}));
            return true;
        default:return true;}}
    // 4DB740(this): the online rankings screen tick (4D2820's online twin: rows +34, page +38, entry
    // flags +1311C.. 0x144C apart, cursor byte [694099], mark +26160). A pending answer (+3D) returns
    // +40; the owner's 442F20(0, 0); offline -> +40 = 2, +3D = 1. The +270A0 cursor icon and the button
    // bar (online board button 48FB40(board, 1, 1)); the menu +26EE8 (51BE30); the upload result /
    // "uploading" dots on +27144 as 4D2820 (4DB270 when done); 4DB610. Input (slot 0x14(1)): 6 / 8 ->
    // the filter (51F460, 4DB320) and the bar; 0 -> on row 1 the next page (5, 4DB1E0) / on row 7 the
    // previous one; 1 -> back (+40 = 2, +3D = 1); 2 / 4 -> the cursor down / up as 4D2820.
    case 0x4db740u:{const std::uint32_t o=k.ecx,list=o+0x44u;
        if(n.u8(o+0x3du)){eax=n.u32(o+0x40u);return true;}
        n.call(0x442f20u,{0,0},n.call(0x4035f0u,{}));
        if(!n.u8(0x7d68bcu)){n.p32(o+0x40u,2u);n.p8(o+0x3du,1u);eax=0;return true;}
        const auto board=[&]{return std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x26161u))));};
        const auto bar=[&](bool full,std::uint32_t b2){
            const std::uint32_t owner=n.call(0x4035f0u,{});
            const std::uint32_t v=n.call(0x48fb40u,{board(),1u,b2},0x659930u);
            if(full)n.call(0x440ea0u,{4u,0x295u,0x10u,v,0xffffffffu,0xffffffffu,8u,0x296u},owner);
            else n.call(0x440ea0u,{0xffffffffu,0xffffffffu,0x10u,v,0xffffffffu,0xffffffffu,8u,0x296u},owner);};
        const auto cell=[&](std::int32_t i){return o+std::uint32_t(i)*0x144cu+0x1311cu;};
        const auto cursor=[&]{return std::int32_t(std::int8_t(n.u8(0x694099u)));};
        const auto finish=[&]{n.call(0x51ec80u,{},list);eax=0;return true;};
        {const std::uint32_t s=o+0x270a0u;
            if(!n.u8(o+0x34u)){
                if(n.u32(o+0x270a8u)==0xffffffffu){
                    n.call(0x465860u,{0x4400ccu,1u,1u,4u,0,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},s);
                    n.call(0x465970u,{},s);
                    bar(false,1u);}}
            else{
                if(n.u32(o+0x270a8u)!=0xffffffffu)n.call(0x465250u,{},s);
                bar(true,1u);}
            n.call(0x4659f0u,{},s);}
        n.call(0x51be30u,{},o+0x26ee8u);
        if(n.u8(o+0x27140u)){
            const std::uint32_t t=o+0x27144u;
            if(n.call(0x494040u,{},0x65f0c0u)&0xffu){
                n.p8(o+0x27140u,0);
                n.call(0x4db270u,{},o);
                if(n.call(0x4940b0u,{},0x65f0c0u)&0xffu)n.call(0x48ee80u,{t,n.call(0x465eb0u,{0x42bu})});
                else n.call(0x48ee80u,{t,0x6255d5u});}
            else{
                FrameGuardN f(n,0x10);const std::uint32_t dots=f.at;
                const std::uint32_t clock=n.u32(0x842110u);
                n.call(0x5802ddu,{dots,0x6255d5u});
                if(X87(ffrom(clock))-X87(n.f32(o+0x275d0u))>X87(n.f32(0x6282d4u))){
                    n.call(0x48ee80u,{t,0x6255d5u});
                    const std::int32_t c=std::int32_t(n.u32(o+0x275d4u));
                    n.p32(o+0x275d4u,c>=3?0u:std::uint32_t(c+1));
                    const std::int32_t d=std::int32_t(n.u32(o+0x275d4u));
                    std::uint32_t end=0;
                    if(d>0){for(std::int32_t i=0;i<d;++i)n.p8(dots+std::uint32_t(i),'.');end=std::uint32_t(d);}
                    n.p8(dots+end,0);
                    n.call(0x48ee80u,{t,0x624ce8u,n.call(0x465eb0u,{0x42au}),dots});
                    n.p32(o+0x275d0u,clock);}}}
        n.call(0x4db610u,{},o);
        const auto online_board=[&]{const std::uint8_t g=n.u8(o+0x26161u);return n.u8(0x7d68bcu)&&(g==0||g==4u||g==6u||g==5u);};
        switch(n.call(n.u32(n.u32(o)+0x14u),{1u},o)){
        case 6:case 8:{
            if(n.call(0x51f460u,{n.u8(o+0x38u),n.u8(0x7d68bcu),1u,1u,0},list)&0xffu)n.call(0x4db320u,{},o);
            const std::uint8_t r=n.u8(o+0x34u);
            bar(r==1u||r==7u,1u);
            return finish();}
        case 0:{
            const std::uint8_t r=n.u8(o+0x34u);
            if(!r)return finish();
            const auto reset_list=[&](bool reset_board){
                n.call(0x51c600u,{},list);n.call(0x51c440u,{1u,0},list);
                if(reset_board&&n.u8(o+0x26161u)==6u){n.p8(o+0x26161u,0);bar(true,0);}};
            if(r==1u){
                if(n.u8(0x7d68bcu)){
                    const std::uint8_t g=n.u8(o+0x26161u);
                    if(g==0||g==6u){
                        if(!(std::int32_t(n.u32(o+0x38u)+5u)>=std::int32_t(n.u32(0x672e00u))||(g==6u&&!n.u32(0x672ddcu)))){
                            reset_list(true);
                            n.call(0x4db1e0u,{n.u32(o+0x38u)+5u,5u},o);
                            n.p32(o+0x38u,n.u32(o+0x38u)+5u);}}
                    else if((g==4u||g==5u)&&std::int32_t(n.u32(0x672ddcu))>=5){
                        reset_list(false);
                        n.call(0x4db1e0u,{n.u32(o+0x38u)+5u,5u},o);
                        n.p32(o+0x38u,n.u32(o+0x38u)+5u);}}
                n.p8(o+0x26160u,1u);
                return finish();}
            if(r!=7u||std::int32_t(n.u32(o+0x38u))<=0)return finish();
            if(n.u8(0x7d68bcu)){
                const std::uint8_t g=n.u8(o+0x26161u);
                if(g==0||g==6u||g==4u||g==5u){
                    reset_list(g==0||g==6u);
                    n.p32(o+0x38u,n.u32(o+0x38u)-5u);
                    if(std::int32_t(n.u32(o+0x38u))<0)n.p32(o+0x38u,0);
                    n.call(0x4db1e0u,{n.u32(o+0x38u),5u},o);}}
            n.p8(o+0x26160u,2u);
            return finish();}
        case 1:n.p32(o+0x40u,2u);n.p8(o+0x3du,1u);return finish();
        case 2:{
            const bool on=online_board();
            const std::uint8_t r=n.u8(o+0x34u);
            switch(std::int8_t(r)){
            case 0:n.call(0x4249f0u,{1u});n.p8(o+0x34u,std::uint8_t(n.u8(o+0x34u)+1u));n.p8(o+0x26160u,1u);return finish();
            case 1:n.call(0x4249f0u,{1u});n.p8(o+0x34u,7u);n.p8(o+0x26160u,2u);return finish();
            case 2:case 3:case 4:case 5:{
                std::int8_t a=std::int8_t(n.u8(0x694099u));
                n.p8(o+0x26160u,0);
                const std::int32_t base=on?0:std::int32_t(n.u32(o+0x38u));
                if(a>0){
                    n.p32(cell(base+a),0);
                    --a;n.p8(0x694099u,std::uint8_t(a));
                    n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+a),1u);}
                n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+a),1u);
                n.p8(o+0x34u,std::uint8_t(n.u8(o+0x34u)+1u));
                return finish();}
            case 6:
                n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+cursor()),0);
                n.p8(o+0x34u,std::uint8_t(n.u8(o+0x34u)+1u));n.p8(o+0x26160u,2u);
                return finish();
            default:return finish();}}
        case 4:{
            const bool on=online_board();
            const std::uint8_t r=n.u8(o+0x34u);
            switch(std::int8_t(r)){
            case 1:n.p8(o+0x34u,std::uint8_t(r-1u));n.call(0x4249f0u,{1u});n.p8(o+0x26160u,0);return finish();
            case 2:
                n.p8(o+0x34u,std::uint8_t(r-1u));n.p8(o+0x26160u,1u);
                n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+cursor()),0);
                return finish();
            case 3:case 4:case 5:case 6:{
                n.p8(o+0x26160u,0);
                if(on&&std::int32_t(std::int8_t(r))<=std::int32_t(7u-n.u32(0x672ddcu))){
                    n.p8(o+0x26160u,1u);n.p8(o+0x34u,1u);
                    n.p32(cell(cursor()),0);
                    return finish();}
                std::int8_t a=std::int8_t(n.u8(0x694099u));
                if(a<4){
                    n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+a),0);
                    ++a;
                    n.p8(0x694099u,std::uint8_t(a));
                    n.p32(cell((on?0:std::int32_t(n.u32(o+0x38u)))+a),1u);}
                n.p32(cell(std::int32_t(n.u32(o+0x38u))+a),1u);
                n.p8(o+0x34u,std::uint8_t(n.u8(o+0x34u)-1u));
                return finish();}
            case 7:n.call(0x4249f0u,{1u});n.p8(o+0x34u,1u);n.p8(o+0x26160u,1u);return finish();
            default:return finish();}}
        default:return finish();}}
    // 45A310: the LAN race start handshake ([7DF34C] the role, none -> 1), states [7EDF98]: 0 -> the
    // join request (47F110 with the 0x5C-byte record: role, [680AD4], team [7DF10B], ids C500 / 6829 /
    // 5A4742, 1, [63E0B4] / [63E0B8], car [7DF10C]) when the link is up (42E020) -> 1, else wait 600
    // ticks in 2; 1 -> poll the answer (47F110(&status)): none -> 2; status 0 -> wait 300 in 3; else
    // count +1; 2 -> show the link error (455010 with the flags of 42E0A0, kept in [7EDFA0]) until the
    // timer ends, then 42E060 and state 0; 3 -> the team / player counts [7DF10B] / [7DF10A] taken
    // (a lone player clears the role), 4550F0, state 4 when the timer ends; 4 -> the players / cars
    // looked up (42E050 / 42E030 into 7DD13C 7F1888 7F1884 7F1930 7E16C0 7DECE0), flags reset, 455730,
    // state 5 with 10 ticks; 5 -> after 10 checks of the car records (458D10) state 6; 6 -> 1 once
    // the courses agree (455A00). EAX 0 otherwise.
    case 0x45a310u:{
        // 455010 (ESI = the link error flags of 42E0A0): the error message box (42CA60(0), 42CCB0(5),
        // 42CB90(3, 0xB), 42CCE0(5A916C), 42CB90(3, 0xE)) with one line per flag (the timeout
        // [680AD4] for 0x100000, 0x2000000 / 0x20000000 / 0x10000000 / 0x40000000 / 0x200000 / 0x80000
        // texts 5A9148..5A90DC). The original also compares a local 49A650 never fills (an empty debug
        // getter) with the timeout: taken as 0 here.
        const auto link_error_455010=[&](std::uint32_t flags){
            FrameGuardN f(n,0x5c);
            n.call(0x49a650u,{f.at});
            n.call(0x42ca60u,{0});n.call(0x42ccb0u,{5u});n.call(0x42cb90u,{3u,0xbu});n.call(0x42cce0u,{0x5a916cu});n.call(0x42cb90u,{3u,0xeu});
            const std::int32_t timeout=std::int32_t(n.u32(0x680ad4u));
            if(0>timeout||(flags&0x100000u))n.call(0x42cce0u,{0x5a915cu,std::uint32_t(timeout)});
            static const std::uint32_t lines[][2]={{0x2000000u,0x5a9148u},{0x20000000u,0x5a9130u},{0x10000000u,0x5a9114u},{0x40000000u,0x5a9100u},{0x200000u,0x5a90f0u},{0x80000u,0x5a90dcu}};
            for(const auto& l:lines)if(flags&l[0])n.call(0x42cce0u,{l[1]});};
        const std::uint32_t role=n.u32(0x7df34cu);
        if(!role){eax=1u;return true;}
        eax=0;
        switch(n.u32(0x7edf98u)){
        case 0:
            n.p32(0x7edfa0u,0);n.p32(0x7edfa4u,0);n.p32(0x7edf9cu,role!=1u?1u:0u);
            if(n.call(0x42e020u,{})){
                FrameGuardN f(n,0x5c);const std::uint32_t r=f.at;
                for(std::uint32_t i=0;i<0x5cu;i+=4u)n.p32(r+i,0);
                n.p32(r,n.u32(0x7edf9cu));n.p32(r+4u,n.u32(0x680ad4u));
                n.p32(r+8u,std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7df10bu)))));
                n.p32(r+0x28u,n.u32(0x63e0b4u));
                n.p32(r+0x18u,0xc500u);n.p32(r+0x1cu,0x6829u);n.p32(r+0x20u,0x5a4742u);n.p32(r+0x24u,1u);
                n.p32(r+0x2cu,n.u32(0x63e0b8u));
                n.p32(r+0x50u,std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7df10cu)))));
                n.call(0x47f110u,{r});
                n.p32(0x7edf98u,1u);return true;}
            n.p32(0x7edfa8u,0x258u);n.p32(0x7edf98u,2u);return true;
        case 1:{
            FrameGuardN f(n,4);n.p32(f.at,0);
            if(!n.call(0x47f110u,{f.at})){n.p32(0x7edfa8u,0x258u);n.p32(0x7edf98u,2u);return true;}
            if(!n.u32(f.at)){n.p32(0x7edfa8u,0x12cu);n.p32(0x7edf98u,3u);return true;}
            n.p32(0x7edfa4u,n.u32(0x7edfa4u)+1u);return true;}
        case 2:{
            const std::uint32_t flags=n.call(0x42e0a0u,{});
            n.p32(0x7edfa0u,flags);
            link_error_455010(flags);
            const std::int32_t t=std::int32_t(n.u32(0x7edfa8u))-1;n.p32(0x7edfa8u,std::uint32_t(t));
            if(t>0)return true;
            n.call(0x42e060u,{});n.p32(0x7edf98u,0);return true;}
        case 3:{
            // the counts come from a local the empty 49A650 never fills: 0 here
            FrameGuardN f(n,0x10);for(std::uint32_t i=0;i<0x10u;i+=4u)n.p32(f.at+i,0);
            n.call(0x49a650u,{f.at});
            const std::uint8_t players=n.u8(f.at+4u),team=n.u8(f.at+8u);
            n.p8(0x7df10bu,team);n.p8(0x7df10au,players);
            if(players==1u)n.p32(0x7df34cu,0);
            n.call(0x4550f0u,{});
            const std::int32_t t=std::int32_t(n.u32(0x7edfa8u))-1;n.p32(0x7edfa8u,std::uint32_t(t));
            if(t<=0)n.p32(0x7edf98u,4u);
            return true;}
        case 4:
            n.p32(0x7dd13cu,n.call(0x42e050u,{}));
            n.p32(0x7f1888u,n.call(0x42e050u,{}));
            n.p32(0x7f1884u,n.call(0x42e030u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7df10bu))))}));
            n.p32(0x7f1930u,n.call(0x42e030u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7df10bu))))}));
            n.p32(0x7e16c0u,n.call(0x42e030u,{0}));
            n.p32(0x7dece0u,n.call(0x42e030u,{0xffffffffu}));
            n.p8(0x7df1bcu,0);n.p8(0x7df1bdu,0);n.p8(0x7df10eu,0);n.p32(0x7de38cu,0);n.p32(0x7ee20cu,0);n.p8(0x7df109u,0);n.p8(0x7df10du,1u);
            n.call(0x455730u,{});
            n.p32(0x7edf98u,5u);n.p32(0x7edfacu,0xau);return true;
        case 5:
            if(n.call(0x458d10u,{})){
                const std::int32_t t=std::int32_t(n.u32(0x7edfacu))-1;n.p32(0x7edfacu,std::uint32_t(t));
                if(t<=0)n.p32(0x7edf98u,6u);}
            return true;
        case 6:eax=n.call(0x455a00u,{})?1u:0u;return true;
        default:return true;}}
    // 438AF0(this, name, host): the lobby lookup request 98AB00 started for a named game: the name
    // into +34 (+6A = the same name again) and the host into +45, game -1 (+58), +28 / +29 cleared,
    // 7D68BD = 1; with the Demonware session up: step 1 and the event 1; else failed (438990, 0x2BC).
    case 0x438af0u:{const std::uint32_t o=k.ecx,name=k.args[0],host=k.args[1];
        n.p8(0x7d68bdu,1u);n.p32(o+0x58u,0xffffffffu);
        bool same=true;
        for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(o+0x34u+i);if(c!=n.u8(name+i)){same=false;break;}if(!c)break;}
        n.p8(o+0x6au,same?1u:0u);
        for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(name+i);n.p8(o+0x34u+i,c);if(!c)break;}
        for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(host+i);n.p8(o+0x45u+i,c);if(!c)break;}
        n.p8(o+0x28u,0);n.p8(o+0x29u,0);
        const std::uint32_t m=n.u32(0x98a6fcu);
        if(m&&n.u32(m+8u)){
            n.p32(o+0x5cu,0);n.p32(o+0x60u,0);n.p32(o+0x1cu,1u);
            n.call(0x48f8e0u,{},o+4u);n.p32(o+4u,1u);eax=o;return true;}
        eax=n.call(0x438990u,{0x2bcu},0,o);return true;}
    // 4F4FC0(player, score, final): a player's race score (7D68E0 + i * 0x14: +8 score, +C final,
    // +10 counted): unchanged or already final -> nothing; else stored (final flag kept), and unless
    // the hosted session +64 is locked, every final record's counted score moved in its player's
    // car record (453E70(id): +20 + slot * 0x88, +34): the old count removed, the new (score if > 0)
    // added.
    case 0x4f4fc0u:{const std::uint32_t e=0x7d68e0u+k.args[0]*0x14u,v=k.args[1];const bool fin=k.args[2]&0xffu;
        eax=0;
        if(v==n.u32(e+8u)&&(n.u8(e+0xcu)||!fin))return true;
        if(n.u8(e+0xcu)&&!fin)return true;
        n.p32(e+8u,v);
        if(fin)n.p8(e+0xcu,1u);
        if(n.u8(n.u32(0x7d68acu)+0x64u))return true;
        std::array<std::uint32_t,32> car{};
        for(std::int32_t i=0;i<std::int32_t(n.u32(n.u32(0x7d68acu)+0x60u))&&i<32;++i){
            const std::uint32_t r=0x7d68e0u+std::uint32_t(i)*0x14u;
            car[std::size_t(i)]=0;
            const std::uint32_t p=n.call(0x453e70u,{n.u16(r)&0xfffcu});
            if(p&&n.u8(r+0xcu)){
                const std::uint32_t q=(n.u8(r)&3u)*0x88u+p+0x20u;
                n.p32(q+0x34u,n.u32(q+0x34u)-n.u32(r+0x10u));
                car[std::size_t(i)]=q;}}
        for(std::int32_t i=0;i<std::int32_t(n.u32(n.u32(0x7d68acu)+0x60u))&&i<32;++i){
            const std::uint32_t q=car[std::size_t(i)];
            if(!q)continue;
            const std::uint32_t r=0x7d68e0u+std::uint32_t(i)*0x14u;
            const std::int32_t s=std::int32_t(n.u32(r+8u));
            const std::uint32_t add=s>0?std::uint32_t(s):0u;
            n.p32(r+0x10u,add);
            n.p32(q+0x34u,n.u32(q+0x34u)+add);}
        return true;}
    // 4CF980(this, rank, score) / 4DB1E0(this, rank, score): the online ranking upload of a
    // finished race: the record table 65F0C0 reset (4940D0); 4CF980 first adds the own row (48F990 on
    // the frontend owner's profile 535EF0: the car class / transmission bits of +208, then 493C10(1,
    // that, the time +EC, ..., the course +3D3)); then, for the board kinds 0 / 5 / 4 / 6 of the
    // screen's mode (+264F9 / +26161), the request 493DE0(row or 0xE7, 1 / 4 / 2 / 3, rank + 1,
    // score); the screen's sent flag (+27284 / +27140) and 7D68D8 = 0x1C; the next request sent
    // (493E50).
    case 0x4cf980u:case 0x4db1e0u:{const std::uint32_t o=k.ecx;
        const bool own=k.pc==0x4cf980u;
        n.call(0x4940d0u,{},0x65f0c0u);
        std::uint32_t first=0xe7u;
        if(own){
            const std::uint32_t p=n.call(0x535ef0u,{},n.call(0x4035f0u,{}));
            const std::uint32_t time=n.u32(o+0xecu);
            const std::uint32_t q=n.call(0x535ef0u,{},n.call(0x4035f0u,{}));
            const std::uint32_t trans=n.u32(p+0x208u)&3u,cls=(n.u32(q+0x208u)>>5)&7u;
            const std::uint32_t row=n.call(0x48f990u,{cls,0},0x659930u);
            first=n.call(0x493c10u,{1u,row,time,trans,0xffffffffu,n.u8(o+0x3d3u)},0x65f0c0u);}
        std::uint32_t kind=0;
        switch(n.u8(o+(own?0x264f9u:0x26161u))){case 0:kind=1u;break;case 5:kind=4u;break;case 4:kind=2u;break;case 6:kind=3u;break;default:break;}
        if(kind)n.call(0x493de0u,{first,kind,k.args[0]+1u,k.args[1]},0x65f0c0u);
        n.p8(o+(own?0x27284u:0x27140u),1u);
        n.p32(0x7d68d8u,0x1cu);
        eax=n.call(0x493e50u,{},0x65f0c0u);return true;}
    // 4933A0(this): the network menu laid out: 10 cells (+AA0, 0x8C apart) at x 320 from y = the title
    // box's bottom (48CAE0 - [6281CC], _ftol2) + 240 + [5C1C68]; each option row (+9D8 + i * 0x14)
    // shows its choice text (4461D0 / 465EB0, 446220(320, y, 0x97); written by 4EDCF0 when +1018)
    // and is drawn (4EDB90), y += 17; row 3, row 5 for choice 0x11A of +A28 and row 7 for 0x18F /
    // 0x18E of +A50 are skipped. Then +1018 = 0, the arrow sprite +4AC (465250, 465860(0x440066,
    // 0x2E or 0x2D by +22CC, .., 9, 1, -82, 120, 1, 1, 1, 0), 465970) moved to (-82, |[5C1C60]| +
    // y - 240 as _ftol2), 4659F0; the help panel +54C at (238, that + 240); +9CC = 12.
    case 0x4933a0u:{const std::uint32_t o=k.ecx;
        const std::uint32_t top=ftol(X87(ffrom(n.call(0x48cae0u,{},o+0x101cu)))-X87(n.f32(0x6281ccu)));
        std::uint32_t y=std::uint32_t(cvtt_ss(float(std::int32_t(top+0xf0u))+n.f32(0x5c1c68u)));
        for(std::uint32_t i=0;i<10u;++i){
            const std::uint32_t cell=o+0xaa0u+i*0x8cu;
            n.call(0x4edcc0u,{0x140u,y},cell);
            if(i==3u)continue;
            if(i==5u&&n.call(0x4461d0u,{},o+0xa28u)==0x11au)continue;
            if(i==7u&&(n.call(0x4461d0u,{},o+0xa50u)==0x18fu||n.call(0x4461d0u,{},o+0xa50u)==0x18eu))continue;
            const std::uint32_t list=o+0x9d8u+i*0x14u;
            const std::uint32_t text=n.call(0x465eb0u,{n.call(0x4461d0u,{},list)});
            n.call(0x446220u,{0x140u,y,0x97u},list);
            if(n.u8(o+0x1018u))n.call(0x4edcf0u,{text},cell);
            n.call(0x4edb90u,{},cell);
            y+=0x11u;}
        const std::uint32_t e=o+0x4acu;
        n.p8(o+0x1018u,0);
        n.call(0x465250u,{},e);
        const std::uint32_t frame=n.u8(o+0x22ccu)?0x2eu:0x2du;
        n.call(0x465860u,{0x440066u,frame,frame,9u,1u,0xc2a40000u,0x42f00000u,0x3f800000u,0x3f800000u,0x3f800000u,0},e);
        n.call(0x465970u,{},e);
        double d;{const std::uint64_t b=std::uint64_t(n.u32(0x5c1c60u))|std::uint64_t(n.u32(0x5c1c64u))<<32;std::memcpy(&d,&b,8);}
        const std::uint32_t v=ftol(driving::x87_abs(X87(d))+X87(std::int32_t(y-0xf0u)));
        n.call(0x4653c0u,{0xc2a40000u,fbits(float(std::int32_t(v))),0,0},e);
        n.call(0x4659f0u,{},e);
        n.call(0x48e530u,{0x436e0000u,fbits(float(std::int32_t(v+0xf0u)))},o+0x54cu);
        n.p32(o+0x9ccu,0xcu);
        eax=0;return true;}
    // 4C6DC0(this): an online message screen opened (+8 = 0x13): the message [68DC70] kept in
    // 0x1F4..0x1F6 (else 0x1F4); the box +70 reset (+4) and set (48D0C0("", the text, 0, the frame
    // 68DC74..68DC80, 5, 0)); the list +34 placed from the box's height (48CA90(1, 0, 0) as a float,
    // 4ECFB0(5C9908, it)), at (48CAD0, 48CAE0 + [5B4354]) (4ED8A0), 4ED880(17.0), 4ED8C0(7), its rows
    // the texts 0x1F3 (message 0x1F4) or 0x1F1 and 0x1F2 (4ED160(text, 0)); the record table 65F0C0
    // reset (4940D0); AL = 1.
    case 0x4c6dc0u:{const std::uint32_t o=k.ecx,box=o+0x70u,list=o+0x34u;
        const std::int32_t m=std::int32_t(n.u32(0x68dc70u));
        n.p32(o+8u,0x13u);
        if(m<0x1f4||m>0x1f6)n.p32(0x68dc70u,0x1f4u);
        n.call(n.u32(n.u32(box)+4u),{},box);
        const std::uint32_t f0=n.u32(0x68dc74u),f1=n.u32(0x68dc78u),f2=n.u32(0x68dc7cu),f3=n.u32(0x68dc80u);
        n.call(0x48d0c0u,{0x6255d5u,n.call(0x465eb0u,{n.u32(0x68dc70u)}),0,f0,f1,f2,f3,5u,0},box);
        const std::uint32_t h=n.call(0x48ca90u,{},box);
        n.call(0x4ecfb0u,{0x5c9908u,fbits(float(std::int32_t(h))),1u,0,0},list);
        n.p8(o+0x47u,0);
        const float ya=st(X87(ffrom(n.call(0x48cae0u,{},box)))+X87(n.f32(0x5b4354u)));
        const float xb=ffrom(n.call(0x48cad0u,{},box));
        n.call(0x4ed8a0u,{fbits(xb),fbits(ya)},list);
        n.call(0x4ed880u,{0x41880000u},list);
        n.call(0x4ed8c0u,{7u},list);
        if(n.u32(0x68dc70u)==0x1f4u)n.call(0x4ed160u,{n.call(0x465eb0u,{0x1f3u}),0},list);
        else{
            n.call(0x4ed160u,{n.call(0x465eb0u,{0x1f1u}),0},list);
            n.call(0x4ed160u,{n.call(0x465eb0u,{0x1f2u}),0},list);}
        n.call(0x4940d0u,{},0x65f0c0u);
        eax=1u;return true;}
    // 4DF8E0(this): the tick of the online game screen (vtable 5CDAE4): a pending step (+2710 set):
    // step 0 -> 1 and 4DF660; step 1 -> the event 0x16 and, when 4164D0 answers, step 4 (done); other
    // steps clear the pending flag. Then the input (slot 0x14(1)): with the question box +1324 open
    // (+2718) its answer (4DF7B0): yes -> closed and, when hosting (7D68CA), 4DF6A0 then step 1 and
    // 4DF660, else the service 83612C's 4942B0 (7D68D8 = 2), 4DF6A0, step 0; no -> closed; without it
    // 0 asks to join the game [+34] (text 0x46C with its name 7C205C + i * 0x10 into +2610, 4DF6C0),
    // 1 backs out (event 0x16, step 4, 4DF6A0), 2 / 4 move the list +34 (4ED250 / 4ED2A0).
    case 0x4df8e0u:{const std::uint32_t o=k.ecx;
        eax=0;
        const auto restart=[&]{n.p32(o+0x2714u,1u);eax=n.call(0x4df660u,{},o);};
        if(n.u8(o+0x2710u)){
            const std::uint32_t st=n.u32(o+0x2714u);
            if(st==0){restart();return true;}
            if(st!=1u){n.p8(o+0x2710u,0);eax=st;return true;}
            const std::uint32_t r=n.call(0x4164d0u,{});
            n.p32(o+4u,0x16u);
            n.p32(o+0x2714u,4u);
            if(r){n.p8(o+0x2710u,0);eax=4u;return true;}}
        const std::uint32_t in=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        if(n.u8(o+0x2718u)){
            const std::uint32_t r=n.call(0x4df7b0u,{in},o+0x1324u);
            if(r==1u){
                n.p8(o+0x2718u,0);
                if(n.u8(0x7d68cau)){n.call(0x4df6a0u,{},o);restart();return true;}
                n.p32(0x7d68d8u,2u);
                n.call(0x4942b0u,{},0x83612cu);
                n.call(0x4df6a0u,{},o);
                n.p32(o+0x2714u,0);return true;}
            if(r==2u)n.p8(o+0x2718u,0);
            return true;}
        switch(in){
        case 0:{
            const std::uint32_t name=0x7c205cu+(n.u32(o+0x34u)<<4);
            n.call(0x5802ddu,{o+0x2610u,n.call(0x465eb0u,{0x46cu}),name});
            n.call(0x4df6c0u,{o+0x2610u},o+0x1324u);
            n.p8(o+0x2718u,1u);break;}
        case 1:n.p32(o+4u,0x16u);n.p32(o+0x2714u,4u);n.call(0x4df6a0u,{},o);break;
        case 2:n.call(0x4ed250u,{},o+0x34u);break;
        case 4:n.call(0x4ed2a0u,{},o+0x34u);break;
        default:break;}
        eax=0;return true;}
    // ---- game functions owned by the rewrite thread (bulk-only until now) ----
    // 481760(this): +5808 (the selected entry).
    case 0x481760u:eax=n.u32(k.ecx+0x5808u);return true;
    // 4EF4F0(points): the running total [84BCF8] += points.
    case 0x4ef4f0u:n.p32(0x84bcf8u,n.u32(0x84bcf8u)+k.args[0]);eax=k.args[0];return true;
    // 4FE290(this): the result screen's medal sprite +5D28 for the entry +5808 from the table of the
    // mode +74 (0: 5E0D40, 2: 5E0D78, else 5E0D5C, kept in [850B98]): 465860(sprite, -1, -1, 4, 1, 0,
    // 0, 1, 1, 1, 0), 465970; its timer +7624 = 0.0, +7628 = 1.
    case 0x4fe290u:{const std::uint32_t o=k.ecx,spr=o+0x5d28u;
        const std::uint32_t mode=n.u32(o+0x74u);
        const std::uint32_t t=mode==0?0x5e0d40u:mode==2u?0x5e0d78u:0x5e0d5cu;
        n.p32(0x850b98u,t);
        n.call(0x465860u,{n.u32(t+n.u32(o+0x5808u)*4u),0xffffffffu,0xffffffffu,4u,1u,0,0,0x3f800000u,0x3f800000u,0x3f800000u,0},spr);
        n.call(0x465970u,{},spr);
        n.p32(o+0x7624u,0);n.p32(o+0x7628u,1u);
        eax=1u;return true;}
    // 4FED60(this = license, course, field, value): one 4-bit field (0..3) of the course's progress
    // word +36E + course * 2 set to value; +3F4 |= 2 (changed).
    case 0x4fed60u:{const std::uint32_t o=k.ecx,w=o+0x36eu+k.args[0]*2u,f=k.args[1];
        n.p8(o+0x3f4u,n.u8(o+0x3f4u)|2u);
        eax=f;
        if(f>3u)return true;
        const std::uint32_t sh=f*4u;
        n.p16(w,std::uint16_t((n.u16(w)&~(0xfu<<sh))|((k.args[2]&0xfu)<<sh)));
        return true;}
    // 500070(this, course): the course's four new results (+3A40 + course * 0x74, a word each, 7 =
    // none) better than the license's (4E9DE0(course, i) on 7C23E0; 7 = none) stored there (4FED60)
    // and scored: the sum of (i + 1) * [6ADE08 + result * 4].
    case 0x500070u:{const std::uint32_t o=k.ecx,c=k.args[0],rows=o+c*0x74u+0x3a40u;
        std::uint32_t total=0;
        for(std::uint32_t i=0;i<4u;++i){
            const std::uint32_t had=n.call(0x4e9de0u,{c,i},0x7c23e0u);
            const std::uint32_t got=n.u32(rows+i*4u);
            if(got==7u||(had!=7u&&std::int32_t(got)<=std::int32_t(had)))continue;
            n.call(0x4fed60u,{c,i,got},0x7c23e0u);
            total+=(i+1u)*n.u32(0x6ade08u+n.u32(rows+i*4u)*4u);}
        eax=total;return true;}
    // 5000E0(this, score courses): the result points: with a0 the 0x42 courses scored (500070),
    // plus the distance +57FC / 10 rounded down to tens; added to [84BCF8] (4EF4F0) and to +580C.
    case 0x5000e0u:{const std::uint32_t o=k.ecx;
        std::uint32_t sum=0;
        if(k.args[0])for(std::uint32_t i=0;i<0x42u;++i)sum+=n.call(0x500070u,{i},o);
        std::int32_t d=std::int32_t(n.u32(o+0x57fcu))/10;
        d-=d%10;
        n.call(0x4ef4f0u,{std::uint32_t(d)+sum});
        eax=n.u32(o+0x580cu)+std::uint32_t(d)+sum;
        n.p32(o+0x580cu,eax);return true;}
    // 430090(ECX = texture set): a loaded texture pack fixed up in place: the pack header [[+18]]
    // into +4, its records (+C = header + [+4] + 0xC, also [95A548]), the texture slots +8 =
    // [95A540] - count * 4 + header, and the pointer tables +14 / +1C and the +14 entries' +4
    // offsets made absolute; [95B25C] (the next texture) = 0.
    case 0x430090u:{const std::uint32_t s=k.ecx,p=n.u32(n.u32(s+0x18u));
        n.p32(s+4u,p);
        const std::uint32_t recs=n.u32(p+4u)+p+0xcu;
        n.p32(s+0xcu,recs);n.p32(0x95a548u,recs);
        n.p32(s+8u,n.u32(0x95a540u)-n.u32(p+8u)*4u+p);
        n.p32(p+0x14u,n.u32(p+0x14u)+p);
        std::uint32_t i=0;
        for(;i<n.u32(n.u32(s+4u)+0x10u);++i){
            const std::uint32_t q=n.u32(s+4u),e=n.u32(q+0x14u)+i*8u+4u;
            n.p32(e,n.u32(e)+q);}
        {const std::uint32_t q=n.u32(s+4u);n.p32(q+0x1cu,n.u32(q+0x1cu)+q);}
        n.p32(0x95b25cu,0);
        eax=i;return true;}
    // 430120(ESI = texture set): the next texture of the pack ([95B25C], record [95A548], 0x14
    // bytes): a typed record (+D) with data (+10 bytes at +4 + the set's +10) created by D3DX
    // (439412(device [89BD60], data, size, &slot +8 + i * 4); a failure logged by 4021B0 with its
    // 536D82 text); AL = 1 once the [[+4] +8] textures are done (or without textures).
    case 0x430120u:{const std::uint32_t s=k.esi;
        const std::uint32_t count=n.u32(n.u32(s+4u)+8u);
        if(!count){eax=1u;return true;}
        const std::uint32_t r=n.u32(0x95a548u);
        if(n.u8(r+0xdu)&&n.u32(r+0x10u)){
            const std::uint32_t hr=n.call(0x439412u,{n.u32(0x89bd60u),n.u32(r+4u)+n.u32(s+0x10u),n.u32(r+0x10u),n.u32(s+8u)+n.u32(0x95b25cu)*4u});
            if(std::int32_t(hr)<0)n.call(0x4021b0u,{0x6270ecu,n.call(0x536d82u,{hr})});
            n.p32(0x95a548u,n.u32(0x95a548u)+0x14u);
            const std::uint32_t i=n.u32(0x95b25cu)+1u;n.p32(0x95b25cu,i);
            eax=i>=n.u32(n.u32(s+4u)+8u)?1u:0u;return true;}
        n.p32(0x95a548u,r+0x14u);
        const std::uint32_t i=n.u32(0x95b25cu)+1u;n.p32(0x95b25cu,i);
        eax=i<count?0u:1u;return true;}
    // 4302C0(this): constructor: base 48D650, vtable 6270F0, +8 = 0x42.
    case 0x4302c0u:{const std::uint32_t o=k.ecx;
        n.call(0x48d650u,{},o);n.p32(o,0x6270f0u);n.p32(o+8u,0x42u);eax=o;return true;}
    // 430310(this): the screen opened: the panel +4D4 reset (+4), +4D0 = 0, +1C05 = 1, placed
    // (48EEE0(150, 200, 490, 300), 48E530(150.0, 200.0), 48EF30(-1)), the title box +960 empty
    // (48D0C0) at (100, 150, 440, 180) style 0x11, the list +38 reset (48E440); AL = 1.
    case 0x430310u:{const std::uint32_t o=k.ecx,panel=o+0x4d4u;
        n.call(n.u32(n.u32(panel)+4u),{},panel);
        n.p32(o+0x4d0u,0);
        n.p8(o+0x1c05u,1u);
        n.call(0x48eee0u,{0x96u,0xc8u,0x1eau,0x12cu},panel);
        n.call(0x48e530u,{0x43160000u,0x43480000u},panel);
        n.call(0x48ef30u,{0xffffffffu},panel);
        n.call(0x48d0c0u,{0x6255d5u,0x6255d5u,0,0x42c80000u,0x43160000u,0x43dc0000u,0x43340000u,0x11u,0},o+0x960u);
        n.call(0x48e440u,{},o+0x38u);
        eax=1u;return true;}
    // 4303C0(this): 48D600, then its +C method; 0.
    case 0x4303c0u:n.call(0x48d600u,{},k.ecx);n.call(n.u32(n.u32(k.ecx)+0xcu),{},k.ecx);eax=0;return true;
    // 433990(this): the address list destroyed (tail jump to 433A00).
    case 0x433990u:eax=n.call(0x433a00u,{},k.ecx);return true;
    // 433AC0(EAX = block): bdFree(block) (an unwind funclet).
    case 0x433ac0u:eax=n.call(0x523200u,{k.eax});return true;
    // 437220(block): bdFree(block) (tail jump to 523200).
    case 0x437220u:eax=n.call(0x523200u,{k.args[0]});return true;
    // 48FB40(filter, wide, own): the label text of a ranking filter: 0 own rank 0x2A5 / the
    // OutRun2SP online board 0x297 or 0x2B2 / else 0x2A6; 1 0x2A8; 2 0x2A6; 3 0x2A5 when wide, else
    // 0x47F; 4 0x2A9; 5 0x2AA; 6 0x2B2 for that board, else 0x47F; 7 0x2B3; 8 0x2B5; 9 0x2B4; 10
    // 0x47F online, else 0x2B2; other filters -1.
    case 0x48fb40u:{
        const auto sp_board=[&]{return (n.u32(n.call(0x535ef0u,{},n.call(0x4035f0u,{}))+0x208u)&0xe0u)==0x80u;};
        switch(k.args[0]){
        case 0:eax=(k.args[2]&0xffu)?0x2a5u:(n.u8(0x84b0f6u)==1u&&sp_board())?(n.u8(0x84b20eu)?0x297u:0x2b2u):0x2a6u;break;
        case 1:eax=0x2a8u;break;
        case 2:eax=0x2a6u;break;
        case 3:eax=(k.args[1]&0xffu)?0x2a5u:0x47fu;break;
        case 4:eax=0x2a9u;break;
        case 5:eax=0x2aau;break;
        case 6:eax=n.u8(0x84b20eu)&&sp_board()&&n.u8(0x84b0f6u)==1u?0x2b2u:0x47fu;break;
        case 7:eax=0x2b3u;break;
        case 8:eax=0x2b5u;break;
        case 9:eax=0x2b4u;break;
        case 10:eax=n.u8(0x7d68bcu)?0x47fu:0x2b2u;break;
        default:eax=0xffffffffu;break;}
        return true;}
