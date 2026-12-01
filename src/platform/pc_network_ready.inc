    // ==== the LAN race menu, screen 34 (442530 -> 4E7D60, vtable 5CE094, 0x132C bytes) =====
    // A panel (+7C, 48C490) titled by text 0x348 over a menu (+3C, 4ED950) of three items
    // (labels 69D480): item 0 opens the license screen 0x15, item 1 a message (0x16, text
    // 0x46A) about leaving, item 2 shown while the selected player's 830E2E flag is clear.
    // +34 a result pending, +38 its value, +78 the selected item. Included inside struct N.
    std::uint32_t race_menu_new_442530(){
        const std::uint32_t o=call(0x5802cfu,{0x132cu});      // operator new
        return o?race_menu_4e7d60(o):0u;
    }
    std::uint32_t race_menu_4e7d60(std::uint32_t o){
        method(0x48f480u,o);p32(o,0x5ce094u);menu_4ed950(o+0x3cu);panel_48c490(o+0x7cu);p32(o+8u,0x22u);
        return o;
    }
    void race_menu_free_4e8090(std::uint32_t o){
        p32(o,0x5ce094u);menu_clear_4eda60(o+0x3cu);vcall(o+0x7cu,0x10);
        panel_free_48c520(o+0x7cu);menu_free_4edab0(o+0x3cu);method(0x48f4d0u,o);
    }
    std::uint32_t race_menu_delete_4e8110(std::uint32_t o,std::uint32_t flags){
        race_menu_free_4e8090(o);if(flags&1u)call(0x5801a7u,{o});return o;
    }
    std::uint32_t race_menu_suspend_4e8070(std::uint32_t o){menu_clear_4eda60(o+0x3cu);return vcall(o+0x7cu,0x10);}
    // 4ED0D0(index): the menu's item (list +8, next +174), 0 past the end.
    std::uint32_t menu_item_4ed0d0(std::uint32_t menu,std::uint32_t index){
        std::uint32_t it=u32(menu+8u);
        for(std::uint32_t k=0;it&&k!=index;++k)it=u32(it+0x174u);
        return it;
    }
    // 4ED300(index): the item disabled (+C = 0); a selection on it moves to the next item
    // when that one is enabled. 4ED360: also hidden (+8 = 0). 4ED390: enabled and shown.
    void menu_disable_4ed300(std::uint32_t menu,std::uint32_t index){
        p32(menu_item_4ed0d0(menu,index)+0xcu,0);
        const std::uint32_t sel=u32(menu);
        if(index!=sel||index+1u>=u32(menu+4u))return;                   // signed in the PC: counts stay small
        if(u32(menu_item_4ed0d0(menu,index+1u)+0xcu))p32(menu,sel+1u);
    }
    void menu_hide_4ed360(std::uint32_t menu,std::uint32_t index){
        menu_disable_4ed300(menu,index);p32(menu_item_4ed0d0(menu,index)+8u,0);
    }
    void menu_show_4ed390(std::uint32_t menu,std::uint32_t index){
        p32(menu_item_4ed0d0(menu,index)+0xcu,1);p32(menu_item_4ed0d0(menu,index)+8u,1);
    }
    // 4ED9B0(id, indent): an item without a label (the menu's label table draws it), id in +10.
    std::uint32_t menu_add_id_4ed9b0(std::uint32_t menu,std::uint32_t id,std::uint32_t indent){
        push_440d50(1);
        const std::uint32_t it=call(0x5802cfu,{0x178u});
        if(it)menu_item_4ed100(it);
        p32(it,u32(menu+4u));p32(it+0x10u,id);p32(it+4u,indent);p32(it+0xcu,1);p32(it+8u,1);
        menu_append_4ed080(menu,it);
        p32(menu+4u,u32(menu+4u)+1u);
        if(u32(menu+4u)==1u)p32(menu,0);
        (void)pop_440d70();
        return u32(menu+4u)-1u;
    }
    // 4E7DC0 (init): the panel opened on text 0x348 at the 69D504 rectangle, the menu under
    // it (17 pixels a row); item 1 hidden unless the session is the host's ([7D68AC] +7) or
    // the selected player 659940 is not the first, item 2 hidden (the control shows it).
    std::uint32_t race_menu_init_4e7dc0(std::uint32_t o){
        using driving::X87;
        const std::uint32_t panel=o+0x7cu,menu=o+0x3cu;
        p8(o+0x34u,0);
        vslot(panel,1);                                                  // 48C5B0
        const std::uint32_t a[9]={call(0x465eb0u,{0x348u}),0x6255d5u,0u,u32(0x69d504u),u32(0x69d508u),u32(0x69d50cu),u32(0x69d510u),5u,0u};
        panel_open_48d0c0(panel,a);
        const float width=float(std::int32_t(i16(panel+0x36u)-0x25));  // 48CA90
        menu_init_4ecfb0(menu,0x69d480u,fb(width),1u,0u,0u);
        p32(menu+0x1cu,0x41880000u);                                                                      // 4ED880(17)
        const float y=driving::x87_float(X87(f32(panel+0x1284u))+X87(f32(0x5c1858u))+X87(f32(0x628074u)));   // 48CAE0 + 17
        const float x=driving::x87_float(X87(f32(panel+0x1280u))+X87(f32(0x628074u)));                      // 48CAD0
        p32(menu+0x20u,fb(x));p32(menu+0x24u,fb(y));                                                          // 4ED8A0
        for(std::uint32_t k=0;k<3u;++k)menu_add_id_4ed9b0(menu,k,0);
        const std::uint32_t s=u32(0x7d68acu);
        if((s&&!u8(s+7u))||!u32(0x659940u))menu_hide_4ed360(menu,1);
        menu_hide_4ed360(menu,2);
        p32(o+0x78u,0);
        return 1;
    }
    // 4E7EF0 (control): the panel first (nothing until it has opened, 48CBB0); a pending
    // result is returned once. Item 2 follows the selected player's 830E2E flag; then the
    // input (48F5F0): A on item 0 -> the license screen (+4 = 0x15, result 1 pending), on
    // item 1 -> the leave message (+4 = 0x2E, 4); B -> 2; up / down move the menu.
    std::uint32_t race_menu_control_4e7ef0(std::uint32_t o){
        const std::uint32_t panel=o+0x7cu,menu=o+0x3cu;
        vslot(panel,2);
        if(u8(panel+0x12a4u))return 0;                                    // 48CBB0: not open yet
        if(u8(o+0x34u)){p8(o+0x34u,0);return u32(o+0x38u);}
        if(!u8(0x830e2eu+u32(0x659940u)*0xb8u)){
            if(u32(menu_item_4ed0d0(menu,2)+8u)){
                if(u32(menu)==2u)p32(menu,u32(menu_item_4ed0d0(menu,1)+8u)?1u:0u);   // 4F1CE0
                menu_hide_4ed360(menu,2);
            }
        }else if(!u32(menu_item_4ed0d0(menu,2)+8u))menu_show_4ed390(menu,2);
        switch(vslot(o,5,{1u})){
        case 0:{
            const std::uint32_t item=u32(menu);
            if(item==0u){p32(o+4u,0x15u);p32(o+0x38u,1u);p8(o+0x34u,1);return 0;}
            if(item==1u){message_492690(0x16u,call(0x465eb0u,{0x46au}),0xffffffffu,0xau);p32(o+4u,0x2eu);return 4;}
            return 0;}
        case 1:return 2;
        case 2:menu_prev_4ed250(menu);p32(o+0x78u,u32(menu));return 0;
        case 4:menu_next_4ed2a0(menu);p32(o+0x78u,u32(menu));return 0;
        default:return 0;
        }
    }
    // 4E8040 (display): the panel, and the menu once it is open with no result pending.
    void race_menu_display_4e8040(std::uint32_t o){
        vslot(o+0x7cu,3);
        if(!u8(o+0x7cu+0x12a4u)&&!u8(o+0x34u))menu_draw_4ed3e0(o+0x3cu);
    }
    // ==== the LAN race goal services (the race end modes' 457840 / 456D40) ===================
    // 456790(ecx = CommRace block 7DE418): the earliest finish clock (+3C, 0 = not finished)
    // of the block's players, as the frames left of the 0x256 wait after it; 0 when nobody
    // has finished. 456D40 is it on 7DE418.
    std::uint32_t first_finish_456790(std::uint32_t block){
        bool found=false;std::uint32_t best=0;
        for(std::uint32_t i=0;i<u32(block);++i){
            const std::uint32_t t=u32(block+0x3cu+i*0x6cu);
            if(!t)continue;
            if(!found||t<best)best=t;
            found=true;
        }
        return found?best-u32(0x7f1938u)+0x256u:0u;
    }
    // 4F5DC0(finish clock, time, a2 float bits, total): this player's goal (message 0x1C: the
    // clock 455D40, the finish clock and time as words, a2, the total) to every racing player
    // but this one.
    void goal_send_4f5dc0(std::uint32_t finish,std::uint32_t time,std::uint32_t a2,std::uint32_t total){
        if(!u32(0x7d68acu))return;
        Frame L(*this,0x1020);
        const std::uint32_t W=L(0);
        new_writer(W,L(0x20),0x1000);
        put_value(W,0x1c,1);
        put_value(W,u32(0x7f1938u),2);                                 // 455D40
        put_value(W,finish,2);
        put_value(W,time,2);
        put_value(W,a2,4);
        put_value(W,total,4);
        for(std::int32_t i=0;i<player_count(u32(0x7d68acu));++i){
            const std::uint32_t s=u32(0x7d68acu);
            const std::uint32_t p=player_at(s,std::uint32_t(i));
            if(u32(p+8u)!=3u||!racing_4575b0(u16(p))||p==u32(s+0x58u))continue;
            queue_4f4ed0(p,W);
        }
    }
    // 457840: this player's goal in its CommRace record (slot 7DD138): +28 / +2C / +58 the
    // clock, +5C finished, 7DE784 a player has finished (clock > 0), the finish clock +3C and
    // the total +40 (4505D0, the race manager's frames) once, then 4F5DC0.
    void goal_457840(){
        const std::uint32_t r=0x7de418u+std::uint32_t(u8(0x7dd138u))*0x6cu,clk=u32(0x7f1938u);
        p32(r+0x2cu,clk);p32(r+0x28u,clk);p32(r+0x58u,clk);
        const std::uint32_t total=call(0x4505d0u);
        p8(r+0x5cu,1);
        if(clk)p8(0x7de784u,1);
        if(!u32(r+0x3cu))p32(r+0x3cu,clk);
        if(!u32(r+0x40u))p32(r+0x40u,total);
        goal_send_4f5dc0(u32(r+0x3cu),u32(r+0x44u),0,u32(r+0x40u));
    }
