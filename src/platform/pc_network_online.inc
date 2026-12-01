    // ---- the game's online / LAN lobby objects (430000..439FFF, 490000..494FFF): constructors
    // and helpers whose object comes in ESI or EAX (members, included inside struct N) ----

    // Constructors with ESI = the object (the static constructors 594ED0.. and the lobby code call them).
    void ctor_4305f0(std::uint32_t o){event_base_48f910(o);p32(o,0x627bfcu);}
    void ctor_430600(std::uint32_t o){session_base_4545d0(o);p32(o,0x627bc8u);}
    void ctor_4307a0(std::uint32_t o){event_base_48f910(o);p32(o,0x627c3cu);}
    void ctor_430ae0(std::uint32_t o){event_base_48f910(o);p32(o,0x627c4cu);p16(o+0x20u,0xa1ef);p32(o+0x14u,0);}   // port 41455
    void ctor_430ed0(std::uint32_t o){event_object_491ca0(o);p32(o,0x627c58u);}
    void ctor_431350(std::uint32_t o){event_base_48f910(o);for(std::uint32_t k:{0x14u,0x18u,0x20u,0x1cu})p32(o+k,0);p8(o+0x24u,0);p32(o,0x627c6cu);}
    void ctor_432a90(std::uint32_t o){event_base_48f910(o);p32(o,0x627d40u);p32(o+0x14u,0);}
    void ctor_432d00(std::uint32_t o){event_base_48f910(o);for(std::uint32_t k:{0x14u,0x18u,0x1cu,0x20u})p32(o+k,0);p32(o,0x627d50u);}
    void ctor_435b70(std::uint32_t o){session_base_4545d0(o);p32(o,0x627eb8u);p32(o+0xacu,0);}
    void ctor_437260(std::uint32_t o){call(0x5272b0u,{},o);p32(o,0x627eecu);p32(o+4u,0);p32(o+8u,0);p32(o+0xcu,0);}
    void ctor_437e60(std::uint32_t o){event_base_48f910(o);p32(o,0x627fccu);}
    void ctor_438d80(std::uint32_t o){event_base_48f910(o);p32(o,0x628058u);p32(o+0x48u,0);p32(o+0x50u,0);p8(o+0x54u,0);}
    // Destructor bodies with EAX = the object: the base vtable restored.
    void dtor_435b60(std::uint32_t o){p32(o,0x627c08u);}
    void dtor_437e50(std::uint32_t o){p32(o,0x627c30u);}

    // 433300(ESI = reader): one byte read (491860, 2 bytes asked); AL = the current byte of the buffer is 0x12.
    std::uint32_t next_is_12_433300(std::uint32_t o){
        Frame l(*this,4);
        const std::uint32_t r=call(0x491860u,{l(0),2u},o);
        return (r&0xffffff00u)|(u8(u32(o+0xcu)+u32(o))==0x12u?1u:0u);
    }
    // Lobby task requests on the Demonware manager [98A6FC]: the result stored in the object.
    void stats_read_4376a0(std::uint32_t o){   // ESI = query: +24 = [[98A6FC] +9C]->52BF60(0, +18, +1C)
        p32(o+0x24u,call(0x52bf60u,{0,u32(o+0x18u),u32(o+0x1cu)},u32(u32(0x98a6fcu)+0x9cu)));
    }
    void profile_read_436460(std::uint32_t o){   // ESI = request: +20 = [[98A6FC] +98]->52B320(0, +364, 0, 0)
        p32(o+0x20u,call(0x52b320u,{0,u32(o+0x364u),0,0},u32(u32(0x98a6fcu)+0x98u)));
    }
    void stats_write_4377c0(std::uint32_t o){   // EAX = query: +28 = [[98A6FC] +9C]->52BE90(0, +18, +1C), 437580 (ESI = the query) when it failed
        p32(o+0x28u,call(0x52be90u,{0,u32(o+0x18u),u32(o+0x1cu)},u32(u32(0x98a6fcu)+0x9cu)));
        if(!u32(o+0x28u))query_failed_437580(o);
    }
    // 4370E0(EAX = request): state 7, +38C = 0; unless +394, its event set (48F8E0 on +4, then 1).
    void request_done_4370e0(std::uint32_t o){
        p32(o+0x14u,7u);p32(o+0x38cu,0);
        if(!u8(o+0x394u)){call(0x48f8e0u,{},o+4u);p32(o+4u,1u);}
    }
    // 437880(EAX = query): +34 = 0, the +20 reference released, +38 = 0, its event set.
    void query_done_437880(std::uint32_t o){
        p32(o+0x34u,0);
        if(u32(o+0x20u)){release_525f80(u32(o+0x20u));p32(o+0x20u,0);}
        p32(o+0x38u,0);
        call(0x48f8e0u,{},o+4u);p32(o+4u,1u);
    }
    // 438860(EAX = object): the current Demonware session's ([[98A6FC] +8C] +2C, held) two name strings emptied, +28 = 1, +5C = 0.
    void session_names_clear_438860(std::uint32_t o){
        const std::uint32_t s=u32(u32(u32(0x98a6fcu)+0x8cu)+0x2cu);
        if(s)p32(s+4u,u32(s+4u)+1u);
        p8(u32(s+0x64u),0);p8(u32(s+0x68u),0);
        p8(o+0x28u,1u);p32(o+0x5cu,0);
        p32(s+4u,u32(s+4u)-1u);
        if(!u32(s+4u))vcall(s,0,{1u});
    }
    // 437580(ESI = query): the +24 / +20 / +28 references released, its event set with 2 / 0x30 (failed).
    void query_failed_437580(std::uint32_t o){
        release_slot(o+0x24u);release_slot(o+0x20u);release_slot(o+0x28u);
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x30u);
    }
    // 435F70(request) / 437320(query) / 4380A0(ESI) / 494220(ECX): the other static objects' constructors.
    void request_ctor_435f70(std::uint32_t o){event_base_48f910(o);p32(o,0x627ee0u);for(std::uint32_t k=0x18u;k<=0x30u;k+=4)p32(o+k,0);request_reset_435ff0(o);}
    void query_ctor_437320(std::uint32_t o){event_base_48f910(o);p32(o,0x627efcu);for(std::uint32_t k=0x20u;k<=0x30u;k+=4)p32(o+k,0);query_reset_437380(o);}
    void ctor_4380a0(std::uint32_t o){event_base_48f910(o);p32(o+0x14u,0x628004u);p32(o,0x627fecu);p32(o+0x14u,0x627fd8u);
        p32(o+0x2cu,0);p8(o+0x6au,0);p32(o+0x30u,0);p32(o+0x58u,0xffffffffu);}
    void service_ctor_494220(std::uint32_t o){event_base_48f910(o);p32(o+0x14u,0);p8(o+0x1au,0);p8(o+0x18u,0);p32(o+0x24u,0);p32(o,0x5c1c78u);}
    void ctor_490000(std::uint32_t o){event_base_48f910(o);p32(o,0x5c1be8u);p8(o+0x14u,0);}
    // The static constructors (CRT __xc table): each object built, its destructor registered.
    void static_594ed0(){ctor_4305f0(0x988db4u);atexit(0x595520u);}
    void static_594ef0(){ctor_430600(0x988dc8u);atexit(0x595530u);}
    void static_594f10(){ctor_4307a0(0x988e78u);atexit(0x595540u);}
    void static_594f30(){ctor_430ae0(0x988e8cu);atexit(0x595550u);}
    void static_594f50(){ctor_430ed0(0x988eb4u);atexit(0x595560u);}
    void static_594f70(){ctor_431350(0x988ed4u);atexit(0x595570u);}
    void static_594f90(){ctor_432a90(0x988efcu);atexit(0x595580u);}
    void static_594fb0(){ctor_432d00(0x988f1cu);atexit(0x595590u);}
    void static_594fd0(){lobby_433ad0(0x988f40u);atexit(0x5955a0u);}
    void static_595000(){event_object_491ca0(0x98a628u);p32(0x98a628u+0x24u,0);p8(0x98a628u+0x20u,0);p32(0x98a628u,0x627ea4u);atexit(0x5955b0u);}   // 4355D0
    void static_595020(){ctor_435b70(0x98a650u);atexit(0x5955c0u);}
    void static_595040(){request_ctor_435f70(0x98a708u);atexit(0x5955d0u);}
    void static_595060(){query_ctor_437320(0x98aaa0u);atexit(0x5955e0u);}
    void static_595080(){ctor_437e60(0x98aae0u);atexit(0x5955f0u);}
    void static_5950a0(){ctor_4380a0(0x98ab00u);atexit(0x595600u);}
    void static_5950c0(){ctor_438d80(0x98ab70u);atexit(0x595610u);}
    void static_595140(){for(std::uint32_t k=0;k<10u;++k)player_433270(0x7d6958u+k*0x870u);}
    void static_595170(){names_454550(0x7dcbe0u);p32(0x7dd130u,0);}
    void static_5951b0(){for(std::uint32_t k=0;k<0x19u;++k){ones(0x7dbdc8u+k*0x90u-8u,8);ones(0x7dbdc8u+k*0x90u,16);}}
    void static_595230(){ctor_490000(0x830becu);atexit(0x595650u);}
    void static_595290(){service_ctor_494220(0x83612cu);atexit(0x595670u);}
    void static_595490(){for(std::uint32_t k=0;k<0xfau;++k)list_entry_522240(0x85b358u+k*0x2cu);}
    void static_5954b0(){system_call(0,{0x85ded8u,0,0,1u,0xf0000000u});atexit(0x595870u);}   // CryptAcquireContext(&85DED8, 0, 0, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)

    // ---- lot 12 (2): register-argument helpers of the lobby / request state machines ----
    // 439270(ESI = game): the LAN game list entry [98AB18]: name +14 to 7C205C + i * 0x10, host +25 to 7C20DC + i * 8.
    void games_add_439270(std::uint32_t g){
        const std::uint32_t i=u32(0x98ab18u);
        for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(g+0x14u+k);p8(0x7c205cu+i*0x10u+k,c);if(!c)break;}
        for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(g+0x25u+k);p8(0x7c20dcu+i*8u+k,c);if(!c)break;}
    }
    // 437930(EAX = query): state +34 = 2, the +28 reference released, +18 / +1C = the stats slot id
    // [65F0F0], +38 = 0, its event set.
    void query_slot0_437930(std::uint32_t o){
        p32(o+0x34u,2u);release_slot(o+0x28u);
        p32(o+0x18u,u32(0x65f0f0u));p32(o+0x1cu,u32(0x65f0f4u));p32(o+0x38u,0);
        call(0x48f8e0u,{},o+4u);p32(o+4u,1u);
    }
    // 4379B0 / 434E60(ESI = index, EDI = bdArray): &element (4 / 0x50 bytes), the index checked
    // (bdAssert line 0x68 with the texts 627F08 / 627E28).
    std::uint32_t array_at(std::uint32_t arr,std::uint32_t i,std::uint32_t text,std::uint32_t size){
        do{if(i>=u32(arr+8u)){Frame l(*this,0x10);call(0x523fb0u,{call(0x523e40u,{0x627d88u,text,0x68u,0x627e10u},l(0)),0x6255d5u,0x627d5cu});}}while(u8(0x85dea4u));
        return u32(arr)+i*size;
    }
    std::uint32_t at4_4379b0(std::uint32_t arr,std::uint32_t i){return array_at(arr,i,0x627f08u,4u);}
    std::uint32_t at50_434e60(std::uint32_t arr,std::uint32_t i){return array_at(arr,i,0x627e28u,0x50u);}
    // 436510(ESI = request): the leaderboard read (+28 = [[98A6FC] +98]->52B630): by rank +38 / +3C in
    // state 1, else around the rank +368 (sign-extended) for +36C rows; board +364.
    void board_read_436510(std::uint32_t o){
        const std::uint32_t lb=u32(u32(0x98a6fcu)+0x98u);
        if(u32(o+0x14u)==1u)p32(o+0x28u,call(0x52b630u,{u32(o+0x364u),u32(o+0x38u),u32(o+0x3cu),0,0,u32(o+0x36cu)},lb));
        else{const std::uint32_t r=u32(o+0x368u);
            p32(o+0x28u,call(0x52b630u,{u32(o+0x364u),0,0,r,std::int32_t(r)<0?0xffffffffu:0u,u32(o+0x36cu)},lb));}
    }
    // 436190(ESI = request): the +18 reference released, state 9; unless +394 (then [7D68D8] = 0 and
    // just the event set) the event set to 2 / 0x2E (failed).
    void request_failed_436190(std::uint32_t o){
        release_slot(o+0x18u);
        const bool quiet=u8(o+0x394u);
        p32(o+0x14u,9u);
        if(quiet){p32(0x7d68d8u,0);call(0x48f8e0u,{},o+4u);return;}
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x2eu);
    }
    // 436880(ESI = request): +24 = the leaderboard read 52B410(+364, +38, +3C) in state 2, else
    // 52B500(+364, &+40, +360) (the listed users).
    void board_users_436880(std::uint32_t o){
        const std::uint32_t lb=u32(u32(0x98a6fcu)+0x98u);
        if(u32(o+0x14u)==2u)p32(o+0x24u,call(0x52b410u,{u32(o+0x364u),u32(o+0x38u),u32(o+0x3cu)},lb));
        else p32(o+0x24u,call(0x52b500u,{u32(o+0x364u),o+0x40u,u32(o+0x360u)},lb));
    }
    // 4361E0(ESI = request): the +24 / +28 / +2C references released, state 9, the event set to 2 /
    // 0x2E, then the record manager reset (jmp 4940D0).
    std::uint32_t request_cancel_4361e0(std::uint32_t o){
        for(const std::uint32_t at:{0x24u,0x28u,0x2cu})release_slot(o+at);
        p32(o+0x14u,9u);
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x2eu);
        return call(0x4940d0u,{},0x65f0c0u);
    }
    // 431CE0 / 431DB0(EAX = player, dst) and 431D40 / 431E10(ESI = text, EDX = player): the player
    // name (+28) / host (+39) copied out of / into the player, at most 16 characters (+ 0); longer
    // than 17 logs the warning(s) (431BF0); EAX the full length (431D40 / 431E10: 0 without a text).
    std::uint32_t copy_name(std::uint32_t from,std::uint32_t to,std::initializer_list<std::uint32_t> warn){
        std::uint32_t len=0;while(u8(from+len))++len;
        const std::uint32_t n=len<0x10u?len:0x10u;
        movs(to,from,n);p8(to+n,0);
        if(len>0x11u)for(const std::uint32_t w:warn)call(0x431bf0u,{w});
        return len;
    }
    std::uint32_t name_out_431ce0(std::uint32_t p,std::uint32_t dst){return copy_name(p+0x28u,dst,{0x625df8u});}
    std::uint32_t host_out_431db0(std::uint32_t p,std::uint32_t dst){return copy_name(p+0x39u,dst,{0x625df8u});}
    std::uint32_t name_in_431d40(std::uint32_t s,std::uint32_t p){return s?copy_name(s,p+0x28u,{0x627ce8u,0x627cbcu}):0u;}
    std::uint32_t host_in_431e10(std::uint32_t s,std::uint32_t p){return s?copy_name(s,p+0x39u,{0x627c84u,0x627cbcu}):0u;}
    // 4388A0(ESI = handle, address): a finished connect (48C360 = 2) handed to the manager's
    // [98A6FC] +90 (52E380(handle, a0); refused: 48C360 twice on it), the handle released: AL = 1.
    std::uint32_t connected_4388a0(std::uint32_t h,std::uint32_t addr){
        if(!h||call(0x48c360u,{},h)!=2u)return 0;
        const std::uint32_t r=call(0x52e380u,{h,addr},u32(u32(0x98a6fcu)+0x90u));
        if(!(r&0xffu)){call(0x48c360u,{},u32(u32(0x98a6fcu)+0x90u));call(0x48c360u,{},u32(u32(0x98a6fcu)+0x90u));}
        release_525f80(h);
        return 1u;
    }

    // ---- lot 12 (3) ----
    // 432BF0 / 432C80(EAX = request): when the lobby request state [98AB04] is 0 / 1, the manager's
    // [98A6FC] +4 = its session +8C's 526670, and +14 = 526040(0, the own profile (535EF0 on
    // [98A6FC] +C) / the lobby player 7DBDC0 + +18 * 0x90); none -> the event cleared, else set to 1.
    void profile_get(std::uint32_t o,bool slot){
        const std::uint32_t st=u32(0x98ab04u);
        if(st!=0&&st!=1u)return;
        p32(u32(0x98a6fcu)+4u,call(0x526670u,{},u32(u32(0x98a6fcu)+0x8cu)));
        const std::uint32_t who=slot?0x7dbdc0u+u32(o+0x18u)*0x90u:call(0x535ef0u,{},u32(0x98a6fcu)+0xcu);
        const std::uint32_t r=call(0x526040u,{0,who},u32(u32(0x98a6fcu)+4u));
        p32(o+0x14u,r);
        call(0x48f8e0u,{},o+4u);
        if(r)p32(o+4u,1u);
    }
    void own_profile_432bf0(std::uint32_t o){profile_get(o,false);}
    void slot_profile_432c80(std::uint32_t o){profile_get(o,true);}
    // 432410(ESI = entry, EAX = a, 9 stack words): 527B50(a, 0), +70..+8C = the first eight words,
    // +90 = the ninth's byte, vtable 627D20, +68 / +6C = 0.
    std::uint32_t entry_init_432410(std::uint32_t o,std::uint32_t a,const std::uint32_t* w){
        call(0x527b50u,{a,0},o);
        for(std::uint32_t i=0;i<8u;++i)p32(o+0x70u+i*4u,w[i]);
        p8(o+0x90u,w[8]);
        p32(o,0x627d20u);p32(o+0x68u,0);p32(o+0x6cu,0);
        return o;
    }
    // 436490(ESI = request): a finished task (+20, 48C360 = 2) handed to the leaderboard manager
    // [98A6FC] +98 (52B850(task, 0): the event set; refused: 48F4E0 on the manager and the event set
    // to 2 / 0x2E); state 9 and the task released.
    void board_task_done_436490(std::uint32_t o){
        const std::uint32_t t=u32(o+0x20u);
        if(!t||call(0x48c360u,{},t)!=2u)return;
        const std::uint32_t lb=u32(u32(0x98a6fcu)+0x98u);
        if(call(0x52b850u,{u32(o+0x20u),0},lb)&0xffu)call(0x48f8e0u,{},o+4u);
        else{call(0x48f4e0u,{},u32(u32(0x98a6fcu)+0x98u));call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x2eu);}
        p32(o+0x14u,9u);release_525f80(u32(o+0x20u));p32(o+0x20u,0);
    }
    // 4377F0(EAX = query, EDI = &task, a0): a finished task (48C360 = 2) handed to the stats manager
    // [98A6FC] +9C (52C030(task, a0)): the event set, AL = 1; refused: 48C360 on the manager, then
    // 437880 (state 2) or 437580, AL = 0; the task released. Not finished: AL = 0.
    std::uint32_t stats_task_done_4377f0(std::uint32_t o,std::uint32_t tp,std::uint32_t a0){
        const std::uint32_t t=u32(tp);
        if(!t||call(0x48c360u,{},t)!=2u)return 0;
        std::uint32_t ok=1u;
        if(call(0x52c030u,{u32(tp),a0},u32(u32(0x98a6fcu)+0x9cu))&0xffu)call(0x48f8e0u,{},o+4u);
        else{ok=0;call(0x48c360u,{},u32(u32(0x98a6fcu)+0x9cu));
            if(u32(o+0x34u)==2u)query_done_437880(o);else query_failed_437580(o);}
        release_slot(tp);
        return ok;
    }
    // 434780(ESI = lobby, code): the lobby search ended: +16D0 = 0, the +3D8 / +16D4 / +16D8 references
    // released, the manager's +A4 cleared; a quiet end (+16CD with at most 5 results, or +16CE) just
    // sets the event; otherwise the event fails (2) with the code a0, or 0x24 (+16D8), 0x21 (+3D8), or
    // by the result count +16D0 (1 0x1D, 2 0x20, 3 / 4 0x22, 5 0x23, else 0x21).
    void search_end_434780(std::uint32_t o,std::uint32_t code){
        const std::uint32_t s=u32(o+0x3d8u);
        p32(o+0x16d0u,0);
        if(s){release_525f80(s);p32(o+0x3d8u,0);}
        release_slot(o+0x16d4u);release_slot(o+0x16d8u);
        if(u32(u32(0x98a6fcu)+0xa4u))p32(u32(0x98a6fcu)+0xa4u,0);
        if((u8(o+0x16cdu)&&std::int32_t(u32(o+0x16d0u))<=5)||u8(o+0x16ceu)){call(0x48f8e0u,{},o+4u);return;}
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);
        std::uint32_t e;
        if(code!=0xffffffffu)e=code;
        else if(u32(o+0x16d8u))e=0x24u;
        else if(u32(o+0x3d8u))e=0x21u;
        else switch(u32(o+0x16d0u)){case 1:e=0x1du;break;case 2:e=0x20u;break;case 3:case 4:e=0x22u;break;case 5:e=0x23u;break;default:e=0x21u;}
        p32(o+8u,e);
    }
    // 4348B0(EAX = lobby, EDI = &task, a0): a finished search task handed to the manager's +A0
    // (52B0A0(task, a0)): the event set; refused: 48C360 twice on it and, unless +16CD, 434780(-1);
    // the task released, AL = 1. Not finished: AL = 0.
    std::uint32_t search_task_done_4348b0(std::uint32_t o,std::uint32_t tp,std::uint32_t a0){
        const std::uint32_t t=u32(tp);
        if(!t||call(0x48c360u,{},t)!=2u)return 0;
        if(call(0x52b0a0u,{u32(tp),a0},u32(u32(0x98a6fcu)+0xa0u))&0xffu)call(0x48f8e0u,{},o+4u);
        else{call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa0u));call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa0u));
            if(!u8(o+0x16cdu))search_end_434780(o,0xffffffffu);}
        release_slot(tp);
        return 1u;
    }
    // 434D20(ECX = lobby, AL = flag): unless a search is pending (+16D8): +16CE = flag, +16DC / +16E0 =
    // 0; with the flag the manager's matchmaking +A4 made once (5265C0 on +8C, 5269B0(0)) and +16D8 =
    // its 5282B0(0, 0x14, 1); without, the event set to 1.
    void search_start_434d20(std::uint32_t o,std::uint32_t flag){
        if(u32(o+0x16d8u))return;
        p8(o+0x16ceu,flag);p32(o+0x16dcu,0);p32(o+0x16e0u,0);
        if(!(flag&0xffu)){call(0x48f8e0u,{},o+4u);p32(o+4u,1u);return;}
        std::uint32_t m=u32(0x98a6fcu);
        if(!u32(m+0xa4u)){
            p32(u32(0x98a6fcu)+0xa4u,call(0x5265c0u,{},u32(m+0x8cu)));
            call(0x5269b0u,{0},u32(u32(0x98a6fcu)+0x8cu));
            m=u32(0x98a6fcu);}
        p32(o+0x16d8u,call(0x5282b0u,{0,0x14u,1u},u32(m+0xa4u)));
    }

    // ---- lot 12 (4) ----
    // 434940(EAX = lobby, EDI = &task, a0): 4348B0's join variant: refused joins end the search with
    // 0x1E (manager status 0x388) / 0x1F (0x389), then 434780(-1) unless +16CD; AL = 1 once finished.
    std::uint32_t join_task_done_434940(std::uint32_t o,std::uint32_t tp,std::uint32_t a0){
        const std::uint32_t t=u32(tp);
        if(!t||call(0x48c360u,{},t)!=2u)return 0;
        if(call(0x52b0a0u,{u32(tp),a0},u32(u32(0x98a6fcu)+0xa0u))&0xffu)call(0x48f8e0u,{},o+4u);
        else{
            const std::uint32_t st=call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa0u));
            call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa0u));
            if(st==0x388u)search_end_434780(o,0x1eu);
            else if(st==0x389u)search_end_434780(o,0x1fu);
            if(!u8(o+0x16cdu))search_end_434780(o,0xffffffffu);}
        release_slot(tp);
        return 1u;
    }
    // 436C90(ESI = request): the score upload: a leaderboard row (527D40(board +364, +36C) on a local,
    // vtable 627D2C, the user [7C23FC], score +38 / +3C, flag [672DF6]) written by the manager [98A6FC]
    // +98 (+2C = 52B770(0, 0, row)), then the row destroyed (527DD0).
    void board_write_436c90(std::uint32_t o){
        Frame row(*this,0x20);
        const std::uint32_t lo=u32(o+0x3cu);const std::uint8_t flag=u8(0x672df6u);const std::uint32_t hi=u32(o+0x38u),user=u32(0x7c23fcu);
        call(0x527d40u,{u32(o+0x364u),u32(o+0x36cu)},row(0));
        p32(row(0),0x627d2cu);p32(row(0xc),user);p32(row(0x10),hi);p32(row(0x14),lo);p8(row(0x18),flag);
        p32(o+0x2cu,call(0x52b770u,{0,0,row(0)},u32(u32(0x98a6fcu)+0x98u)));
        call(0x527dd0u,{},row(0));
    }
    // 4363B0(ESI = request): a finished leaderboard task (+18) handed over (52B850(task, 0)): the event
    // set ([7D68D8] = 0 when quiet +394); refused: 48F4E0 twice on the manager and the event failed
    // (2 / 0x2E) unless quiet; state 9 and the task released.
    void board_write_done_4363b0(std::uint32_t o){
        const std::uint32_t t=u32(o+0x18u);
        if(!t||call(0x48c360u,{},t)!=2u)return;
        const std::uint32_t lb=u32(u32(0x98a6fcu)+0x98u);
        const bool ok=call(0x52b850u,{u32(o+0x18u),0},lb)&0xffu;
        if(!ok){call(0x48f4e0u,{},u32(u32(0x98a6fcu)+0x98u));call(0x48f4e0u,{},u32(u32(0x98a6fcu)+0x98u));}
        if(ok||u8(o+0x394u)){if(u8(o+0x394u))p32(0x7d68d8u,0);call(0x48f8e0u,{},o+4u);}
        else{call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x2eu);}
        p32(o+0x14u,9u);release_525f80(u32(o+0x18u));p32(o+0x18u,0);
    }
    // 4392B0(EAX = game): the LAN game's name (+14) removed from the list 7C205C (16-byte names, the
    // later ones moved down; not found: index -1), the names from [98AB18] - 1 on emptied (8 slots).
    void game_name_remove_4392b0(std::uint32_t g){
        const std::int32_t n=std::int32_t(u32(0x98ab18u));
        std::int32_t idx=-1;
        for(std::int32_t i=0;i<n;++i){
            std::uint32_t k=0;bool same=true;
            for(;;++k){const std::uint8_t a=u8(g+0x14u+k);if(a!=u8(0x7c205cu+std::uint32_t(i)*0x10u+k)){same=false;break;}if(!a)break;}
            if(same){idx=i;break;}}
        for(std::int32_t j=idx;j<std::int32_t(u32(0x98ab18u))-1;++j){
            const std::uint32_t src=0x7c206cu+std::uint32_t(j)*0x10u;
            for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(src+k);p8(src-0x10u+k,c);if(!c)break;}}
        const std::int32_t m=std::int32_t(u32(0x98ab18u))-1;
        if(m<8)for(std::uint32_t a=0x7c205cu+std::uint32_t(m)*0x10u;a<0x7c20dcu;a+=0x10u)p8(a,0);
    }
    // 4346A0(ESI = lobby): the found games drained (52AA20(0) on the manager's +A4, at most 20 of 563B20);
    // a search wanted (+16E4: +16B0 = 0, [8360D4] = 1, 434B10(1)) and, when asked (+16CF) and idle,
    // the next one started as 434D20(1).
    void search_restart_4346a0(std::uint32_t o){
        std::uint32_t c=call(0x563b20u,{},u32(u32(0x98a6fcu)+0xa4u));
        if(c>0x14u)c=0x14u;
        for(;c;--c)call(0x52aa20u,{0},u32(u32(0x98a6fcu)+0xa4u));
        if(u8(o+0x16e4u)){p32(o+0x16b0u,0);p8(0x8360d4u,1u);call(0x434b10u,{1u},o);}
        if(u8(o+0x16cfu)&&!u32(o+0x16d8u))search_start_434d20(o,1u);
    }
    // 4376C0(EBX = query): the stats read finished (4377F0 on +24 with +30): the first row's (4379B0)
    // blob (+B0, +A8 bytes) copied through a temporary buffer to 672E08, the +30 result array released.
    void stats_blob_4376c0(std::uint32_t q){
        if(!(stats_task_done_4377f0(q,q+0x24u,u32(q+0x30u))&0xffu))return;
        const std::uint32_t p=u32(at4_4379b0(u32(q+0x30u)+4u,0));
        if(p)p32(p+4u,u32(p+4u)+1u);
        const std::uint32_t size=u32(p+0xa8u);
        const std::uint32_t buf=call(0x580c33u,{size});
        movs(buf,u32(p+0xb0u),u32(p+0xa8u));
        movs(0x672e08u,buf,u32(p+0xa8u));
        call(0x5801a7u,{buf});
        const std::uint32_t arr=u32(q+0x30u)+4u;
        call(0x437a00u,{u32(arr),u32(arr+8u)},arr);
        call(0x523200u,{u32(arr)});
        p32(arr,0);p32(arr+8u,0);p32(arr+4u,0);
        p32(p+4u,u32(p+4u)-1u);
        if(!u32(p+4u))vcall(p,0,{1u});
    }

    // ---- lot 12 (5) ----
    // 438550(EDI = &ok): the lookup service: the host name 628038 resolved (5349B0 into a bdInAddr,
    // 534A20); found -> a bdAddr (524E00, 524EC0 port 0xC02) given by value (524EA0) to a new 0x5C-byte
    // lookup (52C370(0x119, addr)) stored in the manager's +94, *a = 1; not found -> *a = 0. AL = 1.
    std::uint32_t lookup_start_438550(std::uint32_t ok){
        Frame l(*this,0x20);const std::uint32_t in=l(0),in2=l(4),addr=l(8),arg=l(0x10);
        call(0x534a20u,{},in);
        if(call(0x5349b0u,{0x628038u,in,1u})!=1u){p8(ok,0);return 1u;}
        call(0x524e00u,{u32(in)},in2);
        call(0x524ec0u,{in2,0xc02u},addr);
        const std::uint32_t p=call(0x5231d0u,{0x5cu});
        std::uint32_t r=0;
        if(p){call(0x524ea0u,{addr},arg);r=call(0x52c370u,{0x119u,u32(arg),u32(arg+4u)},p);}
        p32(u32(0x98a6fcu)+0x94u,r);
        p8(ok,1u);
        call(0x524cf0u,{},addr);call(0x524cf0u,{},in2);
        return 1u;
    }
    // 438760(ESI = &ok, a0 = object): the match host 628018 resolved the same way; found -> the
    // manager's session +8C connects (526A80(addr by value, a0's +2C handle held, 66912C, 65F480,
    // 0x9CAC)) and *ok = its result; not found -> *ok = 0. AL = 1.
    std::uint32_t connect_438760(std::uint32_t ok,std::uint32_t obj){
        Frame l(*this,0x20);const std::uint32_t in=l(0),in2=l(4),addr=l(8),arg=l(0x10);
        call(0x534a20u,{},in);
        if(call(0x5349b0u,{0x628018u,in,1u})!=1u){p8(ok,0);return 1u;}
        call(0x524e00u,{u32(in)},in2);
        call(0x524ec0u,{in2,0xc02u},addr);
        const std::uint32_t h=u32(obj+0x2cu);
        if(h)p32(h+4u,u32(h+4u)+1u);
        call(0x524ea0u,{addr},arg);
        p8(ok,std::uint8_t(call(0x526a80u,{u32(arg),u32(arg+4u),h,0x66912cu,0x65f480u,0x9cacu},u32(u32(0x98a6fcu)+0x8cu))));
        call(0x524cf0u,{},addr);call(0x524cf0u,{},in2);
        return 1u;
    }
    // 438650(EAX = object): with the Demonware session up (4F1F00 on [98A6FC] +8 = 2): the manager +8C
    // = the singleton 438BC0, a new counted handle (0xA8 bytes, vtable 628000) in +2C (the old one
    // released), then the manager +94's 52D7C0(name, host, handle): the own name +34 / host +45 for
    // no game (+58 = -1), else the LAN game's (7C205C / 7C20DC, the name copied to +34). AL = 0 when down.
    std::uint32_t lookup_send_438650(std::uint32_t o){
        if(call(0x4f1f00u,{},u32(u32(0x98a6fcu)+8u))!=2u)return 0;
        p32(u32(0x98a6fcu)+0x8cu,call(0x438bc0u,{}));
        const std::uint32_t p=call(0x5231d0u,{0xa8u});
        if(p){p32(p+4u,0);p32(p,0x628000u);p32(p+8u,0);p32(p+0xcu,0);}
        if(const std::uint32_t r=u32(o+0x2cu)){
            p32(r+4u,u32(r+4u)-1u);
            if(!u32(r+4u))if(const std::uint32_t q=u32(o+0x2cu))vcall(q,0,{1u});}
        p32(o+0x2cu,p);
        if(p)p32(p+4u,u32(p+4u)+1u);
        const std::uint32_t g=u32(o+0x58u);
        const auto hold=[&]{const std::uint32_t h=u32(o+0x2cu);if(h)p32(h+4u,u32(h+4u)+1u);return h;};
        if(g==0xffffffffu){const std::uint32_t h=hold();
            return call(0x52d7c0u,{o+0x34u,o+0x45u,h},u32(u32(0x98a6fcu)+0x94u));}
        for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(0x7c205cu+g*0x10u+k);p8(o+0x34u+k,c);if(!c)break;}
        const std::uint32_t h=hold();
        const std::uint32_t i=u32(o+0x58u);
        return call(0x52d7c0u,{0x7c205cu+i*0x10u,0x7c20dcu+i*8u,h},u32(u32(0x98a6fcu)+0x94u));
    }
    // 4349F0(ECX = lobby, EDI = &task): a finished search task: a search to restart (+16CF) takes the
    // results reference (55E2E0 on +16D8, released at once) and sets the event; otherwise the manager's
    // +A4 takes the task (52AA30): the event set and AL = 1, else 48C360 twice and, unless +16CE,
    // 434780(-1). +16E0 / +16DC = 0, the task released.
    std::uint32_t search_results_4349f0(std::uint32_t o,std::uint32_t tp){
        const std::uint32_t t=u32(tp);
        if(!t||call(0x48c360u,{},t)!=2u)return 0;
        std::uint32_t ok=0;
        if(u8(o+0x16cfu)){
            Frame l(*this,4);
            p8(o+0x16cfu,0);
            call(0x55e2e0u,{l(0)},u32(o+0x16d8u));
            call(0x48f8e0u,{},o+4u);
            if(const std::uint32_t r=u32(l(0))){p32(r+4u,u32(r+4u)-1u);if(!u32(r+4u))vcall(r,0,{1u});}}
        else if(call(0x52aa30u,{u32(tp)},u32(u32(0x98a6fcu)+0xa4u))&0xffu){ok=1u;call(0x48f8e0u,{},o+4u);}
        else{call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa4u));call(0x48c360u,{},u32(u32(0x98a6fcu)+0xa4u));
            if(!u8(o+0x16ceu))search_end_434780(o,0xffffffffu);}
        p32(o+0x16e0u,0);p32(o+0x16dcu,0);
        release_525f80(u32(tp));p32(tp,0);
        return ok;
    }

    // ---- lot 12 (6) ----
    // 436270(EDI = request): the board read row: the old +30 deleted; a new 0xE8-byte row (432410 with
    // EAX = +388 and the words +388 +378 +37C +370 +374 +380, then [98AAB8] / [98AABC] / 1 for the
    // online boards (493DB0), else 0 / 0 / 0) in +30, its +70 set (527B90(+70, 0)); +18 = the manager's
    // 52B220(0, board +364, row, 0, 0).
    void board_row_436270(std::uint32_t o){
        if(const std::uint32_t old=u32(o+0x30u))vcall(old,0,{1u});
        const bool online=call(0x493db0u,{u32(o+0x364u)},0x65f0c0u)&0xffu;
        const std::uint32_t p=call(0x5231d0u,{0xe8u});
        std::uint32_t r=0;
        if(p){
            const std::uint32_t w[9]={u32(o+0x388u),u32(o+0x378u),u32(o+0x37cu),u32(o+0x370u),u32(o+0x374u),u32(o+0x380u),
                online?u32(0x98aab8u):0u,online?u32(0x98aabcu):0u,online?1u:0u};
            r=entry_init_432410(p,u32(o+0x388u),w);}
        p32(o+0x30u,r);
        call(0x527b90u,{u32(r+0x70u),0},r);
        p32(o+0x18u,call(0x52b220u,{0,u32(o+0x364u),u32(o+0x30u),0,0},u32(u32(0x98a6fcu)+0x98u)));
    }
    // 439120(ESI = lookup, status): the lookup ended: the +48 counted handle and the manager's +94
    // lookup deleted, the event failed (2); network down (4164F0) -> 0x3E; by the step +50: 1 ->
    // 0x2B / 0x2C for status 0x2C3 / 0x2C5, else 0x27; 2 -> status 0x2C0 removes the game (4392B0) and
    // clears the event, else 0x28; 3 -> 0x2A; 4 -> 0x29; the step back to 0.
    void lookup_end_439120(std::uint32_t o,std::uint32_t status){
        if(const std::uint32_t r=u32(o+0x48u)){
            p32(r+4u,u32(r+4u)-1u);
            if(!u32(r+4u))if(const std::uint32_t q=u32(o+0x48u))vcall(q,0,{1u});
            p32(o+0x48u,0);}
        if(const std::uint32_t m=u32(0x98a6fcu))if(const std::uint32_t l=u32(m+0x94u)){vcall(l,0,{1u});p32(u32(0x98a6fcu)+0x94u,0);}
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);
        if(!(call(0x4164f0u,{},0x659930u)&0xffu)){p32(o+8u,0x3eu);p32(o+0x50u,0);return;}
        switch(u32(o+0x50u)){
        case 1:p32(o+8u,status==0x2c3u?0x2bu:status==0x2c5u?0x2cu:0x27u);break;
        case 2:if(status==0x2c0u){game_name_remove_4392b0(o);call(0x48f8e0u,{},o+4u);}else p32(o+8u,0x28u);break;
        case 3:p32(o+8u,0x2au);break;
        case 4:p32(o+8u,0x29u);break;
        default:break;}
        p32(o+0x50u,0);
    }

    // ---- lot 12 (7) ----
    // 431010(BL = force): the session settings 77FF90 refreshed (434EB0) and mirrored into the 0x10-byte
    // slots 95AD88..: each slot gets its property id (780070..), the value (+8) and a changed flag (+4,
    // forced by BL); the first is the team flag (56EE70 & 5 -> 77FFA0), the last the player count
    // (77FFD4: the LAN game's [+5C]+250, else 1); then the host name (830C20, when 830C40 and 830C38
    // are set) and the own name 77FFD8 (430F00). AL = any changed.
    std::uint32_t settings_sync_431010(std::uint32_t force){
        const auto slot=[&](std::uint32_t s,std::uint32_t id,std::uint32_t v)->std::uint32_t{
            p32(s,u32(id));
            const std::uint32_t ch=(force&0xffu)||v!=u32(s+8u)?1u:0u;
            p8(s+4u,ch);p32(s+8u,v);return ch;};
        call(0x434eb0u,{},0x77ff90u);
        const std::uint32_t team=call(0x56ee70u,{},0x659930u)&5u?1u:0u;
        p8(0x77ffa0u,team);
        std::uint32_t any=slot(0x95ad88u,0x780070u,team);
        static const std::uint32_t t[12][3]={{0x95adb8u,0x78007cu,0x77ffa4u},{0x95adc8u,0x780080u,0x77ffa8u},{0x95ade8u,0x780088u,0x77ffacu},
            {0x95add8u,0x780084u,0x77ffb0u},{0x95adf8u,0x78008cu,0x77ffb4u},{0x95ae08u,0x780090u,0x77ffb8u},{0x95ae18u,0x780094u,0x77ffbcu},
            {0x95ae28u,0x780098u,0x77ffc0u},{0x95ae38u,0x78009cu,0x77ffc4u},{0x95ae48u,0x7800a0u,0x77ffc8u},{0x95ae58u,0x7800a4u,0x77ffccu},
            {0x95ae68u,0x7800a8u,0x77ffd0u}};
        for(const auto& e:t)any|=slot(e[0],e[1],u32(e[2]));
        std::uint32_t players=1u;
        if(const std::uint32_t g=u32(0x7d68acu))if(const std::uint32_t r=u32(g+0x5cu))players=u32(r+0x250u);
        p32(0x77ffd4u,players);
        any|=slot(0x95ae78u,0x7800acu,players);
        if(u8(0x830c40u)&&u8(0x830c38u))any|=call(0x430f00u,{0x830c20u,0,force});
        return call(0x430f00u,{0x77ffd8u,1u,force})|any;
    }
    // The slot counts derived from the settings (total 77FF90, used 77FF94, open 77FF98, reserved
    // 77FF9C): 95AD84 = open, 95AE88 = reserved, 95AD7C = used - reserved, 95AD80 = the rest. Returns it.
    std::uint32_t settings_counts(){
        const std::uint32_t total=u32(0x77ff90u),used=u32(0x77ff94u),open=u32(0x77ff98u),reserved=u32(0x77ff9cu);
        const std::uint32_t rest=total-used-open;
        p32(0x95ad84u,open);p32(0x95ad7cu,used-reserved);p32(0x95ad80u,rest);p32(0x95ae88u,reserved);
        return rest;
    }
    // The session description (the manager +C) after its first count: the other counts (527500 /
    // 527520 / 527530), the team flag (+30), the host and own names (431D40 / 431E10) and the 13
    // setting values 77FFA4.. into +58..+88.
    void settings_describe(){
        const std::uint32_t d=u32(0x98a6fcu)+0xcu;
        call(0x527500u,{u8(0x95ad7cu)},d);
        call(0x527520u,{u8(0x95ad84u)},u32(0x98a6fcu)+0xcu);
        call(0x527530u,{u8(0x95ae88u)},u32(0x98a6fcu)+0xcu);
        p32(u32(0x98a6fcu)+0x30u,u8(0x77ffa0u));
        name_in_431d40(0x830c20u,u32(0x98a6fcu)+0xcu);
        host_in_431e10(0x77ffd8u,u32(0x98a6fcu)+0xcu);
        for(std::uint32_t i=0;i<0x34u;i+=4u)p32(u32(0x98a6fcu)+0x58u+i,u32(0x77ffa4u+i));
    }
    // 4316B0(ESI = request): the session description refreshed (the first count pushed whole, 5274E0)
    // and, without an update task (+18), one started: the manager's +4 526300(0, description).
    std::uint32_t session_update_4316b0(std::uint32_t o){
        call(0x5274e0u,{settings_counts()},u32(0x98a6fcu)+0xcu);
        settings_describe();
        if(!u32(o+0x18u)){const std::uint32_t m=u32(0x98a6fcu);p32(o+0x18u,call(0x526300u,{0,m+0xcu},u32(m+4u)));}
        return u32(o+0x18u);
    }

    // ---- lot 12 (8) ----
    // The rows of a finished board read (the result res: +4 the board total, +8 the rows, 0xE8 bytes
    // each from +78) appended to the record table 65F0C0 from [672DDC]: 0x40-byte records with the
    // id, name, the board values and the rank [672DE4] + i; for an online board (493DB0 on the request's
    // +364) the row's +20 / +24 go to the record's +30 (in_table) or to 65F0F0 + i * 0x40 (436D40's
    // fixed slots). [672E00] = the total; [672DDC] / [672DE4] advanced by the count, which is returned.
    std::uint32_t board_rows_append(std::uint32_t o,std::uint32_t res,bool in_table){
        p32(0x672e00u,u32(res+4u));
        std::uint32_t n=u32(res+8u);
        for(std::uint32_t i=0;i<n;++i){
            const std::uint32_t e=res+0x78u+i*0xe8u;
            const auto rec=[&]{return 0x65f0c0u+((u32(0x672ddcu)+i)<<6);};
            p32(rec()+0x38u,u32(e+0x30u));p32(rec()+0x3cu,u32(e+0x34u));
            p32(rec(),u32(e));
            p32(rec()+0x14u,u32(e+8u));
            p32(rec()+0x18u,u32(e+0x14u));
            p32(rec()+0x24u,u32(e+0x10u));
            p32(rec()+0x20u,u32(e+0xcu));
            p32(rec()+0x28u,u32(e+0x1cu));
            p32(rec()+0x1cu,u32(e+0x18u));
            p32(rec()+0x2cu,u32(0x672de4u)+i);
            for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(e+0x38u+k);p8(rec()+4u+k,c);if(!c)break;}
            if(call(0x493db0u,{u32(o+0x364u)},0x65f0c0u)&0xffu){
                const std::uint32_t at=in_table?rec()+0x30u:0x65f0f0u+i*0x40u;
                p32(at,u32(e+0x20u));p32(at+4u,u32(e+0x24u));}
            n=u32(res+8u);}
        p32(0x672ddcu,u32(0x672ddcu)+n);
        p32(0x672de4u,u32(0x672de4u)+n);
        return n;
    }
    // The end of a board query (436560 / 4368D0, the event +4 set): an own-rank query (+396) hands
    // over to the query 98AAA0 (437930 with a record in 65F0F0, else 437880 done); otherwise, when
    // the rank table is not complete (493E50), the event set.
    void board_query_end(std::uint32_t o){
        if(u8(o+0x396u)){
            p8(o+0x396u,0);call(0x48f8e0u,{},o+4u);
            if(u32(0x65f0f0u)|u32(0x65f0f4u))query_slot0_437930(0x98aaa0u);else query_done_437880(0x98aaa0u);
            return;}
        if(!(call(0x493e50u,{},0x65f0c0u)&0xffu))call(0x48f8e0u,{},o+4u);
    }

    // ---- lot 12 (9) ----
    // 438990(EAX = request, code): the lookup request finished: the +30 task and the +2C counted
    // handle released, +28 / +60 / +1C cleared, the manager's lookup service (+94) deleted and its +90
    // dropped; network down (4164F0) -> the event 3; else the event 2 with +8 = 0x2D for code 0x2CC,
    // 3 when the service 836130 is in state 2 / 3, else 0x26.
    void lookup_failed_438990(std::uint32_t o,std::uint32_t code){
        release_slot(o+0x30u);
        const std::uint32_t h=u32(o+0x2cu);
        p8(o+0x28u,0);p32(o+0x60u,0);p32(o+0x1cu,0);
        if(h){
            p32(h+4u,u32(h+4u)-1u);
            if(!u32(h+4u))if(const std::uint32_t q=u32(o+0x2cu))vcall(q,0,{1u});
            p32(o+0x2cu,0);}
        if(const std::uint32_t m=u32(0x98a6fcu)){
            if(const std::uint32_t l=u32(m+0x94u)){vcall(l,0,{1u});p32(u32(0x98a6fcu)+0x94u,0);}
            if(u32(u32(0x98a6fcu)+0x90u))p32(u32(0x98a6fcu)+0x90u,0);}
        if(!(call(0x4164f0u,{},0x659930u)&0xffu)){call(0x48f8e0u,{},o+4u);p32(o+4u,3u);return;}
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);
        if(code==0x2ccu)p32(o+8u,0x2du);
        else p32(o+8u,u32(0x836130u)==2u&&u32(0x836134u)==3u?3u:0x26u);
    }
    // One message i of the lobby's list (433C40 / 434000), re-read from the message service +A4
    // (529AD0, the reference released): kinds 1 / 5 fill the 0x30-byte entry +18 + i * 0x30 (kind, id
    // +28 / +2C, the sender +30; 5 also +78 / +7C), 4 flags +16E4, 2 / 3 show the text 0x28D / 0x28E
    // with the sender in dialog 0x19 / 0x1A (492690; 2 also flags +16E4) and 4459F0(0) on the frontend
    // owner; other kinds are ignored.
    void lobby_message_entry(std::uint32_t o,std::uint32_t i,std::uint32_t kind){
        Frame l(*this,0x104);const std::uint32_t t=l(0),buf=l(4);
        const auto item=[&]{const std::uint32_t p=u32(call(0x529ad0u,{t,i},u32(u32(0x98a6fcu)+0xa4u)));call(0x55e5d0u,{},t);return p;};
        const std::uint32_t e=o+0x18u+i*0x30u;
        const auto entry=[&](std::uint32_t p){
            p32(e,kind);p32(e+8u,u32(p+0x28u));p32(e+0xcu,u32(p+0x2cu));
            for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(p+0x30u+k);p8(e+0x10u+k,c);if(!c)break;}};
        const auto show=[&](std::uint32_t p,std::uint32_t text,std::uint32_t dialog){
            call(0x5802ddu,{buf,call(0x465eb0u,{text}),p+0x30u});
            call(0x492690u,{dialog,buf,0xffffffffu,0xau});
            const std::uint32_t own=owner();call(0x4459f0u,{0},own);};
        switch(kind){
        case 1:entry(item());p8(e+0x29u,0);break;
        case 5:{const std::uint32_t p=item();entry(p);p32(e+0x21u,u32(p+0x78u));p32(e+0x25u,u32(p+0x7cu));p8(e+0x29u,0);break;}
        case 4:item();p8(o+0x16e4u,1u);break;
        case 2:p8(o+0x16e4u,1u);show(item(),0x28du,0x19u);break;
        case 3:show(item(),0x28eu,0x1au);break;
        default:break;}
    }
    // 4355D0(ESI = object): constructor: base 491CA0, +24 = 0, +20 = 0, vtable 627EA4.
    std::uint32_t ctor_4355d0(std::uint32_t o){
        call(0x491ca0u,{},o);
        p32(o+0x24u,0);p8(o+0x20u,0);p32(o,0x627ea4u);
        return o;
    }
    // 437EF0(EAX = request): the online login request (re)started: +14 / +15 cleared; with the
    // Demonware manager and its session (+8) up, +18 = 0 and the event 1; else 7D68BE / 7D68BF
    // cleared and the event failed (2, 0x25).
    void login_start_437ef0(std::uint32_t o){
        p8(o+0x14u,0);p8(o+0x15u,0);
        const std::uint32_t m=u32(0x98a6fcu);
        if(m&&u32(m+8u)){p32(o+0x18u,0);call(0x48f8e0u,{},o+4u);p32(o+4u,1u);return;}
        p8(0x7d68beu,0);p8(0x7d68bfu,0);
        call(0x48f8e0u,{},o+4u);p32(o+4u,2u);p32(o+8u,0x25u);
    }
    // 4F1260(EAX = text): the name hash: h = h * 0x83 + the upper-case character (toupper, signed).
    std::uint32_t name_hash_4f1260(std::uint32_t s){
        std::uint32_t h=0;
        for(std::uint8_t c;(c=u8(s));++s)h=h*0x83u+std::uint32_t(std::int32_t(std::int8_t(call(0x5822d2u,{std::uint32_t(std::int32_t(std::int8_t(c)))}))));
        return h;
    }
    // 4F1A90 / 4F1BA0(name, table): a named entry's value: in a sorted hash table (a1: +0 the
    // 12-byte entries hash / +4 / +8, +4 the block whose first word is the count) by binary search,
    // else by name in the list 84D91C and its pair in 84D95C (4F14C0 / 4F1730). 4F1A90 returns the
    // entry's +8 offset into the block (pair +4), 4F1BA0 its +4 (pair +C); 0 when not found.
    std::uint32_t named_value(std::uint32_t name,std::uint32_t t,bool offset){
        if(t&&u32(t)&&u32(t+4u)){
            const std::uint32_t h=name_hash_4f1260(name),blk=u32(t+4u),base=u32(t);
            std::int32_t lo=-1,hi=std::int32_t(u32(blk));
            if(hi+1>1)while(hi-lo>1){const std::int32_t mid=(hi+lo)>>1;if(h<=u32(base+std::uint32_t(mid)*12u))hi=mid;else lo=mid;}
            const std::uint32_t e=base+std::uint32_t(hi)*12u;
            if(u32(e)!=h)return 0;
            return offset?u32(e+8u)+blk:u32(e+4u);}
        for(std::int32_t i=0;i<std::int32_t(u32(0x84d91cu));++i){
            const std::uint32_t s=u32(call(0x4f14c0u,{std::uint32_t(i)},0x84d91cu));
            bool same=true;
            for(std::uint32_t k=0;;++k){const std::uint8_t c=u8(s+k);if(c!=u8(name+k)){same=false;break;}if(!c)break;}
            if(!same)continue;
            for(std::int32_t j=0;j<std::int32_t(u32(0x84d95cu));++j)
                if(u32(call(0x4f1730u,{std::uint32_t(j)},0x84d95cu)+8u)==std::uint32_t(i))
                    return u32(call(0x4f1730u,{std::uint32_t(j)},0x84d95cu)+(offset?4u:0xcu));}
        return 0;
    }
