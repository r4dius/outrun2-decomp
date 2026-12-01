// race_translated_x87.inc (included by race_translated.cpp): the x87-returning callees that
// translated code reaches outside its module (translated_returns_st0), implemented natively
// on the caller's CPU: their stack and register arguments, their side effects, their nested
// calls (through the module's external handler) and their result pushed on the x87 stack as
// the original `ret` leaves it. A getter whose memory the module does not map is left to the
// services (false).
using xv=driving::x87_value_t;
// OR2_X87_GETTERS=0: the getters left to the services (a check against the old behaviour).
bool x87_getters_on(){static const bool on=[]{const char* e=std::getenv("OR2_X87_GETTERS");return !e||std::strcmp(e,"0")!=0;}();return on;}
bool x87_getter_native(std::uint32_t pc){
    switch(pc){
    case 0x401070u:case 0x48caf0u:case 0x449e30u:case 0x4505f0u:case 0x4523b0u:case 0x45d0e0u:case 0x44c670u:
    case 0x518110u:case 0x4ad1e0u:case 0x4f6590u:case 0x505360u:case 0x520960u:case 0x477220u:case 0x46d220u:
    case 0x46c570u:case 0x4182d0u:case 0x4494d0u:case 0x449580u:case 0x454fc0u:case 0x4e0a70u:case 0x449340u:
    case 0x54fbd0u:case 0x54fca0u:case 0x43f2f0u:case 0x449e70u:case 0x449860u:case 0x46e380u:case 0x479ba0u:
    case 0x479d90u:case 0x522c20u:case 0x48b970u:case 0x582e70u:case 0x58db7bu:case 0x58118eu:case 0x585f45u:
    case 0x585fcau:case 0x5813bbu:case 0x58cdf0u:
        return true;
    default:return false;
    }
}
xv x87_hypot_sign_54fbd0(xv a,xv b,bool variant_54fca0);
bool x87_getter(Session& s,or2x86::Cpu& c,std::uint32_t target){
    auto& m=*s.memory;
    using driving::x87_add;using driving::x87_sub;using driving::x87_mul;using driving::x87_div;using driving::x87_sqrt_op;
    auto A=[&](unsigned n){return translated_arg(c,n);};
    auto Af=[&](unsigned n){const std::uint32_t u=A(n);float f;std::memcpy(&f,&u,4);return f;};
    auto mapped=[&](std::uint32_t a,std::uint32_t n=4u){return m.mapped(a,n);};
    auto done=[&](std::uint32_t esp0,xv r){c.esp=esp0+4u;c.fpu.push(r);return true;};
    auto pop=[&]{const xv v=c.fpu.st(0);c.fpu.pop();return v;};
    // A nested cdecl / stdcall call through the module (the callee pops its return address).
    auto call=[&](std::uint32_t pc,std::initializer_list<std::uint32_t> args){
        const std::uint32_t sp=c.esp;
        for(auto it=args.end();it!=args.begin();){--it;c.esp-=4u;or2x86::st32(c,c.esp,*it);}
        c.esp-=4u;or2x86::st32(c,c.esp,ReturnSentinel);
        c.external(c,pc);
        c.esp=sp;return c.eax;};
    auto fbits=[](float f){std::uint32_t u;std::memcpy(&u,&f,4);return u;};
    const std::uint32_t esp0=c.esp;
    switch(target){
    // Table and field reads.
    case 0x401070u:return done(esp0,xv(m.f32(0x62806cu)));
    case 0x48caf0u:return done(esp0,xv(std::int32_t(m.u32(c.ecx+0x12acu))));
    case 0x449e30u:{   // 449E30: the counter delta 7D2690 - 7D26A0 * [7D2688] * [628098] (seconds)
        if(!mapped(0x7d2688u,0x20u))return false;
        auto f64=[&](std::uint32_t a){const std::uint64_t b=std::uint64_t(m.u32(a))|std::uint64_t(m.u32(a+4u))<<32;double d;std::memcpy(&d,&b,8);return d;};
        const std::uint64_t t0=std::uint64_t(m.u32(0x7d2690u))|std::uint64_t(m.u32(0x7d2694u))<<32;
        const std::uint64_t t1=std::uint64_t(m.u32(0x7d26a0u))|std::uint64_t(m.u32(0x7d26a4u))<<32;
        const std::uint64_t d=t0-t1;
        c.eax=std::uint32_t(d);c.ecx=std::uint32_t(d>>32);c.edx=m.u32(0x7d26a4u);
        return done(esp0,x87_mul(x87_mul(xv(double(std::int64_t(d))),xv(f64(0x7d2688u))),xv(f64(0x628098u))));}
    case 0x4505f0u:{const std::uint32_t a=0x7d3838u+A(0)*4u;if(!mapped(a))return false;c.eax=A(0);return done(esp0,xv(m.f32(a)));}
    case 0x4523b0u:{if(!mapped(0x638e9cu))return false;const std::uint32_t a=m.u32(0x638e9cu)*24u+0x5a4754u;if(!mapped(a))return false;
        c.eax=m.u32(0x638e9cu)*3u;return done(esp0,xv(m.f32(a)));}
    case 0x45d0e0u:if(!mapped(0x7f8abcu))return false;return done(esp0,xv(m.f32(0x7f8abcu)));
    case 0x44c670u:if(!mapped(0x7d3184u))return false;return done(esp0,xv(m.f32(0x7d3184u)));
    case 0x518110u:return done(esp0,xv(m.f32(0x628138u)));
    case 0x4ad1e0u:{const std::uint32_t a=A(0)+0xb68u;if(!mapped(a))return false;c.eax=A(0);return done(esp0,xv(m.f32(a)));}
    case 0x4f6590u:{const std::uint32_t i=std::uint32_t(std::int32_t(std::int8_t(A(0))))*3u,a=i*4u+0x5e0988u;if(!mapped(a))return false;c.eax=i;return done(esp0,xv(m.f32(a)));}
    case 0x505360u:{const std::uint32_t a=A(0)*4u+0x8514a4u;if(!mapped(a))return false;c.eax=A(0);return done(esp0,xv(m.f32(a)));}
    case 0x520960u:{std::int32_t i=std::int32_t(A(0));if(i<0)i=0;else if(i>0xff)i=0xff;c.eax=std::uint32_t(i);return done(esp0,xv(m.f32(std::uint32_t(i)*4u+0x5e9df0u)));}
    case 0x477220u:{if(!mapped(0x80fb0cu))return false;const std::uint32_t p=m.u32(0x80fb0cu);c.ecx=p;
        if(p&&!(m.f32(p+0x20u)==m.f32(0x619a34u)))return done(esp0,xv(m.f32(p+0x20u)));
        return done(esp0,xv(m.f32(0x62806cu)));}
    case 0x46d220u:{const std::uint32_t p=A(0);
        const std::int32_t v=std::int8_t(m.u8(p+0x36u))+std::int8_t(m.u8(p+0x35u))+std::int8_t(m.u8(p+0x34u));
        return done(esp0,x87_mul(xv(v),xv(m.f32(0x628194u))));}
    case 0x46c570u:{   // 46C570(i, scale): the LCG word 6A4E2C[i] advanced; its value * scale * [5B4324]
        const std::uint32_t a=A(0)*4u+0x6a4e2cu;if(!mapped(a))return false;
        const std::uint32_t v=(std::uint32_t(std::uint16_t(m.u16(a)*0x5e5u))+0x29u)&0xffffu;
        m.put32(a,v);c.eax=v;c.ecx=A(0);
        return done(esp0,x87_mul(x87_mul(xv(std::int32_t(v)),xv(Af(1))),xv(m.f32(0x5b4324u))));}
    case 0x4182d0u:{   // 4182D0 (EAX = the range record): the random 8A8CE8 advanced, its folded bits * +C - +10
        const std::uint32_t p=c.eax;if(!mapped(0x8a8ce8u))return false;
        const std::int32_t v=std::int32_t(m.u32(p+4u)*m.u32(0x8a8ce8u));
        m.put32(0x8a8ce8u,std::uint32_t(v));
        const std::uint32_t cc=m.u32(p+8u);
        const std::uint32_t d1=std::uint32_t(v>>1)&0x7fffffffu,d2=(d1>>1)&0x7fffffffu,d3=(d2>>1)&0x7fffffffu,d4=(d3>>1)&0x7fffffffu;
        const std::uint32_t d5=((d4>>1)&cc)&0x7fffffffu;
        const std::uint32_t a=(std::uint32_t(v>>16)&cc)+(d1&cc)+(d2&cc)+(d3&cc)+(d4&cc)+d5;
        c.eax=a;c.ecx=cc;
        return done(esp0,x87_sub(x87_mul(xv(m.f32(p+0xcu)),xv(std::int32_t(a))),xv(m.f32(p+0x10u))));}
    case 0x4494d0u:{   // 4494D0(a, b, t): the angle a brought within half a turn of b, lerped to b by t, wrapped
        const float c3=m.f32(0x6280c8u),c4=m.f32(0x5a29dcu),c6=m.f32(0x5a29d8u);
        float x1=Af(0);const float x2=Af(1),t=Af(2);
        const float d=x1-x2;
        if(d>c3)x1=x1-c4;else if(c6>d)x1=x1+c4;
        float r=(m.f32(0x62806cu)-t)*x1+x2*t;
        while(r>c3)r=r-c4;
        while(c6>r)r=r+c4;
        return done(esp0,xv(r));}
    case 0x449580u:{   // 449580(a, b, t): a and b wrapped, a + wrap(b - a) * t
        const float c3=m.f32(0x6280c8u),c4=m.f32(0x5a29dcu),c6=m.f32(0x5a29d8u);
        auto wrap=[&](float v){while(v>c3)v=v-c4;while(c6>v)v=v+c4;return v;};
        const float a=wrap(Af(0)),b=wrap(Af(1));
        const float d=wrap(b-a);
        return done(esp0,x87_add(x87_mul(xv(d),xv(Af(2))),xv(a)));}
    case 0x454fc0u:{   // 454FC0(curve, x): the cubic +0..+C at x - +10
        const std::uint32_t p=A(0);
        const float xd=float(std::int32_t(A(1)-m.u32(p+0x10u))),d2=xd*xd;
        xv r=x87_mul(x87_mul(xv(d2),xv(xd)),xv(m.f32(p)));
        r=x87_add(r,x87_mul(xv(d2),xv(m.f32(p+4u))));
        r=x87_add(r,x87_mul(xv(xd),xv(m.f32(p+8u))));
        c.eax=p;c.ecx=A(1)-m.u32(p+0x10u);
        return done(esp0,x87_add(r,xv(m.f32(p+0xcu))));}
    case 0x4e0a70u:{   // 4E0A70 (ECX = a ramp): +0 += +4, clamped at +8 in the step's direction
        const std::uint32_t o=c.ecx;
        const float step=m.f32(o+4u),a=m.f32(o)+step;
        m.putf(o,a);
        if(0.f>step){if(m.f32(o+8u)>a)m.put32(o,m.u32(o+8u));}
        else if(step>0.f&&a>m.f32(o+8u))m.put32(o,m.u32(o+8u));
        return done(esp0,xv(m.f32(o)));}
    case 0x449340u:{   // 449340(x): acos (the CRT _CIacos 582300: atan2(sqrt((1 + x)(1 - x)), x))
        return done(esp0,driving::x87_crt_acos_582300(Af(0)).v);}
    case 0x54fbd0u:return done(esp0,x87_hypot_sign_54fbd0(xv(Af(0)),xv(Af(1)),false));
    case 0x54fca0u:return done(esp0,x87_hypot_sign_54fbd0(xv(Af(0)),xv(Af(1)),true));
    // Getters with nested calls.
    case 0x43f2f0u:{   // 43F2F0(point): the road height under the point (43EB60(0x100, &copy, 0, 0, 0): its +4)
        const std::uint32_t p=A(0);
        c.esp-=12u;const std::uint32_t v=c.esp;
        for(std::uint32_t i=0;i<12u;i+=4u)m.put32(v+i,m.u32(p+i));
        call(0x43eb60u,{0x100u,v,0u,0u,0u});
        return done(esp0,xv(m.f32(v+4u)));}
    case 0x449e70u:{   // 449E70(f, v, out): the point v projected (40A7D0) to the plane at f (out +0..+8, 449390 -> +C)
        const std::uint32_t p=A(1),out=A(2);const float f=Af(0);
        c.esp-=0x24u;const std::uint32_t L=c.esp,V=L+0x18u,T=L+0xcu;
        for(std::uint32_t i=0;i<12u;i+=4u)m.put32(V+i,m.u32(p+i));
        call(0x40a7d0u,{T,V});
        float sc,r0,r1,r2;
        const xv z=std::fabs(xv(m.f32(T+8u)));
        if(xv(m.f32(0x6281f0u))>z){sc=0.f;r0=r1=r2=0.f;}
        else{const float t2=m.f32(T+8u);sc=f/(0.f-t2);r0=sc*m.f32(T);r1=m.f32(T+4u)*sc;r2=t2;}
        m.putf(out,r0);m.putf(out+4u,r1);m.putf(out+8u,r2);
        call(0x449390u,{fbits(m.f32(p+0xcu)*sc)});
        m.putf(out+0xcu,float(pop()));
        return done(esp0,xv(sc));}
    case 0x449860u:{   // 449860(out, a, b, n): the plane n through b met by the line a -> b (40F180), its parameter
        const std::uint32_t o=A(0),a=A(1),b=A(2),nv=A(3);
        auto small=[&](std::uint32_t at){call(0x449390u,{m.u32(at)});return xv(m.f32(0x6281f0u))>pop();};
        c.esp-=0x10u;const std::uint32_t L=c.esp+4u;
        if(small(nv)&&small(nv+4u)&&small(nv+8u)){
            if(o)for(std::uint32_t i=0;i<12u;i+=4u)m.put32(o+i,m.u32(b+i));
            return done(esp0,xv(0.f));}
        call(0x40efa0u,{L,a,b});
        call(0x40efd0u,{L,nv});
        const float d=float(pop());
        call(0x40f110u,{nv});
        const float t=float(x87_div(xv(d),pop()));
        if(o)call(0x40f180u,{o,b,0x3f800000u,nv,fbits(t)});
        return done(esp0,xv(t));}
    case 0x46e380u:{   // 46E380 (ESI, EDI = two vectors): the cosine between them (both normalised, 40EFD0)
        const std::uint32_t u=c.esi,w=c.edi;
        c.esp-=0x1cu;const std::uint32_t L=c.esp,U=L+0x10u,W=L+4u;
        call(0x40f0e0u,{u});
        const float l1=float(pop());
        if(m.f32(0x6281c0u)>l1)return done(esp0,xv(m.f32(0x619a34u)));
        call(0x40f050u,{U,u,fbits(m.f32(0x62806cu)/l1)});
        call(0x40f0e0u,{w});
        const float l2=float(pop());
        if(m.f32(0x6281c0u)>l2)return done(esp0,xv(m.f32(0x619a34u)));
        call(0x40f050u,{W,w,fbits(m.f32(0x62806cu)/l2)});
        call(0x40efd0u,{U,W});
        c.esp=esp0+4u;return true;}   // 40EFD0's result stays in ST0
    case 0x479ba0u:{   // 479BA0(edge, point, i, j): the signed distance of the point from a course edge
        const std::uint32_t p=A(0),q=A(1),i=A(2)&0xffu,j=A(3)&0xffu;
        c.esp-=0x28u;const std::uint32_t L=c.esp+8u,M=L+0x14u;   // E-0x28 / E-0x14
        call(0x409f90u,{call(0x44bed0u,{m.u32(p)})});
        std::uint32_t e;
        if(!m.u32(p))e=j>=6u?0u:(j+i*6u)*0x1030u+0x804480u;
        else e=(j+i*12u)*0x70cu+0x80a670u;
        auto fail=[&]{call(0x40a010u,{});return done(esp0,xv(m.f32(0x59943cu)));};
        if(m.u16(e)!=0x4f53u)return fail();
        const std::uint32_t k=std::uint32_t(std::int32_t(std::int16_t(m.u16(p+8u))))*6u+e+4u;
        const float c0=m.f32(0x62818cu),c1=m.f32(0x5a29ecu);
        m.putf(L,float(std::int16_t(m.u16(k)))*c0*c1);
        m.putf(L+4u,float(std::int16_t(std::uint16_t(m.u16(k+4u)<<1))>>1)*c0*c1);
        m.putf(L+8u,float(std::int16_t(m.u16(k+2u)))*c0*c1);
        const float wv=(m.u8(k+5u)&0x80u)?m.f32(0x5b437cu):m.f32(0x5b4378u);
        m.putf(L+0xcu,wv);m.put32(L+0x10u,0);
        if(m.f32(0x6281f0u)>=wv)return fail();
        call(0x40a7d0u,{L,L});
        call(0x46ffc0u,{std::uint32_t(std::int32_t(std::int16_t(m.u16(p+8u))))*6u+e+0xau,M});
        if(m.f32(0x6281f0u)>=m.f32(M+0xcu))return fail();
        call(0x40a7d0u,{M,M});
        const float dx=m.f32(M)-m.f32(L),qx=m.f32(q)-m.f32(L),dz=m.f32(M+8u)-m.f32(L+8u),qz=m.f32(q+8u)-m.f32(L+8u);
        const float cross=qx*dz-qz*dx,len2=dz*dz+dx*dx;
        call(0x449380u,{fbits(len2)});
        const float len=float(pop());
        if(!(len>m.f32(0x619a34u)))return fail();
        call(0x40a010u,{});
        return done(esp0,-x87_div(xv(cross),xv(len)));}
    case 0x479d90u:{   // 479D90(edge, i, j): the length of a course edge (its two points, 40EFA0 / 40F0E0)
        const std::uint32_t p=A(0),i=A(1),j=A(2);
        c.esp-=0x38u;const std::uint32_t L=c.esp;   // E-0x38
        const std::uint32_t P0=L+0x10u,P1=L+0x24u;   // E-0x28 / E-0x14
        const std::uint32_t b0=m.u32(p);
        auto base=[&](std::uint32_t kind,std::uint32_t row){const std::uint32_t r=std::uint32_t(std::int32_t(std::int8_t(row)));
            return kind?(r+i*12u)*0x70cu+0x80a670u:(r+i*6u)*0x1030u+0x804480u;};
        const std::uint32_t e=base(b0,m.u8(p+0xau))+std::uint32_t(std::int32_t(std::int16_t(m.u16(p+8u))))*6u+4u;
        const float c0=m.f32(0x62818cu),c1=m.f32(0x5a29ecu),cf=m.f32(0x6281f0u);
        m.putf(P0,float(std::int16_t(m.u16(e)))*c0*c1);
        m.putf(P0+4u,float(std::int16_t(std::uint16_t(m.u16(e+4u)<<1))>>1)*c0*c1);
        m.putf(P0+8u,float(std::int16_t(m.u16(e+2u)))*c0*c1);
        const float wv=(m.u8(e+5u)&0x80u)?m.f32(0x5b437cu):m.f32(0x5b4378u);
        m.putf(P0+0xcu,wv);m.put32(P0+0x10u,0);
        auto fail=[&]{return done(esp0,xv(m.f32(0x59943cu)));};
        if(!(cf<wv))return fail();
        const std::uint32_t b1=m.u32(p),w2=m.u32(p+8u);
        m.put32(L+4u,m.u32(p+4u));m.put32(L+0xcu,m.u32(p+0xcu));
        const std::uint32_t e2=base(b1,j);
        if(m.u16(e2)!=0x4f53u)return fail();
        call(0x46ffc0u,{e2+std::uint32_t(std::int32_t(std::int16_t(std::uint16_t(w2))))*6u+4u,P1});
        if(cf>=m.f32(P1+0xcu))return fail();
        call(0x409f90u,{call(0x44bed0u,{b0})});
        call(0x40a7d0u,{P0,P0});
        if(m.u32(p)!=b1)call(0x40a170u,{call(0x44bed0u,{b1})});
        call(0x40a7d0u,{P1,P1});
        call(0x40a010u,{});
        call(0x40efa0u,{L,P0,P1});
        call(0x40f0e0u,{L});
        c.esp=esp0+4u;return true;}   // 40F0E0's result stays in ST0
    case 0x522c20u:{   // 522C20(keys, x): a Hermite key track at x (522BE0 / 522AE0 step the keys)
        const std::uint32_t p=A(0);const float x=Af(1),cf=m.f32(0x6281f0u);
        c.esp-=0x10u;
        const std::uint16_t n=m.u16(p+0x24u);
        if(n==1u)return done(esp0,xv(m.f32(p+0xcu)));
        bool at_hit=false;
        if(m.f32(p)>x){
            if(m.u16(p+0x26u)==std::uint32_t(n)-2u)return done(esp0,xv(m.f32(p+0xcu)));
            animation_key_reset_522be0(m,p);
            if(m.f32(p)>x)return done(esp0,xv(m.f32(p+0xcu)));}
        else if(xv(cf)>std::fabs(x87_sub(xv(m.f32(p)),xv(x))))at_hit=true;
        if(at_hit)return done(esp0,xv(m.f32(p+0xcu)));
        const std::uint32_t q=p+0x10u;
        while(!(m.f32(q)>x)){
            if(xv(cf)>std::fabs(x87_sub(xv(m.f32(q)),xv(x))))return done(esp0,xv(m.f32(p+0x1cu)));
            const std::uint16_t w=m.u16(p+0x26u);
            if(!w)return done(esp0,xv(m.f32(p+0x1cu)));
            m.put16(p+0x26u,std::uint16_t(w-1u));
            for(std::uint32_t i=0;i<16u;i+=4u)m.put32(p+i,m.u32(q+i));
            // Original ESI points at the next key (p+10), EDX at its
            // compressed-stream cursor. No external game service is needed.
            animation_key_read_522ae0(m,q,p+0x3cu);}
        const float x0=m.f32(p),tt=x-x0,inv=m.f32(0x62806cu)/(m.f32(q)-x0);
        const float t2=tt*tt,sv=t2*(inv*inv);
        const float Av=sv*m.f32(0x6282a4u),B=t2*inv,Cv=sv*tt-B,D=sv*tt*inv*m.f32(0x6280b0u);
        xv r=x87_mul(x87_add(x87_sub(xv(Cv),xv(B)),xv(tt)),xv(m.f32(p+8u)));
        r=x87_add(r,x87_mul(x87_add(x87_sub(xv(D),xv(Av)),xv(m.f32(0x62806cu))),xv(m.f32(p+0xcu))));
        r=x87_add(r,x87_mul(x87_sub(xv(Av),xv(D)),xv(m.f32(q+0xcu))));
        r=x87_add(r,x87_mul(xv(Cv),xv(m.f32(q+4u))));
        return done(esp0,r);}
    case 0x48b970u:{   // 48B970(track, x): a key track searched from its cursor +2 and interpolated at x
        const std::uint32_t t=A(0);const float x=Af(1);
        auto key=[&](std::int32_t i){return float(std::int16_t(m.u16(t+std::uint32_t(i)*2u+6u)));};
        const std::int32_t last=std::int32_t(std::int16_t(m.u16(t)))*4;
        if(key(std::int16_t(m.u16(t+2u)))>x)
            for(;;){const std::uint16_t cx=m.u16(t+2u);if(std::int16_t(cx)<=0)break;
                m.put16(t+2u,std::uint16_t(cx-4u));if(!(key(std::int16_t(std::uint16_t(cx-4u)))>x))break;}
        if(x>key(std::int16_t(m.u16(t+2u))))
            for(;;){const std::uint16_t cx=m.u16(t+2u);if(std::int16_t(cx)>=last)break;
                m.put16(t+2u,std::uint16_t(cx+4u));if(!(x>key(std::int16_t(std::uint16_t(cx+4u)))))break;}
        const float sc=m.f32(0x62806cu)/float(std::int32_t(1u<<(m.u8(t+4u)&31u)));
        const std::uint16_t dx=m.u16(t+2u);const std::int32_t cur=std::int16_t(dx);
        if(cur>=last){const std::uint16_t c2=std::uint16_t(dx-4u);m.put16(t+2u,c2);
            return done(esp0,x87_mul(xv(std::int32_t(std::int16_t(m.u16(t+std::uint32_t(std::int16_t(c2))*2u+8u)))),xv(sc)));}
        if(cur<=0){m.put16(t+2u,0);return done(esp0,x87_mul(xv(std::int32_t(std::int16_t(m.u16(t+8u)))),xv(sc)));}
        const std::uint32_t i2=std::uint32_t(cur)*2u;
        const std::int16_t v0=std::int16_t(m.u16(t+i2)),si=std::int16_t(m.u16(t+i2+8u)),bx=std::int16_t(m.u16(t+i2+0xau)),di=std::int16_t(m.u16(t+i2+4u));
        const float F=float(v0)*sc;
        if(v0==si&&di==bx)return done(esp0,xv(F));
        const float e0=float(std::int16_t(m.u16(t+i2-2u))),e1=float(std::int16_t(m.u16(t+i2+6u)));
        const std::int32_t s2=std::int32_t(1u<<(m.u8(t+5u)&31u));
        const float tt=x-e0,inv=m.f32(0x62806cu)/(e1-e0);
        const xv qv=x87_div(xv(m.f32(0x62806cu)),xv(s2));
        const float t2=tt*tt,s=t2*(inv*inv),Av=s*m.f32(0x6282a4u),B=t2*inv,Cv=s*tt-B,D=s*tt*inv*m.f32(0x6280b0u);
        xv r=x87_mul(x87_add(x87_sub(xv(Cv),xv(B)),xv(tt)),x87_mul(xv(std::int32_t(di)),qv));
        r=x87_add(r,x87_mul(x87_mul(xv(std::int32_t(si)),xv(sc)),x87_sub(xv(Av),xv(D))));
        r=x87_add(r,x87_mul(x87_mul(xv(std::int32_t(bx)),qv),xv(Cv)));
        r=x87_add(r,x87_mul(x87_add(x87_sub(xv(D),xv(Av)),xv(m.f32(0x62806cu))),xv(F)));
        return done(esp0,r);}
    // CRT helpers (double results).
    case 0x582e70u:{   // floor(double)
        const std::uint64_t b=std::uint64_t(A(0))|std::uint64_t(A(1))<<32;double d;std::memcpy(&d,&b,8);
        return done(esp0,xv(std::floor(d)));}
    case 0x58db7bu:{   // frndint of a double (round to nearest)
        const std::uint64_t b=std::uint64_t(A(0))|std::uint64_t(A(1))<<32;double d;std::memcpy(&d,&b,8);
        return done(esp0,xv(std::nearbyint(d)));}
    case 0x58118eu:{   // _copysign(a, b): a's magnitude, b's sign
        const std::uint32_t hi=((A(3)^A(1))&0x7fffffffu)^A(3);
        const std::uint64_t b=std::uint64_t(A(0))|std::uint64_t(hi)<<32;double d;std::memcpy(&d,&b,8);
        return done(esp0,xv(d));}
    case 0x585f45u:{   // _set_exp(x, e): the exponent field of x set to e + 0x3FE
        std::uint64_t b=std::uint64_t(A(0))|std::uint64_t(A(1))<<32;
        const std::uint32_t hi16=std::uint32_t(b>>48)&0x800fu;
        const std::uint32_t w=(hi16|((A(2)+0x3feu)<<4))&0xffffu;
        b=(b&0x0000ffffffffffffull)|(std::uint64_t(w)<<48);double d;std::memcpy(&d,&b,8);
        return done(esp0,xv(d));}
    case 0x585fcau:{   // frexp(x, &e)
        const std::uint64_t b=std::uint64_t(A(0))|std::uint64_t(A(1))<<32;double d;std::memcpy(&d,&b,8);
        int e=0;double r;
        if(d==0.0){r=0.0;e=0;}
        else if(((b>>52)&0x7ffu)==0x7ffu){const std::uint64_t rb=(b&~(0x7ffull<<52))|(0x3feull<<52);std::memcpy(&r,&rb,8);e=0x401;}
        else r=std::frexp(d,&e);
        m.put32(A(2),std::uint32_t(e));c.edx=std::uint32_t(e);c.eax=A(2);
        return done(esp0,xv(r));}
    case 0x5813bbu:{   // atof(string)
        std::string str;for(std::uint32_t a=A(0);m.u8(a)&&str.size()<512u;++a)str+=char(m.u8(a));
        return done(esp0,xv(std::strtod(str.c_str(),nullptr)));}
    case 0x58cdf0u:{   // the FDIV-safe divide: its second extended operand over its first
        const xv a=or2x86::x87_from_f80(c,c.esp+4u),b=or2x86::x87_from_f80(c,c.esp+0x10u);
        return done(esp0,x87_div(b,a));}
    default:return false;
    }
}
// 54FBD0 / 54FCA0(a, b): signed hypotenuse-like results (sqrt of a^2 + b^2 or of the
// difference, signed by the quadrants), as their x87 compare chains decide.
xv x87_hypot_sign_54fbd0(xv a,xv b,bool v2){
    using driving::x87_add;using driving::x87_sub;using driving::x87_mul;using driving::x87_sqrt_op;
    auto sum=[&]{return x87_sqrt_op(x87_add(x87_mul(a,a),x87_mul(b,b)));};
    auto amb=[&]{return x87_sqrt_op(x87_sub(x87_mul(a,a),x87_mul(b,b)));};
    auto bma=[&]{return x87_sqrt_op(x87_sub(x87_mul(b,b),x87_mul(a,a)));};
    const bool apos=a>0,bpos=b>0;   // not (<= 0 or unordered)
    if(!v2){
        if(apos){
            if(bpos)return sum();
            const xv nb=-b;
            if(nb<a)return amb();          // ordered and -b < a
            return -bma();}
        if(b<0)return -sum();              // ordered b < 0
        const xv na=-a;
        if(!(na<=b)&&!std::isnan(na)&&!std::isnan(b))return -amb();
        return bma();}
    if(apos){
        if(bpos)return sum();
        const xv nb=-b;
        if(nb<a)return sum();
        return -sum();}
    if(b<0)return -sum();
    const xv na=-a;
    if(!(na<=b)&&!std::isnan(na)&&!std::isnan(b))return -sum();
    return sum();}
