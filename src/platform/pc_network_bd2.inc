    // ==== Demonware: short functions ported by hand (bdReference<T> counting at +4, the
    // constructors over 56F580 / 564D00 / 524CD0, the comparisons, the +10 buffer release
    // through 523200). Included in network_native's switch; the original in the comments.
    case 0x526320u:eax=net.call(0x526200u,{0u,a(0),5u},ecx);return true;   // 526200(this; 0, a0, 5); ret 4
    case 0x534240u:net.p32(a(0),net.u32(ecx+a(1)*4u+0x24u));eax=a(0);return true;   // [a0] = [ecx+a1*4+0x24]; ret 8
    case 0x5655c0u:net.p32(ecx,0x60a2f8u);eax=net.call(0x5667b0u,{ecx+4u});return true;   // [ecx]=0x60a2f8; 5667B0(ecx+4)
    case 0x5663a0u:net.p32(a(0),net.u32(a(1))+net.u32(ecx));eax=a(0);return true;   // [a0] = [a1] + [ecx]; ret 8
    case 0x56bd30u:net.call(0x56b3d0u,{},ecx);net.p32(ecx+0x38u,1u);eax=1u;return true;   // 56B3D0(); [esi+0x38]=1
    case 0x56ee30u:net.p32(ecx+8u,a(0));net.p32(ecx+0xcu,a(1));eax=a(0);return true;   // [ecx+8]=a0; [ecx+0xc]=a1; ret 8
    case 0x56f1e0u:net.p32(ecx,net.u32(ecx)-a(0));net.p8(ecx+4u,1);eax=a(0);return true;   // [ecx] -= a0; BYTE [ecx+4]=1; ret 4
    case 0x524cd0u:net.call(0x534a20u,{},ecx);net.p32(ecx,0xff00ff00u);eax=ecx;return true;   // 534A20(); [esi]=0xff00ff00; eax=esi
    case 0x524e80u:net.call(0x524cd0u,{},ecx);net.p16(ecx+4u,0);eax=ecx;return true;   // 524CD0(); WORD [esi+4]=0
    case 0x527490u:net.p32(ecx+4u,net.u32(a(0)));net.p32(ecx+8u,net.u32(a(0)+4u));eax=net.u32(a(0)+4u);return true;   // [ecx+4..+8] = [a0..a0+4]; ret 4
    case 0x52b200u:net.p32(ecx,a(0));net.p32(ecx+4u,0);eax=ecx;return true;   // [ecx]=a0; [ecx+4]=0; ret 4
    case 0x52e2b0u:net.p32(ecx,0);net.p32(ecx+4u,a(0));eax=ecx;return true;   // [ecx]=0; [ecx+4]=a0; ret 4
    case 0x56ede0u:net.p8(ecx,0x29);net.p8(ecx+0x10u,1);net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);eax=ecx;return true;   // BYTE[0]=0x29, BYTE[0x10]=1, [0x14]=[0x18]=0
    case 0x56f7b0u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60d2e4u);eax=ecx;return true;   // 56F580(); [esi]=0x60d2e4
    case 0x56f8d0u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60d2ecu);eax=ecx;return true;   // 56F580(); [esi]=0x60d2ec
    case 0x56f9f0u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60d2f4u);eax=ecx;return true;   // 56F580(); [esi]=0x60d2f4
    case 0x56fb00u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60d2fcu);eax=ecx;return true;   // 56F580(); [esi]=0x60d2fc
    case 0x564ca0u:eax=a(1)>=1u?net.u8(a(0)):0u;return true;   // a1 >= 1 ? BYTE [a0] : 0 (cdecl)
    case 0x5663d0u:net.p32(a(0),net.u32(ecx)-net.u32(a(1)));eax=a(0);return true;   // [a0] = [ecx] - [a1]; ret 8
    case 0x5262e0u:eax=net.call(0x526200u,{a(0),a(1),1u},ecx);return true;   // 526200(this; a0, a1, 1); ret 8
    case 0x526300u:eax=net.call(0x526200u,{a(0),a(1),2u},ecx);return true;   // 526200(this; a0, a1, 2); ret 8
    case 0x564f90u:eax=net.call(0x564de0u,{net.u32(ecx+0x1cu),a(0)},ecx+0x18u);return true;   // 564DE0(ecx+0x18; [ecx+0x1c], a0); ret 4
    case 0x5655a0u:eax=net.call(0x5667e0u,{ecx+4u,a(0)});return true;   // 5667E0(ecx+4, a0) cdecl; ret 4
    case 0x524120u:for(std::uint32_t k=0;k<16u;k+=4)net.p32(ecx+k,0x1010101u);eax=ecx;return true;   // [ecx..ecx+0xc] = 0x1010101
    case 0x525a10u:eax=net.call(0x534a70u,{a(0),a(1)});return true;   // 534A70(a0, a1) cdecl; ret 8
    case 0x535ba0u:net.p8(ecx,0x14);net.p16(ecx+2u,1);net.p32(ecx+4u,a(0));eax=ecx;return true;   // BYTE[0]=0x14; WORD[2]=1; [4]=a0; ret 4
    case 0x524d00u:net.call(0x534a20u,{},ecx);net.p32(ecx,net.u32(a(0)));eax=ecx;return true;   // 534A20(); [esi]=[a0]; ret 4
    // the deleting tails: a release (5257E0 / 52EAB0 / 52FCD0 / 531B50 / 567E20 / 568370 /
    // 568940 / 5689D0 / 569FC0) then 523200([esi+0x10]) frees the buffer
    case 0x525840u:net.call(0x5257e0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x52edd0u:net.call(0x52eab0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x530430u:net.call(0x52fcd0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x531ef0u:net.call(0x531b50u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x5682d0u:net.call(0x567e20u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x5688c0u:net.call(0x568370u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x5689b0u:net.call(0x568940u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x568d60u:net.call(0x5689d0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x56a020u:net.call(0x569fc0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});return true;
    case 0x535770u:eax=(!net.u8(ecx+0x1cu)&&net.u8(ecx+0x1du)<5u)?1u:0u;return true;   // BYTE [ecx+0x1c] == 0 and BYTE [ecx+0x1d] < 5
    case 0x561950u:eax=net.call(0x58165du,{ecx+0x10u,0xcu,0x80u,0x55e5d0u});return true;   // `eh vector constructor iterator'(ecx+0x10, 0xc, 0x80, 55E5D0)
    case 0x5663f0u:eax=net.i32(ecx)>net.i32(a(0))?1u:0u;return true;   // [ecx] > [a0] (signed); ret 4
    case 0x566410u:eax=net.i32(ecx)<net.i32(a(0))?1u:0u;return true;   // [ecx] < [a0] (signed); ret 4
    case 0x566430u:eax=net.i32(ecx)<=net.i32(a(0))?1u:0u;return true;   // [ecx] <= [a0] (signed); ret 4
    case 0x5749d0u:eax=0x10000000u-net.u32(net.u32(a(0)+0xcu));net.p32(a(1),eax);eax=a(1);return true;   // [a1] = 0x10000000 - [[a0+0xc]] (cdecl)
    case 0x5272f0u:{const std::uint32_t r=a(1);   // bdReference release of a1 (ret 8): -1 at +4, deleted at 0; AL=1
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=1u;return true;}
    case 0x527e00u:{const std::uint32_t r=a(0);   // the same on a0 (ret 4); AL=0
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=0u;return true;}
    case 0x5230d0u:{const std::uint32_t r=a(0);   // the same, the destructor as a tail jump (ret 4)
        eax=0;if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x528150u:{const std::uint32_t r=net.u32(0x85deccu);   // the 85DECC singleton deleted, then cleared
        eax=r;if(r){net.vcall(r,0,{1u});net.p32(0x85deccu,0);}return true;}
    case 0x5241d0u:{const std::uint32_t r=net.u32(0x85deb8u);   // the 85DEB8 singleton freed (523200), then cleared
        eax=r;if(r){net.call(0x523200u,{r});net.p32(0x85deb8u,0);}return true;}
    // bdReference copies: [a0] = [ecx+k], +1 at its +4 when not null (ret 4)
    case 0x534420u:{const std::uint32_t r=net.u32(ecx);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x5277f0u:{const std::uint32_t r=net.u32(ecx+0x1cu);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x5300e0u:{const std::uint32_t r=net.u32(ecx+0x2cu);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x534500u:{const std::uint32_t r=net.u32(ecx+8u);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x534520u:{const std::uint32_t r=net.u32(ecx+0x10u);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x55c950u:{const std::uint32_t r=net.u32(ecx+0xcu);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x55e2e0u:{const std::uint32_t r=net.u32(ecx+4u);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x56bdc0u:{const std::uint32_t r=net.u32(ecx+0x34u);net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x5634b0u:net.p32(ecx,0x609cbcu);net.p16(ecx+4u,0);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x523cd0u:eax=net.u8(ecx+0x21u)==1u?net.call(0x523bd0u,{a(0),0u,0x1fu,0u},ecx):0u;return true;   // BYTE [ecx+0x21]==1: 523BD0(a0, 0, 0x1f, 0); ret 4
    case 0x524100u:eax=(net.u32(ecx)==net.u32(a(0))&&net.u32(ecx+4u)==net.u32(a(0)+4u))?1u:0u;return true;   // repz cmpsd x2: the 8 bytes equal; ret 4
    case 0x55e5b0u:{const std::uint32_t r=net.u32(ecx+0x64u);   // [ecx+0x64] null or 561720() true -> 1 (else 561720's AL)
        if(!r){eax=1u;return true;}
        const std::uint32_t v=net.call(0x561720u,{},r);eax=(v&0xffu)?1u:v;return true;}
    case 0x564d00u:net.p32(ecx+4u,0);net.p32(ecx,0x60a124u);net.p32(ecx+8u,a(0));eax=ecx;return true;   // [4]=0; [0]=0x60a124; [8]=a0; ret 4
    case 0x5656c0u:if(net.u8(ecx)){net.call(0x571060u,{ecx+4u});net.p8(ecx,0);}eax=0;return true;   // BYTE [esi]: 571060(esi+4), BYTE [esi]=0
    case 0x565bf0u:{const std::uint32_t o=a(0);   // [[a0+4]]->slot 1([a0]); BYTE [[a0+8]+0x14]=0 (cdecl)
        net.vcall(net.u32(o+4u),4,{net.u32(o)});net.p8(net.u32(o+8u)+0x14u,0);eax=0;return true;}
    case 0x565e30u:eax=net.call(0x566bc0u,{ecx+4u,a(0),a(1)});return true;   // 566BC0(ecx+4, a0, a1) cdecl; ret 8
    case 0x522340u:for(std::uint32_t k=0;k<12u;k+=4)net.p32(ecx+0x14u+k,net.u32(a(0)+k));eax=net.u32(a(0)+8u);return true;   // [ecx+0x14..+0x1c] = [a0..a0+8]; ret 4
    case 0x524ee0u:net.call(0x524d30u,{a(0)},ecx);net.p16(ecx+4u,a(1));eax=a(0);return true;   // 524D30(a0); WORD [esi+4]=a1; ret 8
    case 0x530450u:net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,0);net.p32(ecx+8u,0);net.p32(ecx+4u,0);eax=0;return true;   // 523200([esi]); [0]=[8]=[4]=0
    case 0x570570u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60c1f4u);net.call(0x524e80u,{},ecx+0x20u);eax=ecx;return true;   // 56F580(); [esi]=0x60c1f4; 524E80(esi+0x20)
    case 0x570870u:net.call(0x56f580u,{},ecx);net.p32(ecx,0x60d658u);net.call(0x570570u,{},ecx+0xcu);eax=ecx;return true;   // 56F580(); [esi]=0x60d658; 570570(esi+0xc)
    case 0x578bc0u:eax=net.call(0x5781c0u,{a(0),a(1),0u,a(2)});return true;   // 5781C0(a0, a1, 0, a2) cdecl
    // the bdMessage type constructors: 564D00(type), vtable, +10 = 0
    case 0x5641e0u:net.call(0x564d00u,{0xeu},ecx);net.p32(ecx,0x609e64u);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x564230u:net.call(0x564d00u,{6u},ecx);net.p32(ecx,0x609e78u);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x5642d0u:net.call(0x564d00u,{7u},ecx);net.p32(ecx,0x609e8cu);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x564360u:net.call(0x564d00u,{9u},ecx);net.p32(ecx,0x609ea0u);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x5643f0u:net.call(0x564d00u,{0xau},ecx);net.p32(ecx,0x609eb4u);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x564440u:net.call(0x564d00u,{0xbu},ecx);net.p32(ecx,0x609ec8u);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x562e10u:net.call(0x564d00u,{2u},ecx);net.p32(ecx,0x609c2cu);net.p32(ecx+0x10u,0);net.p32(ecx+0x14u,0);eax=ecx;return true;
    case 0x565e50u:if(net.u32(ecx+4u)==0xffffffffu){eax=1u;return true;}   // [ecx+4] == -1 -> 1, else 5667B0(ecx+4) == 0
        eax=(net.call(0x5667b0u,{ecx+4u})&0xffu)?0u:1u;return true;
    case 0x5720e0u:eax=(std::int32_t(a(0))>=0&&std::int32_t(a(0))<0x18)?net.u32(0x7348a0u+a(0)*4u):0x734900u;return true;   // the a0-th name of 7348A0, else 734900
    case 0x524ec0u:net.call(0x524d00u,{a(0)},ecx);net.p16(ecx+4u,a(1));eax=ecx;return true;   // 524D00(a0); WORD [esi+4]=a1; ret 8
    case 0x530410u:net.call(0x523200u,{net.u32(ecx+8u)});net.p32(ecx+8u,0);net.p32(ecx+0x10u,0);net.p32(ecx+0xcu,0);eax=0;return true;   // 523200([esi+8]); [8]=[0x10]=[0xc]=0
    case 0x524ea0u:net.call(0x524d00u,{a(0)},ecx);net.p16(ecx+4u,net.u16(a(0)+4u));eax=ecx;return true;   // 524D00(a0); WORD [esi+4] = WORD [a0+4]; ret 4
    case 0x527f60u:net.call(0x5272b0u,{},ecx);net.p32(ecx,0x5eb7ccu);net.p32(ecx+4u,0);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);eax=ecx;return true;
    case 0x5236c0u:net.call(0x523520u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 523520(); a0&1: 523200(esi)
    case 0x565b30u:eax=net.call(0x534ab0u,{net.u32(ecx),net.u32(ecx+4u),net.u32(ecx+8u),net.u32(ecx+0xcu)});return true;   // 534AB0([ecx], [ecx+4], [ecx+8], [ecx+0xc]) cdecl
    case 0x524d50u:{   // a bdAddr (534A20 on a local): [esi] != 0xff00ff00
        N::Frame L(net,0x10);net.call(0x534a20u,{},L(0));eax=net.u32(ecx)!=0xff00ff00u?1u:0u;return true;}
    case 0x52c290u:net.p32(ecx+0xb0u,a(0));net.p32(ecx+0xa8u,a(1));net.p8(ecx+0xb4u,0);eax=a(0);return true;   // [0xb0]=a0; [0xa8]=a1; BYTE [0xb4]=0; ret 8
    // deleting destructors of classes with an inline destructor: the vtable stored, a0&1: 523200(this)
    case 0x5272d0u:net.p32(ecx,0x5eb5c0u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x527de0u:net.p32(ecx,0x5eb7b8u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x527e40u:net.p32(ecx,0x5eb7c4u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x528290u:net.p32(ecx,0x5eb7d4u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x534560u:net.p32(ecx,0x5ecf20u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x565bd0u:net.p32(ecx,0x60a5fcu);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x565e70u:net.p32(ecx,0x60a608u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x56edc0u:net.p32(ecx,0x60d004u);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;
    case 0x55a210u:{const std::uint32_t p=a(0);   // a0 cleared (0x18 dwords) then freed (580BC2) (cdecl)
        if(!p){eax=0;return true;}
        for(std::uint32_t k=0;k<0x60u;k+=4)net.p32(p+k,0);
        eax=net.call(0x580bc2u,{p});return true;}
    case 0x563ed0u:net.call(0x564d00u,{0xdu},ecx);net.p32(ecx+0x10u,0);net.p32(ecx,0x609da8u);net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);eax=ecx;return true;
    case 0x5274b0u:for(std::uint32_t k=0;k<16u;k+=4)net.p32(ecx+0xcu+k,net.u32(a(0)+k));eax=net.u32(a(0)+0xcu);return true;   // [ecx+0xc..+0x18] = [a0..a0+0xc]; ret 4
    case 0x564610u:net.p32(ecx,0x609fd4u);for(std::uint32_t k:{4u,8u,0xcu,0x14u,0x18u,0x1cu,0x20u})net.p32(ecx+k,0);eax=ecx;return true;
    case 0x564d40u:{   // a1 >= 4: BYTE [a0] = BYTE [ecx+8]; returns a1 >= 4 (ret 8)
        const bool ok=a(1)>=4u;if(ok)net.p8(a(0),net.u8(ecx+8u));eax=ok?1u:0u;return true;}
    case 0x5240d0u:net.p32(ecx,0x01010101u);net.p32(ecx+4u,0x01010101u);net.p32(ecx,net.u32(a(0)));net.p32(ecx+4u,net.u32(a(0)+4u));eax=ecx;return true;   // [ecx..+4] = 0x01010101 x2, then [ecx..+4] = [a0..+4] in that order (an aliased source reads the fill); ret 4
    case 0x527b90u:if(net.u32(ecx+0x10u)!=a(0)||net.u32(ecx+0x14u)!=a(1)){net.p32(ecx+0x10u,a(0));net.p32(ecx+0x14u,a(1));}eax=a(0);return true;   // [0x10..0x14] = (a0, a1) when they differ; ret 8
    case 0x527d40u:net.call(0x527dc0u,{},ecx);net.p32(ecx+4u,a(0));net.p32(ecx,0x5eb7acu);net.p32(ecx+8u,a(1));eax=ecx;return true;   // 527DC0(); [4]=a0; [0]=0x5eb7ac; [8]=a1; ret 8
    case 0x52eff0u:net.p32(ecx,0x5ec28cu);net.call(0x52ec30u,{4u,0x3f400000u},ecx+4u);net.p32(ecx,0x5ec36cu);eax=ecx;return true;   // [0]=0x5ec28c; 52EC30(ecx+4; 4, 0.75); [0]=0x5ec36c
    case 0x55e5d0u:{const std::uint32_t r=net.u32(ecx);   // bdReference [ecx] released and cleared
        eax=r;if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)){if(net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});net.p32(ecx,0);}}
        return true;}
    case 0x562da0u:net.p32(ecx,0x609c28u);net.call(0x566230u,{0xffffffffu},ecx+4u);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);eax=ecx;return true;
    case 0x563800u:net.call(0x564d00u,{4u},ecx);net.p32(ecx+0x14u,0);net.p32(ecx,0x609cd4u);net.p32(ecx+0x18u,0);net.p32(ecx+0x1cu,0);net.p32(ecx+0x20u,0);eax=ecx;return true;
    case 0x564cc0u:if(a(1)>=4u){net.p32(ecx+8u,net.u8(a(0)));net.p32(a(2),1u);}eax=(eax&0xffffff00u)|(a(1)>=4u?1u:0u);return true;   // sbb al / inc al: AL over the caller's EAX   // a1 >= 4: [ecx+8] = BYTE [a0], [a2] = 1; ret 0xc
    case 0x569ec0u:{const std::uint32_t p=net.call(0x5693a0u,{a(0)},ecx);   // 5693A0(this; a0); found: 569470(found) on a1 (this), 1
        if(!p){eax=0;return true;}net.call(0x569470u,{p},a(1));eax=1u;return true;}
    case 0x56fb20u:net.call(0x56f590u,{6u,a(0),a(1)},ecx);net.p32(ecx,0x60d2fcu);eax=ecx;return true;   // 56F590(6, a0, a1); [0]=0x60d2fc; ret 8
    case 0x576240u:eax=net.call(0x574b00u,{a(0)});if(!eax)eax=net.call(0x575dc0u,{a(1),a(0)});return true;   // 574B00(a0) == 0: 575DC0(a1, a0) (cdecl)
    case 0x5785d0u:eax=net.call(0x574b00u,{a(0)});if(!eax)eax=net.call(0x5769a0u,{a(0),a(1)});return true;   // 574B00(a0) == 0: 5769A0(a0, a1) (cdecl)
    case 0x525240u:eax=net.call(0x525cf0u,{net.call(0x525de0u,{a(0)+0x14u,a(1),0x14u}),a(0),1u});return true;   // 525CF0(525DE0(a0+0x14, a1, 0x14), a0, 1) (cdecl)
    case 0x52f050u:net.p32(ecx+4u,0);net.p32(ecx,0x5ec404u);net.p8(ecx+8u,a(0));for(std::uint32_t k=0x10u;k<0x20u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;   // ret 4
    case 0x56ee00u:if(const std::uint32_t b=net.u32(ecx+0x14u)){net.call(0x523200u,{b});net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);}eax=0;return true;   // [0x14] freed (523200), [0x14]=[0x18]=0
    case 0x56f8f0u:net.call(0x56f590u,{1u,0u,0u},ecx);net.p16(ecx+0xcu,a(0));net.p32(ecx,0x60d2ecu);eax=ecx;return true;   // 56F590(1, 0, 0); WORD [0xc]=a0; [0]=0x60d2ec; ret 4
    case 0x574700u:{   // the {key, value} table 6163DC (3): the value of key a0, else 1
        for(std::uint32_t k=0;k<3u;++k)if(net.u32(0x6163dcu+k*8u)==a(0)){eax=net.u32(0x6163e0u+k*8u);return true;}
        eax=1u;return true;}
    case 0x574730u:{   // the {key, value} table 6163F8 (3): the value of key a0, else 73517C
        for(std::uint32_t k=0;k<3u;++k)if(net.u32(0x6163f8u+k*8u)==a(0)){eax=net.u32(0x6163fcu+k*8u);return true;}
        eax=0x73517cu;return true;}
    case 0x57f1f0u:eax=(std::int32_t(a(0))>=0&&std::int32_t(a(0))<0x20&&net.u32(0x85f0d0u+a(0)*0x4cu))?0u:0xau;return true;   // slot a0 of 85F0D0 (0x4c each) in use: 0, else 0xa
    case 0x524e50u:net.p32(a(3),a(2));eax=net.call(0x525b30u,{a(0),a(1),a(2),a(3),ecx,4u});return true;   // [a3]=a2; 525B30(a0, a1, a2, a3, ecx, 4) cdecl; ret 0x10
    case 0x56f7d0u:net.call(0x56f590u,{5u,a(0),0u},ecx);net.p32(ecx,0x60d2e4u);net.p32(ecx+0xcu,a(1));eax=ecx;return true;   // 56F590(5, a0, 0); [0]=0x60d2e4; [0xc]=a1; ret 8
    case 0x5785a0u:eax=net.call(0x574b00u,{a(0)});if(!eax){net.call(0x576950u,{a(0),a(1)});eax=0;}return true;   // 574B00(a0) == 0: 576950(a0, a1), 0 (cdecl)
    case 0x57cdf0u:eax=(std::int32_t(a(0))>=0&&std::int32_t(a(0))<0x20&&net.u32(0x85ebd0u+a(0)*0x28u))?0u:0xcu;return true;   // slot a0 of 85EBD0 (0x28 each) in use: 0, else 0xc
    case 0x524f00u:eax=(net.u16(ecx+4u)==net.u16(a(0)+4u)&&(net.call(0x524d40u,{a(0)},ecx)&0xffu))?1u:0u;return true;   // the ports equal and 524D40(a0); ret 4
    case 0x525f50u:{const std::uint32_t r=net.u32(ecx+4u);   // bdReference [ecx+4] released and cleared
        eax=r;if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)){if(net.u32(ecx+4u))net.vcall(net.u32(ecx+4u),0,{1u});net.p32(ecx+4u,0);}}
        return true;}
    case 0x52fc10u:{   // a red-black tree rotation (left): x=[a0], y=x->[4]; x->[4]=y->[8]; y->[8]=x; root fix; [a0]=y; ret 4
        const std::uint32_t x=net.u32(a(0)),y=net.u32(x+4u);
        net.p32(x+4u,net.u32(y+8u));net.p32(y+8u,net.u32(a(0)));
        if(net.u32(a(0))==net.u32(ecx))net.p32(ecx,y);
        net.p32(a(0),y);eax=y;return true;}
    case 0x52fc40u:{   // the rotation the other way: y=x->[8]; x->[8]=y->[4]; y->[4]=x
        const std::uint32_t x=net.u32(a(0)),y=net.u32(x+8u);
        net.p32(x+8u,net.u32(y+4u));net.p32(y+4u,net.u32(a(0)));
        if(net.u32(a(0))==net.u32(ecx))net.p32(ecx,y);
        net.p32(a(0),y);eax=y;return true;}
    case 0x563480u:net.p16(ecx+4u,0);while(net.u32(ecx+0x10u))net.call(0x562bb0u,{},ecx+8u);eax=0;return true;   // WORD [4]=0; 562BB0(esi+8) while [esi+0x10]
    case 0x566450u:net.p32(ecx,0xffffffffu);net.call(0x566240u,{a(0),a(1),a(2)},ecx);eax=ecx;return true;   // [0]=-1; 566240(a0, a1, a2); ret 0xc
    case 0x527b20u:net.call(0x527dc0u,{},ecx);for(std::uint32_t k=8u;k<0x20u;k+=4)net.p32(ecx+k,0);net.p32(ecx,0x5eb724u);eax=ecx;return true;   // 527DC0(); [8..0x1c]=0; [0]=0x5eb724
    case 0x5750b0u:{const std::uint32_t p=a(0);std::int32_t hi=std::int32_t(a(1))-1,lo=0;   // the a1 bytes at a0 reversed (cdecl)
        while(hi>0&&lo<hi){const auto x=net.u8(p+std::uint32_t(hi)),y=net.u8(p+std::uint32_t(lo));net.p8(p+std::uint32_t(lo),x);net.p8(p+std::uint32_t(hi),y);++lo;--hi;}
        eax=std::uint32_t(hi);return true;}
    case 0x577f00u:{   // a0 != a1 and 575DC0(a0, a1) != 0: that result; else [a1+8] = 0, 0 (cdecl)
        if(a(0)!=a(1)){eax=net.call(0x575dc0u,{a(0),a(1)});if(eax)return true;}
        net.p32(a(1)+8u,0);eax=0;return true;}
    case 0x522280u:{net.p32(ecx,0);net.p32(ecx+4u,0);net.p32(ecx+0x10u,0);net.p32(ecx+8u,0);   // the counters cleared, the +C buffer freed (580BC2)
        if(const std::uint32_t b=net.u32(ecx+0xcu)){net.call(0x580bc2u,{b});net.p32(ecx+0xcu,0);}eax=0;return true;}
    case 0x55dbe0u:{const std::uint32_t r=net.u32(0x85eba8u);   // the 85EBA8 singleton: 55DB70(), freed (523200), cleared
        eax=r;if(r){net.call(0x55db70u,{},r);net.call(0x523200u,{r});net.p32(0x85eba8u,0);}return true;}
    // the bdTask constructors: 52F050(kind), vtable, +28 = +2C = 0, +30..+6F cleared
    case 0x528470u:net.call(0x52f050u,{1u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9d0u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x5285d0u:net.call(0x52f050u,{2u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9d8u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528690u:net.call(0x52f050u,{3u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9e0u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528750u:net.call(0x52f050u,{4u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9e8u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528870u:net.call(0x52f050u,{6u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9f0u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x5289e0u:net.call(0x52f050u,{7u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eb9f8u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528b00u:net.call(0x52f050u,{9u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eba00u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528bc0u:net.call(0x52f050u,{0xau},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eba08u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528c80u:net.call(0x52f050u,{0xbu},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eba10u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x528d40u:net.call(0x52f050u,{0xcu},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);net.p32(ecx,0x5eba18u);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);eax=ecx;return true;
    case 0x52a210u:net.call(0x437a00u,{net.u32(ecx),net.u32(ecx+8u)},ecx);net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,0);net.p32(ecx+8u,0);net.p32(ecx+4u,0);eax=0;return true;   // 437A00(this; [0], [8]); 523200([0]); [0]=[8]=[4]=0
    case 0x55aab0u:{const std::uint32_t v=ecx+0x50u;   // a bdArray push_back (+50: data, capacity, count): 567C10(1) grows it when full; ret 4
        if(net.u32(v+8u)==net.u32(v+4u))net.call(0x567c10u,{1u},v);
        net.p32(net.u32(v)+net.u32(v+8u)*4u,a(0));net.p32(v+8u,net.u32(v+8u)+1u);eax=a(0);return true;}
    case 0x565cd0u:net.call(0x566780u,{net.u32(ecx+0x10u)});if(const std::uint32_t b=net.u32(ecx+4u)){net.call(0x523200u,{b});net.p32(ecx+4u,0);}eax=0;return true;   // 566780([0x10]); [4] freed (523200), cleared
    case 0x56f590u:net.p16(ecx+6u,a(1));net.p32(ecx,0x60bbf0u);net.p8(ecx+5u,2);net.p16(ecx+8u,a(2));net.p8(ecx+4u,a(0));eax=ecx;return true;   // WORD[6]=a1; [0]=0x60bbf0; BYTE[5]=2; WORD[8]=a2; BYTE[4]=a0; ret 0xc
    case 0x574930u:{const std::uint32_t b=a(0),n=net.u32(b);   // a bignum's bit length: 0 when empty, else (n-1)*28 + the top word's bits (cdecl)
        if(!n){eax=0;return true;}
        std::uint32_t top=net.u32(net.u32(b+0xcu)+n*4u-4u);eax=n*0x1cu-0x1cu;
        while(top){top>>=1;++eax;}
        return true;}
    case 0x529ad0u:{N::Frame L(net,0x10);   // 5283B0(a1) on ecx+8 -> a bdReference copied into [a0] (+1); ret 8
        const std::uint32_t r=net.u32(net.call(0x5283b0u,{a(1)},ecx+8u));net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=a(0);return true;}
    case 0x52a7d0u:{const std::uint32_t v=ecx+8u;   // 437A00(+8; [+8], [+0x10]); 523200([+8]); [+8]=[+0x10]=[+0xc]=0
        net.call(0x437a00u,{net.u32(v),net.u32(v+8u)},v);net.call(0x523200u,{net.u32(v)});net.p32(v,0);net.p32(v+8u,0);net.p32(v+4u,0);eax=0;return true;}
    case 0x564ed0u:net.call(0x564d00u,{5u},ecx);net.p32(ecx+0x10u,0);net.p16(ecx+0x14u,0);net.p32(ecx,0x60a1bcu);for(std::uint32_t k=0x18u;k<0x28u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;
    case 0x574840u:{const std::uint32_t b=a(0);   // a bignum compared with the word a1: -1 when negative (+8 == 1), 1 when longer or greater, else sbb (cdecl)
        if(net.u32(b+8u)==1u){eax=0xffffffffu;return true;}
        if(net.i32(b)>1){eax=1u;return true;}
        const std::uint32_t w=net.u32(net.u32(b+0xcu));
        eax=w>a(1)?1u:(w<a(1)?0xffffffffu:0u);return true;}
    case 0x56d9a0u:{if(!net.u32(ecx)){eax=0;return true;}   // the first non-null word of the +10 array (+4 count), or the word past them
        std::uint32_t i=0;const std::uint32_t n=net.u32(ecx+4u),arr=net.u32(ecx+0x10u);
        while(i<n&&!net.u32(arr+i*4u))++i;
        eax=net.u32(arr+i*4u);return true;}
    case 0x57a8b0u:{   // 579480(a0, a1+1) == 0: BYTE [a1] = [a0+8] != 0, 0 (cdecl)
        eax=net.call(0x579480u,{a(0),a(1)+1u});if(!eax){net.p8(a(1),net.u32(a(0)+8u)?1u:0u);eax=0;}return true;}
    case 0x525aa0u:{   // [a3] = a2; a2 < a1: a2 >= a4 -> [a3] = a2 - a4, AL=1; else (the 85DEA4 assert spin) AL=0 (cdecl)
        net.p32(a(3),a(2));
        if(a(2)>=a(1)){while(net.u8(0x85dea4u)){}eax=0;return true;}
        if(a(2)<a(4)){eax=0;return true;}
        net.p32(a(3),a(2)-a(4));eax=1u;return true;}
    case 0x526a50u:{const std::uint32_t r=net.u32(ecx);   // bdReference assignment: the old one released, a0 stored (+1); ret 4
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});}
        net.p32(ecx,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);eax=a(0);return true;}
    case 0x565d00u:if(ecx){if(const std::uint32_t b=net.u32(ecx+4u))net.call(0x523200u,{b});   // the +4 buffer, 566790([+0x10]), then this freed
        net.call(0x566790u,{net.u32(ecx+0x10u)});net.call(0x523200u,{ecx});}eax=0;return true;
    case 0x523690u:{   // 523580(8) then 523300(a0, 0x20): AL=1 when both (ret 4)
        if(!(net.call(0x523580u,{8u},ecx)&0xffu)){eax=0;return true;}
        eax=(net.call(0x523300u,{a(0),0x20u},ecx)&0xffu)?1u:0u;return true;}
    case 0x524d70u:eax=(net.call(0x524d50u,{},ecx)&0xffu)?net.call(0x534a30u,{a(0),a(1)},ecx):0u;return true;   // 524D50() ? 534A30(a0, a1) : 0; ret 8
    case 0x5343c0u:{   // 524580([a0]) on [this] and BYTE [this+4] == BYTE [a0+4]; ret 4
        const std::uint32_t o=a(0);
        if(!(net.call(0x524580u,{net.u32(o)},net.u32(ecx))&0xffu)||net.u8(ecx+4u)!=net.u8(o+4u)){eax=0;return true;}
        eax=1u;return true;}
    case 0x5343f0u:{const std::uint32_t r=a(0);   // [this] = a0 (+1), BYTE [this+4] = a1, then the copy's reference released; ret 8
        net.p32(ecx,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.p8(ecx+4u,a(1));
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    case 0x55ade0u:for(std::uint32_t k=0;k<0x18u;k+=4)net.p32(ecx+0x78u+k,net.u32(a(0)+k));eax=net.u32(a(0)+0x14u);return true;   // [ecx+0x78..+0x8c] = [a0..a0+0x14]; ret 4
    case 0x565680u:net.p32(ecx,0x60a2f8u);net.call(0x5667b0u,{ecx+4u});if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // [0]=0x60a2f8; 5667B0(this+4); a0&1: 523200(this); ret 4
    case 0x57a620u:{const std::uint32_t s=a(0),d=a(1);   // 575B70(a0, [a1]*0x38) == 0: 579880(a0, a1, a0, 0) (cdecl)
        eax=net.call(0x575b70u,{s,net.u32(d)*0x38u});
        if(!eax)eax=net.call(0x579880u,{s,d,s,0u});
        return true;}
    case 0x525a30u:{N::Frame L(net,0x10);   // four random bytes (534A70(local, 4)) as a dword, its low byte cleared
        net.call(0x534a70u,{L(0),4u});
        const std::uint32_t b0=net.u8(L(0)+1u),w=net.u16(L(0)+2u);   // [esp+9], [esp+0xa]
        eax=((((b0<<8)|(w&0xffu))<<8)|(w>>8))<<8;return true;}
    case 0x52f400u:net.call(0x52f050u,{8u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);net.p32(ecx,0x5ec424u);net.p32(ecx+0x78u,0);eax=ecx;return true;
    case 0x564630u:net.p32(ecx,0x609fd4u);for(std::uint32_t k:{4u,8u,0xcu,0x14u})net.p32(ecx+k,0);net.p32(ecx+0x18u,a(0));net.p32(ecx+0x1cu,a(1)-4u);net.p32(ecx+0x20u,0);eax=ecx;return true;   // ret 8
    case 0x524e20u:{N::Frame L(net,0x10);   // [a3]=a2; 525AD0(a0, a1, a2, a3, &[this], 4) (cdecl); ret 0x10
        net.p32(a(3),a(2));net.p32(L(0),net.u32(ecx));
        eax=net.call(0x525ad0u,{a(0),a(1),a(2),a(3),L(0),4u});return true;}
    case 0x534260u:{   // +34 = 5349B0(a0, this+0x24, 4); +18 = it ? 2 : 0; returns 0; ret 4
        const std::uint32_t r=net.call(0x5349b0u,{a(0),ecx+0x24u,4u});
        net.p32(ecx+0x34u,r);net.p32(ecx+0x18u,r?0u:2u);eax=0;return true;}
    case 0x563b40u:net.p32(ecx+4u,0);net.p32(ecx,0x609ce8u);eax=ecx;return true;   // [4]=0; [0]=0x609ce8
    case 0x563b50u:net.call(0x563b00u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor: 563B00(); a0&1: 523200(this)
    case 0x526e50u:net.p32(ecx,0x5eb4a8u);for(std::uint32_t k=4u;k<=0x30u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;
    case 0x5281f0u:{   // a2 bdReference copies from a1[] into a0[] (each +1 when not null); ret 0xc
        for(std::uint32_t i=0;i<a(2);++i){const std::uint32_t d=a(0)+i*4u;if(!d)continue;
            const std::uint32_t r=net.u32(a(1)+i*4u);net.p32(d,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);}
        eax=a(2)?a(0)+a(2)*4u:a(2);return true;}
    case 0x564f00u:net.call(0x564d00u,{5u},ecx);net.p32(ecx+0x10u,a(1));net.p32(ecx,0x60a1bcu);net.p32(ecx+0x18u,0);net.p32(ecx+0x1cu,0);net.p32(ecx+0x20u,0);net.p32(ecx+0x24u,a(0));eax=ecx;return true;   // ret 8
    case 0x56fad0u:net.call(0x56f590u,{4u,a(0),0u},ecx);net.p32(ecx,0x60d2f4u);for(std::uint32_t k=0;k<0x8cu;k+=4)net.p32(ecx+0xcu+k,net.u32(a(1)+k));eax=ecx;return true;   // 56F590(4, a0, 0); [0]=0x60d2f4; 0x23 dwords of a1 at +0xc; ret 8
    case 0x523e10u:{const std::uint32_t o=a(0);   // a shared string assigned: the old buffer's count (-0xc) released (523200 at 0), the new one +1; ret 4
        const std::uint32_t cur=net.u32(ecx);
        if(cur!=net.u32(o)){
            const std::uint32_t h=cur-0xcu;net.p32(h,net.u32(h)-1u);if(!net.u32(h))net.call(0x523200u,{h});
            net.p32(ecx,net.u32(o));net.p32(net.u32(o)-0xcu,net.u32(net.u32(o)-0xcu)+1u);}
        eax=ecx;return true;}
    case 0x5247e0u:{   // a bdArray<8-byte> push_back: 524770(1) grows it when full, 5243F0(slot, a0) copies; ret 4
        if(net.u32(ecx+8u)==net.u32(ecx+4u))net.call(0x524770u,{1u},ecx);
        net.call(0x5243f0u,{net.u32(ecx)+net.u32(ecx+8u)*8u,a(0)},ecx);
        net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=net.u32(ecx+8u);return true;}
    case 0x527b50u:net.call(0x527dc0u,{},ecx);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x18u,0);net.p32(ecx+0x1cu,0);net.p32(ecx,0x5eb724u);net.p32(ecx+0x10u,a(0));net.p32(ecx+0x14u,a(1));eax=ecx;return true;   // ret 8
    case 0x564db0u:while(const std::uint32_t n=net.u32(ecx)){net.p32(ecx,net.u32(n+8u));net.call(0x523200u,{n});}net.p32(ecx+4u,0);net.p32(ecx+8u,0);eax=0;return true;   // a list (next at +8) freed
    case 0x5695f0u:while(const std::uint32_t n=net.u32(ecx)){net.p32(ecx,net.u32(n+4u));net.call(0x523200u,{n});}net.p32(ecx+4u,0);net.p32(ecx+8u,0);eax=0;return true;   // a list (next at +4) freed
    case 0x574760u:{const std::uint32_t b=a(0);   // a bignum's leading zero words dropped; zero is positive (+8 = 0) (cdecl)
        if(net.i32(b)>0){const std::uint32_t d=net.u32(b+0xcu);
            while(net.i32(b)>0&&!net.u32(d+net.u32(b)*4u-4u))net.p32(b,net.u32(b)-1u);}
        if(!net.u32(b))net.p32(b+8u,0);
        eax=b;return true;}
    case 0x55c650u:{   // the state +60: 1 -> 55B620(0), else not 4 -> 55B6D0(); +60 = 4; then +70's slot 7
        const std::uint32_t st=net.u32(ecx+0x60u);
        if(st==1u){net.call(0x55b620u,{0u},ecx);net.p32(ecx+0x60u,4u);}
        else if(st!=4u){net.call(0x55b6d0u,{},ecx);net.p32(ecx+0x60u,4u);}
        eax=net.vcall(ecx+0x70u,0x1c);return true;}
    case 0x5723d0u:{const std::uint32_t p=a(0);   // the assert (536D60) on a null a0, then 580070(a0+0x88) (cdecl)
        if(!p)net.call(0x536d60u,{0x734a34u,0x734a20u,0xe8u});
        eax=net.call(0x580070u,{p+0x88u});return true;}
    case 0x525a60u:{   // [a3] = a2; a2 < a1 and a1 - a2 >= a4: [a3] = a2 + a4, AL=1; a2 >= a1: the 85DEA4 assert spin, 0 (cdecl)
        net.p32(a(3),a(2));
        if(a(2)>=a(1)){while(net.u8(0x85dea4u)){}eax=0;return true;}
        if(a(1)-a(2)<a(4)){eax=0;return true;}
        net.p32(a(3),a(2)+a(4));eax=1u;return true;}
    case 0x579080u:{   // 576730(a0, a1+1, a2-1) == 0: [a0+8] = BYTE [a1] != 0, 0 (cdecl)
        eax=net.call(0x576730u,{a(0),a(1)+1u,a(2)-1u});
        if(!eax){net.p32(a(0)+8u,net.u8(a(1))?1u:0u);eax=0;}return true;}
    case 0x57c2f0u:{const std::uint32_t b=a(1);   // a bignum a1: negative or zero -> -3; odd -> 57B0C0(a0, a1), else 57BAF0(a0, a1) (cdecl)
        if(net.u32(b+8u)==1u||!net.u32(b)){eax=0xfffffffdu;return true;}
        if(net.i32(b)>0&&(net.u8(net.u32(b+0xcu))&1u))eax=net.call(0x57b0c0u,{a(0),b});
        else eax=net.call(0x57baf0u,{a(0),b});
        return true;}
    // -- the clock and random sources (the KERNEL32 / ADVAPI32 imports through system_call); 64-bit
    // results give their EDX half with translated_service_edx, float results their bits in EAX
    // (the translated callers take them from ST0: race_translated.cpp's list)
    case 0x534a90u:{N::Frame L(net,0x10);   // QueryPerformanceCounter: EDX:EAX
        net.system_call(0x3fu,{L(0)});eax=net.u32(L(0));translated_service_edx(net.u32(L(4)));return true;}
    case 0x534a70u:eax=net.system_call(1u,{net.u32(0x85ded8u),a(1),a(0)});return true;   // CryptGenRandom([85DED8], a1, a0) (cdecl)
    case 0x534af0u:eax=net.system_call(0x40u,{a(0)});return true;   // the import [596100](a0) (cdecl)
    case 0x534ab0u:{N::Frame L(net,0x10);   // (a2:a3 - a0:a1) / QueryPerformanceFrequency, in ST0 (cdecl)
        net.system_call(0x41u,{L(0)});
        const std::int64_t t=std::int64_t((std::uint64_t(a(3))<<32|a(2))-(std::uint64_t(a(1))<<32|a(0)));
        const std::int64_t f=std::int64_t(std::uint64_t(net.u32(L(4)))<<32|net.u32(L(0)));
        float r=driving::x87_float(driving::X87(double(t))/driving::X87(double(f)));
        std::memcpy(&eax,&r,4);return true;}
    case 0x570ad0u:eax=net.u32(ecx+8u);translated_service_edx(net.u32(ecx+0xcu));return true;   // EDX:EAX = [ecx+0xc]:[ecx+8]
    case 0x565af0u:eax=net.call(0x534a90u);net.p32(ecx,eax);net.p32(ecx+4u,net.edx());return true;   // [this] = the counter
    case 0x565b00u:if(net.u32(ecx)|net.u32(ecx+4u)){eax=net.call(0x534a90u);net.p32(ecx+8u,eax);net.p32(ecx+0xcu,net.edx());}else eax=0;return true;   // started: [this+8] = the counter
    case 0x566480u:{eax=net.call(0x534a90u);const std::uint32_t hi=net.edx();   // [this] = the counter / 100 (582BD0, _alldiv)
        eax=net.call(0x582bd0u,{eax,hi,0x64u,0u});net.p32(ecx,eax);return true;}
    case 0x56ee50u:{eax=net.call(0x534a90u);const std::uint32_t hi=net.edx();   // seconds since [this+8] (534AB0), in ST0
        eax=net.call(0x534ab0u,{net.u32(ecx+8u),net.u32(ecx+0xcu),eax,hi});return true;}
    case 0x565b50u:{   // seconds since [this] when started (534AB0), else [619A34], in ST0
        if(!(net.u32(ecx)|net.u32(ecx+4u))){eax=net.u32(0x619a34u);return true;}
        eax=net.call(0x534a90u);const std::uint32_t hi=net.edx();
        eax=net.call(0x534ab0u,{net.u32(ecx),net.u32(ecx+4u),eax,hi});return true;}
    case 0x5664c0u:{eax=net.call(0x534a90u);const std::uint32_t hi=net.edx();   // |534AB0([this]:0, counter/100) * [6282CC]|, in ST0
        const std::uint32_t now=net.call(0x582bd0u,{eax,hi,0x64u,0u});
        const std::uint32_t b=net.call(0x534ab0u,{net.u32(ecx),0u,now,0u});
        float v;std::memcpy(&v,&b,4);
        float r=driving::x87_float(driving::X87(v)*driving::X87(net.f32(0x6282ccu)));r=std::fabs(r);
        std::memcpy(&eax,&r,4);return true;}
    // the bdLobbyErrorCode-style records (+0 type, +4 / +C / +58 / +5C cleared, the WORD pair +64 /
    // +66 = -1, +68 = +6C = 1, then each type's own fields)
    case 0x521c60u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,2u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521fb0u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,0xfu);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);eax=ecx;return true;
    case 0x5221c0u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,0x17u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);eax=ecx;return true;
    case 0x522200u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,0x18u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,1u);eax=ecx;return true;
    case 0x521c20u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,1u);net.p32(ecx+0x78u,0);net.p32(ecx+0x7cu,0);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521ea0u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);
        net.p32(ecx,0xbu);net.pf(ecx+0x74u,0.0f);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521f70u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p16(ecx+0x70u,0);net.p16(ecx+0x72u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0xeu);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521d60u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,6u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);net.p32(ecx+0x78u,0);eax=ecx;return true;
    case 0x522100u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);net.p32(ecx+0x78u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0x14u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521ce0u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,4u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x74u,0);eax=ecx;return true;
    case 0x522080u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x74u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0x12u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x522140u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,0x15u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x74u,0);eax=ecx;return true;
    // the min / max / mean statistics +1C/+20/+14 and +24/+28/+18 (ret 4)
    case 0x55e320u:{const std::uint32_t v=a(0);
        if(!(net.u32(ecx+0x1cu)>v))net.p32(ecx+0x1cu,v);
        if(!(net.u32(ecx+0x20u)<v))net.p32(ecx+0x20u,v);
        net.p32(ecx+0x14u,net.u32(ecx+0x14u)?(net.u32(ecx+0x14u)+v)>>1:v);eax=v;return true;}
    case 0x55e360u:{const std::uint32_t v=a(0);
        if(!(net.u32(ecx+0x24u)>v))net.p32(ecx+0x24u,v);
        if(!(net.u32(ecx+0x28u)<v))net.p32(ecx+0x28u,v);
        net.p32(ecx+0x18u,net.u32(ecx+0x18u)?(net.u32(ecx+0x18u)+v)>>1:v);eax=v;return true;}
    case 0x562d60u:{N::Frame L(net,0x10);   // +4 = a closed socket handle (566230(-1) on a local); 562BB0 on +8 while +10
        net.call(0x566230u,{0xffffffffu},L(0));net.p32(ecx+4u,net.u32(L(0)));
        while(net.u32(ecx+0x10u))net.call(0x562bb0u,{},ecx+8u);
        eax=0;return true;}
    case 0x5643b0u:{   // 564D40(a0, a1) then BYTE +10 and a zero WORD after it: the bytes written (ret 8)
        eax=net.call(0x564d40u,{a(0),a(1)},ecx);
        net.p8(a(0)+eax,net.u8(ecx+0x10u));++eax;net.p16(a(0)+eax,0);eax+=2u;return true;}
    case 0x56f190u:{const std::uint32_t v=net.u32(ecx),d=a(0);   // a counter +0 stepping by a0 while below 2*a0 (BYTE +4 a pending flag); ret 4
        if(!d)throw std::runtime_error("network: 56F190 divides by zero (the x86 #DE)");
        if(v/d>=2u){net.p8(ecx+4u,0);eax=v/d;return true;}
        if(!(std::int32_t(v)>0&&net.u8(ecx+4u)==0u))net.p32(ecx,v+d);
        net.p8(ecx+4u,0);eax=0;return true;}
    case 0x575070u:{const std::uint32_t b=a(0),w=net.u32(b+0xcu);   // a bignum zeroed: +8 = +0 = 0, its +4 words cleared (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::uint32_t i=0;std::int32_t(i)<net.i32(b+4u);++i)net.p32(w+i*4u,0);
        eax=b;return true;}
    case 0x55a990u:{const std::uint32_t d=ecx+0xcu,o=a(0);   // bdReference assignment into +C (not from itself); ret 4
        if(o!=d){const std::uint32_t r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(o));if(net.u32(o))net.p32(net.u32(o)+4u,net.u32(net.u32(o)+4u)+1u);}
        eax=net.u32(d);return true;}
    case 0x564320u:{   // 564CC0(a0, a1, a2) then +10 = BYTE a0[[a2]], [a2] += 1 + 2 (ret 0xc)
        net.call(0x564cc0u,{a(0),a(1),a(2)},ecx);
        const std::uint32_t at=net.u32(a(2));const std::uint8_t b=net.u8(a(0)+at);   // the byte is read before [a2] moves
        net.p32(a(2),at+1u);net.p32(ecx+0x10u,b);net.p32(a(2),net.u32(a(2))+2u);
        eax=(a(1)&0xffffff00u)|(a(1)>=4u?1u:0u);return true;}   // EAX: a1 with the AL of 564CC0 (sbb / inc)
    case 0x571060u:{const std::uint32_t p=a(0);   // the assert (536D60) on a null a0, then 5747E0(a0+8, a0+0x18, 0) (cdecl)
        if(!p)net.call(0x536d60u,{0x733f6cu,0x733f5cu,0x154u});
        eax=net.call(0x5747e0u,{p+8u,p+0x18u,0u});return true;}
    case 0x57ce20u:{const std::uint32_t p=a(0);   // the assert (536D60) on a null a0; BYTEs 4, 1, a1, a2 (cdecl)
        if(!p)net.call(0x536d60u,{0x735254u,0x735234u,0x18u});
        net.p8(p,4);net.p8(p+1u,1);net.p8(p+2u,a(1));net.p8(p+3u,a(2));eax=a(1);return true;}
    case 0x561790u:{const std::uint32_t o=a(0);   // bdReference assignment into [this] (not from itself); ret 4
        if(o!=ecx){const std::uint32_t r=net.u32(ecx);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});}
            net.p32(ecx,net.u32(o));if(net.u32(o))net.p32(net.u32(o)+4u,net.u32(net.u32(o)+4u)+1u);}
        eax=ecx;return true;}
    case 0x57ceb0u:{   // the slot of the 85DEFC table (0x64 each, up to 85EB7C) whose BYTE is a0 and +-4 word is set, else -1 (cdecl)
        std::uint32_t i=0;
        for(std::uint32_t at=0x85defcu;at<0x85eb7cu;at+=0x64u,++i)
            if(net.u8(at)==(a(0)&0xffu)){eax=net.u32(0x85def8u+i*0x64u)?i:0xffffffffu;return true;}
        eax=0xffffffffu;return true;}
    case 0x55f1a0u:{const std::uint32_t st=net.u32(ecx+0xc0u);   // the state +C0: 1..2 -> 55EE30(0); 3 -> 55EEE0(); then 0
        if(st&&std::int32_t(st)<3){eax=net.call(0x55ee30u,{0u},ecx);net.p32(ecx+0xc0u,0);return true;}   // EAX: the callee's, else the state
        eax=st;if(st==3u)eax=net.call(0x55eee0u,{},ecx);
        net.p32(ecx+0xc0u,0);return true;}
    case 0x573370u:{const std::uint32_t p=a(0);   // the assert on a null a0; [a0] < 8 -> 3, else [a0] = 8, 0 (cdecl)
        if(!p)net.call(0x536d60u,{0x734f34u,0x734f20u,0x751u});
        if(net.i32(p)<8){eax=3u;return true;}
        net.p32(p,8u);eax=0;return true;}
    case 0x5733b0u:{const std::uint32_t p=a(0);   // the same with 0x18
        if(!p)net.call(0x536d60u,{0x734f58u,0x734f44u,0x760u});
        if(net.i32(p)<0x18){eax=3u;return true;}
        net.p32(p,0x18u);eax=0;return true;}
    case 0x574a40u:{const std::uint32_t b=a(0);   // a bignum's low word bits: up to two 28-bit words packed (cdecl)
        std::uint32_t n=net.u32(b);if(!n){eax=0;return true;}
        if(std::int32_t(n)>=2)n=2;
        const std::uint32_t d=net.u32(b+0xcu);std::int32_t i=std::int32_t(n)-2;
        eax=net.u32(d+std::uint32_t(i)*4u+4u);
        for(;i>=0;--i)eax=(eax<<0x1c)|net.u32(d+std::uint32_t(i)*4u);
        return true;}
    case 0x52c5f0u:{const std::uint32_t st=net.u32(ecx+0x10u);   // a task in state 1 / 2 back to 0 (+4C = 0x6D); then a0's reference released (ret 4)
        if(st==2u||st==1u){net.p32(ecx+0x10u,0);net.p32(ecx+0x4cu,0x6du);}
        const std::uint32_t r=a(0);eax=st;   // EAX: the state read at entry, or a0's destructor's (tail jump through EAX)
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall_eax(r,0,{1u});}
        return true;}
    case 0x574ff0u:{const std::uint32_t b=a(0),n=net.u32(b);   // a bignum's words reallocated (581B19) to its size; -2 when that fails (cdecl)
        if(net.u32(b+4u)!=n&&std::int32_t(n)>0){
            const std::uint32_t p=net.call(0x581b19u,{net.u32(b+0xcu),n*4u});
            if(!p){eax=0xfffffffeu;return true;}
            net.p32(b+0xcu,p);net.p32(b+4u,net.u32(b));}
        eax=0;return true;}
    case 0x57cef0u:{const std::uint32_t p=a(0);   // the assert on a null a0; a1 bytes cleared (cdecl)
        if(!p)net.call(0x536d60u,{0x7352a0u,0x73528cu,0x21u});
        for(std::uint32_t i=0;i<a(1);++i)net.p8(p+i,0);eax=0;return true;}
    case 0x5222b0u:{   // the float a0 at +0x24 of each 0x2C record of +C after the first (+8 records); ret 4
        std::uint32_t at=0x2cu;
        for(std::uint32_t i=1;i<net.u32(ecx+8u);++i,at+=0x2cu)net.p32(net.u32(ecx+0xcu)+at+0x24u,a(0));
        eax=1u;return true;}
    case 0x522aa0u:{   // a half float (WORD a0) to float bits, in ST0 (cdecl)
        const std::int32_t h=std::int16_t(a(0)&0xffffu);std::uint32_t bits=0;
        if(h){bits=((std::uint32_t(h)&0x7fffu)+0x1c000u)<<0xd;bits|=(std::uint32_t(h)&0xffff8000u)<<0x10;}
        eax=bits;return true;}
    case 0x523f00u:{   // deleting destructor: vtable 5EA73C; +4 released (5258C0) and freed (523200); a0&1: this freed
        net.p32(ecx,0x5ea73cu);
        if(const std::uint32_t o=net.u32(ecx+4u)){net.call(0x5258c0u,{},o);net.call(0x523200u,{o});}
        if(a(0)&1u)net.call(0x523200u,{ecx});
        eax=ecx;return true;}
    case 0x527be0u:{N::Frame L(net,0x10);   // a0 (a bdByteBuffer): 523CD0(0xa) then 5236E0(&{+10, +14}, 0x40); ret 4
        const std::uint32_t lo=net.u32(ecx+0x10u),hi=net.u32(ecx+0x14u),b=a(0);
        net.call(0x523cd0u,{0xau},b);
        net.p32(L(0),lo);net.p32(L(4),hi);
        eax=net.call(0x5236e0u,{L(0),0x40u},b);return true;}
    // more record constructors of the same family (+0 type ...)
    case 0x521da0u:case 0x521de0u:
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,pc==0x521da0u?7u:8u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);
        for(std::uint32_t k=0x70u;k<0x80u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;
    case 0x521e60u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);
        net.p32(ecx,0xau);net.p32(ecx+0x68u,0);net.p32(ecx+0x6cu,1u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x74u,0);net.p32(ecx+0x78u,0);eax=ecx;return true;
    case 0x521d20u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,5u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x74u,0);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x78u,0);eax=ecx;return true;
    case 0x521f30u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p8(ecx+0x79u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0xdu);net.pf(ecx+0x74u,0.0f);net.p8(ecx+0x78u,3);
        net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x521ca0u:net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,3u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.p32(ecx+0x70u,0);net.p32(ecx+0x74u,0);net.p32(ecx+0x78u,0);net.pf(ecx+0x7cu,0.0f);eax=ecx;return true;
    case 0x522040u:case 0x522180u:
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,pc==0x522040u?0x11u:0x16u);net.pf(ecx+0x70u,0.0f);net.p32(ecx+0x74u,0);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);
        net.p32(ecx+0x78u,0);net.p32(ecx+0x7cu,0);eax=ecx;return true;
    case 0x521e20u:case 0x5220c0u:
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);
        net.p32(ecx,pc==0x521e20u?9u:0x13u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);net.pf(ecx+0x70u,0.0f);net.pf(ecx+0x74u,0.0f);
        net.p32(ecx+0x78u,0);net.p32(ecx+0x7cu,0);eax=ecx;return true;
    case 0x55e430u:   // the statistics record: counters 0, minimums -1, +38 = -1.0f
        for(std::uint32_t k:{0u,4u,0xcu,8u,0x10u,0x14u,0x18u,0x2cu,0x30u,0x1cu,0x24u})net.p32(ecx+k,0);
        net.p32(ecx+0x20u,0xffffffffu);net.p32(ecx+0x28u,0xffffffffu);net.p32(ecx+0x34u,0);net.p32(ecx+0x38u,0xbf800000u);net.p32(ecx+0x3cu,0);eax=ecx;return true;
    case 0x574990u:{const std::uint32_t b=a(0),n=net.u32(b);   // a bignum of at least two words whose words above the first are all 0x0FFFFFFF (cdecl)
        if(std::int32_t(n)<2){eax=0;return true;}
        const std::uint32_t d=net.u32(b+0xcu);
        for(std::uint32_t i=1;std::int32_t(i)<std::int32_t(n);++i)if(net.u32(d+i*4u)!=0xfffffffu){eax=0;return true;}
        eax=1u;return true;}
    // lists freed: each node released (55E5D0 / 432CF0), then freed (523200); the next at +4 / +8
    case 0x55d1b0u:while(const std::uint32_t nd=net.u32(ecx)){const std::uint32_t nx=net.u32(nd+4u);net.call(0x55e5d0u,{},nd);net.call(0x523200u,{nd});net.p32(ecx,nx);}
        net.p32(ecx+4u,0);net.p32(ecx+8u,0);eax=0;return true;
    case 0x55f2e0u:while(const std::uint32_t nd=net.u32(ecx)){const std::uint32_t nx=net.u32(nd+8u);net.call(0x55e5d0u,{},nd);net.call(0x523200u,{nd});net.p32(ecx,nx);}
        net.p32(ecx+4u,0);net.p32(ecx+8u,0);eax=0;return true;
    case 0x568540u:while(const std::uint32_t nd=net.u32(ecx)){const std::uint32_t nx=net.u32(nd+8u);net.call(0x432cf0u,{},nd);net.call(0x523200u,{nd});net.p32(ecx,nx);}
        net.p32(ecx+4u,0);net.p32(ecx+8u,0);eax=0;return true;
    case 0x566f00u:{const std::uint32_t d=a(0);   // a0 = this's bdReference (not itself); returns [this] != 0; ret 4
        if(d!=ecx){const std::uint32_t r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(ecx));if(net.u32(ecx))net.p32(net.u32(ecx)+4u,net.u32(net.u32(ecx)+4u)+1u);}
        eax=net.u32(ecx)?1u:0u;return true;}
    case 0x575d80u:{const std::uint32_t x=a(0),y=a(1),sx=net.u32(x+8u);   // signed bignum compare: the signs, else 574870 (by magnitude, swapped when negative)
        if(sx!=net.u32(y+8u)){eax=sx!=1u?1u:0xffffffffu;return true;}
        eax=sx==1u?net.call(0x574870u,{y,x}):net.call(0x574870u,{x,y});return true;}
    case 0x52f920u:   // the bdTaskManager-style record: +18 = +1C = 2, the rest cleared, vtable 5EC43C
        net.p32(ecx+0x18u,2u);net.p32(ecx+0x1cu,2u);for(std::uint32_t k:{4u,8u,0xcu,0x10u,0x14u,0x20u,0x24u,0xa8u})net.p32(ecx+k,0);
        net.p32(ecx,0x5ec43cu);for(std::uint32_t k=0;k<0x80u;k+=4)net.p32(ecx+0x28u+k,0);eax=ecx;return true;
    case 0x575030u:case 0x576a40u:{const std::uint32_t b=a(0),n=net.u32(b);   // a bignum's size in bytes: bits rounded up (/8), +1 for 576A40 (cdecl)
        std::int32_t bits=0;
        if(n){std::uint32_t top=net.u32(net.u32(b+0xcu)+n*4u-4u);bits=std::int32_t(n*0x1cu-0x1cu);while(top){top>>=1;++bits;}}
        const std::int32_t bytes=bits/8+((bits&7)?1:0);
        eax=std::uint32_t(pc==0x576a40u?bytes+1:bytes);return true;}
    case 0x576430u:{const std::uint32_t x=a(0),y=a(1);   // y = x (575DC0 when distinct; its error returned), then y's sign = !x's (y nonzero) (cdecl)
        if(x!=y){eax=net.call(0x575dc0u,{x,y});if(eax)return true;}
        if(net.u32(y))net.p32(y+8u,net.u32(x+8u)?0u:1u);else net.p32(y+8u,0);
        eax=0;return true;}
    case 0x5302e0u:{   // a red-black subtree freed recursively (the sentinel this+4 stops it); +14 counts the nodes; ret 4
        const std::uint32_t nd=a(0);
        if(nd!=ecx+4u){net.call(0x5302e0u,{net.u32(nd+4u)},ecx);net.call(0x5302e0u,{net.u32(nd+8u)},ecx);
            net.call(0x55e5d0u,{},nd);net.call(0x523200u,{nd});net.p32(ecx+0x14u,net.u32(ecx+0x14u)-1u);}
        eax=0;return true;}
    case 0x525000u:{   // the address text (524D70 into a0, a1) then ":%u" of the port (432360); the length; ret 8
        const std::uint32_t used=net.call(0x524d70u,{a(0),a(1)},ecx);
        const std::uint32_t left=used>a(1)?0u:a(1)-used;
        eax=net.call(0x432360u,{a(0)+used,left,0x5eaae4u,net.u16(ecx+4u)})+used;return true;}
    case 0x574fa0u:{const std::uint32_t b=a(0);const std::int32_t n=net.i32(b);   // a bignum with at least half its words 0x0FFFFFFF (1 word: returns 1) (cdecl)
        if(n==0){eax=0;return true;}
        if(n==1){eax=1u;return true;}
        if(n<0){eax=0;return true;}
        std::int32_t full=0;const std::uint32_t d=net.u32(b+0xcu);
        for(std::int32_t i=0;i<n;++i)if(net.u32(d+std::uint32_t(i)*4u)==0xfffffffu)++full;
        eax=full>=n/2?1u:0u;return true;}
    case 0x522360u:{   // the a0 words (0 when a0 is null) at +0x28 of each 0x2C record of +C after the first; ret 4
        std::uint32_t src=a(0),at=0x2cu;
        for(std::uint32_t i=1;i<net.u32(ecx+8u);++i,at+=0x2cu){
            if(src){net.p32(net.u32(ecx+0xcu)+at+0x28u,net.u32(src));src+=4u;}
            else net.p32(net.u32(ecx+0xcu)+at+0x28u,0);}
        eax=at;return true;}
    case 0x5243f0u:if(a(0))net.call(0x524ea0u,{a(1)},a(0));eax=a(0);return true;   // placement copy: a0 null-checked, 524EA0(a1) on it; ret 8
    // the bdTask constructors with two 0x40 blocks: 52F050(kind), +28 / +2C / +70 / +74 / +B8 / +BC = 0, vtable, +30 and +78 cleared
#define OR2_BD_TASK2(KIND,VT) net.call(0x52f050u,{KIND},ecx);for(std::uint32_t k:{0x28u,0x2cu,0x70u,0x74u,0xb8u,0xbcu})net.p32(ecx+k,0);net.p32(ecx,VT);\
        for(std::uint32_t k=0;k<0x40u;k+=4){net.p32(ecx+0x30u+k,0);net.p32(ecx+0x78u+k,0);}eax=ecx;return true;
    case 0x528e00u:OR2_BD_TASK2(0xdu,0x5eba20u)
    case 0x528ee0u:OR2_BD_TASK2(0xeu,0x5eba28u)
    case 0x528fc0u:OR2_BD_TASK2(0xfu,0x5eba30u)
    case 0x5290a0u:OR2_BD_TASK2(0x10u,0x5eba38u)
    case 0x529180u:OR2_BD_TASK2(0x11u,0x5eba40u)
    case 0x529260u:OR2_BD_TASK2(0x12u,0x5eba48u)
    case 0x529490u:OR2_BD_TASK2(0x14u,0x5eba50u)
    case 0x529570u:OR2_BD_TASK2(0x15u,0x5eba58u)
    case 0x529650u:OR2_BD_TASK2(0x18u,0x5eba60u)
    case 0x529730u:OR2_BD_TASK2(0x19u,0x5eba68u)
    case 0x529810u:OR2_BD_TASK2(0x1au,0x5eba70u)
    case 0x5298f0u:OR2_BD_TASK2(0x1bu,0x5eba78u)
    case 0x5299d0u:OR2_BD_TASK2(0x1cu,0x5eba80u)
    case 0x529bd0u:OR2_BD_TASK2(0x16u,0x5eba90u)
    case 0x529ea0u:OR2_BD_TASK2(0x17u,0x5ebaa4u)
#undef OR2_BD_TASK2
    // a held bdReference (+18 / +14) copied into a0 when set; returns it != 0 (ret 4)
    case 0x563960u:case 0x564010u:{const std::uint32_t s=ecx+(pc==0x563960u?0x18u:0x14u),d=a(0);
        if(net.u32(s)&&d!=s){const std::uint32_t r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(s));if(net.u32(s))net.p32(net.u32(s)+4u,net.u32(net.u32(s)+4u)+1u);}
        eax=net.u32(s)?1u:0u;return true;}
    case 0x529b00u:{   // no task of the +8 list (5283B0(i)) has (+18, +1C) == (a0, a1): AL=1; found: 0 (ret 8)
        for(std::uint32_t i=0;i<net.u32(ecx+0x10u);++i){
            const std::uint32_t t=net.u32(net.call(0x5283b0u,{i},ecx+8u));
            if(net.u32(t+0x18u)==a(0)&&net.u32(t+0x1cu)==a(1)){eax=0;return true;}}
        eax=1u;return true;}
    case 0x563560u:{   // a1 >= 0x1D: 564D40(a0, a1), BYTE +14, a zero WORD, the dword +10: the bytes written (ret 8)
        if(a(1)<0x1du){eax=0;return true;}
        eax=net.call(0x564d40u,{a(0),a(1)},ecx);
        net.p8(a(0)+eax,net.u8(ecx+0x14u));++eax;net.p16(a(0)+eax,0);eax+=2u;net.p32(a(0)+eax,net.u32(ecx+0x10u));eax+=4u;return true;}
    case 0x56df10u:net.p32(ecx,0);net.call(0x524e80u,{},ecx+4u);eax=ecx;return true;   // [0]=0; 524E80(this+4)
    // bd debug assertion: 523E40(file, expression, line, function) on a 0x10 local, then 523FB0(it, b1, b2) (cdecl)
#define OR2_BD_ASSERT(A0,A1,A2,A3,B1,B2) {N::Frame L(net,0x10);eax=net.call(0x523fb0u,{net.call(0x523e40u,{A0,A1,A2,A3},L(0)),B1,B2});}
    case 0x5748e0u:{const std::uint32_t b=a(0);const std::int32_t n=net.i32(b);   // a bignum's trailing zero bits (28-bit words; nibble table 616410) (cdecl)
        if(n==0){eax=0;return true;}
        const std::uint32_t d=net.u32(b+0xcu);std::uint32_t i=0;
        if(n>0)while(std::int32_t(i)<n&&net.u32(d+i*4u)==0)++i;
        std::uint32_t w=net.u32(d+i*4u);eax=i*0x1cu;
        if(!(w&1u)){std::uint32_t nib;do{nib=w&0xfu;eax+=net.u32(0x616410u+nib*4u);w>>=4;}while(nib==0);}
        return true;}
    case 0x574ef0u:{const std::int32_t x=a(0);   // a size class from the (key, value) table 616540 (8 rows): exact, else the row below (cdecl)
        for(std::uint32_t i=0;i<8u;++i){const std::int32_t k=net.i32(0x616540u+i*8u);
            if(k==x){eax=net.u32(0x616544u+i*8u);return true;}
            if(k>x){eax=i?net.u32(0x61653cu+i*8u):0x1cu;return true;}}
        eax=net.u32(0x61657cu)+1u;return true;}
    case 0x5308a0u:{const std::uint32_t s=a(0);   // copy constructor: byte +0, word +2, dword +4, 530470 (+8), word +14, 5306F0 (+18), dword +24; ret 4
        net.p8(ecx,net.u8(s));net.p16(ecx+2u,net.u16(s+2u));net.p32(ecx+4u,net.u32(s+4u));net.call(0x530470u,{s+8u},ecx+8u);
        net.p16(ecx+0x14u,net.u16(s+0x14u));net.call(0x5306f0u,{s+0x18u},ecx+0x18u);net.p32(ecx+0x24u,net.u32(s+0x24u));eax=ecx;return true;}
    case 0x535ce0u:net.call(0x524e80u,{},ecx+4u);net.call(0x524e80u,{},ecx+0xcu);eax=ecx;return true;     // two addresses constructed (+4, +C)
    case 0x56f240u:net.call(0x524e80u,{},ecx+0x14u);net.call(0x524e80u,{},ecx+0x1cu);eax=ecx;return true; // two addresses constructed (+14, +1C)
    case 0x521ee0u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x74u,0);net.p32(ecx+0x78u,0);   // record type 0xC
        net.pf(ecx+0x70u,0.0f);net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0xcu);net.p32(ecx+0x7cu,net.u32(0x628134u));
        net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x55abf0u:   // not implemented: always asserts (repeats while the debug-break flag 85DEA4 is set); ret 8
        do OR2_BD_ASSERT(0x60799cu,0x6079b8u,0x55u,0x627e10u,0x6255d5u,0x607a08u) while(net.u8(0x85dea4u));
        eax=(eax&0xffffff00u)|net.u8(0x85dea4u);return true;
    // getters asserting their held pointer is set (file 608230, line 0x37), then returning it
    case 0x55c990u:case 0x55e600u:case 0x5616d0u:case 0x5629c0u:case 0x5644b0u:case 0x567870u:case 0x569300u:{
        const std::uint32_t expr=pc==0x55c990u?0x608258u:pc==0x55e600u?0x608928u:pc==0x5616d0u?0x609758u:pc==0x5629c0u?0x609a60u:
            pc==0x5644b0u?0x609ee0u:pc==0x567870u?0x60ad80u:0x60b4a8u;
        do{if(!net.u32(ecx))OR2_BD_ASSERT(0x608230u,expr,0x37u,0x627e10u,0x6255d5u,0x6082d0u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx);return true;}
    case 0x56bc50u:do{if(!net.u8(ecx+0x10u))OR2_BD_ASSERT(0x60c0d0u,0x60c0f4u,0x29u,0x627e10u,0x6255d5u,0x60c130u)}while(net.u8(0x85dea4u));   // asserts BYTE +10
        eax=ecx;return true;
    case 0x5357a0u:do{if(!net.u8(ecx+0x1cu))OR2_BD_ASSERT(0x5ed2b4u,0x5ed330u,0x3du,0x627e10u,0x6255d5u,0x5ed388u)}while(net.u8(0x85dea4u));   // asserts BYTE +1C; &+14
        eax=ecx+0x14u;return true;
    case 0x5222f0u:{   // the a0 floats (0.0 when a0 is null) at +0x24 of each 0x2C record of +C after the first; ret 4
        std::uint32_t src=a(0);eax=net.u32(ecx+8u);
        if(eax<=1u)return true;
        std::uint32_t at=0x2cu;
        for(std::uint32_t i=1;i<net.u32(ecx+8u);++i,at+=0x2cu){
            if(src){net.p32(net.u32(ecx+0xcu)+at+0x24u,net.u32(src));src+=4u;}
            else net.pf(net.u32(ecx+0xcu)+at+0x24u,0.0f);}
        eax=at;return true;}
    // arrays shrunk when capacity +4 exceeds 4x the count +8: by min(a0, spare), at least half; 523210 reallocates (0x40 / 4-byte items); ret 4
    case 0x56de50u:case 0x530090u:{const std::uint32_t used=net.u32(ecx+8u),cap=net.u32(ecx+4u);
        eax=used*4u;if(cap<=eax)return true;
        std::uint32_t cut=cap-used;if(a(0)<=cut)cut=a(0);if(cut<=(cap>>1))cut=cap>>1;
        const std::uint32_t nc=cap-cut;net.p32(ecx+4u,nc);
        eax=net.call(0x523210u,{net.u32(ecx),pc==0x56de50u?nc<<6:nc<<2});net.p32(ecx,eax);return true;}
    case 0x5617d0u:net.p32(ecx,0);net.call(0x5664b0u,{},ecx+4u);net.p8(ecx+8u,0);net.p8(ecx+9u,0);net.p8(ecx+0xau,0);eax=ecx;return true;   // [0]=0, 5664B0(+4), three flags 0
    case 0x57ce60u:{const std::uint32_t p=a(0);   // a header check: length word <= 0x104 and bytes 2 / 3 == a1 / a2: 0, else 7 (cdecl)
        if(!p)net.call(0x536d60u,{0x735280u,0x735260u,0x1au});
        eax=std::uint32_t(net.u8(p))|std::uint32_t(net.u8(p+1u))<<8;
        eax=(eax<=0x104u&&a(1)==net.u8(p+2u)&&a(2)==net.u8(p+3u))?0u:7u;return true;}
    case 0x527d70u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);   // +4 and +8 serialized as 32-bit fields of type 7 (523CD0, 5236E0) into stream a0; ret 4
        for(std::uint32_t o:{4u,8u}){const std::uint32_t v=net.u32(ecx+o);net.call(0x523cd0u,{7u},st);net.p32(L(0),v);eax=net.call(0x5236e0u,{L(0),0x20u},st);}
        return true;}
    case 0x55c600u:{   // +60 = 1; the +70 handler (slot 0x10) on 56F230(+8): -2 -> 1; 1 -> +60 = 2, 55B620(1), 1; else slot 0x1C, 0
        net.p32(ecx+0x60u,1u);const std::uint32_t v=net.call(0x56f230u,{},net.u32(ecx+8u));
        const std::uint32_t r=net.vcall(ecx+0x70u,0x10u,{v});
        if(r==0xfffffffeu){eax=1u;return true;}
        if(r==1u){net.p32(ecx+0x60u,2u);net.call(0x55b620u,{1u},ecx);eax=1u;return true;}
        net.vcall(ecx,0x1cu);eax=0;return true;}
    case 0x574b00u:{const std::uint32_t b=a(0);   // a bignum allocated with 0x40 zeroed words (malloc 580253): 0, or -2 (cdecl)
        const std::uint32_t p=net.call(0x580253u,{0x100u});net.p32(b+0xcu,p);
        if(!p){eax=0xfffffffeu;return true;}
        for(std::uint32_t k=0;k<0x100u;k+=4)net.p32(p+k,0);
        net.p32(b,0);net.p32(b+4u,0x40u);net.p32(b+8u,0);eax=0;return true;}
    case 0x52eea0u:{N::Frame L(net,0x10);net.p32(L(0),a(0));net.p32(L(4),a(1));   // 52EB00(&a0, &a1) on +4, asserted (line 0x43); ret 8
        eax=net.call(0x52eb00u,{L(0),L(4)},ecx+4u);
        if(!(eax&0xffu))OR2_BD_ASSERT(0x5ec294u,0x5ec2b8u,0x43u,0x5ea6b8u,0x5ec338u,0x5ec340u)
        return true;}
    case 0x5353c0u:eax=net.u32(TibBase);net.call(0x524cf0u,{},ecx+0xcu);net.call(0x524cf0u,{},ecx+4u);return true;   // EAX: fs:[0] (its SEH prologue; 524CF0 leaves EAX)    // two addresses destroyed (+C, +4)
    case 0x569350u:eax=net.u32(TibBase);net.call(0x524cf0u,{},ecx+0x1cu);net.call(0x524cf0u,{},ecx+0x14u);return true;   // EAX: fs:[0] (its SEH prologue; 524CF0 leaves EAX)    // two addresses destroyed (+1C, +14)
    case 0x55ac50u:   // not implemented (line 0x1B7): always asserts; 0; ret 8
        do OR2_BD_ASSERT(0x60799cu,0x607a20u,0x1b7u,0x627e10u,0x6255d5u,0x607a08u) while(net.u8(0x85dea4u));
        eax=0;return true;
    case 0x561970u:{const std::uint32_t s=a(0);   // assignment: the bdReference +0 (when not itself), dword +4, bytes +8..+A; ret 4
        if(s!=ecx){const std::uint32_t r=net.u32(ecx);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});}
            net.p32(ecx,net.u32(s));if(net.u32(s))net.p32(net.u32(s)+4u,net.u32(net.u32(s)+4u)+1u);}
        net.p32(ecx+4u,net.u32(s+4u));for(std::uint32_t k=8u;k<0xbu;++k)net.p8(ecx+k,net.u8(s+k));eax=ecx;return true;}
    case 0x521ff0u:net.p32(ecx+4u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x5cu,0);net.p32(ecx+0xcu,0);   // record type 0x10
        for(std::uint32_t k=0x70u;k<0x7cu;k+=2)net.p16(ecx+k,0);net.p32(ecx+0x7cu,0);net.p32(ecx+0x80u,0);
        net.p16(ecx+0x64u,0xffffu);net.p16(ecx+0x66u,0xffffu);net.p32(ecx,0x10u);net.p32(ecx+0x68u,1u);net.p32(ecx+0x6cu,1u);eax=ecx;return true;
    case 0x523640u:{const std::uint32_t src=a(0),n=a(1);   // a byte buffer appended (grown by 5232A0 first); the new size; ret 8
        const std::uint32_t need=net.u32(ecx+8u)+n;
        if(net.u32(ecx+4u)<need)net.call(0x5232a0u,{need-net.u32(ecx+4u)},ecx);
        const std::uint32_t at=net.u32(ecx)+net.u32(ecx+8u);
        net.movs(at,src,n);
        eax=net.u32(ecx+8u)+n;net.p32(ecx+8u,eax);return true;}
    case 0x525ec0u:{   // an aligned block reallocated: 525DE0(a2, a3, a4), min(a1, a2) bytes of a0 copied, a0's raw block ([a0-4]) freed (cdecl)
        const std::uint32_t p=net.call(0x525de0u,{a(2),a(3),a(4)}),n=std::min(a(1),a(2));
        net.movs(p,a(0),n);
        net.call(0x580bc2u,{net.u32(a(0)-4u)});eax=p;return true;}
    // hash tables emptied: each bucket of +10 (count +4) freed node by node (523200; next at +8 / +18), then +0 = 0
    case 0x52eab0u:case 0x52fcd0u:{const std::uint32_t nx=pc==0x52eab0u?8u:0x18u;
        for(std::uint32_t i=0;i<net.u32(ecx+4u);++i){
            for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+i*4u);nd;){const std::uint32_t next=net.u32(nd+nx);net.call(0x523200u,{nd});nd=next;}
            net.p32(net.u32(ecx+0x10u)+i*4u,0);}
        net.p32(ecx,0);eax=net.u32(ecx+4u);return true;}
    case 0x531b00u:{   // bdReference array assignment: a2 entries of a1 into a0 (stdcall, ret 0xC)
        for(std::uint32_t k=0;k<a(2);++k){const std::uint32_t d=a(0)+k*4u,s=a(1)+k*4u;
            if(s==d)continue;
            const std::uint32_t r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(s));if(net.u32(s))net.p32(net.u32(s)+4u,net.u32(net.u32(s)+4u)+1u);}
        eax=a(2);return true;}
    case 0x564280u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),pos=a(2);   // 564CC0(a0, a1, &used); *a2 += used; +10 = the next byte; *a2 += 2 more; ret 0xC
        eax=net.call_list(0x564cc0u,{buf,a(1),L(0)},ecx,L(0));   // EAX in: lea eax,[esp+0xC] (564CC0 only sets AL)
        net.p32(pos,net.u32(pos)+net.u32(L(0)));
        net.p32(ecx+0x10u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+3u);return true;}
    case 0x574790u:{const std::uint32_t b=a(0);   // a bignum freed: words cleared, 580BC2(+C), every field 0 (cdecl)
        eax=net.u32(b+0xcu);if(!eax)return true;
        for(std::int32_t i=0;i<net.i32(b);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        eax=net.call(0x580bc2u,{net.u32(b+0xcu)});
        net.p32(b+0xcu,0);net.p32(b,0);net.p32(b+4u,0);net.p32(b+8u,0);return true;}
    // the held-pointer getters above, asserting +8 (a count, line 0x1B) first
    case 0x55ced0u:case 0x55efc0u:case 0x562a10u:case 0x567dd0u:case 0x569ef0u:{
        const std::uint32_t expr=pc==0x55ced0u?0x6084d8u:pc==0x55efc0u?0x608b50u:pc==0x562a10u?0x609ad8u:pc==0x567dd0u?0x60af68u:0x60b720u;
        const std::uint32_t get=pc==0x55ced0u?0x55c990u:pc==0x55efc0u?0x55e600u:pc==0x562a10u?0x5629c0u:pc==0x567dd0u?0x567870u:0x569300u;
        do{if(!net.u32(ecx+8u))OR2_BD_ASSERT(0x6084b0u,expr,0x1bu,0x627e10u,0x6255d5u,0x608548u)}while(net.u8(0x85dea4u));
        eax=net.call(get,{},ecx);return true;}
    case 0x5749f0u:{const std::uint32_t x=a(0),y=a(1);   // two bignum headers (16 bytes) swapped (cdecl)
        std::uint32_t t[4];for(std::uint32_t k=0;k<4u;++k)t[k]=net.u32(x+k*4u);
        for(std::uint32_t k=0;k<4u;++k){net.p32(x+k*4u,net.u32(y+k*4u));net.p32(y+k*4u,t[k]);}
        eax=x;return true;}
    case 0x572520u:{N::Frame L(net,0x32f0u);   // a 0x32E8-byte state: 572180, the two table entries (85F0F4 + i * 0x4C, 85DF58 + j * 0x64), 5723D0: 0 or the first error
        eax=net.call(0x572180u,{L(0)});if(eax)return true;
        const std::uint32_t i=net.u32(L(0))*0x4cu;eax=net.call(net.u32(0x85f0f4u+i),{},i);if(eax)return true;
        const std::uint32_t j=net.u32(L(4))*0x64u;eax=net.call(net.u32(0x85df58u+j),{},j);if(eax)return true;
        net.call(0x5723d0u,{L(0)});eax=0;return true;}
    case 0x576950u:{const std::uint32_t b=a(0);   // a bignum set to the 28-bit value a1: sign 0, words cleared, word 0, used = (word 0 != 0) (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        net.p32(net.u32(b+0xcu),a(1)&0xfffffffu);net.p32(b,net.u32(net.u32(b+0xcu))?1u:0u);eax=b;return true;}
    // ---- batch 4 (Demonware functions of 18..85 bytes) ----
    case 0x566760u:{const std::uint32_t r=net.system_call(0x49u,{a(0)});eax=(r&0xffffff00u)|(r!=0xffffffffu?1u:0u);return true;}   // ResumeThread(a0) != -1 (cdecl)
    case 0x5667b0u:{const std::uint32_t h=net.u32(a(0));   // a socket closed (closesocket) and set to -1: AL = it succeeded (or was closed already) (cdecl)
        if(h==0xffffffffu){eax=0xffffff01u;return true;}
        const std::uint32_t r=net.ws(8u,{h});net.p32(a(0),0xffffffffu);eax=((0u-r)&0xffffff00u)|(r?0u:1u);return true;}
    case 0x570a90u:   // a timed request: byte 0x28, +10 = a1, +14 = a0, +8:+C = the performance counter (534A90); ret 8
        net.p8(ecx,0x28u);net.p32(ecx+0x10u,a(1));net.p32(ecx+0x14u,a(0));
        net.p32(ecx+8u,net.call(0x534a90u));net.p32(ecx+0xcu,net.edx());eax=ecx;return true;
    case 0x566730u:{const std::uint32_t h=net.system_call(0x4au,{0,a(4),a(0),a(1),4u,0});   // CreateThread(0, a4, a0, a1, CREATE_SUSPENDED, 0) into [a2]: AL = it exists (cdecl)
        net.p32(a(2),h);eax=(h&0xffffff00u)|(h?1u:0u);return true;}
    case 0x534b10u:{   // milliseconds from tick a0 to tick a1 (a wrap counted as 2^32 - 1): a 64-bit EDX:EAX (cdecl)
        std::uint64_t t=a(1);if(a(1)<a(0))t+=0xffffffffu;t-=a(0);t/=1000u;
        eax=std::uint32_t(t);translated_service_edx(std::uint32_t(t>>32));return true;}
    case 0x560b40u:{   // the +B0 timer started (565AF0), then 55FC40 with a copy of the bdReference *a0; ret 4
        net.call(0x565af0u,{},ecx+0xb0u);
        const std::uint32_t r=net.u32(a(0));if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        eax=net.call(0x55fc40u,{r},ecx);return true;}
    case 0x57f220u:   // a CRC-32 step over the four bytes of ECX (tables 617F78 / 618B78 / 618778 / 618378)
        eax=net.u32(0x617f78u+(ecx>>24)*4u)^net.u32(0x618b78u+((ecx>>16)&0xffu)*4u)^net.u32(0x618778u+((ecx>>8)&0xffu)*4u)^net.u32(0x618378u+(ecx&0xffu)*4u);return true;
    case 0x534580u:{N::Frame L(net,0x10);   // a UDP socket (socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)); a0: SO_BROADCAST on, -1 when that fails (cdecl)
        const std::uint32_t s=net.ws(4u,{2u,2u,0x11u});
        if(!(a(0)&0xffu)){eax=s;return true;}
        net.p32(L(0),(a(0)&0xffffff00u)|1u);
        eax=net.ws(0x13u,{s,0xffffu,0x20u,L(0),1u})?0xffffffffu:s;return true;}
    case 0x534a30u:{   // the address [this] as dotted text (inet_ntoa) into a0 (431BA0, a1 bytes): its length, or 0; ret 8
        const std::uint32_t t=net.ws(0xeu,{net.u32(ecx)});
        if(!t){eax=0;return true;}
        net.call(0x431ba0u,{a(0),t,a(1)});
        eax=0;while(net.u8(a(0)+eax))++eax;return true;}
    case 0x565c10u:   // a worker thread record: +0 = +8 = a0, +4 = +8 cleared, BYTE +14 = 0, +C = this; 566730(565BF0, &+4, &+10, a1, a2, 0); ret 0xC
        net.p32(ecx+4u,0);net.p32(ecx+8u,0);net.p32(ecx,a(0));net.p32(ecx+8u,a(0));net.p8(ecx+0x14u,0);net.p32(ecx+0xcu,ecx);
        net.call(0x566730u,{0x565bf0u,ecx+4u,ecx+0x10u,a(1),a(2),0});eax=ecx;return true;
    case 0x524da0u:{N::Frame L(net,0x10);   // an address returned in a0: 534A20 on a temporary and on a0, then [a0] = 0
        net.call(0x534a20u,{},L(0));net.p32(L(0),0);net.call(0x534a20u,{},a(0));net.p32(a(0),0);eax=a(0);return true;}
    case 0x562350u:{const std::uint32_t r=net.u32(ecx+0x218u);   // the held bdReference +218 handed to a0's 564B70 (a copy), then released and cleared; ret 4
        if(!r){eax=0;return true;}
        net.p32(r+4u,net.u32(r+4u)+1u);eax=net.call(0x564b70u,{r},a(0));
        if(const std::uint32_t h=net.u32(ecx+0x218u)){net.p32(h+4u,net.u32(h+4u)-1u);eax=h;if(!net.u32(h+4u))eax=net.vcall(h,0,{1u});}
        net.p32(ecx+0x218u,0);return true;}
    // hash maps keyed by a 4-byte value (hash b0*31^3 + b1*31^2 + b2*31 + b3, mask +4 - 1, buckets +10): the node, or 0; ret 4
    case 0x567ae0u:case 0x5693a0u:case 0x56d9d0u:case 0x56dd20u:{
        const std::uint32_t key_at=pc==0x567ae0u?4u:pc==0x5693a0u?0x30u:pc==0x56d9d0u?0xcu:0x40u,next_at=key_at+4u;
        eax=0;if(!net.u32(ecx))return true;
        const std::uint32_t k=a(0);
        const std::uint32_t h=((net.u8(k)*0x1fu+net.u8(k+1u))*0x1fu+net.u8(k+2u))*0x1fu+net.u8(k+3u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+(h&(net.u32(ecx+4u)-1u))*4u);nd;nd=net.u32(nd+next_at))
            if(net.u32(k)==net.u32(nd+key_at)){eax=nd;return true;}
        return true;}
    case 0x529a50u:eax=net.call(0x5231d0u,{0x28u});   // a new task of kind 0x1D (bdAlloc 0x28, 52F050, vtable 5EB7E0), or 0
        if(eax){net.call(0x52f050u,{0x1du},eax);net.p32(eax,0x5eb7e0u);}return true;
    case 0x564f30u:net.p32(ecx,0x60a1bcu);net.call(0x564db0u,{},ecx+0x18u);eax=net.call(0x564c80u,{},ecx);return true;   // destructor: vtable 60A1BC, 564DB0(+18), 564C80
    case 0x5747e0u:{   // the bignums of the null-terminated argument list freed (words cleared, 580BC2, fields 0) (cdecl)
        eax=0;
        for(std::size_t i=0;i<n&&a(i);++i){const std::uint32_t b=a(i);
            if(!net.u32(b+0xcu))continue;
            for(std::int32_t w=0;w<net.i32(b);++w)net.p32(net.u32(b+0xcu)+std::uint32_t(w)*4u,0);
            eax=net.call(0x580bc2u,{net.u32(b+0xcu)});net.p32(b+0xcu,0);net.p32(b,0);net.p32(b+4u,0);net.p32(b+8u,0);}
        return true;}
    case 0x578ef0u:{N::Frame L(net,0x10);   // *a1 = 1 when 5781C0(a0, prime, 0, &r) leaves r = 0 for one of the primes 616580..616980; its error, else 0 (cdecl)
        net.p32(a(1),0);net.p32(L(0),a(1));
        for(std::uint32_t p=0x616580u;p<0x616980u;p+=4u){
            eax=net.call(0x5781c0u,{a(0),net.u32(p),0,L(0)});if(eax)return true;
            if(!net.u32(L(0))){net.p32(a(1),1u);eax=0;return true;}}
        eax=0;return true;}
    case 0x52f380u:net.p32(ecx+4u,0);net.p32(ecx,0x5eba98u);net.p32(ecx+8u,a(0));net.p32(ecx+0xcu,net.call(0x5231d0u,{a(0)}));eax=ecx;return true;   // a buffer of a0 bytes (bdAlloc); ret 4
    case 0x535860u:eax=net.u32(TibBase);net.p32(ecx,0x5ed3fcu);net.call(0x524cf0u,{},ecx+0x14u);net.call(0x524cf0u,{},ecx+0xcu);return true;   // EAX: fs:[0] (its SEH prologue)   // destructor: vtable 5ED3FC, addresses +14 / +C
    // hash maps keyed by an object (hash 534440 / 525050, equality 5343C0 / 524F00 on a0 against node+4; next +C): the node, or 0; ret 4
    case 0x531bb0u:case 0x5678c0u:{
        eax=0;if(!net.u32(ecx))return true;
        const std::uint32_t h=pc==0x531bb0u?net.call(0x534440u,{a(0)},ecx+0x14u):net.call(0x525050u,{},a(0));
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+(h&(net.u32(ecx+4u)-1u))*4u);nd;nd=net.u32(nd+0xcu))
            if(net.call(pc==0x531bb0u?0x5343c0u:0x524f00u,{nd+4u},a(0))&0xffu){eax=nd;return true;}
        eax=0;return true;}
    case 0x534360u:   // +20 = a1; unless already started (+18 == 1): +18 = 1, the +8 timer, 565C50(a0, its length + 1) on +1C, +18 = 2 when that fails; ret 8
        net.p32(ecx+0x20u,a(1));
        if(net.u32(ecx+0x18u)==1u){eax=a(1)&0xffffff00u;return true;}
        net.p32(ecx+0x18u,1u);net.call(0x565af0u,{},ecx+8u);
        {std::uint32_t len=0;while(net.u8(a(0)+len))++len;
         eax=net.call(0x565c50u,{a(0),len+1u},net.u32(ecx+0x1cu));}
        if(!(eax&0xffu))net.p32(ecx+0x18u,2u);return true;
    case 0x5667e0u:{N::Frame L(net,0x10);const std::uint32_t s=net.u32(a(0));   // socket *a0 made non-blocking (a1 = 0) or blocking (FIONBIO): AL = it worked (cdecl)
        if(s==0xffffffffu){eax=0xffffff00u;return true;}
        net.p32(L(0),(a(1)&0xffu)?0u:1u);
        eax=net.ws(7u,{s,0x8004667eu,L(0)})?0u:1u;return true;}
    case 0x567540u:net.p32(ecx,0);net.p32(ecx+0x18u,0);eax=net.call(0x566d90u,{4u,0x3f400000u},ecx+4u);eax=ecx;return true;   // [0]=0; the +4 map (566D90: 4 buckets, load 0.75)
    case 0x570e40u:{const std::uint32_t p=a(0);   // the first field of table 60D668's row *a0 (0x7FFFFFFF when out of range) (cdecl)
        if(!p)net.call(0x536d60u,{0x733f34u,0x733f24u,0xf8u});
        const std::int32_t i=net.i32(p);std::int32_t rows=0;
        do ++rows;while(net.u32(0x60d668u+std::uint32_t(rows)*0x10u));
        eax=(i>=0&&i<rows)?net.u32(0x60d668u+std::uint32_t(i)*0x10u):0x7fffffffu;return true;}
    // reads of a field: [a3] = a2; check (524E50 / 56F720 / 56F660), then the value (525B30 / 525AD0) into this+4 / +C; AL; failure restores [a3]; ret 0x10
    case 0x524fa0u:case 0x56f990u:{
        net.p32(a(3),a(2));
        eax=net.call(pc==0x524fa0u?0x524e50u:0x56f720u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu){eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+(pc==0x524fa0u?4u:0xcu),2u});if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x56fb50u:case 0x56fbb0u:{
        net.p32(a(3),a(2));
        eax=net.call(pc==0x56fb50u?0x56f660u:0x56f720u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu){eax=net.call(pc==0x56fb50u?0x525ad0u:0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+0xcu,8u});if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x5232a0u:{   // a byte buffer grown by max(a0, capacity): new block (bdAlloc), the bytes copied, the old freed; ret 4
        const std::uint32_t cap=net.u32(ecx+4u),nc=cap+std::max(a(0),cap);
        const std::uint32_t p=net.call(0x5231d0u,{nc});
        net.movs(p,net.u32(ecx),net.u32(ecx+8u));
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx+4u,nc);net.p32(ecx,p);return true;}
    // hash tables emptied: each bucket of +10 (count +4) destroyed node by node (the node's destructor, 523200; next at +N), then +0 = 0
    case 0x5257e0u:case 0x531b50u:case 0x567e20u:case 0x568370u:case 0x568940u:case 0x5689d0u:case 0x569fc0u:{
        const std::uint32_t nx=pc==0x5257e0u||pc==0x567e20u?8u:pc==0x531b50u||pc==0x568370u?0xcu:pc==0x568940u?0x44u:pc==0x5689d0u?0x10u:0x34u;
        const std::uint32_t dtor=pc==0x5257e0u?0x525490u:pc==0x531b50u?0x5319d0u:pc==0x567e20u?0x567980u:pc==0x568370u?0x5358c0u:
            pc==0x568940u?0x567e80u:pc==0x5689d0u?0x568580u:0x569f40u;
        for(std::uint32_t i=0;i<net.u32(ecx+4u);++i){
            for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+i*4u);nd;){const std::uint32_t next=net.u32(nd+nx);net.call(dtor,{},nd);net.call(0x523200u,{nd});nd=next;}
            net.p32(net.u32(ecx+0x10u)+i*4u,0);}
        net.p32(ecx,0);eax=net.u32(ecx+4u);return true;}
    // bounded copies into (525AD0) / out of (525B30) the buffer a0 of a1 bytes at offset a2: a5 bytes of a4 (a null buffer only counts);
    // *a3 = the new offset; AL = 0 when they do not fit (the debug-break spin on 85DEA4 is not kept) (cdecl)
    case 0x525ad0u:case 0x525b30u:{
        net.p32(a(3),a(2));
        if(a(2)>=a(1)||a(1)-a(2)<a(5)){eax=a(2)&0xffffff00u;return true;}
        if(a(0)){const std::uint32_t at=a(0)+a(2);
            if(pc==0x525ad0u)net.movs(at,a(4),a(5));else net.movs(a(4),at,a(5));}
        eax=a(2)+a(5);net.p32(a(3),eax);eax=(eax&0xffffff00u)|1u;return true;}
    // tasks allocated (bdAlloc 0x78) and constructed: the object, or 0
    case 0x528410u:case 0x528570u:case 0x528630u:case 0x5286f0u:case 0x528810u:case 0x528980u:case 0x528aa0u:case 0x528b60u:case 0x528c20u:case 0x528ce0u:{
        const std::uint32_t ctor=pc==0x528410u?0x528470u:pc==0x528570u?0x5285d0u:pc==0x528630u?0x528690u:pc==0x5286f0u?0x528750u:pc==0x528810u?0x528870u:
            pc==0x528980u?0x5289e0u:pc==0x528aa0u?0x528b00u:pc==0x528b60u?0x528bc0u:pc==0x528c20u?0x528c80u:0x528d40u;
        const std::uint32_t p=net.call(0x5231d0u,{0x78u});
        eax=p?net.call(ctor,{},p):0u;return true;}
    case 0x57fd40u:{const std::uint32_t p=a(0);   // a size rounded down to 16 / 24 / 32 (3 below 16) (cdecl)
        if(!p)net.call(0x536d60u,{0x7355f4u,0x7355dcu,0x2e3u});
        const std::int32_t v=net.i32(p);
        if(v<0x10){eax=3u;return true;}
        net.p32(p,v<0x18?0x10u:v<0x20?0x18u:0x20u);eax=0;return true;}
    case 0x523240u:   // &[this][a0], asserting a0 < the size +8 (line 0x50); ret 4
        do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x5ea390u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx)+a(0);return true;
    case 0x524390u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5ea890u,0x70u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*8u;return true;   // &[this][a0] (stride 8), a0 < +8 asserted; ret 4
    case 0x525540u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x5eae30u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x5283b0u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5eb948u,0x68u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x5287b0u:eax=net.call(0x5231d0u,{0x80u});if(eax)eax=net.call(0x52f190u,{},eax);return true;   // bdAlloc(0x80), 52F190 on it, or 0
    case 0x528a40u:eax=net.call(0x5231d0u,{0x80u});if(eax)eax=net.call(0x52f400u,{},eax);return true;   // bdAlloc(0x80), 52F400 on it, or 0
    case 0x528da0u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x528e00u,{},eax);return true;   // bdAlloc(0xC0), 528E00 on it, or 0
    case 0x528e80u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x528ee0u,{},eax);return true;   // bdAlloc(0xC0), 528EE0 on it, or 0
    case 0x528f60u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x528fc0u,{},eax);return true;   // bdAlloc(0xC0), 528FC0 on it, or 0
    case 0x529040u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x5290a0u,{},eax);return true;   // bdAlloc(0xC0), 5290A0 on it, or 0
    case 0x529120u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529180u,{},eax);return true;   // bdAlloc(0xC0), 529180 on it, or 0
    case 0x529200u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529260u,{},eax);return true;   // bdAlloc(0xC0), 529260 on it, or 0
    case 0x5293d0u:eax=net.call(0x5231d0u,{0xc8u});if(eax)eax=net.call(0x52f6d0u,{},eax);return true;   // bdAlloc(0xC8), 52F6D0 on it, or 0
    case 0x529430u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529490u,{},eax);return true;   // bdAlloc(0xC0), 529490 on it, or 0
    case 0x529510u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529570u,{},eax);return true;   // bdAlloc(0xC0), 529570 on it, or 0
    case 0x5295f0u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529650u,{},eax);return true;   // bdAlloc(0xC0), 529650 on it, or 0
    case 0x5296d0u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529730u,{},eax);return true;   // bdAlloc(0xC0), 529730 on it, or 0
    case 0x5297b0u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x529810u,{},eax);return true;   // bdAlloc(0xC0), 529810 on it, or 0
    case 0x529890u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x5298f0u,{},eax);return true;   // bdAlloc(0xC0), 5298F0 on it, or 0
    case 0x529970u:eax=net.call(0x5231d0u,{0xc0u});if(eax)eax=net.call(0x5299d0u,{},eax);return true;   // bdAlloc(0xC0), 5299D0 on it, or 0
    case 0x52fc70u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5ec4a0u,0x68u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x52fdf0u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5ec580u,0x70u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x52fe50u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5ec5e0u,0x70u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x530030u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x5ec648u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x531a40u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x5ec990u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x531aa0u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea868u,0x5eca00u,0x68u,0x627e10u,0x6255d5u,0x627d5cu)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x533f00u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x5ece18u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x55aed0u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x607bf0u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x567920u:do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x60adc8u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));eax=net.u32(ecx)+a(0)*4u;return true;   // &[this][a0] (stride 4), a0 < +8 asserted; ret 4
    case 0x524270u:   // 524140(a0) asserted nonzero (line 0x76), then 524140(a0) != 0; ret 4
        if(!net.call(0x524140u,{a(0)},ecx))OR2_BD_ASSERT(0x5ea744u,0x5ea820u,0x76u,0x5ea764u,0x5ea770u,0x5ea78cu)
        eax=net.call(0x524140u,{a(0)},ecx)?1u:0u;return true;
    case 0x52ef80u:{N::Frame L(net,0x10);net.p32(L(0),a(0));   // the +4 map's object for key a0: its slot 4 result; else asserted (line 0x36), 0; ret 4
        const std::uint32_t nd=net.call(0x567ae0u,{L(0)},ecx+4u);
        if(nd){eax=net.vcall(net.u32(nd),4u);return true;}
        OR2_BD_ASSERT(0x5ec294u,0x5ec378u,0x36u,0x5ea6b8u,0x5ec338u,0x5ec3dcu)
        eax=0;return true;}
    case 0x55ad00u:{   // bytes left to read: +14 - +10, or (unless +14 >= +10; BYTE +0 asserted, line 0x69) +C - +10
        if(net.u32(ecx+0x14u)>=net.u32(ecx+0x10u)){eax=net.u32(ecx+0x14u)-net.u32(ecx+0x10u);return true;}
        do{if(!net.u8(ecx))OR2_BD_ASSERT(0x607a84u,0x607b28u,0x69u,0x627e10u,0x6255d5u,0x607b00u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx+0xcu)-net.u32(ecx+0x10u);return true;}
    case 0x56fa10u:case 0x56fa70u:{   // 0x8C-byte fields: as 56FB50 / 56FBB0; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(pc==0x56fa10u?0x56f660u:0x56f720u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu){eax=net.call(pc==0x56fa10u?0x525ad0u:0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+0xcu,0x8cu});if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x55f160u:{const std::int32_t st=net.i32(ecx+0xc0u);   // a step by state +C0: 1..2 -> slot 0x1C; 3 -> +C0 = 4, the +118 timer, 55EEE0
        eax=std::uint32_t(st);
        if(st<=0)return true;
        if(st<=2){eax=net.vcall(ecx,0x1cu);return true;}
        if(st==3){net.p32(ecx+0xc0u,4u);net.call(0x565af0u,{},ecx+0x118u);eax=net.call(0x55eee0u,{},ecx);}
        return true;}
    case 0x5634f0u:{N::Frame L(net,0x10);net.p32(L(0),a(0));   // 562AC0([+C], &a0) on +8, then the by-value bdReference a0 released; ret 4
        eax=net.call(0x562ac0u,{net.u32(ecx+0xcu),L(0)},ecx+8u);
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x565d50u:{   // a thread-event handle +4 created (5667A0), asserted unset first (line 0x1C): AL = it exists
        do{if(net.u32(ecx+4u)!=0xffffffffu)OR2_BD_ASSERT(0x60a62cu,0x60a64cu,0x1cu,0x627e10u,0x6255d5u,0x60a67cu)}while(net.u8(0x85dea4u));
        const std::uint32_t h=net.call(0x5667a0u);net.p32(ecx+4u,h);eax=(h&0xffffff00u)|(h!=0xffffffffu?1u:0u);return true;}
    case 0x52a130u:{   // a dword array grown by max(a0, capacity): bdAlloc, 5281F0 copies, 437A00 destroys the old items, freed; ret 4
        const std::uint32_t cap=net.u32(ecx+4u),nc=cap+std::max(a(0),cap);
        const std::uint32_t p=net.call(0x5231d0u,{nc*4u});
        net.call(0x5281f0u,{p,net.u32(ecx),net.u32(ecx+8u)},ecx);
        net.call(0x437a00u,{net.u32(ecx),net.u32(ecx+8u)},ecx);
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx+4u,nc);net.p32(ecx,p);return true;}
    case 0x534170u:net.p32(ecx,0x5ece90u);net.call(0x565cd0u,{},net.u32(ecx+0x1cu));net.call(0x565d00u,{},net.u32(ecx+0x1cu));   // destructor: vtable 5ECE90, the +1C thread stopped
        eax=net.call(0x565ba0u,{},ecx);return true;
    case 0x5341d0u:   // state +18: running (1) past its time limit +20 (565B50 on +8, seconds): asserted (line 0x39) and +18 = 2
        if(net.u32(ecx+0x18u)==1u){const std::uint32_t t=net.call(0x565b50u,{},ecx+8u);
            float x,lim;std::memcpy(&x,&t,4);const std::uint32_t l=net.u32(ecx+0x20u);std::memcpy(&lim,&l,4);
            if(x>lim){OR2_BD_ASSERT(0x5ece9cu,0x5eceb8u,0x39u,0x5ea6b8u,0x5ebb20u,0x5ecf04u) net.p32(ecx+0x18u,2u);}}
        eax=net.u32(ecx+0x18u);return true;
    // lists' front removed: the count +8 asserted (line 0x14), then the remover on an iterator at the head
    case 0x55d980u:case 0x55f320u:case 0x562bb0u:case 0x5688e0u:case 0x569f60u:{N::Frame L(net,0x10);
        const std::uint32_t expr=pc==0x55d980u?0x6086d0u:pc==0x55f320u?0x608d70u:pc==0x562bb0u?0x609bd8u:pc==0x5688e0u?0x60b2e8u:0x60b75cu;
        const std::uint32_t rm=pc==0x55d980u||pc==0x562bb0u?0x562a60u:pc==0x55f320u?0x55f010u:pc==0x5688e0u?0x567e90u:0x569620u;
        do{if(!net.u32(ecx+8u))OR2_BD_ASSERT(0x6084b0u,expr,0x14u,0x627e10u,0x6255d5u,0x608720u)}while(net.u8(0x85dea4u));
        net.p32(L(0),net.u32(ecx));eax=net.call(rm,{L(0)},ecx);return true;}
    case 0x562260u:   // three sockets -1 (566230), the 0x80 receive slots (eh vector constructor 5664B0 / 55E5D0), +210 = 1500
        net.call(0x566230u,{0xffffffffu},ecx);net.call(0x566230u,{0xffffffffu},ecx+4u);net.call(0x566230u,{0xffffffffu},ecx+8u);
        net.call(0x5816bdu,{ecx+0xcu,4u,0x80u,0x5664b0u,0x55e5d0u});
        net.p8(ecx+0x20cu,0);net.p32(ecx+0x214u,0);net.p32(ecx+0x210u,0x5dcu);net.p32(ecx+0x218u,0);eax=ecx;return true;
    case 0x5651d0u:net.p32(ecx,0x5eba98u);if(net.u32(ecx+0xcu))net.call(0x523200u,{net.u32(ecx+0xcu)});eax=net.call(0x525140u,{},ecx);return true;   // destructor: the +C buffer freed
    case 0x569770u:net.p32(ecx,0);net.p32(ecx+4u,0);net.p32(ecx+8u,0);net.p32(ecx+0x10u,0);net.call(0x5664b0u,{},ecx+0x18u);   // constructor
        net.p8(ecx+0x1cu,0);net.call(0x565b80u,{},ecx+0x20u);eax=ecx;return true;
    case 0x529dc0u:net.p32(ecx,0x5eba88u);net.call(0x55e5d0u,{},ecx+0xc0u);net.p32(ecx,0x5eba90u);eax=net.call(0x52f040u,{},ecx);return true;   // destructor (+C0, then the base)
    // doubly-linked list erase at the iterator *a0 (moved to the next node): head +0 / tail +4 relinked, the node destroyed and freed, --count +8; ret 4
    case 0x55f010u:case 0x562a60u:case 0x567e90u:{
        const std::uint32_t nx=pc==0x562a60u?4u:8u,pv=nx+4u,dtor=pc==0x567e90u?0x432cf0u:0x55e5d0u;
        const std::uint32_t nd=net.u32(a(0));eax=a(0);if(!nd)return true;
        net.p32(a(0),net.u32(nd+nx));
        if(nd==net.u32(ecx))net.p32(ecx,net.u32(nd+nx));else net.p32(net.u32(nd+pv)+nx,net.u32(nd+nx));
        if(nd==net.u32(ecx+4u))net.p32(ecx+4u,net.u32(nd+pv));else net.p32(net.u32(nd+nx)+pv,net.u32(nd+pv));
        net.call(dtor,{},nd);net.call(0x523200u,{nd});
        eax=net.u32(ecx+8u)-1u;net.p32(ecx+8u,eax);return true;}
    case 0x563610u:net.call(0x564d00u,{3u},ecx);net.p32(ecx,0x609cc0u);net.p32(ecx+0x10u,0);net.p32(ecx+0x14u,0);net.call(0x5240c0u,{},ecx+0x18u);   // constructor
        net.p32(ecx+0x20u,0);net.p32(ecx+0x24u,0);net.p32(ecx+0x28u,0);eax=ecx;return true;
    case 0x574340u:{const std::uint32_t p=a(0);   // SHA-1 init (cdecl)
        if(!p)net.call(0x536d60u,{0x735080u,0x73506cu,0xadu});
        net.p32(p+8u,0x67452301u);net.p32(p+0xcu,0xefcdab89u);net.p32(p+0x10u,0x98badcfeu);net.p32(p+0x14u,0x10325476u);net.p32(p+0x18u,0xc3d2e1f0u);
        net.p32(p+0x1cu,0);net.p32(p,0);net.p32(p+4u,0);eax=0;return true;}
    case 0x52eef0u:{N::Frame L(net,0x10);net.p32(L(0),a(0));net.p32(L(4),a(1));   // as 52EEA0 (another class): 52EB00(&a0, &a1) on +4, asserted; ret 8
        eax=net.call(0x52eb00u,{L(0),L(4)},ecx+4u);
        if(!(eax&0xffu))OR2_BD_ASSERT(0x5ec294u,0x5ec2b8u,0x43u,0x5ea6b8u,0x5ec338u,0x5ec340u)
        return true;}
    case 0x564c00u:{N::Frame L(net,0x10);   // the list +4's front bdReference popped into *a0: AL = there was one; ret 4
        if(!net.u32(ecx+0xcu)){eax=0;return true;}
        const std::uint32_t f=net.call(0x5644b0u,{},ecx+4u),d=a(0);
        if(f!=d){const std::uint32_t r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(f));if(net.u32(f))net.p32(net.u32(f)+4u,net.u32(net.u32(f)+4u)+1u);}
        net.p32(L(0),net.u32(ecx+4u));net.call(0x562a60u,{L(0)},ecx+4u);eax=1u;return true;}
    case 0x56daa0u:   // &[this][a0] (stride 0x40), a0 < +8 asserted; ret 4
        do{if(a(0)>=net.u32(ecx+8u))OR2_BD_ASSERT(0x5ea364u,0x60cb48u,0x50u,0x627e10u,0x6255d5u,0x5ea3e8u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx)+(a(0)<<6);return true;
    case 0x570a30u:   // a task record: 56F590(3, a0, 0), vtable 60D658, 56BDE0(a1) on +C, 0x19 bytes of a2 at +34, 8 of a3 at +4D, 0x8C of a4 at +55; ret 0x14
        net.call(0x56f590u,{3u,a(0),0},ecx);net.p32(ecx,0x60d658u);net.call(0x56bde0u,{a(1)},ecx+0xcu);
        net.movs(ecx+0x34u,a(2),0x19u);
        net.p32(ecx+0x4du,net.u32(a(3)));net.p32(ecx+0x51u,net.u32(a(3)+4u));
        for(std::uint32_t k=0;k<0x8cu;k+=4)net.p32(ecx+0x55u+k,net.u32(a(4)+k));
        eax=ecx;return true;
    case 0x57f0f0u:{N::Frame L(net,0x20);const std::uint32_t s=a(0),d=a(1);   // 57EE30(a0) into 28 bytes copied to a1 (both asserted non-null) (cdecl)
        if(!s)net.call(0x536d60u,{0x73546cu,0x735420u,0x4au});
        if(!d)net.call(0x536d60u,{0x7354c4u,0x735478u,0x4bu});
        eax=net.call(0x57ee30u,{s,L(0)});
        for(std::uint32_t k=0;k<0x1cu;k+=4)net.p32(d+k,net.u32(L(0)+k));return true;}
    case 0x52fae0u:   // state +A0 asserted 2 (line 0x14D); 532EE0 on +5C, 55DD90 on [+4C]
        do{if(net.u32(ecx+0xa0u)!=2u)OR2_BD_ASSERT(0x5ec440u,0x5ec44cu,0x14du,0x627e10u,0x6255d5u,0x5ec478u)}while(net.u8(0x85dea4u));
        net.call(0x532ee0u,{},ecx+0x5cu);eax=net.call(0x55dd90u,{},net.u32(ecx+0x4cu));return true;
    case 0x56f800u:{N::Frame L(net,0x10);   // a one-byte field (BYTE +C) written after 56F660's check; AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x56f660u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu){net.p32(L(0),(a(3)&0xffffff00u)|net.u8(ecx+0xcu));
            eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),1u});if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x574d00u:{const std::uint32_t d=net.u32(net.u32(a(0)+0xcu));   // the Montgomery constant -1/word0 mod 2^28 into *a1 (Newton steps); -3 when even (cdecl)
        if(!(d&1u)){eax=0xfffffffdu;return true;}
        std::uint32_t x=(((d+d+4u)&8u)+d);
        x=(2u-x*d)*x;x=(2u-x*d)*x;x=(2u-x*d)*x;
        net.p32(a(1),(0u-x)&0xfffffffu);eax=0;return true;}
    case 0x527310u:{   // a typed 32-bit length (523580 types 0x13 / 8, 523300 into a1) then that many bytes (*8 bits, 523300 into a0); ret 8
        eax=net.call(0x523580u,{0x13u},ecx);if(!(eax&0xffu)){eax&=0xffffff00u;return true;}
        bool ok=false;
        eax=net.call(0x523580u,{8u},ecx);
        if(eax&0xffu){eax=net.call(0x523300u,{a(1),0x20u},ecx);ok=(eax&0xffu)!=0;}
        const std::uint32_t len=net.u32(a(1));   // read either way (as the original)
        if(!ok){eax&=0xffffff00u;return true;}
        eax=net.call(0x523300u,{a(0),len*8u},ecx);return true;}
    case 0x5635b0u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),pos=a(2);   // a1 > 4: 564CC0(a0, a1, &used); +14 = a byte, +10 = a dword after a 2-byte gap; ret 0xC
        if(a(1)<=4u){eax=0;return true;}
        eax=net.call_list(0x564cc0u,{buf,a(1),L(0)},ecx,L(0));   // EAX in: lea eax,[esp+0x14] (564CC0 only sets AL)
        net.p32(pos,net.u32(pos)+net.u32(L(0)));
        net.p32(ecx+0x14u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+3u);
        net.p32(ecx+0x10u,net.u32(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+4u);return true;}
    case 0x570590u:   // a task record: 56F590(2, a0, 0), vtable 60C1F4, words a1..a5 at +14..+1C, +C = a6, 524EA0(a7) on +20; ret 0x20
        net.call(0x56f590u,{2u,a(0),0},ecx);
        net.p32(ecx+0xcu,a(6));net.p16(ecx+0x18u,a(3));net.p16(ecx+0x14u,a(1));net.p16(ecx+0x16u,a(2));
        net.p32(ecx,0x60c1f4u);net.p16(ecx+0x1au,a(4));net.p16(ecx+0x1cu,a(5));
        net.call(0x524ea0u,{a(7)},ecx+0x20u);eax=ecx;return true;
    case 0x523520u:net.p32(ecx,0x5ea4e4u);net.call(0x523200u,{net.u32(ecx+8u)});net.p32(ecx+8u,0);net.p32(ecx+0x10u,0);net.p32(ecx+0xcu,0);   // destructor (+8 freed)
        eax=net.call(0x525140u,{},ecx);return true;
    case 0x524880u:net.p32(ecx,0x5ea9c4u);net.call(0x524cf0u,{},ecx+0x14u);net.call(0x433a00u,{},ecx+8u);eax=net.call(0x525140u,{},ecx);return true;   // destructor
    case 0x525cf0u:{const std::uint32_t b=a(0);   // a debug-heap header (0xBDBD, size, flag) linked at the list head 85DEBC; totals 85DEC0 / 85DEC4; the user block (cdecl)
        if(!b){eax=0;return true;}
        net.p16(b,0xbdbdu);net.p32(b+4u,a(1));net.p8(b+8u,a(2));net.p32(b+0x10u,net.u32(0x85debcu));net.p32(b+0xcu,0);
        if(net.u32(0x85debcu))net.p32(net.u32(0x85debcu)+0xcu,b);
        net.p32(0x85debcu,b);net.p32(0x85dec0u,net.u32(0x85dec0u)+a(1));net.p32(0x85dec4u,net.u32(0x85dec4u)+1u);
        eax=b+0x14u;return true;}
    case 0x527f80u:net.p32(ecx,0x5eb7ccu);net.call(0x523200u,{net.u32(ecx+4u)});net.p32(ecx+4u,0);net.p32(ecx+0xcu,0);net.p32(ecx+8u,0);   // destructor (+4 freed)
        eax=net.call(0x5272c0u,{},ecx);return true;
    case 0x55aca0u:   // the free space of a ring buffer: +C - +14 when +14 >= +10, else (BYTE +0 asserted, line 0x3C) +10 - +14 - 1
        if(net.u32(ecx+0x14u)>=net.u32(ecx+0x10u)){eax=net.u32(ecx+0xcu)-net.u32(ecx+0x14u);return true;}
        do{if(!net.u8(ecx))OR2_BD_ASSERT(0x607a84u,0x607ab0u,0x3cu,0x627e10u,0x6255d5u,0x607b00u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx+0x10u)-net.u32(ecx+0x14u)-1u;return true;
    case 0x574f40u:{const std::uint32_t b=a(0);const std::int32_t n=net.i32(b);   // a bignum 2^k - 1 (its bits from 28 up to 574930's count all set): 1, else 0 (cdecl)
        if(n==0){eax=0;return true;}
        if(n==1||n<1){eax=1u;return true;}
        const std::int32_t bits=std::int32_t(net.call(0x574930u,{b}));
        std::uint32_t w=net.u32(b+0xcu)+4u,bit=1u;
        for(std::int32_t i=0x1c;i<bits;++i){
            if(!(net.u32(w)&bit)){eax=0;return true;}
            bit<<=1;if(bit>0xfffffffu){w+=4u;bit=1u;}}
        eax=1u;return true;}
    case 0x5239f0u:{const std::uint32_t o=a(0);   // stream a0's bits appended (same mode byte +21 only): read out (523300) through a bdAlloc block, written (5236E0); ret 4
        if(net.u8(ecx+0x21u)!=net.u8(o+0x21u)){eax=0;return true;}
        const std::uint32_t saved=net.u32(o+0x1cu);net.p32(o+0x1cu,1u);
        const std::uint32_t buf=net.call(0x5231d0u,{net.u32(o+0x10u)});
        net.call(0x523300u,{buf,net.u32(o+0x18u)-1u},o);
        net.call(0x5236e0u,{buf,net.u32(o+0x18u)-1u},ecx);
        eax=net.call(0x523200u,{buf});net.p32(o+0x1cu,saved);eax=(eax&0xffffff00u)|1u;return true;}
    // a 16-bit field (WORD +4 / +C) written after the check (524E20 / 56F660); AL; failure restores [a3]; ret 0x10
    case 0x524f40u:case 0x56f930u:{N::Frame L(net,0x10);
        net.p32(a(3),a(2));
        eax=net.call(pc==0x524f40u?0x524e20u:0x56f660u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu){net.p32(L(0),net.u16(ecx+(pc==0x524f40u?4u:0xcu)));
            eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),2u});if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x566d30u:{   // the map's node whose key object (+4) hashes (524370) like *a0's: the node, or 0; ret 4
        eax=0;if(!net.u32(ecx))return true;
        const std::uint32_t h=net.call(0x524370u,{},net.u32(a(0)));
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+(h&(net.u32(ecx+4u)-1u))*4u);nd;nd=net.u32(nd+8u)){
            const std::uint32_t v=net.call(0x524370u,{},net.u32(nd+4u));
            if(net.call(0x524370u,{},net.u32(a(0)))==v){eax=nd;return true;}}
        eax=0;return true;}
    case 0x569620u:{const std::uint32_t nd=net.u32(a(0));   // list erase at the iterator *a0 (next +4, prev +8): relinked, freed, --count; ret 4
        eax=0;if(!nd)return true;
        net.p32(a(0),net.u32(nd+4u));
        if(nd==net.u32(ecx))net.p32(ecx,net.u32(net.u32(ecx)+4u));else net.p32(net.u32(nd+8u)+4u,net.u32(nd+4u));
        if(nd==net.u32(ecx+4u))net.p32(ecx+4u,net.u32(nd+8u));else net.p32(net.u32(nd+4u)+8u,net.u32(nd+8u));
        net.call(0x523200u,{nd});eax=net.u32(ecx+8u)-1u;net.p32(ecx+8u,eax);return true;}
    // destructors: a member destroyed (55E5D0 / 55DB00 / 524CF0 at +4 / +4 / +20 / +4), then the bdReference +0 released
    case 0x5319d0u:case 0x55db70u:case 0x567c70u:case 0x56df60u:{
        eax=net.call(pc==0x5319d0u?0x55e5d0u:pc==0x55db70u?0x55db00u:0x524cf0u,{},ecx+(pc==0x567c70u?0x20u:4u));
        if(const std::uint32_t r=net.u32(ecx)){net.p32(r+4u,net.u32(r+4u)-1u);eax=r;
            if(!net.u32(r+4u)){if(net.u32(ecx))eax=net.vcall(net.u32(ecx),0,{1u});net.p32(ecx,0);}}
        return true;}
    case 0x55aae0u:net.p32(ecx+4u,0);net.p32(ecx,0x607978u);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.call(0x55e430u,{},ecx+0x10u);   // constructor (+10 statistics)
        for(std::uint32_t k=0x50u;k<=0x60u;k+=4)net.p32(ecx+k,0);eax=ecx;return true;
    case 0x5656e0u:   // 5711F0(a0, a1, &+4) (cdecl): an error asserts (line 0x4F) and AL = 0; else BYTE +0 = 1, AL = 1; ret 8
        if(net.call(0x5711f0u,{a(0),a(1),ecx+4u})){OR2_BD_ASSERT(0x60a388u,0x60a3a0u,0x4fu,0x5ea6b8u,0x60a3f0u,0x60a3f8u) eax&=0xffffff00u;return true;}
        net.p8(ecx,1u);eax=1u;return true;
    case 0x524810u:net.p32(ecx+4u,0);net.p32(ecx,0x5ea9c4u);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);net.call(0x524e80u,{},ecx+0x14u);   // constructor
        net.p32(ecx+0x1cu,0);net.p8(ecx+0x20u,0);net.p32(ecx+0x24u,1u);eax=ecx;return true;
    case 0x5349b0u:{const std::uint32_t name=a(0),out=a(1);   // a host name resolved: a letter first -> gethostbyname's first a2 addresses (count), else inet_addr (1) (cdecl)
        if(!net.call(0x58249bu,{std::uint32_t(std::int32_t(std::int8_t(net.u8(name))))})){net.p32(out,net.ws(0x10u,{name}));eax=1u;return true;}
        const std::uint32_t h=net.ws(0xfu,{name});
        eax=0;if(!h)return true;
        for(;eax<a(2);++eax){const std::uint32_t p=net.u32(net.u32(h+0xcu)+eax*4u);if(!p)break;net.p32(out+eax*4u,net.u32(p));}
        return true;}
    case 0x55e3c0u:{   // statistics sample a0: +34 = max, +38 = min, +3C = the running average ((a0 + avg) * [628064]; the first sample as is); ret 4
        float v,x;const std::uint32_t vb=a(0);std::memcpy(&v,&vb,4);
        auto get=[&](std::uint32_t at){float f;const std::uint32_t b=net.u32(at);std::memcpy(&f,&b,4);return f;};
        x=get(ecx+0x34u);if(!(x>v))net.p32(ecx+0x34u,vb);
        x=get(ecx+0x38u);if(!(x<v))net.p32(ecx+0x38u,vb);
        x=get(ecx+0x3cu);
        if(x==get(0x619a34u)){net.p32(ecx+0x3cu,vb);return true;}
        const float s=v+x,r=s*get(0x628064u);net.pf(ecx+0x3cu,r);return true;}
    case 0x55a230u:{const std::uint32_t p=a(0);   // a record freed (CRT free): the +8 pair's two blocks and the pair, fields cleared, the record (cdecl)
        if(!p)return true;
        if(const std::uint32_t q=net.u32(p+8u)){
            if(net.u32(q))net.call(0x580bc2u,{net.u32(q)});
            if(net.u32(net.u32(p+8u)+4u))net.call(0x580bc2u,{net.u32(net.u32(p+8u)+4u)});
            net.call(0x580bc2u,{net.u32(p+8u)});}
        for(std::uint32_t k=0;k<0x20u;k+=4)net.p32(p+k,0);
        eax=net.call(0x580bc2u,{p});return true;}
    case 0x566500u:{const std::uint32_t r=net.call(0x573a90u,{ecx+8u,a(0),a(1)});   // 573A90(&+8, a0, a1): an error asserts with its text (5720E0, line 0x2B), AL = 0; ret 8
        if(!r){eax=1u;return true;}
        const std::uint32_t text=net.call(0x5720e0u,{r});
        N::Frame L(net,0x10);
        eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60a9f0u,0x60aa10u,0x2bu,0x5ea554u},L(0)),0x60aa64u,0x60aa70u,text});
        eax&=0xffffff00u;return true;}
    case 0x56be60u:{const std::uint32_t s=a(0);   // copy assignment of the fields +4..+24; ret 4
        net.p8(ecx+4u,net.u8(s+4u));net.p8(ecx+5u,net.u8(s+5u));net.p16(ecx+6u,net.u16(s+6u));net.p16(ecx+8u,net.u16(s+8u));
        net.p32(ecx+0xcu,net.u32(s+0xcu));net.p32(ecx+0x10u,net.u32(s+0x10u));
        for(std::uint32_t k=0x14u;k<0x1eu;k+=2)net.p16(ecx+k,net.u16(s+k));
        net.p32(ecx+0x20u,net.u32(s+0x20u));net.p32(ecx+0x24u,net.u32(s+0x24u));eax=ecx;return true;}
    case 0x572180u:{const std::uint32_t p=a(0);   // a crypto context: [0] = 5729F0(616AD8) (57F1F0), [4] = 5361C0(616980) (536D30), 57CEF0(+8, 0x80); the first error (cdecl)
        if(!p)net.call(0x536d60u,{0x734964u,0x734950u,0x31u});
        net.p32(p,net.call(0x5729f0u,{0x616ad8u}));eax=net.call(0x57f1f0u,{net.u32(p)});if(eax)return true;
        net.p32(p+4u,net.call(0x5361c0u,{0x616980u}));eax=net.call(0x536d30u,{net.u32(p+4u)});if(eax)return true;
        net.call(0x57cef0u,{p+8u,0x80u});eax=0;return true;}
    // signed bignum add (575BE0) / subtract (576A90): same / different signs -> magnitude add 5750E0, else magnitude subtract 5753E0 larger first (cdecl)
    case 0x575be0u:{const std::uint32_t x=a(0),y=a(1),r=a(2),sx=net.u32(x+8u),sy=net.u32(y+8u);
        if(sx==sy){net.p32(r+8u,sx);eax=net.call(0x5750e0u,{x,y,r});return true;}
        if(net.call(0x574870u,{x,y})==0xffffffffu){net.p32(r+8u,sy);eax=net.call(0x5753e0u,{y,x,r});}
        else{net.p32(r+8u,sx);eax=net.call(0x5753e0u,{x,y,r});}
        return true;}
    case 0x576a90u:{const std::uint32_t x=a(0),y=a(1),r=a(2),sx=net.u32(x+8u),sy=net.u32(y+8u);
        if(sx!=sy){net.p32(r+8u,sx);eax=net.call(0x5750e0u,{x,y,r});return true;}
        if(net.call(0x574870u,{x,y})!=0xffffffffu){net.p32(r+8u,sx);eax=net.call(0x5753e0u,{x,y,r});}
        else{net.p32(r+8u,sx==0?1u:0u);eax=net.call(0x5753e0u,{y,x,r});}
        return true;}
    case 0x56f100u:   // 56EE80(0, 0xFFFF, 0, &+1C) asserted (line 0xCE): +1C
        do{eax=net.call(0x56ee80u,{0,0xffffu,0,ecx+0x1cu},ecx);if(!(eax&0xffu))OR2_BD_ASSERT(0x60d02cu,0x60d118u,0xceu,0x627e10u,0x6255d5u,0x60d0f8u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx+0x1cu);return true;
    case 0x56f5f0u:   // the cached [85EBC8], else slot 0 (0, 0xFFFF, 0, &85EBC8) asserted (line 0x5C)
        if(!net.u32(0x85ebc8u)){
            do{eax=net.vcall(ecx,0,{0,0xffffu,0,0x85ebc8u});if(!(eax&0xffu))OR2_BD_ASSERT(0x60d264u,0x60d288u,0x5cu,0x627e10u,0x6255d5u,0x60d2ccu)}while(net.u8(0x85dea4u));}
        eax=net.u32(0x85ebc8u);return true;
    case 0x52c220u:net.p32(ecx,0x5ebb60u);if(net.u8(ecx+0xb4u)&&net.u32(ecx+0xb0u))net.call(0x523200u,{net.u32(ecx+0xb0u)});   // destructor: the owned +B0 buffer freed
        eax=net.call(0x52f910u,{},ecx);return true;
    case 0x52f190u:net.call(0x52f050u,{5u},ecx);net.p32(ecx+0x28u,0);net.p32(ecx+0x2cu,0);   // a task of kind 5: +30 block cleared, vtable 5EC414, 5240C0(+78), +78 / +7C = 0
        for(std::uint32_t k=0;k<0x40u;k+=4)net.p32(ecx+0x30u+k,0);
        net.p32(ecx,0x5ec414u);net.call(0x5240c0u,{},ecx+0x78u);net.p32(ecx+0x78u,0);net.p32(ecx+0x7cu,0);eax=ecx;return true;
    case 0x56f860u:{N::Frame L(net,0x10);   // a one-byte field read into +C (0xFF when it fails); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x56f720u,{a(0),a(1),a(2),a(3)},ecx);bool ok=(eax&0xffu)!=0;
        net.p32(L(0),(a(3)&0xffffff00u)|0xffu);
        if(ok){eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),L(0),1u});ok=(eax&0xffu)!=0;}
        net.p32(ecx+0xcu,net.u8(L(0)));
        if(!ok)net.p32(a(3),a(2));
        eax=(eax&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x574c10u:{const std::uint32_t b=a(0);   // a bignum of a1 words rounded up past a multiple of 64 (+0x80 - a1 % 64), zeroed (malloc 580253): 0 or -2 (cdecl)
        const std::int32_t n=std::int32_t(a(1));
        const std::uint32_t words=std::uint32_t(n+0x80-n%0x40);
        const std::uint32_t p=net.call(0x580253u,{words*4u});net.p32(b+0xcu,p);
        if(!p){eax=0xfffffffeu;return true;}
        net.p32(b,0);net.p32(b+4u,words);net.p32(b+8u,0);
        for(std::int32_t i=0;i<std::int32_t(words);++i)net.p32(p+std::uint32_t(i)*4u,0);
        eax=0;return true;}
    case 0x57a650u:{N::Frame L(net,0x10);   // a temporary bignum (574B00) read from a0 (5793F0), then 57A2F0(it, a1, a2); freed (574790) (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        const std::uint32_t e=net.call(0x5793f0u,{a(0),L(0)});
        if(e){net.call(0x574790u,{L(0)});eax=e;return true;}
        const std::uint32_t r=net.call(0x57a2f0u,{L(0),a(1),a(2)});net.call(0x574790u,{L(0)});eax=r;return true;}
    case 0x57cd80u:{const std::uint32_t x=a(0),y=a(1);   // 57CA70(a0, 574EF0(bits of a0), a1) (both asserted); its error through 574700, else 0 (cdecl)
        if(!x)net.call(0x536d60u,{0x735200u,0x7351e8u,0x1fu});
        if(!y)net.call(0x536d60u,{0x735224u,0x73520cu,0x20u});
        const std::uint32_t k=net.call(0x574ef0u,{net.call(0x574930u,{x})});
        const std::uint32_t r=net.call(0x57ca70u,{x,k,y});
        eax=r?net.call(0x574700u,{r}):0u;return true;}
    case 0x52a940u:{N::Frame L(net,0x10);const std::uint32_t r=a(0);   // 55C950(&tmp) on the by-value reference a0, 52A800(tmp) on this, then a0 released; ret 4
        net.call(0x55c950u,{L(0)},r);eax=net.call(0x52a800u,{net.u32(L(0))},ecx);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x52a9b0u:{const std::uint32_t i=a(0),n=net.u32(ecx+8u);   // bdReference array: item a0 replaced by the last (unordered remove), the last destroyed (437A00), 52A190(0); ret 4
        if(i>=n)return true;   // EAX left as it was
        const std::uint32_t last=net.u32(ecx)+n*4u-4u,at=net.u32(ecx)+i*4u;
        if(last!=at){const std::uint32_t r=net.u32(at);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(at))net.vcall(net.u32(at),0,{1u});}
            const std::uint32_t v=net.u32(last);net.p32(at,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
        eax=0;   // EAX: the count (0), or 52A190's
        if(const std::uint32_t m=net.u32(ecx+8u)){net.p32(ecx+8u,m-1u);net.call(0x437a00u,{net.u32(ecx)+(m-1u)*4u,1u},ecx);eax=net.call(0x52a190u,{0},ecx);}
        return true;}
    case 0x56f290u:   // a record: byte *a0, WORD +2 = 2, +10 = a1, addresses a2 / a3 at +14 / +1C (524EA0); ret 0x10
        net.p8(ecx,net.u8(a(0)));net.p16(ecx+2u,2u);net.p32(ecx+0x10u,a(1));
        net.call(0x524ea0u,{a(2)},ecx+0x14u);net.call(0x524ea0u,{a(3)},ecx+0x1cu);eax=ecx;return true;
    case 0x528180u:{const std::uint32_t r=a(0);   // 52F0A0(a copy of the by-value reference a0); a0 released; AL its result; ret 4
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        const std::uint32_t res=net.call(0x52f0a0u,{r},ecx);eax=res;
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        eax=(eax&0xffffff00u)|(res&0xffu);return true;}
    // hash-map iterators advanced (*a0): the chain's next (+NX), else the next non-empty bucket after the key's (+K hashed), else 0; ret 4
    case 0x52ebc0u:case 0x569400u:case 0x56da30u:{
        const std::uint32_t k=pc==0x52ebc0u?4u:pc==0x569400u?0x30u:0x40u,nx=k+4u,it=a(0),nd=net.u32(it);
        if((eax=net.u32(nd+nx))){net.p32(it,eax);return true;}
        const std::uint32_t h=((net.u8(nd+k)*0x1fu+net.u8(nd+k+1u))*0x1fu+net.u8(nd+k+2u))*0x1fu+net.u8(nd+k+3u);
        const std::uint32_t cap=net.u32(ecx+4u);
        for(std::uint32_t i=(h&(cap-1u))+1u;i<cap;++i)if((eax=net.u32(net.u32(ecx+0x10u)+i*4u))){net.p32(it,eax);return true;}
        net.p32(it,0);eax=0;return true;}
    case 0x56bd50u:   // state +38: 3 -> 56B770(a0, a1, a2); 0..2 asserts (line 0x7C); else -1; ret 0xC
        if(net.u32(ecx+0x38u)==3u){eax=net.call(0x56b770u,{a(0),a(1),a(2)},ecx);return true;}
        if(net.i32(ecx+0x38u)>=0&&net.i32(ecx+0x38u)<=2)OR2_BD_ASSERT(0x60bb6cu,0x60c178u,0x7cu,0x5ea6b8u,0x60bbd4u,0x60c1d8u)
        eax=0xffffffffu;return true;
    case 0x573a90u:{const std::uint32_t p=a(0);   // the hash of [+110] (checked by 536D30) run over (a0, a1, a2): table 85DF50 + i * 0x64 (cdecl)
        if(!p)net.call(0x536d60u,{0x734f84u,0x734f68u,0x25u});
        if(!a(1))net.call(0x536d60u,{0x734fb0u,0x734f94u,0x26u});
        eax=net.call(0x536d30u,{net.u32(p+0x110u)});if(eax)return true;
        eax=net.call(net.u32(0x85df50u+net.u32(p+0x110u)*0x64u),{p,a(1),a(2)});return true;}
    case 0x574870u:{const std::uint32_t x=a(0),y=a(1);   // bignum magnitude compare: 1 / -1 / 0 (cdecl)
        const std::int32_t nx=net.i32(x),ny=net.i32(y);
        if(nx>ny){eax=1u;return true;}
        if(nx<ny){eax=0xffffffffu;return true;}
        for(std::int32_t i=nx-1;i>=0;--i){const std::uint32_t u=net.u32(net.u32(x+0xcu)+std::uint32_t(i)*4u),v=net.u32(net.u32(y+0xcu)+std::uint32_t(i)*4u);
            if(u>v){eax=1u;return true;}if(u<v){eax=0xffffffffu;return true;}}
        eax=0;return true;}
    case 0x579600u:{const std::uint32_t b=a(0);   // a bignum exported big-endian (579480) when *a2 holds its byte size; *a2 = 575030's size; -3 when too small (cdecl)
        std::int32_t bits=0;const std::int32_t n=net.i32(b);
        if(n){std::uint32_t top=net.u32(net.u32(b+0xcu)+std::uint32_t(n)*4u-4u);bits=n*0x1c-0x1c;while(top){top>>=1;++bits;}}
        const std::uint32_t bytes=std::uint32_t(bits/8+((bits&7)?1:0));
        if(net.u32(a(2))<bytes){eax=0xfffffffdu;return true;}
        net.p32(a(2),net.call(0x575030u,{b}));eax=net.call(0x579480u,{b,a(1),b});return true;}
    case 0x55d910u:{const std::uint32_t key=net.u32(net.u32(a(0))+0x20u);   // the map entry whose object's +20 is (*a0)+20's removed (55CAB0, freed, --count): AL; ret 4
        const std::uint32_t slot=net.u32(ecx+0x10u)+((net.u32(ecx+4u)-1u)&key)*4u;
        std::uint32_t prev=0;
        for(std::uint32_t nd=net.u32(slot);nd;prev=nd,nd=net.u32(nd+8u)){
            if(net.u32(net.u32(nd+4u)+0x20u)!=key)continue;
            if(prev)net.p32(prev+8u,net.u32(nd+8u));else net.p32(slot,net.u32(nd+8u));
            net.call(0x55cab0u,{},nd);net.call(0x523200u,{nd});
            eax=net.u32(ecx)-1u;net.p32(ecx,eax);eax=(eax&0xffffff00u)|1u;return true;}
        eax=prev&0xffffff00u;return true;}
    case 0x563670u:net.call(0x564d00u,{3u},ecx);net.p32(ecx,0x609cc0u);net.p32(ecx+0x10u,a(0));net.p32(ecx+0x14u,0);   // constructor (+10 = a0, +28 = a1); ret 8
        net.call(0x5240c0u,{},ecx+0x18u);net.p32(ecx+0x24u,0);net.p32(ecx+0x28u,a(1));eax=ecx;return true;
    // 5345C0 / 534660 (&+4, the address's two 570AC0 steps, its 524F30 value[, a1, a2]); ret 4 / 0xC
    case 0x565480u:case 0x5654b0u:{
        const std::uint32_t v=net.call(0x524f30u,{},a(0));
        const std::uint32_t w=net.call(0x570ac0u,{},net.call(0x570ac0u,{},a(0)));
        eax=pc==0x565480u?net.call(0x5345c0u,{ecx+4u,w,v}):net.call(0x534660u,{ecx+4u,w,v,a(1),a(2)});return true;}
    case 0x572360u:{const std::uint32_t p=a(0);   // 57CEF0(a0, a1), then 57FE90(a0, a0, a1, a2+0x88): a1 when that succeeds, else 0 (cdecl)
        if(!p)net.call(0x536d60u,{0x7349f0u,0x7349dcu,0xd4u});
        if(!a(2))net.call(0x536d60u,{0x734a10u,0x7349fcu,0xd5u});
        net.call(0x57cef0u,{p,a(1)});
        eax=net.call(0x57fe90u,{p,p,a(1),a(2)+0x88u})?0u:a(1);return true;}
    case 0x5768e0u:{const std::uint32_t b=a(0);const std::int32_t k=std::int32_t(a(1));   // a bignum shifted down by a1 words (575070 clears it when that is all) (cdecl)
        eax=a(1);if(k<=0)return true;
        if(net.i32(b)<=k){eax=net.call(0x575070u,{b});return true;}
        const std::uint32_t d=net.u32(b+0xcu);std::int32_t i=0;
        for(;i<net.i32(b)-k;++i)net.p32(d+std::uint32_t(i)*4u,net.u32(d+std::uint32_t(i+k)*4u));
        for(;i<net.i32(b);++i)net.p32(d+std::uint32_t(i)*4u,0);
        eax=std::uint32_t(net.i32(b)-k);net.p32(b,eax);return true;}
    case 0x563780u:{const std::uint32_t buf=a(0),len=a(1);   // a packet: 564D40's header, BYTE +14, a WORD length, dword +10, then the +1C object's payload (slot 4); the size; ret 8
        eax=0;if(!net.u32(ecx+0x1cu)||len<4u)return true;
        std::uint32_t w=net.call(0x564d40u,{buf,len},ecx);
        net.p8(buf+w,net.u8(ecx+0x14u));++w;const std::uint32_t at=w;
        net.p32(buf+w+2u,net.u32(ecx+0x10u));w+=6u;
        const std::uint32_t r=net.vcall(net.u32(ecx+0x1cu),4u,{buf+w,len-w});
        net.p16(buf+at,r&0xffffu);eax=w+(r&0xffffu);return true;}
    case 0x5724b0u:{const std::uint32_t p=a(0),ctx=a(2);   // a 0x40-byte key: 572180(a2), then 5721F0(a0, 0x40, a2); 0x10 for another size (cdecl)
        if(!p)net.call(0x536d60u,{0x734ac0u,0x734aacu,0x115u});
        if(!ctx)net.call(0x536d60u,{0x734ae0u,0x734accu,0x116u});
        if(a(1)!=0x40u){eax=0x10u;return true;}
        eax=net.call(0x572180u,{ctx});if(eax)return true;
        eax=net.call(0x5721f0u,{p,0x40u,ctx});return true;}
    case 0x575b70u:{const std::uint32_t b=a(0);   // a bignum set to 2^a1 (28-bit words; 574A80 grows it) (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        const std::int32_t bit=std::int32_t(a(1)),q=bit/0x1c,r=bit%0x1c;
        eax=net.call(0x574a80u,{b,std::uint32_t(q+1)});if(eax)return true;
        net.p32(b,std::uint32_t(q+1));net.p32(net.u32(b+0xcu)+std::uint32_t(q)*4u,1u<<(std::uint32_t(r)&31u));eax=0;return true;}
    case 0x52c1b0u:   // a task with an owned buffer of a0 bytes (bdAlloc; BYTE +B4 = 1): 52F920, vtable 5EBB60; ret 4
        net.call(0x52f920u,{},ecx);net.p32(ecx,0x5ebb60u);net.p32(ecx+0xb0u,0);net.p32(ecx+0xa8u,a(0));
        if(a(0)){net.p32(ecx+0xb0u,net.call(0x5231d0u,{a(0)}));net.p8(ecx+0xb4u,1u);}
        eax=ecx;return true;
    case 0x560210u:   // state +C0 = 0: 55A960, 55F470 succeeds -> +C0 = 1, 1; else asserted (line 0xB2), AL = 0
        if(!net.u32(ecx+0xc0u)){net.call(0x55a960u,{},ecx);
            if(net.call(0x55f470u,{},ecx)&0xffu){net.p32(ecx+0xc0u,1u);eax=1u;return true;}}
        OR2_BD_ASSERT(0x6087e8u,0x609160u,0xb2u,0x5ea6b8u,0x607f64u,0x609194u)
        eax&=0xffffff00u;return true;
    // a temporary bignum (574B00) = op(a0, a1) (578E20 / 576A90 subtract / 575BE0 add), then 57A2F0(it, a2, a3); freed (574790) (cdecl)
    case 0x57a380u:case 0x57a840u:case 0x57b390u:{N::Frame L(net,0x10);
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        const std::uint32_t e=net.call(pc==0x57a380u?0x578e20u:pc==0x57a840u?0x576a90u:0x575be0u,{a(0),a(1),L(0)});
        if(e){net.call(0x574790u,{L(0)});eax=e;return true;}
        const std::uint32_t r=net.call(0x57a2f0u,{L(0),a(2),a(3)});net.call(0x574790u,{L(0)});eax=r;return true;}
    case 0x535350u:net.p32(ecx,0x5ed1fcu);net.call(0x524cf0u,{},ecx+0x20u);net.call(0x524cf0u,{},ecx+0x18u);net.call(0x524cf0u,{},ecx+0x10u);   // destructor
        eax=net.call(0x5655c0u,{},ecx+8u);return true;
    case 0x56dea0u:net.p32(ecx,0);net.call(0x5240c0u,{},ecx+4u);net.call(0x524120u,{},ecx+0xcu);net.p32(ecx+0x1cu,0);net.call(0x524e80u,{},ecx+0x20u);   // constructor
        net.p32(ecx+0x28u,0);net.call(0x565b80u,{},ecx+0x30u);net.call(0x565b20u,{},ecx+0x30u);eax=ecx;return true;
    case 0x57f080u:{const std::uint32_t p=a(0);   // SHA-224 init (cdecl)
        if(!p)net.call(0x536d60u,{0x735414u,0x7353c8u,0x30u});
        net.p32(p+0x28u,0);net.p32(p,0);net.p32(p+4u,0);
        static constexpr std::uint32_t H[8]{0xc1059ed8u,0x367cd507u,0x3070dd17u,0xf70e5939u,0xffc00b31u,0x68581511u,0x64f98fa7u,0xbefa4fa4u};
        for(std::uint32_t k=0;k<8u;++k)net.p32(p+8u+k*4u,H[k]);
        eax=0;return true;}
    case 0x527370u:net.call(0x5272b0u,{},ecx);net.p32(ecx,0x5eb5c8u);net.call(0x5240c0u,{},ecx+4u);net.call(0x524120u,{},ecx+0xcu);   // constructor
        net.p32(ecx+4u,0);net.p32(ecx+8u,0);for(std::uint32_t k=0xcu;k<0x1cu;k+=4)net.p32(ecx+k,0);eax=ecx;return true;
    case 0x55db00u:net.call(0x55d8b0u,{},ecx);eax=net.call(0x523200u,{net.u32(ecx+0x10u)});   // destructor: 55D8B0, +10 freed, the bdReference +14 released
        if(const std::uint32_t r=net.u32(ecx+0x14u)){net.p32(r+4u,net.u32(r+4u)-1u);eax=r;
            if(!net.u32(r+4u)){if(net.u32(ecx+0x14u))eax=net.vcall(net.u32(ecx+0x14u),0,{1u});net.p32(ecx+0x14u,0);}}
        return true;
    case 0x561720u:{N::Frame L(net,0x10);   // every entry of the +0 list free in the 128-slot table +10 (12 bytes, by 48C360's hash): AL
        net.p32(L(0),net.u32(ecx));bool ok=true;
        while((net.call(0x566410u,{ecx+4u},L(0))&0xffu)&&ok){
            const std::int32_t h=std::int32_t(net.call(0x48c360u,{},L(0)))%0x80;
            if(net.u32(ecx+0x10u+std::uint32_t(h)*12u))ok=false;
            net.call(0x5663c0u,{L(4),0},L(0));}
        eax=ok?1u:0u;return true;}
    case 0x56f300u:   // a 10-byte address (a1 asserted 10, line 0x87) copied from a0 to +4; ret 8
        do{if(a(1)!=0xau)OR2_BD_ASSERT(0x60d15cu,0x60d188u,0x87u,0x627e10u,0x6255d5u,0x60d1e0u)}while(net.u8(0x85dea4u));
        net.p32(ecx+4u,net.u32(a(0)));net.p32(ecx+8u,net.u32(a(0)+4u));net.p16(ecx+0xcu,net.u16(a(0)+8u));eax=net.u16(a(0)+8u);return true;
    case 0x575dc0u:{const std::uint32_t s=a(0),d=a(1);   // bignum copy a0 -> a1 (574A80 grows it): 0 or its error (cdecl)
        eax=0;if(s==d)return true;
        if(net.i32(d+4u)<net.i32(s)){eax=net.call(0x574a80u,{d,net.u32(s)});if(eax)return true;}
        std::int32_t i=0;
        for(;i<net.i32(s);++i)net.p32(net.u32(d+0xcu)+std::uint32_t(i)*4u,net.u32(net.u32(s+0xcu)+std::uint32_t(i)*4u));
        for(;i<net.i32(d);++i)net.p32(net.u32(d+0xcu)+std::uint32_t(i)*4u,0);
        net.p32(d,net.u32(s));net.p32(d+8u,net.u32(s+8u));eax=0;return true;}
    case 0x524770u:{   // an array of 8-byte items grown by max(a0, capacity): bdAlloc, 433A40 copies, each old item destroyed (432CF0), freed; ret 4
        const std::uint32_t cap=net.u32(ecx+4u),nc=cap+std::max(a(0),cap);
        const std::uint32_t p=net.call(0x5231d0u,{nc*8u});
        net.call(0x433a40u,{p,net.u32(ecx),net.u32(ecx+8u)},ecx);
        for(std::uint32_t i=0,at=net.u32(ecx),cnt=net.u32(ecx+8u);i<cnt;++i,at+=8u)net.call(0x432cf0u,{},at);
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,p);net.p32(ecx+4u,nc);return true;}
    case 0x5357f0u:net.p32(ecx,0x5ed3fcu);net.p32(ecx+8u,a(0));net.call(0x524ea0u,{a(1)},ecx+0xcu);net.call(0x524e80u,{},ecx+0x14u);   // constructor; ret 8
        net.p8(ecx+0x1cu,0);net.p8(ecx+0x1du,0);net.call(0x565b80u,{},ecx+0x20u);eax=ecx;return true;
    // every listener of the +50 array told (slot 0xC / 0xC / 0x10) with a reference to this (+4 counts it; the callee releases it)
    case 0x55b6d0u:case 0x55eee0u:case 0x55ef50u:
        for(std::uint32_t i=0;i<net.u32(ecx+0x58u);++i){
            net.p32(ecx+4u,net.u32(ecx+4u)+1u);
            const std::uint32_t e=net.call(0x55aed0u,{i},ecx+0x50u);
            eax=net.vcall(net.u32(e),pc==0x55ef50u?0x10u:0xcu,{ecx});}
        return true;
    case 0x57eca0u:{const std::uint32_t p=a(0);   // SHA-256 init (cdecl)
        if(!p)net.call(0x536d60u,{0x7352d4u,0x7352b8u,0xd6u});
        net.p32(p+0x28u,0);net.p32(p,0);net.p32(p+4u,0);
        static constexpr std::uint32_t H[8]{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
        for(std::uint32_t k=0;k<8u;++k)net.p32(p+8u+k*4u,H[k]);
        eax=0;return true;}
    case 0x5241f0u:{const std::uint32_t r=net.call(0x524140u,{a(0)},ecx);   // 524140(a0)'s 16 bytes copied to a1: AL; missing -> asserted (line 0x69); ret 8
        if(r){for(std::uint32_t k=0;k<0x10u;k+=4)net.p32(a(1)+k,net.u32(r+k));eax=(net.u32(r+0xcu)&0xffffff00u)|1u;return true;}
        OR2_BD_ASSERT(0x5ea744u,0x5ea7a8u,0x69u,0x5ea764u,0x5ea770u,0x5ea800u)
        eax&=0xffffff00u;return true;}
    // tasks allocated (bdAlloc 0xC8), constructed (529BD0 / 529EA0), then vtable 5EBA88 / 5EBA9C and +C0 = 0: the object, or 0
    case 0x529b50u:case 0x529e20u:{const std::uint32_t p=net.call(0x5231d0u,{0xc8u});
        eax=0;if(!p)return true;
        net.call(pc==0x529b50u?0x529bd0u:0x529ea0u,{},p);net.p32(p,pc==0x529b50u?0x5eba88u:0x5eba9cu);net.p32(p+0xc0u,0);eax=p;return true;}
    case 0x5729f0u:{const std::uint32_t d=a(0);   // a 0x4C-byte descriptor registered in the 32-entry table 85F0D0 (by its id byte +4): its index, or -1 (cdecl)
        if(!d)net.call(0x536d60u,{0x734cecu,0x734cc4u,0x22u});
        for(std::uint32_t i=0;i<0x20u;++i){const std::uint32_t e=0x85f0d0u+i*0x4cu;
            if(net.u32(e)&&net.u8(e+4u)==net.u8(d+4u)){eax=i;return true;}}
        for(std::uint32_t i=0;i<0x20u;++i){const std::uint32_t e=0x85f0d0u+i*0x4cu;
            if(!net.u32(e)){for(std::uint32_t k=0;k<0x4cu;k+=4)net.p32(e+k,net.u32(d+k));eax=i;return true;}}
        eax=0xffffffffu;return true;}
    // destructors: vtable, the bdReference +1C / +10 / +24 released, then the base (527DD0 / 564C80 / 564C80)
    case 0x527770u:case 0x562eb0u:case 0x5636e0u:{
        const std::uint32_t ref=ecx+(pc==0x527770u?0x1cu:pc==0x562eb0u?0x10u:0x24u);
        net.p32(ecx,pc==0x527770u?0x5eb5d0u:pc==0x562eb0u?0x609c2cu:0x609cc0u);
        std::uint32_t e=net.u32(ref);   // EAX: the reference (0), its destructor's, through the base destructor
        if(const std::uint32_t r=net.u32(ref)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ref))e=net.vcall_eax(net.u32(ref),0,{1u});net.p32(ref,0);}}
        eax=net.call_list(pc==0x527770u?0x527dd0u:0x564c80u,{},ecx,e);return true;}
    case 0x565c50u:   // a worker thread started once (BYTE +14): a copy of a1 bytes of a0 (bdAlloc) in +4, 565BC0 on [+0], ResumeThread([+10]); ret 8
        if(!net.u32(ecx)||net.u8(ecx+0x14u)){eax=0;return true;}
        if(a(0)){const std::uint32_t p=net.call(0x5231d0u,{a(1)});net.p32(ecx+4u,p);net.movs(p,a(0),a(1));}
        else net.p32(ecx+4u,0);
        net.p8(ecx+0x14u,1u);net.call(0x565bc0u,{},net.u32(ecx));
        eax=net.call(0x566760u,{net.u32(ecx+0x10u),ecx+4u,0xcu});return true;
    case 0x56f500u:   // the cached [85EBC4], else 56F370(0, 0xFFFF, 0, &85EBC4) asserted to set it (line 0x61)
        if(!net.u32(0x85ebc4u)){
            do{eax=net.call(0x56f370u,{0,0xffffu,0,0x85ebc4u},ecx);
                if(!(eax&0xffu)||!net.u32(0x85ebc4u))OR2_BD_ASSERT(0x60d15cu,0x60d208u,0x61u,0x627e10u,0x6255d5u,0x60d24cu)}while(net.u8(0x85dea4u));}
        eax=net.u32(0x85ebc4u);return true;
    case 0x570dc0u:{const std::uint32_t lo=a(0),hi=a(1);   // the smallest / largest first field of table 60D668 into *a0 / *a1 (cdecl)
        if(!lo)net.call(0x536d60u,{0x733ef8u,0x733ee8u,0xe7u});
        if(!hi)net.call(0x536d60u,{0x733f14u,0x733f04u,0xe8u});
        net.p32(lo,0x7fffffffu);net.p32(hi,0);
        std::uint32_t e=0x60d668u;
        for(;;){const std::int32_t v=net.i32(e);
            if(net.i32(lo)>v)net.p32(lo,std::uint32_t(v));
            if(net.i32(hi)<v)net.p32(hi,std::uint32_t(v));
            const std::uint32_t nx=net.u32(e+0x10u);e+=0x10u;if(!nx)break;}
        eax=e;return true;}
    case 0x574c80u:{const std::uint32_t b=a(0);const std::int32_t k=std::int32_t(a(1));   // a bignum shifted up by a1 words (574A80 grows it) (cdecl)
        eax=0;if(k<=0)return true;
        if(net.i32(b+4u)<net.i32(b)+k){eax=net.call(0x574a80u,{b,std::uint32_t(net.i32(b)+k)});if(eax)return true;}
        const std::int32_t n=net.i32(b)+k;net.p32(b,std::uint32_t(n));
        const std::uint32_t d=net.u32(b+0xcu);
        for(std::int32_t j=n-1;j>=k;--j)net.p32(d+std::uint32_t(j)*4u,net.u32(d+std::uint32_t(j-k)*4u));
        for(std::int32_t j=0;j<k;++j)net.p32(d+std::uint32_t(j)*4u,0);
        eax=0;return true;}
    // constructors taking a by-value bdReference a0 (kept with one more reference, then the parameter released)
    case 0x562e30u:net.call(0x564d00u,{2u},ecx);net.p32(ecx,0x609c2cu);net.p32(ecx+0x10u,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);   // +10 = a0, +14 = a1; ret 8
        net.p32(ecx+0x14u,a(1));net.p16(ecx+0x18u,0);
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x563ef0u:net.call(0x564d00u,{0xdu},ecx);net.p32(ecx,0x609da8u);net.p32(ecx+0x10u,0);net.p32(ecx+0x14u,0);   // +18 = a0; ret 4
        net.p32(ecx+0x18u,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x52e520u:net.p32(ecx,0x5ec148u);net.call(0x5816bdu,{ecx+4u,0xcu,0xau,0x525f40u,0x525f50u});   // ten 12-byte items (eh vector constructor), +7C = a0; ret 4
        net.p32(ecx+0x7cu,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x561820u:net.p32(ecx,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);   // [0] = a0, 5664B0(+4), three flags 0; ret 4
        net.call(0x5664b0u,{},ecx+4u);net.p8(ecx+8u,0);net.p8(ecx+9u,0);net.p8(ecx+0xau,0);
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x564660u:net.p32(ecx,0x609fd4u);   // destructor: the bdReference +14 released, 55D1B0(+4)
        if(const std::uint32_t r=net.u32(ecx+0x14u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x14u))net.vcall(net.u32(ecx+0x14u),0,{1u});net.p32(ecx+0x14u,0);}}
        eax=net.call(0x55d1b0u,{},ecx+4u);return true;
    // a temporary (566170) running 565F20 / 566080 (a0, 0x18, a1, a2, a3, &a4), destroyed by 565F10 (cdecl)
    case 0x5652e0u:case 0x565360u:{N::Frame L(net,0x10);
        net.call(0x566170u,{},L(0));net.p32(L(4),a(4));
        net.call(pc==0x5652e0u?0x565f20u:0x566080u,{a(0),0x18u,a(1),a(2),a(3),L(4)},L(0));
        eax=net.call(0x565f10u,{},L(0));return true;}
    case 0x568580u:   // the bdReference +C released, [0] freed, [0] / [8] / [4] = 0
        if(const std::uint32_t r=net.u32(ecx+0xcu)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0xcu))net.vcall(net.u32(ecx+0xcu),0,{1u});net.p32(ecx+0xcu,0);}}
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,0);net.p32(ecx+8u,0);net.p32(ecx+4u,0);return true;
    case 0x56bde0u:{const std::uint32_t s=a(0);   // copy constructor (vtable 60C1F4), the address +20 by 524EA0; ret 4
        net.p32(ecx,0x60bbf0u);net.p8(ecx+4u,net.u8(s+4u));net.p8(ecx+5u,net.u8(s+5u));net.p16(ecx+6u,net.u16(s+6u));net.p16(ecx+8u,net.u16(s+8u));
        net.p32(ecx,0x60c1f4u);net.p32(ecx+0xcu,net.u32(s+0xcu));net.p32(ecx+0x10u,net.u32(s+0x10u));
        for(std::uint32_t k=0x14u;k<0x1eu;k+=2)net.p16(ecx+k,net.u16(s+k));
        net.call(0x524ea0u,{s+0x20u},ecx+0x20u);eax=ecx;return true;}
    case 0x524580u:{const std::uint32_t o=a(0);   // same kind +1C: this +14 (or the first +8 entry when 524D50 says unset) equals (524F00) a0's +14 (or this's first +8 entry); ret 4
        if(net.u32(ecx+0x1cu)!=net.u32(o+0x1cu)){eax=0;return true;}
        std::uint32_t mine=ecx+0x14u;
        if(!(net.call(0x524d50u,{},net.call(0x570ac0u,{},mine))&0xffu))mine=net.call(0x524390u,{0},ecx+8u);
        std::uint32_t theirs=o+0x14u;
        if(!(net.call(0x524d50u,{},net.call(0x570ac0u,{},theirs))&0xffu))theirs=net.call(0x524390u,{0},ecx+8u);
        eax=net.call(0x524f00u,{theirs},mine);return true;}
    case 0x52a190u:{const std::uint32_t used=net.u32(ecx+8u),cap=net.u32(ecx+4u);   // a bdReference array shrunk (as 56DE50): new block, 5281F0 copies, 437A00 destroys, freed; ret 4
        eax=used*4u;if(cap<=eax)return true;
        std::uint32_t cut=cap-used;if(a(0)<=cut)cut=a(0);if(cut<=(cap>>1))cut=cap>>1;
        const std::uint32_t nc=cap-cut;net.p32(ecx+4u,nc);
        const std::uint32_t p=net.call(0x5231d0u,{nc*4u});
        net.call(0x5281f0u,{p,net.u32(ecx),net.u32(ecx+8u)},ecx);
        net.call(0x437a00u,{net.u32(ecx),net.u32(ecx+8u)},ecx);
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,p);return true;}
    case 0x565400u:   // the socket +4 (asserted unset, line 0x1E) opened by 534580(a0), then slot 0x1C(0): AL; ret 4
        do{if(net.u32(ecx+4u)!=0xffffffffu)OR2_BD_ASSERT(0x60a318u,0x60a330u,0x1eu,0x627e10u,0x6255d5u,0x60a360u)}while(net.u8(0x85dea4u));
        eax=net.call(0x534580u,{a(0)});net.p32(ecx+4u,eax);
        if(eax==0xffffffffu){eax=0xffffff00u;return true;}
        eax=net.vcall(ecx,0x1cu,{0});eax=(eax&0xffffff00u)|((eax&0xffu)?1u:0u);return true;
    case 0x527e60u:{const std::uint32_t st=a(1);   // a typed 32-bit field (523580 type 8, 523300) read from the by-value stream a1 into +4; a1 released; AL; ret 8
        bool ok=false;
        if(net.call(0x523580u,{8u},st)&0xffu)ok=(net.call(0x523300u,{ecx+4u,0x20u},st)&0xffu)!=0;
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x566570u:{N::Frame L(net,0x10);net.p32(L(0),net.u32(a(1)));   // 573B00(&+8, a0, &v) with v = *a1: an error asserts with its text (line 0x37), AL = 0; else *a1 = v; ret 8
        const std::uint32_t r=net.call(0x573b00u,{ecx+8u,a(0),L(0)});
        if(r){const std::uint32_t text=net.call(0x5720e0u,{r});N::Frame M(net,0x10);
            eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60a9f0u,0x60aa90u,0x37u,0x5ea554u},M(0)),0x60aa64u,0x60aad4u,text});eax&=0xffffff00u;return true;}
        net.p32(a(1),net.u32(L(0)));eax=1u;return true;}
    case 0x5683d0u:{const std::uint32_t key=a(0);   // the map entry equal (524F00) to the object a0 (hash 525050) removed (5358C0, freed, --count): AL; ret 4
        const std::uint32_t slot=net.u32(ecx+0x10u)+(net.call(0x525050u,{},key)&(net.u32(ecx+4u)-1u))*4u;
        std::uint32_t prev=0;
        for(std::uint32_t nd=net.u32(slot);nd;prev=nd,nd=net.u32(nd+0xcu)){
            if(!(net.call(0x524f00u,{nd+4u},key)&0xffu))continue;
            if(prev)net.p32(prev+0xcu,net.u32(nd+0xcu));else net.p32(slot,net.u32(nd+0xcu));
            net.call(0x5358c0u,{},nd);net.call(0x523200u,{nd});
            eax=net.u32(ecx)-1u;net.p32(ecx,eax);eax=(eax&0xffffff00u)|1u;return true;}
        eax&=0xffffff00u;return true;}
    // maps keyed by 4 bytes: the entry with *a0's key (+K; next +N) removed (its destructor, freed, --count): AL; ret 4
    case 0x5682f0u:case 0x56a040u:case 0x56e270u:case 0x56e2f0u:{
        const std::uint32_t k=pc==0x5682f0u?4u:pc==0x56a040u?0x30u:pc==0x56e270u?0xcu:0x40u,nx=k+4u;
        const std::uint32_t dtor=pc==0x5682f0u?0x567980u:pc==0x56a040u?0x569f40u:pc==0x56e270u?0x568580u:0x567e80u;
        const std::uint32_t key=a(0);
        const std::uint32_t h=((net.u8(key)*0x1fu+net.u8(key+1u))*0x1fu+net.u8(key+2u))*0x1fu+net.u8(key+3u);
        const std::uint32_t slot=net.u32(ecx+0x10u)+(h&(net.u32(ecx+4u)-1u))*4u;
        std::uint32_t prev=0;
        for(std::uint32_t nd=net.u32(slot);nd;prev=nd,nd=net.u32(nd+nx)){
            if(net.u32(key)!=net.u32(nd+k))continue;
            if(prev)net.p32(prev+nx,net.u32(nd+nx));else net.p32(slot,net.u32(nd+nx));
            net.call(dtor,{},nd);net.call(0x523200u,{nd});
            eax=net.u32(ecx)-1u;net.p32(ecx,eax);eax=(eax&0xffffff00u)|1u;return true;}
        eax=prev&0xffffff00u;return true;}
    case 0x56c3e0u:{N::Frame L(net,0x10);   // a connection reset: the +70 object deleted (slot 8), flags cleared, a fresh port id (5242D0 / 525A30), +40 timer, the address +68 (58E790)
        if(const std::uint32_t o=net.u32(ecx+0x70u))net.vcall(o,8u,{1u});
        net.p32(ecx+0x70u,0);net.p8(ecx+0x54u,0);net.p8(ecx+0x5cu,0);
        net.call(0x566230u,{0},L(0));net.p32(ecx+0x64u,net.u32(L(0)));
        net.p16(ecx+0x5eu,net.call(0x525a30u,{},net.call(0x5242d0u,{},net.u32(L(0)))));
        net.call(0x565af0u,{},ecx+0x40u);
        net.call(0x566230u,{0xffffffffu},L(0));net.p16(ecx+0x60u,0);
        const std::uint32_t r=net.call(0x58e790u,{L(0)},L(4));
        net.p32(ecx+0x68u,net.u32(r));eax=net.u32(r+4u);net.p32(ecx+0x6cu,eax);return true;}
    case 0x574a80u:{const std::uint32_t b=a(0);const std::int32_t want=std::int32_t(a(1));   // a bignum's capacity grown to a1 words (+0x80 - a1 % 64; CRT realloc 581B19), the new words 0: 0 or -2 (cdecl)
        eax=0;if(net.i32(b+4u)>=want)return true;
        const std::int32_t nw=want+0x80-want%0x40;
        const std::uint32_t p=net.call(0x581b19u,{net.u32(b+0xcu),std::uint32_t(nw)*4u});
        if(!p){eax=0xfffffffeu;return true;}
        net.p32(b+0xcu,p);const std::int32_t old=net.i32(b+4u);net.p32(b+4u,std::uint32_t(nw));
        for(std::int32_t i=old;i<nw;++i)net.p32(p+std::uint32_t(i)*4u,0);
        eax=0;return true;}
    case 0x52f430u:net.p32(ecx,0x5ec424u);   // destructor: the bdReference +78 released, then the base task (52F040)
        if(const std::uint32_t r=net.u32(ecx+0x78u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x78u))net.vcall(net.u32(ecx+0x78u),0,{1u});net.p32(ecx+0x78u,0);}}
        net.p32(ecx,0x5ec41cu);eax=net.call(0x52f040u,{},ecx);return true;
    case 0x55ad60u:{   // a linear buffer compacted: the unread bytes (55AD00) moved from +10 to +8; +14 and +10 follow (BYTE +0 asserted clear, line 0x79)
        do{if(net.u8(ecx))OR2_BD_ASSERT(0x607a84u,0x607b78u,0x79u,0x627e10u,0x6255d5u,0x607bc0u)}while(net.u8(0x85dea4u));
        const std::uint32_t src=net.u32(ecx+0x10u),n=net.call(0x55ad00u,{},ecx),dst=net.u32(ecx+8u);
        net.movs(dst,src,n);
        eax=net.u32(ecx+0x10u)-net.u32(ecx+8u);net.p32(ecx+0x10u,net.u32(ecx+8u));net.p32(ecx+0x14u,net.u32(ecx+0x14u)-eax);return true;}
    // a name's index in a 32-entry table (85EBD0 stride 0x28 / 85F0D0 stride 0x4C; strcmp on the entry's first field), else -1 (cdecl)
    case 0x572100u:case 0x572800u:{const std::uint32_t name=a(0),base=pc==0x572100u?0x85ebd0u:0x85f0d0u,stride=pc==0x572100u?0x28u:0x4cu;
        if(!name)net.call(0x536d60u,{pc==0x572100u?0x734938u:0x734c3cu,pc==0x572100u?0x734914u:0x734c18u,0x21u});
        for(std::uint32_t i=0;i<0x20u;++i){const std::uint32_t s=net.u32(base+i*stride);
            if(!s)continue;
            std::uint32_t k=0;while(net.u8(s+k)==net.u8(name+k)&&net.u8(s+k))++k;
            if(net.u8(s+k)==net.u8(name+k)){eax=i;return true;}}
        eax=0xffffffffu;return true;}
    case 0x576860u:{N::Frame L(net,0x10);const std::uint32_t b=a(0);   // a1 = 2^bits(a0) - a0 (575B70, 5753E0) through a temporary bignum (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t bits=0;const std::int32_t n=net.i32(b);
        if(n){std::uint32_t top=net.u32(net.u32(b+0xcu)+std::uint32_t(n)*4u-4u);bits=std::uint32_t(n)*0x1cu-0x1cu;while(top){top>>=1;++bits;}}
        std::uint32_t e=net.call(0x575b70u,{L(0),bits});
        if(!e)e=net.call(0x5753e0u,{L(0),b,a(1)});
        net.call(0x574790u,{L(0)});eax=e;return true;}
    // 5668B0 / 566960 (&+4, the address's two 570AC0 steps, its 524F30 value); 566AB0(&+4, a0, a1); ret 4 / 4 / 8
    case 0x565db0u:case 0x565de0u:{
        const std::uint32_t v=net.call(0x524f30u,{},a(0));
        const std::uint32_t w=net.call(0x570ac0u,{},net.call(0x570ac0u,{},a(0)));
        eax=net.call(pc==0x565db0u?0x5668b0u:0x566960u,{ecx+4u,w,v});return true;}
    case 0x565e10u:eax=net.call(0x566ab0u,{ecx+4u,a(0),a(1)});return true;
    case 0x5674c0u:   // destructor: the bdReference +14 released, the address +C (524CF0), the base (525140)
        if(const std::uint32_t r=net.u32(ecx+0x14u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x14u))net.vcall(net.u32(ecx+0x14u),0,{1u});net.p32(ecx+0x14u,0);}}
        net.call(0x524cf0u,{},ecx+0xcu);eax=net.call(0x525140u,{},ecx);return true;
    case 0x527ee0u:{   // an array of 0x50-byte items grown by max(a0, capacity): bdAlloc, items copied, the old freed; ret 4
        const std::uint32_t cap=net.u32(ecx+4u),nc=cap+std::max(a(0),cap);
        const std::uint32_t p=net.call(0x5231d0u,{nc*0x50u}),old=net.u32(ecx);
        for(std::uint32_t i=0,cnt=net.u32(ecx+8u);i<cnt;++i){const std::uint32_t d=p+i*0x50u;
            if(d)for(std::uint32_t k=0;k<0x50u;k+=4)net.p32(d+k,net.u32(old+i*0x50u+k));}
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,p);net.p32(ecx+4u,nc);return true;}
    case 0x531f10u:{const std::uint32_t key=a(0);   // the map entry equal (5343C0) to the object a0 (hash 534440 on +14) removed (5319D0, freed, --count): AL; ret 4
        const std::uint32_t slot=net.u32(ecx+0x10u)+(net.call(0x534440u,{key},ecx+0x14u)&(net.u32(ecx+4u)-1u))*4u;
        std::uint32_t prev=0;
        for(std::uint32_t nd=net.u32(slot);nd;prev=nd,nd=net.u32(nd+0xcu)){
            if(!(net.call(0x5343c0u,{nd+4u},key)&0xffu))continue;
            if(prev)net.p32(prev+0xcu,net.u32(nd+0xcu));else net.p32(slot,net.u32(nd+0xcu));
            net.call(0x5319d0u,{},nd);net.call(0x523200u,{nd});
            eax=net.u32(ecx)-1u;net.p32(ecx,eax);eax=(eax&0xffffff00u)|1u;return true;}
        eax&=0xffffff00u;return true;}
    case 0x527210u:   // not implemented (line 0x171): asserts, then the by-value reference a0 released; ret 4
        OR2_BD_ASSERT(0x5eb244u,0x5eb540u,0x171u,0x5ea764u,0x5eb2acu,0x5eb598u)
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;
    case 0x52e5a0u:net.p32(ecx,0x5ec148u);   // destructor: the bdReference +7C released, the ten +4 items (eh vector destructor 58165D, 525F50)
        if(const std::uint32_t r=net.u32(ecx+0x7cu)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x7cu))net.vcall(net.u32(ecx+0x7cu),0,{1u});net.p32(ecx+0x7cu,0);}}
        eax=net.call(0x58165du,{ecx+4u,0xcu,0xau,0x525f50u});return true;
    case 0x56b220u:{const std::uint32_t st=net.u32(ecx+0x38u);   // the public state of +38: 0 -> 3, 1 / 2 -> 1, 3 -> 2; else asserted (line 0x69), 3
        if(st<=3u){static constexpr std::uint32_t Map[4]{3u,1u,1u,2u};eax=Map[st];return true;}
        OR2_BD_ASSERT(0x60bb6cu,0x60bb90u,0x69u,0x5ea554u,0x60bbd4u,0x60bbe4u)
        eax=3u;return true;}
    case 0x525c30u:net.p32(ecx,0x5eaf84u);   // constructor: the descriptor 5ED498 registered (5361C0), asserted (line 0x13)
        if(net.call(0x5361c0u,{0x5ed498u})==0xffffffffu)OR2_BD_ASSERT(0x5eaf8cu,0x5eb050u,0x13u,0x5ea554u,0x5eb020u,0x5eb080u)
        eax=ecx;return true;
    case 0x566170u:net.p32(ecx,0x60a6b4u);   // constructor: the descriptor 60D780 registered (5729F0), asserted (line 0x16)
        if(net.call(0x5729f0u,{0x60d780u})==0xffffffffu)OR2_BD_ASSERT(0x60a6dcu,0x60a870u,0x16u,0x5ea554u,0x60a794u,0x60a89cu)
        eax=ecx;return true;
    case 0x563d90u:   // constructor (+8..+14 = a0..a3, vtable 609CE8); the first one fills the 20 random bytes 85EB80 (525A10); ret 0x10
        net.p32(ecx+4u,0);net.p32(ecx+8u,a(0));net.p32(ecx+0xcu,a(1));net.p32(ecx,0x609ce8u);net.p32(ecx+0x10u,a(2));net.p32(ecx+0x14u,a(3));
        if(!net.u8(0x85eb94u)){net.call(0x525a10u,{0x85eb80u,0x14u},net.call(0x5242d0u,{0x85eb80u,0x14u}));net.p8(0x85eb94u,1u);}
        eax=ecx;return true;
    case 0x57a8e0u:{const std::uint32_t b=a(0);   // a signed bignum exported: sign byte then big-endian (579480) when *a2 holds the size + 1; *a2 = 576A40's size; -3 when too small (cdecl)
        std::int32_t bits=0;const std::int32_t n=net.i32(b);
        if(n){std::uint32_t top=net.u32(net.u32(b+0xcu)+std::uint32_t(n)*4u-4u);bits=n*0x1c-0x1c;while(top){top>>=1;++bits;}}
        const std::uint32_t need=std::uint32_t(bits/8+((bits&7)?1:0)+1);
        if(net.u32(a(2))<need){eax=0xfffffffdu;return true;}
        net.p32(a(2),net.call(0x576a40u,{b}));
        eax=net.call(0x579480u,{b,a(1)+1u,b});
        if(!eax)net.p8(a(1),net.u32(b+8u)?1u:0u);
        return true;}
    case 0x525410u:{std::uint32_t v=a(0);   // floor(log2(a0)) (a0 asserted nonzero, line 0x29) (cdecl)
        do{if(!a(0))OR2_BD_ASSERT(0x5ead78u,0x5eada0u,0x29u,0x627e10u,0x6255d5u,0x5eade8u)}while(net.u8(0x85dea4u));
        std::uint32_t r=(v&0xffff0000u)?16u:0u;v>>=r;
        if(v&0xff00u){r|=8u;v>>=8;}
        if(v&0xf0u){r|=4u;v>>=4;}
        if(v&0xcu){r|=2u;v>>=2;}
        eax=(v>>1)|r;return true;}
    case 0x5230f0u:{const std::uint32_t r=a(0);   // slots 0xC then 4 each handed a copy of the by-value reference a0; a0 released; ret 4
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.vcall(ecx,0xcu,{r});
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        eax=net.vcall(ecx,4u,{r});
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x52ea30u:{const std::uint32_t r=a(0);   // a by-value reference a0 of kind 1 (525F30) handed to 52E8A0 (a copy): AL; a0 released; ret 4
        std::uint32_t e=(net.call(0x525f30u,{},r)&0xffu)-1u;   // EAX: kind - 1, 52E8A0's, or the release's; AL = ok
        const bool ok=e==0u;
        if(ok){if(r)net.p32(r+4u,net.u32(r+4u)+1u);e=net.call(0x52e8a0u,{r},ecx);}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))e=net.vcall(r,0,{1u});}
        eax=(e&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x534440u:{N::Frame L(net,0x10);const std::uint32_t o=a(0);   // a key's hash: 524370 of its 534420 reference, plus BYTE +4; the reference released; ret 4
        net.p32(L(0),o);
        const std::uint32_t p=net.call(0x534420u,{L(0)},o);
        const std::uint32_t h=net.call(0x524370u,{},net.u32(p))+net.u8(o+4u);
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=h;return true;}
    case 0x565e90u:{N::Frame L(net,0x10);   // a temporary address (524DA0, 524EC0 with a0) handed to slot 8; both destroyed (524CF0); ret 4
        const std::uint32_t t=net.call(0x524da0u,{L(0)});
        net.call(0x524ec0u,{t,a(0)},L(4));
        net.call(0x524cf0u,{},L(0));
        const std::uint32_t r=net.vcall(ecx,8u,{L(4)});
        net.call(0x524cf0u,{},L(4));eax=r;return true;}
    case 0x525ba0u:{N::Frame L(net,0x10);net.p32(L(0),net.u32(a(3)));   // 536040(536140(5EB048), a0, a1, a2, &v) with v = *a3: an error asserts (line 0x21), AL = 0; else *a3 = v; ret 0x10
        const std::uint32_t d=net.call(0x536140u,{0x5eb048u});
        if(net.call(0x536040u,{d,a(0),a(1),a(2),L(0)})){OR2_BD_ASSERT(0x5eaf8cu,0x5eafb0u,0x21u,0x5ea554u,0x5eb020u,0x5eb030u) eax&=0xffffff00u;return true;}
        net.p32(a(3),net.u32(L(0)));eax=1u;return true;}
    case 0x52a0a0u:net.p32(ecx,0x5eba9cu);   // destructor: the bdReference +C0 released, then the base task
        if(const std::uint32_t r=net.u32(ecx+0xc0u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0xc0u))net.vcall(net.u32(ecx+0xc0u),0,{1u});net.p32(ecx+0xc0u,0);}}
        net.p32(ecx,0x5ebaa4u);eax=net.call(0x52f040u,{},ecx);return true;
    case 0x55e1c0u:{const std::uint32_t x=a(0),y=a(1);   // a pair of references (+0 = a0, +4 = a1) from by-value parameters; ret 8
        net.p32(ecx,x);if(x)net.p32(x+4u,net.u32(x+4u)+1u);
        net.p32(ecx+4u,y);if(y)net.p32(y+4u,net.u32(y+4u)+1u);
        if(x){net.p32(x+4u,net.u32(x+4u)-1u);if(!net.u32(x+4u))net.vcall(x,0,{1u});}
        if(y){net.p32(y+4u,net.u32(y+4u)-1u);if(!net.u32(y+4u))net.vcall(y,0,{1u});}
        eax=ecx;return true;}
    case 0x566f40u:{const std::uint32_t r=a(0);   // [this] = the by-value reference a0; a0 released; ret 4
        if(const std::uint32_t old=net.u32(ecx)){net.p32(old+4u,net.u32(old+4u)-1u);if(!net.u32(old+4u)&&net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});}
        net.p32(ecx,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    case 0x572570u:{const std::uint32_t d=a(0);   // a 0x28-byte descriptor registered in the 32-entry table 85EBD0 (equal entry, else the first free): its index, or -1 (cdecl)
        if(!d)net.call(0x536d60u,{0x734b18u,0x734af0u,0x22u});
        for(std::uint32_t i=0;i<0x20u;++i){const std::uint32_t e=0x85ebd0u+i*0x28u;bool eq=true;
            for(std::uint32_t k=0;k<0x28u&&eq;k+=4)eq=net.u32(e+k)==net.u32(d+k);
            if(eq){eax=i;return true;}}
        for(std::uint32_t i=0;i<0x20u;++i){const std::uint32_t e=0x85ebd0u+i*0x28u;
            if(!net.u32(e)){for(std::uint32_t k=0;k<0x28u;k+=4)net.p32(e+k,net.u32(d+k));eax=i;return true;}}
        eax=0xffffffffu;return true;}
    // ---- batch 5 (Demonware functions of 130..199 bytes) ----
    // a held bdReference (+4 / +1C) = the by-value reference a0; a0 released; ret 4
    case 0x525fb0u:case 0x527810u:{const std::uint32_t f=ecx+(pc==0x525fb0u?4u:0x1cu),r=a(0);
        if(const std::uint32_t old=net.u32(f)){net.p32(old+4u,net.u32(old+4u)-1u);if(!net.u32(old+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
        net.p32(f,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    // destructors of a reference pair: +4 then +0 released (each cleared when it reached 0)
    case 0x55cab0u:case 0x55e250u:case 0x567980u:
        for(const std::uint32_t f:{ecx+4u,ecx}){
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);eax=r;
                if(!net.u32(r+4u)){if(net.u32(f))eax=net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}}
        return true;
    case 0x55afc0u:{   // a0 bytes consumed (asserted <= 55AD00's count, line 0x71): +10 advances; ring mode (BYTE +0) wraps +14 / +10 at +C to +8; ret 4
        do{if(a(0)>net.call(0x55ad00u,{},ecx))OR2_BD_ASSERT(0x607a84u,0x607ce0u,0x71u,0x627e10u,0x6255d5u,0x607d2cu)}while(net.u8(0x85dea4u));
        const std::uint32_t r=net.u32(ecx+0x10u)+a(0);net.p32(ecx+0x10u,r);
        if(net.u8(ecx)){const std::uint32_t end=net.u32(ecx+0xcu);
            if(net.u32(ecx+0x14u)==end&&r>net.u32(ecx+8u))net.p32(ecx+0x14u,net.u32(ecx+8u));
            if(r==end)net.p32(ecx+0x10u,net.u32(ecx+8u));}
        eax=net.u32(ecx+0x10u);return true;}
    case 0x5622c0u:   // destructor: the bdReference +218 released, the 0x80 receive slots (eh vector destructor, 55E5D0)
        if(const std::uint32_t r=net.u32(ecx+0x218u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x218u))net.vcall(net.u32(ecx+0x218u),0,{1u});net.p32(ecx+0x218u,0);}}
        eax=net.call(0x58165du,{ecx+0xcu,4u,0x80u,0x55e5d0u});return true;
    case 0x57eff0u:{N::Frame L(net,0x140);   // SHA-256 self test over the vectors 6169E8 (text, digest): 0, or 5 on a mismatch (cdecl)
        for(std::uint32_t v=0x6169e8u;v<0x616a30u;v+=0x24u){
            net.call(0x57eca0u,{L(0x2c)});
            const std::uint32_t s=net.u32(v);std::uint32_t len=0;while(net.u8(s+len))++len;
            net.call(0x57ed10u,{L(0x2c),s,len});
            net.call(0x57ee30u,{L(0x2c),L(0xc)});
            for(std::uint32_t k=0;k<0x20u;k+=4)if(net.u32(L(0xc)+k)!=net.u32(v+4u+k)){eax=5u;return true;}}
        eax=0;return true;}
    // arrays shrunk (as 52A190) with 458710 / 458790 copies and per-item destructors 523DF0 / 524CF0; ret 4
    case 0x530100u:case 0x530570u:{const std::uint32_t used=net.u32(ecx+8u),cap=net.u32(ecx+4u);
        eax=used*4u;if(cap<=eax)return true;
        std::uint32_t cut=cap-used;if(a(0)<=cut)cut=a(0);if(cut<=(cap>>1))cut=cap>>1;
        const std::uint32_t nc=cap-cut;net.p32(ecx+4u,nc);
        const std::uint32_t p=net.call(0x5231d0u,{nc*4u});
        net.call(pc==0x530100u?0x458710u:0x458790u,{p,net.u32(ecx),net.u32(ecx+8u)},ecx);
        for(std::uint32_t i=0,at=net.u32(ecx),cnt=net.u32(ecx+8u);i<cnt;++i,at+=4u)net.call(pc==0x530100u?0x523df0u:0x524cf0u,{},at);
        eax=net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,p);return true;}
    case 0x535e60u:{N::Frame L(net,0x10);   // a header written: BYTE +0, a 525A60 marker, WORD +2; AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        net.p32(L(0),(a(3)&0xffffff00u)|net.u8(ecx));
        eax=net.call(0x525ad0u,{a(0),a(1),a(2),a(3),L(0),1u});
        if(eax&0xffu){eax=net.call(0x525a60u,{a(0),a(1),net.u32(a(3)),a(3),1u});
            if(eax&0xffu){net.p32(L(0),net.u16(ecx+2u));
                eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),2u});
                if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x5677e0u:{N::Frame L(net,0x10);const std::uint32_t r=a(0);   // 567330(&copy) on +4 with a copy of the by-value reference a0; both released; ret 4
        net.p32(L(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        eax=net.call(0x567330u,{L(0)},ecx+4u);
        for(int k=0;k<2;++k)if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x576730u:{const std::uint32_t b=a(0);   // a bignum from a2 big-endian bytes at a1 (shift 576320 by 8, or in the byte), normalized (574760) (cdecl)
        if(net.i32(b+4u)<2){eax=net.call(0x574a80u,{b,2u});if(eax)return true;}
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        std::uint32_t src=a(1);
        for(std::int32_t left=std::int32_t(a(2));left>0;--left,++src){
            eax=net.call(0x576320u,{b,8u,b});if(eax)return true;
            net.p32(net.u32(b+0xcu),net.u32(net.u32(b+0xcu))|net.u8(src));net.p32(b,net.u32(b)+1u);}
        net.call(0x574760u,{b});eax=0;return true;}
    case 0x524140u:{const std::uint32_t k=a(0);   // the map node keyed by the 8 bytes a0 (+10; next +18), or 0; ret 4
        eax=0;if(!net.u32(ecx))return true;
        std::uint32_t h=net.u8(k+1u);
        for(std::uint32_t i=2;i<7u;++i)h=h*0x1fu+net.u8(k+i);
        h=h*0x1fu+net.u8(k)*0x67e12cdfu+net.u8(k+7u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+(h&(net.u32(ecx+4u)-1u))*4u);nd;nd=net.u32(nd+0x18u))
            if(net.u32(nd+0x10u)==net.u32(k)&&net.u32(nd+0x14u)==net.u32(k+4u)){eax=nd;return true;}
        eax=0;return true;}
    case 0x5698f0u:   // destructor of a reference pair: +8 then +4 released
        for(const std::uint32_t f:{ecx+8u,ecx+4u}){
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);eax=r;
                if(!net.u32(r+4u)){if(net.u32(f))eax=net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}}
        return true;
    case 0x52c2d0u:{const std::uint32_t st=a(1);bool ok=true;   // a0 != 0: a typed 64-bit field (523580 type 0xA, 523300) read from the by-value stream a1 into +8; a1 released; AL; ret 8
        if(a(0)){ok=false;if(net.call(0x523580u,{0xau},st)&0xffu)ok=(net.call(0x523300u,{ecx+8u,0x40u},st)&0xffu)!=0;}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52f6d0u:net.call(0x52f050u,{0x13u},ecx);   // a task of kind 0x13: the two 0x40 blocks cleared, vtable 5EC434, 5240C0(+C0), +C0 / +C4 = 0
        for(std::uint32_t k:{0x28u,0x2cu,0x70u,0x74u,0xb8u,0xbcu})net.p32(ecx+k,0);
        for(std::uint32_t k=0;k<0x40u;k+=4){net.p32(ecx+0x30u+k,0);net.p32(ecx+0x78u+k,0);}
        net.p32(ecx,0x5ec434u);net.call(0x5240c0u,{},ecx+0xc0u);net.p32(ecx+0xc0u,0);net.p32(ecx+0xc4u,0);eax=ecx;return true;
    case 0x55af30u:{   // a0 bytes produced (asserted <= the free space 55ACA0, line 0x44): +14 advances; ring mode wraps it / +10 at +C to +8; ret 4
        do{if(a(0)>net.call(0x55aca0u,{},ecx))OR2_BD_ASSERT(0x607a84u,0x607c68u,0x44u,0x627e10u,0x6255d5u,0x607cb4u)}while(net.u8(0x85dea4u));
        const std::uint32_t w=net.u32(ecx+0x14u)+a(0);net.p32(ecx+0x14u,w);eax=w;
        if(net.u8(ecx)){const std::uint32_t end=net.u32(ecx+0xcu);
            if(w==end&&net.u32(ecx+0x10u)>net.u32(ecx+8u)){eax=net.u32(ecx+8u);net.p32(ecx+0x14u,eax);}
            if(net.u32(ecx+0x10u)==end){eax=net.u32(ecx+8u);net.p32(ecx+0x10u,eax);}}
        return true;}
    case 0x56bca0u:net.p32(ecx,0x60c16cu);   // destructor: the +70 object deleted (slot 8), the bdReference +34 released, the address +2C
        if(const std::uint32_t o=net.u32(ecx+0x70u))net.vcall(o,8u,{1u});
        if(const std::uint32_t r=net.u32(ecx+0x34u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x34u))net.vcall(net.u32(ecx+0x34u),0,{1u});net.p32(ecx+0x34u,0);}}
        eax=net.call(0x524cf0u,{},ecx+0x2cu);return true;
    case 0x5793f0u:{const std::uint32_t x=a(0),y=a(1);const std::int32_t n=net.i32(x);   // bignum op by size: 577470 / 578960 / 5759C0 / 575200 (a0, a1); a1 positive (cdecl)
        std::uint32_t f;
        if(n>=net.i32(0x7351e4u))f=0x577470u;
        else if(n>=net.i32(0x7351dcu))f=0x578960u;
        else if(n*2+1<0x200&&n<0x80)f=0x5759c0u;
        else f=0x575200u;
        eax=net.call(f,{x,y});net.p32(y+8u,0);return true;}
    case 0x561c60u:{const std::uint32_t r=a(0),n=a(1);   // the send budget: +620 grows by min(a1, 0x530) up to +61C, else +618 accumulates until it pays for 0x530 more; a0 released; ret 8
        std::int32_t v=net.i32(ecx+0x620u);
        if(net.i32(ecx+0x614u)>=v){
            if(v<=net.i32(ecx+0x61cu)){v+=n>0x530u?0x530:std::int32_t(n);net.p32(ecx+0x620u,std::uint32_t(v));}
            else{const std::int32_t t=net.i32(ecx+0x618u)+std::int32_t(n);net.p32(ecx+0x618u,std::uint32_t(t));
                if(t>=v){v+=0x530;net.p32(ecx+0x620u,std::uint32_t(v));net.p32(ecx+0x618u,v>=t?0u:std::uint32_t(t-v));}}}
        eax=std::uint32_t(v);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x5722d0u:{N::Frame L(net,0x10);const std::uint32_t p=a(0);   // a cipher context keyed: 536D30 / 57F1F0 checks, the table 85F0FC init (85DF00 entry), then 57FDA0 (cdecl)
        if(!p)net.call(0x536d60u,{0x7349ccu,0x7349b8u,0xb0u});
        eax=net.call(0x536d30u,{net.u32(p+4u)});if(eax)return true;
        eax=net.call(0x57f1f0u,{net.u32(p)});if(eax)return true;
        net.p32(L(0),net.u32(0x85df00u+net.u32(p+4u)*0x64u));
        eax=net.call(net.u32(0x85f0fcu+net.u32(p)*0x4cu),{L(0)});if(eax)return true;
        eax=net.call(0x57fda0u,{net.u32(p),p+8u,p+8u,net.u32(L(0)),0,0,p+0x88u});return true;}
    case 0x563830u:net.call(0x564d00u,{4u},ecx);net.p32(ecx,0x609cd4u);net.p32(ecx+0x10u,a(0));net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);   // constructor (+1C = the by-value reference a1); ret 0x10
        net.p32(ecx+0x1cu,a(1));if(a(1))net.p32(a(1)+4u,net.u32(a(1)+4u)+1u);
        net.p32(ecx+0x20u,a(2));net.p32(ecx+0x24u,a(3));
        if(const std::uint32_t r=a(1)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x569860u:{const std::uint32_t r=a(0);   // the +C and (when set) +10 objects' slot 4 each given a copy of the by-value reference a0; a0 released; ret 4
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        eax=net.vcall(net.u32(ecx+0xcu),4u,{r});
        if(net.u32(ecx+0x10u)){if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=net.vcall(net.u32(ecx+0x10u),4u,{r});}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x52c560u:{const std::uint32_t r=a(0);   // a result reference: set -> [+4]'s slot 8 (a copy of +14, 0), +10 = 2; null -> +10 = 0, +4C = 0x6D; a0 released; ret 4
        eax=net.u32(TibBase);   // EAX: fs:[0] (its SEH prologue), the slot's, or a0's destructor's
        if(r){const std::uint32_t h=net.u32(ecx+0x14u);if(h)net.p32(h+4u,net.u32(h+4u)+1u);
            eax=net.vcall_eax(net.u32(ecx+4u),8u,{h,0});net.p32(ecx+0x10u,2u);}
        else{net.p32(ecx+0x10u,0);net.p32(ecx+0x4cu,0x6du);}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall_eax(r,0,{1u});}
        return true;}
    case 0x55ab50u:net.p32(ecx+4u,0);net.p32(ecx,0x607978u);net.p32(ecx+8u,a(0));if(a(0))net.p32(a(0)+4u,net.u32(a(0)+4u)+1u);   // constructor (+8 = the by-value reference a0); ret 4
        net.p32(ecx+0xcu,0);net.call(0x55e430u,{},ecx+0x10u);for(std::uint32_t k=0x50u;k<=0x60u;k+=4)net.p32(ecx+k,0);
        if(const std::uint32_t r=a(0)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;
    case 0x527400u:{N::Frame L(net,0x10);const std::uint32_t st=a(1);bool ok=true;   // a0 != 0: two length-prefixed byte fields (527310) read from the by-value stream a1 into +4 / +C; a1 released; AL; ret 8
        if(a(0)){net.p32(L(0),a(0));
            ok=(net.call(0x527310u,{ecx+4u,L(0)},st)&0xffu)&&(net.call(0x527310u,{ecx+0xcu,L(0)},st)&0xffu);}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x570ba0u:{   // a record read: BYTE +0, 8 bytes +8, dwords +10 / +14 (525B30); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x525b30u,{a(0),a(1),a(2),a(3),ecx,1u});
        for(const auto [at,len]:{std::pair<std::uint32_t,std::uint32_t>{8u,8u},{0x10u,4u},{0x14u,4u}}){
            if(!(eax&0xffu))break;
            eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+at,len});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x566fd0u:{const std::uint32_t o=net.u32(a(0));   // an address's text into a1 (a2 bytes): 525000 for kind 3, else one of the fixed texts 60AD68 / 60AD58 (5274D0); its length (stdcall)
        if(net.u32(o+8u)==3u){eax=net.call(0x525000u,{a(1),a(2)},o+0xcu);return true;}
        const std::uint32_t text=(net.call(0x5274d0u,{},net.u32(o+0x14u))&0xffu)?0x60ad68u:0x60ad58u;
        net.call(0x431ba0u,{a(1),text,a(2)});
        eax=0;while(net.u8(text+eax))++eax;return true;}
    case 0x57c490u:{N::Frame L(net,0x10);const std::uint32_t m=a(1),flag=a(2);   // *a2 = 1 when 57C330(a1, a0, a0) gives back a1 (575D80); -3 for a1 <= 1 or negative (cdecl)
        net.p32(flag,0);
        if(net.u32(m+8u)==1u||(net.i32(m)<=1&&net.u32(net.u32(m+0xcu))<=1u)){eax=0xfffffffdu;return true;}
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t r=net.call(0x57c330u,{m,a(0),a(0),L(0)});
        if(!r){if(!net.call(0x575d80u,{L(0),m}))net.p32(flag,1u);r=0;}
        net.call(0x574790u,{L(0)});eax=r;return true;}
    case 0x5697d0u:{const std::uint32_t r=a(0);   // the +C and (when set) +10 objects' slot 0 given (a copy of the by-value reference a0, a1); a0 released; ret 8
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        eax=net.vcall(net.u32(ecx+0xcu),0,{r,a(1)});
        if(net.u32(ecx+0x10u)){if(r)net.p32(r+4u,net.u32(r+4u)+1u);eax=net.vcall(net.u32(ecx+0x10u),0,{r,a(1)});}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x56f720u:{   // an address read: bytes +4 / +5, words +6 / +8 (525B30); AL; failure clears [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x525b30u,{a(0),a(1),a(2),a(3),ecx+4u,1u});
        for(const auto [at,len]:{std::pair<std::uint32_t,std::uint32_t>{5u,1u},{6u,2u},{8u,2u}}){
            if(!(eax&0xffu))break;
            eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+at,len});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),0);eax&=0xffffff00u;return true;}
    case 0x525d50u:{const std::uint32_t b=a(0);   // a debug-heap header unlinked (0xBDBD asserted, line 0x6A); totals 85DEC0 / 85DEC4 (cdecl)
        if(net.u16(b)!=0xbdbdu)OR2_BD_ASSERT(0x5eb09cu,0x5eb0c0u,0x6au,0x5ea554u,0x5eb118u,0x5eb128u)
        const std::uint32_t prev=net.u32(b+0xcu),next=net.u32(b+0x10u);
        if(prev)net.p32(prev+0x10u,next);else net.p32(0x85debcu,next);
        if(net.u32(b+0x10u))net.p32(net.u32(b+0x10u)+0xcu,net.u32(b+0xcu));
        net.p32(0x85dec0u,net.u32(0x85dec0u)-net.u32(b+4u));
        eax=net.u32(0x85dec4u)-1u;net.p32(0x85dec4u,eax);return true;}
    case 0x568d80u:   // destructor: the +74 / +5C maps emptied and their buckets freed, 56EE00(+38), the base (56EDB0 on +4)
        net.call(0x568940u,{},ecx+0x74u);net.call(0x523200u,{net.u32(ecx+0x84u)});
        net.call(0x5689d0u,{},ecx+0x5cu);net.call(0x523200u,{net.u32(ecx+0x6cu)});
        net.call(0x56ee00u,{},ecx+0x38u);eax=net.call(0x56edb0u,{},ecx?ecx+4u:0u);return true;
    case 0x57a2f0u:{N::Frame L(net,0x10);const std::uint32_t y=a(1);   // 579880(a0, a1, 0, &t): t's sign == a1's -> a2 = t (swap), else a2 = a1 + t (575BE0) (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t r=net.call(0x579880u,{a(0),y,0,L(0)});
        if(!r){if(net.u32(L(8))==net.u32(y+8u)){net.call(0x5749f0u,{L(0),a(2)});r=0;}
            else{r=net.call(0x575be0u,{y,L(0),a(2)});}}
        net.call(0x574790u,{L(0)});eax=r;return true;}
    case 0x52e480u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);   // two bytes a1 / a2 written as 8-bit fields of type 3 (523CD0, 5236E0); a1 asserted to fit (line 0xCF) (cdecl)
        do{if(a(1)!=(a(1)&0xffu))OR2_BD_ASSERT(0x5ec06cu,0x5ec0a0u,0xcfu,0x627e10u,0x6255d5u,0x5ec110u)}while(net.u8(0x85dea4u));
        net.p32(L(0),a(1));net.p32(L(4),a(2));
        net.call(0x523cd0u,{3u},st);net.call(0x5236e0u,{L(0),8u},st);
        net.call(0x523cd0u,{3u},st);eax=net.call(0x5236e0u,{L(4),8u},st);return true;}
    case 0x566e60u:{const std::uint32_t nd=net.u32(a(0)),src=nd+0x14u,dst=a(1);   // an entry's reference (+14) into *a1 and its 8 bytes (+18) into a2: AL = the reference is set (asserted, line 0x42); ret 0xC
        if(src!=dst){const std::uint32_t r=net.u32(dst);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(dst))net.vcall(net.u32(dst),0,{1u});}
            net.p32(dst,net.u32(src));if(net.u32(src))net.p32(net.u32(src)+4u,net.u32(net.u32(src)+4u)+1u);}
        net.p32(a(2),net.u32(net.u32(a(0))+0x18u));net.p32(a(2)+4u,net.u32(net.u32(a(0))+0x1cu));
        if(net.u32(dst)){eax=1u;return true;}
        OR2_BD_ASSERT(0x60ac5cu,0x60ac70u,0x42u,0x5ea554u,0x60ad18u,0x60ad2cu)
        eax&=0xffffff00u;return true;}
    case 0x56db00u:{const std::uint32_t s=a(0);   // copy assignment: the bdReference +0 (when not itself), then +4..+3C (+2C skipped); ret 4
        if(s!=ecx){const std::uint32_t r=net.u32(ecx);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx))net.vcall(net.u32(ecx),0,{1u});}
            net.p32(ecx,net.u32(s));if(net.u32(s))net.p32(net.u32(s)+4u,net.u32(net.u32(s)+4u)+1u);}
        for(std::uint32_t k=4u;k<0x2cu;k+=4)net.p32(ecx+k,net.u32(s+k));
        for(std::uint32_t k=0x30u;k<0x40u;k+=4)net.p32(ecx+k,net.u32(s+k));
        eax=ecx;return true;}
    case 0x560170u:   // a session reset: the +94 list emptied, 562D60(+80), 563480(+6C), timers +A0 / +B0, flags, a fresh id +C4 (525A30)
        net.p32(ecx+0x68u,0);net.p32(ecx+0x64u,0);
        while(net.u32(ecx+0x9cu))net.call(0x55f320u,{},ecx+0x94u);
        net.call(0x562d60u,{},ecx+0x80u);net.call(0x563480u,{},ecx+0x6cu);
        net.call(0x565af0u,{},ecx+0xa0u);net.call(0x565af0u,{},ecx+0xb0u);
        net.p8(ecx+0xe0u,0);net.p8(ecx+0xf8u,0);net.p8(ecx+0x110u,0);
        eax=net.call(0x525a30u,{},net.call(0x5242d0u));
        net.p32(ecx+0xc8u,0);net.p32(ecx+0x12cu,0);net.p32(ecx+0x130u,0);net.p32(ecx+0xc4u,eax);return true;
    case 0x57f150u:{N::Frame L(net,0x160);   // SHA-224 self test over the vectors 616A98 (text, digest): 0, or 5 on a mismatch (cdecl)
        for(std::uint32_t v=0x616a98u;v<0x616ad8u;v+=0x20u){
            net.call(0x57f080u,{L(0x48)});
            const std::uint32_t s=net.u32(v);std::uint32_t len=0;while(net.u8(s+len))++len;
            net.call(0x57ed10u,{L(0x48),s,len});
            net.call(0x57ee30u,{L(0x48),L(0x28)});
            for(std::uint32_t k=0;k<0x1cu;k+=4){net.p32(L(0xc)+k,net.u32(L(0x28)+k));}
            for(std::uint32_t k=0;k<0x1cu;k+=4)if(net.u32(L(0xc)+k)!=net.u32(v+4u+k)){eax=5u;return true;}}
        eax=0;return true;}
    case 0x5769a0u:{const std::uint32_t b=a(0);std::uint32_t v=a(1);   // a bignum set to the 32-bit a1 (eight 4-bit shifts by 576320), trimmed (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        for(int i=0;i<8;++i){
            eax=net.call(0x576320u,{b,4u,b});if(eax)return true;
            net.p32(net.u32(b+0xcu),net.u32(net.u32(b+0xcu))|(v>>28));v<<=4;net.p32(b,net.u32(b)+1u);}
        while(net.i32(b)>0&&!net.u32(net.u32(b+0xcu)+net.u32(b)*4u-4u))net.p32(b,net.u32(b)-1u);
        if(!net.u32(b))net.p32(b+8u,0);
        eax=0;return true;}
    case 0x572410u:{const std::uint32_t p=a(0),len=a(1),ctx=a(2);   // 64 output bytes (572360) when *a1 >= 0x40: 0 and *a1 = 0x40; 6 too small, 9 short (cdecl)
        if(!p)net.call(0x536d60u,{0x734a58u,0x734a44u,0xf9u});
        if(!len)net.call(0x536d60u,{0x734a78u,0x734a64u,0xfau});
        if(!ctx)net.call(0x536d60u,{0x734a9cu,0x734a88u,0xfbu});
        if(net.u32(len)<0x40u){eax=6u;return true;}
        if(net.call(0x572360u,{p,0x40u,ctx})!=0x40u){eax=9u;return true;}
        net.p32(len,0x40u);eax=0;return true;}
    case 0x562c20u:{N::Frame L(net,0x10);const std::uint32_t r=a(0);   // the +4 cursor moved (566450 by 562E00's id, 0x10); a hit fetches the entry (562AC0 into the parameter slot); a0 released; AL = 1; ret 4
        net.p32(L(4),r);
        const std::uint32_t id=net.call(0x562e00u,{},r)&0xffffu;
        net.call(0x566450u,{ecx+4u,id,0x10u},L(0));
        if(net.call(0x5663f0u,{ecx+4u},L(0))&0xffu){net.call(0x562ac0u,{net.u32(ecx+0xcu),L(4)},ecx+8u);net.p32(ecx+4u,net.u32(L(0)));}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=1u;return true;}
    case 0x52f870u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);bool ok=false;   // 52F780(a copy of the stream a0), then a length-prefixed field (527310) into +C0; a0 released; AL; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52f780u,{st},ecx)&0xffu)ok=(net.call(0x527310u,{ecx+0xc0u,L(0)},st)&0xffu)!=0;
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x5284a0u:{const std::uint32_t st=a(0);bool ok=false;   // 52F0A0(a copy of the stream a0), then 4323A0 into +28 and 52B9F0(+30, 0x40); a0 released; AL; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52f0a0u,{st},ecx)&0xffu)
            ok=(net.call(0x4323a0u,{ecx+0x28u},st)&0xffu)&&(net.call(0x52b9f0u,{ecx+0x30u,0x40u},st)&0xffu);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52e170u:{N::Frame L(net,0x10);   // a0 (a1 bytes) cleared, then [this] written at its start (525AD0, asserted, line 0x101); ret 8
        for(std::uint32_t k=0;k<a(1);++k)net.p8(a(0)+k,0);
        net.p32(L(0),0);net.p32(L(4),net.u32(ecx));
        const bool ok=(net.call(0x525ad0u,{a(0),a(1),0,L(0),L(4),4u})&0xffu)!=0;
        do{if(!ok)OR2_BD_ASSERT(0x5ebc8cu,0x5ebfb0u,0x101u,0x627e10u,0x6255d5u,0x5eab1cu)}while(net.u8(0x85dea4u));
        eax=(eax&0xffffff00u)|net.u8(0x85dea4u);return true;}
    case 0x5269b0u:   // +10 = a0; the +24 helper created once (bdAlloc 8, 52ABA0([+4])); ret 4
        if(!net.u32(ecx+0x24u)){const std::uint32_t p=net.call(0x5231d0u,{8u});
            net.p32(ecx+0x24u,p?net.call(0x52aba0u,{net.u32(ecx+4u)},p):0u);}
        net.p32(ecx+0x10u,a(0));eax=net.u32(ecx+0x24u);return true;
    case 0x5654f0u:{N::Frame L(net,0x10);const std::uint32_t r0=a(0);   // 5347F0(&+4, &addr, &port, a1, a2): >= 0 or -5 -> a0 = that address (524D20 / 524EE0); the result; ret 0xC
        net.p32(L(8),a(2));
        net.call(0x534a20u,{},L(0));
        const std::uint32_t r=net.call(0x5347f0u,{ecx+4u,L(0),L(4),a(1),a(2)});
        if(std::int32_t(r)>=0||r==0xfffffffbu){
            const std::uint32_t p=net.call(0x524d20u,{L(0)},L(8));
            net.call(0x524ee0u,{p,net.u32(L(4))},r0);
            net.call(0x524cf0u,{},L(8));}
        eax=r;return true;}
    // singletons created on first use (bdAlloc + constructor), their destructor registered once (438C60's list, grown by 567C10)
    case 0x5242d0u:case 0x52a240u:case 0x55dc10u:{
        const std::uint32_t g=pc==0x5242d0u?0x85deb8u:pc==0x52a240u?0x85deccu:0x85eba8u;
        const std::uint32_t size=pc==0x5242d0u?1u:pc==0x52a240u?0x20u:0x1cu;
        const std::uint32_t ctor=pc==0x5242d0u?0x570ac0u:pc==0x52a240u?0x52eff0u:0x567540u;
        const std::uint32_t fn=pc==0x5242d0u?0x5241d0u:pc==0x52a240u?0x528150u:0x55dbe0u;
        if(!net.u32(g)){const std::uint32_t p=net.call(0x5231d0u,{size});
            net.p32(g,p?net.call(ctor,{},p):0u);
            const std::uint32_t o=net.call(0x438c60u);
            if(!net.u8(o+0x10u)){const std::uint32_t list=o+4u;
                if(net.u32(list+8u)==net.u32(o+8u))net.call(0x567c10u,{1u},list);
                net.p32(net.u32(list)+net.u32(list+8u)*4u,fn);net.p32(list+8u,net.u32(list+8u)+1u);}}
        eax=net.u32(g);return true;}
    case 0x5340c0u:{   // every a0 removed from the dword array (memmove 580340), the block halved when a quarter full (523210); ret 4
        for(std::uint32_t i=0;i<net.u32(ecx+8u);){
            if(net.u32(net.u32(ecx)+i*4u)!=a(0)){++i;continue;}
            const std::uint32_t n=net.u32(ecx+8u),at=net.u32(ecx)+i*4u;
            net.call(0x580340u,{at,at+4u,(n-(i+1u))*4u});
            net.p32(ecx+8u,n-1u);
            const std::uint32_t cap=net.u32(ecx+4u);
            if(cap>(n-1u)*4u){const std::uint32_t nc=cap-(cap>>1);net.p32(ecx+4u,nc);net.p32(ecx,net.call(0x523210u,{net.u32(ecx),nc*4u}));}}
        eax=net.u32(ecx+8u);return true;}
    case 0x55e510u:   // state +C0 must be 7 (else asserted, line 0x4CF, AL = 0): logged (line 0x4C9), the +100 timer stopped, slot 0x1C; AL = 1; ret 4
        if(net.u32(ecx+0xc0u)!=7u){OR2_BD_ASSERT(0x6087e8u,0x608890u,0x4cfu,0x5ea6b8u,0x607f64u,0x6088f0u) eax=0;return true;}
        OR2_BD_ASSERT(0x6087e8u,0x608890u,0x4c9u,0x5ea764u,0x607f64u,0x608868u)
        net.call(0x565b20u,{},ecx+0x100u);net.vcall(ecx,0x1cu);eax=1u;return true;
    case 0x5708a0u:{   // a task record written: 56F660's header, the +C member (its slot 0), 0x19 bytes +34, 8 bytes +4D, 0x8C bytes +55; AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x56f660u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu)eax=net.vcall(ecx+0xcu,0,{a(0),a(1),net.u32(a(3)),a(3)});
        for(const auto [at,len]:{std::pair<std::uint32_t,std::uint32_t>{0x34u,0x19u},{0x4du,8u},{0x55u,0x8cu}}){
            if(!(eax&0xffu))break;
            eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),ecx+at,len});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    // a0 (a1 bytes) cleared, then the 8 bytes [this] written at its start (525AD0, asserted, lines 0x6B / 0x99 / 0xEE / 0x13F); ret 8
    case 0x52ddf0u:case 0x52df70u:case 0x52e0d0u:case 0x52e210u:{N::Frame L(net,0x10);
        const std::uint32_t line=pc==0x52ddf0u?0x6bu:pc==0x52df70u?0x99u:pc==0x52e0d0u?0xeeu:0x13fu;
        const std::uint32_t expr=pc==0x52ddf0u?0x5ebdd0u:pc==0x52df70u?0x5ebe90u:pc==0x52e0d0u?0x5ebf50u:0x5ec010u;
        for(std::uint32_t k=0;k<a(1);++k)net.p8(a(0)+k,0);
        net.p32(L(0),0);net.p32(L(4),net.u32(ecx));net.p32(L(8),net.u32(ecx+4u));
        const bool ok=(net.call(0x525ad0u,{a(0),a(1),0,L(0),L(4),8u})&0xffu)!=0;
        do{if(!ok)OR2_BD_ASSERT(0x5ebc8cu,expr,line,0x627e10u,0x6255d5u,0x5eab1cu)}while(net.u8(0x85dea4u));
        eax=(eax&0xffffff00u)|net.u8(0x85dea4u);return true;}
    case 0x5655e0u:{N::Frame L(net,0x10);   // a temporary address (524DA0, 524EC0 with a0) handed to 5345C0(&+4, its two 570AC0 steps, its 524F30 value); ret 4
        const std::uint32_t t=net.call(0x524da0u,{L(0)});
        net.call(0x524ec0u,{t,a(0)},L(4));
        net.call(0x524cf0u,{},L(0));
        const std::uint32_t v=net.call(0x524f30u,{},L(4));
        const std::uint32_t w=net.call(0x570ac0u,{},net.call(0x570ac0u,{},L(4)));
        const std::uint32_t r=net.call(0x5345c0u,{ecx+4u,w,v});
        net.call(0x524cf0u,{},L(4));eax=r;return true;}
    case 0x570940u:{   // a task record read: 56F720's header, the +C member (its slot 4), 0x19 bytes +34, 8 bytes +4D, 0x8C bytes +55; AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x56f720u,{a(0),a(1),a(2),a(3)},ecx);
        if(eax&0xffu)eax=net.vcall(ecx+0xcu,4u,{a(0),a(1),net.u32(a(3)),a(3)});
        for(const auto [at,len]:{std::pair<std::uint32_t,std::uint32_t>{0x34u,0x19u},{0x4du,8u},{0x55u,0x8cu}}){
            if(!(eax&0xffu))break;
            eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+at,len});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x52aef0u:{N::Frame L(net,0x40);   // a one-byte request (type 3 field a0 in a stream 523A50) sent through [+4]'s 52E620(&task, 9, 5, &stream): [this] = its result; the task; ret 4
        net.p32(L(0),0);net.p32(L(0x30),a(0));
        net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.call(0x5236e0u,{L(0x30),8u},L(4));
        net.p32(ecx,net.call(0x52e620u,{L(0),9u,5u,L(4)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x55e470u:{const std::uint32_t st=net.u32(ecx+0xc0u);   // the public state of +C0 (0 -> 4, 1 / 2 -> 1, 3 -> 2, 4..7 -> 3); else asserted (line 0x115), 4
        if(st<=7u){static constexpr std::uint32_t Map[8]{4u,1u,1u,2u,3u,3u,3u,3u};eax=Map[st];return true;}
        OR2_BD_ASSERT(0x6087e8u,0x608808u,0x115u,0x5ea6b8u,0x607f64u,0x608858u)
        eax=4u;return true;}
    case 0x562cc0u:{   // the +8 list's front reference popped (562A10 / 562BB0) into *a0 (null when empty); ret 4
        std::uint32_t r=0;
        if(net.u32(ecx+0x10u)){const std::uint32_t p=net.call(0x562a10u,{},ecx+8u);
            r=net.u32(p);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.call(0x562bb0u,{},ecx+8u);}
        net.p32(a(0),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=a(0);return true;}
    case 0x574d60u:{const std::uint32_t x=a(0),y=a(1);   // bignum a1 = a0 * 2 (28-bit words; 574A80 grows it) (cdecl)
        if(net.i32(y+4u)<net.i32(x)+1){eax=net.call(0x574a80u,{y,net.u32(x)+1u});if(eax)return true;}
        const std::int32_t old=net.i32(y),n=net.i32(x);net.p32(y,std::uint32_t(n));
        std::uint32_t carry=0;
        for(std::int32_t i=0;i<n;++i){const std::uint32_t w=net.u32(net.u32(x+0xcu)+std::uint32_t(i)*4u);
            net.p32(net.u32(y+0xcu)+std::uint32_t(i)*4u,((w*2u)|carry)&0xfffffffu);carry=w>>27;}
        if(n>0&&carry){net.p32(net.u32(y+0xcu)+std::uint32_t(n)*4u,1u);net.p32(y,net.u32(y)+1u);}
        for(std::int32_t i=net.i32(y);i<old;++i)net.p32(net.u32(y+0xcu)+std::uint32_t(i)*4u,0);
        net.p32(y+8u,net.u32(x+8u));eax=0;return true;}
    case 0x5345c0u:{N::Frame L(net,0x10);const std::uint32_t s=a(0);   // socket *a0 bound to address *a1, port a2 (htons, bind); a failure closes it: 1 / -1, -10 without a socket (cdecl)
        if(net.u32(s)==0xffffffffu){eax=0xfffffff6u;return true;}
        for(std::uint32_t k=0;k<0x10u;k+=4)net.p32(L(0)+k,0);
        net.p16(L(0),2u);net.p32(L(4),net.u32(a(1)));
        net.p16(L(2),net.ws(5u,{a(2)}));
        if(net.ws(6u,{net.u32(s),L(0),0x10u})==0xffffffffu){net.ws(8u,{net.u32(s)});eax=0xffffffffu;return true;}
        eax=1u;return true;}
    case 0x55c8b0u:net.p32(ecx,0x60822cu);   // destructor: the bdReferences +10 and +C released, the base (525140)
        for(const std::uint32_t f:{ecx+0x10u,ecx+0xcu})
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);
                if(!net.u32(r+4u)){if(net.u32(f))net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}
        eax=net.call(0x525140u,{},ecx);return true;
    // destructors: vtable 609CD4 / 609DA8, the references +1C, +18 / +18, +14 released, the base 564C80
    case 0x5638c0u:case 0x563f70u:
        net.p32(ecx,pc==0x5638c0u?0x609cd4u:0x609da8u);
        for(const std::uint32_t f:{ecx+(pc==0x5638c0u?0x1cu:0x18u),ecx+(pc==0x5638c0u?0x18u:0x14u)})
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);
                if(!net.u32(r+4u)){if(net.u32(f))net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}
        eax=net.call(0x564c80u,{},ecx);return true;
    case 0x5767c0u:{N::Frame L(net,0x10);const std::uint32_t b=a(0);   // *a1 = the low word of 2^bits(a0) - a0 (575B70, 5753E0) through a temporary bignum (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t bits=0;const std::int32_t n=net.i32(b);
        if(n){std::uint32_t top=net.u32(net.u32(b+0xcu)+std::uint32_t(n)*4u-4u);bits=std::uint32_t(n)*0x1cu-0x1cu;while(top){top>>=1;++bits;}}
        std::uint32_t e=net.call(0x575b70u,{L(0),bits});
        if(!e)e=net.call(0x5753e0u,{L(0),b,L(0)});
        if(e){net.call(0x574790u,{L(0)});eax=e;return true;}
        net.p32(a(1),net.u32(net.u32(L(0xc))));
        net.call(0x574790u,{L(0)});eax=0;return true;}
    // every listener of the +50 array told (slot 4 when a0, else slot 8) with a reference to this; ret 4
    case 0x55b620u:case 0x55ee30u:
        for(std::uint32_t i=0;i<net.u32(ecx+0x58u);++i){
            net.p32(ecx+4u,net.u32(ecx+4u)+1u);
            const std::uint32_t e=net.call(0x55aed0u,{i},ecx+0x50u);
            eax=net.vcall(net.u32(e),(a(0)&0xffu)?4u:8u,{ecx});}
        return true;
    case 0x5265c0u:   // the +2C object must be in state 2 (asserted, line 0xB6); the +C helper created once (bdAlloc 0x14, 52A2E0([+4]))
        if(!net.u32(ecx+0x2cu)||net.vcall(net.u32(ecx+0x2cu),0x10u)!=2u)OR2_BD_ASSERT(0x5eb244u,0x5eb2d0u,0xb6u,0x5ea6b8u,0x5eb2acu,0x5eb2bcu)
        if(!net.u32(ecx+0xcu)){const std::uint32_t p=net.call(0x5231d0u,{0x14u});
            net.p32(ecx+0xcu,p?net.call(0x52a2e0u,{net.u32(ecx+4u)},p):0u);}
        eax=net.u32(ecx+0xcu);return true;
    case 0x534290u:   // constructor (vtable 5ECE90): timers, four addresses +24..+30, the +1C worker thread (bdAlloc 0x18, 565C10(this, 0, 0))
        net.call(0x565b90u,{},ecx);net.p32(ecx,0x5ece90u);net.call(0x565b80u,{},ecx+8u);net.p32(ecx+0x20u,0);
        for(std::uint32_t k=0x24u;k<0x34u;k+=4)net.call(0x534a20u,{},ecx+k);
        net.p32(ecx+0x34u,0);net.call(0x565b20u,{},ecx+8u);
        {const std::uint32_t p=net.call(0x5231d0u,{0x18u});net.p32(ecx+0x1cu,p?net.call(0x565c10u,{ecx,0,0},p):0u);}
        eax=ecx;return true;
    case 0x567330u:{const std::uint32_t key=a(0);   // the map entry whose object hashes (524370) like **a0 removed (55CAB0, freed, --count): AL; ret 4
        const std::uint32_t slot=net.u32(ecx+0x10u)+(net.call(0x524370u,{},net.u32(key))&(net.u32(ecx+4u)-1u))*4u;
        std::uint32_t prev=0;
        for(std::uint32_t nd=net.u32(slot);nd;prev=nd,nd=net.u32(nd+8u)){
            const std::uint32_t v=net.call(0x524370u,{},net.u32(nd+4u));
            if(net.call(0x524370u,{},net.u32(key))!=v)continue;
            if(prev)net.p32(prev+8u,net.u32(nd+8u));else net.p32(slot,net.u32(nd+8u));
            net.call(0x55cab0u,{},nd);net.call(0x523200u,{nd});
            eax=net.u32(ecx)-1u;net.p32(ecx,eax);eax=(eax&0xffffff00u)|1u;return true;}
        eax=0;return true;}
    case 0x576270u:{const std::uint32_t s=a(0),d=a(2);const std::int32_t bits=std::int32_t(a(1));   // a2 = a0 truncated to its low a1 bits (575DC0 copy, trailing words cleared, 574760) (cdecl)
        if(bits<=0){net.call(0x575070u,{d});eax=0;return true;}
        if(bits>=net.i32(s)*0x1c){eax=net.call(0x575dc0u,{s,d});return true;}
        eax=net.call(0x575dc0u,{s,d});if(eax)return true;
        const std::int32_t q=bits/0x1c;
        for(std::int32_t i=q+((bits%0x1c)?1:0);i<net.i32(d);++i)net.p32(net.u32(d+0xcu)+std::uint32_t(i)*4u,0);
        const std::uint32_t at=net.u32(d+0xcu)+std::uint32_t(q)*4u;
        net.p32(at,net.u32(at)&((1u<<(std::uint32_t(bits)%0x1cu))-1u));
        net.call(0x574760u,{d});eax=0;return true;}
    case 0x56dba0u:{const std::uint32_t s=a(0);   // copy constructor: the bdReference +0, +4..+1C, the address +20 (524EA0), +28, +30..+3C; ret 4
        net.p32(ecx,net.u32(s));if(net.u32(s))net.p32(net.u32(s)+4u,net.u32(net.u32(s)+4u)+1u);
        for(std::uint32_t k=4u;k<0x20u;k+=4)net.p32(ecx+k,net.u32(s+k));
        net.call(0x524ea0u,{s+0x20u},ecx+0x20u);
        net.p32(ecx+0x28u,net.u32(s+0x28u));for(std::uint32_t k=0x30u;k<0x40u;k+=4)net.p32(ecx+k,net.u32(s+k));
        eax=ecx;return true;}
    case 0x52d8f0u:{N::Frame L(net,0x10);   // the +4 source's slot 0xC result (a reference): 52CE50(a copy) into +4C, +10 = 0; returns the previous +10
        net.p32(L(0),0);
        if(const std::uint32_t src=net.u32(ecx+4u))
            if(net.vcall(src,0xcu,{L(0)})&0xffu){const std::uint32_t r=net.u32(L(0));if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                net.p32(ecx+0x4cu,net.call(0x52ce50u,{r},ecx));net.p32(ecx+0x10u,0);}
        const std::uint32_t res=net.u32(ecx+0x10u);
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=res;return true;}
    case 0x5618a0u:   // a connection: sockets, the 0x80 send slots (12 bytes; 5617D0 / 55E5D0), the budget (1500 / 0xA60), +8 = 0.3f, BYTE +C = 3, the +624 timer
        net.call(0x566230u,{0xffffffffu},ecx);net.call(0x566230u,{0},ecx+4u);
        net.call(0x5816bdu,{ecx+0x10u,0xcu,0x80u,0x5617d0u,0x55e5d0u});
        net.p32(ecx+0x614u,0);net.p32(ecx+0x618u,0);net.p32(ecx+0x610u,0x5dcu);net.p32(ecx+0x61cu,0x5dcu);net.p32(ecx+0x620u,0xa60u);
        net.call(0x5664b0u,{},ecx+0x624u);net.p32(ecx+8u,0x3e99999au);net.p8(ecx+0xcu,3u);net.call(0x566480u,{},ecx+0x624u);
        eax=ecx;return true;
    case 0x565230u:{N::Frame L(net,0x10);   // a1's value through the 525C30 helper: 525BA0(&a0, 4, a1, &len = 0x18) asserted (line 0x1A), the helper destroyed (525B90) (cdecl)
        net.call(0x525c30u,{},L(0));net.p32(L(8),a(0));net.p32(L(4),0x18u);
        do{if(!(net.call(0x525ba0u,{L(8),4u,a(1),L(4)},L(0))&0xffu))OR2_BD_ASSERT(0x60a280u,0x60a2a0u,0x1au,0x627e10u,0x6255d5u,0x5ebcf4u)}while(net.u8(0x85dea4u));
        eax=net.call(0x525b90u,{},L(0));return true;}
    case 0x56dfd0u:{const std::uint32_t s=a(0);   // assignment of an array of 0x40-byte items: reallocated when the count exceeds the capacity, else copied and shrunk (56DE50(0)); ret 4
        if(s==ecx){eax=ecx;return true;}
        const std::uint32_t n=net.u32(s+8u);
        if(n>net.u32(ecx+4u)){
            net.call(0x523200u,{net.u32(ecx)});net.p32(ecx,0);net.p32(ecx+8u,0);net.p32(ecx+4u,0);
            const std::uint32_t p=net.call(0x5231d0u,{net.u32(s+4u)<<6});
            net.movs(p,net.u32(s),n<<6);
            net.p32(ecx,p);net.p32(ecx+8u,n);eax=net.u32(s+4u);net.p32(ecx+4u,eax);return true;}
        net.movs(net.u32(ecx),net.u32(s),n<<6);
        net.p32(ecx+8u,n);eax=net.call(0x56de50u,{0},ecx);return true;}
    case 0x563e20u:{const std::uint32_t buf=a(0),len=a(1);   // a packet: 564D40's header, BYTE +10, then the +18 blob (WORD length +8, bytes +C) or the +14 object's payload (slot 4) after a WORD length; the size; ret 8
        eax=0;if(!net.u32(ecx+0x14u)&&!net.u32(ecx+0x18u))return true;
        std::uint32_t w=net.call(0x564d40u,{buf,len},ecx);
        net.p8(buf+w,net.u8(ecx+0x10u));++w;
        if(const std::uint32_t blob=net.u32(ecx+0x18u)){const std::uint32_t n=net.u16(blob+8u);
            net.p16(buf+w,n);
            const std::uint32_t src=net.u32(net.u32(ecx+0x18u)+0xcu);   // +18 read again after the length is written (as the original)
            net.movs(buf+w+2u,src,n);
            eax=w+2u+n;return true;}
        const std::uint32_t r=net.vcall(net.u32(ecx+0x14u),4u,{buf+w+2u,len-(w+2u)});
        net.p16(buf+w,r&0xffffu);eax=w+2u+(r&0xffffu);return true;}
    case 0x578be0u:{const std::uint32_t m=a(0),r=a(1);   // a1 = 2^(28 * words(a0)) mod a0, by doublings and subtractions (575B70 / 576950, 574D60, 574870, 5753E0) (cdecl)
        const std::int32_t n=net.i32(m);std::int32_t bits=0;
        if(n){std::uint32_t top=net.u32(net.u32(m+0xcu)+std::uint32_t(n)*4u-4u);bits=n*0x1c-0x1c;while(top){top>>=1;++bits;}}
        std::int32_t i=bits%0x1c;
        if(n>1){eax=net.call(0x575b70u,{r,std::uint32_t(n*0x1c+i-0x1d)});if(eax)return true;}
        else{net.call(0x576950u,{r,1u});i=1;}
        for(--i;i<0x1c;++i){
            eax=net.call(0x574d60u,{r,r});if(eax)return true;
            if(net.call(0x574870u,{r,m})!=0xffffffffu){eax=net.call(0x5753e0u,{r,m,r});if(eax)return true;}}
        eax=0;return true;}
    case 0x52e2d0u:{N::Frame L(net,0x40);   // a request: type 3 byte a0 plus a1's payload (slot 4) in a stream, sent through [+4]'s 52E620(&task, 8, 1, &stream): [this] = its result; the task; ret 8
        net.p32(L(0),0);net.p32(L(0x30),a(0));
        net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.call(0x5236e0u,{L(0x30),8u},L(4));
        net.vcall(a(1),4u,{L(4)});
        net.p32(ecx,net.call(0x52e620u,{L(0),8u,1u,L(4)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x52edf0u:{N::Frame L(net,0x10);const std::uint32_t map=ecx+4u;   // destructor (vtable 5EC28C): every object of the +4 map deleted (slot 0), the map emptied and its buckets freed
        net.p32(ecx,0x5ec28cu);
        std::uint32_t it=0;
        if(net.u32(map)){std::uint32_t i=0;while(i<net.u32(map+4u)&&!net.u32(net.u32(map+0x10u)+i*4u))++i;it=net.u32(net.u32(map+0x10u)+i*4u);}
        net.p32(L(0),it);
        while(const std::uint32_t nd=net.u32(L(0))){
            if(const std::uint32_t o=net.u32(nd))net.vcall(o,0,{1u});
            net.call(0x52ebc0u,{L(0)},map);}
        net.call(0x52eab0u,{},map);eax=net.call(0x523200u,{net.u32(map+0x10u)});return true;}
    case 0x55b570u:   // destructor (vtable 607EC8): the +70 member stopped (slot 0x1C), the +68 / +64 buffers freed, 565D40(+70), the base 55A9D0
        net.p32(ecx,0x607ec8u);net.vcall(ecx+0x70u,0x1cu);
        for(const std::uint32_t f:{0x68u,0x64u})
            if(const std::uint32_t b=net.u32(ecx+f)){if(net.u8(b+0x18u))net.call(0x523200u,{net.u32(b+8u)});net.call(0x523200u,{b});}
        net.call(0x565d40u,{},ecx+0x70u);eax=net.call(0x55a9d0u,{},ecx);return true;
    case 0x569470u:{const std::uint32_t s=a(0);   // copy assignment: +0, the references +4 / +8, +C..+1C, +20..+2C; ret 4
        net.p32(ecx,net.u32(s));
        for(const std::uint32_t k:{4u,8u}){const std::uint32_t d=ecx+k,r=net.u32(d);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(d))net.vcall(net.u32(d),0,{1u});}
            net.p32(d,net.u32(s+k));if(net.u32(s+k))net.p32(net.u32(s+k)+4u,net.u32(net.u32(s+k)+4u)+1u);}
        for(std::uint32_t k=0xcu;k<0x1cu;k+=4)net.p32(ecx+k,net.u32(s+k));
        net.p8(ecx+0x1cu,net.u8(s+0x1cu));
        for(std::uint32_t k=0x20u;k<0x30u;k+=4)net.p32(ecx+k,net.u32(s+k));
        eax=ecx;return true;}
    case 0x55d010u:{const std::uint32_t key=net.u32(net.u32(a(0))+0x20u);   // map insert (*a1, *a0) keyed by (*a0)+20 unless present (AL = 0); grown (55D0C0) past the load +C; ret 8
        std::uint32_t idx=(net.u32(ecx+4u)-1u)&key;
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+8u))
            if(net.u32(net.u32(nd+4u)+0x20u)==key){eax=0;return true;}
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x55d0c0u,{net.u32(ecx+4u)*2u},ecx);idx=(net.u32(ecx+4u)-1u)&key;}
        net.p32(ecx,net.u32(ecx)+1u);
        const std::uint32_t nd=net.call(0x5231d0u,{0xcu});
        const std::uint32_t slot=net.u32(ecx+0x10u)+idx*4u;
        if(!nd){net.p32(slot,0);eax=1u;return true;}
        const std::uint32_t v=net.u32(a(1)),k=net.u32(a(0)),head=net.u32(slot);
        net.p32(nd,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);
        net.p32(nd+4u,k);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
        net.p32(nd+8u,head);net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=1u;return true;}
    case 0x523a50u:{N::Frame L(net,0x10);   // a bit stream of a0 bits (bdAlloc), BYTE +21 = a1 (typed); a first marker bit (0xFF / 0) written; ret 8
        net.p32(ecx+4u,0);net.p32(ecx,0x5ea4e4u);
        const std::uint32_t bytes=(a(0)>>3)+((a(0)&7u)?1u:0u);
        net.p32(ecx+8u,net.call(0x5231d0u,{bytes}));net.p32(ecx+0xcu,bytes);net.p32(ecx+0x10u,0);
        net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);net.p32(ecx+0x1cu,0);net.p8(ecx+0x20u,0);net.p8(ecx+0x21u,a(1));
        net.p32(L(0),(a(1)&0xffu)?0xffu:0u);
        net.call(0x5236e0u,{L(0),1u},ecx);net.p32(ecx+0x1cu,1u);eax=ecx;return true;}
    case 0x57a180u:{N::Frame L(net,0x10);const std::uint32_t b=a(0);   // a bignum printed in radix a1 to the stream a2 (578F50 size, 579670 text, fputc 5833D4): 0, -2, -3 or its error (cdecl)
        eax=net.call(0x578f50u,{b,a(1),L(0)});if(eax)return true;
        const std::int32_t n=net.i32(L(0));
        const std::uint32_t buf=net.call(0x580253u,{std::uint32_t(n)});
        if(!buf){eax=0xfffffffeu;return true;}
        if(const std::uint32_t e=net.call(0x579670u,{b,buf,a(1)})){net.call(0x580bc2u,{buf});eax=e;return true;}
        for(std::int32_t i=0;i<n;++i)
            if(net.call(0x5833d4u,{std::uint32_t(std::int32_t(std::int8_t(net.u8(buf+std::uint32_t(i))))),a(2)})==0xffffffffu){net.call(0x580bc2u,{buf});eax=0xfffffffdu;return true;}
        net.call(0x580bc2u,{buf});eax=0;return true;}
    case 0x52e7f0u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);bool ok=false;   // two typed bytes (523580 type 3, 523300) from the by-value stream a0: the first into *a1 (dword), the second into BYTE *a2; a0 released; AL (cdecl)
        net.p32(L(0),ecx);   // the read byte's slot starts as the caller's ECX (its high byte), as the original
        bool first=false;
        if(net.call(0x523580u,{3u},st)&0xffu)first=(net.call(0x523300u,{L(3),8u},st)&0xffu)!=0;
        net.p32(a(1),net.u8(L(3)));net.p8(a(2),0);
        if(first&&(net.call(0x523580u,{3u},st)&0xffu))ok=(net.call(0x523300u,{a(2),8u},st)&0xffu)!=0;
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x5356c0u:{N::Frame L(net,0x560);   // a packet built (535E50 header, 535E60 into 0x530 bytes, asserted line 0x2B) and sent ([+8] slot 0x10 on &+C): 1 when all bytes went (the +20 timer restarted)
        net.call(0x565af0u,{},ecx+0x20u);
        net.call(0x535e50u,{},L(4));
        do{if(!(net.call(0x535e60u,{L(0x18),0x530u,0,L(0)},L(4))&0xffu))OR2_BD_ASSERT(0x5ed2b4u,0x5ed2d4u,0x2bu,0x627e10u,0x6255d5u,0x5ed310u)}while(net.u8(0x85dea4u));
        const std::uint32_t pos=net.u32(L(0));
        eax=net.vcall(net.u32(ecx+8u),0x10u,{ecx+0xcu,L(0x18),pos})==pos?1u:0u;return true;}
    case 0x523580u:{N::Frame L(net,0x70);   // a typed stream's type tag (523840, 5 bits) must be a0: AL; a mismatch logs both type names (523410, line 0x1FC); ret 4
        eax=1u;if(net.u8(ecx+0x21u)!=1u)return true;
        net.p32(L(0),0);net.p32(L(4),0);
        eax=net.call(0x523840u,{L(0),0,0x1fu,0},ecx);if(!(eax&0xffu))return true;
        const std::uint32_t t=net.u32(L(0));
        if(t==a(0)){eax=1u;return true;}
        net.call(0x523410u,{a(0),L(0x3c),0x28u});net.call(0x523410u,{t,L(0x14),0x28u});
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ea4e8u,0x5ea508u,0x1fcu,0x5ea554u},M(0)),0x5ea55cu,0x5ea570u,L(0x3c),L(0x14)});}
        eax=0;return true;}
    case 0x5307e0u:{const std::uint32_t root=net.u32(ecx),sent=ecx+4u;   // a tree map destroyed: the root's subtrees (5302E0), its reference and node freed; the sentinel's reference released
        if(root!=sent){
            net.call(0x5302e0u,{net.u32(root+4u)},ecx);net.call(0x5302e0u,{net.u32(root+8u)},ecx);
            if(const std::uint32_t r=net.u32(root)){net.p32(r+4u,net.u32(r+4u)-1u);
                if(!net.u32(r+4u)){if(net.u32(root))net.vcall(net.u32(root),0,{1u});net.p32(root,0);}}
            net.call(0x523200u,{root});net.p32(ecx+0x14u,net.u32(ecx+0x14u)-1u);}
        net.p32(ecx,sent);
        eax=0;if(const std::uint32_t r=net.u32(sent)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(sent))eax=net.vcall(net.u32(sent),0,{1u});net.p32(sent,0);}}
        return true;}
    case 0x5673e0u:{const std::uint32_t r=a(0);   // constructor (vtable 60AD74): +8 = 1, the address +C, +14 = the by-value reference a0, +18 = the 8 bytes *a1, +20 a random id (525A30); ret 8
        net.p32(ecx+4u,0);net.p32(ecx,0x60ad74u);net.p32(ecx+8u,1u);net.call(0x524e80u,{},ecx+0xcu);
        net.p32(ecx+0x14u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.call(0x5240c0u,{},ecx+0x18u);net.p32(ecx+0x18u,net.u32(a(1)));net.p32(ecx+0x1cu,net.u32(a(1)+4u));
        net.p32(ecx+0x20u,net.call(0x525a30u,{},net.call(0x5242d0u)));
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    case 0x575e30u:{const std::uint32_t x=a(0),y=a(1);   // bignum a1 = a0 >> 1 (574A80 grows it; trimmed) (cdecl)
        if(net.i32(y+4u)<net.i32(x)){eax=net.call(0x574a80u,{y,net.u32(x)});if(eax)return true;}
        const std::int32_t old=net.i32(y),n=net.i32(x);net.p32(y,std::uint32_t(n));
        std::uint32_t carry=0;
        for(std::int32_t i=n-1;i>=0;--i){const std::uint32_t w=net.u32(net.u32(x+0xcu)+std::uint32_t(i)*4u);
            net.p32(net.u32(y+0xcu)+std::uint32_t(i)*4u,(w>>1)|(carry<<27));carry=w&1u;}
        for(std::int32_t i=net.i32(y);i<old;++i)net.p32(net.u32(y+0xcu)+std::uint32_t(i)*4u,0);
        net.p32(y+8u,net.u32(x+8u));
        while(net.i32(y)>0&&!net.u32(net.u32(y+0xcu)+net.u32(y)*4u-4u))net.p32(y,net.u32(y)-1u);
        if(!net.u32(y))net.p32(y+8u,0);
        eax=0;return true;}
    case 0x574640u:{N::Frame L(net,0x130);   // SHA-1 self test over the vectors 6163AC (text, digest): 0, or 5 on a mismatch (cdecl)
        for(std::uint32_t v=0x6163acu;v<0x6163dcu;v+=0x18u){
            static constexpr std::uint32_t H[5]{0x67452301u,0xefcdab89u,0x98badcfeu,0x10325476u,0xc3d2e1f0u};
            net.p32(L(0x24),0);net.p32(L(0x28),0);for(std::uint32_t k=0;k<5u;++k)net.p32(L(0x2c)+k*4u,H[k]);net.p32(L(0x40),0);
            const std::uint32_t s=net.u32(v);std::uint32_t len=0;while(net.u8(s+len))++len;
            net.call(0x5743a0u,{L(0x24),s,len});
            net.call(0x5744c0u,{L(0x24),L(0x10)});
            for(std::uint32_t k=0;k<0x14u;k+=4)if(net.u32(L(0x10)+k)!=net.u32(v+4u+k)){eax=5u;return true;}}
        eax=0;return true;}
    case 0x55a9d0u:   // destructor (vtable 607978): the +50 array freed, the references +C and +8 released, the base 525140
        net.p32(ecx,0x607978u);net.call(0x523200u,{net.u32(ecx+0x50u)});net.p32(ecx+0x50u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x54u,0);
        for(const std::uint32_t f:{ecx+0xcu,ecx+8u}){
            eax=net.u32(f);   // EAX: the +8 reference it loaded last, or its destructor's (525140 leaves EAX)
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);
                if(!net.u32(r+4u)){if(net.u32(f))eax=net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}}
        net.call(0x525140u,{},ecx);return true;
    case 0x56f660u:{N::Frame L(net,0x10);   // an address written: bytes +4 / +5, words +6 / +8 (525AD0); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        net.p32(L(0),(a(3)&0xffffff00u)|net.u8(ecx+4u));
        eax=net.call(0x525ad0u,{a(0),a(1),a(2),a(3),L(0),1u});
        if(eax&0xffu){net.p32(L(0),(net.u32(L(0))&0xffffff00u)|net.u8(ecx+5u));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),1u});}
        if(eax&0xffu){net.p32(L(0),net.u16(ecx+6u));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),2u});}
        if(eax&0xffu){net.p32(L(0),net.u16(ecx+8u));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),2u});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x5276b0u:{   // constructor (vtable 5EB5D0): addresses +4 / +C, flags +20..+23, +1C = a new 524810 object (bdAlloc 0x28)
        net.call(0x527dc0u,{},ecx);net.p32(ecx,0x5eb5d0u);net.call(0x5240c0u,{},ecx+4u);net.call(0x524120u,{},ecx+0xcu);
        net.p32(ecx+0x1cu,0);for(std::uint32_t k=0x20u;k<0x24u;++k)net.p8(ecx+k,0);
        const std::uint32_t p=net.call(0x5231d0u,{0x28u});const std::uint32_t o=p?net.call(0x524810u,{},p):0u;
        if(const std::uint32_t r=net.u32(ecx+0x1cu)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0x1cu))net.vcall(net.u32(ecx+0x1cu),0,{1u});}
        net.p32(ecx+0x1cu,o);if(o)net.p32(o+4u,net.u32(o+4u)+1u);
        eax=ecx;return true;}
    case 0x574b50u:{   // the null-terminated argument bignums each given 0x40 zeroed words (malloc); a failure frees the ones done: 0 or -2 (cdecl)
        std::size_t done=0;
        for(;done<n&&a(done);++done){const std::uint32_t b=a(done);
            const std::uint32_t p=net.call(0x580253u,{0x100u});net.p32(b+0xcu,p);
            if(!p){for(std::size_t i=0;i<done;++i){const std::uint32_t c=a(i);
                    if(!net.u32(c+0xcu))continue;
                    for(std::int32_t w=0;w<net.i32(c);++w)net.p32(net.u32(c+0xcu)+std::uint32_t(w)*4u,0);
                    net.call(0x580bc2u,{net.u32(c+0xcu)});net.p32(c+0xcu,0);net.p32(c,0);net.p32(c+4u,0);net.p32(c+8u,0);}
                eax=0xfffffffeu;return true;}
            for(std::uint32_t k=0;k<0x100u;k+=4)net.p32(p+k,0);
            net.p32(b,0);net.p32(b+4u,0x40u);net.p32(b+8u,0);}
        eax=0;return true;}
    case 0x55ae10u:{N::Frame L(net,0x10);const std::uint32_t buf=net.u32(ecx+0x64u);   // a whole packet ready in the +64 receive buffer (a WORD length +6C first): AL; the buffer compacted (55AD60) when it cannot fit
        if(net.call(0x55ad00u,{},buf)<2u){const std::uint32_t used=net.call(0x55ad00u,{},buf);
            if(used+net.call(0x55aca0u,{},net.u32(ecx+0x64u))<2u)net.call(0x55ad60u,{},net.u32(ecx+0x64u));}
        if(net.call(0x55ad00u,{},net.u32(ecx+0x64u))>=2u){net.p32(L(0),0);
            const std::uint32_t src=net.u32(net.u32(ecx+0x64u)+0x10u);
            net.call(0x525b30u,{src,net.call(0x55ad00u,{},net.u32(ecx+0x64u)),0,L(0),ecx+0x6cu,2u});}
        if(net.u16(ecx+0x6cu)&&net.call(0x55ad00u,{},net.u32(ecx+0x64u))>=net.u16(ecx+0x6cu)+2u){eax=1u;return true;}
        {const std::uint32_t used=net.call(0x55ad00u,{},net.u32(ecx+0x64u));
         if(used+net.call(0x55aca0u,{},net.u32(ecx+0x64u))<net.u16(ecx+0x6cu)+2u)net.call(0x55ad60u,{},net.u32(ecx+0x64u));}
        eax=0;return true;}
    case 0x52e010u:{N::Frame L(net,0x10);   // a0 (a1 bytes) cleared, then [this] and the 0x18 bytes +4 written (525AD0, asserted, line 0xAE); ret 8
        for(std::uint32_t k=0;k<a(1);++k)net.p8(a(0)+k,0);
        net.p32(L(0),0);net.p32(L(4),net.u32(ecx));
        bool ok=(net.call(0x525ad0u,{a(0),a(1),0,L(0),L(4),4u})&0xffu)!=0;
        if(ok)ok=(net.call(0x525ad0u,{a(0),a(1),net.u32(L(0)),L(0),ecx+4u,0x18u})&0xffu)!=0;
        do{if(!ok)OR2_BD_ASSERT(0x5ebc8cu,0x5ebef0u,0xaeu,0x627e10u,0x6255d5u,0x5eab1cu)}while(net.u8(0x85dea4u));
        eax=(eax&0xffffff00u)|net.u8(0x85dea4u);return true;}
    case 0x52eb00u:{const std::uint32_t k=a(0);   // map insert (*a1) keyed by the 4 bytes a0 unless present (AL = 0); grown (52ED00) past the load +C; ret 8
        const std::uint32_t h=((net.u8(k)*0x1fu+net.u8(k+1u))*0x1fu+net.u8(k+2u))*0x1fu+net.u8(k+3u);
        std::uint32_t idx=h&(net.u32(ecx+4u)-1u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+8u))
            if(net.u32(k)==net.u32(nd+4u)){eax=nd&0xffffff00u;return true;}   // EAX: the node found, AL = 0
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x52ed00u,{net.u32(ecx+4u)*2u},ecx);idx=h&(net.u32(ecx+4u)-1u);}
        net.p32(ecx,net.u32(ecx)+1u);
        const std::uint32_t nd=net.call(0x5231d0u,{0xcu});
        if(!nd){net.p32(net.u32(ecx+0x10u)+idx*4u,0);eax=1u;return true;}
        const std::uint32_t head=net.u32(net.u32(ecx+0x10u)+idx*4u);
        net.p32(nd,net.u32(a(1)));net.p32(nd+4u,net.u32(k));net.p32(nd+8u,head);
        net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=(nd&0xffffff00u)|1u;return true;}   // EAX: the new node, AL = 1
    case 0x55e100u:   // destructor: 55D9E0, 55DD90, the +1D4 array freed, the +1BC map (55DB00), the reference +1B8 released, the base 568E10
        net.call(0x55d9e0u,{},ecx);net.call(0x55dd90u,{},ecx);net.call(0x523200u,{net.u32(ecx+0x1d4u)});
        net.p32(ecx+0x1d4u,0);net.p32(ecx+0x1dcu,0);net.p32(ecx+0x1d8u,0);net.call(0x55db00u,{},ecx+0x1bcu);
        if(const std::uint32_t r=net.u32(ecx+0x1b8u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x1b8u))net.vcall(net.u32(ecx+0x1b8u),0,{1u});net.p32(ecx+0x1b8u,0);}}
        eax=net.call(0x568e10u,{},ecx);return true;
    case 0x572740u:{const std::uint32_t i=a(0),key=a(1),ctx=a(5);   // cipher a0 keyed: its init (85F0E8 + a0 * 0x4C)(a2, a3, a4, a5+0x88), then a5 = (a0, the key size 85F0E0, the key a1 copied) (cdecl)
        if(!key)net.call(0x536d60u,{0x734bbcu,0x734ba0u,0x2au});
        if(!a(2))net.call(0x536d60u,{0x734be4u,0x734bc8u,0x2bu});
        if(!ctx)net.call(0x536d60u,{0x734c0cu,0x734bf0u,0x2cu});
        eax=net.call(0x57f1f0u,{i});if(eax)return true;
        eax=net.call(net.u32(0x85f0e8u+i*0x4cu),{a(2),a(3),a(4),ctx+0x88u});if(eax)return true;
        net.p32(ctx+4u,net.u32(0x85f0e0u+i*0x4cu));net.p32(ctx,i);
        for(std::int32_t k=0;k<net.i32(ctx+4u);++k)net.p8(ctx+8u+std::uint32_t(k),net.u8(key+std::uint32_t(k)));
        eax=0;return true;}
    case 0x567720u:{N::Frame L(net,0x10);const std::uint32_t e=net.u32(a(0));   // an entry dropped: 567330(a copy of its +14 reference) on +4, the reference released, +8 = 4, +18 cleared; AL = 1; ret 4
        std::uint32_t r=net.u32(e+0x14u);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.p32(L(0),r);
        net.call(0x567330u,{L(0)},ecx+4u);
        {const std::uint32_t f=net.u32(a(0))+0x14u;
         if(const std::uint32_t q=net.u32(f)){net.p32(q+4u,net.u32(q+4u)-1u);if(!net.u32(q+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
         net.p32(f,0);}
        net.p32(net.u32(a(0))+8u,4u);net.p32(net.u32(a(0))+0x18u,0);net.p32(net.u32(a(0))+0x1cu,0);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=1u;return true;}
    case 0x579d70u:{N::Frame L(net,0x10);const std::uint32_t r=a(2);   // a2 = a0 ^ a1 (28-bit exponent word, square-and-multiply: 5793F0, 578E20) with a copy of a0 (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        eax=net.call(0x575dc0u,{a(0),L(0)});if(eax)return true;
        net.call(0x576950u,{r,1u});
        std::uint32_t e=a(1);
        for(int i=0;i<0x1c;++i){
            std::uint32_t err=net.call(0x5793f0u,{r,r});
            if(!err&&(e&0x8000000u))err=net.call(0x578e20u,{r,L(0),r});
            if(err){net.call(0x574790u,{L(0)});eax=err;return true;}
            e<<=1;}
        net.call(0x574790u,{L(0)});eax=0;return true;}
    case 0x52d440u:   // destructor: the references +14, +C, +4 released, the base 5230C0
        for(const std::uint32_t f:{ecx+0x14u,ecx+0xcu,ecx+4u})
            if(const std::uint32_t r=net.u32(f)){net.p32(r+4u,net.u32(r+4u)-1u);
                if(!net.u32(r+4u)){if(net.u32(f))net.vcall(net.u32(f),0,{1u});net.p32(f,0);}}
        eax=net.call(0x5230c0u,{},ecx);return true;
    case 0x570ae0u:{N::Frame L(net,0x10);   // a timed record written: BYTE +0, the 8 bytes +8, dwords +10 / +14 (525AD0); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        net.p32(L(8),(a(3)&0xffffff00u)|net.u8(ecx));
        eax=net.call(0x525ad0u,{a(0),a(1),a(2),a(3),L(8),1u});
        if(eax&0xffu){net.p32(L(0),net.u32(ecx+8u));net.p32(L(4),net.u32(ecx+0xcu));
            eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),8u});}
        for(const std::uint32_t at:{0x10u,0x14u}){
            if(!(eax&0xffu))break;
            net.p32(L(8),net.u32(ecx+at));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(8),4u});}
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x57a230u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),m=a(1),r=a(2);   // a2 = a0^-1 mod a1 (578360, 579880, 578E20) with two temporaries (574B50 / 5747E0) (cdecl)
        const std::uint32_t t1=L(0x10),t2=L(0);
        eax=net.call(0x574b50u,{t1,t2,0});if(eax)return true;
        std::uint32_t e=net.call(0x578360u,{x,m,t1});
        if(!e){
            if(net.call(0x574870u,{x,m})==0xffffffffu){
                e=net.call(0x579880u,{x,t1,t2,0});
                if(!e){e=net.call(0x578e20u,{m,t2,r});net.p32(r+8u,0);}}
            else{e=net.call(0x579880u,{m,t1,t2,0});
                if(!e){e=net.call(0x578e20u,{x,t2,r});net.p32(r+8u,0);}}}
        net.call(0x5747e0u,{t1,t2,0});eax=e;return true;}
    case 0x56f440u:{   // an address record read: BYTE +0, WORD +2, then (when +2 >= 2) 10 bytes +4, a dword +10, two addresses +14 / +1C (524FA0); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        eax=net.call(0x525b30u,{a(0),a(1),a(2),a(3),ecx,1u});
        if(eax&0xffu)eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+2u,2u});
        bool ok=(eax&0xffu)!=0;
        if(net.u16(ecx+2u)>=2u&&ok){
            for(const auto [at,len]:{std::pair<std::uint32_t,std::uint32_t>{4u,0xau},{0x10u,4u}}){
                if(!(eax&0xffu))break;
                eax=net.call(0x525b30u,{a(0),a(1),net.u32(a(3)),a(3),ecx+at,len});}
            if(eax&0xffu)eax=net.call(0x524fa0u,{a(0),a(1),net.u32(a(3)),a(3)},ecx+0x14u);
            if(eax&0xffu)eax=net.call(0x524fa0u,{a(0),a(1),net.u32(a(3)),a(3)},ecx+0x1cu);
            if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x525270u:{const std::uint32_t p=a(0);   // the debug heap's free: header (p-0x14) asserted allocated (line 0x58), unlinked (525D50), freed (525EB0) (cdecl)
        eax=p;if(!p)return true;
        const std::uint32_t h=p-0x14u;
        do{if(net.u8(h+8u)!=1u)OR2_BD_ASSERT(0x5eab34u,0x5eac28u,0x58u,0x627e10u,0x6255d5u,0x5eac60u)}while(net.u8(0x85dea4u));
        net.call(0x525d50u,{h});eax=net.call(0x525eb0u,{h});return true;}
    case 0x5252d0u:{const std::uint32_t p=a(0);   // the debug heap's realloc: 525EC0 / 525DE0 with the 0x14-byte header, relinked (525CF0) (cdecl)
        std::uint32_t r;
        if(p){const std::uint32_t h=p-0x14u,old=net.u32(h+4u)+0x14u;
            net.call(0x525d50u,{h});r=net.call(0x525ec0u,{h,old,a(1)+0x14u,a(2),0x14u});}
        else r=net.call(0x525de0u,{a(1)+0x14u,a(2),0x14u});
        eax=net.call(0x525cf0u,{r,a(1),1u});return true;}
    case 0x532d20u:{const std::uint32_t key=a(0);   // map insert (*a1) keyed by the object a0 ({reference, byte}; hash 534440 on +14, equality 5343C0) unless present (AL = 0); grown (532DF0) past the load +C; ret 8
        const std::uint32_t h=net.call(0x534440u,{key},ecx+0x14u);
        std::uint32_t idx=h&(net.u32(ecx+4u)-1u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+0xcu))
            if(net.call(0x5343c0u,{nd+4u},key)&0xffu){eax=0;return true;}
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x532df0u,{net.u32(ecx+4u)*2u},ecx);idx=h&(net.u32(ecx+4u)-1u);}
        net.p32(ecx,net.u32(ecx)+1u);
        const std::uint32_t nd=net.call(0x5231d0u,{0x10u});
        if(!nd){net.p32(net.u32(ecx+0x10u)+idx*4u,0);eax=1u;return true;}
        const std::uint32_t head=net.u32(net.u32(ecx+0x10u)+idx*4u);
        const std::uint32_t v=net.u32(a(1));net.p32(nd,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);
        const std::uint32_t k=net.u32(key);net.p32(nd+4u,k);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
        net.p8(nd+8u,net.u8(key+4u));net.p32(nd+0xcu,head);
        net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=1u;return true;}
    case 0x5687f0u:{N::Frame L(net,0x10);const std::uint32_t r=a(0);   // logged (line 0x15E); the +F8 map entry keyed by the reference a0 removed (5682F0, asserted, line 0x162); a0 released; ret 4
        OR2_BD_ASSERT(0x60b004u,0x60b270u,0x15eu,0x5ea764u,0x60b01cu,0x60b2d0u)
        net.p32(L(0),r);
        if(!(net.call(0x5682f0u,{L(0)},ecx+0xf8u)&0xffu))OR2_BD_ASSERT(0x60b004u,0x60b270u,0x162u,0x5ea554u,0x60b01cu,0x60b198u)
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    // lazy helpers: when the +2C session is connected (slot 0x10 == 2) the +F helper (bdAlloc 8, constructor on [+4]) once; else asserted, 0
    case 0x5264f0u:case 0x526670u:case 0x526740u:case 0x526810u:case 0x5268e0u:{
        const std::uint32_t f=pc==0x5264f0u?8u:pc==0x526670u?0x14u:pc==0x526740u?0x18u:pc==0x526810u?0x1cu:0x24u;
        const std::uint32_t ctor=pc==0x5264f0u?0x52e2b0u:pc==0x526670u||pc==0x526740u?0x52b200u:0x52aba0u;
        const std::uint32_t expr=pc==0x5264f0u?0x5eb260u:pc==0x526670u?0x5eb320u:pc==0x526740u?0x5eb36cu:pc==0x526810u?0x5eb3b0u:0x5eb3f8u;
        const std::uint32_t line=pc==0x5264f0u?0xa7u:pc==0x526670u?0xc5u:pc==0x526740u?0xd3u:pc==0x526810u?0xf1u:0x101u;
        if(net.u32(ecx+0x2cu)&&net.vcall(net.u32(ecx+0x2cu),0x10u)==2u){
            if(!net.u32(ecx+f)){const std::uint32_t p=net.call(0x5231d0u,{8u});
                net.p32(ecx+f,p?net.call(ctor,{net.u32(ecx+4u)},p):0u);}
            eax=net.u32(ecx+f);return true;}
        OR2_BD_ASSERT(0x5eb244u,expr,line,0x5ea6b8u,0x5eb2acu,0x5eb2bcu)
        eax=0;return true;}
    // requests: type 3 byte a0 and a type 0xA 64-bit value a1:a2 in a stream, sent through [+4]'s 52E620(&task, service, op, &stream)
    // (9 / 1..4 for 52ABB0..52AE20, 0xA / 4..5 for 52BE90 / 52BF60): [this] = its result; the task; ret 0xC
    case 0x52abb0u:case 0x52ac80u:case 0x52ad50u:case 0x52ae20u:case 0x52be90u:case 0x52bf60u:{N::Frame L(net,0x40);
        const std::uint32_t svc=pc>=0x52be90u?0xau:9u,op=pc==0x52abb0u?1u:pc==0x52ac80u?2u:pc==0x52ad50u?3u:pc==0x52bf60u?5u:4u;
        net.p32(L(0),0);net.p32(L(0x38),a(0));
        net.call(0x523a50u,{0,1u},L(0xc));
        net.call(0x523cd0u,{3u},L(0xc));net.call(0x5236e0u,{L(0x38),8u},L(0xc));
        net.call(0x523cd0u,{0xau},L(0xc));
        net.p32(L(4),a(1));net.p32(L(8),a(2));net.call(0x5236e0u,{L(4),0x40u},L(0xc));
        net.p32(ecx,net.call(0x52e620u,{L(0),svc,op,L(0xc)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(0xc));eax=r;return true;}
    // ---- batch 6 (Demonware functions of 200..259 bytes) ----
    case 0x523b00u:{N::Frame L(net,0x10);   // a bit stream over a0 (a1 bits): typed (a2) -> the bytes appended (523640) and the type bit read into +21; else a 0 type bit then a0's bits written; ret 0xC
        net.p32(ecx+4u,0);net.p32(ecx,0x5ea4e4u);net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);
        net.p32(ecx+0x14u,0);net.p32(ecx+0x18u,0);net.p32(ecx+0x1cu,0);net.p8(ecx+0x20u,0);net.p8(ecx+0x21u,0);
        if((a(2)&0xffu)&&a(1)){
            net.call(0x523640u,{a(0),(a(1)>>3)+((a(1)&7u)?1u:0u)},ecx+8u);   // on the byte buffer +8 (ECX left there)
            net.p32(ecx+0x14u,a(1));net.p32(ecx+0x18u,a(1));net.call(0x523300u,{ecx+0x21u,1u},ecx);}
        else{net.p32(L(0),a(2)&0xffffff00u);net.call(0x5236e0u,{L(0),1u},ecx);net.call(0x5236e0u,{a(0),a(1)},ecx);net.p32(ecx+0x1cu,1u);}
        eax=ecx;return true;}
    case 0x52ed00u:{   // the 4-byte-key map rehashed to 5253D0(a0) buckets (load +8 -> +C), its nodes reinserted (52EB00) and freed; ret 4
        const std::uint32_t old=net.u32(ecx+0x10u),oldcap=net.u32(ecx+4u);
        const std::uint32_t nc=net.call(0x5253d0u,{a(0)});
        eax=nc;if(nc<=net.u32(ecx+4u))return true;
        net.p32(ecx+4u,nc);
        {float load;const std::uint32_t lb=net.u32(ecx+8u);std::memcpy(&load,&lb,4);
         net.p32(ecx+0xcu,std::uint32_t(std::int64_t(double(nc)*double(load))));}
        const std::uint32_t b=net.call(0x5231d0u,{nc*4u});net.p32(ecx+0x10u,b);net.p32(ecx,0);
        for(std::uint32_t k=0;k<net.u32(ecx+4u)*4u;k+=4)net.p32(b+k,0);
        for(std::uint32_t i=0;i<oldcap;++i)
            for(std::uint32_t nd=net.u32(old+i*4u);nd;){const std::uint32_t next=net.u32(nd+8u);
                net.call(0x52eb00u,{nd+4u,nd},ecx);net.call(0x523200u,{nd});nd=next;}
        eax=net.call(0x523200u,{old});return true;}
    case 0x55a2a0u:{const std::uint32_t rd=a(1);   // a 0x60-byte header unpacked from the bit reader a1 (58F520: 8, 16, 16, 6, 8, 4+1, then that many 8-bit indexes < limit); 0 when invalid (cdecl)
        const std::uint32_t limits=net.u32(a(0)+0x1cu);   // [a0+1C] read first (before the malloc)
        const std::uint32_t p=net.call(0x580253u,{0x60u});
        net.p32(p,net.call(0x58f520u,{rd,8u}));net.p32(p+4u,net.call(0x58f520u,{rd,0x10u}));net.p32(p+8u,net.call(0x58f520u,{rd,0x10u}));
        net.p32(p+0xcu,net.call(0x58f520u,{rd,6u}));net.p32(p+0x10u,net.call(0x58f520u,{rd,8u}));
        net.p32(p+0x14u,net.call(0x58f520u,{rd,4u})+1u);
        bool ok=net.i32(p)>=1&&net.i32(p+4u)>=1&&net.i32(p+8u)>=1&&net.i32(p+0x14u)>=1;
        for(std::int32_t i=0;ok&&i<net.i32(p+0x14u);++i){const std::int32_t v=std::int32_t(net.call(0x58f520u,{rd,8u}));
            net.p32(p+0x18u+std::uint32_t(i)*4u,std::uint32_t(v));
            if(v<0||v>=net.i32(limits+0x18u))ok=false;}
        if(ok){eax=p;return true;}
        for(std::uint32_t k=0;k<0x60u;k+=4)net.p32(p+k,0);
        net.call(0x580bc2u,{p});eax=0;return true;}
    case 0x525de0u:{const std::uint32_t align=a(1),extra=a(2);   // an aligned block (malloc): a0 bytes aligned to a1 (power of two, asserted line 0x15) after a2 bytes; the raw block at [-4] (cdecl)
        if(align&(align-1u)){do OR2_BD_ASSERT(0x5eb174u,0x5eb1a0u,0x15u,0x627e10u,0x6255d5u,0x5eb210u) while(net.u8(0x85dea4u));eax=0;return true;}
        const std::uint32_t pad=align+extra+4u;
        const std::uint32_t p=net.call(0x580253u,{pad+a(0)});
        if(!p){eax=0;return true;}
        const std::uint32_t user=((p+pad)&~(align-1u))-extra;
        net.p32(user-4u,p);eax=user;return true;}
    case 0x5602a0u:   // a session's constructor (vtable 608DC8): the base 55AAE0, its lists, timers, then reset (560170)
        net.call(0x55aae0u,{},ecx);net.p32(ecx,0x608dc8u);net.call(0x5634b0u,{},ecx+0x6cu);net.call(0x562da0u,{},ecx+0x80u);
        net.p32(ecx+0x94u,0);net.p32(ecx+0x98u,0);net.p32(ecx+0x9cu,0);
        net.call(0x565b80u,{},ecx+0xa0u);net.call(0x565b80u,{},ecx+0xb0u);net.p32(ecx+0xc0u,0);
        for(const std::uint32_t k:{0xd0u,0xe8u,0x100u,0x118u})net.call(0x565b80u,{},ecx+k);
        net.p32(ecx+0x128u,0);net.call(0x560170u,{},ecx);eax=ecx;return true;
    case 0x576170u:{const std::uint32_t b=a(0),radix=a(1),f=a(2);   // a bignum read in radix a1 from the stream a2 (fgetc 583384, the digits 7351D4; 574E00 / 575C50) (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        std::uint32_t c=net.call(0x583384u,{f});std::uint32_t sign=0;
        if(c==0x2du){sign=1u;c=net.call(0x583384u,{f});}
        for(;;){std::int32_t d=0;
            while(d<std::int32_t(radix)&&std::int32_t(std::int8_t(net.u8(net.u32(0x7351d4u)+std::uint32_t(d))))!=std::int32_t(c))++d;
            if(d==std::int32_t(radix))break;
            eax=net.call(0x574e00u,{b,radix,b});if(eax)return true;
            eax=net.call(0x575c50u,{b,std::uint32_t(d),b});if(eax)return true;
            c=net.call(0x583384u,{f});}
        if(net.u32(b+8u)==1u||net.i32(b)>1||net.u32(net.u32(b+0xcu)))net.p32(b+8u,sign);
        eax=0;return true;}
    case 0x52c370u:{N::Frame L(net,0x10);   // constructor (vtable 5EBB64): +8 = a0, +C = a new 524A10 over the by-value address a1:a2 (bdAlloc 0x28); ret 0xC
        net.p32(L(0),a(1));net.p32(L(4),a(2));
        net.p32(ecx,0x5ebb64u);net.p32(ecx+4u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x14u,0);
        net.p32(ecx+0x50u,0);net.p32(ecx+0x54u,0);net.p32(ecx+0x58u,0);net.p32(ecx+8u,a(0));
        const std::uint32_t p=net.call(0x5231d0u,{0x28u});const std::uint32_t o=p?net.call(0x524a10u,{L(0)},p):0u;
        if(const std::uint32_t r=net.u32(ecx+0xcu)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0xcu))net.vcall(net.u32(ecx+0xcu),0,{1u});}
        net.p32(ecx+0xcu,o);if(o)net.p32(o+4u,net.u32(o+4u)+1u);
        net.p32(ecx+0x10u,0);net.call(0x524cf0u,{},L(0));eax=ecx;return true;}
    case 0x563b70u:{N::Frame L(net,0x250);const std::uint32_t o=a(0);   // a 0x28-byte signed header: +14 = 0, four fields copied, an HMAC (key 85EB80, 0x14 bytes) of +14..+27 into a0 (5665F0 / 566500 / 566570); 0x28; ret 8
        net.p32(o+0x14u,0);net.p32(o+0x18u,net.u32(ecx+8u));net.p32(o+0x1cu,net.u32(ecx+0xcu));net.p32(o+0x20u,net.u32(ecx+0x14u));net.p32(o+0x24u,net.u32(ecx+0x10u));
        net.call(0x5665f0u,{0x85eb80u,0x14u},L(4));
        net.call(0x566500u,{o+0x14u,0x14u},L(4));
        net.p32(L(0),0x14u);net.call(0x566570u,{o,L(0)},L(4));
        net.call(0x5664f0u,{},L(4));eax=0x28u;return true;}
    // hash maps initialized: a1 (the load factor) asserted in (619A34, 62806C] (line 0x1DC), 5253D0(a0) buckets zeroed (bdAlloc), +C = buckets * load (_ftol); ret 8
    case 0x52ec30u:case 0x55c9e0u:case 0x566d90u:case 0x567a10u:case 0x567b40u:case 0x569520u:case 0x56dc50u:case 0x56dd80u:{
        const std::uint32_t expr=pc==0x52ec30u?0x5ec1f8u:pc==0x55c9e0u?0x608308u:pc==0x566d90u?0x60ab90u:pc==0x567a10u?0x60ae40u:
            pc==0x567b40u?0x60aec0u:pc==0x569520u?0x60b4f0u:pc==0x56dc50u?0x60cbd8u:0x60cc98u;
        auto fl=[&](std::uint32_t bits){float f;std::memcpy(&f,&bits,4);return f;};
        const float load=fl(a(1)),lo=fl(net.u32(0x619a34u)),hi=fl(net.u32(0x62806cu));
        const bool below=(load<lo||load==lo),above=load>hi;
        if(below||above){OR2_BD_ASSERT(0x5eae9cu,expr,0x1dcu,0x5ea6b8u,0x5eaf48u,0x5eaf50u) net.p32(ecx+8u,0x3f400000u);}
        net.p32(ecx,0);
        const std::uint32_t nc=net.call(0x5253d0u,{a(0)});
        net.p32(ecx+4u,nc);net.p32(ecx+8u,a(1));
        net.p32(ecx+0xcu,std::uint32_t(std::int64_t(double(nc)*double(load))));
        const std::uint32_t b=net.call(0x5231d0u,{nc*4u});
        net.p32(ecx+0x10u,b);for(std::uint32_t k=0;k<net.u32(ecx+4u)*4u;k+=4)net.p32(b+k,0);
        eax=0;return true;}
    case 0x5288a0u:{const std::uint32_t st=a(0);bool ok=false;   // 52F0A0(a copy of the stream a0), then a typed 64-bit field (523580 type 0xA, 523300) into +28 and 52B9F0(+30, 0x40); a0 released; AL; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52f0a0u,{st},ecx)&0xffu){
            bool f=false;if(net.call(0x523580u,{0xau},st)&0xffu)f=(net.call(0x523300u,{ecx+0x28u,0x40u},st)&0xffu)!=0;
            if(f)ok=(net.call(0x52b9f0u,{ecx+0x30u,0x40u},st)&0xffu)!=0;}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x528950u:net.call(0x528970u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor (528970)
    case 0x52f4b0u:{const std::uint32_t st=a(0);bool ok=false;   // as 5288A0 (another class): 52F0A0, a typed 64-bit field into +28, 52B9F0(+30, 0x40); a0 released; AL; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52f0a0u,{st},ecx)&0xffu){
            bool f=false;if(net.call(0x523580u,{0xau},st)&0xffu)f=(net.call(0x523300u,{ecx+0x28u,0x40u},st)&0xffu)!=0;
            if(f)ok=(net.call(0x52b9f0u,{ecx+0x30u,0x40u},st)&0xffu)!=0;}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52f560u:net.call(0x52f430u,{},ecx);if(a(0)&1u)net.call(0x523200u,{ecx});eax=ecx;return true;   // deleting destructor (52F430)
    case 0x52fb40u:{N::Frame L(net,0x40);std::uint32_t port=a(0),tries=0x64u;   // the first port from a0 a UDP socket binds (5653F0 helper: 565400 / 5655A0 / 5655E0, up to 100 more tries): it as a WORD (0 when the last try bound); ret 4
        net.call(0x5653f0u,{},L(0));
        net.call(0x565400u,{1u},L(0));net.call(0x5655a0u,{0},L(0));
        std::uint32_t r=net.call(0x5655e0u,{port},L(0));
        while(r!=1u){const std::uint32_t was=tries--;if(!was)break;
            net.call(0x565590u,{},L(0));net.call(0x565400u,{1u},L(0));net.call(0x5655a0u,{0},L(0));
            r=net.call(0x5655e0u,{++port},L(0));}
        net.call(0x565590u,{},L(0));
        const std::uint32_t res=tries?port:0u;
        eax=net.call(0x5655c0u,{},L(0));eax=(eax&0xffff0000u)|(res&0xffffu);return true;}
    case 0x56a0c0u:{const std::uint32_t arr=a(0);   // constructor (vtable 60B794): +4 = a2, a copy of the 8-byte item array a0 at +8, +14 = a1, the +18 map, 569980, 0x82 random bytes +40 (525A10); ret 0xC
        net.call(0x56eda0u,{},ecx);net.p32(ecx,0x60b794u);net.p32(ecx+4u,a(2));
        net.p32(ecx+0xcu,net.u32(arr+4u));net.p32(ecx+0x10u,net.u32(arr+8u));
        const std::uint32_t p=net.call(0x5231d0u,{net.u32(arr+4u)*8u});
        net.call(0x433a40u,{p,net.u32(arr),net.u32(arr+8u)},ecx+8u);net.p32(ecx+8u,p);
        net.p32(ecx+0x14u,a(1));net.call(0x569520u,{4u,0x3f400000u},ecx+0x18u);net.call(0x565b80u,{},ecx+0x30u);
        net.call(0x569980u,{},ecx);
        net.call(0x525a10u,{ecx+0x40u,0x82u},net.call(0x5242d0u,{ecx+0x40u,0x82u}));
        eax=ecx;return true;}
    case 0x576580u:{const std::uint32_t b=a(0);   // a random bignum of a1 words (CRT rand 580F40; the top word nonzero, 575C50 adds, words shifted up) (cdecl)
        net.p32(b+8u,0);net.p32(b,0);
        for(std::int32_t i=0;i<net.i32(b+4u);++i)net.p32(net.u32(b+0xcu)+std::uint32_t(i)*4u,0);
        std::int32_t left=std::int32_t(a(1));
        if(left<=0){eax=0;return true;}
        auto rnd=[&]{const std::int32_t v=std::int32_t(net.crt_rand());return std::uint32_t(v<0?-v:v);};
        std::uint32_t v;do v=rnd()&0xfffffffu;while(!v);
        eax=net.call(0x575c50u,{b,v,b});if(eax)return true;
        for(--left;left>0;--left){
            if(net.i32(b+4u)<net.i32(b)+1){eax=net.call(0x574a80u,{b,net.u32(b)+1u});if(eax)return true;}
            const std::int32_t n=net.i32(b)+1;net.p32(b,std::uint32_t(n));
            const std::uint32_t d=net.u32(b+0xcu);
            for(std::int32_t j=n-1;j>=1;--j)net.p32(d+std::uint32_t(j)*4u,net.u32(d+std::uint32_t(j-1)*4u));
            net.p32(d,0);
            eax=net.call(0x575c50u,{b,rnd(),b});if(eax)return true;}
        eax=0;return true;}
    case 0x56eb60u:   // constructor (vtables 60AD78 / 60CF74 / 60CF6C): +8 = 0x4000, +C / +10 / +14 = a0 / a1 / a2, timers and maps, the +20 timer started, 56F180 on [+14]; ret 0xC
        net.p32(ecx,0x60ad78u);net.call(0x56eda0u,{},ecx+4u);net.p32(ecx+4u,0x60cf74u);net.p32(ecx+0x10u,a(1));
        net.p32(ecx,0x60cf6cu);net.p32(ecx+8u,0x4000u);net.p32(ecx+0xcu,a(0));net.p32(ecx+0x14u,a(2));net.p32(ecx+0x18u,0);
        net.call(0x565b80u,{},ecx+0x20u);net.call(0x56ede0u,{},ecx+0x38u);net.p32(ecx+0x58u,0);
        net.call(0x56dc50u,{4u,0x3f400000u},ecx+0x5cu);net.call(0x56dd80u,{4u,0x3f400000u},ecx+0x74u);
        net.call(0x565af0u,{},ecx+0x20u);net.call(0x56f180u,{},net.u32(ecx+0x14u));eax=ecx;return true;
    case 0x578e20u:{const std::uint32_t x=a(0),y=a(1),r=a(2);   // bignum multiply: 576C10 / 578600 / 5756E0 / 577B90 by size (7351E0 / 7351D8 thresholds); the sign (cdecl)
        const std::uint32_t neg=net.u32(x+8u)!=net.u32(y+8u)?1u:0u;
        const std::int32_t nx=net.i32(x),ny=net.i32(y),m=nx<ny?nx:ny;
        if(m>=net.i32(0x7351e0u))eax=net.call(0x576c10u,{x,y,r});
        else if(m>=net.i32(0x7351d8u))eax=net.call(0x578600u,{x,y,r});
        else{const std::uint32_t w=std::uint32_t(ny+nx+1);
            eax=net.call((ny+nx+1<0x200&&m<=0x100)?0x5756e0u:0x577b90u,{x,y,r,w});}
        net.p32(r+8u,net.i32(r)>0?neg:0u);return true;}
    case 0x56c550u:{N::Frame L(net,0x30);   // a received message (56F8D0 header read by 56F990 from a1 / a2): logged (its type, line 0x108), handled (56C1B0(a0, &header)), the +40 timer; else asserted (line 0x111); -2; ret 0xC
        net.call(0x56f8d0u,{},L(4));
        if(net.call(0x56f990u,{a(1),a(2),0,L(0)},L(4))&0xffu){
            const std::uint32_t w=net.call(0x56f920u,{},L(4))&0xffffu;
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c460u,0x108u,0x5ea764u},M(0)),0x60bbd4u,0x60c4b4u,net.u16(ecx+0x5eu),w});}
            net.call(0x56c1b0u,{a(0),L(4)},ecx);net.call(0x565af0u,{},ecx+0x40u);}
        else OR2_BD_ASSERT(0x60bb6cu,0x60c460u,0x111u,0x5ea6b8u,0x60bbd4u,0x60c448u)
        eax=0xfffffffeu;return true;}
    case 0x56f370u:{N::Frame L(net,0x10);   // an address record written: BYTE +0, WORD +2, 10 bytes +4, dword +10, two addresses +14 / +1C (524F40); AL; failure restores [a3]; ret 0x10
        net.p32(a(3),a(2));
        net.p32(L(0),(a(3)&0xffffff00u)|net.u8(ecx));
        eax=net.call(0x525ad0u,{a(0),a(1),a(2),a(3),L(0),1u});
        if(eax&0xffu){net.p32(L(0),net.u16(ecx+2u));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),2u});}
        if(eax&0xffu)eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),ecx+4u,0xau});
        if(eax&0xffu){net.p32(L(0),net.u32(ecx+0x10u));eax=net.call(0x525ad0u,{a(0),a(1),net.u32(a(3)),a(3),L(0),4u});}
        if(eax&0xffu)eax=net.call(0x524f40u,{a(0),a(1),net.u32(a(3)),a(3)},ecx+0x14u);
        if(eax&0xffu)eax=net.call(0x524f40u,{a(0),a(1),net.u32(a(3)),a(3)},ecx+0x1cu);
        if(eax&0xffu){eax=(eax&0xffffff00u)|1u;return true;}
        net.p32(a(3),a(2));eax&=0xffffff00u;return true;}
    case 0x530330u:{   // the list [+0] gathered into the dword array +8 (grown by max(cap, 1), bdAlloc), +4 its cursor; the cursor (0 when it ends on the sentinel)
        net.p32(ecx+4u,0);net.call(0x523200u,{net.u32(ecx+8u)});net.p32(ecx+8u,0);net.p32(ecx+0x10u,0);net.p32(ecx+0xcu,0);
        const std::uint32_t head=net.u32(ecx);
        if(!head){eax=net.u32(ecx+4u);return true;}
        net.p32(ecx+4u,net.u32(head));
        if(net.u32(net.u32(head)+4u)!=head+4u){
            do{const std::uint32_t cap=net.u32(ecx+0xcu);
                if(net.u32(ecx+0x10u)==cap){const std::uint32_t nc=cap+(cap<1u?1u:cap);
                    const std::uint32_t p=net.call(0x5231d0u,{nc*4u});
                    for(std::uint32_t k=0;k<net.u32(ecx+0x10u);++k)net.p32(p+k*4u,net.u32(net.u32(ecx+8u)+k*4u));
                    net.call(0x523200u,{net.u32(ecx+8u)});net.p32(ecx+8u,p);net.p32(ecx+0xcu,nc);}
                net.p32(net.u32(ecx+8u)+net.u32(ecx+0x10u)*4u,net.u32(ecx+4u));net.p32(ecx+0x10u,net.u32(ecx+0x10u)+1u);
                net.p32(ecx+4u,net.u32(net.u32(ecx+4u)+4u));
            }while(net.u32(net.u32(ecx+4u)+4u)!=net.u32(ecx)+4u);}
        if(net.u32(ecx+4u)==net.u32(ecx)+4u)net.p32(ecx+4u,0);
        eax=net.u32(ecx+4u);return true;}
    case 0x52f0a0u:{const std::uint32_t st=a(0);bool ok=false;   // three typed fields (64 / 64 / 32 bits: 523580 types 0xA / 0xA / 8, 523300) from the by-value stream a0 into +10 / +18 / +20; a0 released; AL; ret 4
        auto rd=[&](std::uint32_t type,std::uint32_t dst,std::uint32_t bits){return (net.call(0x523580u,{type},st)&0xffu)&&(net.call(0x523300u,{dst,bits},st)&0xffu);};
        ok=rd(0xau,ecx+0x10u,0x40u)&&rd(0xau,ecx+0x18u,0x40u)&&rd(8u,ecx+0x20u,0x20u);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x56b140u:{N::Frame L(net,0x40);bool ok=false;   // a message (56F240 header read by 56F440 from a3 / a4) of type 10..19 (56F200) handled by 56AB80(&address a1:a2, &header); the header and the by-value address a1 destroyed; AL; ret 0x14
        net.p32(L(0x30),a(1));net.p32(L(0x34),a(2));
        net.call(0x56f240u,{},L(4));
        if(net.call(0x56f440u,{a(3),a(4),0,L(0)},L(4))&0xffu){
            const std::uint32_t t=net.call(0x56f200u,{},L(4))&0xffu;
            if(t>=0xau&&(net.call(0x56f200u,{},L(4))&0xffu)<=0x13u){net.call(0x56ab80u,{L(0x30),L(4)},ecx);ok=true;}}
        net.call(0x524cf0u,{},L(4)+0x1cu);net.call(0x524cf0u,{},L(4)+0x14u);net.call(0x524cf0u,{},L(0x30));
        eax=ok?1u:0u;return true;}
    case 0x5335c0u:   // destructor (vtables 5ECD44 / 5ECD3C / 5ECD28): unregistered from [+40] (534160), the +24 map and +18 / +C arrays freed, the bases 5230C0 (+8) and 534550
        net.p32(ecx,0x5ecd44u);net.p32(ecx+4u,0x5ecd3cu);net.p32(ecx+8u,0x5ecd28u);
        net.call(0x534160u,{ecx},net.u32(ecx+0x40u));
        net.call(0x531b50u,{},ecx+0x24u);net.call(0x523200u,{net.u32(ecx+0x34u)});
        net.call(0x437a00u,{net.u32(ecx+0x18u),net.u32(ecx+0x20u)},ecx+0x18u);net.call(0x523200u,{net.u32(ecx+0x18u)});
        net.p32(ecx+0x18u,0);net.p32(ecx+0x20u,0);net.p32(ecx+0x1cu,0);
        net.call(0x523200u,{net.u32(ecx+0xcu)});net.p32(ecx+0xcu,0);net.p32(ecx+0x14u,0);net.p32(ecx+0x10u,0);
        net.call(0x5230c0u,{},ecx+8u);eax=net.call(0x534550u,{},ecx);return true;
    case 0x52b770u:{N::Frame L(net,0x40);   // a request: a 0 type-3 byte and the 64-bit a0:a1 (type 0xA), a2's payload (slot 4) when set, sent through [this]'s 52E620(&task, 4, 6, &stream): [+4] = its result; the task; ret 0xC
        net.p32(L(0),0);net.p32(L(4),0);
        net.call(0x523a50u,{0,1u},L(0x10));
        net.call(0x523cd0u,{3u},L(0x10));net.call(0x5236e0u,{L(0),8u},L(0x10));
        net.call(0x523cd0u,{0xau},L(0x10));
        net.p32(L(8),a(0));net.p32(L(0xc),a(1));net.call(0x5236e0u,{L(8),0x40u},L(0x10));
        if(a(2))net.vcall(a(2),4u,{L(0x10)});
        net.p32(L(4),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(4),4u,6u,L(0x10)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(4));net.call(0x523520u,{},L(0x10));eax=r;return true;}
    case 0x526120u:{N::Frame L(net,0x40);   // a request: a 0 type-3 byte, type 0x13, a typed 32-bit 8, the 64 bits at a0, sent through [this]'s 52E620(&task, 5, 4, &stream): [+4] = its result; the task; ret 4
        net.p32(L(4),0);
        net.call(0x523a50u,{0,1u},L(0xc));
        net.p32(L(0),0);net.call(0x523cd0u,{3u},L(0xc));net.call(0x5236e0u,{L(0),8u},L(0xc));
        net.call(0x523cd0u,{0x13u},L(0xc));net.call(0x523cd0u,{8u},L(0xc));
        net.p32(L(8),8u);net.call(0x5236e0u,{L(8),0x20u},L(0xc));
        net.call(0x5236e0u,{a(0),0x40u},L(0xc));
        net.p32(ecx+4u,net.call(0x52e620u,{L(4),5u,4u,L(0xc)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(4));net.call(0x523520u,{},L(0xc));eax=r;return true;}
    case 0x579310u:{N::Frame L(net,0x10);const std::uint32_t x=a(0),m=a(1),y=a(2);   // a Montgomery-style reduction loop: 578050 / 578E20 / 5750E0 until a0 < a1 (574870), 5753E0 (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t bits=0;const std::int32_t n=net.i32(m);
        if(n){std::uint32_t top=net.u32(net.u32(m+0xcu)+std::uint32_t(n)*4u-4u);bits=std::uint32_t(n)*0x1cu-0x1cu;while(top){top>>=1;++bits;}}
        std::uint32_t e=net.call(0x578050u,{x,bits,L(0),x});
        while(!e){
            e=net.call(0x578e20u,{L(0),y,L(0)});if(e)break;
            e=net.call(0x5750e0u,{x,L(0),x});if(e)break;
            if(net.call(0x574870u,{x,m})==0xffffffffu)break;
            net.call(0x5753e0u,{x,m,x});
            e=net.call(0x578050u,{x,bits,L(0),x});}
        net.call(0x574790u,{L(0)});eax=e;return true;}
    case 0x52de90u:{N::Frame L(net,0x10);   // a0 (a1 bytes) cleared, then [this], the 64 bytes +4 and the 0x18 bytes +44 written (525AD0, asserted, line 0x82); ret 8
        for(std::uint32_t k=0;k<a(1);++k)net.p8(a(0)+k,0);
        net.p32(L(0),0);net.p32(L(4),net.u32(ecx));
        bool ok=(net.call(0x525ad0u,{a(0),a(1),0,L(0),L(4),4u})&0xffu)!=0;
        if(ok)ok=(net.call(0x525ad0u,{a(0),a(1),net.u32(L(0)),L(0),ecx+4u,0x40u})&0xffu)!=0;
        if(ok)ok=(net.call(0x525ad0u,{a(0),a(1),net.u32(L(0)),L(0),ecx+0x44u,0x18u})&0xffu)!=0;
        do{if(!ok)OR2_BD_ASSERT(0x5ebc8cu,0x5ebe30u,0x82u,0x627e10u,0x6255d5u,0x5eab1cu)}while(net.u8(0x85dea4u));
        eax=(eax&0xffffff00u)|net.u8(0x85dea4u);return true;}
    case 0x5721f0u:{N::Frame L(net,0x110);const std::uint32_t ctx=a(2);   // the hash of [a2+4] over its key (+8, 85DF00 bytes) then a0 (a1 bytes), finished into +8 (85DF4C / 85DF50 / 85DF54 + i * 0x64) (cdecl)
        if(!a(0))net.call(0x536d60u,{0x734988u,0x734974u,0x88u});
        if(!ctx)net.call(0x536d60u,{0x7349a8u,0x734994u,0x89u});
        eax=net.call(0x536d30u,{net.u32(ctx+4u)});if(eax)return true;
        const std::uint32_t t=net.u32(ctx+4u)*0x64u;
        eax=net.call(net.u32(0x85df4cu+t),{L(0)});if(eax)return true;
        eax=net.call(net.u32(0x85df50u+net.u32(ctx+4u)*0x64u),{L(0),ctx+8u,net.u32(0x85df00u+net.u32(ctx+4u)*0x64u)});if(eax)return true;
        eax=net.call(net.u32(0x85df50u+net.u32(ctx+4u)*0x64u),{L(0),a(0),a(1)});if(eax)return true;
        eax=net.call(net.u32(0x85df54u+net.u32(ctx+4u)*0x64u),{L(0),ctx+8u});return true;}
    case 0x526200u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, then a1's payload (slot 4) and two 0 bytes when set, sent through [this]'s 52E620(&task, 5, a2, &stream): [+4] = its result; the task; ret 0xC
        net.p32(L(0x30),a(0));
        net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.call(0x5236e0u,{L(0x30),8u},L(4));
        if(a(1)){net.vcall(a(1),4u,{L(4)});net.p32(L(0x30),0);
            net.call(0x5236e0u,{L(0x30),8u},L(4));net.call(0x5236e0u,{L(0x30),8u},L(4));}
        net.p32(L(0),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(0),5u,a(2),L(4)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x526040u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, type 0x13, a typed 32-bit 8, the 64 bits at a1, sent through [this]'s 52E620(&task, 5, 3, &stream): [+4] = its result; the task; ret 8
        net.p32(L(0),0);net.p32(L(0x30),a(0));
        net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.call(0x5236e0u,{L(0x30),8u},L(4));
        net.call(0x523cd0u,{0x13u},L(4));net.call(0x523cd0u,{8u},L(4));
        net.p32(L(0x30),8u);net.call(0x5236e0u,{L(0x30),0x20u},L(4));
        net.call(0x5236e0u,{a(1),0x40u},L(4));
        net.p32(ecx+4u,net.call(0x52e620u,{L(0),5u,3u,L(4)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x531220u:{N::Frame L(net,0x20);const std::uint32_t out=a(0);   // a snapshot of the list ECX into a0: its head, cursor and a copy of the gathered node array (530330)
        for(std::uint32_t k=0;k<0x18u;k+=4)net.p32(L(0)+k,0);
        net.p32(L(4),ecx);
        std::uint32_t cur=0;
        if(ecx)cur=net.call(0x530330u,{},L(4));
        else net.call(0x523200u,{0});
        const std::uint32_t arr=net.u32(L(0xc)),cap=net.u32(L(0x10)),cnt=net.u32(L(0x14));
        net.p32(out+4u,cur);net.p32(L(8),cur);net.p32(out,net.u32(L(4)));
        const std::uint32_t p=net.call(0x5231d0u,{cap*4u});
        net.p32(out+0xcu,cap);net.p32(out+0x10u,cnt);
        if(cnt)net.movs(p,arr,cnt*4u);
        net.p32(out+8u,p);net.call(0x523200u,{arr});eax=out;return true;}
    case 0x5665f0u:{   // an HMAC context (vtable 60A9E4): the hash 616348 registered (asserted, line 0x15), 573CA0(&+8, 536140(60AB14), a0, a1) (its error asserted with its text, line 0x1D); ret 8
        net.p32(ecx,0x60a9e4u);
        if(net.call(0x5361c0u,{0x616348u})==0xffffffffu)OR2_BD_ASSERT(0x60a9f0u,0x60ab20u,0x15u,0x5ea554u,0x60aa64u,0x60ab74u)
        const std::uint32_t h=net.call(0x536140u,{0x60ab14u});
        if(const std::uint32_t r=net.call(0x573ca0u,{ecx+8u,h,a(0),a(1)})){const std::uint32_t text=net.call(0x5720e0u,{r});
            N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60a9f0u,0x60ab20u,0x1du,0x5ea554u},M(0)),0x60aa64u,0x60aaf8u,text});}
        eax=ecx;return true;}
    case 0x579230u:{N::Frame L(net,0x10);const std::uint32_t x=a(0),m=a(1),k=a(2);   // as 579310 with a 574E00(t, a2) step (a2 != 1) instead of the 578E20 multiply (cdecl)
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        std::uint32_t bits=0;const std::int32_t n=net.i32(m);
        if(n){std::uint32_t top=net.u32(net.u32(m+0xcu)+std::uint32_t(n)*4u-4u);bits=std::uint32_t(n)*0x1cu-0x1cu;while(top){top>>=1;++bits;}}
        std::uint32_t e=net.call(0x578050u,{x,bits,L(0),x});
        while(!e){
            if(k!=1u){e=net.call(0x574e00u,{L(0),k,L(0)});if(e)break;}
            e=net.call(0x5750e0u,{x,L(0),x});if(e)break;
            if(net.call(0x574870u,{x,m})==0xffffffffu)break;
            net.call(0x5753e0u,{x,m,x});
            e=net.call(0x578050u,{x,bits,L(0),x});}
        net.call(0x574790u,{L(0)});eax=e;return true;}
    case 0x55f390u:   // a session's destructor (vtable 608DC8): the +68 / +64 helpers deleted, the reference +128 released, its lists, the base 55A9D0
        net.p32(ecx,0x608dc8u);
        if(const std::uint32_t o=net.u32(ecx+0x68u)){net.call(0x5622c0u,{},o);net.call(0x523200u,{o});}
        if(const std::uint32_t o=net.u32(ecx+0x64u)){net.call(0x561950u,{},o);net.call(0x523200u,{o});}
        if(const std::uint32_t r=net.u32(ecx+0x128u)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x128u))net.vcall(net.u32(ecx+0x128u),0,{1u});net.p32(ecx+0x128u,0);}}
        net.call(0x55f2e0u,{},ecx+0x94u);net.call(0x562c10u,{},ecx+0x80u);net.call(0x563370u,{},ecx+0x6cu);
        eax=net.call(0x55a9d0u,{},ecx);return true;
    case 0x5646e0u:{const std::uint32_t buf=a(0),len=a(1),list=ecx+4u;   // *a0 = +18, then every queued object's payload (slot 8) after it (asserted to fit a1, line 0x3D), each node dropped; the size; ret 8
        net.p32(buf,net.u32(ecx+0x18u));
        std::uint32_t w=4u;
        while(net.u32(ecx+0xcu)){
            const std::uint32_t p=net.call(0x5644b0u,{},list);
            w+=net.vcall(net.u32(p),8u,{buf+w,len-w});
            do{if(len<w)OR2_BD_ASSERT(0x609fd8u,0x609ff0u,0x3du,0x627e10u,0x6255d5u,0x60a040u)}while(net.u8(0x85dea4u));
            if(const std::uint32_t nd=net.u32(list)){
                net.p32(list,net.u32(nd+4u));
                if(nd==net.u32(list+4u))net.p32(list+4u,net.u32(nd+8u));else net.p32(net.u32(nd+4u)+8u,net.u32(nd+8u));
                net.call(0x55e5d0u,{},nd);net.call(0x523200u,{nd});net.p32(list+8u,net.u32(list+8u)-1u);}}
        eax=w;return true;}
    case 0x52d6e0u:{N::Frame L(net,0x10);   // unless busy (+10): 52CAD0(&tmp, [+8], a0, a1) result kept in +14 (a reference), the by-value a1 released, 52C440; AL; ret 8
        if(net.u32(ecx+0x10u)){eax=0;return true;}
        net.p32(L(0),a(1));
        const std::uint32_t p=net.call(0x52cad0u,{L(0),net.u32(ecx+8u),a(0),a(1)},ecx);
        const std::uint32_t f=ecx+0x14u;
        if(p!=f){const std::uint32_t r=net.u32(f);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
            net.p32(f,net.u32(p));if(net.u32(p))net.p32(net.u32(p)+4u,net.u32(net.u32(p)+4u)+1u);}
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)){net.vcall(r,0,{1u});net.p32(L(0),0);}}
        net.call(0x52c440u,{},ecx);eax=1u;return true;}
    case 0x55dcb0u:{const std::uint32_t r=a(1);   // a session-like constructor: 568F60(a0, a2, a3, a4), +1B0 / +1B4 = a2 / a3, +1B8 = the by-value reference a1, the +1BC map, registered with 55DC10's singleton (566F40); ret 0x14
        net.call(0x568f60u,{a(0),a(2),a(3),a(4)},ecx);
        net.p32(ecx+0x1b4u,a(3));net.p32(ecx+0x1b0u,a(2));net.p32(ecx+0x1b8u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.p32(ecx+0x1bcu+0x14u,0);net.call(0x55c9e0u,{4u,0x3f400000u},ecx+0x1bcu);
        net.p32(ecx+0x1d4u,0);net.p32(ecx+0x1d8u,0);net.p32(ecx+0x1dcu,0);
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.call(0x566f40u,{r},net.call(0x55dc10u));
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    // doubly-linked list insert of *a1 (4 / 8 bytes; bdAlloc 0xC / 0x10) before node a0, else at the +4 end (the end asserted when a0 has no prev, line 0x16B); ret 8
    case 0x569690u:case 0x564de0u:{
        const bool wide=pc==0x564de0u;const std::uint32_t pv=wide?8u:4u,nx=pv+4u;
        const std::uint32_t nd=net.call(0x5231d0u,{wide?0x10u:0xcu});
        if(nd){net.p32(nd,net.u32(a(1)));if(wide)net.p32(nd+4u,net.u32(a(1)+4u));}
        const std::uint32_t pos=a(0);
        if(pos){net.p32(nd+pv,net.u32(pos+pv));net.p32(nd+nx,pos);
            if(const std::uint32_t prev=net.u32(pos+pv)){net.p32(prev+nx,nd);net.p32(pos+pv,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
            do{if(pos!=net.u32(ecx+4u))OR2_BD_ASSERT(0x608230u,wide?0x60a138u:0x60b588u,0x16bu,0x627e10u,0x6255d5u,0x608608u)}while(net.u8(0x85dea4u));
            net.p32(ecx+4u,nd);net.p32(pos+pv,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
        net.p32(nd+pv,0);net.p32(nd+nx,net.u32(ecx+4u));
        if(const std::uint32_t h=net.u32(ecx+4u)){net.p32(h+pv,nd);eax=net.u32(ecx+8u)+1u;net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
        eax=net.u32(ecx+8u)+1u;net.p32(ecx,nd);net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
    case 0x576650u:{const std::uint32_t b=a(0),radix=a(2);std::uint32_t s=a(1);   // a bignum parsed from the text a1 in radix a2 (2..64; digits 7351D4, toupper 5822D2 below 36): 0 or -3 (cdecl)
        if(std::int32_t(radix)<2||std::int32_t(radix)>0x40){eax=0xfffffffdu;return true;}
        std::uint32_t sign=0;if(net.u8(s)==0x2du){++s;sign=1u;}
        net.call(0x575070u,{b});
        for(std::uint32_t c=net.u8(s);c;c=net.u8(++s)){
            std::uint32_t ch=c;if(std::int32_t(radix)<0x24)ch=net.call(0x5822d2u,{std::uint32_t(std::int32_t(std::int8_t(c)))})&0xffu;
            std::uint32_t d=0;while(d<0x40u&&net.u8(net.u32(0x7351d4u)+d)!=ch)++d;
            if(std::int32_t(d)>=std::int32_t(radix))break;
            eax=net.call(0x574e00u,{b,radix,b});if(eax)return true;
            eax=net.call(0x575c50u,{b,d,b});if(eax)return true;}
        if(net.u32(b))net.p32(b+8u,sign);
        eax=0;return true;}
    case 0x5615e0u:{const std::uint32_t st=net.u32(ecx+0x60u);   // a state step telling every +50 listener: 1 -> slot 4, state 2; 3 -> slot 0xC, state 4
        if(st!=1u&&st!=3u){eax=st-3u;return true;}
        for(std::uint32_t i=0;i<net.u32(ecx+0x58u);++i){
            net.p32(ecx+4u,net.u32(ecx+4u)+1u);
            const std::uint32_t e=net.call(0x55aed0u,{i},ecx+0x50u);
            eax=net.vcall(net.u32(e),st==1u?4u:0xcu,{ecx});}
        net.p32(ecx+0x60u,st==1u?2u:4u);return true;}
    case 0x567060u:{const std::uint32_t key=a(0),out=a(1);   // the map's entry whose object (+C address) equals a0 (524F00): its reference into *a1; AL; ret 8
        std::uint32_t nd=0;bool found=false;
        if(net.u32(ecx+4u)){std::uint32_t i=0;while(i<net.u32(ecx+8u)&&!net.u32(net.u32(ecx+0x14u)+i*4u))++i;nd=net.u32(net.u32(ecx+0x14u)+i*4u);}
        while(nd&&!found){
            if(net.call(0x524f00u,{key},net.u32(nd)+0xcu)&0xffu){found=true;
                if(nd!=out){const std::uint32_t r=net.u32(out);
                    if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(out))net.vcall(net.u32(out),0,{1u});}
                    net.p32(out,net.u32(nd));if(net.u32(nd))net.p32(net.u32(nd)+4u,net.u32(net.u32(nd)+4u)+1u);}}
            if(net.u32(nd+8u)){nd=net.u32(nd+8u);continue;}
            const std::uint32_t h=net.call(0x524370u,{},net.u32(nd+4u)),cap=net.u32(ecx+8u);
            std::uint32_t i=(h&(cap-1u))+1u;nd=0;
            for(;i<cap;++i)if(net.u32(net.u32(ecx+0x14u)+i*4u)){nd=net.u32(net.u32(ecx+0x14u)+i*4u);break;}
            if(!nd)break;}
        eax=found?1u:0u;return true;}
    // unless busy (+10): 52C630 / 52C8A0(&tmp, [+8], a0, a1, a2) result kept in +14 (a reference), the by-value a2 released, 52C440; AL; ret 0xC
    case 0x52d500u:case 0x52d5f0u:{N::Frame L(net,0x10);
        if(net.u32(ecx+0x10u)){eax=0;return true;}
        net.p32(L(0),a(2));
        const std::uint32_t p=net.call(pc==0x52d500u?0x52c630u:0x52c8a0u,{L(0),net.u32(ecx+8u),a(0),a(1),a(2)},ecx);
        const std::uint32_t f=ecx+0x14u;
        if(p!=f){const std::uint32_t r=net.u32(f);
            if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
            net.p32(f,net.u32(p));if(net.u32(p))net.p32(net.u32(p)+4u,net.u32(net.u32(p)+4u)+1u);}
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)){net.vcall(r,0,{1u});net.p32(L(0),0);}}
        net.call(0x52c440u,{},ecx);eax=1u;return true;}
    case 0x567ce0u:{const std::uint32_t key=a(0);   // map insert (*a1) keyed by the address a0 (hash 525050, equality 524F00; copied by 524EA0) unless present (AL = 0); grown (568450); ret 8
        const std::uint32_t h=net.call(0x525050u,{},key);
        std::uint32_t idx=h&(net.u32(ecx+4u)-1u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+0xcu))
            if(net.call(0x524f00u,{nd+4u},key)&0xffu){eax=0;return true;}
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x568450u,{net.u32(ecx+4u)*2u},ecx);idx=h&(net.u32(ecx+4u)-1u);}
        net.p32(ecx,net.u32(ecx)+1u);
        const std::uint32_t nd=net.call(0x5231d0u,{0x10u});
        if(nd){const std::uint32_t head=net.u32(net.u32(ecx+0x10u)+idx*4u);
            net.p32(nd,net.u32(a(1)));net.call(0x524ea0u,{key},nd+4u);net.p32(nd+0xcu,head);}
        net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=1u;return true;}
    case 0x574e00u:{const std::uint32_t x=a(0),k=a(1),y=a(2);   // bignum a2 = a0 * a1 (a 32-bit factor; 28-bit words, 64-bit products via _allmul) (cdecl)
        if(net.i32(y+4u)<net.i32(x)+1){eax=net.call(0x574a80u,{y,net.u32(x)+1u});if(eax)return true;}
        const std::int32_t old=net.i32(y);
        net.p32(y+8u,net.u32(x+8u));
        const std::uint32_t s=net.u32(x+0xcu),d=net.u32(y+0xcu);
        std::uint32_t carry=0;std::int32_t i=0;
        for(;i<net.i32(x);++i){const std::uint64_t p=std::uint64_t(net.u32(s+std::uint32_t(i)*4u))*k+carry;
            net.p32(d+std::uint32_t(i)*4u,std::uint32_t(p)&0xfffffffu);carry=std::uint32_t(p>>28);}
        net.p32(d+std::uint32_t(i)*4u,carry);
        for(++i;i<old;++i)net.p32(d+std::uint32_t(i)*4u,0);
        net.p32(y,net.u32(x)+1u);
        while(net.i32(y)>0&&!net.u32(net.u32(y+0xcu)+net.u32(y)*4u-4u))net.p32(y,net.u32(y)-1u);
        if(!net.u32(y))net.p32(y+8u,0);
        eax=0;return true;}
    // reference lists: insert of a copy of the reference *a1 (bdAlloc 0xC) before node a0, else at the +4 end (asserted, line 0x16B); ret 8
    case 0x55cf20u:case 0x562ac0u:case 0x564510u:{
        const std::uint32_t expr=pc==0x55cf20u?0x608578u:pc==0x562ac0u?0x609b48u:0x609f50u;
        const std::uint32_t nd=net.call(0x5231d0u,{0xcu});
        if(nd){const std::uint32_t r=net.u32(a(1));net.p32(nd,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);}
        const std::uint32_t pos=a(0);
        if(pos){net.p32(nd+4u,net.u32(pos+4u));net.p32(nd+8u,pos);
            if(const std::uint32_t prev=net.u32(pos+4u)){net.p32(prev+8u,nd);net.p32(pos+4u,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
            do{if(pos!=net.u32(ecx+4u))OR2_BD_ASSERT(0x608230u,expr,0x16bu,0x627e10u,0x6255d5u,0x608608u)}while(net.u8(0x85dea4u));
            net.p32(ecx+4u,nd);net.p32(pos+4u,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
        net.p32(nd+4u,0);net.p32(nd+8u,net.u32(ecx+4u));
        if(const std::uint32_t h=net.u32(ecx+4u)){net.p32(h+4u,nd);eax=net.u32(ecx+8u)+1u;net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
        eax=net.u32(ecx+8u)+1u;net.p32(ecx,nd);net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
    case 0x531120u:   // destructor (vtable 5EC878): the +30 helper deleted, +B0 / +5C members, the +50 array, the +34 map, the reference +2C, the base 494690 (+4)
        net.p32(ecx,0x5ec878u);
        if(const std::uint32_t o=net.u32(ecx+0x30u)){net.call(0x5656c0u,{},o);net.call(0x523200u,{o});net.p32(ecx+0x30u,0);}
        net.call(0x433a00u,{},ecx+0xb0u);net.call(0x5335c0u,{},ecx+0x5cu);
        net.call(0x523200u,{net.u32(ecx+0x50u)});net.p32(ecx+0x50u,0);net.p32(ecx+0x58u,0);net.p32(ecx+0x54u,0);
        net.call(0x52fcd0u,{},ecx+0x34u);net.call(0x523200u,{net.u32(ecx+0x44u)});
        if(const std::uint32_t r=net.u32(ecx+0x2cu)){net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(net.u32(ecx+0x2cu))net.vcall(net.u32(ecx+0x2cu),0,{1u});net.p32(ecx+0x2cu,0);}}
        eax=net.call(0x494690u,{},ecx+4u);return true;
    // maps rehashed to 5253D0(a0) buckets (load +8 -> +C): each node reinserted (insert(node+4, node)), destroyed and freed; ret 4
    case 0x532df0u:case 0x55d0c0u:case 0x567240u:case 0x568450u:{
        const std::uint32_t ins=pc==0x532df0u?0x532d20u:pc==0x55d0c0u?0x55d010u:pc==0x567240u?0x567150u:0x567ce0u;
        const std::uint32_t dtor=pc==0x532df0u?0x5319d0u:pc==0x568450u?0x5358c0u:0x55cab0u;
        const std::uint32_t nx=pc==0x532df0u||pc==0x568450u?0xcu:8u;
        const std::uint32_t old=net.u32(ecx+0x10u),oldcap=net.u32(ecx+4u);
        const std::uint32_t nc=net.call(0x5253d0u,{a(0)});
        eax=nc;if(nc<=net.u32(ecx+4u))return true;
        net.p32(ecx+4u,nc);
        {float load;const std::uint32_t lb=net.u32(ecx+8u);std::memcpy(&load,&lb,4);
         net.p32(ecx+0xcu,std::uint32_t(std::int64_t(double(nc)*double(load))));}
        const std::uint32_t b=net.call(0x5231d0u,{nc*4u});net.p32(ecx+0x10u,b);net.p32(ecx,0);
        for(std::uint32_t k=0;k<net.u32(ecx+4u)*4u;k+=4)net.p32(b+k,0);
        for(std::uint32_t i=0;i<oldcap;++i)
            for(std::uint32_t nd=net.u32(old+i*4u);nd;){
                net.call(ins,{nd+4u,nd},ecx);const std::uint32_t next=net.u32(nd+nx);
                net.call(dtor,{},nd);net.call(0x523200u,{nd});nd=next;}
        eax=net.call(0x523200u,{old});return true;}
    case 0x56c460u:{N::Frame L(net,0x10);const std::uint32_t r=net.u32(a(4));   // a connection's constructor (vtable 60C16C): +8..+10 = a0..a2, the address a3 at +2C, +34 = the reference *a4, timers, sockets, reset (56C3E0), the 16 random bytes 85EBAC once; ret 0x14
        net.p32(ecx+8u,a(0));net.p32(ecx+0xcu,a(1));net.call(0x524ea0u,{a(3)},ecx+0x2cu);
        net.p32(ecx,0x60c16cu);net.p32(ecx+0x10u,a(2));
        net.p32(ecx+0x34u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.p32(ecx+0x38u,0);net.call(0x565b80u,{},ecx+0x40u);net.call(0x5664b0u,{},ecx+0x50u);net.p8(ecx+0x54u,0);
        net.call(0x5664b0u,{},ecx+0x58u);net.p8(ecx+0x5cu,0);net.call(0x566230u,{0xffffffffu},ecx+0x64u);
        net.p32(L(0),a(0));net.call(0x566230u,{0xffffffffu},L(0));net.call(0x58e790u,{L(0)},ecx+0x68u);
        net.p32(ecx+0x70u,0);net.call(0x56c3e0u,{},ecx);
        if(!net.u8(0x85ebbcu)){net.call(0x525a10u,{0x85ebacu,0x10u},net.call(0x5242d0u,{0x85ebacu,0x10u}));net.p8(0x85ebbcu,1u);}
        eax=ecx;return true;}
    case 0x56e180u:{   // the map rehashed (as 532DF0) with keys at +40 (insert 56E080, destructor 567E80, next +44); ret 4
        const std::uint32_t old=net.u32(ecx+0x10u),oldcap=net.u32(ecx+4u);
        const std::uint32_t nc=net.call(0x5253d0u,{a(0)});
        eax=nc;if(nc<=net.u32(ecx+4u))return true;
        net.p32(ecx+4u,nc);
        {float load;const std::uint32_t lb=net.u32(ecx+8u);std::memcpy(&load,&lb,4);
         net.p32(ecx+0xcu,std::uint32_t(std::int64_t(double(nc)*double(load))));}
        const std::uint32_t b=net.call(0x5231d0u,{nc*4u});net.p32(ecx+0x10u,b);net.p32(ecx,0);
        for(std::uint32_t k=0;k<net.u32(ecx+4u)*4u;k+=4)net.p32(b+k,0);
        for(std::uint32_t i=0;i<oldcap;++i)
            for(std::uint32_t nd=net.u32(old+i*4u);nd;){
                net.call(0x56e080u,{nd+0x40u,nd},ecx);const std::uint32_t next=net.u32(nd+0x44u);
                net.call(0x567e80u,{},nd);net.call(0x523200u,{nd});nd=next;}
        eax=net.call(0x523200u,{old});return true;}
    case 0x567150u:{const std::uint32_t key=a(0);   // map insert (*a1, *a0) keyed by the object *a0 (hash 524370) unless present (AL = 0); grown (567240); ret 8
        const std::uint32_t h=net.call(0x524370u,{},net.u32(key));
        std::uint32_t idx=h&(net.u32(ecx+4u)-1u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+8u)){
            const std::uint32_t v=net.call(0x524370u,{},net.u32(nd+4u));
            if(net.call(0x524370u,{},net.u32(key))==v){eax=0;return true;}}
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x567240u,{net.u32(ecx+4u)*2u},ecx);idx=h&(net.u32(ecx+4u)-1u);}
        net.p32(ecx,net.u32(ecx)+1u);
        const std::uint32_t nd=net.call(0x5231d0u,{0xcu});
        if(nd){const std::uint32_t head=net.u32(net.u32(ecx+0x10u)+idx*4u);
            const std::uint32_t v=net.u32(a(1));net.p32(nd,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);
            const std::uint32_t k=net.u32(key);net.p32(nd+4u,k);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
            net.p32(nd+8u,head);}
        net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=1u;return true;}
    case 0x525050u:{N::Frame L(net,0x550);   // an address's hash: serialized (524E20, then its WORD +4 by 525AD0, asserted line 0x80), h = h * 31 + byte over the bytes
        bool ok;
        do{net.p32(L(0),0);
            ok=(net.call(0x524e20u,{L(0x18),0x530u,0,L(0)},ecx)&0xffu)!=0;
            if(ok){net.p32(L(4),net.u16(ecx+4u));ok=(net.call(0x525ad0u,{L(0x18),0x530u,net.u32(L(0)),L(0),L(4),2u})&0xffu)!=0;}
            if(!ok){net.p32(L(0),0);OR2_BD_ASSERT(0x5eaaccu,0x5eaae8u,0x80u,0x627e10u,0x6255d5u,0x5eab1cu)}
        }while(net.u8(0x85dea4u));
        std::uint32_t h=0;
        for(std::uint32_t i=0;i<net.u32(L(0));++i)h=h*0x1fu+net.u8(L(0x18)+i);
        eax=h;return true;}
    case 0x526c20u:   // a lobby's teardown: the +2C session told (slot 0x18, 55ABE0) and released, the +4 object deleted, the six helpers +8 / +14 / +18 / +20 / +1C / +24 destroyed (49A650) and freed
        net.vcall(net.u32(ecx+0x2cu),0x18u);net.call(0x55abe0u,{ecx},net.u32(ecx+0x2cu));
        if(const std::uint32_t r=net.u32(ecx+0x2cu)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0x2cu))net.vcall(net.u32(ecx+0x2cu),0,{1u});}
        net.p32(ecx+0x2cu,0);
        if(const std::uint32_t o=net.u32(ecx+4u)){net.vcall(o,0,{1u});net.p32(ecx+4u,0);}
        for(const std::uint32_t f:{8u,0x14u,0x18u,0x20u,0x1cu,0x24u})
            if(const std::uint32_t o=net.u32(ecx+f)){net.call(0x49a650u,{},o);net.call(0x523200u,{o});net.p32(ecx+f,0);}
        net.p32(ecx+0x28u,0);eax=0;return true;
    case 0x52b410u:{N::Frame L(net,0x40);   // a request: a 0 type-3 byte, the typed 32-bit a0, the typed 64-bit a1:a2, sent through [this]'s 52E620(&task, 4, 3, &stream): [+4] = its result; the task; ret 0xC
        net.p32(L(0),0);net.p32(L(4),0);
        net.call(0x523a50u,{0,1u},L(0x10));
        net.call(0x523cd0u,{3u},L(0x10));net.call(0x5236e0u,{L(0),8u},L(0x10));
        net.call(0x523cd0u,{7u},L(0x10));net.p32(L(8),a(0));net.call(0x5236e0u,{L(8),0x20u},L(0x10));
        net.call(0x523cd0u,{0xau},L(0x10));net.p32(L(8),a(1));net.p32(L(0xc),a(2));net.call(0x5236e0u,{L(8),0x40u},L(0x10));
        net.p32(L(4),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(4),4u,3u,L(0x10)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(4));net.call(0x523520u,{},L(0x10));eax=r;return true;}
    case 0x5306f0u:{const std::uint32_t s=a(0);   // assignment of an address array (4-byte items; 458790 copies, 52FE50 indexes, 524CF0 destroys, 530570 shrinks); ret 4
        if(s==ecx){eax=ecx;return true;}
        const std::uint32_t n=net.u32(s+8u);
        if(n>net.u32(ecx+4u)){
            net.call(0x4943d0u,{},ecx);
            const std::uint32_t p=net.call(0x5231d0u,{net.u32(s+4u)<<2});
            net.call(0x458790u,{p,net.u32(s),n},ecx);
            net.p32(ecx,p);eax=net.u32(s+4u);net.p32(ecx+8u,n);net.p32(ecx+4u,eax);return true;}
        const std::uint32_t cur=net.u32(ecx+8u);
        if(n>cur){
            for(std::uint32_t i=0;i<net.u32(ecx+8u);++i)net.p32(net.u32(ecx)+i*4u,net.u32(net.call(0x52fe50u,{i},s)));
            const std::uint32_t c2=net.u32(ecx+8u);
            eax=net.call(0x458790u,{net.u32(ecx)+c2*4u,net.u32(s)+c2*4u,n-c2},ecx);net.p32(ecx+8u,n);return true;}
        for(std::uint32_t i=0;i<n;++i)net.p32(net.u32(ecx)+i*4u,net.u32(net.call(0x52fe50u,{i},s)));
        for(std::uint32_t i=n,at=net.u32(ecx)+n*4u;i<net.u32(ecx+8u);++i,at+=4u)net.call(0x524cf0u,{},at);
        net.p32(ecx+8u,n);eax=net.call(0x530570u,{0},ecx);return true;}
    case 0x57fda0u:{const std::uint32_t i=a(0),key=a(1),ctx=a(6);   // cipher a0 keyed for a mode: init (85F0E8)(a2, a3, a4, &+110), a6 = (a0, size 85F0E0, +C = a5, +8 = 0, the key a1), then (85F0EC)(+10, +90, +110) (cdecl)
        if(!key)net.call(0x536d60u,{0x735620u,0x735604u,0x2fu});
        if(!a(2))net.call(0x536d60u,{0x735648u,0x73562cu,0x30u});
        if(!ctx)net.call(0x536d60u,{0x735670u,0x735654u,0x31u});
        eax=net.call(0x57f1f0u,{i});if(eax)return true;
        eax=net.call(net.u32(0x85f0e8u+i*0x4cu),{a(2),a(3),a(4),ctx+0x110u});if(eax)return true;
        net.p32(ctx+4u,net.u32(0x85f0e0u+i*0x4cu));net.p32(ctx+0xcu,a(5));net.p32(ctx,i);net.p32(ctx+8u,0);
        for(std::int32_t k=0;k<net.i32(ctx+4u);++k)net.p8(ctx+0x10u+std::uint32_t(k),net.u8(key+std::uint32_t(k)));
        net.call(net.u32(0x85f0ecu+net.u32(ctx)*0x4cu),{ctx+0x10u,ctx+0x90u,ctx+0x110u});eax=0;return true;}
    case 0x564fb0u:{const std::uint32_t buf=a(0);   // a packet: 564D40's header, BYTE +10, WORD 0, (a gap), WORD +14, dword +24, WORD +20 (count), WORD 0, then each queued (+18) entry's two WORDs (5616D0), the node dropped; the size; ret 8
        std::uint32_t w=net.call(0x564d40u,{buf,a(1)},ecx);
        net.p8(buf+w,net.u8(ecx+0x10u));++w;
        net.p16(buf+w,0);w+=3u;
        net.p16(buf+w,net.u16(ecx+0x14u));w+=2u;
        net.p32(buf+w,net.u32(ecx+0x24u));w+=4u;
        net.p16(buf+w,net.u16(ecx+0x20u));w+=2u;
        net.p16(buf+w,0);w+=2u;
        const std::uint32_t list=ecx+0x18u;
        while(net.u32(ecx+0x20u)){
            const std::uint32_t p=net.call(0x5616d0u,{},list);
            net.p16(buf+w,net.u16(p));net.p16(buf+w+2u,net.u16(p+4u));w+=4u;
            if(const std::uint32_t nd=net.u32(list)){
                net.p32(list,net.u32(nd+8u));
                if(nd==net.u32(list+4u))net.p32(list+4u,net.u32(nd+0xcu));else net.p32(net.u32(nd+8u)+0xcu,net.u32(nd+0xcu));
                net.call(0x523200u,{nd});net.p32(list+8u,net.u32(list+8u)-1u);}}
        eax=w;return true;}
    case 0x566080u:{N::Frame L(net,0x1140);   // a keyed cipher (572800 named 60A7B8, keyed by 572740(a2, a0, a1, 0)) run over a3 / a4 into *a5 (572880): AL; errors asserted (lines 0x5D / 0x6B); stdcall, ret 0x18
        if(net.call(0x572740u,{net.call(0x572800u,{0x60a7b8u}),a(2),a(0),a(1),0,L(0)})){
            OR2_BD_ASSERT(0x60a6dcu,0x60a7c0u,0x5du,0x5ea554u,0x60a794u,0x60a7a0u) eax&=0xffffff00u;return true;}
        if(net.call(0x572880u,{a(3),a(4),net.u32(a(5)),L(0)})){
            OR2_BD_ASSERT(0x60a6dcu,0x60a7c0u,0x6bu,0x5ea554u,0x60a794u,0x60a85cu) eax&=0xffffff00u;return true;}
        eax=1u;return true;}
    // 52F0A0(a copy of the stream a0), then typed 64-bit fields into +28 / +70, each followed by 52B9F0(+30 / +78, 0x40); a0 released; AL; ret 4
    case 0x5292b0u:case 0x52f780u:{const std::uint32_t st=a(0);bool ok=false;
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52f0a0u,{st},ecx)&0xffu){
            auto rd=[&](std::uint32_t dst){return (net.call(0x523580u,{0xau},st)&0xffu)&&(net.call(0x523300u,{dst,0x40u},st)&0xffu);};
            ok=rd(ecx+0x28u)&&(net.call(0x52b9f0u,{ecx+0x30u,0x40u},st)&0xffu)&&rd(ecx+0x70u)&&(net.call(0x52b9f0u,{ecx+0x78u,0x40u},st)&0xffu);}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52b320u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, typed 32-bit a1, typed 64-bit a2:a3, sent through [this]'s 52E620(&task, 4, 2, &stream): [+4] = its result; the task; ret 0x10
        net.p32(L(0),0);net.p32(L(0x38),a(0));
        net.call(0x523a50u,{0,1u},L(0xc));
        net.call(0x523cd0u,{3u},L(0xc));net.call(0x5236e0u,{L(0x38),8u},L(0xc));
        net.call(0x523cd0u,{7u},L(0xc));net.p32(L(0x38),a(1));net.call(0x5236e0u,{L(0x38),0x20u},L(0xc));
        net.call(0x523cd0u,{0xau},L(0xc));net.p32(L(4),a(2));net.p32(L(8),a(3));net.call(0x5236e0u,{L(4),0x40u},L(0xc));
        net.p32(ecx+4u,net.call(0x52e620u,{L(0),4u,2u,L(0xc)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(0xc));eax=r;return true;}
    case 0x530600u:{const std::uint32_t cur=net.u32(ecx+4u);   // the next batch of the tree list: from the cursor's successor the nodes gathered into the +8 array; the cursor becomes the last gathered (popped, 530030 / 530090); the previous cursor
        eax=cur;if(!net.u32(ecx)||!cur)return true;
        net.p32(ecx+4u,net.u32(cur+8u));
        if(net.u32(cur+8u)!=net.u32(ecx)+4u){
            do{const std::uint32_t cap=net.u32(ecx+0xcu);
                if(net.u32(ecx+0x10u)==cap){const std::uint32_t nc=cap+(cap<1u?1u:cap);
                    const std::uint32_t p=net.call(0x5231d0u,{nc*4u});
                    if(net.u32(ecx+0x10u))net.movs(p,net.u32(ecx+8u),net.u32(ecx+0x10u)*4u);
                    net.call(0x523200u,{net.u32(ecx+8u)});net.p32(ecx+8u,p);net.p32(ecx+0xcu,nc);}
                net.p32(net.u32(ecx+8u)+net.u32(ecx+0x10u)*4u,net.u32(ecx+4u));net.p32(ecx+0x10u,net.u32(ecx+0x10u)+1u);
                net.p32(ecx+4u,net.u32(net.u32(ecx+4u)+4u));
            }while(net.u32(ecx+4u)!=net.u32(ecx)+4u);}
        const std::uint32_t n=net.u32(ecx+0x10u);
        if(!n){net.p32(ecx+4u,0);eax=cur;return true;}
        net.p32(ecx+4u,net.u32(net.call(0x530030u,{n-1u},ecx+8u)));
        if(const std::uint32_t c=net.u32(ecx+0x10u)){net.p32(ecx+0x10u,c-1u);net.call(0x530090u,{0},ecx+8u);}
        eax=cur;return true;}
    case 0x534b50u:{N::Frame L(net,0x560);   // +30 = 1, the +38 timer, logged (line 0x63); a packet built (535BA0 / 535BC0, asserted line 0x68) and sent ([+8] slot 0x10 on &+10): AL = all bytes went
        net.p32(ecx+0x30u,1u);net.call(0x565af0u,{},ecx+0x38u);
        OR2_BD_ASSERT(0x5ecf48u,0x5ecf70u,0x63u,0x5ea764u,0x5ecfb0u,0x5ecfc0u)
        net.call(0x535ba0u,{0},L(4));
        do{net.p32(L(0),0);
            if(!(net.call(0x535bc0u,{L(0x1c),0x530u,0,L(0)},L(4))&0xffu))OR2_BD_ASSERT(0x5ecf48u,0x5ecf70u,0x68u,0x627e10u,0x6255d5u,0x5ecf28u)
        }while(net.u8(0x85dea4u));
        const std::uint32_t pos=net.u32(L(0));
        eax=net.vcall(ecx+8u,0x10u,{ecx+0x10u,L(0x1c),pos})==pos?1u:0u;return true;}
    case 0x5753e0u:{const std::uint32_t x=a(0),y=a(1),r=a(2);   // bignum magnitude subtract a2 = a0 - a1 (|a0| >= |a1|; 28-bit words, trimmed) (cdecl)
        const std::int32_t n=net.i32(x);
        if(net.i32(r+4u)<n){eax=net.call(0x574a80u,{r,std::uint32_t(n)});if(eax)return true;}
        const std::int32_t old=net.i32(r);net.p32(r,std::uint32_t(n));
        const std::uint32_t A=net.u32(x+0xcu),B=net.u32(y+0xcu),D=net.u32(r+0xcu);
        std::uint32_t borrow=0;std::int32_t i=0;const std::int32_t m=net.i32(y);
        for(;i<m;++i){const std::uint32_t v=net.u32(A+std::uint32_t(i)*4u)-net.u32(B+std::uint32_t(i)*4u)-borrow;
            net.p32(D+std::uint32_t(i)*4u,v&0xfffffffu);borrow=v>>31;}
        if(m<0)i=0;
        for(;i<n;++i){const std::uint32_t v=net.u32(A+std::uint32_t(i)*4u)-borrow;net.p32(D+std::uint32_t(i)*4u,v&0xfffffffu);borrow=v>>31;}
        for(std::int32_t j=net.i32(r);j<old;++j)net.p32(D+std::uint32_t(j)*4u,0);
        while(net.i32(r)>0&&!net.u32(net.u32(r+0xcu)+net.u32(r)*4u-4u))net.p32(r,net.u32(r)-1u);
        if(!net.u32(r))net.p32(r+8u,0);
        eax=0;return true;}
    // a packet header read at *a2 of a0 (564CC0), BYTE -> +14, a WORD length, a byte, WORD -> +18, then the payload in a new 55C790 record (+10, a reference; a3 / a4 for 563150); AL = 564CC0's; ret 0xC / 0x14
    case 0x563060u:case 0x563150u:{const std::uint32_t buf=a(0),pos=a(2);
        const std::uint32_t ok=net.call(0x564cc0u,{buf,a(1),pos},ecx)&0xffu;
        net.p32(ecx+0x14u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+1u);
        const std::uint32_t len=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+2u);
        const std::uint32_t b=net.u8(buf+net.u32(pos));net.p32(pos,net.u32(pos)+1u);
        net.p16(ecx+0x18u,net.u16(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+2u);
        std::uint32_t nd=net.call(0x5231d0u,{0x14u});
        if(nd)nd=net.call(0x55c790u,{(a(1)&0xffffff00u)|b,buf+net.u32(pos),len,1u,pc==0x563150u?a(3):0u,pc==0x563150u?a(4):0u},nd);
        if(const std::uint32_t r=net.u32(ecx+0x10u)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0x10u))net.vcall(net.u32(ecx+0x10u),0,{1u});}
        net.p32(ecx+0x10u,nd);if(nd)net.p32(nd+4u,net.u32(nd+4u)+1u);
        net.p32(pos,net.u32(pos)+len);eax=(len&0xff00u)|ok;return true;}   // movzx eax,(the length) then mov al,ok
    case 0x565750u:{N::Frame L(net,0x10);const std::uint32_t buf=a(1);   // a 0x82-byte signature of a0's +4 by the key +4 (5713C0; its error asserted with its text, line 0x5F), zero padded: AL; ret 8
        net.p32(L(0),0x82u);
        if(const std::uint32_t r=net.call(0x5713c0u,{ecx+4u,a(0)+4u,buf,L(0)})){const std::uint32_t text=net.call(0x5720e0u,{r});
            N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60a388u,0x60a450u,0x5fu,0x5ea6b8u},M(0)),0x60a3f0u,0x60a49cu,text});
            eax=0;return true;}
        const std::uint32_t len=net.u32(L(0));
        if(len<0x82u)for(std::uint32_t k=len;k<0x82u;++k)net.p8(buf+k,0);
        do{if(net.u32(L(0))>0x82u)OR2_BD_ASSERT(0x60a388u,0x60a450u,0x6bu,0x627e10u,0x6255d5u,0x60a418u)}while(net.u8(0x85dea4u));
        eax=1u;return true;}
    case 0x56b680u:{N::Frame L(net,0x560);   // a message (56F7D0 header: WORD +60, *a1) written (56F800, asserted line 0x370) and sent ([+8] slot 0x10 to a0), logged (line 0x374); ret 8
        net.call(0x56f7d0u,{net.u16(ecx+0x60u),net.u32(a(1))},L(4));
        do{
            if(!(net.call(0x56f800u,{L(0x24),0x530u,0,L(0)},L(4))&0xffu))OR2_BD_ASSERT(0x60bb6cu,0x60be40u,0x370u,0x627e10u,0x6255d5u,0x5ecf28u)
        }while(net.u8(0x85dea4u));
        net.vcall(net.u32(ecx+8u),0x10u,{a(0),L(0x24),net.u32(L(0))});
        {N::Frame M(net,0x10);eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60be40u,0x374u,0x5ea764u},M(0)),0x60bbd4u,0x60be24u,net.u32(a(1))});}
        return true;}
    case 0x560cb0u:{const std::uint32_t st=net.u32(ecx+0xc0u);   // closing a session in state 5 / 7: logged (lines 0x4AD / 0x4B4), 560040, slot 0x1C, the +100 timer stopped; AL; other states logged (line 0x4BB), AL = 0; ret 4
        if(st!=5u&&st!=7u){N::Frame M(net,0x10);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x6094a8u,0x4bbu,0x5ea764u},M(0)),0x607f64u,0x609504u,st});eax=0;return true;}
        OR2_BD_ASSERT(0x6087e8u,0x6094a8u,st==5u?0x4adu:0x4b4u,0x5ea764u,0x607f64u,st==5u?0x609468u:0x609488u)
        net.call(0x560040u,{},ecx);net.vcall(ecx,0x1cu);net.call(0x565b20u,{},ecx+0x100u);eax=1u;return true;}
    case 0x5355d0u:{   // a listener (vtable 5ED1FC): socket helper +8 (5653F0), the address a0 at +10, addresses, a timer; the socket opened (slot 4(1)) and bound to a random port > 0x400 (slot 0xC) until it works; else asserted (line 0x56); ret 4
        net.p32(ecx,0x5ed1fcu);net.call(0x5653f0u,{},ecx+8u);net.call(0x524ea0u,{a(0)},ecx+0x10u);
        net.call(0x524e80u,{},ecx+0x18u);net.call(0x524e80u,{},ecx+0x20u);
        net.p8(ecx+0x2cu,0);net.p32(ecx+0x30u,0);net.p8(ecx+0x34u,0);net.call(0x565b80u,{},ecx+0x38u);
        const bool open=(net.vcall(ecx+8u,4u,{1u})&0xffu)!=0;
        for(;;){std::uint32_t port=net.call(0x525a30u,{},net.call(0x5242d0u,{}));
            if((port&0xffffu)<=0x400u)port+=0x401u;
            if(!open){OR2_BD_ASSERT(0x5ecf48u,0x5ed248u,0x56u,0x5ea6b8u,0x5ecfb0u,0x5ed29cu) break;}
            if(net.vcall(ecx+8u,0xcu,{port}))break;}
        eax=ecx;return true;}
    case 0x55f070u:{   // list insert of a {reference, byte} value *a1 (bdAlloc 0x10; prev +8, next +C) before node a0, else at the +4 end (asserted, line 0x16B); ret 8
        const std::uint32_t nd=net.call(0x5231d0u,{0x10u});
        if(nd){const std::uint32_t r=net.u32(a(1));net.p32(nd,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.p8(nd+4u,net.u8(a(1)+4u));}
        const std::uint32_t pos=a(0);
        if(pos){net.p32(nd+8u,net.u32(pos+8u));net.p32(nd+0xcu,pos);
            if(const std::uint32_t prev=net.u32(pos+8u)){net.p32(prev+0xcu,nd);net.p32(pos+8u,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
            do{if(pos!=net.u32(ecx+4u))OR2_BD_ASSERT(0x608230u,0x608bd0u,0x16bu,0x627e10u,0x6255d5u,0x608608u)}while(net.u8(0x85dea4u));
            net.p32(ecx+4u,nd);net.p32(pos+8u,nd);net.p32(ecx+8u,net.u32(ecx+8u)+1u);eax=0;return true;}
        net.p32(nd+8u,0);net.p32(nd+0xcu,net.u32(ecx+4u));
        if(const std::uint32_t h=net.u32(ecx+4u)){net.p32(h+8u,nd);eax=net.u32(ecx+8u)+1u;net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
        eax=net.u32(ecx+8u)+1u;net.p32(ecx,nd);net.p32(ecx+4u,nd);net.p32(ecx+8u,eax);return true;}
    case 0x565840u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),lenp=a(1);   // 5710A0(a0, &len, 1, &+4) (an error asserts, line 0x77, AL = 0); the 0x8C-byte block zero padded, *a1 = 0x8C (asserted, line 0x83): AL; ret 8
        net.p32(L(0),net.u32(lenp));
        if(net.call(0x5710a0u,{buf,L(0),1u,ecx+4u})){
            do OR2_BD_ASSERT(0x60a388u,0x60a4f0u,0x77u,0x627e10u,0x6255d5u,0x60a534u) while(net.u8(0x85dea4u));
            eax=0;return true;}
        const std::uint32_t len=net.u32(L(0));net.p32(lenp,len);
        if(len<0x8cu)for(std::uint32_t k=len;k<0x8cu;++k)net.p8(buf+k,0);
        do{if(net.u32(lenp)>0x8cu)OR2_BD_ASSERT(0x60a388u,0x60a4f0u,0x83u,0x627e10u,0x6255d5u,0x60a4c8u)}while(net.u8(0x85dea4u));
        net.p32(lenp,0x8cu);eax=1u;return true;}
    case 0x5282b0u:{N::Frame L(net,0x30);   // a request: type 3 byte a0, type 8 32-bit a1, type 1 bool a2 (0xFF / 0), sent through [+4]'s 52E620(&task, 6, 1, &stream): [this] = its result; the task; ret 0xC
        net.p32(L(0),0);net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.p32(L(0x2c),a(0));net.call(0x5236e0u,{L(0x2c),8u},L(4));
        net.call(0x523cd0u,{8u},L(4));net.p32(L(0x2c),a(1));net.call(0x5236e0u,{L(0x2c),0x20u},L(4));
        net.call(0x523cd0u,{1u},L(4));net.p8(L(0x2c),(a(2)&0xffu)?0xffu:0u);net.call(0x5236e0u,{L(0x2c),1u},L(4));
        net.p32(ecx,net.call(0x52e620u,{L(0),6u,1u,L(4)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x530470u:{const std::uint32_t s=a(0);   // assignment of an array of 4-byte items (45AAA0 clears, 458710 copies, 52FDF0 indexes, 523E10 assigns, 523DF0 destroys, 530100 shrinks); ret 4
        if(s==ecx)return true;
        const std::uint32_t n=net.u32(s+8u);
        if(n>net.u32(ecx+4u)){
            net.call(0x45aaa0u,{},ecx);
            const std::uint32_t p=net.call(0x5231d0u,{net.u32(s+4u)<<2});
            net.call(0x458710u,{p,net.u32(s),net.u32(s+8u)},ecx);
            net.p32(ecx,p);eax=net.u32(s+4u);net.p32(ecx+8u,n);net.p32(ecx+4u,eax);return true;}
        if(n>net.u32(ecx+8u)){
            for(std::uint32_t i=0;i<net.u32(ecx+8u);++i){const std::uint32_t e=net.call(0x52fdf0u,{i},s);net.call(0x523e10u,{e},net.u32(ecx)+i*4u);}
            const std::uint32_t c=net.u32(ecx+8u);
            eax=net.call(0x458710u,{net.u32(ecx)+c*4u,net.u32(s)+c*4u,n-c},ecx);net.p32(ecx+8u,n);return true;}
        for(std::uint32_t i=0;i<n;++i){const std::uint32_t e=net.call(0x52fdf0u,{i},s);net.call(0x523e10u,{e},net.u32(ecx)+i*4u);}
        {const std::uint32_t cnt=net.u32(ecx+8u)-n;std::uint32_t at=net.u32(ecx)+n*4u;
         for(std::uint32_t k=0;k<cnt;++k,at+=4u)net.call(0x523df0u,{},at);}
        net.p32(ecx+8u,n);eax=net.call(0x530100u,{0},ecx);return true;}
    // the text a0 parsed into a 24-byte value *a1 (a 525C30 helper's 525BA0, asserted line 0x4E / 0x3F); the helper destroyed (525B90); 52DAB0 copies the default 5EBC70 for no text (cdecl)
    case 0x52dab0u:case 0x52dbf0u:{N::Frame L(net,0x30);const std::uint32_t text=a(0),out=a(1);const bool d=pc==0x52dab0u;
        if(d&&!text){for(std::uint32_t k=0;k<0x18u;k+=4u)net.p32(out+k,net.u32(0x5ebc70u+k));eax=out;return true;}
        net.call(0x525c30u,{},L(0));
        net.p32(L(4),0x18u);
        std::uint32_t len=0;while(net.u8(text+len))++len;
        do{if(!(net.call(0x525ba0u,{text,len,L(0x18),L(4)},L(0))&0xffu))OR2_BD_ASSERT(0x5ebc8cu,d?0x5ebd10u:0x5ebd50u,d?0x3fu:0x4eu,0x627e10u,0x6255d5u,0x5ebcf4u)}while(net.u8(0x85dea4u));
        for(std::uint32_t k=0;k<0x18u;k+=4u)net.p32(out+k,net.u32(L(0x18)+k));
        eax=net.call(0x525b90u,{},L(0));return true;}
    case 0x56e080u:{const std::uint32_t key=a(0);   // map insert of a 56DBA0(a1) node (0x48 bytes; key +40, next +44) keyed by the 4 bytes *a0 (h = h * 31 + byte) unless present (AL = 0); grown (56E180); ret 8
        const std::uint32_t h=((net.u8(key)*0x1fu+net.u8(key+1u))*0x1fu+net.u8(key+2u))*0x1fu+net.u8(key+3u);
        std::uint32_t idx=h&(net.u32(ecx+4u)-1u);
        for(std::uint32_t nd=net.u32(net.u32(ecx+0x10u)+idx*4u);nd;nd=net.u32(nd+0x44u))
            if(net.u32(key)==net.u32(nd+0x40u)){eax=nd&0xffffff00u;return true;}
        if(net.u32(ecx)+1u>net.u32(ecx+0xcu)){net.call(0x56e180u,{net.u32(ecx+4u)*2u},ecx);idx=h&(net.u32(ecx+4u)-1u);}
        net.p32(ecx,net.u32(ecx)+1u);
        std::uint32_t nd=net.call(0x5231d0u,{0x48u});
        if(nd){const std::uint32_t head=net.u32(net.u32(ecx+0x10u)+idx*4u);
            net.call(0x56dba0u,{a(1)},nd);net.p32(nd+0x40u,net.u32(key));net.p32(nd+0x44u,head);}
        net.p32(net.u32(ecx+0x10u)+idx*4u,nd);eax=(net.u32(ecx+0x10u)&0xffffff00u)|1u;return true;}
    case 0x523bd0u:{N::Frame L(net,0x10);const std::uint32_t lo=a(1),hi=a(2);   // the ranged value a0 in [a1, a2] (asserted line 0x52): typed (a3, +21 = 1) as type 0xC with the 32-bit bounds (each typed 8); clamped, minus a1, in bits(a2 - a1) (525410 + 1); ret 0x10
        do{if(hi<lo)OR2_BD_ASSERT(0x5ea4e8u,0x5ea6c8u,0x52u,0x627e10u,0x6255d5u,0x5ea670u)}while(net.u8(0x85dea4u));
        if((a(3)&0xffu)&&net.u8(ecx+0x21u)==1u){
            net.call(0x523bd0u,{0xcu,0,0x1fu,0},ecx);
            if(net.u8(ecx+0x21u)==1u){
                net.call(0x523bd0u,{8u,0,0x1fu,0},ecx);
                net.p32(L(0),lo);net.call(0x5236e0u,{L(0),0x20u},ecx);
                if(net.u8(ecx+0x21u)==1u)net.call(0x523bd0u,{8u,0,0x1fu,0},ecx);
                net.p32(L(0),hi);net.call(0x5236e0u,{L(0),0x20u},ecx);}}
        std::uint32_t bits=0;if(hi-lo)bits=net.call(0x525410u,{hi-lo})+1u;
        std::uint32_t v=a(0);if(v>hi)v=hi;else if(v<lo)v=lo;
        net.p32(L(0),v-lo);eax=net.call(0x5236e0u,{L(0),bits},ecx);return true;}
    case 0x52e380u:{N::Frame L(net,0x10);   // a reply: the stream of a0 (55E2E0); a typed 32-bit error into [this] (default 0x3EA); when none, a typed byte, then the handler a1 called (slot 4(1, the stream)); AL = no error; ret 8
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(4),0x3eau);
        {const std::uint32_t st=net.u32(L(0));
         if((net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(4),0x20u},st)&0xffu))net.p32(ecx,net.u32(L(4)));}
        if(!net.u32(ecx)){const std::uint32_t st=net.u32(L(0));
            if((net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(8),8u},st)&0xffu)&&a(1)){
                const std::uint32_t r=net.u32(L(0));if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                net.vcall(a(1),4u,{1u,r});}}
        const bool ok=net.u32(ecx)==0;
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x55f1e0u:{const std::uint32_t id=a(1);   // a session's start acknowledged: for the +C4 id in state 2, logged (line 0x463), state 3, 55EE30(1), the +E8 timer stopped: AL; a wrong state (line 0x46E) / id (line 0x473) logged, AL = 0; ret 8
        if(id!=net.u32(ecx+0xc4u)){N::Frame M(net,0x10);
            eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608cc8u,0x473u,0x5ea6b8u},M(0)),0x607f64u,0x608c70u,id})&0xffffff00u;return true;}
        if(net.u32(ecx+0xc0u)!=2u){
            OR2_BD_ASSERT(0x6087e8u,0x608cc8u,0x46eu,0x5ea6b8u,0x607f64u,0x608ca0u) eax&=0xffffff00u;return true;}
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608cc8u,0x463u,0x5ea764u},M(0)),0x607f64u,0x608d34u,net.u32(ecx+0xc4u),net.u32(ecx+0xc8u)});}
        net.p32(ecx+0xc0u,3u);net.call(0x55ee30u,{1u},ecx);net.call(0x565b20u,{},ecx+0xe8u);eax=1u;return true;}
    case 0x563250u:{N::Frame L(net,0x10);const std::uint32_t rec=net.u32(ecx+0x10u);   // the size of the +10 record: 8 + the +10 sizes of its 55C950 and 534520 parts (each a reference)
        if(!rec){eax=8u;return true;}
        auto part=[&](std::uint32_t fn,std::uint32_t& sum,bool add){
            const std::uint32_t p=net.call(fn,{L(0)},net.u32(ecx+0x10u));
            const std::uint32_t v=net.u32(p);if(add)sum+=net.u32(v+0x10u);
            if(const std::uint32_t t=net.u32(L(0))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(net.u32(L(0)),0,{1u});}
            return v!=0;};
        std::uint32_t sum=0,unused=0;
        if(part(0x55c950u,unused,false))part(0x55c950u,sum,true);
        if(part(0x534520u,unused,false))part(0x534520u,sum,true);
        eax=sum+8u;return true;}
    case 0x52b220u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, type 7 32-bit a1, type 0xA 64-bit a3:a4, then the writer a2 (slot 4(&stream)), sent through [this]'s 52E620(&task, 4, 1, &stream): [+4] = its result; the task; ret 0x14
        net.call(0x523a50u,{0,1u},L(0xc));
        net.call(0x523cd0u,{3u},L(0xc));net.p32(L(0x38),a(0));net.call(0x5236e0u,{L(0x38),8u},L(0xc));
        net.call(0x523cd0u,{7u},L(0xc));net.p32(L(0x38),a(1));net.call(0x5236e0u,{L(0x38),0x20u},L(0xc));
        net.call(0x523cd0u,{0xau},L(0xc));net.p32(L(4),a(3));net.p32(L(8),a(4));net.call(0x5236e0u,{L(4),0x40u},L(0xc));
        if(a(2))net.vcall(a(2),4u,{L(0xc)});
        net.p32(L(0),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(0),4u,1u,L(0xc)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(0xc));eax=r;return true;}
    case 0x579670u:{N::Frame L(net,0x20);const std::uint32_t b=a(0),radix=a(2);std::uint32_t s=a(1);   // a bignum written as text into a1 in radix a2 (2..64; digits 7351D4, 5781C0 divisions, 5750B0 reverses): 0 or the error, -3 (cdecl)
        if(std::int32_t(radix)<2||std::int32_t(radix)>0x40){eax=0xfffffffdu;return true;}
        if(!net.u32(b)){net.p8(s,0x30u);net.p8(s+1u,0);eax=0;return true;}
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        eax=net.call(0x575dc0u,{b,L(0)});if(eax)return true;
        std::uint32_t start=s;
        if(net.u32(L(8))==1u){net.p8(s,0x2du);start=++s;net.p32(L(8),0);}
        std::uint32_t n=0;
        while(net.u32(L(0))){
            if(const std::uint32_t e=net.call(0x5781c0u,{L(0),radix,L(0),L(0x10)})){net.call(0x574790u,{L(0)});eax=e;return true;}
            net.p8(s++,net.u8(net.u32(0x7351d4u)+net.u32(L(0x10))));++n;}
        net.call(0x5750b0u,{start,n});net.p8(s,0);net.call(0x574790u,{L(0)});eax=0;return true;}
    case 0x563380u:{N::Frame L(net,0x10);   // the +8 queue sent: while +10 is set, the front (562A10, kept as a reference) numbered with the WORD +4 (562DF0) and given to a0 (564B70, a by-value reference): on success +4++ and popped (562BB0), else stop; ret 4
        std::uint32_t cur=0;bool done=false;net.p32(L(0),0);
        while(net.u32(ecx+0x10u)&&!done){
            const std::uint32_t q=ecx+8u,p=net.call(0x562a10u,{},q);
            if(p!=L(0)){
                if(cur){net.p32(cur+4u,net.u32(cur+4u)-1u);if(!net.u32(cur+4u))net.vcall(cur,0,{1u});}
                cur=net.u32(p);net.p32(L(0),cur);if(cur)net.p32(cur+4u,net.u32(cur+4u)+1u);}
            net.call(0x562df0u,{net.u16(ecx+4u)},cur);
            if(cur)net.p32(cur+4u,net.u32(cur+4u)+1u);
            if(net.call(0x564b70u,{cur},a(0))&0xffu){net.p16(ecx+4u,std::uint16_t(net.u16(ecx+4u)+1u));net.call(0x562bb0u,{},q);}
            else done=true;}
        if(cur){net.p32(cur+4u,net.u32(cur+4u)-1u);if(!net.u32(cur+4u))net.vcall(cur,0,{1u});}
        return true;}
    // the text a0 parsed (a 525C30 helper's 525BA0, asserted line 0x26 / 0x5C), its 64-bit value read (525B30): EDX:EAX (52D9A0: 0 for no text); the helper destroyed (525B90) (cdecl)
    case 0x52d9a0u:case 0x52dcf0u:{N::Frame L(net,0x40);const std::uint32_t text=a(0);
        if(!text&&pc==0x52d9a0u){eax=0;translated_service_edx(0);return true;}
        net.call(0x525c30u,{},L(4));
        net.p32(L(0),0x18u);
        std::uint32_t len=0;while(net.u8(text+len))++len;
        do{if(!(net.call(0x525ba0u,{text,len,L(0x24),L(0)},L(4))&0xffu))OR2_BD_ASSERT(0x5ebc8cu,pc==0x52d9a0u?0x5ebcb0u:0x5ebd90u,pc==0x52d9a0u?0x26u:0x5cu,0x627e10u,0x6255d5u,0x5ebcf4u)}while(net.u8(0x85dea4u));
        net.p32(L(8),0);
        net.call(0x525b30u,{L(0x24),net.u32(L(0)),0,L(8),L(0xc),8u});
        const std::uint32_t lo=net.u32(L(0xc)),hi=net.u32(L(0x10));
        net.call(0x525b90u,{},L(4));
        eax=lo;translated_service_edx(hi);return true;}
    case 0x570320u:{N::Frame L(net,0x30);const std::uint32_t w=a(0);   // written to the writer a0 (slot 4 = bytes, slot 8 = the total into +10): the dword +C, WORDs +14..+1C, the address +20 (524F40, 8 bytes); the total asserted to be 4 (line 0x3D); ret 4
        net.p32(ecx+0x10u,0);net.p32(L(0),4u);
        net.vcall(w,4u,{ecx+0xcu,4u});
        for(const std::uint32_t f:{0x14u,0x16u,0x18u,0x1au,0x1cu})net.vcall(w,4u,{ecx+f,2u});
        net.p32(L(0x24),0);net.call(0x524f40u,{L(0x14),8u,0,L(0x24)},ecx+0x20u);
        net.vcall(w,4u,{L(0x14),net.u32(L(0x24))});
        eax=net.vcall(w,8u,{ecx+0x10u,L(0)});
        do{if(net.u32(L(0))!=4u)OR2_BD_ASSERT(0x60d584u,0x60d5a8u,0x3du,0x627e10u,0x6255d5u,0x60d5e0u)
           eax=(eax&0xffffff00u)|net.u8(0x85dea4u);}while(net.u8(0x85dea4u));
        return true;}
    case 0x55c690u:{   // a record (vtable 60822C): +8 = the byte a0, +C / +10 = two new 523A50(0, a1) streams (0x24 bytes, references); ret 8
        net.p32(ecx+4u,0);net.p32(ecx,0x60822cu);net.p8(ecx+8u,a(0));net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);
        for(const std::uint32_t f:{0xcu,0x10u}){
            std::uint32_t s=net.call(0x5231d0u,{0x24u});
            if(s)s=net.call(0x523a50u,{0,a(1)},s);
            if(const std::uint32_t r=net.u32(ecx+f)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+f))net.vcall(net.u32(ecx+f),0,{1u});}
            net.p32(ecx+f,s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);}
        eax=ecx;return true;}
    case 0x524a10u:{const std::uint32_t ad=a(0),arr=ecx+8u;   // an address set (vtable 5EA9C4): the address a0 at +14 and appended to the +8 array (8-byte items; grown 524770; 570AC0 / 524D50 asserted line 0x41), +20 = 0, +24 = 1, 524610; ret 4
        net.p32(ecx+4u,0);net.p32(ecx,0x5ea9c4u);net.p32(arr,0);net.p32(arr+4u,0);net.p32(arr+8u,0);
        net.call(0x524ea0u,{ad},ecx+0x14u);
        net.p8(ecx+0x20u,0);net.p32(ecx+0x24u,1u);
        do{if(!(net.call(0x524d50u,{},net.call(0x570ac0u,{},ad))&0xffu))OR2_BD_ASSERT(0x5ea8ecu,0x5eaa7cu,0x41u,0x627e10u,0x6255d5u,0x5eaab8u)}while(net.u8(0x85dea4u));
        if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x524770u,{1u},arr);
        if(const std::uint32_t d=net.u32(arr)+net.u32(arr+8u)*8u)net.call(0x524ea0u,{ad},d);
        net.p32(arr+8u,net.u32(arr+8u)+1u);
        net.call(0x524610u,{},ecx);eax=ecx;return true;}
    case 0x56bef0u:{N::Frame L(net,0x30);   // a connected (+38 = 3) channel's packet a1 / a2 opened (a 56FB00 reader's 56FFC0 with the +14 key, +6C, a4 / a5; 56BB10): *a0 = +2C / +30, a3 given +34 (561790), the +40 timer; the result, else -2 (no +34 session logged, line 0x2B3); ret 0x18
        if(net.u32(ecx+0x38u)!=3u){eax=0xfffffffeu;return true;}
        if(!net.u32(net.u32(ecx+0x34u)+0x14u)){
            OR2_BD_ASSERT(0x60bb6cu,0x60c200u,0x2b3u,0x5ea6b8u,0x60bbd4u,0x60c2acu) eax=0xfffffffeu;return true;}
        net.call(0x56fb00u,{},L(0x18));
        if(!(net.call(0x56ffc0u,{a(1),a(2),0,L(4),ecx+0x6cu,ecx+0x14u,a(4),a(5),L(0)},L(0x18))&0xffu)||
           !(net.call(0x56bb10u,{L(0x18)},ecx)&0xffu)){eax=0xfffffffeu;return true;}
        const std::uint32_t r=net.u32(L(0));
        net.p32(a(0),net.u32(ecx+0x2cu));net.p32(a(0)+4u,net.u32(ecx+0x30u));
        net.call(0x561790u,{ecx+0x34u},a(3));net.call(0x565af0u,{},ecx+0x40u);
        eax=r;return true;}
    case 0x570760u:{const std::uint32_t buf=a(0),size=a(1),pos=a(3);   // read from a0 / a1 at *a3 = a2 (56F720 header, 525B30 fields: +C / +10 dwords, +14..+1C WORDs, the address +20 by 524FA0): AL; on failure *a3 = a2; ret 0x10
        net.p32(pos,a(2));
        std::uint32_t e=net.call(0x56f720u,{buf,size,a(2),pos},ecx);bool ok=(e&0xffu)!=0;   // EAX: the last call's, AL = the result
        for(const auto& f:{std::pair<std::uint32_t,std::uint32_t>{0xcu,4u},{0x10u,4u},{0x14u,2u},{0x16u,2u},{0x18u,2u},{0x1au,2u},{0x1cu,2u}})
            if(ok){e=net.call(0x525b30u,{buf,size,net.u32(pos),pos,ecx+f.first,f.second});ok=(e&0xffu)!=0;}
        if(ok){e=net.call(0x524fa0u,{buf,size,net.u32(pos),pos},ecx+0x20u);ok=(e&0xffu)!=0;}
        if(!ok){net.p32(pos,a(2));eax=e&0xffffff00u;return true;}
        eax=(e&0xffffff00u)|1u;return true;}
    case 0x57ca70u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),t=a(1),res=a(2);   // bignum primality, a1 rounds (1..256): *a2 = 1 when a0 is one of the 256 primes (616580) or passes trial division (578EF0) and a1 Miller-Rabin rounds (57C520 by each prime); 0, an error or -3 (cdecl)
        net.p32(res,0);
        if(std::int32_t(t)<=0||std::int32_t(t)>0x100){eax=0xfffffffdu;return true;}
        const std::uint32_t sign=net.u32(x+8u);
        for(std::uint32_t p=0x616580u;p<0x616980u;p+=4u){
            if(sign==1u||net.i32(x)>1)continue;
            const std::uint32_t d=net.u32(net.u32(x+0xcu)),v=net.u32(p);
            if(d==v){net.p32(res,1u);eax=0;return true;}}
        eax=net.call(0x578ef0u,{x,L(0x10)});if(eax)return true;
        if(net.u32(L(0x10))==1u){eax=0;return true;}
        std::uint32_t e=net.call(0x574b00u,{L(0)});if(e){eax=e;return true;}
        std::uint32_t i=0;
        for(;i<t;++i){
            net.call(0x576950u,{L(0),net.u32(0x616580u+i*4u)});
            e=net.call(0x57c520u,{x,L(0),L(0x10)});
            if(e||!net.u32(L(0x10)))break;}
        if(i>=t)net.p32(res,1u);
        net.call(0x574790u,{L(0)});eax=e;return true;}
    case 0x52af90u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, type 0xA 64-bit a1:a2, type 0x13 with a type 8 count 8 and the 64-bit a3:a4, sent through [+4]'s 52E620(&task, 9, 8, &stream): [this] = its result; the task; ret 0x14
        net.p32(L(0),0);net.call(0x523a50u,{0,1u},L(0xc));
        net.call(0x523cd0u,{3u},L(0xc));net.p32(L(0x38),a(0));net.call(0x5236e0u,{L(0x38),8u},L(0xc));
        net.call(0x523cd0u,{0xau},L(0xc));net.p32(L(4),a(1));net.p32(L(8),a(2));net.call(0x5236e0u,{L(4),0x40u},L(0xc));
        net.call(0x523cd0u,{0x13u},L(0xc));net.call(0x523cd0u,{8u},L(0xc));
        net.p32(L(0x38),8u);net.call(0x5236e0u,{L(0x38),0x20u},L(0xc));
        net.p32(L(0x30),a(3));net.p32(L(0x34),a(4));net.call(0x5236e0u,{L(0x30),0x40u},L(0xc));
        net.p32(ecx,net.call(0x52e620u,{L(0),9u,8u,L(0xc)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(0xc));eax=r;return true;}
    // bignum a2 = a0 | a1 (576470) / a0 ^ a1 (577A80): a copy of the longer (576240-like 574B00 + 575DC0) combined with the shorter, trimmed, swapped into a2, the old a2 cleared; 0 or the error (cdecl)
    case 0x576470u:case 0x577a80u:{N::Frame L(net,0x10);const std::uint32_t x=a(0),y=a(1),out=a(2);
        const bool longer=net.i32(x)>net.i32(y);
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        eax=net.call(0x575dc0u,{longer?x:y,L(0)});if(eax)return true;
        const std::uint32_t s=longer?y:x,d=net.u32(L(0xc));
        for(std::int32_t i=0;i<net.i32(s);++i){const std::uint32_t v=net.u32(net.u32(s+0xcu)+std::uint32_t(i)*4u);
            net.p32(d+std::uint32_t(i)*4u,pc==0x576470u?(net.u32(d+std::uint32_t(i)*4u)|v):(net.u32(d+std::uint32_t(i)*4u)^v));}
        std::int32_t n=net.i32(L(0));
        while(n>0&&!net.u32(d+std::uint32_t(n)*4u-4u))--n;
        if(!n)net.p32(L(8),0);
        for(std::uint32_t k=0;k<0x10u;k+=4u){const std::uint32_t o=net.u32(out+k);
            net.p32(out+k,k==0?std::uint32_t(n):net.u32(L(k)));net.p32(L(k),o);}
        net.call(0x574790u,{L(0)});eax=0;return true;}
    case 0x576320u:{const std::uint32_t c=a(2);const std::int32_t b=std::int32_t(a(1));   // bignum a2 = a0 << a1 bits (28-bit words: 574A80 grows, 574C80 shifts whole words), trimmed; 0 or the error (cdecl)
        if(a(0)!=c){eax=net.call(0x575dc0u,{a(0),c});if(eax)return true;}
        const std::int32_t q=b/0x1c,r=b%0x1c;
        if(net.i32(c+4u)<q+net.i32(c)+1){eax=net.call(0x574a80u,{c,std::uint32_t(q+net.i32(c)+1)});if(eax)return true;}
        if(b>=0x1c){eax=net.call(0x574c80u,{c,std::uint32_t(q)});if(eax)return true;}
        if(r){const std::uint32_t sl=std::uint32_t(r)&31u,mask=(1u<<sl)-1u,sh=(0x1cu-std::uint32_t(r))&31u;std::uint32_t carry=0;   // x86 shift counts (mod 32) for a negative a1
            const std::uint32_t d=net.u32(c+0xcu);
            for(std::int32_t i=0;i<net.i32(c);++i){const std::uint32_t v=net.u32(d+std::uint32_t(i)*4u);
                net.p32(d+std::uint32_t(i)*4u,((v<<sl)|carry)&0xfffffffu);carry=(v>>sh)&mask;}
            if(carry){net.p32(net.u32(c+0xcu)+net.u32(c)*4u,carry);net.p32(c,net.u32(c)+1u);}}
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    case 0x55b460u:{const std::uint32_t r=a(0),n=a(3);   // a session (vtable 607EC8) on the base 55AB50(the by-value reference a0): +6C = 0, the +70 helper (565D30, slot 4, slot 0x20(0)), byte buffers over a1 (+68) and a2 (+64) of a3 bytes; a0 released; ret 0x10
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.call(0x55ab50u,{r},ecx);
        net.p32(ecx,0x607ec8u);net.p16(ecx+0x6cu,0);net.call(0x565d30u,{},ecx+0x70u);
        for(const auto& f:{std::pair<std::uint32_t,std::uint32_t>{0x68u,a(1)},{0x64u,a(2)}}){
            const std::uint32_t b=net.call(0x5231d0u,{0x1cu});
            if(b){net.p8(b,1u);net.p32(b+4u,n);net.p32(b+8u,f.second);net.p32(b+0xcu,f.second+n);net.p32(b+0x10u,f.second);net.p32(b+0x14u,f.second);net.p8(b+0x18u,0);}
            net.p32(ecx+f.first,b);}
        net.vcall(ecx+0x70u,4u);net.vcall(ecx+0x70u,0x20u,{0});
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    case 0x579770u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),radix=a(2);std::uint32_t s=a(1),left=a(3);   // a bignum written as text into a1 (at most a3 bytes) in radix a2 (2..64; 576240 copy, 5781C0 divisions, digits 7351D4, 5750B0 reverses): 0 or the error, -3 (cdecl)
        if(std::int32_t(left)<3||std::int32_t(radix)<2||std::int32_t(radix)>0x40){eax=0xfffffffdu;return true;}
        if(!net.u32(x)){net.p8(s,0x30u);net.p8(s+1u,0);eax=0;return true;}
        eax=net.call(0x576240u,{L(0),x});if(eax)return true;
        std::uint32_t start=s;
        if(net.u32(L(8))==1u){net.p8(s,0x2du);start=++s;net.p32(L(8),0);--left;}
        std::uint32_t n=0;
        while(net.u32(L(0))){
            if(const std::uint32_t e=net.call(0x5781c0u,{L(0),radix,L(0),L(0x10)})){net.call(0x574790u,{L(0)});eax=e;return true;}
            net.p8(s++,net.u8(net.u32(0x7351d4u)+net.u32(L(0x10))));++n;
            if(--left==1u)break;}
        net.call(0x5750b0u,{start,n});net.p8(s,0);net.call(0x574790u,{L(0)});eax=0;return true;}
    case 0x523300u:{std::uint32_t dst=a(0),bits=a(1);   // stream read of a1 bits into the bytes a0 from the bit position +1C (end +18, bytes 523240 over +8, count +10): AL; past the end +20 = 1, AL = 0; ret 8
        if(!bits){eax=1u;return true;}
        if(bits+net.u32(ecx+0x1cu)>net.u32(ecx+0x18u)){net.p8(ecx+0x20u,1u);eax=0;return true;}
        std::uint32_t idx=net.u32(ecx+0x1cu)>>3;
        for(;;){
            if(idx>=net.u32(ecx+0x10u)){net.p8(ecx+0x20u,1u);eax=0;return true;}
            const std::uint32_t n=bits<8u?bits:8u;
            const std::uint32_t b=net.u8(net.call(0x523240u,{idx},ecx+8u));
            const std::uint32_t off=net.u32(ecx+0x1cu)&7u;++idx;
            std::uint32_t out;
            if(off+n>8u){
                if(idx>=net.u32(ecx+0x10u)){net.p8(ecx+0x20u,1u);eax=0;return true;}
                const std::uint32_t nb=net.u8(net.call(0x523240u,{idx},ecx+8u));
                out=(((nb<<(8u-off))&0xffu)|(b>>off))&(0xffu>>(8u-n));}
            else out=(0xffu>>(8u-n))&(b>>off);
            net.p8(dst++,out);net.p32(ecx+0x1cu,net.u32(ecx+0x1cu)+n);
            if(!(bits-=n))break;}
        eax=1u;return true;}
    case 0x576b00u:{const std::uint32_t x=a(0),b=a(1),c=a(2);   // bignum a2 = a0 - the digit a1 (28-bit words; a negative a0 through 575C50 add); trimmed; 0 or the error (cdecl)
        if(net.i32(c+4u)<net.i32(x)+1){eax=net.call(0x574a80u,{c,net.u32(x)+1u});if(eax)return true;}
        if(net.u32(x+8u)==1u){net.p32(x+8u,0);eax=net.call(0x575c50u,{x,b,c});net.p32(c+8u,1u);net.p32(x+8u,1u);return true;}
        const std::int32_t old=net.i32(c);std::uint32_t dst=net.u32(c+0xcu);const std::uint32_t src=net.u32(x+0xcu);
        const std::uint32_t used=net.u32(x);std::int32_t ix=1;
        if((used==1u&&net.u32(src)<=b)||used==0u){
            net.p32(dst,used==1u?b-net.u32(src):b);dst+=4u;net.p32(c+8u,1u);net.p32(c,1u);}
        else{net.p32(c+8u,0);net.p32(c,used);
            std::uint32_t t=net.u32(src)-b;net.p32(dst,t&0xfffffffu);dst+=4u;std::uint32_t mu=t>>31;
            for(;ix<net.i32(x);++ix){t=net.u32(src+std::uint32_t(ix)*4u)-mu;net.p32(dst,t&0xfffffffu);dst+=4u;mu=t>>31;}}
        for(;ix<old;++ix,dst+=4u)net.p32(dst,0);
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    case 0x5318a0u:{N::Frame L(net,0x10);   // a lobby closed: the +4C session ended (55CB40), polled (531720, 52FAE0, a 20 ms sleep) until the timer passes the float 62806C, then stopped (55D9E0), destroyed (55E100) and freed; the +8 / +A4 / +A8 objects released, counters cleared, the +1C / +C / +B0 members emptied
        if(net.u32(ecx+0x4cu)){
            net.call(0x55cb40u,{},net.u32(ecx+0x4cu));
            net.call(0x565b80u,{},L(0));net.call(0x565af0u,{},L(0));
            for(;;){const std::uint32_t t=net.call(0x565b50u,{},L(0));float x,lim;std::memcpy(&x,&t,4);const std::uint32_t l=net.u32(0x62806cu);std::memcpy(&lim,&l,4);
                if(!(x<lim))break;
                net.call(0x531720u,{},ecx);net.call(0x52fae0u,{},ecx);net.call(0x534af0u,{0x14u});}
            net.call(0x55d9e0u,{},net.u32(ecx+0x4cu));
            if(const std::uint32_t s=net.u32(ecx+0x4cu)){net.call(0x55e100u,{},s);net.call(0x523200u,{s});}
            net.p32(ecx+0x4cu,0);}
        net.vcall(net.u32(ecx+8u),0x18u);
        if(const std::uint32_t o=net.u32(ecx+8u))net.vcall(o,0,{1u});
        net.p32(ecx+8u,0);
        for(const std::uint32_t f:{0xa4u,0xa8u})if(const std::uint32_t o=net.u32(ecx+f)){net.vcall(o,0,{1u});net.p32(ecx+f,0);}
        net.p32(ecx+0xa0u,0);net.p32(ecx+0xbcu,0);net.p32(ecx+0xc0u,0);
        net.call(0x4943d0u,{},ecx+0x1cu);net.call(0x45aaa0u,{},ecx+0xcu);eax=net.call(0x433a00u,{},ecx+0xb0u);return true;}
    case 0x535bc0u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),size=a(1),pos=a(3);   // a header written at *a3 = a2 of a0 / a1 (525AD0): the byte [this], 525A60(1), the WORD +2, the byte +4, three zero bytes: AL; on failure *a3 = a2; ret 0x10
        net.p32(pos,a(2));
        auto put=[&](std::uint32_t v,std::uint32_t n){net.p32(L(0),v);return (net.call(0x525ad0u,{buf,size,net.u32(pos),pos,L(0),n})&0xffu)!=0;};
        const bool ok=put(net.u8(ecx),1u)&&(net.call(0x525a60u,{buf,size,net.u32(pos),pos,1u})&0xffu)&&put(net.u16(ecx+2u),2u)&&
            put(net.u8(ecx+4u),1u)&&put(0,1u)&&put(0,1u)&&put(0,1u);
        if(!ok){net.p32(pos,a(2));eax=0;return true;}
        eax=1u;return true;}
    case 0x570420u:{N::Frame L(net,0x30);const std::uint32_t w=a(0);   // written to the writer a0 (slot 4 = bytes, slot 8 = the total): the dword +C, WORDs +14..+1C, the address +20 (524F40, 8 bytes); the count asserted 4 (line 0x51); AL = the total equals +10; ret 4
        net.p32(L(0),4u);
        net.vcall(w,4u,{ecx+0xcu,4u});
        for(const std::uint32_t f:{0x14u,0x16u,0x18u,0x1au,0x1cu})net.vcall(w,4u,{ecx+f,2u});
        net.p32(L(0x28),0);net.call(0x524f40u,{L(0x18),8u,0,L(0x28)},ecx+0x20u);
        net.vcall(w,4u,{L(0x18),net.u32(L(0x28))});
        net.vcall(w,8u,{L(4),L(0)});
        do{if(net.u32(L(0))!=4u)OR2_BD_ASSERT(0x60d584u,0x60d618u,0x51u,0x627e10u,0x6255d5u,0x60d5e0u)}while(net.u8(0x85dea4u));
        eax=net.u32(ecx+0x10u)==net.u32(L(4))?1u:0u;return true;}
    case 0x5650a0u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),pos=a(2);   // a packet read at *a2 of a0 (564CC0 header): BYTE +10, (a gap), WORD +14, dword +24, a WORD count (and a gap), then each WORD pair appended to the +18 list (564DE0) and logged (line 0xA9); AL = 564CC0's; ret 0xC
        net.p32(L(0),0);
        eax=net.call_list(0x564cc0u,{buf,a(1),L(0)},ecx,L(0));const std::uint32_t ok=eax&0xffu;   // EAX in: lea eax,[esp+0x10]
        net.p32(pos,net.u32(pos)+net.u32(L(0)));
        net.p32(ecx+0x10u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+1u);
        net.p32(pos,net.u32(pos)+3u);
        net.p16(ecx+0x14u,net.u16(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+2u);
        net.p32(ecx+0x24u,net.u32(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+4u);
        std::uint32_t n=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+4u);
        if(!n)return true;
        const std::uint32_t list=ecx+0x18u;
        for(;n;--n){const std::uint32_t w1=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+2u);
            const std::uint32_t w2=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+2u);
            net.p32(L(4),w1);net.p32(L(8),w2);
            net.call(0x564de0u,{net.u32(list+4u),L(4)},list);
            N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60a1d0u,0x60a1f0u,0xa9u,0x5ea764u},M(0)),0x60a258u,0x60a26cu,w1,w2});}
        eax=ok;return true;}
    case 0x523410u:{const std::int32_t code=std::int32_t(a(0));const std::uint32_t out=a(1),size=a(2);   // an error code's name (22 strings; codes above 21 -> 21, negative -> 0) copied into a1 (at most a2 - 1 bytes, 0-terminated): the length copied (the name's length when a2 is 0) (cdecl)
        static const std::uint32_t names[22]={0x5ea4d4u,0x5ea4ccu,0x5ea4c4u,0x5ea4bcu,0x5ea4b4u,0x5ea4acu,0x5ea4a4u,0x5ea49cu,0x5ea494u,0x5ea48cu,0x5ea484u,
            0x5ea478u,0x5ea46cu,0x5ea464u,0x5ea45cu,0x5ea44cu,0x5ea4dcu,0x5ea4dcu,0x5ea43cu,0x5ea434u,0x5ea428u,0x5ea418u};
        const std::uint32_t s=names[code>0x15?0x15:code<0?0:code];
        std::uint32_t len=0;while(net.u8(s+len))++len;
        if(size){if(len>=size-1u)len=size-1u;net.movs(out,s,len);net.p8(out+len,0);}
        eax=len;return true;}
    case 0x576050u:{const std::uint32_t x=a(0),m=a(1),k=a(2);   // bignum a0 reduced modulo a1 by the diminished-radix digit a2 (28-bit words; 64-bit products, 574870 compares, 5753E0 subtracts and repeats); 0 or the error (cdecl)
        const std::uint32_t n=net.u32(m);
        if(net.i32(x+4u)<std::int32_t(n*2u)){eax=net.call(0x574a80u,{x,n*2u});if(eax)return true;}
        for(;;){
            std::uint32_t lo=net.u32(x+0xcu),hi=lo+n*4u,carry=0;
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n);++i,lo+=4u,hi+=4u){
                const std::uint64_t r=std::uint64_t(net.u32(hi))*k+net.u32(lo)+carry;
                net.p32(lo,std::uint32_t(r)&0xfffffffu);carry=std::uint32_t(r>>28);}
            net.p32(lo,carry);lo+=4u;
            for(std::int32_t i=std::int32_t(n)+1;i<net.i32(x);++i,lo+=4u)net.p32(lo,0);
            while(net.i32(x)>0&&!net.u32(net.u32(x+0xcu)+net.u32(x)*4u-4u))net.p32(x,net.u32(x)-1u);
            if(!net.u32(x))net.p32(x+8u,0);
            if(net.call(0x574870u,{x,m})==0xffffffffu)break;
            net.call(0x5753e0u,{x,m,x});}
        eax=0;return true;}
    case 0x527c20u:{const std::uint32_t st=a(0);   // typed 64-bit fields (type 0xA) +8 / +10 / +18 and 52B9F0(+20, 0x40) read from the stream a0 (a by-value reference, released): AL; a failure logged (line 0x32)
        const auto rd=[&](std::uint32_t f){return (net.call(0x523580u,{0xau},st)&0xffu)&&(net.call(0x523300u,{ecx+f,0x40u},st)&0xffu);};
        const bool ok=rd(8u)&&rd(0x10u)&&rd(0x18u)&&(net.call(0x52b9f0u,{ecx+0x20u,0x40u},st)&0xffu);
        if(!ok)OR2_BD_ASSERT(0x5eb730u,0x5eb750u,0x32u,0x5ea554u,0x5eb7a0u,0x5eb5dcu)
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x533f60u:{N::Frame L(net,0x20);const std::uint32_t src=a(0);   // every item the source a0 yields (slot 0xC(&item), a by-value reference) wrapped (55E1C0 with the item and a0) and offered to the handlers (533F00 [i], slot 4) until one takes it; the item and a0 released; ret 4
        net.p32(L(0),0);
        while(net.vcall(src,0xcu,{L(0)})&0xffu){
            net.p32(src+4u,net.u32(src+4u)+1u);
            const std::uint32_t it=net.u32(L(0));if(it)net.p32(it+4u,net.u32(it+4u)+1u);
            net.call(0x55e1c0u,{it,src},L(8));
            for(std::uint32_t i=0;i<net.u32(ecx+8u);){
                const std::uint32_t h=net.u32(net.call(0x533f00u,{i},ecx));++i;
                if(net.vcall(h,4u,{L(8)})&0xffu)break;}
            net.call(0x55e250u,{},L(8));}
        if(const std::uint32_t it=net.u32(L(0))){net.p32(it+4u,net.u32(it+4u)-1u);if(!net.u32(it+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
        net.p32(src+4u,net.u32(src+4u)-1u);if(!net.u32(src+4u))eax=net.vcall(src,0,{1u});
        return true;}
    case 0x5750e0u:{const std::uint32_t x=a(0),y=a(1),c=a(2);   // bignum magnitude add a2 = a0 + a1 (28-bit words), trimmed; 0 or the error (cdecl)
        std::int32_t mn,mx;std::uint32_t big;
        if(net.i32(x)>net.i32(y)){mn=net.i32(y);mx=net.i32(x);big=x;}else{mn=net.i32(x);mx=net.i32(y);big=y;}
        if(net.i32(c+4u)<mx+1){eax=net.call(0x574a80u,{c,std::uint32_t(mx+1)});if(eax)return true;}
        const std::int32_t old=net.i32(c);net.p32(c,std::uint32_t(mx+1));
        const std::uint32_t A=net.u32(x+0xcu),B=net.u32(y+0xcu);std::uint32_t d=net.u32(c+0xcu),u=0;std::int32_t i=0;
        for(;i<mn;++i,d+=4u){const std::uint32_t t=net.u32(B+std::uint32_t(i)*4u)+net.u32(A+std::uint32_t(i)*4u)+u;net.p32(d,t&0xfffffffu);u=t>>28;}
        if(mn<0)i=0;
        if(mn!=mx)for(;i<mx;++i,d+=4u){const std::uint32_t t=net.u32(net.u32(big+0xcu)+std::uint32_t(i)*4u)+u;net.p32(d,t&0xfffffffu);u=t>>28;}
        net.p32(d,u);d+=4u;
        for(std::int32_t k=net.i32(c);k<old;++k,d+=4u)net.p32(d,0);
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    // an address read at *a3 = a2 of a0 / a1: byte +0 and WORD +2 (525B30); unless +2 is 2: 525AA0(2), 525A60(1), WORD +2 again (then it must be 1); 524FA0 into +4, for +2 = 1 525A60(2), and (535D30) 524FA0 into +C: AL; on failure *a3 = a2; ret 0x10
    case 0x535d30u:case 0x535f10u:{const std::uint32_t buf=a(0),size=a(1),pos=a(3);
        net.p32(pos,a(2));
        const auto rd=[&](std::uint32_t dst,std::uint32_t n){return (net.call(0x525b30u,{buf,size,net.u32(pos),pos,dst,n})&0xffu)!=0;};
        const auto sk=[&](std::uint32_t fn,std::uint32_t n){return (net.call(fn,{buf,size,net.u32(pos),pos,n})&0xffu)!=0;};
        bool ok=rd(ecx,1u)&&rd(ecx+2u,2u);
        if(net.u16(ecx+2u)!=2u){
            ok=ok&&sk(0x525aa0u,2u)&&sk(0x525a60u,1u)&&rd(ecx+2u,2u);
            if(net.u16(ecx+2u)!=1u){net.p32(pos,a(2));eax=0;return true;}}
        ok=ok&&(net.call(0x524fa0u,{buf,size,net.u32(pos),pos},ecx+4u)&0xffu);
        if(net.u16(ecx+2u)==1u)ok=ok&&sk(0x525a60u,2u);
        if(!ok||(pc==0x535d30u&&!(net.call(0x524fa0u,{buf,size,net.u32(pos),pos},ecx+0xcu)&0xffu))){net.p32(pos,a(2));eax=0;return true;}
        eax=1u;return true;}
    // every session in the +1BC map (buckets +1CC, capacity +1C0; next +8, key +4's hash +20) told (slot 0x18 / 0x1C), logged first (line 0x8D / 0x7A); 55D9E0 then empties the map (55D8B0)
    case 0x55cb40u:case 0x55d9e0u:{const bool stop=pc==0x55d9e0u;
        OR2_BD_ASSERT(0x6083b8u,stop?0x608750u:0x6083d0u,stop?0x7au:0x8du,0x5ea764u,0x608408u,stop?0x608784u:0x608428u)
        std::uint32_t nd=0;
        if(net.u32(ecx+0x1bcu)){const std::uint32_t cap=net.u32(ecx+0x1c0u);std::uint32_t i=0;
            while(i<cap&&!net.u32(net.u32(ecx+0x1ccu)+i*4u))++i;
            nd=net.u32(net.u32(ecx+0x1ccu)+i*4u);}
        while(nd){
            const std::uint32_t r=net.u32(nd);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.vcall(r,stop?0x1cu:0x18u);
            if(net.u32(nd+8u))nd=net.u32(nd+8u);
            else{const std::uint32_t cap=net.u32(ecx+0x1c0u);std::uint32_t i=((cap-1u)&net.u32(net.u32(nd+4u)+0x20u))+1u;nd=0;
                for(;i<cap;++i)if(net.u32(net.u32(ecx+0x1ccu)+i*4u)){nd=net.u32(net.u32(ecx+0x1ccu)+i*4u);break;}}
            net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        if(stop)eax=net.call(0x55d8b0u,{},ecx+0x1bcu);
        return true;}
    case 0x561cf0u:{N::Frame L(net,0x10);const std::uint32_t pk=a(0);   // a packet (the by-value reference a0) numbered by the +4 counter (48C360, 562DF0) into its free window slot (+10 + (n mod 128) * 12; 561820 / 561970), the counter advanced (5663C0): AL; a full slot logged (line 0x3D); a0 released; ret 4
        bool ok=false;
        const std::int32_t n=std::int32_t(net.call(0x48c360u,{},ecx+4u));
        const std::uint32_t slot=ecx+std::uint32_t(n%0x80)*0xcu+0x10u;
        if(!net.u32(slot)){
            net.call(0x562df0u,{net.call(0x48c360u,{},ecx+4u)},pk);
            if(pk)net.p32(pk+4u,net.u32(pk+4u)+1u);
            net.call(0x561970u,{net.call(0x561820u,{pk},L(4))},slot);
            if(const std::uint32_t r=net.u32(L(4))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(net.u32(L(4)),0,{1u});}
            net.call(0x5663c0u,{L(0),0},ecx+4u);ok=true;}
        else OR2_BD_ASSERT(0x6097c4u,0x6097e8u,0x3du,0x5ea6b8u,0x609838u,0x609850u)
        if(pk){net.p32(pk+4u,net.u32(pk+4u)-1u);if(!net.u32(pk+4u))net.vcall(pk,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x577f30u:{N::Frame L(net,0x10);const std::uint32_t x=a(0),y=a(1),out=a(2);   // bignum a2 = a0 & a1: a copy of the longer masked by the shorter, the rest zeroed, trimmed, swapped into a2; the old a2's digits zeroed and freed; 0 or the error (cdecl)
        const bool longer=net.i32(x)>net.i32(y);
        eax=net.call(0x574b00u,{L(0)});if(eax)return true;
        eax=net.call(0x575dc0u,{longer?x:y,L(0)});if(eax)return true;
        const std::uint32_t s=longer?y:x,d=net.u32(L(0xc));
        std::int32_t i=0;
        for(;i<net.i32(s);++i)net.p32(d+std::uint32_t(i)*4u,net.u32(d+std::uint32_t(i)*4u)&net.u32(net.u32(s+0xcu)+std::uint32_t(i)*4u));
        std::int32_t n=net.i32(L(0));
        for(;i<n;++i)net.p32(d+std::uint32_t(i)*4u,0);
        while(n>0&&!net.u32(d+std::uint32_t(n)*4u-4u))--n;
        if(!n)net.p32(L(8),0);
        const std::int32_t ou=net.i32(out);const std::uint32_t odp=net.u32(out+0xcu);
        net.p32(out,std::uint32_t(n));net.p32(out+4u,net.u32(L(4)));net.p32(out+8u,net.u32(L(8)));net.p32(out+0xcu,d);
        if(odp){for(std::int32_t k=0;k<ou;++k)net.p32(odp+std::uint32_t(k)*4u,0);net.call(0x580bc2u,{odp});}
        eax=0;return true;}
    case 0x52c440u:{   // the +4 session made (0x94 bytes): with buffers (+58 set) 55B460(the reference +C, +50, +54, +58), else 55B290(+C); attached (55AAB0(this)), +10 = 1, started (slot 0x14)
        const bool buffers=net.u32(ecx+0x58u)!=0;   // tested before the allocation
        std::uint32_t s=net.call(0x5231d0u,{0x94u});
        const std::uint32_t r=net.u32(ecx+0xcu);
        if(s){if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            s=buffers?net.call(0x55b460u,{r,net.u32(ecx+0x50u),net.u32(ecx+0x54u),net.u32(ecx+0x58u)},s):net.call(0x55b290u,{r},s);}
        if(const std::uint32_t o=net.u32(ecx+4u)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+4u))net.vcall(net.u32(ecx+4u),0,{1u});}
        net.p32(ecx+4u,s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);
        net.call(0x55aab0u,{ecx},net.u32(ecx+4u));
        net.p32(ecx+0x10u,1u);eax=net.vcall(net.u32(ecx+4u),0x14u);return true;}
    case 0x56ee80u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),size=a(1),pos=a(3);   // a record written at *a3 = a2 of a0 / a1 (525AD0): byte +0, dword +4, 8 bytes +8, byte +10, the count +18, then the +18 bytes at [+14]: AL; on failure *a3 = a2; ret 0x10
        net.p32(pos,a(2));
        const auto put=[&](std::uint32_t src,std::uint32_t n){return (net.call(0x525ad0u,{buf,size,net.u32(pos),pos,src,n})&0xffu)!=0;};
        bool ok=false;
        net.p32(L(0),net.u8(ecx));
        if(put(L(0),1u)){net.p32(L(0),net.u32(ecx+4u));
            if(put(L(0),4u)){net.p32(L(4),net.u32(ecx+8u));net.p32(L(8),net.u32(ecx+0xcu));
                if(put(L(4),8u)){net.p32(L(0),net.u8(ecx+0x10u));
                    if(put(L(0),1u)){net.p32(L(0),net.u32(ecx+0x18u));ok=put(L(0),4u);}}}}
        if(const std::uint32_t n=net.u32(ecx+0x18u)){
            if(ok&&put(net.u32(ecx+0x14u),n)){eax=1u;return true;}
            net.p32(pos,a(2));eax=0;return true;}
        if(!ok)net.p32(pos,a(2));
        eax=ok?1u:0u;return true;}
    // a0 / a1 bytes written (55B050: 525AD0 into +14, room 55ACA0, advanced 55AF30) or read (55B170: 525B30 from +10, 55AD00, 55AFC0) in up to two parts (the ring wraps); asserted (line 0xA8 / 0xD2); failure restores +10 / +14: AL; ret 8
    case 0x55b050u:case 0x55b170u:{N::Frame L(net,0x10);const bool rd=pc==0x55b170u;const std::uint32_t data=a(0),len=a(1);
        const std::uint32_t room=rd?0x55ad00u:0x55aca0u,op=rd?0x525b30u:0x525ad0u,adv=rd?0x55afc0u:0x55af30u,bf=rd?0x10u:0x14u;
        net.p32(L(8),net.u32(ecx+0x14u));net.p32(L(0),0);net.p32(L(4),net.u32(ecx+0x10u));
        std::uint32_t n=net.call(room,{},ecx);n=len<n?len:net.call(room,{},ecx);
        bool ok;
        {const std::uint32_t b=net.u32(ecx+bf),sz=net.call(room,{},ecx);ok=(net.call(op,{b,sz,0,L(0),data,n})&0xffu)!=0;}
        do{if(!ok)OR2_BD_ASSERT(0x607a84u,rd?0x607de8u:0x607d58u,rd?0xd2u:0xa8u,0x627e10u,0x6255d5u,0x607dc8u)}while(net.u8(0x85dea4u));
        net.call(adv,{net.u32(L(0))},ecx);
        const std::uint32_t done=net.u32(L(0));
        if(done<len&&ok){net.p32(L(0xc),done);
            const std::uint32_t b=net.u32(ecx+bf),sz=net.call(room,{},ecx);
            if(net.call(op,{b,sz,0,L(0xc),data+done,len-done})&0xffu){net.call(adv,{net.u32(L(0xc))},ecx);eax=1u;return true;}
            ok=false;}
        if(!ok){net.p32(ecx+0x10u,net.u32(L(4)));net.p32(ecx+0x14u,net.u32(L(8)));}
        eax=ok?1u:0u;return true;}
    case 0x55c790u:{   // a record (vtable 60822C): +8 = the byte a0, +C = a new 523B00(a1, a2 * 8 bits, a3) stream, +10 = 523B00(a4, a5 * 8, 1) (0x24 bytes each, references); ret 0x18
        net.p32(ecx+4u,0);net.p32(ecx,0x60822cu);net.p8(ecx+8u,a(0));net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);
        const std::uint32_t fs[2][4]={{0xcu,a(1),a(2),a(3)},{0x10u,a(4),a(5),1u}};
        for(const auto& f:fs){
            std::uint32_t s=net.call(0x5231d0u,{0x24u});
            if(s)s=net.call(0x523b00u,{f[1],f[2]*8u,f[3]},s);
            if(const std::uint32_t r=net.u32(ecx+f[0])){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+f[0]))net.vcall(net.u32(ecx+f[0]),0,{1u});}
            net.p32(ecx+f[0],s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);}
        eax=ecx;return true;}
    case 0x568f60u:{const std::uint32_t self=ecx+8u,key=ecx+0xd8u;   // a channel set (vtable 60B3C4): +4 = a0, +8 = 56A0C0(a3, a0, &+D8), +D0 / +D4 = a1 / a2, +D8 (56F170), two maps (567A10 / 567B40: 4 buckets, load 0.75), +110 = 56EB60(a0, &+8, &+D8); the +1A0 list holds &+8 and &+114; ret 0x10
        net.p32(ecx,0x60b3c4u);net.p32(ecx+4u,a(0));
        net.call(0x56a0c0u,{a(3),a(0),key},self);
        net.p32(ecx+0xd0u,a(1));net.p32(ecx+0xd4u,a(2));
        net.call(0x56f170u,{},key);
        net.call(0x567a10u,{4u,0x3f400000u},ecx+0xe0u);net.call(0x567b40u,{4u,0x3f400000u},ecx+0xf8u);
        net.call(0x56eb60u,{a(0),self,key},ecx+0x110u);
        const std::uint32_t arr=ecx+0x1a0u;net.p32(arr,0);net.p32(arr+4u,0);net.p32(arr+8u,0);
        for(const std::uint32_t v:{self,ecx+0x110u?ecx+0x114u:0u}){
            if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x567c10u,{1u},arr);
            net.p32(net.u32(arr)+net.u32(arr+8u)*4u,v);net.p32(arr+8u,net.u32(arr+8u)+1u);}
        eax=ecx;return true;}
    case 0x5691e0u:{N::Frame L(net,0x260);   // a 10-byte keyed digest (5665F0 with the key +40, 0x82 bytes) of the dword a0 and the addresses a1 / a2 (524F40, 8 bytes each) into a3 (566570): AL; ret 0x10
        net.p32(L(0),0);
        net.call(0x5665f0u,{ecx+0x40u,0x82u},L(0x10));
        net.p32(L(0x250),a(0));net.call(0x566500u,{L(0x250),4u},L(0x10));
        net.call(0x524f40u,{L(8),8u,net.u32(L(0)),L(0)},a(1));
        net.call(0x566500u,{L(8),net.u32(L(0))},L(0x10));
        net.p32(L(0),0);net.call(0x524f40u,{L(8),8u,0,L(0)},a(2));
        net.call(0x566500u,{L(8),net.u32(L(0))},L(0x10));
        net.p32(L(4),0xau);
        const std::uint32_t ok=net.call(0x566570u,{a(3),L(4)},L(0x10))&0xffu;
        net.call(0x5664f0u,{},L(0x10));eax=ok;return true;}
    case 0x5639b0u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),pos=a(2);   // a packet read at *a2 of a0 (more than 4 bytes; 564CC0 header): BYTE +14, a WORD length, dword +10, then the payload copied into a new 52F380 buffer (+18, a reference): AL = 564CC0's; ret 0xC
        if(a(1)<=4u){eax=net.u32(TibBase)&0xffffff00u;return true;}   // mov eax,fs:[0] (the SEH prologue), xor al,al
        net.p32(L(0),0);
        const std::uint32_t ok=net.call(0x564cc0u,{buf,a(1),L(0)},ecx)&0xffu;
        net.p32(pos,net.u32(pos)+net.u32(L(0)));
        net.p32(ecx+0x14u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+1u);
        const std::uint32_t len=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+2u);
        net.p32(ecx+0x10u,net.u32(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+4u);
        std::uint32_t b=net.call(0x5231d0u,{0x10u});
        if(b)b=net.call(0x52f380u,{len},b);
        if(const std::uint32_t r=net.u32(ecx+0x18u)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0x18u))net.vcall(net.u32(ecx+0x18u),0,{1u});}
        net.p32(ecx+0x18u,b);if(b)net.p32(b+4u,net.u32(b+4u)+1u);
        net.movs(net.u32(net.u32(ecx+0x18u)+0xcu),buf+net.u32(pos),len);
        net.p32(pos,net.u32(pos)+len);eax=(len&0xff00u)|ok;return true;}   // movzx eax,(the length) then mov al,ok
    case 0x575c50u:{const std::uint32_t x=a(0),b=a(1),c=a(2);   // bignum a2 = a0 + the digit a1 (28-bit words; a negative a0 at least a1 through 576B00 subtract); trimmed; 0 or the error (cdecl)
        if(net.i32(c+4u)<net.i32(x)+1){eax=net.call(0x574a80u,{c,net.u32(x)+1u});if(eax)return true;}
        if(net.u32(x+8u)==1u&&(net.i32(x)>1||net.u32(net.u32(x+0xcu))>=b)){
            net.p32(x+8u,0);eax=net.call(0x576b00u,{x,b,c});net.p32(c+8u,1u);net.p32(x+8u,1u);return true;}
        const std::int32_t old=net.i32(c);net.p32(c+8u,0);
        std::uint32_t src=net.u32(x+0xcu),dst=net.u32(c+0xcu);std::int32_t ix;
        if(!net.u32(x+8u)){
            std::uint32_t t=net.u32(src)+b;net.p32(dst,t&0xfffffffu);std::uint32_t mu=t>>28;src+=4u;dst+=4u;ix=1;
            for(;ix<net.i32(x);++ix,src+=4u,dst+=4u){t=net.u32(src)+mu;net.p32(dst,t&0xfffffffu);mu=t>>28;}
            net.p32(dst,mu);dst+=4u;++ix;net.p32(c,net.u32(x)+1u);}
        else{net.p32(c,1u);net.p32(dst,net.u32(x)==1u?b-net.u32(net.u32(x+0xcu)):b);dst+=4u;ix=1;}
        for(;ix<old;++ix,dst+=4u)net.p32(dst,0);
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    case 0x578f50u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),radix=a(1),out=a(2);   // the text size of a bignum in radix a1 (2..64; bits + sign + 1 for radix 2, else digits by 5781C0 divisions of a 576240 copy, + sign + 1): *a2; 0, the error or -3 (cdecl)
        net.p32(out,0);
        if(radix==2u){std::uint32_t bits=0;const std::uint32_t n=net.u32(x);
            if(n){bits=n*0x1cu-0x1cu;for(std::uint32_t q=net.u32(net.u32(x+0xcu)+n*4u-4u);q;q>>=1)++bits;}
            net.p32(out,(net.u32(x+8u)==1u?1u:0u)+bits+1u);eax=0;return true;}
        if(std::int32_t(radix)<2||std::int32_t(radix)>0x40){eax=0xfffffffdu;return true;}
        if(!net.u32(x)){net.p32(out,2u);eax=0;return true;}
        std::uint32_t digs=net.u32(x+8u)==1u?1u:0u;
        eax=net.call(0x576240u,{L(0),x});if(eax)return true;
        net.p32(L(8),0);
        while(net.u32(L(0))){
            if(const std::uint32_t e=net.call(0x5781c0u,{L(0),radix,L(0),L(0x10)})){net.call(0x574790u,{L(0)});eax=e;return true;}
            ++digs;}
        net.call(0x574790u,{L(0)});net.p32(out,digs+1u);eax=0;return true;}
    // a session's closing (560040: logged line 0x5AA, a 564440 record) or start (55FB10: a 5641E0 record, then logged line 0x563 with the id +C4 / +C8) message: the new record (a reference) queued as {record, 0} at the +94 list's end (55F070); 560040 restarts the +100 timer (565B00): AL
    case 0x560040u:case 0x55fb10u:{const bool close=pc==0x560040u;
        if(close)OR2_BD_ASSERT(0x6087e8u,0x609100u,0x5aau,0x5ea764u,0x607f64u,0x609140u)
        std::uint32_t r=net.call(0x5231d0u,{0x14u});
        if(r)r=net.call(close?0x564440u:0x5641e0u,{},r);
        const auto rel=[&]{if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}};
        N::Frame L(net,0x10);
        if(r)net.p32(r+4u,net.u32(r+4u)+2u);
        net.p32(L(4),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.p8(L(8),0);
        rel();
        net.call(0x55f070u,{net.u32(ecx+0x98u),L(4)},ecx+0x94u);
        rel();
        if(close)net.call(0x565b00u,{},ecx+0x100u);
        else{N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608fd8u,0x563u,0x5ea764u},M(0)),0x607f64u,0x609014u,net.u32(ecx+0xc4u),net.u32(ecx+0xc8u)});}
        rel();eax=1u;return true;}
    case 0x52b500u:{N::Frame L(net,0x40);const std::uint32_t items=a(1),n=a(2);   // a request: a 0 type-3 byte, the typed 32-bit a0, a type 8 count a2, then a2 typed 64-bit values from the array a1, sent through [this]'s 52E620(&task, 4, 4, &stream): [+4] = its result; the task; ret 0xC
        net.call(0x523a50u,{0,1u},L(0x14));
        net.call(0x523cd0u,{3u},L(0x14));net.p8(L(0),0);net.call(0x5236e0u,{L(0),8u},L(0x14));
        net.call(0x523cd0u,{7u},L(0x14));net.p32(L(8),a(0));net.call(0x5236e0u,{L(8),0x20u},L(0x14));
        net.call(0x523cd0u,{8u},L(0x14));net.p32(L(0x38),n);net.call(0x5236e0u,{L(0x38),0x20u},L(0x14));
        for(std::uint32_t i=0;i<n;++i){
            const std::uint32_t lo=net.u32(items+i*8u),hi=net.u32(items+i*8u+4u);   // read before the type byte goes out
            net.call(0x523cd0u,{0xau},L(0x14));
            net.p32(L(8),lo);net.p32(L(0xc),hi);net.call(0x5236e0u,{L(8),0x40u},L(0x14));}
        net.p32(L(4),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(4),4u,4u,L(0x14)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(4));net.call(0x523520u,{},L(0x14));eax=r;return true;}
    case 0x560b80u:{const std::uint32_t st=net.u32(ecx+0xc0u);   // a session's close: state 3 (line 0x48E) or 5 (line 0x493, then 55FEE0 must agree) -> state 6, logged (line 0x49E), 55EEE0, the +118 timer; other states logged (line 0x498); AL = 1; ret 4
        if(st!=3u&&st!=5u){N::Frame M(net,0x10);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x6093e0u,0x498u,0x5ea6b8u},M(0)),0x607f64u,0x609438u,st});eax=1u;return true;}
        OR2_BD_ASSERT(0x6087e8u,0x6093e0u,st==3u?0x48eu:0x493u,0x5ea764u,0x607f64u,st==3u?0x609370u:0x6093c4u)
        net.p32(ecx+0xc0u,6u);
        if(st==3u||(net.call(0x55fee0u,{},ecx)&0xffu)){
            OR2_BD_ASSERT(0x6087e8u,0x6093e0u,0x49eu,0x5ea764u,0x607f64u,0x60938cu)
            net.call(0x55eee0u,{},ecx);net.call(0x565af0u,{},ecx+0x118u);}
        eax=1u;return true;}
    case 0x56d700u:{N::Frame L(net,0x20);   // a datagram a1 / a2 dispatched by its header type (56F580 header, 56F720 read, 56F5C0 type): 1 56C550, 2 56D590, 3 56C620, 4 56CE70, 5 56B2A0 (a0, a1, a2), 6 56BEF0 (a0..a5); else -2; ret 0x18
        net.call(0x56f580u,{},L(4));
        if(!(net.call(0x56f720u,{a(1),a(2),0,L(0)},L(4))&0xffu)){eax=0xfffffffeu;return true;}
        static const std::uint32_t handlers[5]={0x56c550u,0x56d590u,0x56c620u,0x56ce70u,0x56b2a0u};
        const std::uint32_t t=(net.call(0x56f5c0u,{},L(4))&0xffu)-1u;
        if(t<5u){eax=net.call(handlers[t],{a(0),a(1),a(2)},ecx);return true;}
        if(t==5u){eax=net.call(0x56bef0u,{a(0),a(1),a(2),a(3),a(4),a(5)},ecx);return true;}
        eax=0xfffffffeu;return true;}
    case 0x5248e0u:{const std::uint32_t src=a(0),arr=ecx+8u;   // an address set (vtable 5EA9C4) from the 8-byte item array a0 (copied, 433A40), the address a1 at +14, +20 = 1, +24 = a2; 1..3 items asserted (lines 0x22 / 0x23); 524610; ret 0xC
        net.p32(ecx+4u,0);net.p32(ecx,0x5ea9c4u);
        net.p32(arr+4u,net.u32(src+4u));net.p32(arr+8u,net.u32(src+8u));
        const std::uint32_t d=net.call(0x5231d0u,{net.u32(src+4u)<<3});
        net.call(0x433a40u,{d,net.u32(src),net.u32(src+8u)},arr);net.p32(arr,d);
        net.call(0x524ea0u,{a(1)},ecx+0x14u);
        net.p8(ecx+0x20u,1u);net.p32(ecx+0x24u,a(2));
        do{if(!net.u32(src+8u))OR2_BD_ASSERT(0x5ea8ecu,0x5ea9e8u,0x22u,0x627e10u,0x6255d5u,0x5eaa60u)}while(net.u8(0x85dea4u));
        do{if(net.u32(src+8u)>3u)OR2_BD_ASSERT(0x5ea8ecu,0x5ea9e8u,0x23u,0x627e10u,0x6255d5u,0x5ea9c8u)}while(net.u8(0x85dea4u));
        net.call(0x524610u,{},ecx);eax=ecx;return true;}
    case 0x52d7c0u:{N::Frame L(net,0x10);const std::uint32_t r=a(2);   // a lobby joined: the text a1 parsed into +1C (52DBF0), +18 = a2; unless busy (+10): 52CCC0(&tmp, +8, a0) kept in +14 (a reference), 52C440: AL; a2 (a by-value reference) released; ret 0xC
        net.call(0x52dbf0u,{a(1),ecx+0x1cu});
        net.p32(ecx+0x18u,r);
        const auto rel=[&]{if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}};
        if(net.u32(ecx+0x10u)){rel();eax=0;return true;}
        net.p32(L(0),a(1));
        const std::uint32_t p=net.call(0x52ccc0u,{L(0),net.u32(ecx+8u),a(0)},ecx);
        const std::uint32_t f=ecx+0x14u;
        if(p!=f){if(const std::uint32_t o=net.u32(f)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
            net.p32(f,net.u32(p));if(net.u32(p))net.p32(net.u32(p)+4u,net.u32(net.u32(p)+4u)+1u);}
        if(const std::uint32_t t=net.u32(L(0))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
        net.call(0x52c440u,{},ecx);
        rel();eax=1u;return true;}
    case 0x562f30u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0);   // a data packet written into a0 (a1 bytes; 564D40 header): BYTE +14, the payload length, the 525F30 byte, WORD +18, then the +10 record's payload (55C950 part: data +8, length +10); the size, asserted within a1 (line 0x4C); ret 8
        std::uint32_t w=net.call(0x564d40u,{buf,a(1)},ecx);
        const auto part=[&](std::uint32_t off,bool word){const std::uint32_t p=net.call(0x55c950u,{L(0)},net.u32(ecx+0x10u));
            const std::uint32_t v=word?net.u16(net.u32(p)+off):net.u32(net.u32(p)+off);
            if(const std::uint32_t t=net.u32(L(0))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
            return v;};
        const std::uint32_t data=part(8u,false),len=part(0x10u,true);
        const std::uint32_t b=net.call(0x525f30u,{},net.u32(ecx+0x10u))&0xffu;
        net.p8(buf+w,net.u8(ecx+0x14u));net.p16(buf+w+1u,std::uint16_t(len));net.p8(buf+w+3u,b);w+=4u;
        net.p16(buf+w,net.u16(ecx+0x18u));w+=2u;
        net.movs(buf+w,data,len);w+=len;
        do{if(w>a(1))OR2_BD_ASSERT(0x609c44u,0x609c60u,0x4cu,0x627e10u,0x6255d5u,0x609cb4u)}while(net.u8(0x85dea4u));
        eax=w;return true;}
    case 0x529c20u:{N::Frame L(net,0x420);const std::uint32_t st=a(0);   // a reply's blob: header fields (5292B0, a copy of the stream a0) and up to 0x400 bytes (527310) put in a new byte buffer (vtable 5EBA98, 0x10 bytes) handed to +C0 (526A50); a0 released; AL = both reads went
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        const bool head=(net.call(0x5292b0u,{st},ecx)&0xffu)!=0;
        net.p32(L(4),0);
        const bool ok=head&&(net.call(0x527310u,{L(0xc),L(4)},st)&0xffu);
        const std::uint32_t len=net.u32(L(4));
        std::uint32_t o=net.call(0x5231d0u,{0x10u});
        if(o){net.p32(o+4u,0);net.p32(o,0x5eba98u);net.p32(o+8u,len);net.p32(o+0xcu,net.call(0x5231d0u,{len}));}
        std::uint32_t e=net.call(0x526a50u,{o},ecx+0xc0u);   // EAX: 526A50's or the stream's destructor's, AL = ok
        net.movs(net.u32(net.u32(ecx+0xc0u)+0xcu),L(0xc),len);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))e=net.vcall_eax(st,0,{1u});}
        eax=(e&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x56b2a0u:{N::Frame L(net,0x60);   // a reset datagram a1 / a2 (56F7B0 header, 56F860 read) for this connection (WORD +5E): its source a0 as text (525000, 0x16 bytes, asserted line 0x27B), then rejected (563B10; line 0x285) or accepted (line 0x280: +38 = 0); always -2; ret 0xC
        net.call(0x56f7b0u,{},L(4));
        if(!(net.call(0x56f860u,{a(1),a(2),0,L(0)},L(4))&0xffu)||(net.call(0x56f5d0u,{},L(4))&0xffffu)!=net.u16(ecx+0x5eu)){eax=0xfffffffeu;return true;}
        do{if(!net.call(0x525000u,{L(0x34),0x16u},a(0)))OR2_BD_ASSERT(0x60bb6cu,0x60bc78u,0x27bu,0x627e10u,0x6255d5u,0x60bcd0u)}while(net.u8(0x85dea4u));
        {N::Frame M(net,0x10);
         if(net.call(0x563b10u,{},L(4)))net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bc78u,0x285u,0x5ea6b8u},M(0)),0x60bbd4u,0x60bc40u,L(0x34)});
         else{net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bc78u,0x280u,0x5ea764u},M(0)),0x60bbd4u,0x60bbf8u,L(0x34)});net.p32(ecx+0x38u,0);}}
        eax=0xfffffffeu;return true;}
    case 0x56e4b0u:{N::Frame L(net,0x20);const std::uint32_t key=a(0),map=ecx+0x5cu;   // a channel's listeners (the +5C map entry for the by-value key a0, 56D9D0; copied with 56DFD0) each told (their +1C handler's slot 4 with the item reference), then the entry erased (56E270); a missing key logged (line 0x84); a0 released; ret 4
        net.p32(L(0x18),key);
        if(net.call(0x56d9d0u,{L(0x18)},map)){
            net.p32(L(4),0);net.p32(L(8),0);net.p32(L(0xc),0);
            if(const std::uint32_t e=net.call(0x56d9d0u,{L(0x18)},map))net.call(0x56dfd0u,{e},L(4));
            const std::uint32_t n=net.u32(L(0xc));
            for(std::uint32_t i=0;i<n;++i){
                const std::uint32_t r=net.u32(net.call(0x56daa0u,{i},L(4)));if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                const std::uint32_t h=net.u32(net.call(0x56daa0u,{i},L(4))+0x1cu);
                net.vcall(h,4u,{r});}
            net.call(0x56e270u,{L(0x18)},map);
            net.call(0x523200u,{net.u32(L(4))});}
        else OR2_BD_ASSERT(0x60caa8u,0x60cdd8u,0x84u,0x5ea6b8u,0x60ca60u,0x60ce34u)
        if(const std::uint32_t r=net.u32(L(0x18))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x55fc40u:{const std::uint32_t pk=a(0);   // unless closing (+9C) or the +64 sender refuses (561720), a new 5642D0 record (a reference) queued as {record, 0} at the +94 list's end (55F070); a0 (a by-value reference) released: AL; ret 4
        if(!net.u32(ecx+0x9cu)&&(!net.u32(ecx+0x64u)||(net.call(0x561720u,{},net.u32(ecx+0x64u))&0xffu))){
            std::uint32_t r=net.call(0x5231d0u,{0x14u});
            if(r)r=net.call(0x5642d0u,{},r);
            const auto rel=[&]{if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}};
            N::Frame L(net,0x10);
            if(r)net.p32(r+4u,net.u32(r+4u)+2u);
            net.p32(L(4),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.p8(L(8),0);
            rel();
            net.call(0x55f070u,{net.u32(ecx+0x98u),L(4)},ecx+0x94u);
            rel();rel();}
        if(pk){net.p32(pk+4u,net.u32(pk+4u)-1u);if(!net.u32(pk+4u))net.vcall(pk,0,{1u});}
        eax=1u;return true;}
    case 0x55e840u:{const std::uint32_t r=net.u32(a(0));   // a received message *a0 (a reference): reliable ones (56EE70 bit 0) to the +80 queue (562C20), others to the +68 window (made on demand: 562260, 0x21C bytes; 5627B0; a refusal logged, line 0x2F8): AL; ret 4
        if(r){net.p32(r+4u,net.u32(r+4u)+1u);net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        bool ok;
        if(net.call(0x56ee70u,{},r)&1u){if(r)net.p32(r+4u,net.u32(r+4u)+1u);ok=(net.call(0x562c20u,{r},ecx+0x80u)&0xffu)!=0;}
        else{if(!net.u32(ecx+0x68u)){std::uint32_t w=net.call(0x5231d0u,{0x21cu});if(w)w=net.call(0x562260u,{},w);net.p32(ecx+0x68u,w);}
            if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            ok=(net.call(0x5627b0u,{r},net.u32(ecx+0x68u))&0xffu)!=0;
            if(!ok)OR2_BD_ASSERT(0x6087e8u,0x6089b0u,0x2f8u,0x5ea6b8u,0x607f64u,0x608a04u)}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52a800u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);   // a reply's task: a typed 32-bit id read from the stream a0, its task made by the 52A240 registry (52EFE0) and fed (slot 4(the stream)); kept in the +8 list (52A130 grows) when 529B00 accepts its id +18 / +1C or it has none; a0 released: AL
        net.p32(L(0),0);net.p32(L(4),0);
        bool ok=(net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(0),0x20u},st)&0xffu);
        const std::uint32_t t=net.call(0x52efe0u,{net.u32(L(0))},net.call(0x52a240u,{}));
        if(t){net.p32(t+4u,net.u32(t+4u)+1u);
            if(ok){if(st)net.p32(st+4u,net.u32(st+4u)+1u);ok=(net.vcall(t,4u,{st})&0xffu)!=0;}
            if((net.call(0x529b00u,{net.u32(t+0x18u),net.u32(t+0x1cu)},ecx)&0xffu)||!(net.u32(t+0x18u)|net.u32(t+0x1cu))){
                const std::uint32_t arr=ecx+8u;
                if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x52a130u,{1u},arr);
                if(const std::uint32_t slot=net.u32(arr)+net.u32(arr+8u)*4u){net.p32(slot,t);net.p32(t+4u,net.u32(t+4u)+1u);}
                net.p32(arr+8u,net.u32(arr+8u)+1u);}
            net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(t,0,{1u});}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52b630u:{N::Frame L(net,0x50);   // a request: a 0 type-3 byte, the typed 32-bit a0, typed 64-bit a1:a2 and a3:a4, type 9 64-bit a5, sent through [this]'s 52E620(&task, 4, 5, &stream): [+4] = its result; the task; ret 0x18
        net.call(0x523a50u,{0,1u},L(0x10));
        net.call(0x523cd0u,{3u},L(0x10));net.p8(L(0),0);net.call(0x5236e0u,{L(0),8u},L(0x10));
        net.call(0x523cd0u,{7u},L(0x10));net.p32(L(8),a(0));net.call(0x5236e0u,{L(8),0x20u},L(0x10));
        net.call(0x523cd0u,{0xau},L(0x10));net.p32(L(8),a(1));net.p32(L(0xc),a(2));net.call(0x5236e0u,{L(8),0x40u},L(0x10));
        net.call(0x523cd0u,{0xau},L(0x10));net.p32(L(0x48),a(3));net.p32(L(0x4c),a(4));net.call(0x5236e0u,{L(0x48),0x40u},L(0x10));
        net.call(0x523cd0u,{9u},L(0x10));net.p32(L(0x48),a(5));net.p32(L(0x4c),0);net.call(0x5236e0u,{L(0x48),0x40u},L(0x10));
        net.p32(L(4),0);
        net.p32(ecx+4u,net.call(0x52e620u,{L(4),4u,5u,L(0x10)},net.u32(ecx)));
        const std::uint32_t r=net.u32(L(4));net.call(0x523520u,{},L(0x10));eax=r;return true;}
    case 0x572600u:{std::uint32_t in=a(0),out=a(1),len=a(2);const std::uint32_t ctx=a(3);   // CBC encryption of a2 bytes a0 -> a1 with the context a3 (cipher [a3], block +4, IV +8, key +88; the cipher table's CBC hook 85F108 or its block encrypt 85F0EC): 0, an error or 0x10 (cdecl)
        if(!in)net.call(0x536d60u,{0x734b44u,0x734b28u,0x28u});
        if(!out)net.call(0x536d60u,{0x734b6cu,0x734b50u,0x29u});
        if(!ctx)net.call(0x536d60u,{0x734b94u,0x734b78u,0x2au});
        eax=net.call(0x57f1f0u,{net.u32(ctx)});if(eax)return true;
        const std::int32_t bl=net.i32(ctx+4u);
        if(bl<0||bl>0x80){eax=0x10u;return true;}
        if(!bl)throw std::runtime_error("network: 572600 divides by zero (the x86 #DE)");
        if(len%std::uint32_t(bl)||(len&3u)){eax=0x10u;return true;}
        if(const std::uint32_t hook=net.u32(net.u32(ctx)*0x4cu+0x85f108u)){net.call(hook,{in,out,len,ctx+8u,ctx+0x88u});eax=0;return true;}
        const std::uint32_t iv=ctx+8u;
        while(len){
            for(std::int32_t k=0;k<net.i32(ctx+4u);k+=4)net.p32(iv+std::uint32_t(k),net.u32(iv+std::uint32_t(k))^net.u32(in+std::uint32_t(k)));
            net.call(net.u32(net.u32(ctx)*0x4cu+0x85f0ecu),{iv,out,ctx+0x88u});
            for(std::int32_t k=0;k<net.i32(ctx+4u);k+=4)net.p32(iv+std::uint32_t(k),net.u32(out+std::uint32_t(k)));
            const std::uint32_t n=net.u32(ctx+4u);out+=n;in+=n;len-=n;}
        eax=0;return true;}
    case 0x526d10u:{N::Frame L(net,0x10);   // the +2C source's messages (slot 0xC(&msg)) dispatched by type (525F30): 1 to [+4] slot 4, others to [+C] (52A940) unless +10; each logged (line 0x9E); then [+2C] slot 0x10's result
        net.p32(L(0),0);
        if(!net.u32(ecx+0x2cu)){eax=0;return true;}
        while(net.vcall(net.u32(ecx+0x2cu),0xcu,{L(0)})&0xffu){
            const std::uint32_t m=net.u32(L(0));
            if((net.call(0x525f30u,{},m)&0xffu)==1u){if(m)net.p32(m+4u,net.u32(m+4u)+1u);net.vcall(net.u32(ecx+4u),4u,{m});}
            else if(!net.u32(ecx+0x10u)){if(m)net.p32(m+4u,net.u32(m+4u)+1u);net.call(0x52a940u,{m},net.u32(ecx+0xcu));}
            N::Frame M(net,0x10);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x5eb244u,0x5eb440u,0x9eu,0x5ea764u},M(0)),0x5eb2acu,0x5eb48cu,net.call(0x525f30u,{},net.u32(L(0)))&0xffu});}
        const std::uint32_t r=net.vcall(net.u32(ecx+0x2cu),0x10u);
        if(const std::uint32_t m=net.u32(L(0))){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=r;return true;}
    case 0x524440u:{N::Frame L(net,0x20);const std::uint32_t buf=a(0);   // an address set written into a0 (0x19 bytes, 524F40 each): three addresses (the +8 array's, empty 524E80 ones past its count), the address +14, the byte +24 (525AD0); asserted to fill 0x19 bytes (line 0x74); ret 4
        net.p32(L(0),0);net.call(0x524e80u,{},L(4));
        bool ok=true;
        for(std::uint32_t i=0;i<3u;++i){
            if(!ok)continue;
            const std::uint32_t ad=i<net.u32(ecx+0x10u)?net.call(0x524390u,{i},ecx+8u):L(4);
            ok=(net.call(0x524f40u,{buf,0x19u,net.u32(L(0)),L(0)},ad)&0xffu)!=0;}
        if(ok)ok=(net.call(0x524f40u,{buf,0x19u,net.u32(L(0)),L(0)},ecx+0x14u)&0xffu)!=0;
        if(ok){net.p32(L(0x10),net.u8(ecx+0x24u));ok=(net.call(0x525ad0u,{buf,0x19u,net.u32(L(0)),L(0),L(0x10),1u})&0xffu)!=0;}
        do{if(!ok||net.u32(L(0))!=0x19u)OR2_BD_ASSERT(0x5ea8ecu,0x5ea908u,0x74u,0x627e10u,0x6255d5u,0x5ea948u)}while(net.u8(0x85dea4u));
        eax=net.call(0x524cf0u,{},L(4));return true;}
    case 0x56ec40u:{N::Frame L(net,0x60);const std::uint32_t data=a(3),len=a(4);   // a datagram a3 / a4 from the by-value address a1:a2: type 0x28 (570AC0 / 570BA0, 56D830 on this - 4) or 0x29 (56EDE0 / 56EFA0, 56E960; 56EE00) read whole and handled, other types in 0x28..0x31 logged (line 0xA9): AL; the address destroyed (524CF0); ret 0x14
        net.p32(L(0x40),a(1));net.p32(L(0x44),a(2));net.p32(L(0x48),data);
        bool ok=false;const std::uint32_t t=net.u8(data);
        std::uint32_t e=(net.u32(TibBase)&0xffffff00u)|t;   // EAX: the type over fs:[0] (its SEH prologue), the last callee's in a handled type; AL = ok
        if(t==0x28u){net.call(0x570ac0u,{},L(0x10));
            e=net.call(0x570ba0u,{data,len,0,L(0x48)},L(0x10));
            if((e&0xffu)&&net.u32(L(0x48))==len){e=net.call(0x56d830u,{L(0x10),L(0x40)},ecx-4u);ok=(e&0xffu)!=0;}}
        else if(t==0x29u){net.call(0x56ede0u,{},L(0x10));
            if((net.call(0x56efa0u,{data,len,0,L(0x48)},L(0x10))&0xffu)&&net.u32(L(0x48))==len)ok=(net.call(0x56e960u,{L(0x10),L(0x40)},ecx-4u)&0xffu)!=0;
            e=net.call(0x56ee00u,{},L(0x10));}
        else if(t>0x29u&&t<=0x31u){e=t-0x29u;OR2_BD_ASSERT(0x60caa8u,0x60cf80u,0xa9u,0x5ea6b8u,0x60ca60u,0x60cfe4u)}
        net.call(0x524cf0u,{},L(0x40));
        eax=(e&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x56e370u:{N::Frame L(net,0x30);const std::uint32_t map=ecx+0x5cu,v=a(1);   // a channel's listeners (the +5C map entry for the by-value key a0) given the 8-byte value *a1 (+20 / +24) and a new id each (+18 counter) in the +74 map (56E080), then the entry erased (56E270); a missing key logged (line 0x71); a0 released; ret 8
        net.p32(L(0x28),a(0));
        if(net.call(0x56d9d0u,{L(0x28)},map)){
            net.p32(L(8),0);net.p32(L(0xc),0);net.p32(L(0x10),0);
            if(const std::uint32_t e=net.call(0x56d9d0u,{L(0x28)},map))net.call(0x56dfd0u,{e},L(8));
            for(std::uint32_t i=0;i<net.u32(L(0x10));++i){
                const std::uint32_t lo=net.u32(v),hi=net.u32(v+4u);
                const std::uint32_t e=net.call(0x56daa0u,{i},L(8));net.p32(e+0x20u,lo);net.p32(e+0x24u,hi);
                net.p32(L(0),net.u32(ecx+0x18u));net.p32(ecx+0x18u,net.u32(ecx+0x18u)+1u);
                net.call(0x56e080u,{L(0),net.call(0x56daa0u,{i},L(8))},ecx+0x74u);}
            net.call(0x56e270u,{L(0x28)},map);
            net.call(0x523200u,{net.u32(L(8))});}
        else OR2_BD_ASSERT(0x60caa8u,0x60cd30u,0x71u,0x5ea6b8u,0x60ca60u,0x60cd9cu)
        if(const std::uint32_t r=net.u32(L(0x28))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x52f580u:{N::Frame L(net,0x420);const std::uint32_t st=a(0);   // a reply's blob: header fields (52F4B0, a copy of the stream a0) and up to 0x400 bytes (527310) put in a new 52F380 buffer held at +78 (a reference); a0 released; AL = both reads went
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        const bool head=(net.call(0x52f4b0u,{st},ecx)&0xffu)!=0;
        net.p32(L(4),0);
        const bool ok=head&&(net.call(0x527310u,{L(0xc),L(4)},st)&0xffu);
        const std::uint32_t len=net.u32(L(4));
        std::uint32_t o=net.call(0x5231d0u,{0x10u});
        if(o)o=net.call(0x52f380u,{len},o);
        std::uint32_t e=net.u32(ecx+0x78u);   // EAX: the old +78, a destructor's, AL = ok
        if(const std::uint32_t r=net.u32(ecx+0x78u)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0x78u))e=net.vcall_eax(net.u32(ecx+0x78u),0,{1u});}
        net.p32(ecx+0x78u,o);if(o)net.p32(o+4u,net.u32(o+4u)+1u);
        net.movs(net.u32(net.u32(ecx+0x78u)+0xcu),L(0xc),len);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))e=net.vcall_eax(st,0,{1u});}
        eax=(e&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x5690a0u:{N::Frame L(net,0x50);const std::uint32_t p=a(0);   // a peer's link state (*a0's +8: 0 -> 0, 1 -> 1, 3 -> the +E0 map's channel 56B220 for *a0 + C, 2 / 4 / a missing channel logged -> 3, others 0); its address as text first (55DC10 registry's 566FD0, 0x16 bytes); ret 4
        net.call(0x566fd0u,{p,L(0x30),0x16u},net.call(0x55dc10u,{}));
        const std::uint32_t st=net.u32(net.u32(p)+8u);
        std::uint32_t line=0,fn=0x5ea764u,b2=0;
        switch(st){
        case 0:eax=0;return true;
        case 1:eax=1u;return true;
        case 2:line=0x5au;b2=0x60b480u;break;
        case 3:{const std::uint32_t r=net.call(0x5678c0u,{net.u32(p)+0xcu},ecx+0xe0u);
            if(r&&net.u32(r)){eax=net.call(0x56b220u,{},net.u32(r));return true;}
            line=0x6au;fn=0x5ea554u;b2=0x60b46cu;break;}
        case 4:line=0x70u;b2=0x60b440u;break;
        default:eax=0;return true;}
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b3d8u,line,fn},M(0)),0x60b01cu,b2,L(0x30)});}
        eax=3u;return true;}
    case 0x56bb10u:{N::Frame L(net,0x20);const std::uint32_t h=a(0),win=ecx+0x68u;   // a datagram header a0 for this connection (WORD +5E): its 16-bit sequence (56F5E0) widened from the window's last (+6C, 566450) and offered to the window (58E7B0): -1 / 1 / 2 (logged, line 0x3E9) AL = 1, others logged (line 0x3F5) AL = 0; a foreign connection logged (line 0x3FC), AL = 0; ret 4
        net.call(0x566230u,{0xffffffffu},L(4));
        if((net.call(0x56f5d0u,{},h)&0xffffu)!=net.u16(ecx+0x5eu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60c078u,0x3fcu,0x5ea6b8u,0x60bbd4u,0x60c01cu) eax&=0xffffff00u;return true;}
        net.p32(L(0x10),net.u32(net.call(0x535ef0u,{},win)));
        net.call(0x566450u,{L(0x10),net.call(0x56f5e0u,{},h)&0xffffu,0x10u},L(0));
        const std::uint32_t r=net.call(0x58e7b0u,{L(0)},win);
        if(r==0xffffffffu||r==1u){eax=1u;return true;}
        N::Frame M(net,0x10);
        if(r==2u){const std::uint32_t got=net.call(0x48c360u,{},L(0x10)),want=net.call(0x48c360u,{},L(0));
            net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c078u,0x3e9u,0x5ea764u},M(0)),0x60bbd4u,0x60c03cu,want,got});eax=1u;return true;}
        eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c078u,0x3f5u,0x5ea6b8u},M(0)),0x60bbd4u,0x60c0bcu})&0xffffff00u;return true;}
    case 0x527fe0u:{N::Frame L(net,0x60);const std::uint32_t st=a(1),arr=ecx+4u;   // a0 records read from the stream a1 (typed 64-bit, 52B9F0 0x40 text, a typed bool at +48) appended to the +4 array (0x50 bytes each, 527EE0 grows; appended even after a failed read); a1 released: AL
        bool ok=true;
        for(std::uint32_t n=a(0);n;--n){
            if(ok){ok=(net.call(0x523580u,{0xau},st)&0xffu)&&(net.call(0x523300u,{L(8),0x40u},st)&0xffu)&&
                    (net.call(0x52b9f0u,{L(0x10),0x40u},st)&0xffu)&&(net.call(0x523580u,{1u},st)&0xffu);
                if(ok){net.p8(L(0x58),0);ok=(net.call(0x523300u,{L(0x58),1u},st)&0xffu)!=0;if(ok)net.p8(L(0x50),net.u8(L(0x58))?1u:0u);}}
            if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x527ee0u,{1u},arr);
            if(const std::uint32_t d=net.u32(arr)+net.u32(arr+8u)*0x50u)net.movs(d,L(8),0x50u);
            net.p32(arr+8u,net.u32(arr+8u)+1u);}
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52f220u:{const std::uint32_t st=a(0);   // 52F0A0(a copy of the stream a0), a typed 64-bit +28 and 52B9F0(+30, 0x40); a0 released: AL; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        const bool ok=(net.call(0x52f0a0u,{st},ecx)&0xffu)&&(net.call(0x523580u,{0xau},st)&0xffu)&&(net.call(0x523300u,{ecx+0x28u,0x40u},st)&0xffu)&&
            (net.call(0x52b9f0u,{ecx+0x30u,0x40u},st)&0xffu);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52f2d0u:{N::Frame L(net,0x10);const std::uint32_t st=a(0);   // 52F220(a copy of the stream a0), then a blob into +78 (527310): AL; a0 released; ret 4
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        const bool head=(net.call(0x52f220u,{st},ecx)&0xffu)!=0;
        net.p32(L(0),0);
        const bool ok=head&&(net.call(0x527310u,{ecx+0x78u,L(0)},st)&0xffu);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x568e10u:{const std::uint32_t map=ecx+0xe0u;   // a channel set's destructor (vtable 60B3C4): the +E0 map's objects deleted (next +C, address keys +4 hashed by 525050), the +1A0 list freed, +110 (568D80), +F8 (567E20) and +E0 (568370) emptied and their buckets freed, +8 (56A190)
        net.p32(ecx,0x60b3c4u);
        std::uint32_t nd=0;
        if(net.u32(map)){const std::uint32_t cap=net.u32(map+4u);std::uint32_t i=0;
            while(i<cap&&!net.u32(net.u32(map+0x10u)+i*4u))++i;
            nd=net.u32(net.u32(map+0x10u)+i*4u);}
        while(nd){
            if(const std::uint32_t o=net.u32(nd))net.vcall(o,0,{1u});
            if(net.u32(nd+0xcu)){nd=net.u32(nd+0xcu);continue;}
            const std::uint32_t h=net.call(0x525050u,{},nd+4u),cap=net.u32(map+4u);
            std::uint32_t i=((cap-1u)&h)+1u;nd=0;
            for(;i<cap;++i)if(net.u32(net.u32(map+0x10u)+i*4u)){nd=net.u32(net.u32(map+0x10u)+i*4u);break;}}
        net.call(0x523200u,{net.u32(ecx+0x1a0u)});
        net.p32(ecx+0x1a0u,0);net.p32(ecx+0x1a8u,0);net.p32(ecx+0x1a4u,0);
        net.call(0x568d80u,{},ecx+0x110u);
        net.call(0x567e20u,{},ecx+0xf8u);net.call(0x523200u,{net.u32(ecx+0xf8u+0x10u)});
        net.call(0x568370u,{},map);net.call(0x523200u,{net.u32(map+0x10u)});
        eax=net.call(0x56a190u,{},ecx+8u);return true;}
    case 0x530190u:{const std::uint32_t kp=a(0),nil=ecx+4u;   // red-black tree insert (top-down: [this] root, +4 the nil node, +14 count, +18..+24 the cursor and its parent / grandparent / great-grandparent; nodes {key, left, right, colour 1 = black}) of the key reference *a0: AL = 0 when present; 52FEB0 rebalances
        net.p32(ecx+0x18u,net.u32(ecx));net.p32(ecx+0x1cu,nil);net.p32(ecx+0x20u,nil);net.p32(ecx+0x24u,nil);
        {const std::uint32_t r=net.u32(ecx);
         if(!net.u32(net.u32(r+4u)+0xcu)&&!net.u32(net.u32(r+8u)+0xcu)){net.p32(net.u32(r+4u)+0xcu,1u);net.p32(net.u32(net.u32(ecx)+8u)+0xcu,1u);}}
        bool less=false;
        while(net.u32(ecx+0x18u)!=nil){
            const std::uint32_t cur=net.u32(ecx+0x18u),k=net.u32(kp),nk=net.u32(cur);
            less=k<nk;
            if(!less&&nk>=k){eax=0;return true;}
            net.p32(ecx+0x24u,net.u32(ecx+0x20u));net.p32(ecx+0x20u,net.u32(ecx+0x1cu));net.p32(ecx+0x1cu,cur);
            net.p32(ecx+0x18u,net.u32(cur+(less?4u:8u)));
            const std::uint32_t c=net.u32(ecx+0x18u);
            if(!net.u32(net.u32(c+4u)+0xcu)&&!net.u32(net.u32(c+8u)+0xcu))net.call(0x52feb0u,{kp},ecx);}
        std::uint32_t nd=net.call(0x5231d0u,{0x10u});
        if(nd){const std::uint32_t k=net.u32(kp);net.p32(nd,k);if(k)net.p32(k+4u,net.u32(k+4u)+1u);net.p32(nd+4u,nil);net.p32(nd+8u,nil);net.p32(nd+0xcu,1u);}
        net.p32(ecx+0x18u,nd);net.p32(ecx+0x14u,net.u32(ecx+0x14u)+1u);
        if(net.u32(ecx)==nil){net.p32(ecx,nd);eax=1u;return true;}
        net.p32(net.u32(ecx+0x1cu)+(less?4u:8u),nd);
        if(net.u32(net.u32(ecx+0x1cu)+0xcu)==1u)net.p32(net.u32(ecx+0x18u)+0xcu,0);
        else net.call(0x52feb0u,{kp},ecx);
        eax=1u;return true;}
    case 0x563c40u:{N::Frame L(net,0x280);const std::uint32_t pkt=a(0),len=a(1);   // a keyed packet a0 / a1 (more than 0x14 bytes) checked: its first 0x14 bytes must equal the MAC (5665F0 keyed by 85EB80, 0x14) of the rest; then +8 / +C / +14 / +10 = its dwords +18..+24 and *a2 = 0x28: 1; a mismatch logged (line 0x83): 0; ret 0xC
        std::uint32_t r=0;
        if(len>0x14u){
            net.call(0x5665f0u,{0x85eb80u,0x14u},L(0x2c));
            net.call(0x566500u,{pkt+0x14u,len-0x14u},L(0x2c));
            net.p32(L(4),0x14u);net.call(0x566570u,{L(0x18),L(4)},L(0x2c));
            bool same=true;for(std::uint32_t k=0;k<0x14u;k+=4u)if(net.u32(pkt+k)!=net.u32(L(0x18)+k)){same=false;break;}
            if(same){net.p32(ecx+8u,net.u32(pkt+0x18u));net.p32(ecx+0xcu,net.u32(pkt+0x1cu));net.p32(ecx+0x14u,net.u32(pkt+0x20u));net.p32(ecx+0x10u,net.u32(pkt+0x24u));
                r=0x28u;net.p32(a(2),0x28u);}
            else OR2_BD_ASSERT(0x609cf8u,0x609d10u,0x83u,0x5ea6b8u,0x609d78u,0x609d8cu)
            net.call(0x5664f0u,{},L(0x2c));}
        eax=r?1u:0u;return true;}
    case 0x5710a0u:{const std::uint32_t out=a(0),lenp=a(1),priv=a(2),key=a(3);   // a key exported into a0 (*a1 bytes room): byte +4 = a2, +5 = the key size / 8 (60D668 table), the public value +18 (575030 size at +6, 579480 bytes at +A), for a2 = 0 the private value +8 after its size; header 57CE20(a0, 1, 0); *a1 = the length: 0, 6 (too small), 0xF (no private part) or a mapped error (cdecl)
        if(!out)net.call(0x536d60u,{0x733f88u,0x733f78u,0x165u});
        if(!lenp)net.call(0x536d60u,{0x733fa4u,0x733f94u,0x166u});
        if(!key)net.call(0x536d60u,{0x733fc4u,0x733fb4u,0x167u});
        if(net.u32(lenp)<6u){eax=6u;return true;}
        if(!priv&&net.u32(key+4u)){eax=0xfu;return true;}
        net.p8(out+4u,priv);
        net.p8(out+5u,std::uint32_t(net.i32(net.u32(key)*0x10u+0x60d668u)/8));
        if(net.u32(lenp)<0xau){eax=6u;return true;}
        const std::uint32_t n=net.call(0x575030u,{key+0x18u});
        std::uint32_t end=n+0xau;net.p32(out+6u,n);
        if(end>net.u32(lenp)){eax=6u;return true;}
        if(const std::uint32_t e=net.call(0x579480u,{key+0x18u,out+0xau})){eax=net.call(0x574700u,{e});return true;}
        if(!priv){const std::uint32_t at=end+4u;
            if(at>net.u32(lenp)){eax=6u;return true;}
            const std::uint32_t m=net.call(0x575030u,{key+8u});net.p32(out+end,m);end=m+at;
            if(end>net.u32(lenp)){eax=6u;return true;}
            if(const std::uint32_t e=net.call(0x579480u,{key+8u,out+at})){eax=net.call(0x574700u,{e});return true;}}
        net.call(0x57ce20u,{out,1u,0});
        net.p32(lenp,end);eax=0;return true;}
    case 0x532bd0u:{N::Frame L(net,0x10);const std::uint32_t to=a(1);   // a one-byte message (type 0x16 record 55C690, a typed byte a0 in its stream) offered to a1 (slot 8(record, 1)) and handed on (531CE0(a1, 0)); a1 (a by-value reference) released: AL = slot 8's
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{0x16u,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(4)},rec);
        const std::uint32_t st=net.u32(L(4));
        net.p8(L(0),a(0));
        net.call(0x523cd0u,{3u},st);net.call(0x5236e0u,{L(0),8u},st);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        const std::uint32_t ok=net.vcall(to,8u,{rec,1u})&0xffu;
        net.p32(to+4u,net.u32(to+4u)+1u);
        net.call(0x531ce0u,{to,0},ecx);
        if(const std::uint32_t s=net.u32(L(4))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(4)),0,{1u});net.p32(L(4),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        net.p32(to+4u,net.u32(to+4u)-1u);if(!net.u32(to+4u))net.vcall(to,0,{1u});
        eax=ok;return true;}
    case 0x5258c0u:{const std::uint32_t map=ecx+4u;   // a tree of text-keyed maps destroyed: each node's child (5258C0, freed) over the +4 map (next +8, text keys +4 hashed h * 31 + signed byte: 523D50 length, 48C360 data), the +1C list freed, the map emptied (5257E0) and its buckets freed, the base 523DF0
        std::uint32_t nd=0;
        if(net.u32(map)){const std::uint32_t cap=net.u32(map+4u);std::uint32_t i=0;
            while(i<cap&&!net.u32(net.u32(map+0x10u)+i*4u))++i;
            nd=net.u32(net.u32(map+0x10u)+i*4u);}
        while(nd){
            if(const std::uint32_t c=net.u32(nd)){net.call(0x5258c0u,{},c);net.call(0x523200u,{c});}
            if(net.u32(nd+8u)){nd=net.u32(nd+8u);continue;}
            const std::uint32_t n=net.call(0x523d50u,{},nd+4u),d=net.call(0x48c360u,{},nd+4u);
            std::uint32_t h=0;for(std::uint32_t i=0;i<n;++i)h=h*0x1fu+std::uint32_t(std::int32_t(std::int8_t(net.u8(d+i))));
            const std::uint32_t cap=net.u32(map+4u);std::uint32_t i=((cap-1u)&h)+1u;nd=0;
            for(;i<cap;++i)if(net.u32(net.u32(map+0x10u)+i*4u)){nd=net.u32(net.u32(map+0x10u)+i*4u);break;}}
        net.call(0x523200u,{net.u32(ecx+0x1cu)});
        net.p32(ecx+0x1cu,0);net.p32(ecx+0x24u,0);net.p32(ecx+0x20u,0);
        net.call(0x5257e0u,{},map);net.call(0x523200u,{net.u32(map+0x10u)});
        eax=net.call(0x523df0u,{},ecx);return true;}
    case 0x56b530u:{N::Frame L(net,0x670);   // a connection's key packet: the 0x8C-byte key block (565840 of +10; asserted line 0x35A), a 56FAD0(WORD +60) packet written (56FA10, asserted line 0x362) and sent ([+8] slot 0x10 to a0), logged (line 0x366); ret 8
        net.p32(L(0),0x8cu);
        if(!(net.call(0x565840u,{L(0x18),L(0)},net.u32(ecx+0x10u))&0xffu)||net.u32(L(0))!=0x8cu)
            OR2_BD_ASSERT(0x60bb6cu,0x60bda8u,0x35au,0x5ea6b8u,0x60bbd4u,0x60be10u)
        net.call(0x56fad0u,{net.u16(ecx+0x60u),L(0x18)},L(0xa4));
        do{if(!(net.call(0x56fa10u,{L(0x13c),0x530u,0,L(4)},L(0xa4))&0xffu))OR2_BD_ASSERT(0x60bb6cu,0x60bda8u,0x362u,0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
        net.vcall(net.u32(ecx+8u),0x10u,{a(0),L(0x13c),net.u32(L(4))});
        {N::Frame M(net,0x10);eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bda8u,0x366u,0x5ea764u},M(0)),0x60bbd4u,0x60bd74u,net.u16(ecx+0x5eu),net.u16(ecx+0x60u)});}
        return true;}
    case 0x526e80u:   // a lobby's destructor (vtable 5EB4A8): the +4 object deleted, the six helpers +8 / +14 / +18 / +1C / +20 / +24 destroyed (49A650) and freed, +C (52A7D0) freed, the +30 / +2C references released, the base 5230C0
        net.p32(ecx,0x5eb4a8u);
        if(const std::uint32_t o=net.u32(ecx+4u))net.vcall(o,0,{1u});
        for(const std::uint32_t f:{8u,0x14u,0x18u,0x1cu,0x20u,0x24u})
            if(const std::uint32_t o=net.u32(ecx+f)){net.call(0x49a650u,{},o);net.call(0x523200u,{o});}
        if(const std::uint32_t o=net.u32(ecx+0xcu)){net.call(0x52a7d0u,{},o);net.call(0x523200u,{o});net.p32(ecx+0xcu,0);}
        for(const std::uint32_t f:{0x30u,0x2cu})
            if(const std::uint32_t r=net.u32(ecx+f)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)){if(net.u32(ecx+f))net.vcall(net.u32(ecx+f),0,{1u});net.p32(ecx+f,0);}}
        eax=net.call(0x5230c0u,{},ecx);return true;
    case 0x570600u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),size=a(1),pos=a(3);   // written to a0 / a1 at *a3 = a2 (56F660 header, 525AD0 fields: +C / +10 dwords, +14..+1C WORDs, the address +20 by 524F40): AL; on failure *a3 = a2; ret 0x10
        net.p32(pos,a(2));
        std::uint32_t e=net.call(0x56f660u,{buf,size,a(2),pos},ecx);bool ok=(e&0xffu)!=0;   // EAX: the last call's, AL = the result
        for(const auto& f:{std::pair<std::uint32_t,std::uint32_t>{0xcu,4u},{0x10u,4u},{0x14u,2u},{0x16u,2u},{0x18u,2u},{0x1au,2u},{0x1cu,2u}})
            if(ok){net.p32(L(0),f.second==4u?net.u32(ecx+f.first):net.u16(ecx+f.first));
                e=net.call(0x525ad0u,{buf,size,net.u32(pos),pos,L(0),f.second});ok=(e&0xffu)!=0;}
        if(ok){e=net.call(0x524f40u,{buf,size,net.u32(pos),pos},ecx+0x20u);ok=(e&0xffu)!=0;}
        if(!ok){net.p32(pos,a(2));eax=e&0xffffff00u;return true;}
        eax=(e&0xffffff00u)|1u;return true;}
    case 0x52f980u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0);   // a record read from the 0x80-byte block a0 (525B30 each, in order): +0 dword, +4 byte, +8 / +C / +10 dwords, +18 / +20 64-bit, +28 0x40 bytes, +68 0x18 bytes: AL; ret 4
        net.p32(L(0),0);
        static const std::uint32_t fields[9][2]={{0,4},{4,1},{8,4},{0xc,4},{0x10,4},{0x18,8},{0x20,8},{0x28,0x40},{0x68,0x18}};
        bool first=true;
        for(const auto& f:fields){eax=net.call(0x525b30u,{buf,0x80u,first?0u:net.u32(L(0)),L(0),ecx+f[0],f[1]});first=false;if(!(eax&0xffu))break;}
        return true;}
    case 0x564060u:{N::Frame L(net,0x10);const std::uint32_t buf=a(0),len=a(1),pos=a(2);   // a packet read at *a2 of a0 / a1 (564CC0 header): BYTE +10, a WORD length, then the rest given to a new 563B40 record (+14, a reference; slot 8(data, room, &used)) which must use exactly that length (else logged, line 0x78): AL = 1, else 564CC0's; ret 0xC
        net.p32(L(0),0);
        const std::uint32_t ok=net.call(0x564cc0u,{buf,len,L(0)},ecx)&0xffu;
        net.p32(pos,net.u32(pos)+net.u32(L(0)));
        net.p32(ecx+0x10u,net.u8(buf+net.u32(pos)));net.p32(pos,net.u32(pos)+1u);
        const std::uint32_t want=net.u16(buf+net.u32(pos));net.p32(pos,net.u32(pos)+2u);
        std::uint32_t r=net.call(0x5231d0u,{0x18u});
        if(r)r=net.call(0x563b40u,{},r);
        if(const std::uint32_t o=net.u32(ecx+0x14u)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x14u))net.vcall(net.u32(ecx+0x14u),0,{1u});}
        net.p32(ecx+0x14u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.p32(L(4),0);
        if(net.vcall(net.u32(ecx+0x14u),8u,{buf+net.u32(pos),len-net.u32(pos),L(4)})&0xffu){
            if(net.u32(L(4))==want){net.p32(pos,net.u32(pos)+net.u32(L(4)));eax=1u;return true;}
            OR2_BD_ASSERT(0x609dbcu,0x609de0u,0x78u,0x5ea6b8u,0x609d78u,0x609e50u)}
        eax=ok;return true;}
    case 0x570c60u:{N::Frame L(net,0x40);   // self-test of the Diffie-Hellman groups (60D670 table: generator / prime texts, 16-byte rows): each prime (57CD80) and its (p - 1) / 2 prime, g^((p - 1) / 2) mod p = 1 (57C330, 574840); 0, 5 or a mapped error (cdecl)
        const std::uint32_t X=L(0x14),Y=L(0x24),Z=L(4),res=L(0);
        std::uint32_t e=net.call(0x574b50u,{X,Y,Z,0});
        std::uint32_t r=0;
        if(e)r=net.call(0x574700u,{e});
        else for(std::uint32_t row=0x60d674u;;row+=0x10u){
            const auto fail=[&](std::uint32_t err){r=net.call(0x574700u,{err});};
            if((e=net.call(0x576650u,{Y,net.u32(row-4u),0x40u}))){fail(e);break;}
            if((e=net.call(0x576650u,{X,net.u32(row),0x40u}))){fail(e);break;}
            if((r=net.call(0x57cd80u,{X,res})))break;
            if(!net.u32(res)){r=5u;break;}
            if((e=net.call(0x576b00u,{X,1u,Z}))){fail(e);break;}
            if((e=net.call(0x575e30u,{Z,Z}))){fail(e);break;}
            if((r=net.call(0x57cd80u,{Z,res})))break;
            if(!net.u32(res)){r=5u;break;}
            if((e=net.call(0x57c330u,{Y,Z,X,Z}))){fail(e);break;}
            if(net.call(0x574840u,{Z,1u})){r=5u;break;}
            if(!net.u32(row+4u))break;}
        net.call(0x5747e0u,{Z,Y,X,0});
        eax=r;return true;}
    case 0x527550u:{N::Frame L(net,0x30);const std::uint32_t st=a(0);   // a lobby's description written to the stream a0: typed blobs (type 0x13, count type 8) of the +1C address set (524440, 0x19 bytes), the 8 bytes +4 and the 0x10 bytes +C, then the bytes +20..+23 as typed 32-bit values; ret 4
        net.call(0x524440u,{L(0)},net.u32(ecx+0x1cu));
        const auto blob=[&](std::uint32_t src,std::uint32_t n){net.call(0x523cd0u,{0x13u},st);net.call(0x523cd0u,{8u},st);
            net.p32(L(0x20),n);net.call(0x5236e0u,{L(0x20),0x20u},st);return net.call(0x5236e0u,{src,n*8u},st);};
        blob(L(0),0x19u);blob(ecx+4u,8u);blob(ecx+0xcu,0x10u);
        for(std::uint32_t k=0;k<4u;++k){net.call(0x523cd0u,{7u},st);net.p32(L(0x20),net.u8(ecx+0x20u+k));eax=net.call(0x5236e0u,{L(0x20),0x20u},st);}
        return true;}
    // a session's retry (at most 5: +110 counted, logged line 0x584 / 0x598): a new 564360 / 5643F0 record (a reference) queued as {record, 0} at the +94 list's end (55F070), the +100 timer started (565AF0): AL
    case 0x55fd80u:case 0x55fee0u:{const bool a2=pc==0x55fee0u;
        const std::uint32_t n=net.u8(ecx+0x110u);net.p8(ecx+0x110u,n+1u);
        if(n>=5u){eax=0;return true;}
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,a2?0x6090a0u:0x609048u,a2?0x598u:0x584u,0x5ea764u},M(0)),0x607f64u,a2?0x6090dcu:0x609080u,(n+1u)&0xffu,5u});}
        std::uint32_t r=net.call(0x5231d0u,{0x14u});
        if(r)r=net.call(a2?0x5643f0u:0x564360u,{},r);
        const auto rel=[&]{if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}};
        N::Frame L(net,0x10);
        if(r)net.p32(r+4u,net.u32(r+4u)+2u);
        net.p32(L(4),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.p8(L(8),0);
        rel();
        net.call(0x55f070u,{net.u32(ecx+0x98u),L(4)},ecx+0x94u);
        rel();
        net.call(0x565af0u,{},ecx+0x100u);
        rel();eax=1u;return true;}
    case 0x52b0a0u:{N::Frame L(net,0x10);const std::uint32_t h=a(1);   // a reply (the stream of a0, 55E2E0): a typed 32-bit error into [this] (default 0x3EA); when none, a typed byte, and for 5 a counted payload given to a1 (523690 count, slot 4(count, the stream)): AL = no error and every read went; ret 8
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(4),0x3eau);
        std::uint32_t st=net.u32(L(0));
        bool ok=(net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(4),0x20u},st)&0xffu);
        if(ok)net.p32(ecx,net.u32(L(4)));
        if(!net.u32(ecx)&&ok){
            net.p8(L(8),0);st=net.u32(L(0));
            ok=(net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(8),8u},st)&0xffu);
            if(ok&&net.u8(L(8))==5u&&h){
                net.p32(L(0xc),0);
                ok=(net.call(0x523690u,{L(0xc)},net.u32(L(0)))&0xffu)!=0;
                if(ok&&net.u32(L(0xc))){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);
                    ok=(net.vcall(h,4u,{net.u32(L(0xc)),s})&0xffu)!=0;}}}
        const bool r=!net.u32(ecx)&&ok;
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=r?1u:0u;return true;}
    case 0x565f20u:{N::Frame L(net,0x1140);   // a keyed CBC cipher (572800 named 60A7B8, keyed by 572740(a2, a0, a1, 0)) encrypting a3 into a4 (*a5 bytes, 572600): AL; errors logged with their text (lines 0x32 / 0x33, 0x40 / 0x41); stdcall, ret 0x18
        std::uint32_t e=net.call(0x572740u,{net.call(0x572800u,{0x60a7b8u}),a(2),a(0),a(1),0,L(0x10)});
        std::uint32_t l1=0x32u,b1=0x60a7a0u;
        if(!e){e=net.call(0x572600u,{a(3),a(4),net.u32(a(5)),L(0x10)});l1=0x40u;b1=0x60a6c0u;}
        if(!e){eax=1u;return true;}
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60a6dcu,0x60a6f8u,l1,0x5ea554u},M(0)),0x60a794u,b1});}
        {const std::uint32_t text=net.call(0x5720e0u,{e});
         N::Frame M(net,0x10);eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60a6dcu,0x60a6f8u,l1+1u,0x5ea554u},M(0)),0x60a794u,0x60a6d4u,text})&0xffffff00u;}
        return true;}
    case 0x529ef0u:{N::Frame L(net,0x420);const std::uint32_t st=a(0);   // a reply's blob: header fields (5292B0, a copy of the stream a0) and up to 0x400 bytes (527310) put in a new byte buffer (vtable 5EBA98, 0x10 bytes) held at +C0 (a reference); a0 released; AL = both reads went
        if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        const bool head=(net.call(0x5292b0u,{st},ecx)&0xffu)!=0;
        net.p32(L(4),0);
        const bool ok=head&&(net.call(0x527310u,{L(0xc),L(4)},st)&0xffu);
        const std::uint32_t len=net.u32(L(4));
        std::uint32_t o=net.call(0x5231d0u,{0x10u});
        if(o){net.p32(o+4u,0);net.p32(o,0x5eba98u);net.p32(o+8u,len);net.p32(o+0xcu,net.call(0x5231d0u,{len}));}
        if(const std::uint32_t r=net.u32(ecx+0xc0u)){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u)&&net.u32(ecx+0xc0u))net.vcall(net.u32(ecx+0xc0u),0,{1u});}
        net.p32(ecx+0xc0u,o);if(o)net.p32(o+4u,net.u32(o+4u)+1u);
        net.movs(net.u32(net.u32(ecx+0xc0u)+0xcu),L(0xc),len);
        if(st){net.p32(st+4u,net.u32(st+4u)-1u);if(!net.u32(st+4u))net.vcall(st,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x56b3d0u:{N::Frame L(net,0x560);   // a connection's retry (+54 counted while within the float limit 628138): a 56F8F0(WORD +5E) packet written (56F930, asserted line 0x2C6) and sent ([+8] slot 0x10 to &+2C), the +50 timer, logged (line 0x2CC); past the limit logged (line 0x2D0) and +38 = 0
        const std::uint32_t n=net.u8(ecx+0x54u);net.p8(ecx+0x54u,n+1u);
        float lim;{const std::uint32_t l=net.u32(0x628138u);std::memcpy(&lim,&l,4);}
        N::Frame M(net,0x10);
        if(!(float(std::int32_t(n))<=lim)){
            eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bd40u,0x2d0u,0x5ea764u},M(0)),0x60bbd4u,0x60bcf8u});net.p32(ecx+0x38u,0);return true;}
        net.p32(L(0),n);
        net.call(0x56f8f0u,{net.u16(ecx+0x5eu)},L(0x14));
        do{if(!(net.call(0x56f930u,{L(0x24),0x530u,0,L(0)},L(0x14))&0xffu))OR2_BD_ASSERT(0x60bb6cu,0x60bd40u,0x2c6u,0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
        net.vcall(net.u32(ecx+8u),0x10u,{ecx+0x2cu,L(0x24),net.u32(L(0))});
        net.call(0x566480u,{},ecx+0x50u);
        eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bd40u,0x2ccu,0x5ea764u},M(0)),0x60bbd4u,0x60bd20u,net.u16(ecx+0x5eu)});
        return true;}
    case 0x56a190u:{N::Frame L(net,0x40);const std::uint32_t map=ecx+0x18u;   // a channel table's destructor (vtable 60B794): every +18 map entry copied out (key, two references, fields; 569860 with the second reference), erased (569400 advancing the cursor) and the copy destroyed (5698F0); the map emptied (569FC0) and its buckets freed, +8 (433A00), the base 56EDB0
        net.p32(ecx,0x60b794u);
        std::uint32_t nd=0;
        if(net.u32(map)){const std::uint32_t cap=net.u32(map+4u);std::uint32_t i=0;
            while(i<cap&&!net.u32(net.u32(map+0x10u)+i*4u))++i;
            nd=net.u32(net.u32(map+0x10u)+i*4u);}
        net.p32(L(0),nd);
        while(net.u32(L(0))){
            const std::uint32_t e=net.u32(L(0));
            net.p32(L(0xc),net.u32(e));
            const std::uint32_t r1=net.u32(e+4u);net.p32(L(0x10),r1);if(r1)net.p32(r1+4u,net.u32(r1+4u)+1u);
            const std::uint32_t r2=net.u32(e+8u);net.p32(L(0x14),r2);if(r2)net.p32(r2+4u,net.u32(r2+4u)+1u);
            for(std::uint32_t k=0xcu;k<0x1cu;k+=4u)net.p32(L(0xc)+k,net.u32(e+k));
            net.p8(L(0x28),net.u8(e+0x1cu));
            for(std::uint32_t k=0;k<0x10u;k+=4u)net.p32(L(0x2c)+k,net.u32(e+0x20u+k));
            if(r2)net.p32(r2+4u,net.u32(r2+4u)+1u);
            net.call(0x569860u,{r2},L(0xc));
            net.call(0x569400u,{L(0)},map);
            net.call(0x5698f0u,{},L(0xc));}
        net.call(0x569fc0u,{},map);net.call(0x523200u,{net.u32(map+0x10u)});
        net.call(0x433a00u,{},ecx+8u);
        eax=net.call(0x56edb0u,{},ecx);return true;}
    case 0x5236e0u:{const std::uint32_t src=a(0),bits=a(1),bytes=ecx+8u;   // stream write of a1 bits from the bytes a0 at the bit position +14 (bytes 523240 over +8, count +10; grown by 5232A0, the last byte zeroed), +18 = the furthest bit; ret 8
        const std::uint32_t last=(bits+net.u32(ecx+0x14u)-1u)>>3;
        if(last>=net.u32(ecx+0x10u)){
            if(net.u32(bytes+4u)<last+1u)eax=net.call(0x5232a0u,{last+1u-net.u32(bytes+4u)},bytes);
            else eax=net.u32(bytes+4u);
            net.p32(bytes+8u,last+1u);net.p8(net.u32(bytes)+last,0);}
        else eax=net.u32(ecx+0x10u);
        if(!bits)return true;
        const std::uint32_t lastsrc=(bits-1u)>>3;
        std::uint32_t left=bits;
        while(left){
            const std::uint32_t off=net.u32(ecx+0x14u)&7u,room=8u-off,n=left<room?left:room;
            const std::uint32_t keep=((0xffu<<(n+off))|(0xffu>>room))&0xffu;
            const std::uint32_t idx=net.u32(ecx+0x14u)>>3;
            const std::uint32_t cur=net.u8(net.call(0x523240u,{idx},bytes))&keep;
            const std::uint32_t done=bits-left,sh=done&7u,si=done>>3;
            const std::uint32_t b0=net.u8(src+si),b1=lastsrc>si?net.u8(src+si+1u):0u;
            const std::uint32_t v=((((b0>>sh)|((b1<<(8u-sh))&0xffu))<<off)&0xffu&~keep)|cur;
            net.p8(net.call(0x523240u,{idx},bytes),v);
            const std::uint32_t pos=net.u32(ecx+0x14u)+n;left-=n;
            net.p32(ecx+0x14u,pos);if(net.u32(ecx+0x18u)<=pos)net.p32(ecx+0x18u,pos);}
        eax=0;return true;}
    case 0x524610u:{N::Frame L(net,0x50);   // an address set's 32-bit id (+1C): its own address +14 when set (570AC0 / 524D50), else the first array address (4339A0(0) of +8), written into 6 bytes (524F40, asserted line 0x109), digested (a 525C30 helper's 525BA0 into 0x18 bytes) and its first dword read (525B30)
        net.call(0x524e80u,{},L(0));
        if(net.call(0x524d50u,{},net.call(0x570ac0u,{},ecx+0x14u))&0xffu){net.p32(L(0),net.u32(ecx+0x14u));net.p32(L(4),net.u32(ecx+0x18u));}
        else{const std::uint32_t e=net.call(0x4339a0u,{0},ecx+8u);net.p32(L(0),net.u32(e));net.p32(L(4),net.u32(e+4u));}
        net.p32(L(0xc),0);
        const bool ok=(net.call(0x524f40u,{L(0x24),6u,0,L(0xc)},L(0))&0xffu)!=0;
        do{if(!ok)OR2_BD_ASSERT(0x5ea8ecu,0x5ea970u,0x109u,0x627e10u,0x6255d5u,0x5ea9a4u)}while(net.u8(0x85dea4u));
        net.p32(L(0x10),0x18u);
        net.call(0x525c30u,{},L(8));
        net.call(0x525ba0u,{L(0x24),6u,L(0x2c),L(0x10)},L(8));
        if(ok)net.call(0x525b30u,{L(0x2c),0x18u,0,L(0xc),ecx+0x1cu,4u});
        net.call(0x525b90u,{},L(8));
        eax=net.call(0x524cf0u,{},L(0));return true;}
    case 0x566240u:{const std::uint32_t raw=a(1);   // a sequence number widened: the a2-bit value a1 placed in the window of the reference *a0 (range 1 << a2: the nearest of the same, previous or next window; a1 asserted below the range, line 0x28; an ambiguous gap logged, line 0x42) -> [this]; ret 0xC
        const std::int32_t range=std::int32_t(2u<<((a(2)-1u)&31u)),ref=net.i32(a(0));
        if(!range)throw std::runtime_error("divide error");   // idiv by zero faults as in the original
        const std::int32_t rem=ref%range,base=ref-rem,low=std::int32_t(raw)%range;
        eax=std::uint32_t(std::int32_t(raw)/range);
        do{if(std::int32_t(raw)>=range)OR2_BD_ASSERT(0x60a918u,0x60a940u,0x28u,0x627e10u,0x6255d5u,0x60a9acu)
           eax=(eax&0xffffff00u)|net.u8(0x85dea4u);}while(net.u8(0x85dea4u));
        if(rem<0){net.p32(ecx,raw);return true;}
        if(rem==low){net.p32(ecx,net.u32(a(0)));return true;}
        const std::int32_t half=range/2;
        const bool ahead=(rem<low&&low-rem<half)||(rem>low&&rem-low>half);
        const bool behind=(rem<low&&low-rem>half)||(rem>low&&rem-low<half);
        std::int32_t k=0;
        if(behind){if(rem<low)k=-1;}
        else if(ahead){if(rem>low)k=1;}
        else OR2_BD_ASSERT(0x60a918u,0x60a940u,0x42u,0x5ea6b8u,0x60a8b8u,0x60a8dcu)
        net.p32(ecx,std::uint32_t(k*range+low+base));eax=std::uint32_t(base);return true;}
    case 0x531720u:{N::Frame L(net,0x60);   // a lobby's pending messages (state +A0 = 2, asserted line 0x156) drained from the +4C session (55D1F0) into a local red-black set (530190; stops at a repeat), then handed in batches (531220 / 530600) to the +50 handlers (533F60); the set destroyed (5307E0)
        do{if(net.u32(ecx+0xa0u)!=2u)OR2_BD_ASSERT(0x5ec440u,0x5ec918u,0x156u,0x627e10u,0x6255d5u,0x5ec950u)}while(net.u8(0x85dea4u));
        const std::uint32_t tree=L(0x2c),nil=L(0x30);
        net.p32(L(0),0);
        net.p32(nil,0);net.p32(nil+0xcu,1u);net.p32(tree+0x14u,0);net.p32(nil+4u,nil);net.p32(nil+8u,nil);net.p32(tree,nil);
        while(net.call(0x55d1f0u,{L(0)},net.u32(ecx+0x4cu))&0xffu)
            if(!(net.call(0x530190u,{L(0)},tree)&0xffu))break;
        net.call(0x531220u,{L(0x18)},tree);
        while(net.u32(L(0x1c))){
            const std::uint32_t r=net.u32(net.call(0x530600u,{},L(0x18)));
            if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.call(0x533f60u,{r},ecx+0x50u);}
        net.call(0x523200u,{net.u32(L(0x20))});
        net.p32(L(0x20),0);net.p32(L(0x28),0);net.p32(L(0x24),0);
        net.call(0x5307e0u,{},tree);
        if(const std::uint32_t r=net.u32(L(0))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(net.u32(L(0)),0,{1u});}
        return true;}
    case 0x56b770u:{N::Frame L(net,0x560);const std::uint32_t len=a(2);   // a data packet (under 0x518 bytes, else -6): a 56FB20(WORD +60, the next +64 sequence) packet written (56FC10 with the +14 key and a1 / a2; a failure logged line 0x387: -1; asserted to fit, line 0x38B) and sent ([+8] slot 0x10 to a0): its result; ret 0xC
        if(len>=0x518u){eax=0xfffffffau;return true;}
        net.call(0x5663c0u,{L(4),0},ecx+0x64u);
        net.call(0x56fb20u,{net.u16(ecx+0x60u),net.call(0x48c360u,{},ecx+0x64u)},L(0x18));
        if(!(net.call(0x56fc10u,{L(0x2c),0x530u,0,L(0),ecx+0x64u,ecx+0x14u,a(1),len},L(0x18))&0xffu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60bec0u,0x387u,0x5ea6b8u,0x60bbd4u,0x60bf24u) eax=0xffffffffu;return true;}
        do{if(net.u32(L(0))>=0x530u)OR2_BD_ASSERT(0x60bb6cu,0x60bec0u,0x38bu,0x627e10u,0x6255d5u,0x60beb0u)}while(net.u8(0x85dea4u));
        eax=net.vcall(net.u32(ecx+8u),0x10u,{a(0),L(0x2c),net.u32(L(0))});return true;}
    case 0x57c330u:{N::Frame L(net,0x20);const std::uint32_t G=a(0),X=a(1),P=a(2),Y=a(3);   // bignum a3 = a0 ^ a1 mod a2: a negative exponent through the inverse (57C2F0) and |a1| (577F00); diminished-radix moduli (574FA0) by 57A960(..., 1); odd moduli or 2^k-like ones (574990 / 574F40 * 2) by 57B400; others by 57A960(..., 0); -3 for a negative modulus (cdecl)
        if(net.u32(P+8u)==1u){eax=0xfffffffdu;return true;}
        if(net.u32(X+8u)==1u){
            const std::uint32_t tg=L(0),tx=L(0x10);
            eax=net.call(0x574b00u,{tg});if(eax)return true;
            if(const std::uint32_t e=net.call(0x57c2f0u,{G,P,tg})){net.call(0x574790u,{tg});eax=e;return true;}
            if(const std::uint32_t e=net.call(0x574b00u,{tx})){net.call(0x574790u,{tg});eax=e;return true;}
            if(const std::uint32_t e=net.call(0x577f00u,{X,tx})){net.call(0x5747e0u,{tg,tx,0});eax=e;return true;}
            const std::uint32_t r=net.call(0x57c330u,{tg,tx,P,Y});
            net.call(0x5747e0u,{tg,tx,0});eax=r;return true;}
        if(net.call(0x574fa0u,{P})==1u){eax=net.call(0x57a960u,{G,X,P,Y,1u});return true;}
        std::uint32_t dr=net.call(0x574990u,{P});
        if(!dr)dr=net.call(0x574f40u,{P})<<1;
        if((net.i32(P)>0&&(net.u8(net.u32(P+0xcu))&1u))||dr){eax=net.call(0x57b400u,{G,X,P,Y,dr});return true;}
        eax=net.call(0x57a960u,{G,X,P,Y,dr});return true;}
    // a listener's retry once the +38 timer passes the float 628064: at most 5 (+34 counted; past that logged and the state set: +30 = 4 / +34 = 0, +30 = 3 / +2C = 1, +28 = 3, +30 = 4): the timer restarted, logged, a 535BA0(kind) packet written (535BC0, asserted) and sent (the +8 socket's slot 0x10 to &+10 / &+18)
    case 0x534c70u:case 0x534dd0u:case 0x534f40u:{N::Frame L(net,0x560);
        const int v=pc==0x534c70u?0:pc==0x534dd0u?1:2;
        static const std::uint32_t t[3][8]={   // expr, start line, built line, over line, start text, over text, kind, destination
            {0x5ecfecu,0xc4u,0xcau,0xcfu,0x5ecfc0u,0x5ecfd0u,0,0x10u},{0x5ed03cu,0xdcu,0xe2u,0xe8u,0x5ed07cu,0x5ed02cu,3u,0x10u},{0x5ed0a8u,0xf6u,0xfcu,0x102u,0x5ed0e8u,0x5ed08cu,2u,0x18u}};
        {const std::uint32_t tm=net.call(0x565b50u,{},ecx+0x38u);float x,lim;std::memcpy(&x,&tm,4);const std::uint32_t l=net.u32(0x628064u);std::memcpy(&lim,&l,4);
         if(!(x>lim))return true;}
        const std::uint32_t n=net.u8(ecx+0x34u);net.p8(ecx+0x34u,n+1u);
        if(n>=5u){OR2_BD_ASSERT(0x5ecf48u,t[v][0],t[v][3],0x5ea764u,0x5ecfb0u,t[v][5])
            if(v==1)net.p8(ecx+0x34u,0);
            if(v==2){net.p8(ecx+0x2cu,1u);net.p32(ecx+0x28u,3u);}
            net.p32(ecx+0x30u,v==1?3u:4u);return true;}
        net.call(0x565af0u,{},ecx+0x38u);
        OR2_BD_ASSERT(0x5ecf48u,t[v][0],t[v][1],0x5ea764u,0x5ecfb0u,t[v][4])
        net.call(0x535ba0u,{t[v][6]},L(4));
        net.p32(L(0),0);
        do{if(!(net.call(0x535bc0u,{L(0x1c),0x530u,0,L(0)},L(4))&0xffu))OR2_BD_ASSERT(0x5ecf48u,t[v][0],t[v][2],0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
        eax=net.vcall(ecx+8u,0x10u,{ecx+t[v][7],L(0x1c),net.u32(L(0))});return true;}
    case 0x575ef0u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),c=a(1),d=a(2);   // bignum a1 = a0 / 3 and *a2 = a0 mod 3 (28-bit words; the quotient estimated by * 0x5555555 >> 28 and corrected; either output optional); 0 or the error (cdecl)
        const std::uint32_t q=L(8);
        eax=net.call(0x574c10u,{q,net.u32(x)});if(eax)return true;
        net.p32(q,net.u32(x));net.p32(q+8u,net.u32(x+8u));
        std::uint64_t w=0;
        for(std::int32_t ix=net.i32(x)-1;ix>=0;--ix){
            w=(w<<28)|net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint64_t t=0;
            if(w>=3u){t=(w*0x5555555ull)>>28;w+=t*0xfffffffffffffffdull;while(w>=3u){++t;w-=3u;}}
            net.p32(net.u32(q+0xcu)+std::uint32_t(ix)*4u,std::uint32_t(t));}
        if(d)net.p32(d,std::uint32_t(w));
        if(c){std::int32_t n=net.i32(q);
            while(n>0&&!net.u32(net.u32(q+0xcu)+std::uint32_t(n)*4u-4u))--n;
            if(!n)net.p32(q+8u,0);
            for(std::uint32_t k=0;k<0x10u;k+=4u){const std::uint32_t o=net.u32(c+k);net.p32(c+k,k==0?std::uint32_t(n):net.u32(q+k));net.p32(q+k,o);}}
        net.call(0x574790u,{q});eax=0;return true;}
    case 0x56efa0u:{const std::uint32_t buf=a(0),size=a(1),pos=a(3);   // a record read from a0 / a1 at *a3 = a2 (525B30): byte +0, dword +4, 8 bytes +8, byte +10, the count +18 (which must be what is left, else logged line 0xA3), then the +18 bytes into a new +14 buffer (a failed allocation logged, line 0xB2): AL; on failure *a3 = a2; ret 0x10
        net.p32(pos,a(2));
        const auto rd=[&](std::uint32_t dst,std::uint32_t n){return (net.call(0x525b30u,{buf,size,net.u32(pos),pos,dst,n})&0xffu)!=0;};
        bool ok=rd(ecx,1u)&&rd(ecx+4u,4u)&&rd(ecx+8u,8u)&&rd(ecx+0x10u,1u)&&rd(ecx+0x18u,4u);
        std::uint32_t line=0,b2=0;
        if(size-net.u32(pos)!=net.u32(ecx+0x18u)){line=0xa3u;b2=0x60d0ccu;}
        else if(ok){
            if(net.u32(ecx+0x14u)){net.call(0x523200u,{net.u32(ecx+0x14u)});net.p32(ecx+0x14u,0);}
            if(const std::uint32_t n=net.u32(ecx+0x18u)){
                const std::uint32_t p=net.call(0x5231d0u,{n});net.p32(ecx+0x14u,p);
                if(!p){line=0xb2u;b2=0x60d00cu;}
                else if(rd(p,net.u32(ecx+0x18u))){eax=1u;return true;}
                else ok=false;}}
        if(line){OR2_BD_ASSERT(0x60d02cu,0x60d058u,line,0x5ea6b8u,0x60ca60u,b2) ok=false;}
        if(!ok)net.p32(pos,a(2));
        eax=ok?1u:0u;return true;}
    case 0x5756e0u:{N::Frame L(net,0x830);const std::uint32_t x=a(0),y=a(1),c=a(2);const std::int32_t digs=std::int32_t(a(3));   // bignum a2 = the low a3 digits of a0 * a1 (comba: column sums in 64 bits, 28-bit words, a 0x200-word stack array), trimmed; 0 or the error (cdecl)
        if(net.i32(c+4u)<digs){eax=net.call(0x574a80u,{c,std::uint32_t(digs)});if(eax)return true;}
        const std::int32_t au=net.i32(x),bu=net.i32(y);
        const std::int32_t pa=digs<au+bu?digs:au+bu;
        const std::uint32_t W=L(0x1c),A=pa>0?net.u32(x+0xcu):0u,B=pa>0?net.u32(y+0xcu):0u;   // the digit arrays are only read when there is a column
        std::uint64_t w=0;
        for(std::int32_t ix=0;ix<pa;++ix){
            std::int32_t ty=bu-1;if(ty>=ix)ty=ix;
            const std::int32_t tx=ix-ty;
            std::int32_t iy=ty+1;if(au-tx<iy)iy=au-tx;
            std::uint32_t px=A+std::uint32_t(tx)*4u,py=B+std::uint32_t(ty)*4u;
            for(;iy>0;--iy,px+=4u,py-=4u)w+=std::uint64_t(net.u32(py))*net.u32(px);
            net.p32(W+std::uint32_t(ix)*4u,std::uint32_t(w)&0xfffffffu);w>>=28;}
        if(pa<=0)w=0;
        net.p32(W+std::uint32_t(pa>0?pa:0)*4u,std::uint32_t(w)&0xfffffffu);
        std::uint32_t d=net.u32(c+0xcu);const std::int32_t old=net.i32(c);net.p32(c,std::uint32_t(pa));
        std::int32_t k=0;
        if(pa+1>0){for(;k<pa+1;++k,d+=4u)net.p32(d,net.u32(W+std::uint32_t(k)*4u));}
        for(;k<old;++k,d+=4u)net.p32(d,0);
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    case 0x55a0a0u:{const std::uint32_t vb=a(0),look=a(1),post=a(2),out=a(3);   // a floor curve (Vorbis floor1-style inverse): no posts zero the a3 output (n / 2 floats); else the posts (look +108 order, info +340 multiplier, +344 x list) drawn as lines (5589B0, y1 in ECX) and the tail scaled by the dB table 732978: 1 (cdecl)
        const std::int32_t bs=net.i32(net.u32(net.u32(net.u32(vb+0x40u)+4u)+0x1cu)+net.u32(vb+0x1cu)*4u);
        const std::int32_t n=bs/2;
        const std::uint32_t info=net.u32(look+0x510u);
        if(!post){for(std::int32_t i=0;i<n;++i)net.p32(out+std::uint32_t(i)*4u,0);eax=0;return true;}
        std::uint32_t ly=net.u32(info+0x340u)*net.u32(post);
        std::uint32_t lx=0,hx=0;
        for(std::int32_t j=1;j<net.i32(look+0x504u);++j){
            const std::uint32_t cur=net.u32(look+0x108u+std::uint32_t(j-1)*4u);
            const std::uint32_t v=net.u32(post+cur*4u),hy=v&0x7fffu;
            if(hy==v){const std::uint32_t y=net.u32(info+0x340u)*hy;hx=net.u32(info+cur*4u+0x344u);
                net.call(0x5589b0u,{lx,hx,ly,out},y);lx=hx;ly=y;}}
        float f;{const std::uint32_t t=net.u32(0x732978u+ly*4u);std::memcpy(&f,&t,4);}
        for(std::int32_t j=std::int32_t(hx);j<n;++j){float o;const std::uint32_t t=net.u32(out+std::uint32_t(j)*4u);std::memcpy(&o,&t,4);o*=f;std::uint32_t r;std::memcpy(&r,&o,4);net.p32(out+std::uint32_t(j)*4u,r);}
        eax=1u;return true;}
    case 0x52e8a0u:{N::Frame L(net,0x20);const std::uint32_t rec=a(0);   // an incoming task reply (the record a0, a by-value reference): its stream's header (52E7F0: slot index, type byte) must match a waiting slot (this + 4 + index * 12: type 525F30 - 1, state 48C360 = 1): the slot set to 2 (4F1CE0) and given the stream (525FB0); else logged (line 0xFE / 0x103); a0 released; ret 4
        net.call(0x55c950u,{L(4)},rec);
        const std::uint32_t st=net.u32(L(4));if(st)net.p32(st+4u,net.u32(st+4u)+1u);
        if(net.call(0x52e7f0u,{st,L(8),L(3)})&0xffu){
            const std::uint32_t slot=ecx+net.u32(L(8))*0xcu+4u,b=net.u8(L(3));
            if(b==(net.call(0x525f30u,{},slot)&0xffu)-1u&&net.call(0x48c360u,{},slot)==1u&&slot){
                net.call(0x4f1ce0u,{2u},slot);
                const std::uint32_t s2=net.u32(L(4));if(s2)net.p32(s2+4u,net.u32(s2+4u)+1u);
                net.call(0x525fb0u,{s2},slot);}
            else OR2_BD_ASSERT(0x5ec06cu,0x5ec150u,0xfeu,0x5ea6b8u,0x5ec1ccu,0x5ec1e0u)}
        else OR2_BD_ASSERT(0x5ec06cu,0x5ec150u,0x103u,0x5ea6b8u,0x5ec1ccu,0x5ec1b0u)
        if(const std::uint32_t s=net.u32(L(4))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(4)),0,{1u});net.p32(L(4),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        return true;}
    case 0x52aa30u:{N::Frame L(net,0x10);   // a reply (the stream of a0, 55E2E0): a typed 32-bit error into [this] (default 0x3EA); when none, a typed byte that for 1 is followed by a typed count of tasks (52A800 each, a copy of the stream): AL = no error and every read went; ret 4
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(4),0x3eau);
        std::uint32_t st=net.u32(L(0));
        bool ok=(net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(4),0x20u},st)&0xffu);
        if(ok)net.p32(ecx,net.u32(L(4)));
        if(!net.u32(ecx)&&ok){
            net.p8(L(0xc),0);st=net.u32(L(0));
            ok=(net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0xc),8u},st)&0xffu);
            if(ok&&net.u8(L(0xc))==1u){st=net.u32(L(0));
                ok=(net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(8),0x20u},st)&0xffu);
                for(std::uint32_t i=0;i<net.u32(L(8));++i)
                    if(ok){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);ok=(net.call(0x52a800u,{s},ecx)&0xffu)!=0;}}}
        const bool r=!net.u32(ecx)&&ok;
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=r?1u:0u;return true;}
    case 0x5790c0u:{N::Frame L(net,0x10);const std::uint32_t x=a(0),m=a(1),mu=a(2);   // Barrett reduction a0 = a0 mod a1 with mu a2 (q = a0 >> (k-1) digits, * mu (578E20 / 577D40 high digits), >> k+1; a0 mod 2^(28(k+1)) - q * a1 low digits (577B90), + b^(k+1) when negative, then subtracts while >= a1); 0 or the error (cdecl)
        const std::uint32_t k=net.u32(m),q=L(0);
        eax=net.call(0x574b00u,{q});if(eax)return true;
        eax=net.call(0x575dc0u,{x,q});if(eax)return true;
        net.call(0x5768e0u,{q,k-1u});
        std::uint32_t e=k>0x8000000u?net.call(0x578e20u,{q,mu,q}):net.call(0x577d40u,{q,mu,q,k});
        if(!e){net.call(0x5768e0u,{q,k+1u});
            e=net.call(0x576270u,{x,(k+1u)*0x1cu,x});
            if(!e)e=net.call(0x577b90u,{q,m,q,k+1u});
            if(!e)e=net.call(0x576a90u,{x,q,x});
            if(!e&&net.call(0x574840u,{x,0})==0xffffffffu){
                net.call(0x576950u,{q,1u});
                e=net.call(0x574c80u,{q,k+1u});
                if(!e)e=net.call(0x575be0u,{x,q,x});}
            if(!e)while(net.call(0x575d80u,{x,m})!=0xffffffffu)if((e=net.call(0x5753e0u,{x,m,x})))break;}
        net.call(0x574790u,{q});eax=e;return true;}
    case 0x55a4e0u:{const std::uint32_t info=a(1);   // a floor look (calloc 0x20): +4 = the info's order [0], +0 = its rate [8], +14 = the info, +8 = calloc(2, 4) (cdecl)
        const std::uint32_t l=net.call(0x582daau,{1u,0x20u});
        net.p32(l+4u,net.u32(info));net.p32(l,net.u32(info+8u));net.p32(l+0x14u,info);
        net.p32(l+8u,net.call(0x582daau,{2u,4u}));
        eax=l;return true;}
    case 0x55a510u:{const std::uint32_t vb=a(0),look=a(1),info=net.u32(look+0x14u),opb=vb+4u;   // a floor packet decoded (Vorbis floor0 inverse1): the amplitude (info +C bits, scaled by +10 / (2^bits - 1)), a codebook (ilog(+14) bits, 0x2C-byte books at +B20), m coefficients read in book-dimension steps (551BD0) into a block allocation (54BCB0) and made cumulative, the amplitude after them; 0 on a short packet (cdecl)
        const std::int32_t amp=std::int32_t(net.call(0x58f520u,{opb,net.u32(info+0xcu)}));
        if(amp<=0){eax=0;return true;}
        const std::uint32_t mask=(1u<<(net.u32(info+0xcu)&31u))-1u;
        const float ampf=float(double(amp)/double(std::int32_t(mask))*double(net.i32(info+0x10u)));
        const std::uint32_t bn=net.call(0x58f520u,{opb,net.call(0x5509a0u,{net.u32(info+0x14u)})});
        if(bn==0xffffffffu||std::int32_t(bn)>=net.i32(info+0x14u)){eax=0;return true;}
        const std::uint32_t b=net.u32(net.u32(net.u32(net.u32(vb+0x40u)+4u)+0x1cu)+0xb20u)+net.u32(info+bn*4u+0x18u)*0x2cu;
        const std::uint32_t lcp=net.call(0x54bcb0u,{vb,(net.u32(b)+net.u32(look+4u))*4u+4u});
        std::int32_t j=0;
        for(;j<net.i32(look+4u);j+=net.i32(b))
            if(net.call(0x551bd0u,{b,lcp+std::uint32_t(j)*4u,opb,net.u32(b)})==0xffffffffu){eax=0;return true;}
        float last=0.0f;std::int32_t i=0;
        while(i<net.i32(look+4u)){
            for(std::int32_t k=0;k<net.i32(b);++k,++i){float v;const std::uint32_t t=net.u32(lcp+std::uint32_t(i)*4u);std::memcpy(&v,&t,4);
                v=last+v;std::uint32_t r;std::memcpy(&r,&v,4);net.p32(lcp+std::uint32_t(i)*4u,r);}
            const std::uint32_t t=net.u32(lcp+std::uint32_t(i)*4u-4u);std::memcpy(&last,&t,4);}
        {std::uint32_t r;std::memcpy(&r,&ampf,4);net.p32(lcp+net.u32(look+4u)*4u,r);}
        eax=lcp;return true;}
    case 0x567ef0u:{   // list insert of a copy of the address *a1 (bdAlloc 0x10, 524EA0; prev +8, next +C) before node a0, else at the +4 end (asserted, line 0x16B); ret 8
        std::uint32_t nd=net.call(0x5231d0u,{0x10u});
        if(nd)net.call(0x524ea0u,{a(1)},nd);
        const std::uint32_t pos=a(0);
        if(pos){net.p32(nd+8u,net.u32(pos+8u));net.p32(nd+0xcu,pos);
            if(const std::uint32_t prev=net.u32(pos+8u)){net.p32(prev+0xcu,nd);net.p32(pos+8u,nd);}
            else{do{if(pos!=net.u32(ecx+4u))OR2_BD_ASSERT(0x608230u,0x60afa8u,0x16bu,0x627e10u,0x6255d5u,0x608608u)}while(net.u8(0x85dea4u));
                net.p32(ecx+4u,nd);net.p32(pos+8u,nd);}}
        else{net.p32(nd+8u,0);net.p32(nd+0xcu,net.u32(ecx+4u));
            if(const std::uint32_t h=net.u32(ecx+4u))net.p32(h+8u,nd);else net.p32(ecx,nd);
            net.p32(ecx+4u,nd);}
        eax=net.u32(ecx+8u)+1u;net.p32(ecx+8u,eax);return true;}
    case 0x567fe0u:{const std::uint32_t key=net.u32(a(0))+0xcu;   // a peer's datagram: the +E0 map's channel for *a0 + C (5678C0) given it (slot 4(key, a1, a2)); a missing channel logged (line 0x8A): -1; ret 0xC
        const std::uint32_t r=net.call(0x5678c0u,{key},ecx+0xe0u);
        if(r&&net.u32(r)){eax=net.vcall(net.u32(r),4u,{key,a(1),a(2)});return true;}
        OR2_BD_ASSERT(0x60b004u,0x60b030u,0x8au,0x5ea554u,0x60b01cu,0x60b0a8u)
        eax=0xffffffffu;return true;}
    case 0x572880u:{N::Frame L(net,0x90);std::uint32_t in=a(0),out=a(1),len=a(2);const std::uint32_t ctx=a(3);   // CBC decryption of a2 bytes a0 -> a1 with the context a3 (cipher [a3], block +4, IV +8, key +88; the cipher table's CBC hook 85F10C or its block decrypt 85F0F0): 0, an error or 0x10 (cdecl)
        if(!out)net.call(0x536d60u,{0x734c68u,0x734c4cu,0x2eu});
        if(!in)net.call(0x536d60u,{0x734c90u,0x734c74u,0x2fu});
        if(!ctx)net.call(0x536d60u,{0x734cb8u,0x734c9cu,0x30u});
        eax=net.call(0x57f1f0u,{net.u32(ctx)});if(eax)return true;
        const std::int32_t bl=net.i32(ctx+4u);
        if(bl<0||bl>0x80){eax=0x10u;return true;}
        if(!bl)throw std::runtime_error("network: 572880 divides by zero (the x86 #DE)");
        if(len%std::uint32_t(bl)||(len&3u)){eax=0x10u;return true;}
        if(const std::uint32_t hook=net.u32(net.u32(ctx)*0x4cu+0x85f10cu)){net.call(hook,{in,out,len,ctx+8u,ctx+0x88u});eax=0;return true;}
        const std::uint32_t iv=ctx+8u;
        while(len){
            net.call(net.u32(net.u32(ctx)*0x4cu+0x85f0f0u),{in,L(0),ctx+0x88u});
            for(std::int32_t k=0;k<net.i32(ctx+4u);k+=4){
                const std::uint32_t t=net.u32(L(0)+std::uint32_t(k))^net.u32(iv+std::uint32_t(k));
                net.p32(iv+std::uint32_t(k),net.u32(in+std::uint32_t(k)));net.p32(out+std::uint32_t(k),t);}
            const std::uint32_t n=net.u32(ctx+4u);in+=n;out+=n;len-=n;}
        eax=0;return true;}
    case 0x578050u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),c=a(2),d=a(3);const std::int32_t b=std::int32_t(a(1));   // bignum a2 = a0 >> a1 bits, *a3 = the shifted-out bits (576270; optional): 28-bit words (5768E0 whole words, then a carry pass), trimmed (574760); 0 or the error (cdecl)
        if(b<=0){const std::uint32_t r=net.call(0x575dc0u,{x,c});if(d)net.call(0x575070u,{d});eax=r;return true;}
        const std::uint32_t t=L(4);
        eax=net.call(0x574b00u,{t});if(eax)return true;
        if(d)if(const std::uint32_t e=net.call(0x576270u,{x,std::uint32_t(b),t})){net.call(0x574790u,{t});eax=e;return true;}
        if(const std::uint32_t e=net.call(0x575dc0u,{x,c})){net.call(0x574790u,{t});eax=e;return true;}
        if(b>=0x1c)net.call(0x5768e0u,{c,std::uint32_t(b/0x1c)});
        const std::uint32_t D=std::uint32_t(b%0x1c);
        if(D){const std::uint32_t mask=(1u<<D)-1u,sh=0x1cu-D;std::uint32_t r=0;
            const std::int32_t n=net.i32(c);std::uint32_t p=net.u32(c+0xcu)+std::uint32_t(n)*4u-4u;
            for(std::int32_t i=n-1;i>=0;--i,p-=4u){const std::uint32_t v=net.u32(p);net.p32(p,(v>>D)|(r<<sh));r=v&mask;}}
        net.call(0x574760u,{c});
        if(d)net.call(0x5749f0u,{t,d});
        net.call(0x574790u,{t});eax=0;return true;}
    case 0x56d590u:{N::Frame L(net,0x40);   // a connecting (+38 = 1) connection's accept datagram a1 / a2 (a 570570 record read by 570760): kept at +70 (56BDE0 copy / 56BE60); when it is for this connection (WORD +5E) its sequence -> +60 (564D60), logged (line 0x131), 56D0A0(a0, +70), the +40 timer, state 2; a foreign one logged (line 0x13B); always -2; ret 0xC
        if(net.u32(ecx+0x38u)!=1u){eax=0xfffffffeu;return true;}
        net.call(0x570570u,{},L(0x14));
        if(net.call(0x570760u,{a(1),a(2),0,L(0)},L(0x14))&0xffu){
            if(!net.u32(ecx+0x70u)){std::uint32_t o=net.call(0x5231d0u,{0x28u});if(o)o=net.call(0x56bde0u,{L(0x14)},o);net.p32(ecx+0x70u,o);}
            else net.call(0x56be60u,{L(0x14)},net.u32(ecx+0x70u));
            N::Frame M(net,0x10);
            if((net.call(0x56f5d0u,{},net.u32(ecx+0x70u))&0xffffu)==net.u16(ecx+0x5eu)){
                const std::uint32_t s=net.call(0x564d60u,{},net.u32(ecx+0x70u))&0xffffu;net.p16(ecx+0x60u,std::uint16_t(s));
                net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c9d8u,0x131u,0x5ea764u},M(0)),0x60bbd4u,0x60ca30u,net.u16(ecx+0x5eu),s});
                net.call(0x56d0a0u,{a(0),net.u32(ecx+0x70u)},ecx);
                net.call(0x565af0u,{},ecx+0x40u);net.p32(ecx+0x38u,2u);}
            else net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c9d8u,0x13bu,0x5ea6b8u},M(0)),0x60bbd4u,0x60c9a4u});}
        net.call(0x5705f0u,{},L(0x14));
        eax=0xfffffffeu;return true;}
    case 0x5713c0u:{N::Frame L(net,0x20);const std::uint32_t priv=a(0),pub=a(1),out=a(2),lenp=a(3);   // a Diffie-Hellman shared secret: (the public key a1's y +18) ^ (the private a0's x +8) mod the group prime (60D674 table text) into a2 (*a3 bytes room, set to the length): 0, 0xF (not private), 0xE (other group), 6 (too small) or a mapped error (cdecl)
        if(!priv)net.call(0x536d60u,{0x734018u,0x734008u,0x1e4u});
        if(!pub)net.call(0x536d60u,{0x73403cu,0x73402cu,0x1e5u});
        if(!out)net.call(0x536d60u,{0x734060u,0x734050u,0x1e6u});
        if(!lenp)net.call(0x536d60u,{0x73407cu,0x73406cu,0x1e7u});
        if(net.u32(priv+4u)){eax=0xfu;return true;}
        if(net.u32(priv)!=net.u32(pub)){eax=0xeu;return true;}
        const std::uint32_t T=L(0),P=L(0x10);
        if(const std::uint32_t e=net.call(0x574b50u,{T,P,0})){eax=net.call(0x574700u,{e});return true;}
        std::uint32_t r=0,e=net.call(0x576650u,{P,net.u32(net.u32(priv)*0x10u+0x60d674u),0x40u});
        if(!e)e=net.call(0x57c330u,{pub+0x18u,priv+8u,P,T});
        if(!e){const std::uint32_t n=net.call(0x575030u,{T});
            if(net.u32(lenp)<n)r=6u;
            else if((e=net.call(0x579480u,{T,out})))r=net.call(0x574700u,{e});
            else net.p32(lenp,n);}
        else r=net.call(0x574700u,{e});
        net.call(0x5747e0u,{P,T,0});
        eax=r;return true;}
    case 0x5623b0u:{N::Frame L(net,0x20);const std::uint32_t out=a(0),seq=ecx+8u;   // the next in-order packet of the receive window (slot (seq + 1) mod 128 at +C): when its widened sequence (562E00 16 bits, 566450) is the expected seq + 1 (5663A0, 524D40) it is taken (the slot cleared, +8 = its sequence, +214 -= its size slot 0x10), else logged (line 0x6E); *a0 = the packet or null (a reference); a0; ret 4
        net.p32(L(4),0);net.p32(L(0xc),0);
        const std::int32_t n=std::int32_t(net.call(0x48c360u,{},seq)+1u);
        const std::uint32_t slot=ecx+0xcu+std::uint32_t(n%0x80)*4u;
        net.call(0x566230u,{1u},L(0));
        net.call(0x5663a0u,{L(8),L(0)},seq);
        std::uint32_t p=0;
        if(net.u32(slot)){
            net.call(0x566450u,{seq,net.call(0x562e00u,{},net.u32(slot))&0xffffu,0x10u},L(0));
            if(net.call(0x524d40u,{L(0)},L(8))&0xffu){
                if(slot!=L(4)){p=net.u32(slot);net.p32(L(4),p);if(p)net.p32(p+4u,net.u32(p+4u)+1u);}
                if(const std::uint32_t o=net.u32(slot)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(slot))net.vcall(net.u32(slot),0,{1u});}
                net.p32(slot,0);net.p32(seq,net.u32(L(0)));
                net.p32(ecx+0x214u,net.u32(ecx+0x214u)-net.vcall(p,0x10u));}
            else{const std::uint32_t got=net.call(0x48c360u,{},L(0)),want=net.call(0x48c360u,{},L(8));
                N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x609900u,0x609928u,0x6eu,0x5ea764u},M(0)),0x609838u,0x609988u,want,got});}}
        net.p32(out,p);if(p)net.p32(p+4u,net.u32(p+4u)+1u);
        net.p32(L(0xc),1u);
        if(p){net.p32(p+4u,net.u32(p+4u)-1u);if(!net.u32(p+4u))net.vcall(p,0,{1u});}
        eax=out;return true;}
    case 0x56d830u:{N::Frame L(net,0x550);const std::uint32_t m=a(0);   // a reliable message a0 queued on an open (+58) connection: its id must be the next (+30, 56EE70), it fits the +14 budget (56F1D0) with the +38 header (440DF0 / 56EE30 from 563B20 / 570AD0); the header written (56EE80, asserted line 0x10C) and sent ([+C] slot 0x10 to a1), the budget charged (56F1E0); refusals logged (line 0x117): AL = 1; ret 8
        if(!net.u32(ecx+0x58u)){eax=1u;return true;}
        const std::uint32_t h=ecx+0x38u;
        bool ok=(net.call(0x56f1d0u,{0x1cu},net.u32(ecx+0x14u))&0xffu)&&net.call(0x56ee70u,{},m)==net.u32(ecx+0x30u)&&
            (net.call(0x56f1d0u,{net.call(0x56f100u,{},h)+0x1cu},net.u32(ecx+0x14u))&0xffu);
        if(ok){
            net.call(0x440df0u,{net.call(0x563b20u,{},m)},h);
            const std::uint32_t lo=net.call(0x570ad0u,{},m),hi=net.edx();
            net.call(0x56ee30u,{lo,hi},h);
            net.p32(L(0),0);
            do{if(!(net.call(0x56ee80u,{L(0x14),0x530u,0,L(0)},h)&0xffu))OR2_BD_ASSERT(0x60caa8u,0x60cac0u,0x10cu,0x627e10u,0x6255d5u,0x60cb18u)}while(net.u8(0x85dea4u));
            if(net.call(0x56f1d0u,{net.u32(L(0))+0x1cu},net.u32(ecx+0x14u))&0xffu){
                net.vcall(net.u32(ecx+0xcu),0x10u,{a(1),L(0x14),net.u32(L(0))});
                net.call(0x56f1e0u,{net.u32(L(0))+0x1cu},net.u32(ecx+0x14u));}}
        else OR2_BD_ASSERT(0x60caa8u,0x60cac0u,0x117u,0x5ea6b8u,0x60ca60u,0x60ca70u)
        eax=1u;return true;}
    case 0x575840u:{N::Frame L(net,0x830);const std::uint32_t x=a(0),y=a(1),c=a(2);const std::int32_t digs=std::int32_t(a(3));   // bignum a2 = the digits of a0 * a1 from a3 up (comba high digits: column sums in 64 bits, 28-bit words, a 0x200-word stack array), trimmed; 0 or the error (cdecl)
        if(net.i32(c+4u)<net.i32(x)+net.i32(y)){eax=net.call(0x574a80u,{c,std::uint32_t(net.i32(x)+net.i32(y))});if(eax)return true;}
        const std::int32_t au=net.i32(x),bu=net.i32(y),pa=au+bu;
        const std::uint32_t W=L(0x1c),A=digs<pa?net.u32(x+0xcu):0u,B=digs<pa?net.u32(y+0xcu):0u;   // the digit arrays are only read when there is a column
        std::uint64_t w=0;std::int32_t ix=digs;
        for(;ix<pa;++ix){
            std::int32_t ty=bu-1;if(ty>=ix)ty=ix;
            const std::int32_t tx=ix-ty;
            std::int32_t iy=ty+1;if(au-tx<iy)iy=au-tx;
            std::uint32_t px=A+std::uint32_t(tx)*4u,py=B+std::uint32_t(ty)*4u;
            for(;iy>0;--iy,px+=4u,py-=4u)w+=std::uint64_t(net.u32(py))*net.u32(px);
            net.p32(W+std::uint32_t(ix)*4u,std::uint32_t(w)&0xfffffffu);w>>=28;}
        net.p32(W+std::uint32_t(ix)*4u,std::uint32_t(w)&0xfffffffu);
        std::uint32_t d=net.u32(c+0xcu)+std::uint32_t(digs)*4u;const std::int32_t old=net.i32(c);net.p32(c,std::uint32_t(pa));
        std::int32_t k=digs;
        if(digs<=pa){for(;k<=pa;++k,d+=4u)net.p32(d,net.u32(W+std::uint32_t(k)*4u));}
        for(;k<old;++k,d+=4u)net.p32(d,0);
        while(net.i32(c)>0&&!net.u32(net.u32(c+0xcu)+net.u32(c)*4u-4u))net.p32(c,net.u32(c)-1u);
        if(!net.u32(c))net.p32(c+8u,0);
        eax=0;return true;}
    case 0x5675a0u:{N::Frame L(net,0x10);const std::uint32_t key=a(0),out=a(2),map=ecx+4u;   // the +4 map's entry for the key a0 (566D30; state +8 set to 1 unless 3), else a new one (5673E0(a0, a1), 0x24 bytes) inserted (567150); *a2 = it (a reference); a0 released: AL = 1; ret 0xC
        net.p32(L(0),0);
        net.p32(L(4),key);if(key)net.p32(key+4u,net.u32(key+4u)+1u);
        std::uint32_t v=0;
        if(const std::uint32_t p=net.call(0x566d30u,{L(4)},map)){
            if(p!=L(0)){v=net.u32(p);net.p32(L(0),v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
            if(net.u32(v+8u)!=3u)net.p32(v+8u,1u);}
        else{std::uint32_t o=net.call(0x5231d0u,{0x24u});
            if(o){if(key)net.p32(key+4u,net.u32(key+4u)+1u);o=net.call(0x5673e0u,{key,a(1)},o);}
            v=o;net.p32(L(0),v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);
            net.call(0x567150u,{L(4),L(0)},map);}
        if(out!=L(0)){
            if(const std::uint32_t o=net.u32(out)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(out))net.vcall(net.u32(out),0,{1u});}
            net.p32(out,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
        if(key){net.p32(key+4u,net.u32(key+4u)-1u);if(!net.u32(key+4u))net.vcall(key,0,{1u});}
        if(v){net.p32(v+4u,net.u32(v+4u)-1u);if(!net.u32(v+4u))net.vcall(v,0,{1u});}
        if(key){net.p32(key+4u,net.u32(key+4u)-1u);if(!net.u32(key+4u))net.vcall(key,0,{1u});}
        eax=1u;return true;}
    case 0x579480u:{N::Frame L(net,0x30);const std::uint32_t x=a(0),out=a(1);   // a bignum's magnitude as big-endian bytes into a1 (a copy shifted right 8 bits per byte, each pass with a throwaway 64-digit remainder (malloc 0x100, freed by 574790); 5750B0 reverses): 0, -2 or the error (cdecl)
        const std::uint32_t t=L(4),r=L(0x14);
        eax=net.call(0x574b00u,{t});if(eax)return true;
        eax=net.call(0x575dc0u,{x,t});if(eax)return true;
        std::uint32_t n=0;
        while(net.u32(t)){
            net.p8(out+n,net.u8(net.u32(t+0xcu)));++n;
            const std::uint32_t buf=net.call(0x580253u,{0x100u});
            net.p32(r+0xcu,buf);
            if(!buf){net.call(0x574790u,{t});eax=0xfffffffeu;return true;}
            for(std::uint32_t k=0;k<0x100u;k+=4u)net.p32(buf+k,0);
            net.p32(r,0);net.p32(r+4u,0x40u);net.p32(r+8u,0);
            if(const std::uint32_t e=net.call(0x575dc0u,{t,t})){net.call(0x574790u,{r});net.call(0x574790u,{t});eax=e;return true;}
            std::int32_t used=net.i32(t);const std::uint32_t dp=net.u32(t+0xcu);
            std::uint32_t carry=0,p=dp+std::uint32_t(used)*4u-4u;
            for(std::int32_t i=used-1;i>=0;--i,p-=4u){const std::uint32_t v=net.u32(p);net.p32(p,(v>>8)|(carry<<20));carry=v&0xffu;}
            for(std::uint32_t q=dp+std::uint32_t(used)*4u-4u;used>0&&!net.u32(q);q-=4u)--used;
            net.p32(t,std::uint32_t(used));
            if(!used)net.p32(t+8u,0);
            net.call(0x574790u,{r});}
        net.call(0x5750b0u,{out,n});net.call(0x574790u,{t});eax=0;return true;}
    case 0x57a6c0u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),res=a(1);   // bignum square root a1 = floor(sqrt(a0)) by Newton steps (t1 = a0 >> used/2 digits, then t1 = (t1 + a0 / t1) / 2 while it shrinks; 579880 divides); -3 for a negative a0; 0 or the error (cdecl)
        if(net.u32(x+8u)==1u){eax=0xfffffffdu;return true;}
        if(!net.u32(x)){net.call(0x575070u,{res});eax=0;return true;}
        const std::uint32_t t1=L(0),t2=L(0x10);
        eax=net.call(0x574b00u,{t1});if(eax)return true;
        eax=net.call(0x575dc0u,{x,t1});if(eax)return true;
        std::uint32_t e=net.call(0x574b00u,{t2});
        if(e){net.call(0x574790u,{t1});eax=e;return true;}
        net.call(0x5768e0u,{t1,std::uint32_t(net.i32(t1)/2)});
        e=net.call(0x579880u,{x,t1,t2,0});
        if(!e)e=net.call(0x575be0u,{t1,t2,t1});
        if(!e)e=net.call(0x575e30u,{t1,t1});
        while(!e){
            if((e=net.call(0x579880u,{x,t1,t2,0})))break;
            if((e=net.call(0x575be0u,{t1,t2,t1})))break;
            if((e=net.call(0x575e30u,{t1,t1})))break;
            if(net.call(0x574870u,{t1,t2})!=1u){net.call(0x5749f0u,{t1,res});break;}}
        net.call(0x574790u,{t2});net.call(0x574790u,{t1});
        eax=e;return true;}
    case 0x52feb0u:{const std::uint32_t kp=a(0),nil=ecx+4u;   // red-black reorientation at the cursor (+18; parent +1C, grandparent +20, great-grandparent +24; colour 0 = red): the cursor red, its children black; a red parent rotates (single or double, 52FC10 / 52FC40 under the great-grandparent, or directly at the root); the root black; ret 4
        const std::uint32_t X=net.u32(ecx+0x18u);
        net.p32(X+0xcu,0);net.p32(net.u32(X+4u)+0xcu,1u);net.p32(net.u32(net.u32(ecx+0x18u)+8u)+0xcu,1u);
        if(!net.u32(net.u32(ecx+0x1cu)+0xcu)){
            net.p32(net.u32(ecx+0x20u)+0xcu,0);
            const std::uint32_t k=net.u32(kp),G=net.u32(ecx+0x20u);
            const bool dl=k<net.u32(net.u32(ecx+0x1cu)),bl=k<net.u32(G);
            if(dl!=bl){
                const std::uint32_t side=dl?8u:4u,inner=dl?4u:8u;
                const std::uint32_t p=net.u32(G+side),c=net.u32(p+inner);
                net.p32(p+inner,net.u32(c+side));
                net.p32(c+side,net.u32(G+side));
                if(net.u32(G+side)==net.u32(ecx))net.p32(ecx,c);
                net.p32(G+side,c);}
            const std::uint32_t GG=net.u32(ecx+0x24u);
            if(GG!=nil){
                const bool cl=net.u32(kp)<net.u32(GG);
                net.call(bl?0x52fc10u:0x52fc40u,{GG+(cl?4u:8u)},ecx);
                net.p32(net.u32(net.u32(ecx+0x24u)+(cl?4u:8u))+0xcu,1u);
                net.p32(net.u32(ecx)+0xcu,1u);return true;}
            const std::uint32_t g=net.u32(ecx+0x20u);std::uint32_t t;
            if(bl){t=net.u32(g+4u);net.p32(g+4u,net.u32(t+8u));net.p32(t+8u,net.u32(ecx+0x20u));}
            else{t=net.u32(g+8u);net.p32(g+8u,net.u32(t+4u));net.p32(t+4u,net.u32(ecx+0x20u));}
            if(net.u32(ecx+0x20u)==net.u32(ecx))net.p32(ecx,t);
            net.p32(ecx+0x20u,t);net.p32(t+0xcu,1u);}
        net.p32(net.u32(ecx)+0xcu,1u);return true;}
    case 0x52c030u:{N::Frame L(net,0x10);const std::uint32_t h=a(1);   // a reply (the stream of a0, 55E2E0): a typed 32-bit error into [this] (default 0x3EA); when none, a typed byte: 1 / 5 hand the stream to a1 (slot 4(1, stream)), 7 / 8 a counted payload (523690; slot 4(count, stream)): AL = no error; ret 8
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(4),0x3eau);
        std::uint32_t st=net.u32(L(0));
        if((net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(4),0x20u},st)&0xffu))net.p32(ecx,net.u32(L(4)));
        if(!net.u32(ecx)){
            net.p32(L(8),a(0));st=net.u32(L(0));
            if(net.call(0x523580u,{3u},st)&0xffu)net.call(0x523300u,{L(8),8u},st);
            const std::uint32_t t=net.u8(L(8));
            if((t==1u||t==5u)&&h){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);net.vcall(h,4u,{1u,s});}
            else if((t==7u||t==8u)&&h){net.p32(L(0xc),0);
                if((net.call(0x523690u,{L(0xc)},net.u32(L(0)))&0xffu)&&net.u32(L(0xc))){
                    const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);net.vcall(h,4u,{net.u32(L(0xc)),s});}}}
        const bool ok=net.u32(ecx)==0;
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x52bd00u:{N::Frame L(net,0x40);   // a request: type 3 byte a0, type 1 bool (a4 = 1), the text a1 (431C10, at most 0x80 bytes), type 1 bool (a3 = 1), a type 0x13 blob (a2 +A8 count, +B0 bytes), sent through [+4]'s 52E620(&task, 0xA, 1, &stream): [this] = its result; the task; ret 0x14
        net.p32(L(0),0);net.call(0x523a50u,{0,1u},L(4));
        net.call(0x523cd0u,{3u},L(4));net.p32(L(0x38),a(0));net.call(0x5236e0u,{L(0x38),8u},L(4));
        net.call(0x523cd0u,{1u},L(4));net.p8(L(0x38),a(4)==1u?0xffu:0u);net.call(0x5236e0u,{L(0x38),1u},L(4));
        {const std::uint32_t s=a(1);std::uint32_t n=0;   // the length: bytes before the terminator, at most 0x80
         if(net.u8(s)){do{++n;}while(n<0x80u&&net.u8(s+n));}
         net.call(0x431c10u,{s,n},L(4));}
        net.call(0x523cd0u,{1u},L(4));net.p8(L(0x38),a(3)==1u?0xffu:0u);net.call(0x5236e0u,{L(0x38),1u},L(4));
        const std::uint32_t cnt=net.u32(a(2)+0xa8u),data=net.u32(a(2)+0xb0u);
        net.call(0x523cd0u,{0x13u},L(4));net.call(0x523cd0u,{8u},L(4));
        net.p32(L(0x38),cnt);net.call(0x5236e0u,{L(0x38),0x20u},L(4));
        net.call(0x5236e0u,{data,cnt*8u},L(4));
        net.p32(ecx,net.call(0x52e620u,{L(0),0xau,1u,L(4)},net.u32(ecx+4u)));
        const std::uint32_t r=net.u32(L(0));net.call(0x523520u,{},L(4));eax=r;return true;}
    case 0x52ccc0u:{N::Frame L(net,0x40);const std::uint32_t out=a(0);   // a task record (type 0xA, 55C690) for the id a1 and the 64-bit text a2 (52DCF0, written big-endian by 52E210), stamped with 5653E0's value (565230); *a0 = it (a reference); a0; ret 0xC
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{0xau,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(0)},rec);
        const std::uint32_t v=net.call(0x5653e0u,{});
        net.call(0x565230u,{v,L(0x20)});
        const std::uint32_t st=net.u32(L(0));
        net.call(0x523cd0u,{8u},st);net.p32(L(4),v);net.call(0x5236e0u,{L(4),0x20u},st);
        net.call(0x523cd0u,{8u},net.u32(L(0)));net.p32(L(4),a(1));net.call(0x5236e0u,{L(4),0x20u},net.u32(L(0)));
        const std::uint32_t lo=net.call(0x52dcf0u,{a(2)}),hi=net.edx();
        net.p32(L(0xc),lo);net.p32(L(0x10),hi);
        net.call(0x52e210u,{L(0x18),8u},L(0xc));
        net.call(0x5236e0u,{L(0x18),0x40u},net.u32(L(0)));
        net.p32(out,rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        eax=out;return true;}
    case 0x5609b0u:{const std::uint32_t id=a(1);   // a session's open reply *a0 for the waiting (+C0 = 1) id +C4: its peer count -> +C8 (563B20); with peers logged (line 0x385) and handed on (55F8E0): the +D0 timer stopped, state 2, AL; none logged (line 0x391); a wrong id logged (line 0x396); ret 8
        if(net.u32(ecx+0xc0u)!=1u){eax=0;return true;}
        if(id!=net.u32(ecx+0xc4u)){OR2_BD_ASSERT(0x6087e8u,0x6092d0u,0x396u,0x5ea6b8u,0x607f64u,0x60927cu) eax&=0xffffff00u;return true;}
        const std::uint32_t r=net.u32(a(0));
        if(r){net.p32(r+4u,net.u32(r+4u)+1u);net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        bool ok=false;
        const std::uint32_t n=net.call(0x563b20u,{},r);net.p32(ecx+0xc8u,n);
        {N::Frame M(net,0x10);
         if(n){net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x6092d0u,0x385u,0x5ea764u},M(0)),0x607f64u,0x60933cu,net.u32(ecx+0xc4u),n});
            if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            if(net.call(0x55f8e0u,{r},ecx)&0xffu){net.call(0x565b20u,{},ecx+0xd0u);net.p32(ecx+0xc0u,2u);ok=true;}}
         else net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x6092d0u,0x391u,0x5ea6b8u},M(0)),0x607f64u,0x6092a4u,0});}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x524b20u:{N::Frame L(net,0x30);const std::uint32_t r=a(0),buf=a(1);   // an address set read from the 0x19 bytes a1 (524FA0 each): three addresses (the valid ones appended to the +8 array, 524770 grows), the address +14, the signed byte +24; 524610; bound to a0 when 524580 accepts (+20 = 1); a0 (a by-value reference) released: AL; ret 8
        net.p32(L(4),0);
        bool ok=true;
        for(int i=0;i<3;++i){
            net.call(0x524e80u,{},L(0x10));
            if(ok){ok=(net.call(0x524fa0u,{buf,0x19u,net.u32(L(4)),L(4)},L(0x10))&0xffu)!=0;
                if(ok&&(net.call(0x524d50u,{},net.call(0x570ac0u,{},L(0x10)))&0xffu)){
                    const std::uint32_t arr=ecx+8u;
                    if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x524770u,{1u},arr);
                    if(const std::uint32_t d=net.u32(arr)+net.u32(arr+8u)*8u)net.call(0x524ea0u,{L(0x10)},d);
                    net.p32(arr+8u,net.u32(arr+8u)+1u);}}
            net.call(0x524cf0u,{},L(0x10));}
        bool done=false;
        if(ok&&(net.call(0x524fa0u,{buf,0x19u,net.u32(L(4)),L(4)},ecx+0x14u)&0xffu)){
            net.p8(L(3),0);
            if(net.call(0x525b30u,{buf,0x19u,net.u32(L(4)),L(4),L(3),1u})&0xffu){
                net.p32(ecx+0x24u,std::uint32_t(std::int32_t(std::int8_t(net.u8(L(3))))));
                done=true;net.call(0x524610u,{},ecx);
                if(r&&(net.call(0x524580u,{ecx},r)&0xffu))net.p8(ecx+0x20u,1u);}}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=done?1u:0u;return true;}
    case 0x56c000u:{N::Frame L(net,0x260);const std::uint32_t conn=a(1);   // a connection key check: under 60 seconds old (534B10 against 534B00) and from the address a0 (524F00 on its +C +20 address), its key block verified (570420 with a 5665F0 digest keyed by the 16 bytes 85EBAC): AL; each refusal logged (lines 0x410 / 0x417 / 0x41C); ret 8
        const std::uint32_t now=net.call(0x534b00u,{});
        const std::uint32_t age=net.call(0x534b10u,{net.call(0x563b10u,{},conn+0xcu),now});
        N::Frame M(net,0x10);
        if(age>=0x3cu){eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c308u,0x41cu,0x5ea6b8u},M(0)),0x60bbd4u,0x60c2d8u,age})&0xffffff00u;return true;}
        if(!(net.call(0x524f00u,{a(0)},net.call(0x570560u,{},conn+0xcu))&0xffu)){
            eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c308u,0x417u,0x5ea6b8u},M(0)),0x60bbd4u,0x60c2f4u})&0xffffff00u;return true;}
        net.call(0x5665f0u,{net.call(0x56bc50u,{},0x85ebacu),0x10u},L(0x20));
        const bool ok=(net.call(0x570420u,{L(0x20)},conn+0xcu)&0xffu)!=0;
        if(!ok)net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c308u,0x410u,0x5ea6b8u},M(0)),0x60bbd4u,0x60c374u});
        net.call(0x5664f0u,{},L(0x20));
        eax=ok?1u:0u;return true;}
    case 0x578c90u:{const std::uint32_t x=a(0),n=a(1),rho=a(2);   // Montgomery reduction a0 = a0 R^-1 mod a1 (rho a2): the comba version (5754D0) for small moduli, else digit by digit (28-bit words, 64-bit products, carry chains), shifted down n digits (5768E0), minus a1 when not below it (5753E0); 0 or the error (cdecl)
        const std::int32_t digs=net.i32(n)*2+1;
        if(digs<0x200&&net.i32(n)<0x100){eax=net.call(0x5754d0u,{x,n,rho});return true;}
        if(net.i32(x+4u)<digs){eax=net.call(0x574a80u,{x,std::uint32_t(digs)});if(eax)return true;}
        net.p32(x,std::uint32_t(digs));
        for(std::int32_t ix=0;ix<net.i32(n);++ix){
            std::uint32_t px=net.u32(x+0xcu)+std::uint32_t(ix)*4u;
            const std::uint32_t mu=(net.u32(px)*rho)&0xfffffffu;
            std::uint32_t pn=net.u32(n+0xcu),u=0;
            if(net.i32(n)<=0)continue;
            for(std::int32_t iy=0;iy<net.i32(n);++iy,pn+=4u,px+=4u){
                const std::uint64_t r=std::uint64_t(net.u32(pn))*mu+net.u32(px)+u;
                net.p32(px,std::uint32_t(r)&0xfffffffu);u=std::uint32_t(r>>28);}
            while(u){const std::uint32_t v=net.u32(px)+u;net.p32(px,v);u=v>>28;net.p32(px,v&0xfffffffu);px+=4u;}}
        while(net.i32(x)>0&&!net.u32(net.u32(x+0xcu)+net.u32(x)*4u-4u))net.p32(x,net.u32(x)-1u);
        if(!net.u32(x))net.p32(x+8u,0);
        net.call(0x5768e0u,{x,net.u32(n)});
        if(net.call(0x574870u,{x,n})!=0xffffffffu){eax=net.call(0x5753e0u,{x,n,x});return true;}
        eax=0;return true;}
    case 0x560da0u:{N::Frame L(net,0x30);const std::uint32_t rp=a(0);   // a session's join reply *a0: checked against its +C / +8 ids (the 55DC10 registry's 566E60 with a 5240C0 record); with peers (563B20) logged (line 0x361) and handed on (55F640): AL; none logged (line 0x366), a mismatch logged (line 0x36C); ret 4
        const std::uint32_t r=net.u32(rp);
        if(r){net.p32(r+4u,net.u32(r+4u)+1u);net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.call(0x5240c0u,{},L(0x14));
        bool ok=false;
        N::Frame M(net,0x10);
        if(net.call(0x566e60u,{ecx+0xcu,ecx+8u,L(0x14)},net.call(0x55dc10u,{}))&0xffu){
            if(net.call(0x563b20u,{},r)){
                net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x609588u,0x361u,0x5ea764u},M(0)),0x607f64u,0x6095dcu,net.u32(ecx+0xc4u)});
                const std::uint32_t r2=net.u32(rp);if(r2)net.p32(r2+4u,net.u32(r2+4u)+1u);
                ok=(net.call(0x55f640u,{r2},ecx)&0xffu)!=0;}
            else net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x609588u,0x366u,0x5ea6b8u},M(0)),0x607f64u,0x609560u,net.call(0x563b20u,{},r)});}
        else net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x609588u,0x36cu,0x5ea6b8u},M(0)),0x607f64u,0x609538u});
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x526a80u:{N::Frame L(net,0x10);const std::uint32_t ref=a(2);   // a lobby created on the by-value address a0:a1 (an address set, 524A10) with the by-value reference a2 (held at +30): unless one exists (+2C), a 55B460 session (0x94 bytes; with a3..a5) attached (55AAB0) and started (slot 0x14): AL; the address and a2 released; ret 0x18
        net.p32(L(0),a(0));net.p32(L(4),a(1));
        {const std::uint32_t f=ecx+0x30u;
         if(const std::uint32_t o=net.u32(f)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(f))net.vcall(net.u32(f),0,{1u});}
         net.p32(f,ref);if(ref)net.p32(ref+4u,net.u32(ref+4u)+1u);}
        std::uint32_t set=net.call(0x5231d0u,{0x28u});
        if(set)set=net.call(0x524a10u,{L(0)},set);
        if(set)net.p32(set+4u,net.u32(set+4u)+1u);
        bool ok=false;
        if(!net.u32(ecx+0x2cu)){
            std::uint32_t s=net.call(0x5231d0u,{0x94u});
            if(s){if(set)net.p32(set+4u,net.u32(set+4u)+1u);s=net.call(0x55b460u,{set,a(3),a(4),a(5)},s);}
            if(const std::uint32_t o=net.u32(ecx+0x2cu)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x2cu))net.vcall(net.u32(ecx+0x2cu),0,{1u});}
            net.p32(ecx+0x2cu,s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);
            net.call(0x55aab0u,{ecx},net.u32(ecx+0x2cu));
            ok=(net.vcall(net.u32(ecx+0x2cu),0x14u)&0xffu)!=0;}
        if(set){net.p32(set+4u,net.u32(set+4u)-1u);if(!net.u32(set+4u))net.vcall(set,0,{1u});}
        net.call(0x524cf0u,{},L(0));
        if(ref){net.p32(ref+4u,net.u32(ref+4u)-1u);if(!net.u32(ref+4u))net.vcall(ref,0,{1u});}
        eax=ok?1u:0u;return true;}
    // a one-byte message (type 0x17 / 0x18 record, 55C690; the 5344D0 byte of the by-value object a0, typed 3) offered to a0's +8 target (534500; slot 8(record, 1)) and handed on (531CE0(target, 0)); a0 released: AL = slot 8's; ret 4
    case 0x532890u:case 0x532a30u:{N::Frame L(net,0x20);const std::uint32_t o=a(0);
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{pc==0x532890u?0x17u:0x18u,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(0xc)},rec);
        const std::uint32_t st=net.u32(L(0xc));
        net.p8(L(4),net.call(0x5344d0u,{},o));
        net.call(0x523cd0u,{3u},st);net.call(0x5236e0u,{L(4),8u},st);
        net.call(0x534500u,{L(8)},o);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        const std::uint32_t res=net.vcall(net.u32(L(8)),8u,{rec,1u})&0xffu;
        {const std::uint32_t t=net.u32(L(8));if(t)net.p32(t+4u,net.u32(t+4u)+1u);net.call(0x531ce0u,{t,0},ecx);}
        for(const std::uint32_t f:{8u,0xcu})if(const std::uint32_t t=net.u32(L(f))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(f)),0,{1u});net.p32(L(f),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        if(o){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u))net.vcall(o,0,{1u});}
        eax=res;return true;}
    case 0x5781c0u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),b=a(1),c=a(2),d=a(3);   // bignum a2 = a0 / the digit a1, *a3 = the remainder (either optional): powers of two by masks / 578050, 3 by 575EF0, others by 64-bit division of 28-bit words; -3 for a zero divisor (cdecl)
        if(!b){eax=0xfffffffdu;return true;}
        if(b==1u||!net.u32(x)){if(d)net.p32(d,0);eax=c?net.call(0x575dc0u,{x,c}):0u;return true;}
        if(net.pow2_exponent_574960(b,L(0))){const std::uint32_t p=net.u32(L(0));
            if(d)net.p32(d,((1u<<p)-1u)&net.u32(net.u32(x+0xcu)));
            eax=c?net.call(0x578050u,{x,p,c,0}):0u;return true;}
        if(b==3u){eax=net.call(0x575ef0u,{x,c,d});return true;}
        const std::uint32_t q=L(4);
        eax=net.call(0x574c10u,{q,net.u32(x)});if(eax)return true;
        net.p32(q,net.u32(x));net.p32(q+8u,net.u32(x+8u));
        std::uint64_t w=0;
        for(std::int32_t ix=net.i32(x)-1;ix>=0;--ix){
            w=(w<<28)|net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint32_t t=0;
            if(w>=b){const std::uint64_t qq=std::uint64_t(std::int64_t(w)/std::int64_t(b));t=std::uint32_t(qq);w-=std::uint64_t(t)*b;}
            net.p32(net.u32(q+0xcu)+std::uint32_t(ix)*4u,t);}
        if(d)net.p32(d,std::uint32_t(w));
        if(c){net.call(0x574760u,{q});net.call(0x5749f0u,{q,c});}
        net.call(0x574790u,{q});eax=0;return true;}
    case 0x55b740u:{   // a stream session's send pump: while the +68 ring holds bytes (55AD00) and the state (+60) is 1 or 2, the +70 socket's slot 0x14(data, bytes) sends; sent bytes consumed (55AFC0; the first send moves state 1 -> 2, 55B620(1)); errors (-11..-1 and 0) logged per code (lines 0x1F2..0x219) and the session closed (slot 0x1C): 1 while state 1 / 2
        for(;;){
            eax=net.call(0x55ad00u,{},net.u32(ecx+0x68u));
            if(!eax){eax=1u;return true;}
            const std::uint32_t s=net.u32(ecx+0x60u);
            if(s!=2u&&s!=1u){eax=(s&0xffffff00u)|1u;return true;}
            const std::uint32_t data=net.u32(net.u32(ecx+0x68u)+0x10u);
            const std::int32_t n=std::int32_t(net.vcall(ecx+0x70u,0x14u,{data,net.call(0x55ad00u,{},net.u32(ecx+0x68u))}));
            if(n>0){if(net.u32(ecx+0x60u)==1u){net.p32(ecx+0x60u,2u);net.call(0x55b620u,{1u},ecx);}
                net.call(0x55afc0u,{std::uint32_t(n)},net.u32(ecx+0x68u));continue;}
            const std::uint32_t idx=std::uint32_t(n+0xb);
            std::uint32_t line=0,fn=0x5ea6b8u,b2=0;bool close=true;
            switch(idx){
            case 0:case 7:case 9:close=false;break;
            case 1:line=0x20au;b2=0x607f1cu;break;
            case 4:line=0x1f6u;fn=0x5ea764u;b2=0x607f3cu;break;
            case 5:case 6:break;
            case 8:line=0x1f2u;b2=0x607f80u;break;
            case 10:line=0x1fbu;b2=0x607f2cu;break;
            default:line=0x219u;b2=0x607f2cu;break;}
            if(line){N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60799cu,0x607eecu,line,fn},M(0)),0x607f64u,b2});}
            if(close)net.vcall(ecx,0x1cu);
            const std::uint32_t st=net.u32(ecx+0x60u);
            eax=(st==2u||st==1u)?1u:0u;return true;}}
    case 0x57c150u:{N::Frame L(net,0x20);const std::uint32_t A=a(0),P=a(1),c=a(2);   // the Jacobi symbol (a0 / a1) into *a2: the factors of two of a0 (5748E0 / 578050), the a1 mod 8 and mod 4 rules, then recursion on (a1 mod a1') (57A2F0); -3 for a negative or zero a1; 0 or the error (cdecl)
        if(net.u32(P+8u)==1u||(net.i32(P)<=1&&!net.u32(net.u32(P+0xcu)))){eax=0xfffffffdu;return true;}
        if(!net.u32(A)){net.p32(c,0);eax=0;return true;}
        if(net.u32(A+8u)!=1u&&net.i32(A)<=1&&net.u32(net.u32(A+0xcu))==1u){net.p32(c,1u);eax=0;return true;}
        const std::uint32_t a1=L(0),p1=L(0x10);
        eax=net.call(0x574b00u,{a1});if(eax)return true;
        eax=net.call(0x575dc0u,{A,a1});if(eax)return true;
        std::uint32_t e=net.call(0x574b00u,{p1});
        if(e){net.call(0x574790u,{a1});eax=e;return true;}
        const std::uint32_t k=net.call(0x5748e0u,{a1});
        e=net.call(0x578050u,{a1,k,a1,0});
        if(!e){
            std::int32_t s=0;
            if(k&1u){const std::uint32_t r=net.u32(net.u32(P+0xcu))&7u;if(r==1u||r==7u)s=1;else if(r==3u||r==5u)s=-1;}
            else s=1;
            if((net.u32(net.u32(P+0xcu))&3u)==3u&&(net.u32(net.u32(a1+0xcu))&3u)==3u)s=-s;
            if(!net.call(0x574840u,{a1,1u}))net.p32(c,std::uint32_t(s));
            else{e=net.call(0x57a2f0u,{P,a1,p1});
                if(!e){N::Frame R(net,0x10);e=net.call(0x57c150u,{p1,a1,R(0)});if(!e)net.p32(c,net.u32(R(0))*std::uint32_t(s));}}}
        net.call(0x574790u,{p1});net.call(0x574790u,{a1});eax=e;return true;}
    case 0x535430u:{N::Frame L(net,0x570);const std::uint32_t self=ecx;   // a listener's receive pump: datagrams (the +8 socket's slot 0x14(&from, buffer, 0x530)) parsed (535CE0 record, 535D30) and type 0x15 ones handled (5350B0(&from, &record)); nothing pending keeps looping, errors (-8..-1) stop it (codes -7 / -4 / -3 / -1 and others logged, line 0xA1); then the state's retry (+30: 1 534C70, 2 534DD0, 3 534F40)
        net.call(0x524e80u,{},L(0));
        bool go=true;
        while(go){
            const std::int32_t n=std::int32_t(net.vcall(self+8u,0x14u,{L(0),L(0x30),0x530u}));
            net.call(0x535ce0u,{},L(8));
            if(n>0){
                if((net.call(0x535d30u,{L(0x30),std::uint32_t(n),0,L(0x1c)},L(8))&0xffu)&&(net.call(0x56f200u,{},L(8))&0xffu)==0x15u)
                    net.call(0x5350b0u,{L(0),L(8)},self);}
            else if(n<0){
                const std::uint32_t i=std::uint32_t(n+8);
                static const std::uint8_t map[7]={0,2,1,1,2,2,0};
                const std::uint32_t kind=i<7u?map[i]:2u;
                if(kind==0)go=false;
                else if(kind==2){go=false;OR2_BD_ASSERT(0x5ecf48u,0x5ed200u,0xa1u,0x5ea6b8u,0x5ecfb0u,0x5ed238u)}}
            net.call(0x524cf0u,{},L(0x14));net.call(0x524cf0u,{},L(0xc));}
        // EAX: the state step's, else the state - 3 its dec chain left (524CF0 and the cookie check leave EAX)
        const std::uint32_t st=net.u32(self+0x30u);
        switch(st){case 1:eax=net.call(0x534c70u,{},self);break;case 2:eax=net.call(0x534dd0u,{},self);break;case 3:eax=net.call(0x534f40u,{},self);break;default:eax=st-3u;break;}
        net.call(0x524cf0u,{},L(0));return true;}
    case 0x573b00u:{const std::uint32_t st=a(0),out=a(1),lenp=a(2);   // HMAC finish of the state a0 (hash +110; descriptor 85DF00 + hash * 0x64: +0 digest size, +4 block size, +4C init, +50 process, +54 done): inner digest, key ^ 0x5C block, outer digest into a1 (at most *a2 bytes, *a2 = the count); the key +228 and both buffers freed; 0, 0xD (no memory) or the error (cdecl)
        if(!st)net.call(0x536d60u,{0x734fd8u,0x734fbcu,0x2au});
        if(!out)net.call(0x536d60u,{0x735004u,0x734fe8u,0x2bu});
        const std::uint32_t h=net.u32(st+0x110u);
        eax=net.call(0x536d30u,{h});if(eax)return true;
        const std::uint32_t d=h*0x64u+0x85df00u,hs=net.u32(d),bs=net.u32(d+4u);
        const std::uint32_t buf=net.call(0x5231d0u,{bs}),isha=net.call(0x5231d0u,{hs});
        if(!buf){if(isha)net.call(0x523200u,{isha});eax=0xdu;return true;}
        if(!isha){net.call(0x523200u,{buf});eax=0xdu;return true;}
        std::uint32_t e=net.call(net.u32(d+0x54u),{st,isha});
        if(!e){for(std::uint32_t i=0;i<net.u32(d+4u);++i)net.p8(buf+i,net.u8(net.u32(st+0x228u)+i)^0x5cu);
            e=net.call(net.u32(d+0x4cu),{st});}
        if(!e)e=net.call(net.u32(d+0x50u),{st,buf,net.u32(d+4u)});
        if(!e)e=net.call(net.u32(d+0x50u),{st,isha,hs});
        if(!e)e=net.call(net.u32(d+0x54u),{st,buf});
        if(!e){std::uint32_t i=0;for(;i<hs&&i<net.u32(lenp);++i)net.p8(out+i,net.u8(buf+i));net.p32(lenp,i);}
        net.call(0x523200u,{net.u32(st+0x228u)});net.call(0x523200u,{isha});net.call(0x523200u,{buf});
        eax=e;return true;}
    case 0x569980u:{N::Frame L(net,0x5a0);   // a channel table's broadcast (the +30 timer restarted): with members (+10) logged (line 0x17A), a type 0xE 56F290 packet (empty addresses) written (56F370) and sent to each +8 member address ([+14] slot 0x10); a short send logged (line 0x188): AL = all sent
        net.call(0x565af0u,{},ecx+0x30u);
        if(!net.u32(ecx+0x10u)){eax=1u;return true;}
        OR2_BD_ASSERT(0x60b604u,0x60b620u,0x17au,0x5ea764u,0x5ecfb0u,0x60b658u)
        net.p8(L(3),0xeu);
        const std::uint32_t A=net.call(0x524e80u,{},L(0x10)),B=net.call(0x524e80u,{},L(8));
        net.call(0x56f290u,{L(3),0,B,A},L(0x30));
        net.call(0x524cf0u,{},L(8));net.call(0x524cf0u,{},L(0x10));
        net.call(0x56f370u,{L(0x54),0x530u,0,L(4)},L(0x30));
        bool ok=true;
        for(std::uint32_t i=0;i<net.u32(ecx+0x10u);++i){
            const std::uint32_t ad=net.call(0x4339a0u,{i},ecx+8u);
            if(net.vcall(net.u32(ecx+0x14u),0x10u,{ad,L(0x54),net.u32(L(4))})!=net.u32(L(4))){
                OR2_BD_ASSERT(0x60b604u,0x60b620u,0x188u,0x5ea6b8u,0x5ecfb0u,0x60b5e4u) ok=false;}}
        net.call(0x524cf0u,{},L(0x4c));net.call(0x524cf0u,{},L(0x44));
        eax=ok?1u:0u;return true;}
    case 0x577b90u:{N::Frame L(net,0x30);const std::uint32_t x=a(0),y=a(1),c=a(2);const std::int32_t digs=std::int32_t(a(3));   // bignum a2 = the low a3 digits of a0 * a1: the comba 5756E0 for small sizes, else the schoolbook product into a temporary (28-bit words, 64-bit products), trimmed and swapped in; 0 or the error (cdecl)
        if(digs<0x200){std::int32_t m=net.i32(x);if(m>=net.i32(y))m=net.i32(y);   // the sizes are only read for a small product
         if(m<0x100){eax=net.call(0x5756e0u,{x,y,c,std::uint32_t(digs)});return true;}}
        const std::uint32_t t=L(0x18);
        eax=net.call(0x574c10u,{t,std::uint32_t(digs)});if(eax)return true;
        net.p32(t,std::uint32_t(digs));
        const std::int32_t au=net.i32(x);
        for(std::int32_t ix=0;ix<au;++ix){
            std::int32_t pb=net.i32(y);if(pb>=digs-ix)pb=digs-ix;
            const std::uint32_t tx=net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint32_t pt=net.u32(t+0xcu)+std::uint32_t(ix)*4u,py=net.u32(y+0xcu),u=0;
            for(std::int32_t iy=0;iy<pb;++iy,pt+=4u,py+=4u){
                const std::uint64_t r=std::uint64_t(net.u32(py))*tx+net.u32(pt)+u;
                net.p32(pt,std::uint32_t(r)&0xfffffffu);u=std::uint32_t(r>>28);}
            if((pb>0?pb:0)+ix<digs)net.p32(pt,u);}
        std::int32_t n=digs;
        if(digs>0){std::uint32_t p=net.u32(t+0xcu)+std::uint32_t(digs)*4u-4u;while(n>0&&!net.u32(p)){--n;p-=4u;}}
        const std::uint32_t sign=n?net.u32(t+8u):0u;
        const std::uint32_t o0=net.u32(c),o1=net.u32(c+4u),o2=net.u32(c+8u),o3=net.u32(c+0xcu);
        net.p32(c,std::uint32_t(n));net.p32(c+4u,net.u32(t+4u));net.p32(c+8u,sign);net.p32(c+0xcu,net.u32(t+0xcu));
        net.p32(t,o0);net.p32(t+4u,o1);net.p32(t+8u,o2);net.p32(t+0xcu,o3);
        net.call(0x574790u,{t});eax=0;return true;}
    case 0x565940u:{N::Frame L(net,0x3380);   // the Diffie-Hellman key pair made: a PRNG (572570 named 60D708) seeded with 0x80 random bytes (525A10; 572180 start, 5721F0 entropy, 5722D0 ready; errors logged with their text, lines 0x2E / 0x34 / 0x3A), then 570EA0(prng, 572100 named 60A594, 0x80, &+4) (a failure asserted, line 0x40); [this] = 1: AL
        if(net.call(0x572570u,{0x60d708u})==0xffffffffu){eax=0;return true;}
        net.call(0x525a10u,{L(0x10),0x80u},net.call(0x5242d0u,{}));
        const std::uint32_t prng=L(0x90);
        std::uint32_t e=net.call(0x572180u,{prng}),line=0x2eu,b2=0x60a5ecu;
        if(!e){e=net.call(0x5721f0u,{L(0x10),0x80u,prng});line=0x34u;b2=0x60a5d4u;}
        if(!e){e=net.call(0x5722d0u,{prng});line=0x3au;b2=0x60a5c4u;}
        if(e){const std::uint32_t text=net.call(0x5720e0u,{e});
            N::Frame M(net,0x10);eax=net.call(0x523fb0u,{net.call(0x523e40u,{0x60a388u,0x60a59cu,line,0x5ea554u},M(0)),0x60a3f0u,b2,text})&0xffffff00u;return true;}
        if(net.call(0x570ea0u,{prng,net.call(0x572100u,{0x60a594u}),0x80u,ecx+4u})){
            do OR2_BD_ASSERT(0x60a388u,0x60a59cu,0x40u,0x627e10u,0x6255d5u,0x60a564u) while(net.u8(0x85dea4u));
            eax=0;return true;}
        net.p8(ecx,1u);eax=1u;return true;}
    case 0x523840u:{N::Frame L(net,0x10);const std::uint32_t out=a(0),lo=a(1),hi=a(2);   // stream read of a ranged value [a1, a2] (asserted, line 0x10A) into *a0: typed (a3, +21 = 1) with its bounds (type 0xC, two typed 32-bit values; a mismatch logged, line 0x11D); bits(a2 - a1) (525410 + 1) read, + a1, clamped (asserted, line 0x131): AL = read went; ret 0x10
        do{if(hi<lo)OR2_BD_ASSERT(0x5ea4e8u,0x5ea600u,0x10au,0x627e10u,0x6255d5u,0x5ea670u)}while(net.u8(0x85dea4u));
        if(a(3)&0xffu){
            const bool t=(net.call(0x523580u,{0xcu},ecx)&0xffu)!=0;
            if(net.u8(ecx+0x21u)==1u){net.p32(L(0),0);net.p32(L(4),0);
                if(t&&(net.call(0x523580u,{8u},ecx)&0xffu)&&(net.call(0x523300u,{L(0),0x20u},ecx)&0xffu)&&
                   (net.call(0x523580u,{8u},ecx)&0xffu)&&(net.call(0x523300u,{L(4),0x20u},ecx)&0xffu)&&
                   (lo!=net.u32(L(0))||hi!=net.u32(L(4)))){
                    N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ea4e8u,0x5ea600u,0x11du,0x5ea554u},M(0)),0x5ea55cu,0x5ea5ccu,lo,hi,net.u32(L(0)),net.u32(L(4))});}}}
        std::uint32_t bits=0;if(hi-lo)bits=net.call(0x525410u,{hi-lo})+1u;
        net.p32(out,0);
        const bool ok=(net.call(0x523300u,{out,bits},ecx)&0xffu)!=0;
        net.p32(out,net.u32(out)+lo);
        do{if(net.u32(out)<lo||net.u32(out)>hi)OR2_BD_ASSERT(0x5ea4e8u,0x5ea600u,0x131u,0x627e10u,0x6255d5u,0x5ea58cu)}while(net.u8(0x85dea4u));
        const std::uint32_t v=net.u32(out);
        net.p32(out,v>hi?hi:v<lo?lo:v);
        eax=ok?1u:0u;return true;}
    case 0x5759c0u:{N::Frame L(net,0x830);const std::uint32_t x=a(0),b=a(1);   // bignum a1 = a0 squared (comba: half the cross products doubled plus the squares, 64-bit columns, 28-bit words, a 0x200-word stack array), trimmed; 0 or the error (cdecl)
        const std::int32_t pa=net.i32(x)*2;
        if(net.i32(b+4u)<pa){eax=net.call(0x574a80u,{b,std::uint32_t(pa)});if(eax)return true;}
        const std::uint32_t W=L(0x20);
        std::uint64_t w1=0;
        const std::int32_t au=net.i32(x);const std::uint32_t dp=pa>0?net.u32(x+0xcu):0u;   // read only when there is a column
        for(std::int32_t ix=0;ix<pa;++ix){
            std::int32_t ty=au-1;if(ty>=ix)ty=ix;
            const std::int32_t tx=ix-ty;
            std::int32_t iy=ty+1;if(au-tx<iy)iy=au-tx;
            {const std::int32_t h=(ty-tx+1)>>1;if(iy>=h)iy=h;}
            std::uint32_t px=dp+std::uint32_t(tx)*4u,py=dp+std::uint32_t(ty)*4u;std::uint64_t w=0;
            for(;iy>0;--iy,px+=4u,py-=4u)w+=std::uint64_t(net.u32(py))*net.u32(px);
            w=w*2u+w1;
            if(!(ix&1)){const std::uint64_t dd=net.u32(net.u32(x+0xcu)+std::uint32_t(ix>>1)*4u);w+=dd*dd;}
            net.p32(W+std::uint32_t(ix)*4u,std::uint32_t(w)&0xfffffffu);w1=w>>28;}
        const std::uint32_t d0=net.u32(b+0xcu);const std::int32_t old=net.i32(b);
        net.p32(b,std::uint32_t(net.i32(x)*2));
        std::uint32_t d=d0;std::int32_t k=0;
        for(;k<pa;++k,d+=4u)net.p32(d,net.u32(W+std::uint32_t(k)*4u)&0xfffffffu);
        for(;k<old;++k,d+=4u)net.p32(d,0);
        while(net.i32(b)>0&&!net.u32(net.u32(b+0xcu)+net.u32(b)*4u-4u))net.p32(b,net.u32(b)-1u);
        if(!net.u32(b))net.p32(b+8u,0);
        eax=0;return true;}
    case 0x526340u:{N::Frame L(net,0x10);const std::uint32_t h=a(1);   // a reply (the stream of a0, 55E2E0): a typed 32-bit error into +4 (default 0x3EA); when none, a typed byte: 1 / 4 (a1 set) and 5 give a counted payload to a1 (523690; slot 4(count, stream)): AL = no error and the last step went; ret 8
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(8),0x3eau);
        std::uint32_t st=net.u32(L(0));
        if((net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(8),0x20u},st)&0xffu))net.p32(ecx+4u,net.u32(L(8)));
        bool ok=false;
        if(!net.u32(ecx+4u)){
            net.p32(L(0xc),a(0));st=net.u32(L(0));
            ok=(net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0xc),8u},st)&0xffu);
            const std::uint32_t t=net.u8(L(0xc));
            if((t==1u||t==4u)&&ok&&h){net.p32(L(4),0);
                ok=(net.call(0x523690u,{L(4)},net.u32(L(0)))&0xffu)!=0;
                if(ok&&net.u32(L(4))){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);ok=(net.vcall(h,4u,{net.u32(L(4)),s})&0xffu)!=0;}}
            else if(t==5u&&ok){net.p32(L(4),0);
                ok=(net.call(0x523690u,{L(4)},net.u32(L(0)))&0xffu)!=0;
                if(ok&&net.u32(L(4))){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);ok=(net.vcall(h,4u,{net.u32(L(4)),s})&0xffu)!=0;}}}
        const bool r=!net.u32(ecx+4u)&&ok;
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=r?1u:0u;return true;}
    case 0x577d40u:{N::Frame L(net,0x30);const std::uint32_t x=a(0),y=a(1),c=a(2);const std::int32_t digs=std::int32_t(a(3));   // bignum a2 = the digits of a0 * a1 from a3 up: the comba 575840 for small sizes, else the schoolbook high product (each row written from digit a3 of the temporary) trimmed and swapped in; 0 or the error (cdecl)
        const std::int32_t au=net.i32(x),bu=net.i32(y),sz=au+bu+1;
        {std::int32_t m=au;if(m>=bu)m=bu;
         if(sz<0x200&&m<0x100){eax=net.call(0x575840u,{x,y,c,std::uint32_t(digs)});return true;}}
        const std::uint32_t t=L(0x20);
        eax=net.call(0x574c10u,{t,std::uint32_t(sz)});if(eax)return true;
        net.p32(t,std::uint32_t(sz));
        const std::uint32_t base=net.u32(t+0xcu)+std::uint32_t(digs)*4u;
        for(std::int32_t ix=0;ix<au;++ix){
            const std::uint32_t tx=net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint32_t py=net.u32(y+0xcu)+std::uint32_t(digs-ix)*4u,pt=base,u=0;
            for(std::int32_t iy=digs-ix;iy<bu;++iy,py+=4u,pt+=4u){
                const std::uint64_t r=std::uint64_t(net.u32(py))*tx+net.u32(pt)+u;
                net.p32(pt,std::uint32_t(r)&0xfffffffu);u=std::uint32_t(r>>28);}
            net.p32(pt,u);}
        std::int32_t n=net.i32(t);
        {const std::uint32_t dp=net.u32(t+0xcu);std::uint32_t p=dp+std::uint32_t(n)*4u-4u;while(n>0&&!net.u32(p)){--n;p-=4u;}}
        const std::uint32_t sign=n?net.u32(t+8u):0u;
        const std::uint32_t o0=net.u32(c),o1=net.u32(c+4u),o2=net.u32(c+8u),o3=net.u32(c+0xcu);
        net.p32(c,std::uint32_t(n));net.p32(c+4u,net.u32(t+4u));net.p32(c+8u,sign);net.p32(c+0xcu,net.u32(t+0xcu));
        net.p32(t,o0);net.p32(t+4u,o1);net.p32(t+8u,o2);net.p32(t+0xcu,o3);
        net.call(0x574790u,{t});eax=0;return true;}
    case 0x570ea0u:{N::Frame L(net,0x20);const std::uint32_t prng=a(0),wprng=a(1),key=a(3);const std::int32_t ks=std::int32_t(a(2));   // a Diffie-Hellman key made: the group (60D668 table, 16-byte rows: size, generator, prime) of at least a2 bytes, x = random bytes from the PRNG a1 (85EBE4 + a1 * 0x28 read), y = g^x mod p (57C330); key +0 group, +4 type 0, +8 x, +18 y: 0, 3 (no group), 9 (short read), 0xD or a mapped error (cdecl)
        if(!key)net.call(0x536d60u,{0x733f50u,0x733f40u,0x10fu});
        eax=net.call(0x57cdf0u,{wprng});if(eax)return true;
        std::uint32_t g=0;
        if(ks>0x60){std::uint32_t sz=0x60u;for(std::uint32_t row=0x60d668u;sz;){sz=net.u32(row+0x10u);row+=0x10u;++g;if(!(ks>std::int32_t(sz)))break;}}
        const std::uint32_t size=net.u32(g*0x10u+0x60d668u);
        if(!size){eax=3u;return true;}
        net.p32(key,g);
        const std::uint32_t buf=net.call(0x5231d0u,{size});
        if(!buf){eax=0xdu;return true;}
        const std::uint32_t G=L(0),P=L(0x10),X=key+8u,Y=key+0x18u;
        std::uint32_t r=0;
        if(net.call(net.u32(wprng*0x28u+0x85ebe4u),{buf,size,prng})!=size){r=9u;net.call(0x5747e0u,{X,Y,0});}
        else{std::uint32_t e=net.call(0x574b50u,{G,P,X,Y,0});
            if(!e)e=net.call(0x576650u,{G,net.u32(net.u32(key)*0x10u+0x60d670u),0x40u});
            if(!e)e=net.call(0x576650u,{P,net.u32(net.u32(key)*0x10u+0x60d674u),0x40u});
            if(!e)e=net.call(0x576730u,{X,buf,size});
            if(!e)e=net.call(0x57c330u,{G,X,P,Y});
            if(!e){net.p32(key+4u,0);e=net.call(0x574ff0u,{X});}
            if(!e)e=net.call(0x574ff0u,{Y});
            if(e){r=net.call(0x574700u,{e});net.call(0x5747e0u,{X,Y,0});}}
        net.call(0x5747e0u,{P,G,0});net.call(0x523200u,{buf});
        eax=r;return true;}
    case 0x55b290u:{const std::uint32_t r=a(0);   // a stream session (vtable 607EC8) on the base 55AB50(the by-value reference a0): +6C = 0, the +70 helper (565D30, slot 4, slot 0x20(0)), two owned 0xFADC-byte rings (+68 / +64; each asserted, lines 0x1D / 0x1F); a0 released; ret 4
        if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        net.call(0x55ab50u,{r},ecx);
        net.p32(ecx,0x607ec8u);net.p16(ecx+0x6cu,0);net.call(0x565d30u,{},ecx+0x70u);
        for(const auto& f:{std::pair<std::uint32_t,std::uint32_t>{0x68u,0x1du},{0x64u,0x1fu}}){
            std::uint32_t b=net.call(0x5231d0u,{0x1cu});
            if(b){net.p8(b,0);net.p32(b+4u,0xfadcu);const std::uint32_t d=net.call(0x5231d0u,{0xfadcu});
                net.p32(b+8u,d);net.p32(b+0xcu,d+0xfadcu);net.p32(b+0x10u,d);net.p32(b+0x14u,d);net.p8(b+0x18u,1u);}
            net.p32(ecx+f.first,b);
            do{if(!net.u32(ecx+f.first))OR2_BD_ASSERT(0x60799cu,0x607e50u,f.second,0x627e10u,0x6255d5u,0x607eacu)}while(net.u8(0x85dea4u));}
        net.vcall(ecx+0x70u,4u);net.vcall(ecx+0x70u,0x20u,{0});
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ecx;return true;}
    case 0x55f470u:{   // a session's open request (state +C0 0 or 1, asserted line 0x4DB) sent at most 5 times (+E0): the +D0 timer started, a new 563670(+C4, 0x5DC) record (a reference) queued as {record, 0} at the +94 list's end (55F070), logged (line 0x4E5): AL = the state was fine; past 5 AL = 0
        bool fine=false;
        do{const std::uint32_t st=net.u32(ecx+0xc0u);fine=st==0u||st==1u;
           if(!fine)OR2_BD_ASSERT(0x6087e8u,0x608e10u,0x4dbu,0x627e10u,0x6255d5u,0x608e44u)}while(net.u8(0x85dea4u));
        const std::uint32_t n=net.u8(ecx+0xe0u);net.p8(ecx+0xe0u,n+1u);
        if(n>=5u){eax=0;return true;}
        net.call(0x565af0u,{},ecx+0xd0u);
        std::uint32_t r=net.call(0x5231d0u,{0x2cu});
        if(r)r=net.call(0x563670u,{net.u32(ecx+0xc4u),0x5dcu},r);
        const auto rel=[&]{if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}};
        N::Frame L(net,0x10);
        if(r)net.p32(r+4u,net.u32(r+4u)+2u);
        net.p32(L(4),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.p8(L(8),0);
        rel();
        net.call(0x55f070u,{net.u32(ecx+0x98u),L(4)},ecx+0x94u);
        rel();
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608e10u,0x4e5u,0x5ea764u},M(0)),0x607f64u,0x608decu,net.u32(ecx+0xc4u)});}
        rel();eax=fine?1u:0u;return true;}
    case 0x57bf80u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),res=a(1);   // bignum perfect-square test into *a1: residue tables mod 128 (616450) and 105 (6164D0, 5781C0), then mod 0x38ECE7E1 (5785D0, 57A2F0, 574A40) against 11/13/17/19/23/29/31 masks, then floor(sqrt)^2 == a0 (57A6C0, 5793F0, 574870); -3 for a negative a0; 0 or the error (cdecl)
        net.p32(res,0);
        if(net.u32(x+8u)==1u){eax=0xfffffffdu;return true;}
        if(!net.u32(x)||net.u8(0x616450u+(net.u32(net.u32(x+0xcu))&0x7fu))==1u){eax=0;return true;}
        {N::Frame R(net,0x10);
         eax=net.call(0x5781c0u,{x,0x69u,0,R(0)});if(eax)return true;
         if(net.u8(0x6164d0u+net.u32(R(0)))==1u){eax=0;return true;}}
        const std::uint32_t t=L(0);
        eax=net.call(0x5785d0u,{t,0x38ece7e1u});if(eax)return true;
        std::uint32_t e=net.call(0x57a2f0u,{x,t,t});
        if(!e){const std::uint32_t r=net.call(0x574a40u,{t});
            static const std::uint32_t mods[7][2]={{0xb,0x5c4},{0xd,0x9e4},{0x11,0x5ce8},{0x13,0x4f50c},{0x17,0x7acca0},{0x1d,0xc2edd0c},{0x1f,0x6de2b848}};
            bool cand=true;for(const auto& m:mods)if((1u<<(r%m[0]))&m[1]){cand=false;break;}
            if(cand){e=net.call(0x57a6c0u,{x,t});
                if(!e)e=net.call(0x5793f0u,{t,t});
                if(!e)net.p32(res,net.call(0x574870u,{t,x})==0u?1u:0u);}}
        net.call(0x574790u,{t});eax=e;return true;}
    case 0x5711f0u:{const std::uint32_t in=a(0),inlen=a(1),key=a(2);   // a Diffie-Hellman key imported from a0 (a1 bytes; 57CE60 header): +4 type (0 private, 1 public), the group by size (60D668 table), y (and x for private keys) read big-endian (576730 / 574FF0); a public key clears x: 0, 7 (short), 3 (no group), 0xE (bad type / group) or a mapped error (cdecl)
        if(!in)net.call(0x536d60u,{0x733fe0u,0x733fd0u,0x195u});
        if(!key)net.call(0x536d60u,{0x733ffcu,0x733fecu,0x196u});
        if(inlen<6u){eax=7u;return true;}
        eax=net.call(0x57ce60u,{in,1u,0});if(eax)return true;
        const std::uint32_t X=key+8u,Y=key+0x18u;
        if(const std::uint32_t e=net.call(0x574b50u,{X,Y,0})){eax=net.call(0x574700u,{e});return true;}
        net.p32(key+4u,net.u8(in+4u));
        const std::uint32_t size=std::uint32_t(net.u8(in+5u))*8u;
        std::uint32_t g=0;
        if(size>0x60u){std::uint32_t sz=0x60u;for(std::uint32_t row=0x60d668u;sz;){sz=net.u32(row+0x10u);row+=0x10u;++g;if(!(size>sz))break;}}
        std::uint32_t r=0,e=0;
        if(!net.u32(g*0x10u+0x60d668u))r=3u;
        else{const std::uint32_t type=net.u32(key+4u);net.p32(key,g);
            std::uint32_t rows=0;for(std::uint32_t row=0x60d668u;;){const std::uint32_t z=net.u32(row+0x10u);row+=0x10u;++rows;if(!z)break;}
            if((type!=1u&&type!=0u)||std::int32_t(g)<0||std::int32_t(g)>=std::int32_t(rows))r=0xeu;
            else if(inlen<0xau)r=7u;
            else{const std::uint32_t n=net.u32(in+6u),at=n+0xau;
                if(at>inlen)r=7u;
                else if((e=net.call(0x576730u,{Y,in+0xau,n}))||(e=net.call(0x574ff0u,{Y})))r=net.call(0x574700u,{e});
                else if(!net.u32(key+4u)){
                    const std::uint32_t at2=at+4u;
                    if(at2>inlen){r=7u;}
                    else{const std::uint32_t m=net.u32(in+at);
                        if(m+at2>inlen)r=7u;
                        else if((e=net.call(0x576730u,{X,in+at2,m}))||(e=net.call(0x574ff0u,{X})))r=net.call(0x574700u,{e});
                        else{if(net.u32(key+4u)==1u)net.call(0x574790u,{X});eax=0;return true;}}}
                else{if(net.u32(key+4u)==1u)net.call(0x574790u,{X});eax=0;return true;}}}
        net.call(0x5747e0u,{Y,X,0});
        eax=r;return true;}
    case 0x56d3b0u:{N::Frame L(net,0x60);   // a connection's tick: its peer's state (+34 +8: 0 / 1 logged with the address text, lines 0xC1 / 0xC9; 2 / 4 logged, lines 0xCE / 0xD5) drops it (+38 = 0); past the +40 timeout (float 628100) logged (line 0xDD) and dropped; else state 1 retries (56B3D0) and state 2 resends (56D0A0(&+2C, +70)) once their timers pass the float 62806C
        const std::uint32_t peer=net.u32(ecx+0x34u),st=net.u32(peer+8u);
        {N::Frame M(net,0x10);
         if(st==0u||st==1u){net.call(0x525000u,{L(0x40),0x16u},peer+0xcu);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c938u,st?0xc9u:0xc1u,0x5ea6b8u},M(0)),0x60bbd4u,st?0x60c900u:0x60c968u,L(0x40)});net.p32(ecx+0x38u,0);}
         else if(st==2u||st==4u){net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c938u,st==2u?0xceu:0xd5u,st==2u?0x5ea6b8u:0x5ea764u},M(0)),0x60bbd4u,st==2u?0x60c8f0u:0x60c8ccu});net.p32(ecx+0x38u,0);}}
        const auto past=[&](std::uint32_t timer,std::uint32_t limit,std::uint32_t fn){const std::uint32_t t=net.call(fn,{},timer);float x,lim;std::memcpy(&x,&t,4);
            const std::uint32_t l=net.u32(limit);std::memcpy(&lim,&l,4);return x>lim;};
        if(past(ecx+0x40u,0x628100u,0x565b50u)){
            OR2_BD_ASSERT(0x60bb6cu,0x60c938u,0xddu,0x5ea764u,0x60bbd4u,0x60c8acu)
            net.p32(ecx+0x38u,0);return true;}
        const std::uint32_t s=net.u32(ecx+0x38u);
        if(s==1u){if(past(ecx+0x50u,0x62806cu,0x5664c0u))eax=net.call(0x56b3d0u,{},ecx);}
        else if(s==2u){if(past(ecx+0x58u,0x62806cu,0x5664c0u))eax=net.call(0x56d0a0u,{ecx+0x2cu,net.u32(ecx+0x70u)},ecx);}
        return true;}
    case 0x55e650u:{N::Frame L(net,0x10);const std::uint32_t out=a(0);   // the next received message: the in-order window's (+68, 5623B0) else the reliable queue's (+80, 562CC0), its record (534520) into *a0 (a reference): AL = one was there
        std::uint32_t m=0;bool got=false;
        net.p32(L(0),0);
        const auto rel=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        if(net.u32(ecx+0x68u)){
            net.call(0x5623b0u,{L(4)},net.u32(ecx+0x68u));
            if(const std::uint32_t p=net.u32(L(4))){
                const std::uint32_t r=net.call(0x534520u,{L(8)},p);
                if(r!=L(0)){m=net.u32(r);net.p32(L(0),m);if(m)net.p32(m+4u,net.u32(m+4u)+1u);}
                rel(L(8),false);got=true;}
            rel(L(4),false);}
        if(!got){
            net.call(0x562cc0u,{L(4)},ecx+0x80u);
            if(const std::uint32_t p=net.u32(L(4))){
                const std::uint32_t r=net.call(0x534520u,{L(8)},p);
                if(r!=L(0)){if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}
                    m=net.u32(r);net.p32(L(0),m);if(m)net.p32(m+4u,net.u32(m+4u)+1u);}
                rel(L(8),true);got=true;}
            rel(L(4),true);}
        if(got&&out!=L(0)){
            if(const std::uint32_t o=net.u32(out)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(out))net.vcall(net.u32(out),0,{1u});}
            net.p32(out,m);if(m)net.p32(m+4u,net.u32(m+4u)+1u);}
        if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}
        eax=got?1u:0u;return true;}
    case 0x568600u:{N::Frame L(net,0x40);const std::uint32_t key=a(0),ad=a(1);   // a pending peer (the +F8 map entry for the by-value key a0, 567AE0) promoted: erased (5682F0), given the address *a1 (+C / +10) and state 3; unless the address is known (+E0, 5678C0; logged line 0x153) a new 56C460 connection (0x78 bytes) is made, started (56BD30) and mapped (567CE0), logged (line 0x14A); an unknown key logged (line 0x158); a0 released; ret 8
        net.p32(L(0),0);net.p32(L(0x38),key);
        N::Frame M(net,0x10);
        if(const std::uint32_t p=net.call(0x567ae0u,{L(0x38)},ecx+0xf8u)){
            if(p!=L(0)){const std::uint32_t v=net.u32(p);net.p32(L(0),v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
            net.call(0x5682f0u,{L(0x38)},ecx+0xf8u);
            const std::uint32_t v=net.u32(L(0));
            net.p32(v+0xcu,net.u32(ad));net.p32(net.u32(L(0))+0x10u,net.u32(ad+4u));net.p32(v+8u,3u);
            if(!net.call(0x5678c0u,{ad},ecx+0xe0u)){
                net.call(0x525000u,{L(0x18),0x16u},ad);
                net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b1c8u,0x14au,0x5ea764u},M(0)),0x60b01cu,0x60b238u,L(0x18)});
                std::uint32_t c=net.call(0x5231d0u,{0x78u});
                if(c)c=net.call(0x56c460u,{net.u32(ecx+4u),net.u32(ecx+0xd0u),net.u32(ecx+0xd4u),ad,L(0)},c);
                net.p32(L(4),c);
                net.call(0x56bd30u,{},c);
                net.call(0x567ce0u,{ad,L(4)},ecx+0xe0u);}
            else net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b1c8u,0x153u,0x5ea6b8u},M(0)),0x60b01cu,0x60b1b0u});}
        else net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b1c8u,0x158u,0x5ea554u},M(0)),0x60b01cu,0x60b198u});
        if(const std::uint32_t v=net.u32(L(0))){net.p32(v+4u,net.u32(v+4u)-1u);if(!net.u32(v+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
        if(const std::uint32_t r=net.u32(L(0x38))){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))eax=net.vcall(r,0,{1u});}
        return true;}
    case 0x52b850u:{N::Frame L(net,0x10);const std::uint32_t h=a(1);   // a reply (the stream of a0, 55E2E0): a typed 32-bit error into +4 (default 0x3EA); when none, a typed byte: 3..6 give a counted payload to a1 (523690; slot 4(count, stream)), 1 / 2 nothing, others logged (line 0xE0): AL = no error and the last step went; ret 8
        net.call(0x55e2e0u,{L(0)},a(0));
        net.p32(L(8),0x3eau);
        std::uint32_t st=net.u32(L(0));
        bool ok=(net.call(0x523580u,{8u},st)&0xffu)&&(net.call(0x523300u,{L(8),0x20u},st)&0xffu);
        if(ok)net.p32(ecx+4u,net.u32(L(8)));
        if(!net.u32(ecx+4u)){
            net.p32(L(0xc),a(0));st=net.u32(L(0));
            ok=(net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0xc),8u},st)&0xffu);
            const std::uint32_t t=net.u8(L(0xc))-1u;
            if(t>=2u&&t<=5u){
                if(ok){net.p32(L(4),0);
                    ok=(net.call(0x523690u,{L(4)},net.u32(L(0)))&0xffu)!=0;
                    if(ok&&net.u32(L(4))){const std::uint32_t s=net.u32(L(0));if(s)net.p32(s+4u,net.u32(s+4u)+1u);ok=(net.vcall(h,4u,{net.u32(L(4)),s})&0xffu)!=0;}}}
            else if(t>5u)OR2_BD_ASSERT(0x5ebaacu,0x5ebac8u,0xe0u,0x5ea6b8u,0x5ebb20u,0x5ebb28u)}
        const bool r=!net.u32(ecx+4u)&&ok;
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(net.u32(L(0)),0,{1u});}
        eax=r?1u:0u;return true;}
    case 0x52b9f0u:{const std::uint32_t dst=a(0),max=a(1);   // stream read of a typed text (type 0x10, 523580): bytes (8 bits each, 523300) into a0 until the terminator or a1 bytes: AL; ret 8
        eax=net.call(0x523580u,{0x10u},ecx);
        if(!(eax&0xffu))return true;
        std::uint32_t i=0;bool ok;
        do{ok=(net.call(0x523300u,{dst+i,8u},ecx)&0xffu)!=0;++i;}
        while(ok&&net.u8(dst+i-1u)&&i<max);
        eax=ok?1u:0u;return true;}
    case 0x52cad0u:{N::Frame L(net,0x70);const std::uint32_t out=a(0);   // a keyed task record (type 6, 55C690) for the id a1: stamped with 5653E0's value (565230), the 64-bit text a2 (52DCF0 -> 8 bytes, 52E0D0) and the constant 5EBC88 (52E170) enciphered with the 24-byte key text a3 (52DAB0, 5652E0), both 64-bit halves written; *a0 = it (a reference); a0; ret 0x10
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{6u,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(0)},rec);
        const std::uint32_t v=net.call(0x5653e0u,{});
        net.call(0x565230u,{v,L(0x34)});
        net.call(0x523cd0u,{8u},net.u32(L(0)));net.p32(L(4),v);net.call(0x5236e0u,{L(4),0x20u},net.u32(L(0)));
        net.call(0x523cd0u,{8u},net.u32(L(0)));net.p32(L(4),a(1));net.call(0x5236e0u,{L(4),0x20u},net.u32(L(0)));
        const std::uint32_t lo=net.call(0x52dcf0u,{a(2)}),hi=net.edx();
        net.p32(L(0x10),lo);net.p32(L(0x14),hi);
        net.call(0x52e0d0u,{L(0x1c),8u},L(0x10));
        net.p32(L(8),net.u32(0x5ebc88u));
        net.call(0x52e170u,{L(0x2c),8u},L(8));
        net.call(0x52dab0u,{a(3),L(0x4c)});
        net.call(0x5652e0u,{L(0x4c),L(0x34),L(0x2c),L(0x24),8u});
        net.call(0x5236e0u,{L(0x1c),0x40u},net.u32(L(0)));
        net.call(0x5236e0u,{L(0x24),0x40u},net.u32(L(0)));
        net.p32(out,rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        if(const std::uint32_t s=net.u32(L(0))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(0)),0,{1u});net.p32(L(0),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        eax=out;return true;}
    case 0x52e620u:{N::Frame L(net,0x40);const std::uint32_t out=a(0);   // a task sent: the first free slot of ten (this + 4 + i * 12, 48C360 = 0; none: 1) gets a type 0xA record (55C790 with the service a1) holding a header (52E480: slot, its sequence byte), the op byte a2 (type 3), the stream a3 (5239F0) and a zero 32-bit; offered to [+7C] (slot 8(record, 1)); taken: the slot's sequence + 1 (525F20), state 1 (4F1CE0), *a0 = the slot; 0; ret 0x10
        std::uint32_t slot=0,idx=0;bool found=false;
        for(std::uint32_t i=0;i<10u&&!found;++i){const std::uint32_t s=ecx+4u+i*0xcu;if(!net.call(0x48c360u,{},s)){slot=s;idx=i;found=true;}}
        if(!found){eax=1u;return true;}
        const std::uint32_t st=L(0xc);
        net.call(0x523a50u,{0,1u},st);
        net.p32(L(0),net.call(0x525f30u,{},slot)&0xffu);
        net.call(0x52e480u,{st,idx,net.u32(L(0))});
        net.p32(L(0x30),a(2));
        net.call(0x523cd0u,{3u},st);net.call(0x5236e0u,{L(0x30),8u},st);
        net.call(0x5239f0u,{a(3)},st);
        net.p32(L(4),0);net.call(0x5236e0u,{L(4),0x20u},st);
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c790u,{a(1),net.u32(st+8u),net.u32(st+0x10u),1u,0,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        const bool ok=(net.vcall(net.u32(ecx+0x7cu),8u,{rec,1u})&0xffu)!=0;
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        net.call(0x523520u,{},st);
        if(ok){net.call(0x525f20u,{(net.call(0x525f30u,{},slot)+1u)&0xffu},slot);
            net.call(0x4f1ce0u,{1u},slot);net.p32(out,slot);}
        eax=0;return true;}
    case 0x575200u:{N::Frame L(net,0x30);const std::uint32_t x=a(0),b=a(1);   // bignum a1 = a0 squared (schoolbook: each square plus the doubled cross products, 64-bit columns, 28-bit words, carry chains) in a temporary, trimmed and swapped in; 0 or the error (cdecl)
        const std::int32_t pa=net.i32(x);
        const std::uint32_t t=L(0x18);
        eax=net.call(0x574c10u,{t,std::uint32_t(pa*2+1)});if(eax)return true;
        net.p32(t,std::uint32_t(pa*2+1));
        for(std::int32_t ix=0;ix<pa;++ix){
            const std::uint32_t dp=net.u32(t+0xcu)+std::uint32_t(ix)*8u,xi=net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint64_t r=std::uint64_t(xi)*xi+net.u32(dp);
            net.p32(dp,std::uint32_t(r)&0xfffffffu);std::uint32_t u=std::uint32_t(r>>28);
            const std::uint32_t tx=net.u32(net.u32(x+0xcu)+std::uint32_t(ix)*4u);
            std::uint32_t pt=dp+4u;
            for(std::int32_t iy=ix+1;iy<pa;++iy,pt+=4u){
                r=(std::uint64_t(net.u32(net.u32(x+0xcu)+std::uint32_t(iy)*4u))*tx)*2u+net.u32(pt)+u;
                net.p32(pt,std::uint32_t(r)&0xfffffffu);u=std::uint32_t(r>>28);}
            while(u){r=std::uint64_t(net.u32(pt))+u;net.p32(pt,std::uint32_t(r)&0xfffffffu);u=std::uint32_t(r>>28);pt+=4u;}}
        std::int32_t n=pa*2+1;
        {std::uint32_t p=net.u32(t+0xcu)+std::uint32_t(n)*4u-4u;while(n>0&&!net.u32(p)){--n;p-=4u;}}
        const std::uint32_t sign=n?net.u32(t+8u):0u;
        const std::uint32_t o0=net.u32(b),o1=net.u32(b+4u),o2=net.u32(b+8u),o3=net.u32(b+0xcu);
        net.p32(b,std::uint32_t(n));net.p32(b+4u,net.u32(t+4u));net.p32(b+8u,sign);net.p32(b+0xcu,net.u32(t+0xcu));
        net.p32(t,o0);net.p32(t+4u,o1);net.p32(t+8u,o2);net.p32(t+0xcu,o3);
        net.call(0x574790u,{t});eax=0;return true;}
    case 0x57c520u:{N::Frame L(net,0x30);const std::uint32_t n=a(0),b=a(1),res=a(2);   // one Miller-Rabin round of a0 with the base a1 (> 1): n - 1 = r * 2^s (5748E0 / 578050), y = b^r mod n (57C330), squared (57A650) up to s - 1 times looking for n - 1; *a2 = 1 for probably prime; -3 for a bad base; 0 or the error (cdecl)
        net.p32(res,0);
        if(net.u32(b+8u)==1u||(net.i32(b)<=1&&net.u32(net.u32(b+0xcu))<=1u)){eax=0xfffffffdu;return true;}
        const std::uint32_t n1=L(0x10),r=L(0x20),y=L(0);
        eax=net.call(0x574b00u,{n1});if(eax)return true;
        eax=net.call(0x575dc0u,{n,n1});if(eax)return true;
        std::uint32_t e=net.call(0x576b00u,{n1,1u,n1});
        if(!e){e=net.call(0x574b00u,{r});if(!e)e=net.call(0x575dc0u,{n1,r});}
        if(!e){
            const std::int32_t s=std::int32_t(net.call(0x5748e0u,{r}));
            e=net.call(0x578050u,{r,std::uint32_t(s),r,0});
            if(!e)e=net.call(0x574b00u,{y});
            if(!e){
                e=net.call(0x57c330u,{b,r,n,y});
                if(!e){
                    bool prime=!net.call(0x574840u,{y,1u})||!net.call(0x575d80u,{y,n1});
                    if(!prime){
                        bool composite=false;
                        for(std::int32_t j=1;j<=s-1;++j){
                            if(!net.call(0x575d80u,{y,n1}))break;
                            if((e=net.call(0x57a650u,{y,n,y}))){composite=true;break;}
                            if(!net.call(0x574840u,{y,1u})){composite=true;break;}}
                        if(!composite&&!net.call(0x575d80u,{y,n1}))prime=true;}
                    if(prime&&!e)net.p32(res,1u);}
                net.call(0x574790u,{y});}
            net.call(0x574790u,{r});}
        net.call(0x574790u,{n1});
        eax=e;return true;}
    case 0x57fe90u:{std::uint32_t pt=a(0),ct=a(1),len=a(2);const std::uint32_t ctr=a(3);   // CTR-mode encryption of a2 bytes a0 -> a1 with the state a3 (cipher [a3], block +4, used pad +8, counter mode +C: 0 little-endian, else big-endian; counter +10, pad +90, key +110): whole blocks through the table's CTR hook 85F110 when the pad is spent (the pointers are not advanced past them), the rest by xor with fresh pads (block encrypt 85F0EC); 0, an error or 0x10 (cdecl)
        if(!pt)net.call(0x536d60u,{0x735698u,0x73567cu,0x28u});
        if(!ct)net.call(0x536d60u,{0x7356c0u,0x7356a4u,0x29u});
        if(!ctr)net.call(0x536d60u,{0x7356e8u,0x7356ccu,0x2au});
        eax=net.call(0x57f1f0u,{net.u32(ctr)});if(eax)return true;
        const std::int32_t bl=net.i32(ctr+4u),pad=net.i32(ctr+8u);
        if(bl<0||bl>0x80||pad<0||pad>0x80||(bl&3)){eax=0x10u;return true;}
        if(pad==bl)if(const std::uint32_t hook=net.u32(net.u32(ctr)*0x4cu+0x85f110u))if(len>=std::uint32_t(bl)){
            if(!bl)throw std::runtime_error("network: 57FE90 divides by zero (the x86 #DE)");
            net.call(hook,{pt,ct,len/std::uint32_t(bl),ctr+0x10u,net.u32(ctr+0xcu),ctr+0x110u});
            len%=net.u32(ctr+4u);}
        while(len){
            if(net.u32(ctr+8u)==net.u32(ctr+4u)){
                const std::int32_t n=net.i32(ctr+4u);
                if(!net.u32(ctr+0xcu)){for(std::int32_t x=0;x<n||x==0;){if(n<=0)break;const std::uint8_t v=std::uint8_t(net.u8(ctr+0x10u+std::uint32_t(x))+1u);net.p8(ctr+0x10u+std::uint32_t(x),v);if(v)break;++x;if(x>=net.i32(ctr+4u))break;}}
                else for(std::int32_t x=n-1;x>=0;--x){const std::uint8_t v=std::uint8_t(net.u8(ctr+0x10u+std::uint32_t(x))+1u);net.p8(ctr+0x10u+std::uint32_t(x),v);if(v)break;}
                net.call(net.u32(net.u32(ctr)*0x4cu+0x85f0ecu),{ctr+0x10u,ctr+0x90u,ctr+0x110u});
                net.p32(ctr+8u,0);}
            else if(net.u32(ctr+8u)){net.p8(ct,net.u8(ctr+0x90u+net.u32(ctr+8u))^net.u8(pt));++ct;++pt;net.p32(ctr+8u,net.u32(ctr+8u)+1u);--len;continue;}
            if(len>=net.u32(ctr+4u)){
                for(std::int32_t k=0;k<net.i32(ctr+4u);k+=4)net.p32(ct+std::uint32_t(k),net.u32(pt+std::uint32_t(k))^net.u32(ctr+0x90u+std::uint32_t(k)));
                const std::uint32_t n=net.u32(ctr+4u);pt+=n;ct+=n;len-=n;net.p32(ctr+8u,n);}
            else{net.p8(ct,net.u8(ctr+0x90u+net.u32(ctr+8u))^net.u8(pt));++ct;++pt;net.p32(ctr+8u,net.u32(ctr+8u)+1u);--len;}}
        eax=0;return true;}
    case 0x573ca0u:{N::Frame L(net,0x10);const std::uint32_t st=a(0),h=a(1),key=a(2),kl=a(3);   // HMAC start: the state a0 for the hash a1 (descriptor 85DF00 + a1 * 0x64: +0 digest size, +4 block size, +4C init, +50 process) keyed by a2 / a3 bytes (hashed first when longer than a block, 536040; zero padded, 57CEF0) kept at +228; the key ^ 0x36 block processed; 0, 3 (no key), 0xD (no memory) or the error (cdecl)
        if(!st)net.call(0x536d60u,{0x73502cu,0x735010u,0x2cu});
        if(!key)net.call(0x536d60u,{0x735058u,0x73503cu,0x2du});
        eax=net.call(0x536d30u,{h});if(eax)return true;
        const std::uint32_t d=h*0x64u+0x85df00u;
        net.p32(st+0x110u,h);
        const std::uint32_t hs=net.u32(d);
        if(!kl){eax=3u;return true;}
        const std::uint32_t buf=net.call(0x5231d0u,{net.u32(d+4u)});
        if(!buf){eax=0xdu;return true;}
        const std::uint32_t k=net.call(0x5231d0u,{net.u32(d+4u)});net.p32(st+0x228u,k);
        if(!k){net.call(0x523200u,{buf});eax=0xdu;return true;}
        std::uint32_t e=0;
        if(kl>net.u32(d+4u)){net.p32(L(4),net.u32(d+4u));
            e=net.call(0x536040u,{h,key,kl,k,L(4)});
            if(!e&&hs<net.u32(d+4u))net.call(0x57cef0u,{net.u32(st+0x228u)+hs,net.u32(d+4u)-hs});}
        else{net.movs(k,key,kl);if(kl<net.u32(d+4u))net.call(0x57cef0u,{net.u32(st+0x228u)+kl,net.u32(d+4u)-kl});}
        if(!e){for(std::uint32_t i=0;i<net.u32(d+4u);++i)net.p8(buf+i,net.u8(net.u32(st+0x228u)+i)^0x36u);
            e=net.call(net.u32(d+0x4cu),{st});
            if(!e)e=net.call(net.u32(d+0x50u),{st,buf,net.u32(d+4u)});}
        if(e)net.call(0x523200u,{net.u32(st+0x228u)});
        net.call(0x523200u,{buf});
        eax=e;return true;}
    case 0x57cb80u:{const std::uint32_t x=a(0),t=a(1),cb=a(4),dat=a(5);const std::int32_t size=std::int32_t(a(2));std::uint32_t flags=a(3);   // a random prime of a2 bits into a0 (a1 test rounds): random bytes from the callback a4(buffer, count, a5) masked per the flags (1: 3 mod 4, 2: safe prime (p-1)/2 also prime, then 2p+1, 8: top bit set), tested by 57CA70; -2 (no memory), -3 (bad sizes or a short callback); 0 or the error (cdecl)
        if(size<=1||std::int32_t(t)<=0){eax=0xfffffffdu;return true;}
        if(flags&2u)flags|=1u;
        const std::uint32_t bits=std::uint32_t(size)&7u,bsize=std::uint32_t(size>>3)+(bits?1u:0u);
        const std::uint32_t tmp=net.call(0x580253u,{bsize});
        if(!tmp){eax=0xfffffffeu;return true;}
        const std::uint32_t mand=bits?(0xffu>>(8u-bits)):0xffu,off=bits==1u?1u:0u;
        const std::uint32_t mmsb=(flags&8u)?(0x80u>>((1u-std::uint32_t(size))&7u))&0xffu:0u,mlsb=(flags&1u)?3u:1u;
        N::Frame L(net,0x10);
        std::uint32_t e=0;
        for(;;){
            if(net.call(cb,{tmp,bsize,dat})!=bsize){net.call(0x580bc2u,{tmp});eax=0xfffffffdu;return true;}
            net.p8(tmp,(net.u8(tmp)&mand)|((1u<<((std::uint32_t(size)-1u)&7u))&0xffu));
            net.p8(tmp+off,net.u8(tmp+off)|mmsb);
            net.p8(tmp+bsize-1u,net.u8(tmp+bsize-1u)|mlsb);
            if((e=net.call(0x576730u,{x,tmp,bsize})))break;
            if((e=net.call(0x57ca70u,{x,t,L(0)})))break;
            if(!net.u32(L(0)))continue;
            if(flags&2u){
                if((e=net.call(0x576b00u,{x,1u,x})))break;
                if((e=net.call(0x575e30u,{x,x})))break;
                if((e=net.call(0x57ca70u,{x,t,L(0)})))break;
                if(!net.u32(L(0)))continue;
                if((e=net.call(0x574d60u,{x,x})))break;
                e=net.call(0x575c50u,{x,1u,x});}
            break;}
        net.call(0x580bc2u,{tmp});eax=e;return true;}
    case 0x56e960u:{N::Frame L(net,0x90);const std::uint32_t peer=a(0),map=ecx+0x74u;   // a peer's answer: its +74 map entry (by 48F4E0's key, 56DD20) copied (56DEA0 / 56DB00) and, when its address (+20) is a1 (524F00), erased (56E2F0) and reported to the entry's listener (+1C, slot 0) as a 56DF10 record {its reference, the address, the seconds since sent (56EE50), 56EE70, 5644A0, !5344E0}; a wrong address logged (line 0x138), no entry logged (line 0x13D); AL = 1; ret 8
        net.p32(L(8),net.call(0x48f4e0u,{},peer));
        if(!net.call(0x56dd20u,{L(8)},map)){
            OR2_BD_ASSERT(0x60caa8u,0x60cef0u,0x13du,0x5ea6b8u,0x60ca60u,0x60cec8u)
            eax=1u;return true;}
        const std::uint32_t e=L(0x40),rec=L(0xc);
        net.call(0x56dea0u,{},e);
        net.p32(L(8),net.call(0x48f4e0u,{},peer));
        if(const std::uint32_t p=net.call(0x56dd20u,{L(8)},map))net.call(0x56db00u,{p},e);
        if(net.call(0x524f00u,{a(1)},e+0x20u)&0xffu){
            net.call(0x56df10u,{},rec);
            net.p32(L(8),net.call(0x48f4e0u,{},peer));
            net.call(0x56e2f0u,{L(8)},map);
            net.p32(rec+4u,net.u32(e+0x20u));net.p32(rec+8u,net.u32(e+0x24u));
            net.p32(rec+0xcu,net.call(0x56ee50u,{},peer));
            if(const std::uint32_t o=net.u32(rec)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u))net.vcall(net.u32(rec),0,{1u});}
            const std::uint32_t r=net.u32(e);net.p32(rec,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.p32(rec+0x10u,net.call(0x56ee70u,{},peer));
            net.p32(rec+0x14u,net.call(0x5644a0u,{},peer));
            net.p8(rec+0x18u,(net.call(0x5344e0u,{},peer)&0xffu)?0u:1u);
            net.vcall(net.u32(e+0x1cu),0,{rec});
            net.call(0x56df60u,{},rec);}
        else OR2_BD_ASSERT(0x60caa8u,0x60cef0u,0x138u,0x5ea6b8u,0x60ca60u,0x60cf44u)
        net.call(0x567c70u,{},e);
        eax=1u;return true;}
    case 0x572a70u:{N::Frame L(net,0x80);const std::uint32_t in=ecx;   // DES key schedule packing ("cookey"): each of the 16 subkey pairs at ECX (raw 6-bit groups) becomes two words of interleaved 6-bit S-box keys, written to a0 (0x80 bytes) (cdecl, ECX = the raw schedule)
        for(std::uint32_t i=0;i<16u;++i){
            const std::uint32_t d=net.u32(in+i*8u),s=net.u32(in+i*8u+4u);
            net.p32(L(i*8u),(((d&0xfc0u)<<4|(d&0xfc0000u))<<6)|((((s>>4)&0xfc000u)|(s&0xfc0u))>>6));
            net.p32(L(i*8u+4u),(((d&0x3fu)<<4|(d&0x3f000u))<<12)|((s>>4)&0x3f00u)|(s&0x3fu));}
        net.movs(a(0),L(0),0x80u);
        eax=0;return true;}
    case 0x5627b0u:{N::Frame L(net,0x30);const std::uint32_t pk=a(0);   // a received packet (a reference) into the in-order window: beyond the +210 byte budget logged (line 0x42); its 16-bit sequence (+18, 566450) past the window (+8 + 0x7F) refused (AL = 0); not newer than +8 dropped; else kept in slot sequence % 128 (+C, 561790; a different packet there logged, line 0x31), +214 += its size (slot 0x10), +0 = the newest sequence; then drained (562520); a0 released: AL; ret 4
        do{if(!pk)OR2_BD_ASSERT(0x609900u,0x6099e0u,0x1eu,0x627e10u,0x6255d5u,0x609a34u)}while(net.u8(0x85dea4u));
        bool ok=true,drain=true;
        if(std::int32_t(net.vcall(pk,0x10u)+net.u32(ecx+0x214u))>net.i32(ecx+0x210u))
            OR2_BD_ASSERT(0x609900u,0x6099e0u,0x42u,0x5ea764u,0x609838u,0x6099acu)
        else{
            net.call(0x566450u,{ecx,net.u16(pk+0x18u),0x10u},L(0));
            const std::int32_t seq=net.i32(L(0));
            if(seq>std::int32_t(net.u32(ecx+8u)+0x80u-1u)){ok=false;drain=false;}
            else if(seq>net.i32(ecx+8u)){
                const std::uint32_t slot=ecx+0xcu+std::uint32_t(seq%128)*4u;
                const std::uint32_t r=net.u32(slot);
                if(r&&net.u16(r+0x18u)!=net.u16(pk+0x18u))
                    OR2_BD_ASSERT(0x609900u,0x6099e0u,0x31u,0x5ea554u,0x609838u,0x6099ccu)
                else{
                    net.p32(ecx+0x214u,net.u32(ecx+0x214u)+net.vcall(pk,0x10u));
                    net.p32(L(0x10),pk);net.call(0x561790u,{L(0x10)},slot);
                    if(seq>net.i32(ecx))net.p32(ecx,std::uint32_t(seq));}}}
        if(drain)net.call(0x562520u,{},ecx);
        net.p32(pk+4u,net.u32(pk+4u)-1u);if(!net.u32(pk+4u))net.vcall(pk,0,{1u});
        eax=ok?1u:0u;return true;}
    case 0x531ce0u:{N::Frame L(net,0x10);const std::uint32_t obj=a(0);   // a0 (a reference) added to the listeners unless already there (the +18 list, then the +24 hash set: buckets +34, +28 of them, 534440 hashes): a1 adds it at the end (+8 +50, 55AAB0), else at the front (55ABE0); a0 released; ret 8
        const auto drop=[&](std::uint32_t at){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});net.p32(at,0);}}};
        bool found=false;
        const std::uint32_t n=net.u32(ecx+0x20u);
        for(std::uint32_t i=0;i<n&&!found;++i){
            const std::uint32_t el=net.u32(net.call(0x531aa0u,{i},ecx+0x18u));
            const bool eq=net.u32(net.call(0x534500u,{L(0)},el))==obj;
            drop(L(0));if(eq)found=true;}
        std::uint32_t node=0;
        if(net.u32(ecx+0x24u)){const std::uint32_t cnt=net.u32(ecx+0x28u);std::uint32_t i=0;
            while(i<cnt&&!net.u32(net.u32(ecx+0x34u)+i*4u))++i;
            node=net.u32(net.u32(ecx+0x34u)+i*4u);}
        while(node&&!found){
            const std::uint32_t v=net.u32(node);if(v)net.p32(v+4u,net.u32(v+4u)+1u);
            if(const std::uint32_t nx=net.u32(node+0xcu))node=nx;
            else{const std::uint32_t h=net.call(0x534440u,{node+4u},ecx+0x38u),cnt=net.u32(ecx+0x28u);
                node=0;
                for(std::uint32_t i=(h&(cnt-1u))+1u;i<cnt;++i)if(const std::uint32_t b=net.u32(net.u32(ecx+0x34u)+i*4u)){node=b;break;}}
            const bool eq=net.u32(net.call(0x534520u,{L(0)},v))==obj;
            drop(L(0));if(eq)found=true;
            if(v){net.p32(v+4u,net.u32(v+4u)-1u);if(!net.u32(v+4u))net.vcall(v,0,{1u});}}
        if(!found){if(a(1)&0xffu)net.call(0x55aab0u,{ecx+8u},obj);else net.call(0x55abe0u,{ecx+8u},obj);}
        if(obj){net.p32(obj+4u,net.u32(obj+4u)-1u);if(!net.u32(obj+4u))eax=net.vcall(obj,0,{1u});}
        return true;}
    case 0x5754d0u:{const std::uint32_t x=a(0),m=a(1),rho=a(2);   // bignum Montgomery reduction (28-bit digits) of a0 by the modulus a1 with -1/m mod 2^28 = a2, in a 64-bit column array; a0 >= a1 then subtracted (5753E0): 0 or the error (cdecl)
        const std::int32_t xused=net.i32(x),n=net.i32(m);
        if(net.i32(x+4u)<n+1){eax=net.call(0x574a80u,{x,std::uint32_t(n+1)});if(eax)return true;}
        const std::int32_t lim=2*n+1;
        std::vector<std::uint64_t> w(std::size_t((xused>lim?xused:lim)>0?(xused>lim?xused:lim):0)+1u,0);
        {const std::uint32_t dp=net.u32(x+0xcu);for(std::int32_t i=0;i<xused;++i)w[std::size_t(i)]=net.u32(dp+4u*std::uint32_t(i));}
        std::int32_t start=0;
        if(n>0){const std::uint32_t mdp=net.u32(m+0xcu);
            for(std::int32_t ix=0;ix<n;++ix){
                const std::uint32_t mu=(std::uint32_t(w[std::size_t(ix)])*rho)&0xfffffffu;
                for(std::int32_t j=0;j<n;++j)w[std::size_t(ix+j)]+=std::uint64_t(net.u32(mdp+4u*std::uint32_t(j)))*mu;
                w[std::size_t(ix+1)]+=w[std::size_t(ix)]>>28;}
            start=n;}
        for(std::int32_t k=start;k<lim;++k)w[std::size_t(k+1)]+=w[std::size_t(k)]>>28;
        const std::uint32_t dp=net.u32(x+0xcu);
        std::int32_t k=0;
        if(n+1>0)do{net.p32(dp+4u*std::uint32_t(k),std::uint32_t(w[std::size_t(n+k)])&0xfffffffu);++k;}while(k<net.i32(m)+1);
        for(;k<xused;++k)net.p32(dp+4u*std::uint32_t(k),0);
        std::int32_t used=net.i32(m)+1;net.p32(x,std::uint32_t(used));
        while(used>0&&!net.u32(dp+4u*std::uint32_t(used-1))){--used;net.p32(x,std::uint32_t(used));}
        if(!used)net.p32(x+8u,0);
        eax=net.call(0x574870u,{x,m})!=0xffffffffu?net.call(0x5753e0u,{x,m,x}):0u;
        return true;}
    case 0x55e980u:{N::Frame L(net,0x10);   // a session's round trip sample: the +64 channel measures the peer *a0 (561E10, its reference by value) into a float; when positive the smoothed round trip (+12C) and deviation (+130) update (first sample: rtt, rtt * [628064]; else dev = dev * [6282A0] + |rtt - s| * [628088], s = s * [608A88] + sample * [6280E0]), the window (+10, 55E3C0) gets +12C and the channel's resend time (440E00) 2 * dev + rtt (0 deviation counts as 100) clamped to [0.02 when below [6280EC], at most 2.0 past [6280B0]]; no +64 logged (line 0x34E): AL = the measure went; ret 4
        using driving::X87;
        const std::uint32_t peer=net.u32(a(0));
        if(peer){net.p32(peer+4u,net.u32(peer+4u)+1u);net.p32(peer+4u,net.u32(peer+4u)-1u);if(!net.u32(peer+4u))net.vcall(peer,0,{1u});}
        if(peer)net.p32(peer+4u,net.u32(peer+4u)+1u);
        bool got=false;
        if(!net.u32(ecx+0x64u))OR2_BD_ASSERT(0x6087e8u,0x608a20u,0x34eu,0x5ea6b8u,0x607f64u,0x608a74u)
        else{
            if(peer)net.p32(peer+4u,net.u32(peer+4u)+1u);
            got=(net.call(0x561e10u,{peer,L(0)},net.u32(ecx+0x64u))&0xffu)!=0;
            const float z=net.f32(0x619a34u),f=net.f32(L(0));
            if(got&&f>z){
                if(net.f32(ecx+0x12cu)==z&&net.f32(ecx+0x130u)==z){
                    net.p32(ecx+0x12cu,net.u32(L(0)));
                    net.pf(ecx+0x130u,driving::x87_float(X87(f)*X87(net.f32(0x628064u))));}
                else{
                    const X87 d=driving::x87_abs(X87(net.f32(ecx+0x12cu))-X87(f));
                    net.pf(ecx+0x130u,driving::x87_float(X87(net.f32(ecx+0x130u))*X87(net.f32(0x6282a0u))+d*X87(net.f32(0x628088u))));
                    net.pf(ecx+0x12cu,driving::x87_float(X87(net.f32(ecx+0x12cu))*X87(net.f32(0x608a88u))+X87(f)*X87(net.f32(0x6280e0u))));}
                net.call(0x55e3c0u,{net.u32(ecx+0x12cu)},ecx+0x10u);
                if(net.f32(ecx+0x130u)==z)net.p32(ecx+0x130u,0x42c80000u);
                const X87 dev(net.f32(ecx+0x130u));
                const X87 v=(dev+dev)+X87(net.f32(ecx+0x12cu));
                float t=driving::x87_float(v);std::uint32_t arg;
                if(v<X87(net.f32(0x6280ecu)))arg=0x3ca3d70au;
                else{if(t>net.f32(0x6280b0u))t=2.0f;std::memcpy(&arg,&t,4);}
                net.call(0x440e00u,{arg},net.u32(ecx+0x64u));}}
        if(peer){net.p32(peer+4u,net.u32(peer+4u)-1u);if(!net.u32(peer+4u))net.vcall(peer,0,{1u});}
        eax=got?1u:0u;return true;}
    case 0x52c8a0u:{N::Frame L(net,0xc0);const std::uint32_t out=a(0);   // a keyed task record (type 2, 55C690) for the id a1: stamped with 5653E0's value (565230), the 64-bit text a2 (52DCF0, 52DF70 -> 8 bytes), and the 0x20-byte key text a4 (with the constant 5EBC88, 52E010) enciphering the 0x20-byte text a3 (52DBF0, 5652E0): the 64-bit block and the 0x100-bit result written; *a0 = it (a reference); a0; ret 0x14
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{2u,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(8)},rec);
        const std::uint32_t v=net.call(0x5653e0u,{});
        net.call(0x565230u,{v,L(0x44)});
        net.call(0x523cd0u,{8u},net.u32(L(8)));net.p32(L(0xc),v);net.call(0x5236e0u,{L(0xc),0x20u},net.u32(L(8)));
        net.call(0x523cd0u,{8u},net.u32(L(8)));net.p32(L(0xc),a(1));net.call(0x5236e0u,{L(0xc),0x20u},net.u32(L(8)));
        const std::uint32_t lo=net.call(0x52dcf0u,{a(2)}),hi=net.edx();
        net.p32(L(0x14),lo);net.p32(L(0x18),hi);
        net.call(0x52df70u,{L(0x20),8u},L(0x14));
        net.p32(L(0x28),net.u32(0x5ebc88u));
        net.call(0x52dbf0u,{a(4),L(0x2c)});
        net.call(0x52e010u,{L(0x74),0x20u},L(0x28));
        net.call(0x52dbf0u,{a(3),L(0x5c)});
        net.call(0x5652e0u,{L(0x5c),L(0x44),L(0x74),L(0x94),0x20u});
        net.call(0x5236e0u,{L(0x20),0x40u},net.u32(L(8)));
        net.call(0x5236e0u,{L(0x94),0x100u},net.u32(L(8)));
        net.p32(out,rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        if(const std::uint32_t s=net.u32(L(8))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(8)),0,{1u});net.p32(L(8),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        eax=out;return true;}
    case 0x526fe0u:{N::Frame L(net,0x30);const std::uint32_t r=a(0);   // the pending login (+30) answered to the connection a0 (a reference): a type 7 task record (55C690) holding its two 32-bit ids (+8 / +C) and 0x400 bits from +10, sent (a0 slot 8(record, 0)); a0 given the +90 key (55ADE0); +30 released; +4 = a new 52E520 session on a0 (0x80 bytes), also given to the +C listener (+4); logged (line 0x16C); a0 released; ret 4
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{7u,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(0x10)},rec);
        for(const std::uint32_t f:{8u,0xcu}){const std::uint32_t v=net.u32(net.u32(ecx+0x30u)+f),s=net.u32(L(0x10));
            net.call(0x523cd0u,{8u},s);net.p32(L(0x14),v);net.call(0x5236e0u,{L(0x14),0x20u},s);}
        net.call(0x5236e0u,{net.u32(ecx+0x30u)+0x10u,0x400u},net.u32(L(0x10)));
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.vcall(r,8u,{rec,0});
        const std::uint32_t key=net.u32(ecx+0x30u)+0x90u;
        net.p32(r+4u,net.u32(r+4u)+1u);net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});
        net.call(0x55ade0u,{key},r);
        if(const std::uint32_t o=net.u32(ecx+0x30u)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x30u))net.vcall(net.u32(ecx+0x30u),0,{1u});}
        net.p32(ecx+0x30u,0);
        std::uint32_t s=net.call(0x5231d0u,{0x80u});
        if(s){net.p32(r+4u,net.u32(r+4u)+1u);s=net.call(0x52e520u,{r},s);}
        net.p32(ecx+4u,s);
        if(const std::uint32_t l=net.u32(ecx+0xcu))net.p32(l+4u,s);
        OR2_BD_ASSERT(0x5eb244u,0x5eb4c0u,0x16cu,0x5ea764u,0x5eb2acu,0x5eb518u)
        if(const std::uint32_t t=net.u32(L(0x10))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(0x10)),0,{1u});net.p32(L(0x10),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        {const std::uint32_t left=net.u32(r+4u)-1u;net.p32(r+4u,left);eax=left;if(!left)eax=net.vcall(r,0,{1u});}   // EAX: a0's count left, or its destructor's
        return true;}
    case 0x56ce70u:{N::Frame L(net,0x100);   // a connecting channel's packet a1 / a2 (a 56F9F0 reader, 56FA70): of the expected kind (56F5D0 = +5E; else logged, line 0x267), its sender (55DC10's 567060 by +2C, 566E60) and payload (0x8C bytes, 5656E0) read; in state 2 the answer accepted (56B8D0) moves to state 3 (the +40 timer, +70 released by slot 8(1) and cleared, logged line 0x25D); -2; ret 0xC
        const std::uint32_t rd=L(0x5c);
        net.call(0x56f9f0u,{},rd);
        if(!(net.call(0x56fa70u,{a(1),a(2),0,L(0x14)},rd)&0xffu)){eax=0xfffffffeu;return true;}
        if(std::uint16_t(net.call(0x56f5d0u,{},rd))!=net.u16(ecx+0x5eu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60c758u,0x267u,0x5ea6b8u,0x60bbd4u,0x60c724u)
            eax=0xfffffffeu;return true;}
        net.p32(L(0xc),0);net.call(0x5240c0u,{},L(0x54));net.call(0x5656b0u,{},L(0x28));net.p32(L(8),0);
        if((net.call(0x567060u,{ecx+0x2cu,L(0xc)},net.call(0x55dc10u,{}))&0xffu)
         &&(net.call(0x566e60u,{L(0xc),L(8),L(0x54)},net.call(0x55dc10u,{}))&0xffu)
         &&(net.call(0x5656e0u,{rd+0xcu,0x8cu},L(0x28))&0xffu)
         &&net.u32(ecx+0x38u)==2u
         &&(net.call(0x56b8d0u,{L(0x28),L(0x54)},ecx)&0xffu)){
            net.call(0x565af0u,{},ecx+0x40u);
            net.p32(ecx+0x38u,3u);
            if(const std::uint32_t t=net.u32(ecx+0x70u))net.vcall(t,8u,{1u});
            net.p32(ecx+0x70u,0);
            OR2_BD_ASSERT(0x60bb6cu,0x60c758u,0x25du,0x5ea764u,0x60bbd4u,0x60c7b4u)}
        if(const std::uint32_t t=net.u32(L(8))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(8)),0,{1u});net.p32(L(8),0);}}
        net.call(0x5656c0u,{},L(0x28));
        if(const std::uint32_t t=net.u32(L(0xc))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(net.u32(L(0xc)),0,{1u});}
        eax=0xfffffffeu;return true;}
    case 0x55f8e0u:{N::Frame L(net,0x30);const std::uint32_t r=a(0);   // a session's join request (a0, a reference, kept in +128) sent at most 5 times (+F8): its 563960 key read, the +E8 timer started, a new 563EF0(key) record (a reference) queued as {record, 0} at the +94 list's end (55F070), logged with +C4 / +C8 (line 0x550): AL = under the limit; a0 released; ret 4
        if(const std::uint32_t o=net.u32(ecx+0x128u)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x128u))net.vcall(net.u32(ecx+0x128u),0,{1u});}
        net.p32(ecx+0x128u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        const std::uint32_t n=net.u8(ecx+0xf8u);net.p8(ecx+0xf8u,n+1u);
        const bool ok=n<5u;
        if(ok){net.p32(L(0x10),0);
            if(net.call(0x563960u,{L(0x10)},r)&0xffu){
                net.call(0x565af0u,{},ecx+0xe8u);
                std::uint32_t rec=net.call(0x5231d0u,{0x1cu});
                if(rec){const std::uint32_t k=net.u32(L(0x10));if(k)net.p32(k+4u,net.u32(k+4u)+1u);rec=net.call(0x563ef0u,{k},rec);}
                const auto rel=[&]{if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}};
                if(rec)net.p32(rec+4u,net.u32(rec+4u)+2u);
                net.p32(L(0x14),rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);net.p8(L(0x18),0);
                rel();
                net.call(0x55f070u,{net.u32(ecx+0x98u),L(0x14)},ecx+0x94u);
                rel();
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608f40u,0x550u,0x5ea764u},M(0)),0x607f64u,0x608fa0u,net.u32(ecx+0xc4u),net.u32(ecx+0xc8u)});}
                rel();}
            if(const std::uint32_t t=net.u32(L(0x10))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(0x10)),0,{1u});net.p32(L(0x10),0);}}}
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x56c1b0u:{N::Frame L(net,0x7c0);const std::uint32_t pk=a(0);   // a channel's packet a0 sent with the header for its state (+38 0..3: the a1 reader's sequence (56F920) and +5E / +60, state 3 also 5242D0's 525A30 id): a 570590 writer (0x85EBAC's 5665F0 key, 570320) encodes up to 0x530 bytes (570600; failure logged, line 0x31A), sent through +8 (slot 0x10; short logged, line 0x31E), logged (line 0x321); ret 8
        const std::uint32_t seq=net.call(0x56f920u,{},a(1));
        std::uint32_t lo=0,hi=0;
        switch(net.u32(ecx+0x38u)){
        case 0:net.p16(ecx+0x60u,seq);net.p16(L(0x10),net.u16(ecx+0x5eu));break;
        case 1:net.p16(L(0x10),net.u16(ecx+0x5eu));break;
        case 2:lo=net.u16(ecx+0x60u);hi=net.u16(ecx+0x5eu);net.p16(L(0x10),net.u16(ecx+0x5eu));break;
        case 3:net.p32(L(0x10),net.call(0x525a30u,{},net.call(0x5242d0u,{})));lo=net.u16(ecx+0x60u);hi=net.u16(ecx+0x5eu);break;
        default:return true;}
        const std::uint32_t id=net.u32(L(0x10)),w=L(0x28),key=L(0x50),buf=L(0x288);
        const std::uint32_t k=net.call(0x534b00u,{pk});
        net.call(0x570590u,{seq,id,id,seq,hi,lo,k,pk},w);
        net.call(0x5665f0u,{net.call(0x56bc50u,{},0x85ebacu),0x10u},key);
        net.call(0x570320u,{key},w);
        do{if(!(net.call(0x570600u,{buf,0x530u,0,L(0x14)},w)&0xffu))OR2_BD_ASSERT(0x60bb6cu,0x60c3e8u,0x31au,0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
        if(net.vcall(net.u32(ecx+8u),0x10u,{pk,buf,net.u32(L(0x14))})!=net.u32(L(0x14)))
            OR2_BD_ASSERT(0x60bb6cu,0x60c3e8u,0x31eu,0x5ea6b8u,0x60bbd4u,0x60c3ccu)
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c3e8u,0x321u,0x5ea764u},M(0)),0x60bbd4u,0x60c390u,net.u16(ecx+0x5eu),lo&0xffffu,net.u16(ecx+0x60u)});}
        net.call(0x5664f0u,{},key);
        eax=net.call(0x5705f0u,{},w);return true;}
    case 0x57a3f0u:{N::Frame L(net,0x30);const std::uint32_t x=a(0),k=a(1),out=a(2);   // bignum k-th root (a1) of a0 into a2 by Newton steps from 2 (t2 = t1 - (t1^k - a) / (k * t1^(k-1)) until stable), then lowered while t1^k > a0; even roots of a negative -3; the sign kept: 0 or the error (cdecl)
        if(!(k&1u)&&net.u32(x+8u)==1u){eax=0xfffffffdu;return true;}
        const std::uint32_t t1=L(0x10),t2=L(0),t3=L(0x20);
        if((eax=net.call(0x574b00u,{t1})))return true;
        std::uint32_t e=net.call(0x574b00u,{t2});
        if(!e){e=net.call(0x574b00u,{t3});
            if(!e){const std::uint32_t neg=net.u32(x+8u);net.p32(x+8u,0);
                net.call(0x576950u,{t2,2u});
                for(;;){
                    if((e=net.call(0x575dc0u,{t2,t1})))break;
                    if((e=net.call(0x579d70u,{t1,k-1u,t3})))break;
                    if((e=net.call(0x578e20u,{t3,t1,t2})))break;
                    if((e=net.call(0x576a90u,{t2,x,t2})))break;
                    if((e=net.call(0x574e00u,{t3,k,t3})))break;
                    if((e=net.call(0x579880u,{t2,t3,t3,0})))break;
                    if((e=net.call(0x576a90u,{t1,t3,t2})))break;
                    const std::uint32_t s=net.u32(t1+8u);
                    if(s!=net.u32(t2+8u))continue;
                    if((s==1u?net.call(0x574870u,{t2,t1}):net.call(0x574870u,{t1,t2}))!=0)continue;
                    if((e=net.call(0x579d70u,{t1,k,t2})))break;
                    while(net.call(0x575d80u,{t2,x})==1u){
                        if((e=net.call(0x576b00u,{t1,1u,t1})))break;
                        if((e=net.call(0x579d70u,{t1,k,t2})))break;}
                    if(e)break;
                    net.p32(x+8u,neg);net.call(0x5749f0u,{t1,out});net.p32(out+8u,neg);
                    break;}
                net.call(0x574790u,{t3});}
            net.call(0x574790u,{t2});}
        net.call(0x574790u,{t1});
        eax=e;return true;}
    case 0x578360u:{N::Frame L(net,0x20);const std::uint32_t x=a(0),y=a(1),out=a(2);   // bignum binary gcd of a0 and a1 into a2 (common power of two kept aside, 5748E0 / 578050 / 576320; the odd parts reduced by subtraction): 0 or the error (cdecl)
        if(!net.u32(x)||!net.u32(y)){
            const std::uint32_t src=net.u32(x)?x:y;
            if(!net.u32(src)){net.call(0x575070u,{out});eax=0;return true;}
            if(src!=out&&(eax=net.call(0x575dc0u,{src,out})))return true;
            net.p32(out+8u,0);eax=0;return true;}
        const std::uint32_t u=L(0x10),v=L(0);
        if((eax=net.call(0x574b00u,{u})))return true;
        if((eax=net.call(0x575dc0u,{x,u})))return true;
        std::uint32_t e=net.call(0x574b00u,{v});
        if(!e)e=net.call(0x575dc0u,{y,v});
        if(!e){
            net.p32(v+8u,0);net.p32(u+8u,0);
            const std::int32_t ku=std::int32_t(net.call(0x5748e0u,{u})),kv=std::int32_t(net.call(0x5748e0u,{v}));
            const std::int32_t kk=ku<kv?ku:kv;
            const auto shr=[&](std::uint32_t b,std::uint32_t n){return net.call(0x578050u,{b,n,b,0});};
            [&]{
                if(kk>0){if((e=shr(u,std::uint32_t(kk))))return;if((e=shr(v,std::uint32_t(kk))))return;}
                if(ku!=kk&&(e=shr(u,std::uint32_t(ku-kk))))return;
                if(kv!=kk&&(e=shr(v,std::uint32_t(kv-kk))))return;
                while(net.u32(v)){
                    if(net.call(0x574870u,{u,v})==1u)net.call(0x5749f0u,{u,v});
                    if((e=net.call(0x5753e0u,{v,u,v})))return;
                    if((e=shr(v,net.call(0x5748e0u,{v}))))return;}
                if(!(e=net.call(0x576320u,{u,std::uint32_t(kk),out})))net.p32(out+8u,0);}();
            net.call(0x574790u,{u});}
        net.call(0x574790u,{v});
        eax=e;return true;}
    case 0x56b8d0u:{N::Frame L(net,0xe0);   // a connection's handshake answer: the peer a0's 0x92-byte block (+10, 565750; failing logged, line 0x3B5) ends with the a1 key's 16 bytes (+C, 5241F0; failing logged, line 0x3BD), hashed (525C30 / 525BA0) into the 24-byte +14 (failing logged, line 0x3C9) and its first 4 bytes logged in hex (line 0x3CF): AL = it went; ret 8
        const std::uint32_t blk=L(0x3c);
        if(!(net.call(0x565750u,{a(0),blk},net.u32(ecx+0x10u))&0xffu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60bf80u,0x3b5u,0x5ea6b8u,0x60bbd4u,0x60bffcu)
            eax=0;return true;}
        net.call(0x524120u,{},L(0x1c));
        if(!(net.call(0x5241f0u,{a(1),L(0x1c)},net.u32(ecx+0xcu))&0xffu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60bf80u,0x3bdu,0x5ea6b8u,0x60bbd4u,0x60bfe4u)
            eax=0;return true;}
        net.movs(blk+0x82u,L(0x1c),0x10u);
        const std::uint32_t h=L(4);
        net.p32(L(8),0x18u);net.call(0x525c30u,{},h);
        const bool ok=(net.call(0x525ba0u,{blk,0x92u,ecx+0x14u,L(8)},h)&0xffu)!=0;
        if(!ok)OR2_BD_ASSERT(0x60bb6cu,0x60bf80u,0x3c9u,0x5ea6b8u,0x60bbd4u,0x60bf68u)
        else{const auto hx=[&](std::uint32_t n){return std::uint32_t(std::int32_t(net.i8(0x733258u+n)));};
            const std::uint32_t b0=net.u8(ecx+0x14u),b1=net.u8(ecx+0x15u),b2=net.u8(ecx+0x16u),b3=net.u8(ecx+0x17u);
            N::Frame M(net,0x10);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60bf80u,0x3cfu,0x5ea764u},M(0)),0x60bbd4u,0x60bf3cu,
                hx(b0>>4),hx(b0&15u),hx(b1>>4),hx(b1&15u),hx(b2>>4),hx(b2&15u),hx(b3>>4),hx(b3&15u)});}
        net.call(0x525b90u,{},h);
        eax=ok?1u:0u;return true;}
    case 0x5717f0u:{N::Frame L(net,0x40);const std::uint32_t in=a(0),inlen=a(1),out=a(2),outlen=a(3),key=a(4);   // a Diffie-Hellman encrypted packet opened with the private key a4: header (57CE60 kind 3), hash id (57CEB0), the sender's public key (5711F0), the shared secret (5713C0, at most 0x4B0 bytes) hashed (536040) into 0x80 key bytes, the payload XORed with them into a2 (*a3 in: room, out: length); 0, 7 (short), 6 (no room), 0xB (bad hash), 0xD (no memory), 0xF (not a private key) or the step's error (cdecl)
        if(!in)net.call(0x536d60u,{0x734238u,0x7341f0u,0xacu});
        if(!out)net.call(0x536d60u,{0x734290u,0x734248u,0xadu});
        if(!outlen)net.call(0x536d60u,{0x7342e8u,0x7342a0u,0xaeu});
        if(!key)net.call(0x536d60u,{0x734340u,0x7342f8u,0xafu});
        if(net.u32(key+4u)){eax=0xfu;return true;}
        const std::uint32_t buf=net.call(0x5231d0u,{0x4b0u}),sk=net.call(0x5231d0u,{0x80u});
        if(!buf){if(sk)net.call(0x523200u,{sk});eax=0xdu;return true;}
        if(!sk){net.call(0x523200u,{buf});eax=0xdu;return true;}
        std::uint32_t r=0;
        [&]{
            if(inlen<0xdu){r=7u;return;}
            if((r=net.call(0x57ce60u,{in,1u,3u})))return;
            std::uint32_t left=inlen-0xdu;
            const std::uint32_t h=net.call(0x57ceb0u,{net.u8(in+4u)});
            if(h==0xffffffffu){r=0xbu;return;}
            const std::uint32_t kl=net.u32(in+5u);
            if(left<kl){r=7u;return;}
            const std::uint32_t pub=L(0x10);
            if((r=net.call(0x5711f0u,{in+9u,kl,pub})))return;
            left-=kl;
            net.p32(L(4),0x4b0u);
            r=net.call(0x5713c0u,{key,pub,buf,L(4)});
            net.call(0x571060u,{pub});
            if(r)return;
            net.p32(L(8),0x80u);
            if((r=net.call(0x536040u,{h,buf,net.u32(L(4)),sk,L(8)})))return;
            const std::uint32_t at=kl+9u,n=net.u32(in+at);
            if(left<n){r=7u;return;}
            if(n>net.u32(outlen)){r=6u;return;}
            net.p32(outlen,n);
            for(std::uint32_t i=0;i<n;++i)net.p8(out+i,net.u8(sk+i)^net.u8(in+at+4u+i));
            r=0;}();
        net.call(0x523200u,{sk});net.call(0x523200u,{buf});
        eax=r;return true;}
    case 0x5278c0u:{N::Frame L(net,0x48);   /* the 0x19-byte address set at +28 runs to +41 (the original's 0x3C locals and its cookie +44) */const std::uint32_t r=a(0);   // a peer record read from the stream a0 (a reference): an address set (typed value 0x19 by 527310, given to +1C by 524B20 with the client's +2C key; another type logged, lines 0x4E / 0x4F), the addresses +4 and +C (527310), then four typed bytes (type 7, 32 bits) into +20..+23; a short read logged (line 0x64); a0 released: AL = all read; ret 4
        net.p32(L(0x10),0);
        const bool first=(net.call(0x527310u,{L(0x28),L(0x10)},r)&0xffu)!=0;
        bool ok=false;
        if(net.u32(L(0x10))==0x19u){
            if(first){const std::uint32_t c=net.call(0x45ac10u,{});
                net.call(0x5300e0u,{L(0x20)},c);
                ok=(net.call(0x524b20u,{net.u32(L(0x20)),L(0x28)},net.u32(ecx+0x1cu))&0xffu)!=0;}}
        else if(first){
            OR2_BD_ASSERT(0x5eb64cu,0x5eb678u,0x4eu,0x5ea554u,0x5eb6d0u,0x5eb6e8u)
            OR2_BD_ASSERT(0x5eb64cu,0x5eb678u,0x4fu,0x5ea764u,0x5eb6d0u,0x5eb5f8u)
            ok=true;}
        if(ok)ok=(net.call(0x527310u,{ecx+4u,L(0x10)},r)&0xffu)&&(net.call(0x527310u,{ecx+0xcu,L(0x10)},r)&0xffu);
        net.p32(L(0xc),0);
        for(std::uint32_t i=0;i<4u;++i){
            if(ok)ok=(net.call(0x523580u,{7u},r)&0xffu)&&(net.call(0x523300u,{L(0xc),0x20u},r)&0xffu);
            net.p8(ecx+0x20u+i,net.u8(L(0xc)));}
        if(!ok)OR2_BD_ASSERT(0x5eb64cu,0x5eb678u,0x64u,0x5ea554u,0x5eb6d0u,0x5eb5dcu)
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x578960u:{N::Frame L(net,0x70);const std::uint32_t x=a(0),out=a(1);   // bignum Karatsuba square: a0 split at half its digits (x0 low, x1 high), x0^2, x1^2, (x0 + x1)^2 - x0^2 - x1^2 shifted in; a1 = the sum: 0, else -2 for any failure (cdecl)
        const std::int32_t h=net.i32(x)>>1;
        const std::uint32_t x0=L(0x20),x1=L(0x40),t1=L(0x10),t2=L(0x60),x0x0=L(0x50),x1x1=L(0x30);
        std::uint32_t r=0xfffffffeu;
        const auto init=[&](std::uint32_t b,std::int32_t n){return net.call(0x574c10u,{b,std::uint32_t(n)})==0;};
        if(init(x0,h)){
         if(init(x1,net.i32(x)-h)){
          if(init(t1,net.i32(x)*2)){
           if(init(t2,net.i32(x)*2)){
            if(init(x0x0,h*2)){
             if(init(x1x1,(net.i32(x)-h)*2)){
                std::uint32_t src=net.u32(x+0xcu);
                {std::uint32_t d=net.u32(x0+0xcu);for(std::int32_t i=0;i<h;++i,src+=4u,d+=4u)net.p32(d,net.u32(src));}
                {std::uint32_t d=net.u32(x1+0xcu);for(std::int32_t i=h;i<net.i32(x);++i,src+=4u,d+=4u)net.p32(d,net.u32(src));}
                net.p32(x0,std::uint32_t(h));net.p32(x1,std::uint32_t(net.i32(x)-h));
                net.call(0x574760u,{x0});
                if(!net.call(0x5793f0u,{x0,x0x0})&&!net.call(0x5793f0u,{x1,x1x1})&&!net.call(0x576a90u,{x1,x0,t1})
                 &&!net.call(0x5793f0u,{t1,t1})&&!net.call(0x5750e0u,{x0x0,x1x1,t2})&&!net.call(0x576a90u,{t2,t1,t1})
                 &&!net.call(0x574c80u,{t1,std::uint32_t(h)})&&!net.call(0x574c80u,{x1x1,std::uint32_t(h*2)})
                 &&!net.call(0x575be0u,{x0x0,t1,t1})&&!net.call(0x575be0u,{t1,x1x1,out}))r=0;
                net.call(0x574790u,{x1x1});}
             net.call(0x574790u,{x0x0});}
            net.call(0x574790u,{t2});}
           net.call(0x574790u,{t1});}
          net.call(0x574790u,{x1});}
         net.call(0x574790u,{x0});}
        eax=r;return true;}
    case 0x568060u:{N::Frame L(net,0xc0);const std::uint32_t tag=a(0),buf=a(1),size=a(2),from=L(0xc);   // the socket's receive loop: packets read into a1 (a2 bytes) from +4 (slot 0x14, the sender address): kinds 9 and up offered to the +1A0 handlers in turn (slot 4, the first taking it ends the round); others to the sender's connection (+E0 map, 5678C0; slot 8), else a new 56C460 connection (0x78 bytes) tried and, when it reaches state 2 (56B220), mapped (567CE0) and logged (line 0xC0), otherwise deleted; a connection's non-negative result returned; -5 logged (line 0xEF), -2 returned, 0 / others read again; ret 0xC
        net.call(0x524e80u,{},from);
        std::int32_t n=0;
        for(;;){
            n=std::int32_t(net.vcall(net.u32(ecx+4u),0x14u,{from,buf,size}));
            if(n<=0){
                if(n==-5)OR2_BD_ASSERT(0x60b004u,0x60b100u,0xefu,0x5ea764u,0x60b01cu,0x60b0d0u)
                else if(n==-2)break;
                continue;}
            if(net.u8(buf)>=9u){
                for(std::uint32_t i=0;i<net.u32(ecx+0x1a8u);++i){
                    N::Frame C(net,0x10);net.call(0x524ea0u,{from},C(0));
                    const std::uint32_t h=net.u32(net.call(0x567920u,{i},ecx+0x1a0u));
                    if(net.vcall(h,4u,{net.u32(ecx+4u),net.u32(C(0)),net.u32(C(4)),buf,std::uint32_t(n)})&0xffu)break;}
                continue;}
            const std::uint32_t p=net.call(0x5678c0u,{from},ecx+0xe0u);
            if(p&&net.u32(p)){
                n=std::int32_t(net.vcall(net.u32(p),8u,{from,buf,std::uint32_t(n),tag,buf,size}));
                if(n>=0)break;
                continue;}
            std::uint32_t c=net.call(0x5231d0u,{0x78u});
            if(c)c=net.call(0x56c460u,{net.u32(ecx+4u),net.u32(ecx+0xd0u),net.u32(ecx+0xd4u),from,tag},c);
            net.p32(L(0x14),c);
            n=std::int32_t(net.vcall(c,8u,{from,buf,std::uint32_t(n),tag,buf,size}));
            if(net.call(0x56b220u,{},c)==2u){
                net.call(0x525000u,{L(0x38),0x64u},from);
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b100u,0xc0u,0x5ea764u},M(0)),0x60b01cu,0x60b170u,L(0x38)});}
                net.call(0x567ce0u,{from,L(0x14)},ecx+0xe0u);
                if(n>=0)break;
                continue;}
            net.vcall(c,0,{1u});}
        net.call(0x524cf0u,{},from);
        eax=std::uint32_t(n);return true;}
    case 0x55cc60u:{N::Frame L(net,0x580);const std::uint32_t pk=a(0);   // a received packet a0 (a reference): its message (slot 0x20 into a 0x518-byte buffer) gets the sender id (55A940's 55E300 with message +1C) and goes to the handler (this slot 0xC with the packet's +C session); failures logged by code (-7 line 0x100 then the packet's slot 0x1C, -3 line 0xFD, -2 line 0x109, -1 line 0x105, others below -7 line 0x113); the message (0 when none); a0 released; ret 4
        const std::uint32_t sess=net.u32(pk+0xcu);net.p32(L(0xc),sess);if(sess)net.p32(sess+4u,net.u32(sess+4u)+1u);
        const std::uint32_t buf=L(0x64);
        const std::uint32_t m=net.vcall(pk,0x20u,{buf,0x518u});
        if(m){
            net.call(0x55e300u,{m+0x1cu},net.call(0x55a940u,{},pk));
            const std::int32_t res=std::int32_t(net.vcall(ecx,0xcu,{L(0xc),buf,m}));
            if(res<0){
                switch(res){
                case -7:OR2_BD_ASSERT(0x6083b8u,0x608458u,0x100u,0x5ea764u,0x608408u,0x607f3cu)net.vcall(pk,0x1cu);break;
                case -6:case -5:case -4:break;
                case -3:OR2_BD_ASSERT(0x6083b8u,0x608458u,0xfdu,0x5ea6b8u,0x608408u,0x607f80u)break;
                case -2:OR2_BD_ASSERT(0x6083b8u,0x608458u,0x109u,0x5ea6b8u,0x608408u,0x608448u)break;
                case -1:OR2_BD_ASSERT(0x6083b8u,0x608458u,0x105u,0x5ea6b8u,0x608408u,0x607f2cu)break;
                default:OR2_BD_ASSERT(0x6083b8u,0x608458u,0x113u,0x5ea6b8u,0x608408u,0x607f2cu)break;}}}
        if(const std::uint32_t t=net.u32(L(0xc))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(L(0xc)),0,{1u});net.p32(L(0xc),0);}}
        net.p32(pk+4u,net.u32(pk+4u)-1u);if(!net.u32(pk+4u))net.vcall(pk,0,{1u});
        eax=m;return true;}
    case 0x52c630u:{N::Frame L(net,0x180);const std::uint32_t out=a(0);   // a keyed task record (type 0, 55C690) for the id a1: stamped with 5653E0's value (565230), the 64-bit text a4 (52D9A0, 52DDF0 -> 8 bytes), and the block {constant 5EBC88, the name a2 (at most 0x3F bytes, 0-padded to 64), the key text a3 (52DBF0)} enciphered (52DE90, 0x60 bytes) then sealed with the key text a4 (52DAB0, 5652E0): the 64-bit block and 0x300 bits written; *a0 = it (a reference); a0; ret 0x14
        std::uint32_t rec=net.call(0x5231d0u,{0x14u});
        if(rec)rec=net.call(0x55c690u,{0,0},rec);
        if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        net.call(0x55c950u,{L(8)},rec);
        const std::uint32_t v=net.call(0x5653e0u,{});
        net.call(0x565230u,{v,L(0x28)});
        net.call(0x523cd0u,{8u},net.u32(L(8)));net.p32(L(0xc),v);net.call(0x5236e0u,{L(0xc),0x20u},net.u32(L(8)));
        net.call(0x523cd0u,{8u},net.u32(L(8)));net.p32(L(0xc),a(1));net.call(0x5236e0u,{L(0xc),0x20u},net.u32(L(8)));
        const std::uint32_t lo=net.call(0x52d9a0u,{a(4)}),hi=net.edx();
        net.p32(L(0x14),lo);net.p32(L(0x18),hi);
        net.call(0x52ddf0u,{L(0x20),8u},L(0x14));
        net.p32(L(0x58),net.u32(0x5ebc88u));
        std::uint32_t n=0;while(net.u8(a(2)+n))++n;
        if(n>=0x3fu)n=0x3fu;
        net.movs(L(0x5c),a(2),n);net.p8(L(0x5c)+n,0);
        net.call(0x52dbf0u,{a(3),L(0x9c)});
        net.call(0x52de90u,{L(0xb4),0x60u},L(0x58));
        net.call(0x52dab0u,{a(4),L(0x40)});
        net.call(0x5652e0u,{L(0x40),L(0x28),L(0xb4),L(0x114),0x60u});
        net.call(0x5236e0u,{L(0x20),0x40u},net.u32(L(8)));
        net.call(0x5236e0u,{L(0x114),0x300u},net.u32(L(8)));
        net.p32(out,rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
        if(const std::uint32_t s=net.u32(L(8))){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u)){net.vcall(net.u32(L(8)),0,{1u});net.p32(L(8),0);}}
        if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}
        eax=out;return true;}
    case 0x55eba0u:{N::Frame L(net,0x20);const std::uint32_t m=a(0);   // a message a0 (a reference) sent on an open session (+C0 = 3, else logged line 0xD0): at most 0x504 bytes (55C950 stream +10; larger logged with its size, line 0xF3), wrapped in a 562E30 record (a1 = reliable); unreliable ones queued on +6C (5634F0), reliable ones on the +64 channel (made on first use: 5618A0, 0x628 bytes; 561CF0 says whether it took it); not taken logged (line 0xF8): AL = taken; a0 released; ret 8
        const bool rel=(a(1)&0xffu)!=0;
        if(net.u32(ecx+0xc0u)!=3u)OR2_BD_ASSERT(0x6087e8u,0x608ad0u,0xd0u,0x5ea6b8u,0x607f64u,0x608b30u)
        const auto drop=[&](std::uint32_t at){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(net.u32(at),0,{1u});}};
        const bool fits=net.u32(net.u32(net.call(0x55c950u,{L(0x14)},m))+0x10u)<=0x504u;
        drop(L(0x14));
        bool ok=false;
        if(!fits){
            const std::uint32_t size=net.u32(net.u32(net.call(0x55c950u,{L(0x18)},m))+0x10u);
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608ad0u,0xf3u,0x5ea6b8u},M(0)),0x607f64u,0x608aa0u,size});}
            drop(L(0x18));}
        else if(net.u32(ecx+0xc0u)==3u){
            std::uint32_t rec=net.call(0x5231d0u,{0x1cu});
            if(rec){if(m)net.p32(m+4u,net.u32(m+4u)+1u);rec=net.call(0x562e30u,{m,rel?0u:1u},rec);}
            if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
            if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
            if(!rel){net.call(0x5634f0u,{rec},ecx+0x6cu);ok=true;}
            else{
                if(!net.u32(ecx+0x64u)){std::uint32_t c=net.call(0x5231d0u,{0x628u});if(c)c=net.call(0x5618a0u,{},c);net.p32(ecx+0x64u,c);}
                ok=(net.call(0x561cf0u,{rec},net.u32(ecx+0x64u))&0xffu)!=0;}
            if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}}
        if(!ok)OR2_BD_ASSERT(0x6087e8u,0x608ad0u,0xf8u,0x5ea6b8u,0x607f64u,0x608a8cu)
        if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x562520u:{N::Frame L(net,0x10);   // the in-order window's acknowledgement rebuilt: a new 564F00 record (the free budget +210 - +214) replaces +218; the delivered point +4 advances over the received slots (+C, sequence % 128) up to the newest +0, then each later run of received packets is added to it as {first, last} offsets from +4 (564F90), with +4 itself (564D70)
        std::uint32_t r=net.call(0x5231d0u,{0x28u});
        if(r)r=net.call(0x564f00u,{net.u32(ecx+0x210u)-net.u32(ecx+0x214u),0},r);
        if(const std::uint32_t o=net.u32(ecx+0x218u)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x218u))net.vcall(net.u32(ecx+0x218u),0,{1u});}
        net.p32(ecx+0x218u,r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
        const auto got=[&](std::int32_t s){return net.u32(ecx+0xcu+std::uint32_t(s%128)*4u)!=0;};
        std::int32_t cur=(net.i32(ecx+4u)>net.i32(ecx+8u)?net.i32(ecx+4u):net.i32(ecx+8u))+1;
        for(;cur<=net.i32(ecx)&&got(cur);++cur)net.p32(ecx+4u,std::uint32_t(cur));
        const std::uint32_t run=L(0);
        for(cur=net.i32(ecx+4u)+1;cur<=net.i32(ecx);++cur){
            if(got(cur)){if(!net.u32(run))net.p32(run,std::uint32_t(cur-net.i32(ecx+4u)));}
            else if(net.u32(run)){
                net.p32(run+4u,std::uint32_t(cur-1-net.i32(ecx+4u)));
                net.call(0x564f90u,{run},net.u32(ecx+0x218u));
                net.p32(run,0);net.p32(run+4u,0);}}
        if(net.u32(run)){
            net.p32(run+4u,std::uint32_t(cur-1-net.i32(ecx+4u)));
            net.call(0x564f90u,{run},net.u32(ecx+0x218u));}
        eax=net.call(0x564d70u,{net.u32(ecx+4u)},net.u32(ecx+0x218u));return true;}
    case 0x5619c0u:{   // the reliable channel's send pass to a0 (564B70): from the oldest unacknowledged +0 to +4, each queued slot (+10 + (sequence & 0x7F) * 12: message, timer, sends, duplicate acks) never sent, or due (duplicate acks reach +C: fast, or its timer past the +8 timeout) is sent while the window allows (+610 - +614 bytes, or nothing sent yet and +620 below +614); a fast resend halves the threshold +620 (at least 0xA60) into +61C, a timeout also restarts +620 at 0x530 and doubles +8 (at most 2.0); nothing sent: past [62806C] idle (+624) +620 halves (at least 0x14C0); ret 4
        using driving::X87;
        std::int32_t cur=net.i32(ecx);
        bool stop=false,sent=false,fast=false,timeout=false;
        if(cur<net.i32(ecx+4u)){
            do{
                const std::uint32_t slot=ecx+0x10u+(std::uint32_t(cur)&0x7fu)*12u;
                if(net.u32(slot)){
                    bool f=false,t=false,due=true;
                    if(net.u8(slot+8u)){
                        if(net.u8(slot+9u)>=net.u8(ecx+0xcu))f=true;
                        else{const std::uint32_t e=net.call(0x5664c0u,{},slot+4u);float age;std::memcpy(&age,&e,4);
                            if(age>net.f32(ecx+8u))t=true;else due=false;}}
                    if(due){
                        const std::uint32_t m=net.u32(slot);net.p32(m+4u,net.u32(m+4u)+1u);
                        const std::uint32_t used=net.u32(ecx+0x614u);
                        const std::int32_t size=std::int32_t(net.vcall(m,0x10u));
                        bool go=std::int32_t(net.u32(ecx+0x610u)-used)>size||(!sent&&net.i32(ecx+0x620u)<std::int32_t(used));
                        if(go){net.p32(m+4u,net.u32(m+4u)+1u);go=(net.call(0x564b70u,{m},a(0))&0xffu)!=0;}
                        if(go){
                            if(f){fast=true;net.p8(slot+9u,0);}
                            else if(t){timeout=true;net.p8(slot+9u,0);}
                            net.p8(slot+8u,net.u8(slot+8u)+1u);
                            net.call(0x566480u,{},slot+4u);
                            net.p32(ecx+0x614u,net.u32(ecx+0x614u)+net.vcall(m,0x10u));
                            sent=true;}
                        else stop=true;
                        net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}}
                ++cur;
            }while(cur<net.i32(ecx+4u)&&!stop);
            const auto half=[&](std::int32_t lo){std::int32_t h=net.i32(ecx+0x620u)/2;return h>lo?h:lo;};
            if(fast){const std::int32_t h=half(0xa60);net.p32(ecx+0x61cu,std::uint32_t(h));net.p32(ecx+0x620u,std::uint32_t(h));net.p32(ecx+0x618u,0);}
            else if(timeout){
                net.p32(ecx+0x61cu,std::uint32_t(half(0xa60)));net.p32(ecx+0x620u,0x530u);net.p32(ecx+0x618u,0);
                const X87 d=X87(net.f32(ecx+8u))+X87(net.f32(ecx+8u));
                net.pf(ecx+8u,driving::x87_float(d));
                if(d>X87(net.f32(0x6280b0u)))net.p32(ecx+8u,0x40000000u);}
            if(sent){eax=net.call(0x566480u,{},ecx+0x624u);return true;}}
        const std::uint32_t e=net.call(0x5664c0u,{},ecx+0x624u);float idle;std::memcpy(&idle,&e,4);
        if(idle>net.f32(0x62806cu)){
            std::int32_t h=net.i32(ecx+0x620u)/2;if(h<=0x14c0)h=0x14c0;
            net.p32(ecx+0x620u,std::uint32_t(h));net.p32(ecx+0x618u,0);
            eax=net.call(0x566480u,{},ecx+0x624u);}
        return true;}
    case 0x5350b0u:{N::Frame L(net,0x5a0);const std::uint32_t pk=a(1);   // a connect handshake step by state +30: 1 takes the peer's two addresses from the reader a1 (+C into +18, 535EF0 into +20; logged line 0x119), goes to state 2 (+34 = 0) and sends a header (535BA0 kind 3, 535BC0 into 0x530 bytes; failure logged line 0x120) through the embedded +8 (slot 0x10 to +10); 2 compares the reader a0's address with +18 (570AC0, 524D40): same host on another port logged (line 0x12B) fails with 1; 3 checks a1's address against +20 (524F00): done with 2 (logged line 0x137), else 3 (line 0x13E); a finished step sets +2C and state 4; ret 8
        const auto finish=[&](std::uint32_t why){net.p8(ecx+0x2cu,1u);net.p32(ecx+0x30u,4u);net.p32(ecx+0x28u,why);};
        switch(net.u32(ecx+0x30u)){
        case 1:{
            const std::uint32_t p=pk+0xcu;net.p32(ecx+0x18u,net.u32(p));net.p32(ecx+0x1cu,net.u32(p+4u));
            const std::uint32_t q=net.call(0x535ef0u,{},pk);net.p32(ecx+0x20u,net.u32(q));net.p32(ecx+0x24u,net.u32(q+4u));
            net.p32(ecx+0x30u,2u);net.p8(ecx+0x34u,0);
            OR2_BD_ASSERT(0x5ecf48u,0x5ed160u,0x119u,0x5ea764u,0x5ecfb0u,0x5ed0f8u)
            const std::uint32_t hdr=L(0x10),buf=L(0x68);
            net.call(0x535ba0u,{3u},hdr);
            net.p32(L(0xc),0);
            do{if(!(net.call(0x535bc0u,{buf,0x530u,0,L(0xc)},hdr)&0xffu))OR2_BD_ASSERT(0x5ecf48u,0x5ed160u,0x120u,0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
            eax=net.vcall(ecx+8u,0x10u,{ecx+0x10u,buf,net.u32(L(0xc))});
            break;}
        case 2:{
            const std::uint32_t mine=net.call(0x570ac0u,{},ecx+0x18u);
            if(!(net.call(0x524d40u,{mine},net.call(0x570ac0u,{},a(0)))&0xffu))break;
            if(std::uint16_t(net.call(0x524f30u,{},ecx+0x18u))==std::uint16_t(net.call(0x524f30u,{},a(0))))break;
            OR2_BD_ASSERT(0x5ecf48u,0x5ed160u,0x12bu,0x5ea764u,0x5ecfb0u,0x5ed118u)
            finish(1u);break;}
        case 3:
            if(net.call(0x524f00u,{net.call(0x535ef0u,{},pk)},ecx+0x20u)&0xffu){
                OR2_BD_ASSERT(0x5ecf48u,0x5ed160u,0x137u,0x5ea764u,0x5ecfb0u,0x5ed1dcu)
                finish(2u);}
            else{
                OR2_BD_ASSERT(0x5ecf48u,0x5ed160u,0x13eu,0x5ea764u,0x5ecfb0u,0x5ed140u)
                finish(3u);}
            break;
        default:break;}
        return true;}
    case 0x55f640u:{N::Frame L(net,0x30);const std::uint32_t pk=a(0);   // a session's answer to the request a0 (a reference; its 563B20 id): a 563D90 header for the state +C0 (0 / 7: our id +C4, the request id kept in +C8; 1: +C4; 2: +C4 with +C4 / +C8; 3..6: 5242D0's 525A30 id with +C4 / +C8; others logged, line 0x539, AL = 0) in a 563830 record (0x5DC bytes) queued as {record, 1} at the +94 list's end (55F070), logged (line 0x535): AL = 1; a0 released; ret 4
        const std::uint32_t id=net.call(0x563b20u,{},pk);
        std::uint32_t b=0,c=0;bool ok=true;
        switch(net.u32(ecx+0xc0u)){
        case 0:case 7:net.p32(ecx+0xc8u,id);net.p32(L(0x14),net.u32(ecx+0xc4u));break;
        case 1:net.p32(L(0x14),net.u32(ecx+0xc4u));break;
        case 2:c=net.u32(ecx+0xc8u);b=net.u32(ecx+0xc4u);net.p32(L(0x14),net.u32(ecx+0xc4u));break;
        case 3:case 4:case 5:case 6:net.p32(L(0x14),net.call(0x525a30u,{},net.call(0x5242d0u,{})));c=net.u32(ecx+0xc8u);b=net.u32(ecx+0xc4u);break;
        default:OR2_BD_ASSERT(0x6087e8u,0x608ea8u,0x539u,0x5ea6b8u,0x607f64u,0x608f00u)ok=false;break;}
        if(ok){
            std::uint32_t h=net.call(0x5231d0u,{0x18u});
            if(h)h=net.call(0x563d90u,{net.u32(L(0x14)),id,b,c},h);
            if(h)net.p32(h+4u,net.u32(h+4u)+1u);
            std::uint32_t rec=net.call(0x5231d0u,{0x28u});
            if(rec){if(h)net.p32(h+4u,net.u32(h+4u)+1u);rec=net.call(0x563830u,{net.u32(L(0x14)),h,0x5dcu,id},rec);}
            const auto rel=[&]{if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}};
            if(rec)net.p32(rec+4u,net.u32(rec+4u)+2u);
            net.p32(L(0x1c),rec);if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);net.p8(L(0x20),1u);
            rel();
            net.call(0x55f070u,{net.u32(ecx+0x98u),L(0x1c)},ecx+0x94u);
            rel();
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x608ea8u,0x535u,0x5ea764u},M(0)),0x607f64u,0x608e68u,net.u32(ecx+0xc4u),net.u32(L(0x14)),net.u32(ecx+0xc8u)});}
            rel();
            if(h){net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u))net.vcall(h,0,{1u});}}
        if(pk){net.p32(pk+4u,net.u32(pk+4u)-1u);if(!net.u32(pk+4u))net.vcall(pk,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x5358f0u:{N::Frame L(net,0x600);   // a host search tick until found (+1C): datagrams read from +8 (slot 0x14, 0x530 bytes) from the searched address (+C, 524F00) holding a valid answer (535F10) give the host's address (+14, 535EF0; logged with its text, line 0x5C); read results -6 / -5 read again, -8 / -2 stop, others below 0 logged (line 0x6E); not found, every [628064] seconds (+20 timer) at most 5 probes (+1D; logged with the count, line 0x7A) are built (535E50 / 535E60, failure logged line 0x7D) and sent to +C (slot 0x10)
        if(net.u8(ecx+0x1cu))return true;
        const std::uint32_t from=L(0x14),rd=L(0x1c),buf=L(0xb0);
        net.call(0x524e80u,{},from);
        bool again=true;
        do{
            const std::int32_t n=std::int32_t(net.vcall(net.u32(ecx+8u),0x14u,{from,buf,0x530u}));
            net.call(0x535f00u,{},rd);
            if(n>0){
                if((net.call(0x524f00u,{ecx+0xcu},from)&0xffu)&&(net.call(0x535f10u,{buf,std::uint32_t(n),0,L(0xc)},rd)&0xffu)){
                    const std::uint32_t p=net.call(0x535ef0u,{},rd);
                    net.p32(ecx+0x14u,net.u32(p));net.p32(ecx+0x18u,net.u32(p+4u));net.p8(ecx+0x1cu,1u);
                    net.call(0x525000u,{L(0x48),0x64u},ecx+0x14u);
                    N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ed2b4u,0x5ed448u,0x5cu,0x5ea764u},M(0)),0x5ecfb0u,0x5ed478u,L(0x48)});}}
            else if(n<0){
                if(n==-8||n==-2)again=false;
                else if(n!=-6&&n!=-5){OR2_BD_ASSERT(0x5ed2b4u,0x5ed448u,0x6eu,0x5ea6b8u,0x5ecfb0u,0x5ed238u)again=false;}}
            net.call(0x524cf0u,{},rd+4u);
        }while(again);
        net.call(0x524cf0u,{},from);
        if(net.u8(ecx+0x1cu))return true;
        {const std::uint32_t e=net.call(0x565b50u,{},ecx+0x20u);float t;std::memcpy(&t,&e,4);if(!(t>net.f32(0x628064u)))return true;}
        const std::uint32_t c=net.u8(ecx+0x1du);net.p8(ecx+0x1du,c+1u);
        if(c>=5u)return true;
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ed2b4u,0x5ed448u,0x7au,0x5ea764u},M(0)),0x5ecfb0u,0x5ed420u,(c+1u)&0xffu,5u});}
        const std::uint32_t hdr=L(0x10);
        net.call(0x535e50u,{},hdr);
        do{if(!(net.call(0x535e60u,{buf,0x530u,0,L(0xc)},hdr)&0xffu))OR2_BD_ASSERT(0x5ed2b4u,0x5ed448u,0x7du,0x627e10u,0x6255d5u,0x5ed400u)}while(net.u8(0x85dea4u));
        net.vcall(net.u32(ecx+8u),0x10u,{ecx+0xcu,buf,net.u32(L(0xc))});
        eax=net.call(0x565af0u,{},ecx+0x20u);return true;}
    case 0x52ba40u:{N::Frame L(net,0x40);const std::uint32_t count=a(0),s=a(1);   // a0 host records read from the stream a1 (a reference) into the list +4 (52A130 grows; each a 52C1B0 record by its typed 32-bit id): 64-bit +8, 32-bit +10 / +14, flags +18 / +1C (one bit each), 64-bit +20, a text of at most 0x80 bytes (+28, 52B9F0) and an address (+A8 / +B0, 527310); a failure stops the reads (the rest are made empty and dropped): AL = all read; a1 released; ret 8
        bool ok=true;
        const auto typed=[&](std::uint32_t type,std::uint32_t at,std::uint32_t bits){return (net.call(0x523580u,{type},s)&0xffu)&&(net.call(0x523300u,{at,bits},s)&0xffu);};
        for(std::uint32_t left=count;left;--left){
            net.p32(L(0x14),0);
            ok=ok&&typed(8u,L(0x14),0x20u);
            std::uint32_t r=net.call(0x5231d0u,{0xb8u});
            if(r)r=net.call(0x52c1b0u,{net.u32(L(0x14))},r);
            if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            bool f=ok&&typed(0xau,r+8u,0x40u)&&typed(8u,r+0x10u,0x20u)&&typed(8u,r+0x14u,0x20u);
            if(f){f=(net.call(0x523580u,{1u},s)&0xffu)!=0;if(f){net.p8(L(0x34),0);f=(net.call(0x523300u,{L(0x34),1u},s)&0xffu)!=0;}}
            net.p32(r+0x18u,f&&net.u8(L(0x34))?1u:0u);
            if(f){f=(net.call(0x523580u,{1u},s)&0xffu)!=0;if(f){net.p8(L(0x13),0);f=(net.call(0x523300u,{L(0x13),1u},s)&0xffu)!=0;}}
            net.p32(r+0x1cu,f&&net.u8(L(0x13))?1u:0u);
            ok=f&&typed(0xau,r+0x20u,0x40u)&&(net.call(0x52b9f0u,{r+0x28u,0x80u},s)&0xffu)&&(net.call(0x527310u,{net.u32(r+0xb0u),r+0xa8u},s)&0xffu);
            if(ok){
                const std::uint32_t v=ecx+4u;
                if(net.u32(v+8u)==net.u32(v+4u))net.call(0x52a130u,{1u},v);
                if(const std::uint32_t slot=net.u32(v)+net.u32(v+4u)*4u){net.p32(slot,r);net.p32(r+4u,net.u32(r+4u)+1u);}
                net.p32(v+4u,net.u32(v+4u)+1u);}
            net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x571530u:{N::Frame L(net,0x40);const std::uint32_t in=a(0),inlen=a(1),out=a(2),outlen=a(3),prng=a(4),wprng=a(5),hash=a(6),key=a(7);   // a Diffie-Hellman encrypted packet for the public key a7: a fresh key of its size (570E40, 570EA0 with the PRNG a4 / a5) exported (5710A0) into the packet, the shared secret (5713C0) hashed (536040, hash a6) into 0x80 key bytes XORing the a1 bytes of a0; header 57CE20 kind 3 with the hash id; *a3 in: room, out: length; 0, 6 (no room), 0xB (input longer than the hash), 0xD (no memory) or the step's error (cdecl)
        if(!in)net.call(0x536d60u,{0x7340d8u,0x734090u,0x2eu});
        if(!out)net.call(0x536d60u,{0x734130u,0x7340e8u,0x2fu});
        if(!outlen)net.call(0x536d60u,{0x734188u,0x734140u,0x30u});
        if(!key)net.call(0x536d60u,{0x7341e0u,0x734198u,0x31u});
        if((eax=net.call(0x57cdf0u,{wprng})))return true;
        if((eax=net.call(0x536d30u,{hash})))return true;
        const std::uint32_t row=hash*0x64u;
        if(inlen>net.u32(row+0x85df00u)){eax=0xbu;return true;}
        const std::uint32_t pub=net.call(0x5231d0u,{0x4b0u}),sec=net.call(0x5231d0u,{0x4b0u}),sk=net.call(0x5231d0u,{0x80u});
        if(!pub||!sec||!sk){
            if(pub)net.call(0x523200u,{pub});
            if(sec)net.call(0x523200u,{sec});
            if(sk)net.call(0x523200u,{sk});
            eax=0xdu;return true;}
        const std::uint32_t mine=L(0x20);
        std::uint32_t r=0;
        [&]{
            if((r=net.call(0x570ea0u,{prng,wprng,net.call(0x570e40u,{key}),mine})))return;
            net.p32(L(0x14),0x4b0u);
            if((r=net.call(0x5710a0u,{pub,L(0x14),1u,mine}))){net.call(0x571060u,{mine});return;}
            const std::uint32_t pl=net.u32(L(0x14));
            if(net.u32(outlen)<pl+inlen+0xdu){net.call(0x571060u,{mine});r=6u;return;}
            net.p32(L(0x14),0x4b0u);
            r=net.call(0x5713c0u,{mine,key,sec,L(0x14)});
            net.call(0x571060u,{mine});
            if(r)return;
            net.p32(L(0x18),0x80u);
            if((r=net.call(0x536040u,{hash,sec,net.u32(L(0x14)),sk,L(0x18)})))return;
            net.call(0x57ce20u,{out,1u,3u});
            net.p8(out+4u,net.u8(row+0x85defcu));
            net.p32(out+5u,pl);
            std::uint32_t at=9u;
            for(std::uint32_t i=0;i<pl;++i,++at)net.p8(out+at,net.u8(pub+i));
            net.p32(out+at,inlen);at+=4u;
            for(std::uint32_t i=0;i<inlen;++i,++at)net.p8(out+at,net.u8(sk+i)^net.u8(in+i));
            net.p32(outlen,at);
            r=0;}();
        net.call(0x523200u,{sk});net.call(0x523200u,{sec});net.call(0x523200u,{pub});
        eax=r;return true;}
    case 0x571e20u:{N::Frame L(net,0x70);const std::uint32_t sig=a(0),siglen=a(1),msg=a(2),msglen=a(3),stat=a(4),key=a(5);   // a signature (r, s read big-endian after the 57CE60 kind 2 header) checked against the a2 / a3 hash with the public key a5 in its group (prime +C, base +8 of the 60D668 row, radix-64 text by 576650): g^m == y^r * r^s mod p sets *a4 = 1; 0, 7 (short) or the mapped error (cdecl)
        if(!sig)net.call(0x536d60u,{0x7344f8u,0x7344b0u,0x1bau});
        if(!msg)net.call(0x536d60u,{0x734550u,0x734508u,0x1bbu});
        if(!stat)net.call(0x536d60u,{0x7345a8u,0x734560u,0x1bcu});
        if(!key)net.call(0x536d60u,{0x734600u,0x7345b8u,0x1bdu});
        net.p32(stat,0);
        if(siglen<0xcu){eax=7u;return true;}
        if((eax=net.call(0x57ce60u,{sig,1u,2u})))return true;
        const std::uint32_t r=L(0x10),p=L(0x20),m=L(0x30),s=L(0x40),g=L(0x50),t=L(0x60);
        if(const std::uint32_t e=net.call(0x574b50u,{r,p,s,g,m,t,0})){eax=net.call(0x574700u,{e});return true;}
        std::uint32_t res=0;
        [&]{
            const auto step=[&](std::uint32_t e){if(e)res=net.call(0x574700u,{e});return e!=0;};
            if(siglen<8u){res=7u;return;}
            const std::uint32_t rl=net.u32(sig+4u),at=rl+8u;
            if(at>siglen){res=7u;return;}
            if(step(net.call(0x576730u,{r,sig+8u,rl}))||step(net.call(0x574ff0u,{r})))return;
            if(at+4u>siglen){res=7u;return;}
            const std::uint32_t sl=net.u32(sig+at);
            if(sl+at+4u>siglen){res=7u;return;}
            if(step(net.call(0x576730u,{s,sig+at+4u,sl}))||step(net.call(0x574ff0u,{s})))return;
            const std::uint32_t grp=net.u32(key)*0x10u;
            if(step(net.call(0x576650u,{p,net.u32(grp+0x60d674u),0x40u}))||step(net.call(0x576650u,{g,net.u32(grp+0x60d670u),0x40u})))return;
            if(step(net.call(0x576730u,{m,msg,msglen})))return;
            if(step(net.call(0x57c330u,{g,m,p,m}))||step(net.call(0x57c330u,{key+0x18u,r,p,t}))
             ||step(net.call(0x57c330u,{r,s,p,r}))||step(net.call(0x57a380u,{r,t,p,r})))return;
            if(!net.call(0x575d80u,{r,m}))net.p32(stat,1u);
            res=0;}();
        net.call(0x5747e0u,{t,m,g,p,s,r,0});
        eax=res;return true;}
    case 0x532ee0u:{N::Frame L(net,0x40);   // the listeners' tick (when +3C is set): each listener of the +18 list with its session (534500): closing ones (5344E0) dropped (532890), finished ones (5344F0) completed (532A30); else, once the session's clock (55A950) reaches the listener's due time (55A940's 48F4E0) and it wants a report (slot 4), a type 0x19 record (55C690) gets its state byte (5344D0, 8 bits after type 2) and goes to the listener (slot 8 with the record's stream, its 534520 reference and the time past due); accepted, the session gets the record (slot 8 with 5344C0)
        if(!net.u8(ecx+0x3cu))return true;
        const auto drop=[&](std::uint32_t at){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});net.p32(at,0);}}};
        for(std::uint32_t i=0;i<net.u32(ecx+0x20u);++i){
            const std::uint32_t li=net.u32(net.call(0x531aa0u,{i},ecx+0x18u));
            if(li)net.p32(li+4u,net.u32(li+4u)+1u);
            net.call(0x534500u,{L(0x18)},li);
            const std::uint32_t now=net.call(0x55a950u,{},net.u32(L(0x18)));
            const std::uint32_t due=net.call(0x48f4e0u,{},net.call(0x55a940u,{},net.u32(L(0x18))));
            if(net.call(0x5344e0u,{},li)&0xffu){if(li)net.p32(li+4u,net.u32(li+4u)+1u);net.call(0x532890u,{li},ecx);}
            else if(net.call(0x5344f0u,{},li)&0xffu){if(li)net.p32(li+4u,net.u32(li+4u)+1u);net.call(0x532a30u,{li},ecx);}
            else if(due<=now&&(net.vcall(li,4u)&0xffu)){
                std::uint32_t rec=net.call(0x5231d0u,{0x14u});
                if(rec)rec=net.call(0x55c690u,{0x19u,0},rec);
                if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
                net.call(0x55c950u,{L(0x14)},rec);
                net.call(0x534520u,{L(0x1c)},rec);
                const std::uint32_t s=net.u32(L(0x14));
                net.p8(L(0x10),net.call(0x5344d0u,{},li));
                net.call(0x523cd0u,{2u},s);net.call(0x5236e0u,{L(0x10),8u},s);
                const std::uint32_t r1=net.u32(L(0x1c));if(r1)net.p32(r1+4u,net.u32(r1+4u)+1u);
                const std::uint32_t r2=net.u32(L(0x14));if(r2)net.p32(r2+4u,net.u32(r2+4u)+1u);
                if(net.vcall(li,8u,{r2,r1,now-due})&0xffu){
                    const std::uint32_t st=net.call(0x5344c0u,{},li);
                    if(rec)net.p32(rec+4u,net.u32(rec+4u)+1u);
                    net.vcall(net.u32(L(0x18)),8u,{rec,st});}
                drop(L(0x1c));drop(L(0x14));
                if(rec){net.p32(rec+4u,net.u32(rec+4u)-1u);if(!net.u32(rec+4u))net.vcall(rec,0,{1u});}}
            drop(L(0x18));
            if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
        return true;}
    case 0x57b0c0u:{N::Frame L(net,0x60);const std::uint32_t x0=a(0),b=a(1),out=a(2);   // bignum modular inverse of a0 mod the odd a1 into a2 (binary extended Euclid: u, v halved, B / D kept in step by subtracting x); an even modulus or no inverse -3; the sign of a0 kept: 0 or the error (cdecl)
        if(net.i32(b)>0&&!(net.u8(net.u32(b+0xcu))&1u)){eax=0xfffffffdu;return true;}
        const std::uint32_t x=L(0x44),y=L(0x54),u=L(0x24),v=L(0x14),bb=L(0x34),d=L(4);
        if((eax=net.call(0x574b50u,{x,y,u,v,bb,d,0})))return true;
        std::uint32_t e=0;
        const auto odd=[&](std::uint32_t n){return net.i32(n)>0&&(net.u8(net.u32(n+0xcu))&1u);};
        const auto even=[&](std::uint32_t n){return net.i32(n)>0&&!(net.u8(net.u32(n+0xcu))&1u);};
        [&]{
            if((e=net.call(0x575dc0u,{b,x})))return;
            if((e=net.call(0x57a2f0u,{x0,b,y})))return;
            if((e=net.call(0x575dc0u,{x,u})))return;
            if((e=net.call(0x575dc0u,{y,v})))return;
            net.call(0x576950u,{d,1u});
            do{
                while(even(u)){
                    if((e=net.call(0x575e30u,{u,u})))return;
                    if(odd(bb)&&(e=net.call(0x576a90u,{bb,x,bb})))return;
                    if((e=net.call(0x575e30u,{bb,bb})))return;}
                while(even(v)){
                    if((e=net.call(0x575e30u,{v,v})))return;
                    if(odd(d)&&(e=net.call(0x576a90u,{d,x,d})))return;
                    if((e=net.call(0x575e30u,{d,d})))return;}
                if(net.call(0x575d80u,{u,v})!=0xffffffffu){
                    if((e=net.call(0x576a90u,{u,v,u})))return;
                    if((e=net.call(0x576a90u,{bb,d,bb})))return;}
                else{
                    if((e=net.call(0x576a90u,{v,u,v})))return;
                    if((e=net.call(0x576a90u,{d,bb,d})))return;}
            }while(net.u32(u));
            if(net.call(0x574840u,{v,1u})){e=0xfffffffdu;return;}
            const std::uint32_t neg=net.u32(x0+8u);
            while(net.u32(d+8u)==1u)if((e=net.call(0x575be0u,{d,b,d})))return;
            net.call(0x5749f0u,{d,out});net.p32(out+8u,neg);
            e=0;}();
        net.call(0x5747e0u,{x,y,u,v,bb,d,0});
        eax=e;return true;}
    case 0x532590u:{N::Frame L(net,0x60);const std::uint32_t msg=a(0);   // a data message a0 for a listener: its session (534420), stream (55C950) and 534520 reference; the typed listener id byte (type 3) with the sender's 534500 session as the key (5343F0) finds the listener (+24 map, 531BB0); the same session (534520 against 55E2E0) gets the data (listener slot 4 with the stream and the reference), another logged (line 0x15D)
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t sess=L(0x18),s=L(0x5c),ref=L(0x14),from=L(0x10),key=L(0x34);
        net.call(0x534420u,{sess},msg);
        net.call(0x55c950u,{s},net.u32(sess));
        net.call(0x534520u,{ref},net.u32(sess));
        const std::uint32_t st=net.u32(s);
        if((net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0x2c),8u},st)&0xffu)){
            net.call(0x534500u,{from},net.u32(net.call(0x55e2e0u,{L(0x1c)},msg)));
            drop(L(0x1c),true);
            const std::uint32_t f=net.u32(from);if(f)net.p32(f+4u,net.u32(f+4u)+1u);
            net.call(0x5343f0u,{f,net.u32(L(0x2c))},key);
            std::uint32_t li=0;
            if(const std::uint32_t p=net.call(0x531bb0u,{key},ecx+0x24u)){
                li=net.u32(p);if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                const std::uint32_t mine=net.u32(net.call(0x55e2e0u,{L(0x28)},msg));
                const bool same=net.u32(net.call(0x534520u,{L(0x20)},li))==mine;
                drop(L(0x20),true);drop(L(0x28),false);
                if(same){
                    const std::uint32_t r=net.u32(ref);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                    const std::uint32_t d=net.u32(s);if(d)net.p32(d+4u,net.u32(d+4u)+1u);
                    net.vcall(li,4u,{d,r});}
                else OR2_BD_ASSERT(0x5ecb18u,0x5ecc18u,0x15du,0x5ea6b8u,0x5ecb90u,0x5ecc6cu)
                if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
            net.call(0x55e5d0u,{},key);
            drop(from,true);}
        drop(ref,true);drop(s,true);drop(sess,false);
        return true;}
    case 0x531f90u:case 0x532290u:{N::Frame L(net,0x60);const std::uint32_t msg=a(0);   // a listener's accept (531F90) or reject (532290) message a0: its session (534420) and stream (55C950); the typed listener id byte (type 3) with the sender's 534500 session as the key (5343F0) finds the listener (+24 map, 531BB0); from the same session (534520 against 55E2E0) it is added to the listeners at the front (531CE0), every +C handler told (slot 0xC on accept, 0x10 on reject; again while [85DEA4]) and the key erased (531F10); another session logged (line 0x11C / 0x13E)
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t sess=L(0x20),s=L(0x14),from=L(0x10),key=L(0x38);
        net.call(0x534420u,{sess},msg);
        net.call(0x55c950u,{s},net.u32(sess));
        const std::uint32_t st=net.u32(s);
        if((net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0x2c),8u},st)&0xffu)){
            net.call(0x534500u,{from},net.u32(net.call(0x55e2e0u,{L(0x18)},msg)));
            drop(L(0x18),true);
            const std::uint32_t f=net.u32(from);if(f)net.p32(f+4u,net.u32(f+4u)+1u);
            net.call(0x5343f0u,{f,net.u32(L(0x2c))},key);
            std::uint32_t li=0;
            if(const std::uint32_t p=net.call(0x531bb0u,{key},ecx+0x24u)){
                li=net.u32(p);if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                const std::uint32_t mine=net.u32(net.call(0x55e2e0u,{L(0x28)},msg));
                const bool same=net.u32(net.call(0x534520u,{L(0x1c)},li))==mine;
                drop(L(0x1c),true);drop(L(0x28),false);
                if(same){
                    net.call(0x534520u,{L(0x40)},li);
                    net.call(0x531ce0u,{net.u32(L(0x40)),0},ecx);
                    do{for(std::uint32_t i=0;i<net.u32(ecx+0x14u);++i){
                        if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                        net.vcall(net.u32(net.call(0x531a40u,{i},ecx+0xcu)),pc==0x531f90u?0xcu:0x10u,{li});}
                    }while(net.u8(0x85dea4u));
                    net.call(0x531f10u,{key},ecx+0x24u);}
                else if(pc==0x531f90u)OR2_BD_ASSERT(0x5ecb18u,0x5ecb38u,0x11cu,0x5ea6b8u,0x5ecb90u,0x5ecba0u)
                else OR2_BD_ASSERT(0x5ecb18u,0x5ecbc0u,0x13eu,0x5ea6b8u,0x5ecb90u,0x5ecba0u)
                if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
            net.call(0x55e5d0u,{},key);
            drop(from,true);}
        drop(s,true);drop(sess,false);
        return true;}
    case 0x56d0a0u:{N::Frame L(net,0x700);const std::uint32_t to=a(0);   // a connection's handshake request sent to a0 (try +5C, given up past [628138] tries: logged line 0x34F, state 0): the local identity (55DC10's 566F00, 567060 by +2C, 566E60; 524440) and the 0x8C-byte block (+10, 565840; wrong logged line 0x33B) go into a 570A30 writer with +60 and the key a1, encoded up to 0x530 bytes (5708A0; failure logged line 0x343) and sent through +8 (slot 0x10), logged with +5E / +60 (line 0x347); state 2 and the +58 timer; ret 8
        const std::uint32_t n=net.u8(ecx+0x5cu);net.p8(ecx+0x5cu,n+1u);
        if(driving::X87(std::int32_t(n))>driving::X87(net.f32(0x628138u))){
            OR2_BD_ASSERT(0x60bb6cu,0x60c840u,0x34fu,0x5ea764u,0x60bbd4u,0x60c7dcu)
            net.p32(ecx+0x38u,0);return true;}
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t id=net.call(0x55dc10u,{});
        net.p32(L(0x14),0);net.p32(L(0x10),0);
        net.call(0x5240c0u,{},L(0x24));
        net.p32(L(0xc),0);
        net.call(0x566f00u,{L(0x14)},id);
        net.call(0x567060u,{ecx+0x2cu,L(0xc)},id);
        net.call(0x566e60u,{L(0xc),L(0x10),L(0x24)},id);
        net.call(0x524440u,{L(0x3c)},net.u32(L(0x14)));
        net.p32(L(0x18),0x8cu);
        if(!(net.call(0x565840u,{L(0x58),L(0x18)},net.u32(ecx+0x10u))&0xffu)||net.u32(L(0x18))!=0x8cu)
            OR2_BD_ASSERT(0x60bb6cu,0x60c840u,0x33bu,0x5ea6b8u,0x60bbd4u,0x60be10u)
        const std::uint32_t w=L(0xe4),buf=L(0x1c8);
        net.call(0x570a30u,{net.u16(ecx+0x60u),a(1),L(0x3c),L(0x24),L(0x58)},w);
        do{if(!(net.call(0x5708a0u,{buf,0x530u,0,L(0x20)},w)&0xffu))OR2_BD_ASSERT(0x60bb6cu,0x60c840u,0x343u,0x627e10u,0x6255d5u,0x5ecf28u)}while(net.u8(0x85dea4u));
        net.vcall(net.u32(ecx+8u),0x10u,{to,buf,net.u32(L(0x20))});
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c840u,0x347u,0x5ea764u},M(0)),0x60bbd4u,0x60c80cu,net.u16(ecx+0x5eu),net.u16(ecx+0x60u)});}
        net.p32(ecx+0x38u,2u);
        net.call(0x566480u,{},ecx+0x58u);
        net.call(0x570890u,{},w);
        drop(L(0xc),true);drop(L(0x10),true);drop(L(0x14),false);
        return true;}
    case 0x568a30u:{N::Frame L(net,0x70);   // the connection manager's tick: +8 (56A780) and +110 (56E5E0) ticked, every connection of the +E0 map ticked (56D3B0); state 0 logged (line 0x10E), state 3 logged with the peer's address (line 0x118), its peer set to 4 (56BDC0 +8) and its key queued; then each queued connection deleted, unmapped (5683D0) and logged (line 0x133)
        const std::uint32_t map=ecx+0xe0u,q=L(0x18),text=L(0x48);
        net.call(0x56a780u,{},ecx+8u);
        net.call(0x56e5e0u,{},ecx+0x110u);
        net.p32(q,0);net.p32(q+4u,0);net.p32(q+8u,0);
        const auto bucket=[&](std::uint32_t i){return net.u32(net.u32(map+0x10u)+i*4u);};
        std::uint32_t node=0;
        if(net.u32(map)){std::uint32_t i=0;while(i<net.u32(map+4u)&&!bucket(i))++i;node=bucket(i);}
        while(node){
            const std::uint32_t c=net.u32(node),key=node+4u;
            net.call(0x56d3b0u,{},c);
            const std::uint32_t st=net.call(0x56b220u,{},c);
            if(!st)OR2_BD_ASSERT(0x60b004u,0x60b378u,0x10eu,0x5ea6b8u,0x60b01cu,0x60b368u)
            else if(st==3u){
                net.call(0x525000u,{text,0x16u},net.u32(net.call(0x56bdc0u,{L(0x10)},c))+0xcu);
                if(const std::uint32_t t=net.u32(L(0x10))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(L(0x10),0);}}
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b378u,0x118u,0x5ea764u},M(0)),0x60b01cu,0x60b3a4u,text});}
                net.p32(net.u32(net.call(0x56bdc0u,{L(0x14)},c))+8u,4u);
                if(const std::uint32_t t=net.u32(L(0x14))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(L(0x14),0);}}
                net.call(0x567ef0u,{net.u32(q+4u),key},q);}
            if(const std::uint32_t nx=net.u32(node+0xcu)){node=nx;continue;}
            const std::uint32_t h=net.call(0x525050u,{},key),n=net.u32(map+4u);
            node=0;
            for(std::uint32_t i=(h&(n-1u))+1u;i<n;++i)if(bucket(i)){node=bucket(i);break;}}
        while(net.u32(q+8u)){
            const std::uint32_t k=net.call(0x567dd0u,{},q);
            std::uint32_t p;
            do{p=net.call(0x5678c0u,{k},map);if(!p)OR2_BD_ASSERT(0x60b004u,0x60b378u,0x12au,0x627e10u,0x6255d5u,0x60b340u)}while(net.u8(0x85dea4u));
            if(const std::uint32_t c=net.u32(p))net.vcall(c,0,{1u});
            if(!net.u32(p+0xcu))net.call(0x525050u,{},p+4u);   // the next node is looked up and not used
            net.call(0x5683d0u,{p+4u},map);
            net.call(0x525000u,{text,0x16u},k);
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b004u,0x60b378u,0x133u,0x5ea764u},M(0)),0x60b01cu,0x60b320u,text});}
            net.call(0x5688e0u,{},q);}
        eax=net.call(0x568540u,{},q);return true;}
    case 0x5612a0u:{N::Frame L(net,0x60);const std::uint32_t data=a(0),size=a(1);   // a session's received datagram a0 / a1: idle past [628138] closes it (slot 0x1C, AL = 0); else counted (+10: 55E3B0 / 55E310 / 55E360), parsed (564610 / 5647C0; failure logged line 0x1B8); the first message handled by kind (3: 560DA0, 4: 5609B0, 0xD: 560F30, 0xE: 55F1E0 with the packet's 5644A0); when the packet is for this session (+C4) every message by kind (2: 55E840, 5: 55E980, 6: 560B40, 7: the +B0 timer, 9: 560B80, 0xA: 560CB0, 0xB: 55E510); handled ones restart +B0; a state 5 session 55FD80 refuses closes; AL = handled
        {const std::uint32_t e=net.call(0x565b50u,{},ecx+0x118u);float t;std::memcpy(&t,&e,4);
         if(t>net.f32(0x628138u)){net.vcall(ecx,0x1cu);eax=0;return true;}}
        bool ok=false;
        net.call(0x55e3b0u,{1u},ecx+0x10u);net.call(0x55e310u,{size},ecx+0x10u);net.call(0x55e360u,{size},ecx+0x10u);
        const std::uint32_t pk=L(0x24),m=L(0x5c);
        net.call(0x564610u,{},pk);
        if(net.call(0x5647c0u,{data,size},pk)&0xffu){
            net.p32(m,0);
            net.call(0x564c00u,{m},pk);
            if(net.u32(m)&&(net.call(0x564cf0u,{},net.u32(m))&0xffu)){
                switch(net.vcall(net.u32(m),4u)){
                case 3:ok=(net.call(0x560da0u,{m},ecx)&0xffu)!=0;break;
                case 4:ok=(net.call(0x5609b0u,{m,net.call(0x5644a0u,{},pk)},ecx)&0xffu)!=0;break;
                case 0xd:ok=(net.call(0x560f30u,{m,net.call(0x5644a0u,{},pk)},ecx)&0xffu)!=0;break;
                case 0xe:ok=(net.call(0x55f1e0u,{m,net.call(0x5644a0u,{},pk)},ecx)&0xffu)!=0;break;
                default:break;}
                if(ok){if(const std::uint32_t t=net.u32(m)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(t,0,{1u});}net.p32(m,0);}}
            if(net.u32(ecx+0xc4u)==net.call(0x5644a0u,{},pk)){
                do{
                    if(const std::uint32_t t=net.u32(m)){
                        switch(net.vcall(t,4u)){
                        case 2:ok=(net.call(0x55e840u,{m},ecx)&0xffu)!=0;break;
                        case 5:ok=(net.call(0x55e980u,{m},ecx)&0xffu)!=0;break;
                        case 6:ok=(net.call(0x560b40u,{m},ecx)&0xffu)!=0;break;
                        case 7:net.call(0x565af0u,{},ecx+0xb0u);ok=true;break;
                        case 9:ok=(net.call(0x560b80u,{m},ecx)&0xffu)!=0;break;
                        case 0xa:ok=(net.call(0x560cb0u,{m},ecx)&0xffu)!=0;break;
                        case 0xb:ok=(net.call(0x55e510u,{m},ecx)&0xffu)!=0;break;
                        default:break;}}
                }while(net.call(0x564c00u,{m},pk)&0xffu);}
            if(ok)net.call(0x565af0u,{},ecx+0xb0u);
            if(const std::uint32_t t=net.u32(m)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(t,0,{1u});}}
        else OR2_BD_ASSERT(0x6087e8u,0x6096c8u,0x1b8u,0x5ea6b8u,0x607f64u,0x60971cu)
        if(net.u32(ecx+0xc0u)==5u&&!(net.call(0x55fd80u,{},ecx)&0xffu))net.vcall(ecx,0x1cu);
        net.call(0x564660u,{},pk);
        eax=ok?1u:0u;return true;}
    case 0x5336c0u:{N::Frame L(net,0x60);const std::uint32_t msg=a(0);   // a listener's open answer a0: its session (534420) and stream (55C950); the typed id byte (type 3) picks the first listener of the +18 list in that state (5344D0); from the same session (534500 against 55E2E0) it moves to the listeners at the front (531CE0), every +C handler told (slot 4, again while [85DEA4]) and it leaves the +18 list (531B00 shift, 437A00 destroys the last, 52A190 shrinks); another session logged (line 0xF3); none found logged (line 0xFB)
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t sess=L(0x24),s=L(0x18);
        net.call(0x534420u,{sess},msg);
        net.call(0x55c950u,{s},net.u32(sess));
        const std::uint32_t st=net.u32(s);
        if((net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{L(0x12),8u},st)&0xffu)){
            bool found=false,stop=false;
            const std::uint32_t n=net.u32(ecx+0x20u);
            for(std::uint32_t i=0;i<n&&!found&&!stop;++i){
                const std::uint32_t li=net.u32(net.call(0x531aa0u,{i},ecx+0x18u));
                if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                if((net.call(0x5344d0u,{},li)&0xffu)==net.u8(L(0x12))){
                    const std::uint32_t mine=net.u32(net.call(0x55e2e0u,{L(0x20)},msg));
                    const bool same=net.u32(net.call(0x534500u,{L(0x1c)},li))==mine;
                    drop(L(0x1c),true);drop(L(0x20),true);
                    if(!same){OR2_BD_ASSERT(0x5ecb18u,0x5ecd98u,0xf3u,0x5ea6b8u,0x5ecb90u,0x5ecdf0u)stop=true;}
                    else{
                        net.call(0x534500u,{L(0x30)},li);
                        net.call(0x531ce0u,{net.u32(L(0x30)),0},ecx);
                        do{for(std::uint32_t k=0;k<net.u32(ecx+0x14u);++k){
                            if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                            net.vcall(net.u32(net.call(0x531a40u,{k},ecx+0xcu)),4u,{li});}
                        }while(net.u8(0x85dea4u));
                        const std::uint32_t v=ecx+0x18u,cnt=net.u32(ecx+0x20u);
                        if(i<cnt&&i+1u<=cnt){
                            const std::uint32_t d=net.u32(v);
                            net.call(0x531b00u,{d+i*4u,d+i*4u+4u,cnt-(i+1u)},v);
                            const std::uint32_t c2=net.u32(v+8u);
                            if(1u<c2){net.call(0x437a00u,{net.u32(v)+(c2-1u)*4u,1u},v);net.p32(v+8u,net.u32(v+8u)-1u);}
                            else{net.call(0x437a00u,{net.u32(v),c2},v);net.p32(v+8u,0);}
                            net.call(0x52a190u,{0},v);}
                        found=true;}}
                if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
            if(!found)OR2_BD_ASSERT(0x5ecb18u,0x5ecd98u,0xfbu,0x5ea6b8u,0x5ecb90u,0x5ecd50u)}
        drop(s,true);drop(sess,false);
        return true;}
    case 0x579e30u:{N::Frame L(net,0xb0);const std::uint32_t x=a(0),y=a(1);   // bignum extended Euclid: (u1, u2, u3) from (1, 0, a0) and (v1, v2, v3) from (0, 1, a1), stepped by the quotient u3 / v3 (579880) until v3 = 0; u3 negative flips all three; u1 / u2 / u3 into a2 / a3 / a4 when given: 0 or the error (cdecl)
        const std::uint32_t u1=L(0x30),u2=L(0x40),u3=L(0),v1=L(0x70),v2=L(0x60),v3=L(0x10),t1=L(0xa0),t2=L(0x90),t3=L(0x80),q=L(0x50),tmp=L(0x20);
        if((eax=net.call_list(0x574b50u,{u1,u2,u3,v1,v2,v3,t1,t2,t3,q,tmp,0})))return true;
        std::uint32_t e=0;
        [&]{
            net.call(0x576950u,{u1,1u});
            if((e=net.call(0x575dc0u,{x,u3})))return;
            net.call(0x576950u,{v2,1u});
            if((e=net.call(0x575dc0u,{y,v3})))return;
            while(net.u32(v3)){
                if((e=net.call(0x579880u,{u3,v3,q,0})))return;
                if((e=net.call(0x578e20u,{v1,q,tmp})))return;
                if((e=net.call(0x576a90u,{u1,tmp,t1})))return;
                if((e=net.call(0x578e20u,{v2,q,tmp})))return;
                if((e=net.call(0x576a90u,{u2,tmp,t2})))return;
                if((e=net.call(0x578e20u,{v3,q,tmp})))return;
                if((e=net.call(0x576a90u,{u3,tmp,t3})))return;
                if((e=net.call(0x575dc0u,{v1,u1})))return;
                if((e=net.call(0x575dc0u,{v2,u2})))return;
                if((e=net.call(0x575dc0u,{v3,u3})))return;
                if((e=net.call(0x575dc0u,{t1,v1})))return;
                if((e=net.call(0x575dc0u,{t2,v2})))return;
                if((e=net.call(0x575dc0u,{t3,v3})))return;}
            if(net.u32(u3+8u)==1u){net.call(0x576430u,{u1,u1});net.call(0x576430u,{u2,u2});net.call(0x576430u,{u3,u3});}
            if(a(2))net.call(0x5749f0u,{u1,a(2)});
            if(a(3))net.call(0x5749f0u,{u2,a(3)});
            if(a(4))net.call(0x5749f0u,{u3,a(4)});
            e=0;}();
        net.call_list(0x5747e0u,{u1,u2,u3,v1,v2,v3,t1,t2,t3,q,tmp,0});
        eax=e;return true;}
    case 0x578600u:{N::Frame L(net,0x90);const std::uint32_t x=a(0),y=a(1),out=a(2);   // bignum Karatsuba multiply: both split at half the smaller size (x0 / y0 low, trimmed; x1 / y1 high), x0y0, x1y1, (x1 + x0)(y1 + y0) - x0y0 - x1y1 shifted in; a2 = the sum: 0, else -2 for any failure (cdecl)
        std::int32_t h=net.i32(y);if(net.i32(x)<h)h=net.i32(x);h>>=1;
        const std::uint32_t x0=L(0x1c),x1=L(0x6c),y0=L(0x3c),y1=L(0x5c),t1=L(0x2c),x0y0=L(0x7c),x1y1=L(0x4c);
        std::uint32_t r=0xfffffffeu;
        const auto init=[&](std::uint32_t b,std::int32_t n){return net.call(0x574c10u,{b,std::uint32_t(n)})==0;};
        if(init(x0,h)){
         if(init(x1,net.i32(x)-h)){
          if(init(y0,h)){
           if(init(y1,net.i32(y)-h)){
            if(init(t1,h*2)){
             if(init(x0y0,h*2)){
              if(init(x1y1,h*2)){
                net.p32(x1,std::uint32_t(net.i32(x)-h));net.p32(y1,std::uint32_t(net.i32(y)-h));
                net.p32(y0,std::uint32_t(h));net.p32(x0,std::uint32_t(h));
                std::uint32_t xs=net.u32(x+0xcu),ys=net.u32(y+0xcu);
                {std::uint32_t xd=net.u32(x0+0xcu),yd=net.u32(y0+0xcu);
                 for(std::int32_t i=0;i<h;++i,xs+=4u,ys+=4u,xd+=4u,yd+=4u){net.p32(xd,net.u32(xs));net.p32(yd,net.u32(ys));}}
                {std::uint32_t d=net.u32(x1+0xcu);for(std::int32_t i=h;i<net.i32(x);++i,xs+=4u,d+=4u)net.p32(d,net.u32(xs));}
                {std::uint32_t d=net.u32(y1+0xcu);for(std::int32_t i=h;i<net.i32(y);++i,ys+=4u,d+=4u)net.p32(d,net.u32(ys));}
                for(const std::uint32_t b:{x0,y0}){std::int32_t n=net.i32(b);
                    while(n>0&&!net.u32(net.u32(b+0xcu)+std::uint32_t(n-1)*4u)){--n;net.p32(b,std::uint32_t(n));}
                    if(!n)net.p32(b+8u,0);}
                if(!net.call(0x578e20u,{x0,y0,x0y0})&&!net.call(0x578e20u,{x1,y1,x1y1})
                 &&!net.call(0x576a90u,{x1,x0,t1})&&!net.call(0x576a90u,{y1,y0,x0})
                 &&!net.call(0x578e20u,{t1,x0,t1})&&!net.call(0x575be0u,{x0y0,x1y1,x0})
                 &&!net.call(0x576a90u,{x0,t1,t1})&&!net.call(0x574c80u,{t1,std::uint32_t(h)})
                 &&!net.call(0x574c80u,{x1y1,std::uint32_t(h*2)})&&!net.call(0x575be0u,{x0y0,t1,t1})
                 &&!net.call(0x575be0u,{t1,x1y1,out}))r=0;
                net.call(0x574790u,{x1y1});}
              net.call(0x574790u,{x0y0});}
             net.call(0x574790u,{t1});}
            net.call(0x574790u,{y1});}
           net.call(0x574790u,{y0});}
          net.call(0x574790u,{x1});}
         net.call(0x574790u,{x0});}
        eax=r;return true;}
    case 0x56ffc0u:{N::Frame L(net,0x2b0);const std::uint32_t buf=a(0),len=a(1),start=a(2),pos=a(3),seqref=a(4),key=a(5),out=a(6),room=a(7),outlen=a(8);   // an encrypted packet opened: the header (slot 4 on a0 / a1 from *a3 = a2) gives the 16-bit sequence (+8, widened by 566450 against *a4) hashed (525C30 / 525BA0) into a 24-byte IV; the payload (a1 - *a3 bytes, at most a7) keyed with the 24-byte a5 (5665F0) must give a check (566500 over the header and payload, 566570) different from +C, then decrypts (566170 / 566080) into a6 / *a8: AL = it went; failures (lines 0x80 / 0x92 / 0xA6 / 0xB7) reset *a3 = a2 and *a8 = 0; ret 0x24
        net.p32(pos,start);net.p32(outlen,0);
        const auto fail=[&]{net.p32(pos,start);net.p32(outlen,0);};
        if(!(net.vcall(ecx,4u,{buf,len,net.u32(pos),pos})&0xffu)){
            OR2_BD_ASSERT(0x60d334u,0x60d490u,0x80u,0x5ea6b8u,0x60bbd4u,0x60d564u)
            fail();eax=0;return true;}
        const std::uint32_t h=L(0x14),iv=L(0x54),k=L(0x6c),c=L(0x20);
        net.call(0x525c30u,{},h);
        net.p32(L(0x24),0x18u);
        net.p32(L(0x28),net.u32(net.call(0x566450u,{seqref,net.u16(ecx+8u),0x10u},L(0x18))));
        const bool hashed=(net.call(0x525ba0u,{L(0x28),4u,iv,L(0x24)},h)&0xffu)!=0;
        const std::uint32_t data=buf+net.u32(pos),n=len-net.u32(pos);
        net.p32(outlen,n);
        if(n>room){
            OR2_BD_ASSERT(0x60d334u,0x60d490u,0x92u,0x5ea6b8u,0x60bbd4u,0x60d464u)
            fail();net.call(0x525b90u,{},h);eax=0;return true;}
        net.call(0x5665f0u,{key,0x18u},k);
        bool ok=hashed&&(net.call(0x566500u,{buf,net.call(0x56f5f0u,{},ecx)},k)&0xffu)&&(net.call(0x566500u,{data,net.u32(outlen)},k)&0xffu);
        net.p32(L(0x1c),8u);
        if(ok){ok=false;
            if(net.call(0x566570u,{L(0x4c),L(0x1c)},k)&0xffu){
                const std::uint32_t cnt=net.u32(L(0x1c));
                for(std::uint32_t i=0;i<cnt;++i)if(net.u8(ecx+0xcu+i)!=net.u8(L(0x4c)+i)){ok=true;break;}}}
        if(!ok){
            OR2_BD_ASSERT(0x60d334u,0x60d490u,0xa6u,0x5ea6b8u,0x60bbd4u,0x60d454u)
            fail();net.call(0x5664f0u,{},k);net.call(0x525b90u,{},h);eax=0;return true;}
        net.call(0x566170u,{},c);
        const bool done=(net.call(0x566080u,{key,0x18u,iv,data,out,outlen},c)&0xffu)!=0;
        if(!done){OR2_BD_ASSERT(0x60d334u,0x60d490u,0xb7u,0x5ea6b8u,0x60bbd4u,0x6080d4u)fail();}
        net.call(0x565f10u,{},c);net.call(0x5664f0u,{},k);net.call(0x525b90u,{},h);
        eax=done?1u:0u;return true;}
    case 0x5331b0u:{N::Frame L(net,0x60);const std::uint32_t msg=a(0);   // a listener open request a0: its session (534420) and stream (55C950) give two typed id bytes (type 3: listener id, request kind); the +C handlers are asked in turn (slot 8 with the sender's session key 5343F0 and the kind) until one returns a listener; found, the sender is added at the end (531CE0) and the listener mapped by the key (+24, 532D20); a refusal (line 0xC3) or a failed mapping (line 0xCF) answers the sender (532BD0 with the listener id)
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t sess=L(0x24),s=L(0x14),from=L(0x58),fs=L(0x10),key=L(0x30),li=L(0x1c);
        net.call(0x534420u,{sess},msg);
        net.call(0x55c950u,{s},net.u32(sess));
        const auto typed=[&](std::uint32_t at){const std::uint32_t st=net.u32(s);return (net.call(0x523580u,{3u},st)&0xffu)&&(net.call(0x523300u,{at,8u},st)&0xffu);};
        net.p32(from,0);
        if(typed(L(0x20))&&(net.p8(L(0x28),0),typed(L(0x28)))){
            net.call(0x55e2e0u,{from},msg);
            net.call(0x534500u,{fs},net.u32(from));
            const std::uint32_t f=net.u32(fs);if(f)net.p32(f+4u,net.u32(f+4u)+1u);
            net.call(0x5343f0u,{f,net.u32(L(0x20))},key);
            net.p32(li,0);
            for(std::uint32_t i=0;i<net.u32(ecx+0x14u)&&!net.u32(li);++i){
                const std::uint32_t r=net.u32(from);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                const std::uint32_t h=net.u32(net.call(0x531a40u,{i},ecx+0xcu));
                const std::uint32_t got=net.vcall(h,8u,{L(0x18),net.u32(L(0x28)),key,r});
                if(got!=li){
                    if(const std::uint32_t o=net.u32(li)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u))net.vcall(o,0,{1u});}
                    const std::uint32_t v=net.u32(got);net.p32(li,v);if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
                drop(L(0x18),true);}
            bool refuse=false;
            if(!net.u32(li)){OR2_BD_ASSERT(0x5ecb18u,0x5ecca8u,0xc3u,0x5ea6b8u,0x5ecb90u,0x5ecc88u)refuse=true;}
            else{
                const std::uint32_t r=net.u32(from);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                net.call(0x531ce0u,{r,1u},ecx);
                if(!(net.call(0x532d20u,{key,li},ecx+0x24u)&0xffu)){OR2_BD_ASSERT(0x5ecb18u,0x5ecca8u,0xcfu,0x5ea6b8u,0x5ecb90u,0x5eccfcu)refuse=true;}}
            if(refuse){const std::uint32_t r=net.u32(from);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.call(0x532bd0u,{net.u32(L(0x20)),r},ecx);}
            if(const std::uint32_t o=net.u32(li)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u))net.vcall(o,0,{1u});}
            net.call(0x55e5d0u,{},key);
            drop(fs,true);drop(from,true);}
        drop(s,true);drop(sess,false);
        return true;}
    case 0x55dd90u:{N::Frame L(net,0x50);   // the session manager's tick: the connections ticked (568A30); every session of the +1BC map: a live link (534500's 5274D0 = 0) is checked (5690A0 on +C: 0 logged line 0xB0; 2 drains its packets (55CC60) and 3 closes) and dead ones ticked (5615E0); sessions reaching state 4 (slot 0x10) are queued, then each queued session closed (slot 0x1C), unmapped (55D910) and its address dropped (55DC10's 567720); AL = 1
        const std::uint32_t self=ecx,q=L(0x24),map=ecx+0x1bcu,cur=L(0x14);
        net.p32(q,0);net.p32(q+4u,0);net.p32(q+8u,0);
        net.call(0x568a30u,{},self);
        const auto bucket=[&](std::uint32_t i){return net.u32(net.u32(map+0x10u)+i*4u);};
        const auto queue=[&]{net.call(0x55cf20u,{net.u32(q+4u),cur},q);};
        std::uint32_t node=0;
        if(net.u32(map)){std::uint32_t i=0;while(i<net.u32(map+4u)&&!bucket(i))++i;node=bucket(i);}
        while(node){
            const std::uint32_t s=net.u32(node);net.p32(cur,s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);
            const bool live=!(net.call(0x5274d0u,{},net.u32(net.call(0x534500u,{L(0x10)},s)))&0xffu);
            if(const std::uint32_t t=net.u32(L(0x10))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(L(0x10),0);}}
            if(live){
                switch(net.call(0x5690a0u,{s+0xcu},self)){
                case 0:OR2_BD_ASSERT(0x6083b8u,0x6087a0u,0xb0u,0x5ea6b8u,0x608408u,0x6087d4u)break;
                case 2:{std::uint32_t m;do{if(s)net.p32(s+4u,net.u32(s+4u)+1u);m=net.call(0x55cc60u,{s},self);}while(m);
                    if(net.vcall(s,0x10u)==4u)queue();break;}
                case 3:queue();break;
                default:break;}}
            else{
                if(s){net.p32(s+4u,net.u32(s+4u)+1u);net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
                net.call(0x5615e0u,{},s);
                if(net.vcall(s,0x10u)==4u)queue();}
            if(const std::uint32_t nx=net.u32(node+8u))node=nx;
            else{const std::uint32_t h=net.u32(net.u32(node+4u)+0x20u),n=net.u32(map+4u);
                node=0;for(std::uint32_t i=(h&(n-1u))+1u;i<n;++i)if(bucket(i)){node=bucket(i);break;}}
            if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}}
        while(net.u32(q+8u)){
            const std::uint32_t c=net.u32(net.call(0x55ced0u,{},q));
            if(c)net.p32(c+4u,net.u32(c+4u)+1u);
            const std::uint32_t r=net.u32(c+0xcu);net.p32(L(0x10),r);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.vcall(c,0x1cu);
            const std::uint32_t k=net.u32(L(0x10));
            if(k){net.p32(k+4u,net.u32(k+4u)+2u);net.p32(k+4u,net.u32(k+4u)-1u);if(!net.u32(k+4u))net.vcall(k,0,{1u});}
            net.p32(L(0x1c),k);
            net.call(0x55d910u,{L(0x1c)},map);
            if(k){net.p32(k+4u,net.u32(k+4u)-1u);if(!net.u32(k+4u))net.vcall(k,0,{1u});}
            net.call(0x567720u,{L(0x10)},net.call(0x55dc10u,{}));
            net.call(0x55d980u,{},q);
            if(const std::uint32_t t=net.u32(L(0x10))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(L(0x10),0);}}
            net.p32(c+4u,net.u32(c+4u)-1u);if(!net.u32(c+4u))net.vcall(c,0,{1u});}
        net.call(0x55d1b0u,{},q);
        eax=1u;return true;}
    case 0x57c700u:{N::Frame L(net,0x430);const std::uint32_t x=a(0),t=a(1),bbs=a(2);   // bignum a0 moved to the next prime (a2 = 1: also 3 mod 4) checked by a1 Miller-Rabin rounds (1..256, else -3; every round uses the table's prime a1): small values from the 616580 prime table, else a sieve of the residues mod the 255 small primes stepped by 2 (or 4) before each test (57C520): 0 or the error (cdecl)
        if(std::int32_t(t)<=0||std::int32_t(t)>0x100){eax=0xfffffffdu;return true;}
        const auto tab=[&](std::uint32_t i){return net.u32(0x616580u+i*4u);};
        net.p32(x+8u,0);
        const std::uint32_t d0=net.u32(net.u32(x+0xcu));
        if(net.i32(x)<=1&&d0<0x653u){
            for(std::int32_t i=0xfe;i>=0;--i){
                if(d0<tab(std::uint32_t(i)))continue;
                if(bbs!=1u){eax=net.call(0x576950u,{x,tab(std::uint32_t(i)+1u)});eax=0;return true;}
                if((tab(std::uint32_t(i)+1u)&3u)==3u)continue;
                for(std::uint32_t y=std::uint32_t(i)+1u;y<0x100u;++y)if((tab(y)&3u)==3u){net.call(0x576950u,{x,tab(y)});eax=0;return true;}}
            if(d0==1u){net.call(0x576950u,{x,2u});eax=0;return true;}}
        std::uint32_t step;
        if(bbs==1u){step=4u;const std::uint32_t lo=net.u32(net.u32(x+0xcu))&3u;
            if(lo!=3u&&(eax=net.call(0x576b00u,{x,lo+1u,x})))return true;}
        else{step=2u;
            if(net.i32(x)>0&&!(net.u8(net.u32(x+0xcu))&1u)&&(eax=net.call(0x576b00u,{x,1u,x})))return true;}
        const std::uint32_t res=L(0x28),b=L(0x14);
        for(std::uint32_t i=0;i<0xffu;++i)if((eax=net.call(0x5781c0u,{x,tab(i+1u),0,res+i*4u})))return true;
        if((eax=net.call(0x574b00u,{b})))return true;
        std::uint32_t e=0;
        for(;;){
            std::uint32_t dist=0;bool hit;
            for(;;){
                hit=false;dist+=step;
                for(std::uint32_t i=0;i<0xffu;++i){
                    std::uint32_t r=net.u32(res+i*4u)+step;
                    if(r>=tab(i+1u))r-=tab(i+1u);
                    net.p32(res+i*4u,r);
                    if(!r)hit=true;}
                if(!(hit&&dist<0x10000000u-step))break;}
            if((e=net.call(0x575c50u,{x,dist,x})))break;
            if(hit)continue;   // the distance ran out on a multiple: sieve again from here
            net.p32(L(0x10),0);net.p32(b+8u,0);
            for(std::uint32_t i=0;i<t;++i){
                for(std::int32_t k=0;k<net.i32(b+4u);++k)net.p32(net.u32(b+0xcu)+std::uint32_t(k)*4u,0);
                const std::uint32_t p=tab(t)&0xfffffffu;   // the table entry a1 every round (as the original)
                net.p32(net.u32(b+0xcu),p);net.p32(b,p?1u:0u);
                if((e=net.call(0x57c520u,{x,b,L(0x10)})))break;
                if(!net.u32(L(0x10)))break;}
            if(e)break;
            if(net.u32(L(0x10))==1u){e=0;break;}}
        if(const std::uint32_t dp=net.u32(b+0xcu)){
            for(std::int32_t k=0;k<net.i32(b);++k)net.p32(dp+std::uint32_t(k)*4u,0);
            net.call(0x580bc2u,{dp});}
        eax=e;return true;}
    case 0x560f30u:{N::Frame L(net,0x70);const std::uint32_t mp=a(0);   // a session's join answer *a0 (a reference): its header (564010) gives the sender's id (564C90), its address id (563B10), our id (563B20) and the time (56EE70); a new session (+C0 = 0) takes them when the local identity reads (55DC10's 566E60; logged line 0x3B9, else line 0x3C3) and opens if 55FB10 allows (state 3, 55EE30); an open one answers its own peer (+C4) by reopening, a reconnecting peer (same old ids) restarts (560170, 55FB10, logged line 0x404, identity read again: new ids, state 3, 55EF50; else line 0x414), other peers ignored: AL; ret 8
        const std::uint32_t m=net.u32(mp);
        if(m){net.p32(m+4u,net.u32(m+4u)+1u);net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}
        if(m)net.p32(m+4u,net.u32(m+4u)+1u);
        bool ok=false;
        const std::uint32_t hdr=L(0x10);net.p32(hdr,0);
        if(net.call(0x564010u,{hdr},m)&0xffu){
            const std::uint32_t h=net.u32(hdr);
            const std::uint32_t from=net.call(0x564c90u,{},h),addr=net.call(0x563b10u,{},net.u32(hdr)),mine=net.call(0x563b20u,{},net.u32(hdr)),when=net.call(0x56ee70u,{},net.u32(hdr));
            const std::uint32_t ident=L(0x58);
            const auto identity=[&]{net.call(0x5240c0u,{},ident);return (net.call(0x566e60u,{ecx+0xcu,ecx+8u,ident},net.call(0x55dc10u,{}))&0xffu)!=0;};
            const auto reopen=[&]{if(net.u32(ecx+0xc0u)!=3u){net.p32(ecx+0xc0u,3u);net.call(0x55ee30u,{1u},ecx);}};
            const std::uint32_t st=net.u32(ecx+0xc0u);
            if(!st){
                if(identity()){
                    net.p32(ecx+0xc4u,from);net.p32(ecx+0xc8u,addr);
                    {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x609620u,0x3b9u,0x5ea764u},M(0)),0x607f64u,0x609690u,from,addr});}
                    if(net.call(0x55fb10u,{},ecx)&0xffu){net.p32(ecx+0xc0u,3u);net.call(0x55ee30u,{1u},ecx);ok=true;}}
                else OR2_BD_ASSERT(0x6087e8u,0x609620u,0x3c3u,0x5ea6b8u,0x607f64u,0x609600u)}
            else{
                const std::uint32_t c4=net.u32(ecx+0xc4u),c8=net.u32(ecx+0xc8u);
                if(c4==from){reopen();if(c8!=addr||!when)net.p32(ecx+0xc8u,addr);ok=(net.call(0x55fb10u,{},ecx)&0xffu)!=0;}
                else if(c8==addr)ok=false;
                else if(c4!=mine||c8!=when)ok=true;
                else{
                    net.call(0x560170u,{},ecx);
                    if(net.call(0x55fb10u,{},ecx)&0xffu){
                        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x609620u,0x404u,0x5ea764u},M(0)),0x607f64u,0x609690u,net.u32(ecx+0xc4u),net.u32(ecx+0xc8u)});}
                        if(identity()){net.p32(ecx+0xc4u,from);net.p32(ecx+0xc8u,addr);net.p32(ecx+0xc0u,3u);net.call(0x55ef50u,{},ecx);ok=true;}
                        else OR2_BD_ASSERT(0x6087e8u,0x609620u,0x414u,0x5ea6b8u,0x607f64u,0x609600u)}}}}
        if(const std::uint32_t t=net.u32(hdr)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(hdr,0);}}
        if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x56e5e0u:{N::Frame L(net,0x5f0);   // the ping service's tick: every [5B0068] seconds (+20 timer) the +14 budget gets +8 * [5B0068] bytes (56F190); with entries in the +74 map and budget for a header (0x1C, 56F1D0), each entry due (no tries yet, or +30 past [6280F0]) gets a ping (address +4 hashed by 525B30 into a 570A90 writer with its id +40, encoded up to 0x530 bytes by 570AE0, failure logged line 0xD5) sent through +C (slot 0x10 to +20) while the budget lasts (56F1D0 / 56F1E0; tries +28, timer +30); entries tried 4 times are queued and then reported to their listener (+1C slot 4 with the entry's reference; found again by the 31-hash of their id) and erased (56E2F0)
        using driving::X87;
        const std::uint32_t self=ecx,map=ecx+0x74u,q=L(0x14),buf=L(0xa0);
        {const std::uint32_t e=net.call(0x565b50u,{},self+0x20u);float t;std::memcpy(&t,&e,4);
         if(t>net.f32(0x5b0068u)){
             const std::int32_t rate=net.i32(self+8u);
             X87 v=X87(rate);if(rate<0)v=v+X87(net.f32(0x628070u));
             v=v*X87(net.f32(0x5b0068u));
             net.call(0x56f190u,{std::uint32_t(driving::x87_ftol64(v))},net.u32(self+0x14u));
             net.call(0x565af0u,{},self+0x20u);}}
        if(net.i32(map)<=0||!(net.call(0x56f1d0u,{0x1cu},net.u32(self+0x14u))&0xffu))return true;
        net.p32(q,0);net.p32(q+4u,0);net.p32(q+8u,0);
        bool stop=false;
        net.p32(L(0x24),net.call(0x56d9a0u,{},map));
        while(const std::uint32_t node=net.u32(L(0x24))){
            if(!(net.call(0x56f1d0u,{0x1cu},net.u32(self+0x14u))&0xffu)||stop)break;
            const std::uint32_t id=net.u32(node+0x40u);net.p32(L(0x10),id);
            bool due=true;
            if(net.u32(node+0x28u)){const std::uint32_t e=net.call(0x565b50u,{},node+0x30u);float t;std::memcpy(&t,&e,4);due=t>net.f32(0x6280f0u);}
            if(due){
                if(net.u32(node+0x28u)>=4u)net.call(0x569690u,{net.u32(q+4u),L(0x10)},q);
                else{
                    net.call(0x5240d0u,{node+4u},L(0x30));
                    net.p32(L(0x10),0);net.p32(L(0x2c),0);
                    net.call(0x525b30u,{L(0x30),8u,0,L(0x2c),L(0x20),4u});
                    const std::uint32_t w=L(0x38);
                    net.call(0x570a90u,{net.u32(L(0x20)),id},w);
                    do{if(!(net.call(0x570ae0u,{buf,0x530u,net.u32(L(0x10)),L(0x10)},w)&0xffu))OR2_BD_ASSERT(0x60caa8u,0x60ce70u,0xd5u,0x627e10u,0x6255d5u,0x60ce98u)}while(net.u8(0x85dea4u));
                    if(net.call(0x56f1d0u,{net.u32(L(0x10))+0x1cu},net.u32(self+0x14u))&0xffu){
                        net.vcall(net.u32(self+0xcu),0x10u,{node+0x20u,buf,net.u32(L(0x10))});
                        net.p32(node+0x28u,net.u32(node+0x28u)+1u);
                        net.call(0x565af0u,{},node+0x30u);
                        net.call(0x56f1e0u,{net.u32(L(0x10))+0x1cu},net.u32(self+0x14u));}
                    else stop=true;}}
            net.call(0x56da30u,{L(0x24)},map);}
        while(net.u32(q+8u)){
            const std::uint32_t e=L(0x60);
            net.call(0x56dea0u,{},e);
            const std::uint32_t k=net.call(0x569ef0u,{},q);
            if(net.u32(map)){
                std::uint32_t h=net.u8(k);for(std::uint32_t i=1;i<4u;++i)h=h*0x1fu+net.u8(k+i);
                for(std::uint32_t n=net.u32(net.u32(map+0x10u)+(h&(net.u32(map+4u)-1u))*4u);n;n=net.u32(n+0x44u))
                    if(net.u32(k)==net.u32(n+0x40u)){net.call(0x56db00u,{n},e);break;}}
            const std::uint32_t r=net.u32(e);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
            net.vcall(net.u32(e+0x1cu),4u,{r});
            net.call(0x56e2f0u,{net.call(0x569ef0u,{},q)},map);
            net.call(0x569f60u,{},q);
            net.call(0x567c70u,{},e);}
        for(std::uint32_t n=net.u32(q);n;){const std::uint32_t nx=net.u32(n+4u);net.call(0x523200u,{n});n=nx;net.p32(q,n);}
        return true;}
    case 0x569b30u:{N::Frame L(net,0x600);const std::uint32_t r=a(0);   // a NAT probe sent for the record a0 (+10 asserted, line 0x1DB; a record counting against the +4 budget (+1C) needs room for a header): its timer (+18) and count (+14) advance; a 56F290 writer {kind 0xA, the +8 peer's 524370 id, both peers' addresses (+4 / +8, 56F230)} gets our identity (5691E0 with its +14 / +1C) and the key (56F300), is encoded up to 0x530 bytes (56F370, failure logged line 0x1FA) and sent to our first address (+8 vector, 4339A0) through the +14 socket (slot 0x10); short sends logged (line 0x203, AL = 0), others logged with the three addresses (line 0x210): AL; ret 4
        do{if(!net.u32(ecx+0x10u))OR2_BD_ASSERT(0x60b604u,0x60b6a8u,0x1dbu,0x627e10u,0x6255d5u,0x60b704u)}while(net.u8(0x85dea4u));
        if(net.u8(r+0x1cu)&&!(net.call(0x56f1d0u,{0x1cu},net.u32(ecx+4u))&0xffu)){eax=0;return true;}
        net.call(0x566480u,{},r+0x18u);
        net.p32(r+0x14u,net.u32(r+0x14u)+1u);
        const std::uint32_t a1=net.u32(r+4u);if(a1)net.p32(a1+4u,net.u32(a1+4u)+1u);
        const std::uint32_t a2=net.u32(r+8u);if(a2)net.p32(a2+4u,net.u32(a2+4u)+1u);
        bool ok=true;
        const std::uint32_t id=net.call(0x524370u,{},a2);
        const std::uint32_t ad1=L(0x1c),ad2=L(0x24),w=L(0x54),buf=L(0xcc);
        net.call(0x524ea0u,{a1+0x14u},ad1);
        net.call(0x524ea0u,{a2+0x14u},ad2);
        net.p8(L(0x13),0xau);
        net.call(0x56f290u,{L(0x13),id,ad1,ad2},w);
        net.call(0x5691e0u,{id,w+0x14u,w+0x1cu,L(0x78)},ecx);
        net.call(0x56f300u,{L(0x78),0xau},w);
        net.p32(L(0x18),0);
        do{if(!(net.call(0x56f370u,{buf,0x530u,0,L(0x18)},w)&0xffu))OR2_BD_ASSERT(0x60b604u,0x60b6a8u,0x1fau,0x627e10u,0x6255d5u,0x5ed400u)}while(net.u8(0x85dea4u));
        if(net.u8(r+0x1cu))net.call(0x56f1e0u,{net.call(0x56f500u,{},w)+0x1cu},net.u32(ecx+4u));
        const std::uint32_t to=net.call(0x4339a0u,{0},ecx+8u);
        if(net.vcall(net.u32(ecx+0x14u),0x10u,{to,buf,net.u32(L(0x18))})!=net.u32(L(0x18))){
            OR2_BD_ASSERT(0x60b604u,0x60b6a8u,0x203u,0x5ea6b8u,0x5ecfb0u,0x60b5e4u)
            ok=false;}
        else{
            net.call(0x525000u,{L(0xb4),0x16u},net.call(0x4339a0u,{0},ecx+8u));
            net.call(0x525000u,{L(0x84),0x16u},w+0x1cu);
            net.call(0x525000u,{L(0x9c),0x16u},w+0x14u);
            N::Frame M(net,0x10);
            net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60b6a8u,0x210u,0x5ea764u},M(0)),0x5ecfb0u,0x60b680u,L(0xb4),L(0x84),L(0x9c)});}
        net.call(0x569350u,{},w);
        net.call(0x524cf0u,{},ad2);net.call(0x524cf0u,{},ad1);
        if(a2){net.p32(a2+4u,net.u32(a2+4u)-1u);if(!net.u32(a2+4u))net.vcall(a2,0,{1u});}
        if(a1){net.p32(a1+4u,net.u32(a1+4u)-1u);if(!net.u32(a1+4u))net.vcall(a1,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x56fc10u:{N::Frame L(net,0x2c0);const std::uint32_t buf=a(0),end=a(1),start=a(2),pos=a(3),seqref=a(4),key=a(5),src=a(6),n=a(7);   // an encrypted packet written into a0 (room a1) from *a3 = a2: the header (slot 0), the a7 bytes of a6 padded to 8 with 01 bytes and encrypted in place (565F20 with the 24-byte key a5 and an IV hashed (525C30 / 525BA0) from the 16-bit sequence (+8, widened by 566450 against *a4)); the check over header and payload (5665F0, 566500, 566570) goes into +C and the header is written again; *a3 = the end (failures: no room logged line 0x3D, check line 0x57, *a3 = a2; a header pass that moves logged line 0x60): AL = it went; ret 0x20
        const std::uint32_t pad=((n+7u)&~7u)-n,total=n+pad;
        net.p32(L(0x18),total);
        net.p32(pos,start);
        net.p32(L(0x2c),8u);
        bool ok=(net.vcall(ecx,0,{buf,end,start,pos})&0xffu)!=0;
        const std::uint32_t p=buf+net.u32(pos);
        const std::uint32_t endpos=net.u32(pos)+total;
        const std::uint32_t h=L(0x14),c=L(0x1c),k=L(0x74),iv=L(0x5c);
        net.call(0x525c30u,{},h);
        net.p32(L(0x30),0x18u);
        net.p32(L(0x28),net.u32(net.call(0x566450u,{seqref,net.u16(ecx+8u),0x10u},L(0x38))));
        ok=ok&&(net.call(0x525ba0u,{L(0x28),4u,iv,L(0x30)},h)&0xffu);
        if(end-net.u32(pos)<total){
            OR2_BD_ASSERT(0x60d334u,0x60d358u,0x3du,0x5ea6b8u,0x60bbd4u,0x60d420u)
            net.p32(pos,start);net.call(0x525b90u,{},h);eax=0;return true;}
        net.movs(p,src,n);
        for(std::uint32_t i=0;i<pad;++i)net.p8(p+n+i,1u);
        net.call(0x566170u,{},c);
        const bool enc=ok&&(net.call(0x565f20u,{key,0x18u,iv,p,p,L(0x18)},c)&0xffu);
        net.call(0x5665f0u,{key,0x18u},k);
        ok=enc&&(net.call(0x566500u,{buf,net.call(0x56f5f0u,{},ecx)},k)&0xffu)&&(net.call(0x566500u,{p,net.u32(L(0x18))},k)&0xffu);
        if(!(net.call(0x566570u,{ecx+0xcu,L(0x2c)},k)&0xffu)){
            OR2_BD_ASSERT(0x60d334u,0x60d358u,0x57u,0x5ea6b8u,0x60bbd4u,0x60d320u)
            net.p32(pos,start);
            net.call(0x5664f0u,{},k);net.call(0x565f10u,{},c);net.call(0x525b90u,{},h);eax=0;return true;}
        ok=ok&&(net.vcall(ecx,0,{buf,end,start,pos})&0xffu);
        do{if(net.u32(pos)+buf!=p)OR2_BD_ASSERT(0x60d334u,0x60d358u,0x60u,0x627e10u,0x6255d5u,0x60d304u)}while(net.u8(0x85dea4u));
        net.p32(pos,ok?endpos:start);
        net.call(0x5664f0u,{},k);net.call(0x565f10u,{},c);net.call(0x525b90u,{},h);
        eax=ok?1u:0u;return true;}
    case 0x571a40u:{N::Frame L(net,0xa0);const std::uint32_t in=a(0),inlen=a(1),out=a(2),outlen=a(3),prng=a(4),wprng=a(5),key=a(6);   // a hash a0 / a1 signed with the private key a6 (ElGamal in its group: random k from the PRNG a4 / a5 (descriptor table 85EBE4), r = g^k mod p, s = k^-1 (m - x r) mod (p - 1) / 2), r and s written big-endian with their sizes after the 57CE20 kind 2 header into a2 (*a3 in: room, out: length); 0, 6 (no room), 9 (short random), 0xF (not private), 0x12 (bad group) or the mapped error (cdecl)
        if(!in)net.call(0x536d60u,{0x734398u,0x734350u,0x144u});
        if(!out)net.call(0x536d60u,{0x7343f0u,0x7343a8u,0x145u});
        if(!outlen)net.call(0x536d60u,{0x734448u,0x734400u,0x146u});
        if(!key)net.call(0x536d60u,{0x7344a0u,0x734458u,0x147u});
        if(net.u32(key+4u)){eax=0xfu;return true;}
        if((eax=net.call(0x57cdf0u,{wprng})))return true;
        {std::int32_t rows=0;for(std::uint32_t row=0x60d668u;;){row+=0x10u;++rows;if(!net.u32(row))break;}
         const std::int32_t g=net.i32(key);if(g<0||g>=rows){eax=0x12u;return true;}}
        const std::uint32_t grp=net.u32(key)*0x10u+0x60d668u,size=net.u32(grp);
        const std::uint32_t buf=net.call(0x5231d0u,{0x208u});
        const std::uint32_t ra=L(0x24),rb=L(0x44),k=L(0x34),m=L(0x74),p=L(0x64),g=L(0x84),p1=L(0x14),tmp=L(0x54);
        std::uint32_t r=0;
        [&]{
            if(net.call(net.u32(0x85ebe4u+wprng*0x28u),{buf,size,prng})!=size){r=9u;return;}
            std::uint32_t e=net.call_list(0x574b50u,{ra,rb,k,m,p,g,p1,tmp,0});
            const auto step=[&](std::uint32_t v){if(v){e=v;r=net.call(0x574700u,{v});}return v!=0;};
            if(step(e))return;
            if(step(net.call(0x576730u,{m,in,inlen}))||step(net.call(0x576730u,{k,buf,net.u32(grp)}))
             ||step(net.call(0x576650u,{g,net.u32(grp+8u),0x40u}))||step(net.call(0x576650u,{p,net.u32(grp+0xcu),0x40u}))
             ||step(net.call(0x576b00u,{p,1u,p1}))||step(net.call(0x575e30u,{p1,p1}))
             ||step(net.call(0x57c330u,{g,k,p,ra}))||step(net.call(0x57c2f0u,{k,p1,k}))
             ||step(net.call(0x57a380u,{ra,key+8u,p1,tmp}))||step(net.call(0x57a840u,{m,tmp,p1,tmp}))
             ||step(net.call(0x57a380u,{k,tmp,p1,rb})))return;
            if(net.call(0x575030u,{ra})+net.call(0x575030u,{rb})+0xcu>net.u32(outlen)){r=6u;return;}
            const std::uint32_t la=net.call(0x575030u,{ra});
            net.p32(out+4u,la);
            if(step(net.call(0x579480u,{ra,out+8u})))return;
            const std::uint32_t lb=net.call(0x575030u,{rb});
            net.p32(out+la+8u,lb);
            if(step(net.call(0x579480u,{rb,out+la+0xcu})))return;
            const std::uint32_t total=la+0xcu+lb;
            if(net.u32(outlen)<total){r=6u;return;}
            net.call(0x57ce20u,{out,1u,2u});
            net.p32(outlen,total);
            r=0;}();
        net.call_list(0x5747e0u,{tmp,p1,g,p,m,k,rb,ra,0});
        net.call(0x523200u,{buf});
        eax=r;return true;}
    case 0x56a780u:{N::Frame L(net,0x100);   // the NAT probe manager's tick: past [6282B8] (+30 timer) 569980 runs; every record of the +18 map: a running one (+1C) past [6282D4] (+20) times out (logged with the peer's address, line 0x115); else every [6280F0] seconds (+18) by state: 1 with more than 3 tries switches to state 2 and probes (569B30) when the peer's address is public (56F230, 570AC0, 524D50) and +10 is set (line 0x127), otherwise fails (line 0x130), with up to 3 tries 56A2F0 retries (line 0x137); 2 fails after 5 tries (line 0x141) else probes again (line 0x147); others assert (line 0x14E); failed records are told (569860 with their peer) and erased (56A040)
        const std::uint32_t self=ecx,map=ecx+0x18u,q=L(0x10),text=L(0x98);
        {const std::uint32_t e=net.call(0x565b50u,{},self+0x30u);float t;std::memcpy(&t,&e,4);if(t>net.f32(0x6282b8u))net.call(0x569980u,{},self);}
        net.p32(q,0);net.p32(q+4u,0);net.p32(q+8u,0);
        const auto bucket=[&](std::uint32_t i){return net.u32(net.u32(map+0x10u)+i*4u);};
        std::uint32_t node=0;
        if(net.u32(map)){std::uint32_t i=0;while(i<net.u32(map+4u)&&!bucket(i))++i;node=bucket(i);}
        net.p32(L(0x24),node);
        const auto fail=[&](std::uint32_t r){const std::uint32_t p=net.u32(r+8u);if(p)net.p32(p+4u,net.u32(p+4u)+1u);
            net.call(0x569860u,{p},r);net.call(0x569690u,{net.u32(q+4u),r+0x30u},q);};
        const auto older=[&](std::uint32_t fn,std::uint32_t at,std::uint32_t lim){const std::uint32_t e=net.call(fn,{},at);float t;std::memcpy(&t,&e,4);return t>net.f32(lim);};
        while(const std::uint32_t r=net.u32(L(0x24))){
            if(net.u8(r+0x1cu)&&older(0x565b30u,r+0x20u,0x6282d4u)){
                net.call(0x525000u,{text,0x64u},net.u32(r+8u)+0x14u);
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60b91cu,0x115u,0x5ea6b8u},M(0)),0x5ecfb0u,0x60b948u,text});}
                fail(r);}
            else if(older(0x5664c0u,r+0x18u,0x6280f0u)){
                switch(net.u32(r)){
                case 1:
                    if(net.u32(r+0x14u)<=3u){OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x137u,0x5ea764u,0x5ecfb0u,0x60b824u)net.call(0x56a2f0u,{r},self);}
                    else if((net.call(0x524d50u,{},net.call(0x570ac0u,{},net.u32(r+8u)+0x14u))&0xffu)&&net.u32(self+0x10u)){
                        OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x127u,0x5ea764u,0x5ecfb0u,0x60b898u)
                        net.p32(r+0x14u,0);net.p32(r,2u);net.call(0x569b30u,{r},self);}
                    else{OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x130u,0x5ea764u,0x5ecfb0u,0x60b850u)fail(r);}
                    break;
                case 2:{const std::uint32_t n=net.u32(r+0x14u);net.p32(r+0x14u,n+1u);
                    if(n>4u){OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x141u,0x5ea764u,0x5ecfb0u,0x60b8e4u)fail(r);}
                    else{OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x147u,0x5ea764u,0x5ecfb0u,0x60b8bcu)net.call(0x569b30u,{r},self);}
                    break;}
                default:
                    while(net.u8(0x85dea4u)){}   // the original spins while the assert-break flag is set
                    do{OR2_BD_ASSERT(0x60b604u,0x60b91cu,0x14eu,0x627e10u,0x6255d5u,0x60b90cu)}while(net.u8(0x85dea4u));
                    break;}}
            net.call(0x569400u,{L(0x24)},map);}
        while(net.u32(q+8u)){net.call(0x56a040u,{net.call(0x569ef0u,{},q)},map);net.call(0x569f60u,{},q);}
        for(std::uint32_t n=net.u32(q);n;){const std::uint32_t nx=net.u32(n+4u);net.call(0x523200u,{n});n=nx;net.p32(q,n);}
        return true;}
    case 0x531300u:{N::Frame L(net,0x60);const std::uint32_t cfg=a(0);   // the network service started with the settings a0 (copied to +4, 5308A0): refused while running (+A0, set to -2, logged line 0x27); the socket bound on the asked port (52FB40, logged line 0x2F; none: +A0 = -4); the +8 throttle (5653F0, slot 4(1), slot 0xC(port)) and the +30 key pair (5656B0 / 565940) made once; a host (+4 set) goes to state 1 with a 534290 announcer (+AC) started on 52FC70's address (534360); a client goes to state 2 with the +1C address list (asserted, line 0x50) turned into a 5248E0 peer set (+2C) and a 55DCB0 session manager (+4C, 0x1E0 bytes): AL = started; ret 4
        if(net.u32(ecx+0xa0u)){
            net.p32(ecx+0xa0u,0xfffffffeu);
            OR2_BD_ASSERT(0x5ec440u,0x5ec8a0u,0x27u,0x5ea6b8u,0x5ec850u,0x5ec8e4u)
            eax=0;return true;}
        net.call(0x5308a0u,{cfg},ecx+4u);
        const std::uint32_t port=net.call(0x52fb40u,{net.u16(cfg+2u)},ecx);
        {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ec440u,0x5ec8a0u,0x2fu,0x5ea764u},M(0)),0x5ec850u,0x5ec87cu,net.u16(cfg+2u),port&0xffffu});}
        if(!std::uint16_t(port)){net.p32(ecx+0xa0u,0xfffffffcu);eax=0;return true;}
        if(!net.u32(ecx+8u)){std::uint32_t t=net.call(0x5231d0u,{8u});if(t)t=net.call(0x5653f0u,{},t);net.p32(ecx+8u,t);net.vcall(t,4u,{1u});}
        net.p16(ecx+6u,port);
        net.vcall(net.u32(ecx+8u),0xcu,{port});
        if(!net.u32(ecx+0x30u)){std::uint32_t k=net.call(0x5231d0u,{0x2cu});if(k)k=net.call(0x5656b0u,{},k);net.p32(ecx+0x30u,k);net.call(0x565940u,{},k);}
        if(net.u8(ecx+4u)){
            net.p32(ecx+0xa0u,1u);net.p32(ecx+0xbcu,0);net.p32(ecx+0xc0u,0);
            std::uint32_t an=net.call(0x5231d0u,{0x38u});if(an)an=net.call(0x534290u,{},an);
            net.p32(ecx+0xacu,an);
            const std::uint32_t at=net.u32(net.call(0x52fc70u,{net.u32(ecx+0xc0u),net.u32(ecx+0x28u)},ecx+0xcu));
            net.call(0x534360u,{at},net.u32(ecx+0xacu));
            eax=1u;return true;}
        net.p32(ecx+0xa0u,2u);
        do{if(!net.u32(ecx+0x24u))OR2_BD_ASSERT(0x5ec440u,0x5ec8a0u,0x50u,0x627e10u,0x6255d5u,0x5ec7e0u)}while(net.u8(0x85dea4u));
        const std::uint32_t v=L(0x2c),ad=L(0x18),any=L(0x24),w=L(0x18);
        net.p32(v,0);net.p32(v+4u,0);net.p32(v+8u,0);
        for(std::uint32_t i=0;i<net.u32(ecx+0x24u);++i){
            net.call(0x524ec0u,{net.call(0x494370u,{i},ecx+0x1cu),net.u16(ecx+6u)},ad);
            if(net.u32(v+8u)==net.u32(v+4u))net.call(0x524770u,{1u},v);
            if(const std::uint32_t slot=net.u32(v)+net.u32(v+8u)*8u)net.call(0x524ea0u,{ad},slot);
            net.p32(v+8u,net.u32(v+8u)+1u);
            net.call(0x524cf0u,{},ad);}
        net.call(0x524e80u,{},any);
        std::uint32_t set=net.call(0x5231d0u,{0x28u});
        if(set)set=net.call(0x5248e0u,{v,any,1u},set);
        if(const std::uint32_t o=net.u32(ecx+0x2cu)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(ecx+0x2cu))net.vcall(net.u32(ecx+0x2cu),0,{1u});}
        net.p32(ecx+0x2cu,set);if(set)net.p32(set+4u,net.u32(set+4u)+1u);
        std::uint32_t mgr=net.call(0x5231d0u,{0x1e0u});
        bool made=false;
        if(mgr){
            net.p32(w,0);net.p32(w+4u,0);net.p32(w+8u,0);made=true;
            const std::uint32_t ps=net.u32(ecx+0x2cu);if(ps)net.p32(ps+4u,net.u32(ps+4u)+1u);
            mgr=net.call(0x55dcb0u,{net.u32(ecx+8u),ps,ecx+0x34u,net.u32(ecx+0x30u),w},mgr);}
        net.p32(ecx+0x4cu,mgr);
        if(made)net.call(0x433a00u,{},w);
        net.call(0x524cf0u,{},any);
        net.call(0x433a00u,{},v);
        eax=1u;return true;}
    case 0x5647c0u:{N::Frame L(net,0x80);const std::uint32_t data=a(0),len=a(1);   // a datagram a0 / a1 parsed: the 4-byte header into +18 (525B30), then at most 100 messages by kind (564CA0): 1 skips a byte, 2..7 / 9..11 / 13 / 14 make their message (562E10, 563610, 563800, 564ED0, 564230, 5642D0, 564360, 5643F0, 564440, 563ED0, 5641E0) read by its slot 0xC and appended to +4 (564510; a bad read logged line 0x95 stops), kinds 8 / 12 logged (lines 0x76 / 0x6C), unknown ones logged (line 0x84) and stop: AL = all read; ret 8
        net.p32(L(0xc),0);
        bool ok=len>4u&&(net.call(0x525b30u,{data,len,0,L(0xc),ecx+0x18u,4u})&0xffu);
        static const std::uint32_t make[15][2]={{0,0},{0,0},{0x1cu,0x562e10u},{0x2cu,0x563610u},{0x28u,0x563800u},{0x28u,0x564ed0u},{0x14u,0x564230u},{0x14u,0x5642d0u},
            {0,0},{0x14u,0x564360u},{0x14u,0x5643f0u},{0x14u,0x564440u},{0,0},{0x1cu,0x563ed0u},{0x14u,0x5641e0u}};
        std::uint32_t pos=net.u32(L(0xc)),count=0;
        const std::uint32_t mref=L(0x74);
        while(pos<len&&ok&&count<100u){
            net.p32(mref,0);
            const std::uint32_t kind=net.call(0x564ca0u,{data+pos,len-pos});
            std::uint32_t m=0;
            if(kind==1u)++pos;
            else if(kind==8u)OR2_BD_ASSERT(0x609fd8u,0x60a068u,0x76u,0x5ea6b8u,0x609d78u,0x60a0e4u)
            else if(kind==12u)OR2_BD_ASSERT(0x609fd8u,0x60a068u,0x6cu,0x5ea6b8u,0x609d78u,0x60a104u)
            else if(kind>=2u&&kind<=14u){
                m=net.call(0x5231d0u,{make[kind][0]});
                if(m)m=net.call(make[kind][1],{},m);
                net.p32(mref,m);
                if(m){
                    net.p32(m+4u,net.u32(m+4u)+1u);
                    net.p32(L(0x18),0);
                    ok=(net.vcall(m,0xcu,{data+pos,len-pos,L(0x18)})&0xffu)!=0;
                    if(ok){pos+=net.u32(L(0x18));net.call(0x564510u,{net.u32(ecx+8u),mref},ecx+4u);}
                    else OR2_BD_ASSERT(0x609fd8u,0x60a068u,0x95u,0x5ea6b8u,0x609d78u,0x60a0b4u)}}
            else{ok=false;OR2_BD_ASSERT(0x609fd8u,0x60a068u,0x84u,0x5ea6b8u,0x609d78u,0x60a0d0u)}
            ++count;
            if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}}
        eax=ok?1u:0u;return true;}
    case 0x561e10u:{N::Frame L(net,0x70);const std::uint32_t ack=a(0),rtt=a(1);   // the reliable channel's acknowledgement a0 (a reference): its 16-bit sequence (564D60, widened against +0 by 566450; beyond +4 logged line 0xDE, before +0 ignored) gives *a1 = the round trip of a once-sent message (5664C0) else 0; the window +610 = its 564D90, +614 = the bytes still in flight after it (size * sends); messages up to it are released (their timers reset, 5664A0); each acknowledged range after it (564D80 list, offsets from the sequence) marks its messages acknowledged (+A, timer restarted) and counts duplicate acks (+9) for the missing ones before it (a missed one already resent restarts its timer when it reads 0); 561C60 gets the acknowledged byte count; +0 = the sequence; AL = 1; ret 8
        const auto slot=[&](std::int32_t s){return ecx+0x10u+(std::uint32_t(s)&0x7fu)*12u;};
        net.call(0x566450u,{ecx,net.call(0x564d60u,{},ack)&0xffffu,0x10u},L(0x10));
        const std::int32_t seq=net.i32(L(0x10));
        if(seq>net.i32(ecx+4u)-1)OR2_BD_ASSERT(0x6097c4u,0x609888u,0xdeu,0x5ea6b8u,0x609838u,0x6098e8u)
        if(seq>=net.i32(ecx)){
            {const std::uint32_t sl=ecx+0x10u+std::uint32_t(seq%128)*12u;
             if(net.u32(sl)&&net.u8(sl+8u)==1u)net.p32(rtt,net.call(0x5664c0u,{},sl+4u));else net.p32(rtt,0);}
            net.p32(ecx+0x610u,net.call(0x564d90u,{},ack));net.p32(ecx+0x614u,0);
            {std::int32_t cur=seq+1;
             for(std::uint32_t k=0;k<0x80u;++k,++cur){const std::uint32_t sl=slot(cur),m=net.u32(sl);if(!m)break;
                net.p32(ecx+0x614u,net.u32(ecx+0x614u)+net.vcall(m,0x10u)*net.u8(sl+8u));}}
            std::uint32_t acked=0;
            for(std::int32_t cur=net.i32(ecx)+1;cur<=seq;++cur){
                const std::uint32_t sl=slot(cur);
                acked+=net.vcall(net.u32(sl),0x10u);
                if(const std::uint32_t m=net.u32(sl)){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u)&&net.u32(sl))net.vcall(net.u32(sl),0,{1u});}
                net.p32(sl,0);
                net.call(0x5664a0u,{},sl+4u);}
            const std::uint32_t list=net.call(0x564d80u,{},ack);
            std::int32_t next=seq+1;
            while(net.u32(list+8u)){
                const std::uint32_t r=net.call(0x5616d0u,{},list);
                const std::int32_t first=seq+net.i32(r),last=seq+net.i32(r+4u);
                for(std::int32_t cur=next;cur<=last;++cur){
                    const std::uint32_t sl=slot(cur);
                    do{if(!net.u32(sl))OR2_BD_ASSERT(0x6097c4u,0x609888u,0x12du,0x627e10u,0x6255d5u,0x609874u)}while(net.u8(0x85dea4u));
                    if(cur<first){
                        net.p8(sl+9u,net.u8(sl+9u)+1u);
                        if(net.u8(sl+0xau)){net.p8(sl+0xau,0);
                            const std::uint32_t e=net.call(0x5664c0u,{},sl+4u);float t;std::memcpy(&t,&e,4);
                            if(t==net.f32(0x619a34u))net.call(0x566480u,{},sl+4u);}}
                    else{net.p8(sl+0xau,1u);net.call(0x566480u,{},sl+4u);acked+=net.vcall(net.u32(sl),0x10u);}}
                next=last+1;
                if(const std::uint32_t n=net.u32(list)){
                    net.p32(list,net.u32(n+8u));
                    if(n==net.u32(list+4u))net.p32(list+4u,net.u32(n+0xcu));else net.p32(net.u32(n+8u)+0xcu,net.u32(n+0xcu));
                    net.call(0x523200u,{n});
                    net.p32(list+8u,net.u32(list+8u)-1u);}}
            if(ack)net.p32(ack+4u,net.u32(ack+4u)+1u);
            net.call(0x561c60u,{ack,acked},ecx);
            net.p32(ecx,std::uint32_t(seq));}
        if(ack){net.p32(ack+4u,net.u32(ack+4u)-1u);if(!net.u32(ack+4u))net.vcall(ack,0,{1u});}
        eax=1u;return true;}
    case 0x56a2f0u:{N::Frame L(net,0x600);const std::uint32_t r=a(0);   // a NAT introduction for the record a0 (a record counting against the +4 budget (+1C) needs room for a header): timer (+18) and count (+14) advance; to every address of the +8 peer (524380 list, plus its public address when 524D50 says so) a 56F290 writer {kind 0xD, the peer's 524370 id, the +4 peer's first address (524600), that address} gets our identity (5691E0; refused logged line 0x1D2) and the key (56F300), is encoded up to 0x530 bytes (56F370, failure logged line 0x1BB) and sent through the +14 socket (slot 0x10); short sends logged (line 0x1C4, AL = 0), others logged with the address (line 0x1CD): AL; ret 4
        if(net.u8(r+0x1cu)&&!(net.call(0x56f1d0u,{0x1cu},net.u32(ecx+4u))&0xffu)){eax=0;return true;}
        net.call(0x566480u,{},r+0x18u);
        net.p32(r+0x14u,net.u32(r+0x14u)+1u);
        const std::uint32_t pa=net.u32(r+4u);if(pa)net.p32(pa+4u,net.u32(pa+4u)+1u);
        const std::uint32_t pb=net.u32(r+8u);if(pb)net.p32(pb+4u,net.u32(pb+4u)+1u);
        const std::uint32_t id=net.call(0x524370u,{},pb);
        const std::uint32_t mine=L(0x38),v=L(0x18),to=L(0x24),w=L(0x84),buf=L(0xcc),text=L(0xb4);
        net.call(0x524ea0u,{net.call(0x524600u,{0},pa)},mine);
        {const std::uint32_t src=net.call(0x524380u,{},pb);
         const std::uint32_t cap=net.u32(src+4u);
         net.p32(v+4u,cap);net.p32(v+8u,net.u32(src+8u));
         const std::uint32_t d=net.call(0x5231d0u,{cap*8u});
         net.call(0x433a40u,{d,net.u32(src),net.u32(src+8u)},v);
         net.p32(v,d);
         if(net.call(0x524d50u,{},net.call(0x570ac0u,{},pb+0x14u))&0xffu){
             if(net.u32(v+8u)==cap)net.call(0x524770u,{1u},v);
             if(const std::uint32_t slot=net.u32(v)+net.u32(v+8u)*8u)net.call(0x524ea0u,{pb+0x14u},slot);
             net.p32(v+8u,net.u32(v+8u)+1u);}}
        const std::uint32_t n=net.u32(v+8u);
        bool ok=true;
        for(std::uint32_t i=0;i<n;++i){
            net.call(0x524ea0u,{net.call(0x4339a0u,{i},v)},to);
            net.p8(L(0x13),0xdu);
            net.call(0x56f290u,{L(0x13),id,mine,to},w);
            if(net.call(0x5691e0u,{id,w+0x14u,w+0x1cu,L(0xa8)},ecx)&0xffu){
                net.call(0x56f300u,{L(0xa8),0xau},w);
                net.p32(L(0x14),0);
                do{if(!(net.call(0x56f370u,{buf,0x530u,0,L(0x14)},w)&0xffu))OR2_BD_ASSERT(0x60b604u,0x60b7c8u,0x1bbu,0x627e10u,0x6255d5u,0x5ed400u)}while(net.u8(0x85dea4u));
                if(net.u8(r+0x1cu))net.call(0x56f1e0u,{net.call(0x56f500u,{},w)+0x1cu},net.u32(ecx+4u));
                if(net.vcall(net.u32(ecx+0x14u),0x10u,{to,buf,net.u32(L(0x14))})!=net.u32(L(0x14))){
                    OR2_BD_ASSERT(0x60b604u,0x60b7c8u,0x1c4u,0x5ea6b8u,0x5ecfb0u,0x60b5e4u)
                    ok=false;}
                else{
                    net.call(0x525000u,{text,0x16u},to);
                    N::Frame M(net,0x10);
                    net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60b7c8u,0x1cdu,0x5ea764u},M(0)),0x5ecfb0u,0x60b7b0u,text});}}
            else OR2_BD_ASSERT(0x60b604u,0x60b7c8u,0x1d2u,0x5ea6b8u,0x5ecfb0u,0x60b79cu)
            net.call(0x524cf0u,{},w+0x1cu);net.call(0x524cf0u,{},w+0x14u);net.call(0x524cf0u,{},to);}
        for(std::uint32_t i=0,e=net.u32(v);i<n;++i,e+=8u)net.call(0x524cf0u,{},e);
        net.call(0x523200u,{net.u32(v)});
        net.call(0x524cf0u,{},mine);
        if(pb){net.p32(pb+4u,net.u32(pb+4u)-1u);if(!net.u32(pb+4u))net.vcall(pb,0,{1u});}
        if(pa){net.p32(pa+4u,net.u32(pa+4u)-1u);if(!net.u32(pa+4u))net.vcall(pa,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x57baf0u:{N::Frame L(net,0x90);const std::uint32_t x0=a(0),b=a(1),out=a(2);   // bignum modular inverse of a0 mod a1 for any modulus (binary extended Euclid with four cofactors A / B / C / D); a negative or zero modulus, both even or no inverse -3; the result brought into [0, a1): 0 or the error (cdecl)
        if(net.u32(b+8u)==1u||!net.u32(b)){eax=0xfffffffdu;return true;}
        const std::uint32_t x=L(0x74),y=L(0x64),u=L(0x44),v=L(0x34),ca=L(0x24),cb=L(0x54),cc=L(4),cd=L(0x14);
        if((eax=net.call_list(0x574b50u,{x,y,u,v,ca,cb,cc,cd,0})))return true;
        const auto odd=[&](std::uint32_t n){return net.i32(n)>0&&(net.u8(net.u32(n+0xcu))&1u);};
        const auto even=[&](std::uint32_t n){return net.i32(n)>0&&!(net.u8(net.u32(n+0xcu))&1u);};
        std::uint32_t e=0;
        [&]{
            if((e=net.call(0x57a2f0u,{x0,b,x})))return;
            if((e=net.call(0x575dc0u,{b,y})))return;
            if(even(x)&&even(y)){e=0xfffffffdu;return;}
            if((e=net.call(0x575dc0u,{x,u})))return;
            if((e=net.call(0x575dc0u,{y,v})))return;
            net.call(0x576950u,{ca,1u});net.call(0x576950u,{cd,1u});
            do{
                while(even(u)){
                    if((e=net.call(0x575e30u,{u,u})))return;
                    if(odd(ca)||odd(cb)){
                        if((e=net.call(0x575be0u,{ca,y,ca})))return;
                        if((e=net.call(0x576a90u,{cb,x,cb})))return;}
                    if((e=net.call(0x575e30u,{ca,ca})))return;
                    if((e=net.call(0x575e30u,{cb,cb})))return;}
                while(even(v)){
                    if((e=net.call(0x575e30u,{v,v})))return;
                    if(odd(cc)||odd(cd)){
                        if((e=net.call(0x575be0u,{cc,y,cc})))return;
                        if((e=net.call(0x576a90u,{cd,x,cd})))return;}
                    if((e=net.call(0x575e30u,{cc,cc})))return;
                    if((e=net.call(0x575e30u,{cd,cd})))return;}
                if(net.call(0x575d80u,{u,v})!=0xffffffffu){
                    if((e=net.call(0x576a90u,{u,v,u})))return;
                    if((e=net.call(0x576a90u,{ca,cc,ca})))return;
                    if((e=net.call(0x576a90u,{cb,cd,cb})))return;}
                else{
                    if((e=net.call(0x576a90u,{v,u,v})))return;
                    if((e=net.call(0x576a90u,{cc,ca,cc})))return;
                    if((e=net.call(0x576a90u,{cd,cb,cd})))return;}
            }while(net.u32(u));
            if(net.call(0x574840u,{v,1u})){e=0xfffffffdu;return;}
            while(net.call(0x574840u,{cc,0})==0xffffffffu)if((e=net.call(0x575be0u,{cc,b,cc})))return;
            while(net.call(0x574870u,{cc,b})!=0xffffffffu)if((e=net.call(0x576a90u,{cc,b,cc})))return;
            net.call(0x5749f0u,{cc,out});
            e=0;}();
        net.call_list(0x5747e0u,{x,y,u,v,ca,cb,cc,cd,0});
        eax=e;return true;}
    case 0x533a10u:{N::Frame L(net,0x40);const std::uint32_t sess=a(0);   // a closed session a0 (a reference) leaves the listeners: each pending listener of the +10 list on it (534500) is reported to every +4 handler (slot 4, again while [85DEA4]) and removed from the list (531B00 shift, the last released, 52A190 shrinks); each open listener of the +1C hash set on it (534520) is reported (slot 0x10) and erased (531F10); a0 released
        const auto drop=[&](std::uint32_t at){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});net.p32(at,0);}}};
        const auto report=[&](std::uint32_t li,std::uint32_t slot){
            do{for(std::uint32_t k=0;k<net.u32(ecx+0xcu);++k){
                if(li)net.p32(li+4u,net.u32(li+4u)+1u);
                net.vcall(net.u32(net.call(0x531a40u,{k},ecx+4u)),slot,{li});}
            }while(net.u8(0x85dea4u));};
        const std::uint32_t v=ecx+0x10u;
        for(std::int32_t i=0;std::uint32_t(i)<net.u32(ecx+0x18u);++i){
            const std::uint32_t li=net.u32(net.call(0x531aa0u,{std::uint32_t(i)},v));
            if(li)net.p32(li+4u,net.u32(li+4u)+1u);
            const bool on=net.u32(net.call(0x534500u,{L(0x1c)},li))==sess;
            drop(L(0x1c));
            if(on){
                report(li,4u);
                const std::uint32_t cnt=net.u32(v+8u),j=std::uint32_t(i)+1u;
                if(std::uint32_t(i)<cnt&&j<=cnt){
                    const std::uint32_t d=net.u32(v);
                    net.call(0x531b00u,{d+std::uint32_t(i)*4u,d+j*4u,cnt-j},v);
                    const std::uint32_t c2=net.u32(v+8u);
                    const std::uint32_t from=1u<c2?c2-1u:0u,n=1u<c2?1u:c2;
                    for(std::uint32_t k=0;k<n;++k){const std::uint32_t at=net.u32(v)+(from+k)*4u;
                        if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){if(net.u32(at))net.vcall(net.u32(at),0,{1u});net.p32(at,0);}}}
                    net.p32(v+8u,1u<c2?net.u32(ecx+0x18u)-1u:0u);
                    net.call(0x52a190u,{0},v);}
                --i;}
            if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
        const std::uint32_t set=ecx+0x1cu;
        const auto bucket=[&](std::uint32_t i){return net.u32(net.u32(set+0x10u)+i*4u);};
        std::uint32_t node=0;
        if(net.u32(set)){std::uint32_t i=0;while(i<net.u32(set+4u)&&!bucket(i))++i;node=bucket(i);}
        while(node){
            const std::uint32_t li=net.u32(node);if(li)net.p32(li+4u,net.u32(li+4u)+1u);
            const bool on=net.u32(net.call(0x534520u,{L(0x1c)},li))==sess;
            drop(L(0x1c));
            if(on)report(li,0x10u);
            std::uint32_t nx=net.u32(node+0xcu);
            if(!nx){const std::uint32_t h=net.call(0x534440u,{node+4u},set+0x14u),n=net.u32(set+4u);
                for(std::uint32_t i=(h&(n-1u))+1u;i<n;++i)if(bucket(i)){nx=bucket(i);break;}}
            if(on)net.call(0x531f10u,{node+4u},set);
            node=nx;
            if(li){net.p32(li+4u,net.u32(li+4u)-1u);if(!net.u32(li+4u))net.vcall(li,0,{1u});}}
        if(sess){net.p32(sess+4u,net.u32(sess+4u)-1u);if(!net.u32(sess+4u))eax=net.vcall(sess,0,{1u});}
        return true;}
    case 0x533e20u:{N::Frame L(net,0x10);const std::uint32_t msg=a(0);   // a listener message a0 dispatched by its session's kind byte (534420, 525F30): 0x15 open request (5331B0), 0x16 open answer (5336C0), 0x17 accept (531F90, then also 532290), 0x18 reject (532290), 0x19 data (532590): AL = known kind; ret 4 (no functions.csv row)
        net.call(0x534420u,{L(0)},msg);
        bool ok=true;
        switch(net.call(0x525f30u,{},net.u32(L(0)))&0xffu){
        case 0x15:net.call(0x5331b0u,{msg},ecx);break;
        case 0x16:net.call(0x5336c0u,{msg},ecx);break;
        case 0x17:net.call(0x531f90u,{msg},ecx);net.call(0x532290u,{msg},ecx);break;
        case 0x18:net.call(0x532290u,{msg},ecx);break;
        case 0x19:net.call(0x532590u,{msg},ecx);break;
        default:ok=false;break;}
        std::uint32_t e=0;   // EAX: the session reference + 4 (its count's address), or its destructor's; AL = ok (mov al,bl)
        if(const std::uint32_t s=net.u32(L(0))){e=s+4u;net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))e=net.call_list(net.u32(net.u32(s)),{1u},s,e);}   // call [edx]: EAX still the count's address
        eax=(e&0xffffff00u)|(ok?1u:0u);return true;}
    case 0x579880u:{N::Frame L(net,0x80);const std::uint32_t a0=a(0),b=a(1),c=a(2),d=a(3);   // bignum division a0 / a1: quotient into a2, remainder into a3 (either optional); schoolbook long division over 28-bit digits after normalising the divisor's top digit (shifts by 576320, quotient digits estimated from the top two digits (_alldiv 582BD0) and corrected against three); a zero divisor -3: 0 or the error (cdecl)
        if(!net.u32(b)){eax=0xfffffffdu;return true;}
        if(net.call(0x574870u,{a0,b})==0xffffffffu){
            std::uint32_t e=d?net.call(0x575dc0u,{a0,d}):0u;
            if(c)net.call(0x575070u,{c});
            eax=e;return true;}
        const std::uint32_t x=L(0x20),y=L(0x30),t1=L(0x40),q=L(0x50),t2=L(0x60);
        if((eax=net.call(0x574c10u,{q,net.u32(a0)+2u})))return true;
        net.p32(q,net.u32(a0)+2u);
        std::uint32_t e;
        if(!(e=net.call(0x574b00u,{t1}))){
         if(!(e=net.call(0x574b00u,{t2}))){
          if(!(e=net.call(0x576240u,{x,a0}))){
           if(!(e=net.call(0x576240u,{y,b}))){
            [&]{
                const std::uint32_t neg=net.u32(a0+8u)!=net.u32(b+8u)?1u:0u;
                net.p32(y+8u,0);net.p32(x+8u,0);
                std::int32_t norm=std::int32_t(net.call(0x574930u,{y}))%0x1c;
                if(norm<0x1b){norm=0x1b-norm;
                    if((e=net.call(0x576320u,{x,std::uint32_t(norm),x})))return;
                    if((e=net.call(0x576320u,{y,std::uint32_t(norm),y})))return;}
                else norm=0;
                const std::int32_t n=net.i32(x)-1,t=net.i32(y)-1;
                const std::uint32_t qd=net.u32(q+0xcu);
                const auto qdig=[&](std::int32_t k){return qd+std::uint32_t(k)*4u;};
                if((e=net.call(0x574c80u,{y,std::uint32_t(n-t)})))return;
                while(net.call(0x575d80u,{x,y})!=0xffffffffu){
                    net.p32(qdig(n-t),net.u32(qdig(n-t))+1u);
                    if((e=net.call(0x576a90u,{x,y,x})))return;}
                net.call(0x5768e0u,{y,std::uint32_t(n-t)});
                for(std::int32_t i=n;i>=t+1;--i){
                    if(i>net.i32(x))continue;
                    const std::uint32_t xd=net.u32(x+0xcu),yd=net.u32(y+0xcu);
                    const std::uint32_t at=qdig(i-t-1);
                    if(net.u32(xd+std::uint32_t(i)*4u)==net.u32(yd+std::uint32_t(t)*4u))net.p32(at,0xfffffffu);
                    else{
                        const std::uint64_t num=std::uint64_t(net.u32(xd+std::uint32_t(i)*4u))<<28|net.u32(xd+std::uint32_t(i-1)*4u);
                        std::uint32_t lo=net.call(0x582bd0u,{std::uint32_t(num),std::uint32_t(num>>32),net.u32(yd+std::uint32_t(t)*4u),0});
                        const std::uint32_t hi=net.edx();
                        if(hi||lo>0xfffffffu)lo=0xfffffffu;
                        net.p32(at,lo&0xfffffffu);}
                    net.p32(at,(net.u32(at)+1u)&0xfffffffu);
                    do{
                        net.p32(at,(net.u32(at)-1u)&0xfffffffu);
                        net.call(0x575070u,{t1});
                        const std::uint32_t td=net.u32(t1+0xcu),yd2=net.u32(y+0xcu),xd2=net.u32(x+0xcu);
                        net.p32(td,t-1<0?0u:net.u32(yd2+std::uint32_t(t-1)*4u));
                        net.p32(td+4u,net.u32(yd2+std::uint32_t(t)*4u));
                        net.p32(t1,2u);
                        if((e=net.call(0x574e00u,{t1,net.u32(at),t1})))return;
                        const std::uint32_t sd=net.u32(t2+0xcu);
                        net.p32(sd,i-2<0?0u:net.u32(xd2+std::uint32_t(i-2)*4u));
                        net.p32(sd+4u,i-1<0?0u:net.u32(xd2+std::uint32_t(i-1)*4u));
                        net.p32(sd+8u,net.u32(xd2+std::uint32_t(i)*4u));
                        net.p32(t2,3u);
                    }while(net.call(0x574870u,{t1,t2})==1u);
                    if((e=net.call(0x574e00u,{y,net.u32(at),t1})))return;
                    if((e=net.call(0x574c80u,{t1,std::uint32_t(i-t-1)})))return;
                    if((e=net.call(0x576a90u,{x,t1,x})))return;
                    if(net.u32(x+8u)==1u){
                        if((e=net.call(0x575dc0u,{y,t1})))return;
                        if((e=net.call(0x574c80u,{t1,std::uint32_t(i-t-1)})))return;
                        if((e=net.call(0x575be0u,{x,t1,x})))return;
                        net.p32(at,(net.u32(at)-1u)&0xfffffffu);}}
                net.p32(x+8u,net.u32(x)?net.u32(a0+8u):0u);
                if(c){net.call(0x574760u,{q});net.call(0x5749f0u,{q,c});net.p32(c+8u,neg);}
                if(d){net.call(0x578050u,{x,std::uint32_t(norm),x,0});net.call(0x5749f0u,{x,d});}
                e=0;}();
            net.call(0x574790u,{y});}
           net.call(0x574790u,{x});}
          net.call(0x574790u,{t2});}
         net.call(0x574790u,{t1});}
        net.call(0x574790u,{q});
        eax=e;return true;}
    case 0x52a2e0u:{   // constructor: +4 = a0, +8 / +C / +10 = 0; the 29 task factories (4-byte objects with the vtables 5EB7E8 + (kind - 1) * 0xC) registered by kind 1..0x1D in the 52A240 registry (slot 4(kind, factory)); this; ret 4
        net.p32(ecx+4u,a(0));net.p32(ecx+8u,0);net.p32(ecx+0xcu,0);net.p32(ecx+0x10u,0);
        for(std::uint32_t k=1;k<=0x1du;++k){
            std::uint32_t f=net.call(0x5231d0u,{4u});
            if(f)net.p32(f,0x5eb7e8u+(k-1u)*0xcu);
            net.vcall(net.call(0x52a240u,{}),4u,{k,f});}
        eax=ecx;return true;}
    case 0x55c0d0u:{N::Frame L(net,0x80);const std::uint32_t sink=a(0);   // a stream session's receive step (55B740 first; states 1 / 2): without a whole frame (55AE10) more bytes are read from the embedded +70 socket (slot 0x18) into the +64 ring (55AF30); a frame longer than 0xFAD2 closes it (line 0xFD, slot 0x1C); no data: 0 closes it (state 3, 55B6D0, state 0), -2 finishes connecting (state 1 -> 2, 55B620), -5 closes it (line 0x117), -6 logged (line 0x11C), other codes logged (line 0x126); a whole frame (state 1 -> 2) gives its 16-bit length (+6C) and flag byte: flagged frames are decrypted in place (seed 565230, 566170 / 566080 with the +78 key) and checked for DEADBEEF (else line 0x157, AL = 0); the kind byte and payload make a 55C790 record handed to a0 (526A50), the ring advanced (55AFC0), +6C = 0: AL = a frame was taken; ret 4
        net.call(0x55b740u,{},ecx);
        const std::uint32_t st=net.u32(ecx+0x60u);
        if(st!=2u&&st!=1u){eax=st&0xffffff00u;return true;}   // EAX: the state it loaded, AL = bl (0)
        const std::uint32_t ring=net.u32(ecx+0x64u);
        std::int32_t n=0;
        if(!(net.call(0x55ae10u,{},ecx)&0xffu)){
            const std::uint32_t wr=net.u32(ring+0x14u);
            n=std::int32_t(net.vcall(ecx+0x70u,0x18u,{wr,net.call(0x55aca0u,{},ring)}));
            if(n>0)net.call(0x55af30u,{std::uint32_t(n)},ring);}
        const std::uint32_t lenp=ecx+0x6cu;
        if(net.u16(lenp)>0xfad2u){
            OR2_BD_ASSERT(0x60799cu,0x608190u,0xfdu,0x5ea6b8u,0x607f64u,0x6081f0u)
            net.vcall(ecx,0x1cu);eax=net.last&0xffffff00u;return true;}   // EAX: the last callee's, AL = bl (0)
        if(n<=0&&!(net.call(0x55ae10u,{},ecx)&0xffu)){
            switch(n){
            case -11:case -9:case -8:break;
            case -6:OR2_BD_ASSERT(0x60799cu,0x608190u,0x11cu,0x5ea6b8u,0x607f64u,0x60812cu)break;
            case -5:OR2_BD_ASSERT(0x60799cu,0x608190u,0x117u,0x5ea764u,0x607f64u,0x608158u)net.vcall(ecx,0x1cu);break;
            case -2:if(net.u32(ecx+0x60u)==1u){net.p32(ecx+0x60u,2u);net.call(0x55b620u,{1u},ecx);}break;
            case 0:net.p32(ecx+0x60u,3u);net.call(0x55b6d0u,{},ecx);net.p32(ecx+0x60u,0);break;
            default:OR2_BD_ASSERT(0x60799cu,0x608190u,0x126u,0x5ea6b8u,0x607f64u,0x5ed238u)break;}
            eax=net.last&0xffffff00u;return true;}   // EAX: the last callee's, AL = bl (0)
        if(!(net.call(0x55ae10u,{},ecx)&0xffu)){eax=net.last&0xffffff00u;return true;}   // EAX: the last callee's, AL = bl (0)
        if(net.u32(ecx+0x60u)==1u){net.p32(ecx+0x60u,2u);net.call(0x55b620u,{1u},ecx);}
        net.p8(L(0x13),0);
        bool ok=(net.call(0x55b170u,{lenp,2u},ring)&0xffu)&&(net.call(0x55b170u,{L(0x13),1u},ring)&0xffu);
        do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608190u,0x139u,0x627e10u,0x6255d5u,0x608100u)}while(net.u8(0x85dea4u));
        const auto deliver=[&](std::uint32_t size){
            net.p8(L(0x14),0);
            if(net.call(0x55b170u,{L(0x14),1u},ring)&0xffu){
                ok=true;
                std::uint32_t m=net.call(0x5231d0u,{0x14u});
                if(m)m=net.call(0x55c790u,{net.u32(L(0x14)),net.u32(ring+0x10u),size,1u,0,0},m);
                net.call(0x526a50u,{m},sink);}
            else ok=false;
            net.call(0x55afc0u,{size},ring);
            net.p16(lenp,0);};
        if(net.u8(L(0x13))==1u){
            net.p32(L(0x18),net.u16(lenp)-5u);net.p32(L(0x20),0);net.p32(L(0x24),0);
            ok=ok&&(net.call(0x55b170u,{L(0x24),4u},ring)&0xffu);
            net.call(0x565230u,{net.u32(L(0x24)),L(0x4c)});
            const std::uint32_t c=L(0x1c);
            net.call(0x566170u,{},c);
            do{if(net.u32(L(0x18))>net.call(0x55ad00u,{},ring))OR2_BD_ASSERT(0x60799cu,0x608190u,0x148u,0x627e10u,0x6255d5u,0x6080e8u)}while(net.u8(0x85dea4u));
            if(ok){const std::uint32_t rd=net.u32(ring+0x10u);ok=(net.call(0x566080u,{ecx+0x78u,0x18u,L(0x4c),rd,rd,L(0x18)},c)&0xffu)!=0;}
            do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608190u,0x151u,0x627e10u,0x6255d5u,0x6080d4u)}while(net.u8(0x85dea4u));
            const bool more=ok&&(net.call(0x55b170u,{L(0x20),4u},ring)&0xffu);
            if(net.u32(L(0x20))!=0xdeadbeefu){
                OR2_BD_ASSERT(0x60799cu,0x608190u,0x157u,0x5ea6b8u,0x607f64u,0x6080d4u)
                ok=false;}
            else if(more)deliver(net.u32(L(0x18))-5u);
            else{ok=false;net.call(0x55afc0u,{net.u32(L(0x18))-5u},ring);net.p16(lenp,0);}
            net.call(0x565f10u,{},c);}
        else deliver(net.u16(lenp)-2u);
        eax=(net.last&0xffffff00u)|(ok?1u:0u);return true;}   // AL = bl over the last callee's EAX
    case 0x56ab80u:{N::Frame L(net,0x690);const std::uint32_t from=a(0),msg=a(1);   // a NAT message a1 from the address a0 by kind (56F200): 10 logged (line 0x8B); 11 (probe) is answered as kind 12 (56F210) to its source address (+14, encoded by 56F370, failure logged line 0x95) through the +14 socket and logged (line 0x9C); 12 (answer) checks our identity (5691E0 against 535EF0's 10 bytes; mismatch logged line 0xC6), logs both addresses (line 0xB3) and completes the +18 record for its id (569EC0 / 5697D0 with a0, 56A040; none logged line 0xBF); 13 (introduction) for our id (55DC10's 566F00, 524370; asserted line 0xD6) is answered as kind 12 to a0 (logged line 0xEB), another id logged (line 0xF5); ret 8
        const std::uint32_t self=ecx,buf=L(0x158);
        switch(net.call(0x56f200u,{},msg)&0xffu){
        case 10:OR2_BD_ASSERT(0x60b604u,0x60bae8u,0x8bu,0x5ea6b8u,0x5ecfb0u,0x60bb44u)break;
        case 11:{
            const std::uint32_t ad=L(0x18);
            net.call(0x524ea0u,{msg+0x14u},ad);
            net.call(0x56f210u,{0xcu},msg);
            const bool ok=(net.call(0x56f370u,{buf,0x530u,0,L(0x20)},msg)&0xffu)!=0;
            do{if(!ok)OR2_BD_ASSERT(0x60b604u,0x60bae8u,0x95u,0x627e10u,0x6255d5u,0x60bac8u)}while(net.u8(0x85dea4u));
            net.vcall(net.u32(self+0x14u),0x10u,{ad,buf,net.u32(L(0x20))});
            net.call(0x525000u,{L(0xe8),0x16u},ad);
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60bae8u,0x9cu,0x5ea764u},M(0)),0x5ecfb0u,0x60bab0u,L(0xe8)});}
            net.call(0x524cf0u,{},ad);
            break;}
        case 12:{
            OR2_BD_ASSERT(0x60b604u,0x60bae8u,0xa2u,0x5ea764u,0x5ecfb0u,0x60ba94u)
            const std::uint32_t id=net.call(0x563b20u,{},msg);
            net.p32(L(0x18),id);
            net.call(0x5691e0u,{id,msg+0x14u,msg+0x1cu,L(0xc4)},self);
            const std::uint32_t p=net.call(0x535ef0u,{},msg);
            bool same=true;for(std::uint32_t k=0;k<10u;k+=2u)if(net.u16(L(0xc4)+k)!=net.u16(p+k)){same=false;break;}
            if(!same){OR2_BD_ASSERT(0x60b604u,0x60bae8u,0xc6u,0x5ea6b8u,0x5ecfb0u,0x60b9e0u)break;}
            net.call(0x525000u,{L(0xe8),0x16u},from);
            net.call(0x525000u,{L(0xd0),0x16u},msg+0x1cu);
            {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60bae8u,0xb3u,0x5ea764u},M(0)),0x5ecfb0u,0x60ba78u,L(0xd0),L(0xe8)});}
            const std::uint32_t r=L(0x100);
            net.call(0x569770u,{},r);
            if(net.call(0x569ec0u,{L(0x18),r},self+0x18u)&0xffu){
                const std::uint32_t ref=net.u32(r+8u);if(ref)net.p32(ref+4u,net.u32(ref+4u)+1u);
                net.call(0x5697d0u,{ref,from},r);
                net.call(0x56a040u,{L(0x18)},self+0x18u);}
            else OR2_BD_ASSERT(0x60b604u,0x60bae8u,0xbfu,0x5ea764u,0x5ecfb0u,0x60ba08u)
            net.call(0x5698f0u,{},r);
            break;}
        case 13:{
            net.p32(L(0x14),0);
            if(!(net.call(0x566f00u,{L(0x14)},net.call(0x55dc10u,{}))&0xffu)){
                while(net.u8(0x85dea4u)){}   // the original spins while the assert-break flag is set
                do{OR2_BD_ASSERT(0x60b604u,0x60bae8u,0xd6u,0x627e10u,0x6255d5u,0x60b9acu)}while(net.u8(0x85dea4u));}
            const std::uint32_t mine=net.call(0x524370u,{},net.u32(L(0x14)));
            if(net.call(0x563b20u,{},msg)==mine){
                const std::uint32_t ad=L(0xc4);
                net.call(0x524ea0u,{from},ad);
                net.call(0x56f210u,{0xcu},msg);
                const bool ok=(net.call(0x56f370u,{buf,0x530u,0,L(0x20)},msg)&0xffu)!=0;
                do{if(!ok)OR2_BD_ASSERT(0x60b604u,0x60bae8u,0xe4u,0x627e10u,0x6255d5u,0x60bac8u)}while(net.u8(0x85dea4u));
                net.vcall(net.u32(self+0x14u),0x10u,{ad,buf,net.u32(L(0x20))});
                net.call(0x525000u,{L(0xd0),0x16u},ad);
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60bae8u,0xebu,0x5ea764u},M(0)),0x5ecfb0u,0x60bab0u,L(0xd0)});}
                net.call(0x524cf0u,{},ad);}
            else{
                net.call(0x525000u,{L(0x130),0x16u},from);
                N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60b604u,0x60bae8u,0xf5u,0x5ea764u},M(0)),0x5ecfb0u,0x60b9c8u,L(0x130)});}
            if(const std::uint32_t t=net.u32(L(0x14))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u))net.vcall(t,0,{1u});}
            break;}
        default:break;}
        return true;}
    case 0x52ce50u:{N::Frame L(net,0x210);const std::uint32_t r=a(0);   // a login reply record a0 (a reference): its typed 32-bit code (type 8) must be 700 (0x2BC); by the record kind (525F30) a 0x400-bit block after the reference seed (523690, IV by 565230) is a ticket: 0xB decrypted with the +1C key, 0xD with the +34 key, 0x11 plain, then parsed (52F980) and, when it carries the 5EBC88 tag, its 24 bytes (+68) go to the account (+18 +90), another 0x400 bits to +18 +10, +8 = ticket +8, +C = the seed (else the codes 0x2CC / 0x2C2 / 0x2CB); 0xF decrypts straight into +18 +10 (+8 = 0); short blocks logged (lines 0x265 / 0x2B7 / 0x2E3 / 0x290); the result logged (0x2F6 or the code, line 0x2F2): the code; ret 4
        const std::uint32_t s=L(0x10),code=L(0x18),seed=L(0x14),iv=L(0x6c),tk=L(0x84),b1=L(0x104),b2=L(0x184);
        const auto drop=[&](std::uint32_t at){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});net.p32(at,0);}}};
        net.call(0x55c950u,{s},r);
        if(net.call(0x523580u,{8u},net.u32(s))&0xffu)net.call(0x523300u,{code,0x20u},net.u32(s));
        if(net.u32(code)==0x2bcu){
            const std::uint32_t kind=net.call(0x525f30u,{},r)&0xffu;
            if(kind==0xbu||kind==0xdu||kind==0xfu||kind==0x11u){
                net.call(0x523690u,{seed},net.u32(s));
                net.call(0x565230u,{net.u32(seed),iv});
                const std::uint32_t in=kind==0xbu?b2:b1;
                const std::uint32_t line=kind==0xbu?0x265u:kind==0xdu?0x2b7u:kind==0xfu?0x2e3u:0x290u;
                if(!(net.call(0x523300u,{in,0x400u},net.u32(s))&0xffu))
                    OR2_BD_ASSERT(0x5ebbc4u,0x5ebbd8u,line,0x5ea6b8u,0x5ebc38u,0x5ebc44u)
                else if(kind==0xfu){
                    const std::uint32_t acct=net.u32(ecx+0x18u);
                    net.call(0x565360u,{ecx+0x1cu,iv,b1,acct+0x10u,0x80u});
                    net.p32(net.u32(ecx+0x18u)+8u,0);
                    net.p32(net.u32(ecx+0x18u)+0xcu,net.u32(seed));}
                else{
                    std::uint32_t plain=b1;
                    if(kind==0xbu){net.call(0x565360u,{ecx+0x1cu,iv,b2,b1,0x80u});plain=b1;}
                    else if(kind==0xdu){net.call(0x565360u,{ecx+0x34u,iv,b1,b2,0x80u});plain=b2;}
                    net.call(0x52f980u,{plain},tk);
                    if(net.u32(tk)!=net.u32(0x5ebc88u)){
                        drop(s);
                        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
                        eax=kind==0xbu?0x2ccu:kind==0xdu?0x2c2u:0x2cbu;return true;}
                    const std::uint32_t acct=net.u32(ecx+0x18u)+0x90u;
                    for(std::uint32_t k=0;k<0x18u;k+=4u)net.p32(acct+k,net.u32(tk+0x68u+k));
                    net.call(0x523300u,{net.u32(ecx+0x18u)+0x10u,0x400u},net.u32(s));
                    net.p32(net.u32(ecx+0x18u)+8u,net.u32(tk+8u));
                    net.p32(net.u32(ecx+0x18u)+0xcu,net.u32(seed));}}}
        {N::Frame M(net,0x10);
         if(net.u32(code)==0x2bcu)net.call(0x523fb0u,{net.call(0x523e40u,{0x5ebbc4u,0x5ebbd8u,0x2f6u,0x5ea764u},M(0)),0x5ebb98u,0x5ebb78u});
         else net.call(0x523fb0u,{net.call(0x523e40u,{0x5ebbc4u,0x5ebbd8u,0x2f2u,0x5ea764u},M(0)),0x5ebb98u,0x5ebba0u,net.u32(code)});}
        const std::uint32_t res=net.u32(code);
        drop(s);
        if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}
        eax=res;return true;}
    case 0x577470u:{N::Frame L(net,0x90);const std::uint32_t x=a(0),out=a(1);   // bignum Toom-3 square: a0 split in three (a0 / a1 / a2 of a third of its digits each), five squares (a0, a2, (a2 + 2(a1 + 2a0)), (a0 + 2(a1 + 2a2)), (a0 + a1 + a2)) interpolated with halvings (575E30), shifts by 3 bits (576320), * 3 (574E00) and / 3 (575EF0), recombined with digit shifts into a1: 0 or the error (cdecl)
        const std::uint32_t w0=L(0x80),w1=L(0x30),w2=L(0x10),w3=L(0x20),w4=L(0x50),p0=L(0x70),p1=L(0x40),p2=L(0x60),t=L(0);
        if((eax=net.call_list(0x574b50u,{w0,w1,w2,w3,w4,p0,p1,p2,t,0})))return true;
        const std::int32_t third=net.i32(x)/3;
        std::uint32_t e=0;
        [&]{
            const auto f=[&](std::uint32_t pc,std::initializer_list<std::uint32_t> args){return (e=net.call(pc,args))!=0;};
            if(f(0x576270u,{x,std::uint32_t(third*0x1c),p0}))return;
            if(f(0x575dc0u,{x,p1}))return;
            net.call(0x5768e0u,{p1,std::uint32_t(third)});
            net.call(0x576270u,{p1,std::uint32_t(third*0x1c),p1});
            if(f(0x575dc0u,{x,p2}))return;
            net.call(0x5768e0u,{p2,std::uint32_t(third*2)});
            if(f(0x5793f0u,{p0,w0})||f(0x5793f0u,{p2,w4})
             ||f(0x574d60u,{p0,t})||f(0x575be0u,{t,p1,t})||f(0x574d60u,{t,t})||f(0x575be0u,{t,p2,t})||f(0x5793f0u,{t,w1})
             ||f(0x574d60u,{p2,t})||f(0x575be0u,{t,p1,t})||f(0x574d60u,{t,t})||f(0x575be0u,{t,p0,t})||f(0x5793f0u,{t,w3})
             ||f(0x575be0u,{p2,p1,t})||f(0x575be0u,{t,p0,t})||f(0x5793f0u,{t,w2})
             ||f(0x576a90u,{w1,w4,w1})||f(0x576a90u,{w3,w0,w3})||f(0x575e30u,{w1,w1})||f(0x575e30u,{w3,w3})
             ||f(0x576a90u,{w2,w0,w2})||f(0x576a90u,{w2,w4,w2})||f(0x576a90u,{w1,w2,w1})||f(0x576a90u,{w3,w2,w3})
             ||f(0x576320u,{w0,3u,t})||f(0x576a90u,{w1,t,w1})||f(0x576320u,{w4,3u,t})||f(0x576a90u,{w3,t,w3})
             ||f(0x574e00u,{w2,3u,w2})||f(0x576a90u,{w2,w1,w2})||f(0x576a90u,{w2,w3,w2})||f(0x576a90u,{w1,w2,w1})||f(0x576a90u,{w3,w2,w3})
             ||f(0x575ef0u,{w1,w1,0})||f(0x575ef0u,{w3,w3,0})
             ||f(0x574c80u,{w1,std::uint32_t(third)})||f(0x574c80u,{w2,std::uint32_t(third*2)})||f(0x574c80u,{w3,std::uint32_t(third*3)})||f(0x574c80u,{w4,std::uint32_t(third*4)})
             ||f(0x575be0u,{w0,w1,out})||f(0x575be0u,{w2,w3,t})||f(0x575be0u,{w4,t,t}))return;
            e=net.call(0x575be0u,{t,out,out});}();
        net.call_list(0x5747e0u,{w0,w1,w2,w3,w4,p0,p1,p2,t,0});
        eax=e;return true;}
    case 0x564b70u:{N::Frame L(net,0x10);const std::uint32_t m=a(0);   // a message a0 (a reference) added to the packet when it fits (its size (slot 0x10) + the +20 bytes used below the +1C room): appended to +4 (564510), +20 grows: AL = added; a0 released; ret 4 (no functions.csv row: the disassembly runs into it from a jump table)
        bool ok=false;
        if(net.vcall(m,0x10u)+net.u32(ecx+0x20u)<net.u32(ecx+0x1cu)){
            net.p32(L(0),m);
            net.call(0x564510u,{net.u32(ecx+8u),L(0)},ecx+4u);
            net.p32(ecx+0x20u,net.u32(ecx+0x20u)+net.vcall(m,0x10u));
            ok=true;}
        net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});
        eax=ok?1u:0u;return true;}
    case 0x560370u:{N::Frame L(net,0x80);const std::uint32_t buf=a(0),size=a(1);   // a session's packet built into a0 (room a1) with its header (564630, +C8): idle past [628138] closes it (slot 0x1C, 0); with nothing queued (+9C) the open (+D0), join (+E8, 55F8E0 with +128) and finish (+100: state 5 55FD80, states 6 / 7 55FEE0) requests are repeated every [628064] seconds (a refusal closes it); queued unreliable messages are packed while they fit (564B70, 55F320); a queued reliable one is sent alone in its own packet (its header id from 564D90 when it is kind 4; the packet's earlier messages requeued (55F070)) and its size returned; open states 3..6 time out past [5C1C68] (+B0, line 0x24F) or add the window / channel / acknowledgement parts (562350, 5619C0, 563380); states 4 / 6 with an empty packet finish (55E5B0 then 55FD80 / 55FEE0: states 5 / 7, else closed); state 3 adds a keep-alive (564230) past [6282A4] (+A0, logged line 0x29D); a non-empty packet is written (5646E0; overflow logged line 0x2B0), counted (+10) and restarts +A0: its size; ret 8
        const std::uint32_t pk=L(0x34);
        net.call(0x564630u,{net.u32(ecx+0xc8u),size},pk);
        const auto older=[&](std::uint32_t fn,std::uint32_t at,std::uint32_t lim){const std::uint32_t e=net.call(fn,{},at);float t;std::memcpy(&t,&e,4);return t>net.f32(lim);};
        const auto refuse=[&](bool ok){if(!ok)net.vcall(ecx,0x1cu);};
        if(older(0x565b50u,ecx+0x118u,0x628138u)){net.vcall(ecx,0x1cu);net.call(0x564660u,{},pk);eax=0;return true;}
        if(!net.u32(ecx+0x9cu)){
            net.call(0x565b00u,{},ecx+0xd0u);net.call(0x565b00u,{},ecx+0xe8u);net.call(0x565b00u,{},ecx+0x100u);
            if(older(0x565b30u,ecx+0xd0u,0x628064u))refuse((net.call(0x55f470u,{},ecx)&0xffu)!=0);
            else if(older(0x565b30u,ecx+0xe8u,0x628064u)){const std::uint32_t r=net.u32(ecx+0x128u);if(r)net.p32(r+4u,net.u32(r+4u)+1u);refuse((net.call(0x55f8e0u,{r},ecx)&0xffu)!=0);}
            else if(older(0x565b30u,ecx+0x100u,0x628064u)){
                const std::int32_t st=net.i32(ecx+0xc0u);
                if(st==5)refuse((net.call(0x55fd80u,{},ecx)&0xffu)!=0);
                else if(st>5&&st<=7)refuse((net.call(0x55fee0u,{},ecx)&0xffu)!=0);}}
        const std::uint32_t q=ecx+0x94u;
        while(net.u32(ecx+0x9cu)){
            const std::uint32_t e=net.call(0x55efc0u,{},q);
            if(net.u8(e+4u)){
                const std::uint32_t m=L(0x10);net.p32(m,0);
                while(net.call(0x564c00u,{m},pk)&0xffu){
                    const std::uint32_t v=net.u32(m);
                    if(v)net.p32(v+4u,net.u32(v+4u)+1u);
                    net.p32(L(0x14),v);net.p8(L(0x18),0);
                    if(v){net.p32(v+4u,net.u32(v+4u)+1u);net.p32(v+4u,net.u32(v+4u)-1u);if(!net.u32(v+4u))net.vcall(v,0,{1u});}
                    net.call(0x55f070u,{net.u32(q+4u),L(0x14)},q);
                    if(v){net.p32(v+4u,net.u32(v+4u)-1u);if(!net.u32(v+4u)){net.vcall(v,0,{1u});net.p32(L(0x14),0);}}}
                std::uint32_t id=net.u32(ecx+0xc8u);
                if(net.vcall(net.u32(e),4u)==4u){const std::uint32_t r=net.u32(e);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
                    id=net.call(0x564d90u,{},r);
                    if(r){net.p32(r+4u,net.u32(r+4u)-1u);if(!net.u32(r+4u))net.vcall(r,0,{1u});}}
                const std::uint32_t one=L(0x58);
                net.call(0x564630u,{id,size},one);
                {const std::uint32_t r=net.u32(e);if(r)net.p32(r+4u,net.u32(r+4u)+1u);net.call(0x564b70u,{r},one);}
                net.call(0x55f320u,{},q);
                const std::uint32_t n=net.call(0x5646e0u,{buf,size},one);
                net.call(0x564660u,{},one);
                if(const std::uint32_t t=net.u32(m)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(m,0);}}
                net.call(0x564660u,{},pk);
                eax=n;return true;}
            {const std::uint32_t r=net.u32(e);if(r)net.p32(r+4u,net.u32(r+4u)+1u);
             if(!(net.call(0x564b70u,{r},pk)&0xffu))break;}
            net.call(0x55f320u,{},q);}
        {const std::int32_t st=net.i32(ecx+0xc0u);
         if(st>=3&&st<=6){
             if(older(0x565b50u,ecx+0xb0u,0x5c1c68u)){OR2_BD_ASSERT(0x6087e8u,0x6091e8u,0x24fu,0x5ea6b8u,0x607f64u,0x609250u)net.vcall(ecx,0x1cu);}
             else{
                 if(const std::uint32_t w=net.u32(ecx+0x68u))net.call(0x562350u,{pk},w);
                 if(const std::uint32_t c=net.u32(ecx+0x64u))net.call(0x5619c0u,{pk},c);
                 net.call(0x563380u,{pk},ecx+0x6cu);}}
         else net.call(0x565b50u,{},ecx+0xb0u);}
        {const std::uint32_t st=net.u32(ecx+0xc0u);
         if(st==4u){if((net.call(0x564500u,{},pk)&0xffu)&&(net.call(0x55e5b0u,{},ecx)&0xffu)){
                if(net.call(0x55fd80u,{},ecx)&0xffu)net.p32(ecx+0xc0u,5u);else net.vcall(ecx,0x1cu);}}
         else if(st==6u){if((net.call(0x564500u,{},pk)&0xffu)&&(net.call(0x55e5b0u,{},ecx)&0xffu)){
                if(net.call(0x55fee0u,{},ecx)&0xffu)net.p32(ecx+0xc0u,7u);else net.vcall(ecx,0x1cu);}}}
        if(net.u32(ecx+0xc0u)==3u&&(net.call(0x564500u,{},pk)&0xffu)){
            const std::uint32_t e=net.call(0x565b50u,{},ecx+0xa0u);float t;std::memcpy(&t,&e,4);
            if(t>net.f32(0x6282a4u)){
                const double dv=t;std::uint64_t bits;std::memcpy(&bits,&dv,8);
                {N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x6087e8u,0x6091e8u,0x29du,0x5ea764u},M(0)),0x607f64u,0x6091bcu,std::uint32_t(bits),std::uint32_t(bits>>32)});}
                std::uint32_t k=net.call(0x5231d0u,{0x14u});
                if(k)k=net.call(0x564230u,{},k);
                net.p32(L(0x10),k);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
                if(k)net.p32(k+4u,net.u32(k+4u)+1u);
                net.call(0x564b70u,{k},pk);
                net.call(0x55e5d0u,{},L(0x10));}}
        std::uint32_t n=0;
        if(!(net.call(0x564500u,{},pk)&0xffu)){
            n=net.call(0x5646e0u,{buf,size},pk);
            if(n>size)OR2_BD_ASSERT(0x6087e8u,0x6091e8u,0x2b0u,0x5ea554u,0x607f64u,0x6091a8u)
            net.call(0x55e3a0u,{1u},ecx+0x10u);net.call(0x55e300u,{n},ecx+0x10u);net.call(0x55e320u,{n},ecx+0x10u);
            net.call(0x565af0u,{},ecx+0xa0u);}
        net.call(0x564660u,{},pk);
        eax=n;return true;}
    case 0x57b400u:{N::Frame L(net,0x1050);const std::uint32_t g=a(0),x=a(1),p=a(2),y=a(3),mode=a(4);   // bignum a3 = a0 ^ a1 mod a2 by sliding windows (2..8 bits by the exponent's size; powers M[2^(w-1)..2^w) of the base) with the reduction picked by a4: 0 Montgomery (574D00 setup, 5754D0 or 578C90), 1 diminished radix (576050), else 2^k (5767C0 / 579230): 0 or the error (cdecl)
        const auto M=[&](std::uint32_t i){return L(0x44u+i*0x10u);};
        const auto clear=[&](std::uint32_t b){const std::uint32_t dp=net.u32(b+0xcu);if(!dp)return;
            for(std::int32_t k=0;k<net.i32(b);++k)net.p32(dp+std::uint32_t(k)*4u,0);
            net.call(0x580bc2u,{dp});net.p32(b+0xcu,0);net.p32(b,0);net.p32(b+4u,0);net.p32(b+8u,0);};
        std::int32_t bits=0;
        if(const std::uint32_t u=net.u32(x)){bits=std::int32_t(u)*0x1c-0x1c;for(std::uint32_t t=net.u32(net.u32(x+0xcu)+u*4u-4u);t;t>>=1)++bits;}
        const std::uint32_t w=!net.u32(x)||bits<=7?2u:bits<=0x24?3u:bits<=0x8c?4u:bits<=0x1c2?5u:bits<=0x517?6u:bits<=0xdc9?7u:8u;
        if((eax=net.call(0x574b00u,{M(1)})))return true;
        const std::uint32_t lo=1u<<(w-1u),hi=1u<<w;
        for(std::uint32_t i=lo;i<hi;++i)
            if(const std::uint32_t e=net.call(0x574b00u,{M(i)})){
                for(std::uint32_t k=lo;k<i;++k)clear(M(k));
                clear(M(1));
                eax=e;return true;}
        const std::uint32_t res=L(0x20),mp=L(0x14);
        std::uint32_t redux=0,e=0;
        [&]{
            if(!mode){
                if((e=net.call(0x574d00u,{p,mp})))return;
                redux=(net.i32(p)*2+1<0x200&&net.i32(p)<0x100)?0x5754d0u:0x578c90u;}
            else if(mode==1u){net.p32(mp,0x10000000u-net.u32(net.u32(p+0xcu)));redux=0x576050u;}
            else{if((e=net.call(0x5767c0u,{p,mp})))return;redux=0x579230u;}
            if((e=net.call(0x574b00u,{res})))return;
            [&]{
                const auto red=[&](std::uint32_t b){return (e=net.call(redux,{b,p,net.u32(mp)}))!=0;};
                if(!mode){
                    if((e=net.call(0x578be0u,{res,p})))return;
                    if((e=net.call(0x57a380u,{g,res,p,M(1)})))return;}
                else{net.call(0x576950u,{res,1u});if((e=net.call(0x57a2f0u,{g,p,M(1)})))return;}
                if((e=net.call(0x575dc0u,{M(1),M(lo)})))return;
                for(std::uint32_t i=0;i<w-1u;++i)if((e=net.call(0x5793f0u,{M(lo),M(lo)}))||red(M(lo)))return;
                for(std::uint32_t i=lo+1u;i<hi;++i)if((e=net.call(0x578e20u,{M(i-1u),M(1),M(i)}))||red(M(i)))return;
                std::uint32_t md=0,bitcnt=1,buf=0,bitcpy=0,bitbuf=0;std::int32_t digidx=net.i32(x)-1;
                for(;;){
                    if(--bitcnt==0){
                        if(digidx==-1)break;
                        buf=net.u32(net.u32(x+0xcu)+std::uint32_t(digidx)*4u);--digidx;bitcnt=0x1c;}
                    const std::uint32_t bit=(buf>>27)&1u;buf<<=1;
                    if(md==0&&!bit)continue;
                    if(md==1&&!bit){if((e=net.call(0x5793f0u,{res,res}))||red(res))return;continue;}
                    ++bitcpy;bitbuf|=bit<<((w-bitcpy)&31u);md=2;
                    if(bitcpy==w){
                        for(std::uint32_t i=0;i<w;++i)if((e=net.call(0x5793f0u,{res,res}))||red(res))return;
                        if((e=net.call(0x578e20u,{res,M(bitbuf),res}))||red(res))return;
                        bitcpy=0;bitbuf=0;md=1;}}
                if(md==2&&std::int32_t(bitcpy)>0)
                    for(std::uint32_t i=0;i<bitcpy;++i){
                        if((e=net.call(0x5793f0u,{res,res}))||red(res))return;
                        bitbuf<<=1;
                        if(bitbuf&hi)if((e=net.call(0x578e20u,{res,M(1),res}))||red(res))return;}
                if(!mode&&red(res))return;
                for(std::uint32_t k=0;k<0x10u;k+=4u){const std::uint32_t t=net.u32(y+k);net.p32(y+k,net.u32(res+k));net.p32(res+k,t);}
                e=0;}();
            clear(res);}();
        clear(M(1));
        for(std::uint32_t i=lo;i<hi;++i)clear(M(i));
        eax=e;return true;}
    case 0x55d1f0u:{N::Frame L(net,0x590);const std::uint32_t outp=a(0);   // the session manager's accept: datagrams are read (slot 0x10 with the sender's address reference) until one completes a session: a known sender's session (+1BC map, 55CE60) gets the data (slot 4) and is returned; an unknown sender gets a new session (5602A0, 0x138 bytes, given the +1D4 listeners by 55AAB0 and the address by 55A990) fed the data: connected (slot 0x10 = 2) it is mapped (55D010, logged line 0x16B) and returned, otherwise its packet is handled (55CC60); read codes -9 / -8 / -2 stop, -5 closes the sender's session (line 0x135), -6 logged (line 0x141), others logged (line 0x14C) and stop; stopped without a session, the first mapped session whose link dropped (534500's 5274D0) and that holds data (+6C) is returned; *a0 = the session: AL = one was returned; ret 4
        const std::uint32_t from=L(0x20),key=L(0x18),found=L(0x14),buf=L(0x64);
        const auto assign=[&](std::uint32_t s){
            if(const std::uint32_t o=net.u32(outp)){net.p32(o+4u,net.u32(o+4u)-1u);if(!net.u32(o+4u)&&net.u32(outp))net.vcall(net.u32(outp),0,{1u});}
            net.p32(outp,s);net.p32(s+4u,net.u32(s+4u)+1u);};
        const auto relref=[&](std::uint32_t s){if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}};
        const auto lookup=[&]{
            net.p32(found,0);
            const std::uint32_t k=net.u32(from);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
            net.p32(key,k);
            if(k){net.p32(k+4u,net.u32(k+4u)+1u);net.p32(k+4u,net.u32(k+4u)-1u);if(!net.u32(k+4u))net.vcall(k,0,{1u});}
            net.call(0x55ce60u,{key,found},ecx+0x1bcu);
            relref(k);};
        net.p32(from,0);
        bool done=false,stop=false;
        while(!stop&&!done){
            const std::int32_t n=std::int32_t(net.vcall(ecx,0x10u,{from,buf,0x518u}));
            if(n<0){
                switch(n){
                case -9:case -8:case -2:stop=true;break;
                case -6:OR2_BD_ASSERT(0x6083b8u,0x608678u,0x141u,0x5ea6b8u,0x608408u,0x60812cu)break;
                case -5:{OR2_BD_ASSERT(0x6083b8u,0x608678u,0x135u,0x5ea764u,0x608408u,0x608158u)
                    lookup();
                    const std::uint32_t s=net.u32(found);
                    if(s)net.vcall(s,0x1cu);
                    relref(s);
                    break;}
                default:OR2_BD_ASSERT(0x6083b8u,0x608678u,0x14cu,0x5ea6b8u,0x608408u,0x5ed238u)stop=true;break;}
                continue;}
            if(!n)continue;
            lookup();
            std::uint32_t s=net.u32(found);
            if(s){
                net.vcall(s,4u,{buf,std::uint32_t(n)});
                assign(s);done=true;}
            else{
                std::uint32_t c=net.call(0x5231d0u,{0x138u});
                if(c)c=net.call(0x5602a0u,{},c);
                s=c;net.p32(found,s);if(s)net.p32(s+4u,net.u32(s+4u)+1u);
                for(std::uint32_t i=0;i<net.u32(ecx+0x1dcu);++i)net.call(0x55aab0u,{net.u32(net.call(0x55aed0u,{i},ecx+0x1d4u))},s);
                net.call(0x55a990u,{from},s);
                net.vcall(s,4u,{buf,std::uint32_t(n)});
                if(net.vcall(s,0x10u)==2u){
                    OR2_BD_ASSERT(0x6083b8u,0x608678u,0x16bu,0x5ea764u,0x608408u,0x608650u)
                    const std::uint32_t k=net.u32(from);if(k)net.p32(k+4u,net.u32(k+4u)+1u);
                    net.p32(key,k);
                    if(k){net.p32(k+4u,net.u32(k+4u)+1u);net.p32(k+4u,net.u32(k+4u)-1u);if(!net.u32(k+4u))net.vcall(k,0,{1u});}
                    net.call(0x55d010u,{key,found},ecx+0x1bcu);
                    relref(k);
                    assign(s);done=true;}
                else{net.p32(s+4u,net.u32(s+4u)+1u);net.call(0x55cc60u,{s},ecx);}}
            relref(s);}
        if(!done){
            const std::uint32_t map=ecx+0x1bcu;
            const auto bucket=[&](std::uint32_t i){return net.u32(net.u32(map+0x10u)+i*4u);};
            std::uint32_t node=0;
            if(net.u32(map)){std::uint32_t i=0;while(i<net.u32(map+4u)&&!bucket(i))++i;node=bucket(i);}
            while(node&&!done){
                const std::uint32_t s=net.u32(node);if(s)net.p32(s+4u,net.u32(s+4u)+1u);
                const bool down=(net.call(0x5274d0u,{},net.u32(net.call(0x534500u,{found},s)))&0xffu)!=0;
                if(const std::uint32_t t=net.u32(found)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(found,0);}}
                if(down){
                    if(s){net.p32(s+4u,net.u32(s+4u)+1u);net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
                    if(s)net.p32(s+4u,net.u32(s+4u)+1u);
                    if(net.u32(s+0x6cu)){assign(s);done=true;}
                    net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
                if(const std::uint32_t nx=net.u32(node+8u))node=nx;
                else{const std::uint32_t h=net.u32(net.u32(node+4u)+0x20u),n=net.u32(map+4u);
                    node=0;for(std::uint32_t i=(h&(n-1u))+1u;i<n;++i)if(bucket(i)){node=bucket(i);break;}}
                relref(s);}}
        relref(net.u32(from));
        eax=done?1u:0u;return true;}
    case 0x57a960u:{N::Frame L(net,0x1060);const std::uint32_t g=a(0),x=a(1),p=a(2),y=a(3),mode=a(4);   // bignum a3 = a0 ^ a1 mod a2 by sliding windows without Montgomery form: a4 = 0 Barrett (mu = 2^(56 * used) / a2 by 575B70 / 579880, reduced by 5790C0), else 2^k - l (576860 / 579310); mu and the result made in place with 64 digits (CRT malloc 580253): 0, -2 or the error (cdecl)
        const auto M=[&](std::uint32_t i){return L(0x4cu+i*0x10u);};
        const auto clear=[&](std::uint32_t b){const std::uint32_t dp=net.u32(b+0xcu);if(!dp)return;
            for(std::int32_t k=0;k<net.i32(b);++k)net.p32(dp+std::uint32_t(k)*4u,0);
            net.call(0x580bc2u,{dp});net.p32(b+0xcu,0);net.p32(b,0);net.p32(b+4u,0);net.p32(b+8u,0);};
        std::int32_t bits=0;
        if(const std::uint32_t u=net.u32(x)){bits=std::int32_t(u)*0x1c-0x1c;for(std::uint32_t t=net.u32(net.u32(x+0xcu)+u*4u-4u);t;t>>=1)++bits;}
        const std::uint32_t w=!net.u32(x)||bits<=7?2u:bits<=0x24?3u:bits<=0x8c?4u:bits<=0x1c2?5u:bits<=0x517?6u:bits<=0xdc9?7u:8u;
        if((eax=net.call(0x574b00u,{M(1)})))return true;
        const std::uint32_t lo=1u<<(w-1u),hi=1u<<w;
        for(std::uint32_t i=lo;i<hi;++i)
            if(const std::uint32_t e=net.call(0x574b00u,{M(i)})){
                for(std::uint32_t k=lo;k<i;++k)clear(M(k));
                clear(M(1));
                eax=e;return true;}
        const std::uint32_t mu=L(0x30),res=L(0x14);
        const auto make=[&](std::uint32_t b){const std::uint32_t dp=net.call(0x580253u,{0x100u});
            if(!dp)return false;
            for(std::uint32_t k=0;k<0x100u;k+=4u)net.p32(dp+k,0);
            net.p32(b,0);net.p32(b+4u,0x40u);net.p32(b+8u,0);net.p32(b+0xcu,dp);return true;};
        std::uint32_t e=0,redux=0;
        [&]{
            if(!make(mu)){e=0xfffffffeu;return;}
            [&]{
                if(!mode){
                    e=net.call(0x575b70u,{mu,std::uint32_t(net.i32(p)*0x38)});
                    if(!e)e=net.call(0x579880u,{mu,p,mu,0});
                    if(e)return;
                    redux=0x5790c0u;}
                else{if((e=net.call(0x576860u,{p,mu})))return;redux=0x579310u;}
                const auto red=[&](std::uint32_t b){return (e=net.call(redux,{b,p,mu}))!=0;};
                if((e=net.call(0x57a2f0u,{g,p,M(1)})))return;
                if((e=net.call(0x575dc0u,{M(1),M(lo)})))return;
                for(std::uint32_t i=0;i<w-1u;++i)if((e=net.call(0x5793f0u,{M(lo),M(lo)}))||red(M(lo)))return;
                for(std::uint32_t i=lo+1u;i<hi;++i)if((e=net.call(0x578e20u,{M(i-1u),M(1),M(i)}))||red(M(i)))return;
                if(!make(res)){e=0xfffffffeu;return;}
                [&]{
                    {const std::uint32_t dp=net.u32(res+0xcu);for(std::uint32_t k=0;k<net.u32(res+4u);++k)net.p32(dp+k*4u,0);
                     net.p32(dp,1u);net.p32(res,net.u32(dp)?1u:0u);}
                    std::uint32_t md=0,bitcnt=1,buf=0,bitcpy=0,bitbuf=0;std::int32_t digidx=net.i32(x)-1;
                    for(;;){
                        if(--bitcnt==0){
                            if(digidx==-1)break;
                            buf=net.u32(net.u32(x+0xcu)+std::uint32_t(digidx)*4u);--digidx;bitcnt=0x1c;}
                        const std::uint32_t bit=(buf>>27)&1u;buf<<=1;
                        if(md==0&&!bit)continue;
                        if(md==1&&!bit){if((e=net.call(0x5793f0u,{res,res}))||red(res))return;continue;}
                        ++bitcpy;bitbuf|=bit<<((w-bitcpy)&31u);md=2;
                        if(bitcpy==w){
                            for(std::uint32_t i=0;i<w;++i)if((e=net.call(0x5793f0u,{res,res}))||red(res))return;
                            if((e=net.call(0x578e20u,{res,M(bitbuf),res}))||red(res))return;
                            bitcpy=0;bitbuf=0;md=1;}}
                    if(md==2&&std::int32_t(bitcpy)>0)
                        for(std::uint32_t i=0;i<bitcpy;++i){
                            if((e=net.call(0x5793f0u,{res,res}))||red(res))return;
                            bitbuf<<=1;
                            if(bitbuf&hi)if((e=net.call(0x578e20u,{res,M(1),res}))||red(res))return;}
                    for(std::uint32_t k=0;k<0x10u;k+=4u){const std::uint32_t t=net.u32(y+k);net.p32(y+k,net.u32(res+k));net.p32(res+k,t);}
                    e=0;}();
                clear(res);}();
            clear(mu);}();
        clear(M(1));
        for(std::uint32_t i=lo;i<hi;++i)clear(M(i));
        eax=e;return true;}
    case 0x5308f0u:{N::Frame L(net,0x80);   // the host search tick (+4 set, state +A0 = 1): the +AC search over the +C addresses (index +C0 of +14) collects the hosts found (534230 / 534240 at port +18) into the +B0 list and moves to the next address when done or failed (a new 534290 search on 52FC70's address); all searched: none found logs every address (line 0xAA) and fails (+A0 = -3), else the chosen host (+BC) gets a 5357F0 connector (+A4) and a 5355D0 checker (+A8); once both succeed the peer set (5248E0 from the +1C addresses at port +6, the connector's address and the checker's 534C60) goes to +2C, the found list (host first) to a new 55DCB0 session manager (+4C) and the state to 2; a failure moves to the next host (line 0xF6) or, with none left, logs every address (line 0x10D) and fails (-3)
        if(!net.u8(ecx+4u)||net.u32(ecx+0xa0u)!=1u){eax=(net.u32(TibBase)&0xffffff00u)|net.u8(ecx+4u);return true;}   // EAX: fs:[0] (the SEH prologue), AL = the +4 byte it tested
        const std::uint32_t cnt=net.u32(ecx+0x14u),found=ecx+0xb0u;
        const bool all=net.u32(ecx+0xc0u)==cnt;
        const auto addrOf=[&](std::uint32_t i){return net.u32(net.call(0x52fc70u,{i,net.u32(ecx+0x28u)},ecx+0xcu));};
        const auto logAll=[&](std::uint32_t line,std::uint32_t text){
            for(std::uint32_t i=0;i<net.u32(ecx+0x14u);++i){const std::uint32_t v=addrOf(i);
                N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x5ec440u,0x5ec828u,line,0x5ea6b8u},M(0)),0x5ec850u,text,v});}
            net.p32(ecx+0xa0u,0xfffffffdu);};
        const auto startHost=[&](std::uint32_t idx){
            const std::uint32_t ad=L(0x2c);
            net.call(0x524ea0u,{net.call(0x4339a0u,{idx},found)},ad);
            std::uint32_t c=net.call(0x5231d0u,{0x30u});
            if(c)c=net.call(0x5357f0u,{net.u32(ecx+8u),ad},c);
            net.p32(ecx+0xa4u,c);net.call(0x5356c0u,{},c);
            std::uint32_t d=net.call(0x5231d0u,{0x48u});
            if(d)d=net.call(0x5355d0u,{ad},d);
            net.p32(ecx+0xa8u,d);net.call(0x534b50u,{},d);
            net.call(0x524cf0u,{},ad);};
        if(net.u32(ecx+0xacu)&&!all){
            const std::uint32_t st=net.call(0x5341d0u,{},net.u32(ecx+0xacu));
            if(st==0u){
                const std::uint32_t n=net.call(0x534230u,{},net.u32(ecx+0xacu));
                for(std::uint32_t i=0;i<n;++i){
                    const std::uint32_t ip=net.u32(net.call(0x534240u,{L(0x24),i},net.u32(ecx+0xacu)));
                    net.call(0x524e00u,{ip},L(0x18));
                    net.call(0x524ec0u,{L(0x18),net.u16(ecx+0x18u)},L(0x44));
                    if(net.u32(found+8u)==net.u32(found+4u))net.call(0x524770u,{1u},found);
                    if(const std::uint32_t slot=net.u32(found)+net.u32(found+8u)*8u)net.call(0x524ea0u,{L(0x44)},slot);
                    net.p32(found+8u,net.u32(found+8u)+1u);
                    net.call(0x524cf0u,{},L(0x44));net.call(0x524cf0u,{},L(0x18));}}
            if(st==0u||st==2u)net.p32(ecx+0xc0u,net.u32(ecx+0xc0u)+1u);
            if(net.u32(ecx+0xc0u)<cnt){
                if(st!=1u){
                    if(const std::uint32_t o=net.u32(ecx+0xacu))net.vcall(o,0,{1u});
                    std::uint32_t s=net.call(0x5231d0u,{0x38u});if(s)s=net.call(0x534290u,{},s);
                    net.p32(ecx+0xacu,s);
                    net.call(0x534360u,{addrOf(net.u32(ecx+0xc0u))},net.u32(ecx+0xacu));}}
            if(net.u32(ecx+0xc0u)!=cnt)return true;
            if(const std::uint32_t o=net.u32(ecx+0xacu))net.vcall(o,0,{1u});
            net.p32(ecx+0xacu,0);
            if(net.u32(ecx+0xb8u))startHost(net.u32(ecx+0xbcu));
            else logAll(0xaau,0x5ec85cu);
            return true;}
        bool idle=true,checkIdle;
        if(net.call(0x535770u,{},net.u32(ecx+0xa4u))&0xffu){net.call(0x5358f0u,{},net.u32(ecx+0xa4u));idle=false;}
        if(net.call(0x534c40u,{},net.u32(ecx+0xa8u))&0xffu){net.call(0x535430u,{},net.u32(ecx+0xa8u));checkIdle=false;}
        else checkIdle=true;
        if(!all||!idle||!checkIdle)return true;
        if((net.call(0x535790u,{},net.u32(ecx+0xa4u))&0xffu)&&(net.call(0x534c50u,{},net.u32(ecx+0xa8u))&0xffu)){
            do{if(!net.u32(ecx+0x24u))OR2_BD_ASSERT(0x5ec440u,0x5ec828u,0xc6u,0x627e10u,0x6255d5u,0x5ec7e0u)}while(net.u8(0x85dea4u));
            const std::uint32_t v=L(0x54),host=L(0x24),w=L(0x60);
            net.p32(v,0);net.p32(v+4u,0);net.p32(v+8u,0);
            for(std::uint32_t i=0;i<net.u32(ecx+0x24u);++i){
                net.call(0x524ec0u,{net.call(0x494370u,{i},ecx+0x1cu),net.u16(ecx+6u)},L(0x44));
                net.call(0x5247e0u,{L(0x44)},v);
                net.call(0x524cf0u,{},L(0x44));}
            net.call(0x524ea0u,{net.call(0x5357a0u,{},net.u32(ecx+0xa4u))},host);
            std::uint32_t set=net.call(0x5231d0u,{0x28u});
            if(set)set=net.call(0x5248e0u,{v,host,net.u32(net.call(0x534c60u,{},net.u32(ecx+0xa8u)))},set);
            net.call(0x526a50u,{set},ecx+0x2cu);
            if(const std::uint32_t o=net.u32(ecx+0xa4u))net.vcall(o,0,{1u});
            net.p32(ecx+0xa4u,0);
            if(const std::uint32_t o=net.u32(ecx+0xa8u))net.vcall(o,0,{1u});
            net.p32(ecx+0xa8u,0);
            net.call(0x433940u,{found},w);
            if(const std::uint32_t pick=net.u32(ecx+0xbcu)){
                const std::uint32_t t=L(0x34);
                net.call(0x524ea0u,{net.call(0x4339a0u,{0},found)},t);
                const std::uint32_t src=net.call(0x4339a0u,{pick},found);
                const std::uint32_t d0=net.call(0x4339a0u,{0},w);
                net.p32(d0,net.u32(src));net.p32(d0+4u,net.u32(src+4u));
                const std::uint32_t d1=net.call(0x4339a0u,{net.u32(ecx+0xbcu)},w);
                net.p32(d1,net.u32(t));net.p32(d1+4u,net.u32(t+4u));
                net.call(0x524cf0u,{},t);}
            std::uint32_t m=net.call(0x5231d0u,{0x1e0u});
            if(m){const std::uint32_t ps=net.u32(ecx+0x2cu);if(ps)net.p32(ps+4u,net.u32(ps+4u)+1u);
                m=net.call(0x55dcb0u,{net.u32(ecx+8u),ps,ecx+0x34u,net.u32(ecx+0x30u),w},m);}
            net.p32(ecx+0x4cu,m);
            net.p32(ecx+0xa0u,2u);
            net.call(0x433a00u,{},w);net.call(0x524cf0u,{},host);net.call(0x433a00u,{},v);
            return true;}
        if(net.u32(ecx+0xbcu)+1u<net.u32(ecx+0xb8u)){
            OR2_BD_ASSERT(0x5ec440u,0x5ec828u,0xf6u,0x5ea764u,0x5ec850u,0x5ec7acu)
            net.p32(ecx+0xbcu,net.u32(ecx+0xbcu)+1u);
            const std::uint32_t ad=L(0x2c);
            net.call(0x524ea0u,{net.call(0x4339a0u,{net.u32(ecx+0xbcu)},found)},ad);
            if(const std::uint32_t o=net.u32(ecx+0xa4u))net.vcall(o,0,{1u});
            std::uint32_t c=net.call(0x5231d0u,{0x30u});
            if(c)c=net.call(0x5357f0u,{net.u32(ecx+8u),ad},c);
            net.p32(ecx+0xa4u,c);net.call(0x5356c0u,{},c);
            if(const std::uint32_t o=net.u32(ecx+0xa8u))net.vcall(o,0,{1u});
            std::uint32_t d=net.call(0x5231d0u,{0x48u});
            if(d)d=net.call(0x5355d0u,{ad},d);
            net.p32(ecx+0xa8u,d);net.call(0x534b50u,{},d);
            net.call(0x524cf0u,{},ad);
            return true;}
        logAll(0x10du,0x5ec780u);
        return true;}
    case 0x55b900u:{N::Frame L(net,0x80);const std::uint32_t m=a(0);const bool enc=(a(1)&0xffu)!=0;   // a message a0 (a reference) written to a stream session's send ring (+68; states 1 / 2) as a frame: its size (55C950 stream +10) must stay below 0xFAD2 (asserted, line 0x69); a1 set: {length = payload padded to 8 + 5, flag 1, the +90 counter} then DEADBEEF, the kind byte (525F30) and the payload written in place (525AD0) and encrypted with the +78 key and the counter's IV (565230, 566170 / 565F20), the ring advanced (55AF30) and +90 counted; else {length = size + 2, flag 0, kind, payload} (55B050); no room logged (lines 0x81 / 0xC5, AL = 0), the ring compacted when the free run is short (55AD60); 55B740 after; AL = written; a0 released; ret 8
        const std::uint32_t ring0=ecx+0x68u;
        const auto relm=[&]{if(m){net.p32(m+4u,net.u32(m+4u)-1u);if(!net.u32(m+4u))net.vcall(m,0,{1u});}};
        const auto drop=[&](std::uint32_t at,bool zero){if(const std::uint32_t t=net.u32(at)){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(net.u32(at),0,{1u});if(zero)net.p32(at,0);}}};
        const std::uint32_t st=net.u32(ecx+0x60u);
        if(st!=2u&&st!=1u){net.call(0x55b740u,{},ecx);relm();eax=0;return true;}
        do{const bool big=net.u32(net.u32(net.call(0x55c950u,{L(0x14)},m))+0x10u)>=0xfad2u;
            drop(L(0x14),true);
            if(big)OR2_BD_ASSERT(0x60799cu,0x608060u,0x69u,0x627e10u,0x6255d5u,0x6080c0u)}while(net.u8(0x85dea4u));
        const auto freeRoom=[&]{const std::uint32_t r=net.u32(ring0);
            if(net.u32(r+0x14u)>=net.u32(r+0x10u))return net.call(0x55aca0u,{},r)+(net.u32(r+0x10u)-net.u32(r+8u));
            return net.call(0x55aca0u,{},r);};
        const auto room=[&](std::uint32_t need,std::uint32_t line){
            if(net.call(0x55aca0u,{},net.u32(ring0))<need){
                net.call(0x55ad60u,{},net.u32(ring0));
                do{if(net.call(0x55aca0u,{},net.u32(ring0))<need)OR2_BD_ASSERT(0x60799cu,0x608060u,line,0x627e10u,0x6255d5u,0x608010u)}while(net.u8(0x85dea4u));}};
        bool ok=false;
        if(enc){
            const std::uint32_t c=L(0x20);
            net.call(0x566170u,{},c);
            const std::uint32_t size=net.u32(net.u32(net.call(0x55c950u,{L(0x78)},m))+0x10u);
            const std::uint32_t pad=(((size+5u)&0xffffu)+7u)&~7u;
            net.p32(L(0x44),pad);
            drop(L(0x78),false);
            net.p32(L(0x14),0);
            net.call(0x55b740u,{},ecx);
            if(freeRoom()<pad+7u){
                OR2_BD_ASSERT(0x60799cu,0x608060u,0x81u,0x5ea764u,0x607f64u,0x608030u)
                net.call(0x565f10u,{},c);relm();eax=0;return true;}
            room(pad+7u,0x89u);
            net.call(0x565230u,{net.u32(ecx+0x90u),L(0x48)});
            const std::uint32_t r=net.u32(ring0);
            net.p32(L(0x78),pad+5u);ok=(net.call(0x55b050u,{L(0x78),2u},r)&0xffu)!=0;
            if(ok){net.p8(L(0x78),1u);ok=(net.call(0x55b050u,{L(0x78),1u},net.u32(ring0))&0xffu)!=0;}
            if(ok){net.p32(L(0x78),net.u32(ecx+0x90u));ok=(net.call(0x55b050u,{L(0x78),4u},net.u32(ring0))&0xffu)!=0;}
            do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608060u,0x96u,0x627e10u,0x6255d5u,0x607fecu)}while(net.u8(0x85dea4u));
            const std::uint32_t at=net.u32(net.u32(ring0)+0x14u),avail=net.call(0x55aca0u,{},net.u32(ring0));
            net.p32(L(0x14),0);
            std::uint32_t temps=0;bool body=false;
            if(ok){
                net.p32(L(0x78),0xdeadbeefu);
                if(net.call(0x525ad0u,{at,avail,0,L(0x14),L(0x78),4u})&0xffu){
                    net.p8(L(0x78),net.call(0x525f30u,{},m));
                    if(net.call(0x525ad0u,{at,avail,net.u32(L(0x14)),L(0x14),L(0x78),1u})&0xffu){
                        const std::uint32_t d1=net.call(0x55c950u,{L(0x24)},m);temps=1;
                        const std::uint32_t d2=net.call(0x55c950u,{L(0x2c)},m);temps=3;
                        body=(net.call(0x525ad0u,{at,avail,net.u32(L(0x14)),L(0x14),net.u32(net.u32(d2)+8u),net.u32(net.u32(d1)+0x10u)})&0xffu)!=0;}}}
            if(temps&2u)drop(L(0x2c),true);
            if(temps&1u)drop(L(0x24),false);
            do{if(!body)OR2_BD_ASSERT(0x60799cu,0x608060u,0xa2u,0x627e10u,0x6255d5u,0x607fecu)}while(net.u8(0x85dea4u));
            net.p32(L(0x30),pad);
            ok=body&&(net.call(0x565f20u,{ecx+0x78u,0x18u,L(0x48),at,at,L(0x30)},c)&0xffu);
            do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608060u,0xadu,0x627e10u,0x6255d5u,0x607fd8u)}while(net.u8(0x85dea4u));
            net.call(0x55af30u,{pad},net.u32(ring0));
            net.p32(ecx+0x90u,net.u32(ecx+0x90u)+1u);
            do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608060u,0xb4u,0x627e10u,0x6255d5u,0x607fb8u)}while(net.u8(0x85dea4u));
            net.call(0x565f10u,{},c);}
        else{
            const std::uint32_t size=net.u32(net.u32(net.call(0x55c950u,{L(0x78)},m))+0x10u);
            drop(L(0x78),false);
            net.p32(L(0x78),size+2u);
            net.call(0x55b740u,{},ecx);
            const std::uint32_t need=(size&0xffffu)+4u;
            if(freeRoom()<need){
                OR2_BD_ASSERT(0x60799cu,0x608060u,0xc5u,0x5ea764u,0x607f64u,0x608030u)
                relm();eax=0;return true;}
            room(need,0xcdu);
            ok=(net.call(0x55b050u,{L(0x78),2u},net.u32(ring0))&0xffu)!=0;
            if(ok){net.p8(L(0x78),enc?1u:0u);ok=(net.call(0x55b050u,{L(0x78),1u},net.u32(ring0))&0xffu)!=0;}
            const std::uint32_t kind=net.call(0x525f30u,{},m);
            bool temp=false;
            if(ok){net.p8(L(0x78),kind);ok=(net.call(0x55b050u,{L(0x78),1u},net.u32(ring0))&0xffu)!=0;
                if(ok){const std::uint32_t d=net.call(0x55c950u,{L(0x78)},m);temp=true;
                    ok=(net.call(0x55b050u,{net.u32(net.u32(d)+8u),size&0xffffu},net.u32(ring0))&0xffu)!=0;}}
            if(temp)drop(L(0x78),false);
            do{if(!ok)OR2_BD_ASSERT(0x60799cu,0x608060u,0xd9u,0x627e10u,0x6255d5u,0x607f98u)}while(net.u8(0x85dea4u));}
        net.call(0x55b740u,{},ecx);
        relm();
        eax=ok?1u:0u;return true;}
    case 0x56c620u:{N::Frame L(net,0x240);const std::uint32_t from=a(0);   // a connection's handshake request from a0 (packet a1 / a2 read by a 570870 reader, 570940; refused by 56C000 logged line 0x14D): the header's ids (570530 / 562E00 / 570540 / 570550), the sender's address (5709F0), key block (570A00 into a 5656B0 block) and peer set (5709E0 into a new 524810 set with our identity from 55DC10's 566F00); a new connection (+38 = 0) takes the ids (+5E / +60) and, with a trusted address (+C, 524270; else line 0x16C, 56B680, state 0) and a valid answer (56B8D0; else line 0x184), registers the peer (5677E0, 5675A0), takes the address (+2C, peer +C, state 3), answers (56B530, line 0x179) and opens (state 3, line 0x17E); an open one resynchronises (line 0x1FF) or confirms (line 0x21E) its own peer, reconnects a peer with its old ids (like a new one, lines 0x1C5 / 0x1D9 / 0x1DD / 0x1E3) and logs others (lines 0x20E / 0x229); a read key restarts the +40 timer; -2; ret 0xC
        const std::uint32_t rd=L(0x158),hdr=rd+0xcu,ad=L(0x150),key=L(0x34);
        net.call(0x570870u,{},rd);
        if(!(net.call(0x570940u,{a(1),a(2),0,L(0x2c)},rd)&0xffu)){net.call(0x570890u,{},rd);eax=0xfffffffeu;return true;}
        if(!(net.call(0x56c000u,{from,rd},ecx)&0xffu)){
            OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,0x14du,0x5ea6b8u,0x60bbd4u,0x60c704u)
            net.call(0x570890u,{},rd);eax=0xfffffffeu;return true;}
        const std::uint32_t v14=net.call(0x570530u,{},hdr),v18=net.call(0x562e00u,{},hdr),v20=net.call(0x570540u,{},hdr),v28=net.call(0x570550u,{},hdr);
        const std::uint32_t id=net.call(0x55dc10u,{});
        net.call(0x5240c0u,{},ad);
        net.call(0x5656b0u,{},key);
        net.p32(L(0x1c),0);
        std::uint32_t set=net.call(0x5231d0u,{0x28u});
        if(set)set=net.call(0x524810u,{},set);
        net.p32(L(0x10),set);if(set)net.p32(set+4u,net.u32(set+4u)+1u);
        {const std::uint32_t p=net.call(0x5709f0u,{},rd);net.p32(ad,net.u32(p));net.p32(ad+4u,net.u32(p+4u));}
        bool ok=(net.call(0x5656e0u,{net.call(0x570a00u,{},rd),0x8cu},key)&0xffu)!=0;
        net.call(0x566f00u,{L(0x1c)},id);
        {const std::uint32_t me=net.u32(L(0x1c));if(me)net.p32(me+4u,net.u32(me+4u)+1u);
         net.call(0x524b20u,{me,net.call(0x5709e0u,{},rd)},set);}
        const auto logIds=[&](std::uint32_t line,std::uint32_t text,std::uint32_t x,std::uint32_t y){
            N::Frame M(net,0x10);net.call(0x523fb0u,{net.call(0x523e40u,{0x60bb6cu,0x60c6a8u,line,0x5ea764u},M(0)),0x60bbd4u,text,x,y});};
        const auto takeAddress=[&]{
            const std::uint32_t pr=net.u32(ecx+0x34u);
            net.p32(pr+0xcu,net.u32(from));net.p32(pr+0x10u,net.u32(from+4u));net.p32(pr+8u,3u);
            net.p32(ecx+0x2cu,net.u32(from));net.p32(ecx+0x30u,net.u32(from+4u));};
        const auto untrusted=[&](std::uint32_t line){
            OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,line,0x5ea6b8u,0x60bbd4u,0x60c690u)
            net.p32(L(0x20),0);net.call(0x56b680u,{from,L(0x20)},ecx);net.p32(ecx+0x38u,0);};
        const auto syncPeer=[&](std::uint32_t line){
            if(net.u32(ecx+0x38u)!=3u)net.p32(ecx+0x38u,3u);
            do{if(net.u32(net.u32(ecx+0x34u)+8u)!=3u)OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,line,0x627e10u,0x6255d5u,0x60c608u)}while(net.u8(0x85dea4u));};
        if(ok){
            const std::uint32_t A=net.u16(ecx+0x5eu),c=v14&0xffffu,d=v18&0xffffu,e=v20&0xffffu,f=v28&0xffffu;
            if(!net.u32(ecx+0x38u)){
                net.p16(ecx+0x60u,v18);net.p16(ecx+0x5eu,v14);
                if(!(net.call(0x524270u,{ad},net.u32(ecx+0xcu))&0xffu))untrusted(0x16cu);
                else if(net.call(0x56b8d0u,{key,ad},ecx)&0xffu){
                    net.p32(set+4u,net.u32(set+4u)+1u);net.call(0x5677e0u,{set},id);
                    net.p32(set+4u,net.u32(set+4u)+1u);net.call(0x5675a0u,{set,ad,ecx+0x34u},id);
                    takeAddress();
                    logIds(0x179u,0x60c4e8u,net.u16(ecx+0x5eu),net.u16(ecx+0x60u));
                    net.call(0x56b530u,{from,rd},ecx);
                    net.p32(ecx+0x38u,3u);
                    OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,0x17eu,0x5ea764u,0x60bbd4u,0x60c644u)}
                else{OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,0x184u,0x5ea6b8u,0x60bbd4u,0x60c620u)ok=false;}}
            else if(A==c){
                if(net.u16(ecx+0x60u)!=d||!f){
                    syncPeer(0x1fbu);
                    net.p16(ecx+0x60u,v18);
                    logIds(0x1ffu,0x60c5d0u,net.u16(ecx+0x5eu),d);
                    net.call(0x56b530u,{from,rd},ecx);}
                else{
                    syncPeer(0x21cu);
                    logIds(0x21eu,0x60c560u,net.u16(ecx+0x5eu),net.u16(ecx+0x60u));
                    net.call(0x56b530u,{from,rd},ecx);}}
            else{
                const std::uint32_t B=net.u16(ecx+0x60u);
                if(B!=d&&A==e&&B==f){
                    if(!(net.call(0x524270u,{ad},net.u32(ecx+0xcu))&0xffu)){
                        net.p16(ecx+0x60u,v18);net.p16(ecx+0x5eu,v14);
                        untrusted(0x1c5u);}
                    else if(net.call(0x56b8d0u,{key,ad},ecx)&0xffu){
                        net.call(0x56c3e0u,{},ecx);
                        net.p16(ecx+0x60u,v18);net.p16(ecx+0x5eu,v14);
                        net.p32(set+4u,net.u32(set+4u)+1u);net.call(0x5675a0u,{set,ad,ecx+0x34u},id);
                        takeAddress();
                        net.call(0x56b530u,{from,rd},ecx);
                        logIds(0x1d9u,0x60c658u,net.u16(ecx+0x5eu),net.u16(ecx+0x60u));
                        net.p32(ecx+0x38u,3u);
                        OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,0x1ddu,0x5ea764u,0x60bbd4u,0x60c644u)}
                    else{OR2_BD_ASSERT(0x60bb6cu,0x60c6a8u,0x1e3u,0x5ea6b8u,0x60bbd4u,0x60c620u)ok=false;}}
                else if(B==d)logIds(0x20eu,0x60c598u,A,B);
                else logIds(0x229u,0x60c528u,A,net.u16(ecx+0x60u));}}
        if(set){net.p32(set+4u,net.u32(set+4u)-1u);if(!net.u32(set+4u))net.vcall(set,0,{1u});}
        if(const std::uint32_t t=net.u32(L(0x1c))){net.p32(t+4u,net.u32(t+4u)-1u);if(!net.u32(t+4u)){net.vcall(t,0,{1u});net.p32(L(0x1c),0);}}
        net.call(0x5656c0u,{},key);
        if(ok)net.call(0x565af0u,{},ecx+0x40u);
        net.call(0x570890u,{},rd);
        eax=0xfffffffeu;return true;}
    case 0x576c10u:{N::Frame L(net,0xd0);const std::uint32_t x=a(0),y=a(1),out=a(2);   // bignum Toom-3 multiply: both split in three at a third of the smaller size, five products (a0 b0, a2 b2, (a2 + 2(a1 + 2a0))(b2 + 2(b1 + 2b0)), (a0 + 2(a1 + 2a2))(b0 + 2(b1 + 2b2)), (a0 + a1 + a2)(b0 + b1 + b2)) interpolated like 577470 and recombined into a2: 0 or the error (cdecl)
        const std::uint32_t w0=L(0xc0),w1=L(0x40),w2=L(0x20),w3=L(0x30),w4=L(0x70),p0=L(0xb0),p1=L(0x50),p2=L(0x80),q0=L(0xa0),q1=L(0x60),q2=L(0x90),t1=L(0),t2=L(0x10);
        if((eax=net.call_list(0x574b50u,{w0,w1,w2,w3,w4,p0,p1,p2,q0,q1,q2,t1,t2,0})))return true;
        std::int32_t m=net.i32(y);if(net.i32(x)<m)m=net.i32(x);
        const std::int32_t third=m/3;
        const std::uint32_t bits=std::uint32_t(third*0x1c);
        std::uint32_t e=0;
        [&]{
            const auto f=[&](std::uint32_t pc,std::initializer_list<std::uint32_t> args){return (e=net.call(pc,args))!=0;};
            if(f(0x576270u,{x,bits,p0})||f(0x575dc0u,{x,p1}))return;
            net.call(0x5768e0u,{p1,std::uint32_t(third)});net.call(0x576270u,{p1,bits,p1});
            if(f(0x575dc0u,{x,p2}))return;
            net.call(0x5768e0u,{p2,std::uint32_t(third*2)});
            if(f(0x576270u,{y,bits,q0})||f(0x575dc0u,{y,q1}))return;
            net.call(0x5768e0u,{q1,std::uint32_t(third)});net.call(0x576270u,{q1,bits,q1});
            if(f(0x575dc0u,{y,q2}))return;
            net.call(0x5768e0u,{q2,std::uint32_t(third*2)});
            if(f(0x578e20u,{p0,q0,w0})||f(0x578e20u,{p2,q2,w4})
             ||f(0x574d60u,{p0,t1})||f(0x575be0u,{t1,p1,t1})||f(0x574d60u,{t1,t1})||f(0x575be0u,{t1,p2,t1})
             ||f(0x574d60u,{q0,t2})||f(0x575be0u,{t2,q1,t2})||f(0x574d60u,{t2,t2})||f(0x575be0u,{t2,q2,t2})
             ||f(0x578e20u,{t1,t2,w1})
             ||f(0x574d60u,{p2,t1})||f(0x575be0u,{t1,p1,t1})||f(0x574d60u,{t1,t1})||f(0x575be0u,{t1,p0,t1})
             ||f(0x574d60u,{q2,t2})||f(0x575be0u,{t2,q1,t2})||f(0x574d60u,{t2,t2})||f(0x575be0u,{t2,q0,t2})
             ||f(0x578e20u,{t1,t2,w3})
             ||f(0x575be0u,{p2,p1,t1})||f(0x575be0u,{t1,p0,t1})||f(0x575be0u,{q2,q1,t2})||f(0x575be0u,{t2,q0,t2})
             ||f(0x578e20u,{t1,t2,w2})
             ||f(0x576a90u,{w1,w4,w1})||f(0x576a90u,{w3,w0,w3})||f(0x575e30u,{w1,w1})||f(0x575e30u,{w3,w3})
             ||f(0x576a90u,{w2,w0,w2})||f(0x576a90u,{w2,w4,w2})||f(0x576a90u,{w1,w2,w1})||f(0x576a90u,{w3,w2,w3})
             ||f(0x576320u,{w0,3u,t1})||f(0x576a90u,{w1,t1,w1})||f(0x576320u,{w4,3u,t1})||f(0x576a90u,{w3,t1,w3})
             ||f(0x574e00u,{w2,3u,w2})||f(0x576a90u,{w2,w1,w2})||f(0x576a90u,{w2,w3,w2})||f(0x576a90u,{w1,w2,w1})||f(0x576a90u,{w3,w2,w3})
             ||f(0x575ef0u,{w1,w1,0})||f(0x575ef0u,{w3,w3,0})
             ||f(0x574c80u,{w1,std::uint32_t(third)})||f(0x574c80u,{w2,std::uint32_t(third*2)})||f(0x574c80u,{w3,std::uint32_t(third*3)})||f(0x574c80u,{w4,std::uint32_t(third*4)})
             ||f(0x575be0u,{w0,w1,out})||f(0x575be0u,{w2,w3,t1})||f(0x575be0u,{w4,t1,t1}))return;
            e=net.call(0x575be0u,{t1,out,out});}();
        net.call_list(0x5747e0u,{w0,w1,w2,w3,w4,p0,p1,p2,q0,q1,q2,t1,t2,0});
        eax=e;return true;}
    case 0x57f260u:{const std::uint32_t key=a(0),keylen=a(1),rounds=a(2),sk=a(3);   // AES (Rijndael) key schedule, encryption keys only: a1 = 16 / 24 / 32 bytes of the key a0 (big-endian words) expanded into a3 with the T-table mix (617F78 / 618B78 / 618778 / 618378) and round constants (01000000, then 618F7C...); rounds a2 must be 0 or 10 / 12 / 14 (+1E0): 0, 3 (bad size) or 4 (bad rounds) (cdecl)
        if(!key)net.call(0x536d60u,{0x735538u,0x735520u,0x87u});
        if(!sk)net.call(0x536d60u,{0x73555cu,0x735544u,0x88u});
        if(keylen!=0x10u&&keylen!=0x18u&&keylen!=0x20u){eax=3u;return true;}
        const std::uint32_t nr=(keylen/8u)*2u+6u;
        if(rounds&&rounds!=nr){eax=4u;return true;}
        net.p32(sk+0x1e0u,nr);
        const auto rk=[&](std::uint32_t i){return sk+i*4u;};
        const auto load=[&](std::uint32_t i){const std::uint32_t p=key+i*4u;
            net.p32(rk(i),std::uint32_t(net.u8(p))<<24|std::uint32_t(net.u8(p+1u))<<16|std::uint32_t(net.u8(p+2u))<<8|net.u8(p+3u));};
        const auto mix=[&](std::uint32_t t){return net.u32(0x617f78u+(t>>24)*4u)^net.u32(0x618b78u+((t>>16)&0xffu)*4u)^net.u32(0x618778u+((t>>8)&0xffu)*4u)^net.u32(0x618378u+(t&0xffu)*4u);};
        const auto rcon=[&](std::uint32_t i){return i?net.u32(0x618f78u+i*4u):0x1000000u;};
        const auto x=[&](std::uint32_t d,std::uint32_t s1,std::uint32_t s2){net.p32(rk(d),net.u32(rk(s1))^net.u32(rk(s2)));};
        for(std::uint32_t i=0;i<keylen/4u;++i)load(i);
        if(keylen==0x10u)
            for(std::uint32_t i=0,b=0;i<10u;++i,b+=4u){
                net.p32(rk(b+4u),net.u32(rk(b))^mix(net.u32(rk(b+3u)))^rcon(i));
                x(b+5u,b+1u,b+4u);x(b+6u,b+2u,b+5u);x(b+7u,b+3u,b+6u);}
        else if(keylen==0x18u)
            for(std::uint32_t i=0,b=0;;++i,b+=6u){
                net.p32(rk(b+6u),net.u32(rk(b))^mix(net.u32(rk(b+5u)))^rcon(i));
                x(b+7u,b+1u,b+6u);x(b+8u,b+2u,b+7u);x(b+9u,b+3u,b+8u);
                if(i==7u)break;
                x(b+10u,b+4u,b+9u);x(b+11u,b+5u,b+10u);}
        else
            for(std::uint32_t i=0,b=0;;++i,b+=8u){
                net.p32(rk(b+8u),net.u32(rk(b))^mix(net.u32(rk(b+7u)))^rcon(i));
                x(b+9u,b+1u,b+8u);x(b+10u,b+2u,b+9u);x(b+11u,b+3u,b+10u);
                if(i==6u)break;
                const std::uint32_t t=net.u32(rk(b+11u));
                net.p32(rk(b+12u),net.u32(rk(b+4u))^mix((t>>8)|(t<<24)));
                x(b+13u,b+5u,b+12u);x(b+14u,b+6u,b+13u);x(b+15u,b+7u,b+14u);}
        eax=0;return true;}
    // functions hidden inside larger functions.csv rows (found by tools scanning for prologues after padding)
    case 0x522430u:   // constructor: +0..+10 = 0; this (no functions.csv row)
        for(std::uint32_t k=0;k<0x14u;k+=4u)net.p32(ecx+k,0);
        eax=ecx;return true;
    // 525170 (the pool free callback [85DE90]) is not a case: bdAlloc / bdFree / bdRealloc run on the platform heap (network_external 525150 / 525170 / 5251E0)
    case 0x57f750u:{const std::uint32_t pt=a(0),ct=a(1),sk=a(2);   // AES (Rijndael) block encryption of the 16 bytes a0 into a1 with the key schedule a2 (rounds +1E0): T tables 616B78 / 617378 / 617778 / 617B78, last round 618B78 / 618778 / 618378 / 617F78 (cdecl, no functions.csv row)
        if(!pt)net.call(0x536d60u,{0x735584u,0x73556cu,0x12du});
        if(!ct)net.call(0x536d60u,{0x7355a8u,0x735590u,0x12eu});
        if(!sk)net.call(0x536d60u,{0x7355ccu,0x7355b4u,0x12fu});
        const auto ld=[&](std::uint32_t p){return std::uint32_t(net.u8(p))<<24|std::uint32_t(net.u8(p+1u))<<16|std::uint32_t(net.u8(p+2u))<<8|net.u8(p+3u);};
        const auto T=[&](std::uint32_t tab,std::uint32_t v){return net.u32(tab+v*4u);};
        const auto b=[](std::uint32_t v,unsigned n){return (v>>(n*8u))&0xffu;};
        std::uint32_t rk=sk;
        std::uint32_t s0=ld(pt)^net.u32(rk),s1=ld(pt+4u)^net.u32(rk+4u),s2=ld(pt+8u)^net.u32(rk+8u),s3=ld(pt+0xcu)^net.u32(rk+0xcu);
        const auto round=[&](std::uint32_t a0,std::uint32_t a1,std::uint32_t a2,std::uint32_t a3,std::uint32_t k){
            return T(0x616b78u,b(a0,3))^T(0x617378u,b(a1,2))^T(0x617778u,b(a2,1))^T(0x617b78u,b(a3,0))^net.u32(k);};
        std::uint32_t t0=round(s0,s1,s2,s3,rk+0x10u),t1=round(s1,s2,s3,s0,rk+0x14u),t2=round(s2,s3,s0,s1,rk+0x18u),t3=round(s3,s0,s1,s2,rk+0x1cu);
        rk+=0x20u;
        for(std::int32_t r=(net.i32(sk+0x1e0u)>>1)-1;r!=0;--r){
            s0=round(t0,t1,t2,t3,rk);s1=round(t1,t2,t3,t0,rk+4u);s2=round(t2,t3,t0,t1,rk+8u);s3=round(t3,t0,t1,t2,rk+0xcu);
            t0=round(s0,s1,s2,s3,rk+0x10u);t1=round(s1,s2,s3,s0,rk+0x14u);t2=round(s2,s3,s0,s1,rk+0x18u);t3=round(s3,s0,s1,s2,rk+0x1cu);
            rk+=0x20u;}
        const auto last=[&](std::uint32_t a0,std::uint32_t a1,std::uint32_t a2,std::uint32_t a3,std::uint32_t k){
            return T(0x618b78u,b(a0,3))^T(0x618778u,b(a1,2))^T(0x618378u,b(a2,1))^T(0x617f78u,b(a3,0))^net.u32(k);};
        const auto st=[&](std::uint32_t p,std::uint32_t v){net.p8(p,v>>24);net.p8(p+1u,v>>16);net.p8(p+2u,v>>8);net.p8(p+3u,v);};
        st(ct,last(t0,t1,t2,t3,rk));st(ct+4u,last(t1,t2,t3,t0,rk+4u));st(ct+8u,last(t2,t3,t0,t1,rk+8u));st(ct+0xcu,last(t3,t0,t1,t2,rk+0xcu));
        eax=ct;return true;}
    case 0x55a6d0u:{const std::uint32_t curve=a(0),map=a(1),lsp=a(4);const std::int32_t n=std::int32_t(a(2)),ln=std::int32_t(a(3)),m=std::int32_t(a(5));   // the codec's LSP-to-curve (Vorbis floor 0 style) in 24-bit x87 arithmetic: the a5 LSP coefficients a4 turned into cosines (table 732DB0), then for each run of equal a1 map entries the a0 curve values scaled by the filter response at cos(k * [6280C8] / a3) through the inverse square root (732FB8, 7330C0 by the frexp exponent) and dB tables (733148 / 7331D8) with amp a6 / offset a7 (cdecl)
        using driving::X87;
        const auto fist=[](X87 v)->std::int32_t{const double r=std::nearbyint(double(v));   // FISTP: round to nearest, out of range = indefinite
            if(!(r>=-2147483648.0&&r<2147483648.0))return std::numeric_limits<std::int32_t>::min();
            return std::int32_t(r);};
        const auto F=[&](std::uint32_t at){return X87(net.f32(at));};
        const auto D=[&](std::uint32_t at){double v;const std::uint64_t b=std::uint64_t(net.u32(at))|std::uint64_t(net.u32(at+4u))<<32;std::memcpy(&v,&b,8);return X87(v);};
        const auto bits=[](std::uint32_t u){float f;std::memcpy(&f,&u,4);return X87(f);};
        const auto lookup=[&](X87 d,std::uint32_t tab){   // table interpolation at d, the index being d - 0.5 rounded
            const X87 dd=X87(double(d));
            const std::int32_t i=fist(dd-D(0x607890u));
            const std::uint32_t at=tab+std::uint32_t(i)*4u;
            return ((F(at+4u)-F(at))*(dd-X87(i)))+F(at);};
        const X87 wdel(driving::x87_float(F(0x6280c8u)/X87(ln)));
        for(std::int32_t i=0;i<m;++i){
            const std::uint32_t at=lsp+std::uint32_t(i)*4u;
            net.pf(at,driving::x87_float(lookup(F(at)*D(0x607960u),0x732db0u)));}
        const X87 one=F(0x62806cu);
        std::int32_t i=0;
        while(i<n){
            const std::int32_t k=net.i32(map+std::uint32_t(i)*4u);
            const X87 w(driving::x87_float(lookup((X87(k)*wdel)*D(0x607960u),0x732db0u)));
            X87 A(0.70710677f),B(0.70710677f);
            std::uint32_t c=std::uint32_t(m>>1),p=lsp;
            do{A=A*(F(p)-w);B=B*(F(p+4u)-w);p+=8u;}while(--c);
            const X87 bq(driving::x87_float(B));
            X87 sum;
            if(m&1){A=A*(F(p)-w);A=A*A;sum=A+((one-w*w)*bq)*bq;}
            else{const X87 a2=A*((w+one)*A);sum=a2+((one-w)*bq)*bq;}
            const double sd=double(sum);
            int qexp=0;double mant=sd;
            if(sd!=0.0&&std::isfinite(sd))mant=std::frexp(sd,&qexp);   // the CRT frexp (5832D8)
            const X87 iv=lookup((X87(mant)*F(0x6281d4u))-F(0x5b0424u),0x732fb8u);
            const X87 db=((iv*F(0x7330c0u+std::uint32_t(qexp+m)*4u))*bits(a(6))-bits(a(7)))*F(0x5c1c70u)-F(0x628064u);
            const std::int32_t di=fist(X87(double(db)));
            X87 q;
            if(di<0)q=one;
            else if(di>=0x460)q=F(0x619a34u);
            else q=F(0x7331d8u+std::uint32_t(di&0x1f)*4u)*F(0x733148u+std::uint32_t(di>>5)*4u);
            do{const std::uint32_t at=curve+std::uint32_t(i)*4u;net.pf(at,driving::x87_float(q*F(at)));++i;}
            while(net.i32(map+std::uint32_t(i)*4u)==k);}
        return true;}
    // DES / 3DES (LibTomCrypt descriptors 60D730 "des" / 60D780 "3des"): the passes 572C70 and key schedules 5733F0 are members (register arguments)
    case 0x573720u:{const std::uint32_t key=a(0),sk=a(3);   // DES setup: key a0 (a1 must be 8 bytes, rounds a2 0 or 16) into the encryption (+0) and decryption (+80) schedules of a3: 0, 3 (bad size) or 4 (bad rounds) (cdecl)
        if(!key)net.call(0x536d60u,{0x734d1cu,0x734d08u,0x602u});
        if(!sk)net.call(0x536d60u,{0x734d3cu,0x734d28u,0x603u});
        if(a(2)&&a(2)!=0x10u){eax=4u;return true;}
        if(a(1)!=8u){eax=3u;return true;}
        net.des_key_5733f0(key,0,sk);net.des_key_5733f0(key,1u,sk+0x80u);
        eax=0;return true;}
    case 0x5737b0u:{const std::uint32_t key=a(0),sk=a(3);   // 3DES setup: the 24-byte key a0 (a1 must be 0x18, rounds a2 0 or 16) into the three encryption (+0 / +80 / +100) and decryption (+180 / +200 / +280) schedules of a3: 0, 3 or 4 (cdecl)
        if(!key)net.call(0x536d60u,{0x734d60u,0x734d4cu,0x61du});
        if(!sk)net.call(0x536d60u,{0x734d80u,0x734d6cu,0x61eu});
        if(a(2)&&a(2)!=0x10u){eax=4u;return true;}
        if(a(1)!=0x18u){eax=3u;return true;}
        net.des_key_5733f0(key,0,sk);net.des_key_5733f0(key+8u,1u,sk+0x80u);net.des_key_5733f0(key+0x10u,0,sk+0x100u);
        net.des_key_5733f0(key,1u,sk+0x280u);net.des_key_5733f0(key+8u,0,sk+0x200u);net.des_key_5733f0(key+0x10u,1u,sk+0x180u);
        eax=0;return true;}
    case 0x572f10u:case 0x573010u:case 0x573110u:case 0x573230u:{N::Frame L(net,8);   // DES / 3DES ECB encrypt (572F10 / 573110) or decrypt (573010 / 573230) of the 8-byte block a0 into a1 with the schedule a2 (asserted, decrypt checking a1 first); EAX = the second output word (cdecl)
        const std::uint32_t in=a(0),out=a(1),sk=a(2);
        const bool dec=pc==0x573010u||pc==0x573230u;
        const std::uint32_t line=pc==0x572f10u?0x63cu:pc==0x573010u?0x64fu:pc==0x573110u?0x663u:0x678u;
        const std::uint32_t msg=pc==0x572f10u?0x734da4u:pc==0x573010u?0x734e08u:pc==0x573110u?0x734e6cu:0x734ed0u;   // the three asserts' texts / files are 0x20 apart
        const std::uint32_t first=dec?out:in,second=dec?in:out;
        if(!first)net.call(0x536d60u,{msg,msg-0x14u,line});
        if(!second)net.call(0x536d60u,{msg+0x20u,msg+0xcu,line+1u});
        if(!sk)net.call(0x536d60u,{msg+0x40u,msg+0x2cu,line+2u});
        const auto ld=[&](std::uint32_t p){return std::uint32_t(net.u8(p))<<24|std::uint32_t(net.u8(p+1u))<<16|std::uint32_t(net.u8(p+2u))<<8|net.u8(p+3u);};
        net.p32(L(0),ld(in));net.p32(L(4),ld(in+4u));
        if(pc==0x572f10u)net.des_func_572c70(L(0),sk);
        else if(pc==0x573010u)net.des_func_572c70(L(0),sk+0x80u);
        else for(std::uint32_t k=0;k<3u;++k)net.des_func_572c70(L(0),sk+(pc==0x573110u?0u:0x180u)+k*0x80u);
        for(std::uint32_t k=0;k<8u;++k)net.p8(out+k,net.u32(L(k&4u))>>(24u-(k&3u)*8u));
        eax=net.u32(L(4));return true;}
    case 0x573880u:{N::Frame L(net,0x110);const std::uint32_t tmp=L(0),sk=L(8);   // DES self test over the 20 vectors 6160CC (0x20 bytes: encrypt flag, key, input, expected): each result checked, then 1000 encryptions and decryptions of a zero block must give it back: 0, or 5 (cdecl)
        for(std::uint32_t v=0x6160d0u;v<0x616350u;v+=0x20u){
            net.des_key_5733f0(v,0,sk);net.des_key_5733f0(v,1u,sk+0x80u);
            net.call(net.u32(v-4u)?0x572f10u:0x573010u,{v+8u,tmp,sk});
            if(net.u32(tmp)!=net.u32(v+0x10u)||net.u32(tmp+4u)!=net.u32(v+0x14u)){eax=5u;return true;}
            net.p32(tmp,0);net.p32(tmp+4u,0);
            for(int k=0;k<1000;++k)net.call(0x572f10u,{tmp,tmp,sk});
            for(int k=0;k<1000;++k)net.call(0x573010u,{tmp,tmp,sk});
            for(std::uint32_t k=0;k<8u;++k)if(net.u8(tmp+k)){eax=5u;return true;}}
        eax=0;return true;}
    case 0x5739a0u:{   // 3DES self test: 573880 first, then a zero block through a zero 24-byte key, encrypted and decrypted back: 0, 5 or 573880's error (cdecl)
        if((eax=net.call(0x573880u)))return true;
        N::Frame L(net,0x330);const std::uint32_t pt=L(0),key=L(8),back=L(0x20),ct=L(0x28),sk=L(0x30);
        net.des_key_5733f0(key,0,sk);net.des_key_5733f0(key+8u,1u,sk+0x80u);net.des_key_5733f0(key+0x10u,0,sk+0x100u);
        net.des_key_5733f0(key,1u,sk+0x280u);net.des_key_5733f0(key+8u,0,sk+0x200u);net.des_key_5733f0(key+0x10u,1u,sk+0x180u);
        net.call(0x573110u,{pt,ct,sk});
        net.call(0x573230u,{ct,back,sk});
        eax=net.u32(back)==net.u32(pt)&&net.u32(back+4u)==net.u32(pt+4u)?0u:5u;return true;}
    // SHA-1 / SHA-256 process and done (descriptors 616348 / 616988); the compressions 573E80 / 57CF30 are members
    case 0x5743a0u:   // SHA-1 process: a2 bytes of a1 into the state a0 (both asserted): 0, or 0x10 for a bad curlen (cdecl)
        if(!a(0))net.call(0x536d60u,{0x7350a0u,0x73508cu,0xbfu});
        if(!a(1))net.call(0x536d60u,{0x7350c0u,0x7350acu,0xbfu});
        eax=net.hash_process(a(0),a(1),a(2),false);return true;
    case 0x57ed10u:   // SHA-256 process (SHA-224 too): a2 bytes of a1 into the state a0 (both asserted): 0, or 0x10 (cdecl)
        if(!a(0))net.call(0x536d60u,{0x7352fcu,0x7352e0u,0xecu});
        if(!a(1))net.call(0x536d60u,{0x735324u,0x735308u,0xecu});
        eax=net.hash_process(a(0),a(1),a(2),true);return true;
    case 0x5744c0u:   // SHA-1 done: padding and the bit length, the 20-byte digest to a1 (both asserted): 0, or 0x10 (cdecl)
        if(!a(0))net.call(0x536d60u,{0x7350e0u,0x7350ccu,0xcbu});
        if(!a(1))net.call(0x536d60u,{0x735100u,0x7350ecu,0xccu});
        eax=net.hash_done(a(0),a(1),false);return true;
    case 0x57ee30u:   // SHA-256 done: the 32-byte digest to a1 (both asserted): 0, or 0x10 (cdecl)
        if(!a(0))net.call(0x536d60u,{0x73534cu,0x735330u,0xf8u});
        if(!a(1))net.call(0x536d60u,{0x735374u,0x735358u,0xf9u});
        eax=net.hash_done(a(0),a(1),true);return true;
    case 0x55a650u:{const std::uint32_t vb=a(0),look=a(1),memo=a(2),out=a(3),info=net.u32(look+0x14u);   // Vorbis floor0 inverse2: the bark map made (55A370, a member), then with decoded coefficients a2 the curve a3 from 55A6D0 (amplitude a2[m], info +10 as the dB range): 1; else a3 zeroed (n[W] words): 0 (cdecl)
        net.floor0_map_55a370(vb,info,look);
        const std::uint32_t w=net.u32(vb+0x1cu);
        if(!memo){
            const std::uint32_t n=net.u32(look+0xcu+w*4u)*4u;
            for(std::uint32_t k=0;k<n;++k)net.p8(out+k,0);
            eax=0;return true;}
        const std::uint32_t m=net.u32(look+4u);
        float db=float(net.i32(info+0x10u));std::uint32_t dbits;std::memcpy(&dbits,&db,4);
        net.call_list(0x55a6d0u,{out,net.u32(net.u32(look+8u)+w*4u),net.u32(look+0xcu+w*4u),net.u32(look),memo,m,net.u32(memo+m*4u),dbits});
        eax=1u;return true;}
    // bdPlatform socket / thread wrappers over the WS2_32 and KERNEL32 imports (net.ws / net.system_call: the platform layer)
    case 0x534b00u:eax=net.system_call(0x51u,{});return true;   // GetTickCount (tail jump to the import)
    case 0x566780u:eax=net.system_call(0x45u,{a(0),0xffffffffu});return true;   // WaitForSingleObject(a0, INFINITE) (cdecl)
    case 0x566790u:eax=net.system_call(0x3bu,{a(0)});return true;   // CloseHandle(a0) (cdecl)
    case 0x5667a0u:eax=net.ws(4u,{2u,1u,6u});return true;   // socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) (cdecl)
    case 0x566840u:{N::Frame L(net,0x110);   // select on the socket a0 for an exception (zero timeout L(0), the fd_set L(8)): AL = none (select 0; the original also accepts the error codes 10004 / 10022 / 10036 as results), 0 when signalled (cdecl)
        net.p32(L(8),1u);net.p32(L(0xc),a(0));
        const std::uint32_t r=net.ws(13u,{0,0,0,L(8),L(0)});
        if(std::int32_t(r)>0){eax=r&0xffffff00u;return true;}
        eax=r==0||r==0x2714u||r==0x2726u||r==0x2734u?1u:(r-0x2734u)&0xffffff00u;return true;}
    case 0x534660u:case 0x5668b0u:case 0x566960u:{N::Frame L(net,0x10);const std::uint32_t sock=a(0);   // the sockaddr_in L(0) (AF_INET, address *a1, port htons(a2)): 534660 sendto(*a0, a3, a4 bytes) (the sent total 85DEE0 += bytes + 0x1C), 5668B0 bind then listen(0x7FFFFFFF) (bind failing: closesocket, -1), 566960 connect; a closed socket (-1) -10 (not checked by 566960); WSA errors mapped to -8 / -7 / -9 / -2 / -6 / -5, else -1 (cdecl)
        if(pc!=0x566960u&&net.u32(sock)==0xffffffffu){eax=0xfffffff6u;return true;}
        net.p16(L(0),2u);net.p32(L(4),net.u32(a(1)));
        net.p16(L(2),net.ws(5u,{a(2)}));
        if(pc==0x5668b0u){
            if(net.ws(6u,{net.u32(sock),L(0),0x10u})==0xffffffffu){net.ws(8u,{net.u32(sock)});eax=0xffffffffu;return true;}
            net.ws(12u,{net.u32(sock),0x7fffffffu});eax=1u;return true;}
        const std::uint32_t r=pc==0x534660u?net.ws(1u,{net.u32(sock),a(3),a(4),0,L(0),0x10u}):net.ws(11u,{net.u32(sock),L(0),0x10u});
        if(std::int32_t(r)>=0){
            if(pc==0x566960u){eax=1u;return true;}
            const std::uint64_t t=(std::uint64_t(net.u32(0x85dee4u))<<32|net.u32(0x85dee0u))+std::uint64_t(std::int64_t(std::int32_t(r+0x1cu)));
            net.p32(0x85dee0u,std::uint32_t(t));net.p32(0x85dee4u,std::uint32_t(t>>32));eax=r;return true;}
        switch(net.ws(18u,{})){
        case 10004u:eax=0xfffffff8u;break;
        case 10022u:eax=pc==0x534660u?0xfffffff9u:0xfffffff7u;break;
        case 10039u:case 10047u:case 10049u:eax=pc==0x534660u?0xfffffff9u:0xffffffffu;break;
        case 10035u:eax=0xfffffffeu;break;
        case 10040u:eax=0xfffffffau;break;
        case 10050u:case 10051u:case 10053u:case 10054u:case 10060u:case 10065u:eax=0xfffffffbu;break;
        default:eax=0xffffffffu;}
        return true;}
    case 0x5347f0u:{N::Frame L(net,0x14);const std::uint32_t sock=a(0),from=a(1),port=a(2);   // recvfrom(*a0, a3, a4 bytes) with the sender's address to *a1 and port to the word *a2 (the received total 85DEE8 += bytes + 0x1C): the bytes; a closed socket -10; WSA errors -8 / -9 / -2 / -6, the network ones -5 (the address still stored), else -1 (cdecl)
        if(net.u32(sock)==0xffffffffu){eax=0xfffffff6u;return true;}
        net.p32(L(0x10),0x10u);   // the address size (the original reuses its a0 slot)
        const std::uint32_t r=net.ws(2u,{net.u32(sock),a(3),a(4),0,L(0),L(0x10)});
        const auto store=[&]{net.p16(port,net.ws(3u,{net.u32(L(2))}));net.p32(from,net.u32(L(4)));};
        if(std::int32_t(r)>=0){
            store();
            const std::uint64_t t=(std::uint64_t(net.u32(0x85deecu))<<32|net.u32(0x85dee8u))+std::uint64_t(std::int64_t(std::int32_t(r+0x1cu)));
            net.p32(0x85dee8u,std::uint32_t(t));net.p32(0x85deecu,std::uint32_t(t>>32));eax=r;return true;}
        switch(net.ws(18u,{})){
        case 10004u:eax=0xfffffff8u;break;
        case 10022u:eax=0xfffffff7u;break;
        case 10035u:eax=0xfffffffeu;break;
        case 10040u:eax=0xfffffffau;break;
        case 10050u:case 10051u:case 10053u:case 10054u:case 10060u:case 10065u:store();eax=0xfffffffbu;break;
        default:eax=0xffffffffu;}
        return true;}
    case 0x566ab0u:case 0x566bc0u:{const std::uint32_t sock=a(0);   // stream send (566AB0) / recv (566BC0) of a2 bytes at a1 on *a0 (flags 0): the bytes (totals 85EB98 / 85EBA0 += bytes + 0x1C); a closed socket -10; WSA errors -8 / -7 (send) / -9 (recv) / -2 / -6 / -5, 10057 (not connected) -11 when 566840 sees no exception else -5, else -1 (cdecl)
        const bool send=pc==0x566ab0u;
        if(net.u32(sock)==0xffffffffu){eax=0xfffffff6u;return true;}
        const std::uint32_t r=net.ws(send?10u:9u,{net.u32(sock),a(1),a(2),0});
        if(std::int32_t(r)>=0){
            const std::uint32_t at=send?0x85eb98u:0x85eba0u;
            const std::uint64_t t=(std::uint64_t(net.u32(at+4u))<<32|net.u32(at))+std::uint64_t(std::int64_t(std::int32_t(r+0x1cu)));
            net.p32(at,std::uint32_t(t));net.p32(at+4u,std::uint32_t(t>>32));eax=r;return true;}
        switch(net.ws(18u,{})){
        case 10004u:eax=0xfffffff8u;break;
        case 10022u:eax=send?0xfffffff9u:0xfffffff7u;break;
        case 10039u:case 10047u:case 10049u:eax=send?0xfffffff9u:0xffffffffu;break;
        case 10035u:eax=0xfffffffeu;break;
        case 10040u:eax=0xfffffffau;break;
        case 10061u:eax=send?0xfffffffbu:0xffffffffu;break;
        case 10050u:case 10051u:case 10053u:case 10054u:case 10060u:case 10065u:eax=0xfffffffbu;break;
        case 10057u:eax=(net.call(0x566840u,{net.u32(sock)})&0xffu)?0xfffffff5u:0xfffffffbu;break;
        default:eax=0xffffffffu;}
        return true;}
    // ==== the game's online / LAN lobby code (430000..439FFF, 490000..494FFF, the static constructors 594ED0..5954B0) ====
    case 0x594ed0u:net.static_594ed0();eax=0;return true;
    case 0x594ef0u:net.static_594ef0();eax=0;return true;
    case 0x594f10u:net.static_594f10();eax=0;return true;
    case 0x594f30u:net.static_594f30();eax=0;return true;
    case 0x594f50u:net.static_594f50();eax=0;return true;
    case 0x594f70u:net.static_594f70();eax=0;return true;
    case 0x594f90u:net.static_594f90();eax=0;return true;
    case 0x594fb0u:net.static_594fb0();eax=0;return true;
    case 0x594fd0u:net.static_594fd0();eax=0;return true;
    case 0x595000u:net.static_595000();eax=0;return true;
    case 0x595020u:net.static_595020();eax=0;return true;
    case 0x595040u:net.static_595040();eax=0;return true;
    case 0x595060u:net.static_595060();eax=0;return true;
    case 0x595080u:net.static_595080();eax=0;return true;
    case 0x5950a0u:net.static_5950a0();eax=0;return true;
    case 0x5950c0u:net.static_5950c0();eax=0;return true;
    case 0x595140u:net.static_595140();eax=0x7d6958u+9u*0x870u;return true;   // EAX: the last constructor's this (433270 returns it)
    case 0x595170u:net.static_595170();eax=0x7dcbe0u;return true;   // EAX: 454550's this
    case 0x5951b0u:net.static_5951b0();eax=0x7dbdc8u+24u*0x90u;return true;   // EAX: the last 524120's this
    case 0x595230u:net.static_595230();eax=0;return true;
    case 0x595290u:net.static_595290();eax=0;return true;
    case 0x595490u:net.static_595490();eax=0x85b358u+249u*0x2cu;return true;   // EAX: the last 522240's this
    case 0x5954b0u:net.static_5954b0();eax=0;return true;
    case 0x437320u:net.query_ctor_437320(a(0));eax=a(0);return true;   // the query a0 constructed (stdcall)
    case 0x494220u:net.service_ctor_494220(ecx);eax=ecx;return true;
    case 0x490000u:net.ctor_490000(ecx);eax=ecx;return true;
    case 0x491e50u:return true;   // ret 4: EAX left as it was
    case 0x403a50u:eax=0;return true;   // xor eax, eax; ret 4
    case 0x4303e0u:eax=net.call_list(0x48d620u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // jmp 48D620
    case 0x438d10u:eax=net.call_list(0x4380d0u,std::vector<std::uint32_t>(args,args+n),ecx-0x14u);return true;   // this - 0x14, jmp 4380D0
    case 0x431cd0u:net.p32(ecx,0x627c78u);eax=net.call_list(0x527770u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // vtable 627C78, then the base destructor 527770
    case 0x432490u:net.p32(ecx,0x627d20u);eax=net.call_list(0x527b80u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // vtable 627D20, 527B80
    case 0x437230u:net.p32(ecx,0x627ef4u);eax=net.call_list(0x5272c0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // vtable 627EF4, 5272C0
    case 0x437ff0u:net.p32(ecx,0x628000u);eax=net.call_list(0x525140u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // vtable 628000, 525140
    case 0x434f60u:eax=net.i32(ecx+0x1cu)<0?1u:0u;return true;   // [+1C] < 0
    case 0x4920c0u:eax=net.u32(0x988f44u)==2u?1u:0u;return true;   // the lobby state [988F44] is 2
    case 0x494260u:net.p32(ecx+0x14u,0);net.p32(ecx+0x24u,0);eax=net.call_list(0x48f900u,std::vector<std::uint32_t>(args,args+n),ecx);return true;   // +14 / +24 = 0, its event cleared (48F900)
    case 0x4323d0u:net.call(0x527b20u,{},ecx);net.p32(ecx,0x627d20u);eax=ecx;return true;   // constructor: 527B20, vtable 627D20
    case 0x430780u:{N::Frame L(net,4);   // one byte read by 491860(&byte, 1) on this: AL = it
        eax=net.call(0x491860u,{L(0),1u},ecx);eax=(eax&0xffffff00u)|net.u8(L(0));return true;}
    case 0x438dc0u:net.call(0x48f900u,{},ecx);net.p32(ecx+0x4cu,0);net.p8(ecx+0x54u,0);net.p32(ecx+0x50u,0);eax=0;return true;   // its event cleared, +4C / +50 / +54 = 0
    case 0x431bf0u:{N::Frame L(net,0x18);   // vsprintf(735740, a0, the following arguments) (cdecl): the arguments copied as a va_list
        for(std::size_t k=1;k<n&&k<6u;++k)net.p32(L(std::uint32_t(k-1u)*4u),args[k]);
        eax=net.call(0x5815a2u,{0x735740u,a(0),L(0)});return true;}
    case 0x493db0u:eax=(a(0)&0xffffff00u)|(std::int32_t(a(0))>=0x21&&std::int32_t(a(0))<0x75?1u:0u);return true;   // 0x21 <= a0 < 0x75 (stdcall)
    case 0x434dc0u:{   // AL = every one of the twenty lobby entries 988F81 (0x30 apart) has its byte set; EAX keeps the pointer's other bits
        std::uint32_t p=0x988f81u;
        for(;p<0x989341u;p+=0x30u)if(!net.u8(p)){eax=p&0xffffff00u;return true;}
        eax=(p&0xffffff00u)|1u;return true;}
    case 0x435ec0u:   // with +4 set: 988F00 when [988F00] is set, else 0; without: jmp 453CD0
        if(net.u8(ecx+4u)){eax=net.u32(0x988f00u)?0x988f00u:0u;return true;}
        eax=net.call_list(0x453cd0u,std::vector<std::uint32_t>(args,args+n),ecx);return true;
    case 0x438cf0u:if(const std::uint32_t o=net.u32(0x85deb0u)){eax=net.vcall(o,0,{1u});net.p32(0x85deb0u,0);}else eax=0;return true;   // the object [85DEB0] deleted (slot 0)
    case 0x431cb0u:case 0x437240u:case 0x437fb0u:case 0x437fd0u:case 0x438000u:case 0x4380f0u:case 0x4380d0u:case 0x437300u:case 0x438da0u:case 0x493690u:case 0x494240u:{   // deleting destructors: the destructor, then bdFree (523200) / free (5801A7) when a0 & 1
        const std::uint32_t o=ecx;
        switch(pc){
        case 0x431cb0u:net.call(0x431cd0u,{},o);break;
        case 0x437240u:net.call(0x437230u,{},o);break;
        case 0x437fb0u:net.call(0x437f80u,{},o);break;
        case 0x437fd0u:net.call(0x525140u,{},o);break;
        case 0x438000u:net.call(0x437ff0u,{},o);break;
        case 0x4380f0u:net.call(0x5230c0u,{},o);break;
        case 0x4380d0u:net.call(0x438020u,{o});break;
        case 0x437300u:net.call(0x437280u,{o});break;
        case 0x438da0u:net.call(0x438d20u,{o});break;
        case 0x493690u:net.call(0x4930d0u,{},o);break;
        default:net.call(0x48fff0u,{},o);break;}
        const bool crt=pc==0x438da0u||pc==0x493690u||pc==0x494240u;
        if(a(0)&1u)net.call(crt?0x5801a7u:0x523200u,{o});
        eax=o;return true;}
    case 0x430570u:case 0x430590u:case 0x430610u:case 0x435fd0u:{const std::uint32_t o=ecx;   // deleting destructors of the session / event bases: the vtable restored (627C08 / 627C30), freed (5801A7) when a0 & 1
        if(pc==0x430570u||pc==0x430610u)net.dtor_435b60(o);else net.dtor_437e50(o);
        if(a(0)&1u)net.call(0x5801a7u,{o});
        eax=o;return true;}
    case 0x437e70u:net.call(0x48f900u,{},ecx);net.p32(ecx+0x18u,0);eax=0;return true;   // its event cleared, +18 = 0
    case 0x437f80u:{const std::uint32_t o=ecx;   // destructor: vtable 627FFC, the +4 buffer freed (bdFree), +4 / +8 / +C = 0
        net.p32(o,0x627ffcu);net.call(0x523200u,{net.u32(o+4u)});net.p32(o+4u,0);net.p32(o+0xcu,0);net.p32(o+8u,0);eax=0;return true;}
    case 0x493170u:{const std::uint32_t o=ecx;   // 48E440 on +34, 465250 on +4AC, then the +101C object's slot 0x10 (tail call)
        net.call(0x48e440u,{},o+0x34u);net.call(0x465250u,{},o+0x4acu);
        eax=net.call_list(net.u32(net.u32(o+0x101cu)+0x10u),std::vector<std::uint32_t>(args,args+n),o+0x101cu);return true;}
    case 0x4931a0u:{const std::uint32_t o=ecx;   // 48E440 on +34, 465250 on +4AC, the frontend owner's 441130, 4C50E0(7); +22CD = 1
        net.call(0x48e440u,{},o+0x34u);net.call(0x465250u,{},o+0x4acu);
        net.call(0x441130u,{},net.call(0x4035f0u));net.call(0x4c50e0u,{7u});
        net.p8(o+0x22cdu,1u);eax=0;return true;}
    case 0x432ab0u:case 0x432d20u:{const std::uint32_t o=ecx;   // the +14 reference released (432D20: also [659930], +18, +20 = 0), then its event cleared (48F900)
        net.release_slot(o+0x14u);
        if(pc==0x432d20u){net.p32(0x659930u,0);net.p32(o+0x18u,0);net.p32(o+0x20u,0);}
        eax=net.call_list(0x48f900u,std::vector<std::uint32_t>(args,args+n),o);return true;}
    case 0x438110u:{const std::uint32_t o=ecx;   // its event cleared; +5C / +60 / +1C = 0, the +30 reference released, +64 = 0, +68 / +69 = 0
        eax=net.call(0x48f900u,{},o);   // EAX: 48F900's, or 525F80's when +30 is released
        net.p32(o+0x5cu,0);net.p32(o+0x60u,0);net.p32(o+0x1cu,0);
        if(const std::uint32_t t=net.u32(o+0x30u)){eax=net.release_525f80(t);net.p32(o+0x30u,0);}
        net.p32(o+0x64u,0);net.p8(o+0x68u,0);net.p8(o+0x69u,0);return true;}
    case 0x438510u:{const std::uint32_t o=ecx;   // a tick counter (+5C): past 60 ticks, reset; and unless [98A654], when the session 659930 is in state 2 (56EE70), the event set (48F8E0 on +4)
        const std::uint32_t t=net.u32(o+0x5cu)+1u;net.p32(o+0x5cu,t);eax=t;
        if(std::int32_t(t)>0x3c){
            if(!net.u8(0x98a654u)&&net.call(0x56ee70u,{},0x659930u)==2u)net.call(0x48f8e0u,{},o+4u);
            net.p32(o+0x5cu,0);}
        return true;}
    // ---- lot 12 (2): lobby objects ----
    case 0x430ac0u:{const std::uint32_t o=ecx;   // the packet stream: +4 = its buffer +14, 0x518 bytes, +8 / +10 = 0, vtable 627C48
        net.p32(o+4u,o+0x14u);net.p32(o+0xcu,0x518u);net.p32(o+0x10u,0);net.p32(o+8u,0);net.p32(o,0x627c48u);eax=o;return true;}
    case 0x437a00u:{const std::uint32_t arr=a(0),cnt=a(1);   // the a1 counted references of a0 released (deleted at 0), the slots cleared (stdcall)
        for(std::uint32_t i=0;i<cnt;++i){
            const std::uint32_t p=net.u32(arr+i*4u);
            if(!p)continue;
            net.p32(p+4u,net.u32(p+4u)-1u);
            if(net.u32(p+4u))continue;
            if(const std::uint32_t q=net.u32(arr+i*4u))net.vcall(q,0,{1u});
            net.p32(arr+i*4u,0);}
        eax=cnt;return true;}
    case 0x490f10u:{const std::uint32_t o=ecx;   // the lobby options: flags 0 / 1, +3 = 4, +D = +3 + 2 (stdcall 1)
        for(const std::uint32_t at:{0u,1u,8u,4u})net.p8(o+at,0);
        net.p8(o+5u,1u);net.p8(o+0xcu,1u);net.p8(o+2u,0);net.p8(o+9u,0);net.p8(o+0xau,1u);net.p8(o+3u,4u);
        net.p8(o+0xdu,net.u8(o+3u)+2u);
        for(const std::uint32_t at:{6u,7u,0xbu,0xeu})net.p8(o+at,0);
        eax=o;return true;}
    case 0x431c70u:{const std::uint32_t o=ecx;   // constructor: base 5276B0, +24 and +4C..+7C = 0, vtable 627C78
        net.call(0x5276b0u,{},o);
        net.p32(o+0x24u,0);for(std::uint32_t at=0x4cu;at<=0x7cu;at+=4u)net.p32(o+at,0);
        net.p32(o,0x627c78u);eax=o;return true;}
    case 0x435e80u:{const std::uint32_t o=ecx;   // session start (a0 set): [7D68BF] = 1, +4 = 1, [7D68BD] = 0, then slot 0x14 when live (+5) else 435E20(this); clear: [7D68BF] = 0, 453D20(0)
        if(a(0)&0xffu){
            net.p8(0x7d68bfu,1u);net.p8(o+4u,1u);net.p8(0x7d68bdu,0);
            if(net.u8(o+5u)){eax=net.vcall(o,0x14u);return true;}
            eax=net.call(0x435e20u,{o},o);return true;}
        net.p8(0x7d68bfu,0);
        eax=net.call(0x453d20u,{0},o);return true;}
    case 0x435ee0u:net.p32(0x7d68acu,ecx);eax=net.call_list(0x431850u,std::vector<std::uint32_t>(args,args+n),0x988ed4u);return true;   // [7D68AC] = this, jmp 988ED4's 431850
    case 0x435f20u:{   // host a0 (live a1): [98A644] / [98A648], [7D68AC] = this, [98A700] = 0; the session 98A628 started (slot 0xC, 491E50(0)) or joined (491E60) (thiscall, ret 8)
        net.p32(0x98a644u,a(0));net.p32(0x7d68acu,ecx);net.p8(0x98a648u,a(1));net.p8(0x98a700u,0);
        if(a(1)&0xffu){const std::uint32_t e=net.vcall(0x98a628u,0xcu);eax=net.call_list(0x491e50u,{0},0x98a628u,e);}   // 491E50 (ret 4) keeps the slot's EAX
        else eax=net.call(0x491e60u,{},0x98a628u);
        return true;}
    case 0x493fc0u:{const std::uint32_t o=ecx;   // the record upload: when +13D44 > +14, the request 98A708's 436FC0 with the record fields +1DB24..+1DB3C, +13D44 and a0 (thiscall, ret 4)
        eax=net.u32(o+0x13d44u);
        if(std::int32_t(eax)<=std::int32_t(net.u32(o+0x14u)))return true;
        eax=net.call_list(0x436fc0u,{net.u32(o+0x1db24u),net.u32(o+0x1db28u),net.u32(o+0x1db2cu),net.u32(o+0x1db30u),net.u32(o+0x1db34u),
            net.u32(o+0x1db38u),net.u32(o+0x1db3cu),net.u32(o+0x13d44u),a(0)},0x98a708u);return true;}
    case 0x435990u:{const std::uint32_t o=a(0);   // destructor of a0: the +4 member (vtable 627C78, 527770), then 5272C0 (stdcall)
        net.p32(o+4u,0x627c78u);eax=net.call(0x527770u,{},o+4u);net.call(0x5272c0u,{},o);return true;}   // EAX: 527770's (5272C0 leaves EAX)
    case 0x431c10u:{N::Frame L(net,4);const std::uint32_t o=ecx,s=a(0);   // the bit stream: 523CD0(16), the string a0 (at most a1 characters, as bits) and its terminator byte (5236E0) (thiscall, ret 8)
        net.call(0x523cd0u,{0x10u},o);
        std::uint32_t len=0;
        if(net.u8(s))while(len<a(1)){const std::uint8_t c=net.u8(s+len+1u);++len;if(!c)break;}
        net.call(0x5236e0u,{s,len*8u},o);
        eax=net.call(0x5236e0u,{L(0),8u},o);return true;}
    case 0x435e20u:{const std::uint32_t s=a(0);   // the hosted session 98A650 left (453C40), its pointers in 7D68AC / 7D68B0 cleared, a0's +AC object destroyed (435CF0) and freed (stdcall)
        net.call(0x453c40u,{},0x98a650u);
        if(net.u32(0x7d68acu)==0x98a650u)net.p32(0x7d68acu,0);
        if(net.u32(0x7d68b0u)==0x98a650u)net.p32(0x7d68b0u,0);
        eax=net.u32(s+0xacu);
        if(const std::uint32_t p=eax){net.call(0x435cf0u,{},p);eax=net.call(0x5801a7u,{p});}
        return true;}
    case 0x437e90u:{const std::uint32_t o=ecx;   // the matchmaking object done: when idle (+4 = 1, +14 clear) the manager's [98A6FC] +8C session ended (526C20) and cleared, +18 = 0, +14 = 1, [7D68BE] = 1, the event set
        if(net.u32(o+4u)!=1u||net.u8(o+0x14u)){eax=net.u32(o+4u);return true;}
        net.call(0x526c20u,{},net.u32(net.u32(0x98a6fcu)+0x8cu));
        net.p32(net.u32(0x98a6fcu)+0x8cu,0);
        net.p32(o+0x18u,0);net.p8(o+0x14u,1u);net.p8(0x7d68beu,1u);
        eax=net.call(0x48f8e0u,{},o+4u);return true;}
    case 0x493bb0u:{const std::uint32_t o=ecx;   // the network menu draw: unless +22CD, 48DDA0 on +34, the +54C text colour (FFE9C627 when +22CC, else -1) and slot 0xC, 4933A0, then +101C's slot 0xC
        if(net.u8(o+0x22cdu)){eax=(eax&0xffffff00u)|net.u8(o+0x22cdu);return true;}   // mov al,[esi+22CD] over the caller's EAX
        net.call(0x48dda0u,{},o+0x34u);
        const std::uint32_t t=o+0x54cu;
        net.call(0x48ef30u,{net.u8(o+0x22ccu)?0xffe9c627u:0xffffffffu},t);
        net.vcall_eax(t,0xcu);
        const std::uint32_t e=net.call(0x4933a0u,{},o);
        // jmp [edx+0xC] (the vtable in EDX): the slot runs with 4933A0's EAX
        eax=net.call_list(net.u32(net.u32(o+0x101cu)+0xcu),{},o+0x101cu,e);return true;}
    case 0x4328e0u:{const std::uint32_t o=a(0);   // destructor of a0: the 0x10 entries of 0xE8 bytes at +10 (432490), then 527E30 (stdcall)
        net.call(0x58165du,{o+0x10u,0xe8u,0x10u,0x432490u});eax=net.call(0x527e30u,{},o);return true;}
    case 0x433210u:{const std::uint32_t o=a(0);   // destructor of a0: the 0x32 entries of 0x80 bytes at +8 (431CD0), then 5272C0 (stdcall)
        net.call(0x58165du,{o+8u,0x80u,0x32u,0x431cd0u});eax=net.call(0x5272c0u,{},o);return true;}
    case 0x438d20u:{const std::uint32_t o=a(0);   // destructor of a0: the +48 counted reference released, vtable 627C30 (stdcall)
        eax=net.u32(o+0x48u);   // EAX: the reference (0), or its destructor's
        if(const std::uint32_t r=net.u32(o+0x48u)){
            net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(const std::uint32_t q=net.u32(o+0x48u))eax=net.vcall_eax(q,0,{1u});net.p32(o+0x48u,0);}}
        net.p32(o,0x627c30u);return true;}
    case 0x437d40u:{const std::uint32_t o=a(0);   // constructor of a0: base 5272B0, +4 = 0, vtable 627FB8, 0x32 entries of 0x80 bytes at +8 (431C70 / 431CD0) (stdcall)
        net.call(0x5272b0u,{},o);net.p32(o+4u,0);net.p32(o,0x627fb8u);
        net.call(0x5816bdu,{o+8u,0x80u,0x32u,0x431c70u,0x431cd0u});
        eax=o;return true;}
    case 0x432840u:{const std::uint32_t o=a(0);   // constructor of a0: base 527E20, +8 = 0, vtable 627D38, 16 entries of 0xE8 bytes at +10 (4323D0 / 432490), their +90 flags = 0 (the caller's BL, 0) (stdcall)
        net.call(0x527e20u,{},o);net.p32(o+8u,0);net.p32(o,0x627d38u);
        net.call(0x5816bdu,{o+0x10u,0xe8u,0x10u,0x4323d0u,0x432490u});
        // 432895: each row's +90 = the caller's BL (passed here as a1): setne (493DB0(board) != 0) in its
        // three callers, a time board's rows carrying the extra 64-bit value 432640 reads
        for(std::uint32_t i=0;i<0x10u;++i)net.p8(o+0xa0u+i*0xe8u,a(1)&0xffu);
        eax=o;return true;}
    case 0x435c70u:{const std::uint32_t o=a(0);   // constructor of a0: +0 = 0, the +C member (5276B0, +24 / +4C..+7C = 0, vtable 627C78) (stdcall)
        net.p32(o,0);
        const std::uint32_t m=o+0xcu;
        net.call(0x5276b0u,{},m);
        net.p32(m+0x24u,0);for(std::uint32_t at=0x4cu;at<=0x7cu;at+=4u)net.p32(m+at,0);
        net.p32(m,0x627c78u);eax=o;return true;}
    case 0x438020u:{const std::uint32_t o=a(0);   // destructor of a0: the +2C counted reference released, 5230C0 on +14, vtable 627C30 (stdcall)
        std::uint32_t e=net.u32(o+0x2cu);   // EAX: the reference (0), or its destructor's, kept by 5230C0
        if(const std::uint32_t r=net.u32(o+0x2cu)){
            net.p32(r+4u,net.u32(r+4u)-1u);
            if(!net.u32(r+4u)){if(const std::uint32_t q=net.u32(o+0x2cu))e=net.vcall_eax(q,0,{1u});net.p32(o+0x2cu,0);}}
        eax=net.call_list(0x5230c0u,{},o?o+0x14u:0u,e);
        net.p32(o,0x627c30u);return true;}
    case 0x437280u:{const std::uint32_t o=a(0),arr=o+4u;   // destructor of a0 (vtable 627EEC): the +4 array's references released (437A00), freed, emptied, then 5272C0 (stdcall)
        net.p32(o,0x627eecu);
        net.call(0x437a00u,{net.u32(arr),net.u32(arr+8u)},arr);
        net.call(0x523200u,{net.u32(arr)});
        net.p32(arr,0);net.p32(arr+8u,0);net.p32(arr+4u,0);
        eax=net.call(0x5272c0u,{},o);return true;}
    case 0x437a40u:{const std::uint32_t o=a(0);   // constructor of a0: base 5272B0, vtable 627FB0, the +4 member (5276B0, +24 / +4C..+7C = 0, vtable 627C78), +84 = 0 (stdcall)
        net.call(0x5272b0u,{},o);net.p32(o,0x627fb0u);
        const std::uint32_t m=o+4u;
        net.call(0x5276b0u,{},m);
        net.p32(m+0x24u,0);for(std::uint32_t at=0x4cu;at<=0x7cu;at+=4u)net.p32(m+at,0);
        net.p32(m,0x627c78u);net.p8(o+0x84u,0);
        eax=o;return true;}
    case 0x438bc0u:{   // the singleton [85DEC8] (0x34 bytes, 526E50) made on first use, its cleanup 438CD0 registered in 438C60's list
        if(!net.u32(0x85dec8u)){
            const std::uint32_t p=net.call(0x5231d0u,{0x34u});
            net.p32(0x85dec8u,p?net.call(0x526e50u,{},p):0u);
            const std::uint32_t reg=net.call(0x438c60u,{});
            if(!net.u8(reg+0x10u)){
                const std::uint32_t arr=reg+4u;
                if(net.u32(arr+8u)==net.u32(arr+4u))net.call(0x567c10u,{1u},arr);
                net.p32(net.u32(arr)+net.u32(arr+8u)*4u,0x438cd0u);
                net.p32(arr+8u,net.u32(arr+8u)+1u);}}
        eax=net.u32(0x85dec8u);return true;}
    case 0x4930d0u:{const std::uint32_t o=ecx;   // destructor of the network menu (vtable 5C1C48): 48C520 on +101C, the 10 entries of 0x8C bytes at +AA0, 48E630 on +54C, 465250 on +4AC, 48E490 on +34, then 48F4D0
        net.p32(o,0x5c1c48u);
        net.call(0x48c520u,{},o+0x101cu);
        net.call(0x58165du,{o+0xaa0u,0x8cu,0xau,0x49a650u});
        net.call(0x48e630u,{},o+0x54cu);
        net.call(0x465250u,{},o+0x4acu);
        net.call(0x48e490u,{},o+0x34u);
        eax=net.call(0x48f4d0u,{},o);return true;}
    case 0x493020u:{const std::uint32_t o=ecx;   // constructor of the network menu (vtable 5C1C48): base 48F480, +34 48E310, +4AC 465160, +54C 48E590, 10 entries of 0x8C at +AA0 (570AC0 / 49A650), +101C 48C490; +8 = 0x1A, +22CD = 0
        net.call(0x48f480u,{},o);net.p32(o,0x5c1c48u);
        net.call(0x48e310u,{},o+0x34u);net.call(0x465160u,{},o+0x4acu);net.call(0x48e590u,{},o+0x54cu);
        net.call(0x5816bdu,{o+0xaa0u,0x8cu,0xau,0x570ac0u,0x49a650u});
        net.call(0x48c490u,{},o+0x101cu);
        net.p32(o+8u,0x1au);net.p8(o+0x22cdu,0);eax=o;return true;}
    case 0x433690u:{N::Frame T(net,0x90);   // the lobby slots 7DBDB8.. (0x90 bytes, [659930] of them) packed: the used ones (+88) moved down through a temporary (its address blocks preset by 5240C0 / 524120); [659930] = how many
        std::uint32_t cnt=0;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(net.u32(0x659930u));++i){
            const std::uint32_t e=0x7dbdb8u+i*0x90u;
            if(!net.u8(e+0x88u))continue;
            net.call(0x5240c0u,{},T(8));net.call(0x524120u,{},T(0x10));
            net.movs(T(0),e,0x90u);net.movs(0x7dbdb8u+cnt*0x90u,T(0),0x90u);
            ++cnt;}
        net.p32(0x659930u,cnt);eax=cnt;return true;}
    case 0x4375d0u:{const std::uint32_t q=a(0);   // the stats write of the save blob (465F30, +100 bytes): a 0xB8-byte record (52C1B0(0)) given a buffer of that size ([753D2C] allocator, 52C290), the blob copied in (+B0), written by the stats manager (+20 = 52BD00(0, 627FA8, record, 0, 0); 0 -> 437580), the record deleted (stdcall)
        const std::uint32_t s=net.call(0x465f30u,{});
        const std::uint32_t m=net.call(0x5231d0u,{0xb8u});
        const std::uint32_t rec=m?net.call(0x52c1b0u,{0},m):0u;
        const std::uint32_t size=net.u32(s+0x100u);
        net.call(0x52c290u,{net.call(net.u32(0x753d2cu),{size}),size},rec);
        net.movs(net.u32(rec+0xb0u),s,net.u32(s+0x100u));
        const std::uint32_t r=net.call(0x52bd00u,{0,0x627fa8u,rec,0,0},net.u32(net.u32(0x98a6fcu)+0x9cu));
        net.p32(q+0x20u,r);
        if(!r)net.query_failed_437580(q);
        eax=net.vcall(rec,0,{1u});return true;}
    case 0x435b90u:{const std::uint32_t o=ecx;   // the session's +AC info object replaced: the old one destroyed (435CF0) and freed, a new 0xA8-byte one (435C70) with its fields zeroed
        if(const std::uint32_t old=net.u32(o+0xacu)){net.call(0x435cf0u,{},old);net.call(0x5801a7u,{old});}
        const std::uint32_t p=net.call(0x5802cfu,{0xa8u});
        net.p32(o+0xacu,p?net.call(0x435c70u,{p}):0u);
        for(const std::uint32_t at:{4u,8u,0x8cu,0x94u,0x98u,0xa0u,0xa4u,0x9cu,0x90u})net.p32(net.u32(o+0xacu)+at,0);
        eax=0;return true;}
    case 0x4359f0u:{const std::uint32_t o=ecx;   // join: no slot (+1C < 0) -> the manager's +4 = 526670 on its session, +24 = its 526120(989328), the event 1 (or 7 / 0xF when refused), state 1; a slot -> its address / port / id copied to 7DCBC8.. / 7D689C, port 0xA1EF, the event 1, state 2
        const std::int32_t v=std::int32_t(net.u32(o+0x1cu));
        if(v<0){
            net.p32(net.u32(0x98a6fcu)+4u,net.call(0x526670u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
            const std::uint32_t r=net.call(0x526120u,{0x989328u},net.u32(net.u32(0x98a6fcu)+4u));
            net.p32(o+0x24u,r);
            net.call(0x48f8e0u,{},o+4u);
            if(!r){net.p32(o+4u,7u);net.p32(o+8u,0xfu);}else net.p32(o+4u,1u);
            net.p32(o+0x14u,1u);eax=r;return true;}   // EAX: 526120's (48F8E0 keeps it)
        const std::uint32_t e=std::uint32_t(v)*0x90u;
        net.p32(0x7dcbc8u,net.u32(e+0x7dbdc0u));net.p32(0x7dcbccu,net.u32(e+0x7dbdc4u));
        for(std::uint32_t i=0;i<0x10u;i+=4u)net.p32(0x7dcbd0u+i,net.u32(e+0x7dbdc8u+i));
        net.p32(0x7d689cu,net.u32(e+0x7dbdd8u));net.p32(0x7d6898u,0xa1efu);
        net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,1u);net.p32(o+0x14u,2u);
        eax=e;return true;}   // EAX: the slot offset (lea / shl), 48F8E0 keeps it
    case 0x4935a0u:{const std::uint32_t o=ecx;   // the region list +A3C filled by the +A28 choice (446120 with tables 65E898 / 65E940 / 65E968, else 65E880)
        static const std::uint32_t t[4][2]={{0x65e898u,0x15u},{0x65e940u,5u},{0x65e968u,4u},{0x65e880u,3u}};
        const std::uint32_t k=net.call(0x4461c0u,{},o+0xa28u)-1u;
        const auto& e=k>=1u&&k<=3u?t[k-1u]:t[3];
        eax=net.call(0x446120u,{e[0],e[1],0,0xau},o+0xa3cu);return true;}
    case 0x493640u:{const std::uint32_t o=ecx;   // the mode list +A64: table 65E9D0 (3) for choice 3 of +A50, else 65E9A0 (6) (hidden in 4935A0's row)
        const bool three=net.call(0x4461c0u,{},o+0xa50u)==3u;
        eax=net.call(0x446120u,{three?0x65e9d0u:0x65e9a0u,three?3u:6u,0,0xau},o+0xa64u);return true;}
    case 0x430f00u:{N::Frame L(net,0x24);const std::uint32_t buf=L(0),src=L(0x20);   // the player name a0 (decoded by 48FF50, at most 15 characters) compared with / stored as the host (a1: 95AE8C, flags 95ADA8 / 95ADAC / 95ADB0) or join name (95AD5C, 95AD98 / 95AD9C / 95ADA0); a2 forces the changed flag: EAX = it (cdecl)
        net.p32(src,a(0));
        std::uint32_t i=0;
        for(std::uint32_t c=net.call(0x48ff50u,{src});c&&std::int32_t(i)<0xf;c=net.call(0x48ff50u,{src}))net.p16(buf+(i++)*2u,c);
        net.p16(buf+i*2u,0);
        const bool host=a(1)&0xffu,force=a(2)&0xffu;
        const std::uint32_t name=host?0x95ae8cu:0x95ad5cu,changed=host?0x95adacu:0x95ad9cu;
        net.p32(host?0x95ada8u:0x95ad98u,host?2u:1u);
        if(force)net.p8(changed,1u);
        else net.p8(changed,net.call(0x5813f3u,{buf,name})?1u:0u);
        net.p32(host?0x95adb0u:0x95ada0u,name);
        net.call(0x581425u,{name,buf});
        eax=net.u8(changed);return true;}
    case 0x432ad0u:{const std::uint32_t o=ecx;   // the profile request tick (event +4 = 1): with the session up (526D10 = 2) the profile read started (432BF0 own / 432C80 slot +18), a finished task (+14) handed to the manager's +4 (526340(task, 0): the event set; refused: its error 48F4E0 formatted (58171F with 627D4C), the event failed 2 / 0xC), the task released; 1200 ticks (+1C += 43FA00) also fail it
        if(net.u32(o+4u)!=1u){eax=net.u32(o+0x14u)?net.u32(o+4u):0u;return true;}   // EAX: the +14 / +4 it tested
        if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))==2u){
            if(!net.u32(o+0x14u)){if(std::int32_t(net.u32(o+0x18u))<0)net.own_profile_432bf0(o);else net.slot_profile_432c80(o);}
            const std::uint32_t t=net.u32(o+0x14u);
            if(t&&net.call(0x48c360u,{},t)==2u){
                if(net.call(0x526340u,{net.u32(o+0x14u),0},net.u32(net.u32(0x98a6fcu)+4u))&0xffu)net.call(0x48f8e0u,{},o+4u);
                else{N::Frame L(net,4);
                    const std::uint32_t e=net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                    net.call(0x58171fu,{L(0),4u,0x627d4cu,e});
                    net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0xcu);}
                net.release_slot(o+0x14u);
                net.p32(o+0x1cu,0);}}
        const std::uint32_t t2=net.u32(o+0x1cu)+net.call(0x43fa00u,{});
        net.p32(o+0x1cu,t2);
        eax=t2;   // EAX: the new +1C, or the timeout's release (48F8E0 keeps it)
        if(std::int32_t(t2)>0x4b0){
            net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0xcu);
            if(const std::uint32_t h=net.u32(o+0x14u)){eax=net.release_525f80(h);net.p32(o+0x14u,0);}
            net.p32(o+0x1cu,0);}
        return true;}
    case 0x436fc0u:{const std::uint32_t o=ecx;   // a leaderboard request: the +18 reference released, +364 = board a0, +370..+388 = a1..a7, +394 = a8; an online board (493DB0): without a record manager entry ([65F0D4]) the query 98AAA0 reset and done, else the record manager reset, +396 = 1 and 437110(2, board, [98AB20], [98AB24], 0, 1); other boards state 7 and the event set unless quiet (thiscall, 9 args)
        net.release_slot(o+0x18u);
        for(std::uint32_t i=1;i<8u;++i)net.p32(o+0x36cu+i*4u,a(i));
        net.p32(o+0x364u,a(0));net.p8(o+0x394u,a(8));
        const std::uint32_t online=net.call(0x493db0u,{a(0)},0x65f0c0u);   // EAX from here: 493DB0's, a release's, or 437110's (48F8E0 keeps it)
        eax=online;
        if(online&0xffu){
            if(!net.u32(0x65f0d4u)){
                net.p32(0x98aad4u,0);
                if(const std::uint32_t h=net.u32(0x98aac0u)){eax=net.release_525f80(h);net.p32(0x98aac0u,0);}
                net.p32(0x98aad8u,0);
                net.call(0x48f8e0u,{},0x98aaa4u);net.p32(0x98aaa4u,1u);return true;}
            net.call(0x4940d0u,{},0x65f0c0u);
            net.p8(o+0x396u,1u);
            eax=net.call(0x437110u,{2u,net.u32(o+0x364u),net.u32(0x98ab20u),net.u32(0x98ab24u),0,1u},o);return true;}
        net.p32(o+0x14u,7u);net.p32(o+0x38cu,0);
        if(!net.u8(o+0x394u)){net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,1u);}
        return true;}
    case 0x4373e0u:{const std::uint32_t o=ecx;   // the stats query tick (event +4 = 1): with the session up the stats manager +9C made once (5268E0); step +34 0 -> the save blob written (a 0x10-byte holder 627EF4 in +2C, 4375D0), its id back into +18 / +1C and the request 98A708 done (4370E0); 1 -> the blob read (holder 437260 in +30, 4376A0, 4376C0); 2 -> the slot 0 read (4377C0) then done (437880, warning 627F8C); 1200 ticks fail it (437580)
        if(net.u32(o+4u)!=1u){eax=net.u32(o+4u);return true;}   // EAX: the event state it tested
        if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))==2u){
            if(!net.u32(net.u32(0x98a6fcu)+0x9cu))net.p32(net.u32(0x98a6fcu)+0x9cu,net.call(0x5268e0u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
            if(!net.u32(o+0x34u)){
                if(!net.u32(o+0x2cu)){
                    const std::uint32_t p=net.call(0x5231d0u,{0x10u});
                    if(p){net.call(0x5272b0u,{},p);net.p32(p,0x627ef4u);}
                    net.p32(o+0x2cu,p);}
                if(!net.u32(o+0x20u))net.call(0x4375d0u,{o});
                if(net.stats_task_done_4377f0(o,o+0x20u,net.u32(o+0x2cu))&0xffu){
                    const std::uint32_t h=net.u32(o+0x2cu);
                    net.p32(o+0x18u,net.u32(h+8u));net.p32(o+0x1cu,net.u32(h+0xcu));
                    net.request_done_4370e0(0x98a708u);}}
            if(net.u32(o+0x34u)==1u){
                if(!net.u32(o+0x30u)){
                    const std::uint32_t p=net.call(0x5231d0u,{0x10u});
                    if(p)net.ctor_437260(p);
                    net.p32(o+0x30u,p);}
                if(!net.u32(o+0x24u))net.stats_read_4376a0(o);
                net.stats_blob_4376c0(o);}
            if(net.u32(o+0x34u)==2u){
                if(!net.u32(o+0x28u))net.stats_write_4377c0(o);
                if(net.stats_task_done_4377f0(o,o+0x28u,0)&0xffu){net.call(0x431bf0u,{0x627f8cu});net.query_done_437880(o);}}}
        if(std::int32_t(net.u32(o+0x38u))>0x4b0)net.query_failed_437580(o);
        net.p32(o+0x38u,net.u32(o+0x38u)+1u);
        eax=net.last;return true;}   // EAX: the last callee's
    case 0x431e80u:{N::Frame L(net,4);const std::uint32_t o=ecx,s=a(0);   // the session description written to the bit stream a0: the base part (527550), then +24, the names +28 / +39 (431C10, 16 characters) and the 13 values +4C..+7C, each word as 523CD0(7) + 32 bits (5236E0) (thiscall, ret 4)
        net.call(0x527550u,{s},o);
        const auto word=[&](std::uint32_t v){net.call(0x523cd0u,{7u},s);net.p32(L(0),v);return net.call(0x5236e0u,{L(0),0x20u},s);};
        word(net.u32(o+0x24u));
        net.call(0x431c10u,{o+0x28u,0x10u},s);
        net.call(0x431c10u,{o+0x39u,0x10u},s);
        for(std::uint32_t at=0x4cu;at<0x7cu;at+=4u)word(net.u32(o+at));
        eax=word(net.u32(o+0x7cu));return true;}
    case 0x433760u:{N::Frame L(net,0x40);const std::uint32_t o=a(0),q=L(0);   // the game search started: a search filter (527D40(1, 0x19), vtable 627FC0) with the minimums 77FFF0..77FFFC and the values 780000..780020 (a negative setting = 0x7FFFFFFF, any), the manager's +4 = 526670 on its session, +14 = its 526320(filter); the event set (1 when found); the filter destroyed (527DD0) (stdcall)
        const auto any=[&](std::uint32_t at){const std::uint32_t v=net.u32(at);return std::int32_t(v)<0?0x7fffffffu:v;};
        net.call(0x527d40u,{1u,0x19u},q);
        net.p32(q,0x627fc0u);
        for(std::uint32_t i=0;i<0x10u;i+=4u)net.p32(q+0xcu+i,any(0x77fff0u+i));
        for(std::uint32_t i=0;i<0x24u;i+=4u)net.p32(q+0x1cu+i,any(0x780000u+i));
        net.p32(net.u32(0x98a6fcu)+4u,net.call(0x526670u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
        const std::uint32_t r=net.call(0x526320u,{q},net.u32(net.u32(0x98a6fcu)+4u));
        net.p32(o+0x14u,r);
        net.call(0x48f8e0u,{},o+4u);
        if(r)net.p32(o+4u,1u);
        eax=net.call(0x527dd0u,{},q);return true;}
    case 0x436d40u:{const std::uint32_t o=a(0);   // a finished board read task (+2C, 48C360 = 2): the rows read by the manager +98 (52B850 into a 16-row result, 432840 / 4328E0) appended to the record table (board_rows_append, the online values into the fixed slots 65F0F0 + i * 0x40); a failed read logs 48F4E0 twice and skips one rank; the task released, +14 = 9 (stdcall)
        eax=net.u32(0x735a00u);
        const std::uint32_t t=net.u32(o+0x2cu);
        if(!t){return true;}
        if((eax=net.call(0x48c360u,{},t))!=2u)return true;
        N::Frame L(net,0xe90);const std::uint32_t res=L(0);
        const std::uint32_t row_flag=(net.call(0x493db0u,{net.u32(o+0x364u)},0x65f0c0u)&0xffu)?1u:0u;   // setne bl (4365C1 / 436931 / 436DA0)
        net.call(0x432840u,{res,row_flag});
        if(net.call(0x52b850u,{net.u32(o+0x2cu),res},net.u32(net.u32(0x98a6fcu)+0x98u))&0xffu){
            net.board_rows_append(o,res,false);}
        else{
            net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+0x98u));
            net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+0x98u));
            net.p32(0x672de4u,net.u32(0x672de4u)+1u);}
        net.release_525f80(net.u32(o+0x2cu));
        net.p32(o+0x2cu,0);net.p32(o+0x14u,9u);
        eax=net.call(0x4328e0u,{res});return true;}
    case 0x431850u:{N::Frame L(net,4);const std::uint32_t o=ecx,ref=L(0);   // the session hosted: the settings mirror cleared (95AD88, 0x100 bytes; 98A700 = 0, one open slot) and re-synced (431010 forced), the description built (the own address 5300E0 by reference into 527810, the counts, 4316B0's fields), the manager's +4 = 526670 on its session, +14 = its 5262E0(0, description) (48F4E0 logged); the event 1, or 6 when refused (thiscall)
        net.p8(0x98a700u,0);net.p32(0x77ff98u,1u);net.p32(0x77ff9cu,0);
        for(std::uint32_t i=0;i<0x100u;i+=4u)net.p32(0x95ad88u+i,0);
        net.settings_sync_431010(1u);
        const std::uint32_t rest=net.settings_counts();
        net.call(0x5300e0u,{ref},net.u32(net.u32(0x98a6fcu)+8u));
        const std::uint32_t h=net.u32(ref);
        if(h)net.p32(h+4u,net.u32(h+4u)+1u);
        net.call(0x527810u,{h},net.u32(0x98a6fcu)+0xcu);
        net.call(0x5274e0u,{rest&0xffu},net.u32(0x98a6fcu)+0xcu);
        net.settings_describe();
        net.p32(net.u32(0x98a6fcu)+4u,net.call(0x526670u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
        {const std::uint32_t m=net.u32(0x98a6fcu);net.p32(o+0x14u,net.call(0x5262e0u,{0,m+0xcu},net.u32(m+4u)));}
        net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
        net.call(0x48f8e0u,{},o+4u);
        net.p32(o+4u,net.u32(o+0x14u)?1u:6u);
        eax=net.u32(ref);
        if(const std::uint32_t r=net.u32(ref)){
            net.p32(r+4u,net.u32(r+4u)-1u);eax=net.u32(r+4u);
            if(!eax)eax=net.vcall(net.u32(ref),0,{1u});}
        return true;}
    case 0x4368d0u:case 0x436560u:{const std::uint32_t o=a(0);   // a finished board query task (4368D0: the rank search +24, 436560: the page read +28; 48C360 = 2): the rows appended to the record table (52B850 into a 16-row result); +14 = 9 and the task released; then the query ended: an own-rank query (+396) to 98AAA0, 4368D0's pending rank fetch (672DF4: an empty result clears the own record, online boards compare [672E04] with it into 672DF5, others 493FC0(0)), else the event unless the table is complete (493E50); a failed read (48F4E0, logged twice, one rank skipped) other than "not found" (0x194 / -0x194, 4368D0 also 0) fails the event (2, 0x2E) (stdcall)
        const bool rank=pc==0x4368d0u;
        const std::uint32_t slot=o+(rank?0x24u:0x28u);
        eax=net.u32(0x735a00u);
        const std::uint32_t t=net.u32(slot);
        if(!t)return true;
        if((eax=net.call(0x48c360u,{},t))!=2u)return true;
        N::Frame L(net,0xe90);const std::uint32_t res=L(0);
        const std::uint32_t row_flag=(net.call(0x493db0u,{net.u32(o+0x364u)},0x65f0c0u)&0xffu)?1u:0u;   // setne bl (4365C1 / 436931 / 436DA0)
        net.call(0x432840u,{res,row_flag});
        const auto pending_rank=[&](bool found_none){   // 672DF4 set: the own rank fetched
            net.p8(0x672df4u,0);net.call(0x48f8e0u,{},o+4u);
            if(found_none)net.p32(0x65f0d4u,0);
            if(net.call(0x493db0u,{net.u32(o+0x364u)},0x65f0c0u)&0xffu)return false;
            net.call(0x493fc0u,{0},0x65f0c0u);return true;};
        if(net.call(0x52b850u,{net.u32(slot),res},net.u32(net.u32(0x98a6fcu)+0x98u))&0xffu){
            const std::uint32_t n=net.board_rows_append(o,res,true);
            net.release_525f80(net.u32(slot));
            net.p32(slot,0);net.p32(o+0x14u,9u);
            if(rank&&!net.u8(o+0x396u)&&net.u8(0x672df4u)){
                if(!pending_rank(n==0))net.p8(0x672df5u,std::int32_t(net.u32(0x672e04u))>std::int32_t(net.u32(0x65f0d4u))?1u:0u);}
            else net.board_query_end(o);}
        else{
            const std::uint32_t e=net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+0x98u));
            net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+0x98u));
            net.p32(0x672de4u,net.u32(0x672de4u)+1u);
            net.release_525f80(net.u32(slot));
            net.p32(slot,0);net.p32(o+0x14u,9u);
            if(e!=0x194u&&e!=0xfffffe6cu&&!(rank&&!e)){net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0x2eu);}
            else if(net.u8(o+0x396u)){net.p8(o+0x396u,0);net.call(0x48f8e0u,{},o+4u);net.query_done_437880(0x98aaa0u);}
            else if(rank&&net.u8(0x672df4u)){if(!pending_rank(false))net.p8(0x672df5u,1u);}
            else if(!(net.call(0x493e50u,{},0x65f0c0u)&0xffu))net.call(0x48f8e0u,{},o+4u);}
        eax=net.call(0x4328e0u,{res});return true;}
    case 0x436090u:{const std::uint32_t o=ecx;   // the leaderboard request tick: unless done (+14 = 9), with the session up (526D10 = 2) the board manager +98 made once (526740), then by the state +14 each step started once (7: the row 436270, 8: the profile 436460, 2 / 4: the users 436880, 1 / 3: the page 436510, 6: the write 436C90) and the finished tasks taken (4363B0, 436490, 4368D0, 436560, 436D40); 1200 ticks (+38C) fail it (7: 436190, else 4361E0) (thiscall)
        if(net.u32(o+0x14u)==9u)return true;   // EAX: the caller's (no instruction writes it on this path)
        const std::uint32_t up=net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu));
        eax=up;   // EAX: 526D10's, or 436D40's once the session is up (the +38C count leaves it)
        if(up==2u){
            if(!net.u32(net.u32(0x98a6fcu)+0x98u))net.p32(net.u32(0x98a6fcu)+0x98u,net.call(0x526740u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
            if(net.u32(o+0x14u)==7u&&!net.u32(o+0x18u))net.board_row_436270(o);
            net.board_write_done_4363b0(o);
            if(net.u32(o+0x14u)==8u&&!net.u32(o+0x20u))net.profile_read_436460(o);
            net.board_task_done_436490(o);
            {const std::uint32_t st=net.u32(o+0x14u);if((st==2u||st==4u)&&!net.u32(o+0x24u))net.board_users_436880(o);}
            net.call(0x4368d0u,{o});
            {const std::uint32_t st=net.u32(o+0x14u);if((st==1u||st==3u)&&!net.u32(o+0x28u))net.board_read_436510(o);}
            net.call(0x436560u,{o});
            if(net.u32(o+0x14u)==6u&&!net.u32(o+0x2cu))net.board_write_436c90(o);
            eax=net.call(0x436d40u,{o});}
        if(std::int32_t(net.u32(o+0x38cu))>0x4b0){
            if(net.u32(o+0x14u)==7u)net.request_failed_436190(o);else net.request_cancel_4361e0(o);}
        net.p32(o+0x38cu,net.u32(o+0x38cu)+1u);
        return true;}
    case 0x438de0u:{const std::uint32_t o=ecx;   // the lookup service tick (event +4 = 1): no manager -> ended (439120, 0x2BC); the lookup service made once (the host 628038 resolved, a 0x5C-byte 52C370(0x119, address) in the manager's +94); when idle (52D8F0 = 0): a sent request (+54) answered other than 0x2BC ends it, else the counted handle +48 and the service released, the event set and step 1 adds the game (439270), step 2 removes it (4392B0); then the step +50 sends (1: 52D500(+14, +25, 0), 2: 52D6E0(+14, +25), 3: a new counted handle (0xA8 bytes, 628000) into +48 and 52D7C0(+14, +25, it), 4: 52D5F0(+14, +25, +36) and +36 copied to +25) and marks +54; 1200 ticks (+4C) end it (thiscall)
        if((eax=net.u32(o+4u))!=1u)return true;
        if(!net.u32(0x98a6fcu)){net.lookup_end_439120(o,0x2bcu);return true;}
        if(!net.u32(net.u32(0x98a6fcu)+0x94u)){
            N::Frame l(net,0x20);const std::uint32_t in=l(0),in2=l(4),addr=l(8),arg=l(0x10);
            net.call(0x534a20u,{},in);
            net.call(0x5349b0u,{0x628038u,in,1u});
            net.call(0x524e00u,{net.u32(in)},in2);
            net.call(0x524ec0u,{in2,0xc02u},addr);
            const std::uint32_t p=net.call(0x5231d0u,{0x5cu});
            std::uint32_t r=0;
            if(p){net.call(0x524ea0u,{addr},arg);r=net.call(0x52c370u,{0x119u,net.u32(arg),net.u32(arg+4u)},p);}
            net.p32(net.u32(0x98a6fcu)+0x94u,r);
            net.call(0x524cf0u,{},addr);net.call(0x524cf0u,{},in2);}
        if(!net.call(0x52d8f0u,{},net.u32(net.u32(0x98a6fcu)+0x94u))){
            if(net.u8(o+0x54u)){
                net.p8(o+0x54u,0);
                const std::uint32_t st=net.call(0x52c360u,{},net.u32(net.u32(0x98a6fcu)+0x94u));
                if(st!=0x2bcu){net.lookup_end_439120(o,st);return true;}
                if(const std::uint32_t h=net.u32(o+0x48u)){
                    net.p32(h+4u,net.u32(h+4u)-1u);
                    if(!net.u32(h+4u))if(const std::uint32_t q=net.u32(o+0x48u))net.vcall(q,0,{1u});
                    net.p32(o+0x48u,0);}
                if(const std::uint32_t l=net.u32(net.u32(0x98a6fcu)+0x94u)){net.vcall(l,0,{1u});net.p32(net.u32(0x98a6fcu)+0x94u,0);}
                net.call(0x48f8e0u,{},o+4u);
                const std::uint32_t step=net.u32(o+0x50u);
                if(step==1u){net.p32(o+0x50u,0);net.games_add_439270(o);}
                else if(step==2u){net.p32(o+0x50u,0);net.game_name_remove_4392b0(o);}}
            const std::uint32_t lk=net.u32(net.u32(0x98a6fcu)+0x94u);
            switch(net.u32(o+0x50u)){
            case 1:net.call(0x52d500u,{o+0x14u,o+0x25u,0},lk);net.p8(o+0x54u,1u);break;
            case 2:net.call(0x52d6e0u,{o+0x14u,o+0x25u},lk);net.p8(o+0x54u,1u);break;
            case 3:{
                const std::uint32_t p=net.call(0x5231d0u,{0xa8u});
                if(p){net.p32(p+4u,0);net.p32(p,0x628000u);net.p32(p+8u,0);net.p32(p+0xcu,0);}
                net.call(0x526a50u,{p},o+0x48u);
                const std::uint32_t h=net.u32(o+0x48u);
                if(h)net.p32(h+4u,net.u32(h+4u)+1u);
                net.call(0x52d7c0u,{o+0x14u,o+0x25u,h},net.u32(net.u32(0x98a6fcu)+0x94u));
                net.p8(o+0x54u,1u);break;}
            case 4:
                net.call(0x52d5f0u,{o+0x14u,o+0x25u,o+0x36u},lk);
                for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(o+0x36u+k);net.p8(o+0x25u+k,c);if(!c)break;}
                net.p8(o+0x54u,1u);break;
            default:break;}}
        if(std::int32_t(net.u32(o+0x4cu))>0x4b0)net.lookup_end_439120(o,0x2bcu);
        net.p32(o+0x4cu,net.u32(o+0x4cu)+1u);
        eax=0;return true;}
    case 0x4313c0u:{const std::uint32_t o=ecx;   // the hosted session tick: while published (+24, 98A657 and 98A655) the settings re-checked every 60 ticks (+1C) without a pending update (+18): a change (431010, the counts) re-describes it (4316B0); an idle unpublished one resets its counters; event 1: with the session up the creation (431850) run once, a finished creation task (+14, unless 98A655) taken by the manager's +4 (526340 into a description 527370: its addresses 527490 / 5274B0 kept, +24 = 1, 98A650's 454C60(1), the event set; refused: logged twice, the event 7 / 0xA when published else 2 / 0xB), the task released; 1200 ticks (+20) fail it (2 / 0xB); then a finished update task (+18) handed over (526340(task, 0), refused: logged twice) and released (thiscall)
        const auto published=[&]{return net.u8(o+0x24u)&&net.u8(0x98a657u)&&net.u8(0x98a655u);};
        if(published()){
            const std::uint32_t t=net.u32(o+0x1cu);
            net.p32(o+0x1cu,t+1u);
            if(std::int32_t(t)>=0x3c&&!net.u32(o+0x18u)){
                const bool same=!net.settings_sync_431010(0)
                    &&net.u32(0x95ad84u)==net.u32(0x77ff98u)
                    &&net.u32(0x95ad80u)==net.u32(0x77ff90u)-net.u32(0x77ff94u)-net.u32(0x77ff98u)
                    &&net.u32(0x95ae88u)==net.u32(0x77ff9cu)
                    &&net.u32(0x95ad7cu)==net.u32(0x77ff94u)-net.u32(0x77ff9cu);
                if(!same){net.p32(o+0x1cu,0);net.session_update_4316b0(o);}}}
        else if(!net.u32(o+0x14u)&&!net.u32(o+0x18u)&&net.u32(o+4u)!=1u){
            net.p32(o+0x20u,0);net.p32(o+0x1cu,0);eax=(net.u32(0x735a00u)&0xffffff00u)|net.u8(o+0x24u);return true;}   // EAX: the cookie it loaded, AL = the +24 byte it tested
        std::uint32_t e=0;
        if(net.u32(o+4u)==1u){
            if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))==2u){
                if(!net.u32(o+0x14u))net.call(0x431850u,{},o);
                const std::uint32_t t=net.u32(o+0x14u);
                if(t&&net.call(0x48c360u,{},t)==2u&&!net.u8(0x98a655u)){
                    N::Frame L(net,0x1c);const std::uint32_t d=L(0);
                    net.call(0x527370u,{},d);
                    if(net.call(0x526340u,{net.u32(o+0x14u),d},net.u32(net.u32(0x98a6fcu)+4u))&0xffu){
                        net.call(0x527490u,{d+4u},net.u32(0x98a6fcu)+0xcu);
                        net.call(0x5274b0u,{d+0xcu},net.u32(0x98a6fcu)+0xcu);
                        net.p8(o+0x24u,1u);
                        net.call(0x454c60u,{1u},0x98a650u);
                        net.call(0x48f8e0u,{},o+4u);}
                    else{
                        net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                        net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                        const bool pub=net.u8(0x98a655u);
                        net.call(0x48f8e0u,{},o+4u);
                        net.p32(o+4u,pub?7u:2u);net.p32(o+8u,pub?0xau:0xbu);}
                    net.release_slot(o+0x14u);
                    net.p32(o+0x20u,0);
                    net.call(0x5272c0u,{},d);}}
            const std::uint32_t n=net.u32(o+0x20u)+1u;
            net.p32(o+0x20u,n);e=n;
            if(std::int32_t(n)>0x4b0){
                net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0xbu);
                if(const std::uint32_t h=net.u32(o+0x14u)){e=net.release_525f80(h);net.p32(o+0x14u,0);}
                net.p32(o+0x20u,0);}}
        else e=net.u32(o+4u);   // EAX: the event state it tested
        const std::uint32_t before_tail=net.ncalls;
        if(published()&&net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))==2u){
            const std::uint32_t t=net.u32(o+0x18u);
            if(t&&net.call(0x48c360u,{},t)==2u){
                if(!(net.call(0x526340u,{net.u32(o+0x18u),0},net.u32(net.u32(0x98a6fcu)+4u))&0xffu)){
                    net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                    net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));}
                net.release_525f80(net.u32(o+0x18u));net.p32(o+0x18u,0);}}
        eax=net.ncalls!=before_tail?net.last:e;return true;}   // EAX: the published check's last callee's, else the counter / state
    case 0x432060u:{const std::uint32_t o=ecx,s=a(0);   // the session description read from the bit stream a0 (a counted reference, released here): the base part (5278C0), +24, the names +28 / +39 (52B9F0, 16 characters) and the 13 values +4C..+7C, each word as 523580(7) + 32 bits (523300); AL = all read (thiscall, ret 4)
        if(s)net.p32(s+4u,net.u32(s+4u)+1u);
        const auto word=[&](std::uint32_t at){return (net.call(0x523580u,{7u},s)&0xffu)&&(net.call(0x523300u,{at,0x20u},s)&0xffu);};
        bool ok=(net.call(0x5278c0u,{s},o)&0xffu)&&word(o+0x24u)
            &&(net.call(0x52b9f0u,{o+0x28u,0x10u},s)&0xffu)&&(net.call(0x52b9f0u,{o+0x39u,0x10u},s)&0xffu);
        for(std::uint32_t at=0x4cu;ok&&at<=0x7cu;at+=4u)ok=word(o+at);
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x433320u:{N::Frame L(net,0x3c);const std::uint32_t o=ecx;   // a found session (description o) added to the lobby slots 7DBDB8 ([659930]++, 0x90 bytes): its address list (5277F0 / 524380 copied by 433A40); none -> dropped; the address to use: its public one (56F230 of the 5277F0 reference) unless it matches the own public address (5300E0 on the manager's +8), then its first local one (4339A0(0)); a public address of another network is dropped unless the game type table 77C32C allows it; the slot gets the session id (535EF0), key (535CD0), address (48C360), the counts (5274D0 / 5274F0 / 527540 + 527510), the names (431CE0 / 431DB0), the ranked flag (+24) and the 13 values +4C..+7C; AL = 1 (thiscall)
        const std::uint32_t r1=L(0x1c),r2=L(0x20),r3=L(0x24),v=L(0x30),a1=L(0x28),a2=L(0x10),a3=L(0x18),a4=L(0x14);
        const std::uint32_t idx=net.u32(0x659930u),e=0x7dbdb8u+idx*0x90u;
        net.p32(0x659930u,idx+1u);
        net.p8(e+0x88u,0);
        const auto release=[&](std::uint32_t r){if(const std::uint32_t h=net.u32(r)){net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u)){net.vcall(net.u32(r),0,{1u});net.p32(r,0);}}};
        const std::uint32_t list=net.call(0x524380u,{},net.u32(net.call(0x5277f0u,{r1},o)));
        net.p32(v+4u,net.u32(list+4u));net.p32(v+8u,net.u32(list+8u));
        const std::uint32_t buf=net.call(0x5231d0u,{net.u32(list+4u)*8u});
        net.call(0x433a40u,{buf,net.u32(list),net.u32(list+8u)},v);
        net.p32(v,buf);
        release(r1);
        if(net.u32(v+8u)<1u){net.p32(0x659930u,net.u32(0x659930u)-1u);net.call(0x433a00u,{},v);eax=1u;return true;}
        net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x4339a0u,{0},v))},a1);
        net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x56f230u,{},net.u32(net.call(0x5277f0u,{r2},o))))},a2);
        release(r2);
        net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x56f230u,{},net.u32(net.call(0x5300e0u,{r3},net.u32(net.u32(0x98a6fcu)+8u)))))},a3);
        release(r3);
        const std::uint32_t own=net.call(0x48c360u,{},a3);
        if(own!=net.call(0x48c360u,{},a2)&&!net.u16(0x77c32cu+2u*(net.u32(0x659a54u)+3u*net.u32(o+0x7cu)))){
            net.p32(0x659930u,net.u32(0x659930u)-1u);}
        else{
            net.p32(e,0);net.p32(e+4u,0);
            {const std::uint32_t p=net.call(0x535ef0u,{},o);net.p32(e+8u,net.u32(p));net.p32(e+0xcu,net.u32(p+4u));}
            {const std::uint32_t q=net.call(0x535cd0u,{},o);for(std::uint32_t i=0;i<0x10u;i+=4u)net.p32(e+0x10u+i,net.u32(q+i));}
            net.call(0x524cd0u,{},a4);
            const std::uint32_t x=net.call(0x48c360u,{},a3);
            net.p32(a4,x==net.call(0x48c360u,{},a2)?net.u32(a1):net.u32(a2));
            net.p32(e+0x20u,net.call(0x48c360u,{},a4));
            net.p32(e+0x24u,net.call(0x5274d0u,{},o)&0xffu);
            net.p32(e+0x28u,net.call(0x5274f0u,{},o)&0xffu);
            {const std::uint32_t t=net.call(0x527540u,{},o)&0xffu;net.p32(e+0x2cu,t+(net.call(0x527510u,{},o)&0xffu));}
            net.name_out_431ce0(o,e+0x30u);
            net.host_out_431db0(o,e+0x41u);
            net.p8(e+0x52u,net.u32(o+0x24u)?1u:0u);
            for(std::uint32_t i=0;i<0x34u;i+=4u)net.p32(e+0x54u+i,net.u32(o+0x4cu+i));
            net.call(0x524cf0u,{},a4);}
        net.call(0x524cf0u,{},a3);net.call(0x524cf0u,{},a2);net.call(0x524cf0u,{},a1);
        net.call(0x433a00u,{},v);
        eax=1u;return true;}
    case 0x435600u:{const std::uint32_t o=ecx;   // the join tick: state 2 -> 5; other states 491CD0 (7 clears +20); state 1 with a finished join task (+24): the session description taken by the manager's +4 (526340 into 437A40's holder): unranked-allowed (holder +84) with a free slot (5274D0, plus 5274F0 for a ranked request, vcall +10) -> its id / key into 7DCBC8.., the address to use (as 433320: public, or the first local one when the public one is the own) into 7D689C, port 0xA1EF, state 2; full -> the event 7 / 5, not allowed -> 7 / 0xD; refused -> its error 48F4E0 formatted (58171F, 627D4C), 7 / 9; failures set 7D68D8 = 0x20; the task released, the holder destroyed (435990) (thiscall)
        const std::uint32_t st=net.u32(o+0x14u);
        if(st==2u){net.p32(o+0x14u,5u);eax=net.last;return true;}   // EAX: the last callee's
        if(st!=1u){eax=net.call(0x491cd0u,{},o);if(net.u32(o+0x14u)==7u)net.p8(o+0x20u,0);return true;}
        const std::uint32_t t=net.u32(o+0x24u);
        if(!t||(eax=net.call(0x48c360u,{},t))!=2u){if(!t)eax=net.last;return true;}   // EAX: the last callee's
        N::Frame L(net,0xb4);
        const std::uint32_t h=L(0x2c),d=h+4u,a4=L(4),a2=L(8),a1=L(0xc),a3=L(0x10),r=L(0x14),r3=L(0x18),r2=L(0x1c),v=L(0x20);
        const auto fail=[&](std::uint32_t code){net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,7u);net.p32(o+8u,code);net.p32(0x7d68d8u,0x20u);};
        net.call(0x437a40u,{h});
        if(net.call(0x526340u,{net.u32(o+0x24u),h},net.u32(net.u32(0x98a6fcu)+4u))&0xffu){
            if(!net.u8(h+0x84u))fail(0xdu);
            else{
                net.call(0x5274d0u,{},d);
                std::uint32_t slots=net.call(0x5274d0u,{},d)&0xffu;
                if(net.vcall(o,0x10u)&0xffu){net.call(0x5274f0u,{},d);slots+=net.call(0x5274f0u,{},d)&0xffu;}
                if(std::int32_t(slots)<1)fail(5u);
                else{
                    {const std::uint32_t p=net.call(0x535ef0u,{},d);net.p32(0x7dcbc8u,net.u32(p));net.p32(0x7dcbccu,net.u32(p+4u));}
                    {const std::uint32_t q=net.call(0x535cd0u,{},d);for(std::uint32_t i=0;i<0x10u;i+=4u)net.p32(0x7dcbd0u+i,net.u32(q+i));}
                    net.call(0x433940u,{net.call(0x524380u,{},net.u32(net.call(0x5277f0u,{r},d)))},v);
                    net.call(0x55e5d0u,{},r);
                    net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x4339a0u,{0},v))},a1);
                    net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x56f230u,{},net.u32(net.call(0x5277f0u,{r2},d))))},a2);
                    net.call(0x55e5d0u,{},r2);
                    net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x56f230u,{},net.u32(net.call(0x5300e0u,{r3},net.u32(net.u32(0x98a6fcu)+8u)))))},a3);
                    net.call(0x55e5d0u,{},r3);
                    net.call(0x524cd0u,{},a4);
                    const std::uint32_t x=net.call(0x48c360u,{},a3);
                    net.p32(a4,x==net.call(0x48c360u,{},a2)?net.u32(a1):net.u32(a2));
                    net.p32(0x7d689cu,net.call(0x48c360u,{},a4));
                    net.p32(0x7d6898u,0xa1efu);
                    net.p32(o+0x14u,2u);
                    net.call(0x524cf0u,{},a4);net.call(0x524cf0u,{},a3);net.call(0x524cf0u,{},a2);net.call(0x524cf0u,{},a1);
                    net.call(0x433a00u,{},v);}}}
        else{
            const std::uint32_t e=net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
            net.call(0x58171fu,{a1,4u,0x627d4cu,e});
            fail(9u);}
        net.release_525f80(net.u32(o+0x24u));
        net.p32(o+0x24u,0);
        eax=net.call(0x435990u,{h});return true;}
    case 0x433c40u:{N::Frame L(net,4);const std::uint32_t o=ecx,only_invite=a(0)&0xffu,r=L(0);   // the lobby's message list: the manager's message service +A4 made once (5265C0 on the session when connected, 5269B0(0)); up to 20 messages (563B20) read (529AD0, +16CF set): looking for an invitation (a0) -> AL = 1 at the first of kind 0x1D; else kinds 1..5 handled (lobby_message_entry), 0x1D -> AL = 1; then the search restarted (4346A0), AL = 0 (thiscall, ret 4)
        const auto svc=[&]{return net.u32(net.u32(0x98a6fcu)+0xa4u);};
        const auto session=[&]{return net.u32(net.u32(0x98a6fcu)+0x8cu);};
        if(!svc()){
            if(!net.u32(session()+0xcu)){eax=0;return true;}
            net.p32(net.u32(0x98a6fcu)+0xa4u,net.call(0x5265c0u,{},session()));
            net.call(0x5269b0u,{0},session());}
        if(!svc()||!net.u32(session()+0xcu)){eax=0;return true;}
        std::uint32_t count=net.call(0x563b20u,{},svc());
        if(count>0x14u)count=0x14u;
        net.p8(o+0x16e4u,0);
        for(std::uint32_t i=0;i<count;++i){
            net.p8(o+0x16cfu,1u);
            net.call(0x529ad0u,{r,i},svc());
            const std::uint32_t kind=net.u8(net.u32(r)+8u);
            if(kind==0x1du){
                if(only_invite){const std::uint32_t h=net.u32(r);net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u))net.vcall(net.u32(r),0,{1u});}
                else net.call(0x55e5d0u,{},r);
                eax=1u;return true;}
            if(!only_invite)net.lobby_message_entry(o,i,kind);
            if(const std::uint32_t h=net.u32(r)){net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u)){net.vcall(net.u32(r),0,{1u});net.p32(r,0);}}}
        net.search_restart_4346a0(o);
        eax=0;return true;}
    case 0x4931e0u:{const std::uint32_t o=ecx;   // the network menu's 10 option lists (+9D8 + i * 0x14) filled from their tables (446120, the region list by [8360E8], the mode list by the +A50 choice), set to the saved choices [8360D8 + i * 4] (4461E0) and their labels drawn (4EDAF0 on the entries +AA0 + i * 0x8C, row i * [628074], then 4F1CE0(10)); +22CC / +4F cleared (thiscall)
        for(std::uint32_t i=0;i<10u;++i){
            std::uint32_t t=0,n=3u;
            switch(i){
            case 0:t=0x65e72cu;break;
            case 1:t=0x65e748u;n=0x1au;break;
            case 2:t=0x65e818u;n=6u;break;
            case 3:t=0x65e848u;break;
            case 4:t=0x65e860u;n=4u;break;
            case 5:switch(net.u32(0x8360e8u)){case 2:t=0x65e898u;n=0x15u;break;case 3:t=0x65e940u;n=5u;break;case 4:t=0x65e968u;n=4u;break;default:t=0x65e880u;break;}break;
            case 6:t=0x65e988u;break;
            case 7:if(net.call(0x4461c0u,{},o+0xa50u)==3u)t=0x65e9d0u;else{t=0x65e9a0u;n=6u;}break;
            case 8:t=0x65e9e8u;break;
            default:t=0x65ea00u;break;}
            const std::uint32_t list=o+0x9d8u+i*0x14u,e=o+0xaa0u+i*0x8cu;
            net.call(0x446120u,{t,n,0,0xau},list);
            net.call(0x4461e0u,{net.u32(0x8360d8u+i*4u)},list);
            const std::uint32_t y=std::uint32_t(std::int32_t(float(std::int32_t(i))*net.f32(0x628074u)));
            const std::uint32_t text=net.call(0x465eb0u,{net.call(0x4461d0u,{},list)});
            net.call(0x4edaf0u,{text,0x140u,y,0x86u,0xff3f474au},e);
            net.call(0x4f1ce0u,{0xau},e);}
        net.p8(o+0x22ccu,0);net.p8(o+0x4fu,0);
        eax=o;return true;}
    case 0x438140u:{N::Frame L(net,0x20);const std::uint32_t o=ecx,ok=L(0x13),filter=L(0x14);   // the lobby registration tick (event +4 = 1, network up unless idle or done: else the event 3): step +1C 1: wait 3 ticks (+60) -> 2; 2: with the Demonware session up -> 3: the lookup service (438550) -> 4: the request sent (438650, else failed 0x2BC) -> 5: the lookup answered (52D8F0 / 52C360: other than 0x2BC fails) -> 6 / 7 (+28); 6: the match host connected (438760, else failed) and the names cleared (438860) -> 7: with the session up the match service +90 (5264F0), unless +6A the match task +30 (52E2D0(0, a 527DC0 filter)) until connected (4388A0); then the handles dropped, the session id from the name +34 (52DCF0 into +20 / +24), +28 / 7D68BC = 1, step 8, the event set, 434B10(1) on 988F40 and an unknown name added to the LAN games 7C205C / 7C20DC; 1200 ticks (+5C) fail it; at step 8 every 60 ticks the event is set again when not hosting and 56EE70 = 2 (thiscall)
        if(net.u32(o+4u)==1u){
            const std::uint32_t st=net.u32(o+0x1cu);
            if(st&&st!=8u&&!(net.call(0x4164f0u,{},0x659930u)&0xffu)){const std::uint32_t up=net.last;net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,3u);eax=up;return true;}   // EAX: 4164F0's (48F8E0 keeps it)
            const auto fail=[&](std::uint32_t code){net.lookup_failed_438990(o,code);};
            const auto timeout=[&]{if(std::int32_t(net.u32(o+0x5cu))>0x4b0)fail(0x2bcu);};
            switch(st){
            case 1:{const std::uint32_t c=net.u32(o+0x60u)+1u;net.p32(o+0x60u,c);if(std::int32_t(c)>3){net.p32(o+0x1cu,2u);net.p32(o+0x60u,0);}break;}
            case 2:
                if(net.call(0x4f1f00u,{},net.u32(net.u32(0x98a6fcu)+8u))!=2u){fail(0x2bcu);break;}
                net.p32(o+0x1cu,3u);
                [[fallthrough]];
            case 3:
                if(!(net.lookup_start_438550(ok)&0xffu))break;
                if(!net.u8(ok)){fail(0x2bcu);break;}
                net.p32(o+0x1cu,4u);
                [[fallthrough]];
            case 4:
                if(!(net.lookup_send_438650(o)&0xffu))fail(0x2bcu);
                net.p32(o+0x1cu,5u);break;
            case 5:{
                if(net.call(0x52d8f0u,{},net.u32(net.u32(0x98a6fcu)+0x94u))){timeout();break;}
                const std::uint32_t s=net.call(0x52c360u,{},net.u32(net.u32(0x98a6fcu)+0x94u));
                if(s!=0x2bcu)fail(s);
                else net.p32(o+0x1cu,net.u8(o+0x28u)?7u:6u);
                break;}
            case 6:
                if(!(net.connect_438760(ok,o)&0xffu))break;
                if(!net.u8(ok)){fail(0x2bcu);break;}
                net.session_names_clear_438860(o);
                net.p32(o+0x1cu,7u);
                [[fallthrough]];
            case 7:{
                if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))!=2u){timeout();break;}
                if(!net.u32(net.u32(0x98a6fcu)+0x90u))net.p32(net.u32(0x98a6fcu)+0x90u,net.call(0x5264f0u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
                if(!net.u8(o+0x6au)){
                    if(!net.u32(o+0x30u)){
                        net.call(0x527dc0u,{},filter);
                        net.p32(o+0x30u,net.call(0x52e2d0u,{0,filter},net.u32(net.u32(0x98a6fcu)+0x90u)));
                        net.call(0x527dd0u,{},filter);}
                    if(!(net.connected_4388a0(net.u32(o+0x30u),0)&0xffu)){timeout();break;}}
                if(const std::uint32_t h=net.u32(o+0x2cu)){
                    net.p32(h+4u,net.u32(h+4u)-1u);
                    if(!net.u32(h+4u))if(const std::uint32_t q=net.u32(o+0x2cu))net.vcall(q,0,{1u});
                    net.p32(o+0x2cu,0);}
                if(const std::uint32_t l=net.u32(net.u32(0x98a6fcu)+0x94u)){net.vcall(l,0,{1u});net.p32(net.u32(0x98a6fcu)+0x94u,0);}
                const std::uint32_t lo=net.call(0x52dcf0u,{o+0x34u});const std::uint32_t hi=net.edx();
                net.p32(o+0x20u,lo);net.p32(o+0x24u,hi);
                net.p8(o+0x28u,1u);
                net.p8(0x7d68bcu,1u);
                if(net.u32(net.u32(0x98a6fcu)+0x90u))net.p32(net.u32(0x98a6fcu)+0x90u,0);
                net.p32(o+0x1cu,8u);
                net.call(0x48f8e0u,{},o+4u);
                net.p8(0x98a5f5u,0);
                net.call(0x434b10u,{1u},0x988f40u);
                bool known=false;
                for(std::int32_t i=0;!known&&i<std::int32_t(net.u32(o+0x18u));++i){
                    known=true;
                    for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(o+0x34u+k);if(c!=net.u8(0x7c205cu+std::uint32_t(i)*0x10u+k)){known=false;break;}if(!c)break;}}
                if(!known){
                    const std::uint32_t g=net.u32(o+0x18u);
                    for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(o+0x34u+k);net.p8(0x7c205cu+g*0x10u+k,c);if(!c)break;}
                    for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(o+0x45u+k);net.p8(0x7c20dcu+net.u32(o+0x18u)*8u+k,c);if(!c)break;}}
                timeout();break;}
            default:break;}
            net.p32(o+0x5cu,net.u32(o+0x5cu)+1u);
            eax=net.last;}   // EAX: the step's last callee's
        else eax=net.u32(o+4u);   // EAX: the event state it tested
        if(net.u32(o+0x1cu)==8u){
            const std::uint32_t c=net.u32(o+0x5cu)+1u;
            net.p32(o+0x5cu,c);eax=c;
            if(std::int32_t(c)>0x3c){
                const std::uint32_t b=net.u8(0x98a654u);eax=(eax&0xffffff00u)|b;   // mov al,[98A654]
                if(!b){eax=net.call(0x56ee70u,{},0x659930u);if(eax==2u)net.call(0x48f8e0u,{},o+4u);}
                net.p32(o+0x5cu,0);}}
        return true;}
    case 0x432d50u:{const std::uint32_t o=ecx;   // the game search tick (event +4 = 1, a search task +14 or not): with the session up, step +20 1: the search started once (433760); its finished task read by the manager's +4 (526340 into a 437D40 result): the found sessions (count logged, 58171F) added to the lobby slots (433320, any failure fails it), none -> the event set; the own local / public addresses into 7D6894 / 7D68A0 (5300E0 by reference: 524380 list 433940, 4339A0(0); 56F230), step 2; refused -> 2 / 0x17; the task released, the result destroyed (433210). Step 2: every 4+ ticks (+1C += 43FA00) each unconfirmed slot pinged on the LAN port 0xA1EF (a 627C48 packet with 0x0B, 0x12 sent by 491B60 from 4917A0 / 4917D0 sockets); otherwise up to 0xF0 ticks the replies read (491A90 into a 0x518 buffer, 433300) confirm the slots from that address; then step 3. Other steps pack the slots (433690), step 0 and the event set; 1200 ticks (+18) fail it (2 / 0x17) (thiscall)
        if(!net.u32(o+0x14u)&&net.u32(o+4u)!=1u){eax=0;return true;}   // EAX: the +14 it tested (0)
        if(net.u32(o+4u)!=1u){eax=net.u32(o+4u);return true;}   // EAX: the +4 it tested
        N::Frame L(net,0x2f80);   // the 437D40 result at +166C runs to +2F74 (the original's locals continue into its SEH record words)
        const auto timer=[&]{
            const std::uint32_t n=net.u32(o+0x18u)+net.call(0x43fa00u,{});
            net.p32(o+0x18u,n);
            if(std::int32_t(n)>0x4b0){net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0x17u);net.release_slot(o+0x14u);}};
        if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))!=2u){timer();eax=net.last;return true;}   // EAX: the last callee's
        const std::uint32_t step=net.u32(o+0x20u);
        if(step==1u){
            if(!net.u32(o+0x14u))net.call(0x433760u,{o});
            const std::uint32_t t=net.u32(o+0x14u);
            if(!t||net.call(0x48c360u,{},t)!=2u){timer();eax=net.last;return true;}   // EAX: the last callee's
            const std::uint32_t res=L(0x166c);
            net.call(0x437d40u,{res});
            bool ok=net.call(0x526340u,{net.u32(o+0x14u),res},net.u32(net.u32(0x98a6fcu)+4u))&0xffu;
            if(ok){
                const std::uint32_t n=net.u32(res+4u);
                if(n){
                    net.call(0x58171fu,{L(0x18),4u,0x627d4cu,n});
                    net.p32(0x659930u,0);
                    for(std::uint32_t i=0;ok&&i<net.u32(res+4u);++i)ok=net.call(0x433320u,{},res+8u+i*0x80u)&0xffu;}
                else{net.p32(0x659930u,0);net.call(0x48f8e0u,{},o+4u);}}
            if(ok){
                const std::uint32_t r=L(0x2c),r2=L(0x18),v=L(0x20),a1=L(0x14),a2=L(0x1c);
                net.p32(o+0x18u,0);
                net.call(0x433940u,{net.call(0x524380u,{},net.u32(net.call(0x5300e0u,{r},net.u32(net.u32(0x98a6fcu)+8u))))},v);
                net.call(0x55e5d0u,{},r);
                net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x4339a0u,{0},v))},a1);
                net.call(0x524d00u,{net.call(0x570ac0u,{},net.call(0x56f230u,{},net.u32(net.call(0x5300e0u,{r2},net.u32(net.u32(0x98a6fcu)+8u)))))},a2);
                net.call(0x55e5d0u,{},r2);
                net.p32(0x7d68a0u,net.call(0x48c360u,{},a2));
                net.p32(0x7d6894u,net.call(0x48c360u,{},a1));
                net.p32(o+0x20u,2u);
                net.call(0x524cf0u,{},a2);net.call(0x524cf0u,{},a1);
                net.call(0x433a00u,{},v);}
            else{
                net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                net.call(0x48f4e0u,{},net.u32(net.u32(0x98a6fcu)+4u));
                net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,2u);net.p32(o+8u,0x17u);}
            net.release_525f80(net.u32(o+0x14u));
            net.p32(o+0x14u,0);
            net.call(0x433210u,{res});}
        else if(step==2u){
            bool pinged=false;
            if(std::int32_t(net.u32(o+0x1cu))>4){
                pinged=true;
                for(std::int32_t i=0;i<std::int32_t(net.u32(0x659930u));++i){
                    const std::uint32_t slot=0x7dbdb8u+std::uint32_t(i)*0x90u;
                    if(net.u8(slot+0x88u))continue;
                    const std::uint32_t pk=L(0x30),own=L(0x58c),peer=L(0xdfc),b=L(0x10),w=L(0x18);
                    net.p32(pk+4u,L(0x44));net.p32(pk+0xcu,0x14u);net.p32(pk+0x10u,0);net.p32(pk+8u,0);net.p32(pk,0x627c48u);
                    pinged=false;
                    net.call(0x433270u,{},own);
                    net.call(0x433270u,{},peer);
                    net.call(0x4917a0u,{slot+0x20u,0xa1efu,0,0},own+0x244u);
                    net.call(0x4917a0u,{0x7d68a0u,0xa1efu,0,0x7d6894u},peer+0x244u);
                    net.p32(w,0xbu);net.call(net.u32(net.u32(pk)),{w,2u},pk);
                    net.p8(b,0x12u);net.call(net.u32(net.u32(pk)),{b,1u},pk);
                    net.call(0x4917d0u,{pk},peer+0x244u);
                    net.call(0x491b60u,{own+0x244u,0,0},pk);}
                net.p32(o+0x1cu,0);}
            net.p32(o+0x1cu,net.u32(o+0x1cu)+net.call(0x43fa00u,{}));
            if(pinged||std::int32_t(net.u32(o+0x18u))>0xf0){net.p32(o+0x20u,3u);eax=net.last;return true;}   // EAX: the last callee's
            const std::uint32_t q=L(0x58),from=L(0x20);
            net.p16(L(0x24),0xa1efu);net.p16(L(0x6c),0xa1efu);
            net.p32(q,L(0x74));net.p32(q+8u,0x518u);net.p32(q+0xcu,0);net.p32(q+4u,0);
            if((net.call(0x491a90u,{0,from,0},q)&0xffu)&&(net.next_is_12_433300(q)&0xffu)){
                const std::uint32_t n=net.u32(0x659930u);
                for(std::uint32_t k=0;std::int32_t(n)>0&&k<n;++k)if(net.u32(from)==net.u32(0x7dbdd8u+k*0x90u))net.p8(0x7dbe40u+k*0x90u,1u);}}
        else{net.call(0x433690u,{});net.p32(o+0x20u,0);net.call(0x48f8e0u,{},o+4u);}
        timer();
        eax=net.last;return true;}   // EAX: the last callee's
    case 0x4936b0u:{const std::uint32_t o=ecx;   // the network menu opened: the title box +101C (48D0C0 with text 0x3A3 and the frame 65E71C..65E728), the option menu +34 (48D970 with the layout 65E6C4 and a 0x440-byte style: 9 / 0xD, color FF3F474A, scales 5C1C74 / 5C1C70) placed under the box (48E260 / 48E280 / 48E250, 10 rows: texts E3..19A, 48DB30, 48DD20(3)), the lists filled (4931E0), the box height set from the row count (48CAC0), the help panel +54C placed and titled (text 0x1A3, 48E530 at x 200), 4C50E0(5), the owner's 440F70(1, 0x1E, 7); +1018 = 1, +22CD / +4F cleared; AL = 1 (thiscall)
        N::Frame L(net,0x448);const std::uint32_t style=L(0),fy=L(0x440);
        const std::uint32_t box=o+0x101cu,menu=o+0x34u,help=o+0x54cu;
        const auto box_y=[&](std::uint32_t add){   // 48CAE0 (fld [box +1284] + [5C1858]) - [6281CC] + add, stored as a float
            const double v=((double(net.f32(box+0x1284u))+double(net.f32(0x5c1858u)))-double(net.f32(0x6281ccu)))+double(net.f32(add));
            const float f=float(v);std::uint32_t b;std::memcpy(&b,&f,4);return b;};
        net.p8(o+0x22cdu,0);
        net.call(0x48d0c0u,{net.call(0x465eb0u,{0x3a3u}),0x6255d5u,0,net.u32(0x65e71cu),net.u32(0x65e720u),net.u32(0x65e724u),net.u32(0x65e728u),8u,0},box);
        net.call(0x48d570u,{},style);
        for(std::uint32_t i=0;i<0x400u;i+=4u)net.p32(style+i,0);
        net.p32(style+0x42cu,net.u32(0x5c1c74u));
        net.p32(style+0x400u,9u);net.p32(style+0x404u,0xdu);
        net.p32(style+0x420u,0xff3f474au);
        net.p32(style+0x430u,net.u32(0x5c1c70u));
        net.call(0x48d970u,{0x65e6c4u,1u,2u,1u,0,0x60u,style,1u},menu);
        net.p8(o+0x4fu,0);
        net.call(0x48e260u,{0,box_y(0x628074u)},menu);
        net.call(0x48e280u,{0xc2f40000u,0xc1000000u},menu);
        net.call(0x48e250u,{0x41880000u},menu);
        net.p32(o+0x49cu,0xcu);
        net.call(0x48e2a0u,{9u},menu);
        static const std::uint32_t rows[10]={0xe3u,0xe7u,0x103u,0x111u,0x119u,0x120u,0x18du,0x186u,0x192u,0x19au};
        for(const std::uint32_t r:rows)net.call(0x48db30u,{net.call(0x465eb0u,{r})},menu);
        net.call(0x48dd20u,{3u},menu);
        net.call(0x4931e0u,{},o);
        const std::uint32_t n=net.call(0x48e200u,{},menu)+1u;
        net.call(0x48cac0u,{std::uint32_t(std::int32_t(float(std::int32_t(n))*net.f32(0x628074u)))},box);
        net.p32(fy,box_y(0x5c1c6cu));
        net.vcall(help,4u);
        net.call(0x48f2d0u,{style},help);
        net.call(0x48ee80u,{help,net.call(0x465eb0u,{0x1a3u})});
        net.call(0x48e530u,{0x43480000u,net.u32(fy)},help);
        net.call(0x4c50e0u,{5u});
        {const std::uint32_t own=net.owner();net.call(0x440f70u,{1u,0x1eu,7u},own);}
        net.p8(o+0x1018u,1u);
        eax=1u;return true;}
    case 0x434000u:{const std::uint32_t o=ecx;   // the lobby tick: an invitation check (433C40(1)) when registered (7D68BC) and idle (not 7D68D2 / 7D68BF, +16B5 listed, no search +16D8, every entry seen 434DC0); while active (event 1, a list +3D8 or a search) and with the session up: the matchmaking service +A0 (526810) and the results holder +3DC (0x10 bytes, 527F60) made once; the join step +16D0 (1: 52ABB0, 2: 52AE20 then 434B10(0) with 8360D4 = 1, 4: 52AC80, 3: 52AD50, 5: 52AF90 with the own session id (535EF0 when hosting, else the chosen slot's 7DBDC0) on the game +16B8 / +16BC) until done (434940); a finished list task (+3D8, 4348B0) copied to the 0x30-byte entries +3F0.. (count +16B0: id, the flag +48 and the name from 434E60) and its buffer freed (523200), then the search started unless listed (434D20(1)); finished search results (4349F0) read as messages (up to 20: lobby_message_entry), +16B5 = 1 and the search restarted (4346A0); 1200 ticks (+16DC) end it (434780(-1)) (thiscall)
        if(net.u8(0x7d68bcu)&&!net.u8(0x7d68d2u)&&!net.u8(0x7d68bfu)&&net.u8(o+0x16b5u)&&!net.u32(o+0x16d8u)&&(net.call(0x434dc0u,{},o)&0xffu))net.call(0x433c40u,{0},o);
        if(net.u32(o+4u)!=1u&&!net.u32(o+0x3d8u)&&!net.u32(o+0x16d8u)){eax=0;return true;}
        if(net.u8(0x7d68bfu)){eax=0;return true;}
        if(net.call(0x526d10u,{},net.u32(net.u32(0x98a6fcu)+0x8cu))==2u){
            const auto mm=[&]{return net.u32(net.u32(0x98a6fcu)+0xa0u);};
            if(!mm())net.p32(net.u32(0x98a6fcu)+0xa0u,net.call(0x526810u,{},net.u32(net.u32(0x98a6fcu)+0x8cu)));
            if(!net.u32(o+0x3dcu)){
                const std::uint32_t p=net.call(0x5231d0u,{0x10u});
                net.p32(o+0x3dcu,p?net.call(0x527f60u,{},p):0u);}
            const auto join=[&](std::uint32_t pc_start){
                if(!net.u32(o+0x16d4u))net.p32(o+0x16d4u,net.call(pc_start,{0,net.u32(o+0x16b8u),net.u32(o+0x16bcu)},mm()));
                if(!(net.join_task_done_434940(o,o+0x16d4u,0)&0xffu))return false;
                net.p32(o+0x16d0u,0);return true;};
            if(net.u32(o+0x16d0u)==1u)join(0x52abb0u);
            if(net.u32(o+0x16d0u)==2u&&join(0x52ae20u)){
                net.p32(o+0x16b0u,0);net.p8(0x8360d4u,1u);net.call(0x434b10u,{0},o);}
            if(net.u32(o+0x3d8u)&&(net.search_task_done_4348b0(o,o+0x3d8u,net.u32(o+0x3dcu))&0xffu)){
                const std::uint32_t n=net.u32(net.u32(o+0x3dcu)+0xcu);
                net.p32(o+0x16b0u,n);
                for(std::int32_t i=0;i<std::int32_t(net.u32(o+0x16b0u));++i){
                    const std::uint32_t e=o+0x3f0u+std::uint32_t(i)*0x30u;
                    {const std::uint32_t p=net.at50_434e60(net.u32(o+0x3dcu)+4u,std::uint32_t(i));net.p32(e+0x10u,net.u32(p));net.p32(e+0x14u,net.u32(p+4u));}
                    net.p32(e,net.u8(net.at50_434e60(net.u32(o+0x3dcu)+4u,std::uint32_t(i))+0x48u));
                    const std::uint32_t p=net.at50_434e60(net.u32(o+0x3dcu)+4u,std::uint32_t(i))+8u;
                    for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(p+k);net.p8(e+0x20u+k,c);if(!c)break;}}
                if(const std::uint32_t s=net.u32(o+0x3dcu)){
                    net.call(0x523200u,{net.u32(s+4u)});
                    net.p32(s+4u,0);net.p32(s+0xcu,0);net.p32(s+8u,0);}
                if(!net.u8(o+0x16b5u))net.search_start_434d20(o,1u);}
            if(net.u32(o+0x16d0u)==4u)join(0x52ac80u);
            if(net.u32(o+0x16d0u)==3u)join(0x52ad50u);
            if(net.u32(o+0x16d0u)==5u){
                if(!net.u32(o+0x16d4u)){
                    N::Frame L(net,8);const std::uint32_t id=L(0);
                    net.call(0x5240c0u,{},id);
                    std::uint32_t lo,hi;
                    const std::uint32_t g=net.u32(0x7d68acu);
                    if(g&&net.u8(g+7u)){const std::uint32_t p=net.call(0x535ef0u,{},net.u32(0x98a6fcu)+0xcu);lo=net.u32(p);hi=net.u32(p+4u);}
                    else{const std::uint32_t k=net.u32(0x659934u)*0x90u;lo=net.u32(0x7dbdc0u+k);hi=net.u32(0x7dbdc4u+k);}
                    net.p32(id,lo);net.p32(id+4u,hi);
                    net.p32(o+0x16d4u,net.call(0x52af90u,{0,net.u32(o+0x16b8u),net.u32(o+0x16bcu),lo,hi},mm()));}
                if(net.join_task_done_434940(o,o+0x16d4u,0)&0xffu)net.p32(o+0x16d0u,0);}
            if(net.u32(o+0x16d8u)&&(net.search_results_4349f0(o,o+0x16d8u)&0xffu)){
                N::Frame L(net,4);const std::uint32_t r=L(0);
                net.p8(o+0x16e4u,0);net.p8(o+0x16b5u,1u);
                std::uint32_t count=net.call(0x563b20u,{},net.u32(net.u32(0x98a6fcu)+0xa4u));
                if(count>0x14u)count=0x14u;
                for(std::uint32_t i=0;i<count;++i){
                    net.call(0x529ad0u,{r,i},net.u32(net.u32(0x98a6fcu)+0xa4u));
                    const std::uint32_t kind=net.u8(net.u32(r)+8u);
                    if(const std::uint32_t h=net.u32(r)){net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u)){net.vcall(net.u32(r),0,{1u});net.p32(r,0);}}
                    net.lobby_message_entry(o,i,kind);}
                net.search_restart_4346a0(o);}}
        if(std::int32_t(net.u32(o+0x16dcu))>0x4b0)net.search_end_434780(o,0xffffffffu);
        net.p32(o+0x16dcu,net.u32(o+0x16dcu)+1u);
        eax=0;return true;}
    case 0x432360u:{N::Frame L(net,0x18);   // _snprintf(a0, a1, a2, the following arguments) with the buffer always terminated (a0[a1 - 1] = 0); EAX = the formatted length (580F62 on the format and its arguments) (cdecl): the arguments copied as a va_list
        for(std::size_t k=3;k<n&&k<9u;++k)net.p32(L(std::uint32_t(k-3u)*4u),args[k]);
        const std::uint32_t len=net.call(0x580f62u,{a(2),L(0)});
        net.call(0x580265u,{a(0),a(1),a(2),L(0)});
        net.p8(a(0)+a(1)-1u,0);
        eax=len;return true;}
    case 0x434bc0u:case 0x434c10u:{const std::uint32_t o=ecx;   // a join requested on the game a0 / a1 (+16B8 / +16BC): step +16D0 = 1 (434BC0) or 2 (434C10), +16CD / +16DC cleared, the event 1 (thiscall, ret 8)
        net.p32(o+0x16b8u,a(0));
        net.p32(o+0x16d0u,pc==0x434bc0u?1u:2u);
        net.p8(o+0x16cdu,0);
        net.p32(o+0x16bcu,a(1));
        net.p32(o+0x16dcu,0);
        net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,1u);
        eax=0;return true;}
    case 0x434cd0u:{const std::uint32_t o=ecx;   // a join on the invited game ([830D48] +10 / +14 into +16B8 / +16BC): step +16D0 = 5, +16CD / +16DC cleared, the event 1 (thiscall)
        net.p32(o+0x16d0u,5u);net.p8(o+0x16cdu,0);
        const std::uint32_t g=net.u32(0x830d48u);
        net.p32(o+0x16b8u,net.u32(g+0x10u));net.p32(o+0x16bcu,net.u32(g+0x14u));
        net.p32(o+0x16dcu,0);
        net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,1u);
        eax=0;return true;}
    case 0x435d60u:{const std::uint32_t o=ecx;   // the online session started: unless registered (+C), the online requests 98AB70 / 98AB00 / 98AAE0 / 988ED4 / 988EFC / 988F1C / 988F40 / 98A708 / 98AAA0 / 98A628 / 830BEC added to it (453C10); it becomes 7D68B0 when none is, +4 / 7D68BD cleared, then 453C40 (thiscall)
        if(!net.u32(o+0xcu))
            for(const std::uint32_t r:{0x98ab70u,0x98ab00u,0x98aae0u,0x988ed4u,0x988efcu,0x988f1cu,0x988f40u,0x98a708u,0x98aaa0u,0x98a628u,0x830becu})net.call(0x453c10u,{r},o);
        if(!net.u32(0x7d68b0u))net.p32(0x7d68b0u,o);
        net.p8(o+4u,0);net.p8(0x7d68bdu,0);
        eax=net.call(0x453c40u,{},o);return true;}
    case 0x437f50u:{const std::uint32_t o=ecx;   // the online login retried: 7D68BF = 1, the session 7D68B0 restarted (453C40), the request reset (437EF0) (thiscall)
        net.p8(0x7d68bfu,1u);
        if(const std::uint32_t s=net.u32(0x7d68b0u))net.call(0x453c40u,{},s);
        net.login_start_437ef0(o);
        eax=0;return true;}
    case 0x438a80u:{const std::uint32_t o=ecx;   // the lookup request started for the game a0 (+58; +6A = the same game again), +28 / +29 cleared, 7D68BD = 1; with the Demonware session up: +5C / +60 = 0, step +1C = 1, the event 1; else failed (438990, 0x2BC) (thiscall, ret 4)
        net.p8(o+0x6au,net.u32(o+0x58u)==a(0)?1u:0u);
        net.p32(o+0x58u,a(0));
        net.p8(o+0x28u,0);net.p8(o+0x29u,0);
        net.p8(0x7d68bdu,1u);
        const std::uint32_t m=net.u32(0x98a6fcu);
        if(m&&net.u32(m+8u)){
            net.p32(o+0x5cu,0);net.p32(o+0x60u,0);net.p32(o+0x1cu,1u);
            net.call(0x48f8e0u,{},o+4u);net.p32(o+4u,1u);}
        else net.lookup_failed_438990(o,0x2bcu);
        eax=0;return true;}
    case 0x438cd0u:   // the object 85DEC8 deleted and cleared (cdecl)
        if(const std::uint32_t p=net.u32(0x85dec8u)){net.vcall(p,0,{1u});net.p32(0x85dec8u,0);}
        eax=0;return true;
    case 0x536d60u:eax=net.call(0x582b24u,{0x735760u,0x724934u,a(0),a(2),a(1)});return true;   // bd's assertion report: fprintf(735760, 724934, a0 (file), a2, a1) (cdecl)
    case 0x536d30u:{const std::uint32_t i=a(0);   // 0 when slot a0 (0..1F) of the table 85DEF8 (0x64 bytes each) is used, else 0xB (cdecl)
        eax=std::int32_t(i)>=0&&std::int32_t(i)<0x20&&net.u32(0x85def8u+i*0x64u)?0u:0xbu;return true;}
    case 0x582bd0u:{   // CRT _aulldiv: (a1:a0) / (a3:a2) unsigned, EDX:EAX (stdcall)
        const std::uint64_t x=std::uint64_t(a(0))|std::uint64_t(a(1))<<32,y=std::uint64_t(a(2))|std::uint64_t(a(3))<<32;
        const std::uint64_t q=y?x/y:0u;
        eax=std::uint32_t(q);translated_service_edx(std::uint32_t(q>>32));return true;}
    case 0x454240u:net.p8(0x7d68d1u,1u);eax=net.call(0x4946e0u,{},0x83612cu);return true;   // the online service's sign-out (7D68D1 = 1, 4946E0 on 83612C)
    case 0x468d70u:net.p32(ecx+0x44u,a(0));eax=a(0);return true;     // +44 = a0 (thiscall, ret 4)
    case 0x48ef30u:net.p32(ecx+0x474u,a(0));eax=a(0);return true;    // +474 = a0 (thiscall, ret 4)
    case 0x48f970u:eax=0;return true;                                  // AL = 0
    case 0x4c50e0u:net.p32(0x68a670u,a(0));eax=a(0);return true;      // [68A670] = a0 (cdecl)
    case 0x4c50c0u:eax=net.u8(0x84a9fdu);return true;                  // AL = [84A9FD]
    case 0x449040u:net.p32(0x7d2614u,a(0));eax=a(0);return true;      // [7D2614] = a0 (cdecl)
    case 0x43f9d0u:net.p8(0x780248u,a(0));eax=a(0)&0xffu;return true;  // [780248] = (byte) a0 (cdecl)
    case 0x5162b0u:net.race_setup_516040(a(0),0);eax=0;return true;   // the LAN race setup written to the stream a0 (516040, page 0) (cdecl)
    case 0x5162d0u:{N::Frame L(net,4);   // the LAN start counter [7D68A4] written to the stream a0 as one byte (its +0 write method) (cdecl)
        net.p8(L(0),net.u8(0x7d68a4u));
        eax=net.vcall(a(0),0,{L(0),1u});return true;}
    case 0x536040u:{const std::uint32_t idx=a(0),out=a(3),outlen=a(4);   // LibTomCrypt hash_memory(hash a0, in a1, len a2, out a3, &outlen a4): the hash descriptor 85DEF8 + a0 * 0x64 (init +54, process +58, done +5C) over a 0x110-byte state; 6 when *a4 is below its size (+8), 0xD without memory (cdecl)
        if(!a(1))net.call(0x536d60u,{0x7246d8u,0x7246b8u,0x27u});
        if(!out)net.call(0x536d60u,{0x724704u,0x7246e4u,0x28u});
        if(!outlen)net.call(0x536d60u,{0x724730u,0x724710u,0x29u});
        if((eax=net.call(0x536d30u,{idx})))return true;
        const std::uint32_t d=0x85def8u+idx*0x64u;
        if(net.u32(outlen)<net.u32(d+8u)){eax=6u;return true;}
        const std::uint32_t st=net.call(0x5231d0u,{0x110u});
        if(!st){eax=0xdu;return true;}
        std::uint32_t r=net.call(net.u32(d+0x54u),{st});
        if(!r)r=net.call(net.u32(d+0x58u),{st,a(1),a(2)});
        if(!r){r=net.call(net.u32(d+0x5cu),{st,out});net.p32(outlen,net.u32(d+8u));}
        net.call(0x523200u,{st});
        eax=r;return true;}
    case 0x536140u:{const std::uint32_t name=a(0);   // LibTomCrypt find_hash(name): the index of the descriptor 85DEF8.. (32 of 0x64 bytes) with that name, else -1 (cdecl)
        if(!name)net.call(0x536d60u,{0x724764u,0x724740u,0x21u});
        for(std::uint32_t i=0;i<0x20u;++i){
            const std::uint32_t s=net.u32(0x85def8u+i*0x64u);
            if(!s)continue;
            bool same=true;
            for(std::uint32_t k=0;;++k){const std::uint8_t c=net.u8(s+k);if(c!=net.u8(name+k)){same=false;break;}if(!c)break;}
            if(same){eax=i;return true;}}
        eax=0xffffffffu;return true;}
    case 0x5361c0u:{const std::uint32_t d=a(0);   // LibTomCrypt register_hash(descriptor): the index of an identical registered one (0x64 bytes), else copied into the first free slot of 85DEF8.. and its index; -1 when full (cdecl)
        if(!d)net.call(0x536d60u,{0x72479cu,0x724774u,0x22u});
        for(std::uint32_t i=0;i<0x20u;++i){
            bool same=true;
            for(std::uint32_t k=0;k<0x64u;k+=4u)if(net.u32(0x85def8u+i*0x64u+k)!=net.u32(d+k)){same=false;break;}
            if(same){eax=i;return true;}}
        for(std::uint32_t i=0;i<0x20u;++i)if(!net.u32(0x85def8u+i*0x64u)){
            net.movs(0x85def8u+i*0x64u,d,0x64u);eax=i;return true;}
        eax=0xffffffffu;return true;}
    case 0x55ce60u:{const std::uint32_t t=ecx,out=a(1);   // a hash map (+0 count, +4 bucket count, +10 buckets of nodes: +0 value reference, +4 key object, +8 next) looked up by the key object a0's +20; found -> the value reference copied into a1 (counted), AL = 1 (thiscall, ret 8)
        eax=0;
        if(!net.u32(t))return true;
        const std::uint32_t key=net.u32(net.u32(a(0))+0x20u);
        std::uint32_t nd=net.u32(net.u32(t+0x10u)+((net.u32(t+4u)-1u)&key)*4u);
        while(nd&&net.u32(net.u32(nd+4u)+0x20u)!=key)nd=net.u32(nd+8u);
        if(!nd)return true;
        if(nd!=out){
            if(const std::uint32_t h=net.u32(out)){net.p32(h+4u,net.u32(h+4u)-1u);if(!net.u32(h+4u))if(const std::uint32_t q=net.u32(out))net.vcall(q,0,{1u});}
            const std::uint32_t v=net.u32(nd);
            net.p32(out,v);
            if(v)net.p32(v+4u,net.u32(v+4u)+1u);}
        eax=1u;return true;}
    case 0x55d8b0u:{const std::uint32_t t=ecx;   // the hash map cleared: every node destroyed (55CAB0) and freed (523200), the buckets emptied, count 0 (thiscall)
        for(std::uint32_t b=0;b<net.u32(t+4u);++b){
            for(std::uint32_t nd=net.u32(net.u32(t+0x10u)+b*4u);nd;){
                const std::uint32_t next=net.u32(nd+8u);
                net.call(0x55cab0u,{},nd);
                net.call(0x523200u,{nd});
                nd=next;}
            net.p32(net.u32(t+0x10u)+b*4u,0);}
        net.p32(t,0);
        eax=net.u32(t+4u);return true;}
    case 0x4e66c0u:{const std::uint32_t o=ecx,box=o+0x1fe4u;   // the screen's text box +1FE4 reset (+1FE3 off around its +4 method) and set: 468780(0, 0x10), the text 84B3A0 (468710), 4687C0(0, 50.0), 468D70(1) (thiscall)
        net.p8(o+0x1fe3u,0);
        net.vcall(box,4u);
        net.p8(o+0x1fe3u,1u);
        net.call(0x468780u,{0,0x10u},box);
        net.call(0x468710u,{0x84b3a0u},box);
        net.call(0x4687c0u,{0,0x42480000u},box);
        eax=net.call(0x468d70u,{1u},box);return true;}
    case 0x441db0u:case 0x441ed0u:case 0x4423b0u:case 0x442410u:case 0x442470u:case 0x4424d0u:case 0x4426b0u:case 0x4427d0u:
    case 0x442830u:case 0x442890u:case 0x4428f0u:case 0x442950u:case 0x4434c0u:case 0x443520u:{   // the online screen factories: operator new(size) and the screen's constructor, EAX = the screen (0 without memory)
        static const struct {std::uint32_t pc,size,ctor;} screens[]={
            {0x441db0u,0x12e8u,0x4dcc00u},{0x441ed0u,0x12ecu,0x4de6f0u},{0x4423b0u,0x26f8u,0x4e6220u},{0x442410u,0x22d4u,0x493020u},
            {0x442470u,0x130e8u,0x4e7600u},{0x4424d0u,0x88a8u,0x4e7a90u},{0x4426b0u,0x1c4cu,0x4eb100u},{0x4427d0u,0x1c14u,0x4eb2e0u},
            {0x442830u,0x1c10u,0x4eb5b0u},{0x442890u,0x1c10u,0x4eb8d0u},{0x4428f0u,0x1c10u,0x4eb9e0u},{0x442950u,0x1c10u,0x4ebd10u},
            {0x4434c0u,0x2980u,0x4429b0u},{0x443520u,0x1320u,0x442a60u}};
        for(const auto& e:screens)if(e.pc==pc){
            const std::uint32_t o=net.call(0x5802cfu,{e.size});
            eax=o?net.call(e.ctor,{},o):0u;return true;}
        eax=0;return true;}
    case 0x4429b0u:{const std::uint32_t o=ecx;   // constructor of a screen (vtable 59DABC): base 48F480, +1A8 4ED950, +1E4 48C490, 4 entries of 0x8C at +1494 (570AC0 / 49A650), +16C4 490F10(0), 4 lists of 0x48C at +174C (48E590 / 48E630) (thiscall)
        net.call(0x48f480u,{},o);net.p32(o,0x59dabcu);
        net.call(0x4ed950u,{},o+0x1a8u);
        net.call(0x48c490u,{},o+0x1e4u);
        net.call(0x5816bdu,{o+0x1494u,0x8cu,4u,0x570ac0u,0x49a650u});
        net.call(0x490f10u,{0},o+0x16c4u);
        net.call(0x5816bdu,{o+0x174cu,0x48cu,4u,0x48e590u,0x48e630u});
        eax=o;return true;}
    case 0x442a60u:{const std::uint32_t o=ecx;   // constructor of a screen (vtable 59DAD4): base 48F480, +34 4ED950, +70 48C490 (thiscall)
        net.call(0x48f480u,{},o);net.p32(o,0x59dad4u);
        net.call(0x4ed950u,{},o+0x34u);
        net.call(0x48c490u,{},o+0x70u);
        eax=o;return true;}
    case 0x4de6f0u:{const std::uint32_t o=ecx;   // constructor of a screen (vtable 5CDA30): base 48F480, +38 48C490, +8 = 0x3D, +12E8 = 0 (thiscall)
        net.call(0x48f480u,{},o);net.p32(o,0x5cda30u);
        net.call(0x48c490u,{},o+0x38u);
        net.p32(o+8u,0x3du);net.p8(o+0x12e8u,0);
        eax=o;return true;}
    case 0x4435a0u:{const std::uint32_t o=ecx;   // destructor of 4429B0's screen: the lists +174C (48E630) and entries +1494 (49A650) destroyed (58165D), +1E4 48C520, +1A8 4EDAB0, base 48F4D0 (thiscall)
        net.call(0x58165du,{o+0x174cu,0x48cu,4u,0x48e630u});
        net.call(0x58165du,{o+0x1494u,0x8cu,4u,0x49a650u});
        net.call(0x48c520u,{},o+0x1e4u);
        net.call(0x4edab0u,{},o+0x1a8u);
        eax=net.call(0x48f4d0u,{},o);return true;}
    case 0x443660u:{const std::uint32_t o=ecx;   // destructor of 442A60's screen: +70 48C520, +34 4EDAB0, base 48F4D0 (thiscall)
        net.call(0x48c520u,{},o+0x70u);
        net.call(0x4edab0u,{},o+0x34u);
        eax=net.call(0x48f4d0u,{},o);return true;}
    case 0x443580u:case 0x443640u:{const std::uint32_t o=ecx;   // the deleting destructors of those screens (4435A0 / 443660, freed with a0 & 1) (thiscall, ret 4)
        net.call(pc==0x443580u?0x4435a0u:0x443660u,{},o);
        if(a(0)&1u)net.call(0x5801a7u,{o});
        eax=o;return true;}
    case 0x48f4e0u:eax=net.u32(ecx+4u);return true;   // the object's +4 (a Demonware task's error code) (thiscall)
    case 0x446080u:eax=net.u32(ecx+8u)-net.u32(ecx);return true;   // +8 - +0 (a list's count) (thiscall)
    case 0x43f860u:eax=net.u8(0x780260u);return true;   // AL = [780260]
    case 0x43f8c0u:net.p32(0x780274u,1u);net.p32(0x78025cu,a(0));eax=a(0);return true;   // [78025C] = a0, [780274] = 1 (cdecl)
    case 0x450230u:net.p32(0x7d38f0u,a(0));eax=a(0);return true;   // [7D38F0] = a0 (cdecl)
    case 0x493e50u:{const std::uint32_t o=ecx;   // the record table 65F0C0's next pending request (the first of the [+1DB20] 0x14-byte requests +1D9F4.. not yet sent, byte +8): sent as a leaderboard query of 98A708 (437110) by its kind (0: board, 1 / 2: a page of rows, 3: around the own user 98AB20, 4: the next page from the table or the own rank, +13D36 set when around it), then marked; AL = 1, 0 when none (thiscall)
        std::uint32_t i=0;bool found=false;
        if(std::int32_t(net.u32(o+0x1db20u))>0)
            for(;;){if(!net.u8(o+0x1d9fcu+i*0x14u)){found=true;break;}if(std::int32_t(++i)>=std::int32_t(net.u32(o+0x1db20u)))break;}
        if(!found){eax=0;return true;}
        const std::uint32_t e=o+i*0x14u,board=net.u32(e+0x1d9f4u),kind=net.u32(e+0x1d9f8u);
        const auto query=[&](std::uint32_t k,std::uint32_t a2,std::uint32_t a3,std::uint32_t a4,std::uint32_t a5){net.call(0x437110u,{k,board,a2,a3,a4,a5},0x98a708u);};
        switch(kind){
        case 0:query(3u,0,0,1u,1u);break;
        case 1:query(3u,0,0,net.u32(e+0x1da00u),net.u32(e+0x1da04u));break;
        case 2:query(4u,0,0,net.u32(e+0x1da00u),net.u32(e+0x1da04u));break;
        case 3:query(1u,net.u32(0x98ab20u),net.u32(0x98ab24u),0,net.u32(e+0x1da04u));break;
        case 4:{
            const std::int32_t v=std::int32_t(net.u32(e+0x1da00u));
            std::uint32_t lo=0,hi=0;
            if(v<=1)net.p8(o+0x13d36u,0);
            else if(v>std::int32_t(net.u32(o+0x13d28u))){const std::uint32_t c=net.u32(o+0x13d20u)<<6;lo=net.u32(o+c-8u);hi=net.u32(o+c-4u);net.p8(o+0x13d36u,0);}
            else{lo=net.u32(o+0x38u);hi=net.u32(o+0x3cu);net.p8(o+0x13d36u,1u);}
            net.p32(o+0x13d28u,net.u32(e+0x1da00u));
            query(6u,lo,hi,0,net.u32(e+0x1da04u));break;}
        default:break;}
        if(net.u32(e+0x1d9f8u)!=4u){net.p32(o+0x13d28u,0);net.p32(o+0x13d2cu,0);}
        net.p8(o+0x1d9fcu+i*0x14u,1u);
        eax=1u;return true;}
    case 0x440930u:{   // the network race's car lock on: 43F9D0(1), 429810(1), 449040(1); every used event car slot (0x3C bytes from 799B58, 0x19A of them) flagged 8 in 79FB48; [7A0DB0]++ (cdecl)
        net.call(0x43f9d0u,{1u});net.call(0x429810u,{1u});net.call(0x449040u,{1u});
        for(std::uint32_t j=0;j<0x19au;++j)if(net.u32(0x799b58u+j*0x3cu))net.p8(0x79fb48u+j,net.u8(0x79fb48u+j)|8u);
        eax=net.u32(0x7a0db0u)+1u;net.p32(0x7a0db0u,eax);return true;}
    case 0x4409c0u:{   // its release: [7A0DB0]-- and at 0: 429810(0), 43F9D0(0), 449040(0), flag 8 cleared in 79FB48 (cdecl)
        const std::int32_t c=std::int32_t(net.u32(0x7a0db0u))-1;
        net.p32(0x7a0db0u,std::uint32_t(c));
        if(c>0){eax=std::uint32_t(c);return true;}
        net.p32(0x7a0db0u,0);
        net.call(0x429810u,{0});net.call(0x43f9d0u,{0});net.call(0x449040u,{0});
        for(std::uint32_t j=0;j<0x19au;++j)net.p8(0x79fb48u+j,net.u8(0x79fb48u+j)&0xf7u);
        eax=0x19au;return true;}
    case 0x440a10u:{   // the slots a0..a0+a1-1 flagged 0x10 in 79FB48 (cdecl)
        const std::int32_t from=std::int32_t(a(0)),to=std::int32_t(a(0)+a(1));
        for(std::int32_t j=from;j<to;++j)net.p8(0x79fb48u+std::uint32_t(j),net.u8(0x79fb48u+std::uint32_t(j))|0x10u);
        eax=a(0);return true;}
    case 0x468710u:{const std::uint32_t s=ecx+0x5f4u;   // the text box's text: a0 copied to +5F4 (strncpy 0x100), its length in +6F6 (thiscall, ret 4)
        net.p8(s,0);
        net.call(0x581780u,{s,a(0),0x100u});
        std::uint32_t len=0;while(net.u8(s+len))++len;
        net.p16(ecx+0x6f6u,len);
        eax=len;return true;}
    case 0x468780u:{   // the text box's limits: +6FA = min(a1, 0xFF), +6F8 = min(a0, that) (thiscall, ret 8)
        std::uint32_t v=a(1);if(std::int32_t(v)>=0x100)v=0xffu;
        net.p16(ecx+0x6fau,v);
        net.p16(ecx+0x6f8u,std::int32_t(a(0))>std::int32_t(v)?v:a(0));
        eax=v;return true;}
    case 0x4687c0u:{const std::uint32_t o=ecx;   // the text box placed at (a0, a1) (floats): its [+550] rows +F0.. (0xA0 each) and +4C (4653C0(x, y, 0, 0)), the frame +554 at x + [64C6D8] - [6281C8], y + [64C6DC] - [6281CC], then 48E530(x, y) (thiscall, ret 8)
        const auto f=[](std::uint32_t b){float v;std::memcpy(&v,&b,4);return v;};
        const auto bits=[](float v){std::uint32_t b;std::memcpy(&b,&v,4);return b;};
        for(std::int8_t r=0;r<std::int32_t(net.u32(o+0x550u));++r)net.call(0x4653c0u,{a(0),a(1),0,0},o+0xf0u+std::uint32_t(r)*0xa0u);
        net.call(0x4653c0u,{a(0),a(1),0,0},o+0x4cu);
        const float y=(net.f32(0x64c6dcu)+f(a(1)))-net.f32(0x6281ccu);
        const float x=(net.f32(0x64c6d8u)+f(a(0)))-net.f32(0x6281c8u);
        net.call(0x4653c0u,{bits(x),bits(y),0,0},o+0x554u);
        eax=net.call(0x48e530u,{a(0),a(1)},o);return true;}
    case 0x468e40u:{const std::uint32_t o=ecx;   // constructor of the text box (vtable 5B0CA0): base 48E4D0, +4C 465160, 7 rows of 0xA0 at +F0 (465160 / 465250), +554 465160; the text +5F4 (0x101 bytes) cleared, limits / flags 0, +8 = 0x12, +4 = 0x18, [+550] = 6 rows, +704 = 0xD (thiscall)
        net.call(0x48e4d0u,{},o);net.p32(o,0x5b0ca0u);
        net.call(0x465160u,{},o+0x4cu);
        net.call(0x5816bdu,{o+0xf0u,0xa0u,7u,0x465160u,0x465250u});
        net.call(0x465160u,{},o+0x554u);
        net.p8(o+0x6fcu,0);net.p32(o+0x708u,0);net.p8(o+0x5f4u,0);net.p8(o+0x6f4u,0);
        net.p16(o+0x6f8u,0);net.p16(o+0x6fau,0);
        net.p32(o+8u,0x12u);net.p32(o+4u,0x18u);net.p32(o+0x550u,6u);net.p32(o+0x704u,0xdu);
        for(std::uint32_t i=0;i<0x101u;++i)net.p8(o+0x5f4u+i,0);
        net.p16(o+0x6f6u,0);
        eax=o;return true;}
    case 0x48e200u:{const std::uint32_t o=ecx;   // a menu's enabled item count: [+4] minus the items (linked from +8 by +5DC) whose +4 is clear (thiscall)
        const std::int32_t n=std::int32_t(net.u32(o+4u));
        std::uint32_t off=0;
        for(std::int32_t i=0;i<n;++i){
            std::uint32_t it=net.u32(o+8u);
            for(std::int32_t k=0;it&&k!=i;++k)it=net.u32(it+0x5dcu);
            if(!net.u32(it+4u))++off;}
        eax=std::uint32_t(n)-off;return true;}
    case 0x4ed7c0u:{const std::uint32_t o=ecx;   // a list's count [+0] minus the hidden items (+8 clear) among the first min([+4], [+0]) (linked from +8 by +174) (thiscall)
        const std::int32_t n=std::int32_t(net.u32(o+4u));
        std::uint32_t off=0;
        for(std::int32_t i=0;i<n&&i<std::int32_t(net.u32(o));++i){
            std::uint32_t it=net.u32(o+8u);
            for(std::int32_t k=0;it&&k!=i;++k)it=net.u32(it+0x174u);
            if(!net.u32(it+8u))++off;}
        eax=net.u32(o)-off;return true;}
    case 0x4ed8d0u:{const std::uint32_t o=ecx;   // a list's selection [+0] = the first item shown (+8) and enabled (+C); EAX = that item, else [+4] (thiscall)
        const auto item=[&](std::int32_t i){std::uint32_t it=net.u32(o+8u);for(std::int32_t k=0;it&&k!=i;++k)it=net.u32(it+0x174u);return it;};
        eax=net.u32(o+4u);
        for(std::int32_t i=0;i<std::int32_t(net.u32(o+4u));++i){
            if(!net.u32(item(i)+8u)){eax=net.u32(o+4u);continue;}
            const std::uint32_t it=item(i);
            if(net.u32(it+0xcu)){net.p32(o,std::uint32_t(i));eax=it;return true;}
            eax=net.u32(o+4u);}
        return true;}
    case 0x445fe0u:{const std::uint32_t o=ecx;   // a choice counter set: range a0..a1 (+0 / +4), current a0 (+8), span +C, wrap a2 (+10), step a3 (+14) (thiscall, ret 0x10)
        net.p32(o+4u,a(1));net.p32(o,a(0));net.p32(o+8u,a(0));
        net.p32(o+0xcu,a(1)-a(0));net.p8(o+0x10u,a(2));net.p32(o+0x14u,a(3));
        eax=((a(1)-a(0))&0xffffff00u)|(a(2)&0xffu);return true;}
    case 0x446010u:{const std::uint32_t o=ecx;   // the counter's next value (wrapping when +10 is set), with the move sound 4249F0(1) (thiscall)
        if(std::int32_t(net.u32(o+8u))<std::int32_t(net.u32(o)+net.u32(o+0xcu))){net.p32(o+8u,net.u32(o+8u)+1u);eax=net.call(0x4249f0u,{1u});return true;}
        if(net.u8(o+0x10u)){net.p32(o+8u,net.u32(o));eax=net.call(0x4249f0u,{1u});return true;}
        eax=(net.u32(o+8u)&0xffffff00u)|net.u8(o+0x10u);return true;}
    case 0x446050u:{const std::uint32_t o=ecx;   // the counter's previous value (wrapping to +4 when +10 is set), with the move sound 4249F0(1) (thiscall)
        if(std::int32_t(net.u32(o+8u))>std::int32_t(net.u32(o))){net.p32(o+8u,net.u32(o+8u)-1u);eax=net.call(0x4249f0u,{1u});return true;}
        if(net.u8(o+0x10u)){net.p32(o+8u,net.u32(o+4u));eax=net.call(0x4249f0u,{1u});return true;}
        eax=(net.u32(o+8u)&0xffffff00u)|net.u8(o+0x10u);return true;}
    case 0x446090u:{const std::uint32_t o=ecx;   // the counter's arrows at (a0, a1) a2 apart: left when above the minimum, right when below the maximum (42D280(0x3004A, x - 0xC, y + 3, side, step as a float, -1)) (thiscall, ret 0xc)
        const auto step=[&]{const float f=float(std::int32_t(net.u32(o+0x14u)));std::uint32_t b;std::memcpy(&b,&f,4);return b;};
        if(std::int32_t(net.u32(o+8u))>std::int32_t(net.u32(o)))net.call(0x42d280u,{0x3004au,a(0)-0xcu,a(1)+3u,0,step(),0xffffffffu});
        if(std::int32_t(net.u32(o+8u))<std::int32_t(net.u32(o+4u)))eax=net.call(0x42d280u,{0x3004au,a(0)+a(2)-0xcu,a(1)+3u,1u,step(),0xffffffffu});
        else eax=net.u32(o+8u);
        return true;}
    case 0x446100u:{const std::uint32_t o=ecx;   // the counter set to minimum + a0 when 0 <= a0 <= the span (thiscall, ret 4)
        if(std::int32_t(a(0))>=0&&std::int32_t(a(0))<=std::int32_t(net.u32(o+0xcu)))net.p32(o+8u,net.u32(o)+a(0));
        eax=a(0);return true;}
    case 0x468f20u:{const std::uint32_t o=ecx;   // the text box closed: +554 / +4C rows destroyed (465250), 468E00, +708 / [95AF38] cleared; a pending keyboard request ([64C838]: the record [8606D4 + i * 4] whose +3C matches 59672C) completed (+5 = 1, [64C838] = -1) (thiscall)
        net.call(0x465250u,{},o+0x554u);
        net.call(0x468e00u,{},o);
        net.call(0x465250u,{},o+0x4cu);
        net.p32(o+0x708u,0);net.p32(0x95af38u,0);
        const std::uint32_t k=net.u32(0x64c838u);
        eax=k;
        if(k==0xffffffffu)return true;
        const std::uint32_t p=net.u32(0x8606d4u+k*4u);
        eax=p;
        for(std::uint32_t i=0;i<0x10u;i+=4u)if(net.u32(p+0x3cu+i)!=net.u32(0x59672cu+i))return true;
        net.p8(p+5u,1u);net.p32(0x64c838u,0xffffffffu);
        return true;}
    case 0x4af500u:eax=net.u32(0x842110u);translated_note_st0(eax);return true;   // ST0 = [842110] (float)
    case 0x4b5fd0u:eax=(net.u8(0x79fb4eu)&3u)==2u?net.u32(net.u32(0x799ca0u)+0x1cu):0u;return true;   // the event car's +1C when the slot 79FB4E is in state 2, else 0
    case 0x4c5110u:net.p8(0x84a9fdu,0);return true;   // EAX left as it was   ; [84A9FD] = 0
    case 0x4ed930u:{const std::uint32_t o=ecx;   // a list's selection set to a0 when the current one (+0) is valid (-1 < it < +4); AL = done (thiscall, ret 4)
        const std::int32_t cur=std::int32_t(net.u32(o));
        if(cur<std::int32_t(net.u32(o+4u))&&cur>-1){net.p32(o,a(0));eax=(a(0)&0xffffff00u)|1u;return true;}
        eax=std::uint32_t(cur)&0xffffff00u;return true;}
    case 0x4536c0u:{   // a0 masked by the course record's flags (7D6770 + i * 0x10, i = 47F110(); else 7D6780) (cdecl)
        const std::uint32_t i=net.call(0x47f110u,{});
        eax=net.u32(std::int32_t(i)>=0?0x7d6770u+(i<<4):0x7d6780u)&a(0);return true;}
    case 0x582c40u:{   // CRT _allmul: (a1:a0) * (a3:a2), EDX:EAX (stdcall)
        const std::uint64_t x=std::uint64_t(a(0))|std::uint64_t(a(1))<<32,y=std::uint64_t(a(2))|std::uint64_t(a(3))<<32;
        const std::uint64_t r=x*y;
        eax=std::uint32_t(r);translated_service_edx(std::uint32_t(r>>32));return true;}
    // ---- the lobby's Demonware record classes, reached through their vtables (serialize / deserialize / delete) ----
    case 0x4302e0u:case 0x4323f0u:case 0x4328c0u:case 0x437ad0u:case 0x437b80u:case 0x437da0u:{const std::uint32_t o=ecx;   // deleting destructors: the destructor (430300 / 432490 thiscall, 4328E0 / 435990 / 433210 stdcall, 432A00 thiscall), then freed when a0 & 1 (operator delete for 4302E0, bdFree otherwise) (thiscall, ret 4)
        switch(pc){
        case 0x4302e0u:net.call(0x430300u,{},o);break;
        case 0x4323f0u:net.call(0x432490u,{},o);break;
        case 0x4328c0u:net.call(0x4328e0u,{o});break;
        case 0x437ad0u:net.call(0x435990u,{o});break;
        case 0x437b80u:net.call(0x432a00u,{},o);break;
        default:net.call(0x433210u,{o});break;}
        if(a(0)&1u)net.call(pc==0x4302e0u?0x5801a7u:0x523200u,{o});
        eax=o;return true;}
    case 0x4323a0u:   // the bit stream (ECX) reads a 64-bit value into a0: tag 0xA (523580) then 64 bits (523300); AL = read (thiscall, ret 4)
        eax=(net.call(0x523580u,{0xau},ecx)&0xffu)&&(net.call(0x523300u,{a(0),0x40u},ecx)&0xffu)?1u:0u;return true;
    case 0x4324a0u:{N::Frame L(net,8);const std::uint32_t o=ecx,s=a(0);   // a leaderboard row written to the bit stream a0: its base (527BE0), the six values +70..+84 (tag 8 + 32 bits) and, when +90 is set, the 64-bit +88 (tag 9) (thiscall, ret 4)
        eax=net.call(0x527be0u,{s},o);
        for(std::uint32_t at=0x70u;at<=0x84u;at+=4u){net.call(0x523cd0u,{8u},s);net.p32(L(0),net.u32(o+at));eax=net.call(0x5236e0u,{L(0),0x20u},s);}
        if(net.u8(o+0x90u)){net.call(0x523cd0u,{9u},s);net.p32(L(0),net.u32(o+0x88u));net.p32(L(4),net.u32(o+0x8cu));eax=net.call(0x5236e0u,{L(0),0x40u},s);}
        return true;}
    case 0x4325b0u:{N::Frame L(net,4);const std::uint32_t s=a(0);   // a 32-bit value (tag 7) read from the bit stream a0 (a counted reference, released here) into *a1; AL = read (stdcall)
        net.p32(L(0),0);
        bool ok=(net.call(0x523580u,{7u},s)&0xffu)&&(net.call(0x523300u,{L(0),0x20u},s)&0xffu);
        if(ok)net.p32(a(1),net.u32(L(0)));
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x432640u:{const std::uint32_t o=ecx,s=a(0);   // a leaderboard row read from the bit stream a0 (counted, released): the 64-bit ids +98 / +10 / +68 (tag 0xA), the name +A0 (52B9F0, 64), the six values +70..+84 (4325B0) and, when +90 is set, the 64-bit +88 (tag 9); AL = all read (thiscall, ret 4)
        const auto u64=[&](std::uint32_t at,std::uint32_t tag){return (net.call(0x523580u,{tag},s)&0xffu)&&(net.call(0x523300u,{at,0x40u},s)&0xffu);};
        const auto held=[&]{if(s)net.p32(s+4u,net.u32(s+4u)+1u);return s;};
        bool ok=u64(o+0x98u,0xau)&&u64(o+0x10u,0xau)&&u64(o+0x68u,0xau)&&(net.call(0x52b9f0u,{o+0xa0u,0x40u},s)&0xffu);
        for(std::uint32_t at=0x70u;ok&&at<=0x84u;at+=4u)ok=net.call(0x4325b0u,{held(),o+at})&0xffu;
        if(ok&&net.u8(o+0x90u))ok=u64(o+0x88u,9u);
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x432940u:case 0x437dc0u:{const std::uint32_t o=ecx,cnt=a(0),s=a(1);   // a result holder's a0 rows read from the bit stream a1 (counted, released) by their +8 methods: 432940 after its base (527E60(a0, stream), count +8, 0xE8-byte rows from +10), 437DC0 (count +4, 0x80-byte rows from +8); AL = all read (thiscall, ret 8)
        const auto held=[&]{if(s)net.p32(s+4u,net.u32(s+4u)+1u);return s;};
        const bool base=pc==0x432940u;
        bool ok=true;
        if(base)ok=net.call(0x527e60u,{cnt,held()},o)&0xffu;
        if(cnt){
            net.p32(o+(base?8u:4u),cnt);
            for(std::uint32_t i=0;i<cnt&&ok;++i){const std::uint32_t row=o+(base?0x10u+i*0xe8u:8u+i*0x80u);ok=net.vcall(row,8u,{held()})&0xffu;}}
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=ok?1u:0u;return true;}
    case 0x432a10u:{N::Frame L(net,8);const std::uint32_t o=ecx,s=a(0);   // a board request written to the bit stream a0: its base (527D70), +C (tag 8, 32 bits), the 64-bit +10 (tag 0xA), the byte +18 (tag 8, 32 bits) (thiscall, ret 4)
        net.call(0x527d70u,{s},o);
        net.call(0x523cd0u,{8u},s);net.p32(L(0),net.u32(o+0xcu));net.call(0x5236e0u,{L(0),0x20u},s);
        net.call(0x523cd0u,{0xau},s);net.p32(L(0),net.u32(o+0x10u));net.p32(L(4),net.u32(o+0x14u));net.call(0x5236e0u,{L(0),0x40u},s);
        net.call(0x523cd0u,{8u},s);net.p32(L(0),net.u8(o+0x18u));eax=net.call(0x5236e0u,{L(0),0x20u},s);
        return true;}
    case 0x437af0u:{const std::uint32_t o=ecx,s=a(1);   // the stats holder read from the bit stream a1 (counted, released) when a0 > 0: its +4 member's +8 method, the result in +84; AL = +84 (thiscall, ret 8)
        if(a(0)){if(s)net.p32(s+4u,net.u32(s+4u)+1u);net.p8(o+0x84u,net.vcall(o+4u,8u,{s}));}
        const std::uint8_t r=net.u8(o+0x84u);
        if(s){net.p32(s+4u,net.u32(s+4u)-1u);if(!net.u32(s+4u))net.vcall(s,0,{1u});}
        eax=r;return true;}
    case 0x437ba0u:{N::Frame L(net,4);const std::uint32_t o=ecx,s=a(0);   // the stats record written to the bit stream a0: its base (527D70) and the 13 values +C..+3C (tag 7, 32 bits) (thiscall, ret 4)
        net.call(0x527d70u,{s},o);
        for(std::uint32_t at=0xcu;at<=0x3cu;at+=4u){net.call(0x523cd0u,{7u},s);net.p32(L(0),net.u32(o+at));eax=net.call(0x5236e0u,{L(0),0x20u},s);}
        return true;}
    case 0x4f1a90u:eax=net.named_value(a(0),a(1),true);return true;    // a named entry's offset (sorted table a1 by hash, else the name lists 84D91C / 84D95C) (cdecl)
    case 0x4f1ba0u:eax=net.named_value(a(0),a(1),false);return true;   // a named entry's value (the same lookup) (cdecl)
    case 0x4857c0u:   // the camera view 0x1A reset (renderer side): the game's native service, as for the frontend (native_runtime)
        if(c.camera_reset_4857c0)c.camera_reset_4857c0();else outrun::driving::service_hole("network_native","c.camera_reset_4857c0");
        eax=0;return true;
    case 0x493920u:{const std::uint32_t o=ecx,box=o+0x101cu,menu=o+0x34u;   // the network menu's tick (vtable): once closed (+22CD) state 4 leaves to the lobby (7D68D8 = 0x16, 454140(owner's 564C90, 0)); otherwise the title box ticked (+8), rows 5 / 7 disabled for the choices 0x11A (+A28) / 0x18F, 0x18E (+A50) (48DD20, else 48DD50), the box height from the row count (48E200, 48CAC0), then the input (slot 0x14(1)): 0 confirm (when asked +22CC: the choices saved to 8360D8.. (4461C0), 48F950, state 4, 4931A0; else ask), 1 back (state 2, 4931A0), 2 / 4 up / down (wrapping through the question, 48DC10 / 48DC60 / 4F1CE0), 3 / 5 the row's choice left / right (446190 / 446150; the region / mode lists refreshed for rows 4 / 6) (thiscall)
        if(net.u8(o+0x22cdu)){
            eax=net.u32(o+0x22d0u);
            if(eax!=4u)return true;
            net.p32(0x7d68d8u,0x16u);
            net.call(0x454140u,{net.call(0x564c90u,{},net.owner()),0});
            eax=0;return true;}
        net.vcall(box,8u);
        if(net.call(0x4461d0u,{},o+0xa28u)==0x11au)net.call(0x48dd20u,{5u},menu);else net.call(0x48dd50u,{5u},menu);
        if(net.call(0x4461d0u,{},o+0xa50u)==0x18fu||net.call(0x4461d0u,{},o+0xa50u)==0x18eu)net.call(0x48dd20u,{7u},menu);else net.call(0x48dd50u,{7u},menu);
        {const std::uint32_t rows=net.call(0x48e200u,{},menu)+1u;
         net.call(0x48cac0u,{std::uint32_t(std::int32_t(float(std::int32_t(rows))*net.f32(0x628074u)))},box);}
        const auto ask=[&]{net.p8(o+0x4fu,1u);net.p8(o+0x22ccu,1u);};
        const auto settle=[&](std::uint32_t pc,std::uint32_t arg){net.p8(o+0x4fu,0);net.call(pc,{arg},menu);net.p8(o+0x22ccu,0);};
        eax=0;
        const std::uint32_t input=net.vcall(o,0x14u,{1u});
        switch(input){
        case 0:
            if(net.u8(o+0x22ccu)){
                for(std::uint32_t j=0;j<10u;++j)net.p32(0x8360d8u+j*4u,net.call(0x4461c0u,{},o+0x9d8u+j*0x14u));
                net.call(0x48f950u,{},0x659930u);
                net.p32(o+0x22d0u,4u);net.call(0x4931a0u,{},o);}
            else{ask();net.p32(o+0x22d0u,0);}
            break;
        case 1:net.p32(o+0x22d0u,2u);net.call(0x4931a0u,{},o);break;
        case 2:{
            const bool asked=net.u8(o+0x22ccu);
            if(std::int32_t(net.u32(menu))>0&&!asked)settle(0x48dc10u,1u);
            else if(asked)settle(0x4f1ce0u,net.u32(o+0x38u)-1u);
            else ask();
            break;}
        case 4:{
            const bool last=net.u32(menu)==net.u32(o+0x38u)-1u,asked=net.u8(o+0x22ccu);
            if(asked)settle(0x4f1ce0u,0);
            else if(last)ask();
            else{net.call(0x48dc60u,{1u},menu);net.p8(o+0x4fu,0);}
            break;}
        case 3:case 5:{
            if(net.u8(o+0x22ccu))break;
            net.call(input==3u?0x446190u:0x446150u,{},o+(net.u32(menu)+0x7eu)*0x14u);
            const std::uint32_t sel=net.u32(menu);
            net.p8(o+0x1018u,1u);
            if(sel==4u)net.call(0x4935a0u,{},o);
            else if(sel==6u)net.call(0x493640u,{},o);
            break;}
        default:break;}
        return true;}
    case 0x449580u:case 0x449860u:{   // x87 getters with native ports (race_translated_x87.inc): run as translated callers reach them (no module, the x87 entry), ST0 = the result
        const TranslatedModule none{};
        const PcRaceService service=[&](const PcRaceCall& q){
            return net.call_list(q.pc,std::vector<std::uint32_t>(q.args.begin(),q.args.begin()+std::min<std::size_t>(q.argc,q.args.size())),q.ecx);};
        eax=translated_call_list(s.memory,service,none,pc,TranslatedRegisters{0,ecx,0,0,0,0},std::vector<std::uint32_t>(args,args+n));
        return true;}
    case 0x494690u:{const std::uint32_t o=ecx;   // destructor of the service's request list: +18 (4943D0), +8 (45AAA0) (thiscall)
        net.call(0x4943d0u,{},o+0x18u);
        eax=net.call(0x45aaa0u,{},o+8u);return true;}
    // ---- callees no shipped set carried (tail-jump destructors, LibTomCrypt, bd bit fields, Vorbis) ----
    case 0x430300u:net.p32(ecx,0x6270f0u);eax=net.call(0x48d8a0u,{},ecx);return true;   // destructor: vtable 6270F0, then the base 48D8A0 (tail jump)
    case 0x432a00u:eax=net.call(0x527dd0u,{},ecx);return true;   // destructor: the base 527DD0 (tail jump)
    case 0x4316a0u:eax=net.call(0x5272c0u,{},ecx);return true;   // destructor: the base 5272C0 (tail jump)
    case 0x580070u:{const std::uint32_t h=a(0);   // LibTomCrypt hmac/hash state released: its hash +0 checked (57F1F0), then the descriptor's +28 done(state +110); its error else 0 (cdecl)
        if(!h)net.call(0x536d60u,{0x735710u,0x7356f4u,0x22u});
        if((eax=net.call(0x57f1f0u,{net.u32(h)})))return true;
        net.call(net.u32(0x85f0f8u+net.u32(h)*0x4cu),{h+0x110u});
        eax=0;return true;}
    case 0x58e790u:net.p32(ecx,0);net.p32(ecx+4u,net.u32(a(0)));eax=ecx;return true;   // a bit set {0, *a0} (thiscall, ret 4)
    case 0x58e7b0u:{const std::uint32_t o=ecx,from=a(0),key=o+4u;   // a bit set merged with the key a0: the same epoch (5663F0) -> the bit of their distance (5663D0, < 32) set after shifting, *a0 copied, 1 (or 2 when 32+ apart: reset to 1); an older key -> its bit set (-1) or already set (0), -2 when 32+ behind (thiscall, ret 4)
        N::Frame L(net,4);
        if(net.call(0x5663f0u,{key},from)&0xffu){
            net.call(0x5663d0u,{L(0),key},from);
            const std::uint32_t d=net.call(0x48c360u,{},L(0));
            if(d<0x20u){net.p32(o,(net.u32(o)<<d)|1u);net.p32(key,net.u32(from));eax=1u;return true;}
            net.p32(key,net.u32(from));net.p32(o,1u);eax=2u;return true;}
        net.call(0x5663d0u,{L(0),from},key);
        const std::uint32_t d=net.call(0x48c360u,{},L(0));
        if(d>=0x20u){eax=0xfffffffeu;return true;}
        const std::uint32_t bit=1u<<d;
        if(net.u32(o)&bit){eax=0;return true;}
        net.p32(o,net.u32(o)|bit);eax=0xffffffffu;return true;}
    case 0x58f520u:{const std::uint32_t b=a(0);std::uint32_t bits=a(1);   // oggpack_read(b, bits): up to 32 bits LSB first from the packet buffer (+0 bytes, +4 bit, +C pointer, +10 storage); -1 past the end (cdecl)
        const std::uint32_t mask=net.u32(0x61e548u+bits*4u),endbit=net.u32(b+4u);
        bits+=endbit;
        std::uint32_t r;
        if(std::int32_t(net.u32(b)+4u)>=std::int32_t(net.u32(b+0x10u))&&std::int32_t(net.u32(b)*8u+bits)>std::int32_t(net.u32(b+0x10u)*8u))r=0xffffffffu;
        else{
            const std::uint32_t p=net.u32(b+0xcu);
            r=net.u8(p)>>endbit;
            if(std::int32_t(bits)>8){r|=std::uint32_t(net.u8(p+1u))<<(8u-endbit);
                if(std::int32_t(bits)>16){r|=std::uint32_t(net.u8(p+2u))<<(16u-endbit);
                    if(std::int32_t(bits)>24){r|=std::uint32_t(net.u8(p+3u))<<(24u-endbit);
                        if(std::int32_t(bits)>32&&endbit)r|=std::uint32_t(net.u8(p+4u))<<(32u-endbit);}}}
            r&=mask;}
        const std::int32_t bytes=std::int32_t(bits)/8;
        net.p32(b+0xcu,net.u32(b+0xcu)+std::uint32_t(bytes));
        net.p32(b,net.u32(b)+std::uint32_t(bytes));
        net.p32(b+4u,bits&7u);
        eax=r;return true;}
    case 0x551bd0u:{const std::uint32_t book=a(0),out=a(1),pb=a(2);   // vorbis_book_decodev_set(book, out, b, n): n values as whole codebook vectors (5517E0 entry, +10 values, +0 dimensions); -1 on a bad code (cdecl)
        for(std::int32_t i=0;i<std::int32_t(a(3));){
            const std::uint32_t e=net.call(0x5517e0u,{book,pb});
            if(e==0xffffffffu){eax=0xffffffffu;return true;}
            const std::uint32_t t=net.u32(book+0x10u)+net.u32(book)*e*4u;
            for(std::int32_t j=0;j<std::int32_t(net.u32(book));++j)net.p32(out+std::uint32_t(i++)*4u,net.u32(t+std::uint32_t(j)*4u));}
        eax=0;return true;}
    case 0x5589b0u:{const std::int32_t y1=std::int32_t(ecx),x0=std::int32_t(a(0)),x1=std::int32_t(a(1)),y0=std::int32_t(a(2));const std::uint32_t d=a(3);   // Vorbis floor1 render_line(x0, x1, y0, y1 = ECX, d): d[x] *= FLOOR1_fromdB [732978 + y * 4] along the Bresenham line
        const std::int32_t dy=y1-y0,adx=x1-x0,base=dy/adx,sy=dy<0?base-1:base+1;
        std::int32_t ady=(dy<0?-dy:dy)-std::abs(base*adx);
        std::int32_t x=x0,y=y0,err=0;
        const auto mul=[&](std::int32_t at){const float v=float(double(net.f32(0x732978u+std::uint32_t(y)*4u))*double(net.f32(d+std::uint32_t(at)*4u)));net.pf(d+std::uint32_t(at)*4u,v);};
        mul(x);
        for(++x;x<x1;++x){err+=ady;if(err>=adx){err-=adx;y+=sy;}else y+=base;mul(x);}
        eax=0;return true;}
    case 0x494140u:{const std::uint32_t o=ecx;   // the ranking upload of a race row a0 (record table 65F0C0): the row's fields +1DB24..+1DB3C = a0..a6, the score +13D44 = a7 (-1: a8 when negative, else 0x43C920 - a8 within 0..0x43C920); a row 0xE7+ (no board) only sends the next request (493FC0(1), +13D34 / +14 cleared), else the table reset (4940D0) and the board read around the own user (437110(2, row, [98AB20], [98AB24], 0, 1) on 98A708) (thiscall, ret 0x24)
        std::uint32_t score=a(7);
        if(score==0xffffffffu){
            const std::int32_t t=std::int32_t(a(8));
            if(t<0)score=std::uint32_t(t);
            else{const std::int32_t v=0x43c920-t;score=v>=0x43c920?0x43c920u:v<0?0u:std::uint32_t(v);}}
        net.p32(o+0x1db28u,a(1));net.p32(o+0x1db2cu,a(2));net.p32(o+0x1db30u,a(3));
        net.p32(o+0x1db34u,a(4));net.p32(o+0x1db38u,a(5));net.p32(o+0x1db24u,a(0));
        net.p32(o+0x1db3cu,a(6));net.p32(o+0x13d44u,score);
        if(std::int32_t(a(0))>=0xe7){net.p8(o+0x13d34u,0);net.p32(o+0x14u,0);eax=net.call(0x493fc0u,{1u},o);return true;}
        net.call(0x4940d0u,{},o);
        net.p8(o+0x13d34u,1u);
        eax=net.call(0x437110u,{2u,net.u32(o+0x1db24u),net.u32(0x98ab20u),net.u32(0x98ab24u),0,1u},0x98a708u);return true;}
    case 0x58f450u:{const std::uint32_t b=a(0),bits=a(1);   // oggpack_look(b, bits): the next bits LSB first without moving (+0 bytes, +4 bit, +C pointer, +10 storage); -1 past the end (cdecl)
        const std::uint32_t mask=net.u32(0x61e548u+bits*4u),endbit=net.u32(b+4u),total=bits+endbit;
        if(std::int32_t(net.u32(b)+4u)>=std::int32_t(net.u32(b+0x10u))&&std::int32_t(total+net.u32(b)*8u)>std::int32_t(net.u32(b+0x10u)*8u)){eax=0xffffffffu;return true;}
        const std::uint32_t p=net.u32(b+0xcu);
        std::uint32_t r=net.u8(p)>>(endbit&31u);
        if(std::int32_t(total)>8){r|=std::uint32_t(net.u8(p+1u))<<((8u-endbit)&31u);
            if(std::int32_t(total)>16){r|=std::uint32_t(net.u8(p+2u))<<((16u-endbit)&31u);
                if(std::int32_t(total)>24){r|=std::uint32_t(net.u8(p+3u))<<((24u-endbit)&31u);
                    if(std::int32_t(total)>32&&endbit)r|=std::uint32_t(net.u8(p+4u))<<((32u-endbit)&31u);}}}
        eax=r&mask;return true;}
    case 0x58f4f0u:{const std::uint32_t b=a(0);   // oggpack_adv(b, bits): the bit position moved on (cdecl)
        const std::int32_t at=std::int32_t(a(1)+net.u32(b+4u)),bytes=at/8;
        net.p32(b+0xcu,net.u32(b+0xcu)+std::uint32_t(bytes));
        net.p32(b+4u,std::uint32_t(at)&7u);
        net.p32(b,net.u32(b)+std::uint32_t(bytes));
        eax=std::uint32_t(bytes);return true;}
    case 0x5517e0u:{const std::uint32_t book=a(0),b=a(1);   // decode_packed_entry_number(book, b): the next Huffman entry (first table +20 over +24 bits, else a binary search of the bit-reversed code list +14 over +8 entries, lengths +1C, +28 bits at most); -1 on a bad code (cdecl)
        std::int32_t read=std::int32_t(net.u32(book+0x28u));
        std::int32_t lo,hi;
        std::int32_t lok=std::int32_t(net.call(0x58f450u,{b,net.u32(book+0x24u)}));
        if(lok>=0){
            const std::int32_t entry=std::int32_t(net.u32(net.u32(book+0x20u)+std::uint32_t(lok)*4u));
            if(entry>=0){
                net.call(0x58f4f0u,{b,std::uint32_t(std::int32_t(std::int8_t(net.u8(net.u32(book+0x1cu)+std::uint32_t(entry)-1u))))});
                eax=std::uint32_t(entry-1);return true;}
            lo=(entry>>15)&0x7fff;hi=std::int32_t(net.u32(book+8u))-(entry&0x7fff);
        }else{lo=0;hi=std::int32_t(net.u32(book+8u));}
        lok=std::int32_t(net.call(0x58f450u,{b,std::uint32_t(read)}));
        while(lok<0&&read>1){--read;lok=std::int32_t(net.call(0x58f450u,{b,std::uint32_t(read)}));}
        if(lok<0){eax=0xffffffffu;return true;}
        std::uint32_t t=std::uint32_t(lok);   // 551770: the 32 bits reversed
        t=(t>>16)|(t<<16);t=((t>>8)&0x00ff00ffu)|((t<<8)&0xff00ff00u);t=((t>>4)&0x0f0f0f0fu)|((t<<4)&0xf0f0f0f0u);
        t=((t>>2)&0x33333333u)|((t<<2)&0xccccccccu);t=((t>>1)&0x55555555u)|((t<<1)&0xaaaaaaaau);
        while(hi-lo>1){const std::int32_t p=(hi-lo)>>1;
            if(t<net.u32(net.u32(book+0x14u)+std::uint32_t(lo+p)*4u))hi-=p;else lo+=p;}
        const std::int32_t len=std::int8_t(net.u8(net.u32(book+0x1cu)+std::uint32_t(lo)));
        if(len<=read){net.call(0x58f4f0u,{b,std::uint32_t(len)});eax=std::uint32_t(lo);return true;}
        net.call(0x58f4f0u,{b,std::uint32_t(read)});
        eax=0xffffffffu;return true;}
    case 0x5509a0u:{std::uint32_t v=a(0),n=0;while(v){v>>=1;++n;}eax=n;return true;}   // ilog(v): the bit count of v (cdecl)
    case 0x54bcb0u:{const std::uint32_t vb=a(0);   // _vorbis_block_alloc(vb, bytes): bytes (rounded to 8) from the block arena +44 (+48 used, +4C size); a full arena joins the reap chain +54 (+50 total) and a new one is allocated (cdecl)
        const std::uint32_t bytes=(a(1)+7u)&~7u;
        if(std::int32_t(net.u32(vb+0x48u)+bytes)>std::int32_t(net.u32(vb+0x4cu))){
            if(net.u32(vb+0x44u)){
                const std::uint32_t link=net.call(0x580253u,{8u});
                net.p32(vb+0x50u,net.u32(vb+0x50u)+net.u32(vb+0x48u));
                net.p32(link+4u,net.u32(vb+0x54u));
                net.p32(link,net.u32(vb+0x44u));
                net.p32(vb+0x54u,link);}
            net.p32(vb+0x4cu,bytes);
            net.p32(vb+0x44u,net.call(0x580253u,{bytes}));
            net.p32(vb+0x48u,0);}
        const std::uint32_t at=net.u32(vb+0x44u)+net.u32(vb+0x48u);
        net.p32(vb+0x48u,net.u32(vb+0x48u)+bytes);
        eax=at;return true;}
    case 0x433270u:{const std::uint32_t o=ecx;   // 433270(ECX): a ping packet cleared: words +0 / +48 / +D0 / +158 / +1E0 / +264.. / +266 / +268 / +26A = 0, port +248 = 0xA1EF, buffer +29C = +2AC (0x518 bytes, +2A0 / +2A8 = 0), vtable 627C48, +7E8 = 0
        net.p16(o,0);net.p16(o+0x48u,0);net.p16(o+0xd0u,0);net.p16(o+0x158u,0);net.p16(o+0x1e0u,0);
        net.p16(o+0x248u,0xa1efu);
        net.p16(o+0x264u,0);net.p16(o+0x266u,0);net.p16(o+0x268u,0);net.p16(o+0x26au,0);
        net.p32(o+0x2a4u,0x518u);net.p32(o+0x29cu,o+0x2acu);net.p32(o+0x2a8u,0);net.p32(o+0x2a0u,0);net.p32(o+0x298u,0x627c48u);net.p32(o+0x7e8u,0);
        eax=o;return true;}
    case 0x491ca0u:net.event_base_48f910(ecx);net.p32(ecx,0x5c1c18u);net.p32(ecx+0x14u,0);eax=ecx;return true;   // 491CA0(ECX): the 48F910 base, vtable 5C1C18, state +14 = 0
#undef OR2_BD_ASSERT
