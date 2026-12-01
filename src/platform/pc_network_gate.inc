    // ==== the online gate, screen 22 (441F90 -> 4DEC60, vtable 5CDA88, 0x17B8 bytes) ==========
    // The network menu's Online item: a panel (+500, 48C490) titled by text 0x399 with a menu
    // (+38, 4ED950, labels 696F58) of: 0 a new account, then (accounts saved: +34 = [98AB18],
    // the names 659952 + k * 16 copied by 438900 from 7C205C) a disabled header and one row
    // per account, the items 2, 8 and 3. +74 a "Loading..." text. +17B0 the panel closing,
    // +17B4 the result returned once it has closed. Included inside struct N.
    std::uint32_t gate_new_441f90(){
        const std::uint32_t o=call(0x5802cfu,{0x17b8u});      // operator new
        return o?gate_4dec60(o):0u;
    }
    std::uint32_t gate_4dec60(std::uint32_t o){
        method(0x48f480u,o);p32(o,0x5cda88u);menu_4ed950(o+0x38u);text_48e590(o+0x74u);panel_48c490(o+0x500u);
        p32(o+8u,0x16u);p8(o+0x17b0u,0);p32(o+0x17b4u,2u);p32(o+0x34u,0);
        return o;
    }
    void gate_free_4decf0(std::uint32_t o){
        p32(o,0x5cda88u);vcall(o+0x500u,0x10);panel_free_48c520(o+0x500u);
        p32(o+0x74u,0x5c18a0u);                                          // 48E630
        menu_free_4edab0(o+0x38u);method(0x48f4d0u,o);
    }
    std::uint32_t gate_delete_4defc0(std::uint32_t o,std::uint32_t flags){
        gate_free_4decf0(o);if(flags&1u)call(0x5801a7u,{o});return o;
    }
    // 4ED810: the menu's visible items; with scrolling (+30) the shown rows, at most the
    // window +38 (visible + 1 otherwise).
    std::uint32_t menu_rows_4ed810(std::uint32_t menu){
        std::uint32_t visible=0,hidden=0;
        for(std::uint32_t k=0;std::int32_t(k)<i32(menu+4u);++k){
            if(u32(menu_item_4ed0d0(menu,k)+8u))++visible;else ++hidden;
        }
        if(!u8(menu+0x30u))return visible;
        const std::uint32_t rows=u32(menu+4u)-hidden+1u;
        return i32(menu+0x38u)<std::int32_t(rows)?u32(menu+0x38u):rows;
    }
    // 48CB00(x, y, time): the panel moves to (x, y): at once when time is 0, else at the
    // speed (target - position) / time; +12A4 set until it arrives (48CC00).
    void panel_goto_48cb00(std::uint32_t panel,float x,float y,float time){
        p8(panel+0x12a4u,1);pf(panel+0x12a0u,0.0f);pf(panel+0x1294u,0.0f);pf(panel+0x1290u,y);pf(panel+0x128cu,x);
        if(time==0.0f){
            pf(panel+0x1280u,x);pf(panel+0x1284u,y);pf(panel+0x1288u,0.0f);pf(panel+0x1298u,0.0f);pf(panel+0x129cu,0.0f);
            return;
        }
        const float k=f32(0x62806cu)/time;
        pf(panel+0x1298u,(x-f32(panel+0x1280u))*k);pf(panel+0x129cu,(y-f32(panel+0x1284u))*k);
    }
    // the menu under the panel's title (the x87 sums of 48CAE0 + 6 / 48CAD0), and the panel's
    // height (48CAC0) fitted to its rows, 17 pixels each.
    void gate_place_menu(std::uint32_t o){
        using driving::X87;
        const std::uint32_t panel=o+0x500u,menu=o+0x38u;
        const float y=driving::x87_float(X87(f32(panel+0x1284u))+X87(f32(0x5c1858u))+X87(f32(0x5b4438u)));
        const float x=driving::x87_float(X87(f32(panel+0x1280u))+X87(f32(0x628074u)));
        p32(menu+0x20u,fb(x));p32(menu+0x24u,fb(y));                     // 4ED8A0
    }
    void gate_fit_panel(std::uint32_t o){
        const float h=float(std::int32_t(menu_rows_4ed810(o+0x38u)))*f32(0x628074u);
        const std::int32_t v=(h>-2147483904.0f&&h<2147483648.0f)?std::int32_t(h):std::int32_t(0x80000000u);   // cvttss2si
        p16(o+0x500u+0x38u,std::uint16_t(v+0x50));                       // 48CAC0
    }
    // 4DED80: the menu rebuilt (see the screen's comment); item 2 hidden with 8 accounts,
    // item 3 hidden without any.
    void gate_list_4ded80(std::uint32_t o){
        const std::uint32_t panel=o+0x500u,menu=o+0x38u;
        menu_clear_4eda60(menu);
        const float width=float(std::int32_t(i16(panel+0x36u)-0x25));  // 48CA90
        menu_init_4ecfb0(menu,0x696f58u,fb(width),1u,1u,u32(0x696fe8u));
        p32(menu+0x1cu,0x41880000u);                                     // 4ED880(17)
        gate_place_menu(o);
        p32(menu+0x28u,9u);                                              // 4ED8C0(9)
        p32(o+0x64u,0xffffffd8u);p8(o+0x4du,1);
        menu_add_id_4ed9b0(menu,0,0);
        if(i32(o+0x34u)>0){
            menu_add_id_4ed9b0(menu,1,0);menu_disable_4ed300(menu,1);
            for(std::uint32_t k=0;std::int32_t(k)<i32(o+0x34u);++k)menu_add_4ed160(menu,0x659952u+k*0x10u,0x1eu);
        }
        menu_add_id_4ed9b0(menu,2,0);
        if(i32(o+0x34u)>=8)menu_hide_4ed360(menu,u32(o+0x3cu)-1u);
        menu_add_id_4ed9b0(menu,8,0);
        menu_add_id_4ed9b0(menu,3,0);
        if(!u32(o+0x34u))menu_hide_4ed360(menu,u32(o+0x3cu)-1u);
    }
    // 438900(ecx = 98AB00, names): the saved account names 7C205C.. (eight of 16 bytes, up
    // to the first empty one) counted in +18 and copied to names, the rest emptied.
    void accounts_438900(std::uint32_t mgr,std::uint32_t names){
        p32(mgr+0x18u,0);
        for(std::uint32_t a=0x7c205cu;a<0x7c20dcu&&u8(a);a+=0x10u)p32(mgr+0x18u,u32(mgr+0x18u)+1u);
        for(std::uint32_t k=0;std::int32_t(k)<i32(mgr+0x18u);++k)
            for(std::uint32_t i=0;;++i){const auto ch=u8(0x7c205cu+k*0x10u+i);p8(names+k*0x10u+i,ch);if(!ch)break;}
        for(std::uint32_t k=u32(mgr+0x18u);std::int32_t(k)<8;++k)p8(names+k*0x10u,0);
    }
    // 4DEFE0 (init): the owner's sign 440F70(1, 0x1E, 7), "Loading..." at (160, 240), the
    // accounts, the panel opened on text 0x399 at the 696FF0 rectangle moving to 696FF8 in
    // 0.15, the menu, the panel fitted, the owner's buttons 440EA0 (texts 0x295 / 0x296).
    std::uint32_t gate_init_4defe0(std::uint32_t o){
        const std::uint32_t text=o+0x74u,panel=o+0x500u;
        p8(o+0x17b0u,0);p32(o+0x34u,0);
        method(0x440f70u,owner(),{1u,0x1eu,7u});
        vslot(text,1);
        text_set_48f280(text,0x5cdaa0u,0,0xffffffffu,{});               // "Loading..."
        p32(text+0x34u,0x43200000u);p32(text+0x38u,0x43700000u);         // 48E530(160, 240)
        p32(text+0x454u,0xau);p32(text+0x45cu,0xffu);                    // 48EF40(10), 48EED0(255)
        accounts_438900(0x98ab00u,0x659952u);
        p32(o+0x34u,u32(0x98ab18u));
        const std::uint32_t a[9]={call(0x465eb0u,{0x399u}),0x6255d5u,0u,u32(0x696ff0u),u32(0x696ff4u),u32(0x697000u),u32(0x697004u),8u,0u};
        panel_open_48d0c0(panel,a);
        panel_goto_48cb00(panel,f32(0x696ff8u),f32(0x696ffcu),0.15f);
        gate_list_4ded80(o);
        gate_fit_panel(o);
        method(0x442f20u,owner(),{0u,0u});
        method(0x440ea0u,owner(),{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u});
        return 1;
    }
    // 4DEF10: the menu emptied, the panel back to 696FF0 in 0.15, +17B0 closing.
    void gate_close_4def10(std::uint32_t o){
        menu_clear_4eda60(o+0x38u);
        panel_goto_48cb00(o+0x500u,f32(0x696ff0u),f32(0x696ff4u),0.15f);
        p8(o+0x17b0u,1);
    }
    // 4DEF50: the kind of the selected row: 1 an account, 2 / 3 / 4 the items after them
    // (with more than eight accounts item 2 is hidden: 3 / 4), 0 the new account.
    std::uint32_t gate_choice_4def50(std::uint32_t o){
        const std::int32_t sel=i32(o+0x38u),n=i32(o+0x34u),after=n+2;
        if(sel==0)return 0;
        if(n<=0)return sel==1?2u:sel==2?3u:0u;
        if(sel>1&&sel<after)return 1;
        if(n>8)return sel==after?3u:sel==after+1?4u:0u;
        return sel==after?2u:sel==after+1?3u:sel==after+2?4u:0u;
    }
    // 4DEEA0 (display): the panel, and the menu once it has arrived and is not closing.
    void gate_display_4deea0(std::uint32_t o){
        const std::uint32_t panel=o+0x500u;
        vslot(panel,2);vslot(panel,3);
        if(!u8(o+0x17b0u)&&!u8(panel+0x12a4u))menu_draw_4ed3e0(o+0x38u);
    }
    // 4DEEE0 (suspend): the panel's and the menu's resources, then the owner's 441130.
    std::uint32_t gate_suspend_4deee0(std::uint32_t o){
        vcall(o+0x500u,0x10);menu_clear_4eda60(o+0x38u);
        return method(0x441130u,owner());
    }
    // the network mode of the sign-in [63AA6C] -> the session code 7D68D8 (6 / 7 / 8).
    void gate_mode_code(){
        const std::uint32_t m=u32(0x63aa6cu);
        if(m==0u)p32(0x7d68d8u,6);else if(m==1u)p32(0x7d68d8u,7);else if(m==2u)p32(0x7d68d8u,8);
    }
    // 4DF120 (control): nothing until the panel has arrived. Closing: the result once (an
    // account -> 454B00(account) and 2; items 2 / 3 -> screen 0x1E (84B21C = item 3); item 4 ->
    // screen 0x1D). Open: the menu follows the panel; with no owner page over it, the input
    // (48F5F0): A by row kind (the new account by the sign-in mode 63AA6C, an account starts
    // the service 4942B0 when signed out [830C30 / 7D68CA], items 2..4 need 830C30 else
    // the error notice 48FC70(1)), B leaves by the sign-in mode, up / down move.
    std::uint32_t gate_control_4df120(std::uint32_t o){
        const std::uint32_t panel=o+0x500u,menu=o+0x38u;
        if(u8(panel+0x12a4u))return 0;                                    // 48CBB0: still moving
        if(u8(o+0x17b0u)){
            if(u32(o+0x17b4u))return u32(o+0x17b4u);
            const std::uint32_t cls=gate_choice_4def50(o);
            if(cls==1u){
                std::int32_t idx=i32(menu)-1;
                idx=(idx>0&&idx<=i32(o+0x34u))?idx-1:-1;
                gate_mode_code();
                p32(0x659948u,std::uint32_t(idx));
                call(0x454b00u,{std::uint32_t(idx),0u});
                p32(o+0x17b4u,2u);return 2;
            }
            if(cls==2u||cls==3u){p8(0x84b21cu,cls==3u?1u:0u);p32(o+4u,0x1eu);p32(o+0x17b4u,4u);}
            else if(cls==4u){p32(o+4u,0x1du);p32(o+0x17b4u,4u);}
            return u32(o+0x17b4u);
        }
        gate_place_menu(o);
        gate_fit_panel(o);
        if(i32(owner()+0x518u)>0)return 0;
        switch(vslot(o,5,{1u})){
        case 0:{
            const std::uint32_t cls=gate_choice_4def50(o);
            // (a nonzero kind first calls 4164F0 on 659930: mov al,1, nothing else)
            switch(cls){
            case 0:{
                const std::uint32_t m=u32(0x63aa6cu);
                if(m==0u){p32(o+4u,1);p32(o+0x17b4u,1);}
                else if(m==1u){p32(o+4u,6);p32(o+0x17b4u,2);}
                else if(m==2u)p32(o+0x17b4u,2);
                gate_close_4def10(o);return 0;}
            case 1:
                if(u8(0x830c30u)){
                    if(!u8(0x7d68cau)){p32(0x7d68d8u,2);method(0x4942b0u,0x83612cu);}
                    p32(o+0x17b4u,0);gate_close_4def10(o);return 0;
                }
                if(error_notice_48fc70(1)&0xffu)return 0;
                gate_close_4def10(o);return 0;
            case 2:case 3:
                if(u8(0x830c30u)){p8(0x84b21cu,cls==3u?1u:0u);p32(o+4u,0x1eu);p32(o+0x17b4u,4u);gate_close_4def10(o);return 0;}
                if(error_notice_48fc70(1)&0xffu)return 0;
                gate_close_4def10(o);return 0;
            case 4:
                if(u8(0x830c30u)){p32(o+4u,0x1du);p32(o+0x17b4u,4u);gate_close_4def10(o);return 0;}
                if(error_notice_48fc70(1)&0xffu)return 0;
                gate_close_4def10(o);return 0;
            default:gate_close_4def10(o);return 0;
            }}
        case 1:{
            const std::uint32_t m=u32(0x63aa6cu);
            if(m==1u)p32(o+4u,6);
            if(m<=2u)p32(o+0x17b4u,2);
            gate_close_4def10(o);return 0;}
        case 2:menu_prev_4ed250(menu);return 0;
        case 4:menu_next_4ed2a0(menu);return 0;
        default:return 0;
        }
    }
