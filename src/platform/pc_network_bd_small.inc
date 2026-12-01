    // ==== short Demonware functions (accessors, setters, vtable stores, tail jumps): one case
    // each, the original instructions in the comment (work/decomp/bd_small_gen.py). Included in
    // network_native's switch.
    case 0x573350u:eax=0;return true;   // ret
    case 0x573360u:eax=0;return true;   // ret
    case 0x57fd30u:eax=0;return true;   // ret
    case 0x56f200u:eax=net.u8(ecx);return true;   // mov al,BYTE PTR [ecx]; ret
    case 0x524370u:eax=net.u32(ecx+0x1cu);return true;   // mov eax,DWORD PTR [ecx+0x1c]; ret
    case 0x524380u:eax=ecx+0x8u;return true;   // lea eax,[ecx+0x8]; ret
    case 0x525f30u:eax=net.u8(ecx+0x8u);return true;   // mov al,BYTE PTR [ecx+0x8]; ret
    case 0x5274d0u:eax=net.u8(ecx+0x20u);return true;   // mov al,BYTE PTR [ecx+0x20]; ret
    case 0x5274f0u:eax=net.u8(ecx+0x22u);return true;   // mov al,BYTE PTR [ecx+0x22]; ret
    case 0x527510u:eax=net.u8(ecx+0x21u);return true;   // mov al,BYTE PTR [ecx+0x21]; ret
    case 0x527540u:eax=net.u8(ecx+0x23u);return true;   // mov al,BYTE PTR [ecx+0x23]; ret
    case 0x52c360u:eax=net.u32(ecx+0x4cu);return true;   // mov eax,DWORD PTR [ecx+0x4c]; ret
    case 0x534230u:eax=net.u32(ecx+0x34u);return true;   // mov eax,DWORD PTR [ecx+0x34]; ret
    case 0x5344c0u:eax=net.u8(ecx+0xdu);return true;   // mov al,BYTE PTR [ecx+0xd]; ret
    case 0x5344d0u:eax=net.u8(ecx+0xeu);return true;   // mov al,BYTE PTR [ecx+0xe]; ret
    case 0x5344e0u:eax=net.u8(ecx+0x10u);return true;   // mov al,BYTE PTR [ecx+0x10]; ret
    case 0x5344f0u:eax=net.u8(ecx+0x11u);return true;   // mov al,BYTE PTR [ecx+0x11]; ret
    case 0x534c50u:eax=net.u8(ecx+0x2cu);return true;   // mov al,BYTE PTR [ecx+0x2c]; ret
    case 0x534c60u:eax=ecx+0x28u;return true;   // lea eax,[ecx+0x28]; ret
    case 0x535790u:eax=net.u8(ecx+0x1cu);return true;   // mov al,BYTE PTR [ecx+0x1c]; ret
    case 0x535cd0u:eax=ecx+0xcu;return true;   // lea eax,[ecx+0xc]; ret
    case 0x55a940u:eax=ecx+0x10u;return true;   // lea eax,[ecx+0x10]; ret
    case 0x55a950u:eax=net.u32(ecx+0x5cu);return true;   // mov eax,DWORD PTR [ecx+0x5c]; ret
    case 0x563b10u:eax=net.u32(ecx+0xcu);return true;   // mov eax,DWORD PTR [ecx+0xc]; ret
    case 0x563b20u:eax=net.u32(ecx+0x10u);return true;   // mov eax,DWORD PTR [ecx+0x10]; ret
    case 0x5644a0u:eax=net.u32(ecx+0x18u);return true;   // mov eax,DWORD PTR [ecx+0x18]; ret
    case 0x564d80u:eax=ecx+0x18u;return true;   // lea eax,[ecx+0x18]; ret
    case 0x564d90u:eax=net.u32(ecx+0x24u);return true;   // mov eax,DWORD PTR [ecx+0x24]; ret
    case 0x56f220u:eax=ecx+0x1cu;return true;   // lea eax,[ecx+0x1c]; ret
    case 0x56f230u:eax=ecx+0x14u;return true;   // lea eax,[ecx+0x14]; ret
    case 0x56f5c0u:eax=net.u8(ecx+0x4u);return true;   // mov al,BYTE PTR [ecx+0x4]; ret
    case 0x570560u:eax=ecx+0x20u;return true;   // lea eax,[ecx+0x20]; ret
    case 0x5709e0u:eax=ecx+0x34u;return true;   // lea eax,[ecx+0x34]; ret
    case 0x5709f0u:eax=ecx+0x4du;return true;   // lea eax,[ecx+0x4d]; ret
    case 0x570a00u:eax=ecx+0x55u;return true;   // lea eax,[ecx+0x55]; ret
    case 0x524f30u:eax=net.u16(ecx+0x4u);return true;   // mov ax,WORD PTR [ecx+0x4]; ret
    case 0x52efe0u:eax=net.call_list(0x52ef80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x52ef80
    case 0x531210u:eax=net.call_list(0x5307e0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x5307e0
    case 0x534160u:eax=net.call_list(0x5340c0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x5340c0
    case 0x55f380u:eax=net.call_list(0x55f2e0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x55f2e0
    case 0x562e00u:eax=net.u16(ecx+0x18u);return true;   // mov ax,WORD PTR [ecx+0x18]; ret
    case 0x564600u:eax=net.call_list(0x55d1b0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x55d1b0
    case 0x564d60u:eax=net.u16(ecx+0x14u);return true;   // mov ax,WORD PTR [ecx+0x14]; ret
    case 0x565bb0u:net.p8(ecx+0x4u,0x1u);return true;   // EAX left as it was   ; mov BYTE PTR [ecx+0x4],0x1; ret
    case 0x565bc0u:net.p8(ecx+0x4u,0x0u);return true;   // EAX left as it was   ; mov BYTE PTR [ecx+0x4],0x0; ret
    case 0x567e80u:eax=net.call_list(0x567c70u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x567c70
    case 0x5689a0u:eax=net.call_list(0x568540u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x568540
    case 0x569f40u:eax=net.call_list(0x5698f0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x5698f0
    case 0x569f50u:eax=net.call_list(0x5695f0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 0x5695f0
    case 0x56f5d0u:eax=net.u16(ecx+0x6u);return true;   // mov ax,WORD PTR [ecx+0x6]; ret
    case 0x56f5e0u:eax=net.u16(ecx+0x8u);return true;   // mov ax,WORD PTR [ecx+0x8]; ret
    case 0x56f920u:eax=net.u16(ecx+0xcu);return true;   // mov ax,WORD PTR [ecx+0xc]; ret
    case 0x570530u:eax=net.u16(ecx+0x16u);return true;   // mov ax,WORD PTR [ecx+0x16]; ret
    case 0x570540u:eax=net.u16(ecx+0x1au);return true;   // mov ax,WORD PTR [ecx+0x1a]; ret
    case 0x570550u:eax=net.u16(ecx+0x1cu);return true;   // mov ax,WORD PTR [ecx+0x1c]; ret
    case 0x528220u:eax=0x78u;return true;   // mov eax,0x78; ret
    case 0x528230u:eax=0x80u;return true;   // mov eax,0x80; ret
    case 0x528240u:eax=0xc0u;return true;   // mov eax,0xc0; ret
    case 0x528250u:eax=0xc8u;return true;   // mov eax,0xc8; ret
    case 0x563b30u:eax=0x28u;return true;   // mov eax,0x28; ret
    case 0x563e10u:eax=0x64u;return true;   // mov eax,0x64; ret
    case 0x564470u:eax=0x4u;return true;   // mov eax,0x4; ret
    case 0x5230c0u:net.p32(ecx,0x628004u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x628004; ret
    case 0x525140u:net.p32(ecx,0x627ff8u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x627ff8; ret
    case 0x525f10u:net.p32(ecx,0x5eaf7cu);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5eaf7c; ret
    case 0x5272c0u:net.p32(ecx,0x5eb5c0u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5eb5c0; ret
    case 0x527dd0u:net.p32(ecx,0x5eb7b8u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5eb7b8; ret
    case 0x527e30u:net.p32(ecx,0x5eb7c4u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5eb7c4; ret
    case 0x528280u:net.p32(ecx,0x5eb7d4u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5eb7d4; ret
    case 0x5319b0u:net.p8(ecx+0x38u,0x0u);return true;   // EAX left as it was   ; mov BYTE PTR [ecx+0x38],0x0; ret 0x4
    case 0x5319c0u:net.p8(ecx+0x38u,0x1u);return true;   // EAX left as it was   ; mov BYTE PTR [ecx+0x38],0x1; ret 0x4
    case 0x534550u:net.p32(ecx,0x5ecf20u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x5ecf20; ret
    case 0x565ba0u:net.p32(ecx,0x60a5fcu);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x60a5fc; ret
    case 0x565d40u:net.p32(ecx,0x60a608u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x60a608; ret
    case 0x5664a0u:net.p32(ecx,0x0u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x0; ret
    case 0x566710u:net.p32(ecx,0x60a6a8u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x60a6a8; ret
    case 0x566720u:net.p32(ecx,0x60a9d8u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x60a9d8; ret
    case 0x56edb0u:net.p32(ecx,0x60d004u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x60d004; ret
    case 0x524600u:eax=net.call_list(0x524390u,std::vector<std::uint32_t>(args,args+n),(ecx+0x8u));return true;   // add ecx,0x8; jmp 0x524390
    case 0x525490u:eax=net.call_list(0x523df0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x4u));return true;   // add ecx,0x4; jmp 0x523df0
    case 0x52aa20u:eax=net.call_list(0x52a9b0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x8u));return true;   // add ecx,0x8; jmp 0x52a9b0
    case 0x5335b0u:eax=net.call_list(0x5336a0u,std::vector<std::uint32_t>(args,args+n),(ecx-0x8u));return true;   // sub ecx,0x8; jmp 0x5336a0
    case 0x5358c0u:eax=net.call_list(0x524cf0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x4u));return true;   // add ecx,0x4; jmp 0x524cf0
    case 0x55a970u:net.p32(ecx+0x60u,0x3u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx+0x60],0x3; ret
    case 0x55a980u:net.p32(ecx+0x60u,0x4u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx+0x60],0x4; ret
    case 0x55abe0u:eax=net.call_list(0x5340c0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x50u));return true;   // add ecx,0x50; jmp 0x5340c0
    case 0x56ec30u:eax=net.call_list(0x56ed80u,std::vector<std::uint32_t>(args,args+n),(ecx-0x4u));return true;   // sub ecx,0x4; jmp 0x56ed80
    case 0x56f210u:net.p8(ecx,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx],al; ret 0x4
    case 0x525f20u:net.p8(ecx+0x8u,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx+0x8],al; ret 0x4
    case 0x5274e0u:net.p8(ecx+0x20u,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx+0x20],al; ret 0x4
    case 0x527500u:net.p8(ecx+0x22u,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx+0x22],al; ret 0x4
    case 0x527520u:net.p8(ecx+0x21u,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx+0x21],al; ret 0x4
    case 0x527530u:net.p8(ecx+0x23u,a(0));eax=a(0);return true;   // mov al,BYTE PTR [esp+0x4]; mov BYTE PTR [ecx+0x23],al; ret 0x4
    case 0x525b90u:net.p32(ecx,0x5eaf84u);eax=net.call_list(0x525f10u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eaf84; jmp 0x525f10
    case 0x527b80u:net.p32(ecx,0x5eb724u);eax=net.call_list(0x527dd0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb724; jmp 0x527dd0
    case 0x528170u:net.p32(ecx,0x5eb7e0u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb7e0; jmp 0x52f040
    case 0x528560u:net.p32(ecx,0x5eb9d0u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9d0; jmp 0x52f040
    case 0x528620u:net.p32(ecx,0x5eb9d8u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9d8; jmp 0x52f040
    case 0x5286e0u:net.p32(ecx,0x5eb9e0u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9e0; jmp 0x52f040
    case 0x5287a0u:net.p32(ecx,0x5eb9e8u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9e8; jmp 0x52f040
    case 0x528970u:net.p32(ecx,0x5eb9f0u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9f0; jmp 0x52f040
    case 0x528a30u:net.p32(ecx,0x5eb9f8u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eb9f8; jmp 0x52f040
    case 0x528b50u:net.p32(ecx,0x5eba00u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba00; jmp 0x52f040
    case 0x528c10u:net.p32(ecx,0x5eba08u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba08; jmp 0x52f040
    case 0x528cd0u:net.p32(ecx,0x5eba10u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba10; jmp 0x52f040
    case 0x528d90u:net.p32(ecx,0x5eba18u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba18; jmp 0x52f040
    case 0x528e70u:net.p32(ecx,0x5eba20u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba20; jmp 0x52f040
    case 0x528f50u:net.p32(ecx,0x5eba28u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba28; jmp 0x52f040
    case 0x529030u:net.p32(ecx,0x5eba30u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba30; jmp 0x52f040
    case 0x529110u:net.p32(ecx,0x5eba38u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba38; jmp 0x52f040
    case 0x5291f0u:net.p32(ecx,0x5eba40u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba40; jmp 0x52f040
    case 0x5293c0u:net.p32(ecx,0x5eba48u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba48; jmp 0x52f040
    case 0x529500u:net.p32(ecx,0x5eba50u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba50; jmp 0x52f040
    case 0x5295e0u:net.p32(ecx,0x5eba58u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba58; jmp 0x52f040
    case 0x5296c0u:net.p32(ecx,0x5eba60u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba60; jmp 0x52f040
    case 0x5297a0u:net.p32(ecx,0x5eba68u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba68; jmp 0x52f040
    case 0x529880u:net.p32(ecx,0x5eba70u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba70; jmp 0x52f040
    case 0x529960u:net.p32(ecx,0x5eba78u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba78; jmp 0x52f040
    case 0x529a40u:net.p32(ecx,0x5eba80u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba80; jmp 0x52f040
    case 0x529d90u:net.p32(ecx,0x5eba90u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5eba90; jmp 0x52f040
    case 0x52a070u:net.p32(ecx,0x5ebaa4u);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ebaa4; jmp 0x52f040
    case 0x52ef70u:net.p32(ecx,0x5ec36cu);eax=net.call_list(0x52edf0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec36c; jmp 0x52edf0
    case 0x52f040u:net.p32(ecx,0x5ec404u);eax=net.call_list(0x525140u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec404; jmp 0x525140
    case 0x52f180u:net.p32(ecx,0x5ec40cu);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec40c; jmp 0x52f040
    case 0x52f370u:net.p32(ecx,0x5ec41cu);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec41c; jmp 0x52f040
    case 0x52f6c0u:net.p32(ecx,0x5ec42cu);eax=net.call_list(0x52f040u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec42c; jmp 0x52f040
    case 0x52f910u:net.p32(ecx,0x5ec43cu);eax=net.call_list(0x525140u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x5ec43c; jmp 0x525140
    case 0x563b00u:net.p32(ecx,0x609ce8u);eax=net.call_list(0x525140u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609ce8; jmp 0x525140
    case 0x564200u:net.p32(ecx,0x609e64u);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609e64; jmp 0x564c80
    case 0x564250u:net.p32(ecx,0x609e78u);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609e78; jmp 0x564c80
    case 0x5642f0u:net.p32(ecx,0x609e8cu);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609e8c; jmp 0x564c80
    case 0x564380u:net.p32(ecx,0x609ea0u);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609ea0; jmp 0x564c80
    case 0x564410u:net.p32(ecx,0x609eb4u);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609eb4; jmp 0x564c80
    case 0x564460u:net.p32(ecx,0x609ec8u);eax=net.call_list(0x564c80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x609ec8; jmp 0x564c80
    case 0x564c80u:net.p32(ecx,0x60a124u);eax=net.call_list(0x525140u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x60a124; jmp 0x525140
    case 0x565f10u:net.p32(ecx,0x60a6b4u);eax=net.call_list(0x566710u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x60a6b4; jmp 0x566710
    case 0x5664f0u:net.p32(ecx,0x60a9e4u);eax=net.call_list(0x566720u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov DWORD PTR [ecx],0x60a9e4; jmp 0x566720
    case 0x56f180u:net.p32(ecx,0x0u);net.p8(ecx+0x4u,0x0u);return true;   // EAX left as it was   ; mov DWORD PTR [ecx],0x0; mov BYTE PTR [ecx+0x4],0x0; ret
    case 0x562df0u:net.p16(ecx+0x18u,a(0));eax=a(0);return true;   // mov ax,WORD PTR [esp+0x4]; mov WORD PTR [ecx+0x18],ax; ret 0x4
    case 0x564d70u:net.p16(ecx+0x14u,a(0));eax=a(0);return true;   // mov ax,WORD PTR [esp+0x4]; mov WORD PTR [ecx+0x14],ax; ret 0x4
    case 0x562c10u:net.p32(ecx,0x609c28u);eax=net.call_list(0x55d1b0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x8u));return true;   // mov DWORD PTR [ecx],0x609c28; add ecx,0x8; jmp 0x55d1b0
    case 0x563370u:net.p32(ecx,0x609cbcu);eax=net.call_list(0x55d1b0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x8u));return true;   // mov DWORD PTR [ecx],0x609cbc; add ecx,0x8; jmp 0x55d1b0
    case 0x5705f0u:net.p32(ecx,0x60c1f4u);eax=net.call_list(0x524cf0u,std::vector<std::uint32_t>(args,args+n),(ecx+0x20u));return true;   // mov DWORD PTR [ecx],0x60c1f4; add ecx,0x20; jmp 0x524cf0
    case 0x570890u:net.p32(ecx,0x60d658u);eax=net.call_list(0x5705f0u,std::vector<std::uint32_t>(args,args+n),(ecx+0xcu));return true;   // mov DWORD PTR [ecx],0x60d658; add ecx,0xc; jmp 0x5705f0
    // -- hand-ported (patterns the generator does not take)
    case 0x55ac40u:eax=net.call_list(net.u32(net.u32(ecx)+0x1cu),std::vector<std::uint32_t>(args,args+n),ecx);return true;   // mov eax,[ecx]; jmp [eax+0x1c]
    case 0x5656b0u:net.p8(ecx,0);eax=ecx;return true;   // mov eax,ecx; mov BYTE PTR [eax],0x0; ret
    case 0x5272b0u:net.p32(ecx,0x5eb5c0u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x5eb5c0; ret
    case 0x527dc0u:net.p32(ecx,0x5eb7b8u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x5eb7b8; ret
    case 0x527e20u:net.p32(ecx,0x5eb7c4u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x5eb7c4; ret
    case 0x534540u:net.p32(ecx,0x5ecf20u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x5ecf20; ret
    case 0x55a960u:net.p32(ecx+0x60u,1);eax=1;return true;   // mov eax,0x1; mov [ecx+0x60],eax; ret
    case 0x5664b0u:net.p32(ecx,0);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x0; ret
    case 0x56eda0u:net.p32(ecx,0x60d004u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x60d004; ret
    case 0x56f580u:net.p32(ecx,0x60bbf0u);eax=ecx;return true;   // mov eax,ecx; mov DWORD PTR [eax],0x60bbf0; ret
    case 0x524d30u:net.p32(ecx,net.u32(a(0)));eax=a(0);return true;   // mov eax,[esp+4]; mov edx,[eax]; mov [ecx],edx; ret 4
    case 0x564500u:eax=net.u32(ecx+0xcu)==0u?1u:0u;return true;   // mov edx,[ecx+0xc]; xor eax,eax; test edx,edx; sete al; ret
    case 0x564da0u:eax=net.u32(ecx+0x20u)*4u+0x10u;return true;   // mov eax,[ecx+0x20]; lea eax,[eax*4+0x10]; ret
    case 0x566230u:net.p32(ecx,a(0));eax=ecx;return true;   // mov eax,ecx; mov ecx,[esp+4]; mov [eax],ecx; ret 4
    case 0x522270u:net.p32(0x85de60u,a(0));eax=a(0);return true;   // mov eax,[esp+4]; mov ds:0x85de60,eax; ret 4
    case 0x52aba0u:net.p32(ecx+4u,a(0));eax=ecx;return true;   // mov eax,ecx; mov ecx,[esp+4]; mov [eax+4],ecx; ret 4
    case 0x534c40u:eax=net.u32(ecx+0x30u)!=4u?1u:0u;return true;   // mov edx,[ecx+0x30]; xor eax,eax; cmp edx,4; setne al; ret
    case 0x535e50u:net.p8(ecx,0x1e);net.p16(ecx+2u,1);eax=ecx;return true;   // mov eax,ecx; mov BYTE [eax],0x1e; mov WORD [eax+2],1; ret
    case 0x5637f0u:eax=net.vcall(net.u32(ecx+0x1cu),0xc)+8u;return true;   // mov ecx,[ecx+0x1c]; mov eax,[ecx]; call [eax+0xc]; add eax,8; ret
    case 0x564cf0u:eax=net.u32(ecx+8u)!=2u?1u:0u;return true;   // mov edx,[ecx+8]; xor eax,eax; cmp edx,2; setne al; ret
    case 0x5653e0u:eax=net.call_list(0x525a30u,std::vector<std::uint32_t>(args,args+n),net.call(0x5242d0u,{},ecx));return true;   // call 0x5242d0; mov ecx,eax; jmp 0x525a30
    case 0x56f1d0u:eax=net.i32(ecx)>0?1u:0u;return true;   // mov edx,[ecx]; xor eax,eax; test edx,edx; setg al; ret 4
    case 0x524d20u:net.p32(ecx,net.u32(a(0)));eax=ecx;return true;   // mov eax,ecx; mov ecx,[esp+4]; mov edx,[ecx]; mov [eax],edx; ret 4
    case 0x525f40u:net.p32(ecx,0);net.p32(ecx+4u,0);net.p8(ecx+8u,0);eax=ecx;return true;   // mov eax,ecx; xor ecx,ecx; [eax]=0, [eax+4]=0, BYTE [eax+8]=0; ret
    case 0x55e300u:net.p32(ecx,net.u32(ecx)+a(0));eax=a(0);return true;   // [ecx] += [esp+4]; ret 4
    case 0x565590u:eax=net.call(0x5667b0u,{ecx+4u});return true;   // add ecx,4; push ecx; call 0x5667b0; add esp,4; ret
    case 0x565b90u:net.p32(ecx,0x60a5fcu);net.p8(ecx+4u,0);eax=ecx;return true;   // mov eax,ecx; [eax]=0x60a5fc; BYTE [eax+4]=0; ret
    case 0x56f170u:net.p32(ecx,0);net.p8(ecx+4u,0);eax=ecx;return true;   // mov eax,ecx; [eax]=0; BYTE [eax+4]=0; ret
    case 0x565b20u:for(std::uint32_t k=0;k<16u;k+=4)net.p32(ecx+k,0);eax=0;return true;   // xor eax,eax; [ecx..ecx+0xc]=0; ret
    case 0x5240c0u:net.p32(ecx,0x1010101u);net.p32(ecx+4u,0x1010101u);eax=ecx;return true;   // mov eax,ecx; [eax]=[eax+4]=0x1010101; ret
    case 0x535f00u:net.call(0x524e80u,{},ecx+4u);eax=ecx;return true;   // lea ecx,[esi+4]; call 0x524e80; mov eax,esi; ret
    case 0x55e310u:net.p32(ecx+0x10u,net.u32(ecx+0x10u)+a(0));eax=a(0);return true;   // [ecx+0x10] += [esp+4]; ret 4
    case 0x55e3a0u:net.p32(ecx+0x2cu,net.u32(ecx+0x2cu)+a(0));eax=a(0);return true;   // [ecx+0x2c] += [esp+4]; ret 4
    case 0x55e3b0u:net.p32(ecx+0x30u,net.u32(ecx+0x30u)+a(0));eax=a(0);return true;   // [ecx+0x30] += [esp+4]; ret 4
    case 0x524d40u:eax=net.u32(ecx)==net.u32(a(0))?1u:0u;return true;   // eax = [ecx]-[[esp+4]]; neg; sbb; inc: 1 when equal; ret 4
    case 0x525eb0u:eax=net.call(0x580bc2u,{net.u32(a(0)-4u)});return true;   // [esp+4] = [[esp+4]-4]; jmp 0x580bc2 (free of the block's header)
    case 0x5653f0u:net.p32(ecx,0x60a2f8u);net.p32(ecx+4u,0xffffffffu);eax=ecx;return true;   // mov eax,ecx; [eax]=0x60a2f8; [eax+4]=-1; ret
    case 0x565b80u:for(std::uint32_t k=0;k<16u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;   // mov eax,ecx; xor ecx,ecx; [eax..eax+0xc]=0; ret
    case 0x565d30u:net.p32(ecx,0x60a608u);net.p32(ecx+4u,0xffffffffu);eax=ecx;return true;   // mov eax,ecx; [eax]=0x60a608; [eax+4]=-1; ret
    case 0x5663c0u:{const std::uint32_t v=net.u32(ecx);net.p32(ecx,v+1u);net.p32(a(0),v);eax=a(0);return true;}   // edx=[ecx]; [ecx]=edx+1; [[esp+4]]=edx; ret 8
    // -- batch 2 (deleting destructors and the other patterns)
    case 0x524cb0u:net.call(0x524880u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 524880(); a0&1: 523200(this)
    case 0x525cb0u:net.call(0x525b90u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 525B90(); a0&1: 523200(this)
    case 0x525cd0u:net.call(0x525f10u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 525F10(); a0&1: 523200(this)
    case 0x527290u:net.call(0x526e80u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 526E80(); a0&1: 523200(this)
    case 0x5273e0u:net.call(0x4316a0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 4316A0(); a0&1: 523200(this)
    case 0x5278a0u:net.call(0x527770u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 527770(); a0&1: 523200(this)
    case 0x527bc0u:net.call(0x527b80u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 527B80(); a0&1: 523200(this)
    case 0x528130u:net.call(0x527f80u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 527F80(); a0&1: 523200(this)
    case 0x528260u:net.call(0x528280u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528280(); a0&1: 523200(this)
    case 0x528540u:net.call(0x528560u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528560(); a0&1: 523200(this)
    case 0x528600u:net.call(0x528620u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528620(); a0&1: 523200(this)
    case 0x5286c0u:net.call(0x5286e0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5286E0(); a0&1: 523200(this)
    case 0x528780u:net.call(0x5287a0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5287A0(); a0&1: 523200(this)
    case 0x528a10u:net.call(0x528a30u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528A30(); a0&1: 523200(this)
    case 0x528b30u:net.call(0x528b50u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528B50(); a0&1: 523200(this)
    case 0x528bf0u:net.call(0x528c10u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528C10(); a0&1: 523200(this)
    case 0x528cb0u:net.call(0x528cd0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528CD0(); a0&1: 523200(this)
    case 0x528d70u:net.call(0x528d90u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528D90(); a0&1: 523200(this)
    case 0x528e50u:net.call(0x528e70u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528E70(); a0&1: 523200(this)
    case 0x528f30u:net.call(0x528f50u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528F50(); a0&1: 523200(this)
    case 0x529010u:net.call(0x529030u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529030(); a0&1: 523200(this)
    case 0x5290f0u:net.call(0x529110u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529110(); a0&1: 523200(this)
    case 0x5291d0u:net.call(0x5291f0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5291F0(); a0&1: 523200(this)
    case 0x5293a0u:net.call(0x5293c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5293C0(); a0&1: 523200(this)
    case 0x5294e0u:net.call(0x529500u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529500(); a0&1: 523200(this)
    case 0x5295c0u:net.call(0x5295e0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5295E0(); a0&1: 523200(this)
    case 0x5296a0u:net.call(0x5296c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5296C0(); a0&1: 523200(this)
    case 0x529780u:net.call(0x5297a0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5297A0(); a0&1: 523200(this)
    case 0x529860u:net.call(0x529880u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529880(); a0&1: 523200(this)
    case 0x529940u:net.call(0x529960u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529960(); a0&1: 523200(this)
    case 0x529a20u:net.call(0x529a40u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529A40(); a0&1: 523200(this)
    case 0x529ab0u:net.call(0x528170u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 528170(); a0&1: 523200(this)
    case 0x529d50u:net.call(0x5651d0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5651D0(); a0&1: 523200(this)
    case 0x529d70u:net.call(0x529d90u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529D90(); a0&1: 523200(this)
    case 0x529da0u:net.call(0x529dc0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 529DC0(); a0&1: 523200(this)
    case 0x52a050u:net.call(0x52a070u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52A070(); a0&1: 523200(this)
    case 0x52a080u:net.call(0x52a0a0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52A0A0(); a0&1: 523200(this)
    case 0x52c2b0u:net.call(0x52c220u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52C220(); a0&1: 523200(this)
    case 0x52d420u:net.call(0x52d440u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52D440(); a0&1: 523200(this)
    case 0x52ea10u:net.call(0x52e5a0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52E5A0(); a0&1: 523200(this)
    case 0x52ef50u:net.call(0x52edf0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52EDF0(); a0&1: 523200(this)
    case 0x52f020u:net.call(0x52ef70u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52EF70(); a0&1: 523200(this)
    case 0x52f080u:net.call(0x52f040u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52F040(); a0&1: 523200(this)
    case 0x52f200u:net.call(0x52f180u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52F180(); a0&1: 523200(this)
    case 0x52f3e0u:net.call(0x52f370u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52F370(); a0&1: 523200(this)
    case 0x52f760u:net.call(0x52f6c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52F6C0(); a0&1: 523200(this)
    case 0x52f960u:net.call(0x52f910u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 52F910(); a0&1: 523200(this)
    case 0x531880u:net.call(0x531120u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 531120(); a0&1: 523200(this)
    case 0x5336a0u:net.call(0x5335c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5335C0(); a0&1: 523200(this)
    case 0x534340u:net.call(0x534170u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 534170(); a0&1: 523200(this)
    case 0x535410u:net.call(0x535350u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 535350(); a0&1: 523200(this)
    case 0x5358d0u:net.call(0x535860u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 535860(); a0&1: 523200(this)
    case 0x55aa90u:net.call(0x55a9d0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 55A9D0(); a0&1: 523200(this)
    case 0x55b8e0u:net.call(0x55b570u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 55B570(); a0&1: 523200(this)
    case 0x55c970u:net.call(0x55c8b0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 55C8B0(); a0&1: 523200(this)
    case 0x560280u:net.call(0x55f390u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 55F390(); a0&1: 523200(this)
    case 0x562dd0u:net.call(0x562c10u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 562C10(); a0&1: 523200(this)
    case 0x563350u:net.call(0x562eb0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 562EB0(); a0&1: 523200(this)
    case 0x5634d0u:net.call(0x563370u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 563370(); a0&1: 523200(this)
    case 0x563760u:net.call(0x5636e0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5636E0(); a0&1: 523200(this)
    case 0x563ae0u:net.call(0x5638c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5638C0(); a0&1: 523200(this)
    case 0x5641c0u:net.call(0x563f70u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 563F70(); a0&1: 523200(this)
    case 0x564210u:net.call(0x564200u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564200(); a0&1: 523200(this)
    case 0x564260u:net.call(0x564250u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564250(); a0&1: 523200(this)
    case 0x564300u:net.call(0x5642f0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5642F0(); a0&1: 523200(this)
    case 0x564390u:net.call(0x564380u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564380(); a0&1: 523200(this)
    case 0x564420u:net.call(0x564410u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564410(); a0&1: 523200(this)
    case 0x564480u:net.call(0x564460u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564460(); a0&1: 523200(this)
    case 0x564c60u:net.call(0x564660u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564660(); a0&1: 523200(this)
    case 0x564d20u:net.call(0x564c80u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564C80(); a0&1: 523200(this)
    case 0x5651b0u:net.call(0x564f30u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 564F30(); a0&1: 523200(this)
    case 0x5661f0u:net.call(0x565f10u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 565F10(); a0&1: 523200(this)
    case 0x566210u:net.call(0x566710u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 566710(); a0&1: 523200(this)
    case 0x5666d0u:net.call(0x5664f0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5664F0(); a0&1: 523200(this)
    case 0x5666f0u:net.call(0x566720u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 566720(); a0&1: 523200(this)
    case 0x5674a0u:net.call(0x5674c0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5674C0(); a0&1: 523200(this)
    case 0x569080u:net.call(0x568e10u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 568E10(); a0&1: 523200(this)
    case 0x56a760u:net.call(0x56a190u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 56A190(); a0&1: 523200(this)
    case 0x56bed0u:net.call(0x5705f0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 5705F0(); a0&1: 523200(this)
    case 0x56c190u:net.call(0x56bca0u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 56BCA0(); a0&1: 523200(this)
    case 0x56ed80u:net.call(0x568d80u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 568D80(); a0&1: 523200(this)
    case 0x570a10u:net.call(0x570890u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 570890(); a0&1: 523200(this)
